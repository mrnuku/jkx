# Copyright (C) 2026 JKX
"""Convert Kejim into an isolated profile or refresh its stable staged runtime."""

from __future__ import annotations

import argparse
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import re
import shutil
import subprocess
import sys
import tempfile
from zipfile import ZipFile


# Some offline fixtures load this file through runpy without its script directory.
if str(Path(__file__).resolve().parent) not in sys.path:
    sys.path.insert(0, str(Path(__file__).resolve().parent))
from jkx_sources import retail_archives
from loose_map import guard as guard_loose_map

ROOT = Path(__file__).resolve().parents[2]
STEMS = {"base": "kejim_base", "post": "kejim_post"}
MAP_HASHES = {
    "base": "fc08f6e381a374b6df84a6613392b93b5c944dafb75accce9b0d09fd5a023ee6",
    "post": "7758dd300182c96fc99bba3aa65ef2fba48daacf77d10a66af3c98429725fa48",
}
MAP_DIR = Path("jkx/maps/jk2")
POST_MAP_DIR = Path("jkx/maps/jk2")
ASSET_NAMESPACE = "jk2"
COMPILED_SUFFIXES = {"base": (".proc", ".cm", ".aas32"),
                     "post": (".proc", ".cm", ".aas32", ".aas_probe")}
MAX_BSP = 32 * 1024 * 1024
PAS = "models/items/psgun"
# pas_think plays frames [0, 11) at 0.8 of Ghoul2's 20 Hz and holds the last.
PAS_CLIPS = {"packed": (0, 1, 1), "deploy": (0, 11, 16), "idle": (10, 1, 1)}
WEAPON_EFFECT_MEDIA = ("models/jk2/demp2_shell.lwo", "textures/jkx/gfx/effects/plasma.jpg",
                  "materials/jk2/demp2_shell.mtr", "effects/jk2/demp2_shell_1300_2.fx",
                        "effects/jk2/demp2_shell_1300_4.fx",
                        "effects/jk2/demp2_shell_1300_6.fx",
                        "effects/jk2/demp2_shell_800_2.fx",
                        "effects/jk2/demp2_shell_800_4.fx",
                        "effects/jk2/demp2_shell_800_6.fx",
                  "textures/jk2/disruptor_redline.jpg", "textures/jk2/disruptor_whiteline.jpg",
                  "materials/jk2/disruptor_lines.mtr", "effects/jk2/disruptor_main_sp.fx",
                        "effects/jk2/disruptor_main_mp.fx",
                        "effects/jk2/disruptor_alt.fx",
                        "effects/jk2/disruptor_full.fx")
PHASES = {
    "foundation": (
        ("jk2-e11-effects", "def/e11_effects.def"),
        ("jk2-npc-voices", "def/npc_voices.def"),
        ("jk2-npc-footsteps", "sound/footsteps.sndshd"),
        ("jk2-mp-splashes", "sound/jk2_mp_splash.sndshd"),
        ("jk2-anim-sounds", "sound/jk2_animation.sndshd"),
        ("jk2-victory", "sound/jk2_victory.sndshd"),
        ("jk2-shuttle-guards", "def/shuttle_guards.def"),
        ("jk2-facial-poses", "models/jk2/face_dead.md5anim"),
        ("jk2-bridge-actors", "def/cinematic_actors.def"),
        ("jk2-cinematic2-actors", "def/cinematic2_actors.def"),
        ("jk2-cinematic3-actors", "def/cinematic3_actors.def"),
        ("jk2-cinematic-hand-props", "def/cinematic_hand_props.def"),
        ("jk2-jan-crouch", "def/jan_crouch.def"),
        ("jk2-crawl", "def/jk2_opening_movies.def"),
        ("jk2-objectives", "def/presentation.def"),
    ),
    "actors": (
        ("jk2-jan-lift", "def/jan_lift.def"),
        ("jk2-jan-armed", "def/jan_armed.def"),
        ("jk2-base-security", "def/base_security.def"),
        ("jk2-default-imperial", "def/default_imperial.def"),
        ("jk2-post-booth", "def/post_booth.def"),
        ("jk2-base-lab-miners", "def/base_lab_miners.def"),
        ("jk2-base-mouse", "def/base_mouse.def"),
        ("jk2-sentry-model", "def/sentry_model.def"),
        ("jk2-sentry-sounds", "sound/jk2_sentry.sndshd"),
        ("jk2-medium-explosion", "materials/jk2/medium_explosion.mtr"),
        ("jk2-gonk", "def/gonk_model.def"),
        ("jk2-mark-media", "def/mark_droids.def"),
        ("jk2-mine-media", "def/minemonster.def"),
        ("jk2-remote-media", "def/jk2_remote.def"),
        ("jk2-probe-media", "def/probe_model.def"),
        ("jk2-probe-debris", "models/jk2/probe_droid_smleg.lwo"),
        ("jk2-interrogator-media", "def/interrogator_model.def"),
    ),
    "bryar": (
        ("jk2-kyle-presentation", "def/kyle_presentation.def"),
        ("jk2-bryar-view", "def/bryar_view.def"),
        ("jk2-player-bryar", "def/player_bryar.def"),
        ("jk2-e11-view", "def/e11_view.def"),
        ("jk2-player-e11", "def/e11_player.def"),
        ("jk2-reticles", "def/crosshairs.def"),
        ("jk2-force-lightning", "materials/jk2/force_lightning.mtr"),
    ),
    "arsenal": (
        ("jk2-arsenal-data", "def/jk2_arsenal_data.def"),
        ("jk2-saber-directions", "def/saber_directions.def"),
        ("jk2-saber-styles", "def/saber_styles.def"),
        ("jk2-player-saber", "def/player_saber.def"),
        ("jk2-jedi-hilts", "models/jk2/jedi_hilts.files"),
        ("jk2-saber-contacts", "sound/saber_contacts.sndshd"),
        ("jk2-player-repeater", "def/player_repeater.def"),
        ("jk2-player-flechette", "def/player_flechette.def"),
        ("jk2-player-rocket", "def/player_rocket.def"),
        ("jk2-player-demp2", "def/player_demp2.def"),
        ("jk2-player-thermal", "def/player_thermal.def"),
        ("jk2-player-bowcaster", "def/player_bowcaster.def"),
        ("jk2-player-disruptor", "def/player_disruptor.def"),
        ("jk2-player-tripmine", "def/player_tripmine.def"),
        ("jk2-player-detpack", "def/player_detpack.def"),
        ("jk2-player-baton", "def/player_baton.def"),
        ("jk2-weapon-presentation", "materials/jk2/weapon_presentation.mtr"),
        ("jk2-arsenal-pickups", "def/arsenal_pickups.def"),
    ),
    "force-audio": (
        ("jk2-force-audio", "def/force_assets.def"),
    ),
    "objects": (
        ("jk2-turret-audio", "sound/turret_fire.sndshd"),
        ("jk2-classic-datapad", "def/classic_datapad_text.def"),
        ("jk2-classic-hud", "sound/jk2/interface/update.wav"),
        ("jk2-light-amp-goggles", "def/light_amp_goggles.def"),
        ("jk2-post-generator", "models/jk2/post_generator.lwo"),
        ("jk2-post-radar-dish", "models/jk2/post_radar_dish.lwo"),
        ("jk2-turret-effects", "def/turret_effects.def"),
        ("jk2-turret-impact-images", "materials/jk2/ceiling_turret.mtr"),
        ("jk2-base-ceiling-turret", "def/base_ceiling_turret.def"),
        ("fixed-beam-assets", "materials/jk2/target_beam.mtr"),
        ("jk2-post-hall-trail", "effects/jk2/post_hall_trail.fx"),
        ("jk2-bacta", "def/bacta.def"),
        ("jk2-shield-pickups", "def/shield_pickups.def"),
        ("jk2-rack-items", "def/rack_items.def"),
        ("jk2-cargo-assets", "def/cargo.def"),
        ("jk2-floor-stations", "def/floor_stations.def"),
        ("jk2-security-cameras", "def/security_cameras.def"),
        ("jk2-base-tripmine", "def/base_tripmine.def"),
        ("jk2-base-crystal", "models/jk2/base_cutter_crystal.lwo"),
        ("jk2-base-generator", "models/jk2/base_generator.lwo"),
        ("jk2-base-bridge-crate", "models/jk2/base_bridge_crate.lwo"),
        ("jk2-base-crystal-break", "materials/jk2/base_crystal_break.mtr"),
        ("jk2-base-cutter-machine", "models/jk2/base_cutter_machine_used.lwo"),
        ("jk2-base-cinematic-crystal", "models/jk2/base_desk_crystal.lwo"),
    ),
}
NO_RETAIL_ARGUMENT = {"jk2-post-booth"}
ADDITIONAL_OUTPUTS = {
    "jk2-classic-hud": "def/jk2_hud_menu.def",
    "jk2-light-amp-goggles": "materials/jk2/goggles.mtr",
    "jk2-probe-debris": "materials/jk2/probe_explosion.mtr",
    "jk2-default-imperial": "models/jk2/imperial_pistol_world.md5mesh",
    "jk2-player-saber": "models/jk2/saber_hilt.md5mesh",
    "jk2-jedi-hilts": "def/jedi_hilts.def",
    "jk2-player-tripmine": "models/jk2/tripmine_deployed.lwo",
    "jk2-player-detpack": "models/jk2/detpack_deployed.lwo",
    "jk2-arsenal-pickups": "models/jk2/items/rockets.lwo",
    "jk2-base-cutter-machine": "models/jk2/base_cutter_machine.lwo",
    "jk2-base-cinematic-crystal": "models/jk2/base_cinematic_crystal.lwo",
}
SCENE_RECEIPT = "jkxQ3Convert: lit scene bound "
FS_PATH = re.compile(r'"(fs_\w+)" is:"([^"]*)"')
MP_MODULE = re.compile(r"(?m)^Selected game module: logical='game_mp' .* path='(.+)'$")
SP_MODULE = re.compile(r"(?m)^Selected game module: logical='game_sp' .* path='(.+)'$")
GROUPED_GRID_LIGHTING = "raycast-grouped-grid"
GRID_SUFFIXES = (".lightgrid", ".lightgridpack")
GRID_PROBE_BUDGET = 8192
PROC_AREA_COUNT = re.compile(r"interAreaPortals\s*\{\s*/\* numAreas = \*/\s*(\d+)")
ASSET_BUNDLE_VERSION = 1
ASSET_DIRECTORIES = ("af", "def", "effects", "env", "guis", "lights", "lipsync", "materials", "models",
                     "scripts", "skins", "sound", "source", "strings", "textures", "video")


def require_file(path: Path) -> None:
    if path.is_symlink() or not path.is_file() or path.stat().st_size == 0:
        raise ValueError(f"Required non-empty file is missing or redirected: {path}")


def sha256_file(path: Path) -> str:
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def json_bytes(value: object) -> bytes:
    return json.dumps(value, sort_keys=True, separators=(",", ":")).encode("utf-8")


def archive_inputs(directory: Path, suffix: str, *, verify_members: bool = False) -> list[dict]:
    if suffix == ".pk3":
        paths = retail_archives(directory, "jk2")
    else:
        paths = sorted((path for path in directory.iterdir() if path.suffix.casefold() == suffix),
                       key=lambda path: path.name.casefold())
    if len({path.name.casefold() for path in paths}) != len(paths):
        raise ValueError(f"Ambiguous archive names in {directory}")
    result = []
    for path in paths:
        require_file(path)
        stat = path.stat()
        identity = {"name": path.name, "size": stat.st_size, "mtimeNs": stat.st_mtime_ns}
        if verify_members:
            # ZIP member CRCs, sizes and ordering identify the read-only asset
            # index without scanning the compressed payload on every run.
            members = hashlib.sha256()
            with ZipFile(path) as archive:
                for entry in archive.infolist():
                    members.update(json_bytes((entry.filename, entry.CRC, entry.file_size,
                                              entry.compress_size, entry.header_offset)))
                    members.update(b"\n")
            identity["indexSha256"] = members.hexdigest()
        result.append(identity)
    return result


