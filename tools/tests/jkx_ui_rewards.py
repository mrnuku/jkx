# Copyright (C) 2026 JKX
"""Verify Academy's mandatory style reward through the campaign exit."""
import argparse
from pathlib import Path
import re
import time

from jkx_ui_home_cycle import PROFILE, preserve_profile, run


PROBE = """
void observeStyle() {
    sys.println("UI7_STYLE known=" + $player1.getKey("sab_stylesKnown")
        + " current=" + $player1.getKey("sab_style") + " hilt=" + $player1.getKey("sab_primary")
        + " reward=" + $player1.getKey("selection_reward") + " page=" + $player1.getKey("selection_page")
        + " story=" + $player1.getKey("selection_story") + " focus=" + $player1.getKey("selection_focus"));
}
"""


def check(q4):
    tag = f"ui7reward{time.time_ns()}"
    print(tag, flush=True)
    unit = PROFILE / "jkx/configs" / (tag + ".script")
    commands = ["disconnect", "waitMsec 1500", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
                "developer 1", "d_world 2", "com_showFPS 1", "com_showLightCount 1", "set con_notifyTime 0",
                "devmap jk3/yavin1b", "waitMsec 10000", "god", "notarget",
                f"testMission call observeStyle configs/{unit.name}", "wait 6",
                'spawn post_exit name ui7_style nextMap "+saberstyleMenu" saber_menu 1', "wait 6", "trigger ui7_style"]
    for action, phase in (("", "fast"), ("right", "strong"), ("tab", "continue"), ("enter", "story")):
        if action:
            commands.append("saberMenu " + action)
        commands.extend(["waitMsec 700", "ui_forceMenu", "ui_campaignMenu", "testMission call observeStyle",
                         "wait 6", f'screenshot "screenshots/{tag}-{phase}.png"', "wait 6"])
    with preserve_profile():
        unit.parent.mkdir(parents=True, exist_ok=True)
        unit.write_text(PROBE, encoding="ascii")
        try:
            path, log = run(q4, 1280, "english", tag, commands, "jk3sp", False)
        finally:
            unit.unlink()
    print(path)
    states = re.findall(r"UI7_STYLE known=(\d+) current=(\d+) hilt=(\S+) reward=(\d*) page=(\d*) story=(\d*) focus=(\d*)", log)
    if len(states) != 5:
        raise ValueError("Missing campaign reward observations")
    initial, fast, strong, confirm, summary = states
    if (any(state[:4] != (*initial[:3], "7") for state in (fast, strong, confirm))
            or strong[-1] != "5" or confirm[-1] != "6"
            or int(initial[0]) & 8 or int(summary[0]) != int(initial[0]) | 8
            or summary[1:] != (*initial[1:3], "", "8", "7", "")
            or log.count("Campaign saber apply") != 1
            or re.findall(r'"ui_forceMenu" is:"(\d)"', log) != list("1110")
            or re.findall(r'"ui_campaignMenu" is:"(\d)"', log) != list("0001")):
        raise ValueError("Expected Strong unlock, unchanged equipped style and mission summary")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    check(parser.parse_args().q4.resolve(strict=True))
