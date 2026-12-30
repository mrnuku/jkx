# Copyright (C) 2026 JKX
"""Exercise disconnected Classic MP panels through native retained input on Vulkan."""
import argparse
from pathlib import Path
import re
import time

from jkx_encounter_menu import activate, press
from jkx_ui_home_cycle import PROFILE, ROOT, preserve_profile, run


HOMES = ("jk2mp", "jk3mp")


def localized(q4, home, language, interface):
    """Capture Classic and native lists without depending on public servers."""
    label = f"ui7-arena-{home}-{language}-{interface}-{time.time_ns()}"
    commands = ["disconnect", "waitMsec 2000", "sys_lang", "ui_interfaceVariantActive",
                *activate(home + "-front-play"), "waitMsec 850"]
    expected = []
    shots = []

    def observe(page, focus):
        expected.append((page, focus))
        shot = f"screenshots/{label}-{focus}.png"
        shots.append(shot)
        commands.extend(["openq4_retainedGui report", f'screenshot "{shot}"', "wait 6"])

    for action, page, first, switch, legacy in (
            ("play-join", "joingame", "arena-scan", "arena-view", "join_newlist"),
            ("play-create", "createserver", "host-mode", "host-view", "create_start")):
        if action == "play-create":
            # Returning from the browser restores Join before navigating to Create.
            commands.append("openq4_retainedGui report")
            expected.append(("multiplayer", "play-join"))
        else:
            observe("multiplayer", action)
        commands.extend([*activate(action), "waitMsec 800"])
        observe(page, first)
        if action == "play-create" and home == "jk3mp":
            commands.extend([*activate("host-quick"), "waitMsec 650"])
            observe(page, "quick-bot1")
            commands.extend([*press("back"), "waitMsec 650"])
        commands.extend([*activate(switch), "waitMsec 800"])
        observe(page, legacy)
        commands.extend([*press("back"), "waitMsec 800", *press("back"), "waitMsec 800"])
    commands.append("openq4_retainedGui report")
    expected.append(("multiplayer", "play-create"))
    path, log = run(q4, 1280, language, label, commands, home, True, interface=interface)
    observed = re.findall(r"RETAINED_GUI path=guis/menu/(?:touch/)?(\w+)\.rui focus=(\S+)", log)
    if (observed != expected or re.search(r"RETAINED_GUI_OPERATION \S+ failed", log)
            or f'"sys_lang" is:"{language}"' not in log
            or f'"ui_interfaceVariantActive" is:"{interface}"' not in log):
        raise ValueError(f"{path}: expected {expected}, got {observed}")
    for shot in shots:
        if "Wrote " + shot not in log or not (PROFILE / "jkx" / shot).is_file():
            raise ValueError(f"{path}: missing {shot}")
    print(f"Passed {path}", flush=True)


def cycle(q4, home, reduced):
    academy = home == "jk3mp"
    label = f"arena-cycle-{home}-{time.time_ns()}"
    commands = ["disconnect", "waitMsec 2000", "ui_jediHome"]
    expected = []
    shots = []

    def observe(page, focus, shot=None):
        commands.append("openq4_retainedGui report")
        expected.append((page + ".rui", focus))
        if shot:
            path = f"screenshots/{label}-{shot}.png"
            commands.extend([f'screenshot "{path}"', "wait 6"])
            shots.append(path)

    def choose(key):
        commands.extend(activate(key))
        commands.append("waitMsec 650")

    def back():
        commands.extend(press("back"))
        commands.append("waitMsec 700")

    def focus(key):
        commands.extend([f'openq4_retainedGui focus "{key}"', "wait 6"])

    observe("jedi", home + "-front-play")
    choose(home + "-front-play")
    observe("multiplayer", "play-join", "play")
    choose("play-join")
    observe("joingame", "arena-scan", "browser")
    # Neither a populated master list nor a particular server is required.
    # No addresses are submitted and no connection is attempted.
    for key in ("arena-refresh", "arena-empty", "arena-empty", "arena-sort-map"):
        choose(key)
    for opener, entry in (("arena-action1", "favorite-entry"), ("arena-action4", "lookup-entry")):
        choose(opener)
        observe("joingame", entry, entry)
        back()
        observe("joingame", opener)
    choose("arena-view")
    observe("joingame", "join_newlist")
    back()
    observe("joingame", "arena-scan")
    back()
    observe("multiplayer", "play-join")

    choose("play-create")
    observe("createserver", "host-mode", "host")
    choose("host-mode")
    back()
    observe("createserver", "host-mode")
    choose("host-advanced")
    observe("createserver", "advanced-done" if academy else "outcast-done", "advanced")
    back()
    observe("createserver", "host-advanced")
    choose("host-view")
    observe("createserver", "create_start")
    back()
    observe("createserver", "host-view")
    back()
    observe("multiplayer", "play-create")
    if academy:
        choose("play-solo")
        observe("createserver", "solo-mode", "solo")
        back()

    # The demo library can be empty in an isolated profile. Its visible
    # list and Back control must still work without launching playback.
    choose("play-demos")
    commands.append('openq4_retainedGui inspect "play-recordings"')
    focus("play-back")
    observe("multiplayer", "play-back", "demos")
    back()
    commands.append('openq4_retainedGui inspect "play-join"')
    back()
    observe("jedi", home + "-front-play")

    if academy:
        choose(home + "-front-profile")
        observe("multiplayer", "roster-custom", "profile")
        choose("roster-custom")
        observe("multiplayer", "jaden-species")
        choose("jaden-tab0")
        choose("jaden-part1")
        back()
        observe("multiplayer", "roster-custom")
    else:
        choose(home + "-front-settings")
        commands.append("waitMsec 600")
        focus("jk2-setup-profile-page-name")
        observe("settings", "jk2-setup-profile-page-name", "profile")
    back()
    observe("jedi", home + ("-front-profile" if academy else "-front-settings"))
    commands.append("ui_jediHome")
    path, log = run(q4, 1280, "english", label, commands, home, reduced)
    observed = re.findall(r"RETAINED_GUI path=guis/menu/(\S+) focus=(\S+)", log)
    failures = re.findall(r"RETAINED_GUI_OPERATION (\S+) failed", log)
    if failures or observed != expected:
        raise ValueError(f"{path}: failed inputs {failures}, focus {observed}, expected {expected}")
    if ("Vulkan: created swapchain 1280x720" not in log
            or re.findall(r'"ui_jediHome" is:"([^"]+)"', log) != [home, home]):
        raise ValueError(f"{path}: check renderer and selected title")
    for key in ("play-recordings", "play-join"):
        if not re.search(rf"RETAINED_GUI_NODE id={key} .*display=block ", log):
            raise ValueError(f"{path}: expected visible {key}")
    for shot in shots:
        if "Wrote " + shot not in log or not (PROFILE / "jkx" / shot).is_file():
            raise ValueError(f"{path}: missing {shot}")
    print(f"Passed {path} with {len(shots)} captures", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--home", choices=HOMES, action="append")
    parser.add_argument("--reduced", action="store_true")
    parser.add_argument("--localized", metavar="LANGUAGE")
    args = parser.parse_args()
    if not PROFILE.resolve(strict=True).is_relative_to((ROOT / ".tmp").resolve()):
        parser.error("Use an isolated test profile")
    for variant in args.home or HOMES:
        with preserve_profile():
            if args.localized:
                localized(args.q4.resolve(strict=True), variant, args.localized,
                          "desktop" if variant == "jk2mp" else "touch")
            else:
                cycle(args.q4.resolve(strict=True), variant, args.reduced)
