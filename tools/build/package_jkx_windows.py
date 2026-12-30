# Copyright (C) 2026 JKX
"""Build the standalone Windows JKX player ZIP from the staged Release runtime."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import struct
import tempfile
from zipfile import ZIP_DEFLATED, ZipFile

import convert_kejim_campaign as campaign
from build_jkx_pack import verify_documents, verify_project_pack
from jkx_runtime import WINDOWS_CLIENT, WINDOWS_ICON, module_filename
from jkx_version import archive_name
from openq4_pak import OPENQ4_CONTENT_PACKS
from windows_runtime import _read_pe_import_names

ROOT = Path(__file__).resolve().parents[2]
TEMPLATES = ROOT / "tools/release/jkx"
GAME_DLL = module_filename("win32")
FILES = (
    WINDOWS_CLIENT, WINDOWS_ICON, "renderer-gl_x64.dll", "OpenAL32.dll",
    f"baseoq4/{GAME_DLL}", "baseoq4/mod.json",
    # Match ValidateOpenQ4Paks. JKX can omit the bulk Q4 grids and loadscreens
    # but the engine verifies every other pack even when playing a mod.
    *(f"baseoq4/{pack.name}" for pack in OPENQ4_CONTENT_PACKS if not (pack.client_only and pack.bulk)),
    f"jkx/{GAME_DLL}", "jkx/mod.json", "jkx/jkx.pk4",
)
VULKAN = "renderer-vk_x64.dll"
INFERENCE = "jkx-inference.dll"
UPSCALE_PACK = "jkx/jkx_upscale.pk4"
UPSCALE_SHA256 = "8fdf0e8f0f53452e227abc037b336d037c66817425702bebe3d0c037cf6cce4e"
SYSTEM_DLLS = frozenset("""
    advapi32 bcrypt comdlg32 crypt32 dbghelp dwmapi gdi32 imm32 iphlpapi kernel32 msvcrt
    ntdll ole32 oleaut32 opengl32 psapi rpcrt4 setupapi shell32 shlwapi ucrtbase user32
    userenv version winhttp winmm ws2_32
