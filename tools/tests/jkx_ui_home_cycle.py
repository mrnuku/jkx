# Copyright (C) 2026 JKX
"""Exercise the combined installation's four disconnected homes without OS input."""
import argparse
from pathlib import Path
import re
import struct
import time

from jkx_classic_runtime import PROFILE, ROOT, RUNTIME, native_run, preserve_profile


HOMES = ("jk2sp", "jk3sp", "jk3mp", "jk2mp", "jk2sp")


def run(q4, width, language, label, commands, home, reduced, *, height=720, interface="desktop",
        trace_startup=False, virtual_pad=False):
    game = PROFILE / "jkx"
    config = game / "configs" / (label + ".cfg")
    config.parent.mkdir(parents=True, exist_ok=True)
    settings = {
        "r_screen": 1, "r_mode": -1, "r_windowWidth": width, "r_windowHeight": height,
        "r_customWidth": width, "r_customHeight": height, "r_fullscreenDesktop": 0,
        "r_borderless": 0, "r_borderlessDefaultMigrated": 1,
        "r_multiSamples": 0, "in_mouse": 0, "in_joystick": 0, "s_noSound": 1,
        "ui_retained": 1, "ui_interfaceVariant": interface, "cg_hudStyle": "classic", "ui_jediHome": home,
        "ui_retainedReducedMotion": int(reduced),
        "com_showFPS": 0, "com_showLightCount": 0, "developer": 0, "sys_lang": language,
        "fs_screenshotPath": "savepath", "r_screenshotCopyClipboard": 0,
    }
    if trace_startup:
        settings["ui_retainedTrace"] = 1
    if virtual_pad:
        settings.update(in_joystick=1, sv_cheats=1, developer=1)
    options = [token for key, value in settings.items() for token in ("+set", key, str(value))]
    commands.append("quit")
    with config.open("x", encoding="ascii") as stream:
        stream.write("\n".join(commands) + "\n")
    try:
        native_run(RUNTIME / "jkx.exe", RUNTIME, q4, PROFILE, ROOT / ".tmp/jkx/runtime-cache",
                   label, options + ["+exec", "configs/" + config.name], 180,
                   visible=False, render_api="vulkan", script_quits=True)
    finally:
        config.unlink()
    path = game / "logs" / (label + ".log")
    log = path.read_text(encoding="utf-8", errors="replace")
    return path, log


def disconnect(q4):
    label = f"home-disconnect-{time.time_ns()}"
    commands = ["disconnect", "waitMsec 2000", "ui_jediHome", "com_skipLoadingContinue 1",
                "devmap jk2/pit", "waitMsec 1200", "getviewpos", "disconnect", "waitMsec 1800",
                "ui_jediHome", "openq4_retainedGui report"]
    path, log = run(q4, 1280, "english", label, commands, "jk3sp", False)
    homes = re.findall(r'"ui_jediHome" is:"([^"]+)"', log)
    if (homes != ["jk3sp", "jk2sp"] or "jedi.rui focus=jk2sp-front-newGame " not in log
            or "msec to load jk2/pit" not in log):
        raise ValueError(f"{path}: unexpected disconnect {homes}")
    print(f"Passed {label}", flush=True)


def arena(q4, home, reduced):
    label = f"arena-{home}-{time.time_ns()}"
    commands = ["disconnect", "waitMsec 2000", "openq4_retainedGui report"]

    def press(key, delay):
        commands.extend([f"openq4_retainedGui menu {key} 1", "wait 2",
                         f"openq4_retainedGui menu {key} 0", delay, "openq4_retainedGui report"])

    press("accept", "waitMsec 800")
    press("accept", "waitMsec 615")
    press("back", "waitMsec 800")
    commands.extend(['openq4_retainedGui focus "play-create"', "wait 4", "openq4_retainedGui report"])
    press("accept", "waitMsec 800")
    path, log = run(q4, 1280, "english", label, commands, home, reduced)
    focus = re.findall(r"RETAINED_GUI path=guis/menu/(\S+) focus=(\S+)", log)
    expected = [("jedi.rui", home + "-front-play"), ("multiplayer.rui", "play-join"),
                ("joingame.rui", "arena-scan"), ("multiplayer.rui", "play-join"),
                ("multiplayer.rui", "play-create"), ("createserver.rui", "host-mode")]
    if focus != expected or re.search(r"RETAINED_GUI_OPERATION \S+ failed", log):
        raise ValueError(f"{path}: unexpected arena navigation {focus}")
    print(f"Passed {label}, reduced motion {reduced}", flush=True)


