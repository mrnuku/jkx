# Copyright (C) 2026 JKX
"""Exercise the PK3 inventory report contract without a game install or retail files."""
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
import inventory_jkx_pk3 as inventory


class InventoryTests(unittest.TestCase):
    def setUp(self):
        scratch = inventory.ROOT / ".tmp"
        scratch.mkdir(exist_ok=True)
        work = tempfile.TemporaryDirectory(dir=scratch)
        self.addCleanup(work.cleanup)
        self.report = Path(work.name) / "jk2_inventory.tsv"
        self.log = "jkxQ3Convert: inventory jk2 entries=2 effective=1 overridden=1\n"
        self.old = "old.pk3\t1\tfx/a.efx\t20\teffect\toverridden\tlater_archive\tnew.pk3\t0\n"
        self.new = "new.pk3\t0\tfx/a.efx\t10\teffect\tconvert\teffect_graph\tnew.pk3\t0\n"

    def check_report(self, rows, log):
        self.report.write_text(inventory.HEADER + "\n" + rows, encoding="utf-8")
        return inventory.validate(self.report, "jk2", log)

    def test_winner_before_or_after_override(self):
        for rows in (self.old + self.new, self.new + self.old):
            result = self.check_report(rows, self.log)
            self.assertEqual((result["bytes"], result["effective_bytes"]), (30, 10))
            self.assertEqual(result["effective_types"], {"effect": 1})
            self.assertEqual(result["dispositions"], {"convert": 1, "overridden": 1})

    def test_receipt(self):
        for log in ("", self.log * 2, self.log.replace("jk2", "jk3"), self.log.replace("entries=2", "entries=3"),
                    self.log.replace("effective=1", "effective=0"), self.log.replace("overridden=1", "overridden=0")):
            with self.subTest(log=log), self.assertRaises(ValueError):
                self.check_report(self.old + self.new, log)

    def test_references(self):
        for old in (self.old.replace("fx/a", "fx/b"), self.old.replace("new.pk3", "missing.pk3"),
                    self.old.replace("new.pk3\t0", "new.pk3\t1"), self.old.replace("old.pk3\t1", "new.pk3\t0")):
            with self.subTest(old=old), self.assertRaises(ValueError):
                self.check_report(old + self.new, self.log)
        with self.assertRaises(ValueError):
            self.check_report(self.old + self.new.replace("new.pk3", "other.pk3", 1), self.log)
        with self.assertRaises(ValueError):
            self.check_report(self.new + self.new.replace("new.pk3", "other.pk3"),
                              "jkxQ3Convert: inventory jk2 entries=2 effective=2 overridden=0\n")

    def test_required_fields(self):
        for bad in (self.new.replace("effect_graph", ""), self.new.replace("effect_graph", " "),
                    self.new.replace("convert", "unrecognized"), self.new.replace("\t10\t", "\t-1\t")):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                self.check_report(self.old + bad, self.log)

    def test_normalized_paths(self):
        for path in ("", "fx/A", "fx\\a", "fx//a", "fx/./a", "fx/../a", "/fx", "fx/", "fx/con.cfg",
                     "fx/a.", "fx/ a", "fx/a ", "x" * 256, "a" * 255 + "/b/" + "c" * 255):
            with self.subTest(path=path), self.assertRaises(ValueError):
                self.check_report((self.old + self.new).replace("fx/a.efx", path), self.log)


if __name__ == "__main__":
    unittest.main()
