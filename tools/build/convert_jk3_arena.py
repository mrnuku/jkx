"""Build Academy MP scenes with the native converter in the existing isolated profile."""
import argparse
import re
from pathlib import Path
from zipfile import ZipFile

from convert_kejim_campaign import bake_scene_grid, native_run, require_file
from convert_yavin import CONVERT, PROFILE, ROOT, RUNTIME, model_dependencies, promote_scene, read_member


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


def lighting_files(game, stem):
    material = game / f"materials/jk3/{stem}.mtr"
    if not material.exists():
        material = RUNTIME / f"jkx/materials/jk3/{stem}.mtr"
    keys = set(re.findall(rf"lights/jk3/{stem}/[\w.-]+\.tga\b", material.read_text()))
    keys.update(p.relative_to(game).as_posix() for p in (game / f"env/maps/jk3/{stem}").glob("area*_lightgrid_*.tga"))
    for key in keys:
        require_file(game / key)
    return keys


def model_cubes(game, installed, keys):
    """Native cubeMap names omit the six face suffixes and file extensions."""
    for key in keys:
        if not key.startswith("materials/jk3/md3_") or not key.endswith(".mtr"):
            continue
        path = game / key
        if not path.exists():
            path = installed / key
        for base in re.findall(r'(?im)^\s*cubeMap\s+"(textures/jk3/md3_[\w]+/[\w-]+)"', path.read_text()):
            for axis in ("px", "nx", "py", "ny", "pz", "nz"):
                yield f"{base}_{axis}.tga"


def publish(stem):
    """Promote only validated native outputs and dependencies used by this arena."""
    game = PROFILE / "jkx"
    installed = RUNTIME / "jkx"
    prefix = f"maps/jk3/{stem}"
    keys = {prefix + suffix for suffix in (".map", ".cm", ".proc", ".aas32", ".lightgrid", ".lightgridpack")}
    keys.add(f"def/jk3_{stem}.def")
    for key in keys:
        require_file(game / key)
    if (game / (prefix + ".lin")).exists():
        raise ValueError(f"Unresolved leak in {stem}")
    text = (game / (prefix + ".map")).read_text()
    if '"title" "jk3"' not in text or '"classname" "info_player_deathmatch"' not in text:
        raise ValueError("Expected Academy arena identity and starts")
    keys.update(lighting_files(game, stem))
    materials = game / "materials/jk3"
    keys.add(f"materials/jk3/{stem}.mtr")
    keys.update(p.relative_to(game).as_posix() for p in materials.glob(f"{stem}_*.mtr"))
    keys.update(p.relative_to(game).as_posix() for p in (game / "textures/jk3").glob(f"{stem}_*/**/*")
                if p.is_file())
    meshes = set(re.findall(r'"model" "(models/jk3/[\w./-]+\.(?:lwo|md3))"', text))
    if any(".." in key.split("/") for key in meshes):
        raise ValueError("Invalid arena model path")
    keys.update(meshes)
    keys.update(model_dependencies(game, [game / key for key in meshes if (game / key).exists()], installed))
    keys.update(set(model_cubes(game, installed, keys)))
    fresh = []
    for key in sorted(keys):
        target = installed / key
        source = game / key
        if target.exists():
            if key.startswith("maps/") or (source.exists() and source.read_bytes() != target.read_bytes()):
                raise FileExistsError(target)
            continue
        require_file(source)
        fresh.append(key)
    promote_scene(game, installed, fresh, {}, ROOT / ".tmp/jkx" / f"{stem}-published.json")
    print(f"Published {len(fresh)} arena files for jk3/{stem} plus shared images")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--academy", type=Path, required=True)
    parser.add_argument("--map", choices=["ffa3", "ffa1", "ffa2", "ffa4", "ffa5"], default="ffa3")
    parser.add_argument("step", choices=["scene", "compile", "grid", "publish"])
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
                          PROFILE, ROOT / ".tmp/jkx/runtime-cache", label, ["+set", "s_noSound", "1", "+set", "com_showFPS", "1",
                                        "+set", "com_showLightCount", "1", *command], 1800,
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
    elif args.step == "publish":
        publish(stem)
    else:
        print(bake_scene_grid(run, PROFILE, stem, map_dir=maps.relative_to(PROFILE), bounces=1))


if __name__ == "__main__":
    main()
