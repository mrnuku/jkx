"""Verify ordinary Outcast Heal and Telepathy casts in the staged Pit runtime."""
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
        native_run(stage / "openQ4-client_x64.exe", stage, q4.resolve(), profile, ROOT / ".tmp/jkx/runtime-cache",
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
    assert [row[0] for row in controls] == ["1", "1", "1", "0", "0", "0", "0"], controls
    assert 1 <= int(controls[1][1]) - int(controls[0][1]) <= 2, controls
    assert controls[0][2].split()[3:] == controls[1][2].split()[3:], controls
    assert controls[0][2] != controls[1][2] and controls[1] == controls[2], controls
    assert re.findall(r"^JEDI_CONTROL (\d+) (\d+)", log, re.M) == [("1", "1"), ("0", "0")]
    release_times = re.findall(r"^CONTROL_RELEASE t=(\d+) deadline=(\d+)", log, re.M)
    assert any(0 <= int(now) - int(deadline) <= 32 for now, deadline in release_times), release_times
    print("Possession, movement/fire, restore and release:", controls)
    print("Heal start, stop and recovery:", poses)
    print("Charm before save, after restore and after expiry:", casts)
    print("Distraction sound and sight events:", alerts)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--responses", action="store_true")
    args = parser.parse_args()
    run(args.q4, args.responses)
