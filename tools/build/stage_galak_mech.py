# Copyright (C) 2026 JKX
"""Convert the retail Galak Mech bundle and publish its owned assets to .install."""
import argparse
from hashlib import sha256
import json
from pathlib import Path

from convert_kejim_campaign import native_run
from convert_yavin import PROFILE, native_campaign_batch, promote_scene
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
        native_run(runtime / "jkx.exe", runtime, args.q4.resolve(strict=True), scratch,
                   root / ".tmp/jkx/runtime-cache", label, commands, 180, render_api="vulkan")
    # The converter resolves the complete library from the installed mesh
    # binding, including clips already owned by a previous import.
    publish(root, actor)
    installed = runtime / "jkx"
    receipt = root / ".tmp/jkx/galak-frame-cues.json"
    previous = json.loads(receipt.read_text()) if receipt.exists() else {}
    for key, digest in previous.items():
        path = installed / key
        if not path.resolve().is_relative_to(installed) or sha256(path.read_bytes()).hexdigest() != digest:
            raise ValueError(f"Modified Galak Mech output {key}")

    def run(label, command):
        (PROFILE / f"{label}-process.log").unlink(missing_ok=True)
        (PROFILE / f"jkx/logs/{label}.log").unlink(missing_ok=True)
        return native_run(runtime / "jkx.exe", runtime, args.q4.resolve(strict=True),
                          PROFILE, root / ".tmp/jkx/runtime-cache", label, command, 180, render_api="vulkan")

    command = ["+jkxQ3Convert", "galak-mech-model", inputs[0], "+quit"]
    keys = native_campaign_batch(run, "galak-mech-model", command,
                                 "jkxQ3Convert: campaign output def/jk2_galak_mech.def")
    for key in keys:
        dest = installed / key
        if (dest.exists() and key not in previous) or dest.resolve() != dest:
            raise FileExistsError(dest)
    promote_scene(PROFILE / "jkx", installed, keys, previous, receipt)


if __name__ == "__main__":
    main()
