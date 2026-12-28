#!/usr/bin/env python3
# Copyright (C) 2026 JKX
"""Capture player and NPC saber flesh contacts in the existing Pit test profile."""

from pathlib import Path
import argparse
import math
import re
import sys
import wave


SCRIPT = '''void smokeSetup() {
    $tavion.remove();
    $player1.setOrigin( '800 -1220 -31.75' );
    $player1.setViewAngles( '0 90 0' );
    $player1.setHealth( 10000 );
    $player1.setKey( "saber_offense", "2" );
    sys.setSpawnArg( "name", "smoke_target" );
    sys.setSpawnArg( "origin", "800 -1170 -31.75" );
    sys.setSpawnArg( "health", "100000" );
    sys.setSpawnArg( "ignoreEnemies", "1" );
    sys.setSpawnArg( "action_rangedAttack", "0" );
    sys.setSpawnArg( "team", "1" );
    entity actor = sys.spawn( "stormtrooper" );
    actor.setAngles( '0 270 0' );
}
void smokePlayerResult() {
    sys.println( "SABER_SMOKE_TARGET_HEALTH " + $smoke_target.getHealth() );
    $smoke_target.remove();
}
void reportSaberHitStats() {
    sys.println("SABER_STATS " + $player1.getIntKey("legAttacksCnt") + " " + $player1.getIntKey("torsoAttacksCnt") + " " + $player1.getIntKey("armAttacksCnt") + " " + $player1.getIntKey("otherAttacksCnt"));
}
void raiseContactTarget() {
    vector stepOrigin = $ally_target.getOrigin();
    $ally_target.setOrigin(stepOrigin + '0 0 34');
    sys.setSpawnArg("mins", "-20 -20 0");
    sys.setSpawnArg("maxs", "20 20 32");
    sys.setSpawnArg("solid", "1");
    entity step = sys.spawn("func_static");
    step.setOrigin(stepOrigin);
    step.setContents(1);
}
void prepareCutTarget() {
    $ally_target.setHealth(1);
}
void enableCorpseCuts(string level) {
    while ($ally_target.getHealth() > 0) {
        sys.waitFrame();
    }
    sys.setcvar("g_dismemberment", level);
    sys.println("CORPSE_CUT_ARMED " + $ally_target.getHealth());
}
void ordinaryCorpseCuts() { thread enableCorpseCuts("3"); }
void unrestrictedCorpseCuts() { thread enableCorpseCuts("11381138"); }
void qualifyArmContact() {
    $ally_target.setKey("dismemberProbArms", "100");
}
void highCutThreshold() {
    $ally_target.setKey("max_health", "10000");
}
void lowCutThreshold() {
    $ally_target.setKey("max_health", "10");
}
void carryCutTargetKey() { $ally_target.setKey("def_security_key", "post_goodie_key"); }
void equipCutTargetKey() {
    $ally_target.setKey("def_security_key", "post_goodie_key");
    $ally_target.setKey("dismemberProbArms", "100");
}
void contactSetup(string actor) {
    $tavion.remove();
    $player1.setOrigin('800 -1220 -31.75');
    $player1.setViewAngles('0 90 0');
    sys.setSpawnArg("name", "ally_target");
    sys.setSpawnArg("origin", "800 -1176 -31.75");
    sys.setSpawnArg("angle", "90");
    sys.setSpawnArg("health", "10000");
    sys.setSpawnArg("ignoreEnemies", "1");
    sys.spawn(actor);
}
void alliedContactSetup() { contactSetup("luke"); }
void rebornCutSetup() { contactSetup("reborn"); }
void throwSetup() {
    $player1.setOrigin( '800 -1220 -31.75' );
    $player1.setViewAngles( '0 90 0' );
    $player1.setKey( "forcePower", "20" );
    $player1.setKey( "force_regen_at", "999999" );
    sys.setSpawnArg( "name", "throw_target" );
    sys.setSpawnArg( "origin", "800 -1090 -31.75" );
    sys.setSpawnArg( "health", "10000" );
    sys.setSpawnArg( "ignoreEnemies", "1" );
    sys.setSpawnArg( "team", "1" );
    sys.spawn( "stormtrooper" );
}
void throwAtPanel() {
    throwSetup();
    $player1.setKey("saber_throw", "1");
    sys.setSpawnArg("name", "throw_panel");
    sys.setSpawnArg("origin", "800 -1140 12");
    sys.setSpawnArg("mins", "-48 -2 -56");
    sys.setSpawnArg("maxs", "48 2 56");
    sys.setSpawnArg("solid", "1");
    entity panel = sys.spawn("func_static");
    panel.setContents(1);
}
void blockLaunchHand() {
    vector hand = $player1.getJointPos($player1.getJointHandle("rhand"));
    sys.setSpawnArg("name", "launch_blocker");
    sys.setSpawnArg("mins", "-8 -8 -8");
    sys.setSpawnArg("maxs", "8 8 8");
    sys.setSpawnArg("solid", "1");
    entity panel = sys.spawn("func_static");
    panel.setOrigin(hand);
    panel.setContents(1);
}
void reportLaunchEnergy() {
    sys.println("LAUNCH_FORCE " + $player1.getIntKey("forcePower"));
}
void allowForceRecovery() {
    $player1.setKey("force_regen_at", "0");
}
void reportThrowOptics() {
    sys.println("THROW_OPTICS goggles=" + $player1.getIntKey("goggles_active") + " binoculars=" +
                $player1.getIntKey("binoculars_active") + " flight=" + $player1.getIntKey("saber_inflight") +
                " active=" + $player1.getIntKey("saber_active") + " force=" + $player1.getIntKey("forcePower"));
}
void reportForceRecovery() {
    reportThrowOptics();
    sys.println("RECOVERY_DEADLINE energy=" + $player1.getIntKey("forcePower") +
                " next=" + $player1.getIntKey("force_regen_at"));
}
void nearFullForce() {
    $player1.setKey("forcePower", "99");
}
void crossPlayerThrow() {
    vector hand = $player1.getJointPos($player1.getJointHandle("rhand"));
    sys.setSpawnArg("spawnclass", "rvTarget_LaunchProjectile");
    sys.setSpawnArg("def_projectile", "e11_bolt_projectile");
    entity emitter = sys.spawn("info_player_start");
    emitter.setAngles('-90 0 0');
    emitter.setOrigin(hand + '0 64 -8');
    emitter.activate($player1);
}
void reportHolsteredHilt() {
    sys.println("HILT_RETAINED_ANGLES " + $player1.getKey("saberLastFlightAngles"));
    sys.println("HILT_EQUIPMENT weapon=" + $player1.getCurrentWeapon() + " loose=" + $player1.getIntKey("saber_inflight") + " active=" + $player1.getIntKey("saber_active"));
}
void touchHolsteredHilt() {
    float slot = $player1.getIntKey("looseSaberId") & 4095;
    entity hilt = sys.getEntity("*" + slot);
    vector socket = hilt.getVectorKey("throw_position");
    $player1.setOrigin(socket - '0 0 3');
}
void wetHilt() {
    sys.println("SABER_BEFORE_WATER " + $player1.getIntKey("saber_active"));
    sys.setSpawnArg("mins", "-12 -12 -12");
    sys.setSpawnArg("maxs", "12 12 12");
    sys.setSpawnArg("solid", "1");
    sys.setSpawnArg("origin", $player1.getVectorKey("saber_base"));
    entity pool = sys.spawn("func_static");
    pool.setContents(4);
    sys.wait(0.25);
    sys.println("SABER_IN_WATER " + $player1.getIntKey("saber_active"));
    pool.remove();
}
void wetInputSetup() {
    throwSetup();
    $player1.setKey("saber_throw", "1");
    $player1.setKey("saber_active", "1");
}
void faceAwayFromTarget() {
    $throw_target.setOrigin($player1.getOrigin() + '64 140 0');
    $player1.setViewAngles('0 -90 0');
}
void staggerThrowContact() {
    $throw_target.setOrigin($throw_target.getOrigin() + '0 1 0' * sys.strToFloat(sys.getcvar("impactOffset")));
    sys.setSpawnArg("mins", "-16 -16 0");
    sys.setSpawnArg("maxs", "16 16 64");
    sys.setSpawnArg("solid", "1");
    entity panel = sys.spawn("func_static");
    panel.setOrigin($throw_target.getOrigin());
    panel.setContents(1);
}
void placeFlipTarget() {
    vector offset = '1 0 0' * sys.strToFloat(sys.getcvar("flipX")) + '0 1 0' * sys.strToFloat(sys.getcvar("flipY"));
    $throw_target.setOrigin($player1.getOrigin() + offset);
    $player1.setKey("force_jump_level", "2");
    $player1.setKey("lock_player_weapons", sys.getcvar("flipLocked"));
}
scriptEvent float playBodyAnim(string clip);
void poseFlipTarget() {
    $throw_target.playBodyAnim(sys.getcvar("flipPose"));
}
void sampleFlipFlight() {
    float i;
    for (i = 0; i < 80; i++) {
        sys.println("FLIP_FLIGHT t=" + sys.getTime() + " p=" + $player1.getOrigin() + " v=" + $player1.getLinearVelocity()
                    + " slow=" + $player1.getIntKey("slowMoFall"));
        sys.waitFrame();
    }
}
void prepareRearTrace() {
    $throw_target.setOrigin($player1.getOrigin() + '0 96 0');
    $player1.setKey("lookEnemy", "0");
    $player1.setKey("lookTargetClearTime", "999999");
}
void blockRearTrace() {
    sys.setSpawnArg("mins", "-32 -4 -12");
    sys.setSpawnArg("maxs", "32 4 80");
    sys.setSpawnArg("solid", "1");
    entity wall = sys.spawn("func_static");
    wall.setOrigin($player1.getOrigin() + '0 52 0');
    wall.setContents(1);
}
void neutralRearTarget() {
    $throw_target.remove();
    sys.setSpawnArg("team", "2");
    sys.setSpawnArg("name", "rear_neutral");
    sys.setSpawnArg("origin", $player1.getOrigin() + '0 96 0');
    sys.spawn("stormtrooper");
}
void reportRearTrace() {
    sys.println("REAR_LOOK " + $player1.getIntKey("lookEnemy"));
}
void holdLookSelection() {
    $player1.setKey("lookTargetClearTime", "999999");
}
void forgetThrowTarget() {
    $player1.setKey("lookEnemy", "0");
}
void clearLookOpponent() {
    $player1.setKey("lookEnemy", "0");
    $player1.setKey("lookTargetClearTime", "0");
}
void killLookOpponent() {
    $throw_target.kill();
}
void setupTwoTargets() {
    vector origin = $player1.getOrigin();
    $player1.setViewAngles('0 0 0');
    $throw_target.setOrigin(origin + '1 0 0' * sys.strToFloat(sys.getcvar("frontRange")));
    $player1.setKey("lookTargetClearTime", "999999");
    sys.setSpawnArg("name", "rear_guard");
    sys.setSpawnArg("team", "1");
    sys.setSpawnArg("origin", origin - '1 0 0' * sys.strToFloat(sys.getcvar("rearRange")));
    sys.spawn("stormtrooper");
}
void reportTrackedOpponent() {
    entity opponent = sys.getEntity("*" + ($player1.getIntKey("lookEnemy") & 4095));
    sys.println("TRACKED_OPPONENT " + opponent.getName());
}
void floodPlayerHilt() {
    sys.setSpawnArg("name", "hilt_pool");
    sys.setSpawnArg("mins", "-64 -64 -64");
    sys.setSpawnArg("maxs", "64 64 64");
    sys.setSpawnArg("solid", "1");
    sys.setSpawnArg("origin", $player1.getVectorKey("saber_base"));
    entity pool = sys.spawn("func_static");
    pool.setContents(4);
}
void smokeNPCSetup() {
    $player1.setOrigin( '800 -1220 -31.75' );
    $player1.setViewAngles( '0 90 0' );
    $player1.setHealth( 10000 );
    sys.setSpawnArg( "name", "smoke_attacker" );
    sys.setSpawnArg( "origin", "800 -1160 -31.75" );
    sys.setSpawnArg( "health", "10000" );
    sys.setSpawnArg( "force_grip_level", "0" );
    sys.setSpawnArg( "force_push_level", "0" );
    sys.setSpawnArg( "force_pull_level", "0" );
    entity actor = sys.spawn( "tavion" );
    actor.setAngles( '0 270 0' );
    actor.setEnemy( $player1 );
    actor.activate( $player1 );
    sys.println( "SABER_SMOKE_PLAYER_START " + $player1.getHealth() );
}
void smokeNPCResult() {
    sys.println( "SABER_SMOKE_PLAYER_HEALTH " + $player1.getHealth() );
}
'''


def deflection_cases(actors=("tavion", "desann", "luke")):
    cases = []
    script = ""
    for actor in actors:
        script += f"""
void deflect_{actor}() {{
    $player1.setOrigin('800 -1220 -31.75');
    $player1.setViewAngles('0 90 0');
    $player1.setKey("saber_throw", "1");
    $player1.setKey("forcePower", "100");
    sys.setSpawnArg("name", "deflector");
    sys.setSpawnArg("origin", "800 -1136 -31.75");
    entity boss = sys.spawn("{actor}");
    boss.becomePassive(1);
    boss.setAngles('0 270 0');
}}
"""
        cases += ["loadGame player_throw_deflect", f"echo DEFLECT_{actor}", f"testMission call deflect_{actor}",
                  "wait 20", "openq4_testInput 1400 zoom aim deflector joint thoracic", "wait 110",
                  "openq4_testInput 0", "wait 100", "echo DEFLECT_END"]
    return cases, script


def check_catch_attack(root, profile, q4, native_run):
    label = "pit-saber-catch-attack"
    game = profile / "jkx"
    cfg = game / "configs" / (label + ".cfg")
    cfg.parent.mkdir(parents=True, exist_ok=True)
    cfg.write_text("\n".join([
        "devmap jk2/pit", "wait 100", "notarget", "remove tavion", "give all",
        "setviewpos 800 -1220 32 0 90 0", "testWeaponScope weapon_saber", "wait 100", "pm_thirdPerson 1",
        "openq4_testInput 100 zoom", "wait 12", "openq4_testInput 5000 attack",
        "wait 350", "echo CATCH_ATTACK_DONE", "wait 120",
        'spawn target_setkeyval name low_reserve target player1 keyval "forcePower;19" keyval2 "force_regen_at;999999"',
        'spawn target_setkeyval name enough_reserve target player1 keyval "forcePower;20"',
        "wait 2", "trigger low_reserve", "wait 2", "echo LOW_CUT_THROW",
        "openq4_testInput 80 attack", "wait 20", "openq4_testInput 80 zoom", "wait 120",
        "trigger enough_reserve", "wait 2", "echo CUT_THROW_BEGIN",
        "openq4_testInput 80 attack", "wait 20", "openq4_testInput 80 zoom", "wait 160", "echo CUT_THROW_DONE",
        'spawn target_setkeyval name gesture_setup target player1 keyval "forcePower;100" keyval2 "force_pull_level;3" keyval3 "saber_throw;3"',
        "wait 2", "trigger gesture_setup", "wait 2", "echo GUIDE_GESTURE", "openq4_testInput 32 impulse 55",
        "wait 14", "testMission player1", "openq4_testInput 1500 zoom", "wait 2", "testMission player1",
        "wait 100", "testMission player1", "wait 160", "echo END_GUIDE_GESTURE",
        'spawn target_setkeyval name empty_reserve target player1 keyval "forcePower;0"',
        "wait 2", "trigger empty_reserve", "wait 2", "echo REJECTED_CUT_PULL",
        "openq4_testInput 80 attack", "wait 20", "testMission player1", "openq4_testInput 32 impulse 55",
        "wait 2", "testMission player1", "wait 120", "echo END_REJECTED_PULL",
        "trigger gesture_setup", "wait 2", "echo ACCEPTED_CUT_PULL",
        "openq4_testInput 80 attack", "wait 20", "testMission player1", "openq4_testInput 32 impulse 55",
        "wait 2", "testMission player1", "wait 120", "openq4_testInput 80 attack", "wait 60", "echo END_ACCEPTED_PULL",
        'spawn target_setkeyval name push_setup target player1 keyval "forcePower;100" keyval2 "force_push_level;3"',
        "wait 2", "trigger push_setup", "wait 60", "echo ACCEPTED_CUT_PUSH",
        "openq4_testInput 80 attack", "wait 20", "testMission player1", "openq4_testInput 32 impulse 54",
        "wait 2", "testMission player1", "wait 120", "openq4_testInput 80 attack", "wait 60", "echo END_ACCEPTED_PUSH",
        "trigger gesture_setup", "wait 60", "echo PULL_DURING_FLIGHT", "openq4_testInput 1500 zoom",
        "wait 4", "testMission player1", "openq4_testInput 1000 zoom impulse 55", "wait 2", "testMission player1",
        "wait 120", "testMission player1", "wait 100", "echo END_FLIGHT_PULL",
    ]) + "\n", encoding="ascii")
    (profile / f"{label}-process.log").unlink(missing_ok=True)
    runtime = root / ".install"
    native_run(runtime / "jkx.exe", runtime, q4.resolve(), profile,
               root / ".tmp/jkx/runtime-cache", label,
               ["+set", "developer", "1", "+set", "com_fixedTic", "1", "+set", "d_saberBattleLog", "1",
                "+set", "r_mode", "-1", "+set", "r_windowWidth", "1920", "+set", "r_windowHeight", "1080",
                "+set", "com_skipLoadingContinue", "1", "+set", "d_weapon", "2", "+exec", "configs/" + cfg.name], 120, visible=True)
    trace = (game / "logs" / (label + ".log")).read_text(errors="replace")
    caught = re.search(r"^SABER_HILT_SOUND t=(\d+) owner=player1 sample=sound/jk2/weapons/saber/saber_catch.wav ", trace, re.M)
    assert caught and "JKX_PLAYER_SABER_THROW" in trace[:caught.start()], "No player throw and catch"
    attack = re.search(r"^SABER_BIND actor=player1 .*?clip=(BOTH_[SA]\d_\S+) .*?start=(\d+) ", trace[caught.end():], re.M)
    assert attack and "CATCH_ATTACK_DONE" in trace, "No player attack after catching the hilt"
    elapsed = int(attack[2]) - int(caught[1])
    print(f"Catch at {caught[1]} ms, {attack[1]} at {attack[2]} ms, delay {elapsed} ms")
    assert 0 <= elapsed <= 16, "Held attack did not start by the next simulation tick"
    low, cut = trace.split("LOW_CUT_THROW ", 1)[1].split("CUT_THROW_BEGIN ", 1)
    assert "JKX_PLAYER_SABER_THROW" not in low and re.search(r"^SABER_BIND actor=player1 .*?clip=BOTH_R\d_", low, re.M)
    cut = cut.split("CUT_THROW_DONE ", 1)[0]
    strike = re.search(r"^SABER_BIND actor=player1 .*?clip=(BOTH_A\d_\S+) .*?start=(\d+) end=(\d+) ", cut, re.M)
    assert strike and "JKX_PLAYER_SABER_THROW" in cut[strike.end():], "Player could not throw during the cut"
    launch = int(re.search(r"^SABER_FLIGHT_AXIS t=(\d+)", cut[strike.end():], re.M)[1])
    assert int(strike[2]) <= launch < int(strike[3]) and "JKX_PLAYER_SABER_CATCH" in cut
    print(f"Threw during {strike[1]} at {launch} ms, before the cut ended at {strike[3]} ms")
    gesture = trace.split("GUIDE_GESTURE ", 1)[1].split("END_GUIDE_GESTURE", 1)[0]
    poses = re.findall(r"^testMissionAnim: name=player1 .*?time=(\d+) start=(\d+) end=(\d+) .*?torsoClip=(\w+)", gesture, re.M)
    assert len(poses) == 3 and poses[0][3] == "BOTH_FORCEPULL", poses
    assert "JKX_PLAYER_SABER_THROW rank=3" in gesture and "JKX_PLAYER_SABER_CATCH" in gesture, poses
    assert poses[1][1:] == poses[0][1:] and int(poses[1][2]) - int(poses[1][0]) >= 300, poses
    guided = re.search(r"^PLAYER_HILT_GUIDE t=(\d+) torso=BOTH_SABERPULL", gesture, re.M)
    assert guided and poses[2][3] == "BOTH_SABERPULL", poses
    remaining = int(poses[0][2]) - int(guided[1])
    assert 284 <= remaining < 300, remaining
    print(f"Force pull retained its torso across launch. Guiding took over with {remaining} ms left.")
    for power, accepted in (("PULL", False), ("PULL", True), ("PUSH", True)):
        label = "ACCEPTED" if accepted else "REJECTED"
        case = trace.split(f"{label}_CUT_{power} ", 1)[1].split(f"END_{label}_{power}", 1)[0]
        before, after = re.findall(r"^testMissionAnim: name=player1 .*?time=(\d+) start=(\d+) end=(\d+) .*?torsoClip=(\w+)", case, re.M)
        assert before[3].startswith("BOTH_A") and int(after[0]) < int(before[2]), (before, after)
        if accepted:
            assert after[3] == f"BOTH_FORCE{power}", (before, after)
            interrupts = re.findall(r"^SABER_INTERRUPT actor=player1 t=(\d+) move=\d+ expectedEnd=(\d+) cause=force_throw", case, re.M)
            assert len(interrupts) == 1 and int(before[0]) <= int(interrupts[0][0]) < int(interrupts[0][1]), interrupts
            next_move = re.search(r"^SABER_BIND actor=player1 .*?clip=(\w+)", case[case.index(f"torsoClip=BOTH_FORCE{power}"):], re.M)
            assert next_move and next_move[1].startswith("BOTH_S"), next_move
        else:
            assert after[1:] == before[1:] and "cause=force_throw" not in case, (before, after)
        print(label, before[3], "->", after[3])
    flight = trace.split("PULL_DURING_FLIGHT ", 1)[1].split("END_FLIGHT_PULL", 1)[0]
    poses = re.findall(r"^testMissionAnim: name=player1 .*?time=(\d+) start=(\d+) end=(-?\d+) .*?torsoClip=(\w+)", flight, re.M)
    assert len(poses) == 3 and poses[0][3] == "BOTH_SABERPULL" and poses[1][3] == "BOTH_FORCEPULL", poses
    assert flight.count("JKX_PLAYER_SABER_THROW") == 1 and flight.count("JKX_PLAYER_SABER_CATCH") == 1
    before_catch = flight.split("JKX_PLAYER_SABER_CATCH", 1)[0]
    guides = re.findall(r"^PLAYER_HILT_GUIDE t=(\d+) torso=BOTH_SABERPULL", before_catch, re.M)
    assert len(guides) == 2 and poses[2][3] not in ("BOTH_FORCEPULL", "BOTH_SABERPULL"), poses
    remaining = int(poses[1][2]) - int(guides[1])
    assert 284 <= remaining < 300, remaining
    print(f"Airborne cast began at {poses[1][1]} ms; guiding resumed with {remaining} ms left before catch.")


