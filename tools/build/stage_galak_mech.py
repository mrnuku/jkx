"""Convert the retail Galak Mech bundle and publish its owned assets to .install."""
import argparse
from pathlib import Path

from convert_kejim_campaign import native_run
from stage_pit_duelists import publish


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--retail", type=Path, required=True)
    parser.add_argument("--q4", type=Path, required=True)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[2]
    runtime = root / ".install"
    scratch = root / ".tmp/jkx/converter-scratch"
    actor = "galak_mech"
    source = "models/players/" + actor + "/"
    inputs = [str(args.retail.resolve(strict=True)), source + "model.glm", source + actor + ".gla"]
    prefix = scratch / "jkx/models/jk2"
    commands = []
    if not (prefix / (actor + ".md5mesh")).is_file():
        commands.extend(["+jkxQ3Convert", "skeletal-skin", *inputs, source + "model_default.skin", actor, "actor-fill"])
    if not (prefix / (actor + ".q3anims")).is_file():
        commands.extend(["+jkxQ3Convert", "jk2-npc-animations", *inputs, actor])
    for alias, clip, speed in (("idle", "BOTH_STAND1", 0), ("walk", "BOTH_WALK1", 45),
                               ("run", "BOTH_RUN1", 150), ("pain", "BOTH_PAIN1", 0), ("death", "BOTH_DEATH1", 0)):
        stem = actor + "_" + alias
        if not (prefix / (stem + ".md5anim")).is_file():
            commands.extend(["+jkxQ3Convert", "skeletal-clip", *inputs, stem, clip, str(speed)])
    if commands:
        label = "galak-mech-actor"
        (scratch / (label + "-process.log")).unlink(missing_ok=True)
        native_run(runtime / "openQ4-client_x64.exe", runtime, args.q4.resolve(strict=True), scratch,
                   root / ".tmp/jkx/runtime-cache", label, commands, 180)
    publish(root, actor)


if __name__ == "__main__":
    main()
