"""Convert Academy mission scenes in the existing JKX development profile."""
import argparse
import collections
from hashlib import sha256
import json
import re
import struct
import subprocess
import sys
import zipfile
from pathlib import Path

from convert_kejim_campaign import bake_scene_grid, native_run, require_file

ROOT = Path(__file__).resolve().parents[2]
PROFILE = ROOT / ".tmp/jkx/test-profiles/charge-light"
RUNTIME = ROOT / ".install"
SCENES = ("yavin1", "yavin1b")
CONVERT = ["+jkxQ3Convert", "--title", "jk3", "--namespace", "jk3"]


def source_members(base):
    members = {}
    for pk in sorted(base.glob("assets*.pk3")):
        with zipfile.ZipFile(pk) as archive:
            seen = set()
            for name in archive.namelist():
                key = name.casefold()
                if key.startswith(("maps/yavin1", "scripts/yavin1", "scripts/common/", "strings/", "menu/video/tc_")):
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


def runner_startup(stem, maps, translated):
    """Create nonphysical USE receivers with their authored aliases at map initialization."""
    lines = ["void main() {"]
    for index, entity in enumerate(scene_entities(stem, maps)):
        fields = {key.lower(): value for key, value in entity["pairs"]}
        if fields.get("classname") != "target_scriptrunner" or not fields.get("usescript"):
            continue
        source = fields["usescript"].casefold().removesuffix(".ibi")
        name = stem + "_" + Path(source).name
        if name not in translated:
            continue
        if fields.keys() - {"classname", "usescript", "origin", "targetname", "script_targetname",
                            "count", "delay", "wait"}:
            raise ValueError(f"Unmapped script runner properties on source {index}")
        args = {"name": f"q3_runner_{index}", "q3_source_entity": str(index), "origin": fields["origin"],
                "source_targetname": fields.get("targetname", ""),
                "source_script_targetname": fields.get("script_targetname", ""),
                "function": f"jk3::icarus_{name}", "source_script": f"scripts/{source}.ibi"}
        for key in ("count", "wait", "delay"):
            if key in fields:
                args[key] = fields[key]
        for key, value in args.items():
            if not re.fullmatch(r"[a-zA-Z0-9_.:/ -]*", value):
                raise ValueError(f"Invalid runner value on source {index}")
            lines.append(f'    sys.setSpawnArg( "{key}", "{value}" );')
        lines.append('    sys.spawn( "script_runner" );')
    return "\n".join(lines + ["}", ""])


def inventory(stem, members, maps):
    entities = scene_entities(stem, maps)
    actors = collections.defaultdict(list)
    for index, entity in enumerate(entities):
        actors[dict(entity["pairs"])["classname"]].append(index)
    scripts = {key: script_inventory(read_member(item)) for key, item in members.items()
               if key.startswith("scripts/yavin1/") and key.endswith(".ibi")}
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
    return {"sourceBindings": list(map_dependencies(stem, maps, entities)), "programDependencies": edges,
            "reachableScripts": sorted(reachable), "entities": actors, "unboundScriptsByOpcode": scripts, "unboundReferences": references,
            "missingScripts": sorted(reachable - members.keys()),
            "sharedSignals": {"46": "SIGNAL", "47": "WAITSIGNAL"}}


def bind_actor(game, actor):
    """The animation table uses names, never the Outcast integer animation IDs."""
    index = (game / f"models/jk3/{actor}.q3anims").read_text().strip().strip('"')
    if not index.startswith("models/jk3/anims/") or ".." in index:
        raise ValueError(index)
    clips = dict(re.findall(r'^clip "(\w+)" "([^"]+)"', (game / index).read_text(), re.M))
    aliases = {"ik_pose": "BOTH_STAND1", "idle": "BOTH_STAND1", "walk": "BOTH_WALK1",
               "run": "BOTH_RUN1", "pain": "BOTH_PAIN1", "death": "BOTH_DEATH1"}
    lines = [f"model {actor}_model", "{", f"mesh models/jk3/{actor}.md5mesh"]
    if actor == "academy_reborn":
        lines.append("offset ( 0 0 24 )")
    lines += ["channel torso ( *lower_lumbar *Motion )", "channel legs ( *origin -*lower_lumbar -*Motion )"]
    for alias, name in aliases.items():
        require_file(game / clips[name])
        lines.append(f'anim {alias} "{clips[name]}"')
    lines.append("}")
    if actor == "jaden":
        # scripts/yavin1/player_setup.ibi initializes the three saber skills at one and Force powers at zero.
        lines += ["entityDef player_jaden", "{", '"inherit" "player_kyle_saber"', '"weapon_bits" "4"',
                  '"current_weapon" "2"', '"force_jump_level" "0"', '"saber_throw" "1"', '"saber_offense" "1"',
                  '"saber_defense" "1"', '"force_energy" "100"']
    else:
        lines += ["entityDef academy_reborn", "{", '"inherit" "reborn"', '"force_speed_level" "1"',
                  '"saber_offense" "1"', '"saber_defense" "1"', '"force_jump_level" "1"']
    lines += [f'"model" "{actor}_model"', '"title" "jk3"', '"terrain_foot_placement" "0"',
              '"ik_numLegs" "0"', '"ragdoll" ""', "}", ""]
    path = game / f"def/jk3_{actor}.def"
    with path.open("w", encoding="ascii") as stream:
        stream.write("\n".join(lines))


