# Copyright (C) 2026 JKX
"""Exercise campaign distance and view gates in the two-area SP test map."""
import argparse
from pathlib import Path
import re
import sys

from jkx_world_log import sample_section

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run

UNIT = """
void enableAcademySight() {
    $player1.setKey("title", "jk3");
    $player1.setKey("force_sight_level", "3");
    $player1.setKey("forcePower", "100");
}
"""


def run(q4):
    name = "campaign_triggers"
    config = PROFILE / "jkx/configs"
    config.mkdir(parents=True, exist_ok=True)
    unit = config / (name + ".script")
    cfg = unit.with_suffix(".cfg")
    commands = ["developer 1", "timescale 1", "com_showFPS 1", "com_showLightCount 1",
                "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
                "devmap jk2/saber_return_portal", "waitMsec 1000", "notarget", "god",
                "setviewpos -160 0 72 0", "wait 10"]
    samples = []

    def sample(title, *expected):
        tag = f"PROBE_{len(samples)}"
        commands.append(f"echo BEGIN_{tag}")
        commands.extend(f"listSpawnArgs {title}_{key}" for key in ("yes", "no", "seen"))
        commands.append(f"echo END_{tag}")
        samples.append((title, tag, expected))

    for title in ("jk2", "jk3"):
        for key in ("yes", "no", "seen"):
            commands.append(f"spawn world_target title {title} name {title}_{key} source_classname target_counter "
                            f"count 20 source_targetname {title}_out_{key}")
        distance = (f"spawn campaign_trigger title {title} source_classname trigger_entdist "
                    f"source_target {title}_out_yes source_target2 {title}_out_no")
        commands += [
            f'spawn info_map_marker name {title}_origin source_targetname {title}_anchor origin "-96 0 64"',
            f'spawn info_map_marker name {title}_candidate source_targetname {title}_near origin "-64 0 64"',
            f'{distance} name {title}_player source_spawnflags 1 ownername missing distance 128 origin "-160 0 24"',
            f'{distance} name {title}_boundary source_spawnflags 2 ownername {title}_anchor '
            f'NPC_target {title}_near distance 32 origin "-64 0 64"',
            f'{distance} name {title}_list source_spawnflags 3 ownername {title}_anchor '
            f'NPC_target "missing {title}_near" distance 33 source_targetname {title}_reset',
            f"spawn relay name {title}_enable title {title} set_active 1 source_target {title}_reset", "wait 4",
            f"trigger {title}_player", f"trigger {title}_boundary",
            f"trigger {title}_list", f"trigger {title}_list", "wait 3",
        ]
        sample(title, 18, 19, 20)
        commands += [f"trigger {title}_enable", f"trigger {title}_list", "wait 3"]
        sample(title, 17, 19, 20)

    # The portal closes before spawning the observers. Even a NOTRACE
    # trigger on the far side must remain pending until it opens again.
    commands += ["trigger gate", "wait 4"]
    for title in ("jk2", "jk3"):
        view = (f'spawn campaign_trigger title {title} source_classname trigger_visible '
                f'origin "120 0 72" source_target {title}_out_seen')
        commands += [
            f"{view} name {title}_blocked source_spawnflags 1",
            f"{view} name {title}_inactive source_spawnflags 128 source_targetname {title}_switch",
            f"{view} name {title}_sight source_spawnflags 2",
            f"{view} name {title}_range radius 64",
            f"spawn relay name {title}_reveal title {title} source_target {title}_switch set_active 1",
        ]
    commands += ["waitMsec 450"]
    for title in ("jk2", "jk3"):
        sample(title, 17, 19, 20)
    commands += ["setviewpos -160 0 72 180", "wait 6", "trigger gate", "waitMsec 450"]
    for title in ("jk2", "jk3"):
        sample(title, 17, 19, 20)
    commands += ["setviewpos -160 0 72 0", "waitMsec 450"]
    sample("jk2", 17, 19, 18)
    sample("jk3", 17, 19, 19)
    commands += ["trigger jk2_reveal", "trigger jk3_reveal", "waitMsec 450"]
    sample("jk2", 17, 19, 17)
    sample("jk3", 17, 19, 18)
    commands += ["testMission call enableAcademySight configs/" + unit.name, "waitMsec 120",
                 "force_sight", "waitMsec 650"]
    sample("jk2", 17, 19, 17)
    sample("jk3", 17, 19, 17)
    commands.append("quit")
    if unit.exists() or cfg.exists():
        raise FileExistsError(config)
    try:
        unit.write_text(UNIT, encoding="ascii")
        cfg.write_text("\n".join(commands) + "\n", encoding="ascii")
        (PROFILE / (name + "-process.log")).unlink(missing_ok=True)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", name,
                         ["+set", "win_xpos", "7680", "+set", "win_ypos", "80",
                          "+exec", "configs/" + cfg.name], 180, visible=True, render_api="vulkan")
    finally:
        cfg.unlink(missing_ok=True)
        unit.unlink(missing_ok=True)
    for title, tag, expected in samples:
        section = sample_section(log, tag)
        counts = tuple(int(value) for value in re.findall(r'"counter_remaining"\s+(?:\^\d)?"(\d+)"', section))
        if counts != expected:
            raise RuntimeError(f"{title} {tag} expected {expected}, got {counts}, see {name}.log")
    print("Both SP variants passed distance, activation, view, portal and Force Sight checks")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    run(parser.parse_args().q4)
