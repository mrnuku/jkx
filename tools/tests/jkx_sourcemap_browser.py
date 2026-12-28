# Copyright (C) 2026 JKX
"""Run with the same tree-sitter environment as gameplay_inventory.py."""
from pathlib import Path
import sys
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "jkx"))
import sourcemap_browser as sm
import sourcemap_candidates as candidates


def definitions(source, path="game/example.cpp"):
    return sm.parse(path, source.encode())


class SourceMapTest(unittest.TestCase):
    def test_stale_inventory_anchor_requires_refresh(self):
        symbol = "src/menu.inl:Screen"
        lines = ["", "void Screen() {}"]
        with patch.object(sm.sourcemap, "source_lines", return_value=lines):
            for line in (0, 1, 3):
                with self.subTest(line=line), self.assertRaisesRegex(ValueError, "gameplay_inventory.py --write"):
                    sm.sourcemap.resolve({symbol: [("src/menu.inl", line, "Screen")]}, symbol)
            current = ("src/menu.inl", 2, "Screen")
            self.assertEqual(sm.sourcemap.resolve({symbol: [current]}, symbol), current)

    def test_scoped_blocks(self):
        lines = ["void a() {", "  if (ok)", "    apply();", "}", "}"]
        span = {"first": "if (ok)", "last": "apply();"}
        self.assertEqual(sm.sourcemap.block_range(lines, span), (1, 3))
        self.assertEqual(sm.sourcemap.block_range(["// moved", *lines], span), (2, 4))
        self.assertEqual(sm.sourcemap.block_range(lines, {}), (0, 5))
        for bad in [{"first": "if (ok)"}, dict(span, first="missing"),
                    dict(span, last="}"), dict(span, last="void a() {")]:
            with self.assertRaises(ValueError):
                sm.sourcemap.block_range(lines, bad)

    def test_explicit_renamed_pair_and_split_target(self):
        index = sm.sourcemap.DefinitionIndex()
        item = {"id": "test.step", "area": "test", "variants": {}, "blockMap": []}
        link = {"id": "test.step.1", "mode": "sp", "label": "Step", "relationship": "common", "jkx": [],
                "subsystem": "test", "responsibility": "step"}
        rows = []
        for title, name in (("jk2", "walk"), ("jk3", "move"), ("jkx", "check"), ("jkx", "apply")):
            target = title == "jkx"
            prefix = "" if target else sm.sourcemap.ROOTS[title + "sp"]
            path = ("src/" if target else "game/") + name + ".cpp"
            symbol = path + ":" + name
            key = (prefix + path, 1, name)
            index[prefix + symbol].append(key)
            index.ends[key] = 3
            if target:
                link["jkx"].append({"symbol": symbol, "sharing": "pending"})
            else:
                link[title] = [{"symbol": symbol}]
                item["variants"][title + "sp"] = {"source": [symbol]}
                rows.append({"sides": [{"working": prefix + path + "#L1", "ids": ["test.step"]}]})
        item["blockMap"].append(link)
        with patch.object(sm.sourcemap, "source_lines", return_value=["walk move check apply", "body", "}"]):
            sm.sourcemap.function_links(item, index)
            sm.implementation_maps([item], index, rows, {})
            self.assertEqual(rows[0]["maps"], rows[1]["maps"])
            self.assertEqual(rows[0]["maps"][0]["subsystem"], "test")
            self.assertEqual(rows[0]["maps"][0]["responsibility"], "step")
            self.assertEqual(len(rows[0]["maps"][0]["jkx"]), 2)
            self.assertEqual(rows[0]["maps"][0]["jkx"][0]["sharing"], "pending")
            del link["jk3"]
            with self.assertRaisesRegex(ValueError, "counterpart"):
                sm.sourcemap.function_links(item, index)

    def test_shared_location_keeps_each_responsibility(self):
        symbol = "src/example.cpp:Step"
        index = {symbol: [("src/example.cpp", 1, "Step")]}
        register = {"responsibilities": [
            {"area": area, "id": area + "." + name, "variants": {"jk3sp": {"owner": symbol}}}
            for area, name in (("actor", "motion"), ("npc", "pursuit"))
        ]}
        with (patch.object(sm.sourcemap, "source_lines", return_value=["void Step() {}"]),
              patch.object(candidates, "scan", return_value={}), patch.object(candidates.blocks, "write_local")):
            result = candidates.generate(sm.sourcemap, register, index)
        self.assertEqual(len(result["locations"]), 1)
        self.assertEqual([(row["subsystem"], row["responsibility"]) for row in result["rows"]],
                         [("actor", "motion"), ("npc", "pursuit")])

    def test_owner_candidates_keep_separate_titles(self):
        index = sm.sourcemap.DefinitionIndex()
        item = {"id": "test.step", "area": "test", "variants": {}}
        row = {"sides": []}
        for variant in ("jk2mp", "jk3mp"):
            path = sm.sourcemap.ROOTS[variant] + "game/move.c"
            source = "game/move.c:step"
            target = "src/" + variant
            for file in (path, target):
                key = (file, 1, "step")
                index.ends[key] = 1
                index[file + ":step"].append(key)
            item["variants"][variant] = {"owner": target + ":step", "reconciliation": {"structure": "pending"}}
            row["sides"].append({"working": path + "#L1", "variant": variant,
                                 "ids": [item["id"]], "sourceSymbols": {item["id"]: source}})
        with patch.object(sm.sourcemap, "source_lines", return_value=["void step() {}"]):
            sm.implementation_maps([item], index, [row], {})
        entry, = row["maps"]
        self.assertEqual((entry["subsystem"], entry["responsibility"]), ("test", "step"))
        self.assertEqual(entry["relationship"], "candidate")
        self.assertEqual(entry["targetSources"]["jk2"]["symbols"], ["src/jk2mp:step"])
        self.assertEqual(entry["targetSources"]["jk3"]["symbols"], ["src/jk3mp:step"])

    def test_mvsdk_overlay_preserves_raven_and_flags_version_decisions(self):
        release = definitions("int step(){return 1;} void old(){}")
        sdk = definitions("int step(){return jk2gameplay == VERSION_1_04;} void added(){}")
        before = release[0]["fp"].copy()
        extras = sm.compare_mvsdk(release, sdk)
        self.assertEqual(release[0]["fp"], before)
        self.assertTrue(release[0]["mvVersion"])
        self.assertIn("VERSION_1_04", release[0]["mvDiff"])
        self.assertNotIn("cleanHash", release[0])
        self.assertEqual(release[1]["mvComparison"], "unpaired")
        self.assertEqual([f["name"] for f in extras], ["added"])

    def test_numeric_and_call_drift(self):
        left = definitions("int rate(){return 2;} int step(){return rate();}")
        right = definitions("int rate(){return 3;} int step(){/* note */return rate();}")
        rate, step = sm.compare_mode(left, right)
        self.assertEqual(rate["kind"], "numbers only")
        self.assertEqual(step["kind"], "same body")
        self.assertEqual(step["inspect"], ["rate"])

    def test_conditional_and_duplicate(self):
        first = definitions("#ifdef X\nint x(){return 0;}\n#endif\n")
        self.assertEqual(sm.compare(first[0], first[0]), "conditional")
        duplicate = definitions("void go(int i){} void go(float f){}")
        self.assertEqual([state for _, _, state in sm.matches(first + duplicate, duplicate)],
                         ["unpaired"] + ["ambiguous"] * 4)

    def test_history(self):
        for value, a, b, trend in ((1, "x", "x", "shared edit"), (1, "x", "y", "diverged"),
                                   (2, "x", "x", "converged")):
            left = definitions("int f(){return 1;}")
            right = definitions(f"int f(){{return {value};}}")
            for f, digest in ((left[0], a), (right[0], b)):
                f.update(cleanHash=digest, drift="different body", local="diagnostic")
            self.assertEqual(sm.compare_mode(left, right)[0]["trend"], trend)

    def test_component_isolation(self):
        a = definitions("void tick(){}")
        b = definitions("void tick(){}", "cgame/example.cpp")
        self.assertTrue(all(kind != "paired" for _, _, kind in sm.matches(a, b)))


if __name__ == "__main__":
    unittest.main()
