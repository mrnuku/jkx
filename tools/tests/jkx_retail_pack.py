# Copyright (C) 2026 JKX
"""Verify native retail media or full campaign packages in both installation and removal orders."""

import argparse
from collections import defaultdict
from contextlib import ExitStack, contextmanager, nullcontext
from datetime import datetime, timezone
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import sys
import tempfile
import time
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from inventory_jkx_pk3 import CLIENT, RUNTIME, SCRATCH, native_run, resolved_root, selected_game_module, sha256_file
from jkx_sources import retail_archives
from jkx_catalog import MAP_LIST, map_rows
from jkx_conversion_plan import deferred_scenery
from jkx_scenery_coverage import check as check_scenery_coverage
from jkx_scene_bindings import check_scene_bindings, compare_scene_bindings, loose_lwo_signature, loose_scene_signature
from jkx_light_bindings import MATERIALS as LIGHT_MATERIALS, check_masks, compare_masks
from jkx_reflection_bindings import check_reflections, compare_reflections
from jkx_sky_bindings import check_sky, compare_sky
from jkx_yavin_captions import JADEN_PAIRS
from jkx_setup_recipes import (
    MOVIES, SCENES, SPRITES, VOICE, WIND, binding_record, check_academy_samples, check_bacta_samples, check_dialogue,
    check_contact_audio, check_rule_receipt, check_scene_audio, check_sprite_images, check_unions, staged_catalog,
)
from jkx_setup_scenes import scene_files

SHARED = "assets_jkx0.pk4"
SHARED_CAMPAIGN = "assets_jkx3.pk4"
CHAIR_PHASES = tuple(f"textures/jkx/turret_chair_skin_0/emission_{i:02d}.tga" for i in range(16))
UNRELATED = "user-notes.txt"
NOTES = b"Preserve this unrelated file during retail installation and removal.\n"
MAPS = {
    "jk2": {
        "pit": ("map", "entities.json", "waypoints"),
        "pit2": ("map",),
        "kejim_post": ("map", "entities.json", "fixtures.json", "script", "sightgrid", "waypoints"),
    },
    "jk3": {
        "yavin1": ("map", "entities.json", "script", "foliage"),
        "yavin1b": ("map", "entities.json", "script", "foliage", "sightgrid"),
    },
}


def installed_catalog():
    return [row for row in map_rows(MAP_LIST.read_text(encoding="ascii"))
            if row.status in ("playable", "experimental")]


def check_installed_scenes(archive, title):
    """Audit the shipped sources without compiling any maps or extracting the archive."""
    catalog = [row for row in installed_catalog() if row.name.startswith(title + "/")]
    members = {member.filename: member.file_size for member in archive.infolist()}
    if len(members) != len(archive.infolist()):
        raise ValueError(f"Duplicate entries in {archive.filename}")
    for row in catalog:
        stem = f"maps/{row.name}"
        required = [stem + ".map"]
        if not row.derived:
            required.extend((stem + ".entities.json", f"materials/{row.name}.mtr"))
        for path in required:
            if not members.get(path):
                raise ValueError(f"Missing installed scene dependency {path}")
        check_rule_receipt(archive, row.name, installed=True)
    receipts = {key for key in members if key.endswith(".rules.sha256")}
    if receipts != {f"maps/{row.name}.rules.sha256" for row in catalog}:
        raise ValueError(f"Scene receipts disagree with the {title} installation catalog")
    for name in members:
        if name.startswith("maps/") and name.endswith((".proc", ".cm", ".aas32", ".lightgridpack")):
            raise ValueError(f"Compiled output in source package: {name}")
    source, destination = (("jk2/kejim_post", "jk2/kejim_base") if title == "jk2"
                           else ("jk3/yavin1b", "jk3/academy1"))
    if f'"nextMap" "{destination}"'.encode() not in archive.read(f"maps/{source}.map"):
        raise ValueError(f"Missing campaign continuation from {source} to {destination}")
    return len(catalog)


def check_install_paths(owners, titles):
    maps = {pack for pack in owners.values() if pack.startswith("maps_")}
    if maps != {f"maps_{title}.pk4" for title in titles}:
        raise ValueError(f"Expected one installed map pack per title, found {sorted(maps)}")
    for title in titles:
        pack = f"maps_{title}.pk4"
        for stem, suffixes in MAPS[title].items():
            if title == "jk3":
                foliage = [key for key in owners if key.startswith(f"models/jk3/vegetation/{stem}/")
                           and key.endswith(".foliage")]
                if not foliage or any(owners.get(key) != pack for key in [WIND, SPRITES, *foliage]):
                    raise ValueError(f"Expected {stem} vegetation and shared wind and sprites in {pack}")
            for suffix in suffixes:
                path = f"maps/{title}/{stem}.{suffix}"
                if owners.get(path) != pack:
                    raise ValueError(f"Expected {path} in {pack}, found {owners.get(path)}")
        # Scene names also occur in campaign animation and cast declarations.
        # Check the generated scene namespaces, not every matching basename.
        stems = "|".join(MAPS[title])
        generated = re.compile(
            rf"(?:(?:maps|lights|materials|reports|source|effects|script|sound|textures)/{title}/(?:{stems})[._/]"
            rf"|(?:sound|lipsync)/{title}_(?:{stems})_|(?:strings/[^/]+_|lipsync/)(?:{stems})_captions\."
            rf"|models/{title}/(?:(?:{stems})_prop_|compiled/surface_))"
        )
        for key, owner in owners.items():
            if owner != pack and generated.match(key):
                raise ValueError(f"Scene member outside {pack}: {owner}/{key}")


def kejim_media():
    """Loose member, installed member and the declaration that binds it."""
    for color in ("red", "green", "blue"):
        leaf = f"securitycode_{color}.jpg"
        yield (f"guis/assets/jkx/jk2/objectives/{leaf}", f"textures/jk2/system/{leaf}",
               "materials/jk2_presentation.mtr")
    for index, suffix in enumerate(("", "_idle", "_back"), 199):
        stem = f"kejim_post_m{index}"
        yield (f"video/jk2/material/{stem}.roq", f"video/jk2/mon_mothma{suffix}.roq",
               f"materials/jk2/{stem}.mtr")


def check_campaign_objectives(files, title):
    """Every literal SP objective needs a title-local lookup, even on a hide action."""
    presentation = "presentation" if title == "jk2" else "jk3_presentation"
    with ZipFile(files[f"assets_{title}3.pk4"]) as bank:
        definition = bank.read(f"def/{presentation}.def")
    keys = {key.lower() for key in re.findall(rb'"objective_([^"]+)"\s+"#str_\d+"', definition)}
    # ObjectiveState.h reserves 3 and 7 for failure text and 4 for clearing all.
    call = re.compile(rb'\.jkxObjective\(\s*"([^"]+)"\s*,\s*[01256]\s*\)')
    used = set()
    with ZipFile(files[f"maps_{title}.pk4"]) as maps:
        for path in maps.namelist():
            if path.startswith(f"maps/{title}/") and path.endswith(".script"):
                used.update(key.lower() for key in call.findall(maps.read(path)))
    if not used or used - keys:
        raise ValueError(f"{title} resolved {len(used & keys)}/{len(used)} objectives, missing {sorted(used - keys)}")
    return len(used)


def check_kejim_media(files, owners):
    with ExitStack() as stack:
        banks = {}

        def bank(pack):
            if pack not in banks:
                banks[pack] = stack.enter_context(ZipFile(files[pack]))
            return banks[pack]

        campaign = "assets_jk23.pk4"
        if owners.get("def/presentation.def") != campaign:
            raise ValueError("Missing Outcast objective definitions")
        definition = bank(campaign).read("def/presentation.def").splitlines()
        for index, (old, new, material) in enumerate(kejim_media(), 3):
            video = new.endswith(".roq")
            source = owners.get(new, "")
            owner = "maps_jk2.pk4" if video else campaign
            if (old in owners or owners.get(material) != owner
                    or not re.fullmatch(r"assets_jk22(?:_\d+)?\.pk4" if video else r"assets_jk20\.pk4", source)
                    or not bank(source).getinfo(new).file_size):
                raise ValueError(f"Incorrect Kejim media ownership {old} -> {new}")
            data = bank(owner).read(material)
            if video:
                shader = material.replace("materials/", "source/").removesuffix(".mtr") + ".shader"
                member = new.replace("video/jk2/", "video/").removesuffix(".roq")
                if (owners.get(shader) != owner
                        or bank(owner).read(shader).splitlines()[:1] != [f"textures/{member}".encode()]
                        or data.count(b"videoMap ") != 1 or f'videoMap loop "{new}"'.encode() not in data.splitlines()):
                    raise ValueError(f"Changed Mon Mothma playback for {material}")
            else:
                name = old.removesuffix(".jpg")
                stage = f"{name}\n{{\n{{\nblend blend\nnopicmip\nmap {new}\n}}\n}}\n"
                if (definition.count(f'"image_KEJIM_POST_OBJ{index}" "{name}"'.encode()) != 1
                        or data.count(stage.encode()) != 1):
                    raise ValueError(f"Changed objective binding for {name}")


def check_stage_images(files, owners, title):
    """Check actual resolved source extensions, consumer slots and generated derivatives."""
    prefix = f"textures/{title}/"
    stale = [name for name in owners if name.startswith(prefix)
             and re.search(r"/image_\d+\.(jpg|png|tga)$", name)]
    if stale:
        raise ValueError(f"Unbound retail stage images in {title}: {stale[:5]}")
    # Both original energy-cell shaders request TGA. The Academy winner is PNG.
    extension = "tga" if title == "jk2" else "png"
    probes = {"md3_99ae6840_md3_0": [f"models/items/energy_cell.{extension}"]}
    if title == "jk2":
        probes["pit_m12"] = ["impgarrison/grate01.jpg"] * 2
        for index in (91, 95):
            probes[f"kejim_post_prop_{index}_md3_0"] = ["models/map_objects/kejim/weaponsrack.jpg"]
    else:
        probes["md3_20d75d3a_md3_0"] = ["models/map_objects/imperial/bunk.jpg",
                                      "models/map_objects/imperial/bunk_glow.jpg"]
        probes["jedi_hf_part_0"] = ["models/players/jedi_hf/pants_01.png",
                                    "jedi_hf_part_0/image_0_fixed.png", "jedi_hf_part_0/image_0_tint.png"]
    for stem, images in probes.items():
        name = f"materials/{title}/{stem}.mtr"
        with ZipFile(files[owners[name]]) as archive:
            material = archive.read(name)
        for image in set(images):
            path = prefix + image
            expected = owners[name] if image.startswith(stem + "/") else f"assets_{title}0.pk4"
            if owners.get(path) != expected or material.count(f'"{path}"'.encode()) < images.count(image):
                raise ValueError(f"{name} must bind {path} from {expected}")


def campaign_guns(title):
    return ("turret_chair", "eweb_model") if title == "jk3" else ("turret_chair",)


