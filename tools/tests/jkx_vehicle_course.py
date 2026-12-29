# Copyright (C) 2026 JKX
"""Exercise native Use and driver handoff on the isolated Academy course."""
import argparse
from contextlib import ExitStack
from uuid import uuid4
import re
import wave
from pathlib import Path

from jkx_academy_force import PROFILE, ROOT, RUNTIME, native_run

FAMILIES = {
    "legacy": ("misc_atst_drivable", 40),
    "academy": ("academy_atst_drivable", 40),
    "walker": ("atst_vehicle", 80),
    "speeder": ("swoop", 24),
    "animal": ("tauntaun", 16),
    "wild": ("wildtauntaun", 16),
    "cin": ("swoop_cin", 24),
    "mp": ("swoop_mp", 24),
    "mp2": ("swoop_mp2", 24),
    "red": ("swoop_red", 24),
}


def run_course(q4, label, commands):
    cfg = PROFILE / "jkx/configs" / (label + ".cfg")
    with cfg.open("x", encoding="ascii") as output:
        output.write("\n".join(commands) + "\n")
    try:
        (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
        args = ["+set", "in_mouse", "0", "+set", "in_joystick", "0",
                "+set", "r_borderlessDefaultMigrated", "1", "+set", "r_borderless", "0",
                "+set", "d_ai", "2", "+set", "d_animation", "2", "+set", "d_physics", "3", "+set", "d_weapon", "2",
                "+exec", "configs/" + cfg.name]
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label, args, 120, visible=True,
                         render_api="vulkan")
    finally:
        cfg.unlink()
    return log


def hunt_gate(q4, title, restore):
    entity = "npc_droid_atst" if title == "jk2" else "academy_droid_atst"
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                f"devmap {title}/vehicle_course", "waitMsec 1200", "god", "setviewpos -1600 -500 210 0 270 0",
                f'spawn {entity} name sentry angle 90 origin "-1600 -768 3" trace_vehicle 1 neverDormant 1',
                "waitMsec 9500", "setviewpos -1600 768 72 0 270 0", "waitMsec 1500"]
    if restore:
        commands += ["saveGame course_hunt", "wait 15", "loadGame course_hunt"]
    commands += ["waitMsec 17000", "quit"]
    log = run_course(q4, "vehicle-course-hunt-" + title, commands)
    positions = [(int(t), float(x), float(y)) for t, x, y in re.findall(
        r"^vehicleRoute (\d+) sentry area=\d+ end=\d+ origin=(\S+) (\S+)", log, re.M)]
    shots = [int(t) for t in re.findall(r"^walkerShot (\d+) sentry ", log, re.M)]
    crossings = [t for t, x, y in positions if abs(y) < 200 and abs(x + 1600) > 232]
    print(title, positions[-1:], shots)
    if restore and "loading a v" not in log:
        raise RuntimeError("Hunt did not reload")
    if not crossings or not any(y > 520 for _, _, y in positions):
        raise RuntimeError("Walker failed to pursue past the gate")
    if not shots or shots[0] >= crossings[0] or shots[-1] <= crossings[-1]:
        raise RuntimeError("Missing engagement before or after gate crossing")


def gate(q4, title, restore):
    entity = "npc_droid_atst" if title == "jk2" else "academy_droid_atst"
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                f"devmap {title}/vehicle_course", "waitMsec 1200", "god", "notarget",
                "setviewpos -2300 -768 72 0 45 0", "set ai_scriptedMoveTimeout 3",
                'spawn info_map_marker name marker navgoal_name gate navgoal_radius 40 origin "-1600 768 3"',
                f'spawn {entity} name sentry angle 90 origin "-1600 -768 3" trace_vehicle 1 neverDormant 1',
                "waitMsec 200", "testMission call crossGate", "waitMsec 2050"]
    if restore:
        commands += ["saveGame course_gate", "wait 15", "loadGame course_gate", "wait 3"]
    commands += ["waitMsec 14500", "quit"]
    script = PROFILE / f"jkx/maps/{title}/vehicle_course.script"
    with script.open("x", encoding="ascii") as output:
        output.write('scriptEvent float jkxStartNavGoal( string goal );\n'
                     'void crossGate() { sys.println("crossGate=" + $sentry.jkxStartNavGoal("gate")); }\n')
    try:
        log = run_course(q4, "vehicle-course-gate-" + title, commands)
    finally:
        script.unlink()
    arrivals = re.findall(r"^walkerGoal (\d+) sentry gate status=1 origin=(\S+) (\S+)", log, re.M)
    print(title, arrivals)
    if len(arrivals) != 1 or (restore and "loading a v" not in log) or float(arrivals[0][2]) < 728:
        raise RuntimeError("Walker failed to reach the marker beyond the low gate")


def patrol(q4, title, restore, idle):
    entity = "npc_droid_atst" if title == "jk2" else "academy_droid_atst"
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                f"devmap {title}/vehicle_course", "waitMsec 1200", "god", "setviewpos -400 -768 72 0 180 0"]
    if idle:
        commands += ["set ai_scriptedMoveTimeout 1",
                     'spawn info_map_marker name high navgoal_name unreachable navgoal_radius 32 origin "-1128 -768 240"']
    else:
        commands.append("notarget")
    commands += ['spawn info_map_marker name marker navgoal_name checkpoint navgoal_radius 32 origin "-1100 -768 3"',
                 f'spawn {entity} name sentry angle 0 origin "-1700 -768 3" trace_vehicle 1 neverDormant 1'
                 + (" look_for_enemies 0" if idle else ""),
                 "waitMsec 200", "testMission call startPatrol", "waitMsec 850"]
    if restore:
        commands += ["saveGame course_patrol", "wait 15", "loadGame course_patrol", "wait 3"]
    commands += ["waitMsec 4300", "testMission call checkPatrol", "waitMsec 150"]
    if idle:
        commands += ["testMission call startBlocked", "waitMsec 1700", "testMission call resumeScan"]
    else:
        commands.append("notarget")
    commands += ["waitMsec 9500", "quit"]
    script = PROFILE / f"jkx/maps/{title}/vehicle_course.script"
    script.parent.mkdir(parents=True, exist_ok=True)
    with script.open("x", encoding="ascii") as output:
        output.write('scriptEvent float jkxStartNavGoal( string goal );\n'
                     'scriptEvent float jkxNavGoalStatus( string goal );\n'
                     'void startPatrol() { sys.println("patrolStart=" + $sentry.jkxStartNavGoal("checkpoint")); }\n'
                     'void checkPatrol() { sys.println("patrolStatus=" + $sentry.jkxNavGoalStatus("checkpoint")); }\n')
        if idle:
            output.write('void startBlocked() { sys.println("blockedStart=" + $sentry.jkxStartNavGoal("unreachable")); }\n'
                         'void resumeScan() { sys.println("blockedStatus=" + $sentry.jkxNavGoalStatus("unreachable"));'
                         ' $sentry.setKey("look_for_enemies", "1"); }\n')
    try:
        log = run_course(q4, "vehicle-course-patrol-" + title, commands)
    finally:
        script.unlink()
    arrivals = re.findall(r"^walkerGoal (\d+) sentry checkpoint status=1 origin=(\S+)", log, re.M)
    print(title, arrivals)
    if "patrolStart=0" not in log or "patrolStatus=1" not in log or len(arrivals) != 1:
        raise RuntimeError("Walker did not start and complete its scripted order exactly once")
    if abs(float(arrivals[0][1]) + 1100) > 32 or (restore and "loading a v" not in log):
        raise RuntimeError("Walker failed to reach the restored marker")
    if idle and ("blockedStart=0" not in log or "blockedStatus=-1" not in log):
        raise RuntimeError("The unreachable elevated goal did not time out")
    before, after = log.split("blockedStatus=-1" if idle else "patrolStatus=1", 1)
    if "walkerShot " in before or "walkerShot " not in after:
        raise RuntimeError("Walker did not switch from patrol to combat")


def autonomous(q4, title, skill):
    entity = "npc_droid_atst" if title == "jk2" else "academy_droid_atst"
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                f"set g_skill {skill}", f"devmap {title}/vehicle_course", "waitMsec 1200", "god",
                "setviewpos -800 -768 72 0 180 0",
                f'spawn {entity} name sentry angle 0 origin "-1700 -768 3" trace_vehicle 1 neverDormant 1',
                "waitMsec 14500", "quit"]
    log = run_course(q4, "vehicle-course-" + title + "-auto", commands)
    shots = re.findall(r"walkerShot (\d+) sentry legacy_shot_(\w+) muzzle=(\d+) origin=(\S+)", log)
    print(title, skill, shots)
    if not shots or shots[0][1] not in (f"side_ai{skill}", f"rocket_ai{skill}"):
        raise RuntimeError("No ranged side shot")
    if not any(name == "main_ai" and float(x) > -1500 for _, name, _, x in shots):
        raise RuntimeError("No approach or close attack")
    if any(int(b[0]) - int(a[0]) < 500 for a, b in zip(shots, shots[1:])):
        raise RuntimeError("Autonomous attack cooldown was bypassed")


def pursuit(q4, restore):
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                "set g_skill 1", "devmap jk3/vehicle_course", "waitMsec 1200", "notarget",
                "setviewpos -1600 -300 72 0 270 0"]
    for ride, name, x, direction, team in (("west", "scout", -1750, 1, 1), ("east", "guard", -950, -1, 0)):
        yaw = 0 if direction == 1 else 180
        commands += [
            f'spawn jk3_vehicle_swoop name {ride} angle {yaw} origin "{x} -768 3" trace_vehicle 1 neverDormant 1',
            f'spawn academy_hazardtrooper name {name} team {team} origin "{x-150*direction} -768 4" angle {yaw} neverDormant 1']
    # Assign opponents before either NPC can acquire an empty vehicle as an enemy.
    commands += ["testMission call assignPilots", "waitMsec 200"]
    if restore:
        commands += ["waitMsec 1700", "saveGame course_pilots", "wait 15", "loadGame course_pilots"]
    commands += ["waitMsec 6500", "quit"]
    script = PROFILE / "jkx/maps/jk3/vehicle_course.script"
    with script.open("x", encoding="ascii") as output:
        output.write("void assignPilots() { $scout.setEnemy($guard); $guard.setEnemy($scout); }\n")
    try:
        log = run_course(q4, "vehicle-course-pair", commands)
    finally:
        script.unlink()
    if "could not restore saved state" in log or (restore and "loading a v" not in log):
        raise RuntimeError("Pilot save failed to restore")
    speeds = re.findall(r"^drive (\d+) (west|east) speed=(\S+) origin=.* turbo=(\d+)", log, re.M)
    if {r for _, r, _, _ in speeds} != {"west", "east"} or any(
            float(speed) > (1900 if int(now) < int(turbo) else 900) for now, _, speed, turbo in speeds):
        raise RuntimeError(f"Check pilot speed feedback {speeds}")
    for ride, name, enemy in (("west", "scout", "guard"), ("east", "guard", "scout")):
        approach = re.findall(rf"pilot (\d+) {name} approach {ride} enemy {enemy}", log)
        mounted = re.findall(rf"mount (\d+) {ride} driver {name}", log)
        attacks = re.findall(rf"vehicleShot (\d+) {ride} mount_swoop_laser", log)
        print(name, approach, mounted, len(attacks))
        if not approach or len(mounted) != 1 or not attacks:
            raise RuntimeError(f"Check pilot pair {name}")
        if restore:
            saved, after = log.split("loading a v", 1)
            saved = saved.split("course_pilots.jpg.tmp", 1)[0]
            pattern = rf"vehicleShot (\d+) {ride} mount_swoop_laser"
            resumed = re.findall(pattern, after)
            prior = re.findall(pattern, saved)
            if not resumed or (prior and int(resumed[0]) - int(prior[-1]) < 100):
                raise RuntimeError(f"Check pilot cooldown across restore {name}: {prior}, {resumed[:2]}")


