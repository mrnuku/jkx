# Copyright (C) 2026 JKX
"""Verify Outcast Heal and Telepathy or both campaigns' Lightning and recovery."""
import argparse
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from convert_kejim_campaign import native_run


SCRIPT = """void setupHeal() {
    $player1.setHealth(40);
    $player1.setKey("force_heal_level", "1");
    $player1.setKey("forcePower", "100");
}
void printHeal() {
    sys.println("HEAL_RESULT " + $player1.getIntKey("saber_active") + " " + $player1.getHealth());
}
void setupAlly() {
    $player1.setOrigin('940 -1092 0');
    $player1.setKey("force_mindtrick_level", "1");
    $player1.setKey("force_regen_at", "999999");
    $player1.setKey("forcePower", "100");
    sys.setSpawnArg("name", "ally_target");
    sys.setSpawnArg("origin", "820 -1092 4");
    sys.spawn("jan");
}
void reportAlly() {
    sys.println("ALLY_RESPONSE " + $player1.getIntKey("forcePower") + " " +
        $ally_target.getIntKey("voice_count") + " " + $ally_target.getIntKey("blockedSpeechDebounceTime"));
}
void setupTrooper() {
    $player1.setOrigin('940 -1092 0');
    $player1.setKey("force_regen_at", "999999");
    $player1.setKey("forcePower", "100");
    $player1.setKey("force_mindtrick_level", "3");
    sys.setSpawnArg("name", "charm_target");
    sys.setSpawnArg("origin", "820 -1092 4");
    sys.spawn("stormtrooper");
}
void setupJediControl() {
    $player1.setOrigin('940 -1092 0');
    $player1.setKey("forcePower", "100");
    sys.setSpawnArg("name", "jedi_target");
    sys.setSpawnArg("origin", "820 -1092 4");
    sys.spawn("tavion");
}
void reportJediControl() {
    sys.println("JEDI_CONTROL " + $jedi_target.getIntKey("playerControlled") + " " +
        $jedi_target.getIntKey("saber_active"));
}
void killControlled() {
    $charm_target.setHealth(0);
}
void reportControl() {
    sys.println("CONTROL_CLOCK " + sys.getTime());
    sys.println("CONTROL_RESULT " + $charm_target.getIntKey("playerControlled") + " " +
        $charm_target.getIntKey("weapon_shots") + " " + $charm_target.getOrigin() + " " + $player1.getOrigin());
}
void reportCharm() {
    sys.println("CHARM_RESULT " + $player1.getIntKey("forcePower") + " " +
        $charm_target.getIntKey("charmUntil") + " " + ($charm_target.getLeader() == $player1));
}
void aimAtWall() {
    $player1.setViewAngles('0 90 0');
    $player1.setKey("force_mindtrick_level", "2");
}
"""


RESPONSE_SCRIPT = """
void setupResponse(string actor) {
    $player1.setOrigin('940 -1092 0');
    $player1.setKey("force_regen_at", "999999");
    $player1.setKey("force_mindtrick_level", "2");
    $player1.setKey("forcePower", "100");
    sys.setSpawnArg("name", "ally_target");
    sys.setSpawnArg("origin", "820 -1092 4");
    sys.setSpawnArg("behavior", "bs_wait");
    sys.setSpawnArg("no_ranged_fire", "1");
    sys.spawn(actor);
}
void setupJan() { setupResponse("jan"); }
void setupLuke() { setupResponse("luke"); }
void busyResponse() { $ally_target.setKey("blockedSpeechDebounceTime", "900000"); }
void silentResponse() { $ally_target.setKey("no_response", "1"); }
void resetResponse() {
    $player1.setKey("forcePower", "100");
    $ally_target.setKey("blockedSpeechDebounceTime", "0");
}
void combatResponse() {
    resetResponse();
    $ally_target.setEnemy($player1);
}
void reportResponse() {
    sys.println("RESPONSE_STATE " + $player1.getIntKey("forcePower") + " " +
        $ally_target.getIntKey("voice_count") + " " + $ally_target.getIntKey("blockedSpeechDebounceTime"));
}
void aimAtFloor() {
    $player1.setKey("forcePower", "100");
    $player1.setViewAngles('0 0 89');
}

"""