def check_effect_images(files, owners, title):
    """Generated stages must consume the winning media pack directly."""
    if title == "jk2":
        # Runner #76 carries both traced lines and a moving emitter. Neither
        # layer needs a separate scripted receiver or a second activation.
        scene = "maps/jk2/kejim_post.map"
        with ZipFile(files[owners[scene]]) as archive:
            post = archive.read(scene)
            beam = archive.read("effects/jk2/kejim_post_runner_76.fx")
            if (post.count(b'"name" "q3_fx_76"') != 1 or b'"name" "q3_core_beam_' in post
                    or beam.count(b"ravenTraceEnd") != 2 or b"ravenPointEmitter" not in beam
                    or b"ravenTraceEnd" not in archive.read("effects/jk2/kejim_post_runner_76_bolts.fx")
                    or b"_bolts" not in archive.read("effects/jk2/kejim_post_runner_76_lights.fx")):
                raise ValueError("Chamber beam lost its shared toggle, lines, travelling light or arc graph")
            for index in (35, 71):
                graph = archive.read(f"effects/jk2/kejim_post_runner_{index}.fx")
                if b"electricity {" not in graph or b"ravenStep 16" not in graph or b"branch" not in graph:
                    raise ValueError(f"Missing authored generator arc #{index}")
            audio = archive.read("sound/jk2_kejim_post_runner_blasts.sndshd")
            if len(set(re.findall(rb"sound/[\w./-]+\.wav", audio))) != 2:
                raise ValueError("Post blast bank lost one of its two original samples")
        stages = {"beam": 5, "crosshairs": 9, "disruptor_lines": 2, "force_drain": 2, "jk2_crawl": 5,
                  "chunks": 34, "mark_parts": 17, "remote": 1}
        stages.update({"base_crystal_break": 2, "base_tripmine": 3, "kejim_post_runner_1": 1,
                       "kejim_post_runner_76": 1, "force_lightning": 1, "kejim_post_runner_35": 2,
                       "kejim_post_runner_71": 1,
                       "kejim_post_gas": 4, "kejim_post_glass_shard": 3, "kejim_post_runner_25": 3,
                       "kejim_post_runner_26": 3, "kejim_post_runner_64": 3, "kejim_post_runner_blasts": 19,
                       "post_hall_trail": 3, "target_beam": 1})
        ordered = {
            "kejim_post_runner_1": ["gfx/misc/steam.jpg"],
            "kejim_post_runner_76": ["gfx/misc/whiteline2.jpg"],
            "kejim_post_runner_35": ["gfx/misc/blueline.jpg", "gfx/misc/lightningflash.jpg"],
            "kejim_post_runner_71": ["gfx/misc/blueline.jpg"],
            "base_tripmine": ["gfx/misc/whiteline2.jpg"] * 2 + ["gfx/exp/rocket_2.jpg"],
            "kejim_post_runner_25": [f"gfx/effects/fire{i}.jpg" for i in (2, 3, 4)],
            "kejim_post_runner_26": [f"gfx/effects/fire{i}.jpg" for i in (2, 3, 4)],
            "kejim_post_runner_64": ["gfx/effects/alpha_smoke.tga", "gfx/effects/alpha_smoke2.tga",
                                "gfx/effects/black_smoke2.tga"],
            "post_hall_trail": ["gfx/misc/exp02_2.jpg", "gfx/misc/exp02_3.jpg", "gfx/misc/steam.jpg"],
            "crosshairs": [f"gfx/2d/crosshair{i}.tga" for i in "abcdefghi"],
            "disruptor_lines": ["gfx/effects/redline.jpg", "gfx/misc/whiteline2.jpg"],
            "jk2_crawl": [f"menu/video/tc_{lang}.tga" for lang in
                          ("engl", "francais", "deutsch", "espanol", "taiwanese")],
        }
        # Flame jets distribute births evenly. Smoke samples a count per burst and uses world velocity.
        for index, schedule in ((25, b"ravenEvenBurst start 0,0 count 100,100 duration 0.6,0.6"),
                                (26, b"ravenEvenBurst start 0,0 count 85,85 duration 0.6,0.6"),
                                (64, b"ravenBurst start 0,0 count 1,3 duration 0.2,0.2")):
            key = f"effects/jk2/kejim_post_runner_{index}.fx"
            with ZipFile(files[owners[key]]) as archive:
                graph = archive.read(key)
            if (schedule not in graph or graph.count(b"ravenMaterial ") != 2 or b"ravenPairedTint" not in graph
                    or (b"ravenWorldVelocity" in graph) != (index == 64)):
                raise ValueError(f"Lost authored fuel particle scheduling, shaders or motion in {key}")
        # The two large blasts share one pair of seven-frame sequences.
        # The small blast has no sound or mark but still shakes and lights.
        for leaf, sounds, sheets, count in (("65", 2, 2, 60), ("58", 0, 0, 5), ("17_explode", 2, 2, 35)):
            key = f"effects/jk2/kejim_post_runner_{leaf}.fx"
            with ZipFile(files[owners[key]]) as archive:
                graph = archive.read(key)
            if (graph.count(b"soundShader ") != sounds or graph.count(b"ravenSheets 7 6 7") != sheets
                    or graph.count(b"ravenShake ") != 1 or graph.count(b"ravenClock") != 1
                    or graph.count(b'decal "mark"') != bool(sheets)
                    or f"count {count},{count} ".encode() not in graph):
                raise ValueError(f"Lost authored burst schedule or audio in {key}")
        # Authored pass order matters even when several stages share a texture.
        weapon_images = {
            "arsenal_pickups": ["hud/rockets.tga"],
            "bowcaster": ["effects/sabers/green_line.jpg", "effects/whiteflare.jpg"],
            "demp2": ["misc/lightningflash.jpg", "effects/whiteflare.jpg", "misc/blueline.jpg", "exp/xelecimpact1.jpg"],
            "demp2_shell": ["effects/plasma.jpg"] * 2,
            "detpack": [],
            "disruptor": ["effects/sabers/orange_line.jpg", "effects/smoketrail.jpg", "effects/smoketrail.jpg",
                          "effects/whiteflare.jpg", "effects/bryarfrontflash.jpg"],
            "e11_effects": ["effects/blaster_blob.tga"] * 2 + ["effects/whiteglow.jpg"] * 2
                           + ["effects/blasterfrontflash.jpg"],
            "flechette": ["effects/whiteglow.jpg"],
            "force_team": ["mp/ysalshell.jpg"] * 2,
            "player_bryar": ["effects/bryarfrontflash.jpg", "effects/bryarsideflash.jpg"]
                            + ["effects/bryar_blob.tga"] * 3 + ["effects/whiteglow.jpg"] * 2,
            "repeater": ["misc/spark.jpg", "effects/flare1.jpg", "effects/whiteflare.jpg", "effects/shock_ball.jpg"],
            "rocket": ["effects/whiteglow.jpg"],
            "saber_blade": [f"effects/sabers/{color}_{layer}.jpg" for color in ("blue", "green", "red")
                            for layer in ("line", "glow2")],
            "thermal": ["misc/exp02_2.jpg", "misc/exp02_3.jpg", "misc/steam.jpg", "misc/shockwave.jpg"],
            "tripmine": ["misc/whiteline2.jpg"] * 2,
            "turret_effects": ["effects/bryar_blob.tga", "effects/whiteglow.jpg"],
            "weapon_presentation": ["effects/bryarfrontflash.jpg", "effects/greenfrontflash.jpg",
                                    "misc/lightningflash.jpg", "damage/burnmark3.tga", "damage/rivetmark.tga"],
        }
        for stem in ("bowcaster", "demp2", "detpack", "disruptor", "flechette", "player_bryar",
                     "repeater", "rocket", "thermal", "tripmine"):
            icon = {"player_bryar": "briar", "rocket": "merrsonn"}.get(stem, stem)
            weapon_images[stem].append(f"hud/w_icon_{icon}.tga")
        weapon_images["weapon_presentation"].extend(
            f"hud/w_icon_{name}.tga" for name in ("blaster", "lightsaber", "stunbaton"))
        for stem, sources in weapon_images.items():
            ordered[stem] = ["gfx/" + source for source in sources]
            stages[stem] = len(sources)
        for key in ("gfx/effects/force_push.jpg", "gfx/hud/forcegem_icon2.tga"):
            if owners.get("textures/jk2/" + key) != "assets_jk20.pk4":
                raise ValueError(f"Missing Outcast Force image {key}")
    else:
        stages = {"beam": 9, "boss": 14, "concussion_beam": 5, "melee": 1, "small_droids": 2,
                  "duelist_droid_assassin_droid_default_skin_ion_shield": 2, "vehicle_hud": 10}
        stages["chunks"] = 34
        stages["misc/breath"] = 2
        ordered = {"concussion_beam": ["gfx/effects/gcircle.tga", "gfx/misc/steam3.jpg", "flares/flare_ring2.png",
                                       "gfx/effects/blueline.jpg", "gfx/misc/whiteline2.jpg"]}
        stages["sabers"] = 5
        ordered["sabers"] = ["gfx/effects/sabers/swordtrail.jpg", "gfx/damage/saberburnmark2.tga",
                             "gfx/damage/saberglowmark.jpg", "gfx/damage/rivetmark.tga", "gfx/effects/saberdamageglow.jpg"]
        with ZipFile(files[owners[SPRITES]]) as archive:
            sprites = check_sprite_images(archive.read(SPRITES).decode(), owners, installed=True)
        for path in sprites.values():
            if owners[path] not in {SHARED, "assets_jk30.pk4"}:
                raise ValueError(f"Wrong vegetation owner for {path}")
    materials = {f"materials/{title}/{stem}.mtr": count for stem, count in stages.items()}
    for stem in campaign_guns(title):
        materials[f"materials/{title}_{stem}.mtr"] = 19
        ordered[f"{title}_{stem}"] = [
            "gfx/effects/bryarsideflash.jpg", "gfx/effects/bryarfrontflash.jpg",
            *(f"gfx/exp/exp{series}_{frame}.jpg" for series in (1, 3) for frame in range(1, 8)),
            "gfx/effects/black_smoke.tga", "gfx/effects/bryar_blob.tga", "gfx/effects/whiteglow.jpg",
        ]
    for name, count in materials.items():
        with ZipFile(files[owners[name]]) as archive:
            images = binding_record(name, archive.read(name))["images"]
        if len(images) != count:
            raise ValueError(f"Unexpected image count in {name}")
        for path in images:
            namespace = path.split("/")[1]
            if namespace not in {title, "jkx"} or owners.get(path) != f"assets_{namespace}0.pk4":
                raise ValueError(f"Unexpected image owner for {name} -> {path}")
        stem = Path(name).stem
        if stem in ordered and [path.split("/", 2)[2] for path in images] != ordered[stem]:
            raise ValueError(f"Changed image order in {name}")


def chair_outputs():
    """Post's title-owned outputs, excluding shared phases and borrowed retail images."""
    for path in ("def/jk2_turret_chair.def", "sound/jk2_turret_chair.sndshd", "materials/jk2_turret_chair.mtr",
                 "materials/jk2/turret_chair_skin_0.mtr", "source/jk2/turret_chair_skin_0.shader",
                 "models/jk2/turret_chair.md5mesh", "models/jk2/turret_chair_fire.md5anim",
                 "models/jk2/turret_chair_idle_sp.md5anim"):
        yield path
    for effect in ("flash", "explode", "smoke"):
        yield f"effects/jk2/turret_chair_{effect}.fx"


def loose_chair_material(data):
    """Restore Outcast's independent phase names before comparing its two loose materials."""
    for path in CHAIR_PHASES:
        if data.count(path.encode()) != 1:
            raise ValueError(f"Expected a single chair stage for {path}")
        data = data.replace(path.encode(), path.replace("textures/jkx/", "textures/jk2/").encode())
    return data


def check_emplaced(files, owners, title):
    pack = f"assets_{title}3.pk4"
    with ZipFile(files[pack]) as archive:
        # The TGA and PNG encode the same pixels. Only the derived phases are shared.
        extension = "tga" if title == "jk2" else "png"
        skin = f"textures/{title}/models/map_objects/imp_mine/turret_chair.{extension}"
        if owners.get(skin) != f"assets_{title}0.pk4":
            raise ValueError(f"Missing original chair skin {skin}")
        material = f"materials/{title}/turret_chair_skin_0.mtr"
        mesh = f"models/{title}/turret_chair.md5mesh"
        shader = f"textures/{title}/turret_chair_skin_0/material"
        data = archive.read(material)
        if (f'shader "{shader}"'.encode() not in archive.read(mesh)
                or f"\n{shader}\n{{".encode() not in data
                or binding_record(material, data)["images"] != [skin, *CHAIR_PHASES]):
            raise ValueError(f"Invalid chair skin or ordered glow bindings for {title}")
        if title == "jk2":
            if any("kejim_post_emplaced" in key for key in owners) or set(chair_outputs()) - set(archive.namelist()):
                raise ValueError("Expected one title-owned Outcast chair")
            legacy = archive.read("models/jk2/turret_chair_idle.md5anim")
            if (legacy.count(b"\nframeRate 1\n") != 1 or legacy.replace(b"\nframeRate 1\n", b"\nframeRate 20\n")
                    != archive.read("models/jk2/turret_chair_idle_sp.md5anim")):
                raise ValueError("Outcast chair idles must differ only in playback rate")
        for stem in campaign_guns(title):
            name, root = f"{title}_{stem}", f"{title}/{stem}"
            web = stem == "eweb_model"
            definition = archive.read(f"def/{name}.def").decode()
            idle = "idle_sp" if title == "jk2" else "idle"
            models = dict(re.findall(r"^model (\S+)\n\{\n([^{}]+)^\}", definition, re.M))
            clips = re.findall(r"^anim (\w+) (\S+)$", models[name + "_model"], re.M)
            for anim, leaf, count, rate in (("idle", idle, 1, 20), ("fire", "fire", 2 if web else 3, 12)):
                path = f"models/{root}_{leaf}.md5anim"
                clip = archive.read(path).decode()
                if (clips.count((anim, path)) != 1 or f"\nnumFrames {count}\n" not in clip
                        or f"\nframeRate {rate}\n" not in clip):
                    raise ValueError(f"Bad {anim} clip for {name}")
            mesh = f"models/{root}.md5mesh"
            bolt = name + ("_bolt_short" if web else "_bolt")
            if (not archive.read(mesh) or f"model {name}_model\n{{\nmesh {mesh}\n" not in definition
                    or f"entityDef {name}_binding\n" not in definition or '"seat_bone"' not in definition
                    or '"muzzle1_bone"' not in definition or ('"muzzle2_bone"' in definition) == web
                    or f'entityDef {name}_projectile\n' not in definition or f'"def_bolt" "{bolt}"' not in definition
                    or f'"def_bolt_npc" "{name}_bolt_short"' not in definition):
                raise ValueError(f"Broken SP weapon binding for {name}")
            if web and (not archive.read(f"models/{root}_broken.md5mesh")
                        or models.get(name + "_broken") !=
                        f"mesh models/{root}_broken.md5mesh\nanim idle models/{root}_idle.md5anim\n"
                        or f'"broken_model" "{name}_broken"' not in definition):
                raise ValueError("Missing damaged SP E-Web")
            sounds = archive.read(f"sound/{name}.sndshd").decode()
            samples = re.findall(r"^sound/[^\s]+\.wav$", sounds, re.M)
            source = "eweb" if web else "emplaced"
            prefix = f"sound/{title}/weapons/"
            expected = [prefix + ("eweb/eweb_fire.wav" if web else "emplaced/fire.wav"),
                        prefix + "explosions/debrisexplode.wav",
                        *(prefix + f"{source}/{source}_{action}.wav"
                          for action in ("mount", "dismount", "aim" if web else "move_lp"))]
            if samples != expected or any(not owners.get(s, "").startswith(f"assets_{title}2") for s in samples):
                raise ValueError(f"Invalid SP weapon sounds for {name}")
            for effect in ("flash", "explode", "smoke"):
                key = f"effects/{root}_{effect}"
                if archive.read(key + ".fx").decode().split()[:2] != ["effect", key]:
                    raise ValueError(f"Broken SP weapon effect {key}")
    if title == "jk2":
        with ZipFile(files["maps_jk2.pk4"]) as archive:
            data = archive.read("maps/jk2/kejim_post.map").decode()
            if ("kejim_post_emplaced" in data or data.count('"def_emplaced" "jk2_turret_chair_binding"') != 1
                    or data.count('"def_emplaced_projectile" "jk2_turret_chair_projectile"') != 1):
                raise ValueError("Post must use the installed SP chair and projectile")


def turret_outputs():
    """Compare the map's 13 loose products with both reused and new installed members."""
    yield "def/jk2_kejim_post_turret_g2.def", "def/jk2_turret_canon.def"
    yield "sound/jk2_kejim_post_turrets.sndshd", "sound/jk2_turrets.sndshd"
    yield "models/jk2/kejim_post_turret_g2_idle.md5anim", "models/jk2/turret_canon_idle.md5anim"
    for loose, installed, ext, part in (
            ("kejim_post_turret_g2", "base_ceiling_turret", "md5mesh", "skin"),
            ("kejim_post_turret_damage", "base_ceiling_turret_damage", "lwo", "md3")):
        yield f"models/jk2/{loose}.{ext}", f"models/jk2/{installed}.{ext}"
        for index, source in ((0, "shader"), (2, "image")):
            for folder, suffix in (("materials", "mtr"), ("source", source)):
                yield (f"{folder}/jk2/{loose}_{part}_{index}.{suffix}",
                       f"{folder}/jk2/{installed}_{part}_{index}.{suffix}")


def check_ceiling_turret(files, owners, title):
    rig = "base_ceiling_turret" if title == "jk2" else "turret_canon"
    wreck = "base_ceiling_turret_damage" if title == "jk2" else "turret_damage"
    name = f"{title}_turret_canon"
    folder = f"models/{title}"
    cues = ("startup", "ping", "move", "fire", "shutdown")
    with ZipFile(files[f"assets_{title}3.pk4"]) as archive:
        definition = archive.read(f"def/{name}.def").decode()
        idle = archive.read(f"{folder}/turret_canon_idle.md5anim")
        if (b"\nframeRate 20\n" not in idle or b"\nnumFrames 1\n" not in idle
                or f"model {name}_model\n{{\nmesh {folder}/{rig}.md5mesh\n" not in definition
                or f"anim idle {folder}/turret_canon_idle.md5anim\n" not in definition
                or f'entityDef {name}_binding\n{{\n"model" "{name}_model"' not in definition
                or f'"turret_damaged_model" "{folder}/{wreck}.lwo"' not in definition
                or '"turret_pitch_joint" "Bone_body"' not in definition
                or '"turret_muzzle_joint" "Bone_barrel"' not in definition):
            raise ValueError(f"Bad ceiling turret rig in {title}")
        if title == "jk2":
            if (idle.replace(b"\nframeRate 20\n", b"\nframeRate 24\n")
                    != archive.read(f"{folder}/{rig}_idle.md5anim")
                    or any(old in owners or new not in archive.namelist() for old, new in turret_outputs())):
                raise ValueError("Post must share the base turret and retain both idle rates")
        mesh = archive.read(f"{folder}/{rig}.md5mesh").decode()
        tags = {}
        for index in (0, 2):
            skin = f"{rig}_skin_{index}"
            damage = f"{wreck}_md3_{index}"
            tag = f"textures/{title}/{damage}/material"
            tags[tag] = tag
            intact = archive.read(f"materials/{title}/{skin}.mtr")
            broken = archive.read(f"materials/{title}/{damage}.mtr")
            images = binding_record("skin.mtr", intact)["images"]
            if (f'shader "textures/{title}/{skin}/material"' not in mesh
                    or tag.encode() not in broken or not images or images != binding_record("damage.mtr", broken)["images"]
                    or any(owners.get(image) != SHARED for image in images)
                    or (index == 0 and (b"parm11" not in broken or b"parm11" in intact))):
                raise ValueError(f"Incorrect turret skin or damage glow in {title}/{skin}")
        loose_lwo_signature(archive.read(f"{folder}/{wreck}.lwo"), tags)
        sounds = archive.read(f"sound/{title}_turrets.sndshd").decode()
        for cue in cues:
            leaf = "weapons/blaster/fire" if cue == "fire" else f"chars/turret/{cue}"
            sample = f"sound/{title}/{leaf}.wav"
            loop = "looping\nnoRandomStart\n" if cue == "move" else ""
            if (sounds.count(f"sound/{title}/turret_{cue}\n{{\n{loop}{sample}\n}}") != 1
                    or not owners.get(sample, "").startswith(f"assets_{title}2")):
                raise ValueError(f"Missing ceiling turret cue in {title}: {cue}")
    if title == "jk2":
        with ZipFile(files["maps_jk2.pk4"]) as archive:
            text = archive.read("maps/jk2/kejim_post.map").decode()
            keys = {"model": name + "_model", "def_turret": name + "_binding", "model2": f"{folder}/{wreck}.lwo",
                    **{f"snd_{cue}": f"sound/{title}/turret_{cue}" for cue in cues}}
            if "kejim_post_turret" in text or any(text.count(f'"{k}" "{v}"') != 6 for k, v in keys.items()):
                raise ValueError("All six Post ceiling turrets must use title bindings")


