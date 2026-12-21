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
                         "models/jk2/arsenal_rockets.lwo")

    def test_asset_commands_use_read_only_retail_argument_and_check_publications(self):
        module = driver()
        calls = []
        checked = []
        game = Path("isolated-profile/jkx")
        retail = Path("read-only-retail/base")
        with (mock.patch.object(module, "export_movement_media"), mock.patch.object(module, "export_jan_movement"),
              mock.patch.object(module, "require_file", side_effect=checked.append)):
            module.export_assets(lambda label, args: calls.append((label, args)), game, retail)
        arguments = dict(calls)["arsenal"]
        expected = []
        for name in EXPECTED:
            expected.extend(("+jkxQ3Convert", name, str(retail)))
        self.assertEqual(arguments, expected)
        self.assertIn(game / "def/jk2_arsenal_data.def", checked)
        self.assertIn(game / "def/arsenal_pickups.def", checked)
        self.assertIn(game / "models/jk2/arsenal_rockets.lwo", checked)

    def test_missing_arsenal_marker_stops_dependency_pipeline(self):
        module = driver()

        def check(path):
            if path.name == missing:
                raise FileNotFoundError(path)

        for missing in ("jk2_arsenal_data.def", "arsenal_pickups.def"):
            calls = []
            with (self.subTest(missing=missing), mock.patch.object(module, "export_movement_media"),
                  mock.patch.object(module, "export_jan_movement"), mock.patch.object(module, "require_file", side_effect=check)):
                with self.assertRaises(FileNotFoundError):
                    module.export_assets(lambda label, args: calls.append(label), Path("profile/jkx"), Path("retail/base"))
                self.assertEqual(calls[-1], "arsenal")
                self.assertNotIn("score", calls)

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
                self.assertEqual(label, "outcast-arsenal")
                self.assertEqual(kwargs["render_api"], "vulkan")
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
                self.assertTrue((root / ".tmp/jkx/jk2-arsenal.json").is_file())
                module.main()
                dest.write_bytes(b"edited")
                with self.assertRaises(FileExistsError):
                    module.main()
                self.assertEqual(dest.read_bytes(), b"edited")


if __name__ == "__main__":
    unittest.main()
