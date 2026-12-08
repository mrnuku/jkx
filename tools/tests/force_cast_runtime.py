"""Verify ordinary Outcast rank-one Heal in the staged Pit runtime."""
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
        "quit",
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
    print("Heal start, stop and recovery:", poses)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    run(parser.parse_args().q4)
