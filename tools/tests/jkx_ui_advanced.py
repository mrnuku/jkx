# Copyright (C) 2026 JKX
"""Follow the Advanced Options action from each title and mode."""
import argparse
from pathlib import Path
import re
import time

from jkx_encounter_menu import activate, press
from jkx_ui_home_cycle import HOMES, preserve_profile, run


def check(q4, interface):
    tag = f"ui7advanced-{interface}-{time.time_ns()}"
    report = "openq4_retainedGui report"
    commands = ["disconnect", "waitMsec 1600", "ui_interfaceVariantActive"]
    for i, home in enumerate(HOMES[:-1]):
        if i:
            switch = "mode" if i == 2 else "title"
            commands.extend([*activate(HOMES[i-1] + "-front-" + switch), "waitMsec 1400"])
        commands.extend([*activate(home + "-front-settings"), "waitMsec 1400",
                         *activate(home[:3] + "-setup-native"), "waitMsec 1000", report,
                         f'screenshot "screenshots/{tag}-{home}.png"', "wait 4",
                         *press("back"), "waitMsec 900", report,
                         *press("back"), "waitMsec 1400", report])
    with preserve_profile():
        path, log = run(q4, 1280, "english", tag, commands, HOMES[0], True, interface=interface)
    focus = re.findall(r"RETAINED_GUI path=guis/menu/(\S+) focus=(\S+)", log)
    first = "touch-tab-general" if interface == "touch" else "game_autoreload"
    expected = []
    for home in HOMES[:-1]:
        expected.extend([("settings/game.rui", first), ("settings.rui", home[:3] + "-setup-native"),
                         ("jedi.rui", home + "-front-settings")])
    if (f'"ui_interfaceVariantActive" is:"{interface}"' not in log or focus != expected
            or re.search(r"RETAINED_GUI_OPERATION \S+ failed", log)):
        raise ValueError(f"{path}: unexpected {interface} Advanced route {focus}")
    print(f"Passed {path}", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    args = parser.parse_args()
    for interface in ("desktop", "touch"):
        check(args.q4.resolve(strict=True), interface)
