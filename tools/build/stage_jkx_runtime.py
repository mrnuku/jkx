#!/usr/bin/env python3
# Copyright (C) 2026 JKX
"""Stage the native JKX direct-run module and runtime data incrementally."""

from __future__ import annotations

import argparse
import json
from pathlib import Path
import stat
from zipfile import ZipFile

from stage_direct_run_game_module import atomic_copy_if_changed, atomic_write_text


def file_identity(path: Path) -> list[int] | None:
    try:
        info = path.stat()
    except FileNotFoundError:
        return None
    if not stat.S_ISREG(info.st_mode):
        raise ValueError(f"Expected a regular runtime file: {path}")
    return [info.st_dev, info.st_ino, info.st_size, info.st_mtime_ns, info.st_ctime_ns]


def read_receipt(path: Path) -> dict:
    try:
        with path.open("rb") as stream:
            raw = stream.read(128 * 1024 + 1)
        if len(raw) <= 128 * 1024:
            data = json.loads(raw)
            if isinstance(data, dict):
                return data
    except (FileNotFoundError, ValueError):
        pass
    return {}


def stage(root: Path, stamp: Path, entries: list[tuple[str, str]]) -> list[str]:
    root = root.resolve()
    previous = read_receipt(stamp)
    if previous.get("schema") == 1 and previous.get("root") == str(root):
        old_files = previous.get("files")
    else:
        old_files = None
    if not isinstance(old_files, dict):
        old_files = {}

    inputs = {}
    for source_name, relative_name in entries:
        relative = Path(relative_name)
        if relative.is_absolute() or relative.anchor or ".." in relative.parts or not relative.parts:
            raise ValueError(f"Expected a relative runtime path: {relative_name}")
        source = Path(source_name).resolve(strict=True)
        destination = root / relative
        if destination.resolve() != destination or source == destination or destination in inputs:
            raise ValueError(f"Invalid or duplicate runtime destination: {destination}")
        source_id = file_identity(source)
        if source_id is None:
            raise ValueError(f"Missing runtime input: {source}")
        inputs[destination] = (source, source_id)

    files = {}
    changed = []
    for destination, (source, source_id) in inputs.items():
        name = destination.relative_to(root).as_posix()
        destination_id = file_identity(destination)
        record = [str(source), source_id, destination_id]
        if destination_id is None or record != old_files.get(name):
            if atomic_copy_if_changed(source, destination):
                changed.append(name)
            if file_identity(source) != source_id:
                raise RuntimeError(f"Runtime input changed during staging: {source}")
            record[2] = file_identity(destination)
            if record[2] is None:
                raise RuntimeError(f"Runtime output disappeared during staging: {destination}")
        files[name] = record

    # Loose files from a previous build would otherwise shadow the pack.
    # Retire only members the old receipt identifies as untouched outputs.
    retired = old_files.keys() - files.keys()
    if retired and "jkx.pk4" in files:
        with ZipFile(root / "jkx.pk4") as archive:
            for name in sorted(retired.intersection(archive.namelist())):
                path = root / name
                record = old_files[name]
                if (path.is_relative_to(root) and path.resolve() == path and isinstance(record, list)
                        and len(record) == 3 and record[2] is not None and file_identity(path) == record[2]):
                    path.unlink()

    receipt = {"schema": 1, "root": str(root), "files": files}
    if receipt != previous:
        atomic_write_text(stamp, json.dumps(receipt, indent=2) + "\n")
    return changed


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--runtime-root", type=Path, required=True)
    parser.add_argument("--stamp", type=Path, required=True)
    parser.add_argument("--entry", nargs=2, action="append", metavar=("SOURCE", "RELATIVE_DEST"), required=True)
    args = parser.parse_args()
    try:
        changed = stage(args.runtime_root, args.stamp, args.entry)
    except (OSError, ValueError, RuntimeError) as error:
        parser.exit(2, f"{parser.prog}: {error}\n")
    for name in changed:
        print(f"JKX direct-run runtime file updated: {name}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
