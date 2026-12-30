# Copyright (C) 2026 JKX
"""Exercise the stationary chair HUD on both staged SP campaigns."""
import argparse
from pathlib import Path
import re
import time

from PIL import Image

from jkx_ui_home_cycle import PROFILE, preserve_profile, run
from jkx_ui_walkers import CASES


def check(q4, title):
    arena, _, start, ground, _ = CASES[title]
    tag = f"ui7gun{title}{time.time_ns()}"
    print(tag, flush=True)
    base = title + "_turret_chair"
    commands = ["disconnect", "waitMsec 1500", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
                "developer 1", "com_showFPS 1", "com_showLightCount 1", "set con_notifyTime 0",
                f"devmap {title}/{arena}", "waitMsec 10000" if title == "jk3" else "waitMsec 2600",
                "notarget", "god", "cg_drawCrosshair 1", "g_showHud 1", "cg_draw2D 1", "ui_hudScale 1",
                f"setviewpos {start} 0", "waitMsec 400",
                f'spawn emplaced name ui7gun angle 0 origin "{ground}" model {base}_model def_emplaced {base}_binding '
                f'def_emplaced_projectile {base}_projectile emplaced_ammo 31 health 100 spawnflags 4',
                "waitMsec 900"]
    # Follow the title's actual prompt. Outcast 85f5846 ignores upmove.
    leave = "back 127" if title == "jk2" else "jump"
    for phase, action in (("before", ""), ("mounted", "trigger ui7gun"),
                          ("hit", "damage ui7gun 70 damage_force_lightning"), ("after", "openq4_testInput 180 " + leave)):
        if action:
            commands.extend([action, "waitMsec 1400"])
        commands.extend(["openq4_viewReport", """script 'sys.println("CHAIR_HP " + $ui7gun.getHealth())'""",
                         f'screenshot "screenshots/{tag}-{phase}.png"', "wait 6"])
    with preserve_profile():
        path, log = run(q4, 1280, "english", tag, commands, title + "sp", False)
    print(path)
    seats = re.findall(r"openq4_viewReport: .*? vehicle (\d+)", log)
    health = re.findall(r"CHAIR_HP (\d+)", log)
    if seats != ["0", "1", "1", "0"] or health != ["100", "100", "30", "30"]:
        raise ValueError(f"{title} unexpected ownership {seats} or chair health {health}")

    # Sample inside the continuous Outcast gauge or the Academy tic strip.
    box = (28, 661, 156, 682) if title == "jk2" else (481, 655, 795, 665)
    def red(phase):
        with Image.open(PROFILE / f"jkx/screenshots/{tag}-{phase}.png") as image:
            if image.size != (1280, 720):
                raise ValueError(image.size)
            crop = image.crop(box).convert("RGB")
            return sum(n for n, (r, g, b) in crop.getcolors(crop.width * crop.height)
                       if r > 75 and r > g * 1.6 and r > b * 1.15)

    before, full, hit, after = map(red, ("before", "mounted", "hit", "after"))
    print(title, "red pixels", before, full, hit, after)
    if full < 700 or not 0.2 < hit / full < 0.4 or max(before, after) >= full * 0.4:
        raise ValueError(f"{title} mounted meter did not follow gun damage and release")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--title", choices=CASES)
    args = parser.parse_args()
    for title in [args.title] if args.title else CASES:
        check(args.q4.resolve(strict=True), title)
