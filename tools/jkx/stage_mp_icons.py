# Copyright (C) 2026 JKX
"""Refresh Outcast Classic artwork through the native HUD exporter."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
import re
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from convert_yavin import promote_scene
from inventory_jkx_pk3 import CLIENT, RUNTIME, SCRATCH, native_run


def stage(game, installed, receipt):
    # The converter verifies existing images before reusing them. Never
    # claim an unchanged file already published by a different owner.
    material = "materials/jk2/classic_icons.mtr"
    fixed = (ROOT / "content/jkx/materials/classic_hud.mtr").read_text(encoding="utf8")
    icons = (game / material).read_text(encoding="utf8")
    paths = set(re.findall(r'map\s+"?(textures/(?:jk2|jkx)/gfx/[\w./-]+)', fixed + icons))
    if len(paths) != 67 or any(".." in Path(path).parts for path in paths):
        raise ValueError("Incomplete native Classic HUD export")
    count = publish(game, installed, receipt, material, paths)
    print(f"Verified {len(paths)} Outcast HUD images, staged {count} files")


def stage_targeting(game, installed, receipt):
    shader = "sound/jk2_targeting.sndshd"
    cues = re.findall(r"^sound/jk2/\S+\.wav$", (game / shader).read_text(encoding="utf8"), re.M)
    if sorted(cues) != ["sound/jk2/weapons/rocket/lock.wav", "sound/jk2/weapons/rocket/tick.wav"]:
        raise ValueError("Incomplete Outcast targeting samples")
    publish(game, installed, receipt, shader, cues)


def stage_datapad(game, installed, receipt):
    material = "materials/jk2/datapad.mtr"
    strips = (game / material).read_text(encoding="utf8")
    paths = set(re.findall(r"^map (textures/(?:jk2|jkx)/gfx/hud/\w+\.(?:jpg|tga))$", strips, re.M))
    if len(paths) != 6 or strips.count("\nmap ") != 15:
        raise ValueError("Incomplete native datapad strips")
    # This profile contains only the datapad export. Direct UI images
    # have no material declaration and existing verified files are omitted.
    for path in (game / "textures/jk2/gfx").rglob("*.tga"):
        paths.add(path.relative_to(game).as_posix())
    count = publish(game, installed, receipt, material, paths)
    print(f"Verified Outcast datapad export, staged {count} files")


def publish(game, installed, receipt, declaration, dependencies):
    previous = json.loads(receipt.read_text(encoding="utf8")) if receipt.is_file() else {}
    pending = []
    for key in [*sorted(dependencies), declaration]:
        source = game / key
        dest = installed / key
        if dest.resolve() != dest or source.resolve() != source:
            raise ValueError(key)
        if dest.is_file():
            if not source.exists() or dest.read_bytes() == source.read_bytes():
                continue
            if key != declaration or sha256(dest.read_bytes()).hexdigest() != previous.get(key):
                raise FileExistsError(dest)
        if not source.is_file():
            raise FileNotFoundError(source)
        pending.append(key)
    if pending:
        target = installed / declaration
        backup = target.read_bytes() if declaration in pending and target.is_file() else None
        try:
            promote_scene(game, installed, pending, previous, receipt)
        except BaseException:
            if backup is not None:
                target.write_bytes(backup)
            raise
    return len(pending)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("base", type=Path, help="Outcast GameData/base")
    parser.add_argument("--q4", required=True, type=Path, help="Quake 4 installation")
    args = parser.parse_args()
    SCRATCH.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="classic-", dir=SCRATCH) as tmp:
        profile = Path(tmp).resolve()
        cache = profile / "cache"
        cache.mkdir()
        native_run(CLIENT, RUNTIME, args.q4.resolve(), profile, cache, "classic",
                   ["+set", "s_noSound", "1", "+jkxQ3Convert", "jk2-classic-hud", str(args.base.resolve())],
                   180, render_api="vulkan")
        stage(profile / "jkx", RUNTIME / "jkx", ROOT / ".tmp/jkx/jk2-classic-hud.json")
        stage_targeting(profile / "jkx", RUNTIME / "jkx", ROOT / ".tmp/jkx/jk2-targeting.json")
    with tempfile.TemporaryDirectory(prefix="datapad-", dir=SCRATCH) as tmp:
        profile = Path(tmp).resolve()
        cache = profile / "cache"
        cache.mkdir()
        native_run(CLIENT, RUNTIME, args.q4.resolve(), profile, cache, "datapad",
                   ["+set", "s_noSound", "1", "+jkxQ3Convert", "jk2-classic-datapad", str(args.base.resolve())],
                   180, render_api="vulkan")
        stage_datapad(profile / "jkx", RUNTIME / "jkx", ROOT / ".tmp/jkx/jk2-datapad-art.json")


if __name__ == "__main__":
    main()
