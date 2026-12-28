# Copyright (C) 2026 JKX
"""Exercise dashboard scoring without requiring local retail trees."""
from collections import Counter
from copy import deepcopy
from fractions import Fraction
from pathlib import Path
import sys
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "jkx"))
import sourcemap


class DashboardTest(unittest.TestCase):
    def test_write_check_requires_a_full_scan(self):
        with patch.object(sys, "argv", ["sourcemap.py", "--write-check", "--refresh-blocks", "test.sp"]), \
                patch.object(sys, "stderr"), self.assertRaises(SystemExit) as exc:
            sourcemap.main()
        self.assertEqual(exc.exception.code, 2)

    def test_dashboard_projection_keeps_current_evidence(self):
        source = {"id": "test.live", "blockMap": [{"id": "test.live.sp", "history": [{"prior": 1}],
                                                 "jkx": [{"descriptor": {"line": 5}}]}]}
        projected = sourcemap.dashboard_row(deepcopy(source))
        self.assertIn("history", source["blockMap"][0])
        self.assertNotIn("history", projected["blockMap"][0])
        self.assertEqual(source["blockMap"][0]["jkx"], projected["blockMap"][0]["jkx"])

    def test_native_link_lookup_is_scoped_and_cached(self):
        source = "src/framework/async/AsyncClient.cpp"
        link = f'[Replay](../../{source} "idAsyncClient::Replay")'
        parser = unittest.mock.Mock(return_value=[(42, "function", "idAsyncClient::Replay", 48)])
        data = {}
        self.assertEqual(sourcemap.expand_symbols(link * 2, data, index_source=parser),
                         f"[Replay](../../{source}#L42)" * 2)
        with self.assertRaisesRegex(ValueError, "Unknown source link"):
            sourcemap.expand_symbols(link.replace(source, "src/../AGENTS.md"), data, index_source=parser)
        parser.assert_called_once_with(source)

    def setUp(self):
        self.parent = {
            "id": "player.jump", "area": "player", "weight": 3,
            "outcomes": {"a": "Jump", "b": "Flip"},
            "variants": {v: {
                "reconciliation": dict.fromkeys(sourcemap.AXES, "pending"),
                "classification": "native", "source": ["jump:Check", "jump:Move"],
                "reviewed": ["jump:Check"], "owner": "src/player:Jump",
                "status": {"a": "implemented", "b": "partial"}, "notes": "Check release.",
                "reference": "jkx-player-source-inventory.md",
            } for v in sourcemap.ROOTS}
        }
        self.row = self.parent["variants"]["jk2sp"]
        self.data = {"schema": 5, "repositories": sourcemap.blocks.PINS, "baseline": "abc1234", "retail": dict.fromkeys(sourcemap.ROOTS, "abc1234"),
                     "responsibilities": [self.parent], "approvedScope": {}, "previous": {}}
        self.records = {v: {(root + "jump", 1, name): ("player", "U") for name in ("Check", "Move")}
                        for v, root in sourcemap.ROOTS.items()}
        resolver = patch.object(sourcemap, "resolve", side_effect=lambda _, key: (key.split(":")[0], 1, key.split(":")[1]))
        resolver.start()
        self.addCleanup(resolver.stop)

    def evaluate(self, audit=None):
        return sourcemap.evaluate(self.data, {}, self.records, audit)

    def report(self):
        return sourcemap.render(self.data, {}, self.records, Counter(), Counter(), {}, detailed=True)

    def test_compact_dashboard_keeps_totals_and_omits_local_details(self):
        compact = sourcemap.render(self.data, {}, self.records, Counter(), Counter(), {})
        detailed = self.report()
        self.assertIn("#### player.jump", detailed)
        self.assertNotIn("#### player.jump", compact)
        self.assertEqual(compact.split("## Subsystems")[0], detailed.split("## Subsystems")[0])
        self.assertIn(".tmp/sourcemap/", compact)

    def test_discovery_implementation_and_verification_have_independent_denominators(self):
        self.row["status"]["b"] = "implemented"
        self.row.update(revision=self.data["baseline"], gameplay={"a": "passed", "b": "recorded"},
                        evidence="jkx-sp-sourcemap.md")
        report = self.report()
        self.assertIn("| JK2SP | 2 | 1 | 0 | 0 | 0 | 0 | 1 | 50.0% |", report)
        self.assertIn("| Player | 50.0% · 100.0% · 50.0% | 50.0% · 50.0% · 0.0%", report)
        self.assertIn("| Vehicle | N/A · N/A · N/A |", report)
        for game in ("Academy", "Outcast"):
            for mode in ("SP", "MP"):
                self.assertIn(f"## {game} {mode} outcome audit", report)

    def approve(self):
        self.row["reviewed"] = self.row["source"].copy()
        audit = {}
        self.evaluate(audit)
        self.data["approvedScope"]["jk2sp"] = audit["jk2sp"]["scope"]

    def test_retail_groups_are_explicit_and_never_approve_a_candidate(self):
        group = dict(definitions=["jk2sp/jump:Move", "jk3sp/jump:Move"],
                     disposition="unresolved", reason="Trace the interrupted command.",
                     evidence="jkx-player-source-inventory.md#outcast-single-player-reconciliation")
        self.data["retailDiscovery"] = [group]
        mapped, reviewed, *_ = self.evaluate()
        found = sourcemap.discovery.classify(sourcemap, self.data, {}, self.records, mapped, reviewed)
        for variant, rows in found.items():
            item = rows[sourcemap.ROOTS[variant] + "jump", 1, "Move"]
            self.assertEqual(item["disposition"], "unresolved")
            self.assertEqual("reason" in item, variant.endswith("sp"))
        with patch.dict(group, disposition="excluded"), self.assertRaisesRegex(ValueError, "Conflicting"):
            self.evaluate()
        with patch.dict(group, disposition="mapped", parent="player.jump"):
            result = sourcemap.discovery.classify(sourcemap, self.data, {}, self.records, mapped, reviewed)
            item = result["jk2sp"][sourcemap.ROOTS["jk2sp"] + "jump", 1, "Move"]
            self.assertEqual(item["disposition"], "mapped")
            self.assertFalse(item["reviewed"])
        with patch.dict(group, disposition="mapped", parent="player.other"), self.assertRaisesRegex(ValueError, "Unassigned"):
            self.evaluate()
        self.data["discovery"] = {"jk2sp": {"jump:Move": {}}}
        with self.assertRaisesRegex(ValueError, "duplicate retail"):
            self.evaluate()
        del self.data["discovery"]
        group["definitions"].append("jk2sp/jump:Move")
        with self.assertRaisesRegex(ValueError, "duplicate retail"):
            self.evaluate()

    def test_discovery_separates_candidates_helpers_and_proposals(self):
        variant = "jk2sp"
        root = sourcemap.ROOTS[variant]
        for name in ("Helper", "New", "Unused", "Engine", "Inactive"):
            self.records[variant][root + "jump", 1, name] = ("player", "X" if name == "Inactive" else "U")
        base = dict(evidence="jkx-player-source-inventory.md#outcast-single-player-reconciliation",
                    reason="Checked caller and state.")
        rules = self.data["discovery"] = {variant: {
            "jump:Helper": dict(base, disposition="supporting", parent="player.jump"),
            "jump:New": dict(base, disposition="new", proposal="player.wall"),
            "jump:Unused": dict(base, disposition="excluded"),
            "jump:Engine": dict(base, disposition="native", owner="src/player:Jump")}}
        mapped, reviewed, scores, *_ = self.evaluate()
        found = sourcemap.discovery.classify(sourcemap, self.data, {}, self.records, mapped, reviewed)
        calls = {(root + "jump", 1, "Check"): {"New"}}
        report = sourcemap.discovery.export(sourcemap, self.data, found, {}, calls)
        self.assertEqual(report["summary"][variant], dict.fromkeys(sourcemap.discovery.DISPOSITIONS, 1)
                         | {"total": 6, "resolved": 4})
        self.assertTrue(report["queue"][0]["proposed"])
        self.assertEqual(report["queue"][0]["related"], ["player.jump"])
        self.assertEqual(report["definitions"]["jk2sp/jump:New"]["assigned"], [])
        self.assertEqual(report["queue"][1]["variants"], 4)
        queue = sourcemap.discovery.review_queue(sourcemap, report)
        self.assertIn("Proposed `player.wall`", queue)
        self.assertIn("[`New`](../../references/OpenJK/codeJK2/jump#L1)", queue)
        self.assertNotIn("Helper", queue)
        self.assertEqual(scores[variant]["player"]["total"], 3)
        self.approve()
        with self.assertRaisesRegex(ValueError, "unresolved"):
            self.evaluate()
        rules[variant]["jump:Helper"]["parent"] = "player.unknown"
        with self.assertRaisesRegex(ValueError, "Invalid parent"):
            self.evaluate()
        del rules[variant]["jump:Helper"]
        rules[variant]["jump:Move"] = dict(base, disposition="excluded")
        with self.assertRaisesRegex(ValueError, "Conflicting"):
            self.evaluate()

    def test_retired_proposals_require_real_targets_and_distinct_sources(self):
        baseline = self.evaluate()[2]
        item = {"target": "player.jump", "reference": "jkx-modes-source-inventory.md#spawn-and-session-discovery",
                "definitions": {"jk2sp": ["jump:Check"]}}
        self.data["consolidation"] = {"player.start": item}
        self.assertEqual(self.evaluate()[2], baseline)
        self.assertIn("1 joined", self.report())
        self.data["consolidation"]["player.repeat"] = item
        with self.assertRaisesRegex(ValueError, "Invalid consolidation"):
            self.evaluate()
        del self.data["consolidation"]["player.repeat"]
        item["target"] = "player.absent"
        with self.assertRaisesRegex(ValueError, "Invalid consolidation"):
            self.evaluate()

    def test_inactive_proposal_needs_matching_variant_exclusion(self):
        ref = "jkx-modes-source-inventory.md#spawn-and-session-discovery"
        self.data["consolidation"] = {"player.start": {
            "target": "player.jump", "reference": ref, "definitions": {"jk2sp": ["jump:Move"]}}}
        self.data["discovery"] = {"jk2sp": {"jump:Move": {
            "disposition": "excluded", "reason": "No caller.", "evidence": ref}}}
        self.row["source"].remove("jump:Move")
        with self.assertRaisesRegex(ValueError, "Invalid consolidation"):
            self.evaluate()
        self.parent["variants"]["jk2sp"] = dict(excluded="No caller.", reference=ref,
                                                reconciliation=self.row["reconciliation"])
        self.evaluate()

    def test_shared_ui_preserves_variant_and_physical_source(self):
        symbol = "ui/ui_main.cpp:UI_RunMenuScript"
        path = sourcemap.ROOTS["jk3sp"] + "ui/ui_main.cpp"
        self.assertEqual(sourcemap.retail_root("jk2sp", symbol), sourcemap.ROOTS["jk3sp"])
        self.assertEqual(sourcemap.retail_path("jk2sp", path), "ui/ui_main.cpp")
        for variant in ("jk2mp", "jk3sp", "jk3mp"):
            self.assertEqual(sourcemap.retail_root(variant, symbol), sourcemap.ROOTS[variant])
        for other in ("ui/gameinfo.cpp:Parse", "game/g_main.cpp:G_InitGame"):
            self.assertEqual(sourcemap.retail_root("jk2sp", other), sourcemap.ROOTS["jk2sp"])

    def test_shared_campaign_score(self):
        for file in ("client/snd_music.cpp", "client/snd_dma.cpp"):
            self.assertEqual(sourcemap.retail_root("jk2sp", file), sourcemap.ROOTS["jk3sp"])
            self.assertEqual(sourcemap.retail_path("jk2sp", sourcemap.ROOTS["jk3sp"] + file), file)
        for variant in ("jk2mp", "jk3mp"):
            self.assertEqual(sourcemap.retail_root(variant, "client/snd_dma.cpp"), sourcemap.ROOTS[variant])

    def test_only_traced_ui_entries_join_outcast(self):
        data = {root + "game/main.cpp": [(1, "function", "Main", 2)]
                for root in sourcemap.ROOTS.values()}
        path = sourcemap.ROOTS["jk3sp"] + "ui/ui_main.cpp"
        data[path] = [(1, "function", "Shared", 2), (3, "function", "AcademyOnly", 4)]
        coverage = {key: ("presentation", len(entries), 0) for key, entries in data.items()}
        self.row["source"] = ["ui/ui_main.cpp:Shared"]
        with (patch.object(Path, "read_text", return_value=sourcemap.json.dumps(coverage)),
              patch.object(sourcemap.mp, "review", return_value={}),
              patch.object(sourcemap.mp, "collect", return_value=({}, [], [])),
              patch.object(sourcemap, "report_pairs", return_value={})):
            _, records, *_ = sourcemap.source_index(data, self.data)
        for variant in sourcemap.ROOTS:
            self.assertEqual((path, 1, "Shared") in records[variant], variant.endswith("sp"))
            self.assertEqual((path, 3, "AcademyOnly") in records[variant], variant == "jk3sp")

    def test_unlocated_variant_stays_in_scope_without_credit(self):
        self.row.pop("reviewed")
        self.row.pop("owner")
        self.row.update(scopePending=True, source=[], classification="unresolved",
                        reference="jkx-modes-source-inventory.md#spawn-and-session-discovery",
                        status={"a": "open", "b": "open"})
        self.assertEqual(self.evaluate()[2]["jk2sp"]["player"]["open"], 3)
        self.data["consolidation"] = {"player.jump": {
            "target": "player.jump", "reference": self.row["reference"],
            "definitions": {"jk3sp": ["jump:Check"]}}}
        table = self.report().split("| Variant | Source identified | Excluded | Pending scope |")[1]
        self.assertIn("| JK2SP | 0 | 0 | 1 |", table)
        self.assertIn("| JK3SP | 1 | 0 | 0 |", table)
        outcomes = table.split("#### Implementation of consolidated proposals")[1].split("### Pending")[0]
        self.assertIn("| JK2SP | 0 | 0 | 0 | 0 | 0 | 0 |", outcomes)
        self.assertIn("| JK3SP | 2 | 1 | 1 | 0 | 0 | 0 |", outcomes)
        with patch.dict(self.row["status"], {"a": "blocked"}), self.assertRaisesRegex(ValueError, "pending scope"):
            self.evaluate()
        self.data["approvedScope"]["jk2sp"] = "attempt"
        with self.assertRaisesRegex(ValueError, "pending scope"):
            self.evaluate()

    def test_documented_dependency_stays_open(self):
        root = sourcemap.ROOTS["jk2sp"]
        self.records["jk2sp"][root + "jump", 1, "Blocked"] = ("player", "U")
        self.data["discovery"] = {"jk2sp": {"jump:Blocked": dict(
            disposition="unresolved", reason="Trace the restore caller.",
            evidence="jkx-modes-source-inventory.md#spawn-and-session-discovery")}}
        found = {}
        sourcemap.evaluate(self.data, {}, self.records, discovery_rows=found)
        report = sourcemap.discovery.export(sourcemap, self.data, found, {})
        self.assertEqual(report["summary"]["jk2sp"]["unresolved"], 2)
        self.assertEqual(report["summary"]["jk2sp"]["resolved"], 1)
        self.assertIn("jk2sp [unresolved]", sourcemap.discovery.review_queue(sourcemap, report))
        self.assertIn("| JK2SP | 0 | 1 | 0 | 1 |", sourcemap.discovery.review_progress(sourcemap, report))

    def test_native_leads_prioritize_observed_decisions_without_transferring_credit(self):
        self.row["decisionOwner"] = {"a": "Q4", "b": "JKX"}
        self.parent["variants"]["jk3mp"]["ownershipPlan"] = {
            "owner": "Q4", "confidence": "Expected", "basis": "Retail"}
        mapped, reviewed, *_ = self.evaluate()
        found = sourcemap.discovery.classify(sourcemap, self.data, {}, self.records, mapped, reviewed)
        before = deepcopy(found)
        result = sourcemap.discovery.export(sourcemap, self.data, found, {})
        self.assertEqual(found, before)
        self.assertEqual(result["queue"][0]["nativeLeads"], [
            dict(source="jk2sp/jump:Move", relation="definition", owner="Q4", basis="player.jump")])
        self.assertEqual(result["summary"]["jk3mp"].get("native", 0), 0)
        self.assertIn("Q4 definition", sourcemap.discovery.review_queue(sourcemap, result, native_only=True))
        self.assertIn("| JK3MP | 1 | 0 | 0 | 0 |", sourcemap.discovery.review_progress(sourcemap, result))

    def test_independent_reviews_do_not_change_scores_or_scope(self):
        before, after = {}, {}
        scores = self.evaluate(before)[2]
        review = self.row["reconciliation"]
        review["structure"] = {
            "result": "merged", "notes": "One owner combines both decisions.",
            "evidence": "jkx-player-source-inventory.md#outcast-single-player-reconciliation",
            "bindings": {name: ["src/player:Jump"] for name in self.row["source"]},
        }
        self.assertEqual(self.evaluate(after)[2], scores)
        self.assertEqual(before["jk2sp"]["scope"], after["jk2sp"]["scope"])
        self.assertEqual(after["jk2sp"]["reconciliation"]["player.jump"],
                         {"structure": "merged", "callTree": "pending", "behavior": "pending"})
        self.assertEqual(before["jk3sp"], after["jk3sp"])
        review["structure"]["result"] = "direct"
        with self.assertRaisesRegex(ValueError, "shape"):
            self.evaluate()
        del review["structure"]["bindings"]["jump:Check"]
        with self.assertRaisesRegex(ValueError, "Incomplete"):
            self.evaluate()

    def test_discovery_keeps_overloads_and_ambiguous_calls_separate(self):
        prefix = sourcemap.ROOTS["jk3sp"] + "game/test.cpp"
        keys = [(prefix, line, "Move") for line in (10, 20)]
        caller = (prefix, 30, "Think")
        index = sourcemap.DefinitionIndex()
        index[prefix + ":Move"] = keys
        rows = {"jk3sp": {key: ("player", "U") for key in [*keys, caller]}}
        found = sourcemap.discovery.classify(sourcemap, self.data, index, rows,
                                             {"jk3sp": {caller: ["player.jump"]}}, {"jk3sp": {caller}})
        export = sourcemap.discovery.export(sourcemap, self.data, found, {}, {caller: {"Move"}})
        self.assertEqual(export["queue"][0]["pending"],
                         ["jk3sp/game/test.cpp:Move@1", "jk3sp/game/test.cpp:Move@2"])
        self.assertEqual(export["queue"][0]["related"], [])

    def test_native_target_index_is_scoped_to_referenced_files(self):
        path = "src/game/QuickChat.inl"
        target = {"symbol": path + ":idPlayer::UpdateQuickChat"}
        self.parent["blockMap"] = [{"jkx": [target, target]}]
        with patch.dict(sys.modules, gameplay_inventory=unittest.mock.Mock()):
            parser = sys.modules["gameplay_inventory"].index
            parser.return_value = []
            self.assertEqual(list(sourcemap.native_targets({}, self.data)), [(path, [])])
            self.assertEqual(list(sourcemap.native_targets({path: []}, self.data)), [])
            parser.assert_called_once_with(path)
            target["symbol"] = "src/../AGENTS.md:Fake"
            with self.assertRaisesRegex(ValueError, "Invalid native target"):
                list(sourcemap.native_targets({}, self.data))

    def test_unmapped_review_requires_evidence_and_preserves_blockers(self):
        row = self.row
        del row["owner"]
        row["status"] = {"a": "missing", "b": "blocked"}
        entry = dict(result="blocked", notes="No vehicle spawner for the fighter jump.",
                     evidence="jkx-sourcemap.md#source-reconciliation")
        review = row["reconciliation"]
        review["structure"] = dict(entry, bindings={name: [] for name in row["source"]})
        review["callTree"] = entry
        self.assertEqual(sourcemap.blocks.unmapped_review(row), "pending")
        review["behavior"] = entry
        sourcemap.reconciliation(row, {}, "jump")
        self.assertEqual(sourcemap.blocks.unmapped_review(row), "blocked")
        with patch.dict(row, owner="src/player:Jump"), self.assertRaises(ValueError):
            sourcemap.reconciliation(row, {}, "jump")
        with patch.dict(review["structure"]["bindings"], {"jump:Check": ["src/player:Jump"]}), self.assertRaises(ValueError):
            sourcemap.reconciliation(row, {}, "jump")
        row["status"]["b"] = "missing"
        with self.assertRaises(ValueError):
            sourcemap.reconciliation(row, {}, "jump")
        for axis in review.values():
            axis["result"] = "missing"
        sourcemap.reconciliation(row, {}, "jump")
        self.assertEqual(sourcemap.blocks.unmapped_review(row), "missing")

    def test_inactive_retail_path_needs_evidence_and_keeps_budget(self):
        row = self.row
        del row["owner"]
        row["status"] = {"a": "inactive", "b": "inactive"}
        with self.assertRaisesRegex(ValueError, "Inactive outcomes"):
            self.evaluate()
        review = row["reconciliation"]
        for axis in review:
            review[axis] = dict(result="inactive", notes="The only call is commented out in both pins.",
                                evidence="jkx-sourcemap.md#source-reconciliation")
        review["structure"]["bindings"] = {name: [] for name in row["source"]}
        self.evaluate()
        self.assertEqual(sourcemap.blocks.unmapped_review(row), "inactive")
        score = sourcemap.score(self.parent, row, self.data["baseline"])
        self.assertEqual((score["total"], score["inactive"], score["implemented"]), (3, 3, 0))
        row["status"]["b"] = "missing"
        self.assertEqual(sourcemap.blocks.unmapped_review(row), "missing")

    def test_require_every_axis_and_evidence(self):
        for value in (None, {}, {"structure": "pending"}, dict.fromkeys(sourcemap.AXES, "done"),
                      dict.fromkeys(sourcemap.AXES, {"result": "excluded"})):
            with patch.dict(self.row, {"reconciliation": value}), self.assertRaises(ValueError):
                self.evaluate()
        self.row["reconciliation"]["behavior"] = {"result": "matched", "notes": "Reviewed"}
        with self.assertRaisesRegex(ValueError, "evidence"):
            self.evaluate()

    def test_academy_mp_audit_uses_only_multiplayer_outcomes(self):
        self.parent["variants"]["jk3mp"]["status"] = {"a": "open", "b": "missing"}
        audit = self.report().split("## Academy MP outcome audit")[1].split("## Decision ownership")[0]
        self.assertIn("| Total | 0 | 0 | 1 | 0 | 0 | 1 | 0 | 0 |", audit)

    def test_academy_audit_counts_outcomes_without_promoting_old_runs(self):
        row = self.parent["variants"]["jk3sp"]
        row.update(revision="def5678", evidence="jkx-sp-sourcemap.md",
                   gameplay={"a": "recorded", "b": "recorded"})
        audit = self.report().split("## Academy SP outcome audit")[1].split("## Academy MP outcome audit")[0]
        self.assertIn("| Player | 1 | 1 | 0 | 0 | 0 | 0 | 1 | 0 |", audit)
        row.update(revision=self.data["baseline"], gameplay={"a": "passed"})
        self.assertIn("| Total | 1 | 1 | 0 | 0 | 0 | 0 | 0 | 1 |", self.report())
        self.parent["variants"]["jk3sp"] = {"excluded": "No Academy jump", "reference": "jkx-sp-sourcemap.md",
                                            "reconciliation": dict.fromkeys(sourcemap.AXES, "pending")}
        self.assertIn("| Total | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |", self.report())

    def test_forecast_does_not_change_coverage(self):
        row = self.parent["variants"]["jk3mp"]
        row.pop("owner")
        row["status"] = {"a": "missing", "b": "open"}
        before, after = {}, {}
        original = self.evaluate(before)[:4]
        row["ownershipPlan"] = {"owner": "JKX", "confidence": "Expected", "basis": "Separate input rule."}
        self.assertEqual(original, self.evaluate(after)[:4])
        self.assertEqual(before["jk3mp"]["ownership"][0]["forecast"]["confidence"], "Undecided")
        item = after["jk3mp"].pop("ownership")[0]
        before["jk3mp"].pop("ownership")
        self.assertEqual(before, after)
        self.assertEqual(item["actual"], {"a": "Missing", "b": "Unresolved"})
        row["ownershipPlan"]["confidence"] = "Confirmed"
        with self.assertRaises(ValueError):
            self.evaluate()

    def test_ownership_boundaries(self):
        self.row["decisionOwner"] = "Q4+JKX"
        with self.assertRaises(ValueError):
            self.evaluate()
        self.row["boundary"] = {"intent": "extract", "reason": "Q4 fallback overrides route choice."}
        self.row["status"]["b"] = "missing"
        audit = {}
        self.evaluate(audit)
        self.assertEqual(audit["jk2sp"]["ownership"][0]["actual"], {"a": "Q4+JKX", "b": "Missing"})
        self.row["ownershipPlan"] = {"owner": "JKX", "confidence": "Expected", "basis": "Input"}
        with self.assertRaises(ValueError):
            self.evaluate()

    def test_different_decisions_in_one_responsibility(self):
        self.row["decisionOwner"] = {"a": "Q4", "b": "JKX"}
        self.assertEqual(sourcemap.ownership.classify(self.row), self.row["decisionOwner"])
        self.row["status"]["b"] = "open"
        with self.assertRaises(ValueError):
            self.evaluate()
        del self.row["decisionOwner"]["b"]
        self.assertEqual(sourcemap.ownership.classify(self.row)["b"], "Unresolved")

    def test_inventory_and_dashboard_keep_plans_separate(self):
        self.row.update(decisionOwner={"a": "Q4", "b": "JKX"})
        variants = self.parent["variants"]
        variants["jk2mp"] = {"excluded": "No jump", "reference": self.row["reference"],
                             "reconciliation": dict.fromkeys(sourcemap.AXES, "pending")}
        variants["jk3mp"].update(status={"a": "missing", "b": "open"},
                                 ownershipPlan={"owner": "JKX", "confidence": "Expected", "basis": "Jump input"})
        items = list(sourcemap.ownership.inventory(self.data))
        matrix = "\n".join(sourcemap.ownership.matrix(items, "player"))
        self.assertIn("[player.jump](jkx-sourcemap.md#playerjump) | a Q4, b JKX | — | Unresolved | a Missing, b Unresolved", matrix)
        self.assertIn("Expected JKX — Jump input", matrix.split("### Academy ownership planning")[1])
        report = self.report()
        self.assertIn("| JK2SP | 1 | 0 | 1 | 0 | 0 | 0 | 0 | 50.0% |", report)
        self.assertIn("| JK3MP | 0 | 0 | 0 | 1 | 1 | 0 | 0 | — |", report)
        self.assertIn("| JK3MP | 0 | 0 | 0 | 0 | 0 | 1 | 0 |", report)
        variants["jk2mp"]["decisionOwner"] = "Q4"
        with self.assertRaises(ValueError):
            self.evaluate()

    def test_split_merge_and_scope(self):
        other = deepcopy(self.parent)
        other["id"] = "player.land"
        other["outcomes"] = {"land": "Land"}
        other["weight"] = 1
        for row in other["variants"].values():
            row["source"] = ["jump:Check"]
            row["status"] = {"land": "open"}
        self.data["responsibilities"].append(other)
        assigned, reviewed, scores, _, _ = self.evaluate()
        self.assertEqual(len(assigned["jk2sp"]), 2)
        self.assertEqual(len(reviewed["jk2sp"]), 1)
        self.assertEqual(scores["jk2sp"]["player"]["implemented"], Fraction(3, 2))
        self.assertEqual(scores["jk2sp"]["player"]["total"], 4)
        self.assertIn("Pending", self.report())
        self.approve()
        self.assertIn("37.5%", self.report())
        self.assertEqual(self.report(), self.report())
        self.parent["weight"] = 2
        with self.assertRaisesRegex(ValueError, "drift"):
            self.evaluate()

    def test_no_duplicate_credit_or_unassigned_approval(self):
        self.data["responsibilities"].append(self.parent)
        with self.assertRaisesRegex(ValueError, "Invalid ID"):
            self.evaluate()
        self.data["responsibilities"].pop()
        self.records["jk2sp"]["other", 2, "Unmapped"] = ("player", "U")
        self.approve()
        with self.assertRaisesRegex(ValueError, "Unassigned"):
            self.evaluate()

    def test_evidence_and_regression(self):
        self.row["gameplay"] = {"a": "passed"}
        with self.assertRaisesRegex(ValueError, "evidence"):
            self.evaluate()
        self.row.update(revision="abc1234", evidence="jkx-sp-sourcemap.md")
        self.approve()
        self.assertIn("50.0% | 100.0% | 50.0%", self.report())
        self.data["baseline"] = "abc1235"
        with self.assertRaisesRegex(ValueError, "baseline"):
            self.evaluate()
        self.row["gameplay"]["a"] = "failed"
        self.row["status"]["a"] = "blocked"
        self.assertIn("0.0% | N/A | 0.0%", self.report())
        self.assertEqual(self.evaluate()[2]["jk2sp"]["player"]["failed"], Fraction(3, 2))

    def test_later_evidence_only_applies_to_the_named_outcome(self):
        self.row.update(revision="abc1234", evidence="jkx-sp-sourcemap.md",
                        gameplay={"a": "recorded", "b": "failed"},
                        outcomeEvidence={"b": "jkx-mp-sourcemap.md"})
        report = self.report()
        self.assertIn("[a recorded · abc1234](jkx-sp-sourcemap.md)", report)
        self.assertIn("[b failed · abc1234](jkx-mp-sourcemap.md)", report)
        self.row["outcomeEvidence"]["a"] = "missing.md"
        with self.assertRaisesRegex(ValueError, "Invalid evidence link"):
            self.evaluate()
        del self.row["gameplay"]["a"]
        with self.assertRaisesRegex(ValueError, "Evidence without"):
            self.evaluate()

    def test_bad_inputs(self):
        for field, value in (("status", {"a": "done"}), ("reference", "jkx-sp-sourcemap.md#missing-section"),
                             ("excluded", ""), ("classification", "unresolved")):
            with self.subTest(field=field), patch.dict(self.row, {field: value}), self.assertRaises(ValueError):
                self.evaluate()
        with self.assertRaisesRegex(ValueError, "Stale"):
            sourcemap.publish(Path(__file__), "stale", False)
        with self.assertRaisesRegex(ValueError, "Duplicate"):
            sourcemap.unique([("a", 1), ("a", 2)])

    def test_report_coverage_counts_unique_functions_without_review_credit(self):
        first, second = self.records["jk2sp"]
        # A distinct line is needed to distinguish the two retail anchors.
        other = (second[0], 2, second[2])
        pairs = {first[:2]: {"player:P01", "player:P02", "combat:D01"},
                 other[:2]: {"player:P02"}}
        rows = sourcemap.pairing_coverage({"jk2sp": [first, other], "jk2mp": []}, pairs,
                                       {"jk2sp": {first: ["player.jump"]}}, {"jk2sp": {other}})
        self.assertEqual(len(rows), 2)
        self.assertIn("| 1 | 1 | 0 | 0 |", rows[0])
        self.assertIn("| 2 | 1 | 1 | 1 |", rows[1])

    def test_crosswalk_links_are_distinct_from_scored_outcomes(self):
        retail = sourcemap.ROOTS["jk2sp"] + "game/example.cpp"
        data = {retail: [(5, "function", "Run", 8), (9, "variable", "field", 9)],
                "src/game/example.cpp": [(10, "function", "Tick", 12)]}
        pair = f"| [Run](../../{retail}#L5) | [Tick](../../src/game/example.cpp#L10) |"
        text = "\n".join(["| P01 " + pair, '| <a id="m002"></a>M002 ' + pair,
                          "| P03 " + pair.replace("#L5", "#L9"), "| V04 " + pair,
                          "<!-- variants -->", "| P05 " + pair])
        rows = [("game/x.c", i, "F", state, "src/game/example.cpp")
                for i, state in enumerate(["D", "P", "N", "M", "U", "X"])]
        with patch.object(sourcemap, "AREAS", ["player"]), patch.object(Path, "read_text", return_value=text):
            pairs = sourcemap.report_pairs(data, rows)
        self.assertEqual(pairs[retail, 5], {"player:P01", "player:M002"})
        self.assertEqual(len(pairs), 4)
        self.assertEqual({line for path, line in pairs if path.startswith(sourcemap.mp.BASE)}, {0, 1, 2})


if __name__ == "__main__":
    unittest.main()
