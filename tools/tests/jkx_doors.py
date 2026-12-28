# Copyright (C) 2026 JKX
"""Trace four independent door edges and named use of a locked team in both campaigns."""
import argparse
from pathlib import Path
import re
import sys

from jkx_world_log import sample_section

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run


def run(q4):
    label = "binary_doors"
    config = PROFILE / "jkx/configs"
    config.mkdir(parents=True, exist_ok=True)
    cfg = config / (label + ".cfg")
    commands = ["developer 1", "timescale 1", "com_skipLoadingContinue 1",
                "com_loadingContinueAutoAdvance 1", "com_showFPS 1", "com_showLightCount 1",
                "devmap jk2/pit", "waitMsec 1000", "god", "notarget", "remove tavion", "wait 6",
                "setviewpos 232 -1080 256 0", "waitMsec 300"]
    edges = ("opening", "opened", "closing", "closed", "slave")
    samples = []
    for title in ("jk2", "jk3"):
        def sample(*expected):
            tag = f"DOOR_{title}_{len(samples)}"
            commands.append(f"echo BEGIN_{tag}")
            commands.extend(f"listSpawnArgs {title}_{name}" for name in edges)
            commands.append(f"echo END_{tag}")
            samples.append((tag, expected))

        for edge in edges:
            commands.append(f"spawn world_target title {title} name {title}_{edge} source_classname target_counter "
                            f"source_targetname {title}_on_{edge} count 10")
        for i, leaf in enumerate(("master", "slave")):
            extra = (f"source_targetname {title}_panel door_on_opened {title}_on_slave" if i else
                     " ".join(f"door_on_{edge} {title}_on_{edge}" for edge in edges[:4]))
            commands.append(f"spawn func_door name {title}_{leaf}_leaf title {title} source_classname func_door "
                            f'team {title}_pair origin "408 {-1100 + i * 40} 244" mins "-8 -16 -18" maxs "8 16 18" '
                            f"solid 1 movedir -1 lip 4 speed 160 locked 2 wait 2 toggle 1 openWait 0.3 {extra}")
        commands += [f"spawn world_target title {title} name {title}_switch source_classname target_relay "
                     f"source_target {title}_panel", "waitMsec 250"]
        use = f"trigger {title}_switch"
        # First use of a locked team only unlocks. Its toggle keeps the remote name.
        commands += [use, "waitMsec 650"]
        sample(10, 10, 10, 10, 10)
        commands += [use, "waitMsec 100"]
        sample(10, 10, 10, 10, 10)
        commands += ["waitMsec 700"]
        sample(9, 9, 10, 10, 9)
        commands += [use, "waitMsec 900"]
        sample(9, 9, 9, 9, 9)
        commands += [f"remove {title}_slave_leaf", f"remove {title}_master_leaf", "wait 5"]
    commands.append("quit")
    with cfg.open("x", encoding="ascii") as output:
        output.write("\n".join(commands) + "\n")
    try:
        (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label,
                         ["+set", "win_xpos", "7680", "+set", "win_ypos", "80",
                          "+exec", "configs/" + cfg.name], 180, visible=True, render_api="vulkan")
    finally:
        cfg.unlink()
    for tag, expected in samples:
        section = sample_section(log, tag)
        counts = tuple(int(value) for value in re.findall(r'"counter_remaining"\s+(?:\^\d)?"(\d+)"', section))
        if counts != expected:
            raise RuntimeError(f"{tag} expected {expected}, got {counts}, see {label}.log")
    print("Both SP variants passed team, unlock, delay, toggle and target ordering on Pit")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    run(parser.parse_args().q4)
