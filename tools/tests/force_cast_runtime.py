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
void reportCharm() {
    sys.println("CHARM_RESULT " + $player1.getIntKey("forcePower") + " " +
        $charm_target.getIntKey("charmUntil") + " " + ($charm_target.getLeader() == $player1));
}
void aimAtWall() {
    $player1.setViewAngles('0 90 0');
    $player1.setKey("force_mindtrick_level", "2");
}
"""


def run(q4):
    stage = ROOT / ".install"
    profile = ROOT / ".tmp/jkx/test-profiles/charge-light"
    label = "force-cast-parity"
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
        "wait 8", "ai_debugActions *", "force mindtrick", "wait 10", "printEffects effects/jk2/force_touch", "quit",
    ]
    cfg = game / "configs" / (label + ".cfg")
    cfg.write_text("\n".join(commands), encoding="ascii")
    script = game / "maps/jk2/pit.script"
    with script.open("x", encoding="ascii") as output:
        output.write(SCRIPT)
    try:
        (profile / (label + "-process.log")).unlink(missing_ok=True)
        native_run(stage / "openQ4-client_x64.exe", stage, q4.resolve(), profile, ROOT / ".tmp/jkx/runtime-cache",
                   label, ["+set", "com_skipLoadingContinue", "1", "+set", "com_loadingContinueAutoAdvance", "1",
                           "+exec", "configs/" + cfg.name], 150, visible=True)
    finally:
        script.unlink()
    log = (game / "logs" / (label + ".log")).read_text(errors="replace")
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
    print("Heal start, stop and recovery:", poses)
    print("Charm before save, after restore and after expiry:", casts)
    print("Distraction sound and sight events:", alerts)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    run(parser.parse_args().q4)
