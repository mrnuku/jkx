#!/usr/bin/env python3
# Copyright (C) 2026 JKX
"""Failure gates for native JKX module packaging; no real modules are modified."""

import argparse
import hashlib
import importlib.util
import io
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch
from zipfile import ZipFile


ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
import convert_yavin as yavin
import package_jkx_windows as package
import windows_runtime
from stage_jkx_runtime import stage

spec = importlib.util.spec_from_file_location("module_check", Path(__file__).with_name("mod_module.py"))
check = importlib.util.module_from_spec(spec)
spec.loader.exec_module(check)


class ModuleInterfaceTests(unittest.TestCase):
    def test_reject_missing_reordered_or_incompatible_slots(self):
        api = (ROOT / "src/renderer/RenderModuleAPI.h").read_text(encoding="utf-8")
        system = (ROOT / "src/renderer/RenderSystem.h").read_text(encoding="utf-8")
        check.check_renderer_slots(api, system)
        lines = system.splitlines(keepends=True)
        bake = next(i for i, line in enumerate(lines) if "virtual void SetLightGridBakeFilter" in line)
        hud = next(i for i, line in enumerate(lines) if "virtual void GetDebugHudStats" in line)
        lines[bake], lines[hud] = lines[hud], lines[bake]
        for reason, services, interface in (
            ("missing event pump", api.replace("GenerateEvents", "Removed"), system),
            ("reordered overrides", api, "".join(lines)),
            ("wrong stats signature", api, system.replace("renderDebugHudStats_t &", "renderDebugHudStats_t *")),
            ("missing HUD timing submission", api, system.replace("SetDebugHudTimings", "Removed")),
            ("missing filter", api, system.replace("SetLightGridBakeFilter", "Removed")),
        ):
            with self.subTest(reason=reason), self.assertRaises(RuntimeError):
                check.check_renderer_slots(services, interface)


