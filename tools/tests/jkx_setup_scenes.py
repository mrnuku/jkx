"""Check indexed setup scene inputs against the staged Pit and Yavin reference outputs."""

import argparse
from datetime import datetime, timezone
import hashlib
from pathlib import Path
import shutil
import sys
import tempfile
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from inventory_jkx_pk3 import CLIENT, RUNTIME, SCRATCH, native_run, resolved_root, sha256_file


def scene_files(game):
    for path in game.rglob("*"):
        key = path.relative_to(game)
        if key.parts[0] in {"_oq4", "cache", "configs", "generated", "logs", "products"}:
            continue
        if path.parent == game and (path.name == "config.spec" or path.suffix == ".cfg"):
            continue
        if path.is_file():
            yield key.as_posix(), path


def loose_reference(q4, base, logs):
    with tempfile.TemporaryDirectory(prefix="pit-reference-", dir=resolved_root(SCRATCH)) as tmp:
        profile = Path(tmp)
        cache = profile / "cache"
        cache.mkdir()
        pit = profile / "jkx/maps/jk2/pit.map"
        bsp = profile / "jkx/source/jk2/pit.bin"
        command = ["+set", "jkx_worker", "1",
                   "+jkxQ3Convert", "extract", str(base / "assets0.pk3"), "maps/pit.bsp", "pit",
                   "+jkxQ3Convert", "--namespace", "jk2", "scene", str(bsp), "0", "pit", str(base), "brush-world",
                   "+jkxQ3Convert", "--namespace", "jk2", "waypoints", str(bsp), "pit", str(base),
                   "+jkxQ3Convert", "test-pit-variant", str(pit)]
        native_run(CLIENT, RUNTIME, q4, profile, cache, "reference", command, 300, render_api="vulkan")
        log = profile / "jkx/logs/reference.log"
        shutil.copyfile(log, logs / log.name)
        variant, = (line for line in log.read_text(encoding="utf-8", errors="replace").splitlines()
                    if line.startswith("jkxQ3Convert: Pit2 variant "))
        members = {key: sha256_file(path) for key, path in scene_files(profile / "jkx") if path != bsp}
        if "maps/jk2/pit.waypoints" not in members:
            raise ValueError("Missing loose Pit waypoint reference")
        return sha256_file(bsp), sha256_file(pit), variant, members


def export_pack(q4, base, profile, logs, *, reject=False):
    label = "invalid_pit" if reject else "packed_pit"
    game = profile / "jkx"
    engine = game / f"logs/{label}.log"
    command = ["+set", "jkx_worker", "1", "+jkxQ3Convert", "--title", "jk2", "pack-scene", "jk2/pit", str(base)]
    try:
        native_run(CLIENT, RUNTIME, q4, profile, profile / "cache", label, command, 300, render_api="vulkan")
    finally:
        for path in (engine, profile / f"{label}-process.log"):
            if path.is_file():
                shutil.copyfile(path, logs / path.name)
    log = engine.read_text(encoding="utf-8", errors="replace")
    if ("jkxQ3Convert: pack-scene failed for jk2/pit" in log) != reject:
        raise RuntimeError(f"Unexpected pack-scene result in {logs / engine.name}")
    loose = [name for name, _ in scene_files(game)]
    if loose:
        raise ValueError(f"Packed export leaked loose files: {loose[:10]}")
    root = game / "products"
    return {path.relative_to(root).as_posix(): sha256_file(path) for path in root.rglob("*")
            if path.is_file() and path != root / "jkx-publish.lock"}


