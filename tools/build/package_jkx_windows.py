"""Build the standalone Windows JKX player ZIP from the staged Release runtime."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import struct
import tempfile
from zipfile import ZIP_DEFLATED, ZipFile

import convert_kejim_campaign as campaign
from jkx_runtime import WINDOWS_CLIENT, WINDOWS_ICON, module_filename
from jkx_version import archive_name

ROOT = Path(__file__).resolve().parents[2]
TEMPLATES = ROOT / "tools/release/jkx"
GAME_DLL = module_filename("win32")
FILES = (
    WINDOWS_CLIENT, WINDOWS_ICON, "renderer-gl_x64.dll", "OpenAL32.dll",
    f"baseoq4/{GAME_DLL}", "baseoq4/mod.json", "baseoq4/pak0.pk4",
    f"jkx/{GAME_DLL}", "jkx/mod.json", "jkx/jkx.pk4",
)


def recipe():
    phases = []

    def phase(name, commands, outputs):
        phases.append(dict(name=name, commands=commands, outputs=outputs))

    retail = "@retail@"
    def convert(command, *args):
        return ["jkxQ3Convert", command, *args]

    phase("jk2-movement", [convert("--title", "jk2", "movement-media", retail)],
          ["materials/jk2_movement.mtr", "sound/jk2_movement.sndshd"])
    phase("sound", [convert("sound", retail, path, cue) for cue, path in {
        **campaign.JEDI_SOUND_CUES, "baton_idle": "sound/weapons/baton/idle.wav",
        "energy_crackle": "sound/effects/energy_crackle.wav",
        "use_sentry": "sound/player/use_sentry.mp3",
    }.items()], ["sound/jk2/lightning_loop.wav", "sound/jk2/use_sentry.wav"])
    phase("jan", [convert(cmd, retail) for cmd in
                  ("jk2-gameplay-facial-poses", "jk2-jan-gameplay")], ["def/jan_gameplay_media.def"])
    phase("force-puff", [convert("jk2-force-puff", retail)], ["textures/jk2/force_push.jpg"])
    for name, items in campaign.PHASES.items():
        phase(name, [convert(cmd, *([] if cmd in campaign.NO_RETAIL_ARGUMENT else [retail]))
                     for cmd, _ in items], [path for _, path in items] +
              [campaign.ADDITIONAL_OUTPUTS[cmd] for cmd, _ in items if cmd in campaign.ADDITIONAL_OUTPUTS])
    for actor in ("tavion", "luke", "desann", "reborn"):
        phase(actor, [convert("jk2-" + actor, retail)], ["def/" + actor + ".def"])
    phase("duel-media", [convert(cmd, retail) for cmd in ("jk2-jedi-voices", "jk2-force-crystal")],
          ["def/jedi_voices.def", "models/jk2/forcegem.files"])
    for source, model, clips in (
        (campaign.PAS, "psgun", campaign.PAS_CLIPS),
        (campaign.CHAIR, "turret_chair", {"idle": (0, 1, 1), "fire": (0, 3, 12)}),
    ):
        args = [retail, source + ".glm", source + ".gla"]
        phase(model, [convert("skeletal-skin", *args, "-", model)] + [
            convert("skeletal-anim", *args, model + "_" + name, *map(str, values))
            for name, values in clips.items()], ["models/jk2/" + model + ".md5mesh"])
    phase("movies", [convert("roq", retail, "video/" + name + ".roq", name)
                     for name in ("jk0101", "jk0101_sw")], ["video/jk2/jk0101.roq","video/jk2/jk0101_sw.roq"])
    maps = {}
    # Standalone Post must not require a compiled Base destination.
    stem = campaign.STEMS["post"]
    args = campaign.scene_arguments(Path(retail), "post", Path("@bsp@"), campaign.GROUPED_GRID_LIGHTING,
                                    link_base=False)
    maps[stem] = {"commands": [[args[0][1:], *args[1:]]], "sha256": campaign.MAP_HASHES["post"]}
    for cmd, tail in (("sight-grid", []), ("waypoints", [retail])):
        maps[stem]["commands"].append(convert("--namespace", "jk2", cmd, "@bsp@", stem, *tail))
    # Pit uses the retail point lights and its standalone Tavion player setup.
    maps["pit"] = {"commands": [convert("--namespace", "jk2", "scene", "@bsp@", "0", "pit", retail, "brush-world"),
                                convert("--namespace", "jk2", "waypoints", "@bsp@", "pit", retail)]}
    maps["pit2"] = {"source": "pit2.map"}
    return {"phases": phases, "maps": maps}


def build_grids(target, plan, baked_maps, pit2):
    with ZipFile(target, "x", ZIP_DEFLATED, compresslevel=6) as pk4:
        for stem, spec in plan["maps"].items():
            source = pit2 if stem == "pit2" else baked_maps / (stem + ".map")
            metadata = source.with_suffix(".lightgrid").read_text(encoding="utf-8")
            pack = source.with_suffix(".lightgridpack").read_bytes()
            if (len(pack) <= 20 or pack[:4] != b"LGPK" or
                    f'map "maps/jk2/{stem}"' not in metadata or " bounces 2 " not in metadata or
                    f"settingshash 0x{struct.unpack_from('<I', pack, 16)[0]:08x}" not in metadata.lower() or
                    source.stat().st_mtime_ns > source.with_suffix(".lightgridpack").stat().st_mtime_ns):
                raise ValueError(f"Invalid or stale two-bounce grid for {stem}")
            spec["gridMapHash"] = hashlib.sha256(source.read_bytes()).hexdigest()
            pk4.writestr(f"maps/jk2/{stem}.lightgridpack", pack)
    plan["gridPackHash"] = hashlib.sha256(target.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--runtime", type=Path, default=ROOT / ".install")
    parser.add_argument("--pit2", type=Path, default=ROOT / ".install/jkx/maps/jk2/pit2.map")
    parser.add_argument("--baked-maps", type=Path, help="Include two-bounce grids from a completed setup's content/jkx/maps/jk2 and the Pit2 source directory")
    parser.add_argument("--output", type=Path, help="defaults to builddir/jkx-<version>-windows-x64.zip")
    parser.add_argument("--test-install", type=Path, metavar="EMPTY_DIRECTORY",
                        help="extract this ZIP, run retail setup and enter each packaged map on Windows")
    args = parser.parse_args()
    if not args.pit2.exists():
        from pit2_map import ensure
        ensure(args.pit2)
    default_name = archive_name(args.runtime / "jkx/mod.json")
    if args.output is None:
        args.output = ROOT / "builddir" / default_name
    if args.test_install and (os.name != "nt" or
                              (args.test_install.exists() and
                               (not args.test_install.is_dir() or any(args.test_install.iterdir())))):
        parser.error("--test-install requires Windows and a new or empty directory")
    args.output.parent.mkdir(exist_ok=True, parents=True)
    if args.output.exists():
        parser.error("Choose a new ZIP filename")
    with tempfile.TemporaryDirectory(dir=args.output.parent) as temp:
        product = Path(temp) / args.output.name
        plan = recipe()
        with ZipFile(product, "x", ZIP_DEFLATED, compresslevel=1) as archive:
            archive.write(args.pit2, "pit2.map")
            if args.baked_maps:
                grids = Path(temp) / "jkx_grids.pk4"
                build_grids(grids, plan, args.baked_maps, args.pit2)
                archive.write(grids, "jkx/jkx_grids.pk4", compress_type=0)
            if b"jkx-inference.dll" in (args.runtime / WINDOWS_CLIENT).read_bytes().lower():
                archive.write(args.runtime / "jkx-inference.dll", "jkx-inference.dll")
            for name in FILES:
                archive.write(args.runtime / name, name)
            for name in ("LICENSE", "LICENSING.md", "CONTRIBUTORS.md"):
                archive.write(ROOT / name, name)
            for path in sorted((ROOT / "LICENSES").rglob("*")):
                if path.is_file():
                    archive.write(path, path.relative_to(ROOT))
            for path in sorted(TEMPLATES.iterdir()):
                archive.write(path, path.name)
            archive.writestr("conversion.json", json.dumps(plan, indent=2))
        product.rename(args.output)
    with args.output.open("rb") as stream:
        print(hashlib.file_digest(stream, "sha256").hexdigest(), args.output, flush=True)
    if args.test_install:
        install = args.test_install.resolve()
        install.mkdir(parents=True, exist_ok=True)
        with ZipFile(args.output) as archive:
            archive.extractall(install)
        run = ["powershell.exe", "-NoProfile", "-ExecutionPolicy", "Bypass", "-STA",
               "-File", str(install / "JKX.ps1")]
        subprocess.run([*run, "-Setup"], cwd=install, check=True)
        for stem in json.loads((install / "conversion.json").read_text(encoding="utf-8"))["maps"]:
            print(f"Checking gameplay in {stem}", flush=True)
            subprocess.run([*run, "-Map", stem, "-SmokeTest"], cwd=install, check=True)


if __name__ == "__main__":
    main()
