"""Convert Academy mission scenes in the existing JKX development profile."""
import argparse
import collections
from hashlib import sha256
import json
import re
import struct
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path

from convert_kejim_campaign import (bake_scene_grid, collect_campaign_batch, export_movement_media,
                                    native_run, require_file)
from jkx_sources import retail_archives
from loose_map import digest as loose_digest, guard as guard_loose_map, review
from shared_images import dependencies as shared_images

ROOT = Path(__file__).resolve().parents[2]
PROFILE = ROOT / ".tmp/jkx/test-profiles/charge-light"
RUNTIME = ROOT / ".install"
SCENES = ("yavin1", "yavin1b", "academy1")
CONVERT = ["+jkxQ3Convert", "--title", "jk3", "--namespace", "jk3"]


def source_members(base):
    members = {}
    for pk in retail_archives(base, "jk3"):
        with zipfile.ZipFile(pk) as archive:
            seen = set()
            for name in archive.namelist():
                key = name.casefold()
                if key.startswith(("ui/hud.menu", "maps/yavin1", "maps/academy1.bsp", "scripts/academy1/",
                                       "scripts/yavin1", "scripts/common/", "strings/", "menu/video/tc_",
                                       "sound/chars/rosh/misc/", "effects/env/", "gfx/effects/", "gfx/misc/", "ext_data/npcs/",
                                       "ext_data/sabers/single_1.sab")):
                    if key in seen:
                        raise ValueError(f"Ambiguous source {pk}:{name}")
                    seen.add(key)
                    members[key] = (pk, name)
    return members


def read_member(source):
    pk, name = source
    with zipfile.ZipFile(pk) as archive:
        return archive.read(name)


def script_blocks(data):
    """Count original ICARUS blocks without treating a decoded block as executable."""
    if data[:8] != struct.pack("<4sf", b"IBI\0", 1.57):
        raise ValueError("Unexpected ICARUS version")
    pos = 8
    while pos < len(data):
        opcode, count, flags = struct.unpack_from("<iiB", data, pos)
        pos += 9
        if not 0 <= count <= 4096:
            raise ValueError("Invalid ICARUS block")
        offset = pos - 9
        args = []
        for _ in range(count):
            _, size = struct.unpack_from("<ii", data, pos)
            pos += 8
            if not 0 <= size <= len(data) - pos:
                raise ValueError("Invalid ICARUS operand")
            raw = data[pos:pos + size]
            args.append(raw[:-1].decode("ascii") if re.fullmatch(rb"[ -~]+\x00", raw) else "")
            pos += size
        yield offset, opcode, args


def script_inventory(data):
    return collections.Counter(op for _, op, _ in script_blocks(data))


def program_edges(data):
    for offset, op, args in script_blocks(data):
        if not args:
            continue
        kind = {19: "affect", 20: "sound", 30: "use", 32: "script", 48: "play"}.get(op)
        if op == 26:
            field = args[0].upper()
            kind = ("script" if field.endswith("SCRIPT") else "movie" if field == "SET_VIDEO_PLAY"
                    else "animation" if field.startswith("SET_ANIM_") and "HOLDTIME" not in field else "setter")
        if kind:
            value = args[0] if op in (19, 30, 32) else args[-1]
            if kind == "script" and value.lower() not in ("", "null", "none"):
                value = "scripts/" + value.casefold().removesuffix(".ibi") + ".ibi"
            yield {"offset": offset, "kind": kind, "field": args[0] if op == 26 else "", "value": value}


def map_dependencies(stem, maps, entities):
    scene = maps / f"{stem}.map"
    if not scene.exists():
        scene = RUNTIME / "jkx/maps/jk3" / scene.name
    converted = collections.defaultdict(list)
    for block in re.findall(r'^\{\n((?:"[^\n]+\n)+)', scene.read_text(encoding="utf-8"), re.M):
        fields = dict(re.findall(r'^"([^"]+)" "([^"]*)"', block, re.M))
        index = fields.get("q3_source_entity", "0" if fields.get("classname") == "worldspawn" else "")
        if index.isdecimal():
            converted[int(index)].append(fields)
    aliases = collections.defaultdict(list)
    for i, entity in enumerate(entities):
        for key, value in entity["pairs"]:
            if key.lower() in ("targetname", "npc_targetname", "script_targetname"):
                aliases[value.casefold()].append(i)
    for i, entity in enumerate(entities):
        original = {k.lower(): v for k, v in entity["pairs"]}
        outputs = converted.get(i, [])
        yield {"index": i, "source": original, "converted": outputs,
               "unverifiedProperties": sorted(k for k, v in original.items()
                                              if not any(d.get(k) == v or d.get("source_" + k) == v for d in outputs)),
               "targets": {v: sorted(set(aliases[v.casefold()])) for k, v in original.items()
                           if re.fullmatch(r"target[0-9]*", k)}}


def scene_entities(stem, maps):
    path = maps / f"{stem}.entities.json"
    if not path.exists():
        path = RUNTIME / "jkx/maps/jk3" / path.name
    return json.loads(path.read_text(encoding="utf-8"))["entities"]


def native_programs(stem, maps, report, *, script=None):
    """Do not publish partial openings or a script with dangling native callbacks."""
    text = (script or maps / f"{stem}.script").read_text(encoding="ascii")
    scene = (maps / f"{stem}.map").read_text(encoding="utf-8")
    callbacks = re.findall(r'^"(?:function|spawn_function|death_function)" "jk3::(\w+)"', scene, re.M)
    for callback in callbacks:
        if callback.startswith("icarus_" + stem + "_") and stem == "yavin1":
            continue  # Actor loops are linked by the scripts stage below.
        if text.count(f"void {callback}( entity owner )") != 1:
            raise ValueError(f"{stem} missing or duplicate callback {callback}")
    missing = []
    for row in report["sourceBindings"]:
        actor = row["source"]
        if actor.get("classname") == "target_scriptrunner" and not row["converted"]:
            missing.append((row["index"], actor["usescript"]))
    if missing:
        print("Unresolved Academy runners", missing)
        raise RuntimeError(f"{stem} missing required script runner")
    for path in set(re.findall(r'sys\.jkxRegisterCinematicSkip\( "([^"]+)"', text)):
        if scene.count(f'"source_script" "{path}"') != 1:
            raise ValueError(f"{stem} missing or duplicate skip binding {path}")
    if not callbacks:
        raise ValueError("No native campaign runners")
    print(stem, len(callbacks), "native callbacks")
    return text


def runner_media(game, stem):
    """Include all map-local dependencies produced by the native effect exporter."""
    for directory in ("effects", "materials", "textures", "models"):
        for path in (game / directory / "jk3").glob(f"{stem}_runner_*"):
            if path.is_file():
                yield path.relative_to(game).as_posix()


def installed_wave(key, receipts):
    """Keep one verified loose owner when dialogue, actor and arena banks share a wave."""
    target = RUNTIME / "jkx" / key
    if not target.exists():
        return False
    if target.resolve() != target or not target.is_file():
        raise FileExistsError(target)
    if not receipts:
        for pattern in ("*-voice.json", "*-published.json", "yavin-duelists.json", "*-cast.json",
                        "jk3-movement.json", "jk3-selection.json", "jk3-sabers.json", "jk3-arena-text.json",
                        "jk3-equipment.json", "arena-actors.json", "campaign-beasts.json", "jk3-arsenal.json",
                        "jk3-presentation.json", "jk3-saber-menu.json", "yavin-env.json"):
            for path in (ROOT / ".tmp/jkx").glob(pattern):
                records = json.loads(path.read_text(encoding="utf-8"))
                for name, digest in records.items():
                    if name.startswith("sound/jk3/") and name.endswith(".wav"):
                        if receipts.setdefault(name, digest) != digest:
                            raise ValueError(f"Conflicting loose sound receipts for {name}")
    if sha256(target.read_bytes()).hexdigest() != receipts.get(key):
        raise FileExistsError(f"Unmanaged or edited sound {target}")
    return True


def campaign_outputs(game, keys, previous):
    """Leave a verified loose retail wave with its first publisher."""
    receipts = {}
    for key in keys:
        if (key not in previous and key.startswith("sound/jk3/") and key.endswith(".wav")
                and installed_wave(key, receipts)):
            source = game / key
            if source.resolve() != source or sha256(source.read_bytes()).hexdigest() != receipts[key]:
                raise ValueError(f"Conflicting native sound {key}")
            continue
        yield key


def sound_samples(path, title="jk3"):
    """Follow the sample lines emitted by the native sound declaration writer."""
    for sample in re.findall(r'(?im)^\s*(?:leadin\s+)?"?(sound/[^"\s]+\.wav)"?\s*$', path.read_text()):
        if not re.fullmatch(rf"sound/{title}/[\w./-]+\.wav", sample) or ".." in sample:
            raise ValueError(f"Invalid sound binding in {path}: {sample}")
        yield sample


def scene_audio(game, stem):
    """Scene banks include nested runner and chunk declarations alongside flat cues."""
    samples = set()
    receipts = {}
    for prefix in ("sound/jk3_", "sound/jk3/"):
        for path in sorted(game.glob(f"{prefix}{stem}_*.sndshd")):
            yield path.relative_to(game).as_posix()
            samples.update(sound_samples(path))
    for key in sorted(samples):
        if installed_wave(key, receipts):
            if (game / key).exists() and (game / key).read_bytes() != (RUNTIME / "jkx" / key).read_bytes():
                raise ValueError(f"Conflicting native sound {key}")
            continue
        require_file(game / key)
        yield key


def campaign_audio(game, stem):
    yield from scene_audio(game, stem)
    yield from runner_media(game, stem)
    yield f"lipsync/jk3_{stem}_captions.lipsync"


def inventory(stem, members, maps):
    entities = scene_entities(stem, maps)
    actors = collections.defaultdict(list)
    for index, entity in enumerate(entities):
        actors[dict(entity["pairs"])["classname"]].append(index)
    scripts = {key: script_inventory(read_member(item)) for key, item in members.items()
               if key.startswith("scripts/academy1/" if stem == "academy1" else "scripts/yavin1/") and key.endswith(".ibi")}
    references = collections.defaultdict(list)
    for index, entity in enumerate(entities):
        for key, value in entity["pairs"]:
            if key.lower().endswith("script") and value:
                name = "scripts/" + value.casefold().removesuffix(".ibi") + ".ibi"
                references[name].append([index, key])
    edges = {key: list(program_edges(read_member(members[key]))) for key in scripts}
    pending = list(references)
    reachable = set()
    while pending:
        name = pending.pop()
        if name in reachable:
            continue
        reachable.add(name)
        if name not in edges and name in members:
            edges[name] = list(program_edges(read_member(members[name])))
        pending.extend(e["value"] for e in edges.get(name, []) if e["kind"] == "script"
                       and e["value"].startswith("scripts/"))
    bindings = list(map_dependencies(stem, maps, entities))
    runners = []
    for row in bindings:
        source = row["source"]
        if source.get("classname") != "target_scriptrunner":
            continue
        callbacks = [dest["function"] for dest in row["converted"] if dest.get("function")]
        runners.append({"entity": row["index"], "script": source.get("usescript"),
                        "target": source.get("targetname"), "callbacks": callbacks})
    return {"sourceBindings": bindings, "programDependencies": edges, "scriptRunners": runners,
            "reachableScripts": sorted(reachable), "entities": actors, "programOpcodes": scripts, "entityScriptReferences": references,
            "missingScripts": sorted(reachable - members.keys()),
            "sharedSignals": {"46": "SIGNAL", "47": "WAITSIGNAL"}}


PUBLICATION = ROOT / ".tmp/jkx/yavin1-published.json"
PENDING = ROOT / ".tmp/jkx/yavin1-pending.json"
SCRIPT_KEY = "maps/jk3/yavin1.script"


def write_map_script(output, unit):
    hashes = json.loads(PENDING.read_text(encoding="utf-8"))
    if output != PROFILE / "jkx" / SCRIPT_KEY or output.resolve() != output or (
            sha256(output.read_bytes()).hexdigest() != hashes[SCRIPT_KEY]):
        raise FileExistsError(output)
    output.write_bytes(unit)
    hashes[SCRIPT_KEY] = sha256(unit).hexdigest()
    PENDING.write_text(json.dumps(hashes, indent=2, sort_keys=True), encoding="utf-8")


