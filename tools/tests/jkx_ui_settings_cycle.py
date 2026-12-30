# Copyright (C) 2026 JKX
"""Exercise Classic setup and the native display rollback through staged Vulkan input."""
import argparse
from pathlib import Path
import re
import time

from jkx_encounter_menu import activate, press
from jkx_ui_home_cycle import HOMES, PROFILE, ROOT, preserve_profile, run


MAPS = {"jk2sp": "jk2/pit", "jk3sp": "jk3/yavin1b"}
REPORT = "openq4_retainedGui report"


def localized(q4, home, language, touch):
    """Inspect every native display tab without applying a device change."""
    interface = "touch" if touch else "desktop"
    label = f"display-{home}-{language}-{interface}-{time.time_ns()}"
    setup = home[:3] + "-setup-"
    commands = ["disconnect", "waitMsec 2000", "sys_lang", "ui_interfaceVariantActive",
                *activate(home + "-front-settings"), "waitMsec 1400", *activate(setup + "video"),
                "waitMsec 450"]
    panels = ("more", "driver-open", "audio")
    for panel in panels:
        commands += [*activate(setup + panel), "waitMsec 500", f'screenshot "screenshots/{label}-{panel}.png"', "wait 6"]
        if panel == "driver-open":
            commands += [*activate(setup + "driver-done"), "waitMsec 400"]
    commands += [*activate(setup + "video"), "waitMsec 450", *activate(setup + "display"), "waitMsec 1500"]
    tabs = ("graphics", "screen", "image", "effects", "experimental")
    for tab in tabs:
        commands.extend(activate("touch-tab-" + tab) if touch else ["openq4_retainedGui event tab_" + tab])
        commands += ["waitMsec 600", REPORT, f'screenshot "screenshots/{label}-{tab}.png"', "wait 6"]
        if touch:
            commands += [*press("back"), "waitMsec 400"]
    path, log = run(q4, 1280, language, label, commands, home, touch, interface=interface)
    focus = re.findall(r"RETAINED_GUI path=guis/menu/settings/system.rui focus=(\S+)", log)
    if (f'"sys_lang" is:"{language}"' not in log or f'"ui_interfaceVariantActive" is:"{interface}"' not in log
            or "Vulkan: created swapchain 1280x720" not in log or re.search(r"RETAINED_GUI_OPERATION \S+ failed", log)
            or len(focus) != len(tabs) or focus[0] != "settings_preset"
            or focus[1] not in ("settings_display_device", "settings_multiscreen", "settings_window_mode")
            or focus[2:] != ["settings_brightness", "settings_shadows", "settings_volumetrics"]):
        raise ValueError(f"{path}: unexpected display tabs {focus}")
    for tab in panels + tabs:
        shot = f"screenshots/{label}-{tab}.png"
        if "Wrote " + shot not in log or not (PROFILE / "jkx" / shot).is_file():
            raise ValueError(f"Missing {shot}")
    print(f"Passed {path}", flush=True)