def check_interface_images(files, owners, title):
    """Interface declarations keep their shader identities and borrow the PK3 winner."""
    prefix = f"textures/{title}/levelshots/"
    if title == "jk3":
        prefix += "mp/"
    shots = [name for name in owners if name.startswith(prefix)
             and re.fullmatch(r"(?:ffa|ctf|duel|siege)[a-z0-9_-]+\.jpg", name[len(prefix):])]
    if len(shots) != (19 if title == "jk2" else 23) or any(
            name.startswith(f"textures/{title}/hud/levelshots/") for name in owners):
        raise ValueError(f"Unexpected {title} arena preview inventory")
    for name in shots:
        if owners[name] != f"assets_{title}0.pk4":
            raise ValueError(f"Wrong retail preview owner for {name}")
    examples = {
        f"materials/{title}/hud_text.mtr": ["jkx/fonts/ergoec.tga"],
        f"materials/{title}_movement.mtr": ["jkx/gfx/damage/shadow.tga", "jkx/gfx/misc/splash.jpg"],
        f"materials/{title}/portraits.mtr": [f"{title}/models/players/bespin_cop/icon_blue.jpg"],
    }
    if title == "jk2":
        if any(name.startswith("textures/jk2/datapad/") for name in owners):
            raise ValueError("Redundant datapad image")
        for folder, stems in (
            ("menus", "cursor1 dp_arrow_l dp_arrow_lon dp_arrow_r dp_arrow_ron"),
            ("hud", "datapad2 prong_off prong_on_w prong_on_i prong_on_f"),
            ("hud", "f_icon_heal f_icon_speed f_icon_push f_icon_pull f_icon_telepathy f_icon_grip f_icon_l1 "
                    "f_icon_levitation f_icon_saber_attack f_icon_saber_defend f_icon_saber_throw"),
        ):
            for stem in stems.split():
                if owners.get(f"textures/jk2/gfx/{folder}/{stem}.tga") != "assets_jk20.pk4":
                    raise ValueError(f"Missing Outcast datapad image {stem}")
        examples["materials/jk2/datapad.mtr"] = [
            f"jkx/gfx/hud/{name}" for name in ("background.tga", "background_i.tga", "background_f.tga",
                                              "static_gold.jpg", "static_green.jpg", "static4.jpg")
        ]
        examples["materials/jk2/classic_icons.mtr"] = [
            "jkx/gfx/2d/battery.tga", "jkx/gfx/2d/numbers/t_zero.tga",
            "jkx/gfx/hud/message_on.tga", "jkx/gfx/hud/i_icon_sentrygun.tga",
        ]
        fixed = (ROOT / "content/jkx/materials/classic_hud.mtr").read_text(encoding="utf8")
        paths = set(re.findall(r'map\s+"?(textures/jk2/gfx/[^"\s]+)', fixed))
        if len(paths) != 51 or any(owners.get(path) != "assets_jk20.pk4" for path in paths):
            raise ValueError("Missing or misplaced Outcast Classic HUD stages")
        if any(f"textures/jk2/classic/{Path(path).name.replace('-', '_')}" in owners for path in paths):
            raise ValueError("Redundant Outcast Classic HUD image")
    if title == "jk3":
        examples.update({
            "materials/jk3/moves.mtr": ["jk3/gfx/menus/datapad2.jpg"],
            "materials/jk3/view_border.mtr": ["jk3/gfx/menus/load_back.jpg"],
            "materials/jk3/saber_menu.mtr": ["jkx/gfx/hud/static_menu.jpg"],
            "materials/jk3/selection.mtr": ["jk3/gfx/menus/mission_back.jpg"],
            "materials/jk3/opening.mtr": ["jk3/menu/video/tc_english.tga"],
        })
    for key, images in examples.items():
        with ZipFile(files[owners[key]]) as archive:
            slots = binding_record(key, archive.read(key))["images"]
        for path in images:
            if f"textures/{path}" not in slots:
                raise ValueError(f"{key} lost retail stage {path}")
        if key.endswith("/classic_icons.mtr") and len(slots) != 16:
            raise ValueError("Incomplete Outcast Classic HUD icons")
        if key.endswith("/selection.mtr") and len(slots) != 512:
            raise ValueError("Incomplete Academy selection images")
        for slot in slots:
            if owners.get(slot) not in {f"assets_{title}0.pk4", SHARED}:
                raise ValueError(f"{key} uses non-retail image {slot}")


def check_scenery(root, title, base):
    """Compare every setup mesh with the effective retail inventory without selecting maps."""
    prefix = "models/map_objects/"
    target = "models/jk3/map_objects/" if title == "jk3" else prefix
    expected = set()
    animated = 0
    with ExitStack() as stack:
        sources = {}
        for path in retail_archives(base, title):
            source = stack.enter_context(ZipFile(path))
            for entry in source.infolist():
                name = entry.filename.casefold().replace("\\", "/")
                if name.startswith(prefix) and name.endswith(".md3"):
                    sources[name] = source, entry
        models = stack.enter_context(ZipFile(root / f"assets_{title}1.pk4"))
        deferred = deferred_scenery(title)
        for name, (source, entry) in sources.items():
            if name in deferred:
                continue
            original = source.read(entry)
            frames = int.from_bytes(original[76:80], "little")
            stem = target + name[len(prefix):-4]
            key = stem + (".md3" if frames > 1 else ".lwo")
            expected.add(key)
            mesh = models.read(key)
            if frames > 1:
                # Only the shader names may change. Frame poses, tags, indices
                # and the rest of each original surface must remain identical.
                animated += 1
                offset = int.from_bytes(original[100:104], "little")
                cursor = 0
                tags = []
                for _ in range(int.from_bytes(original[84:88], "little")):
                    shader = offset + int.from_bytes(original[offset + 92:offset + 96], "little")
                    if mesh[cursor:shader] != original[cursor:shader]:
                        raise ValueError(f"Changed animation data in {key}")
                    tags.append(mesh[shader:shader + 64].split(b"\0")[0])
                    cursor = shader + 64
                    offset += int.from_bytes(original[offset + 104:offset + 108], "little")
                if mesh[cursor:] != original[cursor:]:
                    raise ValueError(f"Changed final surface in {key}")
            else:
                if mesh[:4] != b"FORM" or mesh[8:16] != b"LWO2TAGS":
                    raise ValueError(f"Invalid scenery LWO in {key}")
                tags = list(filter(None, mesh[20:20 + int.from_bytes(mesh[16:20], "big")].split(b"\0")))
            if not tags:
                raise ValueError(f"No surface bindings in {key}")
            declarations = []
            for tag in set(tags):
                match = re.fullmatch(rf"textures/{title}/(md3_[0-9a-f]{{8}}_md3_\d+)/material", tag.decode())
                declaration = models.read(f"materials/{title}/{match[1]}.mtr") if match else b""
                if not match or tag not in declaration:
                    raise ValueError(f"Missing material {tag!r} in {key}")
                declarations.append(declaration)
            if title == "jk3" and name == prefix + "hoth/turret_top.md3":
                if not any(b"blend specularmap" in d and b"turret_top_spec" in d for d in declarations):
                    raise ValueError(f"Missing authored turret highlight in {key}")
            if title == "jk3" and name in (prefix + "korriban/beam_statue.md3", prefix + "rift/crystal_lamp.md3"):
                if not any(b"translucent" in d and b"blend add" in d and b"texgen reflect" in d and
                           b"cubeMap" in d and b"blend diffusemap" not in d for d in declarations):
                    raise ValueError(f"Missing additive crystal shell in {key}")
        actual = {name for name in models.namelist() if name.startswith(target) and name.endswith((".lwo", ".md3"))}
        if actual != expected or (len(expected), animated) != ((144, 2) if title == "jk2" else (412, 15)):
            raise ValueError(f"Unexpected {title} scenery coverage {len(actual)}, {animated} animated")
    return {"static": len(expected) - animated, "animated": animated}


def check_chunk_owners(files, owners, title):
    """Keep the original bank slots and include meshes outside the playable scenes."""
    groups = {"metal1": "metal/metal1", "metal2": "metal/metal2", "white": "metal/wmetal1",
              "rock1": "rock/rock1", "rock2": "rock/rock2", "rock3": "rock/rock3",
              "crate1": "crate/crate1", "crate2": "crate/crate2"}
    root = f"models/{title}/chunks/"
    bank = {f"model_{group}_{slot}": f"{root}{stem}_{slot}.lwo"
            for group, stem in groups.items() for slot in range(1, 5)}
    pack = f"assets_{title}3.pk4"
    key = f"def/{title}/chunks.def"
    effects = {"glassbreak", "metalexplode", "sparkexplode", "grateexplode", "grateexplode_1",
               "grateexplode_2", "grateexplode_3", "ropebreak", "rockbreaklg", "rockbreakmed"}
    paths = {f"effects/{title}/chunks/{leaf}" for leaf in effects}
    with ZipFile(files[pack]) as archive:
        definition = archive.read(key).decode()
        fields = re.findall(r'"(model_\w+)"\s+"([^"]+)"', definition)
        if (len(fields) != len(bank) or dict(fields) != bank or
                definition.split()[:2] != ["entityDef", title + "_chunks"]):
            raise ValueError(f"Incorrect debris bindings in {key}")
        cues = re.findall(r'"fx_(\w+)"\s+"(effects/[^"]+)"', definition)
        if len(cues) != len(paths) or dict(cues) != {leaf: f"effects/{title}/chunks/{leaf}" for leaf in effects}:
            raise ValueError(f"Incorrect graph selection in {key}")
        sounds = archive.read(f"sound/{title}/chunks.sndshd").decode()
        waves = re.findall(r"^\s*(sound/\S+\.wav)\s*$", sounds, re.M)
        if not waves or any(not owners.get(w, "").startswith(f"assets_{title}2") for w in waves):
            raise ValueError(f"Unresolved debris sound in {pack}")
        materials = archive.read(f"materials/{title}/chunks.mtr").decode()
        if title == "jk3":
            paths.update(("effects/jk3/misc/breath", "effects/jk3/misc/waterbreath"))
            materials += archive.read("materials/jk3/misc/breath.mtr").decode()
        for path in paths:
            graph = archive.read(path + ".fx").decode()
            if graph.split()[:2] != ["effect", path]:
                raise ValueError(f"Effect name does not match {path}")
            for material in re.findall(r'material "([^"]+)"', graph):
                if material.startswith(title + "/") and material not in materials:
                    raise ValueError(f"Missing material {material} for {path}")
    for scene, count in ({"kejim_post": 16} if title == "jk2" else {"yavin1": 1, "yavin1b": 2}).items():
        with ZipFile(files[f"maps_{title}.pk4"]) as archive:
            if any(f"/{scene}_chunks" in n or n.endswith(("_weather_breath.fx", "_weather_waterbreath.fx"))
                   for n in archive.namelist()):
                raise ValueError(f"Duplicate campaign effects in {scene}")
            data = archive.read(f"maps/{title}/{scene}.map").decode("latin1")
            if re.findall(r'"def_chunks"\s+"([^"]+)"', data) != [title + "_chunks"] * count:
                raise ValueError(f"Incorrect breakable bindings in {scene}")
            if title == "jk3":
                for leaf in ("breath", "waterbreath"):
                    if re.findall(rf'"fx_{leaf}"\s+"([^"]+)"', data) != [f"effects/jk3/misc/{leaf}"]:
                        raise ValueError(f"Incorrect {leaf} binding in {scene}")
    if title == "jk2":
        with ZipFile(files["assets_jk21.pk4"]) as models:
            for index in range(4):
                suffix = f"_{index}" if index else ""
                key = f"effects/jk2/chunks/grateexplode{suffix}.fx"
                mesh = bank[f"model_metal1_{index + 1}"]
                with ZipFile(files[owners[key]]) as archive:
                    effect = archive.read(key).decode()
                stage = re.search(r'material "([^"]+)" model "' + re.escape(mesh) + '"', effect)
                if not stage or stage[1].encode() + b"\0" not in models.read(mesh):
                    raise ValueError(f"Broken debris material or model binding in {key}")
    expected = set(bank.values()) | {root + f"generic/chunks_{slot}.lwo" for slot in (1, 2)}
    if title == "jk3":
        expected.update(root + f"rock/rock{slot}.lwo" for slot in (4, 5))
    actual = {name for name in owners if name.startswith(root) and name.endswith(".lwo")}
    if actual != expected or any(name.startswith("models/chunks/") for name in owners):
        raise ValueError(f"Unexpected debris inventory for {title}: {sorted(actual ^ expected)}")
    return expected


def check_item_owners(files, owners, title):
    """Every ordinary retail item belongs to the title, even without a placement."""
    expected = set("a_pwr_converter a_shield_converter battery binoculars datapad energy_cell forcegem key "
                   "medpac metallic_bolts power_cell psd psd_sm remote rockets".split())
    expected.update({"bacta"} if title == "jk2" else {"big_bacta", "power_converter"})
    pack = f"assets_{title}1.pk4"
    prefix = f"models/{title}/items/"
    actual = {Path(key).stem for key, owner in owners.items()
              if owner == pack and key.startswith(prefix) and key.endswith(".lwo")}
    if expected != actual:
        raise ValueError(f"{pack} item coverage differs by {sorted(expected ^ actual)}")
    chunks = check_chunk_owners(files, owners, title)
    with ZipFile(files[pack]) as archive:
        pickups = {f"models/{title}/weapons2/{name}.lwo" for name in
                   ("blaster_r/blaster_w", "heavy_repeater/heavy_repeater_w", "merr_sonn/merr_sonn_w")}
        for key in sorted({prefix + stem + ".lwo" for stem in expected} | pickups | chunks):
            if owners.get(key) != pack:
                raise ValueError(f"{key} must come from the PK3 item pass in {pack}")
            mesh = archive.read(key)
            if mesh[:4] != b"FORM" or mesh[8:16] != b"LWO2TAGS":
                raise ValueError(f"Missing native model tags in {key}")
            tags = mesh[20:20 + int.from_bytes(mesh[16:20], "big")]
            if not tags:
                raise ValueError(f"Empty material list in {key}")
            # LWO2 strings include a NUL and padding to the next even byte.
            while tags:
                end = tags.index(0)
                tag = tags[:end].decode("ascii")
                tags = tags[(end + 2) & ~1:]
                pattern = rf"{Path(key).stem}_skin_\d+" if key in pickups else r"md3_[0-9a-f]{8}_md3_\d+"
                match = re.fullmatch(rf"textures/{title}/({pattern})/material", tag)
                if not match:
                    raise ValueError(f"Unexpected material {tag} in {key}")
                material = f"materials/{title}/{match[1]}.mtr"
                if owners.get(material) != pack or tag.encode() not in archive.read(material):
                    raise ValueError(f"Missing model material {material} in {pack}")
    # Check the consumer too. An orphaned item in the right pack cannot
    # satisfy a declaration that still asks for the former flat name.
    if title == "jk2":
        with ZipFile(files["assets_jk23.pk4"]) as archive:
            for weapon, surfaces in (("detpack", (0, 1, 6)), ("tripmine", (0, 10))):
                mesh = archive.read(f"models/jk2/{weapon}_ammo.lwo")
                tags = mesh[20:20 + int.from_bytes(mesh[16:20], "big")]
                for surface in surfaces:
                    stem = f"{weapon}_ammo_md3_{surface}"
                    tag = f"textures/jk2/{stem}/material".encode()
                    if tag not in tags or tag not in archive.read(f"materials/jk2/{stem}.mtr"):
                        raise ValueError(f"Unstable deployable material name {stem}")
        for pack_name, definition in (("assets_jk23.pk4", "def/e11_player.def"),
                                      ("maps_jk2.pk4", "def/jk2_kejim_post_rack.def")):
            with ZipFile(files[pack_name]) as archive:
                if b'"models/jk2/weapons2/blaster_r/blaster_w.lwo"' not in archive.read(definition):
                    raise ValueError(f"{definition} bypasses the retail weapon pickup")
        if {"models/jk2/e11_pickup.lwo", "models/jk2/kejim_post_rack_1.lwo"} & owners.keys():
            raise ValueError("Obsolete E-11 alias in installation")
        consumers = {
            "assets_jk23.pk4": "a_pwr_converter a_shield_converter bacta battery binoculars "
                               "energy_cell key medpac psd psd_sm rockets",
            "maps_jk2.pk4": "energy_cell key medpac",
        }
    else:
        consumers = {"maps_jk3.pk4": "medpac psd psd_sm"}
    for leaf, names in consumers.items():
        required = {prefix + name + ".lwo" for name in names.split()}
        with ZipFile(files[leaf]) as archive:
            for entry in archive.namelist():
                if entry.endswith((".def", ".map")):
                    data = archive.read(entry)
                    required = {path for path in required if path.encode("ascii") not in data}
        if required:
            raise ValueError(f"{leaf} lost item references {sorted(required)}")


