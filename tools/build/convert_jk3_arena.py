"""Build Academy MP scenes with the native converter in the existing isolated profile."""
import argparse
from hashlib import sha256
import json
import subprocess
import sys
import re
from pathlib import Path
from zipfile import ZipFile

from convert_kejim_campaign import bake_scene_grid, native_run, require_file
from convert_yavin import CONVERT, PROFILE, ROOT, RUNTIME, model_dependencies, promote_scene, publish_movement, read_member, runner_media, scene_audio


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


def validate_lifts(source, text):
    """Match CTF1 movers and native target links against the converter's entity inventory."""
    movers = {}
    links = 0
    fields = {entity["id"]: dict(entity["pairs"]) for entity in source["entities"]}
    for index, row in fields.items():
        kind = row.get("classname")
        if kind == "trigger_hurt" and row.get("dmg") == "-1":
            marker = f'"name" "q3_trigger_{index}"'
            block = text.partition(marker)[2].split("\n{", 1)[0]
            if (text.count(marker) != 1 or '"falling_to_death" "1"' not in block
                    or '"dmg" "-1"' not in block):
                raise ValueError(f"Missing fall hazard {index}")
        if kind not in ("func_door", "func_plat"):
            continue
        name = f"q3_{kind[5:]}_{index}"
        native = "world_binary" if kind == "func_plat" else kind
        marker = f'"classname" "{native}"\n"name" "{name}"\n"model" "{name}"'
        if text.count(marker) != 1:
            raise ValueError(f"Missing or duplicate lift {name}")
        block = text.split(marker)[1].split("\n{", 1)[0]
        attrs = dict(re.findall(r'^"([^"]+)" "([^"]*)"', block, re.M))
        flags = int(row.get("spawnflags", 0))
        if (attrs.get("source_classname") != kind
                or int(attrs.get("crusher", 0)) != bool(flags & 4)
                or int(attrs.get("start_open", 0)) != bool(flags & 1)
                or float(attrs["speed"]) != float(row["speed"])):
            raise ValueError(f"Lift settings mismatch on {name}")
        if row.get("targetname"):
            movers.setdefault(row["targetname"].lower(), []).append((index, name))
    for index, row in fields.items():
        if row.get("classname") != "trigger_multiple":
            continue
        for target, name in movers.get(row.get("target", "").lower(), ()):
            marker = f'"name" "q3_trigger_{index}"'
            if text.count(marker) != 1 or f'"target{target}" "{name}"' not in text.split(marker)[1].split("\n{", 1)[0]:
                raise ValueError(f"Trigger {index} does not activate {name}")
            links += 1
    print(f"Validated {sum(map(len, movers.values()))} named movers and {links} trigger connections")


