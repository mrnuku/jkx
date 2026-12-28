# Copyright (C) 2026 JKX
"""Completion planning fixtures. No live register or clangd service required."""
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "jkx"))
import sourcemap_batches as batches
import sourcemap_store as store


def row(name, state="partial"):
    return dict(id="npc." + name, area="npc", outcomes={"rule": "decision"},
                variants={v: dict(status={"rule": state}) for v in batches.VARIANTS})


def rules(names):
    return "X0 First\nCheck | npc:" + names + "\n" + "\n".join(f"X{i} Other" for i in range(1, 13))


def plan(rows, names):
    return batches.discover(dict(schema=5, responsibilities=list(map(batches.project, rows))), rules(names))


class BatchTests(unittest.TestCase):
    def test_partition(self):
        item = row("one")
        item["variants"]["jk2sp"] = {"excluded": "not present"}
        item["variants"]["jk2mp"]["status"]["rule"] = "blocked"
        item["variants"]["jk3mp"]["status"]["rule"] = "inactive"
        result = plan([item, row("two", "implemented"), row("three", "blocked")], "one two three")
        self.assertEqual(len(result["blocked"]), 5)
        self.assertEqual(result["actionable"], 1)
        self.assertEqual(result["batches"][0]["counts"], dict(jk2sp=0, jk2mp=0, jk3sp=1, jk3mp=0))

    def test_balance_and_unique_coverage(self):
        for size in (6, 12, 16, 23, 45):
            names = [str(i) for i in range(size)]
            rows = [row(name) for name in names]
            result = plan(rows, " ".join(names))
            self.assertEqual(result, plan(reversed(rows), " ".join(names)))
            work = [k for b in result["batches"] for k in b["work"]]
            self.assertCountEqual(work, [r["id"] for r in rows])
            for b in result["batches"]:
                self.assertTrue(6 <= len(b["work"]) <= 15)
                self.assertLessEqual(sum(b["counts"].values()), 40)

    def test_call_evidence_requires_review_and_scope(self):
        rows = [row(name) for name in ("caller", "other", "callee")]
        for item in rows:
            name = item["id"].split(".")[1]
            desc = dict(file="src/example.cpp", function=name, usr=name, line=4, endLine=8,
                        dependencies=[dict(usr="callee")] if name == "caller" else [])
            review = dict(variants=["jk3sp"], notes="dispatch", evidence="inventory.md#anchor")
            target = dict(symbol="src/example.cpp:" + name, sharing=review, descriptor=desc)
            item["blockMap"] = [dict(id=item["id"] + ".sp", subsystem="npc", responsibility=name,
                                     mode="sp", jk3=[{}], jkx=[target])]
        def first_edge():
            return plan(rows, "caller other callee")["batches"][0]["links"][0]
        self.assertEqual(first_edge()["evidence"]["calls"], ["callee"])
        result = plan(rows, "caller other")
        self.assertEqual(result["related"]["npc.callee"][0]["id"], "npc.caller")
        self.assertEqual(result["calls"], [dict(caller="npc.caller", callee="npc.callee", usr="callee")])
        rows[0]["variants"]["jk3sp"]["status"]["rule"] = "implemented"
        self.assertNotIn("calls", first_edge()["evidence"])
        rows[0]["variants"]["jk3sp"]["status"]["rule"] = "partial"
        rows[0]["blockMap"][0]["jkx"][0]["sharing"] = "pending"
        self.assertNotIn("calls", first_edge()["evidence"])

    def test_unknown_and_duplicate(self):
        for names in ("a a", "unknown"):
            with self.assertRaises(ValueError):
                plan([row("a")], names)
        result = plan([row("a"), row("b", "missing")], "a")
        self.assertEqual(result["unclassified"], ["npc.b"])
        self.assertEqual(result["batches"][-1]["campaign"], "X12")
        with self.assertRaises(ValueError):
            plan([row("a", "typo")], "a")

    def test_publish_and_check(self):
        Path(".tmp").mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=".tmp") as work:
            folder = Path(work)
            path = folder / "register"
            path.mkdir()
            register = dict(schema=5, responsibilities=[row("a"), row("b", "open")])
            store.write(path, register)
            policy = folder / "rules"
            policy.write_text(rules("a b"), encoding="utf8")
            doc = folder / "roadmap"
            doc.write_text(f"before\n{batches.START}\n{batches.END}\nafter", encoding="utf8")
            with patch.object(batches, "POLICY", policy), patch.object(batches.blocks, "OUT", folder):
                with self.assertRaisesRegex(ValueError, "Stale"):
                    batches.run("check", path, doc)
                batches.run("write", path, doc)
                batches.run("check", path, doc)
                self.assertEqual(store.load(path), register)
                self.assertTrue(doc.read_text(encoding="utf8").endswith("\nafter"))
                self.assertEqual(json.loads((folder / "batches.json").read_bytes())["actionable"], 2)


if __name__ == "__main__":
    unittest.main()
