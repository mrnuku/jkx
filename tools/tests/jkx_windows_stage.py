# Copyright (C) 2026 JKX
"""Verify Windows application staging without launching or copying a runtime."""

from pathlib import Path
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from stage_jkx_windows import stage
from stage_fast_install import ROOT_RUNTIME_PATTERNS, copy_matches, stage_jkx_entry_points


class StageTest(unittest.TestCase):
    def test_fast_install_uses_configured_names(self):
        scratch = ROOT / ".tmp"
        scratch.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=scratch) as work:
            root = Path(work)
            build = root / "build"
            dest = root / "stage"
            (build / "meson-info").mkdir(parents=True)
            (root / "assets/icons").mkdir(parents=True)
            (root / "assets/icons/jkx.ico").write_bytes(b"icon")
            for role in ("client", "ded", "updater"):
                (build / f"openQ4-{role}_x64.exe").write_bytes(role.encode())
            config = build / "meson-info/intro-buildoptions.json"
            config.write_text('[{"name":"build_jkx_mod","value":false}]', encoding="utf-8")
            self.assertEqual(stage_jkx_entry_points(root, build, dest), ())
            config.write_text('[{"name":"build_jkx_mod","value":true}]', encoding="utf-8")
            excluded = stage_jkx_entry_points(root, build, dest)
            copy_matches(build, dest, ROOT_RUNTIME_PATTERNS, excluded)
            rules = {p.relative_to(ROOT / "content") for p in (ROOT / "content/jkx/maprules").rglob("*.rules")}
            expected = rules | {Path("jkx.exe"), Path("jkx-ded.exe"), Path("jkx.ico")}
            self.assertEqual({p.relative_to(dest) for p in dest.rglob("*") if p.is_file()}, expected)

    def test_stage_matching_engine_content(self):
        with tempfile.TemporaryDirectory(dir=ROOT / ".tmp") as work:
            root = Path(work)
            dest = root / "stage"
            inputs = [root / name for name in ("client", "ded", "icon")]
            runtime = (root / "pak0.pk4", root / "pak3.pk4", root / "renderer-vk_x64.dll",
                       root / "game_x64.dll", root / "jkx.pk4", root / "mod.json")
            for path in inputs + list(runtime):
                path.write_bytes(path.name.encode())
            stage(dest, *inputs, runtime)
            for path in runtime:
                if path.name in ("game_x64.dll", "jkx.pk4", "mod.json"):
                    out = dest / "jkx"
                else:
                    out = dest / "baseoq4" if path.suffix == ".pk4" else dest
                self.assertEqual((out / path.name).read_bytes(), path.read_bytes())
            runtime[3].write_bytes(b"new module")
            stage(dest, *inputs, runtime)
            self.assertEqual((dest / "jkx/game_x64.dll").read_bytes(), b"new module")
            inputs[0].write_bytes(b"new")
            runtime[1].unlink()
            with self.assertRaises(FileNotFoundError):
                stage(dest, *inputs, runtime)
            self.assertEqual((dest / "jkx.exe").read_bytes(), b"client")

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
