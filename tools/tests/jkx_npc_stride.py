"""Measure forward NPC gait periods from ankle motion in the staged Kejim lane."""
import argparse
from contextlib import ExitStack
from pathlib import Path
import re
import statistics

from jkx_player_gait import PROFILE, ROOT, RUNTIME, native_run


def trial(model, walk, lit):
    goal = "walkgoal" if walk else "rungoal"
    yield f"echo STRIDECASE_{model}_{goal}_{lit}"
    yield (f'spawn {model} name probe origin "1712 -1780 -62" angle 270 '
           'look_for_enemies 0 spawnflags 32 behavior bs_cinematic team 0')
    yield "waitMsec 100"
    for field, value in (("BEHAVIOR_STATE", 7), ("LOOK_FOR_ENEMIES", 0), ("CROUCHED", 0),
                         ("WALKING" if walk else "RUNNING", 1), ("SABERACTIVE", int(lit))):
        yield f"""script '$probe.jkxSetActor("SET_{field}", {value})'"""
    yield "waitMsec 200"
    yield f"""script '$probe.jkxStartNavGoal("{goal}")'"""
    for _ in range(255):
        yield "wait 1"
        yield "testMission probe"
        yield "testMission feet probe"
    yield "remove probe"
    yield "waitMsec 200"


def measure(log, clip, speed, period):
    blends = re.findall(r"gaitBlend actor=probe time=(\d+) legs=(\S+) weight=(\S+) torso=(\S+) weight=(\S+)", log)
    assert len(blends) == 255, len(blends)
    # Saber ignition can still own the initial idle blend. Check from the
    # actual gait entry and reject any idle tick before movement finishes.
    entry = next(i for i, row in enumerate(blends) if row[1] == clip)
    assert entry <= 11 and all(row[1] == "idle" for row in blends[:entry])
    stop = next(i for i, row in enumerate(blends) if i > entry and row[1] == "idle")
    for start, expected in ((entry, clip), (stop, "idle")):
        # Native CycleAnim and SyncAnimChannels start one millisecond apart.
        # Sample the ramp and first fully blended frame at a fixed 16 ms tick.
        assert start + 8 <= len(blends)
        for time, legs, lw, torso, tw in blends[start:start + 8]:
            elapsed = int(time) - int(blends[start][0])
            assert legs == torso == expected, (legs, torso, expected)
            for weight, offset in ((lw, 1), (tw, 2)):
                assert abs(float(weight) - min(1, (elapsed + offset) / 100)) < .002, (expected, elapsed, weight)
    assert all(row[1] == row[3] == clip for row in blends[entry:stop])
    assert all(row[1] == row[3] == "idle" for row in blends[stop:])
    # Remove actor translation. A repeating interval minimizes the difference
    # between the same foot's forward positions one cycle apart.
    rows = []
    for frame in log.split("testMission: name=probe ")[1:]:
        foot = re.search(r"footPlacement actor=probe side=1 gait=(\S+).*?foot=\(\S+ (\S+)", frame)
        if foot and foot[1] == clip:
            rows.append((int(re.search(r" time=(\d+)", frame)[1]),
                         float(re.search(r"origin=\(\S+ (\S+)", frame)[1]), float(foot[2])))
    rows = rows[15:-5]
    assert len(rows) > 90, (clip, len(rows))
    positions = [f - y for _, y, f in rows]
    assert max(positions) - min(positions) > 5

    def error(lag):
        return statistics.mean(abs(a - b) for a, b in zip(positions, positions[lag:]))

    lag = min(range(round(period * .65 / 16), round(period * 1.35 / 16)), key=error)
    elapsed = rows[-1][0] - rows[0][0]
    actual = 1000 * (rows[0][1] - rows[-1][1]) / elapsed
    measured = rows[lag][0] - rows[0][0]
    print(log.splitlines()[0], clip, round(actual, 1), "units/s", measured, "ms")
    assert abs(actual - speed) < 1 and abs(measured - period) < 20


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("q4", type=Path)
    args = parser.parse_args()
    cases = []
    for model, suffix, run_ms, walk_ms in (
            ("luke", "1", 650, 1300), ("tavion", "2", 650, 1200),
            ("academy_luke", "1", 867, 1182), ("academy_tavion", "1", 867, 1182),
            ("academy_luke", "2", 867, 1091), ("academy_tavion", "2", 867, 1091),
            ("academy_reborn_dual", "_DUAL", 867, 1273), ("academy_reborn_staff", "_STAFF", 875, 1273)):
        for walk in (False, True):
            clip = ("BOTH_WALK" if walk else "BOTH_RUN") + suffix
            cases.append((model, walk, suffix != "1", clip, 55 if walk else 200, walk_ms if walk else run_ms))
    unscaled = len(cases)
    # Both Luke rigs carry a 26-frame, 40 Hz RUN1. Only Academy scales its
    # stride to the resulting speed. Turning that off must preserve travel.
    for model in ("luke", "academy_luke"):
        cases.append((model, False, False, "BOTH_RUN1", 200, 650))
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "g_autoSkipCinematics 1",
                "devmap jk2/kejim_post", "waitMsec 6500", "notarget", "god", "remove q3_stormtrooper_349",
                "remove q3_jan_347", "setviewpos 1560 -1850 30 0 310 0",
                'spawn func_static name finish navgoal_name rungoal solid 0 origin "1712 -2390 -64"',
                'spawn func_static name nearend navgoal_name walkgoal solid 0 origin "1712 -1970 -64"',
                "waitMsec 500"]
    with ExitStack() as stack:
        def config(name, lines):
            path = PROFILE / "jkx/configs" / (name + ".cfg")
            with path.open("x", encoding="ascii") as stream:
                stack.callback(path.unlink)
                stream.write("\n".join(lines) + "\n")
            return "configs/" + path.name
        for i, case in enumerate(cases):
            if i == unscaled:
                commands.append("g_noFootSlide 0")
            commands.append("exec " + config(f"gaitcase{i}", trial(*case[:3])))
        cfg = config("gaitlane", commands + ["reset g_noFootSlide", "quit"])
        (PROFILE / "gaitlane-process.log").unlink(missing_ok=True)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, args.q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", "gaitlane",
                         ["+set", "com_skipLoadingContinue", "1", "+set", "com_loadingContinueAutoAdvance", "1",
                          "+set", "in_mouse", "0", "+set", "in_joystick", "0",
                          "+set", "s_noSound", "1", "+set", "com_fixedTic", "1", "+exec", cfg], 480,
                         visible=True, render_api="vulkan")
    for case, segment in zip(cases, log.split("STRIDECASE_")[1:], strict=True):
        measure(segment, *case[3:])
