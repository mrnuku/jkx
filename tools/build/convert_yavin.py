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
from shared_images import dependencies as shared_images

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
                if key.startswith(("ui/hud.menu", "maps/yavin1", "scripts/yavin1", "scripts/common/", "strings/", "menu/video/tc_",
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


def native_programs(stem, maps, report):
    """Do not publish partial openings or a script with dangling native callbacks."""
    text = (maps / f"{stem}.script").read_text(encoding="ascii")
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
    required = {"yavin1/opening", "yavin1/player_setup", "yavin1/roshhelp", "yavin1/treefall1", "yavin1/treefall3"}
    if any(path.lower() in required for _, path in missing):
        raise RuntimeError(f"{stem} missing required script runner")
    for path in set(re.findall(r'sys\.jkxRegisterCinematicSkip\( "([^"]+)"', text)):
        if scene.count(f'"source_script" "{path}"') != 1:
            raise ValueError(f"{stem} missing or duplicate skip binding {path}")
    if not callbacks:
        raise ValueError("No native campaign runners")
    print(stem, len(callbacks), "native callbacks")
    return text


# Stable localization slots, independent of script traversal and the archive's record order.
CAPTION_REFS = {
    "yavin1": """01PIL001 01ROP001 01ROP002 01ROP003 01JAK001 01ROP004 01JAK002 01ROP005 01ROP006
                 01JAK003 01ROP007 01JAK004 01PIL002 01LUK001 01PIL003 01LUK002 01PIL004 01LUK003 01PIL005""".split(),
    "yavin1b": """01PIL006 01ROP008 01JAK005 01ROP009 01ROP010 01ROP011 01ROP012 01ROP013 01ROP014
                  01ROP015 01ROP016 01ROP017 01ROP018 01ROP019 01ROP020 01ROP021 01ROP022 01JAK006 01TAA001 01JAK007
                  01KYK001 01JAK008 01KYK002 01ROP023 01LUK004 01JAK009 01ROP024 01KYK003 01LUK005
                  01JAK010 01LUK006 01KYK004 01LUK007 01LUK008 01KYK005 01LUK009 01LUK010 01ROP025
                  01TAA002 01ALO001 01TAA003 09ROP004_Y1 HINT1""".split(),
}
CAPTION_KEYS = {ref: f"#str_{91100000 + i}" for i, ref in enumerate(CAPTION_REFS["yavin1"] + CAPTION_REFS["yavin1b"])}


def caption_table(members, language):
    lines = ["{"]
    for stem, refs in CAPTION_REFS.items():
        text = read_member(members[f"strings/{language}/{stem}.str"]).decode("cp1252")
        records = re.split(r"(?m)^REFERENCE[ \t]+", text)[1:]
        values = {}
        for record in records:
            name = record.split()[0].upper()
            if name in values:
                raise ValueError(f"Duplicate {stem} reference {name}")
            fields = dict(re.findall(r'(?m)^LANG_(\w+)[ \t]+"(.*)"[ \t]*\r?$', record))
            value = fields[language.upper()]
            values[name] = fields["ENGLISH"] if value.lower() == "#same" else value
        if set(values) != set(refs):
            raise ValueError(f"Unexpected {language} {stem} captions: {set(values) ^ set(refs)}")
        for ref in refs:
            # Yavin reuses Academy2's 09ROP004. The German Yavin copy is whitespace.
            if ref == "09ROP004_Y1" and not values[ref].strip():
                original = read_member(members[f"strings/{language}/academy2.str"]).decode("cp1252")
                record, = (r for r in re.split(r"(?m)^REFERENCE[ \t]+", original)[1:] if r.split()[0] == "09ROP004")
                fields = dict(re.findall(r'(?m)^LANG_(\w+)[ \t]+"(.*)"[ \t]*\r?$', record))
                values[ref] = fields[language.upper()]
            if not values[ref].strip():
                raise ValueError(f"Blank {language} {ref}")
            lines.append(f'"{CAPTION_KEYS[ref]}" {json.dumps(values[ref], ensure_ascii=False)}')
    return "\n".join(lines + ["}", ""])


def bind_captions(stem, script):
    declarations = {}
    for shader, sample in re.findall(r"^// ICARUS sample (\S+) (\S+)$", script, re.M):
        ref = sample.upper()
        if ref not in CAPTION_KEYS:
            if re.match(r"^\d\d[A-Z]{3}\d+", ref):
                print("Uncaptioned sample", stem, shader, sample)
            continue
        if not re.fullmatch(rf"sound/jk3/{stem}_cue_\d+", shader) or shader in declarations:
            raise ValueError(f"Invalid caption cue {shader}")
        declarations[shader] = f'lipSync {shader}\n{{\ntext "{CAPTION_KEYS[ref]}"\n}}\n'
    if not declarations:
        raise ValueError(f"No linked voice captions for {stem}")
    path = PROFILE / "jkx/lipsync" / f"jk3_{stem}_captions.lipsync"
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("x", encoding="ascii", newline="\n") as stream:
        stream.writelines(declarations.values())
    print(stem, len(declarations), "caption bindings")


def campaign_audio(game, stem):
    yield f"lipsync/jk3_{stem}_captions.lipsync"
    for pattern in (f"sound/jk3/{stem}_cue_*.wav", f"sound/jk3_{stem}_cue_*.sndshd"):
        for path in game.glob(pattern):
            yield path.relative_to(game).as_posix()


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


def actor_channels(mesh, clips):
    joints = set(re.findall(r'^"([^"]+)" -?\d+ ', mesh.read_text(), re.M))
    if not {"face", "jaw"} <= joints:
        raise ValueError(f"{mesh} lacks the Academy facial hierarchy")
    lines = ["channel torso ( *lower_lumbar *Motion -*face )",
             "channel legs ( *origin -*lower_lumbar -*Motion -*face )", "channel head ( *face )"]
    for pose in ("FACE_TALK1", "FACE_TALK2", "FACE_TALK3", "FACE_TALK4", "FACE_DEAD"):
        path = clips[pose]
        require_file(RUNTIME / "jkx" / path)
        lines.append(f'anim {pose} "{path}"')
    return lines


def bind_actor(game, actor):
    """The animation table uses names, never the Outcast integer animation IDs."""
    binding = Path(f"models/jk3/{actor}.q3anims")
    index = ((game if (game / binding).is_file() else RUNTIME / "jkx") / binding).read_text().strip().strip('"')
    if not index.startswith("models/jk3/anims/") or ".." in index:
        raise ValueError(index)
    def asset(key):
        path = game / key
        if not path.exists():
            path = RUNTIME / "jkx" / key
        require_file(path)
        return path

    clips = dict(re.findall(r'^clip "(\w+)" "([^"]+)"', asset(index).read_text(), re.M))
    aliases = {"ik_pose": "BOTH_STAND1", "idle": "BOTH_STAND1", "walk": "BOTH_WALK1",
               "run": "BOTH_RUN1", "pain": "BOTH_PAIN1", "death": "BOTH_DEATH1"}
    lines = [f"model {actor}_model", "{", f"mesh models/jk3/{actor}.md5mesh"]
    if actor != "jaden":
        lines.append("offset ( 0 0 24 )")
    if actor == "rosh_penin":
        lines += actor_channels(asset(f"models/jk3/{actor}.md5mesh"), clips)
    else:
        lines += ["channel torso ( *lower_lumbar *Motion )", "channel legs ( *origin -*lower_lumbar -*Motion )"]
    for alias, name in aliases.items():
        path = clips[name]
        if actor == "rosh_penin" and alias in ("walk", "run"):
            path = f"models/jk3/rosh_penin_{alias}.md5anim"
        asset(path)
        lines.append(f'anim {alias} "{path}"')
    if actor == "rosh_penin":
        asset(clips["BOTH_ATTACK2"])
        lines += [f'anim ranged_attack "{clips["BOTH_ATTACK2"]}"', "{", "frame 2 ai_attack weapon rhand", "}"]
        lines.append('anim BOTH_CIN_46 "models/jk3/yavin1b_cin_46.md5anim"')
    lines.append("}")
    if actor == "jaden":
        # scripts/yavin1/player_setup.ibi initializes the three saber skills at one and Force powers at zero.
        lines += ["entityDef player_jaden", "{", '"inherit" "player_kyle_saber"', '"weapon_bits" "4"',
                  '"current_weapon" "2"', '"force_jump_level" "0"', '"saber_throw" "1"', '"saber_offense" "1"',
                  '"saber_defense" "1"', '"force_energy" "100"']
    elif actor == "rosh_penin":
        lines += ["model academy_pistol_model", "{", "mesh models/jk3/academy_pistol.md5mesh", "}",
                  "entityDef academy_pistol_held", "{", '"spawnclass" "idAnimatedEntity"',
                  '"model" "academy_pistol_model"', '"weapon_attachment" "1"', '"noclipmodel" "1"',
                  '"remove" "1"', '"joint" "rhang_tag_bone"', '"angles" "0 -90 0"', '"muzzle_attack" "bryar"', "}",
                  "entityDef rosh_penin_noforce", "{", '"inherit" "humanoid_death"', '"spawnclass" "jkxNPC"',
                  '"npc_class" "rebel"', '"voice_profile" "rosh"', '"aim" "1"', '"team" "0"', '"health" "100"',
                  '"force_pull_level" "1"', '"use_aas" "aas32"', '"mins" "-16 -16 0"', '"maxs" "16 16 64"',
                  '"weapon_none" "1"', '"pistol_attachment" "academy_pistol_held"',
                  '"action_rangedAttack" "1"', '"action_rangedAttack_anim" "ranged_attack"',
                  '"action_rangedAttack_overrideLegs" "0"', '"def_attack_bryar" "bryar_player_projectile"',
                  '"snd_footstep" "footstep_boot"']
        lines.extend(f'"dismemberProb{part}" "0"' for part in ("Head", "Arms", "Hands", "Waist", "Legs"))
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
            if re.match(r"^(?:yavin1[_.]|md3_|jaden[_.]|academy_reborn[_.]|anims$|map_objects$)", key):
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
    return key.startswith(("lipsync/jk3_yavin1_captions.lipsync", "sound/jk3/yavin1_cue_", "sound/jk3_yavin1_cue_", "maps/jk3/yavin1.", "models/jk3/map_objects/", "materials/jk3/md3_",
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


def publish_followup(game, refreshing=False):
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
    keys.update(campaign_audio(game, "yavin1b"))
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
        raise FileExistsError("Check existing Yavin1b ownership")
    shared = {}
    if refreshing:
        for key, value in json.loads(receipt.read_text()).items():
            if key.startswith("textures/jkx/"):
                shared[key] = value
    promote_scene(game, installed, sorted(keys - first.keys()), shared, receipt)
    print("Yavin1b scene published", len(keys - first.keys()), "new,", len(keys & first.keys()), "shared")


def promote_scene(game, installed, keys, previous, publication=PUBLICATION):
    keys = list(keys)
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


def refresh_scene(args):
    """The converter refuses existing VFS outputs. Park verified scene files until publication succeeds."""
    followup = args.map == "yavin1b"
    receipt = ROOT / ".tmp/jkx/yavin1b-published.json" if followup else PUBLICATION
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
            command = [sys.executable, __file__, "--q4", str(args.q4), "--academy", str(args.academy), "--map", args.map, step]
            if step == "grid":
                command.extend(["--bounces", str(args.bounces)])
            subprocess.run(command, check=True)
        if followup:
            publish_followup(game, refreshing=True)
        else:
            if sha256((game / SCRIPT_KEY).read_bytes()).hexdigest() != json.loads(PENDING.read_text())[SCRIPT_KEY]:
                raise ValueError("Script changed after conversion")
            # A newly recovered or rescaled MD3 can introduce another native mesh.
            for mesh in (game / "models/jk3/map_objects").rglob("*.lwo"):
                key = mesh.relative_to(game).as_posix()
                if key not in previous:
                    owned.append(key)
            bindings = model_dependencies(game, (game / key for key in owned if key.endswith(".lwo")))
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


def refresh_students(base, members, run):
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
        publish_cast(base, members, run, students_only=True)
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


def publish_cast(base, members, run, *, students_only=False):
    """Build the cinematic cast independently of interactive NPC dispatch."""
    game = PROFILE / "jkx"
    installed = RUNTIME / "jkx"
    receipt = ROOT / ".tmp/jkx" / ("yavin-students.json" if students_only else "yavin-cast.json")
    previous = json.loads(receipt.read_text()) if receipt.exists() else {}
    for key, digest in previous.items():
        if sha256((installed / key).read_bytes()).hexdigest() != digest:
            raise ValueError(f"Changed cast asset {key}")
    assets = installed if previous else game
    npc_text = "\n".join(read_member(source).decode("cp1252", errors="replace")
                         for key, source in members.items() if key.endswith(".npc"))
    roles = {"cin_luke": "luke", "cin_tavion": "tavion_scepter", "cin_alora": "alora", "cin_rebel": "rebel"}
    students = [f"jedi_{race}{n}" for race in ("hf", "hm", "kdm", "rm", "tf", "zf") for n in (1, 2)]
    if students_only:
        roles = {f"cin_student_{n}": role for n, role in enumerate(students, 1)}
    humanoid = "models/players/_humanoid/_humanoid.gla"
    bank = "models/players/_humanoid_yavin1/_humanoid_yavin1.gla"
    steplog = []
    for actor, role in roles.items():
        match = re.search(rf"(?im)^{role}\s*\{{([^}}]+)\}}", npc_text)
        if not match:
            raise ValueError(role)
        directory = "models/players/" + re.search(r"(?im)^\s*playerModel\s+(\w+)", match[1])[1].lower()
        custom = re.search(r"(?im)^\s*customSkin\s+([\w|]+)", match[1])
        skins = custom[1].lower().split("|") if custom else ["model_default"]
        skin = "|".join(f"{directory}/{name}.skin" for name in skins)
        if not (assets / f"models/jk3/{actor}.md5mesh").exists():
            steplog.append(CONVERT + ["skeletal-skin", str(base), directory + "/model.glm", humanoid, skin, actor, "actor-fill"])
    clips = set()
    standard = set()
    programs = ("jedi_stud_leaning", "jedi_stud_sitting1", "jedi_stud_sitting2", "jedi_stud_standing") if students_only else (
        "opening", "intro", "intro2", "intro_skip", "intro_skip_b", "intro2_skip")
    for program in programs:
        for edge in program_edges(read_member(members[f"scripts/yavin1/{program}.ibi"])):
            if re.fullmatch(r"BOTH_CIN_\d+", edge["value"], re.I):
                clips.add(edge["value"].upper())
            elif re.fullmatch(r"BOTH_\w+", edge["value"], re.I):
                standard.add(edge["value"].upper())
    if not (standard or clips):
        raise ValueError("Missing cinematic dependencies")
    meshes = steplog
    steplog = []
    for clip in sorted(clips):
        if not (assets / f"models/jk3/cin_{clip.lower()}.md5anim").exists():
            steplog.append(CONVERT + ["skeletal-clip", str(base), "models/players/rosh_penin/model.glm",
                                       bank, "cin_" + clip.lower(), clip, "anatomical"])
    if previous and (steplog or meshes):
        raise ValueError("Incomplete published cinematic asset set")
    # Academy selects g_saber single_1 until the player customizes their hilt.
    props = {"cin_datapad": "models/items/datapad.glm",
             "cin_hilt_single_1": "models/weapons2/saber_1/saber_1.glm",
             "cin_scepter": "models/weapons2/sith_scepter/sith_scepter_w.glm"}
    if not students_only:
        saber = read_member(members["ext_data/sabers/single_1.sab"]).decode("cp1252")
        match = re.search(r'(?im)^\s*saberModel\s+"([^"]+)"', saber)
        if not match or match[1].lower() != props["cin_hilt_single_1"]:
            raise ValueError("Unexpected Academy default player hilt")
        for name, source in props.items():
            if not (assets / f"models/jk3/{name}.md5mesh").exists():
                meshes.append(CONVERT + ["skeletal-skin", str(base), source, "*default", "-", name])
    steplog.extend(meshes)
    for i in range(0, len(steplog), 6):
        run(f"academy-cast-{i}", [arg for cmd in steplog[i:i+6] for arg in cmd] + ["+quit"])
    models = {k: k for k in roles}
    if students_only:
        lines = ["entityDef cin_student", "{", f'"spawn_variants" "{len(students)}"', "}"]
    else:
        lines = []
        for name in props:
            mesh = f"models/jk3/{name}.md5mesh"
            require_file((installed if (installed / mesh).exists() else game) / mesh)
            binding = "cin_hilt" if name == "cin_hilt_single_1" else name
            lines += [f"model {binding}_model", "{", "mesh " + mesh, "}"]
        lines += ["entityDef cin_tavion_scepter", "{", '"inherit" "cinematic_hand_prop"',
                  '"model" "cin_scepter_model"', '"joint" "lhang_tag_bone"', '"angles" "0 -90 0"', "}"]
        # Cinematic doubles share meshes, not actor state or player gameplay.
        models.update(cin_jaden="jaden", cin_rosh="rosh_penin")
    for role, actor in models.items():
        root = assets if actor in roles else installed
        mesh = f"models/jk3/{actor}.md5mesh"
        require_file(root / mesh)
        index = (root / f"models/jk3/{actor}.q3anims").read_text().strip().strip('"')
        if not index.startswith("models/jk3/anims/") or ".." in index:
            raise ValueError(index)
        library = dict(re.findall(r'^clip "(\w+)" "([^"]+)"', (installed / index).read_text(), re.M))
        lines += [f"model {role}_model", "{", "mesh " + mesh, "offset ( 0 0 24 )"]
        lines += actor_channels(root / mesh, library)
        for alias, name in (("ik_pose", "BOTH_STAND1"), ("idle", "BOTH_STAND1"),
                            ("walk", "BOTH_WALK1"), ("run", "BOTH_RUN1"), ("death", "BOTH_DEATH1")):
            lines.append(f'anim {alias} "{library[name]}"')
        for name in sorted(standard):
            require_file(installed / library[name])
            lines.append(f'anim {name} "{library[name]}"')
        for clip in sorted(clips):
            path = f"models/jk3/cin_{clip.lower()}.md5anim"
            require_file(assets / path)
            lines.append(f'anim {clip} "{path}"')
        lines += ["}", f"entityDef {role}", "{", '"spawnclass" "jkxNPC"', '"title" "jk3"',
                  f'"model" "{role}_model"', '"health" "100"', '"team" "0"', '"cinematic" "1"', '"actor_fill_material" "1"',
                  '"passive" "1"', '"ignore_enemies" "1"', '"behavior" "bs_cinematic"', '"neverDormant" "1"', '"weapon_none" "1"',
                  '"mins" "-16 -16 0"', '"maxs" "16 16 64"', '"ik_numLegs" "0"',
                  '"cinematic_hand_props" "1"', '"cinematic_datapad_model" "cin_datapad_model"', '"cinematic_hand_left_joint" "lhang_tag_bone"',
                  '"cinematic_hand_left_offset" "0 0 0"', '"cinematic_hand_left_angles" "0 -90 0"', "}"]
        if role == "cin_tavion":
            lines.insert(-1, '"def_attach_scepter" "cin_tavion_scepter"')
    definition = "def/jk3_students.def" if students_only else "def/jk3_intro.def"
    (game / definition).write_bytes(("\n".join(lines) + "\n").encode("ascii"))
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
    print("Cinematic cast", len(models), "models,", len(clips), "level clips,", len(keys), "files")


def publish_rosh_voice(base, members, run):
    """Use the same profile keys consumed by jkxNPC::BindVoiceProfile."""
    receipt = ROOT / ".tmp/jkx/rosh-voice.json"
    game = PROFILE / "jkx"
    if receipt.exists():
        for key, digest in json.loads(receipt.read_text()).items():
            if sha256((RUNTIME / "jkx" / key).read_bytes()).hexdigest() != digest:
                raise ValueError(f"Changed voice asset {key}")
        return
    groups = collections.defaultdict(list)
    for path in sorted(members):
        if not path.startswith("sound/chars/rosh/misc/") or not path.endswith(".mp3"):
            continue
        name = Path(path).stem
        cue = name if name.startswith("pain") else name.rstrip("0123456789")
        cue = {"jchase": "chase", "jlost": "lost", "jdetected": "battle"}.get(cue, cue)
        groups[cue].append((path, "rosh_" + name))
    if not {"death", "anger", "pain100", "ffwarn", "combat"} <= groups.keys():
        raise ValueError("Incomplete Rosh voice profile")
    definitions = ["entityDef voice_rosh", "{"]
    sounds = []
    commands = []
    keys = []
    for cue, samples in sorted(groups.items()):
        shader = "jk3/npc/rosh/" + cue
        definitions.append(f'"{cue}" "{shader}"')
        sounds += [shader, "{", "minDistance 80", "maxDistance 1200"]
        for path, stem in samples:
            key = f"sound/jk3/{stem}.wav"
            keys.append(key)
            sounds.append(key)
            commands.append(CONVERT + ["sound", str(base), path, stem])
        sounds.append("}")
    outputs = {"def/jk3_rosh_voice.def": definitions + ["}"], "sound/jk3_rosh.sndshd": sounds}
    keys.extend(outputs)
    for key in keys:
        for root in (game, RUNTIME / "jkx"):
            path = root / key
            if path.exists() or path.resolve() != path:
                raise FileExistsError(path)
    try:
        for i in range(0, len(commands), 12):
            run(f"rosh-voice-{i}", [arg for cmd in commands[i:i+12] for arg in cmd] + ["+quit"])
        for key, lines in outputs.items():
            (game / key).write_bytes(("\n".join(lines) + "\n").encode("ascii"))
        for key in keys:
            require_file(game / key)
        promote_scene(game, RUNTIME / "jkx", keys, {}, receipt)
    finally:
        for key in keys:
            (game / key).unlink(missing_ok=True)


def publish_movies(base, members, run):
    """Use native RoQ validation and the Academy cl_cin.cpp crawl timings."""
    from shared_music import DESTINATION, MEMBER, PCM, share, recipe
    from convert_kejim_campaign import retail_member
    receipt = ROOT / ".tmp/jkx/jk3-movies.json"
    previous = json.loads(receipt.read_text()) if receipt.exists() else {}
    names = ("jk0101_sw", "ja01", "ja02")
    languages = ("english", "french", "german", "spanish")
    game = RUNTIME / "jkx"
    shared = game / DESTINATION
    music = "sound/jk3/crawl.wav"
    original = retail_member(base, MEMBER, 16 * 1024 * 1024)
    matching = sha256(original).hexdigest() == recipe("jk3")["source"]
    if shared.exists() and matching and sha256(shared.read_bytes()).hexdigest() != PCM:
        raise FileExistsError(shared)
    if not matching:
        print(f"Academy {MEMBER} differs from shared input, retaining local audio")
    keys = [f"video/jk3/{name}.roq" for name in names] + [music]
    textures = {lang: f"textures/jk3/crawl/tc_{lang}.tga" for lang in languages}
    keys.extend([*textures.values(), "materials/jk3/opening.mtr", "def/jk3_opening_movies.def", "sound/jk3_opening.sndshd"])
    for key in keys:
        installed = RUNTIME / "jkx" / key
        source = PROFILE / "jkx" / key
        if source.exists() or source.is_symlink():
            raise FileExistsError(source)
        if installed.is_symlink() or (installed.exists() and sha256(installed.read_bytes()).hexdigest() != previous.get(key)):
            raise FileExistsError(installed)
    if previous and matching and music not in previous and shared.exists() and all(
            (game / key).is_file() for key in keys if key != music):
        if DESTINATION in (game / "sound/jk3_opening.sndshd").read_text():
            return
    if previous and matching and all((game / key).is_file() for key in keys):
        share(game, "jk3", original, receipt)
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
    share(game, "jk3", original, receipt)


def publish_presentation(members):
    fields = {
        "YAVIN1_OBJ1": ("objectives", "objective", "#str_91000001"),
        "YAVIN1_OBJ2": ("objectives", "objective", "#str_91000002"),
        "MISSIONFAILED_ROSH": ("sp_ingame", "failure", "#str_91000003"),
    }
    declarations = [f'"{kind}_{name}" "{key}"' for name, (_, kind, key) in fields.items()]
    outputs = {"def/jk3_presentation.def": "entityDef jk3_presentation\n{\n" + "\n".join(declarations) + "\n}\n"}
    for language in ("english", "french", "german", "spanish"):
        outputs[f"strings/{language}_jk3_captions.lang"] = caption_table(members, language)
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


def campaign_assets(base, run, task, *options):
    """Promote only a completed native batch to the existing converter profile."""
    game = PROFILE / "jkx"
    batch = game / "q3campaign"
    if batch.resolve() != batch or (batch.exists() and any(p.is_file() or p.is_symlink() for p in batch.rglob("*"))):
        raise FileExistsError(batch)
    command = ["+jkxQ3Convert", "--title", "jk3", "campaign-assets", str(base), task, *options, "+quit"]
    log = run("academy-" + task, command)
    keys = re.findall(r"jkxQ3Convert: campaign output ([\w./-]+)", log)
    if f"jkxQ3Convert: Academy campaign export complete {task}" not in log or not keys:
        raise ValueError(f"Incomplete native campaign export {task}")
    if len(set(k.casefold() for k in keys)) != len(keys):
        raise ValueError("Duplicate campaign assets")
    for key in keys:
        if not (batch / key).resolve().is_relative_to(batch) or (game / key).resolve() != game / key:
            raise ValueError(key)
        require_file(batch / key)
        if (game / key).exists():
            raise FileExistsError(game / key)
    for key in keys:
        (game / key).parent.mkdir(parents=True, exist_ok=True)
        (batch / key).rename(game / key)
    return keys


def publish_campaign(base, run, task, filename):
    receipt = ROOT / ".tmp/jkx" / filename
    previous = json.loads(receipt.read_text()) if receipt.exists() else {}
    keys = campaign_assets(base, run, task)
    for key in keys:
        dest = RUNTIME / "jkx" / key
        if dest.resolve() != dest or (dest.exists() and sha256(dest.read_bytes()).hexdigest() != previous.get(key)):
            raise FileExistsError(dest)
    promote_scene(PROFILE / "jkx", RUNTIME / "jkx", keys, previous, receipt)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--academy", type=Path, required=True, help="GameData/base")
    parser.add_argument("step", choices=("hud", "cast", "refresh-students", "environment", "companion-clips", "voice", "publish-companion", "companion", "movies", "presentation", "dependencies", "refresh", "scene", "actors", "compile", "grid", "restore-grid", "inventory", "scripts", "publish"))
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
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label, command, 1800, visible=True,
                         cinematics=args.step in ("grid", "restore-grid"))
        print(label, PROFILE / "jkx/logs" / f"{label}.log", flush=True)
        if re.search(r"\*{3,}\s+leaked|(?:FATAL )?ERROR:|WARNING: .*jkxQ3Convert:", log, re.I):
            raise RuntimeError(f"Check {label} diagnostics")
        return log

    if args.step == "movies":
        publish_movies(base, members, run)
        return
    if args.step in ("hud", "presentation"):
        from academy_hud import publish
        publish(base, members, run, read_member, PROFILE, RUNTIME, ROOT / ".tmp/jkx/jk3-hud.json", promote_scene)
        if args.step == "presentation":
            publish_presentation(members)
        return
    if args.step == "dependencies":
        if args.map != "yavin1":
            parser.error("Only yavin1 has a publication receipt")
        publish_dependencies()
        return
    if args.step == "refresh":
        refresh_scene(args)
        return
    if args.step == "scripts":
        report = inventory(args.map, members, maps)
        command = []
        outputs = {}
        native = native_programs(args.map, maps, report)
        if args.map != "yavin1":
            return
        for script, sources in sorted(report["entityScriptReferences"].items()):
            if all(field.lower() == "usescript" for _, field in sources):
                continue
            stem = args.map + "_" + Path(script).stem
            if not re.fullmatch(r"[a-z0-9_]+", stem) or stem in outputs:
                raise ValueError(f"Ambiguous or invalid script identifier {stem}")
            path = PROFILE / "jkx/script/jk3" / (stem + ".script")
            if path.exists() or path.is_symlink():
                raise FileExistsError(path)
            outputs[stem] = path
            command += CONVERT + ["icarus-translate", str(base), script, stem]
            refs = report["entityScriptReferences"].get(script)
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
        if set(outputs) - translated.keys():
            raise RuntimeError("Review Academy script capabilities against the source inventory")
        output = maps / f"{args.map}.script"
        unit = "\n".join([native, *translated.values(), "void main() {}", ""]).encode("ascii")
        for name in re.findall(r'^"spawn_function" "jk3::(\w+)"', (maps / f"{args.map}.map").read_text(), re.M):
            if unit.count(f"void {name}( entity owner )".encode("ascii")) != 1:
                raise ValueError(f"Unresolved actor callback {name}")
        write_map_script(output, unit)
        return
    if args.step == "publish":
        if args.map != "yavin1":
            publish_followup(PROFILE / "jkx")
            return
        publish(PROFILE / "jkx")
        return
    if args.step == "refresh-students":
        if args.map != "yavin1":
            raise ValueError("Student cast belongs to yavin1")
        refresh_students(base, members, run)
        return
    if args.step == "cast":
        publish_cast(base, members, run)
        if args.map == "yavin1":
            publish_cast(base, members, run, students_only=True)
        return
    if args.step == "environment":
        publish_campaign(base, run, "environment", "yavin-env.json")
        return
    if args.step == "voice":
        publish_rosh_voice(base, members, run)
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
                 (standard, "rosh_penin_run", "BOTH_RUN1", 300)]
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
        bind_actor(game, "rosh_penin")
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
        require_file(maps / f"{stem}.script")
        bind_captions(stem, native_programs(stem, maps, inventory(stem, members, maps)))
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
        print(bake_scene_grid(run, PROFILE, stem, compiled_proc=installed / (prefix + "proc"), bounces=args.bounces))
        promote_scene(game, installed, keys, previous, receipt)
    elif args.step == "grid":
        print(bake_scene_grid(run, PROFILE, stem, bounces=args.bounces))
    elif args.step == "inventory":
        report = inventory(stem, members, maps)
        (ROOT / ".tmp/jkx" / f"{stem}.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
        print(stem, len(report["sourceBindings"]), "entities,", len(report["programOpcodes"]), "programs")
        for runner in report["scriptRunners"]:
            if not runner["callbacks"]:
                print("Unbound runner", runner["entity"], runner["target"], runner["script"])


if __name__ == "__main__":
    main()
