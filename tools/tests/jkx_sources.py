# Copyright (C) 2026 JKX
"""Offline checks for retail layer selection and developer extraction precedence."""

from pathlib import Path
import sys
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))

from convert_jk2_maps import inventory
from convert_kejim_campaign import archive_inputs, retail_member
from convert_yavin import read_member, source_members
from jkx_sources import retail_archives


class RetailSourcesTest(unittest.TestCase):
    def setUp(self):
        scratch = ROOT / ".tmp"
        scratch.mkdir(exist_ok=True)
        tmp = TemporaryDirectory(dir=scratch)
        self.addCleanup(tmp.cleanup)
        self.base = Path(tmp.name)

    def layer(self, filename, value, *, upper=False):
        with ZipFile(self.base / filename, "w") as archive:
            names = ["maps/pit.bsp", "scripts/yavin1/test.ibi"]
            if filename.casefold() == "assets3.pk3":
                names.append("maps/mp/ctf1.bsp")
            for name in names:
                archive.writestr(name.upper() if upper else name, value)

    def test_title_order_and_cache_inputs(self):
        self.layer("assets5.pk3", b"outcast", upper=True)
        self.layer("ASSETS3.PK3", b"academy", upper=True)
        self.layer("assets0.pk3", b"base")
        self.layer("assets2.pk3", b"patch")
        self.layer("assets1.pk3", b"content")
        self.layer("assets9.pk3", b"extra")
        self.layer("zzz.pk3", b"mod")

        common = ["assets0.pk3", "assets1.pk3", "assets2.pk3"]
        self.assertEqual([p.name for p in retail_archives(self.base, "jk3")], common + ["ASSETS3.PK3"])
        identities = archive_inputs(self.base, ".pk3", verify_members=True)
        self.assertEqual([row["name"] for row in identities], common + ["assets5.pk3"])
        self.assertEqual(inventory(self.base)["pit"]["archive"], "assets5.pk3")
        self.assertEqual(retail_member(self.base, "maps/pit.bsp", 64), b"outcast")
        self.assertEqual(retail_member(self.base, "maps/mp/ctf1.bsp", 64, title="jk3"), b"academy")
        self.assertEqual(read_member(source_members(self.base)["scripts/yavin1/test.ibi"]), b"academy")

    def test_subset_and_missing_retail(self):
        self.layer("assets3.pk3", b"patch")
        self.assertEqual(retail_archives(self.base, "jk3"), [self.base / "assets3.pk3"])
        with self.assertRaises(FileNotFoundError):
            retail_archives(self.base, "jk2")
        with self.assertRaises(ValueError):
            retail_archives(self.base, "other")

    def test_selected_filename_collisions_only(self):
        # Simulate both spellings even on a case-insensitive filesystem.
        entries = [self.base / name for name in ("assets0.pk3", "assets5.pk3", "ASSETS5.PK3")]
        with patch.object(Path, "iterdir", return_value=entries), patch.object(Path, "is_file", return_value=True):
            with self.assertRaisesRegex(ValueError, "Ambiguous retail archives"):
                retail_archives(self.base, "jk2")
            self.assertEqual(retail_archives(self.base, "jk3"), entries[:1])


if __name__ == "__main__":
    unittest.main()
