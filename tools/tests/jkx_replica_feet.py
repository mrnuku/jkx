# Copyright (C) 2026 JKX
"""Verify published boot clearance in two JK3MP Jedi replica logs, late joiner last."""

import argparse
from pathlib import Path
import re


POSE = re.compile(
    r"JKX_NPC_POSE role=(snap|replica) entity=(\d+) spawn=(-?\d+) name=probe_(luke|alora_dual) "
    r"type=\4 model=\S+ time=(\d+) "
)
BOOT = re.compile(
    r"JKX_NPC_BOOT entity=(\d+) spawn=(-?\d+) time=(\d+) anim=(\S+) side=([01]) "
    r"grounded=([01]) support=([01]) skin=([01]) gap=(-?\d+(?:\.\d+)?(?:e[+-]?\d+)?)"
)
GAIT = re.compile(r"BOTH_(?:RUN|WALK|CROUCH1WALK|STRAFE)\w*")


def verify(first, late):
    # Match the actual entity lifetime. Ankle support alone cannot establish
    # clearance, and an airborne actor can still have a floor below its feet.
    actors = {}
    for role, entity, spawn, name, tick in POSE.findall(late):
        if role == "snap":
            actors.setdefault(name, (entity, spawn, int(tick)))
    if set(actors) != {"luke", "alora_dual"}:
        raise RuntimeError(f"Missing late Jedi snapshots: {actors}")
    prior = {name: set() for name in actors}
    for role, entity, spawn, name, tick in POSE.findall(first):
        if role == "replica" and actors[name][:2] == (entity, spawn) and int(tick) < actors[name][2]:
            prior[name].add(int(tick))
    if any(len(times) < 2 for times in prior.values()):
        raise RuntimeError("First client did not witness both actors before the late join")
    since = max(snapshot[2] for snapshot in actors.values())
    failures = []
    for peer, log in enumerate((first, late), 1):
        rows = []
        for line in log.splitlines():
            if line.startswith("JKX_NPC_BOOT "):
                row = BOOT.fullmatch(line.rstrip())
                if not row:
                    raise RuntimeError(f"Invalid boot telemetry on client {peer}: {line}")
                rows.append(row.groups())
        if not rows:
            raise RuntimeError(f"Client {peer} has no JKX_NPC_BOOT mesh measurements")
        for name, (entity, spawn, _) in actors.items():
            for foot in ("0", "1"):
                samples = []
                supported = 0
                for ent, life, tick, anim, side, ground, support, skin, gap in rows:
                    if (ent, life, side) != (entity, spawn, foot) or int(tick) < since or not GAIT.fullmatch(anim):
                        continue
                    if ground == support == "1":
                        supported += 1
                        if skin == "1":
                            samples.append((float(gap), int(tick), anim))
                label = f"client{peer} {name} entity={entity} spawn={spawn} side={foot}"
                if not samples:
                    failures.append(f"{label} no skin measurements across {supported} grounded supports")
                    continue
                minimum, tick, anim = min(samples)
                print(f"{label} valid={len(samples)}/{supported} min={minimum:g} time={tick} anim={anim}")
                if minimum < 0:
                    failures.append(f"{label} penetration at {tick} ({anim}, gap={minimum:g})")
    if failures:
        raise RuntimeError("\n".join(failures))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("first", type=Path)
    parser.add_argument("late", type=Path)
    args = parser.parse_args()
    verify(args.first.read_text(encoding="utf-8", errors="replace"),
           args.late.read_text(encoding="utf-8", errors="replace"))
