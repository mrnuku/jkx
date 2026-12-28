# Copyright (C) 2026 JKX
"""Verify deterministic native JKX package export and safe incremental publication."""

import argparse
from datetime import datetime, timezone
from hashlib import sha256
import json
import os
from pathlib import Path
import re
import shutil
import struct
import sys
import tempfile
from zipfile import ZIP_DEFLATED, ZIP_STORED, ZipFile
from zlib import crc32

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from inventory_jkx_pk3 import CLIENT, RUNTIME, SCRATCH, native_run, resolved_root, selected_game_module, sha256_file
from q3_wave_native import sample
from pit2_map import derive

IMAGES = "assets_jk20.pk4"
AUDIO = "assets_jk22.pk4"
MANIFEST = "installation.cfg"
SUMS = "installation.sha256"


def tga(red):
    header = struct.pack("<BBBHHBHHHHBB", 0, 0, 2, 0, 0, 0, 0, 0, 16, 16, 32, 0x28)
    return header + bytes((30, 20, red, 255)) * 256


def fixture(base, red):
    # Deliberately write in a different order from the expected central directory.
    with ZipFile(base / "assets0.pk3", "w", compression=ZIP_DEFLATED) as source:
        source.writestr("textures/probe/z.tga", tga(red))
        source.writestr("sound/probe.wav", sample(8, bytes((0, 128, 255))))
        source.writestr("textures/probe/a.tga", tga(42))
        source.writestr("gfx/hud/probe.tga", tga(18))
    return expected_products("jk2", red)


def expected_products(title, red):
    return {
        f"assets_{title}0.pk4": {
            f"textures/{title}/probe/z.tga": tga(red),
            f"textures/{title}/probe/a.tga": tga(42),
            f"textures/{title}/gfx/hud/probe.tga": tga(18),
        },
        f"assets_{title}2.pk4": {f"sound/{title}/probe.wav": sample(16, struct.pack("<hhh", -32768, 0, 32512))},
    }


def worker(q4, base, profile, logs, label, mode="pack", *, title="jk2", reject=False):
    cache = profile / "cache"
    cache.mkdir(parents=True, exist_ok=True)
    command = ["+set", "jkx_worker", "1"]
    if label == "first":
        command.extend(("+jkxQ3Convert", "test-pack"))
        pit = RUNTIME / "jkx/maps/jk2/pit.map"
        if pit.is_file():
            command.extend(("+jkxQ3Convert", "test-pit-variant", str(pit)))
    command.extend(("+jkxQ3Convert", "--title", title, mode))
    if mode != "remove":
        command.append(str(base))
    engine = profile / f"jkx/logs/{label}.log"
    try:
        text = native_run(CLIENT, RUNTIME, q4, profile, cache, label, command, 180, render_api="vulkan")
    finally:
        for path in (engine, profile / f"{label}-process.log"):
            if path.is_file():
                shutil.copyfile(path, logs / path.name)
    if re.search(r"extra commands were ignored|(?:FATAL )?ERROR:", text, re.I):
        raise RuntimeError(f"Check worker diagnostics in {logs}")
    log = engine.read_text(encoding="utf-8", errors="replace")
    if label == "first" and "jkxQ3Convert: pack fixtures passed" not in log:
        raise RuntimeError("Missing native pack fixture receipt")
    if label == "first" and pit.is_file():
        with derive(pit, q4) as generated:
            expected = generated.read_bytes()
        if f"jkxQ3Convert: Pit2 variant {len(expected)} {sha256(expected).hexdigest()}" not in log:
            raise RuntimeError("Native Pit2 derivation differs from the standalone recipe")
    if (f"jkxQ3Convert: {mode} failed for {title}" in log) != reject:
        raise RuntimeError(f"Unexpected {mode} result, see {logs / engine.name}")
    if list((profile / "jkx").rglob("*.pending")):
        raise RuntimeError(f"{label} left pending files")
    print(label, "module", sha256_file(selected_game_module(text, RUNTIME)), flush=True)
    return log


def files(root):
    # The persistent publisher lease is not part of the installed payload.
    return {path.relative_to(root).as_posix(): path for path in root.rglob("*")
            if path.is_file() and not (path.parent == root and path.name.endswith(".lock"))}


def hashes(root):
    return {key: sha256_file(path) for key, path in files(root).items()}


def inspect_pack(root, expected):
    products = files(root)
    if products.keys() != expected.keys() | {MANIFEST, SUMS}:
        raise ValueError(f"Unexpected products at {root}: {sorted(products)}")
    manifest = products[MANIFEST].read_text(encoding="utf-8")
    if re.findall(r"[a-z0-9_]+\.pk4", manifest) != sorted(expected):
        raise ValueError(f"Unexpected package order in {root / MANIFEST}")
    actual = {}
    for owner, members in expected.items():
        method = ZIP_DEFLATED if owner.endswith("0.pk4") else ZIP_STORED
        with ZipFile(products[owner]) as archive:
            if archive.namelist() != sorted(members):
                raise ValueError(f"Unexpected members or order in {owner}: {archive.namelist()}")
            for entry in archive.infolist():
                key = entry.filename
                data = members[key]
                if (entry.date_time != (1980, 1, 1, 0, 0, 0) or entry.compress_type != method
                        or entry.file_size != len(data) or entry.CRC != crc32(data) or archive.read(entry) != data):
                    raise ValueError(f"Bad metadata or payload in {owner}/{key}")
                actual[key] = data
    checksums = {}
    for line in products[SUMS].read_text(encoding="ascii").splitlines():
        digest, separator, name = line.partition("  ")
        if not separator or name in checksums or name not in products or digest != sha256_file(products[name]):
            raise ValueError(f"Invalid installation checksum: {line}")
        checksums[name] = digest
    if list(checksums) != sorted(expected):
        raise ValueError(f"Unexpected package checksum set in {root}")
    return actual


