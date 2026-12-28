# Copyright (C) 2026 JKX
"""Audit an on-demand Windows player ZIP in place, without installing or launching it."""
import argparse
import hashlib
import re
import stat
import sys
from pathlib import Path
from zipfile import ZIP_STORED, ZipFile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))

import package_jkx_windows as package
from jkx_catalog import catalog, lighting_maps
from jkx_version import archive_name
from openq4_pak import OPENQ4_CONTENT_PACKS, validate_pk4_arcname


def members(archive):
    seen = set()
    for info in archive.infolist():
        validate_pk4_arcname(info.filename, archive.filename, seen)
        if (info.filename != info.orig_filename or info.flag_bits & 1
                or stat.S_ISLNK(info.external_attr >> 16)):
            raise ValueError(f"Unexpected member type: {info.orig_filename}")
    return set(archive.namelist())


def exact(actual, expected):
    if actual != expected:
        raise ValueError(f"Missing {sorted(expected - actual)}, unexpected {sorted(actual - expected)}")


def match(archive, member, source):
    if source.is_symlink() or source.stat().st_size != archive.getinfo(member).file_size:
        raise ValueError(f"Invalid staged source or wrong size: {source}")
    with archive.open(member) as stream:
        if hashlib.file_digest(stream, "sha256").hexdigest() != package._file_hash(source):
            raise ValueError(f"Package differs from {source}")


def check_grids(archive, require_all):
    member = "lighting/grids.pk4"
    if archive.getinfo(member).compress_type != ZIP_STORED:
        raise ValueError("Grids must remain seekable in the distribution")
    # Read once sequentially for the outer CRC. Check the inner index and
    # payloads through a seekable ZipExtFile, with no scratch extraction.
    with archive.open(member) as stream:
        hashlib.file_digest(stream, "sha256")
    with archive.open(member) as stream, ZipFile(stream) as grids:
        names = members(grids)
        maps = set(lighting_maps())
        found = set()
        if grids.getinfo("index.cfg").file_size > 65536:
            raise ValueError("Oversized grid index")
        for line in grids.read("index.cfg").decode("ascii").splitlines():
            row = re.fullmatch(r'grid "([^"]+)" "[a-f0-9]{64}" "([a-f0-9]{64})" "([^"]+)"', line)
            if not row or row[1] not in maps or row[1] in found or row[3] != f"maps/{row[1]}.lightgridpack":
                raise ValueError(f"Invalid grid record: {line}")
            found.add(row[1])
            if not 20 < grids.getinfo(row[3]).file_size <= 256 * 1024**2:
                raise ValueError(f"Invalid grid size: {row[3]}")
            with grids.open(row[3]) as payload:
                header = payload.read(8)
                digest = hashlib.sha256(header)
                while block := payload.read(1024 * 1024):
                    digest.update(block)
                if header != b"LGPK\x02\0\0\0" or digest.hexdigest() != row[2]:
                    raise ValueError(f"Invalid grid payload: {row[3]}")
        if not found:
            raise ValueError("Empty lighting pack")
        if require_all:
            exact(found, maps)
        exact(names, {"index.cfg", *(f"maps/{name}.lightgridpack" for name in found)})
        print("Verified lighting:", ", ".join(sorted(found)))


def audit(path, runtime, require_grids, require_upscale=False):
    archive_name(runtime / "jkx/mod.json")
    staged = set(package.runtime_members(runtime, True))
    engine = {f"baseoq4/{spec.name}" for spec in OPENQ4_CONTENT_PACKS if not (spec.client_only and spec.bulk)}
    exact({name for name in staged if name.startswith("baseoq4/") and name.endswith(".pk4")}, engine)
    if not {"renderer-vk_x64.dll", "renderer-gl_x64.dll", "jkx/jkx.pk4", "jkx.exe",
            "baseoq4/game_x64.dll", "jkx/game_x64.dll", "OpenAL32.dll"} <= staged:
        raise ValueError("Incomplete client runtime")
    notices = {"LICENSE", "LICENSING.md", "CONTRIBUTORS.md"}
    notices.update(item.relative_to(ROOT).as_posix() for item in (ROOT / "LICENSES").rglob("*")
                   if item.is_file() and item.suffix.lower() in {".txt", ".rtf"})
    with ZipFile(path) as archive:
        actual = members(archive)
        rules = {path.relative_to(ROOT / "content").as_posix()
                 for path in (ROOT / "content/jkx/maprules").rglob("*.rules")}
        expected = staged | notices | rules | {"jkx/catalog.cfg"}
        if require_grids or "lighting/grids.pk4" in actual:
            expected.add("lighting/grids.pk4")
        if require_upscale:
            if package.INFERENCE not in staged:
                raise ValueError("Models require the inference-enabled runtime")
            expected.add(package.UPSCALE_PACK)
        # Reject unrequested models, retail media, generated banks and profile files.
        exact(actual, expected)
        if require_upscale:
            with archive.open(package.UPSCALE_PACK) as models:
                if hashlib.file_digest(models, "sha256").hexdigest() != package.UPSCALE_SHA256:
                    raise ValueError("Incorrect PBRify model pack")
        for name in sorted(staged | notices):
            match(archive, name, (runtime if name in staged else ROOT) / name)
        for name in sorted(rules):
            match(archive, name, ROOT / "content" / name)
        if archive.read("jkx/catalog.cfg") != catalog().encode("utf-8"):
            raise ValueError("Outdated native setup catalog")
        if "lighting/grids.pk4" in actual:
            check_grids(archive, require_grids)
    with ZipFile(runtime / "jkx/jkx.pk4") as pack:
        names = members(pack)
        if not {"controls.cfg", "lighting.cfg", "strings/english_jkx.lang"} <= names:
            raise ValueError("Incomplete project pack")
        for name in names:
            match(pack, name, ROOT / "content/jkx" / name)
    print(f"Verified {len(actual)} release files, {len(names)} project members and {len(engine)} engine packs")
    print(package._file_hash(path), path)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("zip", type=Path)
    parser.add_argument("--runtime", type=Path, default=ROOT / ".install")
    parser.add_argument("--require-grids", action="store_true", help="Require a grid for every playable map")
    parser.add_argument("--require-upscale", action="store_true", help="Expect the optional PBRify models")
    args = parser.parse_args()
    audit(args.zip, args.runtime, args.require_grids, args.require_upscale)
