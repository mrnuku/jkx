# Copyright (C) 2026 JKX
"""Exercise the JKX service adapter without a checkout, daemon or durable edits."""
from copy import deepcopy
import os
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "jkx"))
import sourcemap_blocks as blocks
import sourcemap_store as store


class ServiceTests(unittest.TestCase):
    def setUp(self):
        Path(".tmp").mkdir(exist_ok=True)
        self.directory = Path(self.enterContext(tempfile.TemporaryDirectory(dir=".tmp"))).resolve()
        (self.directory / "schema6.json").touch()
        self.enterContext(patch.dict(os.environ, JKX_SOURCEMAP_TRIAL=str(self.directory),
                                    JKX_SOURCEMAP_INSTANCE="jkx-db6", JKX_SOURCEMAP_EDIT=""))
        self.enterContext(patch.object(store, "_client", return_value=self))
        self.rows = {"npc.b": dict(id="npc.b", area="npc",
                                   blockMap=[dict(id="npc.b.ai", history=[dict(notes="old")])]),
                     "npc.a": dict(id="npc.a", area="npc", blockMap=[])}
        self.revision = 15
        self.calls = []

    def request(self, body):
        self.calls.append(body)
        operation = body["operation"]
        if operation != "status":
            self.assertEqual(body["expected"], self.revision)
        if operation == "status":
            result = dict(path=str(self.directory), schema=6, checkpoint=12, metadataHistory=True)
        elif operation == "metadata":
            result = {"schema": 5}
        elif operation == "list":
            result = list(self.rows)
        elif operation == "rows":
            self.assertLessEqual(len(body["ids"]), 1 if body["history"] else 64)
            result = [deepcopy(self.rows[k]) for k in body["ids"]]
            if not body["history"]:
                for row in result:
                    store.live_row(row)
        elif operation == "edit":
            self.assertTrue(body["requestId"])
            self.revision += 1
            result = self.revision
        elif operation == "checkpoint":
            result = 1
        else:
            self.fail(operation)
        return dict(revision=self.revision, result=result)

    def test_incomplete_startup_never_reads_or_falls_back(self):
        for state, details, message in (("loading", dict(done=3, total=9), "3/9 partitions"),
                                        ("failed", dict(error="Corrupt partition"), "Corrupt partition")):
            with patch.object(self, "request", return_value=dict(result=dict(stage=state, **details))) as request:
                with self.assertRaisesRegex(ValueError, message):
                    store.load(project=store.live_row)
                request.assert_called_once_with(dict(operation="status"))

    def test_dashboard_batches_are_read_only(self):
        self.rows.update({str(i): dict(id=str(i)) for i in range(63)})
        dashboard = store.load(project=store.live_row)
        self.assertEqual(dashboard["schema"], 5)
        self.assertEqual([r["id"] for r in dashboard["responsibilities"]], list(self.rows))
        self.assertEqual([len(c["ids"]) for c in self.calls if c["operation"] == "rows"], [64, 1])
        self.assertFalse(any(c.get("history") for c in self.calls))
        os.environ["JKX_SOURCEMAP_EDIT"] = "1"
        with self.assertRaisesRegex(ValueError, "unprojected"):
            store.write(self.directory, dashboard)

    def test_old_service_cannot_hide_metadata_edits(self):
        old = dict(revision=1, result=dict(path=str(self.directory), schema=6))
        with patch.object(self, "request", return_value=old):
            with self.assertRaisesRegex(ValueError, "metadata revisions"):
                store.load(project=store.live_row)

    def test_review_hydrates_only_changed_row_and_preserves_history(self):
        register = store.load(review=True)
        register["responsibilities"][0]["blockMap"][0]["history"] = [dict(notes="new")]
        with self.assertRaisesRegex(ValueError, "EDIT=1"):
            blocks.save_links(self.directory, register)
        os.environ["JKX_SOURCEMAP_EDIT"] = "1"
        blocks.save_links(self.directory, register, reason="review evidence")
        self.assertEqual([c["ids"] for c in self.calls if c.get("history")], [["npc.b"]])
        edit = self.calls[-1]
        self.assertEqual(edit["operation"], "edit")
        self.assertEqual(edit["reason"], "review evidence")
        change, = edit["changes"]
        self.assertEqual(change["row"]["blockMap"][0]["history"], [dict(notes="old"), dict(notes="new")])
        with self.assertRaisesRegex(ValueError, "Stale"):
            blocks.save_links(self.directory, register)
        self.assertFalse(any(c["operation"] == "checkpoint" for c in self.calls))
        store.checkpoint()
        self.assertEqual(self.calls[-1], dict(operation="checkpoint", expected=16))

    def test_overwrites_and_unrelated_mutations_rejected(self):
        os.environ["JKX_SOURCEMAP_EDIT"] = "1"
        register = store.load()
        register["responsibilities"][0]["blockMap"][0]["history"].clear()
        with self.assertRaisesRegex(ValueError, "overwrite"):
            store.write(self.directory, register)
        register = store.load(review=True)
        register["responsibilities"][0]["area"] = "other"
        with self.assertRaisesRegex(ValueError, "outside blockMap"):
            blocks.save_links(self.directory, register)
        self.assertFalse(any(c["operation"] == "edit" for c in self.calls))

    def test_mismatched_service_or_missing_trial_fails_closed(self):
        self.directory = self.directory.parent
        with self.assertRaisesRegex(ValueError, "different register"):
            store.load()
        os.environ["JKX_SOURCEMAP_TRIAL"] = "relative"
        with self.assertRaisesRegex(ValueError, "absolute directory"):
            store.load()
        del os.environ["JKX_SOURCEMAP_TRIAL"]
        with patch.object(store, "ROOT", self.directory):
            with self.assertRaisesRegex(FileNotFoundError, "submodule update"):
                store.workspace(self.directory)

    def test_pinned_checkout_uses_jkx_and_explicit_checkpoint(self):
        del os.environ["JKX_SOURCEMAP_TRIAL"]
        del os.environ["JKX_SOURCEMAP_INSTANCE"]
        with patch.object(store, "ROOT", self.directory), patch.object(store, "_client", return_value=self) as connect:
            register = store.load(self.directory, review=True)
            connect.assert_called_once_with("jkx")
            register["responsibilities"][0]["blockMap"][0]["label"] = "New"
            store.write(self.directory, register)
            self.assertEqual(self.calls[-1]["operation"], "edit")
            self.assertNotIn("checkpoint", [r["operation"] for r in self.calls])

    def test_revision_and_instance_fences(self):
        os.environ["JKX_SOURCEMAP_EDIT"] = "1"
        register = store.load(review=True)
        os.environ["JKX_SOURCEMAP_INSTANCE"] = "other"
        with self.assertRaisesRegex(ValueError, "different service"):
            blocks.save_links(self.directory, register)
        request = self.request

        def changed(body):
            reply = request(body)
            if body["operation"] == "rows":
                reply["revision"] += 1
            return reply

        with patch.object(self, "request", side_effect=changed):
            with self.assertRaisesRegex(ValueError, "changed while reading"):
                store.load(project=store.live_row)


if __name__ == "__main__":
    unittest.main()