def validate_starts(maps, stem):
    source = json.loads((maps / f"{stem}.entities.json").read_text(encoding="utf-8"))
    roles = {"info_player_deathmatch", "info_player_duel", "info_player_duel1", "info_player_duel2"}
    roles.update(("info_player_start", "info_player_start_red", "info_player_start_blue"))
    teams = {f"team_CTF_{side}{kind}": team for side, team in (("red", "marine"), ("blue", "strogg"))
             for kind in ("player", "spawn")}
    siege = {"info_player_siegeteam1": "marine", "info_player_siegeteam2": "strogg"}
    teams.update(siege)
    roles.update(teams)
    expected = []
    exclusions = {}
    for entity in source["entities"]:
        fields = dict(entity["pairs"])
        if fields.get("classname") in roles:
            exclusions[entity["id"]] = {key for key in ("nobots", "nohumans")
                                        if fields["classname"] not in teams and int(fields.get(key, 0))}
            expected.append((fields["classname"], entity["id"], tuple(map(float, fields["origin"].split()))))
    text = (maps / f"{stem}.map").read_text()
    for team, role in re.findall(r'"classname" "info_player_team"\n"team" "(\w+)"\n"arena_start" "(\w+)"', text):
        if teams.get(role) != team:
            raise ValueError(f"{stem}: {role} assigned to {team}")
    if stem == "siege_korriban":
        groups = {}
        for entity in source["entities"]:
            fields = dict(entity["pairs"])
            if fields.get("classname") in siege:
                groups[entity["id"]] = (int(fields.get("startoff", 0)) != 0, fields.get("targetname", ""))
        disabled = 0
        for index, (inactive, group) in groups.items():
            block = text.split(f'"name" "q3_start_{index}"\n')[-1].split("\n}", 1)[0]
            if ('"startoff" "1"' in block) != inactive or f'"source_targetname" "{group}"' not in block:
                raise ValueError(f"{stem}: invalid spawn group {index}")
            disabled += int(inactive)
        if (len(groups), disabled) != (94, 63):
            raise ValueError(f"{stem}: unexpected Siege starting groups {len(groups)}/{disabled}")
        print(f"Validated {len(groups)} Siege starts, {disabled} initially disabled")
    if stem == "ctf1":
        validate_lifts(source, text)
    if stem.startswith("ctf"):
        for side, kind in (("red", "marine"), ("blue", "strogg")):
            key = f"team_CTF_{side}flag"
            flags = [e for e in source["entities"] if dict(e["pairs"]).get("classname") == key]
            if len(flags) != 1:
                raise ValueError(f"{stem}: expected a single {key}")
            index = flags[0]["id"]
            marker = (f'"classname" "mp_ctf_{kind}_flag"\n"name" "q3_flag_{index}"\n'
                      f'"q3_source_entity" "{index}"\n"arena_item" "{key}"')
            # H3 exports world flags at Raven's 70% frame scale. The suffix
            # is the converter's round-trip decimal representation of a float.
            binding = re.escape(marker) + rf'\n"model" "models/jk3/flags/{side[0]}_flag_(\d+\.\d+)x\.md3"\n'
            match = re.search(binding + r'"skin" ""\n"origin" "([^"]+)"', text)
            expected_point = tuple(map(float, dict(flags[0]["pairs"])["origin"].split()))
            if text.count(marker) != 1 or not match or abs(float(match[1]) - 0.7) > 1e-7:
                raise ValueError(f"{stem}: missing or duplicate {key} or incorrect flag binding")
            point = tuple(map(float, match[2].split()))
            if len(point) != 3 or any(abs(a - b) > 0.001 for a, b in zip(point, expected_point, strict=True)):
                raise ValueError(f"{stem}: {key} moved from {expected_point} to {point}")
    actual = [(role, int(index), tuple(map(float, xyz.split())), flags)
              for role, index, flags, xyz in re.findall(
        r'(?:"classname"|"arena_start") "(info_player_(?:deathmatch|duel[12]?|start(?:_red|_blue)?|siegeteam[12])|team_CTF_\w+)"\n"name" "q3_start_([0-9]+)"\n'
        r'"q3_source_entity" "\2"\n((?:"(?:nobots|nohumans)" "1"\n)*)(?:"startoff" "1"\n)?(?:"source_targetname" "[^"]*"\n)?"origin" "([^"]+)"', text)]
    if not expected or len(actual) != len(expected):
        raise ValueError(f"{stem}: {len(actual)} arena starts for {len(expected)} source starts")
    for (role, index, xyz), (kind, number, point, flags) in zip(expected, actual):
        if set(re.findall(r'"(nobots|nohumans)"', flags)) != exclusions[index]:
            raise ValueError(f"{stem}: start {index} lost its participant restrictions")
        if (role, index) != (kind, number) or len(point) != 3 or len(xyz) != 3 or any(
                abs(a - b) > 0.001 for a, b in zip(xyz, point)):
            raise ValueError(f"{stem}: start {index} {role} at {xyz} became {number} {kind} at {point}")
    print(f"{stem}: validated {len(actual)} source start roles and positions")


