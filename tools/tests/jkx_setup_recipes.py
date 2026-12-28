# Copyright (C) 2026 JKX
"""Verify catalog exports in isolated profiles without compiling any maps."""

import argparse
from contextlib import contextmanager
from datetime import datetime, timezone
import hashlib
from itertools import combinations
import json
from pathlib import Path
import re
import shutil
import struct
import tempfile
from time import perf_counter
from zipfile import ZipFile

from jkx_setup_scenes import CLIENT, ROOT, RUNTIME, SCRATCH, native_run, resolved_root, scene_files, sha256_file
from jkx_light_bindings import check_masks
from jkx_yavin_captions import check_jaden_bank
import jkx_catalog


@contextmanager
def staged_catalog():
    path = RUNTIME / "jkx/catalog.cfg"
    expected = jkx_catalog.catalog().encode("ascii")
    if path.exists():
        if path.read_bytes() != expected:
            raise RuntimeError(f"Existing catalog differs from the release catalog: {path}")
        yield
        return
    with path.open("xb") as stream:
        stream.write(expected)
    try:
        yield
    finally:
        if path.is_file() and path.read_bytes() == expected:
            path.unlink()


@contextmanager
def products(title, stem, operation, q4, logs):
    with tempfile.TemporaryDirectory(prefix="recipe-", dir=resolved_root(SCRATCH)) as tmp:
        profile = Path(tmp)
        game = profile / "jkx"
        cache = profile / "cache"
        cache.mkdir()
        command = ["+set", "jkx_worker", "1", "+jkxQ3Convert", "--title", title, *operation]
        engine = game / f"logs/{stem}.log"
        started = perf_counter()
        try:
            native_run(CLIENT, RUNTIME, q4, profile, cache, stem, command, 1800, render_api="vulkan")
            elapsed = perf_counter() - started
        finally:
            for path in (engine, profile / f"{stem}-process.log"):
                if path.is_file():
                    shutil.copyfile(path, logs / path.name)
        if f"{operation[0]} failed" in engine.read_text(encoding="utf-8", errors="replace"):
            raise RuntimeError(f"Failed export in {logs / engine.name}")
        loose = [key for key, _ in scene_files(game)]
        if loose:
            raise RuntimeError(f"Unexpected loose members: {loose[:5]}")
        yield game / "products", elapsed


def check_scene_audio(archive, members, name):
    """Validate native cue declarations against the full independent or combined export."""
    title, stem = name.split("/")
    prefix = f"sound/{title}/{stem}_cue_"
    if any(key.startswith(prefix) and key.endswith(".wav") for key in members):
        raise ValueError(f"Unexpected numbered scene sample in {name}")
    declared = {}
    for path in archive.namelist():
        if path.endswith(".sndshd") and path.startswith((f"sound/{title}_{stem}_", f"sound/{title}/{stem}_")):
            waves = re.findall(r'(?im)^\s*(?:leadin\s+)?"?(sound/[^"\s]+\.wav)"?\s*$',
                               archive.read(path).decode("latin-1"))
            for wave in waves:
                if wave not in members or not wave.startswith(f"sound/{title}/"):
                    raise ValueError(f"Unresolved sample {wave} in {path}")
                if re.match(rf"sound/{title}/{stem}_(?:chunks|trigger|runner|turret)_", wave):
                    raise ValueError(f"Unexpected scene-local sample {wave} in {path}")
        if not re.fullmatch(rf"sound/{title}_{stem}_cue_\d+\.sndshd", path):
            continue
        cue = f"sound/{title}/" + Path(path).stem.removeprefix(title + "_")
        body = archive.read(path).decode("ascii")
        samples = re.findall(rf"^\s*(sound/{title}/[\w./-]+\.wav)\s*$", body, re.M)
        if (body.split()[:2] != [cue, "{"] or len(samples) != 1 or samples[0] not in members
                or samples[0].startswith(prefix)):
            raise ValueError(f"Missing retail sample for {path}")
        declared[cue] = samples[0]
    for suffix in ("map", "script"):
        key = f"maps/{name}.{suffix}"
        if key in archive.namelist():
            text = archive.read(key).decode("latin-1")
            references = set(re.findall(rf'"({prefix}\d+)"', text))
            if missing := references - declared.keys():
                raise ValueError(f"Unresolved scene cues in {key}: {sorted(missing)}")
            if title == "jk3" and suffix == "script":
                for cue, ref in re.findall(r"^// ICARUS sample (\S+) (01jak\d+)", text, re.I | re.M):
                    if declared.get(cue) != f"sound/jk3/chars/jaden_male/{ref.lower()}.wav":
                        raise ValueError(f"Incorrect original Jaden sample for {cue}")


def check_outcast_voices(archive, members):
    if any(key.startswith("sound/jk2/npc_voice/") for key in members):
        raise ValueError("Unexpected duplicate Outcast voice namespace")
    jedi_samples = set()
    for bank in ("npc_voices", "jedi_voices"):
        text = archive.read(f"sound/{bank}.sndshd").decode("ascii")
        samples = re.findall(r"^\s*(sound/\S+\.wav)\s*$", text, re.M)
        if not samples or any(key not in members or not re.fullmatch(r"sound/jk2/chars/[\w-]+/misc/[\w-]+\.wav", key)
                              for key in samples):
            raise ValueError(f"Invalid Outcast voice bindings in {bank}")
        if bank == "jedi_voices":
            jedi_samples.update(samples)
    profiles = archive.read("def/jedi_voices.def").decode("ascii").splitlines()
    for role, count in (("jedi1", 21), ("jedi2", 22)):
        if profiles.count(f"entityDef voice_jk2_{role}") != 1 or f"entityDef voice_{role}" in profiles:
            raise ValueError(f"Outcast Jedi voice namespace collision or missing profile for {role}")
        waves = {key for key in jedi_samples if key.startswith(f"sound/jk2/chars/{role}/misc/")}
        if len(waves) != count or f"sound/jk2/chars/{role}/misc/taunt2.wav" not in waves:
            raise ValueError(f"Incomplete Outcast Jedi voice bindings for {role}")


