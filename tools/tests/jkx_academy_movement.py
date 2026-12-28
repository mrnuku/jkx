# Copyright (C) 2026 JKX
"""Probe JK3SP movement with real commands and temporary collision fixtures on Yavin1b."""
import argparse
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run
from jkx_characters import inventory


def water_lane():
    # The river below the starting rocks also has open surfaces. Those can
    # play a frame-command splash without crossing a closed liquid volume.
    # Use the existing elevated floor with three adjoining native clips.
    setup = ["void waterLane() {"]
    for name, start, end, depth in (("ankle", -4750, -4470, 4), ("knee", -4480, -4220, 14), ("deep", -4230, -3940, 100)):
        setup += [
            f'    sys.setSpawnArg("name", "probe_{name}");',
            f'    sys.setSpawnArg("origin", "294 {start} 900");',
            '    sys.setSpawnArg("mins", "-90 0 -12");',
            f'    sys.setSpawnArg("maxs", "90 {end - start} {depth}");',
            '    sys.setSpawnArg("solid", "1");',
            f'    entity {name} = sys.spawn("func_static");',
            f'    {name}.setContents(4);',  # CONTENTS_WATER
        ]
    return "\n".join(setup + ["}", ""])


def check_water(segment, muted):
    transitions = re.findall(r"liquid: level (\d+) -> (\d+)", segment)
    assert transitions == [("0", "1"), ("1", "3"), ("3", "0")], transitions
    # Use the movement emitter to exclude unrelated actors in the live map.
    starts = re.findall(r"StartSound\((\d+):\d+\): jk3/(movement/watr_\w+|steps/water_\w+):", segment)
    emitters = [actor for actor, cue in starts if cue == "movement/watr_in"]
    assert len(emitters) == 1, starts
    cues = [cue.split("/")[1] for actor, cue in starts if actor == emitters[0]]
    # A direct head-to-dry crossing plays both the surface exit and the
    # campaign's normal-air head exit. No quick gasp is expected.
    assert [cue for cue in cues if cue.startswith("watr_")] == ["watr_in", "watr_un", "watr_out", "watr_out"], cues
    steps = [cue for cue in cues if cue.startswith("water_")]
    if muted:
        assert not steps and not re.search(r"JKX_STEP .*actor=player1\b", segment), cues
        print("quiet_water", transitions, cues)
        return
    assert re.fullmatch(r"(?:water_run ){2,}(?:water_walk ){2,}(?:water_wade_0 )+", "".join(s + " " for s in steps)), steps
    assert not re.search(r"JKX_STEP .*cue=water_.*actor=player1\b", segment), "duplicate animated water contact"
    print("water", transitions, cues)