def response_commands():
    commands = ["developer 1", "devmap jk2/pit", "waitMsec 600", "remove tavion", "notarget", "god",
                "ai_debugActions *", "ai_disableAttacks 1"]
    cast = ["openq4_testInput 400 aim ally_target reportAim", "waitMsec 320", "force mindtrick", "wait 6",
            "testMission call reportResponse", "wait 4"]
    for actor in ("jan", "luke"):
        commands += [f"testMission call setup{actor.title()}", "waitMsec 650", *cast,
                     "waitMsec 3500", "testMission call combatResponse", "wait 3", *cast,
                     "testMission call resetResponse", "wait 3",
                     "testMission call busyResponse", "waitMsec 450", *cast,
                     "testMission call resetResponse", "wait 4",
                     "testMission call silentResponse", "waitMsec 450", *cast,
                     "remove ally_target", "wait 8"]
    commands += ["waitMsec 1200", "testMission call aimAtFloor", "openq4_testInput 600 crouch", "waitMsec 400", "force mindtrick",
                 "waitMsec 1200", "setviewpos 2000 2000 3000 -89 0 0", "force mindtrick", "wait 4", "quit"]
    return commands


LIGHTNING_SCRIPT = """void prepareLightning() {
    $player1.setKey("script_unarmed", "1");
    $player1.setKey("force_lightning_level", "3");
    $player1.setKey("forcePower", "100");
}
void sampleLightning() {
    sys.println("LIGHTNING_SAMPLE " + $player1.getIntKey("forcePower") + " " +
        $player1.getIntKey("force_regen_at") + " " + $player1.getIntKey("force_lightning_until") + " " +
        $player1.getIntKey("lightningDebounce"));
}
"""


def controlled_taunts(q4):
    """Drive both gesture owners using level-four Mind Trick and ordinary console input."""
    stage = ROOT / ".install"
    profile = ROOT / ".tmp/jkx/test-profiles/charge-light"
    label = "force-controlled-taunts"
    cfg = profile / "jkx/configs" / (label + ".cfg")
    commands = ["developer 1", "d_animation 2", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                "com_loadingContinueAutoAdvance 1", "devmap jk2/pit", "waitMsec 1600", "remove tavion",
                "notarget", "god", "give all", "pm_thirdPerson 1", "ai_debugActions *",
                "setForceMindTrick 4", "setviewpos 940 -1092 78 0 180 0"]
    for actor, name in (("tavion", "held_outcast"), ("academy_cultist_saber", "held_academy")):
        commands += [f'spawn {actor} name {name} team 1 ignore_enemies 1 origin "820 -1092 4"',
                     "waitMsec 1000", f"openq4_testInput 250 aim {name}", "waitMsec 180",
                     "force mindtrick", "waitMsec 400", "openq4_testInput 0", "taunt", "waitMsec 180",
                     f"testMission {name}", "testMission player1", "taunt", "waitMsec 180",
                     f"testMission {name}", "force mindtrick", "waitMsec 450", f"testMission {name}",
                     f"remove {name}", "waitMsec 1200"]
    commands += ["quit"]
    cfg.parent.mkdir(parents=True, exist_ok=True)
    with cfg.open("x", encoding="ascii") as output:
        output.write("\n".join(commands) + "\n")
    try:
        (profile / (label + "-process.log")).unlink(missing_ok=True)
        log = native_run(stage / "jkx.exe", stage, q4.resolve(strict=True), profile,
                         ROOT / ".tmp/jkx/runtime-cache", label, ["+exec", "configs/" + cfg.name],
                         180, visible=True, render_api="vulkan")
    finally:
        cfg.unlink()
    assert log.count("CONTROL_RELEASE t=") == 2, log[-1200:]
    assert "JKX_ANIMATION_UNAVAILABLE" not in log and "ERROR:" not in log
    for name in ("held_outcast", "held_academy", "player1"):
        poses = re.findall(rf"testMissionAnim: name={name} .*?start=(-?\d+) end=(-?\d+) legsClip=(\S+) torsoClip=(\S+)", log)
        if name == "player1":
            assert len(poses) == 2 and all("BOTH_GESTURE1" not in row for row in poses), poses
        else:
            assert len(poses) == 3 and poses[0] == poses[1], poses
            assert poses[0][2:] == ("BOTH_GESTURE1", "BOTH_GESTURE1") and "BOTH_GESTURE1" not in poses[2], poses
        print(name, poses)
    voice = re.findall(r"JKX_TAUNT_VOICE actor=held_academy profile=cultist1 bank=(anger|taunt) variant=[123] sample=(\d+)", log)
    assert len(voice) == 1, voice


