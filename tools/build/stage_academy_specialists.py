# Copyright (C) 2026 JKX
"""Publish the native Academy arena cast or campaign beasts without rebaking maps."""

import argparse
from hashlib import file_digest
import json
import os
from pathlib import Path
import re
import time

from convert_kejim_campaign import native_run
from shared_images import dependencies as shared_images
from convert_yavin import model_dependencies


ROOT = Path(__file__).resolve().parents[2]
WORK = ROOT / ".tmp/jkx"
PROFILE = WORK / "converter-scratch"
SOURCE = PROFILE / "jkx"
RUNTIME = ROOT / ".install"
DEST = RUNTIME / "jkx"
TASKS = {
    "arena-actors": ("arena", "def/jk3_arena_npcs.def", "exported arena cast"),
    "campaign-beasts": ("campaign", "def/jk3_campaign_beasts.def", "exported campaign beasts"),
}
LEGACY = ("rancor", "wampa", "r5d2", "r5d2_imp")
BANK = r"models/jk3/anims/v\d+_[a-z0-9_]+"
CLIP = rf"{BANK}/(?:clips|[\w-]+\.md5anim)"
SAMPLE = r"sound/jk3/(?:chars|effects|interface|movers|weapons)/[\w/-]+\.wav"
DEBRIS = (r"models/jk3/players/droids/probe_droid_(?:big|sm)leg\.lwo"
          r"|materials/jk3/md3_[a-f0-9]{8}_md3_\d+\.mtr"
          r"|textures/jk3/md3_[a-f0-9]{8}_md3_\d+/[\w.-]+\.(?:tga|png|jpg|dds)")
SHARED = re.compile(rf"{CLIP}|textures/jkx/[\w./-]+\.(?:jpg|tga)|{SAMPLE}|{DEBRIS}")


def checked(root, key):
    path = root / key
    if (not re.fullmatch(r"[a-zA-Z0-9_./-]+", key) or path.resolve() != path
            or not path.is_relative_to(root) or path.relative_to(root).as_posix() != key):
        raise ValueError(f"Unsafe specialist output {key!r}")
    return path


def digest(path):
    with path.open("rb") as stream:
        return file_digest(stream, "sha256").hexdigest()


def local_outputs(scene, declaration):
    stem = rf"{scene}_npc_[a-z0-9_]+"
    static = r"arena_npc_(?:mouse|remote_sp|remote|seeker)"
    return re.compile("|".join((
        re.escape(declaration),
        rf"effects/jk3/{scene}_quake_smaller\.fx",
        r"(?:models/jk3/campaign_mark_ammo_(?:blaster|powercell|metallic_bolts)\.lwo"
        r"|materials/jk3/campaign_mark_ammo_(?:blaster|powercell|metallic_bolts)_md3_\d+\.mtr"
        r"|textures/jk3/campaign_mark_ammo_(?:blaster|powercell|metallic_bolts)_md3_\d+/image_\d+\.(?:jpg|tga|png|dds)"
        r"|sound/jk3/campaign_mark_pickup\.wav)" if scene == "campaign" else r"(?!)",
        r"(?:materials/jk3/mrancor\.mtr|effects/jk3/mrancor/breath\.fx"
        r"|textures/jk3/mrancor/(?:snowpuff2\.tga|darkpuff\.tga|flare\.jpg))"
        if scene == "campaign" else r"(?!)",
        r"(?:materials/jk3/sand\.mtr|sound/jk3_sand\.sndshd|sound/jk3/sand/(?:dirt[1-4]|wall_smash)\.wav"
        r"|textures/jk3/sand/(?:sand_decal1\.png|wclouda\.tga)|effects/jk3/sand/sand_(?:move(?:_breach)?|spray)\.fx)"
        if scene == "campaign" else r"(?!)",
        rf"(?:models/jk3/{static}\.lwo|materials/jk3/{static}\.mtr|textures/jk3/{static}\.jpg)"
        if scene == "arena" else r"(?!)",
        r"(?:effects/jk3/arena_npc_(?:probe|interrogator)_death\.fx"
        r"|materials/jk3/arena_npc_(?:probe|interrogator)_death\.mtr"
        r"|textures/jk3/arena_npc_(?:probe|interrogator)_death_\w+\.(?:jpg|tga))" if scene == "arena" else r"(?!)",
        rf"sound/jk3_{stem}\.sndshd",
        r"sound/jk3_arena_(?:r2d2|r5d2|gonk|protocol|mouse)\.sndshd" if scene == "arena" else r"(?!)",
        # Old nested declarations are receipt-owned for cleanup only.
        rf"def/jk3_sight_{stem}\.def",
        rf"models/jk3/{stem}\.(?:md5mesh|q3anims)",
        rf"materials/jk3/{stem}_skin_\d+\.mtr",
        rf"textures/jk3/{stem}_skin_\d+/(?:image_\d+|reflection_[np][xyz])\.(?:png|jpg|tga|dds)",
        rf"sound/jk3/{stem}\.(?:wav|sndshd)",
        r"sound/jk3/arena_(?:r2d2|r5d2|gonk|protocol|mouse)\w*\.(?:wav|sndshd)" if scene == "arena" else r"(?!)",
    )))


