# Copyright (C) 2026 JKX
"""Measure SP player gaits and saber speed from staged testMission samples."""
import argparse
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run

# setup, held command, units/s, legs, ready torso (None for active attacks)
PIT = [
    ("saberStyle 2", "run forward", 250, "RUN2", "RUN2"),
    ("", "forward", 126, "WALK1", "WALK1"),
    ("", "crouch forward", 125, "CROUCH1WALK", "STAND2"),
    ("", "run back", 187, "RUNBACK1", "STAND2"),
    ("saberStyle 1", "run attack forward", 250, "RUN2", None),
    ("saberStyle 2", "run attack forward", 212, "RUN2", None),
    ("saberStyle 3", "run attack forward", 175, "RUN2", None),
    ("testWeaponScope weapon_bryar", "run forward", 250, "RUN1", "RUN1"),
]
YAVIN = [
    ("saber single_1", "run forward", 250, "RUN2", "RUN2"),
    ("", "forward", 126, "WALK2", "WALK2"),
    ("saber single_1 single_2", "run forward", 250, "RUN_DUAL", "RUN_DUAL"),
    ("", "run attack forward", 212, "RUN_DUAL", None),
    ("", "back", 126, "WALKBACK_DUAL", "WALKBACK_DUAL"),
    ("saber dual_1", "run forward", 250, "RUN_STAFF", "RUN_STAFF"),
    ("", "run attack forward", 212, "RUN_STAFF", None),
    ("", "run back", 187, "RUNBACK2", "RUNBACK2"),
]


def measure(log, cases, axis):
    segments = log.split("GAIT_SAMPLE ")[1:]
    assert len(segments) == len(cases), len(segments)
    for segment, (setup, keys, speed, legs, torso) in zip(segments, cases):
        rows = re.findall(
            r"testMission: name=player1 [^\n]*origin=\(([^)]+)\).*?testMissionPlayer: name=player1 [^\n]*time=(\d+)"
            r".*?walkable=(\d).*?legsClip=(\S+) torsoClip=(\S+)", segment, re.S)
        assert len(rows) == 7, (keys, rows)
        samples = []
        for a, b in zip(rows[-4:], rows[-3:]):
            delta = float(b[0].split()[axis]) - float(a[0].split()[axis])
            sign = (-1 if axis == 0 else 1) * (-1 if "back" in keys else 1)
            rate = sign * delta * 1000 / (int(b[1]) - int(a[1]))
            samples.append((round(rate, 1), *b[2:]))
        print(setup, keys, samples, flush=True)
        for rate, ground, lower, upper in samples:
            assert ground == "1" and abs(rate - speed) < 0.3, (keys, rate, speed)
            assert lower == "BOTH_" + legs, (keys, lower, legs)
            assert torso is None or upper == "BOTH_" + torso, (keys, upper, torso)


def check_ascent(log):
    for angle in (90, 180):
        segment = log.split(f"PROBE_{angle} ", 1)[1].split("PROBE_", 1)[0]
        origins = re.findall(r"testMission: name=player1 .*?origin=\(\S+ \S+ (.*?)\)", segment)
        assert float(origins[-1]) - float(origins[0]) > 24, angle
        assert set(re.findall(r"legsClip=(\S+)", segment)) == {"BOTH_WALK1"}, angle
        samples = re.findall(r"stepPlacement time=(\d+) target=([-\d.]+) applied=([-\d.]+)", segment)
        changes = [(abs(float(b[1]) - float(a[1])), abs(float(b[2]) - float(a[2])))
                   for a, b in zip(samples, samples[1:]) if 0 < int(b[0]) - int(a[0]) <= 32]
        requested, applied = max(changes)
        assert requested > 4 and applied < requested / 2, (angle, requested, applied)
        print(f"Kejim ascent {angle} degrees, largest terrain correction {requested:.2f}, applied {applied:.2f}")


