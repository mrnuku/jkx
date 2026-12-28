# Copyright (C) 2026 JKX
"""Exercise the staged native sound exporter with short Raven-style waveform fixtures."""

import argparse
import os
from pathlib import Path
import struct
import sys
import tempfile
import zipfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run


def sample(bits, data, tail=b"", declared=None):
    width = bits // 8
    payload = data + bytes(len(data) % 2) + tail
    return struct.pack("<4sI8sIHHIIHH4sI", b"RIFF", 36 + len(payload), b"WAVEfmt ", 16,
                       1, 1, 11025, 11025 * width, width, bits, b"data", len(data) if declared is None else declared) + payload


def check(q4):
    # The original roll sample has an odd data count, a pad byte and trailing metadata.
    tail = b"JUNK\x04\x00\x00\x00ABCD"
    expanded = sample(16, struct.pack("<hhh", -32768, 0, 32512))
    unchanged = sample(16, struct.pack("<hh", -5, 42), tail)
    cases = {"roll": (sample(8, bytes((0, 128, 255)), tail), expanded),
             "keep": (unchanged, unchanged), "short": (sample(8, b"AB", declared=3), None)}
    commands = []
    outputs = {}
    label = "wave-export"
    with tempfile.TemporaryDirectory(dir=ROOT / ".tmp/jkx") as folder:
        with zipfile.ZipFile(Path(folder) / "assets0.pk3", "w") as archive:
            for name, (source, expected) in cases.items():
                member = f"sound/{name}.wav"
                archive.writestr(member, source)
                for title in ("jk2", "jk3"):
                    stem = f"wave_test_{name}"
                    path = PROFILE / f"jkx/sound/{title}/{stem}.wav"
                    if path.resolve() != path or path.exists() or Path(str(path) + ".pending").exists():
                        raise FileExistsError(path)
                    outputs[path] = expected
                    commands.extend(("+jkxQ3Convert", "--title", title, "--namespace", title,
                                     "sound", folder, member, stem))
        (PROFILE / f"{label}-process.log").unlink(missing_ok=True)
        exe = "jkx.exe" if os.name == "nt" else "openQ4-client_x64"
        try:
            log = native_run(RUNTIME / exe, RUNTIME, q4.resolve(strict=True), PROFILE,
                             ROOT / ".tmp/jkx/runtime-cache", label, commands, 120)
            for path, expected in outputs.items():
                actual = path.read_bytes() if path.is_file() else None
                if actual != expected or Path(str(path) + ".pending").exists():
                    raise AssertionError(path)
            if log.count("sound export failed for 'sound/short.wav'") < 2:
                raise AssertionError("Missing rejection of truncated samples")
        finally:
            for path in outputs:
                path.unlink(missing_ok=True)
                Path(str(path) + ".pending").unlink(missing_ok=True)
    print("JK2 and JK3 WAV expansion, metadata preservation and truncation checks passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    check(parser.parse_args().q4)