OUTCAST_GAMEPLAY_SOUNDS = [f"sound/jk2/{cue}.wav" for cue in (
    "interface/zoomstart", "interface/zoomend", "items/use_bacta",
    *(f"weapons/melee/punch{i}" for i in range(1, 5)),
    "weapons/force/lightning2",
    *(f"chars/kyle/misc/pain{level}" for level in (25, 50, 75, 100)),
    *(f"chars/kyle/misc/pushed{i}" for i in range(1, 4)),
    "chars/kyle/misc/jump1",
    *(f"weapons/saber/saberhum{i}" for i in range(2, 6)),
    *(f"weapons/saber/saberhup{i}" for i in range(2, 10)),
    *(f"weapons/saber/saberblock{i}" for i in range(2, 10)),
    *(f"weapons/saber/{name}" for name in
      ("enemy_saber_on", "enemy_saber_off", "bounce1", "bounce2", "bounce3", "saber_catch")),
    *(f"weapons/blaster/reflect{i}" for i in range(1, 4)),
    "weapons/baton/idle", "effects/energy_crackle", "player/use_sentry",
)]

OUTCAST_SABER_SOUNDS = [f"sound/jk2/weapons/saber/{cue}.wav" for cue in
                         ("saberspin", "saberhit", "saberspin1", "saberspin2", "saberspin3")]

PLAYER_SABER_SOUNDS = [f"sound/jk2/weapons/saber/{cue}.wav" for cue in
                       ("saberhup1", "saberblock1", "saberon", "saberoff", "saberhum1")]


def asset_bundle_inputs(retail: Path, q4: Path, runtime: Path, engine_hash: str) -> dict:
    staged_defs = {}
    for path in sorted((runtime / "jkx/def").glob("*.def")):
        require_file(path)
        staged_defs[path.name] = sha256_file(path)
    return {
        "version": ASSET_BUNDLE_VERSION,
        "exporterSha256": engine_hash,
        "sharedAssets": sha256_file(ROOT / "src/tools/q3converter/SharedAssets.inc"),
        "retailArchives": archive_inputs(retail, ".pk3", verify_members=True),
        "q4Archives": archive_inputs(q4 / "q4base", ".pk4"),
        "engineArchives": archive_inputs(runtime / "baseoq4", ".pk4"),
        "stagedEntityDefs": staged_defs,
        "phases": PHASES,
        "movementMedia": 2,
        "noRetailArgument": sorted(NO_RETAIL_ARGUMENT),
        "additionalOutputs": ADDITIONAL_OUTPUTS,
        "hudText": arena_text_outputs("jk2"),
        "campaignHud": ["def/jk2_credits.def", "materials/jk2/items.mtr", "strings/english_jk2_results.lang"],
        "portraits": ["materials/jk2/portraits.mtr", "def/jk2mp_portraits.def"],
        "targeting": ["materials/jk2/targeting.mtr", "sound/jk2_targeting.sndshd"],
        "portableSentryClips": PAS_CLIPS,
        "outcastGameplaySounds": OUTCAST_GAMEPLAY_SOUNDS,
        "outcastSaberSounds": OUTCAST_SABER_SOUNDS,
        "playerSaberSounds": PLAYER_SABER_SOUNDS,
        "forcePuff": "gfx/effects/force_push.jpg",
    }


def asset_bundle_path(root: Path, game: Path, relative: str) -> Path:
    parts = PurePosixPath(relative).parts
    if (len(parts) < 2 or parts[0] not in ASSET_DIRECTORIES or ".." in parts
            or "\\" in relative or ":" in relative or "/".join(parts) != relative):
        raise ValueError(f"Invalid campaign asset path: {relative}")
    path = game.joinpath(*parts)
    if path.resolve() != path or not path.is_relative_to(root):
        raise ValueError(f"Redirected campaign asset path: {path}")
    return path


def outcast_samples(declaration: Path) -> set[str]:
    """Read direct sample references, leaving sound shader names and source selection to JKX."""
    data = declaration.read_text(encoding="latin-1")
    samples = set(re.findall(r'(?im)(?:^|[\s"])(sound/jk2/[^"\s]+\.wav)(?=$|[\s"])', data))
    for sample in samples:
        if not re.fullmatch(r"sound/jk2/[\w./-]+\.wav", sample) or ".." in sample:
            raise ValueError(f"Invalid sound binding {sample!r} in {declaration}")
    return samples


def verify_asset_bundle(bundle: Path, fingerprint: str) -> dict:
    resolved_root(bundle)
    receipt = bundle / "bundle.json"
    require_file(receipt)
    if receipt.stat().st_size > 4 * 1024 * 1024:
        raise ValueError(f"Asset bundle receipt exceeds its size limit: {receipt}")
    manifest = json.loads(receipt.read_text(encoding="utf-8"))
    if not isinstance(manifest, dict):
        raise ValueError(f"Invalid campaign asset bundle receipt: {receipt}")
    files = manifest.get("files")
    if (manifest.get("version") != ASSET_BUNDLE_VERSION
            or hashlib.sha256(json_bytes(manifest.get("inputs"))).hexdigest() != fingerprint
            or not isinstance(files, dict) or not files
            or len({name.casefold() for name in files}) != len(files)):
        raise ValueError(f"Invalid campaign asset bundle receipt: {receipt}")
    for relative, entry in files.items():
        source = asset_bundle_path(bundle, bundle / "jkx", relative)
        require_file(source)
        stat = source.stat()
        if (not isinstance(entry, dict) or stat.st_size != entry.get("size")
                or stat.st_mtime_ns != entry.get("mtimeNs") or stat.st_ino != entry.get("inode")
                or stat.st_dev != entry.get("device")
                or not re.fullmatch(r"[0-9a-f]{64}", str(entry.get("sha256")))):
            raise ValueError(f"Campaign asset bundle changed: {source}")
        if relative.endswith((".sndshd", ".def", ".fx")):
            for sample in outcast_samples(source):
                if sample not in files:
                    raise ValueError(f"Missing Outcast sample {sample} referenced by {relative}")
    return manifest


def publish_asset_bundle(game: Path, bundle: Path, inputs: dict) -> dict:
    resolved_root(bundle.parent)
    with tempfile.TemporaryDirectory(prefix=f"{bundle.name}.pending-", dir=bundle.parent) as directory:
        pending = resolved_root(Path(directory))
        files = {}
        for subdir in ASSET_DIRECTORIES:
            for item in sorted((game / subdir).rglob("*")):
                if item.is_dir() and item.resolve() == item:
                    continue
                relative = item.relative_to(game).as_posix()
                source = asset_bundle_path(game, game, relative)
                require_file(source)
                target = asset_bundle_path(pending, pending / "jkx", relative)
                target.parent.mkdir(parents=True, exist_ok=True)
                os.link(source, target)
                stat = target.stat()
                files[relative] = {"size": stat.st_size, "mtimeNs": stat.st_mtime_ns, "inode": stat.st_ino,
                                   "device": stat.st_dev,
                                   "sha256": sha256_file(target)}
        receipt = {"version": ASSET_BUNDLE_VERSION, "inputs": inputs, "files": files}
        with (pending / "bundle.json").open("xb") as stream:
            stream.write(json_bytes(receipt) + b"\n")
        verify_asset_bundle(pending, bundle.name)
        pending.rename(bundle)
        return receipt


def use_asset_bundle(bundle: Path, game: Path, manifest: dict) -> None:
    for relative in manifest["files"]:
        source = asset_bundle_path(bundle, bundle / "jkx", relative)
        target = asset_bundle_path(game, game, relative)
        target.parent.mkdir(parents=True, exist_ok=True)
        os.link(source, target)


def verify_asset_links(game: Path, manifest: dict) -> None:
    for relative, entry in manifest["files"].items():
        target = asset_bundle_path(game, game, relative)
        require_file(target)
        stat = target.stat()
        if stat.st_dev != entry["device"] or stat.st_ino != entry["inode"]:
            raise ValueError(f"Published campaign asset no longer links to its bundle: {target}")


def prepare_assets(run, game: Path, retail: Path, q4: Path, runtime: Path, engine_hash: str, cache: Path) -> dict:
    inputs = asset_bundle_inputs(retail, q4, runtime, engine_hash)
    fingerprint = hashlib.sha256(json_bytes(inputs)).hexdigest()
    bundle = cache / fingerprint
    if bundle.exists() or bundle.is_symlink():
        manifest = verify_asset_bundle(bundle, fingerprint)
        use_asset_bundle(bundle, game, manifest)
        print(f"Reused Kejim assets from {bundle}", flush=True)
    else:
        export_assets(run, game, retail)
        if asset_bundle_inputs(retail, q4, runtime, engine_hash) != inputs:
            raise RuntimeError("Kejim asset inputs changed during export")
        manifest = publish_asset_bundle(game, bundle, inputs)
        print(f"Published reusable Kejim assets at {bundle}", flush=True)
    files = manifest["files"]
    return {"fingerprint": fingerprint, "receiptSha256": sha256_file(bundle / "bundle.json"),
            "fileCount": len(files), "bytes": sum(entry["size"] for entry in files.values())}


def selected_game_module(log: str, runtime: Path, *, multiplayer: bool = False) -> Path:
    module_pattern = MP_MODULE if multiplayer else SP_MODULE
    paths = {Path(value).resolve(strict=True) for value in module_pattern.findall(log)}
    if len(paths) != 1:
        raise RuntimeError("The staged client did not identify one JKX module for the requested mode")
    module = paths.pop()
    if module.parent != runtime / "jkx":
        raise RuntimeError(f"The selected game module is outside the staged JKX directory: {module}")
    require_file(module)
    return module


def resolved_root(path: Path) -> Path:
    resolved = path.resolve(strict=True)
    if resolved != Path(os.path.abspath(path)) or not resolved.is_dir():
        raise ValueError(f"Unexpected or redirected directory: {path}")
    return resolved


def campaign_map_dir(kind: str) -> Path:
    if kind in ("yavin1", "yavin1b"):
        return Path("jkx/maps/jk3")
    return POST_MAP_DIR if kind == "post" else MAP_DIR


def map_slots(root: Path, stem: str) -> list[Path]:
    slots = []
    for game in ("jkx", "baseoq4", "q4base", "q4xbase"):
        for relative in (MAP_DIR, Path("jkx/maps/q3convert")):
            directory = root / game / relative.relative_to("jkx")
            if directory.is_dir():
                resolved_root(directory)
                slots.extend(path for path in directory.iterdir() if path.name.casefold().startswith(stem + "."))
    return slots


def verify_empty_slots(root: Path, stem: str) -> None:
    slots = map_slots(root, stem)
    if slots:
        raise FileExistsError(f"Reserved campaign stem {stem} already exists: {slots[0]}")