PUBLICATION = ROOT / ".tmp/jkx/yavin1-published.json"
PENDING = ROOT / ".tmp/jkx/yavin1-pending.json"
SCRIPT_KEY = "maps/jk3/yavin1.script"


def write_map_script(output, unit):
    # A pending conversion and a published map can have different revisions.
    installed = output == RUNTIME / "jkx" / SCRIPT_KEY
    receipt = PUBLICATION if installed else PENDING
    hashes = json.loads(receipt.read_text(encoding="utf-8")) if receipt.exists() else {}
    expected = hashes.get(SCRIPT_KEY)
    separate = ROOT / ".tmp/jkx/yavin1-script.sha256"
    if installed and expected is None and separate.exists():
        expected = separate.read_text(encoding="ascii")
    if output.resolve() != output or output.is_symlink() or (
            output.exists() and sha256(output.read_bytes()).hexdigest() != expected):
        raise FileExistsError(output)
    output.write_bytes(unit)
    hashes[SCRIPT_KEY] = sha256(unit).hexdigest()
    receipt.write_text(json.dumps(hashes, indent=2, sort_keys=True), encoding="utf-8")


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
            if re.match(r"^(?:yavin1[_.]|md3_|jaden[_.]|academy_reborn[_.]|anims$|map_objects$)", key):
                paths.append(path)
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
    return key.startswith(("maps/jk3/yavin1.", "models/jk3/map_objects/", "materials/jk3/md3_",
                           "materials/jk3/yavin1", "textures/jk3/md3_", "textures/jk3/yavin1"))


def model_dependencies(game, meshes, installed=None):
    """Resolve the generated LWO material tags and their image bindings."""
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
    meshes = [installed / key for key in previous if scene_file(key) and key.endswith(".lwo")]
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


def publish_followup(game):
    """Publish Yavin1b geometry separately, retaining Yavin1 ownership of shared dependencies."""
    installed = RUNTIME / "jkx"
    receipt = ROOT / ".tmp/jkx/yavin1b-published.json"
    first = json.loads(PUBLICATION.read_text(encoding="utf-8"))
    maps = game / "maps/jk3"
    for suffix in ("map", "entities.json", "proc", "cm", "aas32", "lightgrid", "lightgridpack"):
        require_file(maps / f"yavin1b.{suffix}")
    if (maps / "yavin1b.lin").exists():
        raise ValueError("Unresolved leak")
    scene = (maps / "yavin1b.map").read_text(encoding="utf-8")
    models = set(re.findall(r'^"model" "(models/jk3/map_objects/[\w./-]+\.lwo)"', scene, re.M))
    keys = {path.relative_to(game).as_posix() for directory in ("maps", "materials", "textures")
            for path in (game / directory / "jk3").rglob("*") if path.is_file()
            and re.match(r"^yavin1b[_.]", path.relative_to(game / directory / "jk3").parts[0])}
    for key in models:
        if ".." in Path(key).parts:
            raise ValueError(key)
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
    if receipt.exists() or len({k.casefold() for k in keys}) != len(keys):
        raise FileExistsError("Check existing Yavin1b ownership")
    promote_scene(game, installed, sorted(keys - first.keys()), {}, receipt)
    print("Yavin1b scene published", len(keys - first.keys()), "new,", len(keys & first.keys()), "shared")


def promote_scene(game, installed, keys, previous, publication=PUBLICATION):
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