""".split())


def runtime_members(runtime, on_demand):
    """Verify direct and transitive PE imports without loading any of the binaries."""
    names = [*FILES]
    verify_project_pack(runtime / "jkx/jkx.pk4", ROOT / "content/jkx")
    for member in names:
        if member.startswith("baseoq4/") and member.endswith(".pk4"):
            with ZipFile(runtime / member) as pack:
                verify_documents(pack, ROOT / "content/baseoq4" / Path(member).stem)
    if on_demand:
        names.append(VULKAN)
    if INFERENCE in _read_pe_import_names(runtime / WINDOWS_CLIENT):
        names.append(INFERENCE)
    local = {name.lower() for name in names if "/" not in name}
    prerequisites = set()
    for name in names:
        path = runtime / name
        if not path.is_file() or path.is_symlink() or not path.stat().st_size:
            raise ValueError(f"Missing or invalid staged file: {path}")
        if path.suffix not in {".dll", ".exe"}:
            continue
        imports = _read_pe_import_names(path)
        with path.open("rb") as stream:
            stream.seek(0x3c)
            stream.seek(int.from_bytes(stream.read(4), "little"))
            if not imports or stream.read(6) != b"PE\0\0\x64\x86":
                raise ValueError(f"Expected Windows x64 binary: {path}")
        for dll in imports - local:
            if dll.startswith(("api-ms-win-", "ext-ms-win-")) or dll.removesuffix(".dll") in SYSTEM_DLLS:
                continue
            if re.fullmatch(r"(?:msvcp|vcomp|vcruntime)140(?:_[12])?\.dll", dll):
                prerequisites.add(dll)
            else:
                raise ValueError(f"Unresolved release dependency: {name} imports {dll}")
    if prerequisites:
        print("Requires Microsoft Visual C++ x64 Redistributable:", ", ".join(sorted(prerequisites)))
    # ValidateOpenQ4Paks uses the MD5 strings compiled into this exact executable.
    # Don't distribute an incrementally staged mixture which fails at first start.
    client = (runtime / WINDOWS_CLIENT).read_bytes()
    for spec in OPENQ4_CONTENT_PACKS:
        member = f"baseoq4/{spec.name}"
        if member in names:
            with (runtime / member).open("rb") as stream:
                digest = hashlib.file_digest(stream, "md5").hexdigest()
            if digest.encode("ascii") not in client:
                raise ValueError(f"{member} does not match the staged {WINDOWS_CLIENT} pack table")
    return names


def recipe():
    phases = []

    def phase(name, commands, outputs):
        phases.append(dict(name=name, commands=commands, outputs=outputs))

    retail = "@retail@"
    def convert(command, *args):
        return ["jkxQ3Convert", command, *args]

    phase("jk2-movement", [convert("--title", "jk2", "movement-media", retail)],
          ["materials/jk2_movement.mtr", "sound/jk2_movement.sndshd"])
    phase("disintegration", [convert("--title", "jk2", "campaign-assets", retail, "disintegration")],
          ["materials/jk2/disintegration.mtr", "effects/jk2/disruptor_death_smoke.fx"])
    phase("jk2-arena-text", [convert("--title", "jk2", "arena-text", retail)],
          campaign.arena_text_outputs("jk2", loose=False))
    phase("jk2-hud-holdables", [convert("jk2-hud-holdables", retail)],
          ["materials/jk2/holdables.mtr", "textures/jkx/gfx/hud/i_icon_seeker.tga",
           "textures/jkx/gfx/hud/i_icon_shieldwall.tga",
           *(f"strings/{language}_jk2_holdables_datapad.lang"
             for language in ("english", "british", "french", "german", "italian", "spanish"))])
    phase("outcast-gameplay-sounds", [convert("--title", "jk2", "outcast-gameplay-sounds", retail)],
          campaign.OUTCAST_GAMEPLAY_SOUNDS)
    phase("outcast-saber-sounds", [convert("--title", "jk2", "outcast-saber-sounds", retail)],
          campaign.OUTCAST_SABER_SOUNDS)
    phase("jan", [convert(cmd, retail) for cmd in
                  ("jk2-gameplay-facial-poses", "jk2-jan-gameplay")], ["def/jan_gameplay_media.def"])
    phase("force-puff", [convert("jk2-force-puff", retail)], ["textures/jk2/gfx/effects/force_push.jpg"])
    for name, items in campaign.PHASES.items():
        phase(name, [convert(cmd, *([] if cmd in campaign.NO_RETAIL_ARGUMENT else [retail]))
                     for cmd, _ in items], [path for _, path in items] +
              [campaign.ADDITIONAL_OUTPUTS[cmd] for cmd, _ in items if cmd in campaign.ADDITIONAL_OUTPUTS] +
              [path for cmd, _ in items if cmd == "jk2-player-saber" for path in campaign.PLAYER_SABER_SOUNDS])
    # Triggered NPCs resolve the same profiles as free-standing duelists.
    # Publish the full native jk2Duelists set before importing any scene.
    for actor in ("tavion", "luke", "desann", "reborn", "rebornacrobat", "rebornforceuser",
                  "rebornfencer", "rebornboss", "shadowtrooper", "shadowtrooper2", "jedi",
                  "jedi2", "jeditrainer"):
        phase(actor, [convert("jk2-" + actor, retail)], ["def/" + actor + ".def"])
    phase("duel-media", [convert(cmd, retail) for cmd in ("jk2-jedi-voices", "jk2-force-crystal")],
          ["def/jedi_voices.def", "models/jk2/forcegem.files"])
    args = [retail, campaign.PAS + ".glm", campaign.PAS + ".gla"]
    phase("psgun", [convert("skeletal-skin", *args, "-", "psgun")] + [
        convert("skeletal-anim", *args, "psgun_" + name, *map(str, values))
        for name, values in campaign.PAS_CLIPS.items()], ["models/jk2/psgun.md5mesh"])
    phase("turret_chair", [convert("jk2-turret-chair", retail)],
          ["models/jk2/turret_chair.md5mesh", "models/jk2/turret_chair_idle.md5anim",
           "models/jk2/turret_chair_fire.md5anim"])
    phase("movies", [convert("roq", retail, "video/" + name + ".roq", name)
                     for name in ("jk0101", "jk0101_sw", "outcast")], ["video/jk2/jk0101.roq","video/jk2/jk0101_sw.roq","video/jk2/outcast.roq"])
    maps = {}
    # Standalone Post must not require a compiled Base destination.
    stem = campaign.STEMS["post"]
    args = campaign.scene_arguments(Path(retail), "post", Path("@bsp@"), campaign.GROUPED_GRID_LIGHTING,
                                    link_base=False)
    maps[stem] = {"commands": [[args[0][1:], *args[1:]]], "sha256": campaign.MAP_HASHES["post"]}
    maps["pit"] = {"commands": [convert("--namespace", "jk2", "scene", "@bsp@", "0", "pit", retail, "brush-world")]}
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


def _file_hash(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def _grid_generations(setup, names):
    """Reproduce InstalledRecipe's generation key from the verified title inputs."""
    from jkx_catalog import MAP_LIST, catalog, lighting_maps, map_rows

    recipes = dict(re.findall(r'^(?:map|setup) "([^"]+)" "([a-f0-9]{64})" \{', catalog(), re.M))
    parents = {row.name: row.source for row in map_rows(MAP_LIST.read_text(encoding="ascii")) if row.derived}
    if not set(names) <= set(lighting_maps()) or len(set(names)) != len(names):
        raise ValueError(f"Unknown or duplicate installed maps: {names}")
    root = setup / "content/jkx"
    records = {}
    for line in (root / "installation.sha256").read_text(encoding="ascii").splitlines():
        match = re.fullmatch(r'([a-f0-9]{64})  ([a-z0-9_]+\.pk4)', line)
        if not match or match[2] in records:
            raise ValueError(f"Invalid installed package checksum: {line}")
        records[match[2]] = match[1]
    verified = set()
    generations = {}
    for name in names:
        title = name.split("/")[0]
        scene = f"maps_{title}.pk4"
        required = {scene, "assets_jkx0.pk4", "assets_jkx3.pk4",
                    *(f"assets_{title}{i}.pk4" for i in range(4))}
        if not required <= records.keys():
            raise ValueError(f"Incomplete installed package set for {name}")
        recipe = recipes[parents.get(name, name)]
        key = hashlib.sha256(f"jkx.compile.3\n{name}\n{recipe}\n".encode("ascii"))
        for leaf, digest in records.items():
            if leaf != scene and not leaf.startswith((f"assets_{title}", "assets_jkx")):
                continue
            if leaf not in verified:
                if _file_hash(root / leaf) != digest:
                    raise ValueError(f"Stale installed package: {leaf}")
                verified.add(leaf)
            if leaf == scene:
                # The verified bank carries the converter's per-scene input
                # digest. Match InstalledScene.inl for older banks without it.
                with ZipFile(root / scene) as archive:
                    receipt = f"maps/{name}.rules.sha256"
                    if receipt in archive.namelist():
                        with archive.open(receipt) as stream:
                            header = re.fullmatch(rb"compile ([a-f0-9]{64})\n", stream.read(73))
                        if header:
                            digest = "scene " + header[1].decode("ascii")
            key.update(f"{digest}  {leaf}\n".encode("ascii"))
        member = f"maps/{name}.map"
        with ZipFile(root / scene) as archive:
            if archive.namelist().count(member) != 1 or not archive.getinfo(member).file_size:
                raise ValueError(f"Expected one installed map: {member}")
            with archive.open(member) as stream:
                source = hashlib.file_digest(stream, "sha256")
        key.update(source.digest())
        generations[name] = (setup / "maps" / key.hexdigest(), source.hexdigest())
    return generations