def check_bacta_samples(members, title):
    suffixes = ("_m", "_f") if title == "jk3" else ("",)
    waves = {f"sound/{title}/weapons/force/heal{i}{suffix}.wav"
             for suffix in suffixes for i in range(1, 5)}
    if not waves.issubset(members) or any(key.startswith(f"sound/{title}/bacta_heal") for key in members):
        raise ValueError(f"Incorrect {title} bacta voice dependencies")
    return waves


def check_academy_samples(archive, members, *, followup=True):
    """Both the independent export and the installed media must resolve these consumers."""
    students = archive.read("def/jk3_students.def").decode("utf-8")
    for index, species in enumerate(("hf", "hm", "kdm", "rm", "tf", "zf")):
        for appearance in (1, 2):
            number = 2 * index + appearance
            role = f"jedi_{species}{appearance}"
            if (f'entityDef academy_student_{number}\n{{\n"inherit" "academy_{role}"' not in students
                    or f'entityDef academy_{role}\n' not in students
                    or f'model duelist_{role}_model\n{{\nmesh models/jk3/cin_student_{number}.md5mesh' not in students):
                raise ValueError(f"Incorrect Academy student combat binding for {role}")
    prefixes = ("sound/jk3/duelist_", "sound/jk3/selection/", "sound/jk3/y1b_howler_")
    if any(key.startswith(prefixes) and key.endswith(".wav") for key in members):
        raise ValueError("Obsolete Academy actor or mission sample")
    samples = {f"sound/jk3/weapons/scepter/{cue}.wav"
               for cue in ("beam_warmup", "loop", "recharge", "slam", "slam_warmup")}
    for path, count in (("def/jk3_selection.def", 69), ("sound/jk3_howler.sndshd", 39),
                        ("sound/jk3_duelists.sndshd", 91), ("sound/jk3_small_droids.sndshd", 12)):
        if not followup and path == "sound/jk3_howler.sndshd":
            continue
        waves = re.findall(r'sound/jk3/[^"\s]+\.wav', archive.read(path).decode("utf-8"))
        if len(waves) != count:
            raise ValueError(f"{path} has {len(waves)} sample references, expected {count}")
        samples.update(waves)
    missing = samples.difference(members)
    if missing:
        raise ValueError(f"Unresolved Academy samples: {sorted(missing)}")
    return samples


def check_contact_audio(archive, members, title, *, installed=False):
    """Check the emitting actor's grouped cue and the per-impact physical samples."""
    bank = f"sound/{title}_saber_bounce.sndshd"
    waves = [f"sound/{title}/weapons/saber/bounce{i}.wav" for i in range(1, 4)]
    if archive.read(bank).decode().split() != [f"{title}/saber_bounce", "{", *waves, "}"]:
        raise ValueError(f"Incorrect bounce bank {bank}")
    if title == "jk2":
        contact = []
        for cue in ("saberhit", "saberhitwall"):
            samples = [f"sound/jk2/weapons/saber/{cue}{i}.wav" for i in range(1, 4)]
            contact.extend([cue, "{", *samples, "}"])
            waves.extend(samples)
        if archive.read("sound/saber_contacts.sndshd").decode().split() != contact:
            raise ValueError("Incorrect Outcast contact bank")
        crystal = "sound/jk2/player/enlightenment.wav"
        receipt = archive.read("models/jk2/forcegem.files").decode().splitlines()
        required = {crystal, "models/jk2/items/forcegem.lwo", "textures/jk2/gfx/hud/forcegem_icon2.tga"}
        if not required <= set(receipt) or len(receipt) != len(set(receipt)) or set(receipt).difference(members):
            raise ValueError("Incomplete Force crystal dependencies")
        waves.append(crystal)
    if installed or title == "jk3":
        key = "sound/jk2_crawl.sndshd" if title == "jk2" else "sound/jk3_opening.sndshd"
        music = f"sound/{title}/music/cinematic_1.wav"
        if archive.read(key).decode().split()[:5] != [f"{title}/crawl_music", "{", "global", music, "}"]:
            raise ValueError(f"Incorrect crawl recording in {key}")
        waves.append(music)
    for path in waves:
        if path not in members or (installed and not members[path].startswith(f"assets_{title}2")):
            raise ValueError(f"Missing retail audio owner for {path}")
    if any(key.startswith(("sound/jkx/saber_bounce", "sound/jkx/music/cinematic_1.", "sound/jk2/saberhit",
                           "sound/jk2/enlightenment.", "sound/saber_bounce.")) for key in members):
        raise ValueError("Obsolete contact, pickup or crawl audio")