def refresh_scene(args):
    """The converter refuses existing VFS outputs. Park verified scene files until publication succeeds."""
    previous = json.loads(PUBLICATION.read_text(encoding="utf-8"))
    installed = RUNTIME / "jkx"
    game = PROFILE / "jkx"
    pending = PROFILE / "yavin1-refresh"
    owned = [key for key in previous if scene_file(key)]
    if not owned or pending.exists():
        raise ValueError(f"Check scene ownership and pending refresh at {pending}")
    for key in owned:
        path = installed / key
        if ".." in Path(key).parts or path.resolve() != path or (game / key).exists():
            raise FileExistsError(path)
        if sha256(path.read_bytes()).hexdigest() != previous[key]:
            raise FileExistsError(f"Edited scene file {path}")
    metadata = [p for p in (game / "source/jk3").glob("*") if p.name.startswith(("md3_", "yavin1_"))]
    metadata += list((game / "reports/jk3").glob("yavin1.*"))
    if any((game / "models/jk3/map_objects").rglob("*.lwo")):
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
        for step in ("scene", "scripts", "compile", "grid"):
            command = [sys.executable, __file__, "--q4", str(args.q4), "--academy", str(args.academy), step]
            if step == "grid":
                command.extend(["--bounces", str(args.bounces)])
            subprocess.run(command, check=True)
        if sha256((game / SCRIPT_KEY).read_bytes()).hexdigest() != json.loads(PENDING.read_text())[SCRIPT_KEY]:
            raise ValueError("Script changed after conversion")
        # A newly recovered or rescaled MD3 can introduce another native mesh.
        for mesh in (game / "models/jk3/map_objects").rglob("*.lwo"):
            key = mesh.relative_to(game).as_posix()
            if key not in previous:
                owned.append(key)
        bindings = model_dependencies(game, (game / key for key in owned if key.endswith(".lwo")))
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


def publish_movies(base, members, run):
    """Use native RoQ validation and the Academy cl_cin.cpp crawl timings."""
    receipt = ROOT / ".tmp/jkx/jk3-movies.json"
    previous = json.loads(receipt.read_text()) if receipt.exists() else {}
    names = ("jk0101_sw", "ja01", "ja02")
    languages = ("english", "french", "german", "spanish")
    keys = [f"video/jk3/{name}.roq" for name in names] + ["sound/jk3/crawl.wav"]
    textures = {lang: f"textures/jk3/crawl/tc_{lang}.tga" for lang in languages}
    keys.extend([*textures.values(), "materials/jk3/opening.mtr", "def/jk3_opening_movies.def", "sound/jk3_opening.sndshd"])
    for key in keys:
        installed = RUNTIME / "jkx" / key
        source = PROFILE / "jkx" / key
        if source.exists() or source.is_symlink():
            raise FileExistsError(source)
        if installed.is_symlink() or (installed.exists() and sha256(installed.read_bytes()).hexdigest() != previous.get(key)):
            raise FileExistsError(installed)
    if previous and all((RUNTIME / "jkx" / key).is_file() for key in keys):
        return
    command = []
    for name in names:
        command += CONVERT + ["roq", str(base), f"video/{name}.roq", name]
    command += CONVERT + ["sound", str(base), "music/cinematic_1.mp3", "crawl", "+quit"]
    log = run("academy-movies", command)
    materials = []
    sounds = ["jk3/crawl_music\n{\nglobal\nsound/jk3/crawl.wav\n}"]
    definitions = []
    outputs = {}
    for name in names:
        path = f"video/jk3/{name}.roq"
        frames, rate, audio = map(int, re.findall(
            rf"-> {re.escape(path)} \(\d+x\d+, (\d+) frames, rate (\d+), (\d+) audio chunks\)", log)[0])
        crawl = name == "jk0101_sw"
        if not frames or not rate or bool(audio) == crawl:
            raise ValueError(f"Unexpected Academy RoQ stream {name}")
        material = f"jkx/jk3/video/{name}"
        video = ("hold " if crawl else "") + path
        materials.append(f"{material}\n{{\n{{\nvideoMap {video}\ncolored\n}}\n}}")
        definitions += [f"entityDef video_jk3_{name}", "{", f'"video_material" "{material}"',
                        f'"video_ms" "{(frames * 1000 + rate - 1) // rate}"', '"has_audio" "1"']
        if crawl:
            definitions.extend(['"duration_ms" "81000"', '"audio" "jk3/crawl_music"', '"crawl" "1"',
                                '"crawl_start_ms" "9000"', '"crawl_fade_ms" "2480"', '"crawl_uv_per_ms" "0.000015"'])
            for lang, texture in textures.items():
                outputs[texture] = read_member(members[f"menu/video/tc_{lang}.tga"])
                definitions.append(f'"crawl_{lang}" "jk3/crawl/{lang}"')
                materials.append(f"jk3/crawl/{lang}\n{{\nnoShadows\nnoOverlays\n{{\nblend blend\nmap {texture}\nclamp\nvertexColor\n}}\n}}")
        else:
            sounds.append(f"{material}\n{{\nglobal\n{path}\n}}")
        definitions.append("}")
    for key, lines in zip(keys[-3:], (materials, definitions, sounds), strict=True):
        outputs[key] = ("\n".join(lines) + "\n").encode("ascii")
    for key, data in outputs.items():
        path = PROFILE / "jkx" / key
        path.parent.mkdir(parents=True, exist_ok=True)
        with path.open("xb") as stream:
            stream.write(data)
    for key in keys:
        require_file(PROFILE / "jkx" / key)
    promote_scene(PROFILE / "jkx", RUNTIME / "jkx", keys, previous, receipt)


