# Copyright (C) 2026 JKX
"""Check campaign bake isolation without touching an installed map."""
from pathlib import Path
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from convert_kejim_campaign import bake_scene_grid


class CampaignGrid(unittest.TestCase):
    def test_exit_during_bake(self):
        (ROOT / ".tmp").mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=ROOT / ".tmp") as directory:
            profile = Path(directory)
            configs = profile / "jkx/configs"
            configs.mkdir(parents=True)
            proc = profile / "yavin1.proc"
            proc.write_text("interAreaPortals { /* numAreas = */ 3", encoding="ascii")

            def redirected(label, args):
                commands = (configs / "campaign_yavin1_grid_bake.cfg").read_text()
                self.assertIn("devmap jk3/yavin1\n", commands)
                self.assertIn("bakeLightGrids size64", commands)
                self.assertNotIn("force", commands)
                self.assertEqual(args[args.index("r_surfaceLights") + 1], "3")
                return "Map: jk3/yavin1\nMap: jk3/yavin1b\nJKX_CAMPAIGN_YAVIN1_GRID_END\n"

            with self.assertRaisesRegex(RuntimeError, "Grid session left jk3/yavin1"):
                bake_scene_grid(redirected, profile, "yavin1", compiled_proc=proc, bounces=1)
            self.assertFalse(list(configs.iterdir()))


if __name__ == "__main__":
    unittest.main()