def check_bank_audio(archive, members, title):
    """Standalone exports must own the physical samples behind stable cue names."""
    banks = [f"{title}_arena", f"{title}_targeting"]
    if title == "jk2":
        banks.append("force")
    else:
        banks.extend(("jk3_beam", "jk3_sabers", "jk3_saber_menu", "jk3_boba_dust", "jk3_feedback",
                      "jk3_concussion_flight", "jk3/boss"))
    for bank in banks:
        path = f"sound/{bank}.sndshd"
        if path not in members:
            raise ValueError(f"Missing sound bank {path}")
        text = archive.read(path).decode("utf-8")
        waves = re.findall(r"(?m)^\s*(sound/\S+\.wav)\s*$", text)
        if not waves or any(not wave.startswith(f"sound/{title}/") or wave not in members for wave in waves):
            raise ValueError(f"Unresolved sample in {path}")
        if bank == "jk3_sabers":
            names = re.findall(r"(?m)^sound/jk3/(sab_\w+)$", text)
            if len(set(names)) != 32 or len(waves) != 32 or any(w.startswith("sound/jk3/sab_") for w in waves):
                raise ValueError("Academy hilt shaders must reference retail samples")
        if bank.endswith("_beam"):
            for wave in waves:
                with archive.open(wave) as stream:
                    if stream.read(36)[34:] != b"\x10\x00":
                        raise ValueError(f"Expected expanded PCM16 for {wave}")


def check_motion_audio(archive, members, title):
    banks = {f"sound/{title}_movement.sndshd"}
    if title == "jk2":
        banks.update(("sound/jk2_animation.sndshd", "sound/jk2_victory.sndshd",
                      "sound/footsteps.sndshd", "sound/jk2_mp_splash.sndshd"))
        swing = "sound/jk2/weapons/saber/saberhup1.wav"
        for bank in ("jk2_animation", "player_saber"):
            key = f"sound/{bank}.sndshd"
            if key in members and (swing not in members or swing not in archive.read(key).decode("ascii").split()):
                raise ValueError(f"{bank} does not share the retail swing sample")
    for path in banks.intersection(archive.namelist()):
        waves = re.findall(r"^sound/\S+\.wav$", archive.read(path).decode("ascii"), re.M)
        if not waves or any(wave not in members or not re.fullmatch(
                rf"sound/{title}/(?!anim/|movement/)[\w-]+/[\w./-]+\.wav", wave) for wave in waves):
            raise ValueError(f"Unresolved or non-retail sample in {path}")


def binding_record(key, data):
    """Fingerprint the ordered stage syntax separately from referenced image paths."""
    if key.endswith(".mtr"):
        # HUD stages also use bare tokens. Keep quoting in the syntax digest.
        parts = re.split(rb'(?<![^\s"])(textures/[^"\s]+\.(?:png|jpg|tga))(?=["\s]|$)', data)
        return dict(syntax=hashlib.sha256(b"\0".join(parts[::2])).hexdigest(),
                    images=[part.decode("ascii") for part in parts[1::2]])
    if key.endswith(".sky.json"):
        sky = json.loads(data)
        # Allocator high-water marks depend on how many outputs the scene owns.
        del sky["peakWorkingBytes"]
        return dict(sky=sky)
    return dict(paths=data.decode("ascii").splitlines())


def record_binding(archive, key, records):
    if key.endswith((".mtr", ".sky.json", ".files")):
        data = archive.read(key)
        records[key] = dict(sha256=hashlib.sha256(data).hexdigest(), binding=binding_record(key, data))


def save_bindings(logs, stem, records):
    (logs / f"{stem}.bindings.json").write_text(json.dumps(records, sort_keys=True), encoding="utf-8")


def check_rule_receipt(archive, name, *, installed=False):
    """Validate published dependency hashes without interpreting rule syntax."""
    data = archive.read(f"maps/{name}.rules.sha256")
    if installed:
        header, separator, data = data.partition(b"\n")
        if not separator or not re.fullmatch(rb"compile [a-f0-9]{64}", header):
            raise ValueError(f"Missing compilation fingerprint for {name}")
        if data.startswith(b"reuse "):
            records, separator, body = data.partition(b"jkx.maprules.1\n")
            rows = records.splitlines()
            if not separator or not re.fullmatch(rb"reuse [a-f0-9]{64}", rows[0]):
                raise ValueError(f"Invalid scene cache identity for {name}")
            for row in rows[1:]:
                if not re.fullmatch(rb'(?:member [a-f0-9]{64}|media -?[1-9][0-9]*) "[^"]+"', row):
                    raise ValueError(f"Invalid scene member for {name}")
            data = separator + body
    lines = data.decode("ascii").splitlines()
    if not lines or lines[0] != "jkx.maprules.1":
        raise ValueError(f"Invalid rule receipt for {name}")
    keys = []
    for line in lines[1:]:
        match = re.fullmatch(r"([a-z0-9_-]+(?:/[a-z0-9_-]+)*) ([a-f0-9]{64})", line)
        if not match or match[1] in keys:
            raise ValueError(f"Invalid rule dependency for {name}: {line}")
        source = RUNTIME / "jkx/maprules" / (match[1] + ".rules")
        if sha256_file(source) != match[2]:
            raise ValueError(f"Wrong rule hash for {source}")
        keys.append(match[1])
    entry = next(row for row in jkx_catalog.map_rows(jkx_catalog.MAP_LIST.read_text(encoding="ascii"))
                 if row.name == name)
    expected = [key for key in ([name, entry.source] if entry.derived else [name])
                if (RUNTIME / "jkx/maprules" / (key + ".rules")).is_file()]
    if keys[:len(expected)] != expected or (not expected and keys):
        raise ValueError(f"Missing map or parent rule dependency for {name}: {keys}")
    return data


