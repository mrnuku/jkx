# Copyright (C) 2026 JKX
"""Resume both Academy Kyle grapples across save/load with active saber controllers."""
import argparse
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run


SCRIPT = """
void prepareGrapple() {
    entity kyle = sys.getEntity("boss");
    $player1.setOrigin('304 -4843 470');
    $player1.setViewAngles('0 90 0');
    $player1.setKey("saber_active", "1");
    kyle.setKey("saber_active", "1");
    $player1.setKey("force_sight_level", "3");
    $player1.setKey("forcePower", "100");
}
void sampleGrapple() {
    sys.println("GRAB_FACING " + $player1.getViewAngles());
    if ($player1.getFloatKey("force_sight_until") || !$player1.getFloatKey("saber_active")) {
        sys.println("GRAB_INPUT_ESCAPED");
    }
}
"""


def commands(script, label):
    result = ["developer 1", "d_weapon 2", "g_debugWeapon 1", "com_showFPS 1", "com_showLightCount 1",
              "com_skipLoadingContinue 1", "com_skipModVideos 1", "d_saberBattleLog 1",
              "devmap jk3/yavin1b", "waitMsec 10000", "notarget",
              'spawn academy_kyle_boss name boss team 0 origin "304 -4797 470" angle 270 neverDormant 1',
              "waitMsec 500", f"testMission call prepareGrapple configs/{script.name}", "wait 4",
              f"saveGame {label}_base", "wait 12"]
    for move in (1, 3):
        if move == 3:
            result += [f"loadGame {label}_base", "wait 12", "testMission call prepareGrapple", "wait 4"]
        result += [f"echo GRAB_BEGIN_{move}", f"testHitMaterials boss kyleGrab player1 {move}", "wait 3",
                   "testMission boss", "testMission player1", f"saveGame {label}_{move}", "wait 12",
                   f"loadGame {label}_{move}", "wait 8", "echo GRAB_RESUME",
                   "testHitMaterials boss staffKnockdown", "testHitMaterials player1 staffKnockdown",
                   "testMission call sampleGrapple", "wait 3", "force_sight",
                   "openq4_testInput 600 yaw 180 pitch 90 attack jump forward 127 impulse 2", "wait 12",
                   "testMission call sampleGrapple", "wait 3", "openq4_testInput 0", "wait 4",
                   "testMission boss", "testMission player1", "waitMsec 8000",
                   "testMission player1", f"echo GRAB_DONE_{move}"]
    return result + ["quit"]


def verify(log, move):
    part = log.split(f"GRAB_BEGIN_{move}")[-1].split(f"GRAB_DONE_{move}")[0]
    if f"GRAB_DONE_{move}" not in log or "TEST_KYLE_GRAB entered=1" not in part:
        raise RuntimeError(f"No restored Kyle PA_{move} grapple")
    initial, resumed = part.split("GRAB_RESUME")
    saved = f"Saved 'jk3_grab_restore_{move}'"
    if initial.count("Game Map Init SaveGame") != 1 or saved not in initial.split("Game Map Init SaveGame")[0]:
        raise RuntimeError(f"Expected a mid-grapple save followed by restore for PA_{move}")
    facing = re.findall(r"GRAB_FACING ([-\d.]+) ([-\d.]+) ", resumed)
    if (len(facing) != 2 or any(abs(float(a) - float(b)) > 0.02 for a, b in zip(*facing))
            or "GRAB_INPUT_ESCAPED" in resumed or "JKX_SABER_TOGGLE active=0" in resumed):
        raise RuntimeError(f"Academy victim input interrupted PA_{move}: {facing}")
    for actor, role in (("boss", "KYLE"), ("player1", "PLAYER")):
        clip = f"BOTH_{role}_PA_{move}"
        pattern = rf"testMissionAnim: name={actor} .* start=(\d+) end=(\d+) legsClip={clip} torsoClip={clip}\b"
        before = re.findall(pattern, initial)
        after = re.findall(pattern, resumed)
        if len(before) != 1 or after != before or f"TEST_STAFF_KNOCKDOWN actor={actor} paired=1" not in resumed:
            raise RuntimeError(f"{clip} timing/ownership changed across reload or staff hits: {before}, {after}")
    # PA_1 starts inside beat zero. PA_3 has a wind-up before its first strike.
    beats = re.findall(r"JEDI_GRAB_BEAT t=(\d+) victim=player1 index=(\d+) remaining=(\d+) damage=(\d+)", part)
    if [int(row[1]) for row in beats] != [0, 1, 2] or ("JEDI_GRAB_BEAT" in initial) != (move == 1):
        raise RuntimeError(f"Missing, repeated or mistimed grapple damage for PA_{move}: {beats}")
    windows = (3150, 1150, 100) if move == 1 else (3800, 3100, 1650)
    for (time, index, remaining, damage), end in zip(beats, windows, strict=True):
        if not (end - 100 < int(remaining) <= end and int(damage) > 0):
            raise RuntimeError(f"Invalid damage window {time} {index} {remaining} {damage}")
    release = "BOTH_KNOCKDOWN2" if move == 1 else "BOTH_PLAYER_PA_3_FLY"
    if re.findall(r"JEDI_GRAB_END t=\d+ victim=player1 release=(\w+)", resumed) != [release]:
        raise RuntimeError(f"Expected one {release} handoff")
    print("Kyle", move, "damage windows", beats, "release", release)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    label = "jk3_grab_restore"
    cfg = PROFILE / "jkx/configs" / (label + ".cfg")
    script = cfg.with_suffix(".script")
    args = parser.parse_args()
    cfg.parent.mkdir(parents=True, exist_ok=True)
    with script.open("x", encoding="ascii") as output:
        output.write(SCRIPT)
    try:
        with cfg.open("x", encoding="ascii") as output:
            output.write("\n".join(commands(script, label)) + "\n")
        try:
            (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
            log = native_run(RUNTIME / "jkx.exe", RUNTIME, args.q4.resolve(strict=True),
                             PROFILE, ROOT / ".tmp/jkx/runtime-cache", label, ["+exec", "configs/" + cfg.name],
                             420, visible=True, render_api="vulkan")
        finally:
            cfg.unlink(missing_ok=True)
    finally:
        script.unlink(missing_ok=True)
    print(PROFILE / f"jkx/logs/{label}.log")
    if "ERROR:" in log:
        raise RuntimeError("Engine error during grapple test")
    for move in (1, 3):
        verify(log, move)


if __name__ == "__main__":
    main()
