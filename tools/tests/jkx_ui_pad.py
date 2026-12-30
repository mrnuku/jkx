# Copyright (C) 2026 JKX
"""Exercise SDL's process-local pad through the retained Classic menu adapter."""
import argparse
from pathlib import Path
import re
import time

from jkx_ui_home_cycle import HOMES, preserve_profile, run

REPORT = "openq4_retainedGui report"


def check(q4, home):
    tag = f"ui7pad-{home}-{time.time_ns()}"
    setup = home[:3] + "-setup-"
    quality = setup + "video1-quality"
    front = home + "-front-settings"
    print(tag, flush=True)
    commands = ["disconnect", "waitMsec 1600", "virtualController attach xbox", "waitMsec 600",
                "virtualController report", REPORT]

    def button(name):
        commands.extend([f"virtualController button 0 {name} 1", "waitMsec 100",
                         f"virtualController button 0 {name} 0", "waitMsec 400", REPORT])

    def focus(name):
        commands.extend([f'openq4_retainedGui focus "{name}"', "wait 4"])

    # A virtual pad alone must not grant an unfocused menu input.
    button("east")
    commands.extend(["virtualController menu 0 1", "waitMsec 220"])
    button("east")
    button("east")
    focus(front)
    button("south")
    commands.extend(["waitMsec 1100", f'screenshot "screenshots/{tag}-setup.png"', "wait 4"])
    focus(setup + "video")
    button("south")
    focus(quality)
    for name in ("south", "dpdown", "east"):
        button(name)
        commands.append(f'openq4_retainedGui widget "{quality}"')
    focus(setup + "game")
    button("south")
    commands.extend(["waitMsec 500", f'screenshot "screenshots/{tag}-options.png"', "wait 4"])
    button("east")
    commands.extend(["waitMsec 1000", REPORT, "virtualController menu 0 0", "waitMsec 220"])
    button("east")
    commands.extend(["virtualController report", "virtualController detach 0", "waitMsec 500"])
    with preserve_profile():
        path, log = run(q4, 960, "french", tag, commands, home, True, virtual_pad=True)
    verify(home, log)
    print(path, flush=True)


def verify(home, log):
    setup = home[:3] + "-setup-"
    quality = setup + "video1-quality"
    front = home + "-front-settings"
    initial = home + ("-front-play" if home.endswith("mp") else "-front-newGame")
    default = setup + ("player" if home == "jk2mp" else "video")
    focus_ids = re.findall(r"RETAINED_GUI path=\S+ focus=(\S+)", log)
    popups = re.findall(rf"RETAINED_GUI_WIDGET id={quality} .*?popup=(\d)", log)
    expected = [initial, initial, home + "-quit-stay", initial, default, setup + "video",
                quality, quality, quality, setup + "game", front, front, front]
    if ("Vulkan: created swapchain 960x720" not in log or "VIRTUAL_CONTROLLER detached slot=0" not in log
            or re.findall(r"VIRTUAL_CONTROLLER menu=(\d)", log) != ["1", "0"]
            or re.search(r"RETAINED_GUI_OPERATION \S+ failed", log)
            or focus_ids != expected or popups != ["1", "1", "0"]):
        raise ValueError(f"{home}: unexpected SDL menu route {focus_ids}, popup {popups}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--home", choices=HOMES[:-1], action="append")
    parser.add_argument("--q4", type=Path, required=True)
    args = parser.parse_args()
    for home in args.home or HOMES[:-1]:
        check(args.q4.resolve(strict=True), home)
