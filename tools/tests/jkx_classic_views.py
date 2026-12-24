"""Check Classic camera and HUD transitions on Vulkan or replay three saved capture logs."""
import argparse
import os
from pathlib import Path
import re
import time
from unittest.mock import patch

from PIL import Image, ImageChops, ImageStat

from jkx_classic_runtime import PROFILE, ROOT, RUNTIME, native_run

MAPS = ("jk2/pit2", "jk3/yavin1b")
SECURITY = "jk2/kejim_base"


def sequence(label, security):
    steps = ["cg_draw2D 1", "g_showHud 1", "cg_drawTimer 1", "ui_hudScale 1",
             "com_showFPS 0", "con_notifyTime 0", "pm_thirdPerson 0"]
    if security:
        steps += ["devmap " + SECURITY, "god", "waitMsec 9000", "screenshot_ui", "wait 8"]
        # Reusing the current camera follows its authored next entity, then returns to play.
        for camera in (183, 183, 180, 1152):
            steps += [f"trigger q3_security_camera_{camera}", "waitMsec 900", "screenshot_ui", "wait 12"]
    else:
        for arena in MAPS:
            save = label + arena.split("/")[-1]
            steps += ["devmap " + arena, "god", "notarget", "waitMsec 8600"]
            for mode in (0, 1):
                steps += [f"pm_thirdPerson {mode}", "waitMsec 700", "screenshot_ui", "wait 12"]
            steps += ["pm_thirdPerson 0", "saveGame " + save, "wait 55", "loadGame " + save,
                      "wait 35", "screenshot_ui", "wait 15"]
    return "\n".join(steps) + "\n"


def capture(q4, width, security):
    label = f"views{time.time_ns()}"
    cfg = PROFILE / "jkx" / (label + ".cfg")
    cfg.write_text(sequence(label, security), encoding="ascii")
    try:
        with patch.dict(os.environ, JKX_TEST_WINDOW_SIZE=f"{width}x720"):
            native_run(RUNTIME / "jkx.exe", RUNTIME, q4, PROFILE, ROOT / ".tmp/jkx/runtime-cache", label,
                       ["+set", "developer", "1", "+set", "in_mouse", "0", "+set", "in_joystick", "0",
                        "+set", "fs_screenshotPath", "savepath", "+set", "r_screenshotCopyClipboard", "0",
                        "+set", "ui_screenshotType", "png", "+set", "cg_hudStyle", "classic",
                        "+exec", cfg.name], 300, visible=True, render_api="vulkan")
    finally:
        cfg.unlink()
    return PROFILE / "jkx/logs" / (label + ".log")


def hud_counts(frame):
    w, h = frame.size
    # At 720p the clock glyphs fall below the FPS line. Security feeds can
    # still have counters, so check the timer strip and each dial separately.
    clock = frame.crop((w - 85, 15, w, 35)).convert("L")
    counts = [sum(clock.histogram()[220:])]
    for x in (0, w - 125):
        red, green, blue = frame.crop((x, h - 120, x + 125, h)).split()
        high = ImageChops.lighter(ImageChops.lighter(red, green), blue)
        low = ImageChops.darker(ImageChops.darker(red, green), blue)
        chroma = ImageChops.subtract(high, low)
        counts.append(sum(chroma.histogram(mask=high.point(lambda v: 255 if v > 120 else 0))[66:]))
    return counts


def difference(a, b):
    return sum(ImageStat.Stat(ImageChops.difference(a, b)).mean) / 3


def check(path, width, security=False):
    log = path.read_text(errors="replace")
    expected = []
    if security:
        expected = [SECURITY] + ["shot"] * 5
    else:
        for arena in MAPS:
            expected += [arena, "shot", "shot", arena, "restore", "shot"]
    events = []
    files = []
    for line in log.splitlines():
        if line.startswith("Map: "):
            events.append(line[5:].strip())
        elif "Game Map Init SaveGame" in line:
            events.append("restore")
        elif match := re.fullmatch(r"Wrote (screenshots/[^/]+\.png)", line):
            events.append("shot")
            files.append(path.parent.parent / match[1])
    if events != expected or len(set(files)) != len(files) or "Vulkan synchronous screenshot" not in log:
        raise RuntimeError(f"{path}: unexpected Vulkan capture or restore sequence {events}")
    counts = []
    views = []
    for i, file in enumerate(files):
        with Image.open(file) as image:
            if image.size != (width, 720):
                raise RuntimeError(f"{file}: expected {width}x720, got {image.size}")
            frame = image.convert("RGB")
        visible = not security or i in (0, 4)
        pixels = hud_counts(frame)
        for name, value, minimum, maximum in zip(("clock", "left dial", "right dial"), pixels,
                                                  (180, 700, 700), (100, 200, 200)):
            if (visible and value < minimum) or (not visible and value > maximum):
                raise RuntimeError(f"{file}: {name} visible={visible} expected, pixel counts {pixels}")
        counts.append(pixels)
        mid = width // 2
        views.append(frame.crop((mid - 180, 160, mid + 180, 570) if security else
                                (mid - 60, 450, mid + 60, 690)))
    if security:
        if any(difference(a, b) < 10 for a, b in zip(views, views[1:])):
            raise RuntimeError(f"{path}: missing security camera transition")
    else:
        for arena, base in zip(MAPS, (0, 3)):
            first, third, restored = views[base:base + 3]
            change = difference(first, third)
            drift = difference(first, restored)
            if change < 5 or drift >= change / 2:
                raise RuntimeError(f"{path}: {arena} third-person change {change:.2f}, restore drift {drift:.2f}")
    print(path, width, "clock and dial counts", counts)
    return counts


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    source = parser.add_mutually_exclusive_group(required=True)
    source.add_argument("--q4", type=Path, help="Quake 4 install for the staged JKX runtime")
    source.add_argument("--logs", type=Path, nargs=3, metavar=("STANDARD", "WIDE", "SECURITY"),
                        help="Check existing engine logs with their sibling screenshots directory")
    args = parser.parse_args()
    logs = args.logs
    if args.q4:
        q4 = args.q4.resolve(strict=True)
        config = PROFILE / "baseoq4/openQ4Config.cfg"
        original = config.read_bytes()
        try:
            logs = [capture(q4, width, security) for width, security in
                    ((960, False), (1280, False), (1280, True))]
        finally:
            config.write_bytes(original)
    standard = check(logs[0], 960)
    wide = check(logs[1], 1280)
    check(logs[2], 1280, True)
    # Both aspect ratios use the same height. A horizontally stretched or
    # inward-shifted dial changes its footprint in the corner.
    for index, (a, b) in enumerate(zip(standard, wide)):
        if any(abs(x - y) > 0.2 * x for x, y in zip(a[1:], b[1:])):
            raise RuntimeError(f"Aspect-dependent Classic dial footprint in shot {index}: {a}, {b}")


if __name__ == "__main__":
    main()
