# Copyright (C) 2026 JKX
"""Independent implementation sharing, including alias and runtime dispatch boundaries."""
from copy import deepcopy
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "jkx"))
import sourcemap_blocks as blocks
import sourcemap_sharing as sharing


class SharingTests(unittest.TestCase):
    def setUp(self):
        descriptor = dict(file="src/example.cpp", function="f", usr="f", dependencies=[], line=4, column=1, endLine=8,
                          endColumn=2, kind="Function", fingerprint="abc", provisional=False)
        self.links = [dict(id="player.test." + mode, mode=mode, label="test", subsystem="player",
                           responsibility="test", jk2=[{}], jk3=[{}],
                           jkx=[dict(symbol="src/example.cpp:f", descriptor=deepcopy(descriptor), sharing="pending")])
                      for mode in ("sp", "mp")]
        self.report = dict(results={link["id"]: [dict(status="unchanged")] for link in self.links}, affected=[])
        self.parent = dict(area="player", id="player.test", variants={v: {} for v in blocks.VARIANTS},
                           blockMap=self.links)
        self.data = dict(schema=5, responsibilities=[self.parent], _blocks=self.report)

    def review(self, variants, number=1):
        sharing.review(self.data, self.report, self.links[0]["id"], number, variants, "Gate", "file.md#gate")

    def test_live_view_shares_history_but_isolates_active_targets(self):
        self.review(["jk2sp", "jk3sp"])
        link = self.links[0]
        link["history"] = [{"notes": "original evidence"}]
        original = link["jkx"][0]
        current = dict(original["descriptor"], line=6)
        self.report["results"][link["id"]] = [dict(status="modified", current=current, changed=["guards"])]
        view = blocks.effective(self.data, self.report)["responsibilities"][0]["blockMap"][0]
        self.assertIs(view["history"], link["history"])
        self.assertEqual(view["jkx"][0]["sharing"], "pending")
        self.assertEqual(view["jkx"][0]["descriptor"]["line"], 6)
        self.assertEqual(original["sharing"]["variants"], ["jk2sp", "jk3sp"])
        self.assertEqual(original["descriptor"]["line"], 4)

    def test_inactive_evidence_survives_multiple_stale_callers(self):
        row = self.parent["variants"]["jk3mp"]
        row.update(status={"rule": "inactive"}, reconciliation={
            axis: {"result": "inactive"} for axis in ("callTree", "behavior")})
        self.report["affected"] = [
            dict(id="player.test", variant="jk3mp", axes=[axis], chain=["player.test.mp"])
            for axis in row["reconciliation"]]
        effective = blocks.effective(self.data, self.report)
        masked = effective["responsibilities"][0]["variants"]["jk3mp"]
        self.assertEqual(masked["reconciliation"], {"callTree": "pending", "behavior": "pending"})
        self.assertEqual(effective["_inactiveReviews"]["player.test", "jk3mp"], row["reconciliation"])
        self.assertEqual(row["reconciliation"]["behavior"]["result"], "inactive")

    def test_scopes(self):
        for label in ("jk2", "jk3", "sp", "mp", *blocks.VARIANTS):
            self.assertEqual(sharing.scope([v for v in blocks.VARIANTS if label in v]), label)
        self.assertEqual(sharing.scope(blocks.VARIANTS), "common")
        self.assertEqual(sharing.scope(["jk3sp", "jk2mp"]), "other")
        self.assertEqual(sharing.scope(blocks.VARIANTS[1:]), "other")

    def test_overlap_never_grants_review(self):
        row, = sharing.inventory(self.data)
        self.assertEqual(row["candidate"], sorted(blocks.VARIANTS))
        self.assertEqual([d["scope"] for d in row["decisions"]], ["pending", "pending"])
        self.links[0]["variants"] = ["jk3sp"]
        self.review(["jk3sp", "jk3mp"])
        row, = sharing.inventory(self.data)
        self.assertNotIn("jk2sp", row["candidate"])
        self.assertEqual([d["scope"] for d in row["decisions"]], ["jk3", "pending"])
        self.review(["jk3sp"])
        self.assertEqual(self.links[0]["history"][0]["previousSharing"][0]["review"]["variants"],
                         ["jk3sp", "jk3mp"])
        self.assertIn("| Player | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 | 0 | 0 | 0 | 1 |",
                      sharing.summary(sharing.inventory(self.data), ["player"]))

    def test_fully_reviewed_range_counts_once(self):
        self.review(list(blocks.VARIANTS))
        for variants, expected in ((list(blocks.VARIANTS), "1 share every"), (["jk2mp"], "1 mix common")):
            sharing.review(self.data, self.report, self.links[1]["id"], 1, variants, "Gate", "file.md#gate")
            lines = sharing.summary(sharing.inventory(self.data), ["player"])
            self.assertIn("| Common | 1 | 0 |", lines)
            self.assertIn(expected, " ".join(lines))
        self.review(["jk2sp"])
        self.assertIn("1 have no confirmed", " ".join(sharing.summary(sharing.inventory(self.data), ["player"])))

    def test_campaign_overlap_needs_both_titles_per_decision(self):
        self.links.pop()
        targets = self.links[0]["jkx"]
        targets.append(deepcopy(targets[0]))

        def report():
            return " ".join(sharing.summary(sharing.inventory(self.data), ["player"]))

        self.report["results"]["player.test.sp"].append(dict(status="unchanged"))
        self.review(list(blocks.VARIANTS))
        self.assertIn("Of 0 fully reviewed [SP ranges]", report())
        self.review(["jk2sp", "jk3sp", "jk3mp"], 2)
        self.assertIn("every mapped decision in 1", report())
        self.review(["jk3sp"], 2)
        self.assertIn("some decisions in 1", report())
        self.review(["jk2sp"])
        self.assertIn("no confirmed decision in 1", report())

    def test_multiplayer_overlap_counts_wider_and_inactive_decisions(self):
        self.links.pop(0)
        targets = self.links[0]["jkx"]
        targets.append(deepcopy(targets[0]))
        self.report["results"]["player.test.mp"].append(dict(status="unchanged"))

        def multiplayer_line():
            lines = sharing.summary(sharing.inventory(self.data), ["player"])
            return next(line for line in lines if "[MP ranges]" in line)

        self.review(list(blocks.VARIANTS))
        self.assertIn("Of 0 fully reviewed", multiplayer_line())
        self.review(["jk2mp", "jk3mp"], 2)
        self.assertIn("every mapped decision in 1", multiplayer_line())
        sharing.review(self.data, self.report, "player.test.mp", 2, None, "Gate", "file.md#gate", inactive=True)
        self.assertIn("some decisions in 1", multiplayer_line())
        self.review(["jk3mp"])
        self.assertIn("no confirmed decision in 1", multiplayer_line())

    def test_variant_participation_follows_reviewed_callers(self):
        self.review(["jk2sp", "jk3sp", "jk3mp"])
        lines = sharing.summary(sharing.inventory(self.data), ["player"])
        self.assertIn("| JK2SP | 1 | 1 | 0 | 0 |", lines)
        self.assertIn("| JK3SP | 1 | 1 | 0 | 0 |", lines)
        self.assertIn("| JK3MP | 1 | 0 | 1 | 0 |", lines)
        self.assertIn("| JK2MP | 0 | 0 | 0 | 0 |", lines)
        sharing.review(self.data, self.report, "player.test.mp", 1, ["jk3mp"], "Gate", "file.md#gate")
        self.assertIn("| JK3MP | 2 | 0 | 1 | 1 |", sharing.summary(sharing.inventory(self.data), ["player"]))
        sharing.review(self.data, self.report, "player.test.mp", 1, None, "Gate", "file.md#gate", inactive=True)
        self.assertIn("| JK3MP | 1 | 0 | 1 | 0 |", sharing.summary(sharing.inventory(self.data), ["player"]))

    def test_same_text_elsewhere_and_unavailable(self):
        d = self.links[1]["jkx"][0]["descriptor"]
        d["line"] += 1
        self.assertEqual(len(list(sharing.inventory(self.data))), 2)
        d["line"] -= 1
        self.report["results"]["player.test.mp"][0]["status"] = "missing"
        first, second = sharing.inventory(self.data)
        self.assertEqual(first["candidate"], ["jk2sp", "jk3sp"])
        self.assertEqual(second["candidate"], [])

    def test_inactive_is_explicit_and_never_credits_a_variant(self):
        with self.assertRaises(ValueError):
            self.review([])
        sharing.review(self.data, self.report, self.links[0]["id"], 1, None, "Gate", "file.md#gate", inactive=True)
        row, = sharing.inventory(self.data)
        self.assertEqual(row["decisions"][0]["scope"], "inactive")
        self.assertIn("| Common | 1 | 1 |", sharing.summary([row], ["player"]))
        self.links[0]["jkx"][0]["sharing"]["variants"] = ["jk2sp"]
        with self.assertRaises(ValueError):
            blocks.validate_names(self.data)

    def test_guardrails(self):
        self.parent["variants"]["jk3mp"]["excluded"] = "unused"
        for variants in (["jk2sp", "jk3mp"], ["jk2mp"], [], None):
            with self.assertRaises(ValueError):
                self.review(variants)
        with self.assertRaises(ValueError):
            self.review(["jk2sp"], 0)
        self.report["affected"] = [dict(chain=["player.test.sp"])]
        with self.assertRaises(ValueError):
            self.review(["jk2sp"])
        self.assertEqual(self.links[0]["jkx"][0]["sharing"], "pending")

    def test_behavior_drift_preserves_sharing_and_still_invalidates_behavior(self):
        self.review(["jk2sp"])
        key = self.links[0]["id"]
        result = {key: [dict(status="modified", changed=["fingerprint"],
                             current=self.links[0]["jkx"][0]["descriptor"])]}
        self.assertEqual(blocks.invalidate_sharing(self.data, result), [])
        self.assertEqual(blocks.impacts(self.data, result)[0]["axes"], ["behavior"])
        self.assertEqual(self.links[0]["jkx"][0]["sharing"]["variants"], ["jk2sp"])

    def test_gate_rechecks_direct_callee_without_invalidating_sibling_or_callers(self):
        self.review(["jk2sp"])
        link = self.links[0]
        item = link["jkx"][0]
        for usr in ("other", "caller", "callee", "upstream"):
            extra = deepcopy(item)
            extra["descriptor"].update(usr=usr, dependencies=[])
            link["jkx"].append(extra)
        link["jkx"][2]["descriptor"]["dependencies"] = [{"usr": "f"}]
        link["jkx"][4]["descriptor"]["dependencies"] = [{"usr": "caller"}]
        item["descriptor"]["dependencies"] = [{"usr": "callee"}, {"usr": ""}]
        result = {link["id"]: [dict(status="modified", changed=["guards"], current=item["descriptor"]),
                               *[dict(status="unchanged") for _ in range(4)]]}
        prior = blocks.invalidate_sharing(self.data, result)
        self.assertEqual([x["target"] for x in prior], [1, 4])
        self.assertEqual(link["jkx"][1]["sharing"]["variants"], ["jk2sp"])

    def test_removed_call_rechecks_both_ends(self):
        self.review(["jk2sp"])
        link = self.links[0]
        caller = link["jkx"][0]
        other = deepcopy(caller)
        other["descriptor"]["usr"] = "callee"
        link["jkx"].append(other)
        caller["descriptor"]["dependencies"] = [{"usr": "callee"}]
        result = {link["id"]: [dict(status="modified", changed=["dependencies"],
                                    current=dict(caller["descriptor"], dependencies=[])),
                               dict(status="unchanged")]}
        self.assertEqual(len(blocks.invalidate_sharing(self.data, result)), 2)

    def test_negated_mode_check_reopens_scope(self):
        self.review(["jk2sp"])
        link = self.links[0]
        old = link["jkx"][0]["descriptor"]
        old["dependencies"] = [{"name": "isMultiplayer", "usr": "mode"}]
        result = {link["id"]: [dict(status="modified", changed=["fingerprint"],
                                    current=dict(old, fingerprint="new"))]}
        self.assertEqual(blocks.sharing_impacts(self.data, result), {(link["id"], 1)})

    def test_unresolved_target_still_requires_review(self):
        self.review(["jk2sp"])
        prior = blocks.invalidate_sharing(self.data, {"player.test.sp": [dict(status="missing")]})
        self.assertEqual(prior[0]["target"], 1)
        self.assertEqual(prior[0]["review"]["variants"], ["jk2sp"])
        self.assertEqual(self.links[0]["jkx"][0]["sharing"], "pending")


if __name__ == "__main__":
    unittest.main()
