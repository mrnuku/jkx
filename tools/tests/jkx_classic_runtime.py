"""Exercise the staged Classic HUD through native input in the isolated JKX profile."""
import argparse
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from convert_yavin import RUNTIME, PROFILE, native_run


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--gauges", action="store_true")
    parser.add_argument("maps", nargs="+")
    args = parser.parse_args()
    cfg = PROFILE / "jkx/configs/classic-check.cfg"
    commands = ["com_skipLoadingContinue 1", "developer 1", "cg_hudStyle classic", "ui_hudScale 1",
                "com_showFPS 0", "con_notifyTime 0"]
    for stem in args.maps:
        title = "jk3" if stem.startswith("yavin") else "jk2"
        commands.extend([f"devmap {title}/{stem}", "waitMsec 9500" if title == "jk3" else "waitMsec 3200",
                         "notarget", "god", "waitMsec 600", "testMission player1"])
        if args.gauges:
            for name, action in [("hud","ui_hudScale 1"),("large","ui_hudScale 1.4"),("force","setForceMindTrick 2\nforceNext"),("item","invnext")]:
                commands.extend([action, "waitMsec 420", f'screenshot "screenshots/classic-{stem}-{name}.png"', "wait 4", "ui_hudScale 1"])
            continue
        for name, action in [("hud", ""), ("mission", "scores"), ("weapons", "right 127"),
                             ("next", "right 127"), ("resume", "scores")]:
            if action:
                commands.extend(["openq4_testInput 100 " + action, "waitMsec 200", "openq4_testInput 0"])
            commands.extend(["waitMsec 520", f'screenshot "screenshots/classic-{stem}-{name}.png"', "wait 4"])
    commands += ["echo CLASSIC_CHECK_END", "quit"]
    label = "classic-check"
    (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
    with cfg.open("x") as stream:
        stream.write("\n".join(commands) + "\n")
    try:
        log = native_run(RUNTIME / "openQ4-client_x64.exe", RUNTIME, args.q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label, ["+exec", "configs/" + cfg.name],
                         420, visible=True)
        if "CLASSIC_CHECK_END" not in log or "usage: screenshot" in log:
            raise RuntimeError(label)
    finally:
        cfg.unlink()


if __name__ == "__main__":
    main()