def _prepared_grid(directory, name):
    """Require the local bake phase as well as a complete native compile receipt."""
    key = directory.name
    for phase in ("done-0", "done--1"):
        if not (directory / phase).is_file() or (directory / phase).read_bytes() != key.encode("ascii"):
            raise ValueError(f"Stale {phase} receipt for {name}")
    lines = (directory / "manifest").read_text(encoding="utf-8").splitlines()
    if not lines or lines[0] != key or lines[-1] != f"complete {key}":
        raise ValueError(f"Incomplete prepared manifest for {name}")
    base = directory / "jkx"
    stem = f"maps/{name}"
    required = {f"{stem}.{suffix}" for suffix in ("proc", "cm", "aas32", "lightgrid", "lightgridpack")}
    if any((base / f"{stem}.{suffix}").exists() for suffix in ("map", "lin", "procc")):
        raise ValueError(f"Unexpected loose map, leak or stale geometry for {name}")
    members = {}
    for line in lines[1:-1]:
        match = re.fullmatch(r'([a-f0-9]{64}) "([^"\\:]+)"', line)
        if not match or any(part in ("", ".", "..") for part in match[2].split("/")) or match[2] in members:
            raise ValueError(f"Invalid prepared manifest row for {name}: {line}")
        path = base / match[2]
        if not path.resolve(strict=True).is_relative_to(base.resolve()) or _file_hash(path) != match[1]:
            raise ValueError(f"Changed prepared input: {path}")
        members[match[2]] = match[1]
    if not required <= members.keys():
        raise ValueError(f"Missing prepared outputs for {name}: {sorted(required - members.keys())}")
    geometry = set()
    for suffix, magic in (("proc", b"PROC"), ("cm", b"CM"), ("aas32", b"DewmAAS")):
        with (base / f"{stem}.{suffix}").open("rb") as stream:
            header = stream.read(128).split()
        if (len(header) < 3 or header[0] != magic or not header[2].isdigit()
                or len(header[2]) > 10 or int(header[2]) > 0xffffffff):
            raise ValueError(f"Invalid compiled {suffix} header for {name}")
        geometry.add(header[2])
    if len(geometry) != 1:
        raise ValueError(f"Mixed compiled geometry for {name}")
    return base / stem, members


