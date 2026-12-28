# Copyright (C) 2026 JKX
"""Reverse discovery must not infer ownership or change the scored register."""
from copy import deepcopy
from pathlib import Path
import sys
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "jkx"))
import sourcemap as sm
import sourcemap_reverse as reverse


class ReverseTest(unittest.TestCase):
    def test_explicit_anchor_review_requires_git_clangd_and_old_digest(self):
        symbol = self.symbol + "@2"
        target = dict(target=symbol, digest="previous", commit="a" * 40)
        header = dict(reverseDiscovery=[dict(targets=[target], variants=["jk3sp"])])
        latest = reverse.digest(sm, dict(file=self.symbol.split(":")[0], line=2, end=2))
        update = dict(before="previous", after=latest, commit="b" * 40, evidence="review.md#jump")
        hit = dict(file=self.symbol.split(":")[0], function="Jump", line=2, endLine=2, provisional=False)

        def apply(**changes):
            return reverse.reviewed_anchors(sm, header, self.index, {symbol: dict(update, **changes)})

        with patch.object(sm, "reference"), patch.object(reverse.subprocess, "check_output", return_value="b" * 40), \
                patch.object(sm.blocks, "query", return_value=[[hit]]):
            result = apply()
            self.assertEqual(result[0]["targets"], [dict(target, digest=latest, commit="b"*40)])
            self.assertEqual(result[0]["variants"], ["jk3sp"])
            self.assertEqual(target["digest"], "previous")
            for change in (dict(before="wrong"), dict(after="wrong"), dict(commit="bad")):
                with self.assertRaises(ValueError):
                    apply(**change)
            hit["provisional"] = True
            with self.assertRaisesRegex(ValueError, "Unconfirmed"):
                apply()

    def setUp(self):
        self.index = sm.DefinitionIndex()
        path = "src/game/jkx/player/Jump.cpp"
        self.symbol = path + ":Jump"
        for line in (1, 2):
            key = path, line, "Jump"
            self.index[self.symbol].append(key)
            self.index.ends[key] = line
        self.index.calls[path, 2, "Jump"].add("Jump")
        self.parent = dict(id="player.jump", variants={"jk2sp": {"owner": self.symbol + "@2"},
                                                       "jk3mp": {"excluded": "No caller."}})
        self.data = {"responsibilities": [self.parent]}
        source = patch.object(sm, "source_lines", return_value=["Jump()", "Jump(int)"])
        source.start()
        self.addCleanup(source.stop)
        row = self.rows()[self.symbol + "@1"]
        self.review = dict(target=self.symbol + "@1", responsibility="player.jump", commit="a12345678",
                           variants=["jk2sp"], caller="Move", decision="Check support.", digest=reverse.digest(sm, row))
        self.data["reverseDiscovery"] = [self.review]

    def rows(self):
        return reverse.inventory(sm, self.data, self.index)

    def test_overloads_and_variant_isolation(self):
        original = deepcopy(self.data)
        rows = self.rows()
        self.assertEqual(rows[self.symbol + "@2"]["links"], {"jk2sp": ["player.jump"]})
        self.assertFalse(rows[self.symbol + "@1"]["links"])
        self.assertFalse(rows[self.symbol + "@1"]["callers"])
        self.assertEqual(self.data, original)
        self.review["variants"] = ["jk3mp"]
        with self.assertRaises(ValueError):
            self.rows()

    def test_stale_and_duplicate(self):
        with patch.dict(self.review, digest="old"), self.assertRaisesRegex(ValueError, "Recheck"):
            self.rows()
        self.data["reverseDiscovery"].append(self.review)
        with self.assertRaises(ValueError):
            self.rows()

    def test_proposal_and_history_remain_leads(self):
        self.review.update(responsibility="player.new", proposal=True)
        rows = self.rows()
        self.assertIn("| JK2SP | 1 | 1 | 0 | 0 | 0 | 0 | 1 |", reverse.summary(sm, rows))
        self.data["reverseDiscovery"] = []
        rows = self.rows()
        for row in rows.values():
            row["lineCommits"] = {"aaa": 1}
        reverse.add_leads(rows)
        first = rows[self.symbol + "@1"]
        self.assertEqual(first["historyPeers"], [self.symbol + "@2"])
        reverse.propose_comparisons(rows, self.data)
        self.assertEqual(first["comparisonLeads"], {"jk2sp": {"player.jump": {
            "via": [self.symbol + "@2"], "sources": []}}})
        self.assertFalse(first["links"] or first["decisions"])

    def test_group_dispositions_preserve_evidence_without_proposing_helpers(self):
        anchors = [dict(target=self.symbol + suffix, commit="123456789",
                        digest=reverse.digest(sm, self.rows()[self.symbol + suffix]))
                   for suffix in ("@1", "@2")]
        group = dict(targets=anchors, kind="support", responsibility="player.helper",
                     variants=["jk2sp"], caller="Move", decision="Read the surface.")
        self.data["reverseDiscovery"] = [group]
        self.assertIn("| JK2SP | 1 | 0 | 2 | 0 | 0 | 0 | 0 |", reverse.summary(sm, self.rows()))
        group.update(kind="unresolved", variants=[])
        self.assertIn("Read the surface.", reverse.queue(self.rows()))
        summary = reverse.summary(sm, self.rows())
        self.assertIn("### Unresolved JKX callers", summary)
        self.assertEqual(sum("Read the surface." in line for line in summary), 1)
        with patch.dict(group, kind="decision"), self.assertRaises(ValueError):
            self.rows()
        with patch.dict(group, kind="unknown"), self.assertRaises(ValueError):
            self.rows()
        with patch.dict(anchors[1], digest="stale"), self.assertRaisesRegex(ValueError, "Recheck"):
            self.rows()

    def test_consolidation_keeps_original_provenance_and_checks_scope(self):
        self.review.update(responsibility="player.new", proposal=True)
        entry = dict(target="player.jump", definitions=[self.review["target"]], reference="report.md#scope")
        self.data["reverseConsolidation"] = {"player.new": entry}
        with patch.object(sm, "reference") as check:
            row = self.rows()[self.review["target"]]["decisions"][0]
            check.assert_called_once_with(entry["reference"])
            self.assertEqual(row["original"], "player.new")
            self.assertEqual(row["responsibility"], "player.jump")
            self.assertFalse(row["proposal"])
            self.assertTrue(self.review["proposal"])
            with patch.dict(entry, target="extension"):
                self.assertIn("| JK2SP | 1 | 1 | 0 | 0 | 0 | 0 | 0 |", reverse.summary(sm, self.rows()))
            with patch.dict(entry, definitions=[]), self.assertRaises(ValueError):
                self.rows()
            with patch.dict(entry, target="player.unknown"), self.assertRaises(ValueError):
                self.rows()
            with patch.dict(self.review, variants=["jk3mp"]), self.assertRaises(ValueError):
                self.rows()

    def test_variant_scopes_exclude_aliases_and_extensions(self):
        self.data["reverseConsolidation"] = {
            "player.jump": {"target": "player.jump"},
            "player.alias": {"target": "player.jump"},
            "player.wind": {"target": "extension"},
        }
        self.parent["variants"].update(jk2sp={"source": ["game/jump.cpp:Jump"]},
                                       jk2mp={"excluded": "No caller."},
                                       jk3sp={"scopePending": True, "reference": "report.md#scope"})
        lines = reverse.scope_summary(sm, self.data)
        self.assertIn("| JK2SP | 1 | 0 | 0 | — |", lines)
        self.assertIn("| JK3MP | 0 | 1 | 0 | — |", lines)
        self.assertIn("| JK3SP | 0 | 0 | 1 | [`player.jump`](report.md#scope) |", lines)

    def test_mass_changes_and_blame_order(self):
        self.data["reverseDiscovery"] = []
        rows = self.rows()
        for i in range(11):
            rows[str(i)] = deepcopy(rows[self.symbol + "@1"])
        for row in rows.values():
            row["lineCommits"] = {"aaa": 1, "bbb": 4}
        reverse.add_leads(rows)
        first = rows[self.symbol + "@1"]
        self.assertEqual(reverse.primary_commit(first), "bbb")
        self.assertFalse(first["historyPeers"])
