# Copyright (C) 2026 JKX
"""Verify campaign Force and inventory selections without changing MP userinfo on reload."""
import argparse
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run


SCRIPT = """
void prepareSelectors() {
    $player1.setKey("force_heal_level", "1");
    $player1.setKey("force_speed_level", "1");
    $player1.setKey("force_push_level", "1");
    $player1.setKey("force_pull_level", "1");
    $player1.setKey("force_mindtrick_level", "1");
    $player1.setKey("sentry_count", "2");
    $player1.setKey("seeker_count", "3");
}
void checkSelectors() {
    sys.println("SELECTORS " + $player1.getKey("force_selection") + " " +
                $player1.getKey("inventory_selection") + " " + sys.getcvar("selectedForcePower"));
}
"""


def run(q4, title):
    academy = title == "jk3"
    label = "selector_restore_" + title
    config = PROFILE / "jkx/configs"
    config.mkdir(parents=True, exist_ok=True)
    script = config / (label + ".script")
    cfg = config / (label + ".cfg")
    commands = ["developer 1", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
                "com_showFPS 1", "com_showLightCount 1", "cg_hudStyle classic"]
    if academy:
        commands += ["devmap jk3/yavin1b", "waitMsec 10000"]
    else:
        commands += ["devmap jk2/pit", "waitMsec 1000", "remove tavion"]
    # First press opens the inventory. Neither selector timer survives restore.
    previous_item = ["invprev", "wait 2", "invprev"]
    commands += [
        "god", "notarget", f"testMission call prepareSelectors configs/{script.name}", "wait 5",
        "selectedForcePower push", "forceNext", *previous_item, "wait 5",
        f"saveGame {label}", "wait 12", "testMission call checkSelectors", "wait 5",
        "selectedForcePower speed", f"loadGame {label}", "wait 12", "testMission call checkSelectors", "wait 5",
        # Cycle the restored live values, then reserialize to observe the inventory index.
        "forceNext", *previous_item, "wait 5", f"saveGame {label}_cycled", "wait 12",
        "testMission call checkSelectors", "wait 5",
        "selectedForcePower heal", "forceNext", "wait 5", "testMission call checkSelectors", "wait 5",
        "selectedForcePower push", "quit",
    ]
    with script.open("x", encoding="ascii") as output:
        output.write(SCRIPT)
    try:
        with cfg.open("x", encoding="ascii") as output:
            output.write("\n".join(commands) + "\n")
        try:
            (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
            log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                             PROFILE, ROOT / ".tmp/jkx/runtime-cache", label,
                             ["+exec", "configs/" + cfg.name], 180, visible=True)
        finally:
            cfg.unlink()
    finally:
        script.unlink()
    rows = re.findall(r"^SELECTORS (\w+) (\d+) (\w+)$", log, re.M)
    print(title, rows)
    first, second = "3", "4"
    if "loadingSaveGame=1" not in log or rows != [
        ("pull", first, "push"), ("pull", first, "speed"),
        ("mindtrick", second, "speed"), ("speed", second, "heal"),
    ]:
        raise RuntimeError(f"{title} selector restore failed, see {PROFILE}/jkx/logs/{label}.log")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--title", choices=("jk2", "jk3"))
    args = parser.parse_args()
    for campaign in (args.title,) if args.title else ("jk2", "jk3"):
        run(args.q4, campaign)
