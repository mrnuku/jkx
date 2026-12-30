# Copyright (C) 2026 JKX
"""Exercise Classic HUD handoff on the legacy walker in both campaigns."""
import argparse
from pathlib import Path
import re
import time

from jkx_ui_home_cycle import preserve_profile, run


CASES = {
    "jk2": ("pit", "misc_atst_drivable", "216 -1088 262", "312 -1080 195", "312 -1080 542"),
    "jk3": ("yavin1b", "academy_atst_drivable", "100 -4848 530", "296 -4848 456", "296 -4848 880"),
}


def check(q4, title):
    arena, walker, start, ground, roof = CASES[title]
    tag = f"ui7walker{title}{time.time_ns()}"
    print(tag, flush=True)
    cmds = ["disconnect", "waitMsec 1500", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
            "developer 1", "d_world 2", "com_showFPS 1", "com_showLightCount 1", "set con_notifyTime 0",
            f"devmap {title}/{arena}", "waitMsec 10000" if title == "jk3" else "waitMsec 2600",
            "god", "notarget", "cg_crosshairDebug 1", "cg_drawCrosshair 1", "g_showHud 1", "cg_draw2D 1",
            f"setviewpos {start} 0", "waitMsec 400",
            f'spawn {walker} name ride angle 0 origin "{ground}" trace_vehicle 1 neverDormant 1 focusLength_enter 80',
            "waitMsec 900", f"setviewpos {roof} 89 0 0", "waitMsec 1000"]
    for action, phase in (("", "before"), ("160 use", "riding"), ("100 jump", "after")):
        if action:
            cmds.extend(["openq4_testInput " + action, "waitMsec 1000" if phase == "riding" else "waitMsec 3200"])
        cmds.extend(["openq4_viewReport", f'screenshot "screenshots/{tag}-{phase}.png"', "wait 6"])
    with preserve_profile():
        path, log = run(q4, 1280, "english", tag, cmds, title + "sp", False)
    print(path)
    if (re.findall(r"openq4_viewReport: .*? vehicle (\d+)", log) != ["0", "1", "0"]
            or not re.search(r"mount \d+ ride driver player1.*riderAim \d+ ride .*?mount \d+ ride released force=0", log, re.S)
            or "telefragged 'ride'" in log):
        raise ValueError(f"{title} walker did not acquire, aim and release")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--title", choices=CASES)
    args = parser.parse_args()
    for title in [args.title] if args.title else CASES:
        check(args.q4.resolve(strict=True), title)
