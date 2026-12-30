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


def languages(q4, interface):
    tag = f"ui7lang-{interface}-{time.time_ns()}"
    home = "jk2mp" if interface == "desktop" else "jk3sp"
    report = ["sys_lang", "openq4_retainedGui widget game_language", "openq4_retainedGui report"]
    general = [*activate("touch-tab-general"), "waitMsec 600"] if interface == "touch" else []
    commands = ["disconnect", "waitMsec 1600", *activate(home + "-front-settings"), "waitMsec 1400",
                *activate(home[:3] + "-setup-native"), "waitMsec 1000", *general, *report,
                f'screenshot "screenshots/{tag}-chinese.png"', "wait 4",
                *activate("game_language"), *press("up"), *press("back"), *report]
    for language in ("japanese", "korean"):
        commands.extend([*activate("game_language"), *press("up"), *press("accept"), "waitMsec 1500",
                         *report, f'screenshot "screenshots/{tag}-{language}.png"', "wait 4"])
    with preserve_profile():
        path, log = run(q4, 1280, "chinese", tag, commands, home, True, interface=interface)
    names = re.findall(r'"sys_lang" is:"([^"]+)"', log)
    values = re.findall(r"RETAINED_GUI_WIDGET id=game_language .*?accepted=(\d+) ", log)
    focus = re.findall(r"RETAINED_GUI path=guis/menu/settings/game.rui focus=(\S+)", log)
    if (names != ["chinese", "chinese", "japanese", "korean"] or values != ["14", "14", "13", "12"]
            or focus != ["game_autoreload"] + ["game_language"] * 3
            or re.search(r"RETAINED_GUI_OPERATION \S+ failed", log)):
        raise ValueError(f"{path}: language mismatch {names} {values} {focus}")
    print(f"Passed {path}", flush=True)


def sections(q4, interface, language):
    """Visit each section and check that its controls can actually take focus."""
    touch = interface == "touch"
    home = "jk2sp" if touch else "jk3mp"
    tag = f"ui7sections-{interface}-{language}-{time.time_ns()}"
    # Weapon FOV cannot receive focus while the view weapon is hidden.
    commands = ["disconnect", "waitMsec 1600", "ui_interfaceVariantActive", "sys_lang", "ui_showGun 1",
                *activate(home + "-front-settings"), "waitMsec 1400",
                *activate(home[:3] + "-setup-native"), "waitMsec 1000"]
    expected = []
    for tab, rows in (("general", ("game_autoreload", "game_language")),
                      ("hud", ("game_hudlayout", "game_customcrosshair")),
                      ("viewweapon", ("game_showgun", "game_gunfov")),
                      ("accessibility", ("game_viewkick", "game_subtitles")),
                      ("vr", ("game_vr", "game_vrprofile"))):
        if touch:
            commands.extend(activate("touch-tab-" + tab))
        else:
            commands.append("openq4_retainedGui event tab_" + tab)
        commands.append("waitMsec 450")
        for row in rows if touch else rows[:1]:
            expected.append(row)
            commands.extend([f"openq4_retainedGui focus {row}", "waitMsec 300", "openq4_retainedGui report",
                             f'screenshot "screenshots/{tag}-{row}.png"', "wait 4"])
        if tab == "general":
            opener, initial = "game_storage", "storage_screenshotmode"
            commands.extend([*activate(opener), "waitMsec 500", "openq4_retainedGui report",
                             f'screenshot "screenshots/{tag}-{opener}.png"', "wait 4",
                             *press("back"), "waitMsec 450", "openq4_retainedGui report"])
            expected.extend([initial, opener])
        if touch:
            commands.extend([*press("back"), "waitMsec 450"])
    with preserve_profile():
        path, log = run(q4, 1280, language, tag, commands, home, True, interface=interface)
    focus = re.findall(r"RETAINED_GUI path=guis/menu/settings/game.rui focus=(\S+)", log)
    if (f'"ui_interfaceVariantActive" is:"{interface}"' not in log or f'"sys_lang" is:"{language}"' not in log
            or focus != expected or re.search(r"RETAINED_GUI_OPERATION \S+ failed", log)):
        raise ValueError(f"{path}: unexpected {interface} tabs {focus}")
    print(f"Passed {path}", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--languages", action="store_true")
    group.add_argument("--sections", metavar="LANGUAGE")
    args = parser.parse_args()
    for interface in ("desktop", "touch"):
        if args.sections:
            sections(args.q4.resolve(strict=True), interface, args.sections)
        else:
            (languages if args.languages else check)(args.q4.resolve(strict=True), interface)
