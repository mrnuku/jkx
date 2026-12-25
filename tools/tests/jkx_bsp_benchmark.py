"""Check native timing receipts and the BSP benchmark command boundaries."""
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
import benchmark_jkx_bsp as bench


class BenchmarkTests(unittest.TestCase):
    def setUp(self):
        self.begin = "[3102]JKX_BSP_BEGIN [3102]\n"
        self.export = "[3241]jkxQ3Convert: wrote maps/jk3/yavin1.map (5776 brushes: 5702 opaque)\n"
        self.end = "[3243]JKX_BSP_END [3243]\n"

    def test_only_command_time(self):
        self.assertEqual(bench.measure(self.begin + self.export + self.end, "yavin1"), (141, 5776))

    def test_invalid_receipts(self):
        for log in (self.begin + self.end, self.export + self.begin + self.end,
                    self.begin + self.export, self.begin * 2 + self.export + self.end,
                    self.begin + self.export * 2 + self.end, self.end + self.export + self.begin,
                    self.begin + self.export.replace("yavin1", "yavin1b") + self.end):
            with self.subTest(log=log), self.assertRaises(ValueError):
                bench.measure(log, "yavin1")

    def test_bsp_and_campaign_modes(self):
        for stem, title in bench.TITLES.items():
            bsp = Path(stem + ".bsp")
            raw = bench.scene(stem, bsp, None)
            self.assertEqual(raw[-4:], ["scene", str(bsp), "0", stem])
            self.assertEqual(raw[raw.index("--title") + 1], title)
            full = bench.scene(stem, bsp, Path("base"))
            self.assertIn("brush-world", full)
            self.assertIn("trim-lights", full)
            self.assertEqual("jk2-player-kyle" in full, title == "jk2")
            self.assertFalse(any(arg in full for arg in ("+dmap", "+map", "+bakeLightGrids")))

    def test_incomplete_kejim_export(self):
        receipt = self.export.replace("jk3/yavin1", "jk2/kejim_post")
        warning = "[3200]jkxQ3Convert: standalone Post omits incomplete first walkway activation\n"
        with self.assertRaisesRegex(ValueError, "Incomplete"):
            bench.measure(self.begin + warning + receipt + self.end, "kejim_post")

    def test_fixture_inputs_are_unique_relative_files(self):
        self.assertEqual(len(bench.KEJIM_INPUTS), len({p.casefold() for p in bench.KEJIM_INPUTS}))
        for name in bench.KEJIM_INPUTS:
            path = Path(name)
            self.assertFalse(path.anchor)
            self.assertNotIn("..", path.parts)
            self.assertNotEqual(path.parts[0], "maps")


if __name__ == "__main__":
    unittest.main()