def idle_commands(academy):
    commands = ["pm_thirdPerson 0", "g_fighting_style 2", "g_saber single_1", "g_saber2 none"]
    if academy:
        commands += ["devmap jk3/yavin1b", "waitMsec 10800", "notarget", "god"]
    else:
        commands += ["devmap jk2/pit", "waitMsec 800", "remove tavion", "saberStyle 2"]
    return commands + [
        "give all", "testWeaponScope weapon_saber", "pm_thirdPerson 0", "waitMsec 6400",
        "echo IDLE_FIRST_PERSON", "testMission player1", "pm_thirdPerson 1",
        "waitMsec 4200", "echo IDLE_BEFORE", "testMission player1",
        "waitMsec 1600", "echo IDLE_PLAYING", "testMission player1",
        "waitMsec 200", "echo IDLE_HELD", "testMission player1",
        "openq4_testInput 370 crouch", "waitMsec 190", "echo IDLE_BREAK", "testMission player1",
        "openq4_testInput 0", "waitMsec 650", "echo IDLE_STANDING", "testMission player1",
        "waitMsec 5000", "echo IDLE_COOLDOWN", "testMission player1",
        "pm_thirdPerson 0", "testWeaponScope weapon_bryar", "waitMsec 5600",
        "echo IDLE_PISTOL", "testMission player1", "pm_thirdPerson 1",
        # waitMsec uses wall time. Sample near the middle of this 7450 ms
        # one-shot and keep the assertion on the actual simulation deadline.
        "waitMsec 8100", "echo IDLE_PISTOL_PLAYING", "testMission player1",
        "waitMsec 7450", "echo IDLE_RECOVERED", "testMission player1", "echo IDLE_DONE"]


def check_idle(log, academy):
    assert "IDLE_DONE" in log and "ERROR:" not in log

    def pose(marker):
        chunk = log.split("IDLE_" + marker, 1)[1]
        match = re.search(r"testMissionAnim: name=player1 .* time=(\d+) start=(-?\d+) end=(-?\d+) "
                          r"legsClip=(\S+) torsoClip=(\S+)", chunk.split("IDLE_", 1)[0])
        assert match, marker
        row = (*map(int, match.groups()[:3]), match[4], match[5])
        print("jk3" if academy else "jk2", marker, *row)
        return row

    first = pose("FIRST_PERSON")
    before = pose("BEFORE")
    playing = pose("PLAYING")
    held = pose("HELD")
    broken = pose("BREAK")
    standing = pose("STANDING")
    cooldown = pose("COOLDOWN")
    pistol = pose("PISTOL")
    second = pose("PISTOL_PLAYING")
    recovered = pose("RECOVERED")
    assert before[0] - first[0] < 5000 and first[3] == before[3] == "BOTH_STAND2"
    assert playing[3] in ("BOTH_STAND2IDLE1", "BOTH_STAND2IDLE2") and held[1:] == playing[1:]
    assert second[3] == "BOTH_STAND1IDLE1" and pistol[3] == "BOTH_STAND1"
    for base, current in ((first, playing), (pistol, second)):
        now, start, end, lower, upper = current
        assert lower == upper and 5000 < start - base[0] <= 5100 and start < now < end, current
        assert end - start == {"BOTH_STAND1IDLE1": 7450, "BOTH_STAND2IDLE1": 7500,
                               "BOTH_STAND2IDLE2": 3700}[lower], current
    assert broken[0] < playing[2] and broken[3] == "BOTH_CROUCH1IDLE" and broken[4] != playing[4]
    # The interrupted clip still contributes its nominal duration before the
    # next five-second quiet interval can start.
    assert standing[3] == cooldown[3] == "BOTH_STAND2" and cooldown[0] > broken[0] + 5000
    assert recovered[0] > second[2] and recovered[3] == "BOTH_STAND1" and recovered[4] != second[4]


