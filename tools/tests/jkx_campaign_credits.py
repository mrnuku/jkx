# Copyright (C) 2026 JKX
"""Run a campaign credit roll through the staged renderer and verify its exit."""
import argparse
from pathlib import Path
import re
import time

from jkx_ui_home_cycle import PROFILE, ROOT, preserve_profile, run


def check(q4, title):
    level = {"jk2": "jk2/pit", "jk3": "jk3/yavin1b"}[title]
    tag = f"credits-{title}-{time.time_ns()}"
    home = title + "sp"
    # SET_CLOSINGCREDITS sets this cvar after level initialization. The first
    # draw consumes it and continues on the campaign clock. A missing credit
    # bank also clears it, so require the document and terminal handoff.
    shot = f"screenshots/{tag}.png"
    steps = ["disconnect", "waitMsec 1800", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
             f"devmap {level}", "waitMsec 2500", "god", "notarget", "com_skipModVideos 0",
             "echo UI7_CREDITS_BEGIN", "cg_endcredits 1", "cg_endcredits", "waitMsec 1800",
             "cg_endcredits", f'screenshot "{shot}"', "wait 5", "timescale 10", "waitMsec 55000",
             "timescale 1", "waitMsec 1800", "ui_jediHome", "openq4_retainedGui report", "echo UI7_CREDITS_END"]
    with preserve_profile():
        path, log = run(q4, 1280, "english", tag, steps, home, False)
    sample = log.partition("UI7_CREDITS_BEGIN")[2].partition("UI7_CREDITS_END")[0]
    if ("Vulkan: created swapchain 1280x720" not in log or f"msec to load {level}" not in log
            or "UI7_CREDITS_END" not in log or "guis/hud/status_credits.rui" not in log
            or re.findall(r'"cg_endcredits" is:"(\d+)"', sample) != ["1", "0"]
            or "Wrote " + shot not in sample or not (PROFILE / "jkx" / shot).is_file()
            or "Missing campaign credits" in sample):
        raise RuntimeError(f"Check staged Vulkan map and first credit draw in {path}")
    starts = re.findall(r"JKX_VIDEO_START name=(\w+)", sample)
    stops = re.findall(r"JKX_VIDEO_STOP name=(\w+) reason=complete", sample)
    print(tag, starts, stops, flush=True)
    expected = ["outcast"] if title == "jk2" else []
    if starts != expected or stops != expected or sample.count("Game Map Shutdown") != 1:
        raise RuntimeError(f"Unexpected {title} credit handoff in {tag}")
    if expected and sample.index("Game Map Shutdown") < sample.index("JKX_VIDEO_STOP"):
        raise RuntimeError(f"Early map shutdown in {tag}")
    returned = sample.split("Game Map Shutdown", 1)[1]
    if f'"ui_jediHome" is:"{home}"' not in returned or f"jedi.rui focus={home}-front-newGame " not in returned:
        raise RuntimeError(f"Expected {home} New Game focus after the credits in {path}")
    print(f"Passed {path}", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--title", choices=("jk2", "jk3"), required=True)
    args = parser.parse_args()
    if not PROFILE.resolve(strict=True).is_relative_to((ROOT / ".tmp").resolve()):
        parser.error("Use an isolated test profile")
    check(args.q4.resolve(strict=True), args.title)