def check_audio_owners(files, owners, title):
    """Keep shader names independent of physical, title-qualified sample paths."""
    with ZipFile(files[f"assets_{title}3.pk4"]) as archive:
        check_contact_audio(archive, owners, title, installed=True)
    banks = {"jedi_voices": 199, "npc_voices": 350} if title == "jk2" else {
        "jk3_jaden_fmle": 25 + JADEN_PAIRS, "jk3_jaden_male": 25, "jk3_rosh": 53, "jk3_rosh_boss": 52,
        "jk3_credits": 2, "jk3_classic": 3, "jk3_clash": 3,
        "jk3_moves": 10, "jk3_anim": 71, "jk3_steps": 44,
    }
    if title == "jk2":
        direct = {
            "def/bacta.def": 1, "def/base_security.def": 3, "def/base_tripmine.def": 2, "def/cargo.def": 2,
            "def/mark_droids.def": 3, "def/rack_items.def": 2, "def/shield_pickups.def": 1,
            "effects/jk2/base_crystal_break.fx": 2, "effects/jk2/base_tripmine.fx": 1,
        }
        with ZipFile(files["assets_jk23.pk4"]) as archive:
            for path, count in direct.items():
                samples = re.findall(rb'sound/jk2/[\w./-]+\.wav', archive.read(path))
                if len(samples) != count or any(not owners.get(w.decode("ascii"), "").startswith("assets_jk22")
                                                for w in samples):
                    raise ValueError(f"Unresolved Outcast item or effect in {path}")
        banks.update(ceiling_turret=4, e11_player=4, floor_stations=6, gonk=6,
                     interrogator=7, jk2_remote=1, jk2_sentry=9, mark_droids=10, mouse_actor=8, mouse_motor=1,
                     player_baton=2, player_bowcaster=6, player_bryar=3, player_demp2=6, player_detpack=5,
                     player_disruptor=8, player_flechette=6, player_repeater=5, player_rocket=6, player_thermal=8,
                     player_tripmine=6, probe=7, security_cameras=1, shuttle_guard=7)
        banks.update(force=29, jk2_arena=29, jk2_beam=6, jk2_feedback=5, jk2_targeting=2,
                     minemonster=20, turret_fire=2)
        banks.update(footsteps=12, jk2_animation=49, jk2_mp_splash=4, jk2_victory=1, jk2_movement=40)
    else:
        banks.update(jk3_movement=84, jk3_arena=25, jk3_beam=6, jk3_feedback=2, jk3_targeting=4,
                     jk3_boba_dust=5, jk3_concussion_flight=1, jk3_saber_menu=3, jk3_sabers=32)
        banks["jk3/boss"] = 4
    # Several retail members decode to identical PCM. A hash-only lookup
    # can still select the wrong source and break an independent install.
    bindings = {
        f"{title}_targeting": {"rocket/tick": "weapons/rocket/tick", "rocket/lock": "weapons/rocket/lock"},
        f"{title}_arena": {"interface/talk": "player/talk"},
    }
    if title == "jk3":
        bindings["jk3_sabers"] = {"sab_audio_3": "null", "sab_block1": "weapons/saber/saberblock1",
                                   **{f"sab_hit{i}": f"weapons/saber/saberhit{i}" for i in range(1, 4)}}
        bindings["jk3_boba_dust"] = {f"boba_boot{i}": f"player/footsteps/boot{i}" for i in range(1, 5)}
        bindings["jk3_targeting"].update({"vehicle/tick": "vehicles/weapons/common/tick",
                                          "vehicle/lock": "vehicles/weapons/common/lock"})
    for wave in check_bacta_samples(owners, title):
        if not owners[wave].startswith(f"assets_{title}2"):
            raise ValueError(f"Expected a retail media owner for {wave}")
    for bank, count in banks.items():
        key = f"sound/{bank}.sndshd"
        with ZipFile(files[owners[key]]) as archive:
            text = archive.read(key).decode("utf-8")
            samples = {row.strip() for row in text.splitlines() if row.strip().endswith(".wav")}
        for cue, expected in bindings.get(bank, {}).items():
            blocks = re.findall(rf"^sound/{title}/{re.escape(cue)}\s*\{{([^}}]*)\}}", text, re.M)
            if len(blocks) != 1 or re.findall(r"sound/\S+\.wav", blocks[0]) != [f"sound/{title}/{expected}.wav"]:
                raise ValueError(f"{key} lost the authored sample for {cue}")
        if len(samples) != count:
            raise ValueError(f"{key} has {len(samples)} unique samples, expected {count}")
        for sample in samples:
            if not sample.startswith(f"sound/{title}/") or not owners.get(sample, "").startswith(f"assets_{title}2"):
                raise ValueError(f"{key} does not use a retail media member for {sample}")
    with ZipFile(files[f"maps_{title}.pk4"]) as archive:
        for stem in MAPS[title]:
            check_scene_audio(archive, owners, f"{title}/{stem}")
        for key in archive.namelist():
            if key.endswith(".wav"):
                raise ValueError(f"{title} maps still own a decoded sample: {key}")
            if not key.endswith(".sndshd"):
                continue
            for ref in re.findall(rb"sound/[^\s]+\.wav", archive.read(key)):
                path = ref.decode("ascii")
                if not owners.get(path, "").startswith(f"assets_{title}2"):
                    raise ValueError(f"{key} does not bind installed media for {ref!r}")
    if title == "jk3":
        with ZipFile(files["assets_jk33.pk4"]) as archive:
            for sample in check_academy_samples(archive, owners):
                if not owners[sample].startswith("assets_jk32"):
                    raise ValueError(f"Expected a retail media owner for {sample}")
        keys = VOICE | {f"maps/jk3/{stem}.script" for stem in SCENES}
        keys.update(f"lipsync/jk3_{stem}_captions.lipsync" for stem in SCENES)
        text = {}
        for key in keys:
            with ZipFile(files[owners[key]]) as archive:
                text[key] = archive.read(key).decode("utf-8")
        check_dialogue(text, owners, installed=True)
    obsolete = (f"sound/jkx/{title}/music/",)
    from convert_kejim_campaign import OUTCAST_GAMEPLAY_SOUNDS, PLAYER_SABER_SOUNDS
    samples = set(OUTCAST_GAMEPLAY_SOUNDS + PLAYER_SABER_SOUNDS)
    if len(samples) != 53:
        raise ValueError("Incomplete gameplay and player saber sample set")
    for path in samples:
        sample = path.replace("sound/jk2/", f"sound/{title}/", 1)
        if not owners.get(sample, "").startswith(f"assets_{title}2"):
            raise ValueError(f"Unbound gameplay sample {sample}")
    if title == "jk2":
        key = "sound/player_saber.sndshd"
        with ZipFile(files[owners[key]]) as archive:
            shader = archive.read(key).decode("ascii")
            if set(re.findall(r"sound/[^\s]+\.wav", shader)) != set(PLAYER_SABER_SOUNDS):
                raise ValueError("Outcast player saber bank does not reference its retail samples")
        old = re.compile(r"sound/jk2/(?:binoculars_(?:start|end)|use_bacta|punch[1-4]|lightning_loop|"
                         r"player_(?:pain\d+|pushed[1-3]|saber_jump)|saberhum[2-5]|saberhup[2-9]|"
                         r"enemy_saber_(?:on|off)|bounce[1-3]|saber_(?:catch|swing|block|on|off|hum)|"
                         r"blaster_reflect[1-3]|baton_idle|energy_crackle|use_sentry)\.wav")
        aliases = sorted(filter(old.fullmatch, owners))
        if aliases:
            raise ValueError(f"Obsolete Outcast gameplay sample aliases {aliases}")
    for cue in ("saberspin", "saberspin1", "saberspin2", "saberspin3", "saberhit"):
        sample = f"sound/{title}/weapons/saber/{cue}.wav"
        if not owners.get(sample, "").startswith(f"assets_{title}2"):
            raise ValueError(f"Missing retail saber sample {sample}")
        if title == "jk2" and f"sound/jk2/{cue}.wav" in owners:
            raise ValueError(f"Redundant Outcast saber sample {cue}")
    if title == "jk3":
        obsolete += ("sound/jk3/anim_", "sound/jk3/step_", "sound/jk3/credits_light.wav",
                     "sound/jk3/credits_dark.wav", "sound/jk3/moves_button.wav", "sound/jk3/moves_esc.wav",
                     "sound/jk3/hud_select.wav", "sound/jk3/hud_change.wav", "sound/jk3/noforce.wav")
    for name in owners:
        if name.startswith(obsolete) and name.endswith(".wav"):
            raise ValueError(f"Unnecessary sample alias {name}")


def file_stamp(path):
    stat = path.stat()
    return stat.st_size, stat.st_mtime_ns, stat.st_ino


def player_records(profile, *, seed=False):
    """Track player data separately from the hidden worker's writable directory."""
    player = profile / "setup/player"
    if seed:
        for key, data in (
                ("baseoq4/openQ4Config.cfg", b'seta sensitivity "3.25"\n'),
                ("jkx/savegames/Checkpoint0.save", b"Q9 preservation sentinel\0\xff"),
                ("jkx/savegames/Checkpoint0.txt", b"Q9 checkpoint\n"),
                ("jkx/savegames/Checkpoint0.jpg", b"Q9 thumbnail"),
                ("jkx/savegames/Checkpoint0.save.prev", b"Q9 earlier checkpoint")):
            path = player / key
            path.parent.mkdir(parents=True, exist_ok=True)
            with path.open("xb") as stream:
                stream.write(data)
    return {path.relative_to(player).as_posix(): (file_stamp(path), sha256_file(path))
            for path in player.rglob("*") if path.is_file() and not path.is_symlink()}


def inspect_products(root, titles, install=False, *, mounted=False):
    if (root / UNRELATED).read_bytes() != NOTES:
        raise ValueError(f"Unrelated file modified in {root}")
    files = {path.relative_to(root).as_posix(): path for path in root.rglob("*")
             if path.is_file() and path != root / "jkx-publish.lock"
             and not (mounted and path.relative_to(root).parts[0] in {"_oq4", "generated", "cache"})}
    packs = sorted(name for name in files if name.endswith(".pk4"))
    if mounted:
        for name in list(files):
            leaf, marker, digest = name.partition(".damaged-")
            if (marker and leaf in packs and re.fullmatch("[0-9a-f]{64}", digest)
                    and not files[name].is_symlink() and sha256_file(files[name]) == digest):
                del files[name]
    if not titles:
        if files.keys() != {UNRELATED}:
            raise ValueError(f"Unremoved installation files: {sorted(files.keys() - {UNRELATED})}")
        return dict(sha256={UNRELATED: sha256_file(files[UNRELATED])}, packs={})
    if files.keys() != set(packs) | {UNRELATED, "installation.cfg", "installation.sha256"}:
        raise ValueError(f"Unexpected installation contents: {sorted(files)}")
    indices = (0, 1, 2, 3) if install else (0, 2)
    shared = {SHARED, SHARED_CAMPAIGN} if install else {SHARED}
    if not shared <= files.keys() or any(f"assets_{title}{index}.pk4" not in packs
                                         for title in titles for index in indices):
        raise ValueError(f"Missing retail media packages for {titles}: {packs}")
    digests = {name: sha256_file(path) for name, path in files.items()}
    expected = [f"{digests[name]}  {name}" for name in packs]
    if files["installation.sha256"].read_bytes() != ("\n".join(expected) + "\n").encode("ascii"):
        raise ValueError(f"Incorrect installation checksums at {root}")
    cfg = files["installation.cfg"].read_bytes().decode("ascii")
    versions = re.findall(r'^compat "(jk[23])" "[a-f0-9]{64}"$', cfg, re.MULTILINE)
    if (versions != (sorted(titles) if install else []) or not cfg.startswith("jkxMedia 2\n")
            or not cfg.endswith("\n") or cfg.count("\n") != 1 + len(versions) + len(packs)
            or any(not row.startswith("compat ") for row in cfg.splitlines()[1:1 + len(versions)])):
        raise ValueError(f"Invalid installation compatibility records at {root}")
    records = re.findall(r'^pack "([^"]+)" "[a-f0-9]{64}" "([123])"$', cfg, re.MULTILINE)
    if [name for name, _ in records] != packs:
        raise ValueError(f"Package records disagree with installed files at {root}")
    details = {}
    owners = {}
    for name, consumers in records:
        mask = sum(bit for title, bit in (("jk2", 1), ("jk3", 2))
                   if title in titles and (name in shared or name.startswith(f"assets_{title}")
                                           or (install and name == f"maps_{title}.pk4")))
        if mask != int(consumers):
            raise ValueError(f"Incorrect title ownership for {name} in {titles}")
        with ZipFile(files[name]) as archive:
            count = len(archive.infolist())
            if not count:
                raise ValueError(f"Empty package {name}")
            if install:
                for title in titles:
                    if name == f"maps_{title}.pk4":
                        check_installed_scenes(archive, title)
                for entry in archive.infolist():
                    key = entry.filename
                    if (key != key.lower() or "\\" in key or key.startswith(("jobs/", "q3campaign/"))
                            or key.endswith(".pending") or any(p in {"", ".", ".."} for p in key.split("/"))):
                        raise ValueError(f"Invalid installation member {name}/{key}")
                    if key.endswith(".wav") and not any(
                            key.startswith(f"sound/{title}/") and name.startswith(f"assets_{title}2")
                            for title in titles):
                        raise ValueError(f"Unexpected sample owner {name}/{key}")
                    if key in owners:
                        raise ValueError(f"Duplicate installation path {key} in {owners[key]} and {name}")
                    if key.startswith("maps/") and not entry.file_size:
                        raise ValueError(f"Empty map output {key} in {name}")
                    owners[key] = name
        details[name] = dict(bytes=files[name].stat().st_size, members=count)
    if install:
        # Both standalone titles must retain these stages if the other title is removed.
        disintegration = "materials/jk2/disintegration.mtr"
        with ZipFile(files[SHARED_CAMPAIGN]) as archive:
            stages = {
                "materials/jk2/medium_explosion.mtr": (15, 9),
                "materials/jk2/probe_explosion.mtr": (20, 13),
                "materials/jk2/ceiling_turret.mtr": (18, 12),
                "materials/jk2/goggles.mtr": (5, 5),
            }
            if set(archive.namelist()) != stages.keys() | {disintegration, "effects/jk2/disruptor_death_smoke.fx",
                                                          *CHAIR_PHASES}:
                raise ValueError("Unexpected shared campaign membership")
            phases = set()
            for path in CHAIR_PHASES:
                data = archive.read(path)
                if owners.get(path) != SHARED_CAMPAIGN or not data:
                    raise ValueError(f"Missing shared chair phase {path}")
                phases.add(hashlib.sha256(data).digest())
            if len(phases) != len(CHAIR_PHASES) or any(
                    key.startswith(("textures/jk2/turret_chair_skin_0/emission_",
                                    "textures/jk3/turret_chair_skin_0/emission_")) for key in owners):
                raise ValueError("Expected 16 distinct shared chair phases with no title copies")
            inputs = {}
            for stage, counts in stages.items():
                bindings = binding_record(stage, archive.read(stage))["images"]
                if ((len(bindings), len(set(bindings))) != counts or
                        any(owners.get(image) != SHARED or not image.startswith("textures/jkx/gfx/")
                            for image in bindings)):
                    raise ValueError(f"{stage} must use verified shared retail images")
                inputs[stage] = set(bindings)
            sparks = inputs["materials/jk2/medium_explosion.mtr"] & inputs["materials/jk2/probe_explosion.mtr"]
            if len(set.union(*inputs.values())) != 38 or sparks != {"textures/jkx/gfx/misc/spark.jpg"}:
                raise ValueError("Probe and medium explosion stages must share the retail spark")
            images = binding_record(disintegration, archive.read(disintegration))["images"]
        expected = ["textures/jkx/gfx/effects/" + name for name in
                    ("burn.tga", "alpha_smoke2.tga", "black_smoke2.tga", "whiteflare.jpg")]
        if images != expected or any(owners.get(image) != SHARED for image in images):
            raise ValueError("Disintegration must resolve entirely from shared retail images")
        obsolete = ("textures/jk2/probe_death/", "textures/jk2/med_explode/",
                    "textures/jk2/turret_impact/", "textures/jk2/goggles/")
        if any(name.startswith(obsolete) for name in owners):
            raise ValueError("Obsolete explosion or optics image copies")
        mask = "materials/jk2/goggles_mask.mtr"
        if ("jk2" in titles) != (mask in owners):
            raise ValueError("Outcast owns the light amplification mask")
        if mask in owners:
            with ZipFile(files[owners[mask]]) as archive:
                image = "textures/jk2/gfx/2d/amp_mask.tga"
                if owners.get(image) != "assets_jk20.pk4" or binding_record(mask, archive.read(mask))["images"] != [image]:
                    raise ValueError("Unexpected Outcast optics mask binding")
        check_install_paths(owners, titles)
        coverage = check_scenery_coverage(files, owners, titles)
        check_reflections(files, owners, titles)
        if "jk2" in titles:
            check_kejim_media(files, owners)
            with ZipFile(files["maps_jk2.pk4"]) as post:
                check_masks(post, post.read("maps/jk2/kejim_post.map"))
        for title in titles:
            check_campaign_objectives(files, title)
            check_sky(files, owners, title)
            check_audio_owners(files, owners, title)
            check_item_owners(files, owners, title)
            check_stage_images(files, owners, title)
            check_interface_images(files, owners, title)
            check_effect_images(files, owners, title)
            check_emplaced(files, owners, title)
            check_scene_bindings(files, owners, title)
            check_ceiling_turret(files, owners, title)
        if "jk3" in titles:
            bank = "sound/jk3_melee.sndshd"
            with ZipFile(files[owners[bank]]) as archive:
                sounds = archive.read(bank)
            for i in range(1, 6):
                path = f"sound/jk3/weapons/melee/kick{i}.wav"
                if not owners.get(path, "").startswith("assets_jk32") or path.encode("ascii") not in sounds:
                    raise ValueError(f"{bank} does not bind retail media {path}")
            for i in range(1, 5):
                leaf = f"punch{i}.wav"
                path = "sound/jk3/weapons/melee/" + leaf
                if (not owners.get(path, "").startswith("assets_jk32")
                        or "sound/jk3/melee/" + leaf in owners
                        or "sound/jk3/anim_weapons_melee_" + leaf in owners):
                    raise ValueError(f"Expected a single retail media owner for {path}")
                for key in ("def/jk3_jaden.def", "sound/jk3_anim.sndshd", "sound/jk3_melee.sndshd"):
                    with ZipFile(files[owners[key]]) as archive:
                        if path.encode("ascii") not in archive.read(key):
                            raise ValueError(f"{key} does not use {path}")
    return dict(sha256=digests, packs=details, sceneryCoverage=coverage if install else None)


