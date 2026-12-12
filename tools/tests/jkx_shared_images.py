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
    fixture = "textures/kejim/basepanel02.jpg"
    expected = next(h for name, h, kind, size in manifest() if name == fixture)
    shared = canonical(fixture)
    installed = RUNTIME / "jkx" / shared
    if sha256(installed.read_bytes()).hexdigest() != expected:
        raise ValueError(installed)
    for title in ("jk2", "jk3"):
        stem = "shared_image_fixture"
        label = "shared-image-" + title
        game = PROFILE / "jkx"
        material = game / "materials" / title / (stem + ".mtr")
        sources = [game / "source" / title / (stem + ext) for ext in (".image", ".shader")]
        if any(p.exists() for p in (material, *sources, game / shared)):
            raise FileExistsError("Prior fixture or shared image in the writable profile")
        (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
        try:
            log = native_run(RUNTIME / "openQ4-client_x64.exe", RUNTIME, args.q4.resolve(),
                             PROFILE, ROOT / ".tmp/jkx/runtime-cache", label,
                             ["+jkxQ3Convert", "--title", title, "material", str(getattr(args, title)),
                              "-", fixture[:-4], stem], 120, visible=True)
            if "native material parse verified" not in log or shared not in material.read_text():
                raise RuntimeError(label)
            if (game / shared).exists() or sha256(installed.read_bytes()).hexdigest() != expected:
                raise RuntimeError("Shared image duplicated or replaced")
            print(title, shared, expected)
        finally:
            for path in (material, *sources):
                path.unlink(missing_ok=True)


if __name__ == "__main__":
    main()
