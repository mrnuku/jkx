# Copyright (C) 2026 JKX
"""Build the offline JKX ncnn archive from locally supplied PBRify files."""

import argparse
import hashlib
import json
import shutil
import sys
import tempfile
import zipfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
TARGET = ROOT / ".tmp" / "jkx_upscale.pk4"


def verify(stream, expected, name):
    actual = hashlib.file_digest(stream, "sha256").hexdigest()
    if actual != expected:
        raise ValueError(f"{name} SHA-256 mismatch, got {actual}, expected {expected}")


def entry(name):
    info = zipfile.ZipInfo("upscale/" + name)
    info.create_system = 3
    info.external_attr = 0o100644 << 16
    return info


def build(args, work):
    from graph import export

    manifest = (HERE / "models.json").read_bytes().replace(b"\r\n", b"\n")
    notice = (ROOT / "LICENSES/jkx-upscale.txt").read_bytes().replace(b"\r\n", b"\n")
    models = json.loads(manifest)
    archive = work / TARGET.name
    with zipfile.ZipFile(archive, "w") as package:
        package.writestr(entry("manifest.json"), manifest)
        package.writestr(entry("LICENSE.txt"), notice)
        for name, model in models.items():
            source = args.weights / model["source"]
            with source.open("rb") as stream:
                verify(stream, model["sha256"], source)
            dest = work / name
            dest.mkdir()
            export(name, source, dest)
            for file in ("model.param", "model.bin"):
                with (
                    (dest / file).open("rb") as stream,
                    package.open(entry(f"{name}/{file}"), "w") as output,
                ):
                    shutil.copyfileobj(stream, output)
    with zipfile.ZipFile(archive) as package:
        for name, model in models.items():
            for file in ("model.param", "model.bin"):
                path = f"upscale/{name}/{file}"
                with package.open(path) as stream:
                    verify(stream, model[file], path)
    archive.replace(TARGET)
    with TARGET.open("rb") as stream:
        print(TARGET, hashlib.file_digest(stream, "sha256").hexdigest())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--weights", type=Path, required=True, help="Directory containing all five pinned PBRify checkpoints"
    )
    args = parser.parse_args()
    if sys.platform == "win32":
        from guard import limit_memory

        report = limit_memory()
    TARGET.parent.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=TARGET.parent) as temp:
        build(args, Path(temp))
    if sys.platform == "win32":
        report()


if __name__ == "__main__":
    main()
