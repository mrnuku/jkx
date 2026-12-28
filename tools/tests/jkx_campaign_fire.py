# Copyright (C) 2026 JKX
"""Probe shared player firing and native ammo consumption in both campaigns."""
import argparse
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run


def run(q4):
    label = "campaign-fire"
    commands = ["g_debugWeapon 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1", "developer 1"]
    cases = {}
    for scene, delay in (("jk3/yavin1b", 10000), ("jk2/pit", 2000)):
        commands += ["devmap " + scene, f"waitMsec {delay}", "god", "notarget", "give weaponnum 3",
                     "give ammo", "wait 10", "openq4_testInput 50 impulse 1", "waitMsec 1600"]
        for mode, cost in (("attack", 1), ("zoom", 2)):
            case = scene[:3] + "_" + mode
            cases[case] = cost
            commands += ["echo BEGIN_" + case, "testMission player1", "openq4_testInput 75 " + mode,
                         "waitMsec 650", "testMission player1", "echo END_" + case]
        if scene == "jk3/yavin1b":
            commands += ["echo BEGIN_selection", "give weaponnum 10", "give weaponnum 11",
                         "give weaponnum 12", "give ammo"]
            for impulse in (15, 14, 9, 9, 9, 14):
                commands += [f"openq4_testInput 50 impulse {impulse}", "waitMsec 1350", "testMission player1"]
            commands += ["echo END_selection", "give weaponnum 2", "give ammo", "openq4_testInput 50 impulse 0",
                         "waitMsec 1600"]
            for mode, duration, cost in (("attack", 75, 1), ("zoom", 700, 3)):
                case = "pistol_" + mode
                cases[case] = cost
                commands += ["echo BEGIN_" + case, "testMission player1", f"openq4_testInput {duration} {mode}",
                             "waitMsec 1450", "testMission player1", "echo END_" + case]
            commands += ["give weaponnum 13", "give ammo", "testWeaponScope weapon_concussion_rifle",
                         "waitMsec 1600", "testMission player1", "openq4_testInput 75 attack", "waitMsec 1500",
                         "openq4_testInput 75 zoom", "waitMsec 1500"]
    commands.append("quit")
    cfg = PROFILE / "jkx/configs" / (label + ".cfg")
    with cfg.open("x", encoding="ascii") as output:
        output.write("\n".join(commands) + "\n")
    try:
        (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(), PROFILE,
                         ROOT / ".tmp/jkx/runtime-cache", label, ["+exec", "configs/" + cfg.name], 240, visible=True)
    finally:
        cfg.unlink()
    failed = []
    for case, cost in cases.items():
        segment = log.partition("BEGIN_" + case)[2].partition("END_" + case)[0]
        slots = re.findall(r"testMissionPlayer: name=player1 .*? weapon=(-?\d+) ", segment)
        ammo = [int(x) for x in re.findall(r"testMissionAmmo: type=ammo_blaster amount=(\d+)", segment)]
        print(case, slots, ammo)
        slot = "13" if case.startswith("pistol_") else "1"
        if slots != [slot, slot] or len(ammo) != 2 or ammo[0] - ammo[1] != cost:
            failed.append(case)
    selection = log.partition("BEGIN_selection")[2].partition("END_selection")[0]
    slots = re.findall(r"testMissionPlayer: name=player1 .*? weapon=(-?\d+) ", selection)
    print("JK3SP selection", slots)
    if slots != ["2", "1", "9", "10", "11", "2"]:
        failed.append("selection")
    shots = re.findall(r"CONCUSSION alt=(\d) ammo=(\d+) delay=(\d+)", log)
    print("JK3SP concussion", shots)
    if "with trace_size must have max range" in log:
        failed.append("concussion range")
    if shots != [("0", "360", "800"), ("1", "310", "1200")]:
        failed.append("concussion")
    if failed:
        raise AssertionError(failed)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    run(parser.parse_args().q4)
