# Copyright (C) 2026 JKX
"""Exercise both SP campaigns through retained Vulkan input without OS interaction."""
import argparse
from pathlib import Path
import re
import time

from jkx_encounter_menu import activate, press
from jkx_ui_home_cycle import PROFILE, ROOT, preserve_profile, run
from jkx_ui_settings_cycle import MAPS, REPORT


def verify(path, log, shots):
    from PIL import Image

    failed = re.findall(r"RETAINED_GUI_OPERATION (\S+) failed", log)
    if failed or "Vulkan: created swapchain 1280x720" not in log:
        raise ValueError(f"{path}: check Vulkan and retained inputs {failed}")
    for shot in shots:
        filename = PROFILE / "jkx" / shot
        if "Wrote " + shot not in log:
            raise ValueError(f"{path}: missing {filename}")
        with Image.open(filename) as image:
            # A stale preview used to black out the entire page after changing heads.
            if sum(image.convert("L").histogram()[32:]) < image.width * image.height // 50:
                raise ValueError(f"{path}: dark or empty frame {filename}")
    return re.findall(r"RETAINED_GUI path=guis/menu/(\S+) focus=(\S+)", log)


def campaign(q4, home, language="english"):
    title = home[:3]
    label = f"campaign-{home}-{language}-{time.time_ns()}"
    shots = []

    def capture(stage):
        shot = f"screenshots/{label}-{stage}.png"
        shots.append(shot)
        return [f'screenshot "{shot}"', "wait 6"]

    commands = ["disconnect", "waitMsec 2000", "sys_lang", *activate(home + "-front-newGame"),
                "waitMsec 1800", *activate(title + "-rank3"), "g_skill", "handicap", *capture("rank"),
                *activate(title + "-modifiers"), "waitMsec 500", REPORT, *capture("modifiers"),
                *activate("encounters-density"), 'openq4_retainedGui widget "encounters-density"',
                *press("down"), *press("back"), *press("back"), "waitMsec 500", REPORT]
    expected = ["encounters-density", title + "-modifiers"]
    if title == "jk3":
        commands += [*activate("jk3-start"), "waitMsec 800", REPORT, *activate("jaden-tab0"),
                     "waitMsec 750", *activate("jaden-part0"), *capture("head0"),
                     *activate("jaden-part1"), "waitMsec 1600", *capture("head1"),
                     *activate("jaden-next"), "waitMsec 850", REPORT, *activate("weapon-cycle"),
                     *activate("weapon-purple"), "waitMsec 700", *capture("saber"),
                     *press("back"), "waitMsec 700", REPORT, "g_saber_color",
                     *press("back"), "waitMsec 700", REPORT, "g_skill"]
        expected += ["jaden-species", "weapon-cycle", "jaden-species", "jk3-rank1"]
    commands += [*press("back"), "waitMsec 1000", REPORT]
    path, log = run(q4, 1280, language, label, commands, home, False)
    focus = verify(path, log, shots)
    if (f'"sys_lang" is:"{language}"' not in log
            or focus != [("singleplayer.rui", row) for row in expected] + [("jedi.rui", home + "-front-newGame")]
            or not re.search(r"RETAINED_GUI_WIDGET id=encounters-density .*?popup=1\b", log)
            or re.findall(r'"g_skill" is:"([^"]+)"', log) != (["3", "1"] if title == "jk3" else ["3"])
            or '"handicap" is:"50"' not in log
            or (title == "jk3" and '"g_saber_color" is:"purple"' not in log.lower())):
        raise ValueError(f"{path}: inspect campaign rank, modifiers and creation focus {focus}")
    print(f"Passed {path}", flush=True)


def browser(q4, home, language, touch):
    """Check localized captions without creating or changing any saves."""
    interface = "touch" if touch else "desktop"
    label = f"browser-{home}-{language}-{interface}-{time.time_ns()}"
    shot = f"screenshots/{label}.png"
    commands = ["disconnect", "waitMsec 2000", "sys_lang", "ui_interfaceVariantActive",
                *activate(home + "-front-loadGame"), "waitMsec 1500", REPORT,
                f'screenshot "{shot}"', "wait 6", *press("back"), "waitMsec 1300", REPORT]
    path, log = run(q4, 1280, language, label, commands, home, touch, interface=interface)
    focus = verify(path, log, [shot])
    if (f'"sys_lang" is:"{language}"' not in log or f'"ui_interfaceVariantActive" is:"{interface}"' not in log
            or len(focus) != 2 or focus[0][0] != "loadgame.rui" or focus[1] != ("jedi.rui", home + "-front-loadGame")):
        raise ValueError(f"{path}: inspect localized browser {focus}")
    print(f"Passed {path}", flush=True)


