# Copyright (C) 2026 JKX
"""Autonomous Academy specialist attacks against a stationary actor in Yavin1b."""
import argparse
import math
import re
from pathlib import Path

from jkx_academy_force import PROFILE, ROOT, RUNTIME, native_run
from jkx_actor_session import actor_session


GROUPS = {
    "staff": (("tusken", 47), ("noghri", 43), ("tuskensniper", 320)),
    "pursuit": (),
    "routes": (),
    "wide": (),
    "restore": (),
    "interrupt": (),
    "air": (),
    "counter": (),
    "resist": (),
    "bounty": (("boba_fett", 420), ("boba_fett", 100)),
    "rocket": (("rockettrooper2officer", 420), ("rockettrooper2", 420)),
    "lane": (),
    "shove": (),
    "perch": (),
    "flank": (),
    "backoff": (),
    "heavy": (("hazardtrooper", 420), ("hazardtrooperconcussion", 420)),
    "cloak": (("saboteursniper", 420),),
    "ranged": (("saboteursniper", 420), ("gran2", 53), ("gran", 380)),
}


def verify_pursuit(group, log):
    print(*re.findall(r"(?:JK3_JUMP|JK3_BOBA_POINT|testMission: name=(?:jumper|fett)).*", log), sep="\n")
    blocked, ballistic, powered = re.split(r"JUMP_(?:BALLISTIC|POWERED)", log)
    # Visible, stationary opposition need not reach the arc solver on
    # every tick. Check the observed decision and retain the timer trace.
    assert "actor=jumper enemy=mark visible=1" in blocked
    assert "testMission: name=barrier health=0 hidden=0 contents=1" in blocked
    assert "JK3_JUMP actor=jumper" not in blocked and "JUMP_CHECK " in blocked
    assert "legsClip=idle torsoClip=idle" in blocked
    for trial in (ballistic, powered):
        assert trial.count("JK3_JUMP actor=jumper") == 1
        poses = re.findall(r"testMissionAnim: name=jumper .*?legsClip=(\w+) torsoClip=(\w+)", trial)
        assert poses == [("BOTH_FORCEJUMP1", "BOTH_FORCEJUMP1"), ("idle", "idle")], poses
    assert "JK3_JET actor=jumper start=" not in ballistic
    assert "JK3_JET actor=jumper start=" in powered
    flight, landing = [list(map(float, s.split())) for s in re.findall(r"testMission: name=jumper .*?origin=\((.*?)\)", ballistic)]
    assert flight[2] > 933 and landing[0] > 418 and abs(landing[2] - 900) < 2
    assert "JK3_BOBA_POINT actor=fett goal=distant" not in log
    assert "JK3_BOBA_POINT actor=fett goal=refuge respawn=0" in log
    assert "testMission: name=fett health=1 hidden=1" in log
    if group == "restore":
        _, log = re.split(r"loading a v\d+ savegame", log)
    assert log.count("JK3_BOBA_POINT actor=fett goal=refuge respawn=1") == 1
    assert "JK3_BOBA actor=fett count=1" in log
    assert "testMission: name=fett health=400 hidden=0" in log.split("goal=refuge respawn=1")[-1]


def verify_interrupt(log):
    print(*re.findall(r"(?:JK3_BOBA_INTERRUPT|EVASION_STATE).*", log), sep="\n")
    cases = re.split(r"EVASION_\d+ ", log)[1:]
    assert len(cases) == 6
    kinds = set()
    for index, case in enumerate(cases):
        assert case.count("JK3_BOBA_COUNTER actor=receiver ") == 1
        states = re.findall(r"EVASION_STATE end=(\d*) roll=(\d*) hull=(\d*) clip=(\w*)", case)
        assert f"Saved 'academy_fett_evade_{index}'" in case and "TAKEOVER bs_cinematic" in case
        assert len(states) >= 3
        if states[0][0]:
            poses = re.findall(r"testMissionAnim: name=receiver .*?start=(\d+) end=(-?\d+) legsClip=(\w+) torsoClip=(\w+)", case)
            assert len(poses) == 3 and poses[0] == poses[1] and states[0] == states[-2]
            assert poses[0][2:] == (states[0][3],) * 2 and states[0][3] not in poses[2][2:]
            if states[0][3].startswith("BOTH_ROLL"):
                assert states[0][1:3] == ("1", "1")
            kinds.add(states[0][3].split("_")[1])
            assert "JK3_BOBA_INTERRUPT actor=receiver " in case
        assert all(value in ("", "0") for value in states[-1]), states
    assert {"ROLL", "FLIP"} <= kinds