def run(q4, selected):
    label = "academy-movement"
    game = PROFILE / "jkx"
    commands = ["com_showFPS 1", "com_showLightCount 1", "developer 1", "d_animation 3", "d_physics 2", "com_skipLoadingContinue 1",
                "g_fighting_style 2", "g_saber single_1", "g_saber2 none",
                "devmap jk3/yavin1b", "waitMsec 9500", "god", "notarget", "pm_thirdPerson 1",
                'spawn func_static name floor_probe angle 0 origin "294 -4843 900" mins "-1200 -1200 -10" maxs "1200 1700 0" solid 1']
    setup = """void prepareMove() {
    $player1.setOrigin('294 -4843 902');
    $player1.setLinearVelocity('0 0 0');
    $player1.setViewAngles('0 90 0');
    $player1.setKey("force_jump_level", "3");
    $player1.setKey("force_speed_level", "3");
    $player1.setKey("force_speed_until", "0");
    $player1.setKey("forcePower", "100");
    $player1.setKey("force_regen_at", "9999999");
}
"""
    cases = {}

    for rank in range(4):
        setup += f'void rank{rank}() {{ $player1.setKey("force_jump_level", "{rank}"); }}\n'
    setup += 'void blockRoll() { $player1.setKey("no_rolls", "1"); }\n'
    setup += 'void allowRoll() { $player1.setKey("no_rolls", "0"); }\n'

    setup += 'void lowPower() { $player1.setKey("forcePower", "3"); }\n'

    def case(name, steps, clip, wall=None):
        if selected and name not in selected:
            return
        cases[name] = clip
        commands.extend([f"echo START_{name}", "openq4_testInput 0", "testMission call prepareMove"])
        # Select the actual hilt so a previous staff run cannot change the requested move.
        if name in ("cart", "aerial", "staff_left", "staff_right"):
            commands.extend(["saber dual_1" if name.startswith("staff_") else "saber single_1", "waitMsec 800"])
        if wall == "edge":
            commands.append('spawn func_static name probe_wall angle 0 origin "294 -4732 980" mins "-300 -8 -300" maxs "300 300 40" solid 1')
        elif wall == "front":
            commands.append('spawn func_static name probe_wall angle 0 origin "294 -4732 980" mins "-300 -8 -300" maxs "300 8 500" solid 1')
        elif wall:
            origin = {"left": "262 -4843", "right": "326 -4843", "forward": "294 -4811", "back": "294 -4875"}[wall]
            x, y = (8, 300) if wall in ("left", "right") else (300, 8)
            commands.append(f'spawn func_static name probe_wall angle 0 origin "{origin} 980" '
                            f'mins "-{x} -{y} -300" maxs "{x} {y} 500" solid 1')
        commands.extend(["waitMsec 500", "testMission player1"])
        if name == "pad":
            # The airborne pad must take over a held rank-one jump before its 96-unit cap.
            commands.extend(["testMission call rank1", "wait 3",
                             'spawn func_static spawnclass rvJumpPad name probe_pad origin "294 -4843 984" '
                             'angle 0 mins "-40 -40 -8" maxs "40 40 8" uniform "160 0 640" '
                             'playerOnly 1 start_on 1', "wait 3", "testMission player1"])
        if name.startswith("rank"):
            commands.extend([f"testMission call {name}", "wait 3", "testMission player1"])
        if name == "low_wall":
            commands.extend(["testMission call lowPower", "wait 3", "testMission player1"])
        if name == "no_roll":
            commands.extend(["testMission call blockRoll", "wait 3"])
        for duration, buttons in steps:
            # The first crouch sample can arrive a full 256 ms later. A late
            # console sample must still see the held input before the explicit release.
            slack = 300 if name == "no_roll" and "crouch" in buttons else 25
            commands.append(f"openq4_testInput {duration + slack} {buttons}")
            if name == "vertical" and buttons.startswith("jump"):
                # Sample the start before the held command expires on a late console tick.
                commands.extend(["waitMsec 80", "testMission player1"])
                duration -= 80
            commands.extend([f"waitMsec {duration}", "testMission player1"])
        if name == "lost":
            commands.extend(["remove probe_wall", "waitMsec 90", "echo CONTACT_LOST", "testMission player1"])
            wall = None
        if name in ("duck", "duck_jump"):
            commands.extend(['spawn func_static name ceiling_probe angle 0 origin "294 -4843 950" mins "-120 -120 0" maxs "120 120 12" solid 1',
                             "openq4_testInput 0", "waitMsec 320", "echo DUCK_CLEARANCE", "testMission player1"])
            if name == "duck_jump":
                commands.extend(["echo LOW_JUMP", "openq4_testInput 200 jump"])
                for _ in range(12):
                    commands.extend(["wait 1", "testMission player1"])
                commands.extend(["openq4_testInput 0", "waitMsec 420", "echo LOW_END", "testMission player1"])
            commands.append("remove ceiling_probe")
        commands.append("openq4_testInput 0")
        if name == "reload":
            commands.extend(["saveGame academy_rebound", "waitMsec 1600", "loadGame academy_rebound",
                             "wait 1", "echo RESUME_REBOUND", "testMission player1"])
        for _ in range(32 if name in ("speed", "leap_attack", "staff_left", "staff_right") else 19):
            commands.extend(["waitMsec 125", "testMission player1"])
        if name.startswith("staff_"):
            commands.extend(["saber single_1", "waitMsec 800"])
        if name == "no_roll":
            commands.extend(["testMission call allowRoll", "wait 3"])
        if name == "pad":
            commands.extend(["remove probe_pad", "echo AFTER_PAD", "openq4_testInput 600 jump",
                             "waitMsec 420", "testMission player1", "openq4_testInput 0",
                             "waitMsec 1200", "testMission player1"])
        if wall:
            commands.append("remove probe_wall")
        commands.append(f"echo DONE_{name}")

    for rank in range(4):
        case(f"rank{rank}", [(90, "jump")] * 18, "BOTH_JUMP1")
    case("no_roll", [(350, "run forward 127"), (150, "run forward 127 crouch")], "BOTH_CROUCH1WALK")
    case("pad", [(420, "jump")], "BOTH_JUMP1")
    case("late", [(60, "jump"), (300, "jump left 127")], "BOTH_FLIP_L")
    case("run", [(350, "run forward 127"), (150, "run forward 127 crouch")], "BOTH_ROLL_F")
    case("duck", [(180, "crouch")], "BOTH_CROUCH1IDLE")
    if selected and "duck_jump" in selected:
        case("duck_jump", [(180, "crouch")], "BOTH_JUMP1")
    case("cart", [(160, "jump attack left 127")], "BOTH_CARTWHEEL_LEFT")
    case("aerial", [(160, "jump attack right 127")], "BOTH_ARIAL_RIGHT")
    case("staff_left", [(160, "jump attack left 127")], "BOTH_BUTTERFLY_LEFT")
    case("staff_right", [(160, "jump attack right 127")], "BOTH_BUTTERFLY_RIGHT")
    case("back", [(160, "jump back 127")], "BOTH_FLIP_BACK")
    case("side", [(200, "jump right 127 forward 127")], "BOTH_WALL_RUN_RIGHT", "right")
    case("low_wall", [(200, "jump right 127 forward 127")], "BOTH_WALL_RUN_RIGHT", "right")
    case("vertical", [(350, "run forward 127"), (180, "jump forward 127 run")], "BOTH_FORCEWALLRUNFLIP_START", "front")
    case("edge", [(350, "run forward 127"), (180, "jump forward 127 run"), (330, "forward 127 run")],
         "BOTH_FORCEWALLRUNFLIP_ALT", "edge")
    case("lost", [(185, "jump"), (110, ""), (110, "jump right 127")], "BOTH_FORCEWALLREBOUND_RIGHT", "right")
    case("rebound", [(185, "jump"), (110, ""), (145, "jump right 127")], "BOTH_FORCEWALLREBOUND_RIGHT", "right")
    for direction in ("left", "forward", "back"):
        case("rebound_" + direction, [(185, "jump"), (110, ""), (145, "jump " + direction + " 127")],
             "BOTH_FORCEWALLREBOUND_" + direction.upper(), direction)
    case("dismount", [(150, "jump forward 127 left 127"), (320, "forward 127"), (130, "jump")],
         "BOTH_WALL_RUN_LEFT_FLIP", "left")
    case("landing_roll", [(245, "jump"), (110, ""), (950, "crouch forward 127")], "BOTH_ROLL_F")
    case("leap_attack", [(50, "impulse 56"), (145, "jump forward 127"), (140, "attack forward 127")], "BOTH_FORCELONGLEAP_ATTACK")
    case("speed", [(50, "impulse 56"), (190, "jump forward 127")], "BOTH_FORCELONGLEAP_START")
    for model, parts in inventory():
        if selected and model not in selected:
            continue
        commands.extend(["playerModel " + " ".join((model, *parts)), "wait 15"])
        case(model, [(60, "jump"), (255, "jump right 127")], "BOTH_FLIP_R")
    case("reload", [(185, "jump"), (110, ""), (110, "jump right 127")], "BOTH_FORCEWALLREBOUND_RIGHT", "right")
    if selected and {"water", "quiet_water"}.intersection(selected):
        # Keep the optional lanes last. Both passes use the same clip entities.
        setup += water_lane()
        spawn_lane = True
        for name, level in (("quiet_water", 0), ("water", 3)):
            if name not in selected:
                continue
            cases[name] = None
            commands += ["openq4_testInput 0", "testMission call prepareMove", "waitMsec 500"]
            if spawn_lane:
                commands += ["testMission call waterLane", "wait 4", "g_debugLiquid 1", "s_showStartSound 1"]
                spawn_lane = False
            commands += [
                f"cg_footsteps {level}",
                f"echo START_{name}", "testMission player1", "openq4_testInput 5900 run forward 127",
                "waitMsec 6000", "openq4_testInput 0", "testMission player1", f"echo DONE_{name}",
            ]
        commands.append("cg_footsteps 3")
    if selected and set(selected) != set(cases):
        raise ValueError(f"Unknown cases {set(selected) - set(cases)}")
    commands.append("quit")
    cfg = game / "configs" / (label + ".cfg")
    script = game / "configs/academy_movement.script"
    script.parent.mkdir(exist_ok=True, parents=True)
    commands[commands.index("testMission call prepareMove")] += " configs/academy_movement.script"
    with script.open("xb") as output:
        output.write(setup.encode("ascii"))
    try:
        with cfg.open("x", encoding="ascii") as config:
            config.write("\n".join(commands) + "\n")
        try:
            (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
            log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(), PROFILE,
                             ROOT / ".tmp/jkx/runtime-cache", label, ["+exec", "configs/" + cfg.name], 360, visible=True)
        finally:
            cfg.unlink()
    finally:
        script.unlink()
    failed = []
    for name, clip in cases.items():
        match = re.search(rf"^START_{name}\s+(.*?)^DONE_{name}\s", log, re.M | re.S)
        if not match:
            raise RuntimeError(f"Missing test output for {name}")
        segment = match[1]
        if name in ("water", "quiet_water"):
            check_water(segment, name == "quiet_water")
            continue
        poses = re.findall(r"legsClip=(\w+) torsoClip=(\w+)", segment)
        samples = re.findall(r"testMissionJump: rank=(\d+) energy=(\d+) vz=([-\d.]+) walkable=(\d+)", segment)
        if name in ("duck", "duck_jump") and "legsClip=BOTH_CROUCH1IDLE" not in segment.partition("DUCK_CLEARANCE")[2].split("testMissionObjective:")[0]:
            failed.append("ceiling")
        if name == "duck_jump":
            low = segment.partition("LOW_JUMP")[2].partition("LOW_END")[0]
            if "legsClip=BOTH_JUMP1 torsoClip=BOTH_JUMP1" not in low or not re.search(
                    r"testMissionJump: rank=3 energy=100 vz=[1-9][\d.]* walkable=0", low):
                failed.append("duck_jump_takeoff")
            levels = [float(z) for z in re.findall(r"name=player1 health=.*?origin=\([^ ]+ [^ ]+ ([-.\d]+)\)", low)]
            # Floor Z=900, ceiling Z=950 and a 40-unit crouch hull.
            if not levels or not 902 < max(levels) <= 910.5:
                failed.append("duck_jump_clearance")
        if name.startswith("rank"):
            rank = int(name[-1])
            cap = (32, 96, 192, 384)[rank]
            if (len(samples) < 3 or samples[1][0] != str(rank)
                    or (min(int(row[1]) for row in samples) < 100) != (rank > 0)):
                failed.append(name + "_energy")
        if name == "low_wall" and (len(samples) < 3 or samples[1][1] != "3" or samples[2][1] != "0"):
            failed.append("low_wall_debit")
        if name.startswith("staff_"):
            if not any(float(row[2]) > 0 for row in samples) or min(int(row[1]) for row in samples) != 90:
                failed.append(name + "_launch")
        if name == "speed":
            # The 2600 ms START is admitted by PM_CheckJump at rank-three
            # Speed. The power ends before the next animation request.
            launch = re.search(
                r"move=BOTH_FORCELONGLEAP_START end=(\d+).*?testMissionAnim: name=player1 [^\n]*?"
                r"start=(\d+) end=(\d+) legsClip=BOTH_FORCELONGLEAP_START torsoClip=BOTH_FORCELONGLEAP_START",
                segment, re.S)
            if not launch or int(launch[1]) != int(launch[3]) or int(launch[3]) - int(launch[2]) != 650:
                failed.append("leap_start_clock")
        if name == "no_roll" and "BOTH_ROLL_" in segment:
            failed.append("forbidden_roll")
        if name.startswith("rebound") or name in ("lost", "reload"):
            caught = re.search(rf"testMissionJump: .*?vz=([-\d.]+) .*?move={clip} ", segment)
            # A vertical wall supplies horizontal pull only. One native
            # gravity step during attachment used to leave vz at -12.8.
            if not caught or float(caught[1]) != 0:
                failed.append(name + "_attached_gravity")
        if name == "lost":
            release = re.search(r"testMissionJump: .*?vz=([-\d.]+)", segment.partition("CONTACT_LOST")[2])
            if not release or float(release[1]) <= 0:
                failed.append("lost_contact_impulse")
        if name.startswith("jedi_") and f"effective=jk3 model={name}_model" not in segment:
            failed.append(name + "_model")
        if name == "reload":
            restored = segment.partition("RESUME_REBOUND")[2]
            before = re.findall(r"energy=(\d+) .*?move=(\w+) end=(\d+)", segment.partition("RESUME_REBOUND")[0])
            after = re.findall(r"energy=(\d+) .*?move=(\w+) end=(\d+)", restored)
            if not before or not after or before[-1] != after[0] or after[0][1] != clip:
                failed.append("restored_state")
        heights = [float(z) for z in re.findall(r"name=player1 health=.*?origin=\([^ ]+ [^ ]+ ([-.\d]+)\)", segment)]
        if name == "pad":
            launch, _, recovery = segment.partition("AFTER_PAD")
            if (not heights or max(heights) - heights[0] < 160 or len(samples) < 3 or samples[1][0] != "1"
                    or not re.search(r"JKX_LANDING .*severity=21\.00 damage=0 .*cue=2\b", launch)
                    or "energy=100" not in launch or not re.search(r"energy=\d{1,2}\b", recovery)):
                failed.append("pad_launch_recovery")
            print("pad", "rise", round(max(heights) - heights[0], 1) if heights else None, "last", samples[-1:])
            continue
        if name.startswith("rank") and heights and abs(max(heights) - heights[0] - cap) > 10:
            failed.append(name + "_height")
        if not samples or not heights or not poses:
            raise RuntimeError(f"No movement trace for {name}")
        print(name, list(dict.fromkeys(l for l, t in poses)), "rise", round(max(heights) - heights[0], 1),
              "min energy", min(int(row[1]) for row in samples), "last", samples[-1:])
        requested = any(legs.startswith(clip) and (name in ("duck", "no_roll") or legs == torso) for legs, torso in poses)
        released = all(not channel.startswith(clip) for channel in poses[-1])
        if (samples[0][0] != "3" or samples[-1][3] != "1"
                or not requested or not released):
            failed.append(name)
    if failed:
        raise AssertionError(failed)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--case", action="append", help="Run only this scenario (repeatable)")
    args = parser.parse_args()
    run(args.q4, args.case)
