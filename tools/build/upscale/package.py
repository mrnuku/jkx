"""Build the offline JKX ncnn archive from locally supplied PBRify files."""

import argparse
import hashlib
import json
import shutil
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
TARGET = ROOT / ".tmp" / "jkxUpscale.pk4"


def verify(stream, expected, name):
    actual = hashlib.file_digest(stream, "sha256").hexdigest()
    if actual != expected:
        raise ValueError(f"{name} SHA-256 mismatch, got {actual}, expected {expected}")


def convert(source, dest, pnnx):
    if source.suffix == ".onnx":
        shutil.copyfile(source, dest / "model.onnx")
        subprocess.run(
            [
                pnnx,
                "model.onnx",
                "inputshape=[1,3,96,96]",
                "inputshape2=[1,3,152,152]",
                "fp16=0",
            ],
            cwd=dest,
            check=True,
        )
        for suffix in ("param", "bin"):
            (dest / f"model.ncnn.{suffix}").rename(dest / f"model.{suffix}")
        param = dest / "model.param"
        param.write_text(param.read_text(), newline="\n")
    else:
        from graph import export

        export(source, dest)


def entry(name):
    info = zipfile.ZipInfo("upscale/" + name)
    info.create_system = 3
    info.external_attr = 0o100644 << 16
    return info


def build(args, work):
    manifest = (HERE / "models.json").read_bytes().replace(b"\r\n", b"\n")
    notice = (ROOT / "LICENSES/jkx-upscale.txt").read_bytes().replace(b"\r\n", b"\n")
    models = json.loads(manifest)
    archive = work / TARGET.name
    with zipfile.ZipFile(archive, "w") as package:
        package.writestr(entry("manifest.json"), manifest)
        package.writestr(entry("LICENSE.txt"), notice)
        for name, model in models.items():
            filename = model["source"]
            source = (
                args.onnx if filename.endswith(".onnx") else args.weights
            ) / filename
            with source.open("rb") as stream:
                verify(stream, model["sha256"], source)
            dest = work / name
            dest.mkdir()
            convert(source, dest, args.pnnx.resolve())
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
        "--onnx", type=Path, required=True, help="Luminous Setup/models directory"
    )
    parser.add_argument(
        "--weights", type=Path, required=True, help="V3 and V4 weights directory"
    )
    parser.add_argument(
        "--pnnx", type=Path, required=True, help="pnnx executable (20261020)"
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