def components(q4, title, restore):
    profile = "misc_atst_drivable" if title == "jk2" else "academy_atst_drivable"
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                "set g_skill 1", f"devmap {title}/vehicle_course", "waitMsec 1200",
                f'spawn {profile} name ride angle 0 origin "-2500 -768 3" trace_vehicle 1 neverDormant 1 focusLength_enter 80',
                "waitMsec 450", "setviewpos -2500 -768 350 89 0 0", "waitMsec 550", "openq4_testInput 160 use",
                "waitMsec 500", "openq4_testInput 32 impulse 14", "waitMsec 600",
                "damage ride 40 damage_moverCrush r_gun", "openq4_testInput 48 attack", "waitMsec 1000",
                "damage ride 1 damage_moverCrush r_gun", "waitMsec 200"]
    if restore:
        commands += ["saveGame course_arm", "wait 15", "loadGame course_arm", "waitMsec 300"]
    commands += ["openq4_testInput 48 attack", "waitMsec 1000", "openq4_testInput 48 zoom", "waitMsec 1000",
                 "damage ride 41 damage_moverCrush l_gun", "waitMsec 200", "openq4_testInput 48 zoom",
                 "waitMsec 1000", "openq4_testInput 32 impulse 14", "waitMsec 600",
                 "openq4_testInput 48 attack", "waitMsec 500", "quit"]
    log = run_course(q4, "vehicle-course-components-" + title, commands)
    if restore and ("loading a v" not in log or "could not restore saved state" in log):
        raise RuntimeError("Walker save did not load")
    events = re.findall(r"^component \d+ ride hidden=(\w+) total=(\d+) mask=(\w+)", log, re.M)
    shots = re.findall(r"^walkerShot \d+ ride \w+ muzzle=(\d+)", log, re.M)
    print(title, events, shots)
    if [(name, amount) for name, amount, mask in events] != [("head_concussion_charger", "41"), ("head_light_blaster_cann", "41")]:
        raise RuntimeError(f"Walker damage boundary failed {events}")
    # Each occupied walker also hides head_hatchcover.
    masks = [int(event[2], 16) for event in events]
    if masks[0] & masks[1] != masks[0] or (masks[0] ^ masks[1]).bit_count() != 1:
        raise RuntimeError(f"Second component must add one persistent mask bit {events}")
    if masks[1].bit_count() != 3 or shots != ["3", "4", "1"]:
        raise RuntimeError(f"Walker component state failed {events} {shots}")


def sound(q4, family, restore):
    if family not in ("walker", "speeder", "animal"):
        raise ValueError("Select an Academy walker, speeder or animal")
    # Verify the staged bindings and audio payloads even when output is muted.
    game = RUNTIME / "jkx"
    actors = (game / "def/jk3_vehicle_actors.def").read_text(encoding="utf-8")
    shaders = (game / "sound/jk3_mounts.sndshd").read_text(encoding="utf-8")
    bindings = re.findall(r'"snd_(soundOn|soundLoop|soundTurbo|soundFlyBy2?|soundShift[1-4])" "([^"]+)"', actors)
    if sum(key == "soundOn" for key, _ in bindings) != 8 or sum(key == "soundLoop" for key, _ in bindings) != 5:
        raise RuntimeError("Missing vehicle boarding or engine declarations")
    if sum(key.startswith("soundFlyBy") for key, _ in bindings) != 3 or sum(
            key.startswith("soundShift") for key, _ in bindings) != 14:
        raise RuntimeError("Missing pilot flybys or shift cues")
    for key, shader in set(bindings):
        samples = re.findall(rf"^{re.escape(shader)}\s+\{{\s+(looping\s+)?(sound/[^\s]+)\s+\}}", shaders, re.M)
        if len(samples) != 1 or bool(samples[0][0]) != (key == "soundLoop"):
            raise RuntimeError(f"Incorrect loop ownership for {shader}")
        with wave.open(str(game / samples[0][1])) as stream:
            if stream.getnchannels() != 1 or stream.getsampwidth() != 2 or not stream.getnframes():
                raise RuntimeError(f"Expected positional PCM audio for {shader}")
    profile, radius = FAMILIES[family]
    angles = "32 0 0" if family == "speeder" else "0"
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                "devmap jk3/vehicle_course", "waitMsec 1200",
                f'spawn jk3_vehicle_{profile} name ride angle 0 origin "-2500 -768 3" trace_vehicle 1 neverDormant 1 focusLength_enter 80',
                "waitMsec 450", f"setviewpos {-2500-radius-28} -768 72 {angles}", "waitMsec 400",
                "openq4_testInput 160 use", "waitMsec 1300"]
    if restore:
        commands += ["saveGame course_audio", "wait 15", "loadGame course_audio", "wait 3"]
    expected = ["snd_soundOn"]
    if family == "speeder":
        expected.insert(0, "snd_soundLoop")
    if family == "animal":
        commands += ["waitMsec 5000", "openq4_testInput 144 zoom run forward 127", "waitMsec 300"]
        expected.append("snd_soundTurbo")
    commands += ["openq4_testInput 96 jump", "waitMsec 900", "openq4_viewReport", "quit"]
    log = run_course(q4, "vehicle-course-sound-" + family, commands)
    starts = re.findall(r"^mountSound \d+ ride (\w+) started=(\d+) length=(-?\d+)", log, re.M)
    stops = re.findall(r"^mountSound \d+ ride stopLoop", log, re.M)
    print(family, starts, len(stops))
    if [name for name, ok, length in starts if ok == "1" and int(length) > 0] != expected or len(stops) != int(family == "speeder"):
        raise RuntimeError("Unexpected mount cues")
    if restore and not re.search(r"loading a v\d+ savegame", log):
        raise RuntimeError("Mounted audio restore did not run")
    if not re.search(r"openq4_viewReport: .*? vehicle 0", log):
        raise RuntimeError("Did not release the mounted emitter")


def reticle(q4, family):
    profile, radius = FAMILIES[family]
    title = "jk2" if family == "legacy" else "jk3"
    entity = profile if family in ("legacy", "academy") else "jk3_vehicle_" + profile
    angles = "32 0 0" if profile.startswith("swoop") else "0"
    label = "vehicle-course-reticle-" + family
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                "set cg_crosshairDebug 1", "set cg_drawCrosshair 1", "set cg_hudStyle classic",
                f"devmap {title}/vehicle_course", "waitMsec 1200",
                f'spawn {entity} name ride angle 0 origin "-2500 -768 3" trace_vehicle 1 neverDormant 1 focusLength_enter 80',
                "waitMsec 450", f"setviewpos {-2500-radius-28} -768 72 {angles}", "waitMsec 400",
                "openq4_testInput 160 use", "waitMsec 2200", "openq4_viewReport",
                "set cg_hudStyle stock", "waitMsec 850", "openq4_viewReport",
                "set cg_hudStyle classic", "set cg_drawCrosshair 0", "waitMsec 850", "openq4_viewReport",
                "set cg_drawCrosshair 1", "waitMsec 1000", "openq4_viewReport", "quit"]
    log = run_course(q4, label, commands)
    times = [int(x) for x in re.findall(r"openq4_viewReport: (\d+) .*? vehicle 1", log)]
    rays = re.findall(r"^riderAim (\d+) ride start=(.+?) direction=(.+?) hit=(\S+) screen=(\S+) (\S+)", log, re.M)
    print(family, times, rays[:1], rays[-1:])
    if len(times) != 4 or not any(int(r[0]) < times[0] for r in rays) or not any(int(r[0]) > times[2] for r in rays):
        raise RuntimeError("Missing Classic projection before or after HUD switching")
    for time, origin, direction, hit, x, y in rays:
        if times[0] + 50 < int(time) < times[2] or hit in ("player1", "ride"):
            raise RuntimeError("Unexpected projection during Stock, disabled mode or self contact")
        if not (0 <= float(x) <= 640 and 0 <= float(y) <= 480):
            raise RuntimeError("Invalid screen projection")


def rider_blaster(q4, family, restore):
    if family not in ("animal", "speeder"):
        raise ValueError("Select animal or speeder for mounted E11 attacks")
    profile, radius = FAMILIES[family]
    pitch = 32 if family == "speeder" else 0
    prefix = "BOTH_VS_" if family == "speeder" else "BOTH_VT_"
    commands = ["developer 1", "com_skipLoadingContinue 1", "devmap jk3/vehicle_course", "waitMsec 1200",
                "give weapons", "give ammo",
                f'spawn jk3_vehicle_{profile} name ride angle 0 origin "-2500 -768 3" trace_vehicle 1 neverDormant 1 focusLength_enter 80',
                "waitMsec 450", f"setviewpos {-2500-radius-28} -768 72 {pitch} 0 0", "waitMsec 400",
                "openq4_testInput 80 use", "waitMsec 1400", "weapon 0", "waitMsec 300",
                "openq4_testInput 32 impulse 15", "waitMsec 500", "openq4_testInput 80 attack", "waitMsec 160"]
    if restore:
        commands += ["saveGame course_rifle", "wait 15", "loadGame course_rifle", "wait 3"]
    commands += ["waitMsec 500", "openq4_testInput 80 attack left 127", "waitMsec 620",
                 "openq4_testInput 80 attack right 127", "waitMsec 620", "openq4_testInput 32 impulse 14",
                 "waitMsec 300", "weapon 1", "waitMsec 600", "openq4_testInput 80 jump",
                 "waitMsec 1100", "openq4_viewReport", "quit"]
    log = run_course(q4, "vehicle-course-rifle-" + family, commands)
    shots = re.findall(r"^riderBlaster \d+ pose=(\S+) side=(-?\d+) ammo=(\d+)", log, re.M)
    expected = [(prefix + "AT" + side + "_G", str(n)) for side, n in (("F", 0), ("L", -1), ("R", 1))]
    if [(pose, side) for pose, side, ammo in shots] != expected or "vehicleShot " in log:
        raise RuntimeError(f"Unexpected mounted E11 sequence {shots}")
    if [int(shot[2]) for shot in shots] != [int(shots[0][2]) - i for i in range(3)]:
        raise RuntimeError(f"Mounted E11 ammunition did not persist {shots}")
    if restore and not re.search(r"riderBlaster .*loading a v\d+ savegame.*riderBlaster ", log, re.S):
        raise RuntimeError("Mounted E11 restore did not run between shots")
    after_blaster = log.rpartition("riderBlaster ")[2]
    lengths = re.findall(r"^riderSaber [^\n]* length=(\S+)", after_blaster, re.M)
    if not any(float(length) > 1 for length in lengths):
        raise RuntimeError("Mounted saber remained unlit after switching from the E11")
    if not re.search(r"openq4_viewReport: [^\n]*vehicle 0 .*weapon weapon_saber", after_blaster):
        raise RuntimeError("Rider did not return to the saber before dismount")
    print(family, shots)


