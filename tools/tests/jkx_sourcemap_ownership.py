# Copyright (C) 2026 JKX
"""Physical placement recommendations must respect independent block reviews."""
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "jkx"))
import sourcemap_ownership as placement
import sourcemap_sharing as sharing


def row(*groups, path="weapon/Test.h", resolved=True):
    path = placement.ROOT + path
    decisions = []
    for i, group in enumerate(groups, 1):
        participants = group.split()
        decisions.append(dict(block="saber.test.sp", target=i, subsystem="saber", symbol=path + ":test::method",
                              scope=sharing.scope(participants) if group != "pending" else "pending",
                              review=dict(variants=participants) if group != "pending" else "pending",
                              resolution="unchanged" if resolved else "modified"))
    return dict(file=path if resolved else None, line=4 if resolved else None, decisions=decisions)


class OwnershipTests(unittest.TestCase):
    def test_dashboard_accounts_for_repeated_and_unresolved_reviews(self):
        report = placement.inventory([row("jk3mp jk3sp", "jk3sp jk3mp"), row("pending", resolved=False)])
        totals = dict(pending=1, jk3=2)
        self.assertIn("1 repeated", " ".join(placement.summary(report, totals)))
        with self.assertRaisesRegex(ValueError, "matrix"):
            placement.summary(report, dict(pending=1, jk2=2))
        with self.assertRaisesRegex(ValueError, "range"):
            placement.summary(dict(report, unresolved=0), totals)

    def test_scopes(self):
        for name in placement.SCOPES:
            self.assertEqual(placement.physical(placement.ROOT + name + "/ai/NPC.h"), name)
        self.assertEqual(placement.physical("src/game/Player.cpp"), "external")
        self.assertEqual(placement.physical(placement.ROOT + "jk3spare/Test.h"), "common")

    def test_repeated_target_and_distinct_ranges(self):
        report = placement.inventory([row("jk3sp jk3mp", "jk3mp jk3sp"), row("jk3sp jk3mp")])
        self.assertEqual((report["targets"], report["resolvedRanges"]), (3, 2))
        self.assertEqual(report["matrix"]["common"]["jk3"], 3)
        file = report["files"][0]
        self.assertEqual((file["status"], file["observed"]), ("candidate", "jk3"))
        self.assertIn("weapon/Test.h", placement.markdown(report))

    def test_mixed_and_irregular(self):
        for rows, expected in [
            ([row("jk2sp jk3sp", "jk2mp jk3mp")], "mixed"),
            ([row("jk2sp"), row("jk3sp")], "mixed"),
            ([row("jk2sp jk3sp jk3mp")], "irregular"),
            ([row("jk2sp jk3mp", "jk3sp jk2mp")], "mixed"),
            ([row("")], "inactive"),
            ([row("jk3mp", "", path="jk3mp/Test.cpp")], "aligned"),
            ([row("jk2mp", "pending")], "incomplete"),
        ]:
            self.assertEqual(placement.inventory(rows)["fileCounts"], {expected: 1})

    def test_unresolved_sibling(self):
        report = placement.inventory([row("jk3sp"), row("pending", resolved=False)])
        self.assertEqual(report["fileCounts"], {"incomplete": 1})
        self.assertEqual(report["unresolved"], 1)
        self.assertEqual(report["files"][0]["ranges"][0]["status"], "candidate")

    def test_external(self):
        entry = row("jk2mp")
        entry["file"] = "src/game/Player.cpp"
        self.assertEqual(placement.inventory([entry])["fileCounts"], {"external": 1})

    def test_unavailable_writes_diagnostic_before_failing(self):
        entry = row("pending", resolved=False)
        entry["decisions"][0]["resolution"] = "unavailable"
        Path(".tmp").mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=".tmp") as work, patch.object(placement.blocks, "OUT", Path(work)):
            with self.assertRaisesRegex(ValueError, "Resolver unavailable"):
                placement.write([entry])
            report = json.loads((Path(work) / "ownership.json").read_text(encoding="utf8"))
            self.assertEqual(report["files"][0]["file"], placement.ROOT + "weapon/Test.h")
            self.assertIn("incomplete", (Path(work) / "ownership.md").read_text(encoding="utf8"))

    def test_snapshot_is_separate(self):
        Path(".tmp").mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=".tmp") as work, patch.object(placement.blocks, "OUT", Path(work)):
            with self.assertRaisesRegex(ValueError, "Missing sharing.json"):
                placement.snapshot()
            placement.blocks.write_local("sharing.json", [row("jk2mp")])
            placement.snapshot()
            report = json.loads((Path(work) / "ownership-snapshot.json").read_text(encoding="utf8"))
            self.assertEqual(len(report["snapshot"]), 64)
            self.assertIn("Offline snapshot", (Path(work) / "ownership-snapshot.md").read_text(encoding="utf8"))
            self.assertFalse((Path(work) / "ownership.json").exists())


if __name__ == "__main__":
    unittest.main()