def ammo_supply_media(game, stem, text):
    """Validate the scene-owned dispenser output, including its non-map mesh."""
    name = f"jk3_{stem}_ammo_all"
    if f'"def_ammo_all" "{name}"' not in text:
        raise ValueError(f"Missing dispenser binding for {stem}")
    root = f"jk3/{stem}_ammo_all"
    declaration = f"def/{root}.def"
    media = {declaration, f"sound/{root}.sndshd", f"sound/{root}.wav"}
    for key in media:
        require_file(game / key)
    body = (game / declaration).read_text()
    models = re.findall(r'"model" "(models/jk3/[\w./-]+\.lwo)"', body)
    if len(models) != 1 or ".." in models[0].split("/") or f'"snd_acquire" "sound/{root}"' not in body:
        raise ValueError(f"Invalid dispenser media for {stem}")
    return media, models[0]


def chunk_graphs(root, definition, text):
    """Match the native chunk bank, including every numbered graph and map-owned item effect."""
    pairs = re.findall(r'^"(fx_\w+)" "([^"]+)"$', definition, re.M)
    fields = dict(pairs)
    if len(fields) != len(pairs):
        raise ValueError(f"Duplicate effect key in {root}")
    graphs = set()
    for leaf in ("glassbreak", "metalexplode", "sparkexplode", "grateexplode",
                 "ropebreak", "rockbreaklg", "rockbreakmed"):
        key = f"fx_{leaf}"
        count = fields.pop(key + "_choices", "1")
        if not re.fullmatch("[1-8]", count):
            raise ValueError(f"Invalid {key} choices in {root}")
        for index in range(int(count)):
            suffix = f"_{index}" if index else ""
            name = f"effects/{root}_{leaf}{suffix}"
            if fields.pop(key + suffix, None) != name:
                raise ValueError(f"Missing or invalid binding for {name}")
            graphs.add(name)
    if fields:
        raise ValueError(f"Unrecognized effect bindings in {root}: {sorted(fields)}")
    effects = set(re.findall(r'^"fx_(?:death(?:_1)?|respawn)" "([^"]+)"$', text, re.M))
    if any(not re.fullmatch(rf"effects/{root}_[a-z0-9_]+", name) for name in effects):
        raise ValueError(f"Unexpected Siege effect path in {root}")
    if root == "jk3/siege_korriban_chunks":
        returns = {f"effects/{root}_{leaf}" for leaf in ("bluecrystalrespawn", "greencrystalrespawn",
                                                         "redcrystalrespawn", "scepterrespawn", "drainwide_new")}
        if set(re.findall(r'^"fx_respawn" "([^"]+)"$', text, re.M)) != returns:
            raise ValueError("Incomplete Korriban Siege item return effects")
    return graphs, effects