def rider_saber(q4, family, restore, impact):
    profile, radius = FAMILIES[family]
    if family not in ("animal", "speeder"):
        raise ValueError("Select animal or speeder for mounted saber attacks")
    pitch = 32 if family == "speeder" else 0
    prefix = "BOTH_VS_" if family == "speeder" else "BOTH_VT_"
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                "devmap jk3/vehicle_course", "waitMsec 1200",
                f'spawn jk3_vehicle_{profile} name ride angle 0 origin "-2500 -768 3" trace_vehicle 1 neverDormant 1 focusLength_enter 80',
                "waitMsec 450", f"setviewpos {-2500-radius-28} -768 72 {pitch} 0 0", "waitMsec 400",
                "openq4_testInput 80 use", "waitMsec 1400", "openq4_viewReport",
                "weapon 0", "waitMsec 300", "openq4_testInput 32 impulse 2", "waitMsec 700",
                "openq4_testInput 128 attack", "waitMsec 1400",
                "openq4_testInput 800 attack left 127", "waitMsec 620"]
    if impact:
        if family != "speeder" or restore:
            raise ValueError("The saber impact target is beside the Swoop course start without reload")
        at = commands.index("openq4_testInput 128 attack")
        commands[at:] = ["set d_saberBattleLog 1", "set ai_disableThink 1",
                         'spawn academy_hazardtrooper name victim team 1 origin "-2510 -831 4" angle 90 neverDormant 1',
                         "waitMsec 200", 'script "sys.println($victim.getHealth())"', "waitMsec 100",
                         "openq4_testInput 128 attack", "waitMsec 900",
                         'script "sys.println($victim.getHealth())"', "waitMsec 200", "quit"]
        log = run_course(q4, "vehicle-course-saber-impact", commands)
        health = [int(x) for x in re.findall(r"^(-?\d+)$", log, re.M)]
        print("mounted saber health", health)
        if len(health) != 2 or health[0] <= health[1] or "vehicleShot " in log or "JKX_DUELIST_HIT player1 ride " in log:
            raise RuntimeError("Unexpected mounted saber damage")
        if not re.search(r"JKX_DUELIST_HIT player1 victim .* power=3 .* move=132\b", log):
            raise RuntimeError("Missing right Swoop cut contact")
        return
    if restore:
        commands.extend(["saveGame course_saber", "wait 15", "loadGame course_saber", "wait 3"])
    commands.extend(["waitMsec 1400", "openq4_testInput 800 attack right 127", "waitMsec 2100",
                     "openq4_testInput 80 jump", "waitMsec 1100", "openq4_viewReport", "quit"])
    log = run_course(q4, "vehicle-course-saber-" + family, commands)
    poses = re.findall(r"^riderSaber (\d+) pose=(\S+) left=(\d) move=(\d+) end=(\d+) length=(\S+) tip=(.*)", log, re.M)
    sequence = []
    for time, pose, hand, move, end, length, tip in poses:
        if not sequence or sequence[-1] != pose:
            sequence.append(pose)
        if pose in (prefix + "ATL_S", prefix + "ATR_S"):
            if hand != str(int(pose.endswith("ATL_S"))) or int(end) <= int(time) or float(length) <= 1 or len(tip.split()) != 3:
                raise RuntimeError(f"Bad mounted strike {time} {pose} {hand} {move} {end} {length} {tip}")
    print(family, sequence)
    expected = ["IDLE_SR", "ATR_S", "IDLE_SR", "ATR_TO_L_S", "ATL_S", "IDLE_SL", "ATL_TO_R_S", "ATR_S", "IDLE_SR"]
    if "JKX_DUELIST_HIT player1 ride " in log:
        raise RuntimeError("Saber hit the occupied mount")
    if sequence != [prefix + name for name in expected] or "vehicleShot " in log:
        raise RuntimeError("Unexpected rider sequence or simultaneous cannon shot")
    if restore:
        parts = re.split(r"loading a v\d+ savegame", log)
        deadlines = [set(re.findall(rf"pose={prefix}ATL_S left=1 move=\d+ end=(\d+)", part)) for part in parts]
        if len(deadlines) != 2 or len(deadlines[0]) != 1 or deadlines[0] != deadlines[1]:
            raise RuntimeError(f"Left cut did not resume with its saved deadline {deadlines}")
    if re.findall(r"openq4_viewReport: .*? vehicle (\d+)", log) != ["1", "0"]:
        raise RuntimeError("Mounted saber dismount failed")


def interrupt_boarding(q4, family, restore):
    profile, radius = FAMILIES[family]
    if profile not in ("tauntaun", "wildtauntaun"):
        raise ValueError("Boarding interruption requires an animal with immediate destruction")
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                "devmap jk3/vehicle_course", "waitMsec 1200",
                f'spawn jk3_vehicle_{profile} name ride angle 0 origin "-2500 -768 3" trace_vehicle 1 neverDormant 1 focusLength_enter 80',
                "waitMsec 450", f"setviewpos {-2500-radius-28} -768 72 0", "waitMsec 400",
                "openq4_testInput 80 use", "waitMsec 200", "openq4_viewReport"]
    if restore:
        commands.extend(["saveGame course_boarding", "wait 15", "loadGame course_boarding", "wait 3"])
    commands.extend(["damage ride 10000", "waitMsec 250", "openq4_viewReport", "waitMsec 1000",
                     "openq4_viewReport", "openq4_testInput 1000 run forward 127", "waitMsec 1100",
                     "openq4_viewReport", "quit"])
    log = run_course(q4, "vehicle-course-interrupt-" + family, commands)
    seat = re.findall(r"^boarding (\d+) ride \w+ until=(\d+)", log, re.M)
    deaths = re.findall(r"^mount (\d+) ride destroyed occupied=(\d)", log, re.M)
    views = re.findall(r"openq4_viewReport: \d+ origin (\S+).*? vehicle (\d+)", log)
    print(family, seat, deaths, views)
    if restore and not re.search(r"loading a v\d+ savegame", log):
        raise RuntimeError("Boarding reload did not run")
    if len(seat) != 1 or len(deaths) != 1 or deaths[0][1] != "0":
        raise RuntimeError("Expected one boarding and one forced release")
    if not int(seat[0][0]) < int(deaths[0][0]) < int(seat[0][1]) or re.search(r"^drive \d+ ride ", log, re.M):
        raise RuntimeError("Expected interruption before control transfer")
    if [v for _, v in views] != ["1", "0", "0", "0"] or float(views[-1][0]) - float(views[-2][0]) < 50:
        raise RuntimeError("Rider did not regain movement")


def jump_off(q4, family):
    if family not in ("animal", "speeder"):
        raise ValueError("Choose animal or speeder for the moving jump")
    profile, radius = FAMILIES[family]
    aim = "32 0 0" if family == "speeder" else "0"
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                "set g_skill 1", "devmap jk3/vehicle_course", "waitMsec 1200",
                f'spawn jk3_vehicle_{profile} name ride angle 0 origin "-2500 -768 3" trace_vehicle 1 neverDormant 1 focusLength_enter 80',
                "waitMsec 450", f"setviewpos {-2500-radius-28} -768 72 {aim}", "waitMsec 400",
                "openq4_testInput 160 use", "waitMsec 1200", "openq4_testInput 2000 run forward 127",
                "waitMsec 1800", "openq4_testInput 80 jump right 127 forward 127 run", "waitMsec 100",
                "openq4_testInput 400 run forward 127", "waitMsec 350",
                "openq4_viewReport", "openq4_testInput 48 jump", "waitMsec 48", "openq4_viewReport",
                "waitMsec 180", "openq4_viewReport", "waitMsec 1100", "openq4_viewReport", "quit"]
    log = run_course(q4, "vehicle-course-jump-" + family, commands)
    launches = re.findall(r"^jumpOff \d+ ride velocity=(\S+) \S+ (\S+)", log, re.M)
    views = re.findall(r"openq4_viewReport: \d+ origin (\S+) \S+ (\S+).*? vehicle (\d+)", log)
    print(family, launches, views)
    if len(launches) != 1 or [v[2] for v in views] != ["1", "0", "0", "0"]:
        raise RuntimeError("Unexpected moving dismount ownership")
    if float(launches[0][0]) < 150 or float(launches[0][1]) < 200 or float(views[2][1]) <= float(views[1][1]) or float(views[3][1]) > 75:
        raise RuntimeError("Missing jump impulse or recovery")


def verify_pilot_rigs():
    game = RUNTIME / "jkx"
    figure = (game / "af/jk3_humanoid.af").read_text(encoding="ascii")
    members = " ".join(re.findall(r'containedjoints "([^"]+)"', figure)).split()
    actors = (game / "def/jk3_duelists.def").read_text(encoding="utf-8")
    models = {}
    for model in ("saboteursniper", "boba_fett", "gran", "noghri", "tusken"):
        # Profiles sharing a mesh, gait and event bank also share a model declaration.
        actor = re.findall(rf"^entityDef academy_{model}\s*\{{([^{{}}]*)\}}", actors, re.M)
        names = re.findall(r'^\s*"model"\s+"(duelist_\w+_model)"', actor[0], re.M) if len(actor) == 1 else []
        if len(names) != 1:
            raise RuntimeError(f"Expected one pilot model for academy_{model}")
        models[model] = names[0]
        stem = names[0].removesuffix("_model")
        binding = (game / f"def/jk3_{stem}.def").read_text(encoding="utf-8")
        if not re.match(rf"model {names[0]}\s*\{{", binding):
            raise RuntimeError(f"Wrong model declaration for academy_{model}")
        mesh = re.search(r"^mesh (.*\.md5mesh)$", binding, re.M)
        if not mesh or any(f"anim {clip} " not in binding for clip in ("BOTH_VS_MOUNTTHROWEE", "BOTH_DEATHBACKWARD1")):
            raise RuntimeError(f"Incomplete pilot animation bindings for {model}")
        source = (game / mesh[1]).read_text(encoding="utf-8")
        joints = re.findall(r'^\s*"(\w+)"\s+-?\d+\s+\(', source, re.M)
        if len(joints) != 54 or sorted(members) != sorted(joints):
            raise RuntimeError(f"Incorrect pilot figure membership for {model}")
    return models