def extract_bsps(retail: Path, destination: Path) -> tuple[dict[str, Path], dict[str, dict]]:
    archives = retail_archives(retail, "jk2")
    for path in archives:
        require_file(path)
    found, identities = {}, {}
    for path in reversed(archives):
        with ZipFile(path) as archive:
            for kind, expected in MAP_HASHES.items():
                if kind in found:
                    continue
                member = f"maps/kejim_{kind}.bsp"
                matches = [info for info in archive.infolist() if info.filename.casefold() == member]
                if not matches:
                    continue
                if len(matches) != 1 or not 0 < matches[0].file_size <= MAX_BSP:
                    raise ValueError(f"Ambiguous or oversized BSP member in {path}: {member}")
                output = destination / f"kejim_{kind}.bsp"
                digest = hashlib.sha256()
                count = 0
                with archive.open(matches[0]) as source, output.open("xb") as target:
                    for block in iter(lambda: source.read(256 * 1024), b""):
                        count += len(block)
                        if count > MAX_BSP:
                            raise ValueError(f"Expanded BSP exceeds size limit: {member}")
                        digest.update(block)
                        target.write(block)
                if count != matches[0].file_size or digest.hexdigest() != expected:
                    raise ValueError(f"Retail BSP identity mismatch: {path.name}/{member}")
                found[kind] = output
                identities[kind] = {"archive": path.name, "member": member, "bytes": count, "sha256": expected}
        if len(found) == len(MAP_HASHES):
            break
    if set(found) != set(MAP_HASHES):
        raise FileNotFoundError("Both retail Kejim BSP members are required")
    return found, identities


def test_config_arguments(profile: Path, cinematics: bool) -> list[str]:
    names = [("test.cfg", "automation.cfg")]
    if cinematics:
        names.append(("test_cinematics.cfg", "automation_cinematics.cfg"))
    config_directory = profile / "jkx/configs"
    if not config_directory.resolve().is_relative_to(resolved_root(ROOT / ".tmp")):
        raise ValueError(f"Test configuration must stay in an isolated workspace profile: {profile}")
    config_directory.mkdir(parents=True, exist_ok=True)
    arguments = []
    for source, name in names:
        target = config_directory / name
        data = (ROOT / "tools/jkx" / source).read_bytes()
        if target.is_symlink():
            raise ValueError(f"Conflicting automation configuration: {target}")
        if target.exists():
            existing = target.read_bytes()
            if existing != data:
                # Refresh only the known previous copy of the shared test profile.
                previous = [b"set s_volume 0.05" if line == b"set s_volume 0" else line
                            for line in data.splitlines()]
                if source != "test.cfg" or existing.splitlines() != previous:
                    raise ValueError(f"Conflicting automation configuration: {target}")
                target.write_bytes(data)
        else:
            with target.open("xb") as stream:
                stream.write(data)
        arguments.extend(("+exec", "configs/" + name))
    return arguments


def native_run(client: Path, runtime: Path, q4: Path, profile: Path, cache: Path, label: str,
               command: list[str], timeout: int, *, cinematics: bool = False, visible: bool = False,
               arena_mode: str | None = None, render_api: str | None = None,
               script_quits: bool = False) -> str:
    if render_api is None:
        render_api = os.environ.get("JKX_TEST_RENDER_API", "gl") if visible else "gl"
    engine_log = profile / "jkx/logs" / f"{label}.log"
    process_log = profile / f"{label}-process.log"
    variables = {
        "fs_basepath": str(q4), "fs_homepath": str(profile), "fs_savepath": str(profile),
        "fs_cachepath": str(cache), "fs_devpath": str(profile), "fs_game": "jkx",
        "fs_copyfiles": "0", "com_BinaryRead": "0", "com_BinaryWrite": "0", "r_hiddenWindow": "0" if visible else "1",
        "r_fullscreen": "0", "r_renderApi": render_api, "win_noActivate": "1", "win_viewlog": "0",
        "com_skipLogoVideos": "1", "com_skipModVideos": "1", "g_autoSkipCinematics": "0" if cinematics else "1",
        "s_volume": "0",
        "s_musicVolume": "0", "ui_autoJoin": "0", "logFile": "2",
        "logFileName": f"logs/{engine_log.name}",
    }
    # A previous arena grid bake persists MP in the shared conversion profile.
    if not arena_mode:
        variables.update(com_gameMode="SP", si_gameType="singleplayer")
    else:
        variables.update(com_gameMode="MP", si_gameType=arena_mode, ui_autoJoin="1", net_serverDedicated="0",
                         net_ip="127.0.0.1", net_LANServer="1", net_allowCheats="1", net_enableIPv6="0",
                         si_pure="0", bot_minPlayers="0", g_mapRotation="0", si_warmup="1")
    if visible:
        size = re.fullmatch(r"([1-9]\d*)x([1-9]\d*)", os.environ.get("JKX_TEST_WINDOW_SIZE", "1280x720"))
        if not size:
            raise ValueError("JKX_TEST_WINDOW_SIZE requires WIDTHxHEIGHT")
        settings = {"r_screen": str(int(os.environ.get("JKX_TEST_SCREEN", "1"))), "r_mode": "-1",
                    "r_windowWidth": size[1], "r_windowHeight": size[2], "r_fullscreen": "0",
                    "s_volume": "0", "s_musicVolume": "0", "win_noActivate": "1"}
        command = command.copy()
        for index in range(len(command) - 2):
            if command[index] == "+set" and command[index + 1] in settings:
                command[index + 2] = settings[command[index + 1]]
        variables.update(settings)
    arguments = [str(client)]
    for key, value in variables.items():
        arguments.extend(("+set", key, value))
    expected = {"fs_basepath": q4, "fs_homepath": profile, "fs_savepath": profile,
                "fs_cachepath": cache, "fs_cdpath": runtime, "fs_devpath": profile}
    path_commands = [f"+{name}" for name in (*expected, "fs_game")]
    config_arguments = test_config_arguments(profile, cinematics)
    # Baking disables grid sampling and archives that setting in the shared scratch profile.
    # Start subsequent runs at gameplay defaults. Explicit bake arguments still take precedence.
    if "r_useLightGrid" not in command:
        config_arguments.extend(("+set", "r_useLightGrid", "1"))
    options = {"creationflags": subprocess.CREATE_NO_WINDOW} if os.name == "nt" else {}
    with process_log.open("xb") as stream:
        subprocess.run(arguments + path_commands + config_arguments + command + ([] if script_quits else ["+quit"]),
                       cwd=runtime, stdout=stream,
                       stderr=subprocess.STDOUT, timeout=timeout, check=True,
                       env={**os.environ, "ALSOFT_DRIVERS": "null"}, **options)
    process_text = process_log.read_text(encoding="utf-8", errors="replace")
    engine_text = engine_log.read_text(encoding="utf-8", errors="replace") if engine_log.is_file() else ""
    text = process_text + "\n" + engine_text
    receipts = dict(FS_PATH.findall(text))
    if (receipts.get("fs_game") != "jkx" or "Ignoring fs_game" in text or
            any(not receipts.get(key) or Path(receipts[key]).resolve() != value for key, value in expected.items())):
        raise RuntimeError(f"Engine filesystem roots were not verified for {label}: {process_log}")
    selected_game_module(text, runtime, multiplayer=bool(arena_mode))
    return text


def export_jan_movement(run, game: Path, retail: Path) -> None:
    run("jan-facial-poses", ["+jkxQ3Convert", "jk2-gameplay-facial-poses", str(retail)])
    run("jan-movement", ["+jkxQ3Convert", "jk2-jan-gameplay", str(retail)])
    require_file(game / "def/jan_gameplay_media.def")
    for pose in ("talk1", "talk2", "talk3", "talk4", "dead"):
        require_file(game / f"models/jk2/anatomical_face_{pose}.md5anim")
    models = game / "models/jk2"
    require_file(models / "jan.md5mesh")
    for alias in ("idle", "walk", "run", "death1", "death2", "death3", "death_crouched"):
        require_file(models / f"jan_{alias}.md5anim")


def export_portable_sentry(run, game: Path, retail: Path) -> None:
    sources = [str(retail), PAS + ".glm", PAS + ".gla"]
    commands = ["+jkxQ3Convert", "skeletal-skin", *sources, "-", "psgun"]
    for name, clip in PAS_CLIPS.items():
        commands.extend(["+jkxQ3Convert", "skeletal-anim", *sources, "psgun_" + name, *map(str, clip)])
    run("portable-sentry", commands)
    require_file(game / "models/jk2/psgun.md5mesh")
    for name in PAS_CLIPS:
        require_file(game / f"models/jk2/psgun_{name}.md5anim")


def retail_member(retail: Path, member: str, limit: int, *, title: str = "jk2") -> bytes:
    for path in reversed(retail_archives(retail, title)):
        with ZipFile(path) as archive:
            matches = [entry for entry in archive.infolist() if entry.filename.casefold() == member]
            if matches:
                if len(matches) != 1 or not 0 < matches[0].file_size <= limit:
                    raise ValueError(f"Invalid retail member {path.name}/{member}")
                return archive.read(matches[0])
    raise FileNotFoundError(member)


def export_force_puff(run, game: Path, retail: Path | None) -> Path:
    sample = Path("textures/jk2/gfx/effects/force_push.jpg")
    target = game / sample
    if not target.is_file():
        if retail is None:
            raise ValueError("The Outcast retail base is required for the Force puff texture")
        run("force-puff", ["+jkxQ3Convert", "jk2-force-puff", str(retail)])
        require_file(target)
    return sample


def export_jedi_sounds(run, game: Path, retail: Path | None) -> list[Path]:
    samples = []
    commands = []
    for operation, paths in (("outcast-gameplay-sounds", OUTCAST_GAMEPLAY_SOUNDS),
                             ("outcast-saber-sounds", OUTCAST_SABER_SOUNDS)):
        if any(not (game / path).is_file() for path in paths):
            if retail is None:
                raise ValueError(f"The Outcast retail base is required for {operation}")
            commands.extend(("+jkxQ3Convert", "--title", "jk2", operation, str(retail)))
        samples.extend(map(Path, paths))
    if commands:
        run("jedi-blade-sounds", commands)
    for sample in samples:
        require_file(game / sample)
    return samples


def collect_campaign_batch(game, run, label, command, completion, *, publish_directly=False):
    """Promote only a completed native batch to the existing converter profile."""
    batch = game / "q3campaign"
    if batch.resolve() != batch or (batch.exists() and any(p.is_file() or p.is_symlink() for p in batch.rglob("*"))):
        raise FileExistsError(batch)
    log = run(label, command)
    keys = re.findall(r"jkxQ3Convert: campaign output ([\w./-]+)", log)
    if completion not in log or not keys:
        raise ValueError(f"Incomplete native campaign export {label}")
    if len(set(k.casefold() for k in keys)) != len(keys):
        raise ValueError("Duplicate campaign assets")
    for key in keys:
        if not (batch / key).resolve().is_relative_to(batch) or (game / key).resolve() != game / key:
            raise ValueError(key)
        require_file(batch / key)
        if not publish_directly and (game / key).exists():
            raise FileExistsError(game / key)
    if publish_directly:
        return keys
    for key in keys:
        (game / key).parent.mkdir(parents=True, exist_ok=True)
        (batch / key).rename(game / key)
    return keys


def export_movement_media(game, run, retail, title):
    command = ["+jkxQ3Convert", "--title", title, "movement-media", str(retail)]
    return collect_campaign_batch(game, run, f"{title}-movement", command, "jkxQ3Convert: movement media complete")


def stage_weapon_effects(game: Path, destination: Path) -> None:
    """Stage an additive jk2-weapon-presentation export without changing maps."""
    stage_new_media(game, destination, WEAPON_EFFECT_MEDIA)


def stage_new_media(game: Path, destination: Path, members) -> None:
    """Copy native outputs unchanged, rejecting conflicts before staging anything."""
    additions = []
    for media in members:
        source, target = game / media, destination / media
        require_file(source)
        if source.resolve() != source or target.resolve() != target:
            raise ValueError(f"Redirected converter media: {media}")
        if target.exists():
            if sha256_file(target) != sha256_file(source):
                raise FileExistsError(target)
        else:
            additions.append((source, target))
    for source, target in additions:
        target.parent.mkdir(parents=True, exist_ok=True)
        with source.open("rb") as reader, target.open("xb") as writer:
            shutil.copyfileobj(reader, writer)


