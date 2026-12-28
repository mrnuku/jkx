# Copyright (C) 2026 JKX
"""Measure forward NPC gait periods from ankle motion in the staged Kejim lane."""
import argparse
from contextlib import ExitStack
from pathlib import Path
import re
import statistics
from uuid import uuid4

from jkx_player_gait import PROFILE, ROOT, RUNTIME, native_run


# Allow for the travel lost during 84 half-speed ticks, then sample the
# return to idle. The crouch command and clearance windows stay fixed.
CONTACT_TICKS = 255 + (132 - 48) // 2


def program():
    # The save system recompiles named source files. A console fragment
    # registers a virtual "console" source which cannot be opened on load.
    for gait in ("walk", "run"):
        yield f'void stride_{gait}() {{ entity actor = sys.getEntity("probe"); actor.jkxStartNavGoal("{gait}goal"); }}'
    for field in ("BEHAVIOR_STATE", "LOOK_FOR_ENEMIES", "CROUCHED", "WALKING", "RUNNING", "SABERACTIVE"):
        values = (7,) if field == "BEHAVIOR_STATE" else (0, 1)
        for value in values:
            yield (f'void stride_{field}_{value}() {{ entity actor = sys.getEntity("probe"); '
                   f'actor.jkxSetActor("SET_{field}", {value}); }}')


def trial(model, walk, lit, contacts=False, slot=None):
    gait = "walk" if walk else "run"
    yield f"echo STRIDECASE_{model}_{gait}goal_{lit}"
    yield (f'spawn {model} name probe origin "1712 -1780 -62" angle 270 '
           'look_for_enemies 0 spawnflags 32 behavior bs_cinematic team 0')
    yield "waitMsec 100"
    for field, value in (("BEHAVIOR_STATE", 7), ("LOOK_FOR_ENEMIES", 0), ("CROUCHED", 0),
                         ("WALKING" if walk else "RUNNING", 1), ("SABERACTIVE", int(lit))):
        yield f"testMission call stride_{field}_{value} configs/gaitlane.script"
    yield "waitMsec 200"
    if slot:
        # Force the actor and its rig cache to come from the restored world.
        yield f"saveGame {slot}"
        yield "wait 15"
        yield "remove probe"
        yield "wait 4"
        yield f"loadGame {slot}"
        yield "wait 20"
    yield f"testMission call stride_{gait}"
    # Cmd_TestMission queues the script thread with DelayedStart(0).
    # Begin sampling once the navigation command has actually been issued.
    yield "wait 1"
    for tick in range(CONTACT_TICKS if contacts else 255):
        if contacts and tick in (48, 132):
            yield f"testMission call stride_CROUCHED_{int(tick == 48)}"
        yield "wait 1"
        yield "testMission probe"
        yield "testMission feet probe"
    yield "remove probe"
    yield "waitMsec 200"


def low_stance_travel(samples):
    """Measure one 64 ms window per complete low pass along the lane's -Y axis."""
    low = min(p[3] for p in samples) + 1.5
    travel = []
    start = None
    for i, point in enumerate(samples):
        if not i or point[0] - samples[i - 1][0] != 16:
            start = None
            continue
        if point[3] <= low:
            if samples[i - 1][3] > low:
                start = i
        elif start is not None:
            # Center on the lowest supported pose. Do not shift the
            # measurement to rescue truncated or very short contacts.
            center = min(range(start, i), key=lambda j: samples[j][3])
            if start <= center - 2 and center + 2 < i:
                travel.append(samples[center - 2][2] - samples[center + 2][2])
            start = None
    return travel


def transition_clearance(log, entry, stop):
    frames = log.split("gaitBlend actor=probe ")[1:]
    for name, start in (("start", entry), ("stop", stop)):
        # ModelTrace may miss the boot even when the ankle has support.
        # A miss prints gap=0, which cannot count as a clearance sample.
        gaps = [float(gap) for frame in frames[start:start + 8]
                for gap in re.findall(r"footPlacement actor=probe .*?support=1 skin=1 gap=(\S+)", frame)]
        minimum = f"{min(gaps):.2f}" if gaps else "unresolved"
        print(f"  {name} blend: {len(gaps)} mesh samples, minimum clearance {minimum}")


