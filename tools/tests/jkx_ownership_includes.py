# Copyright (C) 2026 JKX
"""Verify ownership dependency rules and the current JKX include boundary."""
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "jkx"))
import ownership_includes as includes


class Dependencies(unittest.TestCase):
    def test_scopes(self):
        self.assertEqual(len(includes.PARTICIPANTS), 9)
        for owner in includes.SCOPES:
            self.assertEqual(includes.relation(owner, "common"), "compatible")
            self.assertEqual(includes.relation(owner, owner), "compatible")
        for variant in includes.VARIANTS:
            for shared in (variant[:3], variant[3:]):
                self.assertEqual(includes.relation(variant, shared), "compatible")
                self.assertEqual(includes.relation(shared, variant), "narrower")
        self.assertEqual(includes.relation("sp", "jk3"), "overlap")
        self.assertEqual(includes.relation("jk2mp", "jk3mp"), "disjoint")
        self.assertEqual(includes.relation("mp", "sp"), "disjoint")

    def test_paths_cycles_and_changes(self):
        (includes.ROOT / ".tmp").mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=includes.ROOT / ".tmp") as work:
            root = Path(work)
            game = root / includes.JKX
            (game / "jk3").mkdir(parents=True)
            (game / "ai").mkdir()
            (game / "ai/A.h").write_text(
                '/* #include "junk.h" */\n#if 0\n#include "../jk3/B.h"\n#endif\n', encoding="utf8")
            (game / "jk3/B.h").write_text('#include <jkx/ai/A.h>\n#include "absent.h"\n', encoding="utf8")
            report = includes.audit(root)
            self.assertEqual(len(report["cycles"]), 1)
            self.assertEqual(report["scopeCycles"], [["common", "jk3"]])
            self.assertEqual(report["edges"][0]["line"], 3)
            self.assertEqual(len(report["unresolved"]), 1)
            self.assertEqual(includes.review_edges(report), ["narrower ai/A.h -> jk3/B.h"])
            self.assertEqual(len(includes.violations(report, ["stale"])), 4)

    def test_checkout(self):
        baseline = includes.BASELINE.read_text(encoding="utf8").splitlines()
        self.assertEqual(baseline, sorted(set(baseline)))
        self.assertEqual(includes.violations(includes.audit(), baseline), [])


if __name__ == "__main__":
    unittest.main()