def build_lighting(target, names, maps):
    """Keep prebaked lighting outside the VFS until setup matches a converted map."""
    names = tuple(names)
    prepared = _grid_generations(maps, names) if (maps / "content").exists() or (maps / "maps").exists() else {}
    rows = []
    with ZipFile(target, "x", ZIP_DEFLATED, compresslevel=6) as grids:
        for name in names:
            if prepared:
                directory, map_hash = prepared[name]
                source, members = _prepared_grid(directory, name)
            else:
                source = (maps / name).with_suffix(".map")
                if not source.with_suffix(".lightgridpack").exists():
                    continue
                map_hash = _file_hash(source)
            packed = source.with_suffix(".lightgridpack")
            metadata = source.with_suffix(".lightgrid").read_bytes()
            if not 20 < packed.stat().st_size <= 256 * 1024**2:
                raise ValueError(f"Invalid grid size for {name}")
            pack = packed.read_bytes()
            pack_hash = hashlib.sha256(pack).hexdigest()
            member = f"maps/{name}.lightgridpack"
            if prepared and (pack_hash != members[member] or
                             hashlib.sha256(metadata).hexdigest() != members[f"maps/{name}.lightgrid"]):
                raise ValueError(f"Changed bake during packaging for {name}")
            metadata = metadata.decode("utf-8")
            if (pack[:8] != b"LGPK\x02\0\0\0"
                    or (prepared and not metadata.startswith("LGRID 8"))
                    or f'map "maps/{name}"' not in metadata or " bounces 2 " not in metadata
                    or f"settingshash 0x{struct.unpack_from('<I', pack, 16)[0]:08x}" not in metadata.lower()
                    or (not prepared and source.stat().st_mtime_ns > packed.stat().st_mtime_ns)):
                raise ValueError(f"Invalid or stale two-bounce grid for {name}")
            rows.append(f'grid "{name}" "{map_hash}" "{pack_hash}" "{member}"\n')
            grids.writestr(member, pack)
        if not rows:
            raise ValueError(f"No catalog grids under {maps} (expected jk2/ or jk3/)")
        grids.writestr("index.cfg", "".join(rows))


