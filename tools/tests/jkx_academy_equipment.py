# Copyright (C) 2026 JKX
"""Check Academy inventory commands in the staged Yavin1b."""
import argparse
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run

UNIT = """
void meleePose() {
    sys.println("MELEE_POSE " + $player1.getKey("body_legs") + " " + $player1.getKey("body_torso"));
}
void prepareEquipment() {
    $player1.setHealth(50);
}
void inventorySample() {
    sys.println("EQUIP " + $player1.getHealth() + " b" + $player1.getKey("binoculars_active")
                + " g" + $player1.getKey("goggles_active") + " s" + $player1.getKey("sentry_count"));
}
"""


def run(q4):
    label = "academy-equipment"
    unit = PROFILE / "jkx/configs/academy_equipment.script"
    cfg = unit.with_suffix(".cfg")
    commands = ["developer 1", "d_ai 2", "cg_hudStyle classic", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                "devmap jk3/yavin1b", "waitMsec 10000", "notarget", "give inventory",
                "testMission call prepareEquipment configs/" + unit.name, "wait 10"]
    # First press opens binoculars. Academy's invuse skips bacta, but the
    # explicit command still uses it. Leave seeker deployment until later.
    for action in (["invnext", "invuse"], ["invnext", "invuse"], ["use_bacta"],
                   ["invnext", "invnext", "invuse"], ["invnext", "invuse"]):
        commands += action + ["wait 6", "testMission call inventorySample", "wait 2"]
    # The initial direction has no accepted footprint. Turn toward the flat ground,
    # then try the occupied spot again without consuming a second sentry.
    commands += ["setviewpos 294 -4843 510 270", "waitMsec 1200"]
    for _ in range(2):
        commands += ["invuse", "wait 15", "testMission call inventorySample", "wait 10"]
    commands += ["waitMsec 500", "use_lightamp_goggles", "g_debugWeapon 1", "give weaponnum 14", "testWeaponScope weapon_melee",
                 "waitMsec 1500", "testMission player1", "openq4_testInput 75 attack", "waitMsec 125",
                 "testMission call meleePose", "waitMsec 900", "openq4_testInput 220 forward 127", "waitMsec 150",
                 "openq4_testInput 140 forward 127 zoom", "waitMsec 125", "testMission call meleePose",
                 "waitMsec 900", "testWeaponScope weapon_saber", "waitMsec 1500", "testMission player1",
                 "testMission call meleePose", "waitMsec 500", "setviewpos 294 -4843 510 90", "waitMsec 1200",
                 'spawn academy_reborn name resident navgoal_radius 64 navgoal_name resident source_script_targetname resident origin "368 -4656 470" angle 180',
                 "waitMsec 500", "invprev", "invprev", "invprev", "wait 10", "echo SELECT_DRONE", "invuse", "waitMsec 200", "echo REPEAT_DRONE", "use_seeker",
                 "waitMsec 500", "saveGame academy_drone", "wait 20", "loadGame academy_drone", "wait 60",
                 "waitMsec 3800", "remove resident", "waitMsec 250", "echo FOLLOW_BEGIN",
                 "setviewpos 1182 -3648 315 47 180 0", "waitMsec 6500", "getviewpos", "quit"]
    if unit.exists() or cfg.exists():
        raise FileExistsError(unit)
    try:
        unit.write_text(UNIT, encoding="ascii")
        cfg.write_text("\n".join(commands) + "\n", encoding="ascii")
        (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label, ["+exec", "configs/" + cfg.name],
                         180, visible=True)
    finally:
        cfg.unlink(missing_ok=True)
        unit.unlink(missing_ok=True)
    samples = re.findall(r"EQUIP (\d+)(?:\.0+)? b(\d*) g(\d*) s(\d+)", log)
    attacks = re.findall(r"ACADEMY_MELEE alt=(\d) clip=(\w+) standing=(\d)", log)
    poses = re.findall(r"MELEE_POSE (\w+) (\w+)", log)
    slots = re.findall(r"testMissionPlayer: name=player1 .*? weapon=(\d+)", log)
    drones = re.findall(r"ACADEMY_SEEKER deploy=\d+ inventory=(\d+)", log)
    shots = re.findall(r"ACADEMY_SEEKER target=\d+ ammo=(\d+)", log)
    saved = re.findall(r"SEEKER_SAVE (.*)", log)
    restored = re.findall(r"SEEKER_RESTORE (.*)", log)
    follow = log.partition("FOLLOW_BEGIN")[2]
    distances = [float(d) for d in re.findall(r"SEEKER_FOLLOW distance=([\d.]+)", follow)]
    print("Follow route samples", follow.count("SEEKER_ROUTE"), distances)
    if not distances or max(distances) < 1000 or min(distances) > 80:
        raise AssertionError("Seeker did not regain orbit range after relocation")
    print(drones, shots, saved, restored)
    if len(saved) != 1 or restored != saved:
        raise AssertionError("Seeker restore changed controller state")
    after = re.findall(r"ACADEMY_SEEKER target=\d+ ammo=(\d+)", log.partition("SEEKER_RESTORE")[2])
    if not after or int(after[0]) != int(re.search(r"ammo=(\d+)", saved[0])[1]) - 1:
        raise AssertionError("Seeker ammunition did not resume")
    if (drones != ["4"] or not shots or shots[0] != "29" or
            "ACADEMY_SEEKER deploy=" not in log.split("REPEAT_DRONE")[0]):
        raise AssertionError(PROFILE / f"jkx/logs/{label}.log")
    print(samples, attacks, poses, slots)
    if (slots[-2:] != ["15", "2"] or len(poses) != 3 or
            [(alt, still) for alt, _, still in attacks] != [("0", "1"), ("1", "0")] or
            poses[0] != (attacks[0][1],) * 2 or poses[1][1] != attacks[1][1] or
            poses[1][0].startswith("BOTH_MELEE") or any("MELEE" in part for part in poses[2])):
        raise AssertionError(PROFILE / f"jkx/logs/{label}.log")
    if samples != [("50", "1", "0", "5"), ("50", "1", "0", "5"), ("75", "1", "0", "5"),
                   ("75", "0", "1", "5"), ("75", "0", "1", "5"),
                   ("75", "0", "1", "4"), ("75", "0", "1", "4")]:
        raise AssertionError(PROFILE / f"jkx/logs/{label}.log")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    run(parser.parse_args().q4)