def arena_text_outputs(title: str, *, loose: bool = True) -> list[str]:
    """Files needed by the campaign and multiplayer consumers of ExportArenaText."""
    if title not in ("jk2", "jk3"):
        raise ValueError(title)
    # The native material writer selects the image owner. Only a loose
    # developer export owns the individual HUD copies. Levelshots are
    # fetched directly by name, independently of the material bank.
    required = {f"textures/{title}/levelshots/" + ("ffa_raven.jpg" if title == "jk2" else "mp/ffa2.jpg"),
                f"def/{title}mp_forcecfg.def", f"def/{title}/controls.def", f"materials/{title}/controls.mtr"}
    if title == "jk2":
        required.add("models/jk2/map_objects/bespin/jk2logo.lwo")
        required.update(f"textures/jk2/gfx/menus/jk2logo_{face}.tga" for face in ("px", "nx", "py", "ny", "pz", "nz"))
    required.update(f"strings/{lang}_{title}_controls.lang" for lang in ("english", "french", "german", "spanish"))
    cues = (1, 2, 3, 4, 5, 6, 10, 32, *range(35, 53 if title == "jk2" else 47))
    announcer = "mothma" if title == "jk2" else "protocol"
    sounds = {f"sound/{title}/chars/{announcer}/misc/40mom{i:03}.wav" for i in cues}
    sounds.update((f"sound/{title}/player/talk.wav", f"sound/{title}_arena.sndshd"))
    sounds.add(f"sound/{title}mp_menu_music.sndshd")
    if title == "jk2":
        sounds.update(("sound/jk2_menu_music.sndshd", "sound/jk2/music/cairn_bay/impbasee_explore.wav",
                       "sound/jk2/music/mp/duel.wav"))
    else:
        sounds.add("sound/jk3/music/t2_dpred/impbaseb_action.wav")
    required.update(f"strings/{lang}_{title}mp_player.lang" for lang in ("english", "french", "german", "spanish"))
    sounds.update(f"sound/{title}/interface/{cue}.wav" for cue in ("button1", "menuroam"))
    if title == "jk3":
        sounds.update(f"sound/jk3/interface/{cue}.wav" for cue in ("esc", "choose_head", "choose_color", "choose_torso"))
        sounds.update(f"sound/jk3/vehicles/common/{cue}.wav"
                      for cue in ("impactalarm", "lockalarm1", "lockalarm2", "lockalarm3"))
        required.update(f"strings/{lang}_jk3mp_siege.lang" for lang in ("english", "french", "german", "spanish"))
        required.update(f"strings/{lang}_jk3mp_voice.lang" for lang in ("english", "french", "german", "spanish"))
    if loose:
        images = {f"textures/{title}/hud/plum{i}.tga" for i in range(11)}
        images.add(f"textures/{title}/hud/charsgrid_med.tga")
        player = f"textures/{title}/hud/player/"
        images.update(player + leaf for leaf in ("menu_buttonback_base.jpg", "static_menu.jpg"))
        if title == "jk2":
            images.update(player + leaf for leaf in ("menu_blendbox_base.jpg", "menu_blendboxr_base.jpg",
                                                     "static_menur.jpg", "w_icon_stunbaton.tga"))
            images.update(f"{player}saber_{color}_{layer}" for color in ("red", "orange", "yellow", "green", "blue", "purple")
                          for layer in ("base.tga", "glow.jpg", "glow2.jpg"))
        else:
            images.update(player + leaf for leaf in ("configforce.jpg", "custom_mp_default.jpg", "saberonly.jpg",
                                                       "menu_blendbox_base.jpg"))
            images.update(f"textures/jk3/player_setup/scrollbar_arrow_{side}.tga" for side in ("left", "right"))
        if title == "jk2":
            images.update(f"textures/jk2/classic/mpi_{side}flag_ys.tga" for side in ("r", "b"))
        images.update(f"textures/{title}/classic/{file}" for file in
                      ("mpi_rflag_x.tga", "mpi_bflag_x.tga", "defer.tga", "colorbar.jpg"))
        images.update((f"textures/{title}/fonts/ergoec.tga", f"textures/{title}/fonts/ocr_a.tga",
                       f"textures/{title}/hud/menus/menu_box_dark.tga"))
        if title == "jk3":
            images.update(("textures/jk3/hud/mp_spec_symbol.tga", "textures/jk3/hud/mp_autoteam_symbol.tga"))
            images.update(("textures/jk3/hud/siege/gfx/mp/siegeicons/korriban/gate1_outline_stage.jpg",
                           "textures/jk3/hud/radar/swoop.tga", "textures/jk3/hud/count.tga", "textures/jk3/hud/radar/radar.png"))
            images.update(f"textures/jk3/hud/{key}" for key in
                          ("menus/menu_box_dark.tga", "menus/menu_blendbox.jpg", "hud/static_menu.jpg"))
        images.add(f"textures/{title}/fonts/anewhope.tga")
        if title == "jk3":
            images.update(("textures/jk3/fonts/arialnb.tga", "textures/jk3/fonts/aurabesh.png"))
        required.update(images)
    if title == "jk3":
        required.update(f"strings/{language}_jk3mp_targets.lang"
                        for language in ("english", "french", "german", "spanish"))
    return [f"def/{title}mp_hud_text.def", f"materials/{title}/hud_text.mtr",
            *(f"strings/{language}_{title}mp_server.lang" for language in ("english", "french", "german", "spanish")),
            *sorted(required | sounds)]


def export_assets(run, game: Path, retail: Path) -> None:
    export_movement_media(game, run, retail, "jk2")
    collect_campaign_batch(game, run, "jk2-arena-text",
                           ["+jkxQ3Convert", "--title", "jk2", "arena-text", str(retail)],
                           "jkxQ3Convert: exported jk2 arena text")
    for path in arena_text_outputs("jk2"):
        require_file(game / path)
    export_jedi_sounds(run, game, retail)
    export_force_puff(run, game, retail)
    export_jan_movement(run, game, retail)
    export_portable_sentry(run, game, retail)
    for phase, commands in PHASES.items():
        arguments = []
        for name, _ in commands:
            arguments.extend(("+jkxQ3Convert", name))
            if name not in NO_RETAIL_ARGUMENT:
                arguments.append(str(retail))
        run(phase, arguments)
        for name, relative in commands:
            require_file(game / relative)
            if name in ADDITIONAL_OUTPUTS:
                require_file(game / ADDITIONAL_OUTPUTS[name])
            if name == "jk2-player-saber":
                for sample in PLAYER_SABER_SOUNDS:
                    require_file(game / sample)
            if name == "jk2-classic-hud":
                require_file(game / "materials/jk2/view_border.mtr")
                require_file(game / "materials/jk2/classic_icons.mtr")
                require_file(game / "def/jk2_credits.def")
                require_file(game / "materials/jk2/items.mtr")
                require_file(game / "strings/english_jk2_results.lang")
                require_file(game / "materials/jk2/portraits.mtr")
                require_file(game / "def/jk2mp_portraits.def")
                require_file(game / "materials/jk2/targeting.mtr")
                require_file(game / "sound/jk2_targeting.sndshd")
    for media in WEAPON_EFFECT_MEDIA:
        require_file(game / media)
    opening_movies = ("jk0101", "jk0101_sw", "outcast")
    movie_arguments = []
    for stem in opening_movies:
        movie_arguments.extend(("+jkxQ3Convert", "roq", str(retail), f"video/{stem}.roq", stem))
    run("opening-movies", movie_arguments)
    for stem in opening_movies:
        require_file(game / "video/jk2" / f"{stem}.roq")
    run("turret-chair", ["+jkxQ3Convert", "jk2-turret-chair", str(retail)])
    for name in ("turret_chair.md5mesh", "turret_chair_idle.md5anim", "turret_chair_fire.md5anim"):
        require_file(game / "models/jk2" / name)


def scene_arguments(retail: Path, kind: str, source: Path, lighting: str, *, brush_world: bool = True,
                    link_base: bool = True) -> list[str]:
    stem = STEMS[kind]
    command = ["+jkxQ3Convert"]
    command.extend(("--namespace", ASSET_NAMESPACE))
    command.extend(("scene", str(source), "0", stem, str(retail)))
    if lighting in ("raycast-all-live", GROUPED_GRID_LIGHTING):
        command.extend(("trim-lights", "8", "64", "surface-lights"))
    if lighting == GROUPED_GRID_LIGHTING:
        command.append("group-points")
    command.append("jk2-runners")
    command.append("brush-world" if brush_world else "inline-world")
    command.append("jk2-player-kyle")
    if kind == "post" and link_base:
        command.extend(("jk2-next-base", STEMS["base"]))
    if lighting != "retained":
        command.append("skip-provisional-ramps")
    return command


def refresh_staged_script(args, kind: str) -> None:
    from stage_direct_run_game_module import atomic_write_text

    runtime = ROOT / ".install"
    profile = ROOT / ".tmp/jkx/test-profiles/charge-light"
    relative = campaign_map_dir(kind) / (STEMS[kind] + ".script")
    target = runtime / relative
    manifest_path = runtime / "campaign.json"
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    key = relative.as_posix()
    prior_hash = sha256_file(target)
    pending = manifest_path.with_suffix(f".{kind}-script-refresh.pending")
    if pending.exists():
        # A crash can occur between the two atomic replacements. Only accept
        # a journal that changes this one script hash in the current manifest.
        journal = json.loads(pending.read_text(encoding="utf-8"))
        next_hash = journal["outputSha256"][key]
        journal["outputSha256"][key] = manifest["outputSha256"][key]
        if journal != manifest or prior_hash not in (next_hash, manifest["outputSha256"][key]):
            raise ValueError(f"Cannot reconcile interrupted script publication: {pending}")
        if prior_hash == next_hash:
            pending.replace(manifest_path)
            manifest["outputSha256"][key] = next_hash
        else:
            pending.unlink()
    if manifest["outputSha256"][key] != prior_hash or sha256_file(args.source_bsp) != MAP_HASHES[kind]:
        raise ValueError("Staged script or retail BSP does not match its recorded identity")
    label = kind + "-script-refresh"
    (profile / (label + "-process.log")).unlink(missing_ok=True)
    command = scene_arguments(args.retail_base.resolve(), kind, args.source_bsp.resolve(), "retained")
    command[command.index("scene")] = "scene-script"
    log = native_run(runtime / ("jkx.exe" if os.name == "nt" else "openQ4-client_x64"),
                     runtime, args.q4_basepath.resolve(), profile, ROOT / ".tmp/jkx/runtime-cache",
                     label, command, args.timeout, render_api="vulkan")
    generated = profile / relative
    if f"wrote campaign script maps/{ASSET_NAMESPACE}/{STEMS[kind]}.script" not in log:
        raise RuntimeError("No native script publication receipt")
    new_hash = sha256_file(generated)
    if new_hash != prior_hash:
        if sha256_file(target) != prior_hash or json.loads(manifest_path.read_text(encoding="utf-8")) != manifest:
            raise RuntimeError("The active stage changed during conversion")
        manifest["outputSha256"][key] = new_hash
        atomic_write_text(pending, json.dumps(manifest, indent=2) + "\n")
        generated.replace(target)
        pending.replace(manifest_path)
    else:
        generated.unlink()
    print(f"{relative.as_posix()}: {prior_hash} -> {new_hash}")


