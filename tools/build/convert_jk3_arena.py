"""Build Academy MP scenes with the native converter in the existing isolated profile."""
import argparse
from pathlib import Path
from zipfile import ZipFile

from convert_kejim_campaign import bake_scene_grid, native_run, require_file
from convert_yavin import CONVERT, PROFILE, ROOT, RUNTIME, read_member


def source(base, stem):
    key = f"maps/mp/{stem}.bsp"
    member = None
    for archive in sorted(base.glob("assets*.pk3")):
        with ZipFile(archive) as assets:
            names = [name for name in assets.namelist() if name.casefold() == key]
            if len(names) > 1:
                raise ValueError(f"Ambiguous {key} in {archive}")
            if names:
                member = archive, names[0]
    if not member:
        raise FileNotFoundError(key)
    path = ROOT / ".tmp/jkx" / f"{stem}.bsp"
    path.write_bytes(read_member(member))
    return path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--academy", type=Path, required=True)
    parser.add_argument("--map", choices=["ffa3", "ffa1", "ffa2", "ffa4", "ffa5"], default="ffa3")
    parser.add_argument("step", choices=["scene", "compile", "grid"])
    args = parser.parse_args()
    base = args.academy.resolve(strict=True)
    stem = args.map
    maps = PROFILE / "jkx/maps/jk3"

    def run(label, command):
        for log in (PROFILE / f"{label}-process.log", PROFILE / f"jkx/logs/{label}.log"):
            if log.exists():
                log.replace(log.with_suffix(".previous.log"))
        print(label, flush=True)
        return native_run(RUNTIME / "openQ4-client_x64.exe", RUNTIME, args.q4.resolve(strict=True),
                          PROFILE, ROOT / ".tmp/jkx/runtime-cache", label, command, 1800,
                          visible=True, cinematics=args.step == "grid")

    if args.step == "scene":
        run(f"{stem}-scene", CONVERT + ["scene", str(source(base, stem)), "0", stem, str(base),
                                        "trim-lights", "8", "64", "surface-lights", "group-points", "brush-world"])
        require_file(maps / f"{stem}.map")
        require_file(PROFILE / f"jkx/def/jk3_{stem}.def")
    elif args.step == "compile":
        log = run(f"{stem}-compile", ["+dmap", "savePath", "shadowOpt", "1", f"jk3/{stem}"])
        if "seconds to create AAS" not in log or (maps / f"{stem}.lin").exists():
            raise RuntimeError(f"Check flood and AAS for {stem}")
        for suffix in ("proc", "cm", "aas32"):
            require_file(maps / f"{stem}.{suffix}")
    else:
        print(bake_scene_grid(run, PROFILE, stem, map_dir=maps.relative_to(PROFILE), bounces=1))


if __name__ == "__main__":
    main()