def scratch_files(scene, pattern):
    # Native material provenance is scratch-only, but also blocks re-export.
    for path in (SOURCE / "source/jk3").glob(f"{scene}_npc_*_skin_*.*"):
        if re.fullmatch(rf"{scene}_npc_[a-z0-9_]+_skin_\d+\.(?:image|shader)(?:\.pending)?", path.name):
            yield checked(SOURCE, path.relative_to(SOURCE).as_posix())
    if scene == "campaign":
        for path in (SOURCE / "source/jk3").glob("campaign_mark_ammo_*_md3_*.*"):
            if re.fullmatch(r"campaign_mark_ammo_(?:blaster|powercell|metallic_bolts)_md3_\d+\.(?:image|shader)(?:\.pending)?", path.name):
                yield checked(SOURCE, path.relative_to(SOURCE).as_posix())
        for folder in ("sound/jk3/sand", "textures/jk3/sand", "effects/jk3/sand",
                       "textures/jk3/mrancor", "effects/jk3/mrancor", "materials/jk3", "sound"):
            for path in (SOURCE / folder).glob("*"):
                key = path.relative_to(SOURCE).as_posix()
                # The scene glob below owns campaign_npc_sand_creature skins.
                # Yield each file once so rollback can move it atomically.
                if path.is_file() and "campaign_" not in key and pattern.fullmatch(key.removesuffix(".pending")):
                    yield checked(SOURCE, key)
    for folder in ("def", "effects/jk3", "models/jk3", "materials/jk3", "textures/jk3", "sound/jk3", "sound"):
        for entry in (SOURCE / folder).glob(f"*{scene}_*"):
            for path in entry.rglob("*") if entry.is_dir() else (entry,):
                key = path.relative_to(SOURCE).as_posix()
                if path.is_file() and pattern.fullmatch(key.removesuffix(".pending")):
                    yield checked(SOURCE, key)


def probe_debris():
    """Publish only new debris dependencies, leaving existing shared files in place."""
    models = {f"models/jk3/players/droids/probe_droid_{size}leg.lwo" for size in ("big", "sm")}
    meshes = [checked(DEST if (DEST / key).exists() else SOURCE, key) for key in models]
    for key in sorted(models | model_dependencies(SOURCE, meshes, DEST)):
        source = checked(SOURCE, key)
        target = checked(DEST, key)
        if not re.fullmatch(DEBRIS, key):
            raise ValueError(f"Unexpected probe model dependency {key}")
        if target.is_file():
            if source.is_file() and digest(source) != digest(target):
                raise ValueError(f"Conflicting probe dependency {key}")
        elif source.is_file():
            yield key
        else:
            raise FileNotFoundError(key)