def arena_chunks(game, installed, stem, text):
    """Only publish standalone effects selected by the native map and declaration."""
    root = f"jk3/{stem}_chunks"
    for directory in (game, installed):
        for suffix in (".fx", ".fx.pending"):
            bundle = directory / f"effects/{root}{suffix}"
            if bundle.exists():
                raise FileExistsError(f"Conflicting chunk effect bundle {bundle}")
    declaration = f"def/{root}.def"
    bank = f"sound/{root}.sndshd"
    require_file(game / declaration)
    require_file(game / bank)
    definition = (game / declaration).read_text()
    name = root.replace("/", "_")
    if f'"def_chunks" "{name}"' not in text or not definition.startswith(f"entityDef {name}\n"):
        raise ValueError(f"Incorrect chunk bank for {stem}")
    graphs, effects = chunk_graphs(root, definition, text)
    meshes = set(re.findall(r'^"model_\w+" "(models/jk3/chunks/\w+/\w+\.lwo)"$', definition, re.M))
    samples = set(re.findall(rf'^"snd_\w+" "(sound/{root}_\w+)"$', definition, re.M))
    sounds = (game / bank).read_text().splitlines()
    if len(meshes) != 32 or len(samples) != 17 or any(
            name not in sounds or name + ".wav" not in sounds for name in samples):
        raise ValueError(f"Incomplete chunk model or sound bank for {stem}")
    keys = {declaration, bank, f"materials/{root}.mtr"}
    materials = set()
    for graph in sorted(graphs | effects):
        key = graph + ".fx"
        require_file(game / key)
        body = (game / key).read_text()
        if re.findall(r"^effect\s+(\S+)", body, re.M) != [graph]:
            raise ValueError(f"Expected a single matching effect in {key}")
        if not set(re.findall(r'\bmodel "([^"]+)"', body)) <= meshes:
            raise ValueError(f"Unknown chunk model in {key}")
        materials.update(re.findall(r'\bmaterial "([^"]+)"', body))
        keys.add(key)
        if graph in effects:
            keys.add("materials/" + graph.removeprefix("effects/") + ".mtr")
    keys.update(sample + ".wav" for sample in samples)
    for key in list(keys):
        if key.endswith(".mtr"):
            require_file(game / key)
            shaders = (game / key).read_text()
            materials.difference_update(shaders.splitlines())
            keys.update(re.findall(rf'textures/{root}_\w+\.(?:jpg|tga|png)\b', shaders))
    for shader in materials:
        match = re.fullmatch(r"textures/jk3/(md3_[0-9a-f]+_md3_\d+)/material", shader)
        if not match:
            raise ValueError(f"Unknown chunk material {shader}")
        keys.add(f"materials/jk3/{match[1]}.mtr")
    return keys, meshes


def arena_actor_media(game, stem, text):
    """Follow explicit bindings only. A shared mesh may already belong to another scene."""
    root = f"jk3/{stem}"
    name = f"jk3_{stem}"
    npc = name + "_npc_rancor"
    keys = set()
    roles = []
    meshes = []
    if '"def_medpak_instant"' in text:
        medpak = f"{root}_item_medpak_instant"
        declaration = f"def/{medpak}.def"
        require_file(game / declaration)
        body = (game / declaration).read_text()
        meshes = re.findall(r'^"model" "(models/jk3/[\w/-]+\.lwo)"$', body, re.M)
        item = name + "_item_medpak_instant"
        if (len(meshes) != 1 or f'"def_medpak_instant" "{item}"' not in text
                or not body.startswith(f"entityDef {item}\n") or f'"snd_acquire" "sound/{medpak}"' not in body):
            raise ValueError(f"Incorrect medpak binding for {stem}")
        keys.update((declaration, f"sound/{medpak}.sndshd", f"sound/{medpak}.wav"))
    if '"def_eweb"' in text:
        declaration = f"def/{name}_eweb.def"
        require_file(game / declaration)
        eweb = (game / declaration).read_text()
        binding = name + "_eweb_binding"
        if f'"def_eweb" "{binding}"' not in text or f"entityDef {binding}\n" not in eweb:
            raise ValueError(f"Incorrect E-Web binding for {stem}")
        keys.update((declaration, f"sound/{name}_eweb.sndshd", f"materials/{name}_eweb.mtr"))
        roles.append("eweb")
        for anim in ("idle", "fire", "assemble"):
            key = f"models/{root}_eweb_{anim}.md5anim"
            if f"anim {anim} {key}\n" not in eweb:
                raise ValueError(f"Missing E-Web animation binding for {key}")
            keys.add(key)
        for effect in ("flash", "explode"):
            key = f"effects/{root}_eweb_{effect}.fx"
            if f'"fx_emplaced_{effect}" "{key}"' not in eweb:
                raise ValueError(f"Missing E-Web effect binding for {key}")
            keys.add(key)
    if '"fx_teleport_' in text:
        keys.update((f"materials/{root}_teleport.mtr", f"sound/{name}_triggers.sndshd"))
        for part in ("in", "out", "light", "shell", "bolt1", "bolt2"):
            effect = "core" if part in ("in", "out") else part
            graph = f"effects/{root}_teleport_{effect}"
            if f'"fx_teleport_{part}" "{graph}"' not in text:
                raise ValueError(f"Missing teleport effect binding for {graph}")
            keys.add(graph + ".fx")
    keys.update(sample + ".wav" for sample in re.findall(rf'"(sound/{root}_cue_\d+)"', text))
    if f'"classname" "{npc}_spawner"' in text:
        declaration = f"def/{name}_npcs.def"
        index = f"models/{root}_npc_rancor.q3anims"
        require_file(game / declaration)
        require_file(game / index)
        library = (game / index).read_text().strip().strip('"')
        if not re.fullmatch(r"models/jk3/anims/\w+/clips", library):
            raise ValueError(f"Unexpected Rancor animation library: {library}")
        roles.append("npc_rancor")
        keys.update((declaration, index, library, f"def/jk3_sight_{stem}_npc_rancor.def", f"sound/{npc}.sndshd"))
        keys.update(re.findall(r'models/jk3/anims/\w+/[\w-]+\.md5anim\b', (game / declaration).read_text()))
    for role in roles:
        mesh = f"models/{root}_{role}.md5mesh"
        require_file(game / mesh)
        keys.add(mesh)
        for skin in re.findall(rf'shader "textures/({root}_{role}_skin_\d+)/material"', (game / mesh).read_text()):
            keys.add(f"materials/{skin}.mtr")
    for key in list(keys):
        if key.endswith((".sndshd", ".mtr")):
            require_file(game / key)
            keys.update(re.findall(rf'(?:sound|textures)/{root}_[\w/-]+\.(?:wav|jpg|tga|png)\b',
                                   (game / key).read_text()))
    return keys, meshes


