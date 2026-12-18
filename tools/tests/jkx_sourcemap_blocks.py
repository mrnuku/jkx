"""Evidence and dependency safety tests independent of the live service."""
from copy import deepcopy
import json
import os
import tempfile
from unittest.mock import patch
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "jkx"))
import sourcemap_blocks as blocks


class ReviewTests(unittest.TestCase):
    def setUp(self):
        self.data = json.loads(Path(blocks.__file__).with_name("sourcemap.json").read_text(encoding="utf8"))
        self.links = {l["id"]: l for _, l in blocks.mappings(self.data)}
        self.rows = {r["id"]: r for r in self.data["responsibilities"]}
        self.results = {k: [dict(status="unchanged") for t in l["jkx"]] for k, l in self.links.items()}

    def change(self, key, *changes):
        old = self.links[key]["jkx"][0]["descriptor"]
        self.results[key] = [dict(status="modified", changed=changes, current=dict(old, fingerprint="updated"))]
        return dict(results=self.results, affected=blocks.impacts(self.data, self.results))

    def test_migration(self):
        old = {"schema": 2, "responsibilities": [{"id": "force.speed", "area": "force", "functionMap": [
            {"mode": "sp", "jk2": {"symbol": "a"}, "jk3": {"symbol": "b"}}]}]}
        text = blocks.migrate(json.dumps(old))
        self.assertEqual(blocks.migrate(text), text)
        link = json.loads(text)["responsibilities"][0]["blockMap"][0]
        self.assertEqual(link["variants"], ["jk3sp"])
        self.assertEqual(link["jk2"], [{"symbol": "a"}])
        self.assertEqual((link["subsystem"], link["responsibility"]), ("force", "speed"))

    def test_schema_three_preserves_all_evidence(self):
        legacy = deepcopy(self.data)
        legacy["schema"] = 3
        for parent, link in blocks.mappings(legacy):
            self.assertEqual(link.pop("subsystem"), parent["area"])
            self.assertEqual(link.pop("responsibility"), parent["id"].split(".", 1)[1])
        text = blocks.migrate(json.dumps(legacy))
        self.assertEqual(json.loads(text), self.data)
        self.assertEqual(blocks.migrate(text), text)

    def test_reject_stale_names_even_during_migration(self):
        for field in ("subsystem", "responsibility"):
            link = self.links["mission.signal.sp.2"]
            original = link[field]
            link[field] = "incorrect"
            with self.assertRaisesRegex(ValueError, "mission.signal.sp.2"):
                blocks.migrate(json.dumps(self.data))
            del link[field]
            with self.assertRaises(ValueError):
                blocks.validate_names(self.data)
            link[field] = original

    @unittest.skipUnless(os.environ.get("JKX_LIVE_BLOCKS") == "1", "requires warm jkx service")
    def test_live_stale_rejection(self):
        import sourcemap as sm
        with tempfile.TemporaryDirectory(dir=".tmp") as work:
            target = self.links["mission.signal.sp.2"]["jkx"][0]["descriptor"]
            target["fingerprint"] = "old"
            path = Path(work) / "register.json"
            path.write_text(json.dumps(self.data), encoding="utf8")
            with patch.object(sm, "REGISTER", path), patch.object(blocks, "OUT", Path(work)):
                with patch.object(sys, "argv", ["sourcemap.py", "--check-blocks"]):
                    with self.assertRaisesRegex(ValueError, "Reconciliation required"):
                        sm.main()
                self.assertEqual(self.data, json.loads(path.read_text(encoding="utf8")))
                report = json.loads((blocks.OUT / "blocks.json").read_text(encoding="utf8"))
                self.assertEqual(len(report["affected"]), 2)
                self.assertTrue(all(i["axes"] == ["behavior"] for i in report["affected"]))
                with patch.object(sys, "argv", ["sourcemap.py", "--reconcile", "mission.signal.sp.2",
                                              "--notes", "fixture", "--evidence",
                                              "jkx-player-source-inventory.md#outcast-single-player-reconciliation"]):
                    sm.main()
                with patch.object(sys, "argv", ["sourcemap.py", "--check-blocks"]):
                    sm.main()

    def test_overload_query_keeps_identity(self):
        target = deepcopy(self.links["saber.bounce.sp.1"]["jkx"][0])
        target["symbol"] = "src/file.cpp:Phase@2"
        reg = {"responsibilities": [{"blockMap": [{"id": "test", "jkx": [target]}]}]}
        index = {"src/file.cpp:Phase": [("src/file.cpp", n, "Phase") for n in (33, 99)]}
        other = dict(target["descriptor"], usr="different-overload")
        with patch.object(blocks, "query", return_value=[[other]]) as query:
            status = blocks.inspect_targets(reg, index)
            self.assertEqual(query.call_args.args[0][0]["line"], 99)
            self.assertEqual(status["test"][0]["status"], "extracted")

    def test_whole_function_and_nested_queries(self):
        target = deepcopy(self.links["saber.bounce.sp.1"]["jkx"][0])
        target["symbol"] = "src/file.cpp:Phase"
        whole = target["descriptor"]
        whole.update(kind="Function", context=[], column=2)
        targets = [target]
        reg = {"responsibilities": [{"blockMap": [{"id": "test", "jkx": targets}]}]}
        index = {target["symbol"]: [("src/file.cpp", 99, "Phase")]}
        with patch.object(blocks, "query", side_effect=[[[]], [[whole]]]) as query:
            self.assertEqual(blocks.inspect_targets(reg, index)["test"][0]["status"], "unchanged")
            self.assertEqual([c.args[0][0]["operation"] for c in query.call_args_list],
                             ["block-at", "block-list"])
        branch = dict(whole, kind="If", context=["Function", "Compound"])
        targets.append(dict(target, descriptor=branch))
        with patch.object(blocks, "query", return_value=[[whole, branch]]) as query:
            for result in blocks.inspect_targets(reg, index)["test"]:
                self.assertEqual(result["status"], "unchanged")
            self.assertEqual(query.call_args.args[0][0]["operation"], "block-list")

    def test_sibling_and_evidence(self):
        row = self.rows["mission.signal"]["variants"]["jk2sp"]["reconciliation"]
        row["behavior"] = {"result": "matched", "evidence": "kept"}
        report = self.change("mission.signal.sp.2", "fingerprint")
        self.assertEqual(len(report["affected"]), 2)
        for item in report["affected"]:
            self.assertEqual(item["chain"], ["mission.signal.sp.2"])
            self.assertEqual(item["axes"], ["behavior"])
        current = blocks.effective(self.data, report)
        record = next(p for p in current["responsibilities"] if p["id"] == "mission.signal")
        self.assertEqual(record["variants"]["jk2sp"]["reconciliation"]["behavior"], "pending")
        self.assertEqual(row["behavior"]["evidence"], "kept")

    def test_variant_and_cycle(self):
        a, b = "force.speed.sp.1", "saber.bounce.sp.1"
        for x, y in ((a, b), (b, a)):
            target = self.links[x]["jkx"][0]["descriptor"]
            target["dependencies"].append({"usr": self.links[y]["jkx"][0]["descriptor"]["usr"]})
        report = self.change(a, "dependencies")
        self.assertEqual([x["chain"] for x in report["affected"]], [[a], [a, b]])
        self.assertTrue(all(x["variant"] == "jk3sp" for x in report["affected"]))

    def test_acceptance(self):
        key = "mission.signal.sp.1"
        report = self.change(key, "structure")
        previous = deepcopy(self.links[key]["jkx"][0]["descriptor"])
        blocks.accept(self.data, report, key, "Verified", "doc#review")
        self.assertEqual(self.links[key]["history"][-1]["previous"][0], previous)
        self.assertEqual(self.links[key]["jkx"][0]["descriptor"]["fingerprint"], "updated")
        for status in ("extracted", "missing", "ambiguous", "unavailable"):
            self.results[key] = [dict(status=status)]
            with self.assertRaises(ValueError):
                blocks.accept(self.data, report, key, "Verified", "doc#review")
            self.assertEqual(blocks.invalidated(dict(status=status)), set(blocks.AXES))
        self.assertFalse(blocks.invalidated(dict(status="relocated")))


if __name__ == "__main__":
    unittest.main()