def cycle(q4, width, language, *, height=720, target=None, interface="desktop"):
    label = f"home-{width}-{language}-{time.time_ns()}"
    game = PROFILE / "jkx"
    commands = ["disconnect", "waitMsec 2000", "ui_interfaceVariantActive"]
    shots = []
    for i, home in enumerate(HOMES):
        shot = f"screenshots/{label}_{i}_{home}.png"
        shots.append(game / shot)
        commands.extend(["ui_jediHome", "openq4_retainedGui report", f'screenshot "{shot}"', "wait 6"])
        if i < len(HOMES) - 1:
            # Back opens Quit. Interrupt its entrance and verify return focus.
            for delay in (120, 400):
                commands.extend(["openq4_retainedGui menu back 1", "wait 2",
                                 "openq4_retainedGui menu back 0", f"waitMsec {delay}",
                                 "openq4_retainedGui report"])
        if i == 0:
            # Traverse like Tab, then use a pointer in the engine's virtual 640x480 space.
            commands.extend(["openq4_retainedGui menu next 1", "openq4_retainedGui menu next 0",
                             "wait 3", "openq4_retainedGui report", "openq4_retainedGui pointer 245 420",
                             "wait 5", "openq4_retainedGui click", "waitMsec 1300"])
        elif i < len(HOMES) - 1:
            button = "mode" if i % 2 else "title"
            commands.extend([f'openq4_retainedGui focus "{home}-front-{button}"', "wait 4",
                             "openq4_retainedGui menu accept 1", "wait 3",
                             "openq4_retainedGui menu accept 0", "waitMsec 1300"])
    path, log = run(q4, width, language, label, commands, HOMES[0], False, height=height, interface=interface)
    if f'"ui_interfaceVariantActive" is:"{interface}"' not in log:
        raise ValueError(f"{path}: inactive {interface} interface")
    choices = re.findall(r'"ui_jediHome" is:"([^"]+)"', log)
    focus = re.findall(r"RETAINED_GUI path=guis/menu/(?:touch/)?jedi\.rui focus=(\S+)", log)
    expected = []
    for i, home in enumerate(HOMES):
        first = home + "-front-" + ("play" if home.endswith("mp") else "newGame")
        expected.append(first)
        if i < len(HOMES) - 1:
            expected.extend([home + "-quit-stay", first])
        if i == 0:
            expected.append("jk2sp-front-loadGame")
    if tuple(choices) != HOMES or focus != expected or f"Vulkan: created swapchain {width}x{height}" not in log:
        raise ValueError(f"{path}: unexpected cycle {choices}, focus {focus}")
    # A second swapchain can replace the initial one before the first frame.
    # Verify both the active drawable and the captured pixels.
    for shot in shots:
        before, written, _ = log.partition("Wrote screenshots/" + shot.name)
        sizes = re.findall(r"Vulkan: created swapchain (\d+)x(\d+)", before)
        if not written or not sizes:
            raise ValueError(f"Missing Vulkan capture {shot}")
        drawable = tuple(map(int, sizes[-1]))
        if target and drawable != target:
            raise ValueError(f"{shot}: requested {target}, measured {drawable}")
        with shot.open("rb") as stream:
            header = stream.read(24)
        if header[:8] != b"\x89PNG\r\n\x1a\n" or struct.unpack(">II", header[16:]) != drawable:
            raise ValueError(f"Unexpected frame {shot}")
    print(f"Passed {label} at {drawable}, review {shots[0].parent}", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--arena", action="store_true")
    group.add_argument("--disconnect", action="store_true")
    group.add_argument("--matrix", action="store_true", help="Require exact Vulkan drawables at all four sizes")
    parser.add_argument("--touch", action="store_true", help="Exercise the retained touch layout with --matrix")
    args = parser.parse_args()
    if args.touch and not args.matrix:
        parser.error("--touch requires --matrix")
    if not PROFILE.resolve(strict=True).is_relative_to((ROOT / ".tmp").resolve()):
        parser.error("Use an isolated test profile")
    with preserve_profile():
        if args.matrix:
            for width, height, language in ((960, 720, "hungarian"), (1280, 720, "japanese"),
                                            (1680, 720, "korean"), (3840, 2160, "chinese")):
                cycle(args.q4.resolve(strict=True), width, language, height=height,
                      target=(width, height), interface="touch" if args.touch else "desktop")
        elif args.disconnect:
            disconnect(args.q4.resolve(strict=True))
        elif args.arena:
            for home in ("jk3mp", "jk2mp"):
                arena(args.q4.resolve(strict=True), home, home == "jk2mp")
        else:
            for size, lang in ((960, "hungarian"), (1280, "german"), (1680, "french")):
                cycle(args.q4.resolve(strict=True), size, lang)