def check_brush_throw(root, profile, q4, native_run):
    label = "pit-saber-brush-throw"
    game = profile / "jkx"
    cfg = game / "configs" / (label + ".cfg")
    cfg.parent.mkdir(parents=True, exist_ok=True)
    commands = ["devmap jk2/pit", "wait 100", "notarget", "remove tavion", "give all",
                "testWeaponScope weapon_saber", "wait 100", "pm_thirdPerson 1", "ai_debugActions *"]
    commands += ["saveGame hilt_alert_fixture"]
    for name, x, health, glass in (("glass_panel", 378, 100, 1), ("solid_panel", 425, 200, 0)):
        commands.append(f'spawn func_static name {name} spawnclass idDamagable solid 1 bmodel 1 breakable 1 '
                        f'health {health} breakable_glass {glass} origin "{x} -1092 225" '
                        'mins "-4 -40 -40" maxs "4 40 40"')
    commands += ["wait 2", "openq4_testInput 1200 zoom", "wait 14",
                 'screenshot "screenshots/saber-brush-contact.png"', "wait 226", "echo PLAYER_BRUSH_DONE"]
    for state in ("lit", "extinguished"):
        commands += ["loadGame hilt_alert_fixture", "wait 10", f"echo IMPACT_ALERT_{state}",
                     'spawn func_static name wall_panel solid 1 origin "420 -1092 225" mins "-4 -64 -96" maxs "4 64 96"',
                     "wait 2", "openq4_testInput 1000 zoom"]
        if state == "extinguished":
            commands += ["wait 6", "openq4_testInput 32 impulse 2"]
        commands += ["wait 140", "openq4_testInput 0", "echo IMPACT_ALERT_END"]
    cfg.write_text("\n".join(commands) + "\n", encoding="ascii")
    (profile / f"{label}-process.log").unlink(missing_ok=True)
    runtime = root / ".install"
    native_run(runtime / "jkx.exe", runtime, q4.resolve(), profile,
               root / ".tmp/jkx/runtime-cache", label,
               ["+set", "developer", "1", "+set", "com_fixedTic", "1", "+set", "d_saberBattleLog", "1",
                "+set", "r_mode", "-1", "+set", "r_windowWidth", "1920", "+set", "r_windowHeight", "1080",
                "+set", "com_skipLoadingContinue", "1", "+set", "d_weapon", "2", "+set", "d_ai", "2",
                "+exec", "configs/" + cfg.name], 120, visible=True)
    trace = (game / "logs" / (label + ".log")).read_text(errors="replace")
    first_throw = trace.split("PLAYER_BRUSH_DONE", 1)[0]
    held, flight = first_throw.split("JKX_PLAYER_SABER_THROW rank=3", 1)
    flight, caught = flight.split("JKX_PLAYER_SABER_CATCH", 1)
    cue = "sound/jk2/weapons/saber/saberhum4.wav"
    with wave.open(str(runtime / "jkx" / cue)) as sound:
        duration = sound.getnframes() * 1000 // sound.getframerate()
    changes = re.compile(r"^SABER_HELD_HUM t=\d+ actor=player1 (.+)$", re.M)
    start = f"sample={cue} duration={duration}"
    assert changes.findall(held) == [start] and changes.findall(flight) == ["stopped=1"]
    assert changes.findall(caught) == [start]
    for name, damage in (("glass_panel", 200), ("solid_panel", 20)):
        impact = re.search(rf"SABER_HILT_BRUSH t=(\d+) owner=player1 target={name} damage={damage} health=(-?\d+) before=(\d+)", trace)
        assert impact, f"Missing player hilt impact against {name}"
        assert int(impact[3]) - int(impact[2]) == damage
        for kind, radius in ((0, 256), (1, 512)):
            assert re.search(rf"NPC_ALERT t={impact[1]} owner=player1 .*type={kind} .*radius={radius} ", trace)
        print(impact[0])
    blade = re.search(r"JKX_DUELIST_HIT player1 solid_panel (\d+) t=(\d+) damage=(\d+) .*total=([.\d]+) ", trace)
    assert blade and 0 < float(blade[4]) < 25 and (int(blade[1]), int(blade[3])) == (175, 25)
    assert int(blade[2]) < int(impact[1]) and int(impact[3]) == int(blade[1]), "Blade and hilt damage order"
    print(blade[0])
    for state, level in (("lit", 2), ("extinguished", 1)):
        section = trace.split(f"IMPACT_ALERT_{state} ", 1)[1].split("IMPACT_ALERT_END", 1)[0]
        events = re.findall(r"^NPC_ALERT t=(\d+) owner=player1 id=\d+ type=([01]) level=(\d+) radius=(\d+) origin=([^\n]+)", section, re.M)
        pairs = [(sound, sight) for sound, sight in zip(events, events[1:])
                 if sound[0] == sight[0] and sound[1:4] == ("0", str(level), "128")
                 and sight[1:4] == ("1", str(level), "256") and sound[4] == sight[4]]
        assert pairs, f"No matched {state} sound and sight alerts at the impact"
        t = pairs[0][0][0]
        if state == "lit":
            assert re.search(rf"DUEL_THROW_WALL t={t} actor=player1 returning=0 .*solid=wall_panel", section)
        else:
            assert re.search(rf"SABER_HILT_SOUND t={t} owner=player1 sample=sound/jk2/weapons/saber/bounce", section)
            assert "PLAYER_HILT_SETTLE" in section

        print(f"{state} impact at {pairs[0][0][0]} ms, origin {pairs[0][0][4]}, alert level {level}")
    assert "PLAYER_BRUSH_DONE" in trace


def check_maglock_face(root, profile, q4, native_run):
    label = "pit-saber-lock-face"
    game = profile / "jkx"
    cfg = game / "configs" / (label + ".cfg")
    override = game / "maps/jk2/pit.script"
    commands = ["devmap jk2/pit", "wait 90", "remove tavion", "give all",
                "testWeaponScope weapon_saber", "wait 90", "saveGame maglock_face_initial"]
    for mode, button in (("held", "attack"), ("flight", "zoom")):
        for name, cover, lock in (("clear", "", True), ("hidden", "coverCenter", True),
                                  ("control", "coverCenter", False), ("brush", "", False), ("distant", "coverShooter", True)):
            if name == "distant" and mode == "held":
                continue
            commands += ["loadGame maglock_face_initial", "wait 10", f"echo MAGLOCK_{mode}_{name}",
                         "testMission call placePanel"]
            if mode == "flight":
                commands += ["testMission call movePanel"]
            if name == "brush":
                commands += ["testMission call markBrush"]
            if lock:
                commands += ["testMission call markMaglock"]
            if cover:
                commands += [f"testMission call {cover}"]
            commands += ["wait 2", f"openq4_testInput 1600 {button}", "wait 110", "testMission lock_panel"]
    cfg.parent.mkdir(parents=True, exist_ok=True)
    cfg.write_text("\n".join(commands) + "\n", encoding="ascii")
    override.parent.mkdir(parents=True, exist_ok=True)
    with override.open("x", encoding="ascii") as stream:
        stream.write('''void placePanel() {
    $player1.setViewAngles('0 0 0');
    sys.setSpawnArg("name", "lock_panel");
    sys.setSpawnArg("spawnclass", "idDamagable");
    sys.setSpawnArg("solid", "1");
    sys.setSpawnArg("health", "10000");
    sys.setSpawnArg("mins", "-3 -24 -24");
    sys.setSpawnArg("maxs", "3 24 24");
    entity panel = sys.spawn("func_static");
    panel.setOrigin($player1.getOrigin() + '36 0 36');
}
void markBrush() {
    $lock_panel.setKey("bmodel", "1");
}
void markMaglock() {
    $lock_panel.setKey("source_class", "misc_maglock");
}
void movePanel() {
    $lock_panel.setOrigin('425 -1092 215');
}
void coverShooter() {
    sys.setSpawnArg("solid", "1");
    sys.setSpawnArg("mins", "-1 -16 -2");
    sys.setSpawnArg("maxs", "1 16 2");
    entity cover = sys.spawn("func_static");
    cover.setOrigin($lock_panel.getOrigin() - '56 0 0');
    cover.setContents(1);
}
void coverCenter() {
    sys.setSpawnArg("solid", "1");
    sys.setSpawnArg("mins", "-1 -10 -2");
    sys.setSpawnArg("maxs", "1 10 2");
    entity cover = sys.spawn("func_static");
    cover.setOrigin($lock_panel.getOrigin() - '5 0 0');
    cover.setContents(1);
}
''')
    runtime = root / ".install"
    try:
        (profile / f"{label}-process.log").unlink(missing_ok=True)
        native_run(runtime / "jkx.exe", runtime, q4.resolve(), profile,
                   root / ".tmp/jkx/runtime-cache", label,
                   ["+set", "developer", "1", "+set", "com_fixedTic", "1", "+set", "d_saberBattleLog", "1",
                    "+set", "r_mode", "-1", "+set", "r_windowWidth", "1920", "+set", "r_windowHeight", "1080",
                    "+set", "com_skipLoadingContinue", "1", "+set", "d_ai", "2", "+exec", "configs/" + cfg.name], 120, visible=True)
    finally:
        override.unlink()
    trace = (game / f"logs/{label}.log").read_text(errors="replace")
    cases = dict(re.findall(r"^MAGLOCK_(\w+)[ \t]*\n.*?^testMission: name=lock_panel health=(\d+)", trace, re.M | re.S))
    print("Pit lock and ordinary panel health:", cases)
    for mode in ("held", "flight"):
        segment = trace.split(f"\nMAGLOCK_{mode}_control ", 1)[1].split("testMission: name=lock_panel", 1)[0]
        strikes = re.findall(r"^JKX_DUELIST_HIT player1 lock_panel (-?\d+) t=\d+ damage=(\d+) .* total=([\d.]+) ", segment, re.M)
        assert strikes, f"No {mode} saber hit on the ordinary panel"
        health = 10000
        for remaining, applied, total in strikes:
            expected = math.ceil(max(25, min(100, float(total))))
            health -= expected
            assert expected == int(applied) and health == int(remaining), (mode, strikes)
        assert health == int(cases[f"{mode}_control"])

    for mode in ("held", "flight"):
        assert int(cases[f"{mode}_clear"]) < 10000 and int(cases[f"{mode}_hidden"]) == 10000, cases
        assert cases[f"{mode}_control"] == cases[f"{mode}_clear"], cases
    for mode in ("held", "flight"):
        totals = {}
        for name in ("clear", "brush"):
            segment = trace.split(f"\nMAGLOCK_{mode}_{name} ", 1)[1].split("testMission: name=lock_panel", 1)[0]
            totals[name] = [float(x) for x in re.findall(r"^JKX_DUELIST_HIT player1 lock_panel .* total=([\d.]+) ", segment, re.M)]
        assert totals["clear"] and len(totals["clear"]) == len(totals["brush"]), totals
        assert all(0 < b <= m for b, m in zip(totals["brush"], totals["clear"])), totals
        if mode == "held":
            assert any(b < m for b, m in zip(totals["brush"], totals["clear"])), totals
        print(f"{mode} unclamped swipe totals: {totals}")
    assert cases["flight_distant"] == cases["flight_clear"], cases
    blocked = trace.split("\nMAGLOCK_flight_hidden ", 1)[1].split("\nMAGLOCK_flight_control ", 1)[0]
    assert re.search(r"^SABER_PLAYER_FLIGHT .*?victims=1 blocked=0 actor=player1", blocked, re.M)
    assert "JKX_DUELIST_HIT player1 lock_panel" not in blocked and "SABER_HILT_BRUSH" not in trace


def check_prop_callbacks(root, profile, q4, native_run):
    """Exercise campaign callback replacement and wreck-only death after reload."""
    runtime = root / ".install"
    game = profile / "jkx"
    label = "prop-callbacks"
    cfg = game / "configs" / (label + ".cfg")
    script = game / "maps/jk2/pit.script"
    commands = ["devmap jk2/pit", "wait 90", "remove tavion"]
    for index, title in enumerate(("jk2", "jk3")):
        name = f"prop_{title}"
        commands += [
            f'spawn breakable_model name {name} title {title} source_classname misc_model_breakable '
            f'origin "352 {-1080 - index * 80} 230" mins "-8 -8 -8" maxs "8 8 8" health 20 '
            'model models/jk2/items/bacta.lwo model_broken models/jk2/items/rockets.lwo '
            'source_spawnflags 2113 function propUse pain_function propPain death_function propDeath',
            "wait 4", f"damage {name} 2 damage_saber_brush", "wait 4", f"trigger {name}", "wait 4",
        ]
    commands += ["saveGame prop_callbacks", "wait 5", "loadGame prop_callbacks", "wait 10"]
    for title in ("jk2", "jk3"):
        name = f"prop_{title}"
        commands += [f"trigger {name}", "wait 4", f"damage {name} 2 damage_saber_brush", "wait 4",
                     f"damage {name} 100 damage_saber_brush", "wait 4", f"trigger {name}", "wait 4"]
    cfg.parent.mkdir(parents=True, exist_ok=True)
    cfg.write_text("\n".join(commands) + "\n", encoding="ascii")
    script.parent.mkdir(parents=True, exist_ok=True)
    with script.open("x", encoding="ascii") as stream:
        stream.write('''#ifndef JKX_NATIVE_USE_SCRIPT_EVENT
#define JKX_NATIVE_USE_SCRIPT_EVENT
scriptEvent float jkxSetUseScript( float selection );
#endif
void propUse(entity owner) {
    if (!owner.jkxSetUseScript(0)) { return; }
    owner.setKey("actor_pain_function", "");
    sys.println("PROP_USE " + owner.getName());
}
void propPain(entity owner) { sys.println("PROP_PAIN " + owner.getName()); }
void propDeath(entity owner) { sys.println("PROP_DEATH " + owner.getName()); }
''')
    try:
        (profile / f"{label}-process.log").unlink(missing_ok=True)
        native_run(runtime / "jkx.exe", runtime, q4.resolve(), profile,
                   root / ".tmp/jkx/runtime-cache", label,
                   ["+set", "developer", "1", "+set", "com_fixedTic", "1",
                    "+set", "com_skipLoadingContinue", "1", "+exec", "configs/" + cfg.name],
                   120, visible=True, render_api="vulkan")
    finally:
        script.unlink()
    trace = (game / f"logs/{label}.log").read_text(errors="replace")
    for title in ("jk2", "jk3"):
        events = re.findall(rf"^PROP_(\w+) prop_{title}\b", trace, re.M)
        assert events == ["PAIN", "USE", "DEATH"], (title, events)


