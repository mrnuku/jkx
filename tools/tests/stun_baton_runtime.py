# Copyright (C) 2026 JKX
"""Exercise both baton attacks and the Outcast melee binding in a fresh Kejim Post."""
import argparse
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from convert_kejim_campaign import native_run


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", required=True, type=Path)
    args = parser.parse_args()
    runtime = ROOT / ".install"
    profile = ROOT / ".tmp/jkx/test-profiles/charge-light"
    label = "kejim-player-baton"
    config = profile / "jkx/configs" / (label + ".cfg")
    commands = ["devmap jk2/kejim_post", "waitMsec 1800", "exec controls.cfg", "bind 1", "bind 2", "bind 3",
                "god", "notarget", "setviewpos 335 -1796 8 0", "waitMsec 400",
                "openq4_testInput 80 impulse 2", "waitMsec 1100", "echo BATON_SELECTED", "testMission player1",
                'spawn stormtrooper name subject origin "377 -1796 -63" angle 180 behavior bs_wait ignoreEnemies 1 health 100',
                "waitMsec 500", "echo BEFORE_PRIMARY", "testMission subject",
                "openq4_testInput 250 aimShot subject joint thoracic", "waitMsec 300",
                "openq4_testInput 80 aimShot subject joint thoracic attack", "waitMsec 100",
                'screenshot "screenshots/baton-impact.png"', "echo AFTER_PRIMARY", "testMission subject",
                """script 'sys.println("BATON_SHOCK " + $subject.getFloatKey("shockedUntil"))'""",
                "waitMsec 450", "openq4_testInput 80 aimShot subject joint thoracic zoom", "waitMsec 220",
                "echo AFTER_ALTERNATE", "testMission subject", "waitMsec 1700",
                """script 'sys.println("BATON_EXPIRED " + $subject.getFloatKey("shockedUntil"))'""",
                "setviewpos 230 -1796 8 0", "waitMsec 350", "openq4_testInput 80 aimShot subject joint thoracic attack",
                "waitMsec 250", "echo OUTSIDE_REACH", "testMission subject", "noclip",
                "setviewpos 1008 -188 -411 89 0 0", "waitMsec 400", "echo GRATE_BEFORE",
                "testMission q3_breakable_373", "openq4_testInput 80 attack",
                # Sample the hidden brush before the SP removal event runs.
                *(["wait 1", "testMission q3_breakable_373"] * 8), "waitMsec 500",
                "echo GRATE_AFTER", "testMission q3_breakable_373", "noclip", "give all", "waitMsec 400",
                "openq4_testInput 80 impulse 2", "waitMsec 1100", "echo SABER_SELECTED", "testMission player1",
                """script 'sys.println("SABER_FIRST " + $player1.getFloatKey("saber_active"))'""",
                "openq4_testInput 80 impulse 2", "waitMsec 700",
                """script 'sys.println("SABER_SECOND " + $player1.getFloatKey("saber_active"))'""",
                "openq4_testInput 80 impulse 2", "waitMsec 700",
                """script 'sys.println("SABER_THIRD " + $player1.getFloatKey("saber_active"))'""", "quit"]
    index = commands.index("noclip")
    checks = ['spawn stormtrooper name repeatTarget origin "377 -1796 -63" angle 180 behavior bs_wait ignoreEnemies 1 health 200',
              "setviewpos 335 -1796 8 0", "waitMsec 500", "echo HELD_BEGIN",
              "openq4_testInput 970 aimShot repeatTarget joint thoracic attack", "waitMsec 1100",
              "echo HELD_END", "testMission repeatTarget", "remove repeatTarget",
              # Stray blaster rounds otherwise reach the ordinary damage probe.
              "remove q3_combat_actor_spawner_350_actor", "waitMsec 600"]
    for kind in ("ordinary", "glass"):
        checks.extend(["setviewpos 335 -1796 8 0", "waitMsec 250",
                       f'spawn breakable name {kind} origin "378 -1796 -50" mins "-8 -12 0" maxs "8 12 72" solid 1 health 500 breakable 1 breakable_glass {int(kind == "glass")}',
                       "waitMsec 300", "openq4_testInput 80 attack", "waitMsec 500", "testMission " + kind, "remove " + kind])
    commands[index:index] = ["remove subject", *checks]
    config.parent.mkdir(parents=True, exist_ok=True)
    config.write_text("\n".join(commands) + "\n", encoding="utf-8")
    (profile / f"{label}-process.log").unlink(missing_ok=True)
    log = native_run(runtime / "jkx.exe", runtime, args.q4.resolve(), profile,
                     ROOT / ".tmp/jkx/runtime-cache", label,
                     ["+set", "r_mode", "-1", "+set", "r_windowWidth", "1920", "+set", "r_windowHeight", "1080",
                      "+set", "com_skipLoadingContinue", "1", "+set", "d_weapon", "2", "+exec", "configs/" + config.name], 120, visible=True)
    def read(marker, pattern):
        part = re.split(r"(?m)^" + marker + r" *$", log, maxsplit=1)
        match = re.search(pattern, part[1]) if len(part) == 2 else None
        if not match:
            raise RuntimeError(f"No result for {marker}")
        return int(match[1])
    health = [read(m, r"testMission: name=subject health=(-?\d+)") for m in
              ("BEFORE_PRIMARY", "AFTER_PRIMARY", "AFTER_ALTERNATE", "OUTSIDE_REACH")]
    for key, impulse in ((1, 2), (2, 0), (3, 1)):
        if f'"{key}" = "_impulse{impulse}"' not in log:
            raise RuntimeError(f"Wrong binding on {key}")
    toggles = re.findall(r"^JKX_SABER_TOGGLE active=([01])", log, re.M)[:2]
    if toggles != ["0", "1"]:
        raise RuntimeError(f"Equipped saber toggle sequence {toggles}")
    if read("GRATE_BEFORE", r"name=q3_breakable_373 health=(-?\d+)") != 10 or not re.search(
            r"^testMission: name=q3_breakable_373 health=-989 hidden=1 contents=0", log, re.M) or not re.search(
            r"^GRATE_AFTER *\ntestMission: missing=q3_breakable_373$", log, re.M):
        raise RuntimeError("Grate did not break and release its collision")
    for kind, expected in (("ordinary", 500), ("glass", -499)):
        if f"testMission: name={kind} health={expected} " not in log:
            raise RuntimeError(f"Unexpected baton damage on {kind}")
    if read("HELD_END", r"name=repeatTarget health=(\d+)") != 134:
        raise RuntimeError("A 970 ms held attack must connect three times")
    slots = [read(m, r"testMissionPlayer: [^\n]*?weapon=(\d+)") for m in ("BATON_SELECTED", "SABER_SELECTED")]
    if slots != [12, 2] or [a-b for a, b in zip(health, health[1:])] != [22, 22, 0]:
        raise RuntimeError(f"Weapon slots {slots}, target health {health}")
    if not re.search(r"^BATON_SHOCK [1-9]\d*", log, re.M) or not re.search(r"^BATON_EXPIRED 0\b", log, re.M):
        raise RuntimeError("Victim shock did not start and expire")
    print(f"Weapon slots {slots}, target health {health}, timed shock expired.")


if __name__ == "__main__":
    main()