def publish(game):
    """Move this conversion's products out of the scratch profile. Never mask existing assets."""
    sys.path.insert(0, str(ROOT))
    from tools.jkx.launch_play import WRAPPERS, wrapper_text

    root = RUNTIME / "jkx"
    paths = []
    for directory in ("maps", "models", "textures", "materials"):
        for path in (game / directory / "jk3").rglob("*"):
            if not path.is_file():
                continue
            key = path.relative_to(game / directory / "jk3").parts[0]
            if directory == "models" and key == "compiled" and re.fullmatch(r"surface_yavin1_\d+\.lwo", path.name):
                paths.append(path)
            if not key.startswith("yavin1_runner_") and re.match(r"^(?:yavin1[_.]|md3_|jaden[_.]|academy_reborn[_.]|anims$|map_objects$)", key):
                paths.append(path)
    keys = [path.relative_to(game).as_posix() for path in paths]
    paths.extend(game / key for key in shared_images(game, root, keys))
    paths.extend(game / key for key in campaign_audio(game, "yavin1"))
    for actor in ("jaden", "academy_reborn"):
        paths += [game / f"def/jk3_{actor}.def", game / f"def/jk3_sight_{actor}.def"]
        for suffix in ("md5mesh", "q3anims"):
            require_file(game / f"models/jk3/{actor}.{suffix}")
    for suffix in ("map", "script", "cm", "proc", "aas32", "lightgrid", "lightgridpack"):
        require_file(game / f"maps/jk3/yavin1.{suffix}")
    pending = json.loads(PENDING.read_text(encoding="utf-8"))
    if sha256((game / SCRIPT_KEY).read_bytes()).hexdigest() != pending[SCRIPT_KEY]:
        raise ValueError("Pending Yavin script changed after translation")
    if (game / "maps/jk3/yavin1.lin").exists():
        raise ValueError("Unresolved leak")
    receipt = PUBLICATION
    previous = json.loads(receipt.read_text(encoding="utf-8")) if receipt.exists() else {}
    hashes = {}
    seen = set()
    launchers = {RUNTIME / name: wrapper_text(RUNTIME, mode).encode("utf-8")
                 for name, mode in WRAPPERS.items() if mode.split()[0] == "yavin1"}
    for launcher, wrapper in launchers.items():
        if launcher.is_symlink() or (launcher.exists() and launcher.read_bytes() != wrapper):
            raise FileExistsError(launcher)
    for path in paths:
        relative = path.relative_to(game)
        target = root / relative
        if path.resolve() != path or target.resolve() != target or target.is_symlink():
            raise FileExistsError(target)
        key = relative.as_posix()
        if target.exists() and (key not in previous or sha256(target.read_bytes()).hexdigest() != previous[key]):
            raise FileExistsError(f"Unmanaged or locally edited file {target}")
        if key.casefold() in seen:
            raise ValueError(key)
        seen.add(key.casefold())
        hashes[key] = sha256(path.read_bytes()).hexdigest()
    if previous.keys() - hashes.keys():
        raise ValueError("Review obsolete owned assets before replacing this conversion")
    for path in paths:
        target = root / path.relative_to(game)
        target.parent.mkdir(parents=True, exist_ok=True)
        path.replace(target)
    receipt.write_text(json.dumps(hashes, indent=2, sort_keys=True), encoding="utf-8")
    for launcher, wrapper in launchers.items():
        if not launcher.exists():
            with launcher.open("xb") as stream:
                stream.write(wrapper)
    print(len(paths), "files published", receipt)


def scene_file(key):
    if key.endswith(".sndshd") and key.startswith(("sound/jk3_yavin1_", "sound/jk3/yavin1_")):
        return True
    if re.match(r"^(effects|sound|materials|textures|models)/jk3/yavin1_runner_", key):
        return True
    if key.startswith("models/jk3/compiled/surface_yavin1_"):
        return True
    return key.startswith(("lipsync/jk3_yavin1_captions.lipsync", "sound/jk3_yavin1_cue_",
                           "sound/jk3/yavin1_ambient_", "sound/jk3_yavin1_ambient_",
                           "sound/jk3/yavin1_trigger_", "sound/jk3_yavin1_triggers.sndshd", "maps/jk3/yavin1.", "models/jk3/map_objects/", "materials/jk3/md3_",
                           "materials/jk3/yavin1", "textures/jk3/md3_", "textures/jk3/yavin1"))


def scene_models(game):
    for folder in ("map_objects", "compiled"):
        for path in (game / "models/jk3" / folder).rglob("*"):
            if path.suffix.lower() in (".lwo", ".md3") and path.is_file():
                yield path


def model_dependencies(game, meshes, installed=None):
    """Resolve the generated LWO and animated MD3 material tags and their image bindings."""
    stems = set()
    for mesh in meshes:
        stems.update(re.findall(rb"textures/jk3/(md3_[0-9a-f]+_md3_\d+)/material\0", mesh.read_bytes()))
    required = set()
    for raw in stems:
        stem = raw.decode("ascii")
        key = f"materials/jk3/{stem}.mtr"
        required.add(key)
        path = game / key
        if installed and (installed / key).exists():
            path = installed / key
        material = path.read_text(encoding="utf-8")
        required.update(re.findall(rf'textures/jk3/{stem}/[\w.-]+\.(?:tga|png|jpg|dds)\b', material))
    return required


def publish_dependencies():
    """Finish an incremental model publication from its verified installed mesh names."""
    installed = RUNTIME / "jkx"
    game = PROFILE / "jkx"
    previous = json.loads(PUBLICATION.read_text(encoding="utf-8"))
    meshes = [installed / key for key in previous if scene_file(key) and key.endswith((".lwo", ".md3"))]
    for mesh in meshes:
        if sha256(mesh.read_bytes()).hexdigest() != previous[mesh.relative_to(installed).as_posix()]:
            raise FileExistsError(mesh)
    required = model_dependencies(game, meshes, installed)
    additions = sorted(required - previous.keys())
    for key in additions:
        source = game / key
        require_file(source)
        if source.resolve() != source or (installed / key).exists() or (installed / key).resolve() != installed / key:
            raise FileExistsError(key)
        previous[key] = sha256(source.read_bytes()).hexdigest()
    if additions:
        promote_scene(game, installed, additions, previous)
    print("Verified", len(required), "model dependencies, published", additions)


def publish_followup(game, refreshing=False, *, stem="yavin1b"):
    """Publish a compiled Academy scene separately, retaining Yavin1 ownership of shared dependencies."""
    installed = RUNTIME / "jkx"
    receipt = ROOT / f".tmp/jkx/{stem}-published.json"
    first = json.loads(PUBLICATION.read_text(encoding="utf-8"))
    maps = game / "maps/jk3"
    for suffix in ("map", "entities.json", "proc", "cm", "aas32", "lightgrid", "lightgridpack"):
        require_file(maps / f"{stem}.{suffix}")
    if (maps / f"{stem}.lin").exists():
        raise ValueError("Unresolved leak")
    scene = (maps / f"{stem}.map").read_text(encoding="utf-8")
    models = set(re.findall(r'^"model" "(models/jk3/(?:map_objects|compiled|items)/[\w./-]+\.(?:lwo|md3))"', scene, re.M))
    keys = {path.relative_to(game).as_posix() for directory in ("maps", "materials", "textures")
            for path in (game / directory / "jk3").rglob("*") if path.is_file()
            and re.match(rf"^{re.escape(stem)}[_.]", path.relative_to(game / directory / "jk3").parts[0])}
    for key in models:
        if ".." in Path(key).parts:
            raise ValueError(key)
    keys.update(campaign_audio(game, stem))
    if stem == "academy1":
        require_file(maps / "academy1.script")
        cast = ROOT / ".tmp/jkx/academy1-cast.json"
        require_file(cast)
        assets = json.loads(cast.read_text(encoding="utf-8"))
        if "def/jk3_academy1_cast.def" not in assets:
            raise ValueError("Missing Academy cast definition")
        for key, digest in assets.items():
            dest = installed / key
            if (not dest.resolve().is_relative_to(installed.resolve()) or
                    sha256(dest.read_bytes()).hexdigest() != digest):
                raise ValueError(f"Changed cast asset {key}")
        keys.update(f"strings/{lang}_jk3_academy1.lang" for lang in ("english", "french", "german", "spanish"))
    keys.update(models)
    keys.update(model_dependencies(game, (installed / k if k in first else game / k for k in models), installed))
    for key in keys:
        src = game / key
        dest = installed / key
        if ".." in Path(key).parts or src.resolve() != src or dest.resolve() != dest:
            raise ValueError(key)
        if key in first:
            if src.exists() or sha256(dest.read_bytes()).hexdigest() != first[key]:
                raise FileExistsError(key)
        else:
            require_file(src)
            if dest.exists():
                raise FileExistsError(dest)
    if receipt.exists() != refreshing or len({k.casefold() for k in keys}) != len(keys):
        raise FileExistsError("Check existing Academy scene ownership")
    shared = {}
    if refreshing:
        for key, value in json.loads(receipt.read_text()).items():
            if key.startswith("textures/jkx/"):
                shared[key] = value
    promote_scene(game, installed, sorted(keys - first.keys()), shared, receipt)
    print(stem, "scene published", len(keys - first.keys()), "new,", len(keys & first.keys()), "shared")


def publish_arena_sound_file(installed, receipt, title, group):
    """Relocate a verified native conversion into the nonrecursive sound decl folder."""
    data = json.loads(receipt.read_text(encoding="utf-8"))
    old = f"sound/{title}/{group}.sndshd"
    new = f"sound/{title}_{group}.sndshd"
    for key, digest in data.items():
        path = installed / key
        if (not path.is_relative_to(installed) or path.resolve() != path
                or sha256(path.read_bytes()).hexdigest() != digest):
            raise ValueError(f"Changed arena asset {path}")
    if old not in data:
        if new not in data or (installed / old).exists():
            raise ValueError(f"Unexpected sound declaration layout in {receipt}")
        return data
    source, target = installed / old, installed / new
    if target.exists() or target.resolve() != target:
        raise FileExistsError(target)
    data[new] = data.pop(old)
    pending = receipt.with_suffix(".pending")
    with pending.open("x", encoding="utf-8") as stream:
        json.dump(data, stream, indent=2, sort_keys=True)
    try:
        source.rename(target)
        try:
            pending.replace(receipt)
        except BaseException:
            target.rename(source)
            raise
    finally:
        pending.unlink(missing_ok=True)
    return data


def promote_scene(game, installed, keys, previous, publication=PUBLICATION):
    keys = list(keys)
    for key in keys:
        if key.endswith(".map"):
            guard_loose_map(game / key, installed / key, previous.get(key))
    keys.extend(key for key in shared_images(game, installed, keys) if key not in keys)
    promoted = []
    try:
        for key in keys:
            source = game / key
            previous[key] = sha256(source.read_bytes()).hexdigest()
            (installed / key).parent.mkdir(parents=True, exist_ok=True)
            source.replace(installed / key)
            promoted.append(key)
        receipt = publication.with_suffix(".pending")
        receipt.write_text(json.dumps(previous, indent=2, sort_keys=True), encoding="utf-8")
        receipt.replace(publication)
    except BaseException:
        for key in reversed(promoted):
            (installed / key).replace(game / key)
        raise


def refresh_water(stem, base, run):
    """Refresh only the three retail water declarations on an existing Yavin scene."""
    installed = RUNTIME / "jkx"
    game = PROFILE / "jkx"
    receipt = ROOT / f".tmp/jkx/{stem}-published.json"
    previous = json.loads(receipt.read_text(encoding="utf-8"))
    slots = {"yavin1": (66, 77, 83), "yavin1b": (50, 55, 60)}[stem]
    shaders = ("textures/common/Water_Yavin2", "textures/h_evil/lakewater", "textures/h_evil/wfall")
    command = []
    keys = []
    materials = []
    sources = []
    for index, shader in zip(slots, shaders, strict=True):
        name = f"{stem}_m{index}"
        command += CONVERT + ["material", str(base), "-", shader, name]
        materials.append(f"materials/jk3/{name}.mtr")
        sources.append(game / f"source/jk3/{name}.shader")
        images = [k for k in previous if k.startswith(f"textures/jk3/{name}/")]
        if not images:
            raise ValueError(f"No published water images for {name}")
        keys.extend(images)
    keys.extend(materials)
    for key in keys:
        asset = installed / key
        if (asset.resolve() != asset or ".." in Path(key).parts or (game / key).exists()
                or (game / key).resolve() != game / key
                or sha256(asset.read_bytes()).hexdigest() != previous.get(key)):
            raise FileExistsError(asset)
    for path in sources:
        if path.resolve() != path or (path.exists() and not path.is_file()):
            raise FileExistsError(path)
    pending = ROOT / f".tmp/jkx/{stem}-water-backup"
    pending.mkdir()
    parked = {}
    published = False
    try:
        for path in [installed / key for key in keys] + sources:
            if path.exists():
                saved = pending / str(len(parked))
                path.replace(saved)
                parked[path] = saved
        run(f"{stem}-water", command)
        for key in keys:
            path = game / key
            if key in materials:
                text = path.read_text(encoding="utf-8")
                if ("glsl/Water.glsl" not in text or ("reflectionRenderMap" in text) != (key == materials[0])
                        or not {"water", "liquid", "translucent"}.issubset(text.splitlines())):
                    raise ValueError(f"Unexpected water declaration {key}")
            elif sha256(path.read_bytes()).hexdigest() != previous[key]:
                raise ValueError(f"Changed image {key} requires full refresh")
        promote_scene(game, installed, materials, previous, receipt)
        published = True
    finally:
        for path, saved in parked.items():
            if published and path.suffix == ".mtr":
                saved.unlink()
            else:
                saved.replace(path)
        for key in keys:
            (game / key).unlink(missing_ok=True)
        pending.rmdir()


