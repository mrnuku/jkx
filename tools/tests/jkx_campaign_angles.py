"""Compile native Academy translation and check actor angle dispatch on Pit without a preloaded campaign script."""
import argparse
from pathlib import Path

from jkx_title_runtime import PROFILE, ROOT, RUNTIME, native_run
from convert_yavin import CONVERT


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--academy", type=Path, required=True)
    args = parser.parse_args()
    game = PROFILE / "jkx"
    cfg = game / "configs/angles.cfg"
    fixture = cfg.with_suffix(".script")
    generated = game / "script/jk3/angles_test.script"
    skip = generated.with_name("exit_test.script")
    for path in (fixture, cfg, generated, skip):
        if path.exists() or path.is_symlink():
            raise FileExistsError(path)

    def launch(label, cmd):
        (PROFILE / f"{label}-process.log").unlink(missing_ok=True)
        return native_run(RUNTIME / "openQ4-client_x64.exe", RUNTIME, args.q4.resolve(strict=True),
                          PROFILE, ROOT / ".tmp/jkx/runtime-cache", label, cmd, 180, visible=True)

    try:
        launch("angles-convert", CONVERT + ["icarus-translate", str(args.academy.resolve(strict=True)),
                                            "scripts/yavin1/pregetdown.ibi", "angles_test"] + CONVERT + ["icarus-translate",
                       str(args.academy.resolve(strict=True)), "scripts/yavin1/outro_skip.ibi", "exit_test", "+quit"])
        if not generated.is_file():
            raise ValueError("No pregetdown translation")
        fixture.write_text("""#include "script/jk3/angles_test.script"
void checkFacing() {
    entity player = sys.getEntity( "player1" );
    vector previousFacing = player.getViewAngles();
    jkxIcarusSetAngles( player, '0 21 0' );
    sys.println( "FACING_RESULT " + player.getViewAngles() );
    jkxIcarusSetAngles( player, previousFacing );
}
""", encoding="ascii")
        cfg.write_text("""com_showFPS 1
com_showLightCount 1
com_skipLoadingContinue 1
developer 1
devmap jk2/pit
waitMsec 9300
testMission call checkFacing configs/angles.script
wait 12
quit
""", encoding="ascii")
        log = launch("angles-runtime", ["+exec", "configs/angles.cfg"])
        if "FACING_RESULT 0 21 0" not in log.splitlines():
            raise RuntimeError("Player facing failed")
        # testMission compiles a fresh unit. Yavin1b already supplies these common functions.
        fixture.write_text("""#define JKX_NATIVE_TAGGED_ORIGIN
#define JKX_NATIVE_ANIM_EVENT
#define JKX_NATIVE_CAPTURE_GOAL
#include "script/jk3/exit_test.script"
namespace jk3 {
void checkExit() {
    icarus_exit_test( sys.getEntity( "q3_runner_199" ) );
    sys.println( "OUTRO_SKIP_RETURNED" );
}
}
""", encoding="ascii")
        cfg.write_text("""com_showFPS 1
com_showLightCount 1
com_skipLoadingContinue 1
developer 1
devmap jk3/yavin1b
waitMsec 9300
testMission call jk3::checkExit configs/angles.script
waitMsec 4500
testMission player1
quit
""", encoding="ascii")
        log = launch("outro-runtime", ["+exec", "configs/angles.cfg"])
        if "configured compiled map 'jk3/academy1'" not in log or "OUTRO_SKIP_RETURNED" not in log:
            raise RuntimeError("The authored skip did not reach the guarded Academy exit")
    finally:
        for path in (cfg, fixture, generated, skip):
            path.unlink(missing_ok=True)


if __name__ == "__main__":
    main()
