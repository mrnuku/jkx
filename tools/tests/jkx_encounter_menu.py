# Copyright (C) 2026 JKX
"""Exercise both Classic campaign modifier panels through retained input."""
import argparse
from pathlib import Path
import re
import struct
import time

from jkx_classic_runtime import PROFILE, ROOT, RUNTIME, native_run, preserve_profile


def press(action):
    return [f"openq4_retainedGui menu {action} 1", "wait 3",
            f"openq4_retainedGui menu {action} 0", "waitMsec 200"]


def activate(control):
    return [f'openq4_retainedGui focus "{control}"', "wait 4", *press("accept")]


def run(q4, title, language):
    label = f"encounter-menu-{title}-{time.time_ns()}"
    game = PROFILE / "jkx"
    cfg = game / "configs" / (label + ".cfg")
    cfg.parent.mkdir(parents=True, exist_ok=True)
    options = {
        "r_screen": 1, "r_mode": -1, "r_windowWidth": 1280, "r_windowHeight": 720,
        "r_customWidth": 1280, "r_customHeight": 720, "r_fullscreenDesktop": 0,
        "r_borderless": 0, "r_borderlessDefaultMigrated": 1, "r_multiSamples": 0,
        "in_mouse": 0, "in_joystick": 0, "s_noSound": 1, "com_showFPS": 0, "com_showLightCount": 0,
        "ui_retained": 1, "cg_hudStyle": "classic", "ui_jediHome": title + "sp", "sys_lang": language,
        "fs_screenshotPath": "savepath", "r_screenshotCopyClipboard": 0,
        "jkx_enemyDensity": 1, "jkx_enemyVariety": 0, "jkx_enemyEquipment": 0, "jkx_encounterSeed": 0,
    }
    shots = []

    def capture(stage):
        shot = f"screenshots/{label}-{stage}.png"
        shots.append(game / shot)
        return ["openq4_retainedGui report", f'screenshot "{shot}"', "wait 6"]

    commands = ["disconnect", "waitMsec 2000", *activate(title + "sp-front-newGame"),
                "waitMsec 1800", *activate(title + "-rank3"), *capture("rank"),
                *activate(title + "-modifiers"), "waitMsec 400"]
    # Confirm the popup actually opened, then navigate and accept a real
    # option. Direct state writes would skip the retained choice handler.
    for field, steps in (("density", 1), ("variety", 1), ("equipment", 2)):
        control = "encounters-" + field
        commands += [*activate(control), f'openq4_retainedGui widget "{control}"']
        if field == "density":
            commands += capture("dropdown")
        for _ in range(steps):
            commands += press("down")
        commands += press("accept")
    expected = {"jkx_enemyDensity": 2, "jkx_enemyVariety": 1, "jkx_enemyEquipment": 2,
                "jkx_encounterSeed": 42, "g_skill": 3, "handicap": 50}
    commands += ['openq4_retainedGui focus "encounters-seed"', 'openq4_retainedGui number begin "encounters-seed"',
                 'openq4_retainedGui number command "encounters-seed" "select-all"',
                 'openq4_retainedGui number input "encounters-seed" "42"',
                 'openq4_retainedGui number commit "encounters-seed"', "waitMsec 300", *capture("edited"),
                 *activate("encounters-back"), "waitMsec 400", *capture("returned"),
                 "echo ENCOUNTER_SETTINGS", *expected, "echo ENCOUNTER_END", "quit"]
    args = [token for key, value in options.items() for token in ("+set", key, str(value))]
    with cfg.open("x", encoding="ascii") as output:
        output.write("\n".join(commands) + "\n")
    try:
        with preserve_profile():
            native_run(RUNTIME / "jkx.exe", RUNTIME, q4, PROFILE, ROOT / ".tmp/jkx/runtime-cache",
                       label, args + ["+exec", "configs/" + cfg.name], 180,
                       visible=False, render_api="vulkan", script_quits=True)
    finally:
        cfg.unlink()
    path = game / "logs" / (label + ".log")
    log = path.read_text(encoding="utf-8", errors="replace")
    failures = re.findall(r"RETAINED_GUI_OPERATION (\S+) failed", log)
    if failures or "Vulkan: created swapchain 1280x720" not in log:
        raise RuntimeError(f"Check Vulkan and retained inputs in {path}: {failures}")
    popups = re.findall(r"RETAINED_GUI_WIDGET id=encounters-(\w+) .*?popup=1\b", log)
    if popups != ["density", "variety", "equipment"]:
        raise RuntimeError(f"Unexpected open choices in {path}: {popups}")
    if f"focus={title}-modifiers " not in log:
        raise RuntimeError(f"Lost focus after returning to difficulty selection in {path}")
    settings = log.partition("ENCOUNTER_SETTINGS")[2].partition("ENCOUNTER_END")[0]
    for name, value in expected.items():
        if not re.search(rf'"{name}" is:"{value}"', settings, re.I):
            raise RuntimeError(f"Expected {name}={value} in {path}: {settings}")
    # SDL may resize the hidden surface after startup on the second display.
    # Compare the actual frames with Vulkan's final drawable extent.
    sizes = re.findall(r"Vulkan: created swapchain (\d+)x(\d+)", log)
    drawable = tuple(map(int, sizes[-1]))
    for shot in shots:
        with shot.open("rb") as stream:
            header = stream.read(24)
        if header[:8] != b"\x89PNG\r\n\x1a\n" or struct.unpack(">II", header[16:]) != drawable:
            raise RuntimeError(f"Invalid frame {shot}")
    print(title, drawable, path, *shots, sep="\n", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--title", choices=("jk2", "jk3"))
    parser.add_argument("--language", default="english")
    args = parser.parse_args()
    if not PROFILE.resolve(strict=True).is_relative_to((ROOT / ".tmp").resolve()):
        parser.error("Use an isolated test profile")
    for title in ((args.title,) if args.title else ("jk2", "jk3")):
        run(args.q4.resolve(strict=True), title, args.language)
