# Copyright (C) 2026 JKX
"""Check JKX release identity without creating release tags in the checkout."""

import json
import os
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
import jkx_version as jkx
import openq4_version as engine


class VersionTest(unittest.TestCase):
    def test_windows_branding(self):
        for version, revision in (("2026.01.08.3", 3), ("2026.01.08-dev+abcd1234.dirty", 0)):
            with patch.object(jkx, "resolve", return_value=(version, "2026-01-08")):
                header = jkx.application_header(ROOT)
            self.assertIn(f'#define JKX_VERSION_STRING "{version}"', header)
            self.assertIn(f"#define JKX_VERSION_FIELDS 2026, 1, 8, {revision}", header)

    def version(self, tags="", dirty=""):
        def git(root, command, *args):
            return {"rev-parse": "abc12345", "status": dirty, "tag": tags}[command]

        with patch.object(jkx, "run_git", git), patch.object(jkx, "detect_version_date", return_value="2026-12-09"):
            return jkx.resolve(ROOT)

    def test_untagged_and_engine_tags(self):
        self.assertEqual(self.version("v0.15.0\njkx-other"), ("2026.12.09-dev+abc12345", "2026-12-09"))
        with patch.object(engine, "run_git", return_value="v0.15.0\njkx-2026.12.10"):
            self.assertEqual(engine.find_latest_release_tag_version(ROOT), "0.15.0")

    def test_release_and_numeric_hotfix_order(self):
        self.assertEqual(self.version("jkx-2026.12.10"), ("2026.12.10", "2026-12-10"))
        tags = "jkx-2026.12.10.10\njkx-2026.12.10.2\njkx-2026.12.10"
        self.assertEqual(self.version(tags), ("2026.12.10.10", "2026-12-10"))

    def test_modified_release_is_development(self):
        self.assertEqual(self.version("jkx-2026.12.10", " M a")[0], "2026.12.09-dev+abc12345.dirty")

    def test_no_git(self):
        with patch.dict(os.environ, {"SOURCE_DATE_EPOCH": "946684800"}), \
                patch.object(jkx, "run_git", return_value=""), patch.object(engine, "run_git", return_value=""):
            self.assertEqual(jkx.resolve(ROOT), ("2000.01.01-dev+source", "2000-01-01"))

    def test_manifest_and_archive(self):
        scratch = ROOT / ".tmp"
        scratch.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=scratch) as tmp:
            manifest = Path(tmp) / "mod.json"
            args = ["jkx_version.py", "--template", str(ROOT / "content/jkx/mod.json.in"),
                    "--output", str(manifest), "--engine", "0.16.0"]
            with patch.object(sys, "argv", args), patch.object(jkx, "resolve", return_value=("2026.12.10.1", "2026-12-10")):
                jkx.main()
                stamp = manifest.stat().st_mtime_ns
                jkx.main()
                self.assertEqual(stamp, manifest.stat().st_mtime_ns)
            data = json.loads(manifest.read_text(encoding="utf-8"))
            self.assertEqual(data["requiredopenQ4Version"], "0.16.0")
            self.assertEqual(jkx.archive_name(manifest), "jkx-2026.12.10.1-windows-x64.zip")
            data["version"] = "0.15.0"
            manifest.write_text(json.dumps(data), encoding="utf-8")
            with self.assertRaises(ValueError):
                jkx.archive_name(manifest)


if __name__ == "__main__":
    unittest.main()