def publish(stem):
    """Promote only validated native outputs and dependencies used by this arena."""
    game = PROFILE / "jkx"
    installed = RUNTIME / "jkx"
    prefix = f"maps/jk3/{stem}"
    keys = {prefix + suffix for suffix in (".map", ".cm", ".proc", ".aas32", ".lightgrid", ".lightgridpack", ".waypoints")}
    keys.add(f"def/jk3_{stem}.def")
    for key in keys:
        require_file(game / key)
    if stem.startswith("siege_"):
        # PublishArenaDecl accepts an identical shared table already installed
        # by another arena. Only the first importing map owns those files.
        keys.update(f"strings/{language}_jk3mp_targets.lang"
                    for language in ("english", "french", "german", "spanish"))
    if (game / (prefix + ".lin")).exists():
        raise ValueError(f"Unresolved leak in {stem}")
    text = (game / (prefix + ".map")).read_text()
    start = "info_player_team" if stem.startswith(("ctf", "siege_")) else "info_player_deathmatch"
    if '"title" "jk3"' not in text or f'"classname" "{start}"' not in text:
        raise ValueError("Expected Academy arena identity and starts")
    keys.update(lighting_files(game, stem))
    keys.update(scene_audio(game, stem))
    for pattern in (f"sound/jk3/{stem}_siege_cue_*.wav", f"sound/jk3_{stem}_siege_cue_*.sndshd"):
        keys.update(path.relative_to(game).as_posix() for path in game.glob(pattern) if path.is_file())
    keys.update(runner_media(game, stem))
    materials = game / "materials/jk3"
    keys.add(f"materials/jk3/{stem}.mtr")
    keys.update(p.relative_to(game).as_posix() for p in materials.glob(f"{stem}_*.mtr"))
    keys.update(p.relative_to(game).as_posix() for p in (game / "textures/jk3").glob(f"{stem}_*/**/*")
                if p.is_file())
    meshes = set(re.findall(r'"model" "(models/jk3/[\w./-]+\.(?:lwo|md3))"', text))
    supply, battery = ammo_supply_media(game, stem, text)
    keys.update(supply)
    meshes.add(battery)
    if '"def_chunks"' in text or stem == "siege_korriban":
        chunks, debris = arena_chunks(game, installed, stem, text)
        keys.update(chunks)
        meshes.update(debris)
    media, pickups = arena_actor_media(game, stem, text)
    keys.update(media)
    meshes.update(pickups)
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