def link_opening_script(base, run, maps, report):
    """Use the native Yavin linker on the staged scene script and its actor callbacks."""
    command = []
    outputs = {}
    for script, sources in sorted(report["entityScriptReferences"].items()):
        if all(field.casefold() == "usescript" for _, field in sources):
            continue
        stem = "yavin1_" + Path(script).stem
        if not re.fullmatch(r"[a-z0-9_]+", stem) or stem in outputs:
            raise ValueError(f"Ambiguous or invalid script identifier {stem}")
        path = PROFILE / "jkx/script/jk3" / (stem + ".script")
        if path.exists() or path.resolve() != path:
            raise FileExistsError(path)
        outputs[stem] = path
        command += CONVERT + ["icarus-translate", str(base), script, stem]
        if all(field.casefold() == "spawnscript" for _, field in sources):
            command.append("actor-spawn")
    if not outputs:
        raise ValueError("No opening actor callbacks")
    linked = PROFILE / "jkx/maps/jk3/yavin1.linked"
    if linked.exists() or linked.resolve() != linked:
        raise FileExistsError(linked)
    try:
        log = run("yavin1-scripts", command)
        results = [line for line in log.splitlines() if "jkxQ3Convert:" in line and "ICARUS" in line]
        print("\n".join(results))
        translated = []
        for stem, path in outputs.items():
            if path.exists():
                require_file(path)
                text = path.read_text(encoding="ascii")
                if f"void icarus_{stem}( entity owner )" not in text or "namespace jk3 {" not in text:
                    raise ValueError(stem)
                translated.append(stem)
        audit = {"translated": sorted(translated), "diagnostics": results}
        (ROOT / ".tmp/jkx/yavin1-scripts.json").write_text(json.dumps(audit, indent=2), encoding="utf-8")
        if set(outputs) != set(translated):
            raise RuntimeError("Review Academy script capabilities against the source inventory")
        key, = campaign_assets(base, run, "link", "yavin1", *translated)
        if (PROFILE / "jkx" / key) != linked:
            raise ValueError(f"Unexpected native opening output {key}")
        unit = linked.read_bytes()
        if unit.count(b"void main()") != 1:
            raise ValueError("Missing or duplicate opening script entry point")
        scene = (maps / "yavin1.map").read_text(encoding="utf-8")
        for name in re.findall(r'^"spawn_function" "jk3::(\w+)"', scene, re.M):
            if unit.count(f"void {name}( entity owner )".encode("ascii")) != 1:
                raise ValueError(f"Unresolved actor callback {name}")
        return unit
    finally:
        for path in outputs.values():
            path.unlink(missing_ok=True)
        linked.unlink(missing_ok=True)


def refresh_script(stem, members, base, run, *, cast=False):
    """Refresh the script or native cinematic spawner bindings without touching compiled geometry."""
    installed = RUNTIME / "jkx"
    game = PROFILE / "jkx"
    receipt = ROOT / f".tmp/jkx/{stem}-published.json"
    previous = json.loads(receipt.read_text(encoding="utf-8"))
    key = f"maps/jk3/{stem}.map" if cast else f"maps/jk3/{stem}.script"
    dest = installed / key
    pending = game / key
    if pending.exists() or pending.resolve() != pending:
        raise FileExistsError(pending)
    for suffix in ("map", "entities.json", "script"):
        name = f"maps/jk3/{stem}.{suffix}"
        path = installed / name
        if path.resolve() != path or sha256(path.read_bytes()).hexdigest() != previous.get(name):
            raise FileExistsError(f"Unowned or edited scene input {path}")
    original = dest.read_bytes()
    src = ROOT / ".tmp/jkx" / f"{stem}.bsp"
    src.write_bytes(read_member(members[f"maps/{stem}.bsp"]))
    try:
        if cast:
            result = pending.with_suffix(".cast")
            if result.exists() or result.resolve() != result:
                raise FileExistsError(result)
            run(f"{stem}-cast-refresh", CONVERT + ["scene-cast", str(src), "0", stem, str(base)])
            if not result.is_file() or result.resolve() != result or result.stat().st_size < len(original):
                raise ValueError(f"Unverified cast refresh output {result}")
            result.replace(pending)
        else:
            run(f"{stem}-script-refresh", CONVERT + ["scene-script", str(src), "0", stem, str(base)])
            report = inventory(stem, members, dest.parent)
            native_programs(stem, dest.parent, report, script=pending)
            if stem == "yavin1":
                pending.write_bytes(link_opening_script(base, run, dest.parent, report))
        if dest.read_bytes() != original:
            raise FileExistsError(f"Edited during conversion: {dest}")
        try:
            promote_scene(game, installed, [key], previous, receipt)
        except BaseException:
            if not dest.exists():
                dest.write_bytes(original)
            raise
    finally:
        pending.unlink(missing_ok=True)


def refresh_model_bindings(stem, game, installed, pending, command):
    """Regenerate shared model declarations with the native scene, retaining first-map ownership."""
    first = json.loads(PUBLICATION.read_text(encoding="utf-8"))
    scene = (pending / f"maps/jk3/{stem}.map").read_text(encoding="utf-8")
    models = set(re.findall(r'^"model" "(models/jk3/[\w./-]+\.(?:lwo|md3))"', scene, re.M))
    meshes = []
    for key in models.intersection(first):
        mesh = installed / key
        if ".." in Path(key).parts or mesh.resolve() != mesh or sha256(mesh.read_bytes()).hexdigest() != first[key]:
            raise FileExistsError(mesh)
        meshes.append(mesh)
    keys = sorted(model_dependencies(game, meshes, installed))
    for key in keys:
        asset = installed / key
        if asset.resolve() != asset or (game / key).exists() or sha256(asset.read_bytes()).hexdigest() != first.get(key):
            raise FileExistsError(asset)
    parked = []
    promoted = set()
    try:
        for key in keys:
            saved = pending / key
            saved.parent.mkdir(parents=True, exist_ok=True)
            (installed / key).replace(saved)
            parked.append(key)
        subprocess.run(command, check=True)
        changed = []
        for key in keys:
            asset = game / key
            if asset.resolve() != asset or (installed / key).exists():
                raise FileExistsError(asset)
            if asset.is_file() and sha256(asset.read_bytes()).hexdigest() != first[key]:
                if not key.endswith(".mtr"):
                    raise ValueError(f"Unexpected shared image change {key}")
                changed.append(key)
        if changed:
            promote_scene(game, installed, changed, first)
            promoted.update(changed)
        print("Updated shared material declarations", len(changed))
    finally:
        for key in parked:
            saved = pending / key
            if key in promoted:
                saved.unlink()
            elif not (installed / key).exists():
                saved.replace(installed / key)
            else:
                raise FileExistsError(f"Concurrent publication, prior copy preserved at {saved}")
            asset = game / key
            if asset.is_file() and sha256(asset.read_bytes()).hexdigest() == first[key]:
                asset.unlink()


SCENE_OPTIONS = ["trim-lights", "8", "64", "surface-lights", "group-points", "brush-world"]


def guard_academy_map(args, members, base):
    """Export a review copy without parking edited maps, touching the cast or running dmap."""
    key = f"maps/jk3/{args.map}.map"
    dest = RUNTIME / "jkx" / key
    if dest.is_symlink() or dest.resolve() != dest:
        raise FileExistsError(dest)
    if not dest.exists():
        return
    receipt = ROOT / f".tmp/jkx/{args.map}-published.json"
    previous = json.loads(receipt.read_text(encoding="utf-8")) if receipt.exists() else {}
    if args.step == "publish":
        guard_loose_map(PROFILE / "jkx" / key, dest, previous.get(key))
        return
    if loose_digest(dest) == previous.get(key):
        return

    # A survey isolates writes from the mounted loose scene. Keep the same
    # source stem and conversion settings as the normal scene export.
    from inventory_jkx_pk3 import CLIENT
    with tempfile.TemporaryDirectory(prefix="map-review-", dir=PROFILE) as directory:
        profile = Path(directory)
        cache = profile / "cache"
        cache.mkdir()
        source = profile / f"{args.map}.bsp"
        source.write_bytes(read_member(members[f"maps/{args.map}.bsp"]))
        command = ["+jkxQ3Convert", "--title", "jk3", "survey", str(source), "0", args.map, str(base), *SCENE_OPTIONS]
        log = native_run(CLIENT, RUNTIME, args.q4.resolve(strict=True), profile, cache, "map-review",
                         command, 1800, render_api="vulkan")
        if "jkxQ3Convert: staged " not in log:
            raise RuntimeError(f"Native review export failed. Preserved {dest}")
        candidate = review(profile / "jkx" / key, dest)
    raise FileExistsError(f"Unverified or edited map {dest}. Review {candidate}")


def refresh_scene(args):
    """The converter refuses existing VFS outputs. Park verified scene files until publication succeeds."""
    followup = args.map != "yavin1"
    receipt = ROOT / f".tmp/jkx/{args.map}-published.json" if followup else PUBLICATION
    previous = json.loads(receipt.read_text(encoding="utf-8"))
    installed = RUNTIME / "jkx"
    game = PROFILE / "jkx"
    pending = PROFILE / f"{args.map}-refresh"
    owned = [key for key in previous if not key.startswith("textures/jkx/") and (followup or scene_file(key))]
    if not owned or pending.exists():
        raise ValueError(f"Check scene ownership and pending refresh at {pending}")
    for key in owned:
        path = installed / key
        if ".." in Path(key).parts or path.resolve() != path or (game / key).exists():
            raise FileExistsError(path)
        if sha256(path.read_bytes()).hexdigest() != previous[key]:
            raise FileExistsError(f"Edited scene file {path}")
    metadata = [p for p in (game / "source/jk3").glob("*") if p.name.startswith(("md3_", args.map + "_"))]
    metadata += list((game / "reports/jk3").glob(args.map + ".*"))
    if any(scene_models(game)):
        raise FileExistsError("Pending Academy model conversion")
    parked = []
    try:
        for path in [installed / key for key in owned] + metadata:
            if path.resolve() != path or not path.is_file():
                raise FileExistsError(path)
            target = pending / path.relative_to(installed if path.is_relative_to(installed) else game)
            target.parent.mkdir(parents=True, exist_ok=True)
            path.replace(target)
            parked.append((target, path))
        # Academy1's scene export already links the complete ceremony script.
        steps = ("scene", "compile", "grid") if args.map == "academy1" else ("scene", "scripts", "compile", "grid")
        for step in steps:
            command = [sys.executable, __file__, "--q4", str(args.q4), "--academy", str(args.academy), "--map", args.map, step]
            if step == "grid":
                command.extend(["--bounces", str(args.bounces)])
            if followup and step == "scene":
                refresh_model_bindings(args.map, game, installed, pending, command)
            else:
                subprocess.run(command, check=True)
        if followup:
            publish_followup(game, refreshing=True, stem=args.map)
        else:
            if sha256((game / SCRIPT_KEY).read_bytes()).hexdigest() != json.loads(PENDING.read_text())[SCRIPT_KEY]:
                raise ValueError("Script changed after conversion")
            # A newly recovered or rescaled MD3 can introduce another native mesh.
            for mesh in scene_models(game):
                key = mesh.relative_to(game).as_posix()
                if key not in previous:
                    owned.append(key)
            bindings = model_dependencies(game, (game / key for key in owned if key.endswith((".lwo", ".md3"))))
            # New campaign brushes can introduce materials beyond the previous scene's inventory.
            for folder in ("materials", "textures"):
                for entry in (game / folder / "jk3").glob("yavin1_m[0-9]*"):
                    for asset in (entry.rglob("*") if entry.is_dir() else [entry]):
                        if asset.is_file():
                            bindings.add(asset.relative_to(game).as_posix())
            bindings.update(campaign_audio(game, "yavin1"))
            owned.extend(sorted(bindings - previous.keys()))
            for key in owned:
                require_file(game / key)
                if (game / key).resolve() != game / key or (installed / key).exists():
                    raise FileExistsError(key)
            promote_scene(game, installed, owned, previous)
    except BaseException:
        for saved, path in reversed(parked):
            if path.exists() and path.is_relative_to(installed):
                raise FileExistsError(f"New file during refresh, prior copy preserved at {saved}")
            saved.replace(path)
        raise
    else:
        for saved, path in parked:
            saved.unlink()
        print("Refreshed", len(owned), "Yavin scene files")
    finally:
        if pending.exists():
            for directory in sorted(pending.rglob("*"), reverse=True):
                if directory.is_dir():
                    directory.rmdir()
            pending.rmdir()


