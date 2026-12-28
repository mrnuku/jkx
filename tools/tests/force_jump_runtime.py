# Copyright (C) 2026 JKX
"""Exercise Outcast player jump inputs on the staged Pit map and print measured transitions."""
import argparse
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from convert_kejim_campaign import native_run


def run(q4):
    stage = ROOT / ".install"
    profile = ROOT / ".tmp/jkx/test-profiles/charge-light"
    label = "pit-force-jump"
    game = profile / "jkx"
    commands = ["com_showFPS 1", "com_showLightCount 1", "developer 1", "s_showStartSound 1", "devmap jk2/pit", "waitMsec 600", "remove tavion", "give all",
                "testWeaponScope weapon_saber", "pm_thirdPerson 1", "waitMsec 700"]
    functions = []
    cases = {}
    def case(name, inputs, clip=None, rank=2, energy=100, wall=None, ledge=False, view=1, equipment=None, save=False, break_wall=False, hold=False):
        cases[name] = clip
        functions.append(f'void setup_{name}() {{ $player1.setOrigin(\'800 -1220 -30\'); '
                         f'$player1.setViewAngles(\'0 90 0\'); $player1.setLinearVelocity(\'0 0 0\'); '
                         f'$player1.setKey("force_jump_level", "{rank}"); $player1.setKey("forcePower", "{energy}"); '
                         '$player1.setKey("force_regen_at", "9999999"); }')
        commands.extend([f"echo BEGIN_JUMP_{name}", "openq4_testInput 0", f"testMission call setup_{name}",
                         f"pm_thirdPerson {view}"])
        if equipment:
            commands.extend(equipment)
        if wall:
            origin = {"left": "768 -1220 0", "right": "832 -1220 0", "front": "800 -1188 0"}[wall]
            size = "8 300 500" if wall != "front" else "300 8 500"
            mins = " ".join("-" + x for x in size.split())
            commands.append(f'spawn func_static name jump_wall angle 0 origin "{origin}" mins "{mins}" maxs "{size}" solid 1')
        if ledge:
            base = {"shelf_high": 145, "shelf_early": 45}.get(name, 8)
            x = 846 if name == "shelf_early" else 850
            commands.append(f'spawn func_static name jump_step angle 0 origin "{x} -1220 {base}" mins "-26 -180 -40" maxs "200 180 8" solid 1')
        commands.extend(["waitMsec 600", "testMission player1"])
        if name == "zoom":
            functions.append('void reportJumpScope() { sys.println("JUMP_SCOPE=" + $player1.getIntKey("disruptor_zoom")); }')
            # The script thread starts on the next game tick. Sample before
            # the input injector can dispatch the jump in that same tick.
            commands.extend(["testMission call reportJumpScope", "waitMsec 50"])
        for duration, controls in inputs:
            commands.extend([f"openq4_testInput {duration + 30} {controls}", f"waitMsec {duration}", "testMission player1"])
            if name == "zoom":
                commands.append("testMission call reportJumpScope")
        if name in ("left", "acro"):
            commands.append(f'screenshot "screenshots/force_jump_{name}.png"')
        if break_wall:
            commands.append("remove jump_wall")
        if save:
            commands.extend(["saveGame force_jump_fixture", "waitMsec 1400", "loadGame force_jump_fixture",
                             "wait 1", "testMission player1"])
        if hold:
            commands.append("openq4_testInput 1800 jump")
        for _ in range(18):
            commands.extend(["waitMsec 85", "testMission player1"])
        if ledge:
            commands.extend(["echo CHECK_GAIT", "openq4_testInput 160 forward 127", "waitMsec 110", "testMission player1",
                             "waitMsec 150", "openq4_testInput 110 jump", "waitMsec 80", "testMission player1",
                             "waitMsec 1200", "testMission player1"])
            if name in ("shelf_high", "shelf_early"):
                # The hull catches the edge with only the right foot over the step.
                # Walk onto the flat top before checking the neutral stance.
                commands.extend(["echo LEAVE_EDGE", "openq4_testInput 260 right 127",
                                 "waitMsec 1300", "testMission player1"])
            commands.append("remove jump_step")
        if wall and not break_wall:
            commands.append("remove jump_wall")
        commands.append(f"echo END_JUMP_{name}")
    for name, direction, suffix in (("forward", "forward 127", "F"), ("back", "back 127", "B"),
                                    ("left", "left 127", "L"), ("right", "right 127", "R"),
                                    ("diagonal", "back 127 right 127", "B")):
        case(name, [(55, "jump"), (305, "jump " + direction)], "BOTH_FLIP_" + suffix)
    case("acro", [(250, "jump back 127")], "BOTH_FLIP_BACK")
    for wall in ("left", "right"):
        case("wallflip_" + wall, [(250, "jump " + wall + " 127")], "BOTH_WALL_FLIP_" + wall.upper(), wall=wall)
        case("wallrun_" + wall, [(160, "jump forward 127 " + wall + " 127"), (320, "forward 127"),
                                 (160, "jump")], "BOTH_WALL_RUN_" + wall.upper() + "_FLIP", wall=wall)
    case("wall_lost", [(150, "jump right 127 forward 127")], "BOTH_WALL_RUN_RIGHT_STOP",
         wall="right", break_wall=True)
    case("reload", [(45, "jump"), (140, "jump right 127")], "BOTH_FLIP_R", save=True)
    case("front", [(70, "jump forward 127"), (60, "forward 127"), (100, "jump forward 127")],
         "BOTH_WALL_FLIP_BACK1", wall="front")
    for rank in range(4):
        case(f"rank{rank}", [(90, "jump")] * 18, rank=rank)
    case("release", [(50, "jump"), (200, "")])
    case("empty", [(320, "jump left 127")], energy=0)
    case("busy", [(55, "jump attack"), (300, "jump right 127 attack")], "BOTH_FLIP_R",
         equipment=["testWeaponScope weapon_e11", "waitMsec 500"])
    case("zoom", [(60, "jump"), (300, "jump right 127")], "BOTH_FLIP_R", equipment=[
        "testWeaponScope weapon_disruptor", "waitMsec 500", "openq4_testInput 100 zoom", "waitMsec 220"])
    case("first", [(320, "jump left 127")], view=0, equipment=["testWeaponScope weapon_bryar", "waitMsec 600"])
    for name, equipment in (("saber", ["testWeaponScope weapon_saber", "waitMsec 700"]), ("holstered", ["openq4_testInput 32 impulse 2", "waitMsec 600"]),
                             ("blaster", ["testWeaponScope weapon_bryar", "waitMsec 600"])):
        case("shelf_" + name, [(55, "jump"), (330, "jump right 127")], "BOTH_FLIP_R", ledge=True, equipment=equipment,
             hold=(name == "holstered"))
    case("shelf_high", [(50, "jump"), (290, "jump right 127"), (390, "jump right 127"),
                        (140, "right 127")], "BOTH_FLIP_R", ledge=True)
    case("shelf_early", [(55, "jump"), (300, "jump right 127"), (135, "right 127")], "BOTH_FLIP_R", rank=1, ledge=True)
    commands.append("quit")
    cfg = game / "configs" / (label + ".cfg")
    cfg.write_text("\n".join(commands) + "\n", encoding="ascii")
    script = game / "maps/jk2/pit.script"
    with script.open("x", encoding="ascii") as output:
        output.write("\n".join(functions))
    try:
        (profile / (label + "-process.log")).unlink(missing_ok=True)
        native_run(stage / "jkx.exe", stage, q4.resolve(), profile, ROOT / ".tmp/jkx/runtime-cache",
                   label, ["+set", "com_skipLoadingContinue", "1", "+set", "com_loadingContinueAutoAdvance", "1",
                           "+exec", "configs/" + cfg.name], 240, visible=True)
    finally:
        script.unlink()
    log = (game / "logs" / (label + ".log")).read_text(errors="replace")
    errors = []
    for name, clip in cases.items():
        match = re.search(r"^BEGIN_JUMP_" + name + r" (.*?)^END_JUMP_" + name + " ", log, re.M | re.S)
        if not match:
            raise RuntimeError(f"Missing test output for {name}")
        segment = match[1]
        poses = re.findall(r"legsClip=(\w+) torsoClip=(\w+)", segment)
        flight = segment.partition("CHECK_GAIT")[0]
        zs = [float(z) for z in re.findall(r"name=player1 health=.*?origin=\([^ ]+ [^ ]+ ([-.\d]+)\)", flight)]
        energy = [int(x) for x in re.findall(r"testMissionJump: rank=\d+ energy=(\d+)", flight)]
        print(name, "sampled rise", round(max(zs) - zs[0], 1), "energy", energy[0] - min(energy),
              "legs", list(dict.fromkeys(l for l, t in poses)), "last", poses[-1])
        if clip and not any(l.startswith(clip) for l, t in poses):
            errors.append(name)
        if name == "zoom" and re.findall(r"JUMP_SCOPE=([01])", segment) != ["1", "0", "0"]:
            errors.append("Disruptor did not leave the active scope on jump")
        if name in ("first", "empty", "release") and any("FLIP" in l for l, t in poses):
            errors.append(name + " unexpectedly flipped")
        if name == "busy" and not any(l == "BOTH_FLIP_R" and t == "BOTH_ATTACK3" for l, t in poses):
            errors.append("busy weapon lost firing pose")
        if name.startswith("shelf"):
            if name in ("shelf_high", "shelf_early"):
                edge, _, flat = segment.partition("LEAVE_EDGE")
                if "legsClip=LEGS_S1_RUP5" not in edge or "walkable=1 support=jump_step " not in flat:
                    errors.append(name + " failed right-foot edge to flat support")
            if "support=jump_step " not in segment or not any(l == "BOTH_WALK1" for l, t in poses):
                errors.append(name + " support or walk")
            if poses[-1][0] not in ("BOTH_STAND1", "BOTH_SABERSLOW_STANCE", "BOTH_STAND2", "BOTH_SABERFAST_STANCE"):
                errors.append(name + " failed to resume stance")
            samples = re.findall(r"walkable=1 support=jump_step .*?landingEnd=(\d+).*?testMissionAnim:.*?time=(\d+) .*?legsClip=(\w+)",
                                 segment.partition("CHECK_GAIT")[0], re.S)
            release = next(((int(time), int(end), leg) for end, time, leg in samples
                            if int(time) >= int(end) and "LAND" not in leg), None)
            if release:
                print(name, "ground gait at", release[0], "ms, landing hold ended", release[1], "ms")
            else:
                errors.append(name + " landing hold")
            follow = segment.partition("CHECK_GAIT")[2]
            if not re.search(r"vz=[1-9][0-9.]+ walkable=0", follow):
                errors.append(name + " second jump")
        if name == "shelf_early":
            last_flip = re.findall(r"move=BOTH_FLIP_R end=(\d+)", flight)
            touchdown = re.search(r"support=jump_step .*?testMissionAnim:.*?time=(\d+)", flight, re.S)
            if not touchdown or not last_flip or int(touchdown[1]) >= int(last_flip[0]):
                errors.append("touchdown before the flip expired")
        if name == "reload":
            flips = re.findall(r"start=(\d+) end=(\d+) legsClip=BOTH_FLIP_R", segment)
            if "Game Map Init SaveGame" not in segment or len(flips) < 3 or len(set(flips)) != 1:
                errors.append("restored flip playback")
        if name in ("rank0", "rank1", "rank2", "rank3", "acro", "wall_lost", "front", "empty", "release"):
            cues = re.findall(r"StartSound\([^)]*\): jkx/jk2/force/jump:", flight, re.I)
            expected = 0 if name in ("rank0", "empty", "release") else 1
            if len(cues) != expected:
                errors.append(f"{name} jump cue count {len(cues)} (expected {expected})")
        if name.startswith("rank"):
            maximum = (32, 96, 192, 384)[int(name[-1])]
            if not maximum - 10 <= max(zs) - zs[0] <= maximum + 1:
                errors.append(name + " apex")
    if errors:
        raise RuntimeError("Missing observations: " + ", ".join(errors))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    run(parser.parse_args().q4)