def check_damaged(q4, base, profile, logs, label, owner):
    root = profile / "jkx/products"
    # Keep file length intact so the ownership check must inspect the bytes.
    damaged = root / owner
    data = bytearray(damaged.read_bytes())
    data[len(data) // 2] ^= 1
    damaged.write_bytes(data)
    before = hashes(root)
    worker(q4, base, profile, logs, label, reject=True)
    if hashes(root) != before:
        raise ValueError(f"The exporter overwrote a modified installation after changing {owner}")


def check_removal(q4, profile, logs, title, sibling, remaining):
    root = profile / "jkx/products"
    # Neither a locally installed package nor a user's own notes are owned.
    with ZipFile(root / "custom.pk4", "w") as archive:
        archive.writestr("custom/readme.txt", b"Keep this package")
    (root / "notes.txt").write_bytes(b"Keep this file")
    unrelated = {name: sha256_file(root / name) for name in ("custom.pk4", "notes.txt")}
    worker(q4, None, profile, logs, f"remove_{title}", "remove", title=title)
    if hashes(root) != remaining | unrelated:
        raise ValueError(f"Removing {title} did not preserve the standalone {sibling} installation and user files")
    worker(q4, None, profile, logs, f"remove_last_{sibling}", "remove", title=sibling)
    if hashes(root) != unrelated:
        raise ValueError(f"Removing the last title {sibling} left products or changed user files")


def run(q4):
    logs = ROOT / ".tmp/jkx/converter-pack" / datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S.%fZ")
    logs.mkdir(parents=True)
    print(logs, "client", sha256_file(CLIENT), flush=True)
    with tempfile.TemporaryDirectory(prefix="pack-", dir=resolved_root(SCRATCH)) as tmp:
        base = Path(tmp) / "base"
        base.mkdir()
        expected = fixture(base, 84)
        first = Path(tmp) / "first"
        root = first / "jkx/products"
        worker(q4, base, first, logs, "first")
        packed = inspect_pack(root, expected)
        original = hashes(root)
        repeat = Path(tmp) / "repeat"
        worker(q4, base, repeat, logs, "repeat")
        inspect_pack(repeat / "jkx/products", expected)
        if hashes(repeat / "jkx/products") != original:
            raise ValueError("Fresh exports produced different packages or manifests")

        # The repeat profile starts with just JK2. A second fresh profile
        # installs the same synthetic source in the opposite title order.
        both = repeat / "jkx/products"
        worker(q4, base, repeat, logs, "jk2_then_jk3", title="jk3")
        academy = expected_products("jk3", 84)
        combined = expected | academy
        inspect_pack(both, combined)
        reverse = Path(tmp) / "reverse"
        other = reverse / "jkx/products"
        worker(q4, base, reverse, logs, "academy", title="jk3")
        inspect_pack(other, academy)
        academy_only = hashes(other)
        worker(q4, base, reverse, logs, "jk3_then_jk2")
        inspect_pack(other, combined)
        merged = hashes(both)
        if merged != hashes(other) or any((both / k).read_bytes() != (other / k).read_bytes() for k in merged):
            raise ValueError("Combined installations depend on title order")
        check_damaged(q4, base, reverse, logs, "damaged_academy", "assets_jk30.pk4")
        damaged = hashes(other)
        worker(q4, None, reverse, logs, "remove_damaged_sibling", "remove", title="jk2", reject=True)
        if hashes(other) != damaged:
            raise ValueError("Removing JK2 with a damaged Academy sibling changed the installation")
        shutil.copyfile(both / "assets_jk30.pk4", other / "assets_jk30.pk4")
        check_removal(q4, reverse, logs, "jk2", "jk3", academy_only)
        check_removal(q4, repeat, logs, "jk3", "jk2", original)

        loose = Path(tmp) / "loose"
        worker(q4, base, loose, logs, "loose", "loose")
        payloads = {key: path.read_bytes() for key, path in files(loose / "jkx/products").items()}
        if payloads != packed:
            mismatch = [k for k in payloads.keys() | packed.keys() if payloads.get(k) != packed.get(k)]
            raise ValueError(f"Loose payload mismatch: {sorted(mismatch)}")

        # Backdate only this synthetic output so even a coarse filesystem
        # distinguishes an unnecessary byte-identical rewrite from reuse.
        for owner in expected:
            os.utime(root / owner, (978307200, 978307200))
        times = {owner: (root / owner).stat().st_mtime_ns for owner in expected}
        worker(q4, base, first, logs, "unchanged")
        if hashes(root) != original or any((root / k).stat().st_mtime_ns != t for k, t in times.items()):
            raise ValueError("An unchanged export rewrote an existing package")
        expected = fixture(base, 122)
        worker(q4, base, first, logs, "changed")
        inspect_pack(root, expected)
        changed = hashes(root)
        if (changed[IMAGES] == original[IMAGES] or changed[AUDIO] != original[AUDIO]
                or (root / AUDIO).stat().st_mtime_ns != times[AUDIO]):
            raise ValueError("One changed texture must replace only the image package")

        check_damaged(q4, base, first, logs, "damaged", IMAGES)
        summary = {"original": original, "academy": academy_only, "changed": changed,
                   "combined": merged, "members": sorted(packed)}
        (logs / "summary.json").write_text(json.dumps(summary, indent=2, sort_keys=True) + "\n", encoding="utf-8")
        print("Package checks passed", original, flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    run(parser.parse_args().q4.resolve(strict=True))