class ReleaseMapTests(unittest.TestCase):
    def test_release_catalog_and_lighting_have_independent_map_lists(self):
        import jkx_catalog

        (ROOT / ".tmp").mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=ROOT / ".tmp") as tmp:
            root = Path(tmp)
            (root / "renderer-vk_x64.dll").write_bytes(b"fixture")
            args = argparse.Namespace(runtime=root, baked_maps=root, upscale_pack=None)
            data = io.BytesIO()
            with ZipFile(data, "w") as archive, patch.object(package, "build_lighting") as lighting:
                (root / "grids.pk4").write_bytes(b"fixture")
                package.add_on_demand(archive, root, args)
                self.assertEqual(list(lighting.call_args.args[1]), jkx_catalog.lighting_maps())
            with ZipFile(data) as archive:
                self.assertEqual(archive.read("jkx/catalog.cfg"), jkx_catalog.catalog().encode("ascii"))

    def test_academy_classic_menu_order(self):
        import jkx_catalog

        for name, recipe in jkx_catalog.recipes().items():
            if not name.startswith("jk3/"):
                continue
            with self.subTest(map=name):
                position = recipe.index('"@retail@" "footsteps"')
                for step in ('jobs "jobs/voice.txt"', '"@retail@" "moves"', '"@retail@" "saber-menu"',
                             '"@retail@" "vehicle-hud"', '"@retail@" "portraits-plan"', 'jobs "jobs/portraits.txt"',
                             '"@retail@" "portraits"', '"@retail@" "selection"', "restart"):
                    position = recipe.index(step, position + 1)
                for path in ("def/jk3_moves.def", "sound/jk3/weapons/saber/saberhup6.wav",
                             "materials/jk3/saber_menu.mtr", "def/jk3_portraits.def",
                             "models/jk3/portrait_protocol.md5mesh", "def/jk3_selection.def",
                             "strings/french_jk3_moves.lang", "strings/german_jk3_saber_menu.lang",
                             "strings/spanish_jk3_selection.lang"):
                    self.assertEqual(recipe.count(f'require "{path}"'), 1)

    def test_arena_hud_banks(self):
        import jkx_catalog

        phase, = (p for p in package.recipe()["phases"] if p["name"] == "jk2-arena-text")
        outputs = phase["outputs"]
        self.assertEqual(len(outputs), len(set(outputs)))
        self.assertCountEqual(outputs, jkx_catalog.arena_text_outputs("jk2", loose=False))
        loose = jkx_catalog.arena_text_outputs("jk2")
        self.assertIn("textures/jk2/levelshots/ffa_raven.jpg", outputs)
        for color in ("red", "orange", "yellow", "green", "blue", "purple"):
            for layer in ("base.tga", "glow.jpg", "glow2.jpg"):
                self.assertIn(f"textures/jk2/hud/player/saber_{color}_{layer}", loose)
                self.assertNotIn(f"textures/jk2/hud/player/saber_{color}_{layer}", outputs)
        for name, recipe in jkx_catalog.recipes().items():
            title = name.split("/")[0]
            with self.subTest(map=name):
                for path in (f"def/{title}mp_forcecfg.def", f"materials/{title}/hud_text.mtr",
                             f"sound/{title}/interface/menuroam.wav", f"sound/{title}_arena.sndshd",
                             f"strings/spanish_{title}mp_server.lang"):
                    self.assertIn(f'require "{path}"', recipe)
                if title == "jk2":
                    for path in phase["outputs"]:
                        self.assertIn(f'require "{path}"', recipe)

    def test_outcast_holdables(self):
        import jkx_catalog

        phase, = (p for p in package.recipe()["phases"] if p["name"] == "jk2-hud-holdables")
        self.assertEqual(phase["commands"], [["jkxQ3Convert", "jk2-hud-holdables", "@retail@"]])
        self.assertEqual(len(set(phase["outputs"])), 9)
        for name, recipe in jkx_catalog.recipes().items():
            self.assertEqual(recipe.count('"jk2-hud-holdables" "@retail@"'), int(name == "jk2/pit"))
            if name == "jk2/pit":
                for path in phase["outputs"]:
                    self.assertIn(f'require "{path}"', recipe)

    def test_retail_image_copy_audit(self):
        from jkx_retail_pack import audit_media_copies

        scratch = ROOT / ".tmp"
        scratch.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=scratch) as tmp:
            root = Path(tmp)
            with ZipFile(root / "assets_jkx0.pk4", "w") as shared:
                shared.writestr("textures/jkx/shared.jpg", b"shared")
            with ZipFile(root / "assets_jk30.pk4", "w") as academy:
                academy.writestr("textures/jk3/title.jpg", b"title")
            with ZipFile(root / "assets_jk22_01.pk4", "w") as movies:
                movies.writestr("video/jk2/monitor.roq", b"video")
            with ZipFile(root / "maps_jk2_post.pk4", "w") as scene:
                scene.writestr("video/jk2/material/copy.roq", b"video")
            with ZipFile(root / "assets_jk23.pk4", "w") as outcast:
                outcast.writestr("textures/jk2/copy.jpg", b"shared")
                outcast.writestr("guis/assets/jkx/jk2/objectives/icon.jpg", b"shared")
                outcast.writestr("textures/jk2/other.jpg", b"title")
                outcast.writestr("textures/jk2/generated.png", b"derivative")
            packs = [p.name for p in root.glob("*.pk4")]
            self.assertEqual(audit_media_copies(root, packs, root, "image"),
                             dict(reviewed=4, identical=2, bytes=12, ambiguous=0))
            self.assertEqual(audit_media_copies(root, packs, root, "video"),
                             dict(reviewed=1, identical=1, bytes=5, ambiguous=0))

    def test_outcast_duelist_profiles_precede_scene_export(self):
        import jkx_catalog

        setup = jkx_catalog.standalone_post()
        for actor in ("tavion", "luke", "desann", "reborn", "rebornacrobat", "rebornforceuser",
                      "rebornfencer", "rebornboss", "shadowtrooper", "shadowtrooper2", "jedi",
                      "jedi2", "jeditrainer"):
            with self.subTest(actor=actor):
                command = f'command "jkxQ3Convert" "jk2-{actor}" "@retail@"'
                self.assertEqual(setup.count(command), 1)
                self.assertLess(setup.index(command), setup.index('"scene"'))
                self.assertIn(f'require "def/{actor}.def"', setup)

    def test_fixed_beam_material_owns_its_image(self):
        import jkx_catalog

        outputs = {path for phase in package.recipe()["phases"] for path in phase["outputs"]}
        self.assertIn("materials/jk2/target_beam.mtr", outputs)
        self.assertNotIn("textures/jk2/target_beam.jpg", outputs)
        recipe = jkx_catalog.standalone_post()
        self.assertIn('require "materials/jk2/target_beam.mtr"', recipe)
        self.assertNotIn("textures/jk2/target_beam.jpg", recipe)

    def test_disintegration_sources(self):
        import jkx_catalog

        recipes = {**jkx_catalog.recipes(), "jk2/kejim_post": jkx_catalog.standalone_post()}
        for name, recipe in recipes.items():
            with self.subTest(map=name):
                title = name.partition("/")[0]
                commands = [line.strip() for line in recipe.splitlines() if line.endswith('"disintegration"')]
                self.assertEqual(commands, [
                    f'command "jkxQ3Convert" "--title" "{title}" "campaign-assets" "@retail@" "disintegration"'
                ])
        for title, game in (("jk2", "Outcast"), ("jk3", "Academy")):
            with self.subTest(title=title), patch.object(yavin, "native_campaign_batch") as batch:
                yavin.campaign_assets("base", None, "disintegration", title=title)
                batch.assert_called_once_with(
                    None, game.lower() + "-disintegration",
                    ["+jkxQ3Convert", "--title", title, "campaign-assets", "base", "disintegration", "+quit"],
                    f"jkxQ3Convert: {game} campaign export complete disintegration",
                )

    def test_retail_stage_ownership(self):
        from jkx_retail_pack import binding_record, check_binding_changes

        key = "materials/jk3/moves.mtr"
        old = "textures/jk3/classic/datapad2.jpg"
        new = "textures/jk3/gfx/menus/datapad2.jpg"

        def stages(path):
            return binding_record(key, f'map {path}\nmap "{path}"\n'.encode())

        def compare(path, digest, actual):
            return check_binding_changes(
                {key: actual}, {key: dict(binding=stages(old), sha256="before")},
                {key: "before", old: "image"}, {key: "scene"}, {path: digest}, relocated=set())

        self.assertEqual(compare(new, "image", stages(new)), {old: new})
        other = "textures/jk2/gfx/menus/datapad2.jpg"
        for path, digest, actual in (
                (new, "changed", stages(new)), (other, "image", stages(other)),
                (new, "image", dict(stages(new), syntax="changed")),
                (new, "image", dict(stages(new), images=[new]))):
            with self.subTest(path=path, digest=digest, actual=actual), self.assertRaises(ValueError):
                compare(path, digest, actual)

    def test_presentation_dependencies(self):
        import jkx_catalog

        for name, recipe in jkx_catalog.recipes().items():
            with self.subTest(map=name):
                title = name.split("/")[0]
                self.assertIn(f'require "materials/{title}_movement.mtr"', recipe)
                for image in ("shadow.tga", "splash.jpg"):
                    self.assertNotIn(f'require "textures/{title}/movement/{image}"', recipe)
                self.assertIn('require "effects/jk2/disruptor_death_smoke.fx"', recipe)
                self.assertIn('require "materials/jk2/disintegration.mtr"', recipe)
                self.assertEqual(recipe.count('"campaign-assets" "@retail@" "concussion-beam"'),
                                 int(title == "jk3"))
                self.assertNotIn('"jk3-punch"', recipe)
                for path in ("materials/jk3/concussion_beam.mtr", "effects/jk3/concussion_beam.fx",
                             "effects/jk3/concussion_ring.fx"):
                    self.assertEqual(f'require "{path}"' in recipe, title == "jk3")

    def test_grid_generation_tracks_compiler_inputs_per_scene(self):
        names = ("jk2/pit", "jk2/pit2")
        (ROOT / ".tmp").mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=ROOT / ".tmp") as tmp:
            setup = Path(tmp)
            root = setup / "content/jkx"
            root.mkdir(parents=True)
            for suffix in ("jkx0", "jkx3", "jk20", "jk21", "jk22", "jk23"):
                (root / f"assets_{suffix}.pk4").write_bytes(suffix.encode())

            def generations(second=b"pit2", second_key="b", revision="old"):
                with ZipFile(root / "maps_jk2.pk4", "w") as archive:
                    for name, data, key in zip(names, (b"pit", second), ("a", second_key), strict=True):
                        archive.writestr(f"maps/{name}.map", data)
                        archive.writestr(f"maps/{name}.rules.sha256", f"compile {key * 64}\n{revision}\n")
                manifest = "".join(f"{package._file_hash(path)}  {path.name}\n"
                                   for path in sorted(root.glob("*.pk4")))
                (root / "installation.sha256").write_text(manifest, encoding="ascii")
                return package._grid_generations(setup, names)

            original = generations()
            self.assertEqual(original, generations(revision="new"))
            for changed in (generations(second=b"modified"), generations(second_key="c")):
                self.assertEqual(original[names[0]], changed[names[0]])
                self.assertNotEqual(original[names[1]], changed[names[1]])
            (root / "assets_jkx0.pk4").write_bytes(b"shared")
            shared = generations()
            for name in names:
                self.assertNotEqual(original[name], shared[name])
            with (root / "maps_jk2.pk4").open("ab") as stream:
                stream.write(b"corrupt")
            with self.assertRaisesRegex(ValueError, "Stale installed package"):
                package._grid_generations(setup, names)

    def test_standalone_lighting_uses_each_playable_scene(self):
        import jkx_catalog
        names = jkx_catalog.lighting_maps()
        self.assertCountEqual(names, ["jk2/pit", "jk2/pit2", "jk2/kejim_post", "jk3/yavin1", "jk3/yavin1b"])
        (ROOT / ".tmp").mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=ROOT / ".tmp") as tmp:
            root = Path(tmp)
            (root / "renderer-vk_x64.dll").write_bytes(b"fixture")
            maps = root / "maps"
            (maps / "jk2").mkdir(parents=True)
            for name in ("jk2/pit2", "jk2/kejim_post", "jk2/kejim_base"):
                source = maps / name
                source.with_suffix(".map").write_bytes(name.encode())
                source.with_suffix(".lightgrid").write_text(
                    f'map "maps/{name}" bounces 2 settingsHash 0x12345678')
                source.with_suffix(".lightgridpack").write_bytes(b"LGPK\x02" + bytes(11) + b"xV4\x12!")
            with ZipFile(root / "package.zip", "x") as archive:
                package.add_on_demand(archive, root, argparse.Namespace(runtime=root, baked_maps=maps, upscale_pack=None))
            with ZipFile(root / "grids.pk4") as grids:
                self.assertCountEqual(grids.namelist(), ["index.cfg", "maps/jk2/pit2.lightgridpack",
                                                        "maps/jk2/kejim_post.lightgridpack"])

    def test_on_demand_catalog_and_unmounted_grid(self):
        (ROOT / ".tmp").mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=ROOT / ".tmp") as tmp:
            root = Path(tmp)
            (root / "renderer-vk_x64.dll").write_bytes(b"fixture")
            maps = root / "maps"
            source = maps / "jk3/yavin1b.map"
            source.parent.mkdir(parents=True)
            source.write_bytes(b"scene")
            metadata = source.with_suffix(".lightgrid")
            metadata.write_text('map "maps/jk3/yavin1b" bounces 2 settingsHash 0x12345678')
            pack = b"LGPK\x02" + bytes(11) + b"xV4\x12!"
            source.with_suffix(".lightgridpack").write_bytes(pack)
            args = argparse.Namespace(runtime=root, baked_maps=maps, upscale_pack=None)
            with ZipFile(root / "package.zip", "x") as archive:
                package.add_on_demand(archive, root, args)
            with ZipFile(root / "package.zip") as archive:
                self.assertEqual(set(archive.namelist()),
                                 {"jkx/catalog.cfg", "lighting/grids.pk4", "renderer-vk_x64.dll"})
                catalog = archive.read("jkx/catalog.cfg").decode()
                for name in ("jk2/pit", "jk3/yavin1", "jk3/yavin1b"):
                    self.assertRegex(catalog, rf'map "{name}" "[a-f0-9]{{64}}"')
                with ZipFile(io.BytesIO(archive.read("lighting/grids.pk4"))) as grids:
                    member = "maps/jk3/yavin1b.lightgridpack"
                    self.assertEqual(grids.read(member), pack)
                    scene_hash = hashlib.sha256(b"scene").hexdigest()
                    pack_hash = hashlib.sha256(pack).hexdigest()
                    self.assertEqual(grids.read("index.cfg").decode(),
                                     f'grid "jk3/yavin1b" "{scene_hash}" "{pack_hash}" "{member}"\n')
            metadata.write_text('map "maps/jk3/yavin1b" bounces 2 settingsHash 0x12345679')
            with self.assertRaisesRegex(ValueError, "yavin1b"):
                package.build_lighting(root / "bad.pk4", ["jk3/yavin1b"], maps)

    def test_movement_media_ownership(self):
        phases = [phase for phase in package.recipe()["phases"] if phase["name"] == "jk2-movement"]
        self.assertEqual(len(phases), 1)
        self.assertEqual(phases[0]["commands"],
                         [["jkxQ3Convert", "--title", "jk2", "movement-media", "@retail@"]])
        (ROOT / ".tmp").mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=ROOT / ".tmp") as tmp:
            root = Path(tmp).resolve()
            profile = root / ".tmp/jkx/isolated"
            installed = root / ".install"
            key = "sound/jk3_movement.sndshd"
            target = installed / "jkx" / key
            sample = "sound/jk3/player/footsteps/water_walk1.wav"
            shared = installed / "jkx" / sample
            shared.parent.mkdir(parents=True)
            shared.write_bytes(b"fixture" * 10)
            calls = []

            def run(label, command):
                calls.append(label)
                self.assertEqual(command[1:4], ["--title", "jk3", "movement-media"])
                audio = profile / "jkx/q3campaign" / key
                audio.parent.mkdir(parents=True, exist_ok=True)
                audio.write_text(f"jk3/steps/water_walk\n{{\n{sample}\n}}\n")
                return f"jkxQ3Convert: campaign output {key}\njkxQ3Convert: movement media complete"

            with patch.multiple(yavin, ROOT=root, RUNTIME=installed, PROFILE=profile):
                yavin.publish_movement(root, run, "jk3")
                yavin.publish_movement(root, run, "jk3")
                self.assertEqual(shared.read_bytes(), b"fixture" * 10)
                self.assertNotIn(sample, (root / ".tmp/jkx/jk3-movement.json").read_text())
                self.assertEqual(calls, ["jk3-movement"])
                target.write_bytes(b"editor")
                with self.assertRaises(FileExistsError):
                    yavin.publish_movement(root, run, "jk3", refresh=True)
                self.assertEqual(target.read_bytes(), b"editor")
                self.assertEqual(calls, ["jk3-movement"])

    def test_windows_player_entry_point(self):
        self.assertIn("jkx.exe", package.FILES)
        self.assertIn("jkx.ico", package.FILES)
        self.assertNotIn("openQ4-client_x64.exe", package.FILES)
        script = (package.TEMPLATES / "JKX.ps1").read_text(encoding="utf-8")
        self.assertIn("Join-Path $PSScriptRoot 'jkx.exe'", script)

    def test_both_windows_modules_are_staged_checked_and_packaged(self):
        (ROOT / ".tmp").mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=ROOT / ".tmp") as tmp:
            root = Path(tmp)
            for game in ("baseoq4", "jkx"):
                source = root / (game + ".dll")
                source.write_bytes(game.encode())
                name = check.module_filename("win32")
                stage(root / game, root / (game + ".stamp"), [(str(source), name)])
                member = f"{game}/{name}"
                self.assertEqual((root / member).read_bytes(), game.encode())
                self.assertEqual(package.FILES.count(member), 1)
                self.assertIn(root / member, windows_runtime.collect_runtime_binaries(root))

    def test_grid_pack_only_contains_matching_two_bounce_grids(self):
        plan = package.recipe()
        (ROOT / '.tmp').mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=ROOT / '.tmp') as tmp:
            folder = Path(tmp)
            for stem in plan["maps"]:
                (folder / f"{stem}.map").write_bytes(b"map")
                (folder / f"{stem}.lightgrid").write_text(
                    f'map "maps/jk2/{stem}" bounces 2 settingsHash 0x12345678')
                (folder / f"{stem}.lightgridpack").write_bytes(b"LGPK" + bytes(12) + b"xV4\x12!")
            target = folder / "jkx_grids.pk4"
            package.build_grids(target, plan, folder, folder / "pit2.map")
            with ZipFile(target) as archive:
                self.assertEqual(archive.namelist(), [f"maps/jk2/{stem}.lightgridpack" for stem in plan["maps"]])
            (folder / "pit.lightgrid").write_text("bounces 1")
            with self.assertRaisesRegex(ValueError, "pit"):
                package.build_grids(folder / "bad.pk4", plan, folder, folder / "pit2.map")

    def test_standalone_post_does_not_require_base(self):
        maps = package.recipe()["maps"]
        self.assertEqual(list(maps), ["kejim_post", "pit", "pit2"])
        self.assertNotIn("jk2-next-base", maps["kejim_post"]["commands"][0])
        self.assertEqual(maps["pit2"], {"source": "pit2.map"})
        for entry in (maps["kejim_post"], maps["pit"]):
            self.assertIn("brush-world", entry["commands"][0])
        campaign = package.campaign
        linked = campaign.scene_arguments(Path("retail"), "post", Path("post.bsp"), campaign.GROUPED_GRID_LIGHTING)
        self.assertEqual(linked[linked.index("jk2-next-base") + 1], "kejim_base")


