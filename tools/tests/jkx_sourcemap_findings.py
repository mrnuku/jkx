# Copyright (C) 2026 JKX
"""XC finding IDs, actionability and binding checks."""
import copy
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "jkx"))
import sourcemap_findings as findings


class TestFindings(unittest.TestCase):
    def setUp(self):
        self.item = dict(slug="deadline", target="presentation.hack-progress.mp.xc", source="CG_DrawHaqrBar",
                         owner="DrawMatch", gap="No bar", dependency="Hacking interval", milestone="XC8",
                         test="Given half the duration expect half width", live="Cancel by leaving the trigger")
        self.record = dict(source=["CG_DrawHaqrBar"], status=dict(rule="partial"), findings=dict(rule=[self.item]))
        link = dict(id=self.item["target"], mode="mp", jk3=[dict(symbol="CG_DrawHaqrBar")])
        self.row = dict(id="presentation.hack-progress", variants=dict(jk3mp=self.record), blockMap=[link])

    def test_identity(self):
        self.item["prerequisite"] = "arena-replication"
        result = findings.collect([self.row])
        self.assertIn("presentation.hack-progress/jk3mp/rule/deadline", result["findings"])
        self.assertEqual(result["prerequisites"]["arena-replication"], list(result["findings"]))
        self.assertEqual(result["milestones"], {"XC8": 1})
        previous = copy.deepcopy(self.row)
        self.item["slug"] = "clock"
        with self.assertRaises(ValueError):
            findings.preserve(previous, self.row)

    def test_coverage(self):
        for items in ([], [self.item, self.item], [dict(self.item, live="")]):
            self.record["findings"]["rule"] = items
            with self.assertRaises(ValueError):
                findings.collect([self.row])

    def test_binding(self):
        self.row["blockMap"][0]["mode"] = "sp"
        with self.assertRaises(ValueError):
            findings.collect([self.row])
        self.record["status"]["rule"] = "missing"
        self.item["target"] = None
        with self.assertRaises(ValueError):
            findings.collect([self.row])
        self.item["entryPoint"] = "DrawMatch"
        self.assertEqual(findings.collect([self.row])["open"], 1)

    def test_retained_interface_scope(self):
        for milestone in ("RU0", "RU6", "RU11"):
            self.item["milestone"] = milestone
            summary = findings.summary(findings.collect([self.row]))
            self.assertIn(f"{milestone} — **1 open decision** across 1 outcome.", summary)
        for milestone in ("RU01", "RU12", "XC1", "XC10"):
            self.item["milestone"] = milestone
            with self.assertRaises(ValueError):
                findings.collect([self.row])

    def test_resolution(self):
        self.record["status"]["rule"] = "implemented"
        with self.assertRaises(ValueError):
            findings.collect([self.row])
        self.item["resolution"] = dict(result="verified", revision="123456789", evidence="trace")
        self.assertEqual(findings.collect([self.row])["open"], 0)
        self.record["status"]["rule"] = "partial"
        with self.assertRaises(ValueError):
            findings.collect([self.row])


if __name__ == "__main__":
    unittest.main()