def transfer(q4, side, restore):
    pilot_models = verify_pilot_rigs()
    offset = 58 if side == "left" else -58
    direction = "left" if side == "away" else side
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                "set g_skill 1", "devmap jk3/vehicle_course", "waitMsec 1200", "god",
                'spawn jk3_vehicle_swoop name ride angle 0 origin "-2500 -768 3" trace_vehicle 1 neverDormant 1 focusLength_enter 80',
                "waitMsec 450", "setviewpos -2552 -768 72 32 0 0", "waitMsec 400",
                "openq4_testInput 160 use", "waitMsec 1000",
                f'spawn jk3_vehicle_swoop name rival angle 0 origin "-2480 {-768+offset} 3" trace_vehicle 1 neverDormant 1',
                f'spawn academy_saboteursniper pilot 1 name scout team 1 origin "-2540 {-768+offset} 4" angle 0 neverDormant 1 pilotFlankUntil 30000 ramCheck 30000',
                "waitMsec 512", "openq4_testInput 2000 run forward 127", "waitMsec 1650",
                f"openq4_testInput 80 jump run forward 127 {direction} 127", "waitMsec 400"]
    if side == "brake":
        commands[-2:] = ["openq4_testInput 80 left 127 run forward 127", "waitMsec 80",
                         "openq4_testInput 320 back 127", "waitMsec 1100", "openq4_viewReport", "quit"]
        log = run_course(q4, "vehicle-course-brake", commands)
        slide = re.findall(r"^slide (\d+) ride braking=(\d) speed=(\S+) roll=(\S+)", log, re.M)
        hold = re.findall(r"^pilotHold (\d+) scout until=(\d+) yaw=(\S+)", log, re.M)
        print("slide", slide, "hold", hold)
        if [row[1] for row in slide] != ["1", "0"] or abs(float(slide[0][3])) <= 25 or float(slide[1][2]) != 0:
            raise RuntimeError("Missing banked brake or failed release")
        if len(hold) != 2 or int(hold[0][1]) != int(hold[0][0]) + 500 or hold[1][1] != "0":
            raise RuntimeError("Missing pilot reaction or duplicate hold")
        if not 0 <= int(hold[1][0]) - int(hold[0][1]) < 17 or abs(float(hold[1][2]) - float(hold[0][2])) > 0.2:
            raise RuntimeError("Pilot changed course during brake")
        return
    if side == "confused":
        commands[-2:] = ["testMission call confusePilot", "waitMsec 800", "openq4_viewReport", "waitMsec 4800", "quit"]
        script = PROFILE / "jkx/maps/jk3/vehicle_course.script"
        with script.open("x", encoding="ascii") as output:
            output.write('void confusePilot() { $scout.setKey("mind_trick_until","30000"); $scout.setEnemy($null_entity); }\n')
        try:
            log = run_course(q4, "vehicle-course-confused", commands)
        finally:
            script.unlink()
        events = re.findall(r"^abandon (\d+) rival velocity=(\S+)", log, re.M)
        print("confused", events)
        if len(events) != 1 or not 1120 <= float(events[0][1]) <= 1130 or log.count("rival destroyed occupied=0") != 1:
            raise RuntimeError("Confused pilot failed to abandon the vehicle")
        return
    if side == "away":
        log = run_course(q4, "vehicle-course-transfer-away", commands + ["openq4_viewReport", "quit"])
        check = re.search(r"^jumpCheck \d+ ride target=rival distance=(\S+).* side=(\S+)", log, re.M)
        if not check or float(check[1]) >= 70 or float(check[2]) <= 0.2:
            raise RuntimeError("Did not reach the rejection window")
        if re.search(r"^(transfer |jumpOff |mount \d+ \w+ released)", log, re.M):
            raise RuntimeError("Wrong direction changed seats")
        return
    slot = "transfer_" + uuid4().hex[:12]
    if restore:
        commands += [f"saveGame {slot}", "wait 15", f"loadGame {slot}"]
    commands += ["waitMsec 2200", "openq4_viewReport", "openq4_testInput 240 run forward 127",
                 "waitMsec 300", "openq4_testInput 48 jump", "waitMsec 600", "openq4_viewReport",
                 "waitMsec 7200", "quit"]
    with ExitStack() as cleanup:
        if restore:
            for ext in ("save", "txt", "jpg"):
                path = PROFILE / "jkx/savegames" / f"{slot}.{ext}"
                if path.exists() or path.is_symlink():
                    raise FileExistsError(path)
                cleanup.callback(path.unlink, missing_ok=True)
        log = run_course(q4, "vehicle-course-transfer-" + side, commands)
    if restore and ("loading a v" not in log or "could not restore saved state" in log):
        raise RuntimeError("Transfer failed to restore")
    events = re.findall(r"^transfer (\d+) ride to=rival rider=player1 displaced=scout until=(\d+)", log, re.M)
    throws = re.findall(r"^pilotThrown (\d+) scout ride=rival health=(-?\d+)", log, re.M)
    destroyed = re.findall(r"^mount (\d+) ride destroyed occupied=0", log, re.M)
    views = re.findall(r"openq4_viewReport: .*? vehicle (\d+)", log)
    print(side, events, throws, destroyed, views)
    if len(events) != 1 or len(throws) != 1 or len(destroyed) != 1 or views != ["1", "0"]:
        raise RuntimeError("Check takeover ownership and terminal events")
    pose = "R" if side == "left" else "L"
    boarding = re.search(rf"^boarding (\d+) rival BOTH_VS_MOUNTTHROW_{pose} until=(\d+)", log, re.M)
    if not boarding or boarding[1] != events[0][0] or int(boarding[2]) <= int(events[0][1]):
        raise RuntimeError("Incorrect directional throw clip or deadline")
    if len(re.findall(r"^mount \d+ rival driver player1$", log, re.M)) != 1:
        raise RuntimeError("Repeated transfer of the rival seat")
    if int(throws[0][1]) > 0 or int(throws[0][0]) < int(events[0][1]):
        raise RuntimeError("Incorrect pilot throw deadline")
    held = re.findall(r"^JKX_DEATH_FRAME_HELD name=scout clip=BOTH_DEATHBACKWARD1 frame=40 joints=54 noRagTime=-1 active=0$", log, re.M)
    if len(held) != 1 or "JKX_RAGDOLL_FINAL_FRAME name=scout " in log or any(
                                (pilot_models["saboteursniper"] in line and "Unknown joint" in line)
                                or ("entity 'scout'" in line and "not contained by a body" in line)
                                for line in log.splitlines()):
        raise RuntimeError("The displaced pilot must finish the backward throw exactly once without entering ragdoll")
    if restore and not log.index("\ntransfer ") < log.index(f"Saved '{slot}'") < log.index("pilotThrown "):
        raise RuntimeError("Save did not capture the paired animation")
    travel = [(int(t), float(x)) for t, x in re.findall(r"^drive (\d+) rival speed=\S+ origin=(\S+)", log, re.M)]
    before = [x for t, x in travel if t < int(events[0][0])]
    after = [x for t, x in travel if t >= int(boarding[2])]
    if not before or not after or after[0] - before[-1] < 1700:
        raise RuntimeError(f"Lost boarding momentum {travel}")
    impact = re.findall(r"^impact (\d+) ride speed=\S+ hit=\S+ damage=(\d+) health=(-?\d+)", log, re.M)
    # The spawn drop can cause landing damage before the pilot even boards.
    impact = [hit for hit in impact if int(hit[0]) >= int(events[0][0])]
    if len(impact) != 1 or int(impact[0][2]) > 0 or not 0 <= int(destroyed[0]) - int(impact[0][0]) <= 16:
        raise RuntimeError(f"Abandoned Swoop should expire at the terminal wall impact {impact}")
    print("boarding travel", after[0] - before[-1], "impact", impact)


def ram(q4, side, restore):
    sign = 1 if side == "right" else -1
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                "set g_skill 1", "devmap jk3/vehicle_course", "waitMsec 1200",
                'spawn jk3_vehicle_swoop name ride angle 0 origin "-2500 -768 3" trace_vehicle 1 neverDormant 1 focusLength_enter 80',
                'spawn jk3_vehicle_swoop name victim angle 0 origin "1000 -500 3" neverDormant 1',
                "waitMsec 450", "setviewpos -2552 -768 72 32 0 0", "waitMsec 400",
                "openq4_testInput 160 use", "waitMsec 1000", "openq4_testInput 2000 run forward 127",
                "waitMsec 1800", f"openq4_testInput 96 run forward 127 {side} 127",
                "testMission call placeVehicle",
                "waitMsec 600", 'script "sys.println($victim.getOrigin())"', "waitMsec 200", "quit"]
    if restore:
        at = commands.index("waitMsec 600")
        commands[at:at] = ["waitMsec 208", "saveGame course_ram", "wait 15", "loadGame course_ram"]
    script = PROFILE / "jkx/maps/jk3/vehicle_course.script"
    with script.open("x", encoding="ascii") as output:
        output.write(f"void placeVehicle() {{ $victim.setOrigin($ride.getOrigin() + '144 {-96*sign} 0'); }}\n")
    try:
        log = run_course(q4, "vehicle-course-ram-" + side, commands)
    finally:
        script.unlink()
    if restore and ("loading a v" not in log or "could not restore saved state" in log):
        raise RuntimeError("Ram save failed to load")
    if restore and "ramHit " not in log.partition("Saved 'course_ram'")[0]:
        raise RuntimeError("Save must follow the first contact to test duplicate suppression")
    launches = re.findall(r"^ram (\d+) ride right=(\d) speed=(\S+)", log, re.M)
    hits = re.findall(r"^ramHit (\d+) ride victim=victim", log, re.M)
    positions = re.findall(r"^[-\d.]+ ([-\d.]+) [-\d.]+$", log, re.M)
    if not positions or (-768 - float(positions[-1])) * sign <= 96:
        raise RuntimeError(f"No lateral displacement of the struck vehicle {positions}")
    print(side, launches, hits, positions)
    if len(launches) != 1 or int(launches[0][1]) != int(sign > 0) or len(hits) != 1:
        raise RuntimeError(f"Check lateral contact {launches} {hits}")


def crash(q4, hand):
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                "set g_skill 1", "devmap jk3/vehicle_course", "waitMsec 1200",
                'spawn jk3_vehicle_swoop name ride angle 0 origin "-2500 -768 3" trace_vehicle 1 neverDormant 1 focusLength_enter 80',
                "waitMsec 450", "setviewpos -2552 -768 72 32 0 0", "waitMsec 400",
                "openq4_testInput 160 use", "waitMsec 1000", "openq4_testInput 7240 run forward 127",
                "waitMsec 7700", 'script "sys.println($ride.getHealth())"', "waitMsec 200", "openq4_viewReport", "quit"]
    label = "vehicle-course-crash"
    commands.insert(commands.index("openq4_testInput 7240 run forward 127"), "weapon 0")
    if hand:
        label += "-" + hand
        at = commands.index("openq4_testInput 7240 run forward 127")
        commands[at:at] = ["waitMsec 300", "openq4_testInput 32 impulse 2", "waitMsec 500"]
        at += 1
        if hand == "left":
            commands[at+2:at+2] = ["openq4_testInput 128 attack left 127", "waitMsec 900"]
        if hand == "cut":
            at = commands.index("waitMsec 7700")
            commands[at:at+1] = ["waitMsec 6320", "openq4_testInput 560 run forward 127 attack", "waitMsec 1380"]
    log = run_course(q4, label, commands)
    hits = re.findall(r"^impact (\d+) ride speed=(\S+) hit=(\S+) damage=(\d+) health=(\d+)", log, re.M)
    land = re.findall(r"^rider (\d+) ride pose=BOTH_VS_LAND clip=\d+ end=(\d+)", log, re.M)
    idle = re.findall(r"^rider (\d+) ride pose=BOTH_VS_IDLE ", log, re.M)
    print("crash", hits, land, idle)
    flybys = re.findall(r"^flyby (\d+) ride snd_soundFlyBy2? length=(\d+) at=(\S+)", log, re.M)
    print("projected wall cues", flybys)
    if not hits or not flybys or any(int(t) >= int(hits[0][0]) or int(length) <= 0 or float(x) < 3048
                                    for t, length, x in flybys):
        raise RuntimeError("No flyby at the projected wall before contact")
    if len(hits) != 1 or hits[0][1:] != ("900.0", "1.000", "30", "1970") or not re.search(r"^1970$", log, re.M):
        raise RuntimeError("Expected one head-on impact without repeat damage at rest")
    if hand:
        side = "L" if hand == "left" else "R"
        poses = re.findall(r"^riderSaber (\d+) pose=BOTH_VS_(\w+) left=\d move=\d+ end=(\d+) length=(\S+)", log, re.M)
        at = int(hits[0][0])
        after = [(int(t), name) for t, name, _, length in poses if int(t) > at and float(length) > 1]
        print(hand, after)
        if not after or after[-1][1] != "IDLE_S" + side or land:
            raise RuntimeError("Lost mounted blade or wrong recovery hand")
        if hand == "cut":
            if not any(int(t) <= at < int(end) and pose == "ATR_S" for t, pose, end, _ in poses):
                raise RuntimeError("Strike did not span impact")
            if after[0][1] != "ATR_S" or any("LAND" in pose for _, pose in after):
                raise RuntimeError("Crash replaced an active strike")
        elif len([1 for _, name in after if name == "LAND_S" + side]) < 4:
            raise RuntimeError("Missing armed landing hold")
        return
    if len(land) != 1 or not idle or not int(hits[0][0]) <= int(land[0][0]) < int(land[0][1]) <= int(idle[-1]):
        raise RuntimeError("Impact animation did not finish and release")