def legacy_files(declaration):
    """Adopt only the four original actors and their referenced media."""
    data = checked(DEST, declaration).read_text(encoding="utf-8")
    expected = {f"jk3_arena_npc_{name}{suffix}" for name in LEGACY for suffix in ("", "_spawner")}
    if set(re.findall(r"^entityDef\s+(\S+)", data, re.M)) != expected:
        raise ValueError("Not the four-role legacy arena cast")
    keys = {declaration}
    for role in LEGACY:
        stem = f"arena_npc_{role}"
        mesh = f"models/jk3/{stem}.md5mesh"
        keys.update((mesh, f"models/jk3/{stem}.q3anims", f"def/jk3_sight_{stem}.def"))
        model = checked(DEST, mesh).read_text(encoding="utf-8")
        for skin in set(re.findall(rf"textures/jk3/({stem}_skin_\d+)/material", model)):
            material = f"materials/jk3/{skin}.mtr"
            keys.add(material)
            text = checked(DEST, material).read_text(encoding="utf-8")
            keys.update(re.findall(rf"textures/jk3/{skin}/image_\d+\.(?:png|jpg|tga|dds)", text))
    for stem in ("arena_npc_rancor", "arena_npc_wampa", "arena_r5d2"):
        shader = f"sound/jk3/{stem}.sndshd"
        keys.add(shader)
        text = checked(DEST, shader).read_text(encoding="utf-8")
        keys.update(re.findall(rf"sound/jk3/{stem}_\w+\.wav", text))
    return {key: digest(checked(DEST, key)) for key in sorted(keys)}


def move(source, target):
    target.parent.mkdir(parents=True, exist_ok=True)
    if target.exists() or target.is_symlink():
        raise FileExistsError(target)
    source.rename(target)


def bank_files(keys):
    # Native .q3anims bindings name content-addressed banks. Other casts
    # can already depend on them, so never retire or replace an existing bank.
    indexes = set()
    for key in keys:
        if key.endswith(".q3anims"):
            index = (SOURCE / key).read_text(encoding="utf-8").strip().strip('"')
            if not re.fullmatch(rf"{BANK}/clips", index):
                raise ValueError(f"Invalid animation bank in {key}")
            indexes.add(index)
    if not indexes:
        raise ValueError("Missing specialist animation bindings")
    for index in sorted(indexes):
        local = checked(SOURCE, index)
        installed = checked(DEST, index)
        text = (local if local.exists() else installed).read_text(encoding="utf-8")
        clips = set(re.findall(r'^clip "[^"]+" "([^"]+)"', text, re.M))
        if not clips:
            raise ValueError(f"Empty animation bank {index}")
        for key in sorted(clips | {index}):
            if not re.fullmatch(CLIP, key) or Path(key).parent != Path(index).parent:
                raise ValueError(f"Invalid clip {key} in {index}")
            source = checked(SOURCE, key)
            target = checked(DEST, key)
            if target.is_file():
                if source.is_file() and digest(source) != digest(target):
                    raise ValueError(f"Conflicting shared clip {key}")
            else:
                yield key


def shared_samples(declarations):
    """Only add files referenced by the native cast and sound banks."""
    samples = set()
    for key in declarations:
        body = checked(SOURCE, key).read_text(encoding="utf-8")
        samples.update(re.findall(rf'(?:^|[\s"])({SAMPLE})(?=$|[\s"])', body, re.M))
    for key in sorted(samples):
        source = checked(SOURCE, key)
        target = checked(DEST, key)
        if target.is_file():
            if target.stat().st_size <= 44 or (source.is_file() and digest(source) != digest(target)):
                raise ValueError(f"Conflicting shared sample {key}")
        elif not source.is_file() or source.stat().st_size <= 44:
            raise ValueError(f"Missing shared sample {key}")
        else:
            yield key


def installed_assets(root, receipt, pattern):
    """A fresh loose installation can omit previously exported cast files."""
    installed = {}
    for key, expected in receipt.items():
        path = checked(root, key)
        if not (pattern.fullmatch(key) or SHARED.fullmatch(key)):
            raise ValueError(f"Unowned specialist asset {key}")
        if not path.exists() and not path.is_symlink():
            continue
        if not path.is_file() or digest(path) != expected:
            raise ValueError(f"Modified specialist asset {key}")
        installed[key] = expected
    return installed


