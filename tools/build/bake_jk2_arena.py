# Copyright (C) 2026 JKX
"""Compile and bake an existing editable JK2 arena without reimporting its source."""
import argparse
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[2]


def publish_items(game, profile, stem, bsp, outputs):
    import hashlib
    import json
    source = game / f"maps/jk2/{stem}.map"
    fragment = profile / f"maps/jk2/{stem}.items"
    identity = json.loads(source.with_suffix(".entities.json").read_text())["sourceBspSha256"]
    if hashlib.sha256(bsp.read_bytes()).hexdigest() != identity:
        raise ValueError("Arena and retail BSP differ")
    original = source.read_bytes()
    items = fragment.read_bytes()
    if b'"arena_item"' in original or b'"arena_item"' not in items:
        raise ValueError("Expected a pickup-free map and native item export")
    paths = [x for x in outputs if x.parts[0] in ("materials", "models", "textures", "source")]
    for x in paths:
        if (game / x).exists():
            raise FileExistsError(game / x)
    staged = source.with_suffix(".map.pending")
    with staged.open("xb") as stream:
        stream.write(original + b"\n" + items)
    moved = []
    try:
        for x in paths:
            (game / x).parent.mkdir(parents=True, exist_ok=True)
            (profile / x).rename(game / x)
            moved.append(x)
        if source.read_bytes() != original:
            raise RuntimeError("Arena changed during export")
        staged.replace(source)
    except BaseException:
        for x in reversed(moved):
            (game / x).rename(profile / x)
        staged.unlink(missing_ok=True)
        raise
    fragment.unlink()


def bake_arena(game, stem, q4, x, import_items=None):
    from convert_kejim_campaign import GRID_SUFFIXES, MAP_DIR, bake_scene_grid, native_run

    profile = ROOT / ".tmp/jkx/test-profiles/charge-light"
    cache = ROOT / ".tmp/jkx/runtime-cache"
    runtime = game.parent
    output = profile / MAP_DIR
    maps = runtime / MAP_DIR
    suffixes = (".proc", ".cm", *GRID_SUFFIXES)
    if not profile.is_dir() or not (profile / "jkx/configs").is_dir():
        raise FileNotFoundError(profile)
    output.mkdir(parents=True, exist_ok=True)
    for suffix in suffixes:
        if (output / (stem + suffix)).exists():
            raise FileExistsError(output / (stem + suffix))

    def run(label, command):
        label += "-arena"
        (profile / f"{label}-process.log").unlink(missing_ok=True)
        (profile / "jkx/logs" / f"{label}.log").unlink(missing_ok=True)
        return native_run(runtime / "jkx.exe", runtime, q4.resolve(), profile,
                          cache, label, ["+set", "s_noSound", "1", "+set", "win_xpos", str(x),
                                         "+set", "r_surfaceLights", "3", *command], 1200, visible=True)

    if import_items:
        bsp, retail = (path.resolve(strict=True) for path in import_items)
        scratch = profile / "jkx"
        def assets():
            return {p.relative_to(scratch) for folder in ("models", "textures", "materials", "source")
                    for p in (scratch / folder).rglob("*") if p.is_file()}
        before = assets()
        log = run(stem + "-items", ["+jkxQ3Convert", "--namespace", "jk2", "arena-items",
                                     str(bsp), stem, str(retail)])
        if f"wrote arena items for {stem}" not in log:
            raise RuntimeError("Arena item conversion failed")
        publish_items(game, scratch, stem, bsp, sorted(assets() - before))

    log = run(stem + "-compile", ["+dmap", "savePath", "shadowOpt", "1", "noAAS", "maps/jk2/" + stem])
    if "inside leafs" not in log or "leaked" in log.lower():
        raise RuntimeError(f"Check {stem} compile log for leaks")
    parked = []
    published = []
    try:
        for suffix in suffixes:
            path = maps / (stem + suffix)
            backup = profile / (stem + suffix + ".previous")
            if backup.exists():
                raise FileExistsError(backup)
            if path.exists():
                path.rename(backup)
                parked.append((path, backup))
        print(bake_scene_grid(run, profile, stem, bounces=1))
        for suffix in suffixes:
            path = maps / (stem + suffix)
            (output / (stem + suffix)).replace(path)
            published.append(path)
    except BaseException:
        for path in published:
            path.replace(output / path.name)
        for path, backup in parked:
            backup.replace(path)
        raise
    for _, backup in parked:
        backup.unlink()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True, help="Quake 4 installation")
    parser.add_argument("--x", type=int, required=True, help="Secondary display X")
    parser.add_argument("--import-items", type=Path, nargs=2, metavar=("BSP", "RETAIL_BASE"),
                        help="Import pickups once into an existing pickup-free arena before baking")
    parser.add_argument("stem")
    args = parser.parse_args()
    if not re.fullmatch(r"[a-z0-9_]+", args.stem):
        parser.error("Expected a JK2 map stem")
    game = ROOT / ".install/jkx"
    source = game / f"maps/jk2/{args.stem}.map"
    if not source.is_file() or not (game / f"def/jk2_{args.stem}.def").is_file():
        parser.error("Expected a staged JK2 arena and mapDef")
    bake_arena(game, args.stem, args.q4, args.x, args.import_items)


if __name__ == "__main__":
    main()