def bank(q4):
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                "set g_skill 1", "devmap jk3/vehicle_course", "waitMsec 1200",
                'spawn jk3_vehicle_swoop name ride angle 0 origin "-2500 -768 3" trace_vehicle 1 neverDormant 1 focusLength_enter 80',
                "waitMsec 450", "setviewpos -2552 -768 72 32 0 0", "waitMsec 400",
                "openq4_testInput 160 use", "waitMsec 1000", "openq4_testInput 2000 run forward 127",
                "waitMsec 1700", "openq4_testInput 48 run forward 127 yaw 1400", "waitMsec 48",
                "openq4_testInput 48 run forward 127 yaw -1400", "waitMsec 48",
                "openq4_testInput 240 run forward 127", "waitMsec 480", "quit"]
    commands.insert(commands.index("openq4_testInput 2000 run forward 127"), "weapon 0")
    log = run_course(q4, "vehicle-course-bank", commands)
    rolls = [float(x) for x in re.findall(r"^bank \d+ ride flying=0 .* roll=(\S+)", log, re.M)]
    poses = re.findall(r"^rider \d+ ride pose=(\S+) clip=\d+", log, re.M)
    print(rolls, poses[-8:])
    if not rolls or min(rolls) > -20 or max(rolls) < 20 or max(map(abs, rolls)) > 45:
        raise RuntimeError("Both turns must lean within the profile limit")
    if not {"BOTH_VS_LEANL", "BOTH_VS_LEANR"}.issubset(poses) or poses[-1] != "BOTH_VS_IDLE":
        raise RuntimeError("Rider lean clips failed to return to idle")


def ramp(q4):
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                "set g_skill 1", "devmap jk3/vehicle_course", "waitMsec 1200",
                'spawn jk3_vehicle_swoop name ride angle 0 origin "-2500 700 3" trace_vehicle 1 neverDormant 1 focusLength_enter 80',
                "waitMsec 450", "setviewpos -2552 700 72 32 0 0", "waitMsec 400",
                "openq4_testInput 160 use", "waitMsec 1000", "openq4_testInput 5400 run forward 127",
                "waitMsec 5650", "openq4_viewReport", "quit"]
    log = run_course(q4, "vehicle-course-ramp", commands)
    points = [(float(x), float(z)) for x, z in re.findall(r"^drive \d+ ride speed=\S+ origin=(\S+) \S+ (\S+)", log, re.M)]
    print(points)
    banks = re.findall(r"^bank (\d+) ride flying=(\d) yaw=\S+ pitch=(\S+)", log, re.M)
    if not any(air == "0" and float(pitch) < -5 for _, air, pitch in banks):
        raise RuntimeError("Speeder did not pitch up on the incline")
    airborne = [float(pitch) for _, air, pitch in banks if air == "1"]
    if not airborne or min(airborne) != -15 or max(airborne) > 30:
        raise RuntimeError(f"Incorrect airborne pitch limits {airborne}")
    if not any(-640 < x < -128 and z > 145 for x, z in points):
        raise RuntimeError("Missed the first elevated platform")
    if not any(x > 1550 and z < 40 for x, z in points):
        raise RuntimeError("Failed to return to lane height")


def impact(q4, family):
    if family not in ("walker", "speeder"):
        raise ValueError("Choose walker or speeder for the impact course")
    profile, radius = FAMILIES[family]
    aim = "32 0 0" if family == "speeder" else "0"
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                "set g_skill 1", "devmap jk3/vehicle_course", "waitMsec 1200",
                f'spawn jk3_vehicle_{profile} name ride angle 0 origin "-2500 -768 3" trace_vehicle 1 neverDormant 1 focusLength_enter 80',
                'spawn jk3_vehicle_atst_vehicle name victim angle 180 origin "-1800 -768 3" neverDormant 1',
                "waitMsec 450", f"setviewpos {-2500-radius-28} -768 72 {aim}",
                "waitMsec 400", "openq4_testInput 160 use", "waitMsec 1800",
                'script "sys.println($victim.getHealth())"', "waitMsec 100", "openq4_testInput 48 attack",
                "waitMsec 1000", 'script "sys.println($victim.getHealth())"', "waitMsec 200", "quit"]
    if family == "speeder":
        commands.insert(commands.index("waitMsec 1800") + 1, "weapon 0")
    log = run_course(q4, "vehicle-course-impact-" + family, commands)
    shots = re.findall(r"^vehicleShot \d+ ride (\w+) muzzle=1 ammo=(\d+)", log, re.M)
    health = [int(x) for x in re.findall(r"^(\d+)$", log, re.M)]
    expected = ("mount_player_swoop_laser", "1999") if family == "speeder" else ("mount_atst_laser", "49")
    damage = 200 if family == "speeder" else 75
    print(family, shots, health)
    if shots != [expected] or health != [1500, 1500 - damage]:
        raise RuntimeError(f"Check driver launch and target health {shots} {health}")


def reactions(q4, restore):
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                "set g_skill 1", "devmap jk3/vehicle_course", "waitMsec 1200",
                "setviewpos -1800 -450 72 6 270 0",
                'spawn jk3_vehicle_tauntaun name animal angle 0 origin "-1800 -768 3" trace_vehicle 1 neverDormant 1',
                "waitMsec 320", "testMission call prepareTrick", "waitMsec 160", "ai_debugActions *",
                "force mindtrick", "waitMsec 480", "listSpawnArgs animal", "ai_debugActions 0"]
    if restore:
        commands += ["saveGame course_docile", "wait 15", "loadGame course_docile"]
    commands += ["waitMsec 11000", "quit"]
    script = PROFILE / "jkx/maps/jk3/vehicle_course.script"
    with script.open("x", encoding="ascii") as output:
        output.write('void prepareTrick() { $player1.setKey("force_mindtrick_level","1"); $player1.setKey("forcePower","100"); }\n')
    try:
        log = run_course(q4, "vehicle-course-reactions", commands)
    finally:
        script.unlink()
    if restore and "loading a v" not in log:
        raise RuntimeError("No docile save loaded")
    rows = re.findall(r"^herd (\d+) animal .*speed=(\S+) origin=(\S+) .* reaction=(\d+)", log, re.M)
    stopped = [(int(t), float(speed), float(x)) for t, speed, x, state in rows if state == "1"]
    if not stopped or not 9600 <= stopped[-1][0] - stopped[0][0] <= 10000:
        raise RuntimeError(f"Incorrect confusion duration {stopped[:1]} {stopped[-1:]}")
    if any(speed != 0 or x != stopped[0][2] for _, speed, x in stopped):
        raise RuntimeError("Confused animal wandered")
    if rows[-1][-1] != "3":
        raise RuntimeError("Animal did not return to normal")
    print("docile", stopped[0], stopped[-1], rows[-1])


def herd(q4, restore):
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                "set g_skill 1", "devmap jk3/vehicle_course", "waitMsec 1200",
                "setviewpos -1800 -450 72 0 270 0",
                'spawn jk3_vehicle_tauntaun name follower angle 0 origin "-2000 -768 3" trace_vehicle 1 neverDormant 1',
                'spawn jk3_vehicle_wildtauntaun name lead angle 0 origin "-1650 -768 3" trace_vehicle 1 neverDormant 1',
                "waitMsec 3000"]
    if restore:
        commands += ["saveGame course_herd", "wait 15", "loadGame course_herd"]
    commands += ["waitMsec 14500", "quit"]
    log = run_course(q4, "vehicle-course-herd", commands)
    if restore and "loading a v" not in log:
        raise RuntimeError("Herd save did not load")
    for actor, leader in (("follower", "lead"), ("lead", "-")):
        rows = re.findall(rf"^herd \d+ {actor} leader={leader} area=[1-9]\d* speed=\S+ origin=(\S+) (\S+)", log, re.M)
        if not rows:
            raise RuntimeError(f"No valid herd assignment for {actor}")
        displacement = max((float(x) - float(rows[0][0]))**2 + (float(y) - float(rows[0][1]))**2 for x, y in rows)
        print(actor, len(rows), rows[0], rows[-1], displacement)
        if displacement < 32**2:
            raise RuntimeError(f"No movement for {actor}")


def queue(q4, restore, reverse):
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                "set g_skill 1", "devmap jk3/vehicle_course", "waitMsec 1200", "god",
                "setviewpos -300 -768 72 0 180 0"]
    riders = [("front", -1100), ("middle", -1700), ("rear", -2300)]
    for ride, x in reversed(riders) if reverse else riders:
        commands += [
            f'spawn jk3_vehicle_swoop name {ride} angle 0 origin "{x} -768 3" trace_vehicle 1 neverDormant 1',
            f'spawn academy_hazardtrooper name p{ride} team 1 locked_enemy 1 origin "{x-150} -768 4" angle 0 neverDormant 1']
    commands += ["waitMsec 200", "testMission call assignQueue", "waitMsec 3700"]
    if restore:
        commands += ["saveGame course_queue", "wait 15", "loadGame course_queue"]
    commands += ["waitMsec 6800", "echo queue_release", "setviewpos 2300 -768 72 0 180 0", "waitMsec 6500", "quit"]
    script = PROFILE / "jkx/maps/jk3/vehicle_course.script"
    with script.open("x", encoding="ascii") as output:
        output.write("void assignQueue() { " + " ".join(
            f"$p{ride}.setEnemy($player1);" for ride, _ in riders) + " }\n")
    try:
        log = run_course(q4, "vehicle-course-queue", commands)
    finally:
        script.unlink()
    before, _, after = log.partition("queue_release")
    if restore and "loading a v" not in before:
        raise RuntimeError("Queue did not reload")
    links = set(re.findall(r"^pilotQueue \d+ (\w+) behind=(\w+)", log, re.M))
    if links != {("middle", "front"), ("rear", "middle")}:
        raise RuntimeError(f"Incorrect queue leaders {links}")
    if restore and "pilotQueue " not in before.partition("loading a v")[0]:
        raise RuntimeError("Save preceded queue formation")
    positions = []
    for ride, _ in riders:
        pattern = rf"^drive \d+ {ride} speed=(\S+) origin=(\S+)"
        held = re.findall(pattern, before, re.M)
        released = re.findall(pattern, after, re.M)
        print(ride, held[-1:], released[-1:])
        if (len(held) < 3 or any(abs(float(speed)) > 1 for speed, _ in held[-3:])
                or not any(float(x) > 800 for _, x in released)):
            raise RuntimeError(f"{ride} failed to stop and resume")
        positions.append(float(held[-1][1]))
    if "trafficContact " in log or any(not 70 < a - b < 400 for a, b in zip(positions, positions[1:])):
        raise RuntimeError("Unsafe or excessive queue separation")