def run(q4, academy, render_api="gl", stairs=False, idle=False):
    name = "academy-gait" if academy else "outcast-gait"
    cases = YAVIN if academy else PIT
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1"]
    if academy:
        commands += ["devmap jk3/yavin1b", "waitMsec 10800", "notarget",
                     'spawn func_static name floor_probe angle 0 origin "294 -4843 900" '
                     'mins "-1200 -1200 -10" maxs "1200 1700 0" solid 1']
        position = "294 -4843 990 0 90 0"
    else:
        commands += ["devmap jk2/pit", "waitMsec 800", "remove tavion"]
        position = "740 -1220 36 0 180 0"
    commands += ["give all", "testWeaponScope weapon_saber", "pm_thirdPerson 1", "waitMsec 800"]
    if not academy:
        # The old gait reset placed Kyle 36.25 units above the floor without lateral input.
        commands += ["echo GAIT_DROP", "setviewpos 740 -1220 72 0 180 0", "waitMsec 128",
                     "testMission player1", "waitMsec 600", "testMission player1", "echo GAIT_RECOVERED"]
    for index, (setup, keys, *_) in enumerate(cases):
        commands += ["openq4_testInput 0", setup, f"echo GAIT_SAMPLE {index}", "setviewpos " + position,
                     "waitMsec 1250", "testMission player1", f"openq4_testInput 1050 {keys} 127"]
        commands += ["waitMsec 140", "testMission player1"] * 6
    if stairs:
        name = "kejim-generator-stairs"
        commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                    "devmap jk2/kejim_post", "waitMsec 11500", "god", "notarget", "pm_thirdPerson 1", "ik_debug 1"]
        for angle, start in ((90, "3512 35 -750"), (180, "3440 320 -685")):
            commands += [f"echo PROBE_{angle}", f"setviewpos {start} 18 {angle} 0", "waitMsec 700",
                         "openq4_testInput 1800 forward 127"]
            commands += ["waitMsec 32", "testMission player1", "testMission feet player1"] * 52
            commands += ["openq4_testInput 0", "waitMsec 450"]
    if idle:
        name += "-idle"
        commands = commands[:4] + idle_commands(academy)
    cfg = PROFILE / "jkx/configs" / (name + ".cfg")
    with cfg.open("x", encoding="ascii") as stream:
        stream.write("\n".join(commands + ["quit", ""]))
    try:
        (PROFILE / (name + "-process.log")).unlink(missing_ok=True)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", name,
                         ["+set", "s_noSound", "1", "+exec", "configs/" + cfg.name], 180, visible=True,
                         render_api=render_api)
    finally:
        cfg.unlink(missing_ok=True)
    if idle:
        return check_idle(log, academy)
    if stairs:
        return check_ascent(log)
    if not academy:
        drop = log.split("GAIT_DROP", 1)[1].split("GAIT_RECOVERED", 1)[0]
        poses = re.findall(r"walkable=(\d).*?legsClip=(\S+)", drop, re.S)
        assert len(poses) == 2 and poses[0] == ("0", "BOTH_INAIR1"), poses
        assert poses[1][0] == "1" and not poses[1][1].startswith(("BOTH_LAND", "BOTH_INAIR")), poses
    measure(log, cases, int(academy))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("q4", type=Path)
    parser.add_argument("--title", choices=["jk2", "jk3"])
    parser.add_argument("--render-api", choices=["gl", "vulkan"], default="gl")
    parser.add_argument("--stairs", action="store_true", help="Exercise Kejim Post's generator force-field stairs")
    parser.add_argument("--idle", action="store_true", help="Check campaign idle timing and interruption")
    args = parser.parse_args()
    if args.idle and args.stairs:
        parser.error("--idle and --stairs require separate runs")
    if args.stairs:
        if args.title == "jk3":
            parser.error("--stairs requires Kejim Post")
        sys.exit(run(args.q4, False, args.render_api, stairs=True))
    for title in ("jk2", "jk3"):
        if args.title in (None, title):
            run(args.q4, title == "jk3", args.render_api, idle=args.idle)
