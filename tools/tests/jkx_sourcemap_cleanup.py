# Copyright (C) 2026 JKX
"""Check CL intake grouping without contacting the workspace."""
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "jkx"))
from sourcemap_cleanup import intake

FILE = "src/game/jkx/sp/ai/Example.h"


def target(line, variant, kind="If", usr="example"):
    return dict(symbol=FILE + ":Example", sharing=dict(variants=[variant]),
                descriptor=dict(file=FILE, usr=usr, line=line, endLine=line, column=1, endColumn=2,
                                kind=kind, fingerprint="same", provisional=False))


def report(*targets):
    return intake(dict(responsibilities=[dict(area="npc", blockMap=[dict(id="npc.test", jkx=targets)])]),
                  {FILE, "src/game/jkx/Unused.h"})


class Cleanup(unittest.TestCase):
    def test_shifted_nested_range(self):
        result = report(target(2, "jk2sp"), target(4, "jk3sp"))
        self.assertEqual(result["unmapped"], ["src/game/jkx/Unused.h"])
        item, = result["ranges"]
        self.assertTrue(item["checkLocation"])
        self.assertEqual(item["placement"], "exact")
        self.assertEqual([d["placement"] for d in item["decisions"]], ["broad", "broad"])

    def test_crossing_and_distinct_functions(self):
        result = report(target(1, "jk2mp"), target(1, "jk3mp"), target(2, "jk3sp", usr="other"))
        self.assertEqual(result["counts"]["crossingTargets"], 2)
        self.assertEqual(result["counts"]["crossing"], 1)
        self.assertEqual(result["counts"]["ranges"], 2)

    def test_missing_identity_or_pending(self):
        self.assertEqual(report(target(1, "jk2sp", usr=""), target(2, "jk2sp", usr=""))["counts"]["ranges"], 2)
        with self.assertRaises(ValueError):
            report(dict(target(1, "jk3sp"), sharing="pending"))


if __name__ == "__main__":
    unittest.main()