def export(name, base, q4, logs):
    title, stem = name.split("/")
    bindings = {}
    with products(title, stem, ["pack-recipe", name, str(base)], q4, logs) as (root, elapsed):
        pack = root / f"maps_{title}_{stem}.pk4"
        digest = sha256_file(pack)
        if f"{digest}  {pack.name}" not in (root / "installation.sha256").read_text().splitlines():
            raise RuntimeError(f"Invalid digest for {pack}")
        with ZipFile(pack) as archive:
            check_rule_receipt(archive, name)
            members = {}
            for entry in archive.infolist():
                key = entry.filename
                record_binding(archive, key, bindings)
                if key != key.lower() or key in members or key.startswith(("jobs/", "q3campaign/")):
                    raise ValueError(f"Unexpected recipe member {key}")
                with archive.open(entry) as stream:
                    members[key] = hashlib.file_digest(stream, "sha256").hexdigest()
            for path in re.findall(r'^    require "([^"]+)"', jkx_catalog.recipes()[name], re.M):
                if not path.endswith((".proc", ".aas32", ".cm")) and path.lower() not in members:
                    raise ValueError(f"Missing {path}")
            check_scene_audio(archive, members, name)
            check_motion_audio(archive, members, title)
            check_bank_audio(archive, members, title)
            check_contact_audio(archive, members, title)
            if title == "jk3" or "def/bacta.def" in members:
                check_bacta_samples(members, title)
            if title == "jk2":
                check_outcast_voices(archive, members)
            if title == "jk3":
                check_academy_samples(archive, members, followup=stem == "yavin1b")
                check_movies({key: archive.read(key).decode("utf-8") for key in MOVIES}, members)
                if stem in SCENES:
                    keys = VOICE | {f"maps/{name}.script", f"lipsync/jk3_{stem}_captions.lipsync"}
                    check_dialogue({key: archive.read(key).decode("utf-8") for key in keys},
                                   dict.fromkeys(members, pack.name), sample_pack=pack.name, scenes=(stem,))
                script = archive.read(f"maps/{name}.script")
                if stem == "yavin1":
                    scene = archive.read(f"maps/{name}.map")
                    callbacks = re.findall(rb'"spawn_function" "jk3::(icarus_spawn_\d+)"', scene)
                    if len(callbacks) != 9 or len(set(callbacks)) != 4 or any(
                            script.count(b"void " + callback + b"( entity owner )") != 1 for callback in callbacks):
                        raise ValueError("Missing or repeated Academy student callback")
                if not archive.read(f"maps/{name}.foliage"):
                    raise ValueError(f"No procedural foliage for {name}")
            elif "models/jk2/outcast_swamptrooper.md5mesh" not in members:
                raise ValueError("Missing swamptrooper mesh")
        save_bindings(logs, stem, bindings)
        (logs / f"{stem}.json").write_text(json.dumps(members, indent=2), encoding="utf-8")
        print(name, len(members), pack.stat().st_size, digest, f"{elapsed:.3f}s", flush=True)
        return members


SCENES = ("yavin1", "yavin1b")
BASE = "assets_jk33.pk4"
MOVIES = {"def/jk3_opening_movies.def", "materials/jk3/opening.mtr", "sound/jk3_opening.sndshd"}
VOICE = {"def/jk3_jaden_fmle_voice.def", "sound/jk3_jaden_fmle.sndshd", "lipsync/jk3_jaden_fmle.lipsync"}
WIND = "models/vegetation.wind"
SPRITES = "materials/jk3/surface_sprites.mtr"


def check_movies(text, members):
    retail = {"jk0101_sw", "openinglogos", *(f"ja{i:02d}" for i in range(1, 13))}
    declared = re.findall(r"^entityDef video_jk3_(\w+)$", text["def/jk3_opening_movies.def"], re.M)
    if sorted(declared) != sorted(retail):
        raise ValueError(f"Incomplete or duplicated Academy movie declarations: {declared}")
    materials = text["materials/jk3/opening.mtr"]
    sounds = text["sound/jk3_opening.sndshd"]
    for name in declared:
        path = f"video/jk3/{name}.roq"
        crawl = name == "jk0101_sw"
        line = f"videoMap {'hold ' if crawl else ''}{path}"
        if path not in members or materials.splitlines().count(line) != 1 or sounds.splitlines().count(path) != int(not crawl):
            raise ValueError(f"Incorrect Academy movie material or sound binding for {name}")


def check_sprite_images(material, owners, *, installed):
    prefix = "textures/jk3/vegetation/"
    loose = {path[:-4] for path in owners if path.startswith(prefix) and path.endswith(".tga")}
    sprites = {prefix + "gfx/sprites/" + name for name in ("y_grass_tall", "ss_hangvine", "ss_hangvine2")}
    if loose != (set() if installed else sprites):
        raise ValueError("Unexpected local vegetation images")
    sections = re.split(r"^(textures/\S+)$", material, flags=re.M)
    if sorted(sections[1::2]) != sorted(sprites):
        raise ValueError("Incomplete Yavin vegetation material union")
    bindings = {}
    for sprite, body in zip(sections[1::2], sections[2::2], strict=True):
        images = re.findall(r"^ map (\S+)$", body, re.M)
        member = sprite.removeprefix(prefix)
        expected = {f"textures/{title}/{member}" for title in ("jk3", "jkx")} if installed else {sprite}
        if len(images) != 1 or images[0] not in expected or images[0] + ".tga" not in owners:
            raise ValueError(f"Missing sprite texture binding for {sprite}")
        bindings[sprite + ".tga"] = images[0] + ".tga"
    return bindings