def refresh(args):
    """Park only hash-verified generated content. Restore the playable arena on a failed build."""
    stem = args.map
    receipt = ROOT / ".tmp/jkx" / f"{stem}-published.json"
    previous = json.loads(receipt.read_text(encoding="utf-8"))
    installed = RUNTIME / "jkx"
    game = PROFILE / "jkx"
    pending = PROFILE / f"{stem}-refresh"
    if pending.exists() or f"maps/jk3/{stem}.map" not in previous:
        raise ValueError(f"Check arena ownership and pending refresh at {pending}")
    paths = []
    for key, digest in previous.items():
        path = installed / key
        if not path.resolve().is_relative_to(installed) or path.resolve() != path or not path.is_file():
            raise ValueError(path)
        if sha256(path.read_bytes()).hexdigest() != digest:
            raise FileExistsError(f"Edited arena asset {path}")
        if not key.startswith("textures/jkx/"):
            if (game / key).exists():
                raise FileExistsError(game / key)
            paths.append((path, pending / "published" / key))
    for key in previous:
        if key.startswith("materials/jk3/md3_") and key.endswith(".mtr"):
            for ext in (".image", ".shader"):
                path = game / "source/jk3" / (Path(key).stem + ext)
                if path.is_file() and path.resolve() == path:
                    paths.append((path, pending / "metadata" / path.relative_to(game)))
    for directory, pattern in (("source/jk3", f"{stem}_*"), ("reports/jk3", f"{stem}.*"),
                               ("maps/jk3", f"{stem}.entities.json"), ("maps/jk3", f"{stem}.aas*")):
        for path in (game / directory).glob(pattern):
            if not path.is_file() or path.resolve() != path:
                raise ValueError(path)
            paths.append((path, pending / "metadata" / path.relative_to(game)))
    parked = []
    try:
        for path, target in paths:
            target.parent.mkdir(parents=True, exist_ok=True)
            path.replace(target)
            parked.append((path, target))
        for step in ("scene", "compile", "grid"):
            subprocess.run([sys.executable, __file__, "--q4", str(args.q4), "--academy", str(args.academy),
                            "--map", stem, "--timeout", str(args.timeout), step], check=True)
        for key in previous:
            if key.startswith("textures/jkx/") or key.startswith(("maps/", "env/", "lights/")):
                continue
            if not (game / key).is_file():
                raise FileNotFoundError(f"Refusing to remove a previously published asset: {key}")
        publish(stem)
    except BaseException:
        for path, target in reversed(parked):
            if path.exists():
                if path.is_relative_to(installed):
                    raise FileExistsError(f"Unexpected installed file {path}, original at {target}")
                failed = pending / "failed" / path.relative_to(game)
                failed.parent.mkdir(parents=True, exist_ok=True)
                path.replace(failed)
            target.replace(path)
        raise
    else:
        for _, target in parked:
            target.unlink()
    finally:
        if pending.exists() and not any(p.is_file() for p in pending.rglob("*")):
            for folder in sorted(pending.rglob("*"), reverse=True):
                folder.rmdir()
            pending.rmdir()