def export_scene(run, profile: Path, retail: Path, kind: str, source: Path, lighting: str, *, brush_world: bool = True) -> None:
    stem = STEMS[kind]
    command = scene_arguments(retail, kind, source, lighting, brush_world=brush_world)
    log = run(f"{kind}-scene", command)
    base = profile / campaign_map_dir(kind) / stem
    for suffix in (".map", ".script", ".entities.json", ".sightgrid", ".waypoints"):
        require_file(base.with_suffix(suffix))
    if SCENE_RECEIPT not in log:
        raise ValueError(f"Converter did not confirm native scene export: {kind}")
    identity = json.loads(base.with_suffix(".entities.json").read_text(encoding="utf-8"))
    if identity.get("sourceBspSha256") != MAP_HASHES[kind]:
        raise ValueError(f"Native scene source identity mismatch: {kind}")
    mapped = base.with_suffix(".map").read_text(encoding="utf-8")
    if '"title" "jk2"' not in mapped or '"player" "player_kyle"' not in mapped:
        raise ValueError(f"Native scene did not select the native Kyle player: {kind}")
    if brush_world and '"q3_brush_world" "1"' not in mapped:
        raise ValueError(f"Native scene omitted the requested brush geometry: {kind}")
    if brush_world and "// source solid leaf " in mapped:
        raise ValueError(f"Unexpected reconstructed solid leaves in {stem}. Check the staged converter.")
    native_entities = {}
    for header in re.findall(r'(?m)^\{\n((?:"[^"\n]+" "[^"\n]*"\n)+)', mapped):
        fields = dict(re.findall(r'(?m)^"([^"]+)" "([^"]*)"$', header))
        if "name" in fields:
            native_entities[fields["name"]] = fields
    if brush_world:
        external_brush = re.compile(rf"models/{ASSET_NAMESPACE}/{re.escape(stem)}_(?:clip_)?b[0-9]+\.lwo", re.I)
        for name, fields in native_entities.items():
            for key in ("model", "clipmodel"):
                if external_brush.fullmatch(fields.get(key, "")):
                    raise ValueError(f"{name} still stores its BSP brush geometry in an external {key}")
    restored_classes = {
        "misc_trip_mine": "q3_tripmine_",
        "misc_exploding_crate": "q3_breakable_",
        "misc_gas_tank": "q3_breakable_",
        "func_glass": "q3_breakable_",
        "target_secret": "q3_secret_",
    }
    callbacks = {"post": {"run_imp_alarm"}, "base": {"startzaps", "bed_raiser", "run_tanks_explode"}}
    missing = []
    for entity in identity["entities"]:
        fields = {key.casefold(): value for key, value in entity["pairs"]}
        source_class = fields.get("classname")
        source_id = entity["id"]
        prefix = restored_classes.get(source_class)
        if prefix is not None and f"{prefix}{source_id}" not in native_entities:
            missing.append(f"{source_class} #{source_id}")
        if fields.get("targetname") in callbacks[kind]:
            callback = native_entities.get(f"q3_runner_{source_id}", {})
            if not callback.get("source_script"):
                missing.append(f"{fields['targetname']} callback #{source_id}")
        if fields.get("model2") == "models/map_objects/kejim/examiner.md3":
            mover = native_entities.get(f"q3_mover_{source_id}", {})
            if (mover.get("classname") != "func_mover"
                    or mover.get("clipmodel") != f"q3_usable_clip_{source_id}"
                    or f"q3_usable_clip_{source_id}" not in native_entities):
                missing.append(f"examiner mover #{source_id}")
        if source_class == "fx_runner" and fields.get("targetname") == "mousebolt":
            beam = native_entities.get(f"q3_fx_{source_id}", {})
            if beam.get("classname") != "fx_runner" or not beam.get("fx_runner") or not beam.get("aim_origin"):
                missing.append(f"mousebolt receiver #{source_id}")
    if missing:
        raise ValueError(f"Native scene omitted authored objects in {kind}: {', '.join(missing)}")
    if lighting == GROUPED_GRID_LIGHTING and ('"surface_light" "1"' not in mapped
                                              or '"light_group" "sub"' not in mapped):
        raise ValueError(f"Grouped native scene is missing authored surface or subgroup lights: {kind}")
    if kind == "post":
        if f'"nextMap" "jk2/{STEMS["base"]}"' not in mapped:
            raise ValueError("Post scene is missing its verified transition to Base")
        radar_movers = {fields.get("source_script_targetname"): fields
                        for fields in native_entities.values() if fields.get("classname") == "func_mover"}
        for name in ("radar_dish", "radar_dish1"):
            if radar_movers.get(name, {}).get("cinematic") != "1":
                raise ValueError(f"Post scene is missing its cinematic mover {name}")
        radar = radar_movers["radar_dish1"]
        if radar.get("model") != radar.get("name"):
            radar_clip = radar.get("clipmodel")
            if brush_world or not radar_clip:
                raise ValueError("Post scene is missing radar collision on its mover")
            require_file((profile / "jkx" / radar_clip).with_suffix(".cm"))
        jan = '"classname" "jan"\n"name" "q3_jan_347"\n"q3_source_entity" "347"\n"source_targetname" "jan"'
        jan_fields = mapped.partition(jan)[2].split("\n}", 1)[0]
        if ('"def_attach_e11" "jan_e11_held"' not in jan_fields
                or '"blaster_attachment" "jan_e11_held"' not in jan_fields
                or '"weapon_none"' in jan_fields):
            raise ValueError("Post scene is missing its armed gameplay Jan actor")
    if kind == "base" and ('"nextMap" "artus_mine"' not in mapped or '"campaign_boundary" "1"' not in mapped):
        raise ValueError("Base scene is missing the Artus campaign boundary")


def compile_scene(run, runtime: Path, profile: Path, kind: str, *, fitted: bool = False) -> None:
    stem = STEMS[kind]
    verify_empty_slots(runtime, stem)
    label = f"{kind}-compile-fitted" if fitted else f"{kind}-compile"
    log = run(label, ["+dmap", "savePath", "shadowOpt", "1", (campaign_map_dir(kind).relative_to("jkx") / stem).as_posix()])
    verify_empty_slots(runtime, stem)
    if ("dmap output root: fs_savepath" not in log or "shadowOpt = 1" not in log
            or "seconds to create AAS" not in log
            or re.search(r"\*{3,}\s+leaked|AAS navigation for .* was not fully rebuilt", log, re.I)):
        raise RuntimeError(f"Native map did not compile cleanly in the isolated profile: {kind}")
    for suffix in COMPILED_SUFFIXES[kind]:
        require_file(profile / campaign_map_dir(kind) / (stem + suffix))
    if (profile / campaign_map_dir(kind) / (stem + ".lin")).exists():
        raise ValueError(f"Compiler produced a leak trace: {kind}")
    if (profile / campaign_map_dir(kind) / (stem + ".procc")).exists():
        raise ValueError(f"Compiler produced an unsupported binary PROC: {kind}")


def refresh_model_fixture_lights(run, profile: Path, retail: Path, kind: str, source: Path) -> int:
    """Replace supported model-fixture omnis through the native converter."""
    stem = STEMS[kind]
    maps = profile / campaign_map_dir(kind)
    provenance = json.loads((maps / (stem + ".entities.json")).read_text(encoding="utf-8"))
    supported_models = {"models/map_objects/cairn/floorlight.md3", "models/map_objects/cairn/light.md3"}
    if not any(dict(entity["pairs"]).get("model", "").casefold() in supported_models
               for entity in provenance["entities"]):
        return 0
    # Surface fitting rewrites the map, including mover geometry on Post. The
    # fixture pass validates its portal data against the current map CRC.
    log = run(f"{kind}-fixture-areas", ["+dmap", "savePath", "noAAS", "noCM",
                                        "shadowOpt", "1", f"maps/jk2/{stem}"])
    if "seconds for dmap" not in log or (maps / (stem + ".lin")).exists():
        raise RuntimeError(f"Could not compile portal areas for model fixtures: {kind}")
    output = stem + "_fixtures"
    log = run(f"{kind}-model-fixtures", ["+jkxQ3Convert", "--namespace", ASSET_NAMESPACE,
              "fixture-refresh", str(source), stem, output, str(retail), "--light-stem", stem])
    match = re.search(r"fixture-refresh converted (\d+) source lights into (\d+) fixture projectors", log)
    if match is None or "ERROR:" in log or "fixture-refresh failed" in log:
        raise RuntimeError(f"Model fixture conversion failed: {kind}")
    for suffix in (".script", ".entities.json"):
        companion = maps / (output + suffix)
        if sha256_file(companion) != sha256_file(maps / (stem + suffix)):
            raise ValueError(f"Model fixture conversion changed campaign data: {companion}")
        companion.unlink()
    candidate = maps / (output + ".map")
    candidate.replace(maps / (stem + ".map"))
    (maps / (output + ".fixtures.json")).replace(maps / (stem + ".fixtures.json"))
    materials = profile / "jkx/materials" / ASSET_NAMESPACE
    material = materials / (output + "_fixtures.mtr")
    material.replace(materials / (stem + "_fixtures.mtr"))
    lights = profile / "jkx/lights" / ASSET_NAMESPACE
    (lights / stem).mkdir(exist_ok=True)
    for ramp in (lights / output).iterdir():
        ramp.replace(lights / stem / ramp.name)
    (lights / output).rmdir()
    return int(match[2])


def fit_surface_lights(run, profile: Path, retail: Path, kind: str, source: Path) -> int:
    stem = STEMS[kind]
    fitted = stem + "_fitted"
    maps = profile / campaign_map_dir(kind)
    command = ["+jkxQ3Convert"]
    command.extend(("--namespace", ASSET_NAMESPACE))
    command.extend(("surface-refresh", str(source), stem, fitted, str(retail),
               "trim-depth", "8", "64", "trim-area-sides", "trim-world-triangles", "trim-static-models"))
    if kind == "post":
        command.append("refresh-movers")
    log = run(f"{kind}-surface-fit", command)
    match = re.search(r"jkxQ3Convert: native areas trimmed (\d+) surface-light volumes", log)
    if not match or not re.search(r"jkxQ3Convert: refreshed \d+ .*surface lights and attenuation ramps", log):
        raise RuntimeError(f"Surface fitting did not validate the native area layout: {kind}")

    replacement = maps / (fitted + ".map")
    require_file(replacement)
    for suffix in (".script", ".entities.json"):
        companion = maps / (fitted + suffix)
        if sha256_file(companion) != sha256_file(maps / (stem + suffix)):
            raise ValueError(f"Surface fitting changed campaign data: {companion}")
        companion.unlink()
    # Only the light entities change. Preserve the canonical mission name and
    # regenerate the PROC and collision data before running the grid baker.
    replacement.replace(maps / (stem + ".map"))
    refresh_model_fixture_lights(run, profile, retail, kind, source)
    for path in [maps / (stem + suffix) for suffix in (".proc", ".cm")] + list(maps.glob(stem + ".aas*")):
        path.unlink()
    return int(match[1])


def record_surface_light_outputs(profile: Path, kind: str, hashes: dict[str, str]) -> None:
    fitted = STEMS[kind] + "_fitted"
    ramps = profile / "jkx/lights" / ASSET_NAMESPACE / fitted
    xy = sorted(ramps.glob("surface_light_*_xy.tga"))
    if not xy:
        raise ValueError(f"No fitted surface light ramps for {kind}")
    expected = {path.name.removesuffix("_xy.tga") + "_z.tga" for path in xy}
    depth = sorted(ramps.glob("surface_light_*_z.tga"))
    if {path.name for path in depth} != expected:
        raise ValueError(f"Incomplete surface light ramp pairs for {kind}")
    material = profile / "jkx/materials" / ASSET_NAMESPACE / (fitted + "_surface_lights.mtr")
    for path in (material, *xy, *depth):
        require_file(path)
        hashes[path.relative_to(profile).as_posix()] = sha256_file(path)