def cycle(q4, home, source):
    label = f"settings-{home}-{source}-{time.time_ns()}"
    setup = home[:3] + "-setup-"
    video = setup + "video1-"
    pause = source.startswith("pause")
    commands = ["disconnect", "waitMsec 2000", "r_wind 0"]
    if pause:
        commands += ["com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
                     "devmap " + MAPS[home], "waitMsec 2500", "god", "notarget", "getviewpos"]

    def open_setup():
        if pause:
            commands.append("classicControls setup")
        else:
            commands.extend(activate(home + "-front-settings"))
        commands.append("waitMsec 1400")
        # Outcast MP starts on the player profile.
        commands.extend(activate(setup + "video"))
        commands.append("waitMsec 450")

    open_setup()
    commands += [f'screenshot "screenshots/{label}.png"', "wait 5"]
    if source.endswith("display"):
        # VSync is a live edit. Resize the hidden window to exercise the
        # actual confirmation timer without switching displays or APIs.
        commands += [*activate(setup + "display"), "waitMsec 1500", REPORT,
                     "openq4_retainedGui event tab_screen", "wait 6", "r_windowWidth",
                     'openq4_retainedGui focus "settings_window_width"', "wait 5",
                     'openq4_retainedGui inspect "settings_window_width"', "r_fullscreen", "r_borderless",
                     'openq4_retainedGui number begin "settings_window_width"', "wait 3",
                     "openq4_retainedGui number replace settings_window_width 1024", "wait 3",
                     "openq4_retainedGui number commit settings_window_width", "wait 6",
                     *activate("settings_apply"), "waitMsec 1500", REPORT, "r_windowWidth",
                     *press("accept"), "waitMsec 1600", REPORT, "r_windowWidth"]
    else:
        language = setup + ("arena-options-51" if home.endswith("mp") else "options-51")
        commands += [*activate(setup + "more"), *activate(setup + "driver-open"),
                     *activate(setup + "driver-done"), *activate(setup + "audio"),
                     f'openq4_retainedGui focus "{setup}mix-volume"', "wait 4",
                     *activate(setup + "game"), *activate(language),
                     f'openq4_retainedGui widget "{language}"', *press("back"),
                     *activate(setup + "mods"), *activate(setup + "video")]
        # Cancel a moved combobox cursor. Then deny Apply, leave the page
        # with a dirty draft and explicitly discard before editing again.
        commands += [*activate(video + "quality"), f'openq4_retainedGui widget "{video}quality"',
                     *press("down"), *press("back"), REPORT,
                     *activate(video + "wind"), *activate(video + "apply"), REPORT, "r_wind",
                     *press("back"), "r_wind", *press("back"), REPORT, *press("accept"),
                     "waitMsec 1400", "r_wind"]
        commands.append("ui_classicControls" if pause else REPORT)
        open_setup()
        commands += [*activate(video + "wind"), *activate(video + "apply"), REPORT,
                     *activate(video + "yes"), "waitMsec 1400", "r_wind"]
        commands.append("ui_classicControls" if pause else REPORT)

    path, log = run(q4, 1280, "english", label, commands, home, False)
    failures = re.findall(r"RETAINED_GUI_OPERATION (\S+) failed", log)
    focus = re.findall(r"RETAINED_GUI path=guis/menu/(\S+) focus=(\S+)", log)
    if failures or "Vulkan: created swapchain 1280x720" not in log:
        raise ValueError(f"{path}: check Vulkan and retained inputs {failures}, focus {focus}")
    if pause and "msec to load " + MAPS[home] not in log:
        raise ValueError(f"{path}: missing pause host {MAPS[home]}")
    if source.endswith("display"):
        widths = re.findall(r'"r_windowWidth" is:"([^"]+)"', log)
        if (len(widths) != 3 or widths[1] != "1024" or widths[0] != widths[2]
                or ("settings/system.rui", "settings_revert") not in focus
                or log.count("Vulkan: created swapchain") < 3 or recovery_pending()):
            raise ValueError(f"{path}: display rollback {widths}, focus {focus}")
    else:
        if pause and re.findall(r'"ui_classicControls" is:"([^"]+)"', log) != ["-1", "-1"]:
            raise ValueError(f"{path}: pause did not reclaim input")
        warning = home[:3] + "-warning-" + ("arena-" if home.endswith("mp") else "") + "discard"
        checks = [video + "quality", video + "no", warning, video + "no"]
        observed = [key for gui, key in focus if gui == "settings.rui"]
        winds = re.findall(r'"r_wind" is:"([^"]+)"', log)
        if (observed != checks or winds != ["0", "0", "0", "1"]
                or not re.search(rf"RETAINED_GUI_WIDGET id={language} .*?popup=1\b", log)
                or not re.search(rf"RETAINED_GUI_WIDGET id={video}quality .*?popup=1\b", log)
                or (not pause and sum(gui == "jedi.rui" for gui, _ in focus) != 2)):
            raise ValueError(f"{path}: wind {winds}, focus {focus}")
    print(f"Passed {path}", flush=True)


def recovery_pending():
    return any((PROFILE / game / "ui-settings-recovery.dat").exists() for game in ("baseoq4", "jkx"))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--home", choices=HOMES[:-1], action="append")
    parser.add_argument("--source", choices=("home", "pause", "display", "pause-display"), default="home")
    parser.add_argument("--language", help="Inspect localized display tabs from the home screen")
    parser.add_argument("--touch", action="store_true")
    args = parser.parse_args()
    if (args.touch and not args.language) or (args.language and args.source != "home"):
        parser.error("Use --language with the home route for localized desktop or touch checks")
    if not PROFILE.resolve(strict=True).is_relative_to((ROOT / ".tmp").resolve()) or recovery_pending():
        parser.error("Use an isolated test profile without pending display recovery")
    homes = args.home or (MAPS if args.source.startswith("pause") else HOMES[:-1])
    for variant in homes:
        if args.source.startswith("pause") and variant not in MAPS:
            parser.error("Pause requires a staged single-player map")
        with preserve_profile():
            if args.language:
                localized(args.q4.resolve(strict=True), variant, args.language, args.touch)
            else:
                cycle(args.q4.resolve(strict=True), variant, args.source)