def check_unions(text, owners, *, installed=False):
    check_movies(text, owners)
    check_dialogue(text, owners, installed=installed)
    profiles = re.findall(r'^"([^"]+)" (?:treePart|tree|fern|grass)\b', text[WIND], re.M)
    if len(set(profiles)) != len(profiles) or not set(profiles) <= owners.keys():
        raise ValueError("Duplicate or unresolved wind model")
    check_sprite_images(text[SPRITES], owners, installed=installed)

    for stem in SCENES:
        if not any(path.startswith(f"models/jk3/compiled/surface_{stem}_") for path in profiles):
            raise ValueError(f"No wind models for {stem}")
        foliage = re.findall(r'^"([^"]+)"', text[f"maps/jk3/{stem}.foliage"], re.M)
        if not foliage or not set(foliage) <= owners.keys():
            raise ValueError(f"Incomplete foliage for {stem}")


def check_dialogue(text, owners, *, installed=False, sample_pack=BASE, scenes=SCENES):
    voice = text["def/jk3_jaden_fmle_voice.def"]
    sounds = text["sound/jk3_jaden_fmle.sndshd"]
    lips = text["lipsync/jk3_jaden_fmle.lipsync"]
    bindings = check_jaden_bank(voice, sounds, lips)
    for shader in bindings.values():
        sample = shader + ".wav"
        owner = owners.get(sample, "")
        correct_owner = owner.startswith("assets_jk32") if installed else owner == sample_pack
        if not correct_owner:
            raise ValueError(f"Missing or misplaced female dialogue sample {sample}")
    for stem in scenes:
        captions = text[f"lipsync/jk3_{stem}_captions.lipsync"]
        script = text[f"maps/jk3/{stem}.script"]
        cues = re.findall(r"^// ICARUS sample (sound/jk3/\w+) (01jak\d+)", script, re.I | re.M)
        if not cues:
            raise ValueError(f"Missing dialogue in {stem}")
        for cue, ref in cues:
            alternate = bindings.get(f"sound/jk3/chars/jaden_male/{ref.lower()}.wav")
            if not alternate:
                raise ValueError(f"Missing female dialogue binding for {cue}")
            original = re.findall(rf'lipSync {re.escape(cue)}\s*\{{\s*text "(#str_\d+)"', captions)
            translated = re.findall(rf'lipSync {re.escape(alternate)}\s*\{{\s*text "(#str_\d+)"', lips)
            if len(original) != 1 or original != translated:
                raise ValueError(f"Incorrect female subtitle for {cue}")


def campaign_index(root, packs, mask):
    files = {path.relative_to(root).as_posix() for path in root.rglob("*")
             if path.is_file() and path != root / "jkx-publish.lock"}
    if files != set(packs) | {"installation.cfg", "installation.sha256"}:
        raise ValueError(f"Unexpected campaign products: {sorted(files)}")
    cfg = (root / "installation.cfg").read_text(encoding="ascii")
    records = re.findall(r'^pack "([^"]+)" "[a-f0-9]{64}" "([123])"$', cfg, re.M)
    if records != [(name, mask) for name in sorted(packs)]:
        raise ValueError("Incorrect campaign package ownership")
    stats = {name: dict(bytes=(root / name).stat().st_size, sha256=sha256_file(root / name)) for name in sorted(packs)}
    sums = [f"{info['sha256']}  {name}" for name, info in stats.items()]
    if (root / "installation.sha256").read_text(encoding="ascii").splitlines() != sums:
        raise ValueError("Incorrect campaign package checksums")
    return stats, sums