def add_on_demand(archive, temp, args):
    from jkx_catalog import catalog, lighting_maps

    archive.writestr("jkx/catalog.cfg", catalog())
    archive.write(args.runtime / VULKAN, VULKAN)
    if args.baked_maps:
        grids = temp / "grids.pk4"
        build_lighting(grids, lighting_maps(), args.baked_maps)
        archive.write(grids, "lighting/grids.pk4", compress_type=0)
    if args.upscale_pack:
        if _file_hash(args.upscale_pack) != UPSCALE_SHA256:
            raise ValueError("Expected the verified tools/build/upscale/package.py output")
        archive.write(args.upscale_pack, UPSCALE_PACK, compress_type=0)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--runtime", type=Path, default=ROOT / ".install")
    parser.add_argument("--pit2", type=Path, default=ROOT / ".install/jkx/maps/jk2/pit2.map")
    parser.add_argument("--on-demand", action="store_true", help="Package native setup and map recipes")
    parser.add_argument("--upscale-pack", type=Path, help="Include the verified optional jkx_upscale.pk4")
    parser.add_argument("--baked-maps", type=Path, help="For --on-demand, a prepared setup root or loose jkx/maps. Otherwise jkx/maps/jk2")
    parser.add_argument("--output", type=Path, help="defaults to builddir/jkx-<version>-windows-x64.zip")
    parser.add_argument("--test-install", type=Path, metavar="EMPTY_DIRECTORY",
                        help="extract this ZIP, run retail setup and enter each packaged map on Windows")
    args = parser.parse_args()
    if args.upscale_pack and not args.on_demand:
        parser.error("--upscale-pack requires --on-demand")
    if args.on_demand and args.test_install:
        parser.error("--test-install exercises the PowerShell installer only")
    if not args.on_demand and not args.pit2.exists():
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
    members = runtime_members(args.runtime, args.on_demand)
    if args.upscale_pack and INFERENCE not in members:
        parser.error("--upscale-pack requires an inference-enabled Windows client")
    with tempfile.TemporaryDirectory(dir=args.output.parent) as temp:
        product = Path(temp) / args.output.name
        with ZipFile(product, "x", ZIP_DEFLATED, compresslevel=1) as archive:
            if args.on_demand:
                add_on_demand(archive, Path(temp), args)
            else:
                plan = recipe()
                archive.write(args.pit2, "pit2.map")
                if args.baked_maps:
                    grids = Path(temp) / "jkx_grids.pk4"
                    build_grids(grids, plan, args.baked_maps, args.pit2)
                    archive.write(grids, "jkx/jkx_grids.pk4", compress_type=0)
            for rule in sorted((ROOT / "content/jkx/maprules").rglob("*.rules")):
                archive.write(rule, rule.relative_to(ROOT / "content").as_posix())
            for name in members:
                if name != VULKAN:  # already emitted by add_on_demand
                    archive.write(args.runtime / name, name)
            for name in ("LICENSE", "LICENSING.md", "CONTRIBUTORS.md"):
                archive.write(ROOT / name, name)
            for path in sorted((ROOT / "LICENSES").rglob("*")):
                if path.is_file() and not path.is_symlink() and path.suffix.lower() in {".txt", ".rtf"}:
                    archive.write(path, path.relative_to(ROOT))
            if not args.on_demand:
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
