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


def run(q4, academy):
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
        position = "740 -1220 72 0 180 0"
    commands += ["give all", "testWeaponScope weapon_saber", "pm_thirdPerson 1", "waitMsec 800"]
    for index, (setup, keys, *_) in enumerate(cases):
        commands += ["openq4_testInput 0", setup, f"echo GAIT_SAMPLE {index}", "setviewpos " + position,
                     "waitMsec 1250", "testMission player1", f"openq4_testInput 1050 {keys} 127"]
        commands += ["waitMsec 140", "testMission player1"] * 6
    cfg = PROFILE / "jkx/configs" / (name + ".cfg")
    with cfg.open("x", encoding="ascii") as stream:
        stream.write("\n".join(commands + ["quit", ""]))
    try:
        (PROFILE / (name + "-process.log")).unlink(missing_ok=True)
        log = native_run(RUNTIME / "openQ4-client_x64.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", name,
                         ["+set", "s_noSound", "1", "+exec", "configs/" + cfg.name], 180, visible=True)
    finally:
        cfg.unlink(missing_ok=True)
    measure(log, cases, int(academy))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("q4", type=Path)
    parser.add_argument("--title", choices=["jk2", "jk3"])
    args = parser.parse_args()
    for title in ("jk2", "jk3"):
        if args.title in (None, title):
            run(args.q4, title == "jk3")