def opposing(q4, restore, reverse):
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                "set g_skill 1", "devmap jk3/vehicle_course", "waitMsec 1200", "notarget",
                "setviewpos 0 -450 72 0 270 0"]
    riders = [("west", "scout", -1), ("east", "guard", 1)]
    for ride, name, side in reversed(riders) if reverse else riders:
        yaw = 0 if side < 0 else 180
        commands += [
            f'spawn jk3_vehicle_swoop name {ride} angle {yaw} origin "{side*1550} -768 3" trace_vehicle 1 neverDormant 1',
            f'spawn academy_hazardtrooper name {name} team 1 locked_enemy 1 origin "{side*1700} -768 4" angle {yaw} neverDormant 1',
            f'spawn academy_hazardtrooper name goal{ride} pilot 0 team 0 look_for_enemies 0 origin "{side*2700} -768 4" angle {yaw} neverDormant 1']
    commands += ["waitMsec 200", "testMission call assignPilots", "waitMsec 3150"]
    if restore:
        commands += ["saveGame course_opposing", "wait 15", "loadGame course_opposing"]
    commands += ["waitMsec 4600", "quit"]
    script = PROFILE / "jkx/maps/jk3/vehicle_course.script"
    with script.open("x", encoding="ascii") as output:
        output.write("void assignPilots() { $scout.setEnemy($goaleast); $guard.setEnemy($goalwest); }\n")
    try:
        log = run_course(q4, "vehicle-course-opposing", commands)
    finally:
        script.unlink()
    if restore and "loading a v" not in log:
        raise RuntimeError("Opposing encounter did not reload")
    for ride, name, side in riders:
        samples = [(float(x), float(y)) for x, y in re.findall(
            rf"^drive \d+ {ride} speed=\S+ origin=(\S+) (\S+)", log, re.M)]
        passes = re.findall(rf"^pilotPass (\d+) {ride} past=(\w+)", log, re.M)
        print(ride, passes, samples[-1:])
        if len(passes) != 1 or not any(abs(x) < 250 and (y + 768) * side > 24 for x, y in samples):
            raise RuntimeError(f"{name} did not hold the right-hand lane")
        if not any(x * side < -900 for x, _ in samples) or "trafficContact " in log:
            raise RuntimeError(f"{name} did not pass opposing traffic cleanly")


def pilot_brake(q4, restore):
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                "set g_skill 1", "devmap jk3/vehicle_course", "waitMsec 1200", "god",
                "setviewpos -2150 -768 72 0 180 0",
                'spawn jk3_vehicle_swoop name ride angle 0 origin "-2600 -768 3" trace_vehicle 1 neverDormant 1',
                'spawn academy_hazardtrooper name scout team 1 origin "-2812 -768 4" angle 0 neverDormant 1',
                "waitMsec 4000", "setviewpos 1800 -768 72 0 180 0", "waitMsec 2000",
                "echo pilot_reverse", "setviewpos -2550 -768 72 0 0 0", "waitMsec 150"]
    if restore:
        commands += ["saveGame course_brake", "wait 15", "loadGame course_brake"]
    commands += ["waitMsec 5000", "quit"]
    log = run_course(q4, "vehicle-course-brake", commands)
    if restore and "loading a v" not in log:
        raise RuntimeError("Pilot brake did not reload")
    before, after = log.split("pilot_reverse", 1)
    samples = r"^drive (\d+) ride speed=(\S+) origin=(\S+) (\S+)"
    frames = [tuple(map(float, sample)) for sample in re.findall(samples, after, re.M)]
    approach = re.findall(samples, before, re.M)
    braking = re.findall(r"^pilotBrake (\d+) ride alignment=([-\d.]+) speed=(\S+)", after, re.M)
    print(approach[-1:], braking, frames[:4], frames[-1:])
    if not approach or float(approach[-1][1]) != 900 or not braking or float(braking[0][1]) >= 0:
        raise RuntimeError("Pilot failed to brake from cruise on reversing pursuit")
    if not frames or min(v for _, v, _, _ in frames[:3]) >= 900 or min(v for _, v, _, _ in frames) < 0:
        raise RuntimeError("Turn did not slow the pilot without reversing")
    if not any(x < -1500 and v == 900 for _, v, x, _ in frames):
        raise RuntimeError("Pilot failed to reacquire the opponent at cruise")
    if restore and not re.search(r"pilotBrake .*?loading a v.*?drive ", after, re.S):
        raise RuntimeError("Missing restoration during reversal")


def traffic(q4, restore):
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                "set g_skill 1", "devmap jk3/vehicle_course", "waitMsec 1200", "god",
                "setviewpos -2150 -768 72 0 180 0",
                'spawn jk3_vehicle_swoop name ride angle 0 origin "-2600 -768 3" trace_vehicle 1 neverDormant 1',
                'spawn academy_hazardtrooper name scout team 1 origin "-2812 -768 4" angle 0 neverDormant 1',
                'spawn info_map_marker name marker navgoal_name crossing navgoal_radius 32 origin "-1160 -380 3"',
                'spawn academy_droid_atst name sentry angle 90 origin "-1160 -1190 3" trace_vehicle 1 look_for_enemies 0 neverDormant 1',
                "waitMsec 3600", "testMission call crossLane", "waitMsec 400", "setviewpos 1450 -768 72 0 180 0",
                "waitMsec 850"]
    if restore:
        commands += ["saveGame course_traffic", "wait 15", "loadGame course_traffic"]
    commands += ["waitMsec 6000", "quit"]
    script = PROFILE / "jkx/maps/jk3/vehicle_course.script"
    with script.open("x", encoding="ascii") as output:
        output.write('scriptEvent float jkxStartNavGoal( string goal );\n'
                     'void crossLane() { sys.println("crossing=" + $sentry.jkxStartNavGoal("crossing")); }\n')
    try:
        log = run_course(q4, "vehicle-course-traffic", commands)
    finally:
        script.unlink()
    if restore and "loading a v" not in log:
        raise RuntimeError("Crossing traffic did not reload")
    if not re.search(r"^walkerGoal \d+ sentry crossing status=1", log, re.M):
        raise RuntimeError("Crossing walker failed to complete patrol")
    frames = [(int(t), float(v), float(x)) for t, v, x in re.findall(
        r"^drive (\d+) ride speed=(\S+) origin=(\S+)", log, re.M)]
    yields = re.findall(r"^pilotYield (\d+) ride to=sentry origin=(\S+)", log, re.M)
    if len(yields) != 1 or float(yields[0][1]) >= -1224 or "trafficContact " in log:
        raise RuntimeError(f"Expected a single pre-contact yield, got {yields}")
    start = int(yields[0][0])
    approach = [v for t, v, x in frames if t >= start and x < -1224]
    print(yields, approach)
    if not approach or min(approach) >= approach[0] or approach[-1] <= min(approach):
        raise RuntimeError("Pilot failed to brake and resume before the crossing")
    if restore and not re.search(r"pilotYield .*?loading a v.*?walkerGoal ", log, re.S):
        raise RuntimeError("Did not restore during traffic yielding")
    if not any(x > 1200 for _, _, x in frames):
        raise RuntimeError("Pilot failed to resume pursuit after traffic")


def pursuit_gates(q4, restore):
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                "set g_skill 1", "devmap jk3/vehicle_course", "waitMsec 1200", "god",
                "setviewpos -2150 -270 72 0 180 0",
                'spawn jk3_vehicle_swoop name ride angle 0 origin "-2600 -270 3" trace_vehicle 1 neverDormant 1',
                'spawn academy_hazardtrooper name scout team 1 origin "-2812 -270 4" angle 0 neverDormant 1',
                "waitMsec 4000", "setviewpos 2600 -270 72 0 180 0", "waitMsec 800"]
    if restore:
        commands += ["saveGame course_route", "wait 15", "loadGame course_route"]
    commands += ["waitMsec 9500", "quit"]
    log = run_course(q4, "vehicle-course-gates", commands)
    positions = [(float(x), float(y)) for x, y in re.findall(r"^drive \d+ ride speed=\S+ origin=(\S+) (\S+)", log, re.M)]
    print("gates", len(positions), positions[-1:])
    if "vehicleRoute " not in log or not all(
            any(start < x < start + 384 and (y < -328 or y > -216) for x, y in positions)
            for start in (-1792, 1152)):
        raise RuntimeError("Missing pilot navigation or clearance at a gate")
    if restore and "loading a v" not in log:
        raise RuntimeError("Pilot route did not reload")
    if not any(x > 2400 and abs(y + 270) < 150 for x, y in positions):
        raise RuntimeError("Pilot did not resume pursuit beyond both gates")


def pilot_loss(q4, restore, detour):
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                "set g_skill 1", "devmap jk3/vehicle_course", "waitMsec 1200", "god",
                "setviewpos -1600 -450 72 0 270 0",
                'spawn jk3_vehicle_swoop name ride angle 90 origin "-1600 -768 3" trace_vehicle 1 neverDormant 1',
                'spawn academy_hazardtrooper name scout team 1 origin "-1600 -980 4" angle 90 neverDormant 1',
                # Break contact after the pilot boards, before the swoop enters saber range.
                "waitMsec 4000" if detour else "waitMsec 2770"]
    if detour:
        commands += ["setviewpos -1600 1150 72 0 270 0", "waitMsec 900"]
    else:
        # Keep the target beyond a solid perimeter for the full occlusion deadline.
        commands += ["noclip", "setviewpos -1600 3000 72 0 270 0", "waitMsec 7000"]
    if restore:
        commands += ["saveGame course_loss", "wait 15", "loadGame course_loss"]
    commands += ["waitMsec 4500" if detour else "waitMsec 15000", "getviewpos", "quit"]
    log = run_course(q4, "vehicle-course-detour" if detour else "vehicle-course-loss", commands)
    if restore and "loading a v" not in log:
        raise RuntimeError("Pilot loss save did not load")
    if detour:
        positions = [(float(x), float(y)) for x, y in re.findall(r"^drive \d+ ride speed=\S+ origin=(\S+) (\S+)", log, re.M)]
        if not any(abs(y) < 240 and (x < -1816 or x > -1384) for x, y in positions):
            raise RuntimeError("Pilot failed to clear the gate")
        if not any(abs(x + 1600) < 150 and y > 1000 for x, y in positions):
            raise RuntimeError("Pilot did not resume pursuit")
        print("detour", len(positions), positions[-1])
        return
    losses = re.findall(r"pilot (\d+) scout lost contact ride owned=1", log)
    releases = re.findall(r"mount (\d+) ride released force=1", log)
    print("loss", losses, "release", releases)
    if len(losses) != 1 or releases != losses or not 23000 <= int(losses[0]) <= 25300:
        raise RuntimeError("Pilot did not retire after losing sight beyond the perimeter")


def sidearm(q4, side, restore):
    y = -370 if side == "left" else -1166
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                "set g_skill 1", "devmap jk3/vehicle_course", "waitMsec 1200", "god",
                "setviewpos -1250 -768 72 0 180 0",
                'spawn jk3_vehicle_swoop name ride angle 0 origin "-1700 -768 3" trace_vehicle 1 neverDormant 1',
                'spawn academy_saboteursniper pilot 1 name scout team 1 origin "-1980 -768 4" angle 0 neverDormant 1',
                "waitMsec 2140", f"setviewpos -1700 {y} 72 0 0 0", "waitMsec 2300", "quit"]
    if restore:
        commands[-2:-2] = ["waitMsec 400", "saveGame course_sidearm", "wait 15", "loadGame course_sidearm"]
    log = run_course(q4, "vehicle-course-side-" + side, commands)
    if restore and not re.search(r"pilotPose .*?Saved 'course_sidearm'.*?loading a v.*?vehicleShot ", log, re.S):
        raise RuntimeError("Did not restore during a mounted blaster attack")
    shots = re.findall(r"^pilotShot (\d+) scout side=(-?\d) alignment=(\S+) refire=(\d+)", log, re.M)
    poses = re.findall(r"^pilotPose (\d+) ride BOTH_VS_AT([LR])_G clip=(\d+)", log, re.M)
    velocity = re.findall(r"^pilotBolt \d+ scout velocity=(\S+) (\S+) (\S+)", log, re.M)
    print(shots, poses, velocity)
    sign = 1 if side == "left" else -1
    if len(velocity) != len(shots) or any(sign * float(y) <= abs(float(x)) for x, y, _ in velocity):
        raise RuntimeError("Pilot projectile did not leave on the selected side")
    if not shots or not poses or len(poses) != len(shots) or "WEAPON_SHOT actor=scout weapon=weapon_e11 alt=0" not in log:
        raise RuntimeError("Pilot sidearm or its attack animation missing")
    for i, (start, direction, alignment, refire) in enumerate(shots):
        if float(alignment) < -0.20 or float(alignment) > 0.20 or int(refire) <= 0:
            raise RuntimeError("Invalid pilot alignment or refire")
        if int(direction) != (-1 if side == "left" else 1) or poses[i][1] != side[0].upper():
            raise RuntimeError("Incorrect pilot shot direction")
        if i and int(start) < int(shots[i-1][0]) + int(shots[i-1][3]):
            raise RuntimeError("Repeated sidearm discharge during cooldown")
    if not re.search(r"^vehicleShot \d+ ride ", log, re.M):
        raise RuntimeError("Pilot failed to resume forward fire")