def publish_characters(base, run):
    game = PROFILE / "jkx"
    installed = RUNTIME / "jkx"
    receipt = ROOT / ".tmp/jkx/jaden.json"
    previous = json.loads(receipt.read_text()) if receipt.exists() else {}
    keys = set()
    for model in ("jedi_tf", "jedi_hm", "jedi_hf", "jedi_kdm", "jedi_rm", "jedi_zf"):
        mesh = f"models/jk3/{model}.md5mesh"
        if not (game / mesh).exists():
            run(model, CONVERT + ["skeletal-skin", str(base), f"models/players/{model}/model.glm",
                                  "models/players/_humanoid/_humanoid.gla", "playerchoice", model, "actor-fill"])
        profile = f"def/jk3_character_{model}.def"
        if not (game / profile).exists():
            campaign_assets(base, run, "character", model)
        keys.update((mesh, profile, f"def/jk3_sight_{model}.def", f"models/jk3/{model}.q3anims",
                     f"skins/jk3/{model}.skin", f"materials/jk3/{model}_slots.mtr"))
        for folder in ("materials", "textures"):
            for path in (game / folder / "jk3").glob(f"{model}_part_*"):
                for asset in ([path] if path.is_file() else path.rglob("*")):
                    if asset.is_file():
                        keys.add(asset.relative_to(game).as_posix())
        index = (game / f"models/jk3/{model}.q3anims").read_text().strip().strip('"')
        if not re.fullmatch(r"models/jk3/anims/[\w]+/clips", index):
            raise ValueError(index)
        if (game / index).exists():
            keys.update(p.relative_to(game).as_posix() for p in (game / index).parent.iterdir() if p.is_file())
        else:
            require_file(installed / index)
    for key in keys:
        require_file(game / key)
        dest = installed / key
        if dest.resolve() != dest or (dest.exists() and sha256(dest.read_bytes()).hexdigest() != previous.get(key)
                                      and dest.read_bytes() != (game / key).read_bytes()):
            raise FileExistsError(dest)
    promote_scene(game, installed, sorted(keys), previous, receipt)


def refresh_characters(base, run):
    """Temporarily park only receipt-owned Jaden assets that block native re-export."""
    installed = RUNTIME / "jkx"
    pending = PROFILE / "jaden-refresh"
    receipt = ROOT / ".tmp/jkx/jaden.json"
    previous = json.loads(receipt.read_text())
    if pending.exists() or "models/jk3/jedi_tf.md5mesh" not in previous:
        raise FileExistsError(pending)
    assets = []
    for key, digest in previous.items():
        if key.startswith("models/jk3/anims/"):
            continue  # Other actors share this library.
        path = installed / key
        if not re.fullmatch(r"(?:def/jk3_(?:character|sight)_|(?:models|skins|materials|textures)/jk3/)jedi_\w+[./][\w.]+", key):
            raise ValueError(key)
        candidate = PROFILE / "jkx" / key
        if path.resolve() != path or candidate.exists() or candidate.resolve() != candidate:
            raise FileExistsError(path)
        if sha256(path.read_bytes()).hexdigest() != digest:
            # A standalone skeletal-markers refresh can add breath and hit tags
            # after character publication. Accept only an exact native re-export.
            marker = re.fullmatch(r"def/jk3_sight_(jedi_(?:tf|hm|hf|rm|kdm|zf))\.def", key)
            if not marker:
                raise FileExistsError(path)
            model = marker[1]
            try:
                run(f"check-markers-{model}", ["+jkxQ3Convert", "--title", "jk3", "skeletal-markers",
                    str(base), f"models/players/{model}/model.glm", "models/players/_humanoid/_humanoid.gla", model])
                if not candidate.is_file() or candidate.read_bytes() != path.read_bytes():
                    raise FileExistsError(path)
            finally:
                candidate.unlink(missing_ok=True)
        assets.append(path)
    metadata = [p for p in (PROFILE / "jkx/source/jk3").glob("jedi_*")
                if re.fullmatch(r"jedi_(tf|hm|hf|rm|kdm|zf)_part_\d+\.(image|shader)", p.name)]
    parked = []
    try:
        for path in assets + metadata:
            if path.resolve() != path or not path.is_file():
                raise FileExistsError(path)
            target = pending / (path.relative_to(installed) if path.is_relative_to(installed) else path.name)
            target.parent.mkdir(parents=True, exist_ok=True)
            path.replace(target)
            parked.append((target, path))
        publish_characters(base, run)
    except BaseException:
        for saved, path in reversed(parked):
            if not path.exists():
                saved.replace(path)
        raise
    else:
        for saved, _ in parked:
            saved.unlink()
        for folder in sorted(pending.rglob("*"), reverse=True):
            folder.rmdir()
        pending.rmdir()


def refresh_students(base, run):
    """Regenerate the student skins without changing any maps or the principal cast."""
    receipt = ROOT / ".tmp/jkx/yavin-students.json"
    previous = json.loads(receipt.read_text(encoding="utf-8"))
    installed = RUNTIME / "jkx"
    pending = PROFILE / "student-refresh"
    if pending.exists() or "def/jk3_students.def" not in previous:
        raise ValueError(f"Check pending cast refresh and student ownership at {pending}")
    for key, digest in previous.items():
        path = installed / key
        if key != "def/jk3_students.def" and not re.match(
                r"^(?:def/jk3_sight_|(?:models|textures|materials)/jk3/)cin_student_[0-9]+[_.]", key):
            raise ValueError(key)
        if path.resolve() != path or (PROFILE / "jkx" / key).exists() or sha256(path.read_bytes()).hexdigest() != digest:
            raise FileExistsError(path)
    metadata = [p for p in (PROFILE / "jkx/source/jk3").glob("cin_student_*")
                if re.fullmatch(r"cin_student_\d+_skin_\d+\.(image|shader)", p.name)]
    parked = []
    try:
        for path in [installed / key for key in previous] + [receipt] + metadata:
            if path.resolve() != path or not path.is_file():
                raise FileExistsError(path)
            target = pending / (path.relative_to(installed) if path.is_relative_to(installed) else path.name)
            target.parent.mkdir(parents=True, exist_ok=True)
            path.replace(target)
            parked.append((target, path))
        publish_cast(base, run, students_only=True)
    except BaseException:
        for saved, path in reversed(parked):
            if path.exists() and path in metadata:
                # The converter may have already regenerated this scratch input.
                continue
            if path.exists():
                raise FileExistsError(f"New file during refresh, prior copy preserved at {saved}")
            saved.replace(path)
        raise
    else:
        for saved, path in parked:
            saved.unlink()
    finally:
        if pending.exists() and not any(p.is_file() for p in pending.rglob("*")):
            for folder in sorted(pending.rglob("*"), reverse=True):
                folder.rmdir()
            pending.rmdir()


def publish_sabers(base, run):
    """The native catalog emits the sound bank directly and lists the required hilt models."""
    game = PROFILE / "jkx"
    installed = RUNTIME / "jkx"
    receipt = ROOT / ".tmp/jkx/jk3-sabers.json"
    previous = json.loads(receipt.read_text()) if receipt.exists() else {}
    for key, digest in previous.items():
        dest = installed / key
        if dest.resolve() != dest or sha256(dest.read_bytes()).hexdigest() != digest:
            raise ValueError(f"Changed saber asset {key}")
    *media, plan, definition = campaign_assets(base, run, "sabers")
    commands = []
    required = []
    for job in read_jobs(game / plan, {"skeletal-skin"}):
        stem = job[-1]
        if not re.fullmatch("sab_[a-z0-9_]+", stem):
            raise ValueError(stem)
        key = f"models/jk3/{stem}.md5mesh"
        if key not in previous:
            required.append(key)
            if not (game / key).exists():
                commands.append(CONVERT + [job[0], str(base), *job[1:]])
    for i in range(0, len(commands), 6):
        run(f"academy-sabers-{i}", [arg for cmd in commands[i:i+6] for arg in cmd] + ["+quit"])
    keys = [definition, *campaign_outputs(game, media, previous)]
    for folder in ("models/jk3", "materials/jk3", "textures/jk3"):
        for path in (game / folder).glob("sab_*"):
            for item in (path.rglob("*") if path.is_dir() else [path]):
                if item.is_file():
                    keys.append(item.relative_to(game).as_posix())
    if not set(required).issubset(keys) or len({k.casefold() for k in keys}) != len(keys):
        raise ValueError(f"Missing or duplicate saber outputs {set(required) - set(keys)}")
    for key in keys:
        require_file(game / key)
        dest = installed / key
        if dest.resolve() != dest or (game / key).resolve() != game / key or (dest.exists() and key not in previous):
            raise FileExistsError(key)
    promote_scene(game, installed, keys, previous, receipt)


def run_duelist_jobs(run, label, commands):
    # Q4 counts the profile and filesystem arguments against its 64-command
    # startup limit. Keep each native operation intact and leave room for quit.
    for offset in range(0, len(commands), 12):
        batch = commands[offset:offset + 12]
        run(f"{label}-{offset}", [arg for job in batch for arg in job] + ["+quit"])


def publish_duelist_profiles(base, run):
    """Refresh actor declarations and audio independently of existing skin and Sight exports."""
    plan, = campaign_assets(base, run, "duelists-plan")
    game = PROFILE / "jkx"
    installed = RUNTIME / "jkx"
    path = game / plan
    receipt = ROOT / ".tmp/jkx/yavin-duelists.json"
    sounds = {}
    try:
        for job in read_jobs(path, {"skeletal-skin", "sound", "skeletal-clip", "voice"}):
            if job[0] == "voice":
                publish_character_voice(base, run, job[1])
            elif job[0] == "sound":
                _, source, stem = job
                key = f"sound/jk3/{stem}.wav"
                if key in sounds and sounds[key] != source:
                    raise ValueError(f"Conflicting sound sources for {key}")
                sounds[key] = source
    finally:
        path.unlink(missing_ok=True)
    previous = json.loads(receipt.read_text()) if receipt.exists() else {}
    commands = []
    keys = []
    receipts = {}
    for key, source in sounds.items():
        if installed_wave(key, receipts):
            continue
        if (game / key).exists():
            raise FileExistsError(game / key)
        commands.append(CONVERT + ["sound", str(base), source, key.removeprefix("sound/jk3/").removesuffix(".wav")])
        keys.append(key)
    run_duelist_jobs(run, "duelist-audio", commands)
    for key in keys:
        require_file(game / key)
    if keys:
        promote_scene(game, installed, keys, previous, receipt)
    publish_campaign(base, run, "duelists", receipt.name)
    publish_campaign(base, run, "academy_reborn", "yavin1-published.json")


def publish_duelists(base, run, *, gaits_only=False):
    """Run native Academy NPC jobs without touching maps or cinematic models."""
    game = PROFILE / "jkx"
    receipt = ROOT / ".tmp/jkx/yavin-duelists.json"
    previous = json.loads(receipt.read_text()) if receipt.exists() else {}
    installed = RUNTIME / "jkx"
    for key, digest in previous.items():
        if sha256((installed / key).read_bytes()).hexdigest() != digest:
            raise ValueError(f"Changed duelist asset {key}")
    plan, = campaign_assets(base, run, "duelists-plan")
    jobs = []
    sounds = []
    clips = []
    for command in read_jobs(game / plan, {"skeletal-skin", "sound", "skeletal-clip", "voice"}):
        if command[0] == "voice":
            if not gaits_only:
                publish_character_voice(base, run, command[1])
        elif command[0] == "skeletal-clip":
            clips.append(command)
        elif command[0] == "sound":
            sounds.append(command)
        else:
            jobs.append(command)
    keys = []
    failures = []
    commands = []
    for operation, model, skeleton, stem, clip, speed in clips:
        key = f"models/jk3/{stem}.md5anim"
        if key not in previous:
            if not (game / key).exists():
                commands.append(CONVERT + [operation, str(base), model, skeleton, stem, clip, speed])
                if skeleton == "models/players/_humanoid/_humanoid.gla":
                    commands[-1].append("anatomical")
            keys.append(key)
    if gaits_only:
        # The base Reborn declaration also references the shared locomotion clips.
        run_duelist_jobs(run, "duelist-gaits", commands)
        for key in keys:
            dest = installed / key
            if dest.resolve() != dest or dest.exists():
                raise FileExistsError(dest)
            require_file(game / key)
        if keys:
            promote_scene(game, installed, keys, previous, receipt)
        return
    receipts = {}
    for _, source, stem in sounds:
        key = f"sound/jk3/{stem}.wav"
        if key not in previous and not installed_wave(key, receipts):
            if not (game / key).exists():
                commands.append(CONVERT + ["sound", str(base), source, stem])
            keys.append(key)
    run_duelist_jobs(run, "duelist-audio", commands)
    for key in keys:
        require_file(game / key)
    for command in jobs:
        name = command[4]
        if not re.fullmatch(r"duelist_\w+", name):
            raise ValueError(name)
        mesh = f"models/jk3/{name}.md5mesh"
        if mesh in previous:
            continue
        if not (game / mesh).exists():
            try:
                run(name, CONVERT + [command[0], str(base), *command[1:], "+quit"])
            except RuntimeError as error:
                failures.append(str(error))
                continue
        for folder, pattern in (("models/jk3", name + ".*"), ("models/jk3", name + "_*.md5mesh"),
                                ("textures/jk3", name + "_skin_*"),
                                ("materials/jk3", name + "_skin_*"), ("def", f"jk3_sight_{name}.def")):
            for path in (game / folder).glob(pattern):
                for item in (path.rglob("*") if path.is_dir() else [path]):
                    if item.is_file() and not any(item.name.startswith((other[4] + "_", other[4] + ".")) for other in jobs
                                                   if other[4].startswith(name + "_")):
                        keys.append(item.relative_to(game).as_posix())
        if mesh not in keys:
            raise FileNotFoundError(mesh)
        index = (game / f"models/jk3/{name}.q3anims").read_text().strip().strip('"')
        if not re.fullmatch(r"models/jk3/anims/[\w]+/clips", index):
            raise ValueError(index)
        if (installed / index).exists():
            if (game / index).exists() and (game / index).read_bytes() != (installed / index).read_bytes():
                raise ValueError(f"Conflicting animation library {index}")
        elif (game / index).exists():
            directory = (game / index).parent
            for clip in directory.iterdir():
                key = clip.relative_to(game).as_posix()
                if clip.is_file() and key not in keys:
                    keys.append(key)
        else:
            require_file(installed / index)
    if failures:
        raise RuntimeError(failures)
    keys.extend(campaign_outputs(game, campaign_assets(base, run, "duelists"), previous))
    if len(set(key.casefold() for key in keys)) != len(keys):
        raise ValueError("Duplicate duelist output")
    for key in keys:
        dest = installed / key
        if dest.resolve() != dest or (dest.exists() and key not in previous):
            raise FileExistsError(dest)
    promote_scene(game, installed, keys, previous, receipt)
    publish_campaign(base, run, "academy_reborn", "yavin1-published.json")
    print("Academy duelist skins", len(jobs), "published files", len(keys))


