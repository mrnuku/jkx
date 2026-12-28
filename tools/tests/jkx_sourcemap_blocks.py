# Copyright (C) 2026 JKX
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
import sourcemap_store as store


class StorageTests(unittest.TestCase):
    def test_whole_function_and_branch_query_budget(self):
        reply = dict(clangd="clangd version 23.1.7", result=[])
        with patch("clangd_rslvr.service.api_request", return_value=reply) as request:
            blocks.query([dict(anchors=[dict(kind="If")])])
            self.assertEqual(request.call_args.kwargs["timeout"], 720)
            blocks.query([dict(anchors=[dict(kind="If"), dict(kind="Function")])])
            self.assertEqual(request.call_args.kwargs["timeout"], 2400)

    def test_focused_refresh_rechecks_only_healthy_repeated_endpoints(self):
        symbol = "src/game/jkx/Test.cpp:Run"
        target = dict(symbol=symbol)
        register = dict(responsibilities=[dict(blockMap=[
            dict(id="first", jkx=[target]),
            dict(id="second", jkx=[dict(symbol="src/game/jkx/Test.cpp:Stop"), target, target])])])
        descriptor = dict(file=symbol.split(":")[0], function="Run")
        previous = dict(results={"first": [dict(status="unchanged")],
                                 "second": [dict(status="unchanged"), dict(status="relocated"),
                                            dict(status="modified")]}, identities={})
        with tempfile.TemporaryDirectory(dir=".tmp") as work, patch.object(blocks, "OUT", Path(work)), \
                patch.object(blocks, "inspect_targets") as query, patch.object(blocks, "impacts", return_value=[]), \
                patch.object(blocks, "effective"), patch.object(blocks, "reverse", return_value={}):
            blocks.write_local("blocks.json", previous)
            query.return_value = {"first": [dict(status="unchanged", current=descriptor)],
                                  "second": [dict(status="relocated", current=descriptor)]}
            report = blocks.focused_report(register, {}, ["first"])
            self.assertEqual(report["repeatedTargets"], 1)
            self.assertEqual(report["results"]["second"], [
                dict(status="unchanged"), dict(status="relocated", current=descriptor), dict(status="modified")])
            self.assertEqual(json.loads((Path(work) / "blocks.json").read_bytes()), previous)

    def test_focused_refresh_never_overwrites_or_certifies_saved_results(self):
        symbol = "src/game/jkx/Test.cpp:Run"
        target = dict(symbol=symbol)
        register = dict(responsibilities=[dict(blockMap=[
            dict(id=key, jkx=[target]) for key in ("first", "second")])])
        descriptor = dict(file=symbol.split(":")[0], function="Run")
        previous = dict(results={k: [dict(status="modified", current=descriptor)]
                                 for k in ("first", "second")}, identities={})
        with tempfile.TemporaryDirectory(dir=".tmp") as work, patch.object(blocks, "OUT", Path(work)), \
                patch.object(blocks, "inspect_targets") as query, patch.object(blocks, "impacts", return_value=[]), \
                patch.object(blocks, "effective"), patch.object(blocks, "reverse", return_value={}):
            blocks.write_local("blocks.json", previous)
            query.return_value = {"first": [dict(status="unchanged", current=descriptor)]}
            report = blocks.focused_report(register, {}, ["first"])
            self.assertEqual(report["focused"], ["first"])
            self.assertEqual(report["results"]["second"], previous["results"]["second"])
            self.assertEqual(json.loads((Path(work) / "blocks.json").read_bytes()), previous)
            for count in (2, 1):
                register["responsibilities"][0]["blockMap"][0]["jkx"] = [target] * count
                query.return_value["first"] = [dict(status="unchanged", current=descriptor)] * count
                report = blocks.focused_report(register, {}, ["first"])
                self.assertEqual(len(report["results"]["first"]), count)
                blocks.write_local("blocks.json", report)
            query.return_value["first"][0]["status"] = "modified"
            with self.assertRaisesRegex(ValueError, "Review required"):
                blocks.focused_report(register, {}, ["first"])
            with self.assertRaisesRegex(ValueError, "Unknown"):
                blocks.focused_report(register, {}, ["other"])

    @classmethod
    def setUpClass(cls):
        Path(".tmp").mkdir(exist_ok=True)

    def test_missing_submodule(self):
        with tempfile.TemporaryDirectory(dir=".tmp") as work:
            with self.assertRaisesRegex(FileNotFoundError, "git submodule update --init"):
                store.load(Path(work))

    @patch.object(store.store, "MAX_BYTES", 1024)
    def test_migrate_and_preserve_ranges(self):
        rows = [{"id": "npc." + name, "area": "npc", "note": "é" * 142} for name in "edcba"]
        data = {"schema": 5, "responsibilities": rows}
        with tempfile.TemporaryDirectory(dir=".tmp") as work:
            path = Path(work)
            index = path / "index.json"
            index.write_text(json.dumps({"schema": 5, "order": [r["id"] for r in rows]}))
            root = path / "npc.json"
            root.write_text(json.dumps({"responsibilities": rows}))
            self.assertEqual(store.load(path), data)
            store.write(path, data)
            self.assertEqual(store.load(path), data)
            self.assertEqual(json.loads(index.read_bytes())["storage"]["ranges"], {"npc": ["npc.c", "npc.e"]})
            later = path / "npc--c.json"
            original = later.read_bytes()
            rows[-1]["note"] *= 2
            store.write(path, data)
            self.assertEqual(later.read_bytes(), original)
            self.assertEqual(store.load(path), data)
            self.assertTrue(all(f.stat().st_size <= 1024 for f in path.glob("*.json")))
            later.write_bytes(original + b" " * 1024)
            with self.assertRaisesRegex(ValueError, "Oversized"):
                store.load(path)

    @patch.object(store.store, "MAX_BYTES", 1024)
    def test_fragment_history_and_unicode(self):
        history = [{"version": n, "notes": "🗡" * 24} for n in range(25)]
        row = {"id": "npc.test", "area": "npc", "blockMap": [{"history": history}],
               "text": "é\n\"🗡" * 500, "nested": [[], {}, None, True, 0]}
        data = {"schema": 5, "responsibilities": [row]}
        with tempfile.TemporaryDirectory(dir=".tmp") as work:
            path = Path(work)
            store.write(path, data)
            self.assertEqual(store.load(path), data)
            self.assertTrue(all(f.stat().st_size <= 1024 for f in path.glob("*.json")))
            parts = sorted(path.glob("npc.test.part-*.json"))
            self.assertGreater(len(parts), 1)
            original = parts[0].read_bytes()
            parts[0].write_bytes(parts[1].read_bytes())
            with self.assertRaisesRegex(ValueError, "fragment"):
                store.load(path)
            parts[0].write_bytes(original)
            store.write(path, dict(data, responsibilities=[{"id": "npc.test", "area": "npc"}]))
            self.assertFalse(any(path.glob("*.part-*.json")))

    def test_partition(self):
        data = {"schema": 5, "responsibilities": [
            {"area": key.split(".")[0], "id": key, "blockMap": [{"history": [{"evidence": key}]}]}
            for key in ("npc.a", "player.b", "npc.c")]}
        with tempfile.TemporaryDirectory(dir=".tmp") as work:
            path = Path(work)
            store.write(path, data)
            self.assertEqual(store.load(path), data)
            stable = path / "npc.json"
            original = stable.stat().st_mtime_ns
            data["responsibilities"][1]["blockMap"][0]["history"].append({"notes": "new"})
            blocks.save_links(path, data)
            self.assertEqual(store.load(path), data)
            self.assertEqual(stable.stat().st_mtime_ns, original)
            stable.rename(path / "world.json")
            with self.assertRaisesRegex(ValueError, "Misplaced"):
                store.load(path)
            (path / "world.json").unlink()
            with self.assertRaisesRegex(ValueError, "mismatch"):
                store.load(path)

    def test_large_partitions(self):
        for area in ("world", "weapon", "player", "force", "saber"):
            with self.subTest(area=area):
                self.check_partitions(area)

    def check_partitions(self, area):
        names = ("t", "a", "s", "m", "n", "z", "f", "g")
        rows = [{"area": area, "id": area + "." + name,
                 "blockMap": [{"history": [{"evidence": name}]}]} for name in names]
        data = {"schema": 5, "responsibilities": rows}
        with tempfile.TemporaryDirectory(dir=".tmp") as work:
            path = Path(work)
            store.write(path, data)
            self.assertEqual(store.load(path), data)
            for suffix in ("a-f", "g-m", "n-s", "t-z"):
                file = path / f"{area}-{suffix}.json"
                self.assertEqual({row["id"] for row in json.loads(file.read_bytes())["responsibilities"]},
                                 {area + "." + name for name in suffix.split("-")})
            stable = path / f"{area}-n-s.json"
            original = stable.stat().st_mtime_ns
            rows[0]["blockMap"][0]["history"].append({"evidence": "changed"})
            store.write(path, data)
            self.assertEqual(stable.stat().st_mtime_ns, original)
            self.assertEqual(store.load(path), data)
            with self.assertRaisesRegex(ValueError, "Duplicate responsibility"):
                store.write(path, dict(data, responsibilities=rows + [rows[0]]))
            (path / f"{area}-a-f.json").rename(path / f"{area}.json")
            with self.assertRaisesRegex(ValueError, "Misplaced"):
                store.load(path)

    def test_compact_records_preserve_evidence(self):
        desc = {"file": "a.cpp", "range": [5, 12], "context": [], "fingerprint": 'quoted "value"'}
        link = {"jkx": [{"descriptor": desc, "sharing": "pending"}],
                "history": [{"notes": "first\nreview", "previous": [desc]}, {"notes": "second"}]}
        register = {"responsibilities": [{"id": name, "blockMap": [link]} for name in ("a.b", "a.c")]}
        encoded = blocks.render_links(json.dumps(register, indent=2), register)
        self.assertEqual(json.loads(encoded), register)
        self.assertEqual(blocks.render_links(encoded, register), encoded)
        self.assertEqual(encoded.count('"previous":[{"file":"a.cpp"'), 2)
        self.assertEqual(encoded.count('"descriptor": {"file":"a.cpp"'), 2)


