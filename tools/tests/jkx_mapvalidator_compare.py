# Copyright (C) 2026 JKX
"""Synthetic IB10 comparison tests. No retail data or executable required."""
from collections import Counter
import csv
import json
from pathlib import Path
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/jkx"))
from mapvalidator_compare import LOGIC_HEADER, compare


def row(field="affect", expected="actor", binding="runner_8:12", status="matched", owner="actor_1"):
    return ["jk2", "room", 8, "NPC_Test", "", field, expected, owner, binding, status, "info", "test"]


def call(field, expected, site, status="matched"):
    record = row(field, expected, site, status)
    record[2:5] = [-1, "", ""]
    return record


class CompareTest(unittest.TestCase):
    def setUp(self):
        (ROOT / ".tmp").mkdir(exist_ok=True)
        work = tempfile.TemporaryDirectory(dir=ROOT / ".tmp")
        self.addCleanup(work.cleanup)
        self.root = Path(work.name)
        self.roots = [self.root / mode for mode in ("baseline", "packs", "loose")]
        self.out = self.root / "compare"
        for r in self.roots:
            self.write(r, [row()])

    def write(self, root, rows, *, linked=True, crc="deadbeef"):
        (root / "jk2").mkdir(exist_ok=True, parents=True)
        with (root / "jk2/room.tsv").open("w", newline="", encoding="utf-8") as file:
            writer = csv.writer(file, delimiter="\t")
            writer.writerow(LOGIC_HEADER)
            writer.writerows(rows)
        entry = dict(name="jk2/room", report="jk2/room.tsv", parent="jk2/room", member="maps/room.bsp",
                     linked=linked, crc=crc, status=Counter(r[9] for r in rows))
        summary = {"inputs": {"jk2": {"mode": root.name}}, "maps": [entry]}
        (root / "summary.json").write_text(json.dumps(summary), encoding="utf-8")

    def check(self, exceptions=None):
        return compare(*self.roots, self.out, exceptions, catalog={"jk2/room"})

    def test_occurrences_and_offsets(self):
        self.write(self.roots[0], [row(), row()])
        for root in self.roots[1:]:
            self.write(root, [row(binding="runner_8:18"), row()])
        result = self.check()
        self.assertEqual((result["unexplained"], result["disagreements"]), (2, 0))
        self.assertEqual(result["regressions"][0]["identity"][-1], "runner_8:12")

    def test_owner_renamed_and_inventory_probe_retired(self):
        self.write(self.roots[0], [row(), row("unmapped_program"), row("scripted_npc", status="unresolved")])
        for root in self.roots[1:]:
            self.write(root, [row("scripted_npc"), row(owner="new_actor", status="builtin")])
        self.assertEqual(self.check()["unexplained"], 0)
        self.write(self.roots[2], [row("scripted_npc"), row(owner="different_actor", status="builtin")])
        self.assertEqual(self.check()["disagreements"], 2)

    def test_skip_numbering_requires_unique_complete_group(self):
        def group(i, suffix="_run_1:8"):
            return [call("affect", "player", f"skip_runner_{i}:310", "builtin"),
                    call("use", "target", f"skip_runner_{i}{suffix}")]

        self.write(self.roots[0], group(47))
        for root in self.roots[1:]:
            self.write(root, group(52)[::-1])
        result = self.check()
        self.assertEqual(result["unexplained"], 0)
        self.assertEqual(result["renumbered"][0]["stems"], {"skip_runner_47": "skip_runner_52"})
        for altered in [group(52, "_run_2:8"), group(52, "_run_1:9"), group(52) * 2,
                        group(52) + group(53), group(52)[:1]]:
            self.write(self.roots[1], altered)
            self.assertGreater(self.check()["unexplained"], 0)

    def test_overlapping_skip_indices_require_a_complete_shift(self):
        def group(i, target):
            return call("use", target, f"skip_runner_{i}:310")

        self.write(self.roots[0], [group(241, "door"), group(243, "lift")])
        for root in self.roots[1:]:
            self.write(root, [group(243, "door"), group(245, "lift")])
        self.assertEqual(self.check()["unexplained"], 0)
        for root in self.roots[1:]:
            self.write(root, [group(243, "door"), group(245, "unknown")])
        result = self.check()
        self.assertFalse(result["renumbered"])
        self.assertGreater(result["unexplained"], 0)

    def test_shared_program_renumbering_keeps_owner_and_rebind(self):
        def group(i, program="test/alarm", suffix="1", status="matched"):
            return [row("angerscript", program, f"icarus_anger_{i}"),
                    call("use", "alarm", f"anger_{i}:102", status),
                    call("rebind", f"icarus_anger_{i}_run_{suffix}", "SET_DELAYEDSCRIPT")]

        self.write(self.roots[0], group(8))
        for root in self.roots[1:]:
            self.write(root, group(3))
        self.assertEqual(self.check()["unexplained"], 0)
        self.write(self.roots[1], group(3, suffix="2"))
        self.assertEqual(self.check()["unexplained"], 1)
        self.write(self.roots[1], group(3, status="unresolved"))
        self.assertEqual(self.check()["unexplained"], 1)
        self.write(self.roots[1], group(3, program="test/changed"))
        self.assertEqual(self.check()["unexplained"], 3)

    def test_exception_only_covers_reviewed_export_and_count(self):
        self.write(self.roots[1], [row(status="missing")])
        self.write(self.roots[2], [row(status="unresolved")])
        result = self.check()
        self.assertEqual(result["unexplained"], 2)
        exceptions = self.root / "allow.json"
        entry = dict(id=result["regressions"][0]["id"], owner="test", reason="reviewed", check="fixture")
        exceptions.write_text(json.dumps([entry]), encoding="utf-8")
        self.assertEqual(self.check(exceptions)["unexplained"], 1)
        self.write(self.roots[1], [row(status="missing")] * 2)
        with self.assertRaisesRegex(ValueError, "Unused exceptions"):
            self.check(exceptions)
        entry["owner"] = ""
        exceptions.write_text(json.dumps([entry]), encoding="utf-8")
        with self.assertRaisesRegex(ValueError, "incomplete exception"):
            self.check(exceptions)

    def test_missing_map_stale_source_or_lost_script(self):
        with self.assertRaisesRegex(ValueError, "missing maps"):
            compare(*self.roots, self.out, catalog={"jk2/room", "jk3/room"})
        self.write(self.roots[1], [row()], crc="00000000")
        with self.assertRaisesRegex(ValueError, "source BSP changed"):
            self.check()
        self.write(self.roots[1], [row()], linked=False)
        with self.assertRaisesRegex(ValueError, "lost its linked"):
            self.check()

    def test_truncated_report_or_destructive_destination(self):
        with self.assertRaisesRegex(ValueError, "overwrite"):
            compare(*self.roots, self.roots[0], catalog={"jk2/room"})
        with (self.roots[2] / "jk2/room.tsv").open("w", encoding="utf-8") as file:
            file.write("\t".join(LOGIC_HEADER) + "\n")
        with self.assertRaisesRegex(ValueError, "status counts"):
            self.check()


if __name__ == "__main__":
    unittest.main()