def publish_followup_cast(base, run, ceremony=False, portraits=False):
    task = "ceremony" if ceremony else "followup"
    prefix = "academy1" if ceremony else "y1b"
    game = PROFILE / "jkx"
    installed = RUNTIME / "jkx"
    receipt = ROOT / ".tmp/jkx" / ("academy1-cast.json" if ceremony else "yavin-followup-cast.json")
    if portraits:
        task, prefix = "portraits", "portrait"
        receipt = receipt.with_name("portraits-cast.json")
    previous = json.loads(receipt.read_text()) if receipt.exists() else {}
    for key, digest in previous.items():
        if sha256((installed / key).read_bytes()).hexdigest() != digest:
            raise ValueError(f"Changed cast asset {key}")
    plan, = campaign_assets(base, run, task + "-plan")
    commands = []
    expected = []
    for job in read_jobs(game / plan, {"skeletal-skin", "skeletal-clip"}):
        clip = job[0] == "skeletal-clip"
        name = job[3 if clip else 4]
        key = f"models/jk3/{name}." + ("md5anim" if clip else "md5mesh")
        expected.append(key)
        if key not in previous and not (game / key).exists():
            command = CONVERT + [job[0], str(base), *job[1:]]
            if clip and job[2] == "models/players/_humanoid/_humanoid.gla":
                command.append("anatomical")
            commands.append(command)
    for i in range(0, len(commands), 6):
        run(f"academy-{task}-{i}", [arg for cmd in commands[i:i+6] for arg in cmd] + ["+quit"])
    for key in expected:
        require_file((installed if key in previous else game) / key)
    # Native cast declarations emit their own retail-relative sound dependencies.
    keys = list(campaign_outputs(game, campaign_assets(base, run, task), previous))
    for folder, pattern in (("models/jk3", f"{prefix}_*"), ("materials/jk3", f"{prefix}_*"),
                            ("textures/jk3", f"{prefix}_*"), ("def", f"jk3_sight_{prefix}_*.def")):
        for path in (game / folder).glob(pattern):
            if ceremony and folder.startswith(("materials", "textures")) and not path.name.startswith(
                    ("academy1_master", "academy1_trainer", "academy1_jedi2")):
                continue
            for item in (path.rglob("*") if path.is_dir() else [path]):
                if item.is_file():
                    keys.append(item.relative_to(game).as_posix())
    for pointer in (game / "models/jk3").glob(f"{prefix}_*.q3anims"):
        index = pointer.read_text().strip().strip('"')
        if not re.fullmatch(r"models/jk3/anims/[\w]+/clips", index):
            raise ValueError(index)
        for clip in (game / index).parent.iterdir():
            key = clip.relative_to(game).as_posix()
            if (installed / key).exists():
                if clip.read_bytes() != (installed / key).read_bytes():
                    raise ValueError(f"Conflicting animation {key}")
            elif key not in keys:
                keys.append(key)
    for key in keys:
        if (game / key).resolve() != game / key or ((installed / key).exists() and key not in previous):
            raise FileExistsError(key)
    promote_scene(game, installed, keys, previous, receipt)
    print("Published", task, "cast", len(previous), "files")


def publish_cast(base, run, *, students_only=False):
    """Build the cinematic cast independently of interactive NPC dispatch."""
    game = PROFILE / "jkx"
    installed = RUNTIME / "jkx"
    receipt = ROOT / ".tmp/jkx" / ("yavin-students.json" if students_only else "yavin-cast.json")
    previous = json.loads(receipt.read_text()) if receipt.exists() else {}
    for key, digest in previous.items():
        if sha256((installed / key).read_bytes()).hexdigest() != digest:
            raise ValueError(f"Changed cast asset {key}")
    assets = installed if previous else game
    task = "students" if students_only else "cast"
    plan, = campaign_assets(base, run, task + "-plan")
    steplog = []
    props = set()
    for command in read_jobs(game / plan, {"skeletal-skin", "skeletal-clip"}):
        clip = command[0] == "skeletal-clip"
        name = command[3 if clip else 4]
        prop = not clip and command[2] == "*default"
        if prop:
            props.add(name)
        key = f"models/jk3/{name}." + ("md5anim" if clip else "md5mesh")
        if not (assets / key).exists():
            if previous and not prop:
                raise ValueError(f"Incomplete published cinematic asset set {key}")
            steplog.append(CONVERT + [command[0], str(base), *command[1:]])
    for i in range(0, len(steplog), 6):
        run(f"academy-cast-{i}", [arg for cmd in steplog[i:i+6] for arg in cmd] + ["+quit"])
    definition, = campaign_assets(base, run, task)
    if previous:
        if definition not in previous:
            raise ValueError(f"Unowned cast declaration {definition}")
    keys = [definition]
    for folder, pattern in (("models/jk3", "cin_*"), ("materials/jk3", "cin_*"),
                            ("textures/jk3", "cin_*"), ("def", "jk3_sight_cin_*.def")):
        for path in (game / folder).glob(pattern):
            if ("cin_student_" in path.name) != students_only:
                continue
            for item in (path.rglob("*") if path.is_dir() else [path]):
                if previous and not path.name.startswith(tuple(props)):
                    continue
                if item.is_file():
                    keys.append(item.relative_to(game).as_posix())
    if len({k.casefold() for k in keys}) != len(keys):
        raise ValueError("Cast name collision")
    for key in keys:
        require_file(game / key)
        if (game / key).resolve() != game / key or ((installed / key).exists() and key not in previous) or (installed / key).is_symlink():
            raise FileExistsError(key)
    # Retire only the previous generic display hilt recorded and verified above.
    retired = [key for key in previous if not students_only and
               (key == "models/jk3/cin_hilt.md5mesh" or
                key == "materials/jk3/cin_hilt_skin_0.mtr" or
                key.startswith("textures/jk3/cin_hilt_skin_0/"))]
    for key in retired:
        path = installed / key
        if path.resolve() != path or not path.is_relative_to(installed) or not path.is_file():
            raise ValueError(f"Invalid previous hilt asset {key}")
        del previous[key]
    promote_scene(game, installed, keys, previous, receipt)
    for key in retired:
        (installed / key).unlink()
    print("Cinematic cast", task, len(steplog), "conversion jobs,", len(keys), "files")


def publish_character_voice(base, run, speaker="rosh"):
    """Use the same profile keys consumed by jkxNPC::BindVoiceProfile."""
    receipt = ROOT / f".tmp/jkx/{speaker}-voice.json"
    game = PROFILE / "jkx"
    previous = json.loads(receipt.read_text()) if receipt.exists() else {}
    if previous:
        for key, digest in previous.items():
            path = RUNTIME / "jkx" / key
            if (not path.is_relative_to(RUNTIME / "jkx") or path.resolve() != path
                    or sha256(path.read_bytes()).hexdigest() != digest):
                raise ValueError(f"Changed voice asset {key}")
        # ICARUS numbers samples in traversal order. Rebuild the alternate
        # declarations from both current scripts even when every old file exists.
        # Older step banks can lack surface groups or the animation sound bank.
        # Actor voice declarations also carry the current animation cue bindings.
        # Regenerate the declarations and convert only previously absent samples.
    keys = (campaign_assets(base, run, "footsteps") if speaker == "footsteps"
            else campaign_assets(base, run, "voice", speaker))
    keys.remove("jobs/voice.txt")
    commands = []
    receipts = {}
    for _, path, stem in read_jobs(game / "jobs/voice.txt", {"sound"}):
        key = f"sound/jk3/{stem}.wav"
        if key in previous or installed_wave(key, receipts):
            continue
        keys.append(key)
        commands.append(CONVERT + ["sound", str(base), path, stem])
    for key in keys:
        installed = RUNTIME / "jkx" / key
        path = game / key
        if (installed.exists() and key not in previous) or installed.resolve() != installed or path.resolve() != path or (
                key.endswith(".wav") and path.exists()):
            raise FileExistsError(key)
    backups = {}
    try:
        for i in range(0, len(commands), 12):
            run(f"{speaker}-voice-{i}", [arg for cmd in commands[i:i+12] for arg in cmd] + ["+quit"])
        for key in keys:
            require_file(game / key)
            if key in previous:
                path = RUNTIME / "jkx" / key
                data = path.read_bytes()
                if sha256(data).hexdigest() != previous[key]:
                    raise FileExistsError(path)
                backups[path] = data
        try:
            promote_scene(game, RUNTIME / "jkx", keys, previous, receipt)
        except BaseException:
            for path, data in backups.items():
                if not path.exists():
                    path.write_bytes(data)
            raise
    finally:
        for key in keys:
            (game / key).unlink(missing_ok=True)


def publish_movies(base, run):
    """Use native RoQ validation and the Academy cl_cin.cpp crawl timings."""
    from shared_music import crawl_sample, validate_crawl
    receipt = ROOT / ".tmp/jkx/jk3-movies.json"
    if receipt.resolve() != receipt:
        raise ValueError(receipt)
    previous = json.loads(receipt.read_text()) if receipt.exists() else {}
    music = crawl_sample("jk3")
    shader = "sound/jk3_opening.sndshd"
    names = ("jk0101_sw", "ja01", "ja02", "ja03")
    game = RUNTIME / "jkx"
    scratch = PROFILE / "jkx"
    for key, digest in previous.items():
        path = game / key
        if not path.is_relative_to(game) or path.resolve() != path or sha256(path.read_bytes()).hexdigest() != digest:
            raise FileExistsError(path)
    names = [name for name in names if f"video/jk3/{name}.roq" not in previous]
    if not names and music in previous and shader in previous:
        validate_crawl(game, "jk3")
        return
    # Older receipts covered the opening declarations and RoQs alone.
    # Rebuild the native binding without touching other titles' music.
    if music not in previous and (game / music).exists():
        raise FileExistsError(game / music)
    keys = [f"video/jk3/{name}.roq" for name in names]
    command = []
    for name in names:
        command += CONVERT + ["roq", str(base), f"video/{name}.roq", name]
    if command:
        run("academy-videos", command + ["+quit"])
    keys.extend(campaign_assets(base, run, "movies"))
    if shader not in keys or (music not in keys and music not in previous):
        raise ValueError("Missing native Academy crawl outputs")
    validate_crawl(scratch, "jk3", sample_root=game if music not in keys else None)
    backups = {}
    for key in keys:
        require_file(scratch / key)
        dest = game / key
        if dest.resolve() != dest:
            raise FileExistsError(dest)
        if dest.exists():
            data = dest.read_bytes()
            if sha256(data).hexdigest() != previous.get(key):
                raise FileExistsError(dest)
            backups[dest] = data
    try:
        promote_scene(scratch, game, keys, previous, receipt)
    except BaseException:
        for path, data in backups.items():
            if not path.exists():
                path.write_bytes(data)
        raise


def read_jobs(path, allowed):
    jobs = []
    for line in path.read_text(encoding="ascii").splitlines():
        fields = line.split()
        if (not fields or fields[0] not in allowed or len(fields) not in (
                {"voice": (2,), "sound": (3,), "skeletal-clip": (6,), "skeletal-skin": (5, 6)}[fields[0]])
                or any(not re.fullmatch(r"[a-zA-Z0-9_./|*-]+", arg) or ".." in arg for arg in fields)):
            raise ValueError(f"Invalid converter job {line}")
        jobs.append(fields)
    path.unlink()
    return jobs


def campaign_assets(base, run, task, *options, title="jk3"):
    game = "Outcast" if title == "jk2" else "Academy"
    command = ["+jkxQ3Convert", "--title", title, "campaign-assets", str(base), task, *options, "+quit"]
    return native_campaign_batch(run, game.lower() + "-" + task, command,
                                 f"jkxQ3Convert: {game} campaign export complete {task}")


def native_campaign_batch(run, label, command, completion):
    return collect_campaign_batch(PROFILE / "jkx", run, label, command, completion)