def check_siege_starts(run, maps, stem, objectives):
    """Exercise group activation directly or through Korriban objective and relay entities."""
    source = json.loads((maps / f"{stem}.entities.json").read_text())
    starts = {e["id"]: dict(e["pairs"]) for e in source["entities"]
              if dict(e["pairs"]).get("classname") in ("info_player_siegeteam1", "info_player_siegeteam2")}
    commands = [f"spawnServer jk3/{stem}", "wait 400", "openq4_reportMPState"]
    for index, team in enumerate(("Strogg", "Marine"), 1):
        if objectives:
            if index == 1:
                commands.extend(["damage q3_breakable_579 1 damage_bryar_player",
                                 "damage q3_breakable_579 1499 damage_saber_brush",
                                 "echo SIEGE_GATE_STILL_CLOSED", "wait 2",
                                 "damage q3_breakable_579 1 damage_saber_brush"])
            else:
                commands.extend(["trigger q3_siege_286", "trigger q3_siege_602",
                                 "trigger q3_siege_603", "waitMsec 5500"])
        else:
            groups = (f"spawnset{index}", f"spawnset{index + 1}")
            commands.extend(f"trigger q3_start_{i}" for i, fields in starts.items() if fields.get("targetname") in groups)
        commands.extend([f"set ui_team {team}", "waitMsec 6000", "openq4_reportMPState"])
    commands += ["echo JKX_SIEGE_SPAWNS_END", "quit", ""]
    cfg = PROFILE / "jkx/configs/siege-starts.cfg"
    with cfg.open("x", encoding="ascii") as stream:
        stream.write("\n".join(commands))
    try:
        log = run("siege-objectives" if objectives else "siege-starts", ["+set", "developer", "1", "+set", "ui_team", "Marine",
                                   "+set", "r_useLightGrid", "0", "+set", "d_predictionLog", "1",
                                   "+set", "com_skipLoadingContinue", "1", "+exec", f"configs/{cfg.name}"])
    finally:
        cfg.unlink()
    choices = re.findall(r"JKX_SIEGE_START slot=0 team=(\d) role=(\w+) entity=q3_start_(\d+) candidates=(\d+)", log)
    if "JKX_SIEGE_SPAWNS_END" not in log or len(choices) != 3 or "entity not found" in log:
        raise RuntimeError(f"Incomplete Siege start test {choices}")
    for index, (team, role, entity, count) in enumerate(choices):
        expected = f"info_player_siegeteam{1 + index % 2}"
        pool = [i for i, fields in starts.items() if fields["classname"] == expected
                and fields.get("targetname") == f"spawnset{index + 1}"]
        if int(team) != index % 2 or role != expected or int(entity) not in pool or int(count) != len(pool):
            raise RuntimeError(f"Unexpected Siege pool {index + 1} in {choices}")
    if objectives:
        events = re.findall(r"JKX_SIEGE_(REVEAL|OBJECTIVE) side=1 objective=(\d+)", log)
        counter = re.findall(r"JKX_SIEGE_COUNTER entity=q3_siege_604 remaining=(\d+)", log)
        if (sorted(i for event, i in events if event == "REVEAL") != ["2", "3", "4", "5"] or
                events[-1] != ("REVEAL", "5") or
                [i for event, i in events if event == "OBJECTIVE"] != ["1", "2", "3", "4"] or
                counter != ["2", "1", "0"]):
            raise RuntimeError(f"Unexpected Siege objectives or crystal counter {events} {counter}")
        starts_at = re.findall(r"JKX_SIEGE_BREAK entity=q3_breakable_(\d+) time=(\d+) delay=(\d+)", log)
        opens = re.findall(r"JKX_SIEGE_OPEN entity=q3_breakable_(\d+) time=(\d+) hidden=1 contents=0", log)
        if ([i for i, _, _ in starts_at] != ["579", "585"] or [i for i, _ in opens] != ["579", "585"] or
                "SIEGE_GATE_STILL_CLOSED" not in log or
                log.index("JKX_SIEGE_OPEN entity=q3_breakable_585") > log.index("JKX_SIEGE_REVEAL side=1 objective=5") or
                log.index("SIEGE_GATE_STILL_CLOSED") > log.index("JKX_SIEGE_BREAK entity=q3_breakable_579")):
            raise RuntimeError(f"Unexpected Siege brush sequence {starts_at} {opens}")
        for (_, start, delay), (_, opened), expected in zip(starts_at, opens, (0, 5000)):
            if int(delay) != expected or not expected <= int(opened) - int(start) <= expected + 16:
                raise RuntimeError(f"Incorrect Siege brush delay {starts_at} {opens}")
        print("Siege brush transitions", starts_at, opens)
        print("Siege objective events", events, counter)
    print("Siege point activation", choices)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--academy", type=Path, required=True)
    arenas = ["ffa3", "ffa1", "ffa2", "ffa4", "ffa5"] + [f"duel{i}" for i in range(1, 11)]
    arenas += [f"ctf{i}" for i in range(1, 6)]
    arenas.append("siege_korriban")
    parser.add_argument("--timeout", type=int, default=1800, help="Seconds per native phase, including dense arena grid bakes")
    parser.add_argument("--map", choices=arenas, default="ffa3")
    parser.add_argument("step", choices=["scene", "compile", "grid", "publish", "refresh", "siege-starts", "siege-objectives"])
    args = parser.parse_args()
    if args.timeout < 1:
        parser.error("--timeout must be positive")
    base = args.academy.resolve(strict=True)
    stem = args.map
    maps = PROFILE / "jkx/maps/jk3"

    mode = None
    if args.step in ("siege-starts", "siege-objectives"):
        if stem != "siege_korriban":
            parser.error("Siege checks require --map siege_korriban")
        mode = "Team DM"
    elif args.step == "grid":
        declaration = (PROFILE / f"jkx/def/jk3_{stem}.def").read_text()
        mode = next((name for name in ("CTF", "DM", "Duel", "Team DM") if f'"{name}" "1"' in declaration), None)
        if not mode:
            raise ValueError(f"No supported multiplayer mode declared for {stem}")

    def run(label, command):
        for log in (PROFILE / f"{label}-process.log", PROFILE / f"jkx/logs/{label}.log"):
            if log.exists():
                log.replace(log.with_suffix(".previous.log"))
        print(label, flush=True)
        return native_run(RUNTIME / "jkx.exe", RUNTIME, args.q4.resolve(strict=True),
                          PROFILE, ROOT / ".tmp/jkx/runtime-cache", label, ["+set", "s_noSound", "1", "+set", "com_showFPS", "1",
                                        "+set", "com_showLightCount", "1", *command], args.timeout,
                          visible=True, arena_mode=mode)

    if args.step in ("siege-starts", "siege-objectives"):
        check_siege_starts(run, maps, stem, args.step == "siege-objectives")
    elif args.step == "refresh":
        refresh(args)
    elif args.step == "scene":
        log = run(f"{stem}-scene", CONVERT + ["scene", str(source(base, stem)), "0", stem, str(base),
                                        "trim-lights", "8", "64", "surface-lights", "group-points", "brush-world"])
        if (f"jkxQ3Convert: wrote maps/jk3/{stem}.map (" not in log or
                "jkxQ3Convert: lit scene bound " not in log):
            raise RuntimeError(f"No fresh completed native scene for {stem}. Inspect {stem}-scene.log")
        require_file(maps / f"{stem}.map")
        require_file(maps / f"{stem}.waypoints")
        validate_starts(maps, stem)
        require_file(PROFILE / f"jkx/def/jk3_{stem}.def")
    elif args.step == "compile":
        log = run(f"{stem}-compile", ["+dmap", "savePath", "shadowOpt", "1", f"jk3/{stem}"])
        if "seconds to create AAS" not in log or (maps / f"{stem}.lin").exists():
            raise RuntimeError(f"Check flood and AAS for {stem}")
        for suffix in ("proc", "cm", "aas32"):
            require_file(maps / f"{stem}.{suffix}")
    elif args.step == "publish":
        publish_movement(base, run, "jk3")
        publish(stem)
    else:
        print(bake_scene_grid(run, PROFILE, stem, map_dir=maps.relative_to(PROFILE), bounces=1, multiplayer=True))


if __name__ == "__main__":
    main()
