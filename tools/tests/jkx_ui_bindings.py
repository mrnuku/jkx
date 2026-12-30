# Copyright (C) 2026 JKX
"""Exercise Classic controls and device handoff without operating the desktop."""
import argparse
from pathlib import Path
import re
import time

from jkx_ui_settings_cycle import HOMES, PROFILE, REPORT, ROOT, activate, press, preserve_profile, run


def check(q4, home, touch, spanish, language=None):
    interface = "touch" if touch else "desktop"
    width, language = (960, "spanish") if spanish else (1280, language or "english")
    label = f"bindings-{home}-{interface}-{language}-{time.time_ns()}"
    print(label, flush=True)
    tag = home[2] + ("mp" if home.endswith("mp") else "")
    front = home + "-front-controls"
    first = ("jk-bind-30-" if home.startswith("jk2") else "jk-bind-0-") + tag
    devices = f"jk{tag[0]}-bindings-devices{tag[1:]}"
    tab = home[:3] + "-bindings-" + ("arena-" if home.endswith("mp") else "")
    row = "jk-bind-0-" + tag
    commands = ["disconnect", "waitMsec 2000", "bind F10 _back", "sys_lang", *activate(front), "waitMsec 1300", REPORT,
                *activate(devices), "waitMsec 500", REPORT,
                f'screenshot "screenshots/{label}-devices.png"', "wait 6", *press("back"), "waitMsec 500", REPORT]
    shots = ["devices", "capture", "bound"]
    if language != "english":
        for group in range(1, 8):
            if group == 4 and home.startswith("jk3"):
                continue  # Academy has no separate Inventory group.
            shots.append(f"group{group}")
            commands += [*activate(tab + str(group)), "waitMsec 500",
                         f'screenshot "screenshots/{label}-group{group}.png"', "wait 6"]
    commands += [*activate(tab + "0"), REPORT, *activate(row), "waitMsec 350",
                f'screenshot "screenshots/{label}-capture.png"', "wait 6", "testControlsKey ESCAPE", "bind F10",
                *activate(row), "testControlsKey JOY7", "bind F10",
                *activate(row), "testControlsKey F10", "bind F10", "wait 6",
                *press("back"), "waitMsec 1200", REPORT, *activate(front), "waitMsec 1200", REPORT,
                *activate(tab + "0"), "waitMsec 500", REPORT, "bind F10",
                f'screenshot "screenshots/{label}-bound.png"', "wait 6",
                "testControlsKey DEL", "bind F10", *press("back"), "waitMsec 1200", REPORT]
    with preserve_profile():
        path, log = run(q4, width, language, label, commands, home, touch, interface=interface)
    focus = re.findall(r"RETAINED_GUI path=guis/menu/(\S+) focus=(\S+)", log)
    # Focus reports retain the logical document name even when a touch
    # override supplies the actual markup. Check the loaded file separately.
    controls = "settings/controls.rui"
    loaded = "touch/controls.rui" if touch else controls
    if (f'"sys_lang" is:"{language}"' not in log or f"Vulkan: created swapchain {width}x720" not in log
            or re.search(r"RETAINED_GUI_OPERATION \S+ failed", log)
            or f"RETAINED_GUI_LOADED guis/menu/{loaded}" not in log
            or focus != [("jedi.rui" if key == front else controls, key)
                         for key in (first, "tab-mouse", devices, row, front, first, row, front)]):
        raise ValueError(f"{path} unexpected controls navigation {focus}")
    # Raven consumes the replacement key immediately. Cancel while waiting,
    # then submit an already-bound key, reopen Controls and clear its row.
    events = re.findall(r'^(?:testControlsKey [^\r\n]+|"F10" [^\r\n]+)', log, re.M)
    if events != ["testControlsKey ESCAPE taken=1", '"F10" = "_back"',
                  "testControlsKey JOY7 taken=1", '"F10" = "_back"',
                  "testControlsKey F10 taken=1", '"F10" = "_forward"', '"F10" = "_forward"',
                  "testControlsKey DEL taken=1", '"F10" is not bound']:
        raise ValueError(f"{path} unexpected key sequence {events}")
    for phase in shots:
        shot = f"screenshots/{label}-{phase}.png"
        if "Wrote " + shot not in log or not (PROFILE / "jkx" / shot).is_file():
            raise ValueError(f"Missing {shot}")
    print(f"Passed {path}", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--home", choices=HOMES, action="append")
    parser.add_argument("--touch", action="store_true", help="Exercise touch layout with reduced motion")
    locales = parser.add_mutually_exclusive_group()
    locales.add_argument("--spanish", action="store_true", help="Capture every Spanish group at 4:3")
    locales.add_argument("--language", help="Capture localized groups at 16:9")
    args = parser.parse_args()
    if not PROFILE.resolve(strict=True).is_relative_to((ROOT / ".tmp").resolve()):
        parser.error("Use an isolated test profile")
    for home in args.home or dict.fromkeys(HOMES):
        check(args.q4.resolve(strict=True), home, args.touch, args.spanish, args.language)
