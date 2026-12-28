# Copyright (C) 2026 JKX
"""Exercise both retail image resolvers against the same staged installation."""
import argparse
from hashlib import sha256
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from convert_yavin import RUNTIME, PROFILE, native_run
from shared_images import manifest, canonical


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("q4", "jk2", "jk3"):
        parser.add_argument("--" + name, type=Path, required=True)
    args = parser.parse_args()
    exercise(args, "textures/kejim/basepanel02.jpg", ("jk2", "jk3"), reuse=True)
    for titles in (("jk2", "jk3"), ("jk3", "jk2")):
        exercise(args, "textures/kejim/metalpanel1b.jpg", titles, reuse=False)


def exercise(args, fixture, titles, reuse):
    expected = next(h for name, h, kind, size in manifest() if name == fixture)
    shared = canonical(fixture)
    installed = RUNTIME / "jkx" / shared
    writable = PROFILE / "jkx" / shared
    if writable.exists() or writable.is_symlink() or installed.exists() != reuse:
        raise FileExistsError(f"Unexpected initial fixture state for {fixture}")
    target = installed if reuse else writable
    try:
        for index, title in enumerate(titles):
            stem = "shared_image_fixture"
            label = "shared-image-" + title + "-" + str(index)
            game = PROFILE / "jkx"
            material = game / "materials" / title / (stem + ".mtr")
            sources = [game / "source" / title / (stem + ext) for ext in (".image", ".shader")]
            if any(p.exists() for p in (material, *sources)):
                raise FileExistsError("Prior fixture or shared image in the writable profile")
            (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
            try:
                log = native_run(RUNTIME / "jkx.exe", RUNTIME, args.q4.resolve(),
                                 PROFILE, ROOT / ".tmp/jkx/runtime-cache", label,
                                 ["+jkxQ3Convert", "--title", title, "material", str(getattr(args, title)),
                                  "-", fixture[:-4], stem], 120, visible=True)
                if "native material parse verified" not in log or shared not in material.read_text():
                    raise RuntimeError(label)
                if (reuse and (game / shared).exists()) or sha256(target.read_bytes()).hexdigest() != expected:
                    raise RuntimeError("Shared image duplicated or replaced")
                print(title, shared, expected)
            finally:
                for path in (material, *sources):
                    path.unlink(missing_ok=True)
    finally:
        if not reuse and writable.is_file() and sha256(writable.read_bytes()).hexdigest() == expected:
            writable.unlink()


if __name__ == "__main__":
    main()