def audit_media_copies(root, packs, logs, kind):
    """Find redundant bytes for review. Only the native importer can decide which source to use."""
    suffixes = {"image": (".jpg", ".jpeg", ".tga", ".png"), "sample": (".wav",), "video": (".roq",)}[kind]
    candidates = defaultdict(list)
    remaining = []
    with ExitStack() as stack:
        for name in sorted(packs):
            archive = stack.enter_context(ZipFile(root / name))
            for entry in archive.infolist():
                if not entry.filename.endswith(suffixes):
                    continue
                # GUI materials can carry an image outside textures/. Identify
                # the title from its pack, independent of the consumer's path.
                title = name.split("_")[1][:3]
                source_pack = (name in {"assets_jk20.pk4", "assets_jk30.pk4", SHARED} if kind == "image"
                               else name.startswith(("assets_jk22", "assets_jk32")))
                if source_pack:
                    candidates[entry.CRC, entry.file_size].append((archive, entry, title))
                else:
                    remaining.append((name, archive, entry, title))
        rows = []
        for name, archive, entry, title in remaining:
            # CRC and length are just an index. Avoid reading unmatched large
            # derivatives, then compare the actual bytes for every candidate.
            group = candidates.get((entry.CRC, entry.file_size), ())
            data = archive.read(entry) if group else None
            matches = sorted(other.filename for pack, other, owner in group
                             if owner in (title, "jkx") and pack.read(other) == data)
            rows.append(dict(pack=name, path=entry.filename, bytes=entry.file_size, matches=matches))
    (logs / f"{kind}-copies.json").write_text(json.dumps(rows, indent=2) + "\n", encoding="utf-8")
    matched = [row for row in rows if row["matches"]]
    return dict(reviewed=len(rows), identical=len(matched), bytes=sum(row["bytes"] for row in matched),
                ambiguous=sum(len(row["matches"]) > 1 for row in matched))


def launch(q4, profile, cache, logs, label, command, *, timeout=1200):
    # Independent qualification workers each own a separate writable profile.
    command = ["+set", "win_allowMultipleInstances" if os.name == "nt" else "sys_allowMultipleInstances", "1", *command]
    engine = profile / f"jkx/logs/{label}.log"
    print(label, flush=True)
    start = time.monotonic()
    try:
        text = native_run(CLIENT, RUNTIME, q4, profile, cache, label, command, timeout, render_api="vulkan")
    finally:
        elapsed = time.monotonic() - start
        for path in (engine, profile / f"{label}-process.log"):
            if path.is_file() and not path.is_symlink():
                shutil.copyfile(path, logs / path.name)
    if re.search(r"extra commands were ignored|(?:FATAL )?ERROR:", text, re.I):
        raise RuntimeError(f"Check worker diagnostics in {logs / engine.name}")
    return engine.read_text(encoding="utf-8", errors="replace"), dict(
        seconds=round(elapsed, 3), command=command, module=sha256_file(selected_game_module(text, RUNTIME)))


def check_item_reuse(log, title):
    chunks = re.search(rf"jkxQ3Convert: {title} reused (\d+) retail chunk bindings", log)
    if not chunks or int(chunks[1]) != 32:
        raise ValueError(f"{title} did not reuse its complete debris banks")
    match = re.search(rf"jkxQ3Convert: {title} reused (\d+) retail item bindings", log)
    if not match or not int(match[1]):
        raise ValueError(f"{title} did not consume the PK3 item bindings during scene export")
    return int(match[1])


def check_audio_reuse(log, title):
    bound = re.search(rf"jkxQ3Convert: {title} bound (\d+) direct retail samples", log)
    if not bound or int(bound[1]) < (922 if title == "jk2" else 1796):
        raise ValueError(f"Missing direct {title} voice bindings to the installed sound volumes")
    match = re.search(rf"jkxQ3Convert: {title} reused (\d+) decoded samples, (\d+) independent conversions", log)
    if not match or not int(match[1]) or "could not reuse verified audio" in log:
        raise ValueError(f"{title} did not consume verified media during campaign export")
    return {"direct": int(bound[1]), "reused": int(match[1]), "independent": int(match[2])}


def worker(q4, base, profile, logs, label, title, titles, install=False):
    mode = "remove" if base is None else "pack-install" if install else "pack"
    command = ["+set", "jkx_worker", "1", "+jkxQ3Convert", "--title", title, mode]
    if base is not None:
        command.append(str(base))
    log, result = launch(q4, profile, profile / "cache", logs, label, command)
    if f"jkxQ3Convert: {mode} failed for {title}" in log:
        raise RuntimeError(f"Check worker diagnostics in {logs / (label + '.log')}")
    if any((profile / "jkx").rglob("*.pending")):
        raise RuntimeError(f"{label} left pending files")
    if install:
        if base is not None:
            result["audio"] = check_audio_reuse(log, title)
            result["items"] = check_item_reuse(log, title)
            result["scenery"] = check_scenery(profile / "jkx/products", title, base)
        loose = [key for key, _ in scene_files(profile / "jkx")]
        if loose:
            raise RuntimeError(f"{label} left loose files: {loose[:5]}")
    result.update(inspect_products(profile / "jkx/products", titles, install))
    print(label, result["seconds"], "seconds", result["packs"], flush=True)
    return result


def check_binding_changes(changes, records, expected, owners, installed, relocated):
    """Allow ownership moves only when every displaced stage still uses the same bytes."""
    moved = {}
    for key, actual in changes.items():
        record = records.get(key)
        if not record or record["sha256"] != expected[key]:
            raise ValueError(f"Regenerate independent references with binding data for {key}")
        original = record["binding"]
        if key.endswith(".files"):
            continue
        if key.endswith(".sky.json"):
            if actual != original:
                raise ValueError(f"Sky metadata changed for {key}")
            continue
        if original["syntax"] != actual["syntax"]:
            raise ValueError(f"Material syntax changed for {key}")
        for old, new in zip(original["images"], actual["images"], strict=True):
            if old == new:
                continue
            match = re.fullmatch(r"textures/(jk[23])/.+\.(?:jpg|png|tga)", old)
            if (not match or not new.startswith((f"textures/{match[1]}/", "textures/jkx/"))
                    or old not in expected or old in owners or
                    installed.get(new) != expected[old] or moved.setdefault(old, new) != new):
                raise ValueError(f"Changed image for {key}: {old} -> {new}")
    for key, actual in changes.items():
        if not key.endswith(".files"):
            continue
        prior = records[key]["binding"]["paths"]
        # Loose receipts include dependencies now owned by the image and
        # item packs. The model itself stays listed even when prebound.
        borrowed = {path for path in prior if path in moved or path in installed or path in relocated
                    or (path.startswith(("source/", "materials/")) and owners.get(path) in
                        {"assets_jk21.pk4", "assets_jk31.pk4"})}
        paths = actual["paths"]
        if (not set(prior) - set(paths) <= borrowed or not set(paths) <= set(prior)
                or set(paths) & relocated or len(set(paths)) != len(paths) or not set(paths) <= owners.keys()):
            raise ValueError(f"Invalid ownership list {key}")
    return moved


def effect_comparisons(expected):
    """Match loose, per-scene declarations to the one installed title bank."""
    for title, scenes in (("jk2", ("kejim_post",)), ("jk3", SCENES)):
        for scene in scenes:
            if f"maps/{title}/{scene}.map" not in expected:
                continue
            for folder, ext in (("def", "def"), ("sound", "sndshd"), ("materials", "mtr")):
                yield title, scene, f"{folder}/{title}/{scene}_chunks.{ext}", f"{folder}/{title}/chunks.{ext}"
            prefix = f"effects/{title}/{scene}_chunks_"
            for name in expected:
                if name.startswith(prefix) and name.endswith(".fx"):
                    yield title, scene, name, f"effects/{title}/chunks/{name[len(prefix):]}"
            if title == "jk2":
                for old, new in turret_outputs():
                    yield title, scene, old, new
                for path in chair_outputs():
                    old = path.replace("turret_chair_idle_sp", "turret_chair_idle")
                    yield title, scene, old.replace("turret_chair", "kejim_post_emplaced"), path
            if title == "jk3":
                yield title, scene, f"materials/jk3/{scene}_weather.mtr", "materials/jk3/misc/breath.mtr"
                for leaf in ("breath", "waterbreath"):
                    yield title, scene, f"effects/jk3/{scene}_weather_{leaf}.fx", f"effects/jk3/misc/{leaf}.fx"


def loose_effect_signature(data, title, scene):
    # Compare in memory only. Reverse the installed declaration and chair
    # product names while retaining retail inputs and numerical values.
    tag = title.encode()
    stem = scene.encode()
    if title == "jk2" and scene == "kejim_post":
        data = data.replace(b"jk2_turret_canon", b"jk2_kejim_post_turret_g2")
        data = data.replace(b"models/jk2/turret_canon_idle.md5anim", b"models/jk2/kejim_post_turret_g2_idle.md5anim")
        data = data.replace(b"jk2/base_ceiling_turret_damage", b"jk2/kejim_post_turret_damage")
        data = data.replace(b"jk2/base_ceiling_turret", b"jk2/kejim_post_turret_g2")
        for cue in (b"startup", b"ping", b"move", b"fire", b"shutdown"):
            data = data.replace(b"sound/jk2/turret_" + cue, b"sound/jk2/kejim_post_turret_" + cue)
        data = data.replace(b"models/jk2/turret_chair_idle_sp.md5anim", b"models/jk2/turret_chair_idle.md5anim")
        data = data.replace(b"jk2_turret_chair", b"jk2_kejim_post_emplaced")
        data = data.replace(b"jk2/turret_chair", b"jk2/kejim_post_emplaced")
    data = data.replace(tag + b"_chunks", tag + b"_" + stem + b"_chunks")
    data = data.replace(b"effects/" + tag + b"/chunks/", b"effects/" + tag + b"/" + stem + b"_chunks_")
    data = data.replace(tag + b"/chunks_", tag + b"/" + stem + b"_chunks_")
    if title == "jk3":
        data = data.replace(b"jk3_misc_breath_", b"jk3_" + stem + b"_weather_breath_")
        for leaf in (b"breath", b"waterbreath"):
            data = data.replace(b"jk3/misc/" + leaf, b"jk3/" + stem + b"_weather_" + leaf)
    return data


