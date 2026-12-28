# Copyright (C) 2026 JKX
"""Exercise imported BSE birth choices through the staged JKX module."""
from pathlib import Path
import argparse
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run

EFFECT = """effect effects/jkx/x11_birth {
    size 128
    shake "burst" { duration 0.125,0.125 ravenShake ( 2 3 70 70 ) }
    spawner "chips" {
        count 24,24
        sprite {
            duration 1.2,1.2
            material "jkx/charge/demp2"
            ravenMaterial "_white"
            ravenMaterial "jkx/charge/demp2"
            ravenMaterial "_white"
            ravenGravity -550,-500
            impact { bounce 0.2,0.3 }
            start { velocity { box -20,-20,40,20,20,100 } size { line 2,2,4,4 } fade { point 1 } }
            motion { fade { envelope linear } }
            end { fade { point 0 } }
        }
    }
}
"""


def exercise(q4, scene, arena):
    label = "x11-" + scene.replace("/", "-")
    cfg = PROFILE / "jkx/configs" / (label + ".cfg")
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                ("spawnServer " if arena else "devmap ") + scene,
                "waitMsec 12000" if arena else "waitMsec 1500", "echo X11_START",
                "testMission player1", "getviewpos", "bse_speeds 1",
                "spawn func_fx name x11probe fx effects/jkx/x11_birth loop 1 start_on 1",
                "wait 45", "testMission x11probe", "pm_thirdPerson 1", "wait 45",
                "trigger x11probe", "pm_thirdPerson 0", "wait 15", "bse_speeds 0", "echo X11_END", "quit"]
    with cfg.open("x", encoding="ascii") as output:
        output.write("\n".join(commands) + "\n")
    try:
        (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
        args = ["+set", "bse_singleEffect", "effects/jkx/x11_birth", "+set", "in_mouse", "0", "+set", "win_xpos", "7680", "+set", "win_ypos", "80"]
        if arena:
            args.extend(["+set", "si_map", scene])
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True), PROFILE,
                         ROOT / ".tmp/jkx/runtime-cache", label, args + ["+exec", "configs/" + cfg.name],
                         180, visible=True, arena_mode="DM" if arena else None, render_api="vulkan")
    finally:
        cfg.unlink(missing_ok=True)
    sections = re.findall(r"X11_START(.*?)X11_END", log, re.S)
    frames = [int(x) for part in sections for x in re.findall(r"bse_active: \d+ particles: (\d+)", part)]
    print(scene, len(frames), max(frames, default=0), flush=True)
    # testMission only reports campaign entities. Isolate the synthetic
    # burst so unrelated map particles cannot satisfy the arena check.
    if not any("spawned entity 'x11probe'" in s for s in sections) or max(frames, default=0) < 24:
        raise AssertionError(label)
    if not arena and not any("testMissionEffect: name=x11probe effect=effects/jkx/x11_birth" in s for s in sections):
        raise AssertionError(label)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("q4", type=Path)
    args = parser.parse_args()
    probe = PROFILE / "jkx/effects/x11_birth.fx"
    probe.parent.mkdir(parents=True, exist_ok=True)
    with probe.open("x", encoding="ascii") as out:
        out.write(EFFECT)
    try:
        for scene, arena in (("jk2/pit2", False), ("jk3/yavin1b", False),
                             ("jk2/ffa_raven", True), ("jk3/ffa2", True)):
            exercise(args.q4, scene, arena)
    finally:
        probe.unlink(missing_ok=True)
