"""Exercise Academy campaign exits and menu input on the staged Yavin1b."""
import argparse
from pathlib import Path
import re

from jkx_title_runtime import PROFILE, ROOT, RUNTIME, native_run


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    args = parser.parse_args()
    for name in ("academy1", "t1_sour"):
        if (RUNTIME / f"jkx/maps/jk3/{name}.proc").exists():
            raise ValueError(f"{name} is staged, cannot test missing destination")
    cfg = PROFILE / "jkx/configs/campaign_check.cfg"
    label = "campaign-selection"
    commands = [
        "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1", "developer 1",
        "devmap jk3/yavin1b", "waitMsec 9300", "god", "notarget", "trigger q3_exit_403",
        'spawn post_exit name tier_test nextMap "+ingameGotoTier" tier_storyinfo 1',
        "wait 6", "trigger tier_test", "wait 6",
    ]
    # Mission, Force, Back, Force, two guns, one explosive, Next, Back, Next, confirm.
    for key in "AAUAA" + "ADA" + "D" * 7 + "ADDDA" + "UA" + "UUAA":
        command = {"A": "attack", "D": "back 127", "U": "forward 127"}[key]
        commands.extend([f"openq4_testInput 100 {command}", "waitMsec 160", "openq4_testInput 0", "waitMsec 140"])
    # Only the fixture redirects the pending map after checking the retail failure.
    fixture = cfg.with_suffix(".script")
    commands += ["testMission player1", "testMission call jk3::redirect configs/campaign_check.script",
                 "wait 10", "openq4_testInput 120 attack", "waitMsec 12000", "openq4_testInput 0",
                 "testMission player1", "testMission call jk3::verify configs/campaign_check.script",
                 "wait 10", "echo SELECTION_DONE", "quit", ""]
    if cfg.exists() or fixture.exists():
        raise FileExistsError(cfg)
    (PROFILE / f"{label}-process.log").unlink(missing_ok=True)
    try:
        fixture.write_text("""namespace jk3 {
void redirect() {
    entity player = sys.getEntity( "player1" );
    if ( player.getFloatKey( "selection_failed" ) != 1 || player.getFloatKey( "tier_storyinfo" ) != 0 ) { return; }
    player.setKey( "selection_map", "yavin1b" );
    sys.println( "SELECTION_REJECT_OK" );
}
void verify() {
    entity player = sys.getEntity( "player1" );
    sys.println( "CHECK_MENU " + player.getKey( "selection_page" ) + " tier=" + player.getKey( "tier_storyinfo" ) + " heal=" + player.getKey( "force_heal_level" ) + " ammo=" + player.getKey( "ammo_powercell" ) );
    if ( player.getFloatKey( "selection_page" ) != 0 || player.getFloatKey( "tier_storyinfo" ) != 1 ) { return; }
    if ( player.getFloatKey( "force_heal_level" ) != 0 || player.getFloatKey( "ammo_powercell" ) != 300 ) { return; }
    sys.println( "SELECTION_COMMIT_OK" );
}
}
""", encoding="ascii")
        cfg.write_text("\n".join(commands), encoding="ascii")
        log = native_run(RUNTIME / "openQ4-client_x64.exe", RUNTIME, args.q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label, ["+exec", "configs/" + cfg.name],
                         180, visible=True)
    finally:
        fixture.unlink(missing_ok=True)
        cfg.unlink(missing_ok=True)
    pages = re.findall(r"JKX campaign page=(\d+) tier=0 story=1", log)
    print("Campaign pages", pages)
    if pages != list("12323434"):
        raise ValueError("Unexpected menu navigation")
    for marker in ["configured compiled map 'jk3/academy1'", "campaign destination unavailable: t1_sour",
                   "SELECTION_REJECT_OK", "campaign restored story=1 weapons=8718 heal=1 powercell=300",
                   "SELECTION_COMMIT_OK", "SELECTION_DONE"]:
        if marker not in log:
            raise ValueError(marker)


if __name__ == "__main__":
    main()