def pilot(q4, skill, mounted_clips):
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                f"set g_skill {skill}", "devmap jk3/vehicle_course", "waitMsec 1200", "god",
                "setviewpos -1250 -768 72 0 180 0",
                'spawn jk3_vehicle_swoop name ride angle 0 origin "-1700 -768 3" trace_vehicle 1 neverDormant 1',
                'spawn academy_hazardtrooper name scout team 1 origin "-1980 -768 4" angle 0 neverDormant 1',
                "waitMsec 1800", "listSpawnArgs scout", "setviewpos 150 -768 72 0 180 0", "waitMsec 7200", "getviewpos", "quit"]
    if mounted_clips:
        commands = [cmd.replace("spawn academy_hazardtrooper", "spawn academy_saboteursniper pilot 1")
                    for cmd in commands]
    log = run_course(q4, "vehicle-course-pilot", commands)
    if mounted_clips:
        entry = re.search(r"^boarding (\d+) ride BOTH_VS_MOUNT\w+ until=(\d+)", log, re.M)
        idle = re.search(r"^rider (\d+) ride pose=BOTH_VS_IDLE ", log, re.M)
        if not entry or not idle or not int(entry[1]) < int(entry[2]) <= int(idle[1]):
            raise RuntimeError("Pilot failed to finish the mounted entry pose")
    selected = re.findall(r"pilot (\d+) scout approach ride enemy (\w+)", log)
    mounted = re.findall(r"mount (\d+) ride driver scout", log)
    travel = [float(x) for x in re.findall(r"^drive \d+ ride speed=\S+ origin=(\S+)", log, re.M)]
    launches = re.findall(r"vehicleShot \d+ ride mount_swoop_laser muzzle=1 ammo=\d+ origin=\S+ \S+ ([-.\d]+)", log)
    if not launches or min(map(float, launches)) <= 0:
        raise RuntimeError(f"No valid pilot salvo or a launch below the lane {launches}")
    print("pilot", skill, selected[:3], mounted, "samples", len(travel), "max X", max(travel, default=None))
    if not selected or len(mounted) != 1 or not travel or max(travel) < -1450:
        raise RuntimeError("Pilot failed acquisition, boarding or pursuit")


def check_rider_turn(log, name):
    samples = re.findall(
        rf"^riderPose \d+ {re.escape(name)} yaw=(\S+) delta=(\S+) seatError=(\S+)", log, re.M)
    turns = [(float(delta), float(error)) for yaw, delta, error in samples if 10 <= float(yaw) <= 95]
    if len(turns) < 3 or any(abs(delta) > 0.1 or error > 0.1 for delta, error in turns):
        raise RuntimeError(f"Rider left the animated seat or turned against the mount: {samples}")


def rider_turn(q4, family):
    profile, _ = FAMILIES[family]
    if not profile.startswith("swoop") and profile not in ("tauntaun", "wildtauntaun"):
        raise ValueError("Choose a visible animal or speeder rider")
    commands = ["developer 1", "com_skipLoadingContinue 1", "devmap jk3/vehicle_course",
                "waitMsec 1200", "setviewpos -2700 -768 72 0 0 0",
                f'spawn jk3_vehicle_{profile} name ride angle 0 origin "-2500 -768 3" trace_vehicle 1 neverDormant 1',
                "waitMsec 450", "testVehicle ride enter", "waitMsec 2250",
                "openq4_testInput 1200 yaw 75", "waitMsec 1500", "testVehicle ride exit", "waitMsec 450", "quit"]
    check_rider_turn(run_course(q4, "vehicle-turn-" + family, commands), "ride")


