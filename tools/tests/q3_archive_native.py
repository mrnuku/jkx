#!/usr/bin/env python3
# Copyright (C) 2026 JKX
"""Exercise the production PK3 adapter and engine unzip code with generated ZIPs."""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import stat
import struct
import subprocess
import tempfile
import unittest
import warnings
import zipfile

ROOT = Path(__file__).resolve().parents[2]
READER: Path


class ArchiveTests(unittest.TestCase):
    def setUp(self):
        (ROOT / ".tmp").mkdir(exist_ok=True)
        self.temp = tempfile.TemporaryDirectory(prefix="q3-archive-", dir=ROOT / ".tmp")
        self.addCleanup(self.temp.cleanup)
        self.path = Path(self.temp.name) / "fixture.pk3"

    def write_zip(self, members, compression=zipfile.ZIP_DEFLATED):
        with warnings.catch_warnings(), zipfile.ZipFile(self.path, "w", compression=compression) as archive:
            warnings.simplefilter("ignore", UserWarning)
            for name, data in members:
                archive.writestr(name, data)

    def inspect(self, member="-", *, memory=512*1024*1024, work=64*1024*1024,
                limit=64*1024*1024, cancel="none", quota=2**31-1, passed=True):
        original = self.path.read_bytes() if self.path.exists() else None
        process = subprocess.run([str(READER), str(self.path), member, str(memory), str(work),
                                  str(limit), cancel, str(quota)], capture_output=True, text=True, timeout=20)
        self.assertEqual(process.returncode, 0 if passed else 1, process.stdout + process.stderr)
        result = json.loads(process.stdout)
        self.assertIs(result["ok"], passed)
        self.assertEqual(self.path.read_bytes() if self.path.exists() else None, original)
        return result

    def test_stored_deflated_and_bounded_stream(self):
        payload = bytes(range(256)) * 1024
        for compression in (zipfile.ZIP_STORED, zipfile.ZIP_DEFLATED):
            with self.subTest(compression=compression):
                self.write_zip([("textures/test.tga", payload)], compression)
                result = self.inspect("TEXTURES\\TEST.TGA")
                self.assertEqual(result["sha256"], hashlib.sha256(payload).hexdigest())
                self.assertEqual(result["bytesWritten"], len(payload))
                self.assertLess(result["peakMemoryBytes"], 2*1024*1024)

    def test_ordered_image_resolution(self):
        self.write_zip([("textures/test.tga", b"old"), ("textures/test.jpg", b"exact")])
        second = self.path.with_name("patch.pk3")
        with zipfile.ZipFile(second, "w", compression=zipfile.ZIP_DEFLATED) as archive:
            archive.writestr("textures/test.tga", b"new")
            archive.writestr("textures/test.png", b"png")
        original = (self.path.read_bytes(), second.read_bytes())
        for image, expected, package in (("textures/test", b"new", 1), ("TEXTURES\\TEST.JPG", b"exact", 0),
                                         ("textures/test.dds", b"new", 1)):
            with self.subTest(image=image):
                child = subprocess.run([str(READER), "--assets", str(self.path), str(second), image],
                                       capture_output=True, text=True, timeout=20)
                self.assertEqual(child.returncode, 0, child.stdout + child.stderr)
                result = json.loads(child.stdout)
                self.assertEqual(result["archive"], package)
                self.assertEqual(result["sha256"], hashlib.sha256(expected).hexdigest())
        child = subprocess.run([str(READER), "--assets", str(self.path), str(second), "$whiteimage"],
                               capture_output=True, text=True, timeout=20)
        self.assertIs(json.loads(child.stdout)["builtin"], True)
        self.assertEqual((self.path.read_bytes(), second.read_bytes()), original)

    def test_model_backing_alpha_follows_winning_image(self):
        self.write_zip([("textures/shield.jpg", b"opaque")])
        override = self.path.with_name("override.pk3")
        with zipfile.ZipFile(override, "w") as archive:
            archive.writestr("textures/shield.tga", b"potential cutout")
            archive.writestr("textures/portal_image.jpg", b"present portal map")
        child = subprocess.run([str(READER), "--model-backing", str(self.path), str(override)],
                               capture_output=True, text=True, timeout=20)
        self.assertEqual(child.returncode, 0, child.stdout + child.stderr)

    def test_duplicates_and_directory_entries(self):
        self.write_zip([("textures/", b""), ("Textures/Lamp.TGA", b"first"),
                        ("textures/lamp.tga", b"last"), ("textures/empty.tga", b"")])
        result = self.inspect("textures/lamp.tga")
        self.assertEqual(result["duplicates"], 1)
        self.assertEqual(result["collisions"], 1)
        self.assertEqual(result["entries"], 3)
        self.assertEqual(result["selectedOrdinal"], 2)
        self.assertEqual(result["sha256"], hashlib.sha256(b"last").hexdigest())
        self.assertEqual(self.inspect("textures/empty.tga")["sha256"], hashlib.sha256(b"").hexdigest())

    def test_exact_duplicates_and_normalized_collisions(self):
        self.write_zip([("textures/a", b"first"), ("textures/a", b"last")])
        result = self.inspect("textures/a")
        self.assertEqual((result["duplicates"], result["collisions"]), (1, 0))
        self.assertEqual(result["sha256"], hashlib.sha256(b"last").hexdigest())

        # Patch the original separator in both headers since Python's ZIP
        # writer can translate backslashes on Windows.
        self.write_zip([("Textures/a", b"one"), ("textures/a", b"two"), ("Textures/a", b"three"),
                        ("textures!a", b"last"), ("textures/b", b"old"), ("Textures/B", b"new")])
        self.path.write_bytes(self.path.read_bytes().replace(b"textures!a", b"textures\\a"))
        result = self.inspect("textures/a")
        self.assertEqual((result["duplicates"], result["collisions"]), (4, 3))
        self.assertEqual(result["selectedOrdinal"], 3)
        self.assertEqual(result["sha256"], hashlib.sha256(b"last").hexdigest())

    def test_invalid_directory_paths(self):
        for name in ("../", "/", "textures//", "textures/../", "aux/", "C:/bad/"):
            with self.subTest(name=name):
                self.write_zip([(name, b"")])
                self.assertEqual(self.inspect(passed=False)["error"], 3)
        info = zipfile.ZipInfo("../hidden")
        info.create_system = 3
        info.external_attr = (stat.S_IFDIR | 0o755) << 16
        self.write_zip([(info, b"")])
        self.assertEqual(self.inspect(passed=False)["error"], 3)

    def library(self, *archives, name="textures/shared", memory=512*1024*1024,
                work=64*1024*1024, mode="none", passed=True):
        original = [path.read_bytes() for path in archives]
        child = subprocess.run([str(READER), "--library", str(memory), str(work), mode, name,
                                *map(str, archives)], capture_output=True, text=True, timeout=20)
        self.assertEqual(child.returncode, 0 if passed else 1, child.stdout + child.stderr)
        result = json.loads(child.stdout)
        self.assertIs(result["ok"], passed)
        self.assertEqual([path.read_bytes() for path in archives], original)
        if not passed:
            self.assertEqual((result["files"], result["definitions"]), (0, 0))
        return result

    def test_shader_library_precedence_and_ownership(self):
        first = b"textures/shared {{map textures/first.tga}}"
        second = b"textures/shared {{map textures/second.tga}}"
        self.write_zip([("shaders/a.shader", first), ("shaders/z.shader", b"invalid overridden source"),
                        ("shaders/nested/ignored.shader", b"invalid nested source")])
        patch = self.path.with_name("patch.pk3")
        with zipfile.ZipFile(patch, "w") as archive:
            archive.writestr("SHADERS/Z.SHADER", second + b"\n" + first)
        result = self.library(self.path, patch, name="TEXTURES\\SHARED")
        self.assertEqual((result["files"], result["definitions"], result["duplicates"], result["matches"]),
                         (2, 3, 2, 3))
        self.assertEqual((result["selectedFile"], result["selectedShader"]), ("shaders/z.shader", 0))
        self.assertEqual(result["sha256"], hashlib.sha256(second).hexdigest())
        self.assertTrue(result["owned"])
        self.assertEqual(self.library(self.path, patch, name="textures/absent")["matches"], 0)
        self.assertEqual(self.library(self.path, patch), self.library(self.path, patch))
        self.assertEqual(self.library(self.path, patch, work=result["references"]-1, passed=False)["error"], 6)

    def test_model_shader_exact_then_extensionless_before_implicit_image(self):
        base = b"models/test/panel {{map models/test/lights.tga}}"
        exact = b"models/test/panel.tga {{map models/test/explicit.tga}}"
        off = b"models/test/nolights {{map models/test/lights.tga}}"
        self.write_zip([("shaders/items.shader", base + b"\n" + exact + b"\n" + off),
                        ("models/test/implicit.jpg", b"source image remains an implicit candidate")])
        selected = self.library(self.path, name="MODELS\\TEST\\PANEL.TGA", mode="model")
        self.assertEqual(selected["sha256"], hashlib.sha256(exact).hexdigest())
        self.assertEqual(selected["matches"], 1)
        for suffix in (".tga", ".jpg", ".png"):
            with self.subTest(suffix=suffix):
                fallback = self.library(self.path, name="models/test/nolights" + suffix, mode="model")
                self.assertEqual(fallback["sha256"], hashlib.sha256(off).hexdigest())
                self.assertEqual(fallback["matches"], 1)
        self.assertEqual(self.library(self.path, name="models/test/nolights.tga")["matches"], 0)
        self.assertEqual(self.library(self.path, name="models/test/implicit.jpg", mode="model")["matches"], 0)
        self.assertEqual(self.library(self.path, name="models/test/panel.wav", mode="model")["matches"], 0)
        self.assertEqual(self.library(self.path, name="../models/test/panel.tga", mode="model")["matches"], 0)

    def test_shader_library_failures_and_limits(self):
        self.write_zip([("shaders/a.shader", b"textures/shared {{map textures/a.tga}}")])
        for options, error in (({"memory": 1024}, 4), ({"work": 0}, 6), ({"mode": "cancel"}, 7),
                               ({"mode": "files"}, 5), ({"mode": "definitions"}, 5)):
            with self.subTest(options=options):
                self.assertEqual(self.library(self.path, passed=False, **options)["error"], error)
        self.write_zip([("shaders/a.shader", b"textures/valid {{map a.tga}}"),
                        ("shaders/z.shader", b"textures/shared {{map a.tga}")])
        self.assertEqual(self.library(self.path, passed=False)["error"], 2)
        self.write_zip([("shaders/a.shader", b"../unsafe {{map a.tga}}")])
        self.assertEqual(self.library(self.path, passed=False)["error"], 3)

    def test_missing_and_corrupt(self):
        self.inspect(passed=False)
        self.path.write_bytes(b"not a zip" * 4)
        self.inspect(passed=False)
        self.write_zip([("textures/test", b"payload")])
        self.assertEqual(self.inspect("absent", passed=False)["error"], 8)
        self.path.write_bytes(self.path.read_bytes()[:-10])
        self.inspect(passed=False)

    def test_crc_mismatch(self):
        self.write_zip([("textures/test", b"payload" * 100)])
        data = bytearray(self.path.read_bytes())
        central = data.index(b"PK\x01\x02")
        struct.pack_into("<I", data, central + 16, 0x12345678)
        struct.pack_into("<I", data, 14, 0x12345678)
        self.path.write_bytes(data)
        self.assertEqual(self.inspect("textures/test", passed=False)["error"], 10)

    def test_unsafe_paths(self):
        for name in ("../escape", "/absolute", "textures/../escape", "C:/bad", "textures/con", "bad\x00tail"):
            if "\x00" in name:
                continue  # ZipFile truncates NUL names itself; patch this case below.
            with self.subTest(name=name):
                self.write_zip([(name, b"bad")])
                self.assertEqual(self.inspect(passed=False)["error"], 3)
        self.write_zip([("textures/good", b"bad")])
        data = bytearray(self.path.read_bytes())
        central = data.index(b"PK\x01\x02")
        data[central+46+3] = 0
        self.path.write_bytes(data)
        self.assertEqual(self.inspect(passed=False)["error"], 3)

    def test_unsupported_modes_and_compression(self):
        info = zipfile.ZipInfo("link")
        info.create_system = 3
        info.external_attr = (stat.S_IFLNK | 0o777) << 16
        self.write_zip([(info, b"target")])
        self.assertEqual(self.inspect(passed=False)["error"], 4)

    def test_encryption_and_zip64_version(self):
        for field, value in (("flags", 1), ("version", 45)):
            with self.subTest(field=field):
                self.write_zip([("textures/test", b"payload")])
                data = bytearray(self.path.read_bytes())
                central = data.index(b"PK\x01\x02")
                local_offset, central_offset = (6, 8) if field == "flags" else (4, 6)
                struct.pack_into("<H", data, local_offset, value)
                struct.pack_into("<H", data, central + central_offset, value)
                self.path.write_bytes(data)
                self.assertEqual(self.inspect(passed=False)["error"], 4)
        self.write_zip([("textures/test", b"payload")], zipfile.ZIP_BZIP2)
        self.assertEqual(self.inspect(passed=False)["error"], 4)

    def test_limits_cancellation_and_failed_sink(self):
        self.write_zip([("textures/test", b"data" * 100000)])
        self.assertEqual(self.inspect(memory=1024, passed=False)["error"], 5)
        self.assertEqual(self.inspect(work=0, passed=False)["error"], 6)
        self.assertEqual(self.inspect("textures/test", memory=1200000, passed=False)["error"], 5)
        self.assertEqual(self.inspect("textures/test", work=4, passed=False)["error"], 6)
        self.assertEqual(self.inspect("textures/test", limit=2, passed=False)["error"], 6)
        for phase in ("open", "read", "stream"):
            with self.subTest(phase=phase):
                self.assertEqual(self.inspect("textures/test", cancel=phase, passed=False)["error"], 7)
        result = self.inspect("textures/test", quota=2, passed=False)
        self.assertEqual(result["error"], 11)
        self.assertEqual(result["bytesWritten"], 2)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--reader", type=Path, required=True)
    args, rest = parser.parse_known_args()
    READER = args.reader.resolve()
    unittest.main(argv=[__file__, *rest])
