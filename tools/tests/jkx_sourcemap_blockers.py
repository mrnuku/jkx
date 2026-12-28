# Copyright (C) 2026 JKX
"""Run directly to check dependency review isolation without a running service."""
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch
from zipfile import ZipFile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "jkx"))
import sourcemap_blockers as blockers


class HeldTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.path = self.root / "Trigger.cpp"
        self.path.write_text("UseTriggerJK3MP();\n", encoding="utf8")
        self.dep = "dispatch:Trigger.cpp#UseTriggerJK3MP"
        self.row = dict(id="presentation.hack-progress", variants={
            "jk3mp": dict(status=dict(rule="blocked", extra="blocked"), source=["CG_DrawHaqrBar"]),
            "jk2mp": dict(status=dict(rule="inactive"))})
        for v, record in self.row["variants"].items():
            for o in record["status"]:
                self.record(v, o, [self.dep if v == "jk3mp" else "source:Trigger.cpp#Unused"])

    def inventory(self):
        return blockers.Inventory(self.root, {"jk3": self.root})

    def record(self, variant, outcome, dependencies):
        blockers.review(self.row, variant, outcome, self.inventory(), dependencies=dependencies,
                        check="replicated clocks", owner="HUD", evidence="trace", revision="test")

    def scan(self):
        return blockers.scan([json.loads(json.dumps(self.row))], self.inventory())

    def test_change_and_renew(self):
        blockers.require_current(self.scan())
        self.path.write_text("UseTriggerJK3MP( duration );", encoding="utf8")
        result = self.scan()
        self.assertEqual(len(result["pending"]), 2)
        self.assertEqual(result["reverse"][self.dep], list(result["pending"]))
        self.assertEqual(result, self.scan())
        with self.assertRaises(ValueError):
            blockers.require_current(result)
        self.record("jk3mp", "rule", [self.dep])
        self.assertEqual(list(self.scan()["pending"]), ["presentation.hack-progress/jk3mp/extra"])
        self.assertEqual(self.row["variants"]["jk3mp"]["status"]["rule"], "blocked")

    def test_missing(self):
        self.row["variants"]["jk3mp"].pop("source")
        self.assertEqual(len(self.scan()["pending"]), 2)
        self.path.unlink()
        self.assertEqual(len(self.scan()["pending"]), 3)

    def test_new_media(self):
        with ZipFile(self.root / "assets0.pk3", "w") as pack:
            pack.writestr("other", b"x")
        self.record("jk3mp", "rule", ["jk3:gfx/target.tga"])
        blockers.require_current(self.scan())
        with ZipFile(self.root / "assets1.pk3", "w") as pack:
            pack.writestr("GFX/Target.tga", b"x")
        self.assertEqual(list(self.scan()["pending"]), ["presentation.hack-progress/jk3mp/rule"])

    def test_unreviewed(self):
        self.row["variants"]["jk2mp"].pop("dependencyReviews")
        self.assertEqual(list(self.scan()["pending"]), ["presentation.hack-progress/jk2mp/rule"])

    def test_adapter_checkpoint_and_restart(self):
        import sourcemap_store as store

        class Service:
            def edit_metadata(self, key, value, *, expected, request_id, reason):
                self.metadata = (key, value, expected, request_id, reason)
                self.revision += 1
                return dict(revision=self.revision)

            def __init__(self, row):
                self.data = {row["id"]: row}
                self.revision = 0

            def request(self, body):
                operation = body["operation"]
                result = None
                if operation == "list":
                    result = list(self.data)
                elif operation == "rows":
                    result = [self.data[key] for key in body["ids"]]
                elif operation == "edit":
                    for change in body["changes"]:
                        self.data[change["id"]] = change["row"]
                    self.revision += 1
                elif operation == "checkpoint":
                    (store.ROOT / "schema6.json").write_text(str(self.revision), encoding="utf8")
                else:
                    raise AssertionError(operation)
                return dict(revision=self.revision, result=result)

        service = Service(self.row)
        manifest = self.root / "schema6.json"
        manifest.write_text("0", encoding="utf8")
        with patch.object(store, "ROOT", self.root), patch.object(blockers, "QUEUE", self.root / "queue.json"), \
                patch.object(blockers, "Inventory", return_value=self.inventory()) as inventory:
            client = store._WatchedClient(service, 0)
            blockers.require_current(client.dependencies)
            self.path.write_text("UseTriggerJK3MP( duration );", encoding="utf8")
            inventory.return_value.cache.clear()
            client.request(dict(operation="checkpoint"))
            self.assertEqual(len(client.dependencies["pending"]), 2)
            restarted = store._WatchedClient(service, 0)
            self.assertEqual(restarted.dependencies, client.dependencies)
            self.row["variants"]["jk3mp"]["status"]["rule"] = "missing"
            restarted.request(dict(operation="edit", expected=0, changes=[dict(id=self.row["id"], row=self.row)]))
            self.assertEqual(len(restarted.dependencies["pending"]), 1)
            restarted.request(dict(operation="checkpoint"))
            service.data["new"] = dict(id="new", variants=dict(jk2sp=dict(status=dict(other="blocked"))))
            manifest.write_text("another pin", encoding="utf8")
            watched = store._WatchedClient(service, 1)
            self.assertIn("new/jk2sp/other", watched.dependencies["pending"])
            with patch.object(watched, "refresh", wraps=watched.refresh) as refresh:
                reply = watched.edit_metadata("reverseDiscovery", [], expected=1, request_id="cl1", reason="review")
                self.assertEqual(service.metadata, ("reverseDiscovery", [], 1, "cl1", "review"))
                refresh.assert_called_once_with(2)
                self.assertEqual(reply["revision"], 2)


if __name__ == "__main__":
    unittest.main()
