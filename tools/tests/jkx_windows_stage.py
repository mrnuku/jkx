"""Verify Windows application staging without launching or copying a runtime."""

from pathlib import Path
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from stage_jkx_windows import stage


class StageTest(unittest.TestCase):
    def test_publish_and_refresh(self):
        scratch = ROOT / ".tmp"
        scratch.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=scratch) as work:
            root = Path(work)
            dest = root / "stage"
            inputs = [root / name for name in ("client", "ded", "icon")]
            outputs = [dest / name for name in ("jkx.exe", "jkx-ded.exe", "jkx.ico")]
            for path in inputs:
                path.write_bytes(path.name.encode())
            stage(dest, *inputs)
            stamps = [path.stat().st_mtime_ns for path in outputs]
            stage(dest, *inputs)
            self.assertEqual(stamps, [path.stat().st_mtime_ns for path in outputs])
            inputs[0].write_bytes(b"updated")
            stage(dest, *inputs)
            self.assertEqual([p.read_bytes() for p in outputs], [b"updated", b"ded", b"icon"])
            inputs[0].write_bytes(b"next")
            inputs[1].unlink()
            with self.assertRaises(FileNotFoundError):
                stage(dest, *inputs)
            self.assertEqual(outputs[0].read_bytes(), b"updated")


if __name__ == "__main__":
    unittest.main()