def compare_exports(root, packs, outcast, academy):
    """Compare finished installation members even when ownership moved to media or a shared pack."""
    expected, merged, wanted = {}, set(), set()
    records, changes, installed = {}, {}, {}
    manifests = ([outcast] if outcast else []) + ([academy / f"{stem}.json" for stem in SCENES] if academy else [])
    for manifest in manifests:
        sidecar = manifest.with_suffix(".bindings.json")
        if sidecar.exists():
            records.update(json.loads(sidecar.read_text(encoding="utf-8")))
    if outcast:
        expected = json.loads(outcast.read_text(encoding="utf-8"))
        # The loose base rig writes raw MD3 normals. Installed bindings use
        # Post's normalized normals. Check both versions exactly, then also
        # compare the installed wreck to Post after reversing material tags.
        wreck = "models/jk2/base_ceiling_turret_damage.lwo"
        if expected[wreck] != "429f784b30e28ae3bf26a3e1ff23b77e729f019b3333730b1cc3a457fd9c735e":
            raise ValueError("Unexpected standalone ceiling turret wreck")
        expected[wreck] = "8723793cb6caf14e0a5ea587d824f970d5f0a1f02d21c0b876f77d5336dc84c8"
        for stem in MAPS["jk2"]:
            if f"maps/jk2/{stem}.map" not in expected:
                raise ValueError(f"Incomplete Outcast reference for {stem}")
    if academy:
        first, second = [json.loads((academy / f"{stem}.json").read_text(encoding="utf-8")) for stem in SCENES]
        merged = {WIND, SPRITES}
        common = first.keys() & second.keys()
        if not VOICE <= common or {k for k in common if first[k] != second[k]} != merged | MOVIES:
            raise ValueError("Unexpected Academy reference conflicts")
        for key, digest in (first | second).items():
            if expected.setdefault(key, digest) != digest:
                raise ValueError(f"Different cross-title references for {key}")
        wanted.update(merged | VOICE)
        for stem in SCENES:
            wanted.update((f"maps/jk3/{stem}.script", f"maps/jk3/{stem}.foliage", f"lipsync/jk3_{stem}_captions.lipsync"))
    owners, text = {}, {}
    media = list(kejim_media()) if outcast else []
    videos = {new for _, new, _ in media if new.endswith(".roq")}
    declarations = {key for _, _, key in media}
    for pack in packs:
        with ZipFile(root / pack) as archive:
            for entry in archive.infolist():
                key = entry.filename
                if (pack in {"assets_jk20.pk4", "assets_jk30.pk4", SHARED} and key.startswith("textures/")
                        or key in videos and re.fullmatch(r"assets_jk22(?:_\d+)?\.pk4", pack)):
                    with archive.open(entry) as stream:
                        installed[key] = hashlib.file_digest(stream, "sha256").hexdigest()
                if key not in expected:
                    continue
                if key in owners:
                    raise ValueError(f"Duplicate campaign member {key}")
                owners[key] = pack
                if key in wanted:
                    text[key] = archive.read(entry).decode("utf-8")
                if key not in merged:
                    if key.endswith(".rules.sha256"):
                        receipt = check_rule_receipt(archive, key[5:-len(".rules.sha256")], installed=True)
                        if hashlib.sha256(receipt).hexdigest() != expected[key]:
                            raise ValueError(f"Installed map rules differ from campaign export: {key}")
                        continue
                    if key in declarations:
                        data = archive.read(entry)
                        for old, new, material in media:
                            if material == key:
                                if data.count(new.encode()) != 1 or old.encode() in data:
                                    raise ValueError(f"Missing retail binding {new} in {key}")
                                data = data.replace(new.encode(), old.encode())
                        if hashlib.sha256(data).hexdigest() != expected[key]:
                            raise ValueError(f"Changed Kejim material beyond media paths: {key}")
                        continue
                    if key.endswith(".map"):
                        title, scene = key[5:-4].split("/")
                        data = loose_effect_signature(archive.read(entry), title, scene)
                        data = loose_scene_signature(data, title, scene)
                        if hashlib.sha256(data).hexdigest() != expected[key]:
                            raise ValueError(f"Changed map beyond verified media references in {key}")
                        continue
                    with archive.open(entry) as stream:
                        if hashlib.file_digest(stream, "sha256").hexdigest() != expected[key]:
                            if not key.endswith((".mtr", ".sky.json", ".files")):
                                raise ValueError(f"Installed output differs from campaign export: {pack}/{key}")
                            data = archive.read(entry)
                            if key == "materials/jk2/turret_chair_skin_0.mtr":
                                data = loose_chair_material(data)
                            changes[key] = binding_record(key, data)
    relocated = set()
    if outcast:
        # Loose base and Post independently generated the same phases. Require
        # both references to match the one installed byte stream, frame by frame.
        with ZipFile(root / SHARED_CAMPAIGN) as archive:
            for path in CHAIR_PHASES:
                digest = hashlib.sha256(archive.read(path)).hexdigest()
                for stem in ("turret_chair", "kejim_post_emplaced"):
                    old = path.replace("jkx/turret_chair", f"jk2/{stem}")
                    if old in owners or expected.get(old) != digest:
                        raise ValueError(f"Changed chair phase {old} -> {path}")
                    relocated.add(old)
    with ExitStack() as stack:
        banks = {}
        for title, scene, old, new in effect_comparisons(expected):
            pack = f"assets_{title}3.pk4"
            if old in owners or old not in expected:
                raise ValueError(f"Unexpected effect ownership for {old}")
            if pack not in banks:
                banks[pack] = stack.enter_context(ZipFile(root / pack))
            data = banks[pack].read(new)
            if new == "materials/jk2/turret_chair_skin_0.mtr":
                data = loose_chair_material(data)
            if old == "models/jk2/kejim_post_turret_damage.lwo":
                data = loose_lwo_signature(data, {
                    f"textures/jk2/base_ceiling_turret_damage_md3_{i}/material":
                    f"textures/jk2/kejim_post_turret_damage_md3_{i}/material" for i in (0, 2)})
            elif not old.endswith((".tga", ".md5anim", ".shader", ".image")):
                data = loose_effect_signature(data, title, scene)
            if hashlib.sha256(data).hexdigest() != expected[old]:
                if not old.endswith(".mtr"):
                    raise ValueError(f"Changed declaration in {old} -> {new}")
                changes[old] = binding_record(old, data)
            owners[old] = pack
            relocated.add(old)
    effects = len(relocated)
    compare_scene_bindings(root, expected, owners, changes, relocated)
    scenery = len(relocated) - effects
    before = len(relocated)
    if outcast:
        compare_masks(root, expected, owners, changes, relocated)
        declarations.update(f"materials/jk2/kejim_post{suffix}.mtr" for suffix in LIGHT_MATERIALS)
    if academy:
        compare_sky(root, expected, owners, changes, relocated)
    compare_reflections(root, expected, owners, changes, relocated)
    derived = len(relocated) - before
    for old, new, material in media:
        if (old in owners or material not in owners or old not in expected
                or installed.get(new) != expected[old]):
            raise ValueError(f"Changed Kejim media {old} -> {new}")
        relocated.add(old)
    moved = check_binding_changes(changes, records, expected, owners, installed, relocated)
    if academy:
        # The two scene materials merge into one declaration set. Validate
        # each extensionless image against its independent loose digest.
        sprites = check_sprite_images(text[SPRITES], owners | installed, installed=True)
        for old, new in sprites.items():
            if old not in expected or installed.get(new) != expected[old]:
                raise ValueError(f"Changed sprite image {old} -> {new}")
        moved.update(sprites)
    accounted = owners.keys() | moved.keys() | relocated
    if accounted != expected.keys():
        raise ValueError(f"Missing campaign members: {sorted(expected.keys() - accounted)[:10]}")
    if academy:
        check_unions(text, owners | installed, installed=True)
    return dict(identical=sum(k not in merged and k not in changes and k not in relocated and not k.endswith(".map")
                              and k not in declarations for k in owners), merged=len(merged), relocated_effects=effects,
                relocated_scenery=scenery, relocated_derived=derived, relocated_kejim_media=len(media),
                relocated_images=len(moved), reviewed_bindings=len(changes),
                maps=sum(k.endswith(".map") for k in owners), scripts=sum(k.endswith(".script") for k in owners),
                models=sum(k.endswith((".lwo", ".md5mesh")) for k in owners))


def prepared_outputs(setup, name):
    maps = setup / "maps"
    outputs = {}
    for path in maps.glob(f"*/jkx/maps/{name}.proc"):
        directory = path.parents[3]
        files = [path.with_suffix(ext) for ext in (".proc", ".cm", ".aas32")]
        if path.with_suffix(".lin").exists() or not all(p.is_file() and p.stat().st_size for p in files):
            raise ValueError(f"Incomplete compiled map at {path}")
        if path.with_suffix(".map").exists():
            raise ValueError(f"Compilation copied or re-exported the source map at {path}")
        geometry = set()
        for file in files:
            with file.open("rb") as stream:
                # PROC, CM and AAS share the geometry CRC after the format header.
                geometry.add(int(stream.read(128).split()[2]))
        if len(geometry) != 1:
            raise ValueError(f"Compiled geometry CRC mismatch at {path}")
        receipt = directory / "done-0"
        manifest = directory / "manifest"
        if receipt.read_text(encoding="ascii") != directory.name or not manifest.is_file():
            raise ValueError(f"Incomplete compiler receipt at {directory}")
        files.extend((receipt, manifest))
        for file in files:
            outputs[file.relative_to(setup).as_posix()] = dict(sha256=sha256_file(file), mtime_ns=file.stat().st_mtime_ns)
    if not outputs:
        raise ValueError(f"No compiled .proc/.cm/.aas32 for {name} under {maps}")
    return outputs


def bad_digest(record):
    return (b"0" if record[:1] != b"0" else b"1") + record[1:]


@contextmanager
def temporary_damage(profile, source, replacement):
    # Keep the original outside automatic cleanup so even a failed restoration
    # cannot delete the user's copy. Never edit or copy the installed PK4s.
    original = profile / f"original-{source.name}-{time.time_ns()}"
    if source.is_symlink() or source.resolve(strict=True) != source or original.exists():
        raise ValueError(f"Unsafe test target: {source}")
    source.rename(original)
    try:
        if replacement is not None:
            with source.open("xb") as stream:
                stream.write(replacement)
        yield
    finally:
        original.replace(source)


@contextmanager
def compiled_fixture(profile, directory):
    # The native publisher swaps the old generation into pending-*-previous.
    # Retire only the test copy we can identify, never an earlier backup.
    setup = profile / "setup"
    original = profile / f"original-{directory.name}-{time.time_ns()}"
    if (directory.resolve(strict=True) != directory or original.exists()
            or any(p.is_symlink() for p in directory.rglob("*"))):
        raise ValueError(f"Unsafe compiled fixture target: {directory}")
    with tempfile.TemporaryDirectory(prefix="repair-", dir=profile) as tmp:
        scratch = Path(tmp)
        trial = scratch / "copy"
        shutil.copytree(directory, trial)
        identities = [trial.stat()]
        directory.rename(original)
        try:
            trial.rename(directory)
            yield identities
        finally:
            if directory.exists():
                directory.rename(scratch / "result")
            original.rename(directory)
            for backup in setup.glob("pending-*-previous"):
                if backup.is_symlink():
                    continue
                current = backup.stat()
                if any((current.st_dev, current.st_ino) == (s.st_dev, s.st_ino) for s in identities):
                    backup.rename(scratch / backup.name)


def check_compiled_manifest(directory, name):
    rows = (directory / "manifest").read_bytes().splitlines(keepends=True)
    key = directory.name.encode("ascii")
    if not rows or rows[0].strip() != key or rows[-1].strip() != b"complete " + key:
        raise ValueError(f"Invalid manifest markers for {name}")
    indices = {}
    for suffix in ("proc", "cm", "aas32"):
        leaf = f"maps/{name}.{suffix}"
        digest = sha256_file(directory / "jkx" / leaf)
        matches = [i for i, line in enumerate(rows) if line.rstrip().endswith(f'"{leaf}"'.encode("ascii"))]
        if len(matches) != 1 or rows[matches[0]].strip() != f'{digest} "{leaf}"'.encode("ascii"):
            raise ValueError(f"Expected exactly one current compiled manifest entry for {leaf}")
        indices[suffix] = matches[0]
    return rows, indices


def negative_preparation(q4, profile, logs, summary, name):
    setup = profile / "setup"
    cache = setup / "content"
    root = cache / "jkx"
    command = ["+set", "jkx_configured", "1", "+jkxPrepareMap", name]
    before = prepared_outputs(setup, name)
    manifest, = (setup / key for key in before if key.endswith("/manifest"))
    directory = manifest.parent
    rows, indices = check_compiled_manifest(directory, name)
    pack = "maps_" + name.split("/", 1)[0] + ".pk4"
    sums = root / "installation.sha256"
    checksum = sums.read_bytes()
    record = f'{summary["workers"]["offline"]["sha256"][pack]}  {pack}'.encode("ascii")
    if checksum.count(record) != 1:
        raise ValueError(f"Expected one scene digest for {pack}")
    for case in ("checksum", "stale", "duplicate"):
        label = f"{case}_{name.replace('/', '_')}_{time.time_ns()}"
        if case == "checksum":
            with temporary_damage(profile, sums, checksum.replace(record, bad_digest(record))):
                log, result = launch(q4, profile, cache, logs, label, command)
            if (f"JKX missing, duplicate or stale scene input {pack}" not in log
                    or f"JKX prepared {name}" in log or prepared_outputs(setup, name) != before):
                raise ValueError(f"Expected rejection of invalid scene checksum for {pack}")
        else:
            damaged = rows.copy()
            proc = rows[indices["proc"]]
            if case == "stale":
                damaged[indices["proc"]] = bad_digest(proc)
            else:
                # Preserve the record count while omitting one required file.
                damaged[indices["cm"]] = proc
            with compiled_fixture(profile, directory):
                manifest.write_bytes(b"".join(damaged))
                receipt = directory / "done-0"
                old = receipt.stat().st_mtime_ns
                log, result = launch(q4, profile, cache, logs, label, command)
                if f"JKX prepared {name}" not in log or receipt.stat().st_mtime_ns == old:
                    raise ValueError(f"Expected a fresh compile after {case} manifest entry for {name}")
                check_compiled_manifest(directory, name)
                result["outputs"] = prepared_outputs(setup, name)
        if sums.read_bytes() != checksum or prepared_outputs(setup, name) != before:
            raise ValueError(f"Fixture failed to restore {name} after {case}")
        summary["workers"][label] = result
        (logs / "summary.json").write_text(json.dumps(summary, indent=2, sort_keys=True) + "\n", encoding="utf-8")
        print(name, case, "passed", result["seconds"], "seconds", flush=True)


@contextmanager
def staged_grids(source):
    """Reserve only the absent release archive and remove only our own copy."""
    target = RUNTIME / "lighting/grids.pk4"
    created = not target.parent.exists()
    digest = sha256_file(source)
    identity = None
    copied = False
    if target.parent.is_symlink() or target.parent.resolve() != target.parent:
        raise ValueError(f"Unsafe lighting directory: {target.parent}")
    if created:
        target.parent.mkdir()
    try:
        with source.open("rb") as src, target.open("xb") as dst:
            identity = target.stat()
            shutil.copyfileobj(src, dst)
        copied = True
        yield
    finally:
        if identity:
            current = target.lstat()
            if ((current.st_dev, current.st_ino) != (identity.st_dev, identity.st_ino)
                    or not target.is_file() or (copied and sha256_file(target) != digest)):
                raise ValueError(f"Lighting archive changed during the fixture: {target}")
            target.unlink()
        if created and not any(target.parent.iterdir()):
            target.parent.rmdir()


