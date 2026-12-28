# Copyright (C) 2026 JKX
"""Verify packaged JKX pages and stock fallback without launching or extracting a runtime."""
import argparse
import hashlib
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / "content/jkx"
sys.path.insert(0, str(ROOT / "tools/build"))
from build_jkx_pack import verify_documents, verify_project_pack
from openq4_pak import OPENQ4_CONTENT_PACKS


def identical(first, second):
    with first.open("rb") as a, second.open("rb") as b:
        if hashlib.file_digest(a, "sha256").digest() != hashlib.file_digest(b, "sha256").digest():
            raise ValueError(f"{first} differs from {second}")


def rebuild(reference):
    """Replay the native build target's explicit member set, without touching its output."""
    scratch = ROOT / ".tmp"
    scratch.mkdir(exist_ok=True)
    with TemporaryDirectory(dir=scratch) as temporary:
        output = Path(temporary) / "jkx.pk4"
        command = [sys.executable, str(ROOT / "tools/build/build_jkx_pack.py"),
                   "--source-dir", str(SOURCE), "--out", str(output)]
        with ZipFile(reference) as pack:
            for name in pack.namelist():
                command.extend(["--member", name])
        subprocess.run(command, check=True)
        identical(reference, output)
        for member, data, error in (
            ("GUIS/menu/CONNECT.rui", b"duplicate", "duplicate archive path"),
            ("guis/menu/title.rui", b"stock", "unexpected UI"),
            ("textures/jk3/menu/test.tga", b"art", "unexpected project member"),
            ("def/test.def", b"entityDef Test {}\nentityDef TEST {}", "duplicate"),
        ):
            if member.endswith(".def"):
                # Alter a real member, so the declaration check runs after path validation.
                with ZipFile(reference) as original, ZipFile(output, "w") as stale:
                    target = next(path for path in original.namelist() if path.endswith(".def"))
                    for path in original.namelist():
                        stale.writestr(path, data if path == target else original.read(path))
            else:
                shutil.copyfile(reference, output)
                with ZipFile(output, "a") as stale:
                    stale.writestr(member, data)
            try:
                verify_project_pack(output, SOURCE)
            except (RuntimeError, ValueError) as problem:
                if error not in str(problem):
                    raise
            else:
                raise AssertionError(f"Accepted invalid pack with {member}")
        subprocess.run(command, check=True)
        identical(reference, output)
        subprocess.run(command, check=True)
        identical(reference, output)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, help="check the built archive and direct-run copy")
    parser.add_argument("--stage", type=Path, help="check installed copies and all stock fallback paths")
    parser.add_argument("--rebuild", action="store_true", help="compare clean, stale and unchanged temporary PK4s")
    args = parser.parse_args()
    if not args.build_dir and not args.stage:
        parser.error("Choose --build-dir and/or --stage")
    if args.build_dir:
        reference = args.build_dir / "content/jkx/jkx.pk4"
        identical(reference, args.build_dir / "jkx/jkx.pk4")
    if args.stage:
        staged = args.stage / "jkx/jkx.pk4"
        if args.build_dir:
            identical(reference, staged)
        reference = staged
        total = 0
        for spec in OPENQ4_CONTENT_PACKS:
            if not (spec.client_only and spec.bulk):
                with ZipFile(args.stage / "baseoq4" / spec.name) as stock:
                    total += verify_documents(stock, ROOT / "content/baseoq4" / Path(spec.name).stem)
        print(f"Verified {total} stock UI members")
    print(f"Verified {verify_project_pack(reference, SOURCE)} JKX UI members")
    if args.rebuild:
        rebuild(reference)


if __name__ == "__main__":
    main()
