# Copyright (C) 2026 JKX
"""Follow a moving campaign target through Classic rocket lock and release."""
import argparse
from pathlib import Path
import re
import time

from PIL import Image, ImageChops

from jkx_ui_impacts import CASES, PROFILE, preserve_profile, run

SCRIPT = """
void sampleLock() {
    entity actor = sys.getEntity("lockTarget");
    sys.println("UI7_LOCK count=" + $player1.getKey("rocketLockWedges")
        + " origin=" + actor.getOrigin());
}
void moveLock() {
    entity actor = sys.getEntity("lockTarget");
    actor.setLinearVelocity('0 0 170');
}
"""


def verify(tag, log):
    if "Vulkan: created swapchain 1280x720" not in log or "RETAINED_GUI_LOADED guis/hud/status_lock.rui" not in log:
        raise ValueError(f"{tag}: missing Vulkan rocket lock")
    samples = re.findall(r"^UI7_LOCK count=(\d*) origin=\S+ \S+ ([-.\d]+)", log, re.M)
    if (len(samples) != 5 or not 1 <= int(samples[1][0] or 0) < 8
            or samples[2][0] != "8" or samples[3][0] != "8"
            or float(samples[3][1]) < float(samples[2][1]) + 5):
        raise ValueError(f"{tag}: expected partial, complete and moving lock, got {samples}")
    if re.findall(r"JKX_ROCKET_SHOT \d+ 1 \d+ \S+ (\d+) (\S+)", log) != [("1200", "lockTarget")]:
        raise ValueError(f"{tag}: expected one guided release")

    def wedges(phase):
        with Image.open(PROFILE / "jkx/screenshots" / f"{tag}-{phase}.png") as shot:
            if shot.size != (1280, 720):
                raise ValueError(f"{tag}: unexpected drawable")
            r, g, b = shot.convert("RGB").crop((564, 250, 716, 405)).split()
            return sum(ImageChops.subtract(r, ImageChops.lighter(g, b)).histogram()[70:])

    # The last wedge count stays latched after firing. Measure the actual
    # red sector area while the missile is still clear of its impact.
    partial, full, moving, released = map(wedges, ("partial", "full", "moving", "released"))
    if not (released < 1200 < partial < min(full, moving) * .8 and min(full, moving) > 5000):
        raise ValueError(f"{tag}: unexpected sector areas {partial}, {full}, {moving}, {released}")
    print(tag, "lock samples", samples, "red pixels", partial, full, moving, released)


def check(q4, title):
    arena, ally, eye, origin, aim = CASES[title]
    tag = f"ui7-lock-{title}-{time.time_ns()}"
    print(tag, flush=True)
    unit = PROFILE / "jkx/configs" / (tag.replace("-", "") + ".script")
    commands = ["disconnect", "waitMsec 1500", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
                "developer 1", "com_showFPS 1", "com_showLightCount 1", "set con_notifyTime 0", "d_weapon 2",
                f"devmap {title}/{arena}", "waitMsec 10000" if title == "jk3" else "waitMsec 2600",
                "notarget", "give weapons", "give ammo", "testWeaponScope weapon_rocket", "pm_thirdPerson 0",
                "cg_drawCrosshair 1", "g_showHud 1", "cg_draw2D 1", "ui_hudScale 1",
                f"setviewpos {eye} {aim} 0", "waitMsec 1600",
                f'spawn {ally} name lockTarget passive 1 ignore_enemies 1 health 5000 origin "{origin}" angle 180',
                "waitMsec 900", f"testMission call sampleLock configs/{unit.name}", "wait 6",
                "openq4_testInput 3300 zoom aim lockTarget reportAim", "waitMsec 600"]
    for phase, steps in (
            ("partial", []),
            ("full", ["waitMsec 950"]),
            ("moving", ["testMission call moveLock", "waitMsec 160"]),
            ("released", ["openq4_testInput 0", "waitMsec 50"])):
        commands.extend([*steps, "testMission call sampleLock", f'screenshot "screenshots/{tag}-{phase}.png"', "wait 2"])
    with preserve_profile():
        unit.parent.mkdir(parents=True, exist_ok=True)
        with unit.open("x", encoding="ascii") as output:
            output.write(SCRIPT)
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