def check_cached_lighting(q4, profile, logs, summary):
    from package_jkx_windows import build_lighting

    setup = profile / "setup"
    name = "jk2/pit"
    member = f"maps/{name}.lightgridpack"
    before = prepared_outputs(setup, name)
    directory, = ((setup / key).parent for key in before if key.endswith("/manifest"))
    grid = directory / "jkx" / member
    baked = directory / "done--1"
    geometry = {key: value["sha256"] for key, value in before.items() if not key.endswith("/manifest")}

    def prepare(case, expected):
        label = f"lighting_{case}_{time.time_ns()}"
        command = ["+set", "jkx_configured", "1", "+jkxPrepareMap", name]
        if case == "bake":
            command.append("bake")
        log, result = launch(q4, profile, setup / "content", logs, label, command,
                             timeout=5400 if case == "bake" else 1200)
        if f"JKX prepared {name}" not in log or "JKX preparation failed" in log:
            raise RuntimeError(f"Lighting preparation failed: {logs / (label + '.log')}")
        refreshing = f"JKX reusing compiled geometry for {name}" in log
        if refreshing != (case != "reuse"):
            raise ValueError(f"Unexpected geometry cache behavior during lighting {case}")
        if case == "mismatch" and f"Skipping lighting for {name} because the converted map changed" not in log:
            raise ValueError("Missing rejection of the mismatched lighting index")
        outputs = prepared_outputs(setup, name)
        if geometry != {key: value["sha256"] for key, value in outputs.items() if not key.endswith("/manifest")}:
            raise ValueError(f"Lighting {case} altered compiled products")
        rows, _ = check_compiled_manifest(directory, name)
        actual = sha256_file(grid) if grid.is_file() else None
        if case == "bake":
            if not actual or baked.read_text(encoding="ascii") != directory.name:
                raise ValueError("Missing local Pit bake receipt")
        elif actual != expected or baked.exists() or grid.with_suffix(".lightgrid").exists():
            raise ValueError(f"Unexpected lighting after {case}: {actual}")
        entries = [row.strip() for row in rows if row.strip().endswith(f'"{member}"'.encode("ascii"))]
        if entries != ([f'{actual} "{member}"'.encode("ascii")] if actual else []):
            raise ValueError(f"Stale lighting manifest after {case}")
        result.update(grid=actual, outputs=outputs)
        summary["workers"][label] = result
        (logs / "summary.json").write_text(json.dumps(summary, indent=2, sort_keys=True) + "\n", encoding="utf-8")
        print("Pit lighting", case, result["seconds"], "seconds", flush=True)
        return outputs

    if not baked.exists():
        prepare("bake", None)
    local = prepared_outputs(setup, name)
    digest = sha256_file(grid)
    with tempfile.TemporaryDirectory(prefix="lighting-", dir=profile) as tmp:
        release = Path(tmp) / "grids.pk4"
        mismatch = Path(tmp) / "mismatch.pk4"
        build_lighting(release, [name], setup)
        with ZipFile(setup / "content/jkx/maps_jk2.pk4") as maps:
            scene = hashlib.sha256(maps.read(f"maps/{name}.map")).hexdigest()
        with ZipFile(release) as archive, ZipFile(mismatch, "x") as damaged:
            record = f'grid "{name}" "{scene}" "{digest}" "{member}"\n'.encode("ascii")
            if archive.read("index.cfg") != record:
                raise ValueError("Unexpected release lighting index")
            damaged.writestr("index.cfg", record.replace(scene.encode(), bad_digest(scene.encode())))
            damaged.writestr(member, archive.read(member))
        # Preserve the local bake outside the mounted generation. The trial
        # keeps every compiled hull when withdrawing the local grid.
        with compiled_fixture(profile, directory) as identities:
            rows, _ = check_compiled_manifest(directory, name)
            grid.unlink()
            grid.with_suffix(".lightgrid").unlink(missing_ok=True)
            baked.unlink()
            (directory / "manifest").write_bytes(b"".join(
                row for row in rows if b".lightgrid" not in row))
            with staged_grids(release):
                added = prepare("add", digest)
                identities.append(directory.stat())
                if added != prepare("reuse", digest):
                    raise ValueError("Unchanged lighting unexpectedly rebuilt the Pit cache")
            with staged_grids(mismatch):
                prepare("mismatch", None)
                identities.append(directory.stat())
            with staged_grids(release):
                prepare("replace", digest)
                identities.append(directory.stat())
            prepare("remove", None)
    if local != prepared_outputs(setup, name) or sha256_file(grid) != digest or baked.read_text() != directory.name:
        raise ValueError("Pit local bake was not restored")


def prepare_offline(q4, profile, logs, summary, names):
    setup = profile / "setup"
    for name in names:
        previous = None
        for attempt in (1, 2):
            label = f"prepare_{name.replace('/', '_')}_{attempt}_{time.time_ns()}"
            command = ["+set", "jkx_configured", "1", "+jkxPrepareMap", name]
            started = time.time_ns()
            try:
                log, result = launch(q4, profile, setup / "content", logs, label, command)
            finally:
                for child in setup.glob("**/jkx/logs/prepare.log"):
                    if child.stat().st_mtime_ns >= started and child.is_file() and not child.is_symlink():
                        shutil.copyfile(child, logs / f"{label}_{child.parents[2].name}.log")
            if (f"JKX prepared {name}" not in log or "JKX preparation failed" in log
                    or "JKX worker failed" in log or "JKX setup failed" in log):
                raise RuntimeError(f"Offline map preparation failed for {name}; see {logs / (label + '.log')}")
            result["outputs"] = prepared_outputs(setup, name)
            result["pending"] = sorted(path.name for path in setup.glob("pending-*"))
            for key, before in summary["workers"]["offline"]["mtime_ns"].items():
                item = setup / key if key.startswith("installer/") else setup / "content/jkx" / key
                if item.stat().st_mtime_ns != before:
                    raise ValueError(f"Preparing {name} changed installed file {key}")
            summary["workers"][label] = result
            (logs / "summary.json").write_text(json.dumps(summary, indent=2, sort_keys=True) + "\n", encoding="utf-8")
            if previous and (previous["outputs"] != result["outputs"] or previous["pending"] != result["pending"]):
                raise ValueError(f"Second preparation rebuilt {name} or left another pending generation")
            previous = result
            print(name, "pass", attempt, result["seconds"], "seconds", flush=True)
        if summary["negative"]:
            negative_preparation(q4, profile, logs, summary, name)
    if summary["lighting"]:
        check_cached_lighting(q4, profile, logs, summary)


def interrupted_upgrade(source, root, titles):
    """Model a terminated worker after restoring a missing map bank but before publishing its new records."""
    origin = (source / "setup/content/jkx").resolve(strict=True)
    if (source not in origin.parents or (source / "setup/installer/selection.pending").exists()
            or (origin / "jkx-publish.journal").exists()):
        raise ValueError(f"Expected a completed isolated installation at {source}")
    # Do not copy caches, retained .damaged-* backups, saved games, or setup settings.
    # These are independent files, never links back to the original profile.
    for path in [*origin.glob("*.pk4"), origin / "installation.cfg", origin / "installation.sha256"]:
        if path.is_symlink() or not path.is_file():
            raise ValueError(f"Invalid source installation member: {path}")
        shutil.copyfile(path, root / path.name)
    installed = inspect_products(root, titles, install=True)
    title = titles[-1]
    target = f"maps_{title}.pk4"
    cfg = root / "installation.cfg"
    original = cfg.read_bytes()
    version = re.search(rb'^compat "' + title.encode("ascii") + rb'" "([0-9a-f]{64})"$', original, re.M)
    if not version:
        raise ValueError(f"Missing compatibility for {title} in {source}")
    previous = original[:version.start(1)] + bad_digest(version[1]) + original[version.end(1):]
    cfg.write_bytes(previous)
    (root / "installation.cfg.pending").write_bytes(original)
    shutil.copyfile(root / "installation.sha256", root / "installation.sha256.pending")
    hashes = installed["sha256"]
    # Q3Publish.inl seals both metadata files, even when the expected PK4
    # checksums are unchanged. Recovery rolls back the incomplete promotion.
    record = (f'jkxPublish 1 ready\n"{target}" "-" "{hashes[target]}"\n'
              f'"installation.cfg" "{sha256_file(cfg)}" "{hashes["installation.cfg"]}"\n'
              f'"installation.sha256" "{hashes["installation.sha256"]}" "{hashes["installation.sha256"]}"\n'
              ).encode("ascii")
    (root / "jkx-publish.journal").write_bytes(record + f'complete "{hashlib.sha256(record).hexdigest()}"\n'.encode("ascii"))
    return hashes, {name: file_stamp(root / name) for name in installed["packs"] if name != target}


def parent_startup(q4, bases, scratch, logs, summary, baseline, references, retained, prepare, upgrade=None):
    titles = tuple(sorted(bases))
    summary["titles"] = titles
    directory = nullcontext(retained) if retained else tempfile.TemporaryDirectory(prefix="retail-parent-", dir=scratch)
    with directory as tmp, ExitStack() as settings_guard:
        profile = Path(tmp)
        setup = profile / "setup"
        cache = setup / "content"
        root = cache / "jkx"
        reuse = (root / "installation.cfg").is_file()
        if upgrade and reuse:
            raise ValueError("An interrupted upgrade requires an empty destination profile")
        if retained:
            summary["profile"] = str(profile)
            print("Reusing" if reuse else "Retaining", profile, flush=True)
        if not reuse:
            if any(profile.iterdir()):
                raise ValueError(f"Use an empty or already installed test profile: {profile}")
            root.mkdir(parents=True)
            (root / UNRELATED).write_bytes(NOTES)
        preserved = player_records(profile, seed=not reuse)
        installer = setup / "installer"
        receipt = installer / "done-0"
        child_log = installer / "jkx/logs/prepare.log"
        spool = installer / "jkx/install.spool"
        intent = installer / "selection.pending"
        journal = root / "jkx-publish.journal"
        if reuse:
            if summary["interrupted"] or intent.exists() or journal.exists():
                raise ValueError("Interruption checks require a fresh profile")
            existing = inspect_products(root, titles, install=True, mounted=True)
            existing["mtime_ns"] = {key: (root / key).stat().st_mtime_ns for key in existing["sha256"]}
            existing["mtime_ns"]["installer/done-0"] = receipt.stat().st_mtime_ns
            if any(references):
                existing["comparison"] = compare_exports(root, existing["packs"], *references)
            summary["workers"]["parent"] = existing
        else:
            spool.parent.mkdir(parents=True)
            spool.write_bytes(b"interrupted export")
            receipt.write_bytes(b"stale")
        if upgrade:
            intent.write_bytes(b"setup1\n")
            expected, untouched = interrupted_upgrade(upgrade, root, titles)
            summary["upgradeFrom"] = str(upgrade)
        elif summary["interrupted"]:
            intent.write_bytes(b"setup1\n")
            partial = f"assets_{titles[0]}0.pk4"
            (root / f"{partial}.pending").write_bytes(b"interrupted volume")
            record = f'jkxPublish 1 writing\n"{partial}" "-" "-"\n'.encode("ascii")
            journal.write_bytes(record + f'complete "{hashlib.sha256(record).hexdigest()}"\n'.encode("ascii"))
        for label in (("offline",) if reuse else ("parent", "offline")):
            # Simulate the source going offline without changing the retail installation.
            sources = ["" if title not in bases else
                       (bases[title] if label == "parent" else profile / f"missing-{title}").as_posix()
                       for title in ("jk2", "jk3")]
            fields = (q4.as_posix(), *sources, "auto", "background", "gameplay")
            if any(re.search(r'["\r\n]', value) for value in fields):
                raise ValueError("Invalid path in setup profile")
            config = "setup1\n" + "".join(f'"{value}"\n' for value in fields)
            command = ["+set", "jkx_configured", "1"]
            if label == "parent" and not summary["interrupted"] and not upgrade:
                command.extend(("+set", "jkx_setup", "1"))
            launch_label = f"{label}_{time.time_ns()}" if reuse else label
            settings = setup / "setup.cfg"
            if reuse:
                settings_guard.enter_context(temporary_damage(profile, settings, config.encode("utf-8")))
            else:
                settings.write_text(config, encoding="utf-8", newline="\n")
            try:
                log, result = launch(q4, profile, cache, logs, launch_label, command)
            finally:
                if child_log.is_file() and not child_log.is_symlink():
                    shutil.copyfile(child_log, logs / f"{label}-prepare.log")
            if settings.read_bytes() != config.encode("utf-8"):
                raise ValueError(f"{label} changed setup settings")
            if ("JKX missing or invalid setup profile" in log or "JKX setup failed" in log
                    or receipt.read_text(encoding="ascii").strip() != titles[-1]):
                raise RuntimeError(f"Invalid unattended setup or missing installer receipt in {logs}")
            if label == "parent" and not reuse:
                # The setup child rewrites its log once per selected title.
                prepared = child_log.read_text(encoding="utf-8", errors="replace")
                if upgrade:
                    target = f"maps_{titles[-1]}.pk4"
                    if not re.search(r"jkxQ3Convert: " + re.escape(target) + r" (\d+)/\1,", prepared):
                        raise ValueError(f"Upgrade did not regenerate {target} after rollback")
                    result["recovered"] = target
                result["audio"] = check_audio_reuse(prepared, titles[-1])
                result["items"] = check_item_reuse(prepared, titles[-1])
                result["scenery"] = {title: check_scenery(root, title, bases[title]) for title in titles}
            result.update(inspect_products(root, titles, install=True, mounted=True))
            if player_records(profile) != preserved:
                raise ValueError(f"{label} changed saved games or player preferences")
            result["preserved"] = sorted(preserved)
            if upgrade and (result["sha256"] != expected or any(file_stamp(root / name) != stamp
                                                                for name, stamp in untouched.items())):
                raise ValueError("Upgrade changed verified products or rewrote an unaffected pack")
            if label == "parent" and any(references):
                result["comparison"] = compare_exports(root, result["packs"], *references)
            if (spool.exists() or (installer / "source").exists() or intent.exists() or journal.exists()
                    or not (installer / "progress").stat().st_size):
                raise RuntimeError("Installer scratch cleanup or progress reporting failed")
            for pack, info in result["packs"].items():
                if f"{pack} ({info['members']} files)" not in log:
                    raise ValueError(f"{label} did not mount {pack}")
            times = {key: (root / key).stat().st_mtime_ns for key in result["sha256"]}
            times["installer/done-0"] = receipt.stat().st_mtime_ns
            result["mtime_ns"] = times
            summary["workers"][label] = result
            (logs / "summary.json").write_text(json.dumps(summary, indent=2, sort_keys=True) + "\n", encoding="utf-8")
            print(label, result["seconds"], "seconds", result["packs"], flush=True)
        first = summary["workers"]["parent"]
        second = summary["workers"]["offline"]
        if first["sha256"] != second["sha256"] or first["mtime_ns"] != second["mtime_ns"]:
            raise ValueError("Offline startup relaunched the installer or changed installed files")
        for kind in ("sample", "image", "video"):
            summary[kind + "Copies"] = audit_media_copies(root, first["packs"], logs, kind)
        (logs / "summary.json").write_text(json.dumps(summary, indent=2, sort_keys=True) + "\n", encoding="utf-8")
        if baseline:
            key = "jk2_then_jk3" if len(titles) == 2 else f"only_{titles[0]}"
            expected = json.loads(baseline.read_text(encoding="utf-8"))["workers"][key]["sha256"]
            if first["sha256"] != expected:
                raise ValueError(f"Parent installation differs from {baseline} ({key})")
            print("Matched direct worker hashes", key, flush=True)
        print("Retail parent installation and offline reuse passed", flush=True)
        if prepare:
            prepare_offline(q4, profile, logs, summary, prepare)


