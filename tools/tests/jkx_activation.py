# Copyright (C) 2026 JKX
"""Test mixed campaign target activation without changing staged map assets."""
import argparse
from pathlib import Path
import re
import sys

from jkx_world_log import sample_section

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run


def run(q4):
    label = "activation"
    config = PROFILE / "jkx/configs"
    config.mkdir(parents=True, exist_ok=True)
    cfg = config / (label + ".cfg")
    commands = ["developer 1", "timescale 1", "com_skipLoadingContinue 1",
                "com_loadingContinueAutoAdvance 1", "com_showFPS 1", "com_showLightCount 1",
                "devmap jk2/pit", "waitMsec 1000", "god", "notarget", "remove tavion", "wait 6"]
    samples = []
    for title in ("jk2", "jk3"):
        group = f"{title}_gate"
        commands += [
            f"spawn info_map_marker name {title}_marker title {title} source_targetname {group.upper()} inactive 0",
            f"spawn relay name {title}_counter title {title} source_targetname {group} inactive 0 counter_remaining 4",
            f"spawn relay name {title}_other title {title} source_targetname {group}_other inactive 0",
            f"spawn relay name {title}_off title {title} source_target {group} set_active 0",
            f"spawn relay name {title}_on title {title} source_target {group} set_active 1",
            f"spawn relay name {title}_use title {title} source_target {group}", "wait 4",
        ]
        for action, inactive, count in (("off", 1, 4), ("use", 1, 4), ("on", 0, 4), ("use", 0, 3)):
            commands += [f"trigger {title}_{action}", "wait 3"]
            for recipient in ("marker", "counter", "other"):
                name = f"{title}_{recipient}"
                tag = f"ACTIVATION_{len(samples)}"
                commands += [f"echo BEGIN_{tag}", f"listSpawnArgs {name}", f"echo END_{tag}"]
                samples.append((tag, name, 0 if recipient == "other" else inactive,
                                count if recipient == "counter" else None))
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
    for tag, name, inactive, count in samples:
        section = sample_section(log, tag)
        for key, value in (("inactive", inactive), ("counter_remaining", count)):
            if value is not None and re.findall(rf'"{key}"\s+(?:\^\d)?"(\d+)"', section) != [str(value)]:
                raise RuntimeError(f"{tag} {name} expected {key} {value}, see {label}.log")
    print("JK2SP and JK3SP activation, suppression and reactivation passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    run(parser.parse_args().q4)