def publish_equipment(base, run, title):
    """Use the native asset commands for campaign-specific equipment."""
    installed = RUNTIME / "jkx"
    game = PROFILE / "jkx"
    receipt = ROOT / ".tmp/jkx" / f"{title}-equipment.json"
    if receipt.resolve() != receipt:
        raise ValueError(receipt)
    if receipt.exists():
        previous = json.loads(receipt.read_text(encoding="utf-8"))
        for key, digest in previous.items():
            path = installed / key
            if (not path.is_relative_to(installed) or path.resolve() != path
                    or sha256(path.read_bytes()).hexdigest() != digest):
                raise ValueError(f"Changed equipment media {path}")
        if title == "jk2" or any(key.startswith("sound/jk3/weapons/force/") for key in previous):
            return
    if title == "jk3":
        publish_campaign(base, run, "equipment", receipt.name)
        return
    convert = ["+jkxQ3Convert", "--title", title, "--namespace", title]
    stem = "outcast_seeker"
    command = (convert + ["md3-model", str(base), "models/players/remote/lower.md3", stem]
               + convert + ["sound", str(base), "sound/chars/seeker/misc/hiss.wav", stem])
    keys = [f"sound/jk2/{stem}.wav", f"models/jk2/{stem}.lwo"]
    for key in keys:
        if (game / key).exists() or (installed / key).exists():
            raise FileExistsError(key)
    run(f"{title}-equipment", command + ["+quit"])
    for directory in ("textures/jk2", "materials/jk2"):
        for entry in (game / directory).glob(stem + "*"):
            paths = entry.rglob("*") if entry.is_dir() else [entry]
            keys.extend(path.relative_to(game).as_posix() for path in paths if path.is_file())
    for key in keys:
        if (game / key).resolve() != game / key or (installed / key).resolve() != installed / key or (installed / key).exists():
            raise FileExistsError(key)
        require_file(game / key)
    promote_scene(game, installed, keys, {}, receipt)


def publish_movement(base, run, title, *, refresh=False):
    """Keep a single conversion receipt across campaign maps and MP arenas."""
    receipt = ROOT / ".tmp/jkx" / f"{title}-movement.json"
    installed = RUNTIME / "jkx"
    game = PROFILE / "jkx"
    if receipt.resolve() != receipt:
        raise ValueError(receipt)
    previous = json.loads(receipt.read_text(encoding="utf-8")) if receipt.exists() else {}
    if previous:
        for key, digest in previous.items():
            dest = installed / key
            if (not dest.is_relative_to(installed) or dest.resolve() != dest
                    or sha256(dest.read_bytes()).hexdigest() != digest):
                raise FileExistsError(dest)
        if not refresh and not any(key.startswith(f"sound/{title}/movement/") for key in
                                   sound_samples(installed / f"sound/{title}_movement.sndshd", title)):
            return

    keys = export_movement_media(game, run, base, title)
    backups = {}
    try:
        shared = set()
        for sample in set(sound_samples(game / f"sound/{title}_movement.sndshd", title)):
            if sample in keys:
                continue
            dest = installed / sample
            if dest.resolve() != dest or not dest.is_file() or dest.stat().st_size <= 44:
                raise ValueError(f"Missing movement sample {sample}")
        for key in keys:
            dest = installed / key
            if dest.resolve() != dest:
                raise FileExistsError(dest)
            if dest.exists():
                data = dest.read_bytes()
                if key not in previous and key.endswith(".wav") and data == (game / key).read_bytes():
                    shared.add(key)
                    continue
                if sha256(data).hexdigest() != previous.get(key):
                    raise FileExistsError(dest)
                backups[dest] = data
        try:
            promote_scene(game, installed, [key for key in keys if key not in shared], previous, receipt)
        except BaseException:
            for dest, data in backups.items():
                if not dest.exists():
                    dest.write_bytes(data)
            raise
    finally:
        # Only the just-completed native batch can occupy these scratch paths.
        for key in keys:
            (game / key).unlink(missing_ok=True)


def publish_score(base, run):
    """Stage the native score bundle once for both Yavin maps."""
    installed = RUNTIME / "jkx"
    receipt = ROOT / ".tmp/jkx/yavin-score.json"
    if receipt.exists():
        previous = json.loads(receipt.read_text(encoding="utf-8"))
        for key, digest in previous.items():
            path = installed / key
            if not path.resolve().is_relative_to(installed) or sha256(path.read_bytes()).hexdigest() != digest:
                raise ValueError(f"Changed Yavin score file {path}")
        return
    game = PROFILE / "jkx"
    keys = ["def/yavin_score.def", "sound/yavin_score.sndshd"]
    directory = "sound/jk3/music"
    for root in (game, installed):
        if any((root / key).exists() for key in keys):
            raise FileExistsError(f"Unowned Yavin score files under {root}")
    existing = set((game / directory).rglob("*.wav"))
    run("yavin-score", ["+jkxQ3Convert", "--title", "jk3", "jk3-score", str(base)])
    keys.extend(sorted(path.relative_to(game).as_posix() for path in (game / directory).rglob("*.wav")
                       if path not in existing))
    if len(keys) != 11:
        raise ValueError("Expected two loops, six transitions and the death cue")
    for key in keys:
        require_file(game / key)
        if (installed / key).exists():
            raise FileExistsError(key)
    promote_scene(game, installed, keys, {}, receipt)


def publish_thermal(base, run):
    """Refresh the shared thermal definition without exporting weapon media."""
    key = "def/player_thermal.def"
    source = PROFILE / "jkx" / key
    target = RUNTIME / "jkx" / key
    receipt = ROOT / ".tmp/jkx/jk2-thermal.json"
    for path in (source, source.with_suffix(".def.pending"), receipt.with_suffix(".pending")):
        if path.resolve() != path or path.exists():
            raise FileExistsError(path)
    if target.resolve() != target or receipt.resolve() != receipt:
        raise ValueError("Unexpected thermal staging path")
    # The pre-H9 native declaration (163f1a4f8^) predates digest receipts.
    legacy = "8192467c351dfd1b06b975a30b69757e18a3016260db311814296bd8912c0d9f"
    previous = json.loads(receipt.read_text(encoding="utf-8")) if receipt.exists() else {key: legacy}
    original = target.read_bytes() if target.exists() else None
    if original is not None and sha256(original).hexdigest() != previous.get(key):
        raise FileExistsError(target)
    try:
        run("outcast-thermal", ["+jkxQ3Convert", "jk2-player-thermal", str(base), "--definition-only"])
        data = source.read_bytes()
        if b"entityDef thermal_shockwave\n" not in data or b'"size2_1"' not in data:
            raise ValueError("Incomplete native thermal shockwave declaration")
        if (target.read_bytes() if target.exists() else None) != original:
            raise FileExistsError(target)
        try:
            promote_scene(PROFILE / "jkx", RUNTIME / "jkx", [key], previous, receipt)
        except BaseException:
            if original is not None and not target.exists():
                target.write_bytes(original)
            raise
    finally:
        source.unlink(missing_ok=True)
        receipt.with_suffix(".pending").unlink(missing_ok=True)


def publish_hit_feedback(base, run, title, task="hit-feedback"):
    """Refresh one native presentation sheet and only its imported images."""
    game = PROFILE / "jkx"
    installed = RUNTIME / "jkx"
    receipt = ROOT / ".tmp/jkx" / f"{title}-{task}.json"
    previous = json.loads(receipt.read_text(encoding="utf-8")) if receipt.exists() else {}
    sheet = f"materials/{title}/{task.replace('-', '_')}.mtr"
    extension = "jpg" if title == "jk3" else "tga"
    images = ["textures/jkx/gfx/misc/borgeyeflare.jpg",
              f"textures/{title}/classic/dmgshader_shields.{extension}",
              f"textures/{title}/classic/dmgshader_shieldsandhealth.{extension}"]
    if task == "body-effects":
        images = ["textures/jkx/gfx/effects/p_shield.jpg", "textures/jkx/gfx/misc/lightning3.jpg"]
        if title == "jk3":
            images.extend(["textures/jkx/gfx/effects/whiteglow.jpg", "textures/jk3/classic/caustic1.tga"])
        else:
            images.extend(("textures/jkx/gfx/effects/mp_weapon_holo2.jpg",
                           "textures/jkx/gfx/effects/whiteflare.jpg", "textures/jkx/gfx/mp/forceshell.jpg"))
    for key in [sheet, *images]:
        source = game / key
        dest = installed / key
        if source.exists() or source.resolve() != source or dest.resolve() != dest:
            raise FileExistsError(key)
    original = (installed / sheet).read_bytes() if (installed / sheet).exists() else None
    try:
        log = run(f"{title}-{task}",
                  ["+jkxQ3Convert", "--title", title, task, str(base), "+quit"])
        if f"jkxQ3Convert: {task.replace('-', ' ')} complete" not in log:
            raise RuntimeError(f"{task} conversion failed")
        generated = (game / sheet).read_bytes()
        if list(dict.fromkeys(re.findall(r"^map (textures/\S+)", generated.decode(), re.M))) != images:
            raise ValueError(f"Unexpected dependencies in {sheet}")
        if original is not None and original != generated and sha256(original).hexdigest() != previous.get(sheet):
            raise FileExistsError(installed / sheet)
        keys = [sheet]
        for key in images:
            dest = installed / key
            source = game / key
            if dest.exists():
                if source.exists() and source.read_bytes() != dest.read_bytes():
                    raise FileExistsError(dest)
            elif source.is_file():
                keys.append(key)
            else:
                raise FileNotFoundError(source)
        promote_scene(game, installed, keys, previous, receipt)
    except BaseException:
        if original is not None and not (installed / sheet).exists():
            (installed / sheet).write_bytes(original)
        raise
    finally:
        for key in [sheet, *images]:
            (game / key).unlink(missing_ok=True)