def bake_scene_grid(run, profile: Path, kind: str, *, compiled_proc: Path | None = None, bounces: int = 2,
                    map_dir: Path | None = None, multiplayer: bool = False) -> dict:
    stem = STEMS.get(kind, kind)
    directory = map_dir or campaign_map_dir(kind)
    scene = (directory.relative_to("jkx/maps") / stem).as_posix()
    maps = profile / directory
    proc = compiled_proc if compiled_proc is not None else maps / (stem + ".proc")
    proc_text = proc.read_text(encoding="utf-8")
    area_match = PROC_AREA_COUNT.search(proc_text)
    # dmap omits interAreaPortals for a single-area world.
    single_area = re.findall(r'model\s*\{\s*/\* name = \*/\s*"_area(\d+)"', proc_text) == ["0"]
    areas = int(area_match[1]) if area_match else int(single_area)
    if not 1 <= areas <= GRID_PROBE_BUDGET:
        raise ValueError(f"Native scene lacks a bounded area count for grid baking: {kind}")
    limit = GRID_PROBE_BUDGET // areas
    settings = f"size64 samples64 blends1 bounce{bounces} limit{limit} grid (64 64 128)"
    for suffix in GRID_SUFFIXES:
        path = maps / (stem + suffix)
        if path.exists() or path.is_symlink():
            raise FileExistsError(f"Campaign profile already contains a grid: {path}")

    cfg = profile / "jkx/configs" / f"campaign_{kind}_grid_bake.cfg"
    marker = f"JKX_CAMPAIGN_{kind.upper()}_GRID_END"
    # Published grids are parked before a refresh. A forced bake could delete
    # a different map's published pack if a mission exit runs during the wait.
    launch = "spawnServer" if multiplayer else "devmap"
    commands = (f"{launch} {scene}", "wait 160", "set g_stopTime 1", f"bakeLightGrids {settings}",
                "set g_stopTime 0", f"echo {marker}", "quit", "")
    with cfg.open("x", encoding="ascii") as stream:
        stream.write("\n".join(commands))
    try:
        log = run(f"{kind}-grid-bake", [
            "+set", "developer", "1", "+set", "com_skipLoadingContinue", "1",
            "+set", "r_useLightGrid", "0", "+set", "r_lightGridPreload", "0",
            "+set", "r_useLightPortalFlow", "1", "+set", "r_surfaceLights", "3",
            "+set", "r_untaggedLights", "1", "+set", "r_subLights", "1",
            "+set", "r_shadows", "1", "+set", "r_useShadowMap", "0", "+exec", f"configs/{cfg.name}",
        ])
    finally:
        cfg.unlink()
    loaded = re.findall(r"^Map: (\S+)", log, re.M)
    if loaded and any(name != scene for name in loaded):
        raise RuntimeError(f"Grid session left {scene} before completion: {loaded}")
    if (marker not in log or "bakeLightGrids: phase timings" not in log
            or f"LightGrid setup for maps/{scene} found no baked assets" not in log
            or "another copy comes first" in log):
        error = re.search(r"^(?:\^\d)*(?:FATAL )?ERROR:\s*([^\r\n]+)", log, re.M | re.I)
        if error:
            raise RuntimeError(f"Grid bake failed for {scene}: {error[1]}")
        raise RuntimeError(f"Native campaign grid lacks a fresh isolated bake receipt: {kind}")
    if re.search(rf"{re.escape(scene)}\.(?:cm|aas\w*)['\"]? is out of date", log, re.I):
        raise RuntimeError(f"Native campaign grid loaded stale collision or navigation: {kind}")
    for suffix in GRID_SUFFIXES:
        require_file(maps / (stem + suffix))
    metadata = (maps / (stem + GRID_SUFFIXES[0])).read_text(encoding="utf-8")
    probes = re.search(r"\bprobes total (\d+) valid (\d+) invalid (\d+)", metadata)
    area_stats = re.search(r"\bareas total (\d+) baked (\d+)", metadata)
    if not metadata.startswith("LGRID 8") or f'map "maps/{scene}"' not in metadata or not probes or not area_stats:
        raise ValueError(f"Native grid metadata does not identify the compiled campaign map: {kind}")
    total, valid, invalid = map(int, probes.groups())
    area_total, baked = map(int, area_stats.groups())
    if (not 0 < valid <= total <= GRID_PROBE_BUDGET or total != valid + invalid
            or area_total != areas or not 1 <= baked <= areas):
        raise ValueError(f"Native grid coverage or probe budget mismatch: {kind}")
    return {"settings": settings, "areas": areas, "bakedAreas": baked, "probes": total, "validProbes": valid}



def read_emission_masks(log: str) -> dict[str, dict[str, int | bool]]:
    masks = {
        name: {"projectors": int(count), "supplemental": bool(supplemental)}
        for name, count, supplemental in re.findall(
            r"jkxQ3Convert: (textures/\S+) emission mask on (\d+) projectors( \(supplemental\))?", log
        )
    }
    for name, count in re.findall(
        r"jkxQ3Convert: (textures/\S+) retained visual glow on (\d+) faces without affine UVs", log
    ):
        masks[name]["visualOnlyFaces"] = int(count)
    return masks


def compiled_geometry_crc(path: Path) -> int:
    with path.open("rb") as stream:
        fields = stream.read(96).split(maxsplit=3)
    if (len(fields) < 3 or fields[0] not in (b"PROC", b"CM", b"DewmAAS")
            or not fields[2].isdigit()):
        raise ValueError(f"Missing native geometry checksum in {path}")
    return int(fields[2])


def refresh_staged_surfaces(args: argparse.Namespace, kind: str) -> None:
    """Refresh one staged Kejim map's surface lights, compiled geometry and grid in place."""
    from stage_direct_run_game_module import atomic_write_text
    from stage_jkx_runtime import stage

    runtime = resolved_root(ROOT / ".install")
    retail = resolved_root(args.retail_base)
    q4 = resolved_root(args.q4_basepath)
    cache = resolved_root(ROOT / ".tmp/jkx/runtime-cache")
    client = runtime / ("jkx.exe" if os.name == "nt" else "openQ4-client_x64")
    require_file(client)
    stem = STEMS[kind]
    fitted = stem + "_fitted"
    output = stem + "_surface_refresh"
    maps = runtime / campaign_map_dir(kind)
    profile = resolved_root(ROOT / ".tmp/jkx/converter-scratch")
    game = profile / "jkx"
    profile_maps = profile / campaign_map_dir(kind)
    (game / "logs").mkdir(parents=True, exist_ok=True)
    ramp_output = game / "lights" / ASSET_NAMESPACE / output
    material = game / "materials" / ASSET_NAMESPACE / (output + "_surface_lights.mtr")
    temporary = [profile_maps / (output + suffix) for suffix in (".map", ".script", ".entities.json")]
    original = maps / (stem + ".map")
    proc = original.with_suffix(".proc")
    grid_paths = [maps / (stem + suffix) for suffix in GRID_SUFFIXES]
    baked_paths = [profile_maps / (stem + suffix) for suffix in GRID_SUFFIXES]
    if any(path.exists() for path in baked_paths):
        raise FileExistsError("Resolve existing converter grid outputs before refreshing Kejim")
    native_paths = [proc, maps / f"{stem}.cm", *sorted(maps.glob(f"{stem}.aas*"))]
    minimum = {stem + suffix for suffix in COMPILED_SUFFIXES[kind]}
    if not minimum.issubset(path.name for path in native_paths):
        raise ValueError(f"Missing staged collision or navigation for {stem}")
    compiled_paths = [profile_maps / path.name for path in native_paths]
    manifest_path = runtime / "campaign.json"
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    if (manifest.get("title"), manifest.get("campaign")) != ("jk2", "kejim"):
        raise ValueError("The staged runtime must contain the Kejim campaign")
    if any(path.exists() for path in (*temporary, ramp_output, material)):
        raise FileExistsError("Resolve the prior staged surface refresh outputs before running again")
    transaction = runtime / ".kejim-surface-refresh"
    transaction.mkdir()
    backups = []
    new_paths = []
    preserved_scratch = []
    rollback_complete = True
    try:
        def run(label: str, command: list[str]) -> str:
            name = "surface-refresh-" + label
            (profile / f"{name}-process.log").unlink(missing_ok=True)
            print(f"{stem} surface refresh {label}", flush=True)
            return native_run(client, runtime, q4, profile, cache, name, command, args.timeout)

        bsps, _ = extract_bsps(retail, transaction)
        log = run("convert", [
            "+jkxQ3Convert", "--namespace", ASSET_NAMESPACE, "surface-refresh", str(bsps[kind]), stem,
            output, str(retail), "trim-depth", "8", "64", "trim-area-sides",
            "trim-world-triangles", "trim-static-models",
            *(["refresh-movers"] if kind == "post" else []), "--light-stem", fitted,
        ])
        match = re.search(r"set source offset on (\d+) surface lights \((\d+) aimed toward adjacent walls\)", log)
        rectangles = re.search(r"(\d+) flat-panel surface lights used (\d+) rectangular masks", log)
        emission_masks = read_emission_masks(log)
        if not match or "attenuation ramps" not in log:
            raise RuntimeError("Staged Kejim surface conversion did not complete")
        original_data = original.read_bytes()
        replacement = transaction / original.name
        shutil.copyfile(temporary[0], replacement)
        guard_loose_map(replacement, original, manifest.get("outputSha256", {}).get(original.relative_to(runtime).as_posix()))
        replacement_material = transaction / (fitted + "_surface_lights.mtr")
        shutil.copyfile(material, replacement_material)
        targets = [
            (replacement, original),
            (replacement_material, runtime / material.relative_to(profile).with_name(replacement_material.name)),
        ]
        for source in sorted(ramp_output.iterdir()):
            if not re.fullmatch(r"surface_light_\d+(?:_owner_\d+)?_(?:xy|z)\.tga", source.name):
                raise ValueError(f"Unexpected fitted ramp {source}")
            targets.append((source, runtime / "jkx/lights" / ASSET_NAMESPACE / fitted / source.name))

        before_areas = PROC_AREA_COUNT.search(proc.read_text(encoding="utf-8"))
        if before_areas is None:
            raise ValueError("Staged Kejim PROC has no area count")
        for path in [dest for _, dest in targets] + [*native_paths, *grid_paths, manifest_path]:
            if not path.exists() and path not in (original, proc, *grid_paths, manifest_path):
                new_paths.append(path)
                continue
            require_file(path)
            backup = transaction / "backup" / path.relative_to(runtime)
            backup.parent.mkdir(parents=True, exist_ok=True)
            backup.hardlink_to(path)
            backups.append((str(backup), path.relative_to(runtime).as_posix()))
        stage(runtime, transaction / "surface-stage.json",
              [(str(src), dest.relative_to(runtime).as_posix()) for src, dest in targets])
        current_crc = compiled_geometry_crc(proc)
        if replacement.read_bytes() != original_data or any(
            compiled_geometry_crc(path) != current_crc for path in native_paths
        ):
            for path in compiled_paths:
                if path.exists():
                    saved = transaction / ("previous-scratch-" + path.name)
                    path.replace(saved)
                    preserved_scratch.append((saved, path))
                temporary.append(path)
            # Fixture halos are non-solid patches, but their geometry still
            # enters the shared PROC/CM/AAS map checksum.
            log = run("compile", ["+dmap", "savePath", "shadowOpt", "1", f"maps/jk2/{stem}"])
            for path in compiled_paths:
                require_file(path)
            after_areas = PROC_AREA_COUNT.search(compiled_paths[0].read_text(encoding="utf-8"))
            if ("shadowOpt = 1" not in log or "seconds to create AAS" not in log
                    or re.search(r"\*{3,}\s+leaked|AAS navigation for .* was not fully rebuilt", log, re.I)
                    or not after_areas or after_areas[1] != before_areas[1]):
                raise RuntimeError(f"Staged Kejim map did not compile cleanly: {stem}")
            if len({compiled_geometry_crc(path) for path in compiled_paths}) != 1:
                raise RuntimeError(f"Collision or navigation checksum differs from compiled PROC: {stem}")
            stage(runtime, transaction / "compiled-stage.json", [
                (str(src), dest.relative_to(runtime).as_posix())
                for src, dest in zip(compiled_paths, native_paths)
            ])
        for path in grid_paths:
            path.unlink()
        temporary.extend(baked_paths)
        manifest.setdefault("gridBakes", {})[kind] = bake_scene_grid(run, profile, kind, compiled_proc=proc)
        stage(runtime, transaction / "grid-stage.json",
              [(str(src), dest.relative_to(runtime).as_posix()) for src, dest in zip(baked_paths, grid_paths)])
        hashes = manifest["outputSha256"]
        for path in (original, *native_paths, *grid_paths):
            hashes[path.relative_to(runtime).as_posix()] = sha256_file(path)
        record_surface_light_outputs(runtime, kind, hashes)
        manifest["engineSha256"] = sha256_file(client)
        manifest["gameModuleSha256"] = sha256_file(selected_game_module(log, runtime))
        renderer = re.search(r"Loading renderer module: api='gl' path='([^']+)'", log)
        if renderer:
            renderer_path = Path(renderer[1]).resolve(strict=True)
            if renderer_path.parent != runtime:
                raise RuntimeError(f"Kejim surface refresh loaded a renderer outside .install: {renderer_path}")
            manifest["rendererModuleSha256"] = sha256_file(renderer_path)
        manifest.setdefault("surfaceOffsets", {})[kind] = {"projectors": int(match[1]), "wallWash": int(match[2])}
        if rectangles:
            manifest.setdefault("flatPanelMasks", {})[kind] = {
                "projectors": int(rectangles[1]), "uniqueMasks": int(rectangles[2]),
            }
        manifest.pop("flatwhiteMasks", None)
        manifest.setdefault("emissionMasks", {})[kind] = emission_masks
        atomic_write_text(manifest_path, json.dumps(manifest, indent=2) + "\n")
        print(f"Published {stem} surface lights and a rebuilt grid", flush=True)
    except BaseException:
        if backups:
            rollback_complete = False
            stage(runtime, transaction / "rollback.json", backups)
            for path in new_paths:
                path.unlink(missing_ok=True)
            rollback_complete = True
        raise
    finally:
        for path in (*temporary, material):
            path.unlink(missing_ok=True)
        for saved, path in preserved_scratch:
            saved.replace(path)
        if ramp_output.is_dir() and ramp_output.resolve() == ramp_output and ramp_output.is_relative_to(profile):
            shutil.rmtree(ramp_output)
        if rollback_complete and transaction.resolve() == transaction and transaction.is_relative_to(runtime):
            shutil.rmtree(transaction)


