# Copyright (C) 2026 JKX
"""Check Classic home credit hotspots and modal dismissal through retained Vulkan input."""
import argparse
from pathlib import Path
import re
import time

from jkx_ui_home_cycle import HOMES, PROFILE, ROOT, preserve_profile, run


def credits(q4, reduced):
    label = f"credits-{time.time_ns()}"
    commands = ["disconnect", "waitMsec 2000", "ui_aspectCorrection 1"]
    expected = []

    def report(key):
        commands.append("openq4_retainedGui report")
        expected.append(key)

    def press(key, delay=450):
        commands.extend([f"openq4_retainedGui menu {key} 1", "wait 2",
                         f"openq4_retainedGui menu {key} 0", f"waitMsec {delay}"])

    def click(x, y):
        # CursorTransform already centres the 640x480 pointer canvas when
        # aspect correction is enabled. Submit the retail coordinates once.
        commands.extend([f"openq4_retainedGui pointer {x} {y}",
                         "wait 5", "openq4_retainedGui click", "waitMsec 500"])

    for i, home in enumerate(HOMES[:-1]):
        first = home + "-front-" + ("play" if home.endswith("mp") else "newGame")
        commands.append("ui_jediHome")
        report(first)
        # The SP Academy projector is scenery. Only the MP menu gives it
        # a credits action. Outcast uses two different emblem hit boxes.
        click(*{"jk2sp": (77, 314), "jk2mp": (76, 291)}.get(home, (328, 272)))
        if home != "jk3sp":
            report(home + "-authors-back")
            commands.extend(['openq4_retainedGui inspect "credits-window"', "wait 3"])
            if home == "jk2mp":
                click(320, 456)
            else:
                press("back" if home == "jk2sp" else "accept")
        report(first)
        if i < 3:
            button = "mode" if i == 1 else "title"
            commands.extend([f'openq4_retainedGui focus "{home}-front-{button}"', "wait 4"])
            press("accept", 1300)

    path, log = run(q4, 1280, "english", label, commands, HOMES[0], reduced)
    homes = re.findall(r'"ui_jediHome" is:"([^"]+)"', log)
    focus = re.findall(r"RETAINED_GUI path=guis/menu/jedi\.rui focus=(\S+)", log)
    panels = re.findall(r"RETAINED_GUI_NODE id=credits-window bounds=([^ ]+)", log)
    sizes = re.findall(r"Vulkan: created swapchain (\d+)x(\d+)", log)
    if (tuple(homes) != HOMES[:-1] or focus != expected or len(panels) != 3
            or any(min(map(float, rect.split(",")[2:])) <= 0 for rect in panels)
            or not sizes or sizes[-1] != ("1280", "720") or re.search(r"RETAINED_GUI_OPERATION \S+ failed", log)):
        raise ValueError(f"{path}: unexpected homes {homes}, focus {focus}, credit panels {panels}, drawables {sizes}")
    print(f"Passed {label}, reduced motion {reduced}, panels {panels}", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--reduced", action="store_true")
    args = parser.parse_args()
    if not PROFILE.resolve(strict=True).is_relative_to((ROOT / ".tmp").resolve()):
        parser.error("Use an isolated test profile")
    with preserve_profile():
        credits(args.q4.resolve(strict=True), args.reduced)
