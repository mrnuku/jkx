#!/usr/bin/env python3
"""Exercise incremental JKX staging without building or launching the game."""

from pathlib import Path
import sys
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch


ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools" / "build"))
import stage_jkx_runtime


class StageRuntimeTest(unittest.TestCase):
    def test_skips_current_files_and_repairs_missing_or_stale_payloads(self):
        scratch = ROOT / ".tmp"
        scratch.mkdir(exist_ok=True)
        with TemporaryDirectory(dir=scratch) as directory:
            workspace = Path(directory)
            runtime = workspace / "jkx"
            stamp = workspace / "stage.stamp"
            module = workspace / "module"
            settings = workspace / "settings"
            module.write_bytes(b"module v1")
            settings.write_bytes(b"settings v1")
            entries = [(str(module), "module"), (str(settings), "def/settings")]

            self.assertEqual(stage_jkx_runtime.stage(runtime, stamp, entries), ["module", "def/settings"])
            current = (runtime / "module").stat()
            stamp_time = stamp.stat().st_mtime_ns
            with patch.object(stage_jkx_runtime, "atomic_copy_if_changed", side_effect=AssertionError):
                self.assertEqual(stage_jkx_runtime.stage(runtime, stamp, entries), [])
            self.assertEqual(stamp.stat().st_mtime_ns, stamp_time)

            settings.write_bytes(b"settings v2 and newer")
            self.assertEqual(stage_jkx_runtime.stage(runtime, stamp, entries), ["def/settings"])
            self.assertEqual((runtime / "module").stat(), current)
            self.assertEqual((runtime / "def/settings").read_bytes(), settings.read_bytes())

            (runtime / "def/settings").write_bytes(b"stale settings")
            (runtime / "module").unlink()
            self.assertEqual(stage_jkx_runtime.stage(runtime, stamp, entries), ["module", "def/settings"])
            self.assertEqual((runtime / "module").read_bytes(), module.read_bytes())
            self.assertEqual((runtime / "def/settings").read_bytes(), settings.read_bytes())

            stamp.write_bytes(b"an old or damaged receipt")
            self.assertEqual(stage_jkx_runtime.stage(runtime, stamp, entries), [])
            self.assertEqual((runtime / "def/settings").read_bytes(), settings.read_bytes())


if __name__ == "__main__":
    unittest.main()