def storage(q4, home):
    label = f"storage-{home}-{time.time_ns()}"
    slot = "ui" + str(time.time_ns())
    shots = [f"screenshots/{label}-{page}.png" for page in ("save", "load", "overwrite", "classic-overwrite", "browser")]
    commands = ["disconnect", "waitMsec 2000", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
                "devmap " + MAPS[home], "waitMsec 3000", "god", "notarget", "getviewpos",
                "saveGame " + slot, "waitMsec 1400", "classicControls pause", "wait 8", "ui_classicControls",
                "classicControls close", "wait 6", "ui_classicControls"]
    for page, shot in zip(("save", "load"), shots[:2], strict=True):
        commands += ["classicControls " + page, "waitMsec 600", "ui_classicControls",
                     f'screenshot "{shot}"', "wait 6"]
        if page == "save":
            # Academy starts on the description field, Outcast on the list.
            # Select the first entry, then move from Save past Delete to Replace.
            commands.append("d_world 2")
            if home == "jk3sp":
                commands += ["classicControls tab", "wait 4"]
            for key in ("enter", "tab", "tab", "enter"):
                commands += [f"classicControls {key}", "wait 4"]
            commands += ["d_world 0", "waitMsec 350", f'screenshot "{shots[3]}"', "wait 6",
                         "classicControls close", "wait 6", "ui_classicControls"]
        commands += ["classicControls close", "wait 6", "ui_classicControls"]
    # Exercise the separate session save page's name-based confirmation too.
    commands += ["classicStorage save", "waitMsec 1800", "openq4_retainedGui focus \"save-name\"",
                 "openq4_retainedGui number begin \"save-name\"", "wait 4",
                 f"openq4_retainedGui number replace \"save-name\" {slot}", "wait 4",
                 "openq4_retainedGui number commit \"save-name\"", "waitMsec 1000", REPORT,
                 f'screenshot "{shots[2]}"', "wait 6", *press("back"), "waitMsec 700", REPORT,
                 *activate("save_back"), "waitMsec 1300", *activate("nav_resume"), "waitMsec 900",
                 "disconnect", "waitMsec 1800", *activate(home + "-front-loadGame"), "waitMsec 1500",
                 'openq4_retainedGui focus "jk-slot-0"', 'openq4_retainedGui event "onFirstClick::jk-slot-0"',
                 "waitMsec 600", REPORT, f'screenshot "{shots[4]}"', "wait 6",
                 *activate(home[:3] + "-load-save"), "waitMsec 2200", "getviewpos"]
    with preserve_profile((slot,)):
        path, log = run(q4, 1280, "english", label, commands, home, False)
        focus = verify(path, log, shots)
        if (re.findall(r'"ui_classicControls" is:"([^"]+)"', log) != ["-1", "0", "-1", "-1", "0", "-1", "0"]
                or log.count("Classic storage: confirm overwrite") != 1
                or "Classic storage: confirm delete" in log
                or len(focus) != 3 or focus[2] != ("loadgame.rui", "jk-slot-0")
                or focus[0] != ("savegame.rui", "overwriteModal_no")
                or focus[1][0] != "savegame.rui" or focus[1][1].startswith("overwriteModal")
                or "Init SaveGame" not in log or f"msec to load {MAPS[home]}" not in log):
            raise ValueError(f"{path}: check pause input, overwrite cancellation and restore {focus}")
    print(f"Passed {path}", flush=True)


def retry(q4, home):
    label = f"retry-{home}-{time.time_ns()}"
    shot = f"screenshots/{label}.png"
    commands = ["disconnect", "waitMsec 2000", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
                "devmap " + MAPS[home], "waitMsec 3000", "g_showHud 1", "cg_draw2D 1", "notarget", "getviewpos",
                "damage player1 300 damage_force_lightning cranium", "waitMsec 5400", "testMission player1",
                f'screenshot "{shot}"', "wait 6", "ui_campaignMenu", "echo RETRY_INPUT"]
    if home == "jk2sp":
        commands += ["openq4_testInput 200 attack", "waitMsec 400", "openq4_testInput 0"]
    else:
        commands += ["campaignMenuKey tab", "wait 6", "campaignMenuKey up", "wait 6", "campaignMenuKey enter"]
    commands += ["waitMsec 3000", "getviewpos"]
    path, log = run(q4, 1280, "english", label, commands, home, False)
    verify(path, log, [shot])
    before, marker, after = log.partition("RETRY_INPUT")
    load = "msec to load " + MAPS[home]
    if (not marker or before.count(load) != 1 or after.count(load) != 1
            or "RETAINED_GUI_LOADED guis/hud/mission_failed.rui" not in before):
        raise ValueError(f"{path}: expected a single restart of {MAPS[home]} on input")
    print(f"Passed {path}", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--home", choices=MAPS, action="append")
    parser.add_argument("--source", choices=("home", "pause", "retry", "browser"), default="home")
    parser.add_argument("--language", default="english")
    parser.add_argument("--touch", action="store_true")
    args = parser.parse_args()
    if args.touch and args.source != "browser":
        parser.error("--touch selects the reduced-motion browser")
    if args.language != "english" and args.source not in ("home", "browser"):
        parser.error("--language requires the home or browser route")
    if not PROFILE.resolve(strict=True).is_relative_to((ROOT / ".tmp").resolve()):
        parser.error("Use an isolated test profile")
    for variant in args.home or MAPS:
        if args.source == "pause":
            storage(args.q4.resolve(strict=True), variant)
        else:
            with preserve_profile():
                q4 = args.q4.resolve(strict=True)
                if args.source == "retry":
                    retry(q4, variant)
                elif args.source == "browser":
                    browser(q4, variant, args.language, args.touch)
                else:
                    campaign(q4, variant, args.language)
