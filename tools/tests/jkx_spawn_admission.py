"""Exercise campaign spawner admission through native events on Pit."""
import argparse
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run


def run(q4):
    label = "spawn_admission"
    config = PROFILE / "jkx/configs"
    config.mkdir(parents=True, exist_ok=True)
    cfg = config / (label + ".cfg")
    commands = ["developer 1", "timescale 1", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
                "com_showFPS 1", "com_showLightCount 1", "devmap jk2/pit", "waitMsec 1000",
                "god", "notarget", "remove tavion", "wait 6"]
    expected = []

    def sample(actor, present):
        commands.extend([f"echo ADMISSION_{len(expected)}", f"listEntities {actor}_actor", "wait 3"])
        expected.append((actor, present))

    for name, title, model, flags, x in [
        ("blocked", "jk2", "stormtrooper", 0, 312),
        ("shy", "jk2", "stormtrooper", 2048, 392),
        ("safe", "jk3", "academy_stormtrooper", 4096, 352),
    ]:
        commands += ["setviewpos 312 -1080 256 0", "wait 8",
                     f'spawn combat_actor_spawner name {name} def_spawn_actor {model} title {title} '
                     f'source_spawnflags {flags} origin "{x} -1080 193"', "wait 3",
                     f"trigger {name}", "waitMsec 1100"]
        sample(name, False)
        commands += ["setviewpos 232 -1080 256 180", "waitMsec 1200"]
        if name == "safe":
            # Ordinary SAFE declines without starting the SHY poll.
            sample(name, False)
            commands += ["trigger safe", "wait 8"]
        sample(name, True)
        commands += [f"remove {name}_actor", "wait 8"]
    commands += [f"echo ADMISSION_{len(expected)}", "quit"]
    with cfg.open("x", encoding="ascii") as output:
        output.write("\n".join(commands) + "\n")
    try:
        (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
        log = native_run(RUNTIME / "openQ4-client_x64.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label,
                         ["+exec", "configs/" + cfg.name], 180, visible=True)
    finally:
        cfg.unlink()
    sections = re.split(r"^ADMISSION_\d+\s*$", log, flags=re.M)[1:-1]
    if len(sections) != len(expected):
        raise RuntimeError(f"Incomplete spawner test, see {label}.log")
    for section, (name, present) in zip(sections, expected):
        count = len(re.findall(rf"^\s*\d+:.*\s{name}_actor\s*$", section, re.M))
        print(name, count)
        if count != int(present):
            raise RuntimeError(f"Expected {int(present)} {name} actors, see {label}.log")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    run(parser.parse_args().q4)