def combined(base, q4, logs, exports):
    first, second = (exports[f"jk3/{stem}"] for stem in SCENES)
    common = first.keys() & second.keys()
    conflicts = {key for key in common if first[key] != second[key]}
    if not (VOICE | MOVIES) <= common or conflicts != {WIND, SPRITES}:
        raise ValueError(f"Unexpected reference conflicts: {sorted(conflicts)}")
    expected = first | second
    map_packs = {f"maps_jk3_{stem}.pk4": f"jk3/{stem}" for stem in SCENES}
    packs = sorted([BASE, *map_packs])
    base_prefixes = ("video/", "models/jk3/vegetation/", "textures/jk3/vegetation/")
    merged = conflicts
    wanted = VOICE | MOVIES | {WIND, SPRITES}
    for stem in SCENES:
        wanted.update((f"maps/jk3/{stem}.script", f"maps/jk3/{stem}.foliage", f"lipsync/jk3_{stem}_captions.lipsync"))
    owners, text = {}, {}
    with products("jk3", "campaign", ["pack-campaign", str(base)], q4, logs) as (root, elapsed):
        stats, sums = campaign_index(root, packs, "2")
        for pack in packs:
            with ZipFile(root / pack) as archive:
                stats[pack]["members"] = len(archive.infolist())
                for entry in archive.infolist():
                    key = entry.filename
                    if key in owners or key not in expected:
                        raise ValueError(f"Duplicate or unexpected member {pack}/{key}")
                    owners[key] = pack
                    if key in common or key.startswith(base_prefixes) or key == "def/jk3_yavin1b_cast.def":
                        if pack != BASE:
                            raise ValueError(f"Expected base member {key} in {BASE}")
                    if pack != BASE and key not in exports[map_packs[pack]]:
                        raise ValueError(f"Wrong map owner {pack} for {key}")
                    for target, name in map_packs.items():
                        if key.startswith((f"maps/{name}.", f"script/{name}_")) and pack != target:
                            raise ValueError(f"Misplaced scene member {key}")
                    if key in wanted:
                        text[key] = archive.read(entry).decode("utf-8")
                    if key not in merged:
                        with archive.open(entry) as stream:
                            if hashlib.file_digest(stream, "sha256").hexdigest() != expected[key]:
                                raise ValueError(f"Unexpected campaign payload {key}")
        if expected.keys() != owners.keys():
            raise ValueError(f"Missing combined members: {sorted(expected.keys() - owners.keys())[:10]}")
        with ZipFile(root / BASE) as archive:
            check_motion_audio(archive, owners, "jk3")
        for pack, name in map_packs.items():
            with ZipFile(root / pack) as archive:
                check_scene_audio(archive, owners, name)
        check_unions(text, owners)
        # Refresh media independently of the campaign, then retire the
        # entire title. Only the isolated worker profile is ever modified.
        from jkx_converter_pack import fixture, files, worker
        profile = root.parent.parent
        media = profile / "media"
        media.mkdir()
        fixture(media, 84)
        worker(q4, media, profile, logs, "refresh_media", title="jk3")
        installed = (root / "installation.sha256").read_text(encoding="ascii").splitlines()
        if not set(sums) <= set(installed) or not (root / "assets_jk30.pk4").is_file():
            raise ValueError("Media refresh dropped campaign ownership or failed to install media")
        for pack in packs:
            if sha256_file(root / pack) != stats[pack]["sha256"]:
                raise ValueError(f"Media refresh changed {pack}")
        worker(q4, None, profile, logs, "remove_campaign", "remove", title="jk3")
        if files(root):
            raise ValueError("Removing Academy left campaign or media products")
        report = dict(seconds=elapsed, packages=stats, total=len(owners), conflicts=sorted(conflicts))
        (logs / "campaign.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
        print("Academy campaign", report, flush=True)


def check_pit_variant(root, logs, q4):
    profile = root.parent.parent
    with ZipFile(root / "maps_jk2_pit.pk4") as archive:
        # Feed the exact combined map to the native transform. The standalone
        # recipe can resolve more prerequisites than a Pit-only export.
        pit = profile / "pit.map"
        pit.write_bytes(archive.read("maps/jk2/pit.map"))
    command = ["+set", "jkx_worker", "1", "+jkxQ3Convert", "test-pit-variant", str(pit)]
    engine = profile / "jkx/logs/variant.log"
    try:
        native_run(CLIENT, RUNTIME, q4, profile, profile / "cache", "variant", command, 300, render_api="vulkan")
    finally:
        for path in (engine, profile / "variant-process.log"):
            if path.is_file():
                shutil.copyfile(path, logs / path.name)
    log = engine.read_text(encoding="utf-8", errors="replace")
    with ZipFile(root / "maps_jk2_pit2.pk4") as archive:
        check_rule_receipt(archive, "jk2/pit2")
        data = archive.read("maps/jk2/pit2.map")
        receipt = f"jkxQ3Convert: Pit2 variant {len(data)} {hashlib.sha256(data).hexdigest()}"
        if (archive.namelist() != ["maps/jk2/pit2.map", "maps/jk2/pit2.rules.sha256"]
                or log.splitlines().count(receipt) != 1):
            raise ValueError("Pit2 is not the native variant of the packaged Pit map")


def check_post(root):
    with ZipFile(root / "maps_jk2_kejim_post.pk4") as archive:
        check_rule_receipt(archive, "jk2/kejim_post")
        stem = "maps/jk2/kejim_post."
        scene = archive.read(stem + "map")
        for entity in scene.split(b'"classname" "world_usable"')[1:]:
            keys = entity.split(b"}", 1)[0]
            if b'"anim_end"' in keys and b'"shader_frames" "1"' not in keys:
                raise ValueError("Scripted usable lost its shader frame capability")
        # Both temporary portal models must be discarded. The final map
        # references fitted projections and the canonical fixture paths.
        names = set(archive.namelist())
        if any(path.startswith("maps/") and (not path.startswith(stem) or
                path.endswith((".proc", ".lin", ".cm", ".aas32"))) for path in names):
            raise ValueError("Unexpected intermediate Kejim scene in the release pack")
        report = json.loads(archive.read(stem + "fixtures.json"))
        if (report["convertedSourceLights"], report["projectorHeads"]) != (12, 20):
            raise ValueError("Incomplete Kejim fixture fit")
        check_masks(archive, scene, installed=False)
        if b'"player" "player_kyle"' not in scene or b'"nextMap" "jk2/kejim_base"' in scene:
            raise ValueError("Expected standalone Kejim Post with Kyle and no transition to Base")
        script = archive.read(stem + "script")
        if b"jkxVoice(" not in script or b"sound/jk2/kejim_post_cue_" not in script:
            raise ValueError("Missing Kejim Post dialogue")
        entities = json.loads(archive.read(stem + "entities.json"))
        if dict(entities["entities"][0]["pairs"]).get("classname") != "worldspawn":
            raise ValueError("Missing Kejim Post worldspawn")
        grid = archive.read(stem + "sightgrid")
        magic, x, y, z, palette = struct.unpack_from("<4sI8xI8xI8xI", grid)
        if magic != b"STG1" or not min(x, y, z, palette) or len(grid) != 44 + 12 * palette + 2 * x * y * z:
            raise ValueError("Invalid Kejim Post sight grid")
        graph = archive.read(stem + "waypoints")
        magic, count = struct.unpack_from("<4sI", graph)
        if magic != b"WPG2" or not 0 < count <= 4096:
            raise ValueError("Invalid Kejim Post waypoint graph")
        offset = 8
        for _ in range(count):
            edges, = struct.unpack_from("<I", graph, offset + 20)
            offset += 24 + edges * 9 + count * 4
        if offset != len(graph):
            raise ValueError("Incomplete Kejim Post waypoint graph")
        return entities["sourceBspSha256"]


def differences(label, previous, current):
    changed = {}
    for key in sorted(previous):
        if previous[key] != current.get(key):
            changed[key] = dict(reference=previous[key], combined=current.get(key))
            print(label, key, previous[key], "->", current.get(key, "absent"))
    print(label, len(previous) - len(changed), "matches,", len(changed), "differences", flush=True)
    return changed


def combined_outcast(base, q4, logs, pit, benchmark):
    from benchmark_jkx_bsp import KEJIM_INPUTS

    stages = ("pit", "pit2", "kejim_post")
    packs = ["assets_jk23.pk4", *(f"maps_jk2_{stem}.pk4" for stem in stages)]
    post, = re.findall(r'^setup "jk2/kejim_post" "[a-f0-9]{64}" \{\n(.*?)^\}', jkx_catalog.catalog(), re.M | re.S)
    required = {key.lower() for key in re.findall(r'^    require "([^"]+)"', post + jkx_catalog.recipes()["jk2/pit"], re.M)
                if not key.endswith((".proc", ".aas32", ".cm"))}
    members = {}
    bindings = {}
    with products("jk2", "outcast", ["pack-campaign", str(base)], q4, logs) as (root, elapsed):
        stats, _ = campaign_index(root, packs, "1")
        for pack in packs:
            with ZipFile(root / pack) as archive:
                stats[pack]["members"] = len(archive.infolist())
                for entry in archive.infolist():
                    key = entry.filename
                    record_binding(archive, key, bindings)
                    if (entry.is_dir() or key != key.lower() or key in members or key.endswith(".pending")
                            or (not entry.file_size and key in required)
                            or key.startswith(("jobs/", "q3campaign/"))):
                        raise ValueError(f"Unexpected member {pack}/{key}")
                    if key.startswith("maps/jk2/"):
                        stem = key.split("/")[2].split(".")[0]
                        if stem not in stages or pack != f"maps_jk2_{stem}.pk4":
                            raise ValueError(f"Wrong map owner {pack}/{key}")
                    with archive.open(entry) as stream:
                        members[key] = hashlib.file_digest(stream, "sha256").hexdigest()
        save_bindings(logs, "outcast-members", bindings)
        (logs / "outcast-members.json").write_text(json.dumps(members, indent=2, sort_keys=True), encoding="utf-8")
        if not required or not required <= members.keys():
            raise ValueError(f"Missing Outcast requirements: {sorted(required - members.keys())}")
        pickup = "models/jk2/weapons2/blaster_r/blaster_w.lwo"
        if pickup not in members or {"models/jk2/e11_pickup.lwo", "models/jk2/kejim_post_rack_1.lwo"} & members.keys():
            raise ValueError("Loose campaign must own one retail-relative E-11 pickup")
        with ZipFile(root / "maps_jk2_kejim_post.pk4") as archive:
            if pickup.encode() not in archive.read("def/jk2_kejim_post_rack.def"):
                raise ValueError("Kejim rack does not bind the player pickup")
        check_pit_variant(root, logs, q4)
        with ZipFile(root / "assets_jk23.pk4") as archive:
            # This cue expands beyond the hall importer's 256 KiB source cap.
            # Both exporters must agree on one decoded file in the loose campaign.
            impact = "sound/jk2/weapons/rocket/hit_wall.wav"
            if archive.getinfo(impact).file_size <= 256 * 1024:
                raise ValueError("Kejim no longer exercises large decoded sample reuse")
            if impact.encode() not in archive.read("sound/player_rocket.sndshd"):
                raise ValueError("Missing player rocket wall impact")
            with ZipFile(root / "maps_jk2_kejim_post.pk4") as scene:
                if impact.encode() not in scene.read("sound/jk2_kejim_post_runner_blasts.sndshd"):
                    raise ValueError("Kejim blasts do not share the rocket wall impact")
            model = b"model bryar_world_model"
            if (model not in archive.read("def/player_bryar.def").splitlines()
                    or model in archive.read("def/default_imperial.def").splitlines()
                    or b"bryar_primary" not in archive.read("sound/player_bryar.sndshd").splitlines()
                    or "sound/default_imperial.sndshd" in members):
                raise ValueError("The player weapon bundle must own the Bryar world mesh and primary shot")
            check_outcast_voices(archive, members)
            check_motion_audio(archive, members, "jk2")
            cues = archive.read("sound/gonk.sndshd").splitlines()
            for name in (b"gonk_chatter", b"gonk_death", b"gonk_charge"):
                if cues.count(name) != 1:
                    raise ValueError(f"Gonk sound binding missing or ambiguous: {name}")
        for stem in ("pit", "kejim_post"):
            with ZipFile(root / f"maps_jk2_{stem}.pk4") as archive:
                check_scene_audio(archive, members, f"jk2/{stem}")
        source = check_post(root)
        if "omits incomplete first walkway" in (logs / "outcast.log").read_text(errors="replace"):
            raise ValueError("Missing Kejim Post first walkway activation")
        staged = {}
        for key in {key for key in members if key.startswith("maps/jk2/")} | set(KEJIM_INPUTS):
            path = RUNTIME / "jkx" / key
            if path.is_file():
                staged[key] = sha256_file(path)
        diffs = {"staged": differences("staged", staged, members),
                 "pit": differences("independent Pit", pit, members)}
        # Post supplies anatomical facial clips before these two Pit actors
        # are exported. Independent Pit uses its own generated clip paths.
        actors = {"def/default_imperial.def", "def/tavion.def"}
        unexpected = diffs["pit"].keys() - actors
        if unexpected:
            raise ValueError(f"Unexpected independent Pit differences: {sorted(unexpected)}")
        with ZipFile(root / "assets_jk23.pk4") as archive:
            for actor in actors:
                lines = archive.read(actor).decode("ascii").splitlines()
                for pose in ("FACE_TALK1", "FACE_TALK2", "FACE_TALK3", "FACE_TALK4", "FACE_DEAD"):
                    clip = f"models/jk2/anatomical_{pose.lower()}.md5anim"
                    if ([line for line in lines if line.startswith(f"anim {pose} ")] != [f"anim {pose} {clip}"]
                            or not archive.getinfo(clip).file_size):
                        raise ValueError(f"Missing or ambiguous anatomical binding {actor}/{pose}")
        if benchmark:
            row = json.loads(benchmark.read_text(encoding="utf-8"))["maps"]["kejim_post"]
            if row["source"] != source or row.get("stable") is False:
                raise ValueError("Kejim benchmark has mismatched source or unstable samples")
            outputs = row["samples"][0]["outputs"]
            previous = {f"maps/jk2/kejim_post.{ext}": item["sha256"] for ext, item in outputs.items()}
            diffs["benchmark"] = differences("Kejim benchmark", previous, members)
            if diffs["benchmark"]:
                raise ValueError("Kejim Post differs from the independent scene export")
        report = dict(seconds=elapsed, packages=stats, total=len(members), requirements=len(required), differences=diffs)
        (logs / "outcast.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
        print("Outcast campaign", len(members), "members", stats, f"{elapsed:.3f}s", flush=True)


def compare_members(exports):
    """Keep distinct declarations visible even when the map geometry agrees."""
    report = {}
    for left, right in combinations(sorted(exports), 2):
        a, b = exports[left], exports[right]
        common = a.keys() & b.keys()
        different = sorted(key for key in common if a[key] != b[key])
        report[f"{left} + {right}"] = dict(identical=len(common) - len(different), different=different)
    return report


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--outcast", type=Path)
    parser.add_argument("--academy", type=Path)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--map", action="append", choices=jkx_catalog.recipes())
    mode.add_argument("--combined", action="store_true", help="Check both Academy recipes in one installation")
    mode.add_argument("--combined-outcast", action="store_true", help="Check standalone Kejim Post, Pit and Pit2")
    parser.add_argument("--references", type=Path, help="Reuse independent recipe JSON files from this directory")
    parser.add_argument("--benchmark", type=Path, help="Compare Outcast against a prior Kejim BSP results.json")
    args = parser.parse_args()
    if args.references and not (args.combined or args.combined_outcast):
        parser.error("--references requires --combined or --combined-outcast")
    if args.benchmark and not args.combined_outcast:
        parser.error("--benchmark requires --combined-outcast")
    names = [f"jk3/{stem}" for stem in SCENES] if args.combined else args.map or jkx_catalog.recipes()
    if args.combined_outcast:
        names = ["jk2/pit"]
    if not args.outcast and any(name.startswith("jk2/") for name in names):
        parser.error("--outcast is required for JK2 recipes")
    if not args.academy and any(name.startswith("jk3/") for name in names):
        parser.error("--academy is required for JK3 recipes")
    logs = ROOT / ".tmp/jkx/setup-recipes" / datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S.%fZ")
    logs.mkdir(parents=True)
    print(logs, sha256_file(CLIENT), flush=True)
    exports = {}
    with staged_catalog():
        for name in names:
            if args.references:
                path = args.references
                if not (args.combined_outcast and path.is_file()):
                    path = path / (name.split("/")[1] + ".json")
                exports[name] = json.loads(path.read_text(encoding="utf-8"))
                continue
            base = args.outcast if name.startswith("jk2/") else args.academy
            exports[name] = export(name, base.resolve(strict=True), args.q4.resolve(strict=True), logs)
        if args.combined:
            combined(args.academy.resolve(strict=True), args.q4.resolve(strict=True), logs, exports)
        if args.combined_outcast:
            combined_outcast(args.outcast.resolve(strict=True), args.q4.resolve(strict=True), logs,
                              exports["jk2/pit"], args.benchmark)
    overlap = compare_members(exports)
    (logs / "overlap.json").write_text(json.dumps(overlap, indent=2), encoding="utf-8")
    for pair, row in overlap.items():
        print(pair, row["identical"], "identical,", len(row["different"]), "different")