class SummaryTests(unittest.TestCase):
    def test_worker_configuration(self):
        empty = dict(responsibilities=[])
        with patch.dict(os.environ, JKX_SOURCEMAP_WORKERS="jkx"):
            with self.assertRaisesRegex(ValueError, "distinct"):
                blocks.inspect_targets(empty, {})
        with patch.dict(os.environ, JKX_SOURCEMAP_WORKERS="extra"):
            state = dict(clangd="clangd version 23.1.7", result=dict(database="wrong.json"))
            with patch("clangd_rslvr.service.api_request", return_value=state):
                with self.assertRaisesRegex(ValueError, "database"):
                    blocks.inspect_targets(empty, {})

    def test_file_local_queries_keep_endpoint_order(self):
        files = [str(Path(__file__)), str(Path(blocks.__file__)), str(Path(__file__))]
        row = {"blockMap": []}
        for i, file in enumerate(files):
            desc = dict(file=file, line=i + 1, column=1, kind="Function", context=[], fingerprint=str(i))
            row["blockMap"].append(dict(id=str(i), jkx=[dict(symbol=f"{file}:f{i}", descriptor=desc)]))
        index = {f"{file}:f{i}": [(file, i + 1, "")] for i, file in enumerate(files)}
        with patch.object(blocks, "query", side_effect=lambda batch: [{"id": t["line"]} for t in batch]) as query:
            results = blocks.inspect_targets({"responsibilities": [row]}, index)
        self.assertEqual([task["file"] for task in query.call_args.args[0]], sorted(files))
        self.assertEqual(list(results), ["0", "1", "2"])
        self.assertEqual([items[0]["id"] for items in results.values()], [1, 2, 3])

    def test_dependency_paths_stay_local(self):
        root = dict(variant="jk3sp", id="npc.attack", axes=["behavior"], chain=["attack"])
        child = dict(root, id="npc.follow", chain=["attack", "follow"])
        self.assertEqual(blocks.pending_lines([]), [])
        self.assertEqual(len(blocks.pending_lines([root])), 1)
        lines = blocks.pending_lines([root, child])
        self.assertIn("blocks.json", lines[0])
        self.assertIn("npc.attack", lines[-1])
        self.assertNotIn("npc.follow", "\n".join(lines))


