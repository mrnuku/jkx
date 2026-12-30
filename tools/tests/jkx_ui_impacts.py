# Copyright (C) 2026 JKX
"""Verify campaign crosshair identification and first-person damage feedback."""
import argparse
from pathlib import Path
import re
import time

from PIL import Image, ImageChops, ImageStat

from jkx_ui_home_cycle import PROFILE, preserve_profile, run


CASES = {
    "jk2": ("pit", "jan", "216 -1088 262", "312 -1088 195", "7 0"),
    "jk3": ("yavin1b", "rosh_penin_noforce", "294 -4843 510", "368 -4656 470", "23 68"),
}

PROBE = """
void observeReticle() {
    sys.println("UI7_AIM color=" + $player1.getKey("crosshair_color")
        + " screen=" + $player1.getKey("crosshair_screen")
        + " hit=" + $player1.getKey("crosshair_hit")
        + " hp=" + $player1.getHealth() + " time=" + sys.getTime());
}
"""


def verify(tag, log):
    probes = re.findall(r"^UI7_AIM color=(.*?) screen=.*? hp=(\d+) time=([.\d]+)", log, re.M)
    if ("Vulkan: created swapchain 1280x720" not in log or len(probes) != 6
            or any(f"RETAINED_GUI_LOADED guis/hud/status_{doc}.rui" not in log for doc in ("target", "blob"))
            or [row[0] for row in probes[1:3]] != ["0 1 0", "1 1 1"]
            or [int(row[1]) for row in probes[2:]] != [100, 94, 94, 94]):
        raise ValueError(f"{tag} expected green to white and a six-point hit, got {probes}")
    times = [float(row[2]) for row in probes[2:]]
    if not times[0] < times[1] < times[2] < times[0] + .5 < times[3]:
        raise ValueError(f"Missed the 500 ms interval {times}")

    def redness(name):
        path = PROFILE / "jkx/screenshots" / f"{tag}-{name}.png"
        with Image.open(path) as image:
            # Sample below the reticle, clear of the dials and counters.
            red, green, _ = image.crop((400, 420, 870, 650)).convert("RGB").split()
            return ImageStat.Stat(ImageChops.subtract(red, green)).mean[0]

    before, hit, fade, after = [redness(name) for name in ("away", "hit", "fade", "clear")]
    print(tag, "damage samples", before, hit, fade, after)
    if not (hit > fade > before + 1 and abs(after - before) < 1):
        raise ValueError("Expected the red tint to decay and clear")


def check(q4, title):
    arena, ally, eye, origin, aim = CASES[title]
    tag = f"ui7hit{title}{time.time_ns()}"
    print(tag, flush=True)
    unit = PROFILE / "jkx/configs" / (tag + ".script")
    commands = ["disconnect", "waitMsec 1500", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
                "developer 1", "com_showFPS 1", "com_showLightCount 1", "set con_notifyTime 0",
                f"devmap {title}/{arena}", "waitMsec 10000" if title == "jk3" else "waitMsec 2600",
                "notarget", "give weapons", "give ammo", "testWeaponScope weapon_bryar", "pm_thirdPerson 0",
                "cg_crosshairDebug 1", "cg_drawCrosshair 1", "cg_crosshairIdentifyTarget 1", "cg_crosshairHealth 0",
                "ui_reducedFlashing 0", "g_skipViewEffects 0", "g_showHud 1", "cg_draw2D 1", "ui_hudScale 1",
                f"setviewpos {eye} {aim} 0", "waitMsec 1500",
                f'spawn {ally} name uiEscort passive 1 ignore_enemies 1 origin "{origin}" angle 180',
                "waitMsec 900", f"testMission call observeReticle configs/{unit.name}", "wait 6"]
    for phase, steps in (
            ("ally", []),
            ("away", [f"setviewpos {eye} 0 170 0", "waitMsec 1400", "give health 100", "give armor 10", "wait 8"]),
            ("hit", ["damage player1 10 damage_force_lightning", "waitMsec 130"]),
            ("fade", ["waitMsec 120"]),
            ("clear", ["waitMsec 1100"])):
        commands.extend([*steps, "testMission call observeReticle", f'screenshot "screenshots/{tag}-{phase}.png"', "wait 2"])
    with preserve_profile():
        unit.parent.mkdir(parents=True, exist_ok=True)
        unit.write_text(PROBE, encoding="ascii")
        try:
            path, log = run(q4, 1280, "english", tag, commands, title + "sp", False)
        finally:
            unit.unlink()
    print(path)
    verify(tag, log)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--title", choices=CASES)
    args = parser.parse_args()
    for title in [args.title] if args.title else CASES:
        check(args.q4.resolve(strict=True), title)
