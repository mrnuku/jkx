# Copyright (C) 2026 JKX
"""Check native timing receipts and the BSP benchmark command boundaries."""
import json
from pathlib import Path
import sys
import tempfile
import unittest
from zipfile import ZipFile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
import benchmark_jkx_bsp as bench


class BenchmarkTests(unittest.TestCase):
    def setUp(self):
        self.begin = "[3102]JKX_BSP_BEGIN [3102]\n"
        self.export = "[3241]jkxQ3Convert: wrote maps/jk3/yavin1.map (5776 brushes: 5702 opaque)\n"
        self.end = "[3243]JKX_BSP_END [3243]\n"

    def test_only_command_time(self):
        self.assertEqual(bench.measure(self.begin + self.export + self.end, "yavin1"), (141, 5776))

    def test_packed_scene(self):
        with tempfile.TemporaryDirectory() as tmp:
            game = Path(tmp)
            pack = game / "products/maps_jk3_yavin1.pk4"
            pack.parent.mkdir()
            with ZipFile(pack, "w") as archive:
                archive.writestr("maps/jk3/yavin1.map", b"fixture")
            files, info = bench.packed_outputs(game, "yavin1", ["map"])
            self.assertEqual(files["map"]["bytes"], 7)
            self.assertEqual(info["members"], 1)
            self.assertEqual(info["sha256"], bench.sha256_file(pack))
            leak = game / "maps/escaped.map"
            leak.parent.mkdir()
            leak.touch()
            with self.assertRaisesRegex(ValueError, "Unexpected loose"):
                bench.packed_outputs(game, "yavin1", ["map"])
            leak.unlink()
            with ZipFile(pack, "a") as archive:
                archive.writestr("maps/jk3/Yavin1.map", b"collision")
            with self.assertRaisesRegex(ValueError, "Duplicate"):
                bench.packed_outputs(game, "yavin1", ["map"])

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


class ComparisonTests(unittest.TestCase):
    def setUp(self):
        scratch = bench.ROOT / ".tmp"
        scratch.mkdir(exist_ok=True)
        work = tempfile.TemporaryDirectory(dir=scratch)
        self.addCleanup(work.cleanup)
        self.folder = Path(work.name)

    def report(self, *stems, raw=False):
        data = dict(mode="bsp-only" if raw else "campaign-scene", client="old", archives={}, maps={})
        for stem in stems:
            title = bench.TITLES[stem]
            if not raw:
                data["archives"][title] = {"assets.pk3": "digest"}
                if title == "jk2":
                    data["kejim_inputs"] = {"def/example.def": "input"}
            command = bench.scene(stem, Path(f"{stem}.bsp"), None if raw else Path("base"))
            data["maps"][stem] = dict(source="digest", bytes=11, command=command, stable=True, samples=[
                dict(module="old", brushes=4, outputs={"map": {"bytes": 7, "sha256": "hash"}},
                     scene_ms=ms, wall_ms=ms+10) for ms in (120, 110, 150)])
        return data

    def save(self, data, name="results.json"):
        path = self.folder / name
        path.write_text(json.dumps(data), encoding="utf-8")
        return path

    def test_split_campaign_and_legacy_medians(self):
        prior = self.report("yavin1", "yavin1b")
        del prior["mode"]
        paths = [self.save(prior), self.save(self.report("kejim_post"), "post.json")]
        current = self.report("kejim_post", "yavin1")
        current["client"] = "new"
        bases = bench.comparison_bases(current, paths)
        self.assertEqual(set(bases), {"kejim_post", "yavin1"})
        row = current["maps"]["yavin1"]
        row.update(median_ms=95, median_wall_ms=140)
        row["samples"][-1]["module"] = "new"
        result = bench.compare(row, bases["yavin1"])
        self.assertEqual(result["changed"], [])
        self.assertEqual((result["delta_ms"], result["delta_wall_ms"]), (-25, 10))

    def test_raw_output_drift(self):
        current = self.report("yavin1", raw=True)
        path = self.save(self.report("yavin1", "yavin1b", raw=True))
        base = bench.comparison_bases(current, [path])["yavin1"]
        row = current["maps"]["yavin1"]
        row.update(median_ms=120, median_wall_ms=130)
        row["samples"][-1]["outputs"]["map"]["sha256"] = "changed"
        row["samples"][-1]["brushes"] += 1
        self.assertEqual(bench.compare(row, base)["changed"], ["outputs", "brushes"])

    def test_reject_incompatible_inputs(self):
        current = self.report("kejim_post")
        for key in ("source", "bytes", "command", "mode", "archives", "kejim_inputs"):
            prior = self.report("kejim_post")
            fields = prior if key in prior else prior["maps"]["kejim_post"]
            fields[key] = {} if key in ("archives", "kejim_inputs") else "changed"
            with self.subTest(key=key), self.assertRaises(ValueError):
                bench.comparison_bases(current, [self.save(prior)])

    def test_reject_missing_duplicate_or_unstable_baseline(self):
        current = self.report("yavin1")
        path = self.save(current)
        for paths in ([path, path], [self.save(self.report("yavin1b"), "other.json")]):
            with self.assertRaises(ValueError):
                bench.comparison_bases(current, paths)
        prior = self.report("yavin1")
        prior["maps"]["yavin1"]["samples"][1]["module"] = "different"
        with self.assertRaisesRegex(ValueError, "unstable"):
            bench.comparison_bases(current, [self.save(prior)])


if __name__ == "__main__":
    unittest.main()
