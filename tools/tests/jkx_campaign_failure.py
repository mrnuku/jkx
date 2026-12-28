# Copyright (C) 2026 JKX
"""Exercise the Classic campaign failure gates on the staged Vulkan client."""

import argparse
from pathlib import Path
import time

from jkx_title_runtime import PROFILE, ROOT, RUNTIME, native_run


SCRIPT = """
scriptEvent float jkxObjective( string id, float action );
namespace results {
void academy() {
    entity player = sys.getEntity( "player1" );
    player.setKey( "tier_storyinfo", "7" );
    player.setKey( "tier_force_increment", "0" );
    player.setKey( "force_heal_level", "2" );
    if ( !player.jkxObjective( "MISSIONFAILED_JAN", 7 ) ) { return; }
    if ( player.getFloatKey( "missionStatusShow" ) ) { return; }
    sys.println( "X6_PENDING " + player.getKey( "mission_status_reason" ) );
    if ( !player.jkxObjective( "MISSIONFAILED_LANDO", 7 ) ) { return; }
    sys.println( "X6_REPLACED " + player.getKey( "mission_status_reason" ) );
    player.jkxObjective( "MISSIONFAILED_WARDEN", 3 );
}
void outcast() {
    entity player = sys.getEntity( "player1" );
    player.jkxObjective( "MISSIONFAILED_JAN", 3 );
}
void report() {
    entity player = sys.getEntity( "player1" );
    if ( !player.getFloatKey( "missionStatusShow" ) ) { return; }
    sys.println( "X6_CAUSE " + player.getKey( "mission_status_reason" ) );
    if ( player.getFloatKey( "missionFailedOpen" ) && player.getFloatKey( "missionFailedSelect" ) ) {
        sys.println( "X6_CHOICE " + player.getKey( "missionFailedChoice" ) );
    }
}
void verify() {
    entity player = sys.getEntity( "player1" );
    if ( player.getFloatKey( "missionFailedRetry" ) != 1 ) { return; }
    if ( player.getFloatKey( "selection_page" ) != 1 || player.getFloatKey( "selection_tier" ) != 1 ) { return; }
    if ( player.getFloatKey( "force_heal_level" ) != 1 ) { return; }
    sys.println( "X6_REFUND_OK" );
}
}
"""


def check(q4, title):
    academy = title == "jk3"
    level = "jk3/yavin1b" if academy else "jk2/pit"
    tag = f"failure_{title}_{time.time_ns()}"
    folder = PROFILE / "jkx/configs"
    cfg = folder / f"{tag}.cfg"
    script = folder / f"{tag}.script"

    def call(name):
        return f"testMission call results::{name} configs/{script.name}"

    steps = ["developer 1", "in_mouse 0", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
             "com_showFPS 1", "cg_hudStyle classic", f"devmap {level}", "waitMsec 9300", "notarget",
             call("academy" if academy else "outcast"), "waitMsec 1600"]
    expected = ["X6_CAUSE #str_90001796"]
    if academy:
        steps += ["campaignMenuKey up", "wait 4", "campaignMenuKey cancel", "wait 4"]
        expected = ["X6_PENDING #str_91001012", "X6_REPLACED #str_91001013", "X6_CAUSE #str_91001014",
                    "X6_CHOICE 3", "X6_REFUND_OK"]
    steps += [call("report"), "wait 5", f'screenshot "screenshots/{tag}.png"', "wait 5"]
    if academy:
        steps += ["campaignMenuKey enter", "wait 10", call("verify"), "wait 6"]
    steps.append("quit")
    print(tag, flush=True)
    if cfg.exists() or script.exists():
        raise FileExistsError(tag)
    try:
        script.write_text(SCRIPT, encoding="ascii")
        cfg.write_text("\n".join(steps) + "\n", encoding="ascii")
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4, PROFILE, ROOT / ".tmp/jkx/runtime-cache", tag,
                         ["+set", "s_noSound", "1", "+exec", f"configs/{cfg.name}"], 240,
                         visible=True, render_api="vulkan")
    finally:
        script.unlink(missing_ok=True)
        cfg.unlink(missing_ok=True)
    missing = [token for token in expected if token not in log]
    if "Unknown string id #str_910010" in log:
        raise RuntimeError(f"{tag} missing localized failure menu strings")
    if missing:
        raise RuntimeError(f"{tag} missing {missing}")
    print("PASS", title, expected, flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", required=True, type=Path)
    parser.add_argument("--title", choices=("jk2", "jk3"), required=True)
    args = parser.parse_args()
    check(args.q4.resolve(strict=True), args.title)
