# Copyright (C) 2026 JKX
"""Offline historical arsenal dependency and native phase-publication checks."""
import importlib.util
from pathlib import Path
import sys
import tempfile
import unittest
from unittest import mock

ROOT = Path(__file__).resolve().parents[2]
WEAPONS = (
    "repeater", "flechette", "rocket", "demp2", "thermal", "bowcaster",
    "disruptor", "tripmine", "detpack", "baton",
)

EXPECTED = (
    "jk2-arsenal-data",
    "jk2-saber-directions", "jk2-saber-styles", "jk2-player-saber",
    "jk2-jedi-hilts", "jk2-saber-contacts",
    *("jk2-player-" + name for name in WEAPONS),
    "jk2-weapon-presentation", "jk2-arsenal-pickups",
)


def driver(script="convert_kejim_campaign"):
    build = ROOT / "tools/build"
    spec = importlib.util.spec_from_file_location(script, build / f"{script}.py")
    module = importlib.util.module_from_spec(spec)
    with mock.patch.object(sys, "path", [str(build), *sys.path]):
        spec.loader.exec_module(module)
    return module


class CampaignAssetClosure(unittest.TestCase):
    def test_classic_art_refresh_protects_existing_media(self):
        import json
        import re
        module = driver("../jkx/stage_mp_icons")
        with tempfile.TemporaryDirectory(dir=ROOT / ".tmp") as tmp:
            root = Path(tmp).resolve()
            installed = root / "installed"
            game = root / "profile"
            receipt = root / "hud.json"
            material = "materials/jk2/classic_icons.mtr"
            fixed = (ROOT / "content/jkx/materials/classic_hud.mtr").read_text(encoding="utf8")
            images = set(re.findall(r'map\s+"?(textures/jk2/gfx/[^"\s]+)', fixed))
            shared = [f"textures/jkx/gfx/hud/{n}.tga" for n in range(16)]
            for name in [*images, *shared]:
                path = game / name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(b"retail")
            (game / material).parent.mkdir(parents=True)
            (game / material).write_text("".join(f"map {key}\n" for key in shared))
            existing = installed / shared[0]
            existing.parent.mkdir(parents=True)
            existing.write_bytes(b"edited")
            with self.assertRaises(FileExistsError):
                module.stage(game, installed, receipt)
            self.assertFalse(receipt.exists())
            self.assertEqual(existing.read_bytes(), b"edited")
            existing.write_bytes(b"retail")
            module.stage(game, installed, receipt)
            owned = json.loads(receipt.read_text())
            self.assertEqual(set(owned), images | set(shared[1:]) | {material})
            self.assertEqual(existing.read_bytes(), b"retail")

    def export_fixture(self, module, calls, check):
        scratch = ROOT / ".tmp"
        scratch.mkdir(exist_ok=True)
        directory = tempfile.TemporaryDirectory(dir=scratch)
        self.addCleanup(directory.cleanup)
        root = Path(directory.name).resolve()
        game = root / "isolated-profile/jkx"
        retail = root / "read-only-retail/base"
        retail.mkdir(parents=True)

        def run(label, args):
            calls.append((label, args))
            if label == "jk2-arena-text":
                self.assertEqual(args, ["+jkxQ3Convert", "--title", "jk2", "arena-text", str(retail)])
                log = ["jkxQ3Convert: exported jk2 arena text"]
                for key in module.arena_text_outputs("jk2"):
                    output = game / "q3campaign" / key
                    output.parent.mkdir(parents=True, exist_ok=True)
                    output.write_bytes(b"native")
                    log.append(f"jkxQ3Convert: campaign output {key}")
                return "\n".join(log)

        with (mock.patch.object(module, "export_movement_media"), mock.patch.object(module, "export_jan_movement"),
              mock.patch.object(module, "require_file", side_effect=check)):
            module.export_assets(run, game, retail)
        for key in module.arena_text_outputs("jk2"):
            self.assertEqual((game / key).read_bytes(), b"native")
        self.assertFalse(any(retail.iterdir()))
        return game, retail

    def test_historical_arsenal_dependency_order(self):
        module = driver()
        arsenal = module.PHASES["arsenal"]
        self.assertEqual([name for name, _ in arsenal],
                         list(EXPECTED))
        phases = list(module.PHASES)
        self.assertLess(phases.index("bryar"), phases.index("arsenal"))
        self.assertEqual(arsenal[0][1], "def/jk2_arsenal_data.def")
        self.assertEqual(arsenal[-1][1], "def/arsenal_pickups.def")
        self.assertEqual(module.ADDITIONAL_OUTPUTS["jk2-arsenal-pickups"],
                         "models/jk2/items/rockets.lwo")

    def test_asset_commands_use_read_only_retail_argument_and_check_publications(self):
        module = driver()
        calls = []
        checked = []
        game, retail = self.export_fixture(module, calls, checked.append)
        arguments = dict(calls)["arsenal"]
        expected = []
        for name in EXPECTED:
            expected.extend(("+jkxQ3Convert", name, str(retail)))
        self.assertEqual(arguments, expected)
        self.assertIn(game / "def/jk2_arsenal_data.def", checked)
        self.assertIn(game / "def/arsenal_pickups.def", checked)
        self.assertIn(game / "models/jk2/items/rockets.lwo", checked)
        self.assertEqual(dict(calls)["jedi-blade-sounds"], [
            "+jkxQ3Convert", "--title", "jk2", "outcast-gameplay-sounds", str(retail),
            "+jkxQ3Convert", "--title", "jk2", "outcast-saber-sounds", str(retail),
        ])
        for sample in module.OUTCAST_GAMEPLAY_SOUNDS + module.OUTCAST_SABER_SOUNDS + module.PLAYER_SABER_SOUNDS:
            self.assertIn(game / sample, checked)
        for media in ("models/jk2/demp2_shell.lwo", "textures/jkx/gfx/effects/plasma.jpg",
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
                      "effects/jk2/disruptor_full.fx"):
            self.assertIn(game / media, checked)

    def test_weapon_effects_preflight_prevents_partial_refresh(self):
        module = driver()
        with tempfile.TemporaryDirectory(dir=ROOT / ".tmp") as directory:
            root = Path(directory).resolve()
            source, dest = root / "export", root / "stage"
            for media in module.WEAPON_EFFECT_MEDIA:
                (source / media).parent.mkdir(parents=True, exist_ok=True)
                (source / media).write_bytes(b"native")
            conflict = dest / module.WEAPON_EFFECT_MEDIA[-1]
            conflict.parent.mkdir(parents=True)
            conflict.write_bytes(b"edited")
            with self.assertRaises(FileExistsError):
                module.stage_weapon_effects(source, dest)
            self.assertFalse((dest / module.WEAPON_EFFECT_MEDIA[0]).exists())
            self.assertEqual(conflict.read_bytes(), b"edited")
            conflict.write_bytes(b"native")
            module.stage_weapon_effects(source, dest)
            module.stage_weapon_effects(source, dest)
            for media in module.WEAPON_EFFECT_MEDIA:
                self.assertEqual((dest / media).read_bytes(), b"native")

    def test_missing_arsenal_marker_stops_dependency_pipeline(self):
        module = driver()

        def check(path):
            if path.name == missing:
                raise FileNotFoundError(path)

        for missing in ("jk2_arsenal_data.def", "arsenal_pickups.def"):
            calls = []
            with self.subTest(missing=missing):
                with self.assertRaises(FileNotFoundError) as failure:
                    self.export_fixture(module, calls, check)
                self.assertEqual(failure.exception.args[0].name, missing)
                self.assertEqual(calls[-1][0], "arsenal")
                self.assertNotIn("score", dict(calls))

    def test_thermal_refresh_only_replaces_owned_native_definition(self):
        module = driver("convert_yavin")
        key = "def/player_thermal.def"
        scratch = ROOT / ".tmp"
        scratch.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=scratch) as directory:
            root = Path(directory).resolve()
            module.ROOT = root
            module.RUNTIME = root / "runtime"
            module.PROFILE = root / ".tmp/jkx/test-profiles/charge-light"
            source = module.PROFILE / "jkx" / key
            dest = module.RUNTIME / "jkx" / key
            source.parent.mkdir(parents=True)
            dest.parent.mkdir(parents=True)
            neighbor = dest.with_name("player_disruptor.def")
            neighbor.write_bytes(b"unchanged")
            effect = "effects/jk2/thermal/explosion.fx"
            graph = module.PROFILE / "jkx" / effect
            graph.parent.mkdir(parents=True)
            installed_graph = module.RUNTIME / "jkx" / effect
            data = b'"fx_detonate" "effects/jk2/thermal/explosion.fx"\nentityDef thermal_shockwave\n{\n"size2_1" "1 2 3"\n}\n'

            def convert(client, runtime, q4, profile, cache, label, command, timeout, **kwargs):
                self.assertEqual(profile, module.PROFILE)
                self.assertEqual(label, "outcast-thermal")
                self.assertEqual(kwargs["render_api"], "vulkan")
                self.assertEqual(command, ["+jkxQ3Convert", "jk2-player-thermal", str(root),
                                           "--definition-only"])
                source.write_bytes(data)
                graph.write_bytes(b"ravenShake")
                return ""

            args = ["convert_yavin.py", "--q4", str(root), "--title", "jk2", "--retail-base", str(root), "thermal"]
            with mock.patch.object(sys, "argv", args), mock.patch.object(module, "native_run", side_effect=convert):
                dest.write_bytes(b"unowned")
                with self.assertRaises(FileExistsError):
                    module.main()
                self.assertEqual(dest.read_bytes(), b"unowned")
                dest.unlink()
                module.main()
                self.assertTrue((root / ".tmp/jkx/jk2-thermal.json").is_file())
                data = b"// refreshed\n" + data
                module.main()
                self.assertEqual(dest.read_bytes(), data)
                original = data
                data = b"entityDef thermal_shockwave\n"
                with self.assertRaises(ValueError):
                    module.main()
                self.assertFalse(source.exists())
                self.assertEqual(dest.read_bytes(), original)
                self.assertFalse(graph.exists())
                self.assertEqual(installed_graph.read_bytes(), b"ravenShake")
                installed_graph.write_bytes(b"edited graph")
                with self.assertRaises(FileExistsError):
                    module.main()
                self.assertEqual(installed_graph.read_bytes(), b"edited graph")
                installed_graph.write_bytes(b"ravenShake")
                dest.write_bytes(b"edited")
                with self.assertRaises(FileExistsError):
                    module.main()
                self.assertEqual(dest.read_bytes(), b"edited")
                self.assertEqual(neighbor.read_bytes(), b"unchanged")

    def test_academy_equipment_follows_native_output(self):
        module = driver("convert_yavin")
        with tempfile.TemporaryDirectory(dir=ROOT / ".tmp") as directory:
            root = Path(directory).resolve()
            module.ROOT = root
            module.RUNTIME = root / "runtime"
            module.PROFILE = root / ".tmp/jkx/test-profiles/equipment"
            key = "sound/jk3/weapons/force/heal1_f.wav"

            def convert(label, command):
                self.assertEqual(label, "academy-equipment")
                self.assertEqual(command, ["+jkxQ3Convert", "--title", "jk3", "campaign-assets",
                                           str(root), "equipment", "+quit"])
                output = module.PROFILE / "jkx/q3campaign" / key
                output.parent.mkdir(parents=True)
                output.write_bytes(b"native sample")
                return f"jkxQ3Convert: campaign output {key}\njkxQ3Convert: Academy campaign export complete equipment"

            module.publish_equipment(root, convert, "jk3")
            dest = module.RUNTIME / "jkx" / key
            self.assertEqual(dest.read_bytes(), b"native sample")
            module.publish_equipment(root, self.fail, "jk3")
            dest.write_bytes(b"changed")
            with self.assertRaisesRegex(ValueError, "Changed equipment"):
                module.publish_equipment(root, self.fail, "jk3")

    def test_arena_waves_keep_their_verified_publisher(self):
        import json
        module = driver("stage_jk2_bots")
        with tempfile.TemporaryDirectory(dir=ROOT / ".tmp") as directory, mock.patch.object(
                sys, "path", [str(ROOT / "tools/build"), *sys.path]):
            import convert_kejim_campaign as campaign
            root = Path(directory).resolve()
            module.ROOT = root
            receipt = root / ".tmp/jkx/jk3-arena-text.json"
            receipt.parent.mkdir(parents=True)
            bank = "sound/jk3_arena.sndshd"
            sample = "sound/jk3/player/talk.wav"
            installed = root / "runtime/jkx"
            profile = root / "profile/jkx"
            (installed / sample).parent.mkdir(parents=True)
            (installed / sample).write_bytes(b"other publisher")

            def export(game, *args, **kwargs):
                keys = [bank] if (game / sample).exists() else [bank, sample]
                for key in keys:
                    target = game / "q3campaign" / key
                    target.parent.mkdir(parents=True, exist_ok=True)
                    target.write_bytes(b"other publisher" if key == sample else b"declaration")
                return keys

            def refresh():
                module.publish_arena_text("jk3", root, root, installed.parent, profile.parent, root, refresh=True)

            with (mock.patch.object(campaign, "arena_text_outputs", return_value=[bank, sample]),
                  mock.patch.object(campaign, "collect_campaign_batch", side_effect=export)):
                refresh()
                self.assertEqual(list(json.loads(receipt.read_text())), [bank])
                (profile / sample).parent.mkdir(parents=True)
                (profile / sample).write_bytes(b"other publisher")
                refresh()
                (installed / sample).write_bytes(b"edited")
                with self.assertRaisesRegex(ValueError, "Unverified"):
                    refresh()
                self.assertEqual((installed / sample).read_bytes(), b"edited")

    def test_arena_previews_retire_only_verified_copies(self):
        import json
        from hashlib import sha256
        module = driver("stage_jk2_bots")
        with tempfile.TemporaryDirectory(dir=ROOT / ".tmp") as directory, mock.patch.object(
                sys, "path", [str(ROOT / "tools/build"), *sys.path]):
            import convert_kejim_campaign as campaign
            root = module.ROOT = Path(directory).resolve()
            receipt = root / ".tmp/jkx/jk3-arena-text.json"
            receipt.parent.mkdir(parents=True)
            installed = root / "runtime/jkx"
            old = "textures/jk3/hud/levelshots/ffa2.jpg"
            new = "textures/jk3/levelshots/mp/ffa2.jpg"
            (installed / old).parent.mkdir(parents=True)
            (installed / old).write_bytes(b"edited")
            receipt.write_text(json.dumps({old: sha256(b"preview").hexdigest()}))

            def export(game, *args, **kwargs):
                target = game / "q3campaign" / new
                target.parent.mkdir(parents=True, exist_ok=True)
                target.write_bytes(b"preview")
                return [new]

            def refresh():
                module.publish_arena_text("jk3", root, root, installed.parent, root / "profile", root)

            with (mock.patch.object(campaign, "arena_text_outputs", return_value=[new]),
                  mock.patch.object(campaign, "collect_campaign_batch", side_effect=export)):
                with self.assertRaisesRegex(ValueError, "Changed arena HUD"):
                    refresh()
                self.assertEqual((installed / old).read_bytes(), b"edited")
                (installed / old).write_bytes(b"preview")
                refresh()
                self.assertFalse((installed / old).exists())
                self.assertEqual((installed / new).read_bytes(), b"preview")
                self.assertEqual(list(json.loads(receipt.read_text())), [new])

    def test_outcast_arsenal_refresh_uses_native_batch_and_preserves_edits(self):
        module = driver("convert_yavin")
        key = "def/jk2_arsenal_data.def"
        scratch = ROOT / ".tmp"
        scratch.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=scratch) as directory:
            root = Path(directory).resolve()
            module.ROOT = root
            module.RUNTIME = root / "runtime"
            module.PROFILE = root / ".tmp/jkx/test-profiles/charge-light"
            module.PROFILE.mkdir(parents=True)

            def convert(client, runtime, q4, profile, cache, label, command, timeout, **kwargs):
                self.assertEqual(profile, module.PROFILE)
                self.assertEqual(kwargs["render_api"], "vulkan")
                if label == "jk2-equipment":
                    prefix = ["+jkxQ3Convert", "--title", "jk2", "--namespace", "jk2"]
                    self.assertEqual(command, prefix + ["md3-model", str(root), "models/players/remote/lower.md3",
                                                        "outcast_seeker"] + prefix + ["sound", str(root),
                                                        "sound/chars/seeker/misc/hiss.wav", "outcast_seeker", "+quit"])
                    for asset in ("models/jk2/outcast_seeker.lwo", "sound/jk2/outcast_seeker.wav"):
                        output = profile / "jkx" / asset
                        output.parent.mkdir(parents=True, exist_ok=True)
                        output.write_bytes(b"seeker")
                    return ""
                self.assertEqual(label, "outcast-arsenal")
                self.assertEqual(command, ["+jkxQ3Convert", "jk2-arsenal-data", str(root), "--batch"])
                output = profile / "jkx/q3campaign" / key
                output.parent.mkdir(parents=True, exist_ok=True)
                output.write_bytes(b"native data")
                return f"jkxQ3Convert: campaign output {key}\njkxQ3Convert: Outcast arsenal export complete\n"

            args = ["convert_yavin.py", "--q4", str(root), "--title", "jk2", "--retail-base", str(root), "arsenal"]
            with (mock.patch.object(sys, "argv", args), mock.patch.object(module, "native_run", side_effect=convert),
                  mock.patch.object(module, "source_members", side_effect=AssertionError("Unexpected Academy source scan"))):
                module.main()
                dest = module.RUNTIME / "jkx" / key
                self.assertEqual(dest.read_bytes(), b"native data")
                self.assertEqual((module.RUNTIME / "jkx/models/jk2/outcast_seeker.lwo").read_bytes(), b"seeker")
                self.assertTrue((root / ".tmp/jkx/jk2-arsenal.json").is_file())
                module.main()
                dest.write_bytes(b"edited")
                with self.assertRaises(FileExistsError):
                    module.main()
                self.assertEqual(dest.read_bytes(), b"edited")


if __name__ == "__main__":
    unittest.main()
