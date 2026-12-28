#!/usr/bin/env python3
# Copyright (C) 2026 JKX
"""Refresh naming-only references in owned converted content without rebaking.

Geometry, light values, image/audio payloads and grids are preserved. Writes
replace changed files atomically, so cached hard-linked inputs remain intact.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import tempfile

ROOT = Path(__file__).resolve().parents[2]
TEXT = {".map", ".proc", ".cm", ".md5mesh", ".md5anim", ".def", ".mtr",
        ".sndshd", ".script", ".cfg", ".fx", ".af", ".reticle", ".q3anims",
        ".rml", ".rcss", ".json", ".lipsync"}
TOKEN = re.compile(r"\b[A-Za-z_]\w*\b")
LIMIT = 128 * 1024 * 1024


class Names:
    def __init__(self, manifest: dict):
        self.mapping = {**manifest["runtimeNames"], **manifest["sourceSymbols"],
                        "q3Convert": "jkxQ3Convert"}
        self.classes = {entry["new"] for entry in manifest["classes"].values()}

    def token(self, match: re.Match) -> str:
        value = match[0]
        if value in self.classes:
            return value
        if value in self.mapping:
            return self.mapping[value]
        for prefix in ("q3convert_jkx_", "jkx_"):
            if value.startswith(prefix):
                return value[len(prefix):]
        localization = ("_jkx_captions", "_jkx_objectives", "_jkx_classic")
        if "_jkx_" in value and not value.startswith("str_") and not any(tag in value for tag in localization):
            return value.replace("_jkx_", "_")
        return value

    def text(self, value: str) -> str:
        return TOKEN.sub(self.token, value)


def string_end(data: bytes, offset: int) -> int:
    end = data.index(b"\0", offset) + 1
    end += (end - offset) & 1
    if end > len(data):
        raise ValueError("truncated padded LWO string")
    return end


def rewrite_string(data: bytes, offset: int, names: Names) -> tuple[bytes, int]:
    end = string_end(data, offset)
    value = data[offset:data.index(b"\0", offset)].decode("utf-8")
    encoded = names.text(value).encode("utf-8") + b"\0"
    return encoded + b"\0" * (len(encoded) & 1), end


def rewrite_lwo(data: bytes, names: Names) -> bytes:
    if data[:4] != b"FORM" or data[8:12] != b"LWO2" or struct.unpack(">I", data[4:8])[0] != len(data) - 8:
        raise ValueError("expected complete converter LWO2 FORM")
    result = bytearray(b"LWO2")
    offset = 12
    while offset < len(data):
        if offset + 8 > len(data):
            raise ValueError("truncated LWO chunk header")
        kind = data[offset:offset + 4]
        size = struct.unpack(">I", data[offset + 4:offset + 8])[0]
        end = offset + 8 + size
        if end + (size & 1) > len(data):
            raise ValueError("truncated LWO chunk")
        payload = data[offset + 8:end]
        if kind == b"TAGS":
            parts = []
            position = 0
            while position < len(payload):
                part, position = rewrite_string(payload, position, names)
                parts.append(part)
            payload = b"".join(parts)
        elif kind == b"SURF":
            name, position = rewrite_string(payload, 0, names)
            source, position = rewrite_string(payload, position, names)
            payload = name + source + payload[position:]
        result.extend(kind + struct.pack(">I", len(payload)) + payload)
        result.extend(b"\0" * (len(payload) & 1))
        offset = end + (size & 1)
    return b"FORM" + struct.pack(">I", len(result)) + result


def atomic_write(path: Path, data: bytes) -> None:
    descriptor, temporary = tempfile.mkstemp(prefix=".names-", dir=path.parent)
    try:
        with os.fdopen(descriptor, "wb") as output:
            output.write(data)
        os.replace(temporary, path)
    finally:
        Path(temporary).unlink(missing_ok=True)


def numeric_identity(data: bytes) -> str:
    # Declaration names may contain digits; exclude quoted strings first.
    text = re.sub(rb'"(?:\\.|[^"\\])*"', b'""', data)
    digest = hashlib.sha256()
    for value in re.finditer(rb"(?<![A-Za-z_])[-+]?(?:\d*\.\d+|\d+)(?:[eE][-+]?\d+)?", text):
        digest.update(value[0] + b"\0")
    return digest.hexdigest()


def light_identity(data: bytes) -> str:
    values = []
    keys = {"origin", "light_center", "light_radius", "light_target", "light_right",
            "light_up", "light_start", "light_end", "_color", "light", "rotation",
            "noshadows", "parallel", "ambientLight", "nospecular", "nodiffuse"}
    for block in re.findall(rb"\{[^{}]*\}", data):
        fields = dict(re.findall(rb'"([^"\n]*)"\s*"([^"\n]*)"', block))
        if fields.get(b"classname") == b"light":
            values.append({key: fields[key.encode()].decode() for key in sorted(keys) if key.encode() in fields})
    return hashlib.sha256(json.dumps(values, sort_keys=True).encode()).hexdigest()


def refresh(root: Path, names: Names, *, apply: bool) -> dict:
    root = root.resolve(strict=True)
    if not root.is_relative_to(ROOT) or root.name != "jkx":
        raise ValueError("expected an owned project-local jkx content root")
    files = sorted(path for path in root.rglob("*") if path.is_file())
    destinations = {}
    operations = []
    for source in files:
        if source.is_symlink():
            raise ValueError(f"linked content path: {source}")
        relative = source.relative_to(root).as_posix()
        target = names.text(relative)
        folded = target.casefold()
        if folded in destinations:
            raise ValueError(f"name collision: {relative}, {destinations[folded]} -> {target}")
        destinations[folded] = relative
        operations.append((source, relative, root / target))
    changed = []
    grids = {}
    numerical = {}
    for source, relative, target in operations:
        rewritten = None
        before = after = None
        if source.suffix in TEXT or source.suffix == ".lwo":
            if source.stat().st_size > LIMIT:
                raise ValueError(f"content record exceeds {LIMIT} bytes: {relative}")
            data = source.read_bytes()
            before = hashlib.sha256(data).hexdigest()
            rewritten = rewrite_lwo(data, names) if source.suffix == ".lwo" else names.text(data.decode("utf-8")).encode("utf-8")
            after = hashlib.sha256(rewritten).hexdigest()
            if source.suffix in {".proc", ".cm", ".md5mesh", ".md5anim"}:
                identity = numeric_identity(data)
                if identity != numeric_identity(rewritten):
                    raise ValueError(f"numerical geometry changed: {relative}")
                numerical[relative] = identity
            if source.suffix == ".map":
                identity = light_identity(data)
                if identity != light_identity(rewritten):
                    raise ValueError(f"light values changed: {relative}")
                numerical[relative] = identity
            if rewritten == data:
                rewritten = None
        if source.suffix in {".lightgrid", ".lightgridpack"}:
            with source.open("rb") as stream:
                grids[relative] = hashlib.file_digest(stream, "sha256").hexdigest()
        if target != source or rewritten is not None:
            changed.append({"from": relative, "to": target.relative_to(root).as_posix(),
                            "before": before, "after": after})
            if apply:
                target.parent.mkdir(parents=True, exist_ok=True)
                if target != source:
                    source.rename(target)
                if rewritten is not None:
                    atomic_write(target, rewritten)
    return {"version": 1, "root": str(root), "applied": apply, "changes": changed,
            "unchangedGridPayloads": grids, "preservedNumericalIdentities": numerical}


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", required=True, type=Path)
    parser.add_argument("--report", required=True, type=Path)
    parser.add_argument("--apply", action="store_true")
    args = parser.parse_args()
    names = Names(json.loads((ROOT / "docs/dev/jkx-naming.json").read_text(encoding="utf-8")))
    result = refresh(args.root, names, apply=args.apply)
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print(f"Naming refresh: {len(result['changes'])} changed files; apply={args.apply}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
