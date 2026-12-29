# Copyright (C) 2026 JKX
"""Exercise pointfile reporting against synthetic native scenes."""
import json
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import jkx_leak_report as report
from jkx_leak_trace_test import box


class LeakReportTest(unittest.TestCase):
    def test_empty_report_requires_staged_titles(self):
        scratch = report.INSTALL.parent / ".tmp"
        scratch.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=scratch) as root:
            install = Path(root) / "install"
            document = Path(root) / "survey.md"
            original = f"{report.START}\nold\n{report.END}\n"
            document.write_text(original)
            for title in ("jk2", "jk3"):
                with self.assertRaisesRegex(ValueError, "Missing staged maps"):
                    report.generate(install, document=document)
                self.assertEqual(document.read_text(), original)
                folder = install / "jkx/maps" / title
                folder.mkdir(parents=True)
                (folder / "test.map").write_text("Version 2\n")
            text, errors = report.generate(install, document=document)
            self.assertEqual(errors, 0)
            self.assertIn("No staged pointfiles", text)
            self.assertIn("No staged pointfiles", document.read_text())

    def test_summary_and_expanded_reports(self):
        scratch = report.INSTALL.parent / ".tmp"
        scratch.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=scratch) as root:
            install = Path(root)
            maps = install / "jkx/maps"
            for title in ("jk2", "jk3"):
                (maps / title).mkdir(parents=True)

            def put(stem, body):
                (maps / stem).with_suffix(".lin").write_text("0 -3 0\n0 3 0\n")
                if body:
                    (maps / stem).with_suffix(".map").write_text(
                        'Version 3\n{\n"classname" "worldspawn"\n' + body + '}\n')

            put("jk2/test", box(7, -1, 1, 1, 2) + box(42, -1, 1, -2, -1))
            put("jk3/test", box(8, -2, -0.5) + box(2, 0.25, 2))
            put("jk3/far", box(9, 20, 22))
            put("jk3/missing", None)
            document = install / "survey.md"
            original = f"Before\n{report.START}\nold\n{report.END}\nAfter\n"
            document.write_text(original)
            text, errors = report.generate(install, document=document)
            self.assertEqual(errors, 1)
            self.assertEqual(document.read_text(), original)
            self.assertIn("entry 0 source brush 42, primitive 1, side 2, line 22, `test`", text)
            self.assertIn("Unresolved. Opposing faces 0.75000", text)
            self.assertIn("Unresolved. Nearest face 20.00000", text)
            self.assertIn("jk3/missing", text)
            results = install / "map-survey/leaks"
            self.assertEqual((results / "README.md").read_text(encoding="utf-8"), text)
            self.assertEqual(len(list(results.rglob("*.json"))), 4)
            data = json.loads((results / "jk2/test.json").read_text())
            self.assertEqual([x["source"] for x in data["crossings"]], ["source brush 42", "source brush 7"])
            self.assertEqual(len(data["brushSides"]["1"]), 6)
            self.assertEqual(report.generate(install), (text, errors))
            put("jk3/missing", box(10, -1, 1))
            self.assertEqual(report.generate(install, document=document)[1], 0)
            updated = document.read_text()
            self.assertTrue(updated.startswith(f"Before\n{report.START}\n"))
            self.assertTrue(updated.endswith(f"{report.END}\nAfter\n"))
            self.assertIn("| `jk2/test` | 2 interior crossings.", updated)
            self.assertNotIn(".json", updated)
            self.assertEqual(report.generate(install, document=document)[1], 0)
            self.assertEqual(document.read_text(), updated)
            with self.assertRaises(ValueError):
                report.update_document(document, [])


if __name__ == "__main__":
    unittest.main()
