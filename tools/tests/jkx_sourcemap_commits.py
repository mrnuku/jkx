# Copyright (C) 2026 JKX
"""Check JKX evidence translation without a retail checkout or a rewritten Git history."""
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "jkx"))
import sourcemap as sm
import sourcemap_commits as commits
import sourcemap_reverse as reverse


OLD = "a" * 40
NEW = "b" * 40
PAIR = f"{OLD}\t{NEW}\n"


class CommitTest(unittest.TestCase):
    def setUp(self):
        temp = Path(__file__).resolve().parents[2] / ".tmp"
        temp.mkdir(exist_ok=True)
        directory = self.enterContext(tempfile.TemporaryDirectory(dir=temp))
        self.enterContext(patch.object(commits.store, "ROOT", Path(directory)))
        self.path = Path(directory) / "legacy-commits.tsv"

    def test_legacy_checkout_without_map(self):
        self.assertEqual(commits.resolve(OLD[:9]), OLD[:9])

    def test_both_histories_and_unchanged_revisions(self):
        self.path.write_text(PAIR, encoding="ascii")
        for revision in (OLD, NEW, OLD[:9], NEW[:12]):
            self.assertEqual(commits.resolve(revision), NEW)
        self.assertEqual(commits.resolve("c123456"), "c123456")

    def test_ambiguous_abbreviation(self):
        other = OLD[:-1] + "c"
        self.path.write_text(PAIR + f"{other}\t{'d' * 40}\n", encoding="ascii")
        with self.assertRaisesRegex(ValueError, "Ambiguous"):
            commits.resolve(OLD[:12])
        self.assertEqual(commits.resolve(OLD), NEW)

    def test_malformed_or_non_bijective_mapping(self):
        other = "c" * 40
        for line in ("header\n", f"{OLD}\t{OLD}\n", f"{OLD}\t{other}\n",
                     f"{other}\t{NEW}\n", f"{NEW}\t{other}\n"):
            with self.subTest(line=line), self.assertRaises(ValueError):
                self.path.write_text(PAIR + line, encoding="ascii")
                commits.resolve(OLD)

    def test_score_accepts_only_the_same_commit(self):
        self.path.write_text(PAIR, encoding="ascii")
        parent = dict(id="player.jump", weight=1, outcomes={"jump": "Jump"})
        row = dict(status={"jump": "implemented"}, gameplay={"jump": "passed"}, owner="player:Jump",
                   evidence="report.md", revision=OLD[:9], classification="native", notes="Jump")
        self.assertEqual(sm.score(parent, row, NEW[:12])["passed"], 1)
        self.assertEqual(row["revision"], OLD[:9])
        with self.assertRaisesRegex(ValueError, "baseline"):
            sm.score(parent, row, "c123456")

    def test_reverse_inventory_retains_the_original_anchor(self):
        self.path.write_text(PAIR, encoding="ascii")
        path = "src/game/jkx/player/Jump.cpp"
        symbol = path + ":Jump"
        index = sm.DefinitionIndex()
        key = path, 1, "Jump"
        index[symbol].append(key)
        index.ends[key] = 1
        review = dict(target=symbol, responsibility="player.jump", commit=OLD[:12], variants=["jk2sp"],
                      caller="Move", decision="Check support.")
        register = dict(responsibilities=[dict(id="player.jump", variants={"jk2sp": {}})], reverseDiscovery=[review])
        with patch.object(sm, "source_lines", return_value=["Jump()"]):
            review["digest"] = reverse.digest(sm, dict(file=path, line=1, end=1))
            decision, = reverse.inventory(sm, register, index)[symbol]["decisions"]
        self.assertEqual(decision["resolvedCommit"], NEW)
        self.assertEqual(decision["commit"], OLD[:12])
        self.assertNotIn("resolvedCommit", review)

    def test_audit_checks_each_evidence_source_and_unused_destinations(self):
        self.path.write_text(PAIR, encoding="ascii")
        register = dict(baseline="c" * 9, reverseDiscovery=[dict(commit="d" * 9), dict(targets=[dict(commit="e" * 9)])],
                        responsibilities=[dict(variants={"jk2sp": dict(gameplay={"jump": "recorded"}, revision="f" * 9)})])
        with patch.object(commits.store, "load", return_value=register), \
                patch.object(commits.subprocess, "check_output", return_value=OLD):
            with self.assertRaises(ValueError) as error:
                commits.check()
        for digit in "bcdef":
            self.assertIn(digit * 9, str(error.exception))


if __name__ == "__main__":
    unittest.main()