class PackagingTests(unittest.TestCase):
    def setUp(self):
        (ROOT / ".tmp").mkdir(exist_ok=True)
        self.temp = tempfile.TemporaryDirectory(dir=ROOT / ".tmp")
        self.addCleanup(self.temp.cleanup)
        self.build = Path(self.temp.name)
        self.module = self.build / "jkx" / check.module_filename(sys.platform)
        self.native = self.build / "content/jkx" / ("jkx-" + self.module.name)
        for path in (self.module, self.native):
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(b"synthetic identity fixture, never executed")
        content = ROOT / "content/jkx"
        pack = self.native.with_name("jkx.pk4")
        with ZipFile(pack, "w") as archive:
            for member in [content / "controls.cfg", *content.glob("def/*.def"),
                           *content.glob("materials/*.mtr"), *content.glob("strings/*_jkx.lang"),
                           *content.glob("strings/*_jkx_classic.lang")]:
                archive.write(member, member.relative_to(content))
        self.module.with_name("jkx.pk4").write_bytes(pack.read_bytes())
        self.manifest = self.build / "jkx/mod.json"
        self.metadata = {"name": "JKX", "version": "2026.11.08", "releaseDate": "2026-11-08",
                         "website": "https://github.com/mrnuku/jkx", "author": "JKX contributors",
                         "requiredopenQ4Version": "0.13.2"}
        self.manifest.write_text(json.dumps(self.metadata), encoding="utf-8")

    def reject_before_native_load(self, message):
        with patch.object(check.subprocess, "run") as native:
            with self.assertRaisesRegex(RuntimeError, message):
                check.validate(self.build)
            native.assert_not_called()

    def test_missing_and_duplicate_shared_classic_strings(self):
        pack = self.module.with_name("jkx.pk4")
        with ZipFile(pack) as archive:
            members = {name: archive.read(name) for name in archive.namelist()}
        classic = "strings/italian_jkx_classic.lang"
        base = "strings/italian_jkx.lang"
        hilt = next(line for line in members[classic].splitlines(keepends=True) if b'"#str_91200524"' in line)
        for path, replacement, message in (
            (classic, members[classic].replace(hilt, b""), "missing .*91200524"),
            (base, members[base].replace(b"{", b"{\n" + hilt, 1), "Duplicate JKX localization IDs.*91200524"),
        ):
            with self.subTest(path=path):
                with ZipFile(pack, "w") as archive:
                    for name, data in members.items():
                        archive.writestr(name, replacement if name == path else data)
                self.native.with_name("jkx.pk4").write_bytes(pack.read_bytes())
                self.reject_before_native_load(message)

    def test_missing_retail_supplements_and_rank_labels(self):
        pack = self.module.with_name("jkx.pk4")
        with ZipFile(pack) as archive:
            members = {name: archive.read(name) for name in archive.namelist()}
        for language, key in (("spanish", "90000566"), ("german", "90000567"),
                              ("french", "90067028"), ("hungarian", "91205138"),
                              ("japanese", "90000565")):
            with self.subTest(language=language, key=key):
                path = f"strings/{language}_jkx.lang"
                marker = f'"#str_{key}"'.encode()
                with ZipFile(pack, "w") as archive:
                    for name, data in members.items():
                        if name == path:
                            data = b"".join(line for line in data.splitlines(True) if marker not in line)
                        archive.writestr(name, data)
                self.native.with_name("jkx.pk4").write_bytes(pack.read_bytes())
                self.reject_before_native_load(f"missing .*{key}")

    def test_missing_module_cannot_fall_back_to_base(self):
        base = self.build / "baseoq4" / self.module.name
        base.parent.mkdir()
        base.write_bytes(self.module.read_bytes())
        self.module.unlink()
        self.reject_before_native_load("Expected one current JKX module")
        self.assertTrue(base.is_file())

    def test_ambiguous_architecture_is_not_guessed(self):
        self.module.with_name(check.module_filename(sys.platform, "arm64")).write_bytes(b"other")
        self.reject_before_native_load("Expected one current JKX module")

    def test_stale_stage_does_not_load(self):
        original = self.native.read_bytes()
        self.module.write_bytes(b"stale stage")
        self.reject_before_native_load("does not match")
        self.assertEqual(self.native.read_bytes(), original)

    def test_wrong_manifest_is_not_a_jkx_package(self):
        self.manifest.write_text(json.dumps({"name": "openQ4"}), encoding="utf-8")
        self.reject_before_native_load("missing its identity")

    def test_failed_native_probe_is_not_qualification(self):
        original = self.module.read_bytes()
        result = subprocess.CompletedProcess([], 9, "", "probe failed")
        with patch.object(check.subprocess, "run", return_value=result):
            with self.assertRaisesRegex(RuntimeError, "Native SDK export probe failed"):
                check.validate(self.build)
        self.assertEqual(self.module.read_bytes(), original)

    def test_all_engine_required_manifest_fields_are_checked(self):
        for field in ("version", "releaseDate", "website", "author", "requiredopenQ4Version"):
            for bad in (None, "", 7):
                with self.subTest(field=field, value=bad):
                    metadata = dict(self.metadata)
                    if bad is None:
                        del metadata[field]
                    else:
                        metadata[field] = bad
                    self.manifest.write_text(json.dumps(metadata), encoding="utf-8")
                    self.reject_before_native_load("requires a nonempty string field")


if __name__ == "__main__":
    unittest.main()
