# Copyright (C) 2026 JKX
"""Exercise two successive authored SP exits with an isolated, installed catalog."""

import argparse
from pathlib import Path
import re
import time

from jkx_setup_recipes import CLIENT, ROOT, RUNTIME, native_run, staged_catalog
from jkx_retail_pack import prepared_outputs


ROUTES = {
    "jk2": ("kejim_post", "kejim_base", "artus_mine"),
    "jk3": ("yavin1", "yavin1b", "academy1"),
}


def commands(title, maps):
    rows = ["com_showFPS 1", "com_showLightCount 1", "developer 1",
            "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
            "com_skipModVideos 1", "devmap " + maps[0]]
    for i, scene in enumerate(maps):
        rows += ["wait 40", "testMission player1", "echo IB_ARRIVAL_" + scene]
        if i == 2:
            break
        # Use the actual target instead of issuing a map command for either destination.
        # The opening Yavin skip activates its own target when the intro finishes.
        if i == 0:
            callback = ("cinematics/cinematic1_skip" if title == "jk2" else "yavin1/intro_skip")
            rows += ["waitMsec 500", f'testMission skipIf "scripts/{callback}.ibi"'] * 16
        if title == "jk2" and not i:
            rows += ["setviewpos 5271 576 -550 0"]
        elif i:
            rows += ["trigger " + ("q3_exit_232" if title == "jk2" else "q3_exit_403")]
        rows += ["waitMsec 12000"]
    return rows + ["quit", ""]


def check(log, maps):
    actual = re.findall(r"^Map: (\S+)", log, re.M)
    if actual != maps or "JKX campaign destination unavailable" in log:
        raise ValueError(f"Expected {maps}, loaded {actual}")
    # Academy1's info_player_start explicitly uses Raven's NOWEAPON (64).
    loadouts = ([(50, 0, 4097)] * 3 if maps[0].startswith("jk2/") else
                [(100, 2, 4), (100, 2, 4), (100, -1, 0)])
    for scene, expected in zip(maps, loadouts, strict=True):
        section = log.split("Map: " + scene + "\n", 1)[1].split("Map: ", 1)[0]
        before, seen, _ = section.partition("IB_ARRIVAL_" + scene)
        player = re.search(r"^testMission: name=player1 health=[1-9]\d* ", before, re.M)
        inventory = re.search(r"^testMissionPlayer: .* armor=(\d+) time=\d+ weapon=(-?\d+) weapons=(-?\d+)", before, re.M)
        if not (seen and player and inventory and f"mission={scene[:3]} effective={scene[:3]}" in before):
            raise ValueError(f"Missing live player, title or inventory at {scene}")
        state = tuple(map(int, inventory.groups()))
        if state != expected:
            raise ValueError(f"{scene} armor, weapon and inventory {state}, expected {expected}")
        print(scene, "loadout", state, flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--profile", type=Path, required=True)
    parser.add_argument("--title", choices=ROUTES, required=True)
    parser.add_argument("--cached", action="store_true", help="Require existing compiled destinations")
    args = parser.parse_args()
    profile = args.profile.resolve(strict=True)
    if not profile.is_relative_to((ROOT / ".tmp").resolve()):
        parser.error("Use an isolated test profile in .tmp")
    setup = profile / "setup"
    maps = [args.title + "/" + scene for scene in ROUTES[args.title]]
    for name in maps[1:]:
        if any((setup / "maps").glob(f"*/jkx/maps/{name}.proc")) != args.cached:
            parser.error(f"Unexpected initial cache state for {name}")
    previous = [prepared_outputs(setup, name) for name in maps] if args.cached else None
    with staged_catalog():
        for phase in (["reuse"] if args.cached else ["cold", "reuse"]):
            label = f"ib1_{args.title}_{phase}_{time.time_ns()}"
            print(label, flush=True)
            cfg = profile / "jkx/configs" / (label + ".cfg")
            cfg.parent.mkdir(exist_ok=True, parents=True)
            with cfg.open("x", encoding="ascii") as output:
                output.write("\n".join(commands(args.title, maps)))
            launch = ["+set", "jkx_configured", "1", "+set", "in_mouse", "0", "+set", "in_joystick", "0",
                      "+set", "sys_allowMultipleInstances", "1", "+set", "win_allowMultipleInstances", "1",
                      "+set", "jkx_enhanceModel", "original", "+set", "r_screen", "1",
                      "+set", "r_mode", "-1", "+set", "r_windowWidth", "1280",
                      "+set", "r_windowHeight", "720", "+exec", "configs/" + cfg.name]
            try:
                log = native_run(CLIENT, RUNTIME, args.q4.resolve(strict=True), profile, setup / "content",
                                 label, launch, 1200, cinematics=True, visible=False, render_api="vulkan",
                                 script_quits=True)
            finally:
                cfg.unlink(missing_ok=True)
            check(log, maps)
            current = [prepared_outputs(setup, name) for name in maps]
            if previous and current != previous:
                raise ValueError("Second travel rebuilt the compiled cache")
            previous = current


if __name__ == "__main__":
    main()