def damaged_payload(pack):
    # Keep the ZIP directory and length unchanged, altering just one payload byte.
    payload = bytearray(pack.read_bytes())
    with ZipFile(pack) as archive:
        entry = next(item for item in archive.infolist() if item.compress_size > 1)
        start = entry.header_offset
        sizes = payload[start + 26:start + 30]
        data = start + 30 + int.from_bytes(sizes[:2], "little") + int.from_bytes(sizes[2:], "little")
        payload[data + entry.compress_size // 2] ^= 1
    return payload


def verify_options(q4, profile, logs, summary):
    """Exercise offline record recovery and unavailable optional enhancement."""
    setup = profile / "setup"
    cache = setup / "content"
    sums = cache / "jkx/installation.sha256"
    expected = sums.read_bytes()
    receipt = setup / "installer/done-0"
    before = receipt.stat().st_mtime_ns
    # Keep the original in place after the probe even if repair fails.
    with temporary_damage(profile, sums, None):
        label = f"recover_records_{time.time_ns()}"
        _, result = launch(q4, profile, cache, logs, label, [
            "+set", "jkx_configured", "1", "+set", "jkx_setup", "1"])
        if sums.read_bytes() != expected or receipt.stat().st_mtime_ns != before:
            raise ValueError("Offline metadata recovery ran a converter or changed recorded hashes")
        summary["workers"][label] = result

    # Synthetic invalid model data exercises the real fallback without
    # disabling the Vulkan renderer or touching the staged inference pack.
    # The executable PK4 directory wins over the save profile. Add an
    # exclusively owned, temporary sibling of the optional model pack.
    overlay = RUNTIME / "jkx" / f"zzz_probe_{time.time_ns()}.pk4"
    with ZipFile(overlay, "x") as archive:
        archive.writestr("upscale/span/model.param", b"invalid")
    identity = overlay.stat()
    try:
        label = f"verify_optional_{time.time_ns()}"
        log, result = launch(q4, profile, cache, logs, label, [
            "+set", "jkx_configured", "1", "+set", "jkx_verify", "1", "+jkxUpscale", "auto"])
        if "jkxUpscale recommends original textures" not in log:
            raise ValueError(f"No original texture fallback: {logs / (label + '.log')}")
        result["inference"] = "original"
        summary["workers"][label] = result
    finally:
        if not overlay.is_symlink() and overlay.stat().st_ino == identity.st_ino:
            overlay.unlink()
    (logs / "summary.json").write_text(json.dumps(summary, indent=2, sort_keys=True) + "\n", encoding="utf-8")


def verify_startup(q4, profile, logs, summary, repair):
    """Run the startup gate independently of inventory, conversion and optional repair."""
    setup = profile / "setup"
    cache = setup / "content"
    root = cache / "jkx"
    installer = setup / "installer"
    config = root / "installation.cfg"
    sums = root / "installation.sha256"
    if any(path.exists() or path.is_symlink() for path in (installer / "selection.pending", root / "jkx-publish.journal")):
        raise ValueError("Startup verification requires a completed installation with no pending recovery")
    manifest = config.read_bytes()
    compat = re.search(rb'^compat "jk2" "([a-f0-9]{64})"$', manifest, re.M)
    if not compat or not manifest.startswith(b"jkxMedia 2\n"):
        raise ValueError(f"Run setup with the current installer first: missing compatibility record in {config}")
    selected = (setup / "setup.cfg").read_text(encoding="utf-8").splitlines()
    if len(selected) < 4 or selected[0] != "setup1" or not all(selected[i].strip('"') for i in (2, 3)):
        raise ValueError("Expected an existing two-title setup profile")
    packs = sorted(root.glob("*.pk4"))
    originals = [*packs, config, sums, installer / "done-0", setup / "setup.cfg"]
    preserved = player_records(profile)

    def stamps():
        return {str(p.relative_to(setup)): file_stamp(p) for p in originals}

    before = stamps()
    summary["profile"] = str(profile)
    summary["packs"] = [pack.name for pack in packs]

    def probe(case, *, reject=False, force=False):
        launched = time.time_ns()
        label = f"verify_{case}_{launched}"
        command = ["+set", "jkx_configured", "1", "+set", "fs_cacheVerifiedPaks", "0" if force else "1"]
        if case == "repair":
            command.extend(("+set", "jkx_setup", "1"))
        started = time.monotonic()
        try:
            text = native_run(CLIENT, RUNTIME, q4, profile, cache, label, command,
                              1200 if case == "repair" else 300, render_api="vulkan")
        except RuntimeError:
            # Expected early Sys_Quit precedes the normal filesystem and DLL receipts.
            if not reject:
                raise
            text = (profile / f"{label}-process.log").read_text(encoding="utf-8", errors="replace")
        finally:
            for path in (profile / f"{label}-process.log", profile / f"jkx/logs/{label}.log"):
                if path.is_file() and not path.is_symlink():
                    shutil.copyfile(path, logs / path.name)
        # Before the VFS exists Windows GUI builds may have no stdout.
        report = installer / "verification.log"
        if not report.is_file() or report.stat().st_mtime_ns < launched:
            raise ValueError(f"No fresh startup report for {case}")
        text += report.read_text(encoding="utf-8")
        shutil.copyfile(report, logs / f"{label}-verification.log")
        passed = set(re.findall(r"JKX verification passed: (\d+) cached, (\d+) hashed", text))
        failed = "JKX verification failed" in text
        result = dict(seconds=round(time.monotonic() - started, 3), command=command, label=label)
        if reject:
            if not failed or passed or re.search(r"Loaded pk4 .*[/\\]maps_jk[23]\.pk4", text, re.I):
                raise ValueError(f"Expected early rejection of {case} in {logs / (label + '-process.log')}")
            result["rejected"] = True
        else:
            if failed or len(passed) != 1:
                raise ValueError(f"Missing successful startup verification for {case}: {logs}")
            cached, hashed = map(int, next(iter(passed)))
            if (cached + hashed != len(packs) or (force and cached) or (case == "reuse" and hashed)):
                raise ValueError(f"Unexpected verification counts for {case}: {cached} cached, {hashed} hashed")
            result.update(cached=cached, hashed=hashed)
        summary["workers"][case] = result
        (logs / "summary.json").write_text(json.dumps(summary, indent=2, sort_keys=True) + "\n", encoding="utf-8")
        print(case, result["seconds"], "seconds", flush=True)

    probe("initial")
    probe("reuse")
    probe("forced", force=True)
    # Keep the ZIP directory, size and mtime identical. Only a payload byte
    # changes, so relying solely on the recorded central directory would miss it.
    pack = root / SHARED_CAMPAIGN
    stamp = pack.stat()
    for case, path, replacement in (
            ("payload", pack, damaged_payload(pack)),
            ("missing", pack, None),
            ("malformed", sums, sums.read_bytes() + b"bad record\n"),
            ("compatibility", config, manifest.replace(compat[1], bad_digest(compat[1]), 1)),
            ("old_version", config, manifest.replace(b"jkxMedia 2\n", b"jkxMedia 1\n", 1)),
            ("future_version", config, manifest.replace(b"jkxMedia 2\n", b"jkxMedia 3\n", 1))):
        with temporary_damage(profile, path, replacement):
            if case == "payload":
                os.utime(path, ns=(stamp.st_atime_ns, stamp.st_mtime_ns))
            probe(case, reject=True)
        if stamps() != before:
            raise ValueError(f"Unexpected installation changes after {case}")
    unexpected = root / "assets_jk22_15.pk4"
    with unexpected.open("xb") as stream:
        stream.write(b"unexpected volume")
    try:
        probe("unlisted", reject=True)
    finally:
        if unexpected.read_bytes() == b"unexpected volume":
            unexpected.unlink()
    probe("restored")
    if stamps() != before or sorted(root.glob("*.pk4")) != packs:
        raise ValueError("Startup verification changed the installed products")
    verify_options(q4, profile, logs, summary)
    if repair:
        target = root / "maps_jk2.pk4"
        digest = sha256_file(target)
        selected[2:4] = [f'"{repair.as_posix()}"', f'"{(profile / "missing-jk3").as_posix()}"']
        replacement = ("\n".join(selected) + "\n").encode("utf-8")
        with temporary_damage(profile, setup / "setup.cfg", replacement):
            with temporary_damage(profile, target, damaged_payload(target)):
                damaged = sha256_file(target)
                probe("repair")
                if sha256_file(root / f"{target.name}.damaged-{damaged}") != damaged:
                    raise ValueError("The original modified pack was not preserved")
                if sha256_file(target) != digest or sorted(root.glob("*.pk4")) != packs:
                    raise ValueError("Repair did not restore the expected Outcast map pack")
                after = stamps()
                for other in packs:
                    key = str(other.relative_to(setup))
                    if other != target and after[key] != before[key]:
                        raise ValueError(f"Repair rewrote an unaffected pack: {other}")
        probe("repair_restored")
    if player_records(profile) != preserved or file_stamp(setup / "setup.cfg") != before["setup.cfg"]:
        raise ValueError("Verification or repair changed saved games or settings")


def run(q4, bases, install=False, parent=False, baseline=None, interrupted=False, references=(None, None),
        retained=None, prepare=None, negative=False, lighting=False, verify=False, repair=None, upgrade=None):
    scratch = resolved_root(SCRATCH)
    logs = ROOT / ".tmp/jkx/retail-pack" / datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S.%fZ")
    logs.mkdir(parents=True)
    print(logs, flush=True)
    results = {}
    summary = dict(client=sha256_file(CLIENT), install=install, parent=parent, interrupted=interrupted,
                   negative=negative, lighting=lighting, workers=results)
    if verify:
        if not (retained / "setup/content/jkx/installation.cfg").is_file():
            parent_startup(q4, bases, scratch, logs, summary, baseline, references, retained, prepare)
        return verify_startup(q4, retained, logs, summary, repair)
    if parent:
        return parent_startup(q4, bases, scratch, logs, summary, baseline, references, retained, prepare, upgrade)
    snapshots = {}
    for first, second in (("jk2", "jk3"), ("jk3", "jk2")):
        # Retain hashes across runs so only one retail installation occupies disk.
        with tempfile.TemporaryDirectory(prefix=f"retail-{first}-", dir=scratch) as tmp:
            profile = Path(tmp)
            (profile / "cache").mkdir()
            products = profile / "jkx/products"
            products.mkdir(parents=True)
            (products / UNRELATED).write_bytes(NOTES)
            preserved = player_records(profile, seed=True)
            prior = {}
            steps = [
                (f"only_{first}", first, bases[first], (first,)),
                (f"{first}_then_{second}", second, bases[second], ("jk2", "jk3")),
                (f"remove_{first}", first, None, (second,)),
            ]
            if install:
                # Exercise the verified existing volumes, not just newly staged .pending files.
                steps.insert(1, (f"repeat_{first}", first, bases[first], (first,)))
                steps.append((f"remove_last_{second}", second, None, ()))
            for label, title, base, titles in steps:
                result = worker(q4, base, profile, logs, label, title, titles, install)
                if player_records(profile) != preserved:
                    raise ValueError(f"{label} changed saved games or player preferences")
                result["preserved"] = sorted(preserved)
                current_stamps = {name: file_stamp(products / name) for name in result["packs"]}
                rewritten = [name for name in current_stamps.keys() & prior.keys()
                             if current_stamps[name] != prior[name]]
                if rewritten:
                    raise ValueError(f"{label} rewrote unchanged archives: {sorted(rewritten)}")
                prior = current_stamps
                results[label] = result
                (logs / "summary.json").write_text(json.dumps(summary, indent=2, sort_keys=True) + "\n", encoding="utf-8")
                current = result["sha256"]
                previous = snapshots.setdefault(titles, current)
                if current != previous:
                    changed = sorted(k for k in current.keys() | previous.keys() if current.get(k) != previous.get(k))
                    raise ValueError(f"Order-dependent files after {label}: {changed}")
    standalone = {}
    for title in ("jk2", "jk3"):
        for name, digest in snapshots[(title,)].items():
            if name.endswith(".pk4") and standalone.setdefault(name, digest) != digest:
                raise ValueError(f"{name} differs between the two standalone installations")
    combined = {k: v for k, v in snapshots["jk2", "jk3"].items() if k.endswith(".pk4")}
    if standalone != combined:
        different = sorted(k for k in standalone.keys() | combined.keys() if standalone.get(k) != combined.get(k))
        raise ValueError(f"Combined packages differ from the standalone union: {different}")
    print("Retail installation checks passed" if install else "Retail media package checks passed", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--outcast", type=Path, help="Outcast GameData/base")
    parser.add_argument("--academy", type=Path, help="Academy GameData/base")
    parser.add_argument("--install", action="store_true", help="Include campaign assets and all installed map sources")
    parser.add_argument("--parent", action="store_true", help="Install the supplied titles through setup, then restart offline")
    parser.add_argument("--prepare", nargs="+", choices=[row.name for row in installed_catalog()],
                        help="Prepare each installed map twice offline and check compiled output reuse")
    parser.add_argument("--profile", type=Path, help=f"Retain or reuse an existing isolated directory below {SCRATCH}")
    parser.add_argument("--negative", action="store_true", help="Check offline checksum rejection and compiled manifest repair")
    parser.add_argument("--lighting", action="store_true", help="Bake Pit and exercise cached release lighting changes")
    parser.add_argument("--verify-startup", action="store_true",
                        help="Check startup verification only, using a retained two-title installation")
    parser.add_argument("--repair-startup", action="store_true",
                        help="Also test targeted Outcast repair with --verify-startup and --outcast")
    parser.add_argument("--baseline", type=Path, help="Compare parent output with a direct --install summary.json")
    parser.add_argument("--interrupted", action="store_true", help="Resume a pending selection without forcing setup")
    parser.add_argument("--upgrade-from", type=Path,
                        help="Copy an isolated current installation and recover an interrupted compatibility upgrade")
    parser.add_argument("--outcast-reference", type=Path, help="Combined Outcast outcast-members.json")
    parser.add_argument("--academy-reference", type=Path, help="Independent yavin1.json and yavin1b.json directory")
    args = parser.parse_args()
    if args.upgrade_from:
        args.upgrade_from = resolved_root(args.upgrade_from)
        if (not args.parent or args.interrupted or args.verify_startup or not args.outcast or not args.academy
                or resolved_root(SCRATCH) not in args.upgrade_from.parents):
            parser.error("--upgrade-from requires --parent, both retail roots and a completed isolated source profile")
    if args.repair_startup and not (args.verify_startup and args.outcast):
        parser.error("--repair-startup requires --verify-startup and --outcast")
    repair = args.outcast.resolve(strict=True) if args.repair_startup else None
    if args.lighting:
        if not (args.parent and args.prepare and "jk2/pit" in args.prepare):
            parser.error("--lighting requires --parent --prepare jk2/pit")
        target = RUNTIME / "lighting/grids.pk4"
        if target.exists() or target.is_symlink():
            parser.error(f"--lighting requires an absent release grid archive: {target}")
    if args.negative and not (args.parent and args.profile and args.prepare):
        parser.error("--negative requires --parent, --profile and --prepare")
    if args.profile:
        args.profile = resolved_root(args.profile)
        if resolved_root(SCRATCH) not in args.profile.parents:
            parser.error("--profile must be an existing directory strictly below the converter scratch root")
        if args.upgrade_from and (args.profile == args.upgrade_from or args.upgrade_from in args.profile.parents
                                  or any(args.profile.iterdir())):
            parser.error("--upgrade-from requires a separate empty destination profile")
    bases = {title: path for title, path in (("jk2", args.outcast), ("jk3", args.academy)) if path}
    if args.profile and (args.profile / "setup/content/jkx/installation.cfg").is_file():
        installed = {title for title in MAPS if (args.profile / f"setup/content/jkx/assets_{title}3.pk4").is_file()}
        if bases and bases.keys() != installed and not args.repair_startup:
            parser.error("Requested titles differ from the installed profile")
        bases = {title: None for title in installed}
    else:
        bases = {title: path.resolve(strict=True) for title, path in bases.items()}
    if not bases or (not args.parent and len(bases) != 2):
        parser.error("Supply both titles, or at least one with --parent")
    refs = (args.outcast_reference, args.academy_reference)
    if args.verify_startup and not (args.parent and args.profile and set(bases) == set(MAPS)
                                    and not (args.prepare or args.interrupted or args.baseline or any(refs))):
        parser.error("--verify-startup requires --parent --profile with both titles selected and no other checks")
    if (args.profile or args.prepare or args.baseline or args.interrupted or any(refs)) and not args.parent:
        parser.error("Startup checks require --parent")
    if args.prepare and any(name.split("/")[0] not in bases for name in args.prepare):
        parser.error("--prepare requires an installed title for each map")
    if (refs[0] and "jk2" not in bases) or (refs[1] and "jk3" not in bases):
        parser.error("Supply the corresponding game for each scene reference")
    with staged_catalog() if args.install or args.parent else nullcontext():
        run(args.q4.resolve(strict=True), bases, args.install or args.parent, args.parent, args.baseline,
            args.interrupted, refs, args.profile, args.prepare, args.negative, args.lighting, args.verify_startup, repair,
            args.upgrade_from)