def packed_scenes(q4, base, logs, variant, members):
    with tempfile.TemporaryDirectory(prefix="pit-pack-", dir=resolved_root(SCRATCH)) as tmp:
        profile = Path(tmp)
        (profile / "cache").mkdir()
        root = profile / "jkx/products"
        published = export_pack(q4, base, profile, logs)
        _, length, digest = variant.rsplit(" ", 2)
        packs = {"maps_jk2_pit.pk4": members, "maps_jk2_pit2.pk4": {"maps/jk2/pit2.map": digest}}
        if published.keys() != packs.keys() | {"installation.cfg", "installation.sha256"}:
            raise ValueError(f"Unexpected scene products: {sorted(published)}")
        expected = [f"{published[name]}  {name}" for name in sorted(packs)]
        if (root / "installation.sha256").read_text(encoding="ascii").splitlines() != expected:
            raise ValueError("Incorrect scene package checksums")
        cfg = (root / "installation.cfg").read_text(encoding="utf-8")
        for name, contents in packs.items():
            if f'"{name}"' not in cfg:
                raise ValueError(f"Missing package record for {name}")
            scene = "jk2/pit2" if name.endswith("_pit2.pk4") else "jk2/pit"
            deps = [scene, "jk2/pit"] if scene.endswith("pit2") else [scene]
            receipt = "jkx.maprules.1\n" + "".join(
                f"{key} {sha256_file(RUNTIME / 'jkx/maprules' / (key + '.rules'))}\n" for key in deps)
            contents = {**contents, f"maps/{scene}.rules.sha256": hashlib.sha256(receipt.encode()).hexdigest()}
            with ZipFile(root / name) as archive:
                if sorted(archive.namelist()) != sorted(contents):
                    delta = sorted(set(archive.namelist()) ^ contents.keys())
                    raise ValueError(f"{name} has duplicate or mismatched members: {delta[:10]}")
                for entry in archive.infolist():
                    with archive.open(entry) as stream:
                        if hashlib.file_digest(stream, "sha256").hexdigest() != contents[entry.filename]:
                            raise ValueError(f"{name}/{entry.filename} differs from loose conversion")
                    if entry.filename == "maps/jk2/pit2.map" and entry.file_size != int(length):
                        raise ValueError("Incorrect Pit2 variant length")
            print(name, len(contents), "members", published[name], flush=True)
        empty = profile / "empty-base"
        empty.mkdir()
        if export_pack(q4, empty, profile, logs, reject=True) != published:
            raise ValueError("Failed Pit re-export changed the previous generation")


def run(q4, outcast, academy):
    logs = ROOT / ".tmp/jkx/setup-scenes" / datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S.%fZ")
    logs.mkdir(parents=True)
    print(logs, sha256_file(CLIENT), flush=True)
    bsp_hash, pit_hash, variant, members = loose_reference(q4, outcast, logs)
    with tempfile.TemporaryDirectory(prefix="scenes-", dir=resolved_root(SCRATCH)) as tmp:
        profile = Path(tmp)
        cache = profile / "cache"
        cache.mkdir()
        pit = profile / "jkx/maps/jk2/pit.map"
        # Use the same arguments as the setup worker after catalog expansion.
        command = ["+set", "jkx_worker", "1",
                   "+jkxQ3Convert", "--namespace", "jk2", "scene", "@jk2/pit", "0", "pit", str(outcast), "brush-world",
                   "+jkxQ3Convert", "test-pit-variant", str(pit),
                   "+jkxQ3Convert", "--namespace", "jk2", "waypoints", "@jk2/pit", "pit", str(outcast),
                   "+jkxQ3Convert", "--title", "jk3", "--namespace", "jk3", "sight-grid", "@jk3/yavin1b",
                   "yavin1b", str(academy)]
        for name in ("jk2/pit2", "jk2/kejim_base", "jk3/yavin1"):
            command.extend(("+jkxQ3Convert", "--namespace", "jk2", "scene", "@" + name, "0",
                            name.split("/")[1], str(outcast), "brush-world"))
        engine = profile / "jkx/logs/scenes.log"
        try:
            native_run(CLIENT, RUNTIME, q4, profile, cache, "scenes", command, 300, render_api="vulkan")
        finally:
            for path in (engine, profile / "scenes-process.log"):
                if path.is_file():
                    shutil.copyfile(path, logs / path.name)
        log = engine.read_text(encoding="utf-8", errors="replace")
        for name in ("jk2/pit2", "jk2/kejim_base", "jk3/yavin1"):
            if f"unavailable or invalid playable scene @{name} for jk2" not in log:
                raise RuntimeError(f"Missing whitelist rejection for {name}")
        if bsp_hash not in log or sha256_file(pit) != pit_hash or variant not in log:
            raise ValueError("Pit or Pit2 differs from a fresh loose BSP conversion")
        print("jk2/pit.map", pit_hash, variant)
        for path in ("jk2/pit.waypoints", "jk3/yavin1b.sightgrid"):
            generated = profile / "jkx/maps" / path
            reference = RUNTIME / "jkx/maps" / path
            print(path, sha256_file(generated))
            if sha256_file(generated) != sha256_file(reference):
                raise ValueError(f"{path} differs from staged reference")
    packed_scenes(q4, outcast, logs, variant, members)
    print("Setup scene checks passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ("q4", "outcast", "academy"):
        parser.add_argument("--" + key, required=True, type=Path)
    args = parser.parse_args()
    run(*(p.resolve(strict=True) for p in (args.q4, args.outcast, args.academy)))