def validate_export(scene, success, log, label):
    # The converter checks the active banks. Academy requests one
    # Outcast-only ignition cue and deliberately leaves it unbound.
    optional = r" inactive arena cue | arena skin absent: | arena voice absent: "
    if scene == "arena":
        optional += r"| boba_fett has no Academy ignition sample sound/effects/combustfire\.mp3(?=\r?$)"
    failure = rf"(?:FATAL )?ERROR:|WARNING: .*jkxQ3Convert:(?!{optional})"
    if f"jkxQ3Convert: {success}" not in log or re.search(failure, log, re.M):
        raise RuntimeError(f"Inspect {PROFILE}/jkx/logs/{label}.log")


def stage(args):
    scene, declaration, success = TASKS[args.task]
    pattern = local_outputs(scene, declaration)
    receipt = checked(WORK, f"{args.task}.json")
    label = f"{args.task}-{time.time_ns()}"
    backup = WORK / "specialist-backups" / label
    if args.adopt_legacy:
        if scene != "arena" or receipt.exists():
            raise ValueError("--adopt-legacy is only for an unreceipted four-role arena cast")
        previous = legacy_files(declaration)
    else:
        previous = json.loads(receipt.read_text(encoding="utf-8")) if receipt.exists() else {}
    if receipt.exists() and declaration not in previous:
        raise ValueError(f"Incomplete receipt {receipt}")
    installed = installed_assets(DEST, previous, pattern)
    if (DEST / declaration).exists() and declaration not in previous:
        raise FileExistsError(f"Unowned {declaration}. Use --adopt-legacy only for the original four-role arena cast.")
    if not SOURCE.is_dir() or SOURCE.resolve() != SOURCE or DEST.resolve() != DEST:
        raise ValueError("Expected the existing converter scratch profile and staged runtime")
    backup.mkdir(parents=True)
    (backup / "previous.json").write_text(json.dumps(previous, indent=2), encoding="utf-8")
    print("Specialist backup:", backup, flush=True)
    # Interrupted runs can leave a mesh or .pending file even without
    # the final declaration. Never promote any such pre-existing file.
    for path in list(scratch_files(scene, pattern)):
        move(path, backup / "scratch" / path.relative_to(SOURCE))
    saved = []
    published = []
    try:
        # fs_cdpath includes .install. Only verified scene-local files may
        # be taken out of the search path while the native exporter runs.
        for key in installed:
            if pattern.fullmatch(key):
                move(DEST / key, backup / "installed" / key)
                saved.append(key)
        client = RUNTIME / ("jkx.exe" if os.name == "nt" else "openQ4-client_x64")
        command = ["+jkxQ3Convert", "--title", "jk3", args.task, str(args.academy.resolve(strict=True))]
        log = native_run(client, RUNTIME, args.q4.resolve(strict=True), PROFILE, WORK / "runtime-cache",
                         label, command, args.timeout, render_api="vulkan")
        # Rancor has animation cues for unused clip slots. The converter
        # reports these explicitly and still validates the active bank.
        # Missing legacy Reborn skins use the campaign material mapping. Some legacy
        # Jedi profiles name an absent voice bank and emit no voice bindings.
        validate_export(scene, success, log, label)
        keys = {path.relative_to(SOURCE).as_posix() for path in scratch_files(scene, pattern)
                if path.parent != SOURCE / "source/jk3"}
        if declaration not in keys or any(key.endswith(".pending") for key in keys):
            raise ValueError(f"Incomplete native export {label}")
        if scene == "arena":
            for actor in ("probe", "interrogator"):
                stem = f"arena_npc_{actor}_death"
                required = {f"effects/jk3/{stem}.fx", f"materials/jk3/{stem}.mtr", f"sound/jk3_{stem}.sndshd"}
                if missing := required - keys:
                    raise ValueError(f"Incomplete {actor} explosion {sorted(missing)}")
            keys.update(probe_debris())
            # A cached static model may serve multiple NPC names. Check the
            # actual declaration before publishing any part of its asset set.
            text = (SOURCE / declaration).read_text(encoding="utf-8")
            for model in re.findall(r'"model"\s+"models/jk3/(arena_npc_[a-z0-9_]+)\.lwo"', text):
                expected = {f"models/jk3/{model}.lwo", f"materials/jk3/{model}.mtr", f"textures/jk3/{model}.jpg"}
                if missing := expected - keys:
                    raise ValueError(f"Incomplete static droid {model}: {sorted(missing)}")
        if scene == "campaign":
            text = (SOURCE / declaration).read_text(encoding="utf-8")
            for ammo in ("blaster", "powercell", "metallic_bolts"):
                stem = f"campaign_mark_ammo_{ammo}"
                required = {f"models/jk3/{stem}.lwo", f"materials/jk3/{stem}_md3_0.mtr"}
                actor = re.search(rf"entityDef jk3_mark_ammo_{ammo} \{{([^}}]*)\}}", text)
                if not required <= keys or not actor or '"snd_acquire" "sound/jk3/weapons/w_pkup.wav"' not in actor[1]:
                    raise ValueError(f"Incomplete Mark ammunition {ammo}")
            breath = "effects/jk3/mrancor/breath.fx"
            if sum("mrancor" in key for key in keys) != 5 or breath not in keys:
                raise RuntimeError("Incomplete mutant Rancor effect bundle")
            pulse = (SOURCE / breath).read_text()
            # The converter orders scalar ranges, including descending source pairs.
            if (pulse.count('spawner "breath_') != 4 or pulse.count("impact { bounce 0.3,0.7 }") != 1
                    or any(f'"jk3/mrancor/{name}"' not in pulse for name in ("puffdark", "snowpuff2", "fxflare"))
                    or f'"fx_breath" "{breath}"' not in (SOURCE / declaration).read_text()):
                raise ValueError("Invalid mutant Rancor breath bindings or impact range")
        if scene == "campaign" and len([key for key in keys if "/sand/" in key]) != 10:
            raise ValueError(f"Incomplete Sand Creature media in {label}")
        banks = [key for key in keys if key.endswith(".sndshd")]
        if not banks or any(Path(key).parent != Path("sound") for key in banks):
            raise ValueError(f"Undiscoverable actor sound bank in {label}")
        keys.update(shared_samples([declaration, *banks]))
        keys.update(shared_images(SOURCE, DEST, keys))
        keys.update(bank_files(keys))
        assets = {key: value for key, value in installed.items() if SHARED.fullmatch(key)}
        for key in keys:
            if checked(DEST, key).exists():
                raise FileExistsError(f"Unowned specialist output {key}")
            assets[key] = digest(checked(SOURCE, key))
        pending = backup / "receipt.pending"
        pending.write_text(json.dumps(assets, indent=2, sort_keys=True), encoding="utf-8")
        for key in sorted(keys, key=lambda item: item == declaration):
            move(SOURCE / key, DEST / key)
            published.append(key)
        pending.replace(receipt)
    except BaseException:
        for key in reversed(published):
            move(DEST / key, SOURCE / key)
        for key in reversed(saved):
            move(backup / "installed" / key, DEST / key)
        for path in list(scratch_files(scene, pattern)):
            move(path, backup / "failed" / path.relative_to(SOURCE))
        raise
    print(f"Published {len(published)} files for {args.task}. Receipt: {receipt}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("task", choices=TASKS)
    parser.add_argument("--q4", type=Path, required=True, help="Quake 4 basepath containing q4base")
    parser.add_argument("--academy", type=Path, required=True, help="Jedi Academy GameData/base")
    parser.add_argument("--adopt-legacy", action="store_true", help="Back up and replace the old four-role arena cast")
    parser.add_argument("--timeout", type=int, default=1800)
    stage(parser.parse_args())
