"""Check the native map whitelist against both release packaging paths."""

from pathlib import Path
import re
import sys
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
import jkx_catalog
import package_jkx_windows


class MapListTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.text = jkx_catalog.MAP_LIST.read_text(encoding="ascii")

    def test_release_scope(self):
        entries = jkx_catalog.recipes()
        self.assertEqual(list(entries), ["jk2/pit", "jk3/yavin1b", "jk3/yavin1"])
        self.assertEqual(set(package_jkx_windows.recipe()["maps"]), {"kejim_post", "pit", "pit2"})
        for name, body in entries.items():
            with self.subTest(name=name):
                self.assertEqual(re.findall(r'^map "([^"]+)" "[a-f0-9]{64}" \{', body, re.M), [name])
                self.assertIn(f'require "maps/{name}.map"', body)
                self.assertIn(f'require "maps/{name}.proc"', body)
                self.assertIn(f'require "maps/{name}.cm"', body)

    def test_release_order_comes_from_whitelist(self):
        lines = self.text.splitlines()
        rows = [line for line in lines if line.startswith("{")]
        self.assertEqual([row.name for row in jkx_catalog.release_rows("\n".join(reversed(rows)))],
                         ["jk3/yavin1", "jk3/yavin1b", "jk2/pit"])

    def test_reject_unsupported_release_entries(self):
        for old, new in (
            ('"development"', '"playable"'),
            ('"experimental"', '"playable"'),
            ('"sp"', '"sp,ffa"'),
            ('"maps/pit.bsp"', '"maps/other.bsp"'),
            ('"retail"', '"grouped"'),
            ('"standalone_pit2"', '"pit"'),
            ('"playable", true', '"playable", false'),
            ('"jk3/yavin1b"', '"JK2/PIT"'),
            ('"playable"', '"playble"'),
        ):
            with self.subTest(old=old, new=new), self.assertRaises(ValueError):
                jkx_catalog.release_rows(self.text.replace(old, new, 1))

    def test_reject_standalone_drift(self):
        with patch.object(package_jkx_windows, "recipe", return_value={"maps": {"pit": {}}}):
            with self.assertRaisesRegex(ValueError, "Standalone"):
                jkx_catalog.release_rows(self.text)

    def test_reject_malformed_row(self):
        with self.assertRaisesRegex(ValueError, "row"):
            jkx_catalog.release_rows(self.text + '\n{ "jk2/missing" },')


if __name__ == "__main__":
    unittest.main()
