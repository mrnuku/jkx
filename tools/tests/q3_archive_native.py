#!/usr/bin/env python3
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

    def test_duplicates_and_directory_entries(self):
        self.write_zip([("textures/", b""), ("Textures/Lamp.TGA", b"first"),
                        ("textures/lamp.tga", b"last"), ("textures/empty.tga", b"")])
        result = self.inspect("textures/lamp.tga")
        self.assertEqual(result["duplicates"], 1)
        self.assertEqual(result["entries"], 3)
        self.assertEqual(result["selectedOrdinal"], 2)
        self.assertEqual(result["sha256"], hashlib.sha256(b"last").hexdigest())
        self.assertEqual(self.inspect("textures/empty.tga")["sha256"], hashlib.sha256(b"").hexdigest())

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
