# Copyright (C) 2026 JKX
"""Verify SP turret targets, wreck retention and removal after repeated lethal damage."""
import argparse
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run


def run(q4, title):
    academy = title == "jk3"
    label = "object_death_" + title
    cfg = PROFILE / "jkx/configs" / (label + ".cfg")
    commands = [
        "com_showFPS 1", "com_showLightCount 1", "developer 1", "com_skipLoadingContinue 1",
        "devmap jk3/yavin1b" if academy else "devmap jk2/pit",
        "waitMsec 13500" if academy else "waitMsec 1500", "god", "notarget",
    ]
    x, y, z = (224, -4656, 470) if academy else (800, -1220, -8)
    # A disabled Outcast ceiling gun toggles visibly on each use, even on Academy.
    # Two lethal commands in the same frame must leave the receiver enabled.
    cases = {"portable": "PAS"}
    if not academy:
        cases.update(empty='ceiling_turret turret_damaged_model ""', wreck="ceiling_turret")
    for i, (name, source) in enumerate(cases.items()):
        pos = x + 80 * i
        commands.extend([
            f'spawn ceiling_turret name relay_{name} title jk2 origin "{pos} {y} {z + 96}" '
            f'turret_start_off 1 turret_radius 1 source_targetname use_{name}',
            f'spawn {source} name gun_{name} origin "{pos} {y} {z}" turret_start_off 1 source_target use_{name}',
            "wait 2", f"echo OBJECT_{name}", f"testMission gun_{name}", f"listSpawnArgs relay_{name}",
            f"damage gun_{name} 1000 damage_post_hall_trail", f"damage gun_{name} 1000 damage_post_hall_trail", "wait 5",
            f"testMission gun_{name}", f"listSpawnArgs relay_{name}", f"echo END_{name}",
        ])
    cfg.parent.mkdir(parents=True, exist_ok=True)
    with cfg.open("x", encoding="ascii") as output:
        output.write("\n".join(commands + ["quit"]) + "\n")
    try:
        (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True), PROFILE,
                         ROOT / ".tmp/jkx/runtime-cache", label,
                         ["+set", "win_xpos", "7680", "+set", "win_ypos", "80",
                          "+exec", "configs/" + cfg.name], 240, visible=True)
    finally:
        cfg.unlink()
    for name in cases:
        section = log.partition("OBJECT_" + name)[2].partition("END_" + name)[0]
        flags = re.findall(r'"turret_enabled"\s+(?:\^\d)?"(\d+)"', section)
        hp = re.findall(rf"testMission: name=gun_{name} health=(-?\d+)", section)
        expected = {"portable": ["50"], "empty": ["100"], "wreck": ["100", "0"]}[name]
        removed = section.count(f"testMission: missing=gun_{name}")
        if (flags != ["0", "1"] or hp != expected or removed != int(name != "wreck")
                or f"mission={title} effective={title}" not in section):
            raise AssertionError((label, name, flags, hp, removed, section[-1400:]))
        print(title, name, "activated once", "removed" if removed else "wreck retained")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    args = parser.parse_args()
    for game in ("jk2", "jk3"):
        run(args.q4, game)
