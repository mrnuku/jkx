#!/usr/bin/env python3
# Copyright (C) 2026 JKX
"""Package the explicit project-owned JKX content list as a native PK4."""

from __future__ import annotations

import argparse
import hashlib
from pathlib import Path
import re
import time
from zipfile import ZipFile

from openq4_pak import advance_mtime_ns, create_game_pk4, validate_pk4_arcname


def verify_documents(pack: ZipFile, source: Path) -> int:
    """Compare by VFS path, not document ID. Touch and desktop may share an ID."""
    seen = set()
    actual = set()
    for info in pack.infolist():
        name = validate_pk4_arcname(info.filename, str(pack.filename), seen)
        if name.lower().endswith((".rui", ".gui")):
            actual.add(name)
    expected = {p.relative_to(source).as_posix() for ext in ("*.rui", "*.gui") for p in (source / "guis").rglob(ext)}
    if expected != actual:
        raise ValueError(f"{pack.filename}: missing UI {sorted(expected - actual)}, unexpected UI {sorted(actual - expected)}")
    for name in sorted(expected):
        with pack.open(name) as packed, (source / name).open("rb") as original:
            if hashlib.file_digest(packed, "sha256").digest() != hashlib.file_digest(original, "sha256").digest():
                raise ValueError(f"{pack.filename}: stale UI {name}")
    return len(expected)


def verify_project_pack(path: Path, source: Path) -> int:
    """Catch installer inputs containing converted artwork or duplicate authored declarations."""
    media = {"scripts/common/icarus.script", "scripts/common/icarus_events.script",
             "textures/effects/saber_filament.tga", "fonts/OFL.txt",
             *(f"fonts/{language}/lowpixel.ttf" for language in ("chinese", "japanese", "korean"))}
    declarations = {}
    with ZipFile(path) as pack:
        count = verify_documents(pack, source)
        for name in pack.namelist():
            relative = Path(name)
            if name not in media and relative.suffix not in {".gui", ".rui", ".lang", ".cfg", ".def", ".mtr",
                                                            ".skin", ".fs", ".vs", ".af", ".fx", ".sndshd"}:
                raise ValueError(f"{path}: unexpected project member {name}")
            # Authored JKX declaration headers start at column zero. Only
            # inspect these text banks, never converted retail declarations.
            if relative.suffix in {".mtr", ".sndshd", ".def"}:
                default = {".mtr": "material", ".sndshd": "sound", ".def": "entitydef"}[relative.suffix]
                for kind, token in re.findall(r'^(?:(entityDef|model|table|material|sound)\s+)?([^\s{}]+)\s*\{',
                                              pack.read(name).decode("utf-8"), re.I | re.M):
                    key = (kind.lower() or default, token.strip('"').lower())
                    if key in declarations:
                        raise ValueError(f"{path}: duplicate {key} in {declarations[key]} and {name}")
                    declarations[key] = name
            if relative.suffix not in {".rui", ".gui"}:
                original = source / name
                if original.is_symlink() or not original.is_file() or pack.read(name) != original.read_bytes():
                    raise ValueError(f"{path}: unexpected project member {name}")
        missing = media.difference(pack.namelist())
        if missing:
            raise ValueError(f"{path}: missing project media {sorted(missing)}")
    return count


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-dir", required=True, type=Path)
    parser.add_argument("--out", required=True, type=Path)
    parser.add_argument("--member", required=True, action="append")
    args = parser.parse_args()
    started = time.time_ns()
    seen = set()
    try:
        members = [validate_pk4_arcname(member, "jkx.pk4", seen) for member in args.member]
        for member in members:
            source = args.source_dir / member
            if not source.is_file() or source.is_symlink():
                raise RuntimeError(f"Missing or invalid JKX pack input: {source}")
        result = create_game_pk4(
            args.source_dir, args.out, pak_name="jkx.pk4", required_files=set(members),
            content_filters=["*", *(f"!{member}" for member in members)],
        )
        if result.missing_required or result.added_files != len(members):
            raise RuntimeError(f"Incomplete JKX pack: {result.missing_required}")
        advance_mtime_ns(args.out, started)
    except (OSError, RuntimeError, ValueError) as error:
        parser.exit(2, f"{parser.prog}: {error}\n")
    print(f"built jkx.pk4: md5={result.md5_hex} files={result.added_files}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
