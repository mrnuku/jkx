"""Compile and bake an existing editable JK2 arena without reimporting its source."""
import argparse
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[2]


def bake_arena(game, stem, q4, x):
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
        return native_run(runtime / "openQ4-client_x64.exe", runtime, q4.resolve(), profile,
                          cache, label, ["+set", "s_noSound", "1", "+set", "win_xpos", str(x),
                                         "+set", "r_surfaceLights", "3", *command], 1200, visible=True)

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
    parser.add_argument("stem")
    args = parser.parse_args()
    if not re.fullmatch(r"[a-z0-9_]+", args.stem):
        parser.error("Expected a JK2 map stem")
    game = ROOT / ".install/jkx"
    source = game / f"maps/jk2/{args.stem}.map"
    if not source.is_file() or not (game / f"def/jk2_{args.stem}.def").is_file():
        parser.error("Expected a staged JK2 arena and mapDef")
    bake_arena(game, args.stem, args.q4, args.x)


if __name__ == "__main__":
    main()