def lightning(q4, arena):
    stage = ROOT / ".install"
    profile = ROOT / ".tmp/jkx/test-profiles/charge-light"
    label = "force-lightning-" + arena
    config = profile / "jkx/configs"
    config.mkdir(parents=True, exist_ok=True)
    script = config / ("force_lightning_" + arena + ".script")
    cfg = config / (label + ".cfg")
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                "com_loadingContinueAutoAdvance 1"]
    if arena == "pit":
        commands += ["devmap jk2/pit", "waitMsec 800", "remove tavion", "notarget", "god",
                     'spawn func_static name floor_probe angle 0 origin "820 -1092 64" '
                     'mins "-220 -120 -10" maxs "220 120 0" solid 1',
                     "wait 5", "setviewpos 820 -1092 142 0 180 0"]
        actor, front, rear = "stormtrooper", "700 -1092 69", "940 -1092 69"
    else:
        commands += ["devmap jk3/yavin1b", "waitMsec 10000", "notarget", "god",
                     'spawn func_static name floor_probe angle 0 origin "294 -4843 900" '
                     'mins "-500 -500 -10" maxs "500 500 0" solid 1',
                     "wait 5", "setviewpos 294 -4843 978 0 0 0"]
        actor, front, rear = "rosh_penin_noforce", "485 -4843 905", "103 -4843 905"
    for name, origin in (("cone_front", front), ("cone_rear", rear)):
        commands.append(f'spawn {actor} name {name} team 1 ignore_enemies 1 health 500 origin "{origin}" '
                        'passive 1 neverDormant 1')
    # Keep the Academy two-handed burst and its 500 ms tail within 100 points.
    commands += ["waitMsec 800", f"testMission call prepareLightning configs/{script.name}", "wait 5",
                 "d_saberBattleLog 1",
                 "testMission cone_front", "testMission cone_rear",
                 "openq4_testInput 224 forcelightning aim cone_front", "waitMsec 64", "testMission call sampleLightning",
                 "waitMsec 80", "testMission call sampleLightning", "waitMsec 160", "testMission player1",
                 "waitMsec 48", "openq4_testInput 0", "testMission call sampleLightning",
                 "waitMsec 480", "testMission player1", "testMission call sampleLightning",
                 "openq4_testInput 200 forcelightning aim cone_front", "waitMsec 300", "testMission call sampleLightning",
                 "testMission cone_front", "testMission cone_rear",
                 "waitMsec 900", "testMission call sampleLightning", "wait 5", "quit"]
    with script.open("x", encoding="ascii") as output:
        output.write(LIGHTNING_SCRIPT)
    try:
        with cfg.open("x", encoding="ascii") as output:
            output.write("\n".join(commands) + "\n")
        try:
            (profile / (label + "-process.log")).unlink(missing_ok=True)
            log = native_run(stage / "jkx.exe", stage, q4.resolve(strict=True), profile,
                             ROOT / ".tmp/jkx/runtime-cache", label, ["+exec", "configs/" + cfg.name],
                             180, visible=True, render_api="vulkan")
        finally:
            cfg.unlink()
    finally:
        script.unlink()
    samples = [tuple(map(int, row)) for row in re.findall(r"^LIGHTNING_SAMPLE (\d+) (\d+) (\d+) (\d+)", log, re.M)]
    front_hp, rear_hp = ([int(hp) for hp in re.findall(rf"testMission: name=cone_{side} health=(\d+)", log)]
                         for side in ("front", "rear"))
    print(arena, "Lightning samples", samples, "front", front_hp, "rear", rear_hp)
    # The unarmed actor has both hands free on either map, but only Academy uses them.
    stem = "BOTH_FORCELIGHTNING" if arena == "pit" else "BOTH_FORCE_2HANDEDLIGHTNING"
    poses = re.findall(r"^testMissionAnim: name=player1 .*?legsClip=(\S*) torsoClip=(\S+)", log, re.M)
    assert [torso for legs, torso in poses] == [stem + "_HOLD", stem + "_RELEASE"], poses
    assert all("LIGHTNING" not in legs for legs, torso in poses), poses
    assert len(samples) == 6, samples
    early, held, tail, stopped, recovering, final = samples
    hits = [(int(t), int(damage)) for t, damage in re.findall(
        r"^JEDI_LIGHTNING_HIT t=(\d+) caster=player1 target=cone_front damage=(\d+)$", log, re.M)]
    # A cast costs one point, then one per 16 ms command per active hand.
    # While held, the expiration clock advances by exactly the same commands.
    hands = 1 if arena == "pit" else 2
    assert hits and all(0 < damage <= 5 * hands and damage % hands == 0 for _, damage in hits), hits
    assert 0 < tail[0] < held[0] < early[0] < 100 and early[1] == held[1] == tail[1], samples
    assert 0 < early[2] < held[2] < tail[2], samples
    for energy, _, until, _ in (early, held):
        elapsed = until - 500 - hits[0][0]
        assert elapsed >= 0 and elapsed % 16 == 0 and energy == 99 - hands * (elapsed // 16 + 1), samples
    # The last held command leaves a 500 ms tail. The first command after
    # expiry sets a one-second cooldown, during which another press is ignored.
    assert stopped[3] - tail[2] == 1012, samples
    assert all(row[2] == 0 and row[3] == stopped[3] for row in samples[3:]), samples
    assert stopped[0] < recovering[0] <= final[0] <= 100, samples
    assert held[1] < recovering[1] < final[1], samples
    assert len(front_hp) == 2 and front_hp[1] < front_hp[0], front_hp
    assert len(rear_hp) == 2 and rear_hp[1] == rear_hp[0], rear_hp
    assert "clip model outside world bounds for entity 'cone_" not in log


def run(q4, responses=False):
    stage = ROOT / ".install"
    profile = ROOT / ".tmp/jkx/test-profiles/charge-light"
    label = "force-response-parity" if responses else "force-cast-parity"
    game = profile / "jkx"
    commands = [
        "developer 1", "devmap jk2/pit", "waitMsec 600", "remove tavion", "notarget", "give all",
        "testWeaponScope weapon_saber", "pm_thirdPerson 1", "waitMsec 1200",
        "testMission call setupHeal", "wait 6", "force heal", "waitMsec 1200",
        "testMission call printHeal", "testMission player1", 'screenshot "screenshots/force-heal-meditation.png"',
        "openq4_testInput 120 forward 127",
        "waitMsec 120", "testMission player1", "waitMsec 1500", "testMission player1",
        "testMission call setupAlly", "waitMsec 600", "openq4_testInput 120 impulse 58 aim ally_target",
        "waitMsec 200", "testMission call reportAlly", "wait 4", "remove ally_target", "waitMsec 1000",
        "testMission call setupTrooper", "waitMsec 600", "openq4_testInput 120 impulse 58 aim charm_target",
        "waitMsec 200", "testMission call reportCharm", "wait 8", "saveGame force_charm_fixture",
        "wait 8", "loadGame force_charm_fixture", "wait 10", "testMission call reportCharm",
        "waitMsec 16000", "testMission call reportCharm", "wait 8", "testMission call aimAtWall",
        "wait 8", "ai_debugActions *", "force mindtrick", "wait 10", "printEffects effects/jk2/force_touch",
        "remove charm_target", "wait 8", "testMission call setupTrooper", "wait 8", "setForceMindTrick 4",
        "waitMsec 600", "openq4_testInput 120 aim charm_target reportAim", "wait 4", "force mindtrick", "waitMsec 200",
        "testMission call reportControl", "openq4_testInput 450 forward 127 attack", "waitMsec 500",
        "testMission call reportControl", "wait 8", "saveGame force_control_fixture", "wait 8",
        "loadGame force_control_fixture", "wait 10", "testMission call reportControl", "wait 4",
        "openq4_testInput 120 jump", "waitMsec 300", "testMission call reportControl", "wait 4",
        "loadGame force_control_fixture", "wait 10", "force mindtrick", "wait 8", "testMission call reportControl", "wait 4",
        "loadGame force_control_fixture", "wait 10", "testMission call killControlled", "wait 8",
        "testMission call reportControl", "wait 4", "loadGame force_control_fixture", "wait 10",
        "waitMsec 35000", "testMission call reportControl", "wait 4",
        "loadGame force_control_fixture", "wait 10", "remove charm_target", "wait 8", "openq4_viewReport",
        "testMission call setupJediControl", "waitMsec 600", "openq4_testInput 120 aim jedi_target", "wait 4",
        "force mindtrick", "waitMsec 200", "openq4_testInput 800 attack", "waitMsec 650",
        "testMission call reportJediControl", "testMission jedi_target", "wait 4", "force mindtrick",
        "wait 8", "testMission call reportJediControl", "wait 4", "quit",
    ]
    if responses:
        commands = response_commands()
    cfg = game / "configs" / (label + ".cfg")
    cfg.write_text("\n".join(commands), encoding="ascii")
    script = game / "maps/jk2/pit.script"
    with script.open("x", encoding="ascii") as output:
        output.write(RESPONSE_SCRIPT if responses else SCRIPT)
    try:
        (profile / (label + "-process.log")).unlink(missing_ok=True)
        native_run(stage / "jkx.exe", stage, q4.resolve(), profile, ROOT / ".tmp/jkx/runtime-cache",
                   label, ["+set", "com_skipLoadingContinue", "1", "+set", "com_loadingContinueAutoAdvance", "1",
                           "+exec", "configs/" + cfg.name], 240, visible=True)
    finally:
        script.unlink()
    log = (game / "logs" / (label + ".log")).read_text(errors="replace")
    if responses:
        states = [tuple(map(int, row)) for row in re.findall(r"^RESPONSE_STATE (\d+) (\d+) (\d+)", log, re.M)]
        assert len(states) == 8, states
        for idle, combat, busy, silent in (states[:4], states[4:]):
            assert [idle[0], combat[0], busy[0], silent[0]] == [99, 99, 99, 100], states
            assert idle[2] > 0 and combat[2] > 0 and busy[2] == 900000 and silent[2] == 0, states
            assert combat[1] == busy[1] == silent[1], states
        assert states[0][1] > 0 and states[1][1] > states[0][1], states
        assert states[4][1] == states[5][1], states
        assert re.findall(r"^FORCE_TOUCH target=(\S+)", log, re.M) == ["ally_target"] * 8
        assert "FORCE_TOUCH_SKIP close" in log and "FORCE_TOUCH_SKIP miss" in log
        print("Jan and Luke: idle, combat, debounced, no_response:", states)
        return
    poses = re.findall(r"^testMissionAnim: name=player1 .*?legsClip=(\S+) torsoClip=(\S+)", log, re.M)
    expected = ["BOTH_FORCEHEAL_START", "BOTH_FORCEHEAL_STOP", "BOTH_STAND1"]
    assert poses == [(clip, clip) for clip in expected], poses
    heal = re.search(r"^HEAL_RESULT 0 (\d+)", log, re.M)
    assert heal and int(heal[1]) > 40
    ally = re.search(r"^ALLY_RESPONSE (\d+) (\d+) (\d+)", log, re.M)
    assert ally and ally[1] == "99" and int(ally[2]) > 0 and int(ally[3]) > 0, ally
    casts = re.findall(r"^CHARM_RESULT (\d+) (\d+) (\d+)", log, re.M)
    assert len(casts) == 3 and casts[0][0] == "50" and casts[0][2] == "1", casts
    assert casts[0][1:] == casts[1][1:] and casts[2][1:] == ("0", "0"), casts
    assert "effect effects/jk2/force_touch" in log and "sprite" in log
    alerts = re.findall(r"NPC_ALERT .*?owner=player1 .*?type=(\d+) level=1 radius=512 ", log)
    assert alerts == ["0", "1"], alerts
    controls = re.findall(r"^CONTROL_RESULT (\d+) (\d+) (.+)$", log, re.M)
    assert [row[0] for row in controls] == ["1", "1", "1", "1", "0", "0", "0"], controls
    assert 1 <= int(controls[1][1]) - int(controls[0][1]) <= 2, controls
    assert controls[0][2].split()[3:] == controls[1][2].split()[3:], controls
    assert controls[0][2] != controls[1][2] and controls[1] == controls[2], controls
    # A timed Mind Trick passes jump to the controlled actor, unlike the scripted mouse view.
    restored, jumped = (row[2].split() for row in controls[2:4])
    assert float(jumped[2]) > float(restored[2]) and jumped[3:] == restored[3:], controls
    assert re.findall(r"^JEDI_CONTROL (\d+) (\d+)", log, re.M) == [("1", "1"), ("0", "0")]
    release_times = re.findall(r"^CONTROL_RELEASE t=(\d+) deadline=(\d+)", log, re.M)
    assert any(0 < int(now) - int(deadline) <= 32 for now, deadline in release_times), release_times
    print("Possession, movement/fire, restore and release:", controls)
    print("Heal start, stop and recovery:", poses)
    print("Charm before save, after restore and after expiry:", casts)
    print("Distraction sound and sight events:", alerts)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--responses", action="store_true")
    mode.add_argument("--controlled-taunts", action="store_true")
    mode.add_argument("--lightning", choices=("pit", "yavin1b", "both"),
                      help="Check rank-three Lightning cone, debit and regeneration")
    args = parser.parse_args()
    if args.controlled_taunts:
        controlled_taunts(args.q4)
    elif args.lightning:
        for arena in (("pit", "yavin1b") if args.lightning == "both" else (args.lightning,)):
            lightning(args.q4, arena)
    else:
        run(args.q4, args.responses)