def publish_presentation(members):
    fields = {
        "YAVIN1_OBJ1": ("objectives", "objective", "#str_91000001"),
        "YAVIN1_OBJ2": ("objectives", "objective", "#str_91000002"),
        "MISSIONFAILED_ROSH": ("sp_ingame", "failure", "#str_91000003"),
    }
    declarations = [f'"{kind}_{name}" "{key}"' for name, (_, kind, key) in fields.items()]
    outputs = {"def/jk3_presentation.def": "entityDef jk3_presentation\n{\n" + "\n".join(declarations) + "\n}\n"}
    for language in ("english", "french", "german", "spanish"):
        lines = ["{"]
        for name, (table, _, key) in fields.items():
            text = read_member(members[f"strings/{language}/{table}.str"]).decode("cp1252")
            records = re.split(r"(?m)^REFERENCE[ \t]+", text)
            record, = (r for r in records if r.splitlines()[0].strip() == name)
            value, = re.findall(rf'(?m)^LANG_{language.upper()}[ \t]+"(.*)"[ \t]*\r?$', record)
            lines.append(f'"{key}" {json.dumps(value, ensure_ascii=False)}')
        outputs[f"strings/{language}_jk3_objectives.lang"] = "\n".join(lines + ["}", ""])
    receipt = ROOT / ".tmp/jkx/jk3-presentation.json"
    previous = json.loads(receipt.read_text()) if receipt.exists() else {}
    for key in outputs:
        path = RUNTIME / "jkx" / key
        if path.is_symlink() or (path.exists() and sha256(path.read_bytes()).hexdigest() != previous.get(key)):
            raise FileExistsError(path)
    for key, text in outputs.items():
        path = PROFILE / "jkx" / key
        path.parent.mkdir(parents=True, exist_ok=True)
        with path.open("x", encoding="utf-8", newline="\n") as stream:
            stream.write(text)
    promote_scene(PROFILE / "jkx", RUNTIME / "jkx", outputs, previous, receipt)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--academy", type=Path, required=True, help="GameData/base")
    parser.add_argument("step", choices=("movies", "presentation", "dependencies", "refresh", "scene", "actors", "compile", "grid", "inventory", "scripts", "publish"))
    parser.add_argument("--map", choices=SCENES, default="yavin1")
    parser.add_argument("--bounces", type=int, choices=(1, 2), default=2,
                        help="Lighting bounces for grid or refresh. Use 1 for map iteration, 2 for final lighting.")
    args = parser.parse_args()
    base = args.academy.resolve(strict=True)
    members = source_members(base)
    maps = PROFILE / "jkx/maps/jk3"
    if not PROFILE.is_dir():
        raise FileNotFoundError(PROFILE)

    def run(label, command):
        (PROFILE / f"{label}-process.log").unlink(missing_ok=True)
        log = native_run(RUNTIME / "openQ4-client_x64.exe", RUNTIME, args.q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label, command, 1800, visible=True)
        print(label, PROFILE / "jkx/logs" / f"{label}.log", flush=True)
        if re.search(r"\*{3,}\s+leaked|(?:FATAL )?ERROR:|WARNING: .*jkxQ3Convert:", log, re.I):
            raise RuntimeError(f"Check {label} diagnostics")
        return log

    if args.step == "movies":
        publish_movies(base, members, run)
        return
    if args.step == "presentation":
        publish_presentation(members)
        return
    if args.step == "dependencies":
        if args.map != "yavin1":
            parser.error("Only yavin1 has a publication receipt")
        publish_dependencies()
        return
    if args.step == "refresh":
        if args.map != "yavin1":
            parser.error("Only yavin1 has a publication receipt")
        refresh_scene(args)
        return
    if args.step == "scripts":
        report = inventory(args.map, members, maps)
        command = []
        outputs = {}
        for script in sorted(set(report["unboundReferences"]) | {"scripts/yavin1/intro_skip_b.ibi"}):
            stem = args.map + "_" + Path(script).stem
            if not re.fullmatch(r"[a-z0-9_]+", stem) or stem in outputs:
                raise ValueError(f"Ambiguous or invalid script identifier {stem}")
            path = PROFILE / "jkx/script/jk3" / (stem + ".script")
            if path.exists() or path.is_symlink():
                raise FileExistsError(path)
            outputs[stem] = path
            command += CONVERT + ["icarus-translate", str(base), script, stem]
            refs = report["unboundReferences"].get(script)
            if refs and all(field.casefold() == "spawnscript" for _, field in refs):
                command.append("actor-spawn")
        label = f"{args.map}-scripts"
        (PROFILE / f"{label}-process.log").unlink(missing_ok=True)
        log = native_run(RUNTIME / "openQ4-client_x64.exe", RUNTIME, args.q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label, command, 300, visible=True)
        results = [line for line in log.splitlines() if "jkxQ3Convert:" in line and "ICARUS" in line]
        print("\n".join(results))
        translated = {}
        for stem, path in outputs.items():
            if path.exists():
                require_file(path)
                text = path.read_text(encoding="ascii")
                if f"void icarus_{stem}( entity owner )" not in text or "namespace jk3 {" not in text:
                    raise ValueError(stem)
                translated[stem] = text
        audit = {"translated": sorted(translated), "diagnostics": results}
        (ROOT / ".tmp/jkx" / f"{args.map}-scripts.json").write_text(json.dumps(audit, indent=2), encoding="utf-8")
        for stem in translated:
            outputs[stem].unlink()
        if args.map == "yavin1" and (set(outputs) - translated.keys()) - {"yavin1_opening"}:
            raise RuntimeError("Review Academy script capabilities against the source inventory")
        if args.map == "yavin1":
            # Q4 compiles the map unit at world spawn. Only translated source functions belong in it.
            unit = "\n".join([*translated.values(), runner_startup(args.map, maps, translated)]).encode("ascii")
            output = maps / f"{args.map}.script"
            if not (maps / f"{args.map}.map").exists():
                output = RUNTIME / "jkx/maps/jk3" / output.name
            write_map_script(output, unit)
        return
    if args.step == "publish":
        if args.map != "yavin1":
            publish_followup(PROFILE / "jkx")
            return
        publish(PROFILE / "jkx")
        return
    if args.step == "actors":
        for model, actor in (("jedi_hm", "jaden"), ("reborn", "academy_reborn")):
            directory = f"models/players/{model}"
            run(actor, CONVERT + ["skeletal-skin", str(base), f"{directory}/model.glm",
                                  "models/players/_humanoid/_humanoid.gla", f"{directory}/model_default.skin",
                                  actor, "actor-fill"])
            require_file(PROFILE / f"jkx/models/jk3/{actor}.q3anims")
            bind_actor(PROFILE / "jkx", actor)
        return

    stem = args.map
    if args.step == "scene":
        src = ROOT / ".tmp/jkx" / f"{stem}.bsp"
        src.write_bytes(read_member(members[f"maps/{stem}.bsp"]))
        run(f"{stem}-scene", CONVERT + ["scene", str(src), "0", stem, str(base), "trim-lights", "8",
                                        "64", "surface-lights", "group-points", "brush-world"])
        require_file(maps / f"{stem}.map")
    elif args.step == "compile":
        log = run(f"{stem}-compile", ["+dmap", "savePath", "shadowOpt", "1", f"jk3/{stem}"])
        if "seconds to create AAS" not in log or (maps / f"{stem}.lin").exists():
            raise RuntimeError(f"Check flood and AAS for {stem}")
        for suffix in ("proc", "cm", "aas32"):
            require_file(maps / f"{stem}.{suffix}")
    elif args.step == "grid":
        print(bake_scene_grid(run, PROFILE, stem, bounces=args.bounces))
    elif args.step == "inventory":
        report = inventory(stem, members, maps)
        (ROOT / ".tmp/jkx" / f"{stem}.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
        print(stem, len(report["entities"]), len(report["unboundScriptsByOpcode"]))


if __name__ == "__main__":
    main()
