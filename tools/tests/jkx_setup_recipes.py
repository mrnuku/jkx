"""Verify catalog exports in isolated profiles without compiling any maps."""

import argparse
from contextlib import contextmanager
from datetime import datetime, timezone
import hashlib
from itertools import combinations
import json
from pathlib import Path
import re
import shutil
import tempfile
from time import perf_counter
from zipfile import ZipFile

from jkx_setup_scenes import CLIENT, ROOT, RUNTIME, SCRATCH, native_run, resolved_root, scene_files, sha256_file
import jkx_catalog


@contextmanager
def staged_catalog():
    path = RUNTIME / "jkx/catalog.cfg"
    expected = jkx_catalog.catalog().encode("ascii")
    if path.exists():
        if path.read_bytes() != expected:
            raise RuntimeError(f"Existing catalog differs from the release catalog: {path}")
        yield
        return
    with path.open("xb") as stream:
        stream.write(expected)
    try:
        yield
    finally:
        if path.is_file() and path.read_bytes() == expected:
            path.unlink()


def export(name, base, q4, logs):
    title, stem = name.split("/")
    with tempfile.TemporaryDirectory(prefix="recipe-", dir=resolved_root(SCRATCH)) as tmp:
        profile = Path(tmp)
        game = profile / "jkx"
        cache = profile / "cache"
        cache.mkdir()
        command = ["+set", "jkx_worker", "1", "+jkxQ3Convert", "--title", title, "pack-recipe", name, str(base)]
        engine = game / f"logs/{stem}.log"
        started = perf_counter()
        try:
            native_run(CLIENT, RUNTIME, q4, profile, cache, stem, command, 1800, render_api="vulkan")
            elapsed = perf_counter() - started
        finally:
            for path in (engine, profile / f"{stem}-process.log"):
                if path.is_file():
                    shutil.copyfile(path, logs / path.name)
        if "pack-recipe failed" in engine.read_text(encoding="utf-8", errors="replace"):
            raise RuntimeError(f"Failed export in {logs / engine.name}")
        loose = [key for key, _ in scene_files(game)]
        if loose:
            raise RuntimeError(f"Unexpected loose members: {loose[:5]}")
        root = game / "products"
        pack = root / f"maps_{title}_{stem}.pk4"
        digest = sha256_file(pack)
        if f"{digest}  {pack.name}" not in (root / "installation.sha256").read_text().splitlines():
            raise RuntimeError(f"Invalid digest for {pack}")
        with ZipFile(pack) as archive:
            members = {}
            for entry in archive.infolist():
                key = entry.filename
                if key != key.lower() or key in members or key.startswith(("jobs/", "q3campaign/")):
                    raise ValueError(f"Unexpected recipe member {key}")
                with archive.open(entry) as stream:
                    members[key] = hashlib.file_digest(stream, "sha256").hexdigest()
            for path in re.findall(r'^    require "([^"]+)"', jkx_catalog.recipes()[name], re.M):
                if not path.endswith((".proc", ".aas32", ".cm")) and path.lower() not in members:
                    raise ValueError(f"Missing {path}")
            if title == "jk3":
                script = archive.read(f"maps/{name}.script")
                if stem == "yavin1":
                    for pose in ("leaning", "sitting1", "sitting2", "standing"):
                        if f"yavin1_jedi_stud_{pose}".encode() not in script:
                            raise ValueError(f"Unlinked student script for {pose}")
                if not archive.read(f"maps/{name}.foliage"):
                    raise ValueError(f"No procedural foliage for {name}")
            elif "models/jk2/outcast_swamptrooper.md5mesh" not in members:
                raise ValueError("Missing swamptrooper mesh")
        (logs / f"{stem}.json").write_text(json.dumps(members, indent=2), encoding="utf-8")
        print(name, len(members), pack.stat().st_size, digest, f"{elapsed:.3f}s", flush=True)
        return members


def compare_members(exports):
    """Keep distinct declarations visible even when the map geometry agrees."""
    report = {}
    for left, right in combinations(sorted(exports), 2):
        a, b = exports[left], exports[right]
        common = a.keys() & b.keys()
        different = sorted(key for key in common if a[key] != b[key])
        report[f"{left} + {right}"] = dict(identical=len(common) - len(different), different=different)
    return report


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--outcast", type=Path, required=True)
    parser.add_argument("--academy", type=Path, required=True)
    parser.add_argument("--map", action="append", choices=jkx_catalog.recipes())
    args = parser.parse_args()
    logs = ROOT / ".tmp/jkx/setup-recipes" / datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S.%fZ")
    logs.mkdir(parents=True)
    print(logs, sha256_file(CLIENT), flush=True)
    exports = {}
    with staged_catalog():
        for name in args.map or jkx_catalog.recipes():
            base = args.outcast if name.startswith("jk2/") else args.academy
            exports[name] = export(name, base.resolve(strict=True), args.q4.resolve(strict=True), logs)
    overlap = compare_members(exports)
    (logs / "overlap.json").write_text(json.dumps(overlap, indent=2), encoding="utf-8")
    for pair, row in overlap.items():
        print(pair, row["identical"], "identical,", len(row["different"]), "different")