def stance_windows(frames):
    """Report low-ankle travel separately from measured boot penetration.

    A testMission joint can be valid even when ModelTrace misses the mesh.
    Reject incomplete windows at either end of the stable clip or a gap.
    """
    for side in (1, 2):
        samples = []
        for stamp, frame in frames:
            foot = re.search(rf"footPlacement actor=probe side={side} .*?foot=\((\S+) (\S+) (\S+)\) "
                             r"floor=(\S+) support=1 skin=(\d) gap=(\S+)", frame)
            if foot:
                x, y, z, floor, skin, gap = map(float, foot.groups())
                samples.append((stamp, x, y, z - floor, gap if skin else None))
        if not samples:
            print(f"  side {side}: no support samples")
            continue
        centered = low_stance_travel(samples)
        drift = f"{statistics.median(centered):.2f}" if centered else "unresolved"
        print(f"  side {side}: {len(centered)} centered 64 ms windows, median forward travel {drift}")
        # The lowest quarter of supported poses is a kinematic proxy, not a
        # contact flag. Keep the actual surface clearance independent.
        low = statistics.quantiles([p[3] for p in samples], n=4, method="inclusive")[0] if len(samples) > 1 else samples[0][3]
        travel = []
        gaps = []
        start = None
        for i, point in enumerate(samples):
            if point[3] <= low and point[4] is not None:
                gaps.append(point[4])
            if not i or point[0] - samples[i - 1][0] != 16:
                start = None
                continue
            if point[3] <= low:
                if samples[i - 1][3] > low:
                    start = i
            elif start is not None:
                window = samples[start:i]
                if len(window) >= 2:
                    travel.append(max(p[2] for p in window) - min(p[2] for p in window))
                start = None
        median = f"{statistics.median(travel):.2f}" if travel else "unresolved"
        clearance = f"{min(gaps):.2f}" if gaps else "unresolved"
        print(f"  side {side}: {len(travel)} low windows, median forward span {median}, "
              f"{len(gaps)} mesh samples, minimum clearance {clearance}")