def publish_campaign(base, run, task, filename, *, title="jk3"):
    receipt = ROOT / ".tmp/jkx" / filename
    previous = json.loads(receipt.read_text()) if receipt.exists() else {}
    if task == "jk2-hud-holdables":
        keys = native_campaign_batch(run, "outcast-hud-holdables", ["+jkxQ3Convert", task, str(base)],
                                     "jkxQ3Convert: Outcast holdable export complete")
    elif task == "jk2-arsenal-data":
        keys = native_campaign_batch(run, "outcast-arsenal", ["+jkxQ3Convert", task, str(base), "--batch"],
                                     "jkxQ3Convert: Outcast arsenal export complete")
        if keys != ["def/jk2_arsenal_data.def"]:
            raise ValueError(f"Unexpected Outcast arsenal outputs: {keys}")
    else:
        keys = campaign_assets(base, run, task, title=title)
        if title == "jk3":
            keys = list(campaign_outputs(PROFILE / "jkx", keys, previous))
    for key in keys:
        dest = RUNTIME / "jkx" / key
        if dest.resolve() != dest or (dest.exists() and sha256(dest.read_bytes()).hexdigest() != previous.get(key)):
            raise FileExistsError(dest)
    promote_scene(PROFILE / "jkx", RUNTIME / "jkx", keys, previous, receipt)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--academy", "--retail-base", type=Path, required=True, help="GameData/base")
    parser.add_argument("--title", choices=("jk2", "jk3"), default="jk3", help="Retail source title for shared asset steps")
    parser.add_argument("step", choices=("footsteps", "hud-layout", "body-effects", "hit-feedback", "thermal", "disintegration", "concussion-beam", "saber-menu", "movement-media", "equipment", "water", "duelist-profiles", "capture-bindings", "sight-grid", "vegetation", "score", "selection", "ceremony-cast", "followup-cast", "duelists", "sabers", "weapon-views", "arsenal", "refresh-characters", "character-refresh", "character-voices", "player-bindings", "character-bindings", "characters", "hud", "hud-holdables", "moves", "cast", "refresh-students", "environment", "companion-clips", "voice", "publish-companion", "companion", "movies", "presentation", "dependencies", "refresh", "refresh-cast", "refresh-script", "scene", "actors", "compile", "grid", "restore-grid", "inventory", "scripts", "publish"))
    parser.add_argument("--map", choices=SCENES, default="yavin1")
    parser.add_argument("--bounces", type=int, choices=(1, 2), default=2,
                        help="Lighting bounces for grid or refresh. Use 1 for map iteration, 2 for final lighting.")
    args = parser.parse_args()
    if args.map == "academy1" and args.step not in ("refresh", "refresh-script", "scene", "compile", "grid", "restore-grid", "ceremony-cast", "inventory", "publish"):
        parser.error("unsupported academy1 operation")
    base = args.academy.resolve(strict=True)
    if args.step == "thermal" and args.title != "jk2":
        parser.error("thermal requires --title jk2")
    if args.title != "jk3" and args.step not in ("movement-media", "equipment", "arsenal", "hud-holdables", "disintegration", "thermal", "hit-feedback", "body-effects"):
        parser.error(f"--title jk2 does not support {args.step}")
    members = source_members(base) if args.title == "jk3" and args.step not in ("movement-media", "equipment", "hit-feedback", "body-effects") else {}
    maps = PROFILE / "jkx/maps/jk3"
    if not PROFILE.is_dir():
        raise FileNotFoundError(PROFILE)

    def run(label, command):
        (PROFILE / f"{label}-process.log").unlink(missing_ok=True)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, args.q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label, command, 1800, visible=args.step != "footsteps",
                         cinematics=args.step in ("grid", "restore-grid"),
                         render_api="vulkan" if args.step in (
                             "footsteps",
                             "duelists", "duelist-profiles", "capture-bindings", "player-bindings",
                             "character-refresh", "sabers", "refresh-script", "hit-feedback", "body-effects",
                         ) or label in (
                                                          "academy-saber-menu", "academy-moves", "academy-vegetation", "academy-arsenal", "outcast-arsenal",
                                                          "outcast-thermal", "outcast-disintegration", "academy-disintegration", "academy-concussion-beam",
                                                          "jk2-movement", "jk3-movement", "jk2-equipment", "academy-equipment",
                                                          "academy-hud-holdables", "outcast-hud-holdables") else "gl")
        print(label, PROFILE / "jkx/logs" / f"{label}.log", flush=True)
        if re.search(r"extra commands were ignored|\*{3,}\s+leaked|(?:FATAL )?ERROR:|WARNING: .*jkxQ3Convert:", log, re.I):
            raise RuntimeError(f"Check {label} diagnostics")
        return log

    if args.step in ("refresh", "publish"):
        guard_academy_map(args, members, base)
    if args.step == "footsteps":
        publish_character_voice(base, run, "footsteps")
        return
    if args.step in ("hit-feedback", "body-effects"):
        publish_hit_feedback(base, run, args.title, args.step)
        return
    if args.step == "thermal":
        publish_thermal(base, run)
        return
    if args.step in ("equipment", "weapon-views", "arsenal"):
        publish_equipment(base, run, args.title)
        if args.step == "equipment":
            return
    if args.step == "movement-media":
        publish_movement(base, run, args.title, refresh=True)
        return
    if args.step == "water":
        refresh_water(args.map, base, run)
        return
    if args.step == "vegetation":
        publish_campaign(base, run, "vegetation", "yavin-vegetation.json")
        return
    if args.step in ("score", "refresh", "publish") and args.map in ("yavin1", "yavin1b"):
        publish_score(base, run)
        if args.step == "score":
            return
    if args.step in ("sabers", "actors", "characters", "refresh-characters"):
        publish_sabers(base, run)
        publish_campaign(base, run, "saber-menu", "jk3-saber-menu.json")
        if args.step == "sabers":
            return
    if args.step == "weapon-views":
        game = PROFILE / "jkx"
        receipt = ROOT / ".tmp/jkx/jk3-force-media.json"
        sounds = ("rage", "protect", "protecthit", "absorb", "absorbhit", "drain", "drained", "see")
        keys = [f"sound/jk3/force_{name}.wav" for name in sounds]
        if receipt.exists():
            previous = json.loads(receipt.read_text())
            for key in keys:
                if sha256((RUNTIME / "jkx" / key).read_bytes()).hexdigest() != previous.get(key):
                    raise ValueError(f"Changed Academy Force sample {key}")
        else:
            command = []
            for name in sounds:
                command += CONVERT + ["sound", str(base), f"sound/weapons/force/{name}.mp3", f"force_{name}"]
            run("academy-force-media", command + ["+quit"])
            for key in keys:
                require_file(game / key)
                if (RUNTIME / "jkx" / key).exists():
                    raise FileExistsError(key)
            promote_scene(game, RUNTIME / "jkx", keys, {}, receipt)
        receipt = ROOT / ".tmp/jkx/jk3-punch.json"
        keys = ["textures/jk3/melee/steam.jpg", "effects/jk3/melee.fx", "sound/jk3_melee.sndshd",
                "materials/jk3/melee.mtr", *(f"sound/jk3/weapons/melee/punch{i}.wav" for i in range(1, 5))]
        if receipt.exists():
            previous = publish_arena_sound_file(RUNTIME / "jkx", receipt, "jk3", "melee")
            for key in keys:
                if sha256((RUNTIME / "jkx" / key).read_bytes()).hexdigest() != previous.get(key):
                    raise ValueError(f"Changed Academy melee asset {key}")
        else:
            run("academy-punch", ["+jkxQ3Convert", "--title", "jk3", "jk3-punch", str(base), "+quit"])
            for key in keys:
                require_file(game / key)
                if (RUNTIME / "jkx" / key).exists():
                    raise FileExistsError(key)
            promote_scene(game, RUNTIME / "jkx", keys, {}, receipt)
        receipt = ROOT / ".tmp/jkx/jk3-specialist-effects.json"
        if receipt.exists():
            for key, digest in json.loads(receipt.read_text()).items():
                if sha256((RUNTIME / "jkx" / key).read_bytes()).hexdigest() != digest:
                    raise ValueError(f"Changed Academy specialist effect {key}")
        else:
            command = ["+jkxQ3Convert", "--title", "jk3", "jk3-gas-cloud", str(base)]
            keys = ["textures/jk3/noghri_cloud.jpg"]
            for sound in ("fire", "impact"):
                stem = "academy_noghri_" + sound
                command += CONVERT + ["sound", str(base), f"sound/weapons/noghri/{sound}.mp3", stem]
                keys.append(f"sound/jk3/{stem}.wav")
            run("academy-specialist-effects", command + ["+quit"])
            for key in keys:
                if (game / key).resolve() != game / key or (RUNTIME / "jkx" / key).exists():
                    raise FileExistsError(key)
                require_file(game / key)
            promote_scene(game, RUNTIME / "jkx", keys, {}, receipt)
        receipt = ROOT / ".tmp/jkx/jk3-specialist-media.json"
        if receipt.exists():
            for key, digest in json.loads(receipt.read_text()).items():
                if sha256((RUNTIME / "jkx" / key).read_bytes()).hexdigest() != digest:
                    raise ValueError(f"Changed Academy specialist media {key}")
        else:
            command = []
            keys = []
            stems = ("tusken_staff", "noghri_stick")
            for name in stems:
                stem = "academy_" + name
                command += CONVERT + ["skeletal-skin", str(base), f"models/weapons2/{name}/{name}_w.glm",
                                      "*default", "-", stem, "contact-tag"]
                keys.extend([f"def/{stem}.def", f"models/jk3/{stem}.md5mesh"])
            sounds = [f"tusken_staff/stickhit{index}.mp3" for index in range(1, 5)]
            sounds += ["tusken_rifle/fire_gun.wav", "tusken_rifle/hit_body.mp3", "tusken_rifle/hit_surface.mp3"]
            for sound in sounds:
                stem = "academy_" + Path(sound).stem
                command += CONVERT + ["sound", str(base), "sound/weapons/" + sound, stem]
                keys.append(f"sound/jk3/{stem}.wav")
            run("academy-specialist-media", command + ["+quit"])
            for name in stems:
                for directory in ("textures/jk3", "materials/jk3"):
                    for entry in (game / directory).glob("academy_" + name + "*"):
                        paths = entry.rglob("*") if entry.is_dir() else [entry]
                        keys.extend(path.relative_to(game).as_posix() for path in paths if path.is_file())
            for key in keys:
                if (game / key).resolve() != game / key or (RUNTIME / "jkx" / key).exists():
                    raise FileExistsError(key)
                require_file(game / key)
            promote_scene(game, RUNTIME / "jkx", keys, {}, receipt)
        receipt = ROOT / ".tmp/jkx/jk3-seeker-media.json"
        if receipt.exists():
            for key, digest in json.loads(receipt.read_text()).items():
                if sha256((RUNTIME / "jkx" / key).read_bytes()).hexdigest() != digest:
                    raise ValueError(f"Changed Academy seeker media {key}")
        else:
            stem = "academy_seeker"
            run("academy-seeker-media", CONVERT + ["md3-model", str(base), "models/players/remote_sp/lower.md3", stem]
                + CONVERT + ["sound", str(base), "sound/chars/seeker/misc/hiss.wav", stem] + ["+quit"])
            keys = [f"sound/jk3/{stem}.wav", f"models/jk3/{stem}.lwo"]
            for directory in ("textures/jk3", "materials/jk3"):
                for entry in (game / directory).glob(stem + "*"):
                    paths = entry.rglob("*") if entry.is_dir() else [entry]
                    keys.extend(path.relative_to(game).as_posix() for path in paths if path.is_file())
            for key in keys:
                if (game / key).resolve() != game / key or (RUNTIME / "jkx" / key).exists():
                    raise FileExistsError(key)
                require_file(game / key)
            promote_scene(game, RUNTIME / "jkx", keys, {}, receipt)
        receipt = ROOT / ".tmp/jkx/jk3-concussion-media.json"
        if receipt.exists():
            previous = json.loads(receipt.read_text())
            for key, digest in previous.items():
                if sha256((RUNTIME / "jkx" / key).read_bytes()).hexdigest() != digest:
                    raise ValueError(f"Changed Academy media {key}")
        else:
            stem = "academy_concussion"
            command = CONVERT + ["skeletal-skin", str(base), "models/weapons2/concussion/c_rifle_w.glm",
                                 "*default", "-", stem]
            keys = []
            for sound in ("fire", "alt_fire", "select", "explosion"):
                command += CONVERT + ["sound", str(base), f"sound/weapons/concussion/{sound}.mp3", stem + "_" + sound]
                keys.append(f"sound/jk3/{stem}_{sound}.wav")
            run("academy-concussion-media", command + ["+quit"])
            for directory in ("models/jk3", "textures/jk3", "materials/jk3"):
                for entry in (game / directory).glob(stem + "*"):
                    paths = entry.rglob("*") if entry.is_dir() else [entry]
                    keys.extend(path.relative_to(game).as_posix() for path in paths if path.is_file())
            if f"models/jk3/{stem}.md5mesh" not in keys or len(set(k.casefold() for k in keys)) != len(keys):
                raise ValueError("Missing or duplicate concussion assets")
            for key in keys:
                if (game / key).resolve() != game / key or (RUNTIME / "jkx" / key).exists():
                    raise FileExistsError(key)
                require_file(game / key)
            promote_scene(game, RUNTIME / "jkx", keys, {}, receipt)
        publish_campaign(base, run, "concussion-beam", "jk3-concussion-beam.json")
        for name in ("blaster_pistol", "concussion"):
            receipt = ROOT / ".tmp/jkx" / f"jk3-view-{name}.json"
            previous = json.loads(receipt.read_text()) if receipt.exists() else {}
            if previous and all((RUNTIME / "jkx" / key).is_file()
                                and sha256((RUNTIME / "jkx" / key).read_bytes()).hexdigest() == digest
                                for key, digest in previous.items()):
                continue
            log = run("academy-view-" + name, CONVERT + ["weapon-view", str(base), name, "+quit"])
            keys = re.findall(r"^jkxQ3Convert: weapon view output ([\w./-]+)\s*$", log, re.M)
            if not keys or len(set(k.casefold() for k in keys)) != len(keys):
                raise ValueError(f"Incomplete or duplicate view assets for {name}")
            for key in keys:
                if ((game / key).resolve() != game / key or (RUNTIME / "jkx" / key).exists()
                        or not (game / key).resolve().is_relative_to(game)):
                    raise FileExistsError(key)
                require_file(game / key)
            promote_scene(game, RUNTIME / "jkx", keys, {}, receipt)
        return
    if args.step == "arsenal":
        task = "jk2-arsenal-data" if args.title == "jk2" else "arsenal"
        publish_campaign(base, run, task, f"{args.title}-arsenal.json")
        return
    if args.step == "capture-bindings":
        # Reuse the installed humanoid library. Each declaration stays under
        # its original receipt and no scene or navigation outputs are rebuilt.
        for task, receipt in (("duelists", "yavin-duelists.json"),
                              ("academy_reborn", "yavin1-published.json"),
                              ("rosh_penin", "rosh-published.json"),
                              ("followup", "yavin-followup-cast.json")):
            publish_campaign(base, run, task, receipt)
        return
    if args.step == "duelist-profiles":
        publish_duelist_profiles(base, run)
        return
    if args.step == "movies":
        publish_movies(base, run)
        return
    if args.step in ("selection", "presentation"):
        publish_followup_cast(base, run, portraits=True)
        publish_campaign(base, run, "selection", "jk3-selection.json")
        if args.step == "selection":
            return
    if args.step == "disintegration":
        publish_campaign(base, run, "disintegration", "disintegration.json", title=args.title)
        return
    if args.step == "concussion-beam":
        publish_campaign(base, run, "concussion-beam", "jk3-concussion-beam.json")
        return
    if args.step == "saber-menu":
        publish_campaign(base, run, "saber-menu", "jk3-saber-menu.json")
        return
    if args.step in ("moves", "hud", "presentation"):
        # The eight preview cues alias the normal Academy animation samples.
        # Keep their existing receipt as the sole owner of the decoded audio.
        samples = ["player/roll1", "weapons/force/jump", *(f"weapons/saber/saberhup{i}" for i in range(1, 7))]
        paths = [RUNTIME / f"jkx/sound/jk3/{name}.wav" for name in samples]
        if not all(path.is_file() for path in paths):
            publish_character_voice(base, run, "footsteps")
        for path in paths:
            require_file(path)
        publish_campaign(base, run, "moves", "jk3-moves.json")
        if args.step == "moves":
            return
    if args.step in ("hud-layout", "hud", "presentation", "hud-holdables"):
        from stage_jk2_bots import publish_arena_text
        publish_arena_text(args.title, base, args.q4.resolve(strict=True), RUNTIME, PROFILE,
                           ROOT / ".tmp/jkx/runtime-cache", refresh=args.step == "hud-layout")
        if args.step != "hud-layout":
            task = "jk2-hud-holdables" if args.title == "jk2" else "hud-holdables"
            publish_campaign(base, run, task, f"{args.title}-hud-holdables.json")
        if args.step == "hud-holdables":
            return
        from academy_hud import publish as publish_hud
        publish_hud(base, run, PROFILE, RUNTIME, ROOT / ".tmp/jkx/jk3-hud.json", promote_scene)
        if args.step == "presentation":
            publish_campaign(base, run, "presentation", "jk3-presentation.json")
        return
    if args.step == "dependencies":
        if args.map != "yavin1":
            parser.error("Only yavin1 has a publication receipt")
        publish_dependencies()
        return
    if args.step == "refresh-cast":
        if args.map != "yavin1b":
            parser.error("cinematic role refresh is qualified for Yavin1b only")
        refresh_script(args.map, members, base, run, cast=True)
        return
    if args.step == "refresh-script":
        refresh_script(args.map, members, base, run)
        if args.map == "yavin1b":
            publish_character_voice(base, run, "jaden_fmle")
        return
    if args.step == "refresh":
        refresh_scene(args)
        if args.map in ("yavin1", "yavin1b"):
            publish_campaign(base, run, "vegetation", "yavin-vegetation.json")
        if args.map in ("yavin1", "yavin1b") and (RUNTIME / "jkx/maps/jk3/yavin1b.script").exists():
            publish_character_voice(base, run, "jaden_fmle")
        return
    if args.step == "scripts":
        report = inventory(args.map, members, maps)
        native_programs(args.map, maps, report)
        if args.map == "yavin1":
            write_map_script(maps / "yavin1.script", link_opening_script(base, run, maps, report))
        return
    if args.step == "publish":
        publish_movement(base, run, "jk3")
        if args.map != "yavin1":
            publish_followup(PROFILE / "jkx", stem=args.map)
        else:
            publish(PROFILE / "jkx")
        if args.map in ("yavin1", "yavin1b"):
            publish_campaign(base, run, "vegetation", "yavin-vegetation.json")
        if args.map in ("yavin1", "yavin1b") and (RUNTIME / "jkx/maps/jk3/yavin1b.script").exists():
            publish_character_voice(base, run, "jaden_fmle")
        return
    if args.step == "refresh-students":
        if args.map != "yavin1":
            raise ValueError("Student cast belongs to yavin1")
        refresh_students(base, run)
        return
    if args.step == "ceremony-cast":
        publish_followup_cast(base, run, ceremony=True)
        return
    if args.step == "followup-cast":
        publish_followup_cast(base, run)
        return
    if args.step == "cast":
        publish_cast(base, run)
        if args.map == "yavin1":
            publish_cast(base, run, students_only=True)
        return
    if args.step == "environment":
        publish_campaign(base, run, "environment", "yavin-env.json")
        return
    if args.step == "voice":
        publish_character_voice(base, run)
        return
    if args.step in ("companion-clips", "publish-companion"):
        game = PROFILE / "jkx"
        clip = "models/jk3/yavin1b_cin_46.md5anim"
        receipt = ROOT / ".tmp/jkx/rosh-published.json"
        previous = json.loads(receipt.read_text()) if receipt.exists() else {}
        definition = "def/jk3_rosh_penin.def"
        if args.step == "companion-clips":
            if sha256((RUNTIME / "jkx" / definition).read_bytes()).hexdigest() != previous.get(definition):
                raise FileExistsError(definition)
        elif previous:
            raise FileExistsError(receipt)
        # NPC_stats.cpp sets default humanoid movement to 90 and 300 units/s.
        # Keep script pose clips stationary and bake translation into Q4 gait aliases only.
        bank = "models/players/_humanoid_yavin1b/_humanoid_yavin1b.gla"
        standard = "models/players/_humanoid/_humanoid.gla"
        clips = [(bank, "yavin1b_cin_46", "BOTH_CIN_46", 0), (standard, "rosh_penin_walk", "BOTH_WALK1", 90),
                 (standard, "rosh_penin_run", "BOTH_RUN1", 300),
                 (standard, "rosh_penin_pull", "BOTH_FORCEPULL", 0)]
        mesh = Path("models/jk3/rosh_penin.md5mesh")
        mesh_path = (game if (game / mesh).exists() else RUNTIME / "jkx") / mesh

        def hierarchy(path):
            return re.findall(r'^"([^"]+)" (-?\d+) ', path.read_text(), re.M)

        commands = []
        fresh = []
        for skeleton, stem, name, speed in clips:
            key = f"models/jk3/{stem}.md5anim"
            installed = RUNTIME / "jkx" / key
            if installed.exists():
                if sha256(installed.read_bytes()).hexdigest() != previous.get(key) or hierarchy(installed) != hierarchy(mesh_path):
                    raise FileExistsError(key)
                continue
            fresh.append(key)
            commands += CONVERT + ["skeletal-clip", str(base), "models/players/rosh_penin/model.glm",
                                   skeleton, stem, name, str(speed), "anatomical"]
        if commands:
            run("rosh-cin", commands + ["+quit"])
        for key in fresh:
            require_file(game / key)
            if not hierarchy(game / key) or hierarchy(game / key) != hierarchy(mesh_path):
                raise ValueError(f"Converted hierarchy mismatch {key}")
        campaign_assets(base, run, "rosh_penin")
        if args.step == "companion-clips":
            promote_scene(game, RUNTIME / "jkx", [*fresh, definition], previous, receipt)
            return
        keys = [definition, clip, "def/jk3_sight_rosh_penin.def"]
        for directory in ("models/jk3", "textures/jk3", "materials/jk3"):
            for stem in ("rosh_penin", "academy_pistol"):
                for entry in (game / directory).glob(stem + "*"):
                    paths = entry.rglob("*") if entry.is_dir() else [entry]
                    keys.extend(path.relative_to(game).as_posix() for path in paths if path.is_file())
        receipt = ROOT / ".tmp/jkx/rosh-published.json"
        if receipt.exists() or len({k.casefold() for k in keys}) != len(keys):
            raise FileExistsError(receipt)
        for key in keys:
            require_file(game / key)
            if (game / key).resolve() != game / key or (RUNTIME / "jkx" / key).exists():
                raise FileExistsError(key)
        promote_scene(game, RUNTIME / "jkx", keys, {}, receipt)
        print("Published companion", len(keys))
        return
    if args.step == "companion":
        directory = "models/players/rosh_penin"
        run("rosh", CONVERT + ["skeletal-skin", str(base), f"{directory}/model.glm",
                               "models/players/_humanoid/_humanoid.gla", f"{directory}/model_default.skin",
                               "rosh_penin", "actor-fill"])
        run("academy-pistol", CONVERT + ["skeletal-skin", str(base),
                                         "models/weapons2/blaster_pistol/blaster_pistol_w.glm",
                                         "*default", "-", "academy_pistol"])
        return
    if args.step in ("character-voices", "character-refresh", "characters", "refresh-characters",
                     "player-bindings", "character-bindings", "actors"):
        publish_character_voice(base, run, "footsteps")
    if args.step == "character-voices":
        for speaker in ("jaden_male", "jaden_fmle"):
            publish_character_voice(base, run, speaker)
        return
    if args.step == "character-refresh":
        receipt = ROOT / ".tmp/jkx/jaden.json"
        previous = json.loads(receipt.read_text())
        keys = []
        for model in ("jedi_tf", "jedi_hm", "jedi_hf", "jedi_kdm", "jedi_rm", "jedi_zf"):
            keys.extend(campaign_assets(base, run, "character", model))
        for key in keys:
            dest = RUNTIME / "jkx" / key
            if dest.resolve() != dest or sha256(dest.read_bytes()).hexdigest() != previous.get(key):
                raise FileExistsError(dest)
        promote_scene(PROFILE / "jkx", RUNTIME / "jkx", keys, previous, receipt)
        return
    if args.step == "duelists":
        publish_duelists(base, run)
        return
    if args.step in ("actors", "character-bindings"):
        publish_duelists(base, run, gaits_only=True)
    if args.step in ("character-bindings", "player-bindings"):
        # Refresh only generated declarations. Maps and baked products have other owners.
        for task, filename in (
            ("jaden", "yavin1-published.json"), ("cast", "yavin-cast.json"),
            ("rosh_penin", "rosh-published.json"), ("academy_reborn", "yavin1-published.json"),
        ):
            if args.step == "player-bindings" and task != "jaden":
                continue
            receipt = ROOT / ".tmp/jkx" / filename
            previous = json.loads(receipt.read_text())
            keys = campaign_assets(base, run, task)
            for key in keys:
                dest = RUNTIME / "jkx" / key
                if dest.resolve() != dest or sha256(dest.read_bytes()).hexdigest() != previous.get(key):
                    raise FileExistsError(dest)
            promote_scene(PROFILE / "jkx", RUNTIME / "jkx", keys, previous, receipt)
        return
    if args.step in ("characters", "refresh-characters"):
        if args.step == "refresh-characters":
            refresh_characters(base, run)
        else:
            publish_characters(base, run)
        return
    if args.step == "actors":
        for model, actor in (("jedi_hm", "jaden"), ("reborn", "academy_reborn")):
            directory = f"models/players/{model}"
            run(actor, CONVERT + ["skeletal-skin", str(base), f"{directory}/model.glm",
                                  "models/players/_humanoid/_humanoid.gla", f"{directory}/model_default.skin",
                                  actor, "actor-fill"])
            require_file(PROFILE / f"jkx/models/jk3/{actor}.q3anims")
            campaign_assets(base, run, actor)
        return

    stem = args.map
    if args.step in ("scene", "sight-grid"):
        src = ROOT / ".tmp/jkx" / f"{stem}.bsp"
        src.write_bytes(read_member(members[f"maps/{stem}.bsp"]))
        if args.step == "sight-grid" and stem != "yavin1b":
            parser.error("Standalone sight grid staging requires --map yavin1b")
        if stem == "yavin1b":
            key = f"maps/jk3/{stem}.sightgrid"
            target = RUNTIME / "jkx" / key
            if args.step == "sight-grid":
                receipt = ROOT / f".tmp/jkx/{stem}-published.json"
                previous = json.loads(receipt.read_text(encoding="utf-8"))
                if target.resolve() != target:
                    raise ValueError(target)
                if target.exists():
                    if sha256(target.read_bytes()).hexdigest() != previous.get(key):
                        raise FileExistsError(target)
                    return
            run(f"{stem}-sight-grid", CONVERT + ["sight-grid", str(src), stem, "+quit"])
            require_file(PROFILE / "jkx" / key)
            if args.step == "sight-grid":
                promote_scene(PROFILE / "jkx", RUNTIME / "jkx", [key], previous, receipt)
                return
        run(f"{stem}-scene", CONVERT + ["scene", str(src), "0", stem, str(base), *SCENE_OPTIONS])
        require_file(maps / f"{stem}.map")
        require_file(maps / f"{stem}.script")
        native_programs(stem, maps, inventory(stem, members, maps))
        campaign_assets(base, run, "captions", stem)
        if stem == "yavin1":
            digest = sha256((PROFILE / "jkx" / SCRIPT_KEY).read_bytes()).hexdigest()
            PENDING.write_text(json.dumps({SCRIPT_KEY: digest}), encoding="utf-8")
    elif args.step == "compile":
        log = run(f"{stem}-compile", ["+dmap", "savePath", "shadowOpt", "1", f"jk3/{stem}"])
        if "seconds to create AAS" not in log or (maps / f"{stem}.lin").exists():
            raise RuntimeError(f"Check flood and AAS for {stem}")
        for suffix in ("proc", "cm", "aas32"):
            require_file(maps / f"{stem}.{suffix}")
    elif args.step == "restore-grid":
        receipt = ROOT / ".tmp/jkx" / f"{stem}-published.json"
        previous = json.loads(receipt.read_text(encoding="utf-8"))
        installed = RUNTIME / "jkx"
        game = PROFILE / "jkx"
        prefix = f"maps/jk3/{stem}."
        keys = [prefix + suffix for suffix in ("lightgrid", "lightgridpack")]
        for suffix in ("map", "proc", "cm", "aas32", "script"):
            key = prefix + suffix
            if (game / key).exists() or sha256((installed / key).read_bytes()).hexdigest() != previous[key]:
                raise ValueError(f"Changed or shadowed scene file {key}")
        for key in keys:
            dest = installed / key
            if key not in previous or dest.exists() or dest.resolve() != dest:
                raise FileExistsError(f"Expected missing owned grid {key}")
        print(bake_scene_grid(run, PROFILE, stem, compiled_proc=installed / (prefix + "proc"),
                              map_dir=maps.relative_to(PROFILE), bounces=args.bounces))
        promote_scene(game, installed, keys, previous, receipt)
    elif args.step == "grid":
        print(bake_scene_grid(run, PROFILE, stem, map_dir=maps.relative_to(PROFILE), bounces=args.bounces))
    elif args.step == "inventory":
        report = inventory(stem, members, maps)
        (ROOT / ".tmp/jkx" / f"{stem}.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
        print(stem, len(report["sourceBindings"]), "entities,", len(report["programOpcodes"]), "programs")
        for runner in report["scriptRunners"]:
            if not runner["callbacks"]:
                print("Unbound runner", runner["entity"], runner["target"], runner["script"])


if __name__ == "__main__":
    main()