@unittest.skipUnless((store.ROOT / "schema6.json").is_file(),
                     "Live review tests require git submodule update --init --recursive -- tools/jkx/sourcemap-db")
class ReviewTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.register = store.load(project=store.live_row)

    def setUp(self):
        # The dependency tests need the complete live graph. Isolate the
        # records mutated by these tests without duplicating unrelated history.
        edited = {"mission.signal", "force.speed", "saber.bounce"}
        self.data = dict(self.register, responsibilities=[
            deepcopy(row) if row["id"] in edited else row for row in self.register["responsibilities"]
        ])
        self.links = {l["id"]: l for _, l in blocks.mappings(self.data)}
        self.rows = {r["id"]: r for r in self.data["responsibilities"]}
        self.results = {k: [dict(status="unchanged") for t in l["jkx"]] for k, l in self.links.items()}

    def change(self, key, *changes):
        old = self.links[key]["jkx"][0]["descriptor"]
        self.results[key] = [dict(status="modified", changed=changes, current=dict(old, fingerprint="updated")),
                             *self.results[key][1:]]
        return dict(results=self.results, affected=blocks.impacts(self.data, self.results))

    def effective(self, report):
        # Determine impacts on the full graph first. Only the affected records
        # need a second, editable copy to check the resulting review state.
        ids = {impact["id"] for impact in report["affected"]}
        return blocks.effective(dict(responsibilities=[self.rows[key] for key in sorted(ids)]), report)

    def test_migration(self):
        old = {"schema": 2, "responsibilities": [{"id": "force.speed", "area": "force", "functionMap": [
            {"mode": "sp", "jk2": {"symbol": "a"}, "jk3": {"symbol": "b"}}]}]}
        text = blocks.migrate(json.dumps(old))
        self.assertEqual(blocks.migrate(text), text)
        link = json.loads(text)["responsibilities"][0]["blockMap"][0]
        self.assertEqual(link["variants"], ["jk3sp"])
        self.assertEqual(link["jk2"], [{"symbol": "a"}])
        self.assertEqual((link["subsystem"], link["responsibility"]), ("force", "speed"))

    def test_schema_four_migration_only_adds_pending_sharing(self):
        old = {"schema": 4, "responsibilities": [deepcopy(self.rows["mission.signal"])]}
        for _, link in blocks.mappings(old):
            for target in link["jkx"]:
                target.pop("sharing")
        text = blocks.migrate(json.dumps(old))
        self.assertEqual(blocks.migrate(text), text)
        new = json.loads(text)
        self.assertEqual(new["schema"], 5)
        new["schema"] = 4
        for _, link in blocks.mappings(new):
            for target in link["jkx"]:
                self.assertEqual(target.pop("sharing"), "pending")
        self.assertEqual(old, new)

    def test_sharing_requires_evidence_and_live_scope(self):
        key = "mission.signal.sp.1"
        target = self.links[key]["jkx"][0]
        review = dict(variants=["jk2sp", "jk3sp"], notes="Shared signal handling", evidence="doc#review")
        for bad in (None, {}, dict(review, variants=[]), dict(review, variants=["jk2sp"] * 2),
                    dict(review, variants=["jk2mp"]), dict(review, variants=["other"]),
                    dict(review, evidence="doc"), dict(review, notes=" ")):
            target["sharing"] = bad
            with self.assertRaisesRegex(ValueError, key):
                blocks.validate_names(self.data)
        target["sharing"] = review
        blocks.validate_names(self.data)
        report = self.change(key, "guards")
        current = self.effective(report)
        links = {link["id"]: link for _, link in blocks.mappings(current)}
        self.assertEqual(links[key]["jkx"][0]["sharing"], "pending")
        self.assertEqual(target["sharing"], review)
        blocks.accept(self.data, report, key, "Verified", "doc#review")
        self.assertEqual(target["sharing"], "pending")
        self.assertEqual(self.links[key]["history"][-1]["previousSharing"][0]["review"], review)

    def test_schema_three_preserves_all_evidence(self):
        # Schema 3 migration is local to each responsibility. Exercise
        # every record including its history without holding several complete
        # serialized and deserialized copies at once.
        for row in self.data["responsibilities"]:
            original = {"schema": 5, "responsibilities": [row]}
            legacy = deepcopy(original)
            legacy["schema"] = 3
            for parent, link in blocks.mappings(legacy):
                self.assertEqual(link.pop("subsystem"), parent["area"])
                self.assertEqual(link.pop("responsibility"), parent["id"].split(".", 1)[1])
            text = blocks.migrate(json.dumps(legacy))
            self.assertEqual(json.loads(text), original)
            self.assertEqual(blocks.migrate(text), text)

    def test_reject_stale_names_even_during_migration(self):
        for field in ("subsystem", "responsibility"):
            link = self.links["mission.signal.sp.2"]
            original = link[field]
            link[field] = "incorrect"
            with self.assertRaisesRegex(ValueError, "mission.signal.sp.2"):
                blocks.migrate(json.dumps(dict(schema=5, responsibilities=[self.rows["mission.signal"]])))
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

    def test_seed_only_requested_ranges(self):
        from unittest.mock import Mock
        sm, index = Mock(), Mock()
        key = ("src/file.cpp", 10, "Phase")
        sm.resolve.return_value = key
        index.ends = {key: 100}
        sm.source_lines.return_value = [""] * 100
        sm.block_range.side_effect = [(0, 91), (0, 91), (4, 8)]
        targets = [dict(symbol="src/file.cpp:Phase") for _ in range(3)]
        targets[2].update(first="if", last="}")
        reg = {"responsibilities": [{"blockMap": [{"id": "test", "jkx": targets}]}]}
        whole = dict(line=10, endLine=100, context=[], kind="Function", provisional=False)
        branch = dict(whole, line=14, endLine=17, context=["Function"], kind="If")
        with patch.object(blocks, "query", return_value=[[whole], [branch]]) as query:
            blocks.seed(sm, reg, index)
            root, nested = query.call_args.args[0]
            self.assertIn({"kind": "Function", "line": 10}, root["anchors"])
            self.assertEqual(nested["anchors"], [{"kind": "If", "line": 14}])
            self.assertEqual([t["descriptor"] for t in targets], [whole, whole, branch])
            self.assertIsNot(targets[0]["descriptor"], targets[1]["descriptor"])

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
            anchors = query.call_args.args[0][0]["anchors"]
            self.assertEqual([(a["kind"], a["line"]) for a in anchors],
                             [("Function", whole["line"]), ("Function", 99), ("If", branch["line"])])
            self.assertEqual(anchors[2]["fingerprint"], branch["fingerprint"])

    def test_inline_impact_is_scoped_to_the_including_variant(self):
        for key, variant in (("presentation.cvar-reactions.mp.inline", "jk3mp"),
                             ("presentation.moving-loops.sp.inline", "jk3sp")):
            with self.subTest(key=key):
                target = self.links[key]["jkx"][0]["descriptor"]
                self.assertTrue(target["file"].endswith(".inl"))
                self.assertTrue(target["usr"])
                self.assertFalse(target["provisional"])
                with patch.object(self, "results", self.results.copy()):
                    report = self.change(key, "dependencies")
                self.assertEqual({entry["variant"] for entry in report["affected"]}, {variant})
                current = self.effective(report)
                item = next(entry for entry in report["affected"] if entry["chain"] == [key])
                row = next(p for p in current["responsibilities"] if p["id"] == item["id"])
                review = row["variants"][variant]["reconciliation"]
                self.assertEqual(review["callTree"], "pending")
                self.assertEqual(review["behavior"], "pending")
                self.assertNotEqual(review["structure"], "pending")
                for other, value in row["variants"].items():
                    if other != variant:
                        self.assertEqual(value, self.rows[item["id"]]["variants"][other])

    @unittest.skipUnless(os.environ.get("JKX_LIVE_INLINE") == "1", "requires warm jkx service")
    def test_live_inline_contexts(self):
        links = [link for key, link in self.links.items() if key.endswith((".inline", ".mp.power-jk3", "saber.attack-window.mp.2"))]
        self.assertTrue(links)
        register = {"responsibilities": [{"blockMap": links}]}
        import sourcemap as sm
        index, *_ = sm.source_index(json.loads(sm.mp.INDEX.read_bytes()), self.data)
        results = blocks.inspect_targets(register, index)
        for link in links:
            entries = results[link["id"]]
            self.assertEqual(len(entries), len(link["jkx"]))
            for entry in entries:
                self.assertIn(entry["status"], blocks.OK, link["id"])

    def test_academy_aerial_damage_invalidation(self):
        keys = ("saber.attack-window.mp.2", "saber.flip.mp.power-jk3", "saber.strong-leap.mp.power-jk3")
        for helper in ("SaberTraceDamageJK3MP", "AttackDamageJK3MP"):
            results = deepcopy(self.results)
            for key in keys:
                targets = self.links[key]["jkx"]
                index, = [i for i, t in enumerate(targets) if t["symbol"].endswith(":" + helper)]
                self.assertFalse(targets[index]["descriptor"]["provisional"])
                results[key][index] = dict(status="modified", changed=["fingerprint"])
            affected = blocks.impacts(self.data, results)
            self.assertEqual({i["id"] for i in affected if len(i["chain"]) == 1},
                             {"saber.attack-window", "saber.flip", "saber.strong-leap"})
            for item in affected:
                self.assertEqual(item["variant"], "jk3mp")
                self.assertEqual(item["axes"], ["behavior"])

    def test_sibling_and_evidence(self):
        row = self.rows["mission.signal"]["variants"]["jk2sp"]["reconciliation"]
        row["behavior"] = {"result": "matched", "evidence": "kept"}
        report = self.change("mission.signal.sp.2", "fingerprint")
        self.assertEqual(len(report["affected"]), 2)
        for item in report["affected"]:
            self.assertEqual(item["chain"], ["mission.signal.sp.2"])
            self.assertEqual(item["axes"], ["behavior"])
        current = self.effective(report)
        record = next(p for p in current["responsibilities"] if p["id"] == "mission.signal")
        self.assertEqual(record["variants"]["jk2sp"]["reconciliation"]["behavior"], "pending")
        self.assertEqual(row["behavior"]["evidence"], "kept")

    def test_variant_and_cycle(self):
        a, b = "force.speed.sp.1", "saber.bounce.sp.1"
        for x, y in ((a, b), (b, a)):
            target = self.links[x]["jkx"][0]["descriptor"]
            target["dependencies"].append({"usr": self.links[y]["jkx"][0]["descriptor"]["usr"]})
        report = self.change(a, "dependencies")
        # Live callers may extend beyond the injected cycle. Each reachable
        # block must be visited once and the direct edge must win.
        chains = [item["chain"] for item in report["affected"]]
        self.assertEqual([chain for chain in chains if chain[-1] in (a, b)], [[a], [a, b]])
        self.assertEqual(len({chain[-1] for chain in chains}), len(chains))
        self.assertTrue(all(chain[0] == a and len(set(chain)) == len(chain) for chain in chains))
        self.assertTrue(all(x["variant"] == "jk3sp" for x in report["affected"]))

    def test_reject_shifted_descriptor_before_review(self):
        key = "mission.signal.sp.1"
        link = self.links[key]
        for field in ("file", "function"):
            report = self.change(key, "fingerprint")
            before = deepcopy(link)
            report["results"][key][0]["current"][field] = "unrelated"
            with self.assertRaisesRegex(ValueError, key):
                blocks.accept(self.data, report, key, "Verified", "doc#review")
            self.assertEqual(link, before)
            broken = deepcopy(link)
            broken["jkx"][0]["descriptor"][field] = "unrelated"
            row = dict(self.rows["mission.signal"], blockMap=[broken])
            with self.assertRaisesRegex(ValueError, key):
                blocks.validate_names(dict(schema=5, responsibilities=[row]))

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
