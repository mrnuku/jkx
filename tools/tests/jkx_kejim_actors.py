# Copyright (C) 2026 JKX
"""Exercise an authored Outcast shuttle guard, a probe and a mouse in one Kejim Post session."""

import argparse
from contextlib import ExitStack
from pathlib import Path
import re
import uuid

from jkx_foundations_sp import PROFILE, exclusive_text, launch


GUARD = "q3_stormtrooper_349"


def commands() -> list[str]:
    # Reuse the shuttle and radar-side lanes from kejim_npc_runtime.py.
    # Keep the probe's silent approach ahead of the mouse damage events.
    return [
        "developer 1", "d_weapon 2", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
        "timescale 1", "g_skill 1", f"ai_debugActions {GUARD}", "devmap jk2/kejim_post",
        "god", "waitMsec 1500", f"testMission {GUARD}",
        # As in the shuttle pain and lost-enemy fixtures, isolate the guard
        # from Jan's E-11 fire before exposing Kyle. Dead NPCs reject orders.
        """script '$q3_jan_347.remove()'""", "wait 2",
        f"""script 'sys.println("X8_SOLO " + ${GUARD}.jkxSetActor("SET_NO_GROUPS", 1))'""",
        "setviewpos 335 -1796 8 0", "waitMsec 800", "openq4_testInput 900 forward 127",
        "waitMsec 1300", "openq4_testInput 0", "waitMsec 8000", f"testMission {GUARD}",
        f"""script 'sys.println("X8_JOIN " + ${GUARD}.jkxSetActor("SET_NO_GROUPS", 0))'""",
        "waitMsec 5000", f"testMission {GUARD}",
        "setviewpos 2700 -1190 -556 21 27 0", "waitMsec 800", "echo X8_BEHIND",
        "ai_debugActions sight_probe", 'spawn probe name sight_probe origin "2750 -1120 -614" angle 0',
        "waitMsec 700", "testMission sight_probe", "echo X8_VISIBLE",
        "setviewpos 2910 -1120 -570 180", "waitMsec 12000", "testMission sight_probe",
        "remove sight_probe", "waitMsec 500", "setviewpos 2700 -1190 -556 21 27 0",
        "echo X8_MOUSE", "ai_debugActions scout",
        'spawn mouse_droid name scout health 200 origin "2750 -1120 -640" angle 0',
        "waitMsec 300", "testMission scout", "damage scout 1", "waitMsec 200", "testMission scout",
        "echo X8_DEMP", "damage scout 1 demp2_damage", "waitMsec 150", "testMission scout",
        "listSpawnArgs scout", "waitMsec 3200", "echo X8_EXPIRED", "listSpawnArgs scout",
        "testMission scout", "echo X8_DONE", "waitMsec 250", "quit",
    ]


def verify(log: str) -> None:
    for health in re.findall(rf"testMission: name={GUARD} health=(-?\d+)", log):
        if int(health) <= 0:
            raise RuntimeError(f"Shuttle guard died during the squad test (health {health})")
    labels = ["SOLO 1", "JOIN 1", "BEHIND", "VISIBLE", "MOUSE", "DEMP", "EXPIRED", "DONE"]
    parts = re.split(r"^X8_([A-Z]+(?: \d+)?)[ \t\r]*$", log, flags=re.M)
    if parts[1::2] != labels:
        raise RuntimeError(f"Unexpected encounter markers {parts[1::2]}")
    phases = dict(zip(labels, parts[2::2], strict=True))

    solo = phases["SOLO 1"]
    grouped = phases["JOIN 1"]
    squad = rf"ST_SQUAD t=\d+ actor={GUARD} "
    if re.search(squad, solo) or f"WEAPON_SHOT actor={GUARD} weapon=weapon_e11 " not in solo:
        raise RuntimeError("Independent shuttle guard did not fire outside squad processing")
    group = re.search(squad + r"enemy=player1 visible=\d commander=(?!none )\S+ rank=\d+ members=([2-9]|\d{2,}) ", grouped)
    if not group:
        raise RuntimeError("Shuttle guard did not resume squad combat against Kyle")

    rear = phases["BEHIND"]
    front = phases["VISIBLE"]
    if not re.search(r"testMission: name=sight_probe health=[1-9]", rear) or "actor=sight_probe target=player1" in rear:
        raise RuntimeError("Probe absent or alerted by Kyle behind it")
    notice = re.search(r"ST_NOTICE t=(\d+) actor=sight_probe target=player1 attackDelay=(\d+)", front)
    shot = re.search(r"PROBE_SHOT actor=sight_probe skill=1 target=player1 time=(\d+)", front)
    if not notice or not shot or shot.start() < notice.end() or int(shot[1]) < int(notice[1]) + int(notice[2]):
        raise RuntimeError("Probe failed visual acquisition or fired before attackDelay")

    for phase, expected in (("MOUSE", ["200", "199"]), ("DEMP", ["169"]), ("EXPIRED", ["169"])):
        health = re.findall(r"testMission: name=scout health=(-?\d+)", phases[phase])
        if health != expected:
            raise RuntimeError(f"Mouse health during {phase} was {health}, expected {expected}")
    if "MOUSE_REACTION actor=scout state=backing" not in phases["MOUSE"]:
        raise RuntimeError("Mouse did not back away on ordinary damage")
    if any('"classname"' not in phases[phase] for phase in ("DEMP", "EXPIRED")):
        raise RuntimeError("Missing mouse spawn arguments at the shock lifetime boundary")
    if ("MOUSE_REACTION actor=scout state=spin" not in phases["DEMP"]
            or '"shockedUntil"' not in phases["DEMP"] or '"shockedUntil"' in phases["EXPIRED"]):
        raise RuntimeError("Mouse DEMP spin or shock lifetime failed")
    print(f"Kejim Post passed, squad members {group[1]}, probe delay {int(shot[1]) - int(notice[1])} ms, mouse 200/199/169")


def run(q4: Path) -> str:
    game = PROFILE / "jkx"
    if not PROFILE.is_dir() or any((game / f"maps/jk2/kejim_post.{ext}").exists()
                                   for ext in ("map", "proc", "cm", "script")):
        raise RuntimeError("Need the isolated campaign profile without Kejim overrides")
    label = "x8_kejim_" + uuid.uuid4().hex[:12]
    cfg = game / "configs" / (label + ".cfg")
    if not cfg.resolve().is_relative_to(game):
        raise RuntimeError(f"Unexpected configuration path {cfg}")
    with ExitStack() as stack:
        exclusive_text(stack, cfg, "\n".join(commands()) + "\n")
        return launch(q4, PROFILE, label, ["+exec", "configs/" + cfg.name])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    source = parser.add_mutually_exclusive_group(required=True)
    source.add_argument("--q4", type=Path, help="Quake 4 base path for the staged runtime")
    source.add_argument("--log", type=Path, help="Check an earlier grouped run without launching")
    args = parser.parse_args()
    verify(args.log.read_text(errors="replace") if args.log else run(args.q4.resolve(strict=True)))
