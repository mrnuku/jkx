# Copyright (C) 2026 JKX
"""Exercise authored brush collision and target transitions on the Pit floor."""
import argparse
from pathlib import Path
import re
import sys

from jkx_world_log import sample_section

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run


def run(q4):
    label = "usable_brush"
    config = PROFILE / "jkx/configs"
    config.mkdir(parents=True, exist_ok=True)
    cfg = config / (label + ".cfg")
    commands = ["developer 1", "timescale 1", "com_skipLoadingContinue 1",
                "com_loadingContinueAutoAdvance 1", "com_showFPS 1", "com_showLightCount 1",
                "devmap jk2/pit", "waitMsec 1000", "god", "notarget", "remove tavion", "wait 6"]
    samples = []

    for title in ("jk2", "jk3"):
        def sample(*expected):
            tag = f"BRUSH_{len(samples)}"
            commands.append(f"echo BEGIN_{tag}")
            commands.extend(f"listSpawnArgs {title}_{name}" for name in ("off", "on", "pain"))
            commands.append(f"echo END_{tag}")
            samples.append((title, tag, expected))

        def spawn(name, kind, args, x):
            commands.append(
                f"spawn world_usable title {title} name {title}_{name} source_classname {kind} "
                f'solid 1 mins "-16 -16 -28" maxs "16 16 28" origin "{x} -1080 224" '
                f"source_target {title}_out_off source_target2 {title}_out_on {args}"
            )

        commands += ["setviewpos 312 -1080 256 0", "wait 8"]
        for name in ("off", "on", "pain"):
            commands.append(f"spawn world_target title {title} name {title}_{name} source_classname target_counter "
                            f"source_targetname {title}_out_{name} count 20")
        spawn("wall", "func_usable", f"source_spawnflags 17 source_targetname {title}_wall_group", 312)
        commands += ["wait 4", f"trigger {title}_wall", "waitMsec 250"]
        sample(20, 20, 20)
        commands += ["setviewpos 232 -1080 256 180", "waitMsec 400"]
        sample(20, 19, 20)
        commands += [f"trigger {title}_wall", "wait 4"]
        sample(19, 19, 20)
        spawn("button", "func_usable", "source_spawnflags 72 wait 0.125", 312)
        commands += ["wait 4", f"trigger {title}_button", f"trigger {title}_button", "waitMsec 300",
                     f"trigger {title}_button"]
        sample(17, 19, 20)
        spawn("panel", "func_usable", "source_spawnflags 8 anim_end 1", 360)
        commands += ["wait 4", f"trigger {title}_panel", f"trigger {title}_panel"]
        sample(15, 19, 20)
        spawn("plate", "func_static", "source_spawnflags 4", 408)
        commands += ["wait 4", f"trigger {title}_plate"]
        sample(14, 19, 20)
        spawn("break", "func_usable", f"health 30 paintarget {title}_out_pain", 456)
        commands += ["wait 4", f"damage {title}_break 1 damage_stun_baton",
                     f"damage {title}_break 1 damage_stun_baton", "wait 3"]
        sample(13, 18, 20) if title == "jk2" else sample(13, 19, 19)
        commands.extend(f"remove {title}_{name}" for name in ("button", "panel", "plate", "break", "wall"))
        commands += ["wait 5"]
    commands.append("quit")
    with cfg.open("x", encoding="ascii") as output:
        output.write("\n".join(commands) + "\n")
    try:
        (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label,
                         ["+set", "win_xpos", "7680", "+set", "win_ypos", "80",
                          "+exec", "configs/" + cfg.name], 180, visible=True)
    finally:
        cfg.unlink()
    for title, tag, expected in samples:
        section = sample_section(log, tag)
        counts = tuple(int(value) for value in re.findall(r'"counter_remaining"\s+(?:\^\d)?"(\d+)"', section))
        if counts != expected:
            raise RuntimeError(f"{title} {tag} expected {expected}, got {counts}, see {label}.log")
    print("Both campaign titles passed brush obstruction, reuse, shader, static and pain target checks")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    run(parser.parse_args().q4)