def refresh_staged(args: argparse.Namespace) -> None:
    """Rebuild maps in one scratch profile, reusing staged asset directories."""
    from stage_jkx_runtime import stage
    from stage_direct_run_game_module import atomic_write_text

    sys.path.insert(0, str(ROOT / "tools/jkx"))
    from launch_play import CAMPAIGN_ASSET_DIRS, make_directory_link

    runtime = resolved_root(ROOT / "builddir")
    installed = resolved_root(ROOT / ".install")
    retail = resolved_root(args.retail_base)
    q4 = resolved_root(args.q4_basepath)
    scratch = ROOT / ".tmp/jkx/converter-scratch"
    scratch.mkdir(parents=True, exist_ok=True)
    scratch = resolved_root(scratch)
    game = scratch / "jkx"
    game.mkdir(exist_ok=True)
    (game / "logs").mkdir(exist_ok=True)
    (game / "configs").mkdir(exist_ok=True)
    cache = resolved_root(ROOT / ".tmp/jkx/runtime-cache")
    client = runtime / ("jkx.exe" if os.name == "nt" else "openQ4-client_x64")
    require_file(client)
    manifest_path = installed / "campaign.json"
    prior_manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    if (prior_manifest.get("title"), prior_manifest.get("campaign")) != ("jk2", "kejim"):
        raise ValueError("Staged content does not identify the Kejim campaign")
    owned_path = scratch / "kejim_refresh_owned.json"
    if owned_path.exists():
        previous = json.loads(owned_path.read_text(encoding="utf-8"))
        for relative, expected in previous.items():
            target = scratch / relative
            if target.resolve() != target or not target.is_relative_to(game):
                raise ValueError(f"Invalid owned converter output: {relative}")
            if target.exists():
                if sha256_file(target) != expected:
                    raise ValueError(f"Owned converter output changed: {target}")
                target.unlink()
        owned_path.unlink()

    # The normal installed runtime remains intact until publication. The build
    # runtime sees shared assets through links, but cannot see the old maps.
    overlay = scratch / "content"
    overlay.mkdir(exist_ok=True)
    overlay_game = overlay / "jkx"
    overlay_game.mkdir(exist_ok=True)
    def asset_lookup(source: Path, destination: Path, *, expand: bool = False) -> None:
        if any(stem in source.name for stem in STEMS.values()):
            if destination.is_file():
                if not os.path.samefile(source, destination):
                    raise ValueError(f"Unexpected scoped converter asset: {destination}")
                destination.unlink()
            return
        if source.is_file():
            if destination.exists():
                if not os.path.samefile(source, destination):
                    # Atomic staging replaces the source inode. Refresh its old
                    # hard link only inside the converter-owned lookup overlay.
                    if not destination.is_file() or destination.resolve() != destination or not destination.is_relative_to(overlay_game):
                        raise ValueError(f"Unexpected converter asset file: {destination}")
                    destination.unlink()
                    os.link(source, destination)
            else:
                os.link(source, destination)
            return
        if not expand:
            if destination.exists() or destination.is_symlink():
                if destination.resolve() != source.resolve():
                    raise ValueError(f"Unexpected converter asset link: {destination}")
            else:
                make_directory_link(destination, source)
            return
        if destination.exists() and destination.resolve() != destination:
            if destination.resolve() != source.resolve():
                raise ValueError(f"Unexpected converter asset directory: {destination}")
            if destination.is_symlink():
                destination.unlink()
            else:
                destination.rmdir()  # Remove this junction, never its target.
        destination.mkdir(exist_ok=True)
        for child in source.iterdir():
            asset_lookup(child, destination / child.name,
                         expand=child.is_dir() and child.name in ("jk2", "q3convert", "material"))

    asset_lookup(q4 / "q4base", overlay / "q4base")
    for name in CAMPAIGN_ASSET_DIRS:
        source = installed / "jkx" / name
        if name != "maps" and source.is_dir():
            asset_lookup(source, overlay_game / name, expand=True)
    for kind, stem in STEMS.items():
        verify_empty_slots(runtime, stem)
        for suffix in (".map", ".proc", ".script", ".sightgrid", ".waypoints", *GRID_SUFFIXES):
            if (game / "maps/jk2" / (stem + suffix)).exists():
                raise ValueError(f"Unowned scratch output already exists: {stem}{suffix}")

    before = {path.relative_to(scratch).as_posix(): (path.stat().st_size, path.stat().st_mtime_ns)
              for path in game.rglob("*") if path.is_file()}
    sources = scratch / "input"
    sources.mkdir(exist_ok=True)
    for kind, stem in STEMS.items():
        path = sources / (stem + ".bsp")
        if path.exists():
            if sha256_file(path) != MAP_HASHES[kind]:
                raise ValueError(f"Unexpected scratch BSP: {path}")
            path.unlink()
    lock = ROOT / ".tmp/jkx-kejim-campaign.lock"
    lock.mkdir()
    try:
        def run(label: str, command: list[str]) -> str:
            label = "refresh-" + label
            (scratch / (label + "-process.log")).unlink(missing_ok=True)
            print(f"Kejim refresh phase {label}", flush=True)
            return native_run(client, runtime, overlay, scratch, cache, label, command, args.timeout)

        preflight = run("filesystem-preflight", ["+dmap"])
        module = selected_game_module(preflight, runtime)
        engine_hash = sha256_file(client)
        module_hash = sha256_file(module)
        bsps, identity = extract_bsps(retail, sources)
        grids = {}
        surfaces = {}
        # Post validates its destination against the converted Base map.
        for kind in ("base", "post"):
            export_scene(run, scratch, retail, kind, bsps[kind], args.lighting, brush_world=args.brush_world)
            compile_scene(run, runtime, scratch, kind)
            scene = f"jk2/{STEMS[kind]}"
            checked = run(f"{kind}-load-check", [
                "+set", "com_skipLoadingContinue", "1", "+set", "com_loadingContinueAutoAdvance", "1",
                "+set", "r_useLightGrid", "0", "+devmap", scene,
                "+waitMsec", "100", "+echo", "KEJIM_LOAD_CHECK_DONE",
            ])
            if "ERROR:" in checked or "FATAL:" in checked or "KEJIM_LOAD_CHECK_DONE" not in checked:
                raise RuntimeError(f"Fresh Kejim script/map failed to initialize: {kind}")
        # Both scripts must initialize before spending time on any grid bake.
        for kind in ("post", "base"):
            if args.lighting != "retained":
                surfaces[kind] = fit_surface_lights(run, scratch, retail, kind, bsps[kind])
                compile_scene(run, runtime, scratch, kind, fitted=True)
            if args.lighting == GROUPED_GRID_LIGHTING:
                grids[kind] = bake_scene_grid(run, scratch, kind)
            bsps[kind].unlink()
        sources.rmdir()
        if sha256_file(client) != engine_hash or sha256_file(module) != module_hash:
            raise RuntimeError("Build runtime changed during Kejim conversion")
        receipts = {}
        for kind, stem in STEMS.items():
            suffixes = (".map", ".script", ".entities.json", ".sightgrid", ".waypoints", *COMPILED_SUFFIXES[kind])
            if (scratch / campaign_map_dir(kind) / (stem + ".fixtures.json")).exists():
                suffixes += (".fixtures.json",)
            if kind in grids:
                suffixes += GRID_SUFFIXES
            for suffix in suffixes:
                relative = campaign_map_dir(kind) / (stem + suffix)
                receipts[relative.as_posix()] = sha256_file(scratch / relative)
            if kind in surfaces:
                record_surface_light_outputs(scratch, kind, receipts)
        manifest = {
            "schemaVersion": 1, "title": "jk2", "campaign": "kejim", "sourceBsp": identity,
            "maps": {kind: f"jk2/{stem}" for kind, stem in STEMS.items()},
            "compiler": ["dmap", "savePath", "shadowOpt", "1"], "assetPhases": PHASES,
            "brushWorld": args.brush_world, "lighting": args.lighting, "engineSha256": engine_hash, "gameModuleSha256": module_hash,
            "outputSha256": receipts, "surfaceVolumesTrimmed": surfaces, "gridBakes": grids,
            "qualification": "Fresh conversion/compilation/bake; full gameplay remains unqualified.",
            "assetReuse": "Existing .install/jkx assets through a read-only lookup overlay.",
        }
        atomic_write_text(scratch / "campaign.json", json.dumps(manifest, indent=2) + "\n")
        entries = []
        for path in game.rglob("*"):
            if not path.is_file():
                continue
            relative = path.relative_to(scratch).as_posix()
            old = before.get(relative)
            if path.relative_to(game).parts[0] in CAMPAIGN_ASSET_DIRS and old != (path.stat().st_size, path.stat().st_mtime_ns):
                entries.append((str(path), relative))
        entries.append((str(scratch / "campaign.json"), "campaign.json"))
        # Gate the whole transaction before copying even the first compiled file.
        for source, relative in entries:
            if relative.endswith(".map"):
                guard_loose_map(Path(source), installed / relative, prior_manifest.get("outputSha256", {}).get(relative))
        changed = stage(installed, scratch / "kejim_refresh_stage.json", entries)
        print(f"Published {len(changed)} changed runtime files", flush=True)
        # Retire only the old campaign manifest's superseded map paths.
        for relative in prior_manifest.get("outputSha256", {}):
            if relative not in receipts and relative.startswith("jkx/maps/q3convert/kejim_base."):
                target = installed / relative
                if target.resolve() != target or not target.is_relative_to(installed / "jkx/maps"):
                    raise ValueError(f"Unexpected legacy campaign path: {target}")
                target.unlink(missing_ok=True)
        # Older builds produced additional navigation hulls outside the
        # manifest. They belong to this retired scene, not to a backup tree.
        for target in (installed / "jkx/maps/q3convert").glob("kejim_base.*"):
            if target.resolve() != target or not target.is_file():
                raise ValueError(f"Unexpected legacy campaign path: {target}")
            target.unlink()
        published = {relative for _, relative in entries}
        for directory, pattern in (("sound", r"q3convert_kejim_(post|base)_(cue|ambient)_\d+\.sndshd"),
                                   ("sound/jk2", r"kejim_(post|base)_cue_\d+\.wav")):
            for target in (installed / "jkx" / directory).iterdir():
                if re.fullmatch(pattern, target.name) and target.relative_to(installed).as_posix() not in published:
                    if target.resolve() != target or not target.is_file():
                        raise ValueError(f"Unexpected legacy campaign sound: {target}")
                    target.unlink()
        print("Fresh Kejim campaign staged under jk2/", flush=True)
    finally:
        owned = {}
        for path in game.rglob("*"):
            if path.is_file():
                relative = path.relative_to(scratch).as_posix()
                if path.relative_to(game).parts[0] in (*ASSET_DIRECTORIES, "maps", "reports") and before.get(relative) != (path.stat().st_size, path.stat().st_mtime_ns):
                    owned[relative] = sha256_file(path)
        atomic_write_text(owned_path, json.dumps(owned, indent=2) + "\n")
        lock.rmdir()


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--campaign", required=True, choices=("kejim",))
    parser.add_argument("--title", required=True, choices=("jk2",))
    parser.add_argument("--retail-base", type=Path, required=True)
    parser.add_argument("--q4-basepath", type=Path, required=True)
    parser.add_argument("--brush-world", action=argparse.BooleanOptionalAction, default=True,
                        help="export editable world and entity brushes and patches (default: enabled)")
    parser.add_argument("--lighting", choices=("retained", "raycast-all-live", GROUPED_GRID_LIGHTING), default="retained",
                        help="use retained lights, ray-trimmed surface lights, or grouped lights with native grids")
    parser.add_argument("--output", type=Path, help="fresh profile path inside this workspace's .tmp")
    parser.add_argument("--refresh-mouse", action="store_true", help="refresh only the staged mouse definition and cues")
    parser.add_argument("--refresh-staged-script", choices=("post", "base"), help="regenerate only a staged campaign mission script")
    parser.add_argument("--source-bsp", type=Path, help="extracted retail BSP for a script-only refresh")
    parser.add_argument("--refresh-staged", action="store_true", help="reconvert staged maps using existing assets and one reusable scratch profile")
    parser.add_argument("--refresh-staged-surfaces", choices=("post", "base", "both"),
                        help="refresh the selected staged surface lights and grids in .install")
    parser.add_argument("--refresh-staged-post-surfaces", action="store_true",
                        help="refresh only the current Kejim Post surface lights and grid in .install")
    parser.add_argument("--timeout", type=int, default=900, help="seconds per native phase")
    args = parser.parse_args()
    if sys.platform not in ("win32", "linux") or args.timeout < 1:
        parser.error("Requires the Windows/Linux staged client and a positive timeout")

    if args.refresh_mouse:
        if any((args.refresh_staged_script, args.source_bsp, args.refresh_staged, args.output,
                args.refresh_staged_surfaces, args.refresh_staged_post_surfaces)):
            parser.error("Choose one campaign output mode")
        from stage_direct_run_game_module import atomic_copy_if_changed
        profile = ROOT / ".tmp/jkx/test-profiles/kejim-animation-refresh"
        runtime = ROOT / ".install"
        client = runtime / ("jkx.exe" if os.name == "nt" else "openQ4-client_x64")
        label = "refresh-mouse-actor"
        (profile / (label + "-process.log")).unlink(missing_ok=True)
        log = native_run(client, runtime, args.q4_basepath.resolve(), profile, ROOT / ".tmp/jkx/runtime-cache",
                         label, ["+jkxQ3Convert", "jk2-base-mouse", str(args.retail_base.resolve()), "--actor-only"],
                         args.timeout)
        if "exported JK2 mouse actor data" not in log:
            raise RuntimeError("Mouse export failed; inspect " + str(profile / (label + "-process.log")))
        game, installed = profile / "jkx", runtime / "jkx"
        bank = "sound/mouse_actor.sndshd"
        samples = outcast_samples(game / bank)
        if len(samples) != 8:
            raise ValueError("Incomplete mouse actor sound bank")
        files = []
        for sample in sorted(samples):
            source = asset_bundle_path(game, game, sample)
            dest = asset_bundle_path(installed, installed, sample)
            if dest.exists():
                # The native binder reuses an identical installed sample.
                require_file(dest)
                if source.exists() and sha256_file(source) != sha256_file(dest):
                    raise FileExistsError(dest)
            else:
                require_file(source)
                files.append(sample)
        for name in (*files, bank, "def/base_mouse.def"):
            atomic_copy_if_changed(game / name, installed / name)
        return

    if args.refresh_staged_script or args.source_bsp:
        if (not args.refresh_staged_script or not args.source_bsp or args.refresh_staged or args.output
                or args.refresh_staged_surfaces or args.refresh_staged_post_surfaces):
            parser.error("Select script-only refresh with its source BSP")
        lock = ROOT / ".tmp/jkx-kejim-campaign.lock"
        lock.mkdir()
        try:
            refresh_staged_script(args, args.refresh_staged_script)
        finally:
            lock.rmdir()
        return

    if args.refresh_staged_post_surfaces or args.refresh_staged_surfaces:
        if args.refresh_staged or args.output is not None or (
            args.refresh_staged_post_surfaces and args.refresh_staged_surfaces
        ):
            parser.error("Choose one campaign output mode")
        selection = args.refresh_staged_surfaces or "post"
        for kind in (("post", "base") if selection == "both" else (selection,)):
            refresh_staged_surfaces(args, kind)
        return

    if args.refresh_staged:
        refresh_staged(args)
        return
    if args.output is None:
        parser.error("--output is required unless --refresh-staged is selected")

    scratch = resolved_root(ROOT / ".tmp")
    cache = scratch / "jkx/runtime-cache"
    if cache.resolve() != cache:
        raise ValueError(f"Unexpected or redirected shared cache: {cache}")
    cache.mkdir(parents=True, exist_ok=True)
    cache = resolved_root(cache)
    asset_cache = scratch / "jkx/campaign-asset-cache"
    if asset_cache.resolve() != asset_cache:
        raise ValueError(f"Unexpected or redirected campaign asset cache: {asset_cache}")
    asset_cache.mkdir(exist_ok=True)
    asset_cache = resolved_root(asset_cache)
    runtime = resolved_root(ROOT / "builddir")
    retail = resolved_root(args.retail_base)
    q4 = resolved_root(args.q4_basepath)
    require_file(q4 / "q4base/pak001.pk4")
    client = runtime / ("jkx.exe" if os.name == "nt" else "openQ4-client_x64")
    require_file(client)
    if args.output.name in ("", ".", ".."):
        parser.error("Campaign output requires a fresh profile name")
    parent = resolved_root(args.output.parent)
    output = parent / args.output.name
    if not output.is_relative_to(scratch) or any(
            output.is_relative_to(root) or root.is_relative_to(output)
            for root in (runtime, retail, q4, cache, asset_cache)):
        raise ValueError(f"Campaign output must stay in its own ignored workspace profile: {output}")
    pending = output.with_name(output.name + ".pending")
    lock = scratch / "jkx-kejim-campaign.lock"
    lock.mkdir()
    try:
        for path in (output, pending):
            if path.exists() or path.is_symlink():
                raise FileExistsError(f"Campaign profile or prior partial conversion exists: {path}")
        for stem in STEMS.values():
            for root in (runtime, q4):
                verify_empty_slots(root, stem)
        pending.mkdir()
        (pending / "jkx/logs").mkdir(parents=True)
        sources = pending / "input"
        sources.mkdir()

        def run(label: str, command: list[str]) -> str:
            print(f"Kejim conversion phase {label}", flush=True)
            return native_run(client, runtime, q4, pending, cache, label, command, args.timeout)

        preflight = run("filesystem-preflight", ["+dmap"])
        if "savePath" not in preflight or "write text compiler output only under fs_savepath" not in preflight:
            raise RuntimeError("This staged runtime lacks isolated dmap savePath support")
        module = selected_game_module(preflight, runtime)
        engine_hash = sha256_file(client)
        module_hash = sha256_file(module)
        bsps, identity = extract_bsps(retail, sources)
        asset_bundle = prepare_assets(run, pending / "jkx", retail, q4, runtime, engine_hash, asset_cache)
        grid_bakes = {}
        surface_fits = {}
        for kind in ("base", "post"):
            export_scene(run, pending, retail, kind, bsps[kind], args.lighting, brush_world=args.brush_world)
            compile_scene(run, runtime, pending, kind)
            if args.lighting != "retained":
                surface_fits[kind] = fit_surface_lights(run, pending, retail, kind, bsps[kind])
                compile_scene(run, runtime, pending, kind, fitted=True)
            if args.lighting == GROUPED_GRID_LIGHTING:
                grid_bakes[kind] = bake_scene_grid(run, pending, kind)
            bsps[kind].unlink()
        sources.rmdir()
        output_hashes = {}
        for kind, stem in STEMS.items():
            suffixes = (".map", ".script", ".entities.json", ".sightgrid", ".waypoints", *COMPILED_SUFFIXES[kind])
            if kind in grid_bakes:
                suffixes += GRID_SUFFIXES
            for suffix in suffixes:
                relative = campaign_map_dir(kind) / (stem + suffix)
                output_hashes[relative.as_posix()] = sha256_file(pending / relative)
            if kind in surface_fits:
                record_surface_light_outputs(pending, kind, output_hashes)
        if sha256_file(client) != engine_hash or sha256_file(module) != module_hash:
            raise RuntimeError("The staged engine or game module changed during campaign conversion")
        published_bundle = verify_asset_bundle(asset_cache / asset_bundle["fingerprint"],
                                              asset_bundle["fingerprint"])
        verify_asset_links(pending / "jkx", published_bundle)
        manifest = {
            "schemaVersion": 1, "title": "jk2", "campaign": "kejim", "sourceBsp": identity,
            "maps": {"base": f'jk2/{STEMS["base"]}', "post": f"jk2/{STEMS['post']}"},
            "compiler": ["dmap", "savePath", "shadowOpt", "1"], "assetPhases": PHASES,
            "assetBundle": asset_bundle,
            "brushWorld": args.brush_world, "lighting": args.lighting,
            "engineSha256": engine_hash, "gameModuleSha256": module_hash, "outputSha256": output_hashes,
            "qualification": "Conversion and compilation checks only; full gameplay and dependencies unqualified.",
        }
        if grid_bakes:
            manifest["gridBakes"] = grid_bakes
        if surface_fits:
            manifest["surfaceVolumesTrimmed"] = surface_fits
        (pending / "campaign.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
        if output.exists() or output.is_symlink():
            raise FileExistsError(output)
        pending.rename(output)
        print(f"Exported and compiled the two Kejim maps in {output}", flush=True)
    except BaseException:
        if pending.is_dir():
            print(f"Incomplete campaign retained for diagnosis at {pending}", file=sys.stderr)
        raise
    finally:
        lock.rmdir()


if __name__ == "__main__":
    main()
