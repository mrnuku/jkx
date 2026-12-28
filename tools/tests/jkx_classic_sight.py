# Copyright (C) 2026 JKX
"""Verify the Classic rank-one Sight lens across a Yavin save and reload."""
import argparse
import re
import time

from jkx_classic_runtime import PROFILE, ROOT, RUNTIME, Path, native_run

SCRIPT = """
void focusTest() {
    $player1.setKey("force_sight_level", "1");
    $player1.setKey("forcePower", "100");
}
void readTest() {
    sys.println("CLASSIC_SIGHT " + $player1.getKey("force_sight_until") + " " + $player1.getKey("forcePower"));
}
"""


def run(q4):
    from PIL import Image, ImageStat

    label = f"sight{time.time_ns()}"
    game = PROFILE / "jkx"
    script = game / "configs" / f"{label}.script"
    sequence = script.with_suffix(".cfg")
    config = PROFILE / "baseoq4/openQ4Config.cfg"
    original = config.read_bytes() if config.exists() else None
    script.parent.mkdir(exist_ok=True, parents=True)
    phases = ("before", "active", "restored", "expired")
    frames = [f"screenshots/{label}_{phase}.png" for phase in phases]
    commands = [
        "cg_drawTimer 1", "devmap jk3/yavin1b", "wait 300",
        f"testMission call focusTest configs/{script.name}", "wait 12", f'screenshot "{frames[0]}"',
        "wait 12", "force_sight", "wait 25", "testMission call readTest", f'screenshot "{frames[1]}"',
        "wait 8", f"saveGame {label}", "wait 60", f"loadGame {label}", "wait 20",
        "testMission call readTest", f'screenshot "{frames[2]}"', "waitMsec 6000",
        "testMission call readTest", f'screenshot "{frames[3]}"', "wait 15",
    ]
    try:
        script.write_text(SCRIPT, encoding="ascii")
        sequence.write_text("\n".join(commands) + "\n", encoding="ascii")
        native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True), PROFILE,
                   ROOT / ".tmp/jkx/runtime-cache", label,
                   ["+set", "developer", "1", "+set", "in_mouse", "0", "+set", "cg_hudStyle", "classic",
                    "+set", "fs_screenshotPath", "savepath", "+set", "r_screenshotCopyClipboard", "0",
                    "+exec", "configs/" + sequence.name], 300, visible=True, render_api="vulkan")
    finally:
        if original is not None:
            config.write_bytes(original)
    # Keep the script beside the isolated save so that it remains loadable.
    log = (game / "logs" / f"{label}.log").read_text(errors="replace")
    states = re.findall(r"CLASSIC_SIGHT (\d*) (\d+)", log)
    if ("Game Map Init SaveGame" not in log or len(states) != 3 or not states[0][0]
            or states[0][1] != "80" or states[1] != states[0] or states[2][0]):
        raise RuntimeError(f"Sight restore or expiry failed in {label}: {states}")
    # Compare the upper left violet rim, away from the clock, captions and meters.
    blue = []
    for frame in frames:
        with Image.open(game / frame) as image:
            region = image.convert("RGB").crop((0, 0, image.width // 6, image.height // 6))
            blue.append(ImageStat.Stat(region).mean[2])
    if min(blue[1:3]) < max(blue[0], blue[3]) + 25:
        raise RuntimeError(f"Missing or stuck Sight lens in {label}: {blue}")
    print(label, states, blue)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    run(parser.parse_args().q4)
