"""Offline historical arsenal dependency and native phase-publication checks."""
import importlib.util
from pathlib import Path
import unittest
from unittest import mock

ROOT = Path(__file__).resolve().parents[2]
WEAPONS = (
    "repeater", "flechette", "rocket", "demp2", "thermal", "bowcaster",
    "disruptor", "tripmine", "detpack", "baton",
)

EXPECTED = (
    "jk2-saber-directions", "jk2-saber-styles", "jk2-player-saber",
    *("jk2-player-" + name for name in WEAPONS),
    "jk2-weapon-presentation", "jk2-arsenal-pickups",
)


def driver():
    spec = importlib.util.spec_from_file_location("kejim_asset_test", ROOT / "tools/build/convert_kejim_campaign.py")
    module = importlib.util.module_from_spec(spec)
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
        self.assertEqual(arsenal[-1][1], "def/jkx_arsenal_pickups.def")
        self.assertEqual(module.ADDITIONAL_OUTPUTS["jk2-arsenal-pickups"],
                         "models/jk2/jkx_arsenal_rockets.lwo")

    def test_asset_commands_use_read_only_retail_argument_and_check_publications(self):
        module = driver()
        calls = []
        checked = []
        game = Path("isolated-profile/jkx")
        retail = Path("read-only-retail/base")
        with mock.patch.object(module, "export_jan_movement"), mock.patch.object(module, "require_file", side_effect=checked.append):
            module.export_assets(lambda label, args: calls.append((label, args)), game, retail)
        arguments = dict(calls)["arsenal"]
        expected = []
        for name in EXPECTED:
            expected.extend(("+q3Convert", name, str(retail)))
        self.assertEqual(arguments, expected)
        self.assertIn(game / "def/jkx_arsenal_pickups.def", checked)
        self.assertIn(game / "models/jk2/jkx_arsenal_rockets.lwo", checked)

    def test_missing_final_pickup_marker_stops_dependency_pipeline(self):
        module = driver()
        calls = []

        def check(path):
            if path.name == "jkx_arsenal_pickups.def":
                raise FileNotFoundError("Missing native pickup publication")

        with mock.patch.object(module, "export_jan_movement"), mock.patch.object(module, "require_file", side_effect=check):
            with self.assertRaises(FileNotFoundError):
                module.export_assets(lambda label, args: calls.append(label), Path("profile/jkx"), Path("retail/base"))
        self.assertEqual(calls[-1], "arsenal")
        self.assertNotIn("score", calls)


if __name__ == "__main__":
    unittest.main()
