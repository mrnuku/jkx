# Copyright (C) 2026 JKX
"""Run a campaign credit roll through the staged renderer and verify its exit."""
import argparse
from pathlib import Path
import re
import time

from jkx_title_runtime import PROFILE, ROOT, RUNTIME, native_run


def check(q4, title):
    level = {"jk2": "jk2/pit", "jk3": "jk3/yavin1b"}[title]
    tag = f"credits-{title}-{time.time_ns()}"
    cfg = PROFILE / "jkx" / f"{tag}.cfg"
    steps = ["developer 1", "in_mouse 0", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
             "com_showFPS 1", "cg_hudStyle classic", f"devmap {level}", "waitMsec 2000",
             "god", "com_skipModVideos 0", "timescale 10", "echo X6_CREDITS_BEGIN", "cg_endcredits 1",
             "waitMsec 55000", "timescale 1", "echo X6_CREDITS_END", "quit"]
    with cfg.open("x", encoding="ascii") as stream:
        stream.write("\n".join(steps) + "\n")
    try:
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4, PROFILE, ROOT / ".tmp/jkx/runtime-cache", tag,
                         ["+set", "s_noSound", "1", "+exec", cfg.name], 240, visible=True, render_api="vulkan")
    finally:
        cfg.unlink()
    sample = log.split("X6_CREDITS_BEGIN", 1)[1].split("X6_CREDITS_END", 1)[0]
    starts = re.findall(r"JKX_VIDEO_START name=(\w+)", sample)
    stops = re.findall(r"JKX_VIDEO_STOP name=(\w+) reason=complete", sample)
    print(tag, starts, stops, flush=True)
    expected = ["outcast"] if title == "jk2" else []
    if starts != expected or stops != expected or "Game Map Shutdown" not in sample:
        raise RuntimeError(f"Unexpected {title} credit handoff in {tag}")
    if expected and sample.index("Game Map Shutdown") < sample.index("JKX_VIDEO_STOP"):
        raise RuntimeError(f"Early map shutdown in {tag}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--title", choices=("jk2", "jk3"), required=True)
    args = parser.parse_args()
    check(args.q4.resolve(strict=True), args.title)