def run(q4, skill, group):
    label = f"academy-infantry-{group}-{skill}"
    cfg = PROFILE / "jkx/configs" / (label + ".cfg")
    commands = ["developer 1", "d_ai 3", "d_weapon 2", f"g_skill {skill}", "ai_debugActions *", "g_debugWeapon 1",
                "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                "devmap jk3/yavin1b", "waitMsec 10000", "god", "notarget",
                'spawn func_static name floor_probe angle 0 origin "294 -4843 900" mins "-1200 -1200 -10" maxs "1200 1700 0" solid 1',
                "setviewpos 294 -4843 978 3 0 0"]
    if group == "resist":
        commands += ["setviewpos 300 -4643 971 0 0 0", "waitMsec 500",
                     f'testMission call preparePush "configs/{label}.script"', "waitMsec 500"]
        for rank, impulse, yaw in ((1, 54, 180), (2, 54, 180), (3, 54, 180), (3, 55, 180), (3, 54, 0), (3, 55, 0)):
            commands += [f"echo HAZARD_{rank}", f"testMission call setPush{rank}", "wait 4"]
            commands += [f'spawn academy_hazardtrooper name receiver team 1 origin "440 -4643 905" angle {yaw} neverDormant 1',
                         "waitMsec 550", f"openq4_testInput 100 impulse {impulse} aim receiver", "waitMsec 280",
                         "testMission receiver", "waitMsec 1200", "remove receiver", "waitMsec 700"]
    if group == "interrupt":
        commands += ["setviewpos 300 -4643 971 0 0 0", "waitMsec 500",
                     f'testMission call preparePush "configs/{label}.script"', "waitMsec 500"]
        for index, impulse in enumerate((54, 54, 54, 55, 55, 55)):
            commands += [f"echo EVASION_{index}",
                         'spawn academy_boba_fett name receiver team 1 ignore_enemies 1 origin "440 -4643 905" angle 180 neverDormant 1',
                         "waitMsec 550", f"openq4_testInput 100 impulse {impulse} aim receiver", "waitMsec 200",
                         "testMission receiver", "testMission call inspectEvade"]
            # The random draw selecting a roll is not tied to an impulse index.
            slot = f"academy_fett_evade_{index}"
            commands += [f"saveGame {slot}", "wait 15", f"loadGame {slot}", "wait 3",
                         "testMission receiver", "testMission call inspectEvade"]
            commands += ["testMission call interruptEvade", "waitMsec 180", "testMission receiver",
                         "testMission call inspectEvade", "waitMsec 1000", "remove receiver", "waitMsec 700"]
    if group == "air":
        commands += ["setviewpos 180 -4790 971 0 90 0", "waitMsec 500",
                     f'testMission call preparePush "configs/{label}.script"',
                     'spawn rosh_penin_noforce name victim team 0 ignore_enemies 1 health 500 origin "600 -4643 905" angle 180 passive 1 neverDormant 1',
                     "waitMsec 500", 'spawn academy_boba_fett name hunter team 1 origin "180 -4643 905" angle 0 neverDormant 1',
                     # A vertical impulse by itself does not request jet flight. Raven's
                     # falling trigger starts the pack on contact with a jet-capable NPC.
                     "waitMsec 300", 'spawn world_hurt name flight_zone origin "180 -4643 975" mins "-48 -48 -40" maxs "48 48 100" spawnflags 36',
                     "testMission call launchHunter", "waitMsec 450", "remove flight_zone", "testMission hunter",
                     "openq4_testInput 100 impulse 55 aim hunter",
                     "waitMsec 32", "testMission call readPush", "waitMsec 268", "testMission hunter", "remove hunter", "remove victim",
                     "waitMsec 1600", "setviewpos 600 -4643 971 0 180 0", "notarget", "waitMsec 500",
                     'spawn academy_rockettrooper2officer name officer team 1 origin "180 -4643 905" angle 0 neverDormant 1',
                     # Isolate a held Force jump from the contextual saber flip-stab.
                     "give weapons", "weapon 2", "waitMsec 1600", "openq4_testInput 1500 jump", "waitMsec 80",
                     "testMission player1", "waitMsec 420", "testMission player1",
                     "waitMsec 2000", "testMission player1", "testMission officer"]
    if group == "counter":
        commands += ["setviewpos 300 -4643 971 0 0 0", "waitMsec 500",
                     f'testMission call preparePush "configs/{label}.script"', "waitMsec 500", "testMission player1", "testMission call readPush"]
        for yaw in (0, 90, 180, 270, 180, 180):
            commands += [f'spawn academy_boba_fett name receiver team 1 ignore_enemies 1 origin "440 -4643 905" angle {yaw} neverDormant 1',
                         # Sample the cast before regeneration, then sample the pose at 280 ms.
                         "waitMsec 550", "openq4_testInput 100 impulse 54 aim receiver", "waitMsec 32",
                         "testMission call readPush", "waitMsec 248", "testMission receiver", "testMission player1",
                         "waitMsec 1200", "remove receiver", "waitMsec 700"]
    for role, gap in GROUPS[group]:
        flags = "no_groups 1" if group == "heavy" else ""
        if group == "cloak":
            flags = "spawnflags 16"
        if role == "tuskensniper":
            flags = "spawnflags 2"  # SPF_NO_HIDE isolates the opening warning sequence
        duration = 13000 if role == "tuskensniper" else 5000
        if group in ("rocket", "ranged", "cloak"):
            # Saboteurs and Grans also use the cautious scan.
            # Both troopers can spend 8.5 s identifying a stationary target
            # before attackDelay. Leave time to observe two officer hover
            # decisions or the ground trooper's guided rocket sequence.
            duration = 16000
        commands += [f"echo BEGIN_{role}_{gap}",
                     'spawn rosh_penin_noforce name victim team 0 ignore_enemies 1 health 500 origin "600 -4643 905" angle 180 passive 1 neverDormant 1',
                     "waitMsec 500", "testMission victim",
                     f'spawn academy_{role} name hunter {flags} team 1 origin "{600-gap} -4643 905" angle 0 neverDormant 1',
                     f"waitMsec {duration}", "testMission hunter", "testMission victim"]
        if group == "cloak":
            commands += [f'testMission call releaseCloak "configs/{label}.script"', "waitMsec 300"]
        commands += ["remove hunter", "remove victim", "waitMsec 2000"]
    if group == "backoff":
        commands += [
            'spawn rosh_penin_noforce name victim team 0 ignore_enemies 1 health 500 origin "600 -4643 905" angle 180 passive 1 neverDormant 1',
            "waitMsec 500",
            'spawn academy_rockettrooper2officer name officer team 1 health 50 origin "544 -4643 905" angle 0 neverDormant 1',
            "waitMsec 2000", "testMission officer"]
    if group == "heavy":
        commands += [
            'spawn rosh_penin_noforce name partner team 0 ignore_enemies 1 health 5000 origin "600 -4643 905" angle 180 passive 1 neverDormant 1',
            # Spawn the lower rank first. The officer must take command,
            # then the surviving crewman must recover when the officer goes.
            'spawn academy_hazardtrooper name wing no_groups 1 origin "180 -4643 905" angle 0 neverDormant 1',
            'spawn academy_hazardtrooperofficer name captain no_groups 1 origin "60 -4543 905" angle 0 neverDormant 1',
            "waitMsec 3500", "remove captain", "waitMsec 1500", "testMission wing"]
    if group in ("pursuit", "restore"):
        commands += [
            'spawn func_static name barrier origin "390 -4643 900" mins "-12 -120 0" maxs "12 120 33" solid 1',
            # A stationary humanoid fills the landing hull. Keep this
            # rejection separate from the lower astromech and jet handoff.
            'spawn rosh_penin_noforce name mark team 0 follow_distance 900 ignore_enemies 1 health 5000 origin "600 -4643 905" angle 180 passive 1 neverDormant 1',
            'spawn academy_rockettrooper2 name jumper team 1 origin "180 -4643 905" angle 0 neverDormant 1',
            "waitMsec 200", f'testMission call challengeMark "configs/{label}.script"',
            "waitMsec 1500", "testMission jumper", "testMission mark", "testMission barrier",
            f'testMission call sampleJump "configs/{label}.script"',
            "remove jumper", "remove mark", "wait 15"]
        for mode, recharge in (("BALLISTIC", 999999), ("POWERED", 0)):
            commands += [f"echo JUMP_{mode}",
                         'spawn academy_r2d2 name mark team 0 ignore_enemies 1 health 5000 origin "600 -4643 905" angle 180 passive 1 neverDormant 1',
                         f'spawn academy_rockettrooper2 name jumper team 1 origin "180 -4643 905" angle 0 neverDormant 1 jetRecharge {recharge}',
                         "waitMsec 200", "testMission call challengeMark", "waitMsec 600", "testMission jumper",
                         # Vacate the arrival point after takeoff so the
                         # ballistic trial lands on the floor, not the droid.
                         "remove mark", "waitMsec 1600", "testMission jumper", "remove jumper", "wait 15"]
        commands += [
            "waitMsec 2000", "setviewpos 294 -4843 510 90", "waitMsec 1000",
            'spawn func_static name distant combat_point 1 spawnflags 2 solid 0 origin "502 -4656 385"',
            'spawn func_static name refuge combat_point 1 spawnflags 2 solid 0 origin "338 -4656 370"',
            'spawn rosh_penin_noforce name bait team 0 ignore_enemies 1 follow_distance 900 health 5000 origin "224 -4656 315" angle 0 passive 1 neverDormant 1',
            'spawn academy_boba_fett name fett team 1 no_acrobatics 1 origin "368 -4656 345" angle 180 neverDormant 1',
            "waitMsec 900", "testMission fett", "damage fett 900 damage_boba_flame", "waitMsec 2000",
            "testMission fett", "waitMsec 16000", "testMission fett"]
        if group == "restore":
            commands[-2:-2] = ["saveGame academy_boba_escape", "wait 15", "loadGame academy_boba_escape"]
    if group in ("routes", "wide"):
        width = 40 if group == "wide" else 28
        commands += ["setviewpos 294 -4843 510 90", "waitMsec 1000",
                     'spawn func_static name perch combat_point 1 solid 0 origin "470 -4740 370"',
                     'spawn func_static name perch2 combat_point 1 solid 0 origin "460 -4572 370"',
                     'spawn func_static name perch3 combat_point 1 solid 0 origin "445 -4716 390"']
        for role in ("saboteursniper", "gran"):
            commands += [f"echo ROUTE_{role}",
                         'spawn rosh_penin_noforce name mark team 0 ignore_enemies 1 follow_distance 900 health 5000 origin "224 -4656 315" angle 0 passive 1 neverDormant 1',
                         f'spawn academy_{role} name scout spawnflags 2 team 1 no_enemy_chase 0 origin "502 -4656 360" angle 180 neverDormant 1',
                         "waitMsec 2200", "testMission scout",
                         f'spawn func_static name barrier angle 0 origin "406 -4656 320" mins "-10 -{width} -40" maxs "10 {width} 150" solid 1', "testMission barrier",
                         "waitMsec 6000", "testMission scout", "remove barrier", "remove mark", "remove scout", "waitMsec 1000"]
    if group == "perch":
        commands += ["setviewpos 294 -4843 510 90", "waitMsec 1000",
                     'spawn func_static name rim combat_point 1 spawnflags 32 solid 0 origin "445 -4716 390"',
                     'spawn func_static name ridge combat_point 1 spawnflags 32 solid 0 origin "445 -4770 409"',
                     'spawn rosh_penin_noforce name mark team 0 ignore_enemies 1 health 5000 follow_distance 900 origin "224 -4656 315" angle 0 passive 1 neverDormant 1',
                     'spawn academy_boba_fett name fett team 1 bobaCount 5 no_enemy_chase 1 Boba_TacticsSelect 99999 no_acrobatics 1 origin "502 -4656 385" angle 180 neverDormant 1',
                     "waitMsec 650", 'spawn func_static name screen angle 0 origin "406 -4656 318" mins "-10 -23 -40" maxs "10 23 122" solid 1',
                     f'testMission call obscure "configs/{label}.script"', "waitMsec 2000", "testMission call releaseFett",
                     "waitMsec 4200", "testMission fett", "remove screen", "waitMsec 22800", "testMission fett"]
    if group == "flank":
        commands += ["setviewpos 294 -4843 510 90", "waitMsec 1000",
                     'spawn func_static name perch3 combat_point 1 solid 0 origin "445 -4716 390"',
                     'spawn rosh_penin_noforce name mark team 0 ignore_enemies 1 follow_distance 900 health 5000 origin "224 -4656 315" angle 0 passive 1 neverDormant 1']
        for name, x, y, z in (("south", 445, -4770, 409), ("north", 490, -4580, 380), ("west", 408, -4656, 370)):
            commands.append(f'spawn func_static name {name} combat_point 1 solid 0 origin "{x} {y} {z}"')
        for index, (x, y) in enumerate(((502, -4656), (552, -4716), (552, -4596), (607, -4716), (607, -4596))):
            commands.append(f'spawn academy_hazardtrooper name squad{index} no_groups 1 team 1 origin "{x} {y} 412" angle 180 neverDormant 1')
        commands += ["waitMsec 5500", "testMission squad4", "waitMsec 5000", "testMission squad4", "waitMsec 10000", "testMission squad4", "remove squad0", "waitMsec 1000", "testMission squad4"]
    if group == "shove":
        commands += [
            'spawn rosh_penin_noforce name mark team 0 ignore_enemies 1 health 5000 origin "600 -4643 905" angle 180 passive 1 neverDormant 1',
            "waitMsec 500",
            'spawn academy_hazardtrooper name guard no_groups 1 origin "563 -4643 905" angle 0 neverDormant 1',
            "waitMsec 780", "testMission mark", "waitMsec 2220", "testMission guard", "testMission mark"]
    if group == "lane":
        commands += [
            'spawn rosh_penin_noforce name mark team 0 follow_distance 1000 ignore_enemies 1 health 5000 origin "600 -4643 905" angle 180 passive 1 neverDormant 1',
            'spawn academy_hazardtrooper name front no_groups 1 origin "380 -4643 905" angle 0 neverDormant 1',
            'spawn academy_hazardtrooper name rear no_groups 1 hold_disable_enemy_proximity 1 origin "180 -4643 905" angle 0 neverDormant 1',
            "waitMsec 4500", "testMission front", "testMission rear", "remove front", "waitMsec 4000"]
    commands += ["quit"]
    with cfg.open("x", encoding="ascii") as output:
        output.write("\n".join(commands) + "\n")
    if group in ("pursuit", "restore"):
        # RT_CheckJump requires an enemy. Sight alone can leave the actor
        # evaluating a suspicious target for longer than the jump trial.
        with cfg.with_suffix(".script").open("x", encoding="ascii") as script:
            script.write('void challengeMark() { entity bot = sys.getEntity("jumper"); bot.setEnemy(sys.getEntity("mark")); }\n')
            script.write('void sampleJump() { entity bot = sys.getEntity("jumper"); sys.println("JUMP_CHECK next=" + bot.getKey("jumpNextCheckTime") + " until=" + bot.getKey("waypointJumpTime")); }\n')
    if group == "cloak":
        with cfg.with_suffix(".script").open("x", encoding="ascii") as script:
            script.write('void releaseCloak() { entity bot = sys.getEntity("hunter"); sys.println("RELEASE_CLOAK"); bot.jkxSetActor("SET_SHIELDS",0); bot.jkxSetActor("SET_CLOAK",0); }\n')
    if group == "perch":
        with cfg.with_suffix(".script").open("x", encoding="ascii") as script:
            script.write('void obscure() { entity wall = sys.getEntity("screen"); wall.setContents(3); }\n')
            script.write('void releaseFett() { entity actor = sys.getEntity("fett"); actor.setKey("no_enemy_chase","0"); actor.setKey("Boba_TacticsSelect","0"); }\n')
    if group in ("counter", "resist", "interrupt", "air"):
        with cfg.with_suffix(".script").open("x", encoding="ascii") as script:
            if group == "air":
                script.write("void launchHunter() { entity bot = sys.getEntity(\"hunter\"); bot.setLinearVelocity('0 0 400'); }\n")
            if group == "interrupt":
                # NPC_RunBehavior dispatches Boba before forced march. Only
                # cinematic ownership takes precedence over his counter.
                script.write('void interruptEvade() { entity bot = sys.getEntity("receiver"); bot.jkxSetActor("SET_BEHAVIOR_STATE",7); sys.println("TAKEOVER " + bot.getKey("behavior")); }\n')
                script.write('void inspectEvade() { entity bot = sys.getEntity("receiver"); sys.println("EVASION_STATE end=" + bot.getKey("bobaEvadeUntil") + " roll=" + bot.getKey("bobaRolling") + " hull=" + bot.getKey("crouch_hull_applied") + " clip=" + bot.getKey("specialistClip")); }\n')
            for rank in (1, 2, 3):
                script.write(f'void setPush{rank}() {{ $player1.setKey("force_push_level","{rank}"); }}\n')
            script.write('void preparePush() { $player1.setKey("force_jump_level","3"); $player1.setKey("force_push_level","3"); $player1.setKey("force_pull_level","3"); $player1.setKey("forcePower","100"); }\nvoid readPush() { sys.println("PUSH_TEST rank=" + $player1.getKey("force_push_level") + " energy=" + $player1.getKey("forcePower") + " ready=" + $player1.getKey("force_throw_ready")); }\n')
    try:
        (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label, actor_session(cfg),
                         420 if group == "interrupt" else 180, render_api="vulkan", visible=False)
    finally:
        cfg.unlink(missing_ok=True)
        if group in ("counter", "resist", "interrupt", "air", "perch", "cloak", "restore", "pursuit"):
            cfg.with_suffix(".script").unlink(missing_ok=True)
    assert not re.search(r"WARNING: .*file effects/jk3/(?:boba|rockettrooper)/.*\.fx, line", log)
    if group == "backoff":
        impulses = re.findall(r"JK3_BACKOFF actor=officer distance=([\d.]+) speed=([\d.]+)", log)
        print("retreat", impulses)
        assert impulses and all(float(d) < 128 and float(v) == 50 + 10 * skill for d, v in impulses)
        assert "JK3_JET actor=officer" in log
    if group in ("routes", "wide"):
        print(*re.findall(r"(?:JK3_RELOCATE|testMission: name=scout).*", log), sep="\n")
        for sniper in (0, 1):
            after_move = log.split(f"JK3_RELOCATE actor=scout goal=perch3 sniper={sniper}", 1)[1].split("ROUTE_")[0]
            assert re.search(r"JK3_RANGED actor=scout t=\d+ los=1", after_move)
            assert "scout: attack " in after_move
            weapon = "disruptor" if sniper else "thermal"
            assert f"WEAPON_SHOT actor=scout weapon=weapon_{weapon} " in after_move
    if group == "resist":
        print(*re.findall(r"JK3_HAZARD_PUSH.*", log), sep="\n")
        first, rest = log.split("HAZARD_1", 1)[1].split("HAZARD_2", 1)
        assert "ST_PAIN " not in first and "JK3_HAZARD_PUSH" not in first
        pause = re.search(r"JK3_HAZARD_PUSH actor=receiver t=(\d+) pull=0 speed=0 until=(\d+)", rest)
        assert pause and 1500 <= int(pause[2]) - int(pause[1]) <= 2500
        assert re.findall(r"JK3_HAZARD_PUSH .*?speed=(-?\d+)", log) == ["0", "-40", "80", "80", "-40"]
        assert re.findall(r"testMissionAnim: name=receiver .*?legsClip=BOTH_PAIN(\d)", log) == ["1", "4", "4", "1"]
    if group == "interrupt":
        verify_interrupt(log)
    if group == "air":
        print(*re.findall(r"(?:JK3_BOBA_COUNTER|JK3_JET|JK3_HOVER_JUMP|PUSH_TEST).*", log), sep="\n")
        assert "JK3_BOBA_COUNTER actor=hunter flying=1" in log
        before, after = log.split("JK3_BOBA_COUNTER actor=hunter flying=1", 1)
        assert "JK3_JET actor=hunter" in before and "PUSH_TEST rank=3 energy=85" in after
        pose = re.search(r"testMissionAnim: name=hunter .*?legsClip=(\S+) torsoClip=(\S+)", after)
        assert pose and all("KNOCKDOWN" not in clip for clip in pose.groups())
        heights = re.findall(r"JK3_HOVER_JUMP actor=officer t=\d+ target=([.\d]+) takeoff=([.\d]+)", log)
        assert len(heights) >= 3 and len({floor for _, floor in heights}) == 1
        assert max(float(z) - float(floor) for z, floor in heights) > 100
    if group == "counter":
        requests = re.findall(r"JK3_BOBA_COUNTER actor=receiver force=1 side=(\d+) evade=(\d+) choice=(\d+)", log)
        print("Boba counters", requests)
        poses = re.findall(r"testMissionAnim: name=receiver .*?legsClip=(\S+) torsoClip=(\S+)", log)
        assert len(requests) == len(poses) == 6 and "PUSH_TEST rank=3 energy=85" in log
        for (side, evade, choice), (legs, torso) in zip(requests, poses):
            if evade != "0":
                expected = ("BOTH_ROLL_" if choice == "1" else "BOTH_FLIP_") + "FBLR"[int(side)]
            else:
                expected = "BOTH_RESISTPUSH" if choice == "0" else "BOTH_KNOCKDOWN"
            assert legs.startswith(expected) and legs == torso, (expected, legs, torso)
    if group == "perch":
        print(*re.findall(r"JK3_BOBA.*", log), sep="\n")
        visits = log.split("JK3_BOBA_POINT actor=fett goal=")[1:]
        assert len(visits) >= 2 and visits[0].split()[0] != visits[1].split()[0]
        ready = re.search(r"JK3_BOBA_PERCH actor=fett range=([.\d]+) t=(\d+) until=(\d+)", visits[0])
        assert ready and float(ready[1]) < 50
        shot = "WEAPON_SHOT actor=fett weapon=weapon_disruptor"
        assert shot not in visits[0][:ready.start()] and shot in visits[0][ready.end():]
        start = int(re.search(r"weapon=disruptor flame=0 t=(\d+)", visits[0])[1])
        assert 15000 <= int(ready[3]) - start <= 25000
        assert "JK3_BOBA_PERCH actor=fett" in visits[1] and shot in visits[1]
        for charge in log.split("JK3_BOBA_CHARGE actor=fett ")[1:]:
            begin, end = map(int, re.match(r"t=(\d+) fire=(\d+)", charge).groups())
            assert 1000 <= end - begin <= 3000
            attack = re.search(r"(\d+) fett: attack disruptor ", charge)
            if attack:
                assert int(attack[1]) >= end
    if group == "flank":
        print(*re.findall(r"JK3_(?:FLANK|TROOP) actor=squad4.*", log), sep="\n")
        assert re.search(r"JK3_FLANK actor=squad4 goal=(?:perch3|south|north|west) ", log)
        before, after = log.split("JK3_TROOP actor=squad4 head=squad1 slot=3", 1)
        approach = before.rsplit("JK3_FLANK actor=squad4", 1)[1]
        goal = re.findall(r"squad4: move MOVE_TO_POSITION .*? dest (-?\d+ -?\d+ -?\d+)", approach)[-1]
        origin = re.findall(r"testMission: name=squad4 .*?origin=\(([^)]+)", approach)[-1]
        # Movement diagnostics truncate each destination coordinate.
        assert math.dist(list(map(float, goal.split())), list(map(float, origin.split()))) <= 10 + math.sqrt(3)
        assert "WEAPON_SHOT actor=squad4 " in approach.split("squad4: move MOVE_NONE st0 done", 1)[1]
        assert "testMission: name=squad4 " in after
    if group == "shove":
        start = re.search(r"JK3_SMACK_START actor=guard t=(\d+) deadline=(\d+)", log)
        hit = re.search(r"JK3_SMACK actor=guard target=mark distance=([\d.]+) t=(\d+)", log)
        assert start and hit
        position = re.search(r"testMission: name=mark health=5000 .*?origin=\(([-.\d]+)", log)
        print(start[0], hit[0], position and position[1])
        assert position and float(position[1]) > 600
        times = list(map(int, re.findall(r"JK3_SMACK actor=guard .*? t=(\d+)", log)))
        assert all(b - a >= 100 for a, b in zip(times, times[1:]))
        assert "WEAPON_SHOT actor=guard" in log.split(hit[0], 1)[1]
        assert int(start[1]) < int(start[2]) <= int(hit[2]) and float(hit[1]) < 100
    if group == "lane":
        assert "JK3_KNEEL actor=rear blocker=front" in log
        assert "legsClip=BOTH_STAND_TO_KNEEL" in log
        assert "torso BOTH_KNEELATTACK" in log
        assert "WEAPON_SHOT actor=rear" in log
    assert "unknown NPC voice profile 'tusken'" not in log
    assert "unknown NPC voice profile 'noghri1'" not in log
    if group in ("pursuit", "restore"):
        verify_pursuit(group, log)
    if group == "heavy":
        assert "JK3_TROOP actor=wing head=captain slot=1" in log
        assert "JK3_TROOP actor=wing head=wing slot=0" in log.split("head=captain slot=1")[-1]
    for role, gap in GROUPS[group]:
        section = re.split(rf"BEGIN_{role}_{gap}\s+", log)[1].split("BEGIN_")[0]
        before, after = map(int, re.findall(r"testMission: name=victim health=(-?\d+)", section))
        print(role, "victim health", before, "to", after)
        assert after < before
        if group == "bounty":
            weapon = "none" if gap < 128 else "e11"
            assert f"JK3_BOBA actor=hunter count=0 weapon={weapon} " in section
            if gap < 128:
                hits = list(map(int, re.findall(r"JK3_FLAME actor=hunter hit=victim damage=[1-5] t=(\d+)", section)))
                assert "pose=BOTH_FORCELIGHTNING_HOLD" in section
                assert hits and hits[-1] - hits[0] < 3000
                assert all(b - a >= 100 for a, b in zip(hits, hits[1:]))
                assert "JK3_EXHAUST actor=hunter tag=flamethrower" in section
                print("flame hits", len(hits), "over", hits[-1] - hits[0], "ms")
            else:
                assert "hunter: attack e11 " in section and "JK3_FLAME" not in section
        elif group == "rocket":
            officer = role.endswith("officer")
            assert ("JK3_JET actor=hunter" in section) == officer
            if officer:
                assert re.search(r"JK3_JET_POSE actor=hunter t=\d+ legs=BOTH_FORCEJUMP(?:BACK|LEFT|RIGHT)?1 ", section)
                for tag in ("jet1", "jet2"):
                    assert f"JK3_EXHAUST actor=hunter tag={tag}" in section
                hover = [(int(t), int(end)) for t, end in re.findall(r"JK3_HOVER actor=hunter t=(\d+) until=(\d+)", section)]
                print("hover", hover)
                assert len(hover) >= 2 and all(1000 <= end - t <= 3000 for t, end in hover)
                assert all(end <= t for (_, end), (t, _) in zip(hover, hover[1:]))
                assert "JK3_STRAFE actor=hunter" in section
                # RT_Flying_MaintainHeight can send the officer back to the
                # floor between heightChange deadlines. Check sustained lift
                # during visible jet combat instead of a single final frame.
                samples = re.findall(
                    r"(\d+) hunter: move .*? legs BOTH_FORCEJUMP\w+ .*? enemy victim vis .*? at -?\d+ -?\d+ (-?\d+) yaw",
                    section,
                )
                airborne = [(int(t), int(z)) for t, z in samples if int(z) > 920]
                assert airborne and airborne[-1][0] - airborne[0][0] >= 500, airborne
                print("airborne samples", len(airborne), "peak Z", max(z for _, z in airborne))
            else:
                shots = list(map(int, re.findall(r"(\d+) hunter: attack rocket ", section)))
                assert len(shots) == section.count("WEAPON_SHOT actor=hunter weapon=weapon_rocket ")
                locks = re.findall(r"JK3_ROCKET actor=hunter lock=(\d+) fire=(\d+)", section)
                for start, fire in locks:
                    assert 1000 <= int(fire) - int(start) <= 3000
                    assert not any(int(start) <= shot < int(fire) for shot in shots)
                guided = section.count("WEAPON_SHOT actor=hunter weapon=weapon_rocket alt=1")
                assert guided <= len(locks)
                print("rocket locks", len(locks), "alternate shots", guided)
                assert len(shots) >= 2 and all(b - a >= 600 for a, b in zip(shots, shots[1:])), shots
            assert "hunter: attack " + ("repeater" if officer else "rocket") in section
        elif group == "heavy":
            assert "JK3_TROOP actor=hunter head=hunter slot=0" in section
        elif group == "cloak":
            for state, cue in ((1, "cloak"), (0, "decloak")):
                assert re.search(rf"JK3_CLOAK actor=hunter active={state} t=\d+ sound=duelist_{cue}", section)
            before, after = section.split("RELEASE_CLOAK", 1)
            assert "JK3_CLOAK actor=hunter active=0" not in before.split("JK3_CLOAK actor=hunter active=1", 1)[1]
            assert "JK3_CLOAK actor=hunter active=0" in after
        elif group == "ranged":
            attack = {"saboteursniper": "disruptor", "gran": "thermal", "gran2": "melee"}[role]
            assert f"hunter: attack {attack} " in section, role
            if role == "saboteursniper":
                assert "JK3_SNIPER actor=hunter" not in section
        elif role == "tuskensniper":
            requests = section.count("hunter: attack tusken_rifle ")
            shots = section.count("WEAPON_SHOT actor=hunter weapon=npc_weapon_tusken_rifle ")
            print(f"Tusken sniper requests={requests} shots={shots}")
            assert requests == shots and shots > 4, (requests, shots)
            misses = re.findall(r"JK3_SNIPER actor=hunter aim=1 miss=(\d+)", section)
            assert misses == ["1", "2", "3", "4"], misses
            assert "WEAPON_SHOT actor=hunter weapon=npc_weapon_tusken_rifle alt=1" in section
        else:
            weapon = "tusken_staff" if role == "tusken" else "noghri_stick"
            assert f"STAFF_DAMAGE weapon={weapon} " in section


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--skill", type=int, default=1, choices=range(3))
    parser.add_argument("--group", choices=GROUPS, default="staff")
    args = parser.parse_args()
    run(args.q4, args.skill, args.group)