def run(q4, family, restore, destroy, hud, fire, turbo=False):
    profile, radius = FAMILIES[family]
    label = "vehicle-course-" + family
    title = "jk2" if family == "legacy" else "jk3"
    legacy = family in {"legacy", "academy"}
    entity = profile if legacy else "jk3_vehicle_" + profile
    spawn = f"spawn {entity} name ride"
    speeder = profile.startswith("swoop")
    animal = profile in {"tauntaun", "wildtauntaun"}
    angles = "32 0 0" if speeder else "0"
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                f"devmap {title}/vehicle_course", "waitMsec 1200",
                f'{spawn} angle 0 origin "-2500 -768 3" trace_vehicle 1 neverDormant 1 focusLength_enter 80',
                "waitMsec 450", f"setviewpos {-2500-radius-28} -768 72 {angles}",
                "waitMsec 400", "openq4_viewReport",
                "openq4_testInput 160 use", "waitMsec 500", "openq4_viewReport",
                "openq4_testInput 2400 run forward 127", "waitMsec 2600", "openq4_viewReport",
                "openq4_testInput 100 jump", "waitMsec 800", "openq4_viewReport", "quit"]
    if legacy:
        # A nearby ground-level use must fail before the eye trace from the roof succeeds.
        at = commands.index("openq4_viewReport")
        commands[at:at] = ["openq4_testInput 160 use", "waitMsec 500",
                           "setviewpos -2500 -768 350 89 0 0", "waitMsec 550"]
    if family == "walker":
        # Hidden pilots wait 1500 ms even without a visible boarding clip.
        at = commands.index("openq4_testInput 160 use") + 1
        commands[at:at+1] = ["waitMsec 1650", "openq4_testInput 100 jump", "waitMsec 400"]
    if legacy and fire:
        at = commands.index("waitMsec 1200") + 1
        commands[at:at] = ["give weapons", "give ammo"]
    if fire:
        if animal:
            raise ValueError("Select an armed Academy profile")
        at = commands.index("openq4_testInput 2400 run forward 127")
        commands[at:at] = ["openq4_testInput 850 attack", "waitMsec 950"]
        if speeder:
            # Exercise the entire salvo after boarding and rising to the hover plane.
            # Finish holstering the rider weapon before timing the mounted bank.
            commands[at:at] = ["waitMsec 550", "weapon 0", "waitMsec 500"]
        if legacy:
            commands[at+2:at+2] = ["openq4_testInput 250 zoom", "waitMsec 350", "openq4_testInput 32 impulse 14", "waitMsec 600",
                                   "openq4_testInput 240 attack", "waitMsec 500", "openq4_testInput 240 zoom", "waitMsec 350"]
        elif family == "walker":
            commands[at+2:at+2] = ["openq4_testInput 250 zoom", "waitMsec 350"]
    if destroy:
        if legacy:
            raise ValueError("This ejection test requires a configurable mount")
        at = len(commands) - 4
        commands[at:] = ["set bse_debug 1", "damage ride 10000"]
        if restore and not animal:
            commands.extend(["waitMsec 600", "saveGame course_dying", "wait 15", "loadGame course_dying"])
        commands.extend(["waitMsec 5700", "openq4_viewReport", "quit"])
    elif restore:
        at = commands.index("waitMsec 2600")
        # Loading clears held input. A fresh legacy run starts with a stationary windup.
        duration = 2000 if family == "legacy" else 1000
        commands[at:at+1] = ["waitMsec 1400", "saveGame course_driver", "wait 15",
                              "loadGame course_driver", "wait 3", f"openq4_testInput {duration} run forward 127",
                              f"waitMsec {duration + 200}"]
    if family == "walker" and not destroy:
        # Jump must leave the pilot seated. Normal exit is Use.
        commands[-4] = "openq4_testInput 100 use"
    if hud and (restore or destroy):
        raise ValueError("Capture the HUD on the normal drive only")
    if hud:
        commands.insert(0, "set cg_hudStyle classic")
        at = commands.index("openq4_testInput 2400 run forward 127")
        commands[at+1:at+2] = ["waitMsec 1850", f'screenshot "screenshots/{label}.png"', "waitMsec 750"]
    if turbo:
        if family not in ("speeder", "red") or fire or hud or destroy:
            raise ValueError("Turbo requires the standard or red Swoop on a normal drive")
        at = commands.index("openq4_testInput 2400 run forward 127")
        commands[at:] = ["waitMsec 6000", "set bse_debug 1", "openq4_testInput 650 zoom forward 127", "waitMsec 700"]
        if restore:
            commands.extend(["saveGame course_boost", "wait 15", "loadGame course_boost", "wait 3"])
        commands.extend(["openq4_testInput 400 zoom forward 127", "waitMsec 1650", "quit"])
        log = run_course(q4, label, commands)
        bursts = re.findall(r"Playing effect: effects/jk3/ships/swoop_turbo_start at (.*)", log)
        sounds = re.findall(r"^mountSound (\d+) ride snd_turboStart started=1", log, re.M)
        frames = [(int(t), float(v), int(end)) for t, v, end in
                  re.findall(r"^drive (\d+) ride speed=(\S+) origin=.* turbo=([1-9]\d*)", log, re.M)]
        print(bursts, sounds, frames[:1], frames[-1:])
        ports = re.findall(r"^turboPort (\d+) ride [12] origin=(.*)", log, re.M)
        if len(bursts) != 2 or len(sounds) != 1 or [t for t, _ in ports] != sounds * 2 or len({o for _, o in ports}) != 2:
            raise RuntimeError("Expected one burst at each distinct exhaust and one start sound")
        if not frames or frames[0][1] <= 900 or len({end for _, _, end in frames}) != 1 or frames[-1][0] <= frames[0][2]:
            raise RuntimeError("Turbo did not carry one deadline through recharge rejection")
        if restore and not re.search(r"loading a v.*?^drive \d+ ride .* turbo=[1-9]", log, re.S | re.M):
            raise RuntimeError("Missing restored boost")
        return
    check_steps = (legacy or family == "walker" or animal) and not (restore or destroy or fire or hud)
    if check_steps:
        commands.insert(commands.index("openq4_testInput 2400 run forward 127"), "g_showFrameCmds 1")
    log = run_course(q4, label, commands)
    if legacy and len(re.findall(r"^mount \d+ ride driver ", log, re.M)) != 1:
        raise RuntimeError("Legacy walker must accept only the roof approach")
    if check_steps:
        # Frame traces strip trailing digits. Tauntauns use the VT gait bank.
        gait = "BOTH_VT_RUN_FWD" if animal else "BOTH_RUN"
        contacts = re.findall(rf"framecmd: anim={gait} frame=(\d+) cmd=sound_lower", log)
        expected = {"4", "14" if animal else "23"}
        if set(contacts) != expected:
            raise RuntimeError(f"Unexpected {gait} contacts on {family}: {contacts}")
        print(family, "lower-channel movement cues", contacts)
    if speeder or animal:
        pose = "BOTH_VT_MOUNT_B" if animal else "BOTH_VS_MOUNTJUMP_L"
        boarding = re.findall(rf"boarding (\d+) ride {pose} until=(\d+)", log)
        if len(boarding) != 1:
            raise RuntimeError(f"Check mounted pose {pose}")
        start, deadline = map(int, boarding[0])
        events = re.findall(r"^(?:drive|vehicleShot) (\d+) ride ", log, re.M)
        if deadline <= start or not events or min(map(int, events)) < deadline:
            raise RuntimeError(f"Premature vehicle control {boarding}, {events[:3]}")
    if speeder and not destroy:
        starts = re.findall(r"^exhaust (\d+) ride on bolts=2 start=(\S+) .* tip=(\S+) ", log, re.M)
        stops = re.findall(r"^exhaust (\d+) ride off", log, re.M)
        if not starts or len(starts) != len(stops) or any(float(end) >= float(base) for _, base, end in starts):
            raise RuntimeError(f"Check both rear-facing exhaust tags and throttle release {starts} {stops}")
        if int(starts[0][0]) < deadline or int(stops[-1]) <= int(starts[-1][0]):
            raise RuntimeError("Exhaust escaped valid driving interval")
        if restore and not re.search(r"loading a v.*?^exhaust \d+ ride on bolts=2", log, re.S | re.M):
            raise RuntimeError("Exhaust failed to rebuild from restored seat input")
    if animal and not destroy:
        release = int(re.search(r"mount (\d+) ride released force=0", log)[1])
        herd_ticks = [int(t) for t in re.findall(r"^herd (\d+) ride ", log, re.M)]
        if any(start <= t < release for t in herd_ticks) or not any(t >= release for t in herd_ticks):
            raise RuntimeError(f"Animal ownership mismatch {start}..{release}, {herd_ticks}")
    if fire and legacy:
        guns = re.findall(r"walkerShot \d+ ride legacy_shot_\w+ muzzle=(\d+)", log)
        expected_weapon = "weapon_e11" if family == "academy" else "weapon_bryar"
        final = log.split("openq4_viewReport:")[-1]
        if "weapon " + expected_weapon not in final:
            raise RuntimeError(f"Walker exit expected {expected_weapon}: {final[:160]}")
        print("guns", guns)
        if set(guns) != set("1234"):
            raise RuntimeError("Check legacy walker weapon switch")
    elif fire:
        shots = re.findall(r"vehicleShot (\d+) ride (\w+) muzzle=(\d+) ammo=(\d+)", log)
        print("shots", shots)
        # SP fires the first ready socket per command. The walker lasers each
        # wait strictly past 250 ms, the single Swoop laser past 100 ms.
        walker = family == "walker"
        expected = ["1", "2"] * 4 + ["4"] if walker else ["1"] * 8
        if [shot[2] for shot in shots] != expected:
            raise RuntimeError(f"Unexpected muzzle order {shots}")
        # Player zero gets the scaled shot definitions for both vehicle types.
        primary = "mount_player_atst_laser" if walker else "mount_player_swoop_laser"
        names = [primary] * 8 + (["mount_player_atst_rocket"] if walker else [])
        if [shot[1] for shot in shots] != names:
            raise RuntimeError(f"Unexpected player weapon {shots}")
        offsets = [i // 2 * 256 + i % 2 * 16 if walker else i * 112 for i in range(8)]
        if [int(shot[0]) - int(shots[0][0]) for shot in shots[:8]] != offsets:
            raise RuntimeError(f"Incorrect interval {shots}")
        # The first spent round recharges next tick, then every 500/200 ms.
        rounds = [49, 49, 48, 47, 46, 46, 45, 44, 19] if walker else [1999, 1999, 1999, 1998, 1998, 1997, 1997, 1996]
        if [int(shot[3]) for shot in shots] != rounds:
            raise RuntimeError(f"Unexpected weapon bank recharge {shots}")
    reports = re.findall(r"openq4_viewReport: \d+ origin ([-\d.]+).*? vehicle (\d+)", log)
    if [v for _, v in reports] != ["0", "1", "1", "0"]:
        raise RuntimeError(f"Unexpected seat sequence {reports}")
    if restore and not (destroy and animal) and not re.search(r"loading a v\d+ savegame", log):
        raise RuntimeError("Driver reload did not run")
    if float(reports[2][0]) - float(reports[1][0]) < 200:
        raise RuntimeError(f"No forward travel {reports}")
    if legacy and not restore and not 300 <= float(reports[2][0]) - float(reports[1][0]) <= 360:
        raise RuntimeError(f"Check walker run-start displacement {reports}")
    if family == "speeder" and not restore:
        cruise = [float(z) for z in re.findall(r"^drive \d+ ride speed=900\.0 origin=\S+ \S+ (\S+)", log, re.M)]
        # The 250 ms log clock is independent of takeoff. Measure the final
        # second of cruise, after the initial rise to the support plane.
        settled = cruise[-4:]
        if len(settled) != 4 or min(settled) < 25 or max(settled) > 29 or max(settled) - min(settled) > 2:
            raise RuntimeError(f"Unstable flat-lane hover {cruise}")
    print(family, [line for line in log.splitlines() if "openq4_viewReport:" in line or "mount " in line][-6:])
    if destroy:
        events = re.findall(r"mount (\d+) ride destroyed occupied=(\d+)", log)
        releases = re.findall(r"mount (\d+) ride released force=(\d+)", log)
        if len(events) != 1 or events[0][1] != "0" or releases != [(events[0][0], "1")]:
            raise RuntimeError(f"Check forced ejection before destruction {releases} {events}")
        # EjectAll leaves campaign pilots alive even when killRiderOnDeath is set.
        ejected = re.findall(r"mountEject (\d+) ride health=(-?\d+) noRagTime=-1", log)
        if len(ejected) != 1 or ejected[0][0] != events[0][0] or int(ejected[0][1]) <= 0:
            raise RuntimeError(f"Check pilot before explosion {ejected} {events}")
        explosions = re.findall(r"Playing effect: effects/jk3/ships/(\w+) at ", log)
        expected = "ship_explosion2" if family in ("walker", "red", "cin") else "swoop_explosion"
        if explosions != ([] if animal else [expected]):
            raise RuntimeError(f"Incorrect destruction effect sequence {explosions}")
        final = log.split("openq4_viewReport:")[-1]
        # The walker still has a separate 1000-damage, 400-unit blast.
        if ("weapon none" if family == "walker" else "weapon weapon_saber") not in final:
            raise RuntimeError(f"Unexpected rider outcome {events} {final[:160]}")
        # Animals die immediately. Campaign armor failure rolls one deadline
        # even across a reload, independently of the arena profile delay.
        deadlines = re.findall(r"mount (\d+) ride destruction deadline=(\d+)", log)
        if len(deadlines) != (0 if animal else 1):
            raise RuntimeError(f"Unexpected destruction schedule {deadlines}")
        if not animal:
            start, end = deadlines[0]
            if not 4000 <= int(end) - int(start) <= 5500 or not 0 <= int(events[0][0]) - int(end) <= 16:
                raise RuntimeError(f"Unexpected deadline {start} {end} {events}")
        return
    if not re.search(r"mount \d+ ride driver ", log) or not re.search(r"mount \d+ ride released force=0", log):
        raise RuntimeError(f"Check {label}.log")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--turbo", action="store_true")
    parser.add_argument("--family", choices=FAMILIES, default="walker")
    parser.add_argument("--restore", action="store_true")
    parser.add_argument("--destroy", action="store_true")
    parser.add_argument("--hud", action="store_true")
    parser.add_argument("--pilot", action="store_true")
    parser.add_argument("--sidearm", choices=("left", "right"))
    parser.add_argument("--pilot-clips", action="store_true")
    parser.add_argument("--skill", type=int, choices=(0, 1, 2), default=1)
    parser.add_argument("--fire", action="store_true")
    parser.add_argument("--idle", action="store_true")
    parser.add_argument("--hunt-gate", choices=("jk2", "jk3"))
    parser.add_argument("--gate", choices=("jk2", "jk3"))
    parser.add_argument("--patrol", choices=("jk2", "jk3"))
    parser.add_argument("--autonomous", choices=("jk2", "jk3"))
    parser.add_argument("--queue", action="store_true")
    parser.add_argument("--opposing", action="store_true")
    parser.add_argument("--reverse-order", action="store_true")
    parser.add_argument("--pilot-brake", action="store_true")
    parser.add_argument("--traffic", action="store_true")
    parser.add_argument("--gates", action="store_true")
    parser.add_argument("--detour", action="store_true")
    parser.add_argument("--interrupt-boarding", action="store_true")
    parser.add_argument("--sound", action="store_true")
    parser.add_argument("--reticle", action="store_true")
    parser.add_argument("--saber", action="store_true")
    parser.add_argument("--rider-blaster", action="store_true")
    parser.add_argument("--rider-turn", action="store_true")
    parser.add_argument("--jump-off", action="store_true")
    parser.add_argument("--transfer", choices=("left", "right", "away", "brake", "confused"))
    parser.add_argument("--ram", choices=("left", "right"))
    parser.add_argument("--crash", action="store_true")
    parser.add_argument("--armed-crash", choices=("right", "left", "cut"))
    parser.add_argument("--bank", action="store_true")
    parser.add_argument("--ramp", action="store_true")
    parser.add_argument("--components", choices=("jk2", "jk3"))
    parser.add_argument("--impact", action="store_true")
    parser.add_argument("--reactions", action="store_true")
    parser.add_argument("--herd", action="store_true")
    parser.add_argument("--loss", action="store_true")
    parser.add_argument("--pair", action="store_true")
    args = parser.parse_args()
    if args.rider_turn:
        rider_turn(args.q4, args.family)
    elif args.components:
        components(args.q4, args.components, args.restore)
    elif args.interrupt_boarding:
        interrupt_boarding(args.q4, args.family, args.restore)
    elif args.sound:
        sound(args.q4, args.family, args.restore)
    elif args.reticle:
        reticle(args.q4, args.family)
    elif args.rider_blaster:
        rider_blaster(args.q4, args.family, args.restore)
    elif args.saber:
        rider_saber(args.q4, args.family, args.restore, args.impact)
    elif args.jump_off:
        jump_off(args.q4, args.family)
    elif args.transfer:
        transfer(args.q4, args.transfer, args.restore)
    elif args.ram:
        ram(args.q4, args.ram, args.restore)
    elif args.crash or args.armed_crash:
        crash(args.q4, args.armed_crash)
    elif args.bank:
        bank(args.q4)
    elif args.ramp:
        ramp(args.q4)
    elif args.impact:
        impact(args.q4, args.family)
    elif args.reactions:
        reactions(args.q4, args.restore)
    elif args.herd:
        herd(args.q4, args.restore)
    elif args.queue:
        queue(args.q4, args.restore, args.reverse_order)
    elif args.opposing:
        opposing(args.q4, args.restore, args.reverse_order)
    elif args.pilot_brake:
        pilot_brake(args.q4, args.restore)
    elif args.traffic:
        traffic(args.q4, args.restore)
    elif args.gates:
        pursuit_gates(args.q4, args.restore)
    elif args.loss or args.detour:
        pilot_loss(args.q4, args.restore, args.detour)
    elif args.pair:
        pursuit(args.q4, args.restore)
    elif args.hunt_gate:
        hunt_gate(args.q4, args.hunt_gate, args.restore)
    elif args.gate:
        gate(args.q4, args.gate, args.restore)
    elif args.patrol:
        patrol(args.q4, args.patrol, args.restore, args.idle)
    elif args.autonomous:
        autonomous(args.q4, args.autonomous, args.skill)
    elif args.sidearm:
        sidearm(args.q4, args.sidearm, args.restore)
    elif args.pilot or args.pilot_clips:
        pilot(args.q4, args.skill, args.pilot_clips)
    else:
        run(args.q4, args.family, args.restore, args.destroy, args.hud, args.fire, args.turbo)