def check_maglock_release(root, profile, q4, native_run):
    label = "pit-maglock-release"
    game = profile / "jkx"
    cfg = game / "configs" / (label + ".cfg")
    script = game / "maps/jk2/pit.script"
    commands = ["devmap jk2/pit", "wait 90", "remove tavion",
                'spawn func_door name lock_door origin "352 -1080 230" mins "-2 -80 -40" maxs "2 80 40" no_touch 1',
                'spawn world_target name lock_counter source_classname target_counter source_targetname lock_hits count 10',
                'spawn misc_maglock name front_lock origin "340 -1078 232" angle 0 source_target lock_hits',
                'spawn misc_maglock name second_lock origin "340 -1150 232" angle 0 source_target lock_hits',
                "wait 45", "testMission front_lock", "testMission second_lock", "testMission call checkDoor",
                "damage front_lock 100 damage_railgun", "testMission front_lock",
                "give all", "testWeaponScope weapon_saber", "wait 50", "openq4_testInput 1600 attack",
                "wait 110", "testMission call checkDoor", "wait 2", "saveGame maglock_one_left", "wait 5",
                "damage second_lock 100 damage_saber_2", "wait 2", "testMission call checkDoor",
                "wait 2", "loadGame maglock_one_left", "wait 5", "testMission call checkDoor", "wait 2",
                "damage second_lock 100 damage_saber_2", "wait 2", "testMission call checkDoor", "wait 2"]
    commands += [
        "remove lock_door", "wait 4",
        'spawn func_door name left_leaf team lock_pair source_targetname pair_switch no_touch 1 '
        'origin "352 -1078 230" mins "-2 -20 -40" maxs "2 20 40" movedir 90 speed 80 wait 5',
        'spawn func_door name right_leaf team lock_pair no_touch 1 origin "352 -1150 230" '
        'mins "-2 -20 -40" maxs "2 20 40" movedir 270 speed 80 wait 5',
        'spawn trigger_multiple name pair_trigger brush_trigger 1 source_target pair_switch '
        'origin "320 -1160 230" mins "-4 -4 -4" maxs "4 4 4"',
        'spawn misc_maglock name left_lock origin "340 -1078 230" angle 0',
        'spawn func_door name alarm_leaf source_targetname alert_switch no_touch 1 origin "420 -1150 230" '
        'mins "-2 -20 -40" maxs "2 20 40" movedir 90 speed 80 wait 5',
        'spawn misc_maglock name right_lock source_target alert_switch origin "340 -1150 230" angle 0',
        "wait 45", "trigger pair_trigger", "wait 15", "testMission call checkPair", "wait 2",
        "damage right_lock 100 damage_saber_2", "wait 4", "trigger pair_trigger", "wait 15",
        "testMission call checkPair", "wait 2", "damage left_lock 100 damage_saber_2", "wait 4",
        "trigger pair_trigger", "wait 15", "testMission call checkPair", "wait 2",
    ]
    cfg.parent.mkdir(parents=True, exist_ok=True)
    cfg.write_text("\n".join(commands) + "\n", encoding="ascii")
    script.parent.mkdir(parents=True, exist_ok=True)
    with script.open("x", encoding="ascii") as stream:
        stream.write('''void checkDoor() {
    sys.println("MAGLOCK_DOOR count=" + $lock_door.getIntKey("lockCount") + " inactive=" + $lock_door.getIntKey("inactive"));
    sys.println("MAGLOCK_REMAINING " + $lock_counter.getIntKey("counter_remaining"));
}
void checkPair() {
    sys.println("MAGLOCK_TRIGGER count=" + $pair_trigger.getIntKey("lockCount") + " inactive=" + $pair_trigger.getIntKey("inactive"));
    sys.println("MAGLOCK_LEAVES " + $left_leaf.getOrigin() + " / " + $right_leaf.getOrigin());
    sys.println("MAGLOCK_DESTRUCTION_TARGET " + $alarm_leaf.getOrigin());
}
''')
    runtime = root / ".install"
    try:
        (profile / f"{label}-process.log").unlink(missing_ok=True)
        native_run(runtime / "jkx.exe", runtime, q4.resolve(), profile,
                   root / ".tmp/jkx/runtime-cache", label,
                   ["+set", "developer", "1", "+set", "com_fixedTic", "1", "+set", "d_saberBattleLog", "1",
                    "+set", "r_mode", "-1", "+set", "r_windowWidth", "1920", "+set", "r_windowHeight", "1080",
                    "+set", "com_skipLoadingContinue", "1", "+set", "d_ai", "2", "+set", "d_icarus", "2",
                    "+exec", "configs/" + cfg.name], 120)
    finally:
        script.unlink()
    trace = (game / f"logs/{label}.log").read_text(errors="replace")
    states = re.findall(r"^MAGLOCK_DOOR count=(\d+) inactive=(\d+)", trace, re.M)
    # maglock_die uses the attacker, then WP_Explode uses the linked receiver.
    # Reload restores the counter without replaying the first lock's explosion.
    activations = re.findall(r"^MAGLOCK_REMAINING (\d+)", trace, re.M)
    assert activations == ["10", "8", "6", "8", "6"], activations
    print("Door lock count and inactive state across blade hit, final release and reload:", states)
    assert states == [("2", "1"), ("1", "1"), ("0", "0"), ("1", "1"), ("0", "0")], states
    assert re.findall(r"^testMission: name=front_lock health=(\d+)", trace, re.M) == ["10", "10"]
    strike = re.search(r"^JKX_DUELIST_HIT player1 front_lock (-?\d+) t=\d+ damage=(\d+) .*? total=([\d.]+) ", trace, re.M)
    assert strike, "Missing saber damage to the mounted maglock"
    remaining, applied, total = int(strike[1]), int(strike[2]), float(strike[3])
    assert 25 < total < 100 and applied == math.ceil(total) and remaining == 10 - applied, strike[0]
    print(f"Maglock sweep accumulated {total:.2f}, applied {applied}, remaining health {remaining}.")
    receivers = re.findall(r"^MAGLOCK_TRIGGER count=(\d+) inactive=(\d+)", trace, re.M)
    positions = re.findall(r"^MAGLOCK_LEAVES (.+) / (.+)$", trace, re.M)
    print("Team trigger count and inactive state:", receivers, "leaf positions:", positions)
    assert receivers == [("2", "1"), ("1", "1"), ("0", "0")], receivers
    assert len(positions) == 3 and positions[0] == positions[1], positions
    assert all(after != before for before, after in zip(positions[1], positions[2])), positions
    alarm = re.findall(r"^MAGLOCK_DESTRUCTION_TARGET (.+)$", trace, re.M)
    assert len(alarm) == 3 and alarm[0] != alarm[1], alarm
    assert not re.search(r"JKX_SOURCE_USE_EMPTY (?:front|second|left|right)_lock:", trace)


def holstered_commands():
    commands = ["echo SWITCH_TO_BLASTER", "testMission call throwRank1", "wait 20",
                 "openq4_testInput 1000 zoom aim throw_target joint thoracic", "wait 6",
                 "openq4_testInput 32 impulse 0", "wait 100", "openq4_testInput 0", "remove throw_target",
                 "testMission call reportHolsteredHilt", "wait 2", "saveGame blaster_loose_hilt", "wait 3",
                 "echo LIVE_TIMEOUT", "wait 1000", "testMission call reportHolsteredHilt", "wait 2",
                 "echo REPLAY_TIMEOUT", "loadGame blaster_loose_hilt", "testMission call reportHolsteredHilt",
                 "wait 1000", "testMission call reportHolsteredHilt", "wait 2", "echo TIMEOUT_END",
                 "openq4_testInput 64 impulse 2", "wait 55", "testMission call reportHolsteredHilt", "wait 2",
                 "echo SWITCH_TO_BLASTER_END", "loadGame player_throw_deflect"]
    commands += ["loadGame blaster_loose_hilt", "wait 60", "echo FIRE_WITH_LOOSE_HILT", "testMission player1",
                 "openq4_testInput 64 attack", "wait 30", "testMission player1",
                 "testMission call reportHolsteredHilt", "wait 2", "echo END_FIRE_WITH_LOOSE_HILT"]
    commands += ["loadGame blaster_loose_hilt", "echo RESELECT_LOOSE_SABER", "openq4_testInput 64 impulse 2",
                 "wait 55", "testMission call reportHolsteredHilt", "wait 2",
                 "openq4_testInput 64 attack", "wait 90", "testMission call reportHolsteredHilt", "wait 2",
                 "echo RESELECT_LOOSE_END", "loadGame blaster_loose_hilt", "echo TOUCH_LOOSE_SABER",
                 "testMission call touchHolsteredHilt", "wait 120", "testMission call reportHolsteredHilt", "wait 2",
                 "echo TOUCH_LOOSE_END", "loadGame player_throw_deflect"]
    commands += ["loadGame blaster_loose_hilt", "echo GRAVITY_RECOVERY", "testMission call reportThrowOptics",
                 "testMission call allowForceRecovery", "wait 40", "testMission call reportThrowOptics",
                 "wait 2", "echo END_GRAVITY_RECOVERY", "testMission call nearFullForce", "wait 9",
                 "echo FULL_RESERVE", "testMission call reportForceRecovery", "wait 7",
                 "testMission call reportForceRecovery", "wait 2", "echo END_FULL_RESERVE",
                 "loadGame player_throw_deflect"]
    return commands