def measure(log, clip, speed, period, contacts=False):
    if contacts:
        frames = log.split("gaitBlend actor=probe ")[1:]
        assert len(frames) == CONTACT_TICKS, len(frames)
        poses = [re.search(r"legs=(\S+)", frame)[1] for frame in frames]
        assert clip in poses[:48] and clip in poses[132:] and poses[-1] == "idle", poses
        assert all(pose in ("BOTH_CROUCH1WALK", "crouch_walk") for pose in poses[56:132]), poses[48:132]
        assert "JKX_CROUCH_ANIMATION_UNAVAILABLE" not in log
        print(log.splitlines()[0])
        stance_windows([(int(frame.split()[0].split("=")[1]), frame) for frame in frames])
        stop = poses.index("idle", 132)
        for side in (1, 2):
            for name, window in (("approach", frames[:48]), ("entry", frames[48:56]),
                                 ("crouch", frames[56:132]), ("exit", frames[132:140]),
                                 ("walk", frames[140:stop]), ("stop", frames[stop:stop + 8]),
                                 ("idle", frames[stop + 8:])):
                gaps = [float(gap) for frame in window for gap in re.findall(
                    rf"footPlacement actor=probe side={side} .*?support=1 skin=1 gap=(\S+)", frame)]
                assert gaps and min(gaps) >= 0, (name, side, gaps)
                print(f"  {name} side {side}: {len(gaps)}/{len(window)} valid, minimum {min(gaps):.4f}")
        return
    blends = re.findall(r"gaitBlend actor=probe time=(\d+) legs=(\S+) weight=(\S+) torso=(\S+) weight=(\S+)", log)
    assert len(blends) == 255, len(blends)
    for side in (1, 2):
        gaps = [float(gap) for gap in re.findall(
            rf"footPlacement actor=probe side={side} .*?support=1 skin=1 gap=(\S+)", log)]
        assert len(gaps) == len(blends) and min(gaps) >= 0, (clip, side, len(gaps), min(gaps, default=None))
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
                         float(re.search(r"origin=\(\S+ (\S+)", frame)[1]), float(foot[2]), frame))
    rows = rows[15:-5]
    # Outcast ClientAlterSpeed brakes inside SLOWDOWN_DIST. Measure
    # cruising speed before this boundary and verify the approach separately.
    if speed >= 80 and log.startswith(("luke_", "tavion_")):
        destination = float(re.search(
            r"testMissionSteering: actor=probe command=4 destination=\(\S+ (\S+)", rows[0][3])[1])
        brake = next(i for i, row in enumerate(rows) if abs(row[1] - destination) < 128)
        duration = rows[-1][0] - rows[brake][0]
        approach = 1000 * (rows[brake][1] - rows[-1][1]) / duration
        assert 0 < approach < speed, approach
        print(f"  Outcast approach: {approach:.1f} units/s inside 128 units")
        rows = rows[:brake]
    assert len(rows) > 90, (clip, len(rows))
    positions = [f - y for _, y, f, _ in rows]
    assert max(positions) - min(positions) > 5

    def error(lag):
        return statistics.mean(abs(a - b) for a, b in zip(positions, positions[lag:]))

    lag = min(range(round(period * .65 / 16), round(period * 1.35 / 16)), key=error)
    elapsed = rows[-1][0] - rows[0][0]
    actual = 1000 * (rows[0][1] - rows[-1][1]) / elapsed
    measured = rows[lag][0] - rows[0][0]
    print(log.splitlines()[0], clip, round(actual, 1), "units/s", measured, "ms")
    transition_clearance(log, entry, stop)
    stance_windows([(row[0], row[3]) for row in rows])
    assert abs(actual - speed) < 1 and abs(measured - period) < 20


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("q4", type=Path, nargs="?")
    parser.add_argument("--replay", type=Path, help="measure a saved gaitlane.log without running the game")
    parser.add_argument("--contacts", action="store_true", help="probe crouch entry, support and recovery")
    parser.add_argument("--restore", action="store_true", help="restore each probe before starting scripted travel")
    args = parser.parse_args()
    if args.restore and not args.contacts:
        parser.error("--restore requires --contacts")
    if not args.replay and not args.q4:
        parser.error("supply the game path or --replay LOG")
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
    if args.contacts:
        cases = [case for case in cases if case[1] and case[0] in ("luke", "academy_luke", "academy_reborn_staff")]
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "g_autoSkipCinematics 1",
                "devmap jk2/kejim_post", "waitMsec 6500", "notarget", "god", "remove q3_stormtrooper_349",
                "remove q3_jan_347", "setviewpos 1560 -1850 30 0 310 0",
                'spawn func_static name finish navgoal_name rungoal solid 0 origin "1712 -2390 -64"',
                'spawn func_static name nearend navgoal_name walkgoal solid 0 origin "1712 -1970 -64"',
                "waitMsec 500"]
    if args.replay:
        log = args.replay.read_text(encoding="utf-8", errors="replace")
        segments = log.split("STRIDECASE_")[1:]
        if len(segments) == unscaled:
            print("Historical trace without the two g_noFootSlide 0 cases")
            cases = cases[:unscaled]
        for case, segment in zip(cases, segments, strict=True):
            model, walk, lit = case[:3]
            expected = f"{model}_{'walkgoal' if walk else 'rungoal'}_{lit}"
            assert segment.splitlines()[0].strip() == expected, expected
            if args.restore:
                assert segment.count("Game Map Init SaveGame") == 1, expected
            measure(segment, *case[3:], contacts=args.contacts)
        raise SystemExit(0)
    with ExitStack() as stack:
        script = PROFILE / "jkx/configs/gaitlane.script"
        with script.open("x", encoding="ascii") as output:
            stack.callback(script.unlink)
            output.write("\n".join(program()) + "\n")

        def config(name, lines):
            path = PROFILE / "jkx/configs" / (name + ".cfg")
            with path.open("x", encoding="ascii") as stream:
                stack.callback(path.unlink)
                stream.write("\n".join(lines) + "\n")
            return "configs/" + path.name
        for i, case in enumerate(cases):
            if i == unscaled:
                commands.append("g_noFootSlide 0")
            slot = None
            if args.restore:
                slot = "gait_" + uuid4().hex[:12]
                for ext in ("save", "txt", "jpg"):
                    path = PROFILE / "jkx/savegames" / f"{slot}.{ext}"
                    if path.exists() or path.is_symlink():
                        raise FileExistsError(path)
                    stack.callback(path.unlink, missing_ok=True)
            commands.append("exec " + config(f"gaitcase{i}", trial(*case[:3], contacts=args.contacts, slot=slot)))
        cfg = config("gaitlane", commands + ["reset g_noFootSlide", "quit"])
        (PROFILE / "gaitlane-process.log").unlink(missing_ok=True)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, args.q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", "gaitlane",
                         ["+set", "com_skipLoadingContinue", "1", "+set", "com_loadingContinueAutoAdvance", "1",
                          "+set", "in_mouse", "0", "+set", "in_joystick", "0",
                          "+set", "r_borderless", "0", "+set", "r_borderlessDefaultMigrated", "1",
                          "+set", "s_noSound", "1", "+set", "com_fixedTic", "1", "+exec", cfg], 900 if args.restore else 480,
                         visible=True, render_api="vulkan")
    for case, segment in zip(cases, log.split("STRIDECASE_")[1:], strict=True):
        if args.restore:
            assert segment.count("Game Map Init SaveGame") == 1, case
        measure(segment, *case[3:], contacts=args.contacts)