def check_holstered_recovery(text):
    gravity = text.split("GRAVITY_RECOVERY ", 1)[1].split("END_GRAVITY_RECOVERY", 1)[0]
    energy = re.findall(r"^THROW_OPTICS .*?flight=1 active=0 force=(\d+)", gravity, re.M)
    assert len(energy) == 2 and int(energy[1]) > int(energy[0]), energy
    print(f"With the Bryar equipped and the hilt loose, Force recovered from {energy[0]} to {energy[1]}")
    full = text.split("FULL_RESERVE ", 1)[1].split("END_FULL_RESERVE", 1)[0]
    deadlines = re.findall(r"^RECOVERY_DEADLINE energy=100 next=(\d+)", full, re.M)
    assert len(deadlines) == 2 and int(deadlines[1]) - int(deadlines[0]) == 112, deadlines
    holstered = text.partition("SWITCH_TO_BLASTER")[2].partition("SWITCH_TO_BLASTER_END")[0]
    assert "LOOSE_SABER_RELEASE" in holstered and holstered.count("weapon=weapon_bryar loose=1") == 2, holstered[-1800:]
    saved = re.search(r"^LOOSE_SABER_SAVE owner=player1 .* settled=(\d+)$", holstered, re.M)
    assert saved, "Expected a stationary hilt at the checkpoint"
    settled = int(saved[1])
    live, replay = holstered.split("LIVE_TIMEOUT ", 1)[1].split("REPLAY_TIMEOUT ", 1)
    before_timeout = holstered.split("LIVE_TIMEOUT ", 1)[0]
    angles = re.findall(r"^SABER_FLIGHT_AXIS .*? hilt=jkxLooseSaber\S* angles=(.*?) socket=", before_timeout, re.M)
    assert angles, "Missing the detached hilt's final pose before the save"
    expected = tuple(map(float, angles[-1].split()))
    for interval in (live, replay.split("TIMEOUT_END ", 1)[0]):
        retained = re.findall(r"^HILT_RETAINED_ANGLES (.+)$", interval, re.M)
        assert retained
        for sample in retained:
            values = tuple(map(float, sample.split()))
            assert len(values) == 3 and all(abs(a - b) <= 0.011 for a, b in zip(values, expected)), (values, expected)
        catches = re.findall(r"^SABER_HILT_SOUND t=(\d+) owner=player1 sample=sound/jk2/weapons/saber/saber_catch\.wav ", interval, re.M)
        assert catches == [str(settled + (15000 // 16 + 1) * 16)], (settled, catches)
        assert interval.count("weapon=weapon_bryar loose=0 active=0") == 1, interval[-1800:]
    print(f"Live and restored hilts recovered once, {int(catches[0]) - settled} ms after settling, with the Bryar equipped")
    assert "weapon=weapon_saber loose=0 active=1" in holstered
    fired = text.split("FIRE_WITH_LOOSE_HILT ", 1)[1].split("END_FIRE_WITH_LOOSE_HILT", 1)[0]
    ammo = [int(value) for value in re.findall(r"^testMissionAmmo: type=ammo_blaster amount=(\d+)", fired, re.M)]
    assert len(ammo) == 2 and ammo[0] - ammo[1] == 1, ammo
    assert "weapon=weapon_bryar loose=1 active=0" in fired and "sample=sound/jk2/weapons/saber/saber_catch.wav" not in fired
    print(f"Bryar fired one shot ({ammo[0]} to {ammo[1]} cells) while the saber stayed loose")
    reselected = text.partition("RESELECT_LOOSE_SABER")[2].partition("RESELECT_LOOSE_END")[0]
    assert "weapon=weapon_saber loose=1 active=0" in reselected and "JKX_PLAYER_SABER_CATCH" in reselected and "weapon=weapon_saber loose=0 active=1" in reselected
    touched = text.partition("TOUCH_LOOSE_SABER")[2].partition("TOUCH_LOOSE_END")[0]
    sounds = re.findall(r"SABER_HILT_SOUND .*?sample=(\S+) origin=(.*?) duration=(\d+)", touched)
    assert sounds and sounds[-1][0] == "sound/jk2/weapons/saber/saber_catch.wav", sounds
    drops = [origin for sample, origin, duration in sounds if sample == "saber_off" and int(duration) > 0]
    assert drops and drops[-1] == sounds[-1][1], sounds
    assert "sample=sound/jk2/weapons/saber/saber_catch.wav" in touched and "weapon=weapon_saber loose=0 active=1" in touched


def check_throw_ranks(text):
    for rank in (1, 2, 3):
        low = text.partition(f"LOW_THROW_{rank}")[2].partition("LOW_THROW_END")[0]
        assert low and "JKX_PLAYER_SABER_THROW" not in low, f"Rank {rank} launched below the 20-point reserve"
        trial = text.partition(f"THROW_CASE_{rank}")[2].partition(f"THROW_END_{rank}")[0]
        sounds = re.findall(r"^SABER_FLIGHT_SOUND .*?actor=player1 sample=(\S+) origin=(.*?) duration=(\d+)$", trial, re.M)
        assert [sample for sample, _, _ in sounds] == [f"sound/jk2/weapons/saber/saberspin{4-rank}.wav", "sound/jk2/weapons/saber/saberhum4.wav"], sounds
        assert all(int(duration) > 0 for _, _, duration in sounds) and sounds[0][1] != sounds[1][1], sounds
        aim = re.findall(r"^SABER_THROW_AIM t=\d+ actor=player1 range=([\d.]+) posed=(\d) eyeOffset=([\d.]+) handOffset=([\d.]+)$", trial, re.M)
        assert aim and float(aim[0][0]) == (256 if rank == 1 else 400)
        assert all(int(posed) == (float(distance) >= 100) for distance, posed, _, _ in aim)
        assert any(int(posed) and float(offset) > 0.1 for _, posed, offset, _ in aim)
        assert any(float(distance) < 100 and float(offset) == 0 for distance, _, _, offset in aim)
        assert f"energy=20 remaining={10 if rank == 3 else 0}" in trial, f"Incorrect rank {rank} launch charge"
        if rank == 1:
            ranges = re.findall(r"^SABER_THROW_RANGE t=(\d+) before=(\S+) after=(\S+) limit=(\S+) returning=(\d)$",
                                trial, re.M)
            assert ranges, "Missing rank-one flight distance samples"
            crossings = []
            returns = []
            for tick, before, after, limit, returning in ranges:
                before, after, limit = map(float, (before, after, limit))
                assert limit == 256 and bool(int(returning)) == (before >= limit), (tick, before, after, limit)
                if before < limit <= after:
                    crossings.append(int(tick))
                if int(returning):
                    returns.append(int(tick))
            assert crossings and len(returns) == 1 and returns[0] > crossings[-1], (crossings, returns)
        if rank == 3:
            outbound = trial.split("JKX_PLAYER_SABER_THROW rank=3", 1)[1].split("JKX_PLAYER_SABER_RETURN", 1)[0]
            readings = [int(value) for value in re.findall(r"^LAUNCH_FORCE (\d+)", outbound, re.M)]
            changes = [(i, value) for i, value in enumerate(readings) if i == 0 or value != readings[i - 1]]
            assert [value for _, value in changes] == list(range(10, -1, -1)), changes
            # Runs with a fixed 16 ms tick: a 100 ms upkeep interval takes seven ticks.
            assert all(b - a == 7 for (a, _), (b, _) in zip(changes[1:], changes[2:])), changes
            assert len(readings) - changes[-1][0] == 7, "Expected return on the next unpaid upkeep tick"
            print("Rank three spent ten single Force points while outbound, seven ticks apart.")
        if rank == 2:
            samples = re.findall(r"^THROW_OPTICS .*?flight=(\d+) active=\d+ force=(\d+)", trial, re.M)
            flying = [int(energy) for flight, energy in samples if flight == "1"]
            assert len(flying) >= 2 and max(flying) == 0, flying
            assert samples[-1][0] == "0" and int(samples[-1][1]) > 0, samples
            steps = [(int(energy), int(deadline)) for energy, deadline in re.findall(
                r"^RECOVERY_DEADLINE energy=(\d+) next=(\d+)", trial, re.M) if int(energy)]
            steps = [step for i, step in enumerate(steps) if i == 0 or step != steps[i - 1]]
            assert len(steps) >= 4, steps
            assert all(b - a == 1 and tb - ta == 112 for (a, ta), (b, tb) in zip(steps, steps[1:])), steps
            print(f"Rank two held at zero Force across {len(flying)} flight samples; "
                  f"{len(steps)} recovery points at 112 ms intervals after catch")
        if (f"JKX_PLAYER_SABER_THROW rank={rank}" not in trial or "JKX_PLAYER_SABER_CATCH" not in trial
                or not re.search(r"SABER_PLAYER_FLIGHT .*baseDamage=10\.00", trial)
                or not re.search(r"SABER_PLAYER_FLIGHT .*baseDamage=0\.10", trial)):
            raise RuntimeError(f"Incomplete outbound/return flight at rank {rank}")


def check_consecutive_cuts(log):
    cases = re.findall(r"^CONSECUTIVE_(\d+_\w+) *\n(.*?)^CONSECUTIVE_END", log, re.M | re.S)
    assert len(cases) == 6
    verified = []
    unmarked = []
    for name, interval in cases:
        damage = None
        cuts = []
        for line in interval.splitlines():
            if line.startswith("SABER_BODY_DAMAGE ") and "victim=ally_target " in line:
                damage = re.search(r"t=(\d+).*health=(-?\d+)->(-?\d+)", line)
            if line.startswith("SABER_LIMB_LAUNCH actor=ally_target "):
                assert damage and int(damage[3]) <= 0
                cuts.append((int(damage[1]), line.split("part=")[1].split()[0]))
                damage = None
        print(name, cuts)
        if len(cuts) >= 2:
            assert len({part for _, part in cuts}) == len(cuts)
            assert all(b[0] > a[0] for a, b in zip(cuts, cuts[1:]))
            verified.append(name)
        if name.startswith("0_"):
            marked = {int(t) for t in re.findall(r"^SABER_CUT_CONTACT t=(\d+) victim=ally_target ", interval, re.M)}
            unmarked.extend((name, t, part) for t, part in cuts[1:] if t not in marked)
    assert verified, "No two player damage passes separated distinct parts"
    assert unmarked, "No unrestricted repeat cut without a cap-angle match"
    print("Unmarked subsequent cuts:", unmarked)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--style-reload", action="store_true", help="restore the selected saber style with the saber or Bryar equipped")
    parser.add_argument("--catch-attack", action="store_true", help="hold attack while the saber returns on Pit")
    parser.add_argument("--flight-audio-reload", action="store_true", help="verify a player saber loop across an airborne save")
    parser.add_argument("--galak-shield", action="store_true", help="exercise the Galak Mech shield in Pit")
    parser.add_argument("--throw-tracking", action="store_true", help="throw away from a nearby tracked enemy and repeat without a target")
    parser.add_argument("--return-deflection", action="store_true", help="intercept a returning player hilt with Luke on upper Pit")
    parser.add_argument("--throw-ranks", action="store_true", help="check player launch, steering and catch at all three ranks")
    parser.add_argument("--travel-rank", action="store_true", help="carry rank-one saber throw through a native level exit")
    parser.add_argument("--flight-bolt", action="store_true", help="cross the player's airborne blade with an E-11 bolt")
    parser.add_argument("--throw-optics", action="store_true", help="check both orders of selecting optics and throwing the saber")
    parser.add_argument("--rear-optics", action="store_true", help="compare medium and strong rear attacks with clear vision and both optics")
    parser.add_argument("--rear-range", action="store_true", help="check backward attack selection between two Pit opponents")
    parser.add_argument("--look-corpse", action="store_true", help="check saber target selection after an opponent dies")
    parser.add_argument("--limb-view", choices=("kyle", "reborn"), help="inspect a detached head and body in Pit")
    parser.add_argument("--limb-restore", action="store_true", help="save and restore a detached limb in Pit")
    parser.add_argument("--repeat-cut", action="store_true", help="check independent, duplicate and nested cuts after losing a limb")
    parser.add_argument("--corpse-cut", action="store_true", help="strike an intact Reborn after a lethal saber hit in Pit")
    parser.add_argument("--consecutive-cuts", action="store_true", help="land a second separation using player attack input")
    parser.add_argument("--ordinary-cut", action="store_true", help="exercise lethal full-speed player cuts on a posed Pit target")
    parser.add_argument("--allied-contact", action="store_true", help="strike allied Luke with a held saber on upper Pit")
    parser.add_argument("--trace-allied-pose", action="store_true", help="replay Luke's posed contact depths in the allied-contact fixture")
    parser.add_argument("--medium-flip", action="store_true", help="jump during a medium windup against an off-axis opponent")
    parser.add_argument("--brush-throw", action="store_true", help="throw through breakable glass into a solid panel from the Pit start")
    parser.add_argument("--maglock-face", action="store_true", help="test held blade damage with a covered lock center")
    parser.add_argument("--maglock-release", action="store_true", help="test shared door maglocks and reload")
    parser.add_argument("--prop-callbacks", action="store_true", help="test mixed-title breakable script state across reload")
    parser.add_argument("--roll-input", action="store_true", help="check held attack and throw during a grounded player roll")
    parser.add_argument("--holstered-hilt", action="store_true", help="check timed return, manual reselect and touch with the Bryar equipped")
    parser.add_argument("--wet-input", action="store_true", help="press primary and throw with the held Pit hilt submerged, then drain it")
    args = parser.parse_args()
    if args.trace_allied_pose and not args.allied_contact:
        parser.error("--trace-allied-pose requires --allied-contact")
    root = Path(__file__).resolve().parents[2]
    sys.path.insert(0, str(root / "tools/build"))
    from convert_kejim_campaign import native_run

    profile = root / ".tmp/jkx/test-profiles/charge-light"
    if args.prop_callbacks:
        check_prop_callbacks(root, profile, args.q4, native_run)
        return
    if args.maglock_release:
        check_maglock_release(root, profile, args.q4, native_run)
        return
    if args.maglock_face:
        check_maglock_face(root, profile, args.q4, native_run)
        return
    if args.brush_throw:
        check_brush_throw(root, profile, args.q4, native_run)
        return
    if args.catch_attack:
        check_catch_attack(root, profile, args.q4, native_run)
        return
    game = profile / "jkx"
    override = game / "maps/jk2/pit.script"
    if override.exists():
        raise RuntimeError(f"Refusing to replace an existing map override: {override}")
    override.parent.mkdir(parents=True, exist_ok=True)
    (game / "configs").mkdir(parents=True, exist_ok=True)
    if not (args.return_deflection or args.galak_shield or args.roll_input or args.throw_tracking or args.travel_rank or args.flight_bolt or args.flight_audio_reload or args.holstered_hilt or args.wet_input or args.throw_ranks or args.throw_optics or args.rear_optics or args.rear_range or args.look_corpse or args.allied_contact or args.ordinary_cut or args.corpse_cut or args.consecutive_cuts or args.limb_restore or args.limb_view or args.repeat_cut or args.medium_flip):
        for role, count in (("player", 6), ("npc", 12)):
            for index in range(count):
                (game / f"screenshots/saber-smoke-{role}-{index}.png").unlink(missing_ok=True)
    commands = [
        "devmap jk2/pit", "waitMsec 1200", "testMission call smokeSetup",
        "give all", "testWeaponScope weapon_saber", "pm_thirdPerson 1",
        "waitMsec 1000", "openq4_testInput 100 attack",
    ]
    for index in range(6):
        commands += ["waitMsec 120", f'screenshot "screenshots/saber-smoke-player-{index}.png"']
    commands += ["testMission call smokePlayerResult", "set d_saberBattleLog 1", "set com_fixedTic 1", "wait 120"]
    throw_commands = []
    for rank in (1, 2, 3):
        throw_commands += [f"echo LOW_THROW_{rank}", f"testMission call lowThrowRank{rank}", "wait 20",
                     "openq4_testInput 160 zoom aim throw_target joint thoracic", "wait 25",
                     "openq4_testInput 0", "wait 5", "remove throw_target", "echo LOW_THROW_END"]
        throw_commands += [f"echo THROW_CASE_{rank}", f"testMission call throwRank{rank}",
                     "wait 20", "openq4_testInput 1600 zoom aim throw_target joint thoracic"]
        if rank == 2:
            throw_commands += ["wait 4", "testMission call allowForceRecovery",
                               *(["wait 4", "testMission call reportForceRecovery"] * 25), "wait 1"]
        elif rank == 3:
            throw_commands += ["wait 1", "testMission call reportLaunchEnergy"] * 105
        else:
            throw_commands += ["wait 105"]
        throw_commands.append("openq4_testInput 0")
        if rank == 2:
            # Keep sampling after release so the return flight and post-catch Force ticks are both observed.
            throw_commands += ["wait 4", "testMission call reportForceRecovery"] * 45
        else:
            throw_commands.append("wait 180")
        throw_commands += ["testMission call reportThrowOptics", "wait 1", "remove throw_target",
                     f"echo THROW_END_{rank}"]
    commands += throw_commands
    cases, boss_script = deflection_cases()
    commands += ["saveGame player_throw_deflect", *cases, "loadGame player_throw_deflect"]
    flight_bolt = ["echo PLAYER_FLIGHT_BOLT", "testMission call throwRank1", "wait 20",
                 "openq4_testInput 600 zoom aim throw_target joint thoracic", "wait 6",
                 "testMission call crossPlayerThrow", "wait 100", "openq4_testInput 0",
                 "listSpawnArgs player1", "echo PLAYER_FLIGHT_BOLT_END"]
    commands += flight_bolt + ["loadGame player_throw_deflect"]
    commands += holstered_commands()
    commands += ["echo OWNER_DEATH_IN_FLIGHT", "testMission call throwRank1", "wait 20",
                 "openq4_testInput 1000 zoom aim throw_target joint thoracic", "wait 6",
                 "damage player1 10000", "waitMsec 5500", "echo OWNER_DEATH_END", "loadGame player_throw_deflect"]
    commands += ["echo PLAYER_SWITCH_BLADE_OFF", "testMission call throwRank1", "wait 20",
                 "openq4_testInput 1000 zoom aim throw_target joint thoracic", "wait 6",
                 "openq4_testInput 32 impulse 2", "wait 120", "openq4_testInput 0", "echo PLAYER_SWITCH_END",
                 "loadGame player_throw_deflect"]
    commands += ["echo THROW_AT_PANEL", "testMission call throwAtPanel", "wait 20",
                 "openq4_testInput 800 zoom aim throw_target joint thoracic", "wait 11",
                 "openq4_testInput 32 impulse 2", "wait 130",
                 "openq4_testInput 0", "echo THROW_PANEL_END", "loadGame player_throw_deflect"]
    commands += ["testMission call wetHilt", "wait 25", "set d_saberBattleLog 0",
                 "testWeaponScope weapon_bryar", "testMission call smokeNPCSetup"]
    for index in range(12):
        commands += ["waitMsec 400", f'screenshot "screenshots/saber-smoke-npc-{index}.png"']
    commands += ["wait 240", "testMission call smokeNPCResult", "waitMsec 100", "echo SABER_SMOKE_DONE"]
    label = "saber-smoke"
    if args.roll_input:
        label = "pit-player-roll-input"
        commands = ["devmap jk2/pit", "com_fixedTic 1", "wait 90", "give all", "testWeaponScope weapon_saber",
                    "testMission call throwSetup", "wait 2", "remove tavion", "remove throw_target", "pm_thirdPerson 1",
                    "d_saberBattleLog 1", "wait 90", "saveGame pit_roll_ready", "wait 2"]
        for button in ("attack", "zoom"):
            commands += ["loadGame pit_roll_ready", "wait 10", f"echo ROLL_{button}", "openq4_testInput 192 forward 127 run",
                         "wait 10", "openq4_testInput 96 forward 127 run crouch", "wait 4",
                         "listSpawnArgs player1", "testMission player1", f"openq4_testInput 128 {button}", "wait 80",
                         "testMission player1", "echo END_ROLL", "openq4_testInput 160 attack", "wait 55", "echo END_RECOVERY"]
        commands += ["loadGame pit_roll_ready", "wait 10", "echo FALL_INPUTS", "testHitMaterials player1 saberParryFall",
                     "wait 8", "openq4_testInput 128 attack", "wait 12", "openq4_testInput 128 zoom",
                     "wait 180", "echo END_FALL_INPUTS", "openq4_testInput 160 attack", "wait 55", "echo END_RECOVERY"]
        commands.append("echo SABER_SMOKE_DONE")
    if args.holstered_hilt:
        label = "pit-holstered-hilt"
        commands = ["devmap jk2/pit", "set com_fixedTic 1", "wait 60", "remove tavion", "give all",
                    "testWeaponScope weapon_saber", "set d_saberBattleLog 1", "wait 80",
                    "saveGame player_throw_deflect", *holstered_commands(), "echo SABER_SMOKE_DONE"]
    if args.flight_audio_reload:
        label = "pit-player-flight-audio-reload"
        outbound = ["wait 12", "listSoundVoices", "wait 20"]
        returning = ["wait 12", "listSoundVoices", "wait 100", "listSoundVoices"]
        commands = ["devmap jk2/pit", "set com_fixedTic 1", "wait 90", "remove tavion", "give all",
                    "testWeaponScope weapon_saber", "wait 90", "testMission call throwRank1", "wait 20",
                    "remove throw_target", "wait 2", "set d_saberBattleLog 1", "openq4_testInput 80 zoom",
                    "wait 5", "saveGame pit_flight_audio", "echo AUDIO_ORIGINAL", *outbound,
                    "saveGame pit_return_audio", *returning, "loadGame pit_flight_audio", "echo AUDIO_RESTORED",
                    *outbound, *returning, "loadGame pit_return_audio", "echo RETURN_RESTORED", *returning,
                    "echo SABER_SMOKE_DONE"]
    throw_cases = (("tracked", 0), ("cleared", 0), ("impact", 0), ("between", 0), ("mode1", 1), ("mode2", 2), ("mode3", 3))
    if args.throw_tracking:
        label = "pit-player-throw-tracking"
        commands = ["devmap jk2/pit", "com_fixedTic 1", "wait 90", "remove tavion", "give all",
                    "testWeaponScope weapon_saber", "pm_thirdPerson 1", "d_saberBattleLog 1",
                    "testMission call throwRank3", "wait 90", "testMission call faceAwayFromTarget", "wait 4",
                    "saveGame tracked_throw_start"]
        for case, mode in throw_cases:
            commands += ["loadGame tracked_throw_start", f"g_saberRealisticCombat {mode}", f"echo THROW_{case}"]
            if case == "cleared":
                commands += ["testMission call forgetThrowTarget"]
            if case in ("impact", "between"):
                commands += [f"set impactOffset {4 if case == 'impact' else 8}", "testMission call staggerThrowContact"]
            commands += ["testMission call holdLookSelection", "wait 3", "testMission call reportRearTrace",
                         "testMission throw_target", "openq4_testInput 950 zoom", "wait 58", "testMission throw_target",
                         "wait 100", "echo END_TRACKED_THROW"]
        commands.append("g_saberRealisticCombat 0")
        commands.append("echo SABER_SMOKE_DONE")
    if args.throw_ranks:
        label = "pit-player-throw-ranks"
        commands = ["devmap jk2/pit", "set com_fixedTic 1", "wait 90", "testMission call smokeSetup", "give all",
                    "testWeaponScope weapon_saber", "pm_thirdPerson 1", "wait 90", "set d_saberBattleLog 1",
                    "testMission call disableMeleeOffense", "wait 2",
                    "echo ZERO_OFFENSE_CUT", "openq4_testInput 350 attack aim smoke_target joint thoracic",
                    "wait 100", "testMission call smokePlayerResult", "wait 2", "echo ZERO_OFFENSE_END",
                    *throw_commands, "testMission call throwRank1", "wait 60",
                    "echo SCRIPT_WEAPON_LOCK", "testMission call lockPlayerWeapons", "wait 2",
                    "openq4_testInput 32 impulse 14", "wait 100", "testMission call reportHolsteredHilt", "wait 2",
                    "openq4_testInput 32 impulse 15", "wait 100", "testMission call reportHolsteredHilt", "wait 2",
                    "openq4_testInput 64 impulse 0", "wait 45", "openq4_testInput 80 zoom", "wait 12",
                    "testMission call reportHolsteredHilt", "testMission call reportLaunchEnergy", "wait 2",
                    "testMission call unlockPlayerWeapons", "wait 2", "openq4_testInput 64 impulse 0", "wait 100",
                    "testMission call reportHolsteredHilt", "wait 2", "echo END_SCRIPT_WEAPON_LOCK",
                    "echo UNLOCKED_CYCLE", "openq4_testInput 32 impulse 14", "wait 100",
                    "testMission call reportHolsteredHilt", "wait 2", "openq4_testInput 32 impulse 15", "wait 100",
                    "testMission call reportHolsteredHilt", "wait 2", "echo END_UNLOCKED_CYCLE",
                    "openq4_testInput 64 impulse 2", "wait 55",
                    "testMission call blockLaunchHand", "wait 2", "echo BLOCKED_HAND",
                    "openq4_testInput 80 zoom", "wait 16", "testMission call reportLaunchEnergy",
                    "wait 4", "echo CLEARED_HAND", "remove launch_blocker", "wait 8",
                    "openq4_testInput 80 zoom", "wait 24", "echo SABER_SMOKE_DONE"]
    if args.wet_input:
        label = "pit-wet-hilt-input"
        commands = ["devmap jk2/pit", "set com_fixedTic 1", "wait 60", "remove tavion", "give all",
                    "testWeaponScope weapon_saber", "testMission call wetInputSetup", "wait 90",
                    "set d_saberBattleLog 1", "testMission call reportHolsteredHilt", "wait 3", "testMission call floodPlayerHilt",
                    "wait 25", "echo WET_INPUT", "openq4_testInput 160 attack", "wait 30",
                    "openq4_testInput 160 zoom", "wait 30", "testMission call reportHolsteredHilt", "wait 3",
                    "echo DRY_INPUT", "remove hilt_pool", "wait 10", "openq4_testInput 160 zoom", "wait 5",
                    "testMission call reportHolsteredHilt", "wait 8", "echo SABER_SMOKE_DONE"]
    if args.throw_optics:
        label = "pit-player-throw-optics"
        commands = ["devmap jk2/pit", "set com_fixedTic 1", "wait 90", "remove tavion", "give all",
                    "testWeaponScope weapon_saber", "testMission call wetInputSetup", "remove throw_target", "wait 90"]
        for optics in ("use_lightamp_goggles", "use_electrobinoculars"):
            commands += [optics, "wait 5", "openq4_testInput 80 zoom", "wait 10",
                         "testMission call reportThrowOptics", "wait 2", optics, "wait 20"]
        commands += ["openq4_testInput 800 zoom", "wait 3", "use_lightamp_goggles", "wait 2",
                     "testMission call reportThrowOptics", "wait 2", "use_electrobinoculars", "wait 2",
                     "testMission call reportThrowOptics", "wait 180", "use_lightamp_goggles", "wait 2",
                     "testMission call reportThrowOptics", "wait 2", "use_lightamp_goggles", "wait 20"]
        for mode in ("clear", "use_lightamp_goggles", "use_electrobinoculars"):
            commands += ["devmap jk2/pit", "wait 90", "remove tavion", "give all", "testWeaponScope weapon_saber",
                         "testMission call wetInputSetup", "wait 2", "remove throw_target", "pm_thirdPerson 1",
                         "saberStyle 1", "set d_saberBattleLog 1", "wait 90"]
            if mode != "clear":
                commands += [mode, "wait 5"]
            commands += [f"echo LUNGE_{mode}", "testMission call reportThrowOptics", "wait 2",
                         "openq4_testInput 160 forward 127 crouch attack", "wait 90", "echo END_LUNGE"]
        commands.append("echo SABER_SMOKE_DONE")
    if args.rear_optics:
        label = "pit-player-rear-optics"
        commands = ["devmap jk2/pit", "set com_fixedTic 1", "wait 90", "remove tavion", "give all",
                    "testWeaponScope weapon_saber", "testMission call wetInputSetup", "wait 90",
                    "pm_thirdPerson 1", "set d_saberBattleLog 1", "testMission call faceAwayFromTarget",
                    "wait 4", "saveGame rear_optics_start"]
        for style in (2, 3):
            for mode in ("clear", "use_lightamp_goggles", "use_electrobinoculars"):
                commands += ["loadGame rear_optics_start", f"saberStyle {style}", "wait 5"]
                if mode != "clear":
                    commands += [mode, "wait 5"]
                commands += [f"echo REAR_{style}_{mode}", "testMission call reportThrowOptics", "wait 2",
                             "openq4_testInput 160 back 127 attack", "wait 45", "echo END_REAR"]
        for rear_case in ("wall", "enemy", "neutral"):
            commands += ["loadGame rear_optics_start", "saberStyle 3", "testMission call prepareRearTrace", "wait 12"]
            if rear_case == "wall":
                commands += ["testMission call blockRearTrace", "wait 2"]
            if rear_case == "neutral":
                commands += ["testMission call neutralRearTarget", "wait 12"]
            commands += [f"echo REAR_TRACE_{rear_case}", "testMission call reportRearTrace", "wait 2",
                         "openq4_testInput 160 back 127 attack", "wait 45", "testMission call reportRearTrace",
                         "wait 2", "echo END_TRACE"]
        commands.append("echo SABER_SMOKE_DONE")
    if args.medium_flip:
        label = "pit-player-medium-flip"
        flip_cases = (("off_axis", 48, 48, 0, True), ("locked", 48, 48, 1, False),
                      ("distant", 80, 80, 0, False), ("outside_cone", 70, 8, 0, False),
                      ("fallen", 48, 48, 0, False), ("rising_early", 48, 48, 0, False),
                      ("rising_late", 48, 48, 0, True))
        draw_offsets = {f"off_axis_draw_{n}": n for n in range(1, 5)}
        flip_cases += tuple((case, 48, 48, 0, True) for case in draw_offsets)
        flip_poses = {"fallen": ("BOTH_KNOCKDOWN1", 8), "rising_early": ("BOTH_GETUP1", 24),
                      "rising_late": ("BOTH_GETUP1", 25)}
        commands = ["devmap jk2/pit", "com_fixedTic 1", "wait 90", "remove tavion", "give all",
                    "testWeaponScope weapon_saber", "pm_thirdPerson 1", "saberStyle 2", "d_saberBattleLog 1",
                    "testMission call wetInputSetup", "wait 90", "saveGame medium_flip_start", "wait 4"]
        for case, x, y, locked, _ in flip_cases:
            commands += ["loadGame medium_flip_start", f"set flipX {x}", f"set flipY {y}", f"set flipLocked {locked}",
                         "testMission call placeFlipTarget", "wait 12", f"echo FLIP_{case}"]
            if case in draw_offsets:
                draws = draw_offsets[case]
                commands.append(f'script "float i; for (i=0; i<{draws}; i++) {{ sys.random(1); }}"')
            if case in flip_poses:
                pose, delay = flip_poses[case]
                commands += [f"set flipPose {pose}", "testMission call poseFlipTarget", f"wait {delay}"]
            commands += ["testMission call reportTrackedOpponent", "wait 2", "openq4_testInput 160 attack",
                         "wait 5", "testMission throw_target", "testMission call sampleFlipFlight", "openq4_testInput 200 jump attack", "wait 1",
                         "openq4_testInput 0", "testMission throw_target", "wait 2", "openq4_testInput 192 right 127",
                         "wait 77", "echo END_FLIP"]
        commands += ["loadGame medium_flip_start", "set flipX 48", "set flipY 48", "set flipLocked 0",
                     "testMission call placeFlipTarget", "wait 12", "echo THROW_DURING_FLIP",
                     "testMission call reportTrackedOpponent", "wait 2", "openq4_testInput 160 attack",
                     "wait 5", "openq4_testInput 200 jump attack", "wait 1", "openq4_testInput 0",
                     "wait 4", "testMission player1", "openq4_testInput 80 zoom", "wait 3",
                     "testMission player1", "wait 150", "testMission player1", "echo END_THROW_FLIP"]
        for case, direction, wait_frames in (("forward", "forward", 4), ("right", "right", 4), ("descending", "forward", 28)):
            commands += ["loadGame medium_flip_start", "g_saberAutoAim 0", "set flipX 20", "set flipY 70",
                         "set flipLocked 0", "testMission call placeFlipTarget", "wait 12",
                         f"echo READY_FLIP_{case}", f"openq4_testInput 96 {direction} 127 jump", f"wait {wait_frames - 1}",
                         "testMission player1", "wait 1",
                         "testMission call reportTrackedOpponent", "testMission player1",
                         "openq4_testInput 48 forward 127 attack", "wait 6", "openq4_testInput 0",
                         "wait 30", "echo END_READY_FLIP", "g_saberAutoAim 1"]
        commands.append("echo SABER_SMOKE_DONE")
    if args.rear_range:
        label = "pit-player-rear-range"
        cases_range = ((1, 100, 96, False), (1, 160, 96, True), (1, 240, 152, False),
                       (2, 160, 96, False), (2, 240, 152, True), (2, 240, 200, False),
                       (3, 240, 152, True))
        commands = ["devmap jk2/pit", "set com_fixedTic 1", "wait 90", "remove tavion", "give all",
                    "testWeaponScope weapon_saber", "pm_thirdPerson 1", "set d_saberBattleLog 1",
                    "testMission call wetInputSetup", "wait 90", "saveGame rear_range_start"]
        for style, front, rear, _ in cases_range:
            commands += ["loadGame rear_range_start", f"saberStyle {style}", f"set frontRange {front}",
                         f"set rearRange {rear}", "testMission call setupTwoTargets", "wait 12",
                         f"echo RANGE_{style}_{front}_{rear}", "testMission call reportTrackedOpponent", "wait 2",
                         "openq4_testInput 160 back 127 attack", "wait 45", "testMission call reportTrackedOpponent",
                         "wait 2", "echo END_RANGE"]
        commands.append("echo SABER_SMOKE_DONE")
    if args.look_corpse:
        label = "pit-player-look-corpse"
        commands = ["devmap jk2/pit", "set com_fixedTic 1", "wait 90", "remove tavion", "give all",
                    "testWeaponScope weapon_saber", "d_saberBattleLog 1", "testMission call wetInputSetup", "wait 90",
                    "testMission call reportRearTrace", "wait 2", "testMission call killLookOpponent", "wait 12", "saveGame look_corpse",
                    "testMission call clearLookOpponent", "wait 3", "testMission call reportRearTrace", "wait 2",
                    "openq4_testInput 500 attack", "wait 2", "testMission call clearLookOpponent", "wait 3",
                    "testMission call reportRearTrace", "wait 40", "testMission call reportRearTrace", "wait 260",
                    "testMission call reportRearTrace", "wait 2", "loadGame look_corpse",
                    'spawn stormtrooper name live_opponent origin "840 -1050 -31.75" team 1 ignoreEnemies 1',
                    "wait 4", "testMission call clearLookOpponent", "wait 3", "testMission call reportTrackedOpponent",
                    "wait 2", "echo SABER_SMOKE_DONE"]
    if args.repeat_cut:
        label = "pit-repeat-cut"
        # Outcast hitLoc_t: left arm (13), its hand (15), and head (16).
        replay = ["testHitMaterials ally_target detachLimb 13", "wait 2",
                  "testHitMaterials ally_target detachLimb 15", "wait 2",
                  "testHitMaterials ally_target detachLimb 16", "wait 2",
                  "testHitMaterials ally_target detachLimb 14", "wait 2",
                  "testHitMaterials ally_target detachLimb 12", "wait 2"]
        commands = ["devmap jk2/pit", "com_fixedTic 1", "wait 90", "notarget",
                    "testMission call rebornCutSetup", "wait 24", "g_dismemberment 11381138",
                    "d_saberBattleLog 1", "testHitMaterials ally_target detachLimb 13", "wait 2",
                    "saveGame repeat_cut_arm", "echo REPEAT_CUT_LIVE", *replay,
                    "loadGame repeat_cut_arm", "echo REPEAT_CUT_RELOAD", *replay, "echo SABER_SMOKE_DONE"]
    if args.limb_view:
        label = "pit-head-" + args.limb_view
        actor = "player1" if args.limb_view == "kyle" else "ally_target"
        commands = ["devmap jk2/pit", "com_fixedTic 1", "wait 90", "notarget",
                    "testMission call rebornCutSetup", "wait 24", "g_dismemberment 3", "d_saberBattleLog 1"]
        if actor == "player1":
            commands += ["remove ally_target", "pm_thirdPerson 1", "pm_thirdPersonRange 120", "pm_thirdPersonAngle 135"]
        commands += [
            "r_shadows 1", "g_presentationInterpolation 1",
            f"testHitMaterials {actor} detachLimb 16", f"testHitMaterials {actor} limbDrawPose",
            "wait 2", f'screenshot "screenshots/{label}-detach.png"', "wait 8",
            f'screenshot "screenshots/{label}-flight.png"', f"testHitMaterials {actor} limbDrawPose",
            "echo SABER_SMOKE_DONE",
        ]
    if args.limb_restore:
        label = "pit-severed-limb-restore"
        commands = ["devmap jk2/pit", "com_fixedTic 1", "wait 90", "give all", "testWeaponScope weapon_saber",
                    "saberStyle 2", "notarget", "g_saberRealisticCombat 1", "g_dismemberment 3", "d_saberBattleLog 1",
                    "testMission call rebornCutSetup", "wait 24", "testMission call prepareCutTarget", "wait 4",
                    "openq4_testInput 1300 attack aim ally_target joint rhumerus", "wait 85", "saveGame severed_limb",
                    "wait 8", "saveGame limb_followup", "echo LIMB_RELOAD", "loadGame severed_limb", "wait 8",
                    "saveGame limb_followup", "noclip", "setviewpos 815 -1250 8 20 88 0", "wait 3",
                    'screenshot "screenshots/pit-severed-limb.png"', "g_saberRealisticCombat 0", "echo SABER_SMOKE_DONE"]
    if args.corpse_cut:
        label = "pit-corpse-cut"
        commands = ["devmap jk2/pit", "com_fixedTic 1", "wait 90", "give all", "testWeaponScope weapon_saber",
                    "saberStyle 2", "notarget", "g_saberRealisticCombat 0", "d_saberBattleLog 1",
                    "testMission call rebornCutSetup", "wait 24", "testMission call prepareCutTarget",
                    "wait 2", "saveGame corpse_cut_stance", "wait 2"]
        for mode in ("ordinary", "unrestricted"):
            for joint in ("rhumerus", "lradius", "rhand", "thoracic"):
                commands += ["loadGame corpse_cut_stance", "g_dismemberment 0", "g_dismemberProbabilities 1",
                             f"echo CORPSE_TRIAL_{mode}_{joint}", f"testMission call {mode}CorpseCuts", "wait 2",
                             f"openq4_testInput 1300 attack aim ally_target joint {joint}", "wait 105",
                             "echo CORPSE_END"]
        for joint in ("rhumerus", "lradius", "rhand", "thoracic"):
            commands += ["loadGame corpse_cut_stance", "g_dismemberment 0", "g_dismemberProbabilities 1",
                         f"echo CARRIER_TRIAL_{joint}", "testMission call carryCutTargetKey",
                         "testMission call unrestrictedCorpseCuts", "wait 2",
                         f"openq4_testInput 1300 attack aim ally_target joint {joint}", "wait 105",
                         "echo CORPSE_END"]
        commands += ["g_dismemberment 3", "echo SABER_SMOKE_DONE"]
    if args.consecutive_cuts:
        label = "pit-consecutive-saber-cuts"
        commands = ["devmap jk2/pit", "com_fixedTic 1", "wait 90", "give all", "testWeaponScope weapon_saber",
                    "saberStyle 2", "notarget", "d_saberBattleLog 1", "testMission call rebornCutSetup",
                    "wait 24", "testMission call prepareCutTarget", "wait 2", "saveGame consecutive_cut_stance"]
        commands.append("g_dismemberProbabilities 1")
        for realistic in (0, 2):
            for joint in ("lradius", "rhand", "rhumerus"):
                commands += ["loadGame consecutive_cut_stance", f"g_saberRealisticCombat {realistic}",
                             "g_dismemberment 11381138", f"echo CONSECUTIVE_{realistic}_{joint}", "wait 2",
                             f"openq4_testInput 1300 attack aim ally_target joint {joint}", "wait 85",
                             "openq4_testInput 1200 attack aim ally_target joint pelvis", "wait 85",
                             "echo CONSECUTIVE_END"]
        commands += ["g_saberRealisticCombat 0", "g_dismemberment 3", "echo SABER_SMOKE_DONE"]
    if args.ordinary_cut:
        label = "pit-player-limb-cuts"
        commands = ["g_saberRealisticCombat 0", "devmap jk2/pit", "com_fixedTic 1", "wait 90", "give all", "testWeaponScope weapon_saber",
                    "saberStyle 2", "notarget", "g_dismemberProbabilities 1", "g_dismemberment 3", "d_saberBattleLog 1", "testMission call rebornCutSetup", "wait 24",
                    "testMission call prepareCutTarget", "wait 2", "saveGame saber_cut_stance", "wait 2"]
        for joint in ("thoracic", "rhand", "lradius", "cranium", "pelvis", "rhumerus"):
            for move in ("", "left 50"):
                commands += ["loadGame saber_cut_stance", f"echo CUT_TRIAL_{joint}", "wait 2",
                             f"openq4_testInput 1300 {move} attack aim ally_target joint {joint}", "wait 105", "echo CUT_TRIAL_END"]
        for joint in ("thoracic", "lradius", "rhumerus"):
            commands += ["loadGame saber_cut_stance", f"echo KEY_TRIAL_{joint}", "testMission call equipCutTargetKey",
                         "wait 2", f"openq4_testInput 1300 attack aim ally_target joint {joint}",
                         "wait 105", "echo KEY_TRIAL_END"]
        for visible in (1, 0):
            commands += ["loadGame saber_cut_stance", "testMission call qualifyArmContact", f"g_dismemberment {3 * visible}", f"echo CUT_VISIBLE_{visible}",
                         "wait 2", "openq4_testInput 1300 attack aim ally_target joint rhumerus",
                         "wait 105", "echo END_VISIBLE"]
        for threshold in ("low", "high"):
            commands += ["loadGame saber_cut_stance", "g_dismemberProbabilities 0", "g_dismemberment 3",
                         f"testMission call {threshold}CutThreshold", f"echo CUT_THRESHOLD_{threshold}", "wait 2",
                         "openq4_testInput 1300 attack aim ally_target joint rhumerus", "wait 105", "echo END_THRESHOLD"]
        commands += ["loadGame saber_cut_stance", "testMission call qualifyArmContact",
                     "g_dismemberProbabilities 201", "echo CUT_SCALE_HIGH", "wait 2",
                     "openq4_testInput 1300 attack aim ally_target joint rhumerus", "wait 105", "echo END_SCALE"]
        for scale in (0, 201):
            commands += ["loadGame saber_cut_stance", "g_saberRealisticCombat 1", f"g_dismemberProbabilities {scale}",
                         "testMission call highCutThreshold", f"echo REALISTIC_CUT_{scale}", "wait 2",
                         "openq4_testInput 1300 attack aim ally_target joint rhumerus", "wait 105", "echo END_REALISTIC_CUT"]
        commands.append("g_saberRealisticCombat 0")
        commands.append("g_dismemberProbabilities 1")
        commands.append("g_dismemberment 3")
        for mode in range(4):
            commands += ["loadGame saber_cut_stance", f"g_saberRealisticCombat {mode}", f"echo DAMAGE_MODE_{mode}",
                         "wait 8", "openq4_testInput 1300 attack aim ally_target joint rhumerus", "wait 105", "echo END_MODE"]
        for mode in (0, 1):
            commands += ["loadGame saber_cut_stance", "saberStyle 3", f"g_saberRealisticCombat {mode}",
                         f"echo STRONG_MODE_{mode}", "wait 8", "openq4_testInput 1600 attack aim ally_target joint rhumerus",
                         "wait 125", "echo END_STRONG"]
        commands.append("g_saberRealisticCombat 0")
        commands.append("echo SABER_SMOKE_DONE")
    if args.allied_contact:
        label = "pit-player-allied-contact"
        commands = ["devmap jk2/pit", "com_fixedTic 1", "wait 90", "give all", "testWeaponScope weapon_saber",
                    "saberStyle 2", "d_saberBattleLog 1", "testMission call alliedContactSetup", "wait 24",
                    "saveGame allied_stance", "wait 2", "echo ALLIED_STRIKE", "testMission call reportSaberHitStats", "wait 1", "openq4_testInput 1200 attack aim ally_target joint thoracic", "wait 95",
                    "testMission ally_target", "testMission call reportSaberHitStats", "wait 2", "echo END_ALLIED_STRIKE",
                    "saveGame allied_hit_stats", "wait 2"]
        if args.trace_allied_pose:
            commands.insert(1, "d_saberTracePose 1")
        for joint, motion in (("pelvis", ""), ("ltibia", "crouch")):
            commands += ["loadGame allied_stance"]
            if joint == "ltibia":
                commands += ["testMission call raiseContactTarget", "wait 12"]
            commands += [f"echo ALLIED_REGION_{joint}", "testMission call reportSaberHitStats",
                         "wait 1", f"openq4_testInput 2000 {motion} attack aim ally_target joint {joint}", "wait 135",
                         "testMission call reportSaberHitStats", "wait 2", "echo END_ALLIED_REGION"]
        commands += ["loadGame allied_hit_stats", "echo RESTORED_ALLIED_STATS", "testMission call reportSaberHitStats",
                     "wait 2", "echo SABER_SMOKE_DONE"]
    if args.flight_bolt:
        label = "pit-player-flight-bolt"
        commands = ["devmap jk2/pit", "com_fixedTic 1", "wait 90", "remove tavion", "give all",
                    "testWeaponScope weapon_saber", "wait 90", "d_saberBattleLog 1",
                    *flight_bolt, "echo SABER_SMOKE_DONE"]
    if args.travel_rank:
        label = "pit-saber-throw-travel"
        commands = ["devmap jk2/pit", "wait 90", "give all", "testMission call prepareTravel",
                    "com_fixedTic 1", "testWeaponScope weapon_saber", "wait 90",
                    "openq4_testInput 80 zoom", "wait 180",
                    "saberStyle 3", "openq4_testInput 32 impulse 2", "wait 40",
                    "echo BEFORE_TRAVEL", "listSpawnArgs player1",
                    "trigger travel_exit", "wait 160", "echo AFTER_TRAVEL", "listSpawnArgs player1",
                    "set d_saberBattleLog 1", "openq4_testInput 384 attack", "wait 100",
                    "testMission call reportHolsteredHilt", "wait 2",
                    "com_fixedTic 1", "testWeaponScope weapon_saber", "wait 90", "d_saberBattleLog 1",
                    "echo SPAWN_THROW", "openq4_testInput 80 zoom", "wait 180",
                    "saveGame saber_throw_count", "echo UPPER_THROW",
                    "testWeaponScope weapon_saber", "testMission call throwSetup", "wait 90",
                    "openq4_testInput 80 zoom", "wait 120", "openq4_testInput 240 attack", "wait 90",
                    "echo COUNT_AFTER_TWO", "listSpawnArgs player1", "loadGame saber_throw_count", "wait 30",
                    "testMission call lowThrowRank1", "wait 20", "openq4_testInput 80 zoom", "wait 60",
                    "echo COUNT_RESTORED", "listSpawnArgs player1",
                    "echo SABER_SMOKE_DONE"]
    if args.style_reload:
        label = "pit-player-style-reload"
        commands = ["devmap jk2/pit", "set com_fixedTic 1", "wait 90", "testMission call smokeSetup", "give all",
                    "set d_saberBattleLog 1"]
        for weapon, saved, later in (("saber", 1, 3), ("bryar", 3, 1)):
            commands += [f"testWeaponScope weapon_{weapon}", f"saberStyle {saved}", "wait 90",
                         "testMission call reportHolsteredHilt", "wait 2", "saveGame pit_style_fixture",
                         "testWeaponScope weapon_saber", f"saberStyle {later}", "wait 90"]
            for phase in ("live", "restored"):
                if phase == "restored":
                    commands += ["loadGame pit_style_fixture", "wait 2", "testMission call reportHolsteredHilt",
                                 "wait 2", "testWeaponScope weapon_saber", "wait 90"]
                commands += [f"echo STYLE_{weapon}_{phase}", "openq4_testInput 256 right 4 attack", "wait 80",
                             "echo END_STYLE"]
        commands += ["saberStyle 1", "wait 120", "echo PENDING_STYLE", "openq4_testInput 96 right 4 attack",
                     "wait 5", "saberStyle 3", "wait 26", "openq4_testInput 640 left 4 attack", "wait 130",
                     "echo END_PENDING_STYLE"]
        commands.append("echo SABER_SMOKE_DONE")
    if args.galak_shield:
        label = "pit-galak-shield"
        _, boss_script = deflection_cases(("galak_mech",))
        boss_script += 'void reportGalak() { sys.println("GALAK_HEALTH " + $deflector.getHealth()); }\n'
        boss_script += """
void exposeGalakAntenna() {
    $deflector.setAngles('0 90 0');
}
void placeThrowPlatform(vector offset) {
    vector origin = $deflector.getJointPos($deflector.getJointHandle("SG"));
    vector top = origin + offset;
    $player1.setViewAngles('0 0 0');
    $player1.setOrigin(top + '0 0 1');
    sys.setSpawnArg("mins", "-24 -24 -8");
    sys.setSpawnArg("maxs", "24 24 0");
    sys.setSpawnArg("name", "throw_step");
    sys.setSpawnArg("solid", "1");
    entity step = sys.spawn("func_static");
    step.setOrigin(top);
    step.setContents(1);
}
// From the settled Kyle stance the first sweep crosses SG above the
// left arm, then the torso. Offset the second sweep to graze only SG.
void mixedThrowPosition() { placeThrowPlatform('-84 0 -23'); }
void grazingThrowPosition() { placeThrowPlatform('-96 -36 -25'); }
void leaveThrowPosition() {
    $player1.setOrigin('800 -1220 -31.75');
    $throw_step.remove();
}
void measureMechBoots() {
    float index;
    for (index = 0; index < 2; index++) {
        float joint = $deflector.getJointHandle("ltarsal");
        if (index) { joint = $deflector.getJointHandle("rtarsal"); }
        vector foot = $deflector.getJointPos(joint);
        sys.trace(foot + '0 0 48', foot - '0 0 64', '0 0 0', '0 0 0', 1, $deflector);
        vector floorPoint = sys.getTraceEndPos();
        sys.println("GALAK_TARSAL_GAP " + (foot_z - floorPoint_z));
    }
}
"""
        # Keep the player out of Galak's stealth scan. A reflected repeater
        # bolt would damage the exposed suit between the two health probes.
        commands = ["devmap jk2/pit", "com_fixedTic 1", "wait 90", "remove tavion", "give all", "notarget",
                    "testWeaponScope weapon_saber", "set d_saberBattleLog 1", "wait 80",
                    "testMission call deflect_galak_mech", "wait 20", "testMission call measureMechBoots",
                    "testMission call reportGalak", "wait 4", "saveGame galak_shield_fixture", "wait 4",
                    "setviewpos 720 -1260 32 8 57 0", "wait 8",
                    'screenshot "screenshots/galak-mech-stance.png"', "wait 2"]
        for exposed in (False, True):
            commands += ["loadGame galak_shield_fixture", "wait 2", f"echo GALAK_THROW_{int(exposed)}"]
            if exposed:
                commands += ["damage deflector 500", "wait 2", "testMission call reportGalak", "wait 4",
                             "damage deflector 5 damage_saber_brush", "wait 2", "testMission call reportGalak"]
            commands += ["openq4_testInput 1400 zoom aim deflector joint thoracic", "wait 105",
                         "openq4_testInput 0", "testMission call reportGalak", "wait 2", "echo GALAK_END"]
        commands += ["loadGame galak_shield_fixture", "wait 4", "damage deflector 500",
                     "wait 160", "saveGame galak_pending_shield", "wait 4"]
        for trial in ("original", "restored", "broken"):
            if trial != "original":
                commands += ["loadGame galak_pending_shield", "wait 4"]
            commands.append(f"echo GALAK_RECHARGE_{trial}")
            if trial == "broken":
                commands += ["damage deflector 104 damage_saber_brush SG", "wait 4"]
            commands += ["damage deflector 4 damage_saber_brush", "wait 2", "testMission call reportGalak",
                         "wait 180", "damage deflector 4 damage_saber_brush", "wait 2",
                         "testMission call reportGalak", "wait 4", "echo GALAK_RECHARGE_END"]
        commands += ["loadGame galak_pending_shield", "wait 2", "testMission call exposeGalakAntenna",
                     "wait 2", "echo GALAK_ANTENNA", "openq4_testInput 1400 zoom aim deflector joint SG",
                     "wait 110", "openq4_testInput 0", "testMission call reportGalak", "wait 240",
                     "damage deflector 4 damage_saber_brush", "wait 2", "testMission call reportGalak",
                     "wait 4", "echo GALAK_ANTENNA_END"]
        for marker, setup in (("GALAK_MIXED", "mixedThrowPosition"), ("GALAK_GRAZE", "grazingThrowPosition")):
            commands += ["loadGame galak_pending_shield", "wait 2", "testMission call exposeGalakAntenna",
                         "damage deflector 96 damage_saber_brush SG", f"testMission call {setup}", "wait 6",
                         f"echo {marker}", "openq4_testInput 1400 zoom", "wait 110", "openq4_testInput 0",
                         "testMission call reportGalak", "testMission call leaveThrowPosition", "wait 240",
                         "damage deflector 4 damage_saber_brush", "wait 2", "testMission call reportGalak",
                         "wait 4", f"echo {marker}_END"]
        commands.append("echo SABER_SMOKE_DONE")
    if args.return_deflection:
        label = "pit-return-deflection"
        boss_script = """
void prepareReturnThrow() {
    $player1.setOrigin('800 -1220 -31.75');
    $player1.setViewAngles('0 90 0');
    $player1.setKey("forcePower", "100");
    $player1.setKey("saber_throw", "1");
}
void readyReturnGuard() {
    $deflector.becomePassive(1);
    $deflector.setOrigin('858 -1092 -31.75');
    $deflector.setKey("saber_active", "1");
}
void holdReturnGuard() {
    $deflector.setOrigin('806 -1370 -31.75');
    $deflector.setLinearVelocity('0 0 0');
}
void interceptReturn() {
    entity defender = $deflector;
    defender.setOrigin($player1.getOrigin() + '0 216 24');
    defender.setLinearVelocity('0 0 0');
    defender.setAngles('0 90 0');
    sys.println("RETURN_INTERCEPT " + sys.getTime() + " at " + defender.getOrigin());
}
"""
        commands = ["devmap jk2/pit", "set com_fixedTic 1", "set d_saberBattleLog 1", "wait 90",
                    "remove tavion", "give all", "testWeaponScope weapon_saber", "pm_thirdPerson 1", "wait 90",
                    "testMission call prepareReturnThrow",
                    'spawn luke name deflector origin "858 -1092 -31.75" ignoreEnemies 1 aggression 10 roamTime 99999',
                    "testMission call readyReturnGuard", "wait 60", "testMission call holdReturnGuard", "wait 2",
                    "openq4_testInput 1400 zoom",
                    "wait 35", "testMission call interceptReturn", "wait 15", "remove deflector",
                    "openq4_testInput 0", "wait 120", "openq4_testInput 320 attack", "wait 160",
                    "echo SABER_SMOKE_DONE"]
    (game / f"configs/{label}.cfg").write_text("\n".join(commands) + "\n", encoding="ascii")
    (profile / f"{label}-process.log").unlink(missing_ok=True)
    settings = {
        "r_mode": "-1", "r_windowWidth": "1920", "r_windowHeight": "1080",
        "r_borderless": "0", "r_borderlessDefaultMigrated": "1", "r_screen": "0",
        "r_screenFraction": "100", "developer": "1", "d_ai": "2", "d_weapon": "2",
        "in_mouse": "0", "in_joystick": "0",
        "com_skipLoadingContinue": "1", "com_loadingContinueAutoAdvance": "1",
    }
    arguments = [part for key, value in settings.items() for part in ("+set", key, value)]
    try:
        ranks = "".join(f'void throwRank{rank}() {{ throwSetup(); $player1.setKey("saber_throw", "{rank}"); }}\n'
                        for rank in (1, 2, 3))
        ranks += "".join(f'void lowThrowRank{rank}() {{ throwRank{rank}(); $player1.setKey("forcePower", "19"); }}\n'
                         for rank in (1, 2, 3))
        ranks += ('void disableMeleeOffense() { $player1.setKey("saber_offense", "0"); }\n'
                  'void lockPlayerWeapons() { $player1.setKey("lock_player_weapons", "1"); }\n'
                  'void unlockPlayerWeapons() { $player1.setKey("lock_player_weapons", "0"); }\n')
        if args.travel_rank:
            ranks += """
void prepareTravel() {
    $player1.setKey("saber_throw", "1");
    $player1.setKey("travel_marker", "1");
    sys.setSpawnArg("name", "travel_exit");
    sys.setSpawnArg("spawnclass", "idTarget_EndLevel");
    sys.setSpawnArg("nextMap", "jk2/pit");
    sys.spawn("func_static");
}
"""
        override.write_text(SCRIPT + ranks + boss_script, encoding="ascii")
        text = native_run(root / ".install/jkx.exe", root / ".install", args.q4.resolve(),
                          profile, root / ".tmp/jkx/runtime-cache", label,
                          arguments + ["+exec", f"configs/{label}.cfg"], 180, visible=True,
                          render_api="vulkan" if args.galak_shield else None)
    finally:
        override.unlink(missing_ok=True)
    if ("ERROR:" in text or "FATAL:" in text or "SABER_SMOKE_DONE" not in text
            or re.search(r"BSE:.*Invalid", text)):
        raise RuntimeError("Saber contact fixture failed; inspect saber-smoke.log")
    if args.galak_shield:
        gaps = [float(v) for v in re.findall(r"^GALAK_TARSAL_GAP (-?[\d.]+)", text, re.M)]
        print(f"Settled Galak tarsal joints above floor: {gaps}")
        assert len(gaps) == 2 and all(3 < gap < 7 for gap in gaps)
        for exposed in (False, True):
            case = text.split(f"GALAK_THROW_{int(exposed)} ", 1)[1].split("GALAK_END ", 1)[0]
            health = list(map(int, re.findall(r"^GALAK_HEALTH (\d+)", case, re.M)))
            drop = "actor=deflector rank=1 lit=0" in case
            print(f"Galak exposed={exposed}: health={health}, hilt deflected={drop}")
            assert health and drop != exposed
            if exposed:
                assert health[:2] == [1000, 998] and health[-1] < 998
            else:
                assert health == [1000]
        for trial, expected in (("original", [999, 999]), ("restored", [999, 999]), ("broken", [973, 972])):
            case = text.split(f"GALAK_RECHARGE_{trial} ", 1)[1].split("GALAK_RECHARGE_END ", 1)[0]
            health = list(map(int, re.findall(r"^GALAK_HEALTH (\d+)", case, re.M)))
            assert "PLAYER_BOLT_REFLECT" not in case, "unexpected return fire during recharge"
            print(f"Galak recharge {trial}: {health}")
            assert health == expected, (trial, health)
        case = text.split("GALAK_ANTENNA ", 1)[1].split("GALAK_ANTENNA_END ", 1)[0]
        surfaces = set(re.findall(r"SABER_HIT_LOCATION .*?victim=deflector surface=(\w+)", case))
        health = list(map(int, re.findall(r"^GALAK_HEALTH (\d+)", case, re.M)))
        print(f"Rank-one rear throw: surfaces={sorted(surfaces)}, health={health}")
        # The outbound and returning blade cross the lower body on this trajectory.
        assert surfaces and surfaces.isdisjoint({"torso_antenna", "torso_antenna_base"})
        assert len(health) == 2 and health[0] < 1000 and health[0] == health[1]
        case = text.split("GALAK_MIXED ", 1)[1].split("GALAK_MIXED_END ", 1)[0]
        contacts = {}
        for tick, surface in re.findall(r"SABER_HIT_LOCATION t=(\d+) victim=deflector surface=(\w+)", case):
            contacts.setdefault(tick, []).append(surface)
        assert any(surfaces[0] == "torso_antenna" and "torso" in surfaces[1:]
                   for surfaces in contacts.values()), contacts
        health = list(map(int, re.findall(r"^GALAK_HEALTH (\d+)", case, re.M)))
        assert len(health) == 2 and health[0] < 976 and health[1] == health[0] - 1, health
        print(f"Antenna before armor in the same pass: shield stayed down, health={health}")
        case = text.split("GALAK_GRAZE ", 1)[1].split("GALAK_GRAZE_END ", 1)[0]
        surfaces = set(re.findall(r"SABER_HIT_LOCATION .*?victim=deflector surface=(\w+)", case))
        health = list(map(int, re.findall(r"^GALAK_HEALTH (\d+)", case, re.M)))
        assert surfaces == {"torso_antenna"}, surfaces
        assert len(health) == 2 and health[0] < 976 and health[1] == health[0] - 1, health
        print(f"Antenna-only throw: shield stayed down, health={health}")
        return
    if args.roll_input:
        for button in ("attack", "zoom"):
            trial = text.split(f"ROLL_{button} ", 1)[1].split("END_ROLL ", 1)[0]
            pose = re.search(r"^SABER_POSE t=(\d+) actor=player1 .*?torso=BOTH_ROLL_F .*?end=(\d+) legs=BOTH_ROLL_F", trial, re.M)
            assert pose and not re.search(r"^SABER_BIND actor=player1 .*?clip=BOTH_[SA][123]_", trial, re.M), trial[-1000:]
            start, end = map(int, pose.groups())
            if button == "zoom":
                launch = re.search(r"^SABER_THROW_AIM t=(\d+)", trial, re.M)
                assert launch and start < int(launch[1]) < end
                assert trial.count("JKX_PLAYER_SABER_THROW rank=3") == 1
                print(f"Rolled at {start} ms, threw at {launch[1]} ms, roll deadline {end} ms")
            else:
                recovery = text.split("ROLL_attack ", 1)[1].split("END_ROLL ", 1)[1].split("END_RECOVERY", 1)[0]
                strike = re.search(r"^SABER_BIND actor=player1 .*?clip=BOTH_A2_.*?start=(\d+)", recovery, re.M)
                assert strike and int(strike[1]) >= end
                print(f"Primary attack during the roll produced no cut; fresh input struck at {strike[1]} ms")
        fall, recovery = text.split("FALL_INPUTS ", 1)[1].split("END_FALL_INPUTS ", 1)
        assert "TEST_SABER_PARRY_FALL started=1" in fall
        assert re.search(r"torso=BOTH_KNOCKDOWN1 .*legs=BOTH_KNOCKDOWN1 ", fall)
        assert re.search(r"torso=BOTH_GETUP1 .*legs=BOTH_GETUP1 ", fall)
        assert "JKX_PLAYER_SABER_THROW" not in fall and not re.search(r"^SABER_BIND actor=player1 .*?clip=BOTH_[SA][123]_", fall, re.M)
        assert re.search(r"^SABER_BIND actor=player1 .*?clip=BOTH_A2_", recovery, re.M)
        print("Knockdown suppressed both inputs; primary attack resumed after get-up")
        return
    if args.style_reload:
        equipment = re.findall(r"^HILT_EQUIPMENT weapon=weapon_(\w+) ", text, re.M)
        assert equipment == ["saber", "saber", "bryar", "bryar"], equipment
        assert text.count("Saved 'pit_style_fixture'") == 2 and "Savegame script checksum mismatch" not in text
        for weapon, saved, later in (("saber", 1, 3), ("bryar", 3, 1)):
            for phase, expected in (("live", later), ("restored", saved)):
                trial = text.split(f"STYLE_{weapon}_{phase} ", 1)[1].split("END_STYLE", 1)[0]
                styles = re.findall(r"^SABER_BIND actor=player1 .*?clip=BOTH_A([123])_", trial, re.M)
                assert styles and set(styles) == {str(expected)}, (weapon, phase, expected, styles)
                print(f"{weapon} {phase}: style {expected} cut")
        pending = text.split("PENDING_STYLE ", 1)[1].split("END_PENDING_STYLE", 1)[0]
        moves = re.findall(r"^SABER_BIND actor=player1 .*?clip=(\w+) .*?start=(\d+) end=(\d+)", pending, re.M)
        assert len(moves) >= 5, moves
        assert [clip[:7] for clip, _, _ in moves[:5]] == ["BOTH_S1", "BOTH_A1", "BOTH_R1", "BOTH_S3", "BOTH_A3"], moves
        assert all(0 <= int(b[1]) - int(a[2]) < 16 for a, b in zip(moves[:4], moves[1:5])), moves
        print("Pending strong style preserved the fast cut and return, then applied to the next attack")
        return
    if args.throw_tracking:
        for case, mode in throw_cases:
            trial = text.split(f"THROW_{case} ", 1)[1].split("END_TRACKED_THROW", 1)[0]
            key = int(re.search(r"^REAR_LOOK (\d+)", trial, re.M)[1])
            assert (key > 0) == (case != "cleared"), (case, key)
            assert "JKX_PLAYER_SABER_THROW rank=3" in trial and "JKX_PLAYER_SABER_CATCH" in trial, case
            actor = re.search(r"^testMission: name=throw_target .*?origin=\(([-\d.]+) ([-\d.]+) ", trial, re.M)
            target = (float(actor[1]), float(actor[2]))
            outbound, inbound = trial.split("JKX_PLAYER_SABER_RETURN", 1)
            return_damage = re.findall(r"^SABER_PLAYER_FLIGHT .*?baseDamage=([\d.]+)", inbound, re.M)
            expected_return = 25.0 if mode == 3 else 0.1
            assert return_damage and all(float(value) == expected_return for value in return_damage), (case, return_damage)
            samples = {}
            for tick, depth, rate in re.findall(r"^SABER_FLIGHT_DEPTH t=(\d+) owner=player1 victim=throw_target depth=([\d.]+) rate=([\d.]+)", inbound, re.M):
                assert float(rate) == max(10.0, expected_return), (case, tick, rate)
                samples[tick] = samples.get(tick, 0) + math.ceil(float(depth) * float(rate))
            hits = re.findall(r"^JKX_DUELIST_HIT player1 throw_target \d+ t=(\d+) damage=(\d+) .*?total=([\d.]+)", inbound, re.M)
            assert set(samples) == {tick for tick, _, _ in hits}, (case, samples, hits)
            assert bool(hits) == (case not in ("cleared", "between")), (case, hits)
            for tick, damage, total in hits:
                assert float(total) == samples[tick] and int(damage) == max(25, min(100, samples[tick])), (case, tick, damage, total, samples)
                print(f"{case}: return contact accumulated {samples[tick]} and applied {damage} at {tick} ms")
            positions = re.findall(r"^SABER_FLIGHT_AXIS .*?position=([-\d.]+) ([-\d.]+) ", outbound, re.M)
            distances = [math.dist((float(x), float(y)), target) for x, y in positions]
            assert len(distances) > 3, (case, positions)
            outbound_hits = re.findall(r"^JKX_DUELIST_HIT player1 throw_target \d+ t=(\d+) damage=([1-9]\d*) ", outbound, re.M)
            if case == "tracked" or mode:
                assert min(distances) < 8 and len(outbound_hits) >= 2, (distances, outbound_hits)
                outbound_base = 25.0 if mode >= 2 else 10.0
                flight_rates = re.findall(r"^SABER_PLAYER_FLIGHT .*?baseDamage=([\d.]+)", outbound, re.M)
                assert flight_rates and all(float(value) == outbound_base for value in flight_rates), (case, flight_rates)
                for tick, _ in outbound_hits:
                    assert re.search(rf"^SABER_PLAYER_FLIGHT t={tick} baseDamage={re.escape(format(outbound_base, '.2f'))} victims=1 blocked=0 ", outbound, re.M)
            else:
                assert not outbound_hits, (case, outbound_hits)
            if case != "cleared":
                assert distances[-1] < 32 and distances[0] - distances[-1] > 100, distances
            else:
                assert min(distances) == distances[0] and distances[-1] - distances[0] > 100, distances
            if case in ("impact", "between"):
                impact_time = int(re.search(r"^SABER_FLIGHT_AXIS t=(\d+)", inbound, re.M)[1])
                sampled = bool(re.search(rf"^SABER_PLAYER_FLIGHT t={impact_time} ", inbound, re.M))
                assert sampled == (case == "impact"), (case, impact_time)
                print(f"Wall impact at {impact_time} ms, damage pass due: {sampled}")
            print(f"{case}: horizontal hilt-to-target distance {distances[0]:.1f} to {distances[-1]:.1f}")
        return
    if args.flight_bolt:
        reflections = re.findall(r"^SABER_FLIGHT_REFLECT .*owner=player1 .*speed=1500.00 after=1500.00$", text, re.M)
        assert len(reflections) == 1 and re.search(r'^"saberBlocksCnt"\s+(?:\^7)?"1"$', text, re.M)
        print("One airborne E-11 reflection recorded one player saber block.")
        return
    if args.travel_rank:
        before, after = text.split("BEFORE_TRAVEL ", 1)[1].split("AFTER_TRAVEL ", 1)
        for segment in (before, after):
            assert re.search(r'^"saber_throw"\s+(?:\^7)?"1"$', segment, re.M), "Lost saber throw rank"
        assert '"travel_marker"' in before and '"travel_marker"' not in after
        initial, launches = after.split("SPAWN_THROW ", 1)
        for section in (before, initial):
            assert re.search(r'^"saber_active"\s+(?:\^7)?"0"$', section, re.M), "Lost extinguished blade during travel"
        assert re.search(r'^"saberAnimLevel"\s+(?:\^7)?"3"$', initial, re.M), "Lost strong style during travel"
        assert "HILT_EQUIPMENT weapon=weapon_saber loose=0 active=1" in initial
        assert re.search(r"^SABER_BIND actor=player1 .*?clip=BOTH_A3_", initial, re.M), "Missing strong cut on arrival"
        spawn, upper = launches.split("UPPER_THROW ", 1)
        upper, counts = upper.split("COUNT_AFTER_TWO ", 1)
        twice, restored = counts.split("COUNT_RESTORED ", 1)
        for stat in ("saberThrownCnt", "forceUsed_saber_throw"):
            counter = re.compile(rf'^"{stat}"\s+(?:\^7)?"(\d+)"$', re.M)
            assert [counter.findall(segment) for segment in (before, initial, twice, restored)] == [["1"], [], ["2"], ["1"]], stat
        assert "Saved 'saber_throw_count'" in spawn
        assert re.search(r'^"forcePower"\s+(?:\^7)?"19"$', restored, re.M)
        assert "JKX_PLAYER_SABER_THROW" not in twice, "Rejected throw counted as a launch"
        for location, section in (("spawn", spawn), ("upper", upper)):
            events = re.findall(r"^(?:JKX_PLAYER_SABER_(THROW rank=1 |RETURN$|CATCH$)|"
                                r"(PLAYER_HILT_DEFLECT) .*actor=tavion rank=1 lit=0$)", section, re.M)
            path = [flight or deflection for flight, deflection in events]
            expected = [["THROW rank=1 ", "RETURN", "CATCH"]]
            if location == "upper":
                expected.append(["THROW rank=1 ", "PLAYER_HILT_DEFLECT", "CATCH"])
            assert path in expected, (location, path)
            assert "PLAYER_HILT_TIMEOUT" not in section
            print(f"Pit {location}: " + " -> ".join(event.strip() for event in path))
        return
    if args.flight_audio_reload:
        original, restored = text.split("AUDIO_ORIGINAL ", 1)[1].split("AUDIO_RESTORED ", 1)
        restored, return_only = restored.split("RETURN_RESTORED ", 1)
        for section, cues in ((original, ("saberspin3", "saberhum4", "saberhum4")),
                              (restored, ("saberspin3", "saberhum4", "saberhum4")),
                              (return_only, ("saberhum4", "saberhum4"))):
            snapshots = re.findall(r"SOUND_OUTPUT .*?SOUND_VOICES_END", section, re.S)
            assert len(snapshots) == len(cues)
            for snapshot, cue in zip(snapshots, cues, strict=True):
                playing = re.findall(r"^SOUND_VOICE .*?state=playing .*?sample=sound/jk2/weapons/saber/(saberspin\d+|saberhum\d+)\.wav$", snapshot, re.M)
                assert playing == [cue], (cue, playing)
            assert section.count("JKX_PLAYER_SABER_CATCH") == 1
        transition = r"^SABER_FLIGHT_SOUND .*actor=player1 .+$"
        changes = re.findall(transition, original, re.M)
        assert len(changes) == 1 and "saberhum4.wav" in changes[0]
        assert re.findall(transition, restored, re.M) == changes and not re.search(transition, return_only, re.M)
        catches = [re.findall(r"^SABER_HELD_HUM t=(\d+) actor=player1 sample=", section, re.M)
                   for section in (original, restored, return_only)]
        assert len(catches[0]) == 1 and catches[0] == catches[1] == catches[2], catches
        print(f"Outbound and returning saves restored their OpenAL voices; all three catches at {catches[0][0]} ms.")
        return
    if args.medium_flip:
        flights = {}
        off_axis_clips = set()
        for case, _, _, _, expected in flip_cases:
            trial = text.split(f"FLIP_{case} ", 1)[1].split("END_FLIP", 1)[0]
            assert "TRACKED_OPPONENT throw_target" in trial, case
            if case in flip_poses:
                pose, _ = flip_poses[case]
                samples = re.findall(r"testMissionAnim: name=throw_target .*?time=(\d+) start=(\d+) end=\d+ "
                                     rf"legsClip={pose} torsoClip={pose}", trial)
                assert len(samples) == 2 and samples[0][1] == samples[1][1], (case, samples)
                now, start = map(int, samples[1])
                age = now - start
                assert now - int(samples[0][0]) == 16, (case, samples)
                assert (age >= 500) == (case == "rising_late"), (case, age)
                print(case, pose, age, "ms at jump input")
            assert re.search(r"^SABER_BIND actor=player1 .*clip=BOTH_S2_", trial, re.M), case
            starts = re.findall(r"^SABER_BIND actor=player1 .*clip=(\w+) both=1 .*event=jump_attack$", trial, re.M)
            assert len(starts) == int(expected), (case, starts)
            assert all(clip in ("BOTH_JUMPFLIPSTABDOWN", "BOTH_JUMPFLIPSLASHDOWN1") for clip in starts), starts
            if case.startswith("off_axis"):
                off_axis_clips.update(starts)
            flights[case] = [tuple(map(float, row)) for row in re.findall(
                r"^FLIP_FLIGHT t=([\d.]+) p=\S+ \S+ (\S+) v=(\S+) (\S+) (\S+) slow=(\d+)$", trial, re.M)]
            print(case, starts)
        assert off_axis_clips == {"BOTH_JUMPFLIPSTABDOWN", "BOTH_JUMPFLIPSLASHDOWN1"}, off_axis_clips
        for direction, takeoff in (("forward", "BOTH_JUMP1"), ("right", "BOTH_JUMPRIGHT1"), ("descending", "BOTH_INAIR1")):
            trial = text.split(f"READY_FLIP_{direction} ", 1)[1].split("END_READY_FLIP", 1)[0]
            assert "TRACKED_OPPONENT throw_target" in trial
            assert f"legsClip={takeoff} " in trial, (direction, takeoff)
            flips = re.findall(r"^SABER_BIND actor=player1 .*clip=(BOTH_JUMPFLIP\w+) both=1 .*event=jump_attack$", trial, re.M)
            assert len(flips) == int(direction != "right"), (direction, flips)
            if direction == "descending":
                heights = re.findall(r"^testMission: name=player1 .*origin=\(\S+ \S+ ([^ )]+)\)", trial, re.M)
                assert len(heights) == 2 and float(heights[1]) < float(heights[0]), heights
                print(f"Player Z before the airborne cut: {heights}")
            if direction == "right":
                assert re.search(r"^SABER_BIND actor=player1 .*clip=BOTH_S2_", trial, re.M), direction
            print(f"Attack from {takeoff}: {flips}")
        trial = text.split("THROW_DURING_FLIP ", 1)[1].split("END_THROW_FLIP", 1)[0]
        poses = re.findall(r"^testMissionAnim: name=player1 .*?legsClip=(\w+) torsoClip=(\w+)", trial, re.M)
        assert len(poses) == 3 and poses[0][0].startswith("BOTH_JUMPFLIP") and poses[0][0] == poses[0][1], poses
        assert trial.count("JKX_PLAYER_SABER_THROW rank=1") == 1 and trial.count("JKX_PLAYER_SABER_CATCH") == 1, poses
        assert poses[1] == (poses[0][0], "BOTH_SABERPULL") and poses[2][0] != poses[0][0], poses
        print("Mid-flip throw, guide and recovery:", poses)
        flip, jump = flights["off_axis"], flights["locked"]
        assert len(flip) >= 70 and len(jump) >= 70
        def acceleration(samples):
            return (samples[2][4] - samples[10][4]) / (samples[10][0] - samples[2][0])
        assert math.isclose(acceleration(flip) * 2, acceleration(jump), rel_tol=0.01)
        assert all(abs(row[2]) < 0.1 and abs(row[3] - 150) < 0.1 and row[5] == 1 for row in flip[2:12])
        assert max(abs(row[2]) for row in jump[2:12]) > 1
        assert flip[-1][5] == 0 and abs(flip[-1][4]) < 0.1
        print(f"Flip gravity {acceleration(flip):.1f}, ordinary jump {acceleration(jump):.1f}; "
              f"flip apex {max(row[1] for row in flip):.2f}, landed at {flip[-1][1]:.2f}.")
        return
    if args.repeat_cut:
        start, live, restored = re.split(r"^REPEAT_CUT_(?:LIVE|RELOAD)\s*$", text, flags=re.M)
        def parts(interval):
            return re.findall(r"^SABER_LIMB_LAUNCH actor=ally_target part=(\w+)", interval, re.M)
        observed = [parts(interval) for interval in (start, live, restored)]
        expected = ["_head", "_hand", "_r_arm"]
        assert observed == [["_l_arm"], expected, expected], f"Initial, live and restored cuts: {observed}"
        def masks(interval):
            return re.findall(r"^SABER_CUT_BODY actor=ally_target model=(\S+) hidden=(\w+) piece=(\S+) pieceHidden=(\w+)", interval, re.M)
        live_masks = masks(live)
        assert len(live_masks) == 3 and masks(restored) == live_masks
        def visible(model, hidden):
            mesh = (root / ".install/jkx" / model).read_text()
            return {name for i, name in enumerate(re.findall(r'^name "([^"]+)"', mesh, re.M))
                    if not int(hidden, 16) & (1 << i)}
        body, hidden, arm, arm_hidden = live_masks[-1]
        arm_surfaces = visible(arm, arm_hidden)
        assert {"r_arm", "r_arm_cap_torso_off", "r_arm_cap_r_hand_off"} <= arm_surfaces
        assert "r_hand" not in arm_surfaces
        body_surfaces = visible(body, hidden)
        assert {"torso_cap_r_arm_off", "torso_cap_l_arm_off", "torso_cap_head_off"} <= body_surfaces
        assert not {"head", "r_hand", "r_arm", "l_hand", "l_arm", "r_arm_cap_r_hand_off"} & body_surfaces
        print("Independent and nested cuts retained the same surfaces and stumps across reload.")
        return
    if args.limb_view:
        assert re.search(r"^SABER_HAND_DETACH .*?_head\.md5mesh ", text, re.M)
        samples = re.findall(r"^LIMB_DRAW_POSE joints=(\d+) maxError=([\d.]+)$", text, re.M)
        assert len(samples) == 2 and all(int(n) > 0 and float(e) < 0.001 for n, e in samples), samples
        print("Detached head retained its captured pose at creation and in flight:", samples)
        return
    if args.limb_restore:
        assert re.search(r"^SABER_HAND_DETACH actor=ally_target ", text, re.M)
        live, replay = re.split(r"^LIMB_RELOAD\s*$", text, flags=re.M)
        saved = re.findall(r"^SABER_HAND_SAVE (.+)$", live, re.M)
        restored = re.findall(r"^SABER_HAND_SAVE (.+)$", replay, re.M)
        assert len(saved) == 2 and saved[0] != saved[1] and restored == saved[1:], (saved, restored)
        print("Moving limb replayed to matching owner mesh, position and velocity:", restored[0])
        return
    if args.consecutive_cuts:
        check_consecutive_cuts((game / "logs" / f"{label}.log").read_text(errors="replace"))
        return
    if args.corpse_cut:
        baseline = {}
        for mode in ("ordinary", "unrestricted"):
            trials = re.findall(rf"^CORPSE_TRIAL_{mode}_(\w+)[^\n]*\n(.*?)^CORPSE_END", text, re.M | re.S)
            assert len(trials) == 4, (mode, len(trials))
            separated = 0
            later_hits = 0
            unaligned = 0
            for joint, trial in trials:
                marker = re.search(r"^CORPSE_CUT_ARMED (-?\d+)", trial, re.M)
                assert marker and int(marker[1]) <= 0 and "SABER_HAND_DETACH" not in trial[:marker.start()], joint
                after = trial[marker.end():]
                corpse_hit = re.search(r"^SABER_BODY_DAMAGE .*victim=ally_target .*health=(-?\d+)->(-?\d+)", after, re.M)
                if mode == "unrestricted":
                    baseline[joint] = after
                if corpse_hit:
                    assert int(corpse_hit[1]) <= 0 and int(corpse_hit[2]) < int(corpse_hit[1]), joint
                    later_hits += 1
                if "SABER_HAND_DETACH actor=ally_target " in after:
                    assert corpse_hit, joint
                    separated += 1
                    if "SABER_CUT_CONTACT" not in after[:after.index("SABER_HAND_DETACH")]:
                        unaligned += 1
            print(f"{mode}: {later_hits} trials hit an already dead actor, {separated} severed a limb")
            assert later_hits and separated, mode
            assert (unaligned > 0) == (mode == "unrestricted"), (mode, unaligned)
        protected = set()
        allowed = set()
        carriers = dict(re.findall(r"^CARRIER_TRIAL_(\w+)[^\n]*\n(.*?)^CORPSE_END", text, re.M | re.S))
        assert carriers.keys() == baseline.keys()
        for joint, original in baseline.items():
            limb = re.search(r"^SABER_LIMB_LAUNCH actor=ally_target part=(\w+)", original, re.M)
            if not limb:
                continue
            trial = carriers[joint].split("CORPSE_CUT_ARMED", 1)[1]
            part = limb[1]
            if part in ("_l_arm", "_torso"):
                assert f"SABER_KEY_PROTECT actor=ally_target part={part}" in trial, joint
                assert f"SABER_LIMB_LAUNCH actor=ally_target part={part} " not in trial, joint
                protected.add(part)
            else:
                assert f"SABER_LIMB_LAUNCH actor=ally_target part={part} " in trial, joint
                allowed.add(part)
        assert protected == {"_l_arm", "_torso"} and allowed, (protected, allowed)
        print("Carrier protected:", sorted(protected), "other confirmed cuts:", sorted(allowed))
        return
    if args.ordinary_cut:
        halves = re.findall(r"^SABER_HAND_DETACH actor=ally_target hand=(\S+) wrist=(\S+).*?poseError=([\d.]+)", text, re.M)
        if not halves:
            raise RuntimeError("No ordinary fatal swing detached a limb")
        launches = re.findall(r"^SABER_LIMB_LAUNCH actor=ally_target part=(\w+) speed=([\d.]+) pitch=([-\d.]+) yaw=([-\d.]+)$", text, re.M)
        assert len(launches) == len(halves)
        for part, speed, pitch, yaw in launches:
            if part in ("_hand", "_l_hand"):
                limits = (200, 300, 800)
            elif part in ("_r_leg", "_l_leg", "_torso"):
                limits = (100, 100, 200)
            else:
                assert part in ("_r_arm", "_l_arm", "_head"), part
                limits = (150, 200, 400)
            assert abs(float(speed) - limits[0]) < 0.02 and abs(float(pitch)) <= limits[1] and abs(float(yaw)) <= limits[2], (part, speed, pitch, yaw)
        for limb, body, error in halves:
            assert (root / ".install/jkx" / limb).is_file() and (root / ".install/jkx" / body).is_file()
            assert float(error) < 0.01, (limb, error)
        first_hit = r"^SABER_BODY_DAMAGE t=\d+ victim=ally_target (incoming=\d+ location=\d+ quarters=\d+ health=1->-?\d+)$"
        for scale in (0, 201):
            trial = re.search(rf"^REALISTIC_CUT_{scale}[^\n]*\n(.*?)^END_REALISTIC_CUT", text, re.M | re.S)[1]
            assert re.search(first_hit, trial, re.M) and "SABER_HAND_DETACH" in trial, f"Realistic cut at scale {scale}"
        print("Realistic cuts detached at both the high health threshold and the rejecting probability scale.")
        trials = re.findall(r"^CUT_TRIAL_(?!END)(\w+)[^\n]*\n(.*?)^CUT_TRIAL_END\b", text, re.M | re.S)
        assert len(trials) == 12, "Incomplete ordinary-cut run"
        corpse_cuts = 0
        for joint, trial in trials:
            lethal_tick = None
            last_damage_on_corpse = False
            detached = False
            for line in trial.splitlines():
                hit = re.match(r"SABER_BODY_DAMAGE t=(\d+) victim=ally_target .* health=(-?\d+)->(-?\d+)", line)
                if hit:
                    tick, before, after = map(int, hit.groups())
                    if before > 0 >= after:
                        assert lethal_tick is None, (joint, line)
                        lethal_tick = tick
                    last_damage_on_corpse = before <= 0 and after < before and lethal_tick is not None and tick > lethal_tick
                elif line.startswith("SABER_HAND_DETACH actor=ally_target "):
                    assert lethal_tick is not None and not detached, (joint, line)
                    detached = True
                    corpse_cuts += int(last_damage_on_corpse)
            assert lethal_tick is not None, joint
        assert corpse_cuts, "No later damage pass severed an already-dead actor"
        carriers = re.findall(r"^KEY_TRIAL_(?!END)(\w+)[^\n]*\n(.*?)^KEY_TRIAL_END\b", text, re.M | re.S)
        assert len(carriers) == 3, "Incomplete key-carrier trials"
        assert any("reborn_l_arm.md5mesh" in trial for _, trial in trials), "No unprotected left-arm separation"
        protected = 0
        for joint, trial in carriers:
            assert re.search(r"^SABER_BODY_DAMAGE .*victim=ally_target .*health=1->(?:0|-\d+)$", trial, re.M), joint
            assert not re.search(r"^SABER_HAND_DETACH actor=ally_target hand=\S+_(?:l_arm|torso)\.md5mesh", trial, re.M), joint
            protected += trial.count("SABER_KEY_PROTECT actor=ally_target part=_l_arm")
        assert protected, "No eligible left-arm cut reached the key-carrier protection rule"
        print(f"Key carriers retained the left arm on {protected} eligible cut attempts")
        modes = dict(re.findall(r"^DAMAGE_MODE_([0-3])[^\n]*\n(.*?)^END_MODE\b", text, re.M | re.S))
        for mode in range(4):
            passes = [(int(move), float(base)) for move, base in re.findall(
                r"^SABER_PLAYER_SWEEP .*?move=(\d+) power=\d+ baseDamage=([\d.]+)", modes[str(mode)], re.M)]
            assert passes and any(move == 1 for move, base in passes), (mode, passes)
            assert all(base == (25 if mode == 3 else 0) for move, base in passes if move == 1), (mode, passes)
            if mode >= 2:
                assert any(base == 25 for move, base in passes if move != 1), (mode, passes)
                assert all(base in (0, 0.1, 25) for move, base in passes), (mode, passes)
            assert "SABER_BODY_DAMAGE" in modes[str(mode)], mode
            print(f"Realistic combat {mode}, observed base damage:", sorted({base for _, base in passes}))
        first_strike = r"^SABER_BODY_DAMAGE t=(\d+) victim=ally_target incoming=(\d+) location=(\d+)"
        normal = re.search(first_strike, modes["0"], re.M)
        realistic = re.search(first_strike, modes["1"], re.M)
        assert normal and realistic and (normal[1], normal[3]) == (realistic[1], realistic[3])
        assert int(normal[2]) < int(realistic[2]) <= 100, (normal[0], realistic[0])
        strong = dict(re.findall(r"^STRONG_MODE_([01])[^\n]*\n(.*?)^END_STRONG\b", text, re.M | re.S))
        for mode, damage in (("0", "7.50"), ("1", "10.00")):
            assert re.search(r"^SABER_PLAYER_SWEEP .* power=3 baseDamage=" + re.escape(damage) + r" ", strong[mode], re.M)
        controls = dict(re.findall(r"^CUT_VISIBLE_([01])[^\n]*\n(.*?)^END_VISIBLE\b", text, re.M | re.S))
        hits = [re.search(first_hit, controls[str(mode)], re.M) for mode in (0, 1)]
        assert all(hits) and hits[0][1] == hits[1][1], "Hiding cuts changed the initial lethal contact"
        assert "SABER_HAND_DETACH" not in controls["0"]
        assert "SABER_HAND_DETACH" in controls["1"]
        cut_contacts = [re.search(r"^SABER_CUT_CONTACT t=(\d+) victim=ally_target loc=(\d+)$", controls[str(mode)], re.M)
                        for mode in (0, 1)]
        assert all(cut_contacts) and cut_contacts[0].groups() == cut_contacts[1].groups()
        thresholds = dict(re.findall(r"^CUT_THRESHOLD_(low|high)[^\n]*\n(.*?)^END_THRESHOLD\b", text, re.M | re.S))
        for threshold in ("low", "high"):
            assert re.search(first_hit, thresholds[threshold], re.M)
            assert "SABER_CUT_CONTACT" in thresholds[threshold]
            assert ("SABER_HAND_DETACH" in thresholds[threshold]) == (threshold == "low")
        scaled = re.search(r"^CUT_SCALE_HIGH[^\n]*\n(.*?)^END_SCALE\b", text, re.M | re.S)[1]
        assert re.search(first_hit, scaled, re.M) and "SABER_HAND_DETACH" not in scaled
        assert "SABER_CUT_CONTACT" not in scaled
        print("Zero probability scale: low location threshold detached, high threshold retained the limb.")
        print("Visible and hidden first lethal contact:", hits[0][1])
        print("Ordinary cut meshes:", sorted({pair[0] for pair in halves}), "postmortem cuts:", corpse_cuts)
        return
    if args.allied_contact:
        if args.trace_allied_pose:
            from saber_pose_replay import compare_actor
            assert compare_actor(text, root / ".install/jkx/models/jk2", "ally_target", "luke") > 0
        trial = text.split("ALLIED_STRIKE ", 1)[1].split("END_ALLIED_STRIKE ", 1)[0]
        stats = re.compile(r"^SABER_STATS (\d+) (\d+) (\d+) (\d+)", re.M)
        multipliers = set()
        def check_region_counts(section):
            before, after = stats.finditer(section)
            counts = [int(end) - int(begin) for begin, end in zip(before.groups(), after.groups())]
            hits = list(re.finditer(r"^JKX_DUELIST_HIT player1 ally_target ", section, re.M))
            # The END marker follows two more frames. Check every damage event below,
            # but compare counters only with hits between the two script samples.
            sampled = sum(before.end() <= hit.start() < after.start() for hit in hits)
            assert sampled and min(counts) >= 0 and sum(counts) == sampled, (counts, sampled, len(hits))
            locations = {}
            checked = 0
            for line in section.splitlines():
                sample = re.match(r"SABER_HIT_LOCATION t=(\d+) victim=ally_target .*?quarters=(\d+)", line)
                if sample:
                    locations.setdefault(sample[1], int(sample[2]))
                body = re.match(r"SABER_BODY_DAMAGE t=(\d+) victim=ally_target incoming=(\d+) location=(\d+) quarters=(\d+) health=(\d+)->(\d+)", line)
                if body:
                    tick, incoming, location, quarters, initial, final = map(int, body.groups())
                    assert location and quarters == locations[str(tick)], line
                    assert initial - final == (incoming * quarters + 3) // 4, line
                    multipliers.add(quarters)
                    checked += 1
            assert checked == len(hits), (checked, len(hits))
            return counts, after.groups()

        counts, saved = check_region_counts(trial)
        assert re.search(r"^JKX_DUELIST_HIT player1 ally_target \d+ t=\d+ damage=[1-9]\d* power=[1-9]", trial, re.M)
        print(f"Initial strike counts (legs, torso, arms, other): {counts}")
        for joint, index in (("pelvis", 1), ("ltibia", 0)):
            section = text.split(f"ALLIED_REGION_{joint} ", 1)[1].split("END_ALLIED_REGION ", 1)[0]
            counts, _ = check_region_counts(section)
            assert counts[index] > 0, (joint, counts)
            surface = "torso" if joint == "pelvis" else "[lr]_leg"
            direct = re.search(rf"^SABER_HIT_LOCATION .*victim=ally_target surface={surface} .*crossed=1", section, re.M)
            # Luke's trace LOD also covers the upper legs with hips_legs. Require the
            # corresponding strike to resolve as HL_LEG_RT or HL_LEG_LT on that tick.
            if joint == "ltibia" and not direct:
                hips = set(re.findall(r"^SABER_HIT_LOCATION t=(\d+) victim=ally_target surface=hips_legs .*crossed=1", section, re.M))
                legs = set(re.findall(r"^SABER_BODY_DAMAGE t=(\d+) victim=ally_target .* location=[34] ", section, re.M))
                assert hips & legs
            else:
                assert direct
            print(f"Aimed at {joint}: {counts}")
        restored = stats.findall(text.split("RESTORED_ALLIED_STATS ", 1)[1])
        assert restored == [saved], (restored, saved)
        assert 4 in multipliers and any(q < 4 for q in multipliers), multipliers
        print(f"Verified first-contact quarter multipliers against Luke's health: {sorted(multipliers)}")
        print(f"Reload restored the initial strike counts: {saved}")
        return
    if args.look_corpse:
        targets = list(map(int, re.findall(r"^REAR_LOOK (\d+)$", text, re.M)))
        assert len(targets) == 5 and targets[0] > 0 and targets == [targets[0], targets[0], 0, targets[0], 0], targets
        assert "TRACKED_OPPONENT live_opponent" in text
        print("Verified fresh corpse reacquisition, attack suppression, expiry and selection of a living opponent after reload.")
        return
    if args.rear_range:
        for style, front, rear, acquire in cases_range:
            section = text.split(f"RANGE_{style}_{front}_{rear} ", 1)[1].split("END_RANGE ", 1)[0]
            names = re.findall(r"^TRACKED_OPPONENT (\w+)$", section, re.M)
            assert names == ["throw_target", "rear_guard" if acquire else "throw_target"], (style, front, rear, names)
            clip = ("BOTH_ATTACK_BACK" if style == 2 else "BOTH_A2_STABBACK1") if acquire else f"BOTH_S{style}_S1_T_"
            assert f"clip={clip} " in section, (style, front, rear, clip)
        print("Verified forward-target retention, rear reassignment and actual attack clips in seven two-opponent cases.")
        return
    if args.rear_optics:
        for style in (2, 3):
            for mode, goggles, binoculars in (("clear", 0, 0), ("use_lightamp_goggles", 1, 0), ("use_electrobinoculars", 0, 1)):
                section = text.split(f"REAR_{style}_{mode} ", 1)[1].split("END_REAR ", 1)[0]
                assert f"THROW_OPTICS goggles={goggles} binoculars={binoculars} flight=0 active=1" in section, (style, mode)
                rear = re.findall(r"^SABER_BIND actor=player1 .*?clip=BOTH_ATTACK_BACK ", section, re.M)
                assert len(rear) == int(mode == "clear"), (style, mode, rear)
        for rear_case in ("wall", "enemy", "neutral"):
            section = text.split(f"REAR_TRACE_{rear_case} ", 1)[1].split("END_TRACE ", 1)[0]
            slots = list(map(int, re.findall(r"^REAR_LOOK (\d+)$", section, re.M)))
            assert len(slots) == 2 and slots[0] == 0 and bool(slots[1]) == (rear_case == "enemy"), (rear_case, slots)
            clip = "BOTH_A2_STABBACK1" if rear_case == "enemy" else "BOTH_S3_S1_T_"
            assert f"clip={clip} " in section, (rear_case, clip)
        print("Verified both optic restrictions, and strong-style target acquisition and backstab only across a clear rear trace.")
        return
    if args.throw_optics:
        trace = (game / f"logs/{label}.log").read_text(errors="replace")
        states = re.findall(r"^THROW_OPTICS goggles=(\d+) binoculars=(\d+) flight=(\d+) active=(\d+) force=(\d+)$", trace.partition("LUNGE_clear")[0], re.M)
        actual = [tuple(map(int, state)) for state in states]
        assert len(actual) == 5 and actual[:4] == [(1, 0, 0, 1, 20), (0, 1, 0, 1, 20),
                                                    (0, 0, 1, 1, 0), (0, 0, 1, 1, 0)], actual
        assert actual[-1][:4] == (1, 0, 0, 1) and "JKX_PLAYER_SABER_CATCH" in trace
        for mode, goggles, binoculars in (("clear", 0, 0), ("use_lightamp_goggles", 1, 0), ("use_electrobinoculars", 0, 1)):
            section = trace.split(f"LUNGE_{mode} ", 1)[1].split("END_LUNGE ", 1)[0]
            assert f"THROW_OPTICS goggles={goggles} binoculars={binoculars} flight=0 active=1" in section
            assert ("clip=BOTH_LUNGE2_B__T_" in section) == (mode == "clear"), mode
        print("Verified both optics block launch, lit flight blocks both optics, and goggles work again after catch.")
        return
    if args.return_deflection:
        case = text.split("JKX_PLAYER_SABER_THROW rank=1", 1)[1].split("SABER_SMOKE_DONE", 1)[0]
        events = [line.strip() for line in case.splitlines() if line.startswith(
            ("JKX_PLAYER_SABER_RETURN", "RETURN_INTERCEPT ", "PLAYER_HILT_IMPACT ",
             "PLAYER_HILT_DEFLECT ", "JKX_PLAYER_SABER_CATCH", "JKX_PLAYER_SABER_THROW")
        )]
        assert len(events) == 5, f"Expected return, placement, direct impact, drop and catch. Observed {events}"
        release, placed, impact, drop, catch = events
        assert release == "JKX_PLAYER_SABER_RETURN" and placed.startswith("RETURN_INTERCEPT "), events
        match = re.fullmatch(r"PLAYER_HILT_IMPACT t=(\d+) target=deflector returning=1", impact)
        assert match, events
        assert drop == f"PLAYER_HILT_DEFLECT t={match[1]} actor=deflector rank=1 lit=0", events
        assert catch == "JKX_PLAYER_SABER_CATCH", events
        print(impact, "followed by same-tick drop and player catch")
        return
    if args.throw_ranks:
        cut = text.split("ZERO_OFFENSE_CUT ", 1)[1].split("ZERO_OFFENSE_END", 1)[0]
        assert re.search(r"^JKX_SABER_MOVE \d+ BOTH_A[123]_", cut, re.M), "No basic strike with zero offense"
        assert re.search(r"^JKX_DUELIST_HIT player1 smoke_target .*?damage=[1-9]\d* power=[1-9]", cut, re.M), "No powered hit"
        check_throw_ranks(text)
        locked = text.split("SCRIPT_WEAPON_LOCK ", 1)[1].split("END_SCRIPT_WEAPON_LOCK", 1)[0]
        assert "JKX_PLAYER_SABER_THROW" not in locked and "LAUNCH_FORCE 20" in locked
        assert re.findall(r"HILT_EQUIPMENT weapon=(\w+) loose=0", locked) == ["weapon_saber"] * 3 + ["weapon_bryar"]
        cycle = text.split("UNLOCKED_CYCLE ", 1)[1].split("END_UNLOCKED_CYCLE", 1)[0]
        weapons = re.findall(r"HILT_EQUIPMENT weapon=(\w+) loose=0", cycle)
        assert len(weapons) == 2 and weapons[0] != "weapon_bryar" and weapons[1] == "weapon_bryar", weapons
        print(f"Unlocked cycle: Bryar -> {weapons[0]} -> Bryar. Both cycle inputs retained the locked saber.")
        blocked, clear = text.partition("BLOCKED_HAND")[2].split("CLEARED_HAND", 1)
        assert "LAUNCH_FORCE 20" in blocked and "JKX_PLAYER_SABER_THROW" not in blocked, blocked
        assert "JKX_PLAYER_SABER_THROW rank=1" in clear and "energy=20 remaining=0" in clear, clear
        print("All three player throw ranks passed launch, steering, return and catch")
        return
    if args.wet_input:
        wet, marker, dry = text.partition("WET_INPUT")[2].partition("DRY_INPUT")
        assert marker and "weapon=weapon_saber loose=0 active=1" in text.partition("WET_INPUT")[0]
        assert "weapon=weapon_saber loose=0 active=0" in wet and "JKX_PLAYER_SABER_THROW" not in wet
        assert "JKX_SABER_MOVE" not in wet
        assert "energy=20 remaining=0" in dry and "JKX_PLAYER_SABER_THROW rank=1" in dry and "weapon=weapon_saber loose=1 active=1" in dry
        return
    if args.holstered_hilt:
        check_holstered_recovery(text)
        return
    start = re.search(r"SABER_SMOKE_PLAYER_START\s+(-?\d+)", text)
    if start is None:
        raise RuntimeError("No initial player health recorded")
    for role, limit in (("TARGET", 100000), ("PLAYER", int(start[1]))):
        match = re.search(r"SABER_SMOKE_" + role + r"_HEALTH\s+(-?\d+)", text)
        if match is None or int(match[1]) >= limit:
            raise RuntimeError(f"No actual saber damage confirmed for {role}")
    if "JKX_DUELIST_HIT smoke_attacker player1" not in text:
        raise RuntimeError("The NPC did not confirm a saber damage hit")
    check_throw_ranks(text)
    for actor in ("tavion", "desann", "luke"):
        case = text.partition(f"DEFLECT_{actor}")[2].partition("DEFLECT_END")[0]
        assert "JKX_PLAYER_SABER_THROW rank=1" in case
        assert "actor=deflector rank=1 lit=0" in case and "PLAYER_HILT_SETTLE" in case, actor
    reflected = text.partition("PLAYER_FLIGHT_BOLT")[2].partition("PLAYER_FLIGHT_BOLT_END")[0]
    if not re.search(r"SABER_FLIGHT_REFLECT .*owner=player1 .*speed=1500.00 after=1500.00", reflected):
        raise RuntimeError("No speed-preserving E-11 reflection from the player's airborne blade")
    check_holstered_recovery(text)
    death = text.partition("OWNER_DEATH_IN_FLIGHT")[2].partition("OWNER_DEATH_END")[0]
    release = re.search(r"LOOSE_SABER_RELEASE t=(\d+) owner=player1 hp=-?\d+", death)
    expiry = re.search(r"LOOSE_SABER_EXPIRE t=(\d+) death=(\d+) settled=(\d+)", death)
    assert release and expiry and release[1] == expiry[2]
    assert int(expiry[3]) < int(expiry[1]) and 5000 < int(expiry[1]) - int(expiry[2]) <= 5016
    assert "sample=sound/jk2/weapons/saber/saber_catch.wav" not in death
    toggled = text.partition("PLAYER_SWITCH_BLADE_OFF")[2].partition("PLAYER_SWITCH_END")[0]
    assert "JKX_PLAYER_SABER_THROW rank=1" in toggled and "PLAYER_HILT_SETTLE" in toggled
    assert "sample=saber_off" in toggled and "JKX_PLAYER_SABER_CATCH" not in toggled
    wall = text.partition("THROW_AT_PANEL")[2].partition("THROW_PANEL_END")[0]
    bounce = re.search(r"DUEL_THROW_WALL .*actor=player1 returning=0 distance=([\d.]+) command=([\d.]+) clearance=([\d.]+) solid=throw_panel", wall)
    assert bounce and abs(float(bounce[2]) - max(0, float(bounce[1]) - 50)) < 0.02
    assert abs(float(bounce[3]) - 10) < 0.02 and "remaining=299 solid=throw_panel" in wall
    assert "JKX_PLAYER_SABER_CATCH" in wall[bounce.end():]
    after_off = wall[bounce.end():].partition("sample=saber_off")[2].partition("JKX_PLAYER_SABER_CATCH")
    assert after_off[1] and "sample=sound/jk2/weapons/saber/saber_catch.wav" in after_off[0]
    assert "SABER_PLAYER_FLIGHT" not in after_off[0] and "PLAYER_HILT_SETTLE" not in after_off[0]
    print(bounce[0])
    if "JKX_DUELIST_HIT player1 throw_target" not in text:
        raise RuntimeError("No confirmed thrown blade damage on the posed target")
    if not re.search(r"^SABER_BEFORE_WATER 1", text, re.M) or not re.search(r"^SABER_IN_WATER 0", text, re.M):
        raise RuntimeError("Immersing the active player hilt did not switch it off")
    for role, count in (("player", 6), ("npc", 12)):
        for index in range(count):
            capture = game / f"screenshots/saber-smoke-{role}-{index}.png"
            if not capture.is_file() or capture.stat().st_size < 24:
                raise RuntimeError(f"Missing saber contact capture: {capture}")
    print("Player and NPC saber contacts caused damage; inspect captured smoke/sparks.")


if __name__ == "__main__":
    main()
