# Copyright (C) 2026 JKX
"""Compare a fresh loose-input dmap with setup's retained packed-input compilation."""

import argparse
from collections import Counter
from datetime import datetime, timezone
import json
from pathlib import Path
import re
import shutil
import tempfile
from zipfile import ZipFile

from jkx_retail_pack import (CLIENT, MAPS, ROOT, SCRATCH, check_compiled_manifest,
                             inspect_products, launch, prepared_outputs, resolved_root, sha256_file)
from inventory_jkx_pk3 import normalized_path


HEADERS = {"proc": b"PROC", "cm": b"CM", "aas32": b"DewmAAS"}
PROC_SECTION = re.compile(rb'^(model|shadowModel|interAreaPortals|nodes) \{(?: /\* name = \*/ "([^"\r\n]*)")?', re.M)
SAMPLES = 6


def describe(game, name):
    stem = game / "maps" / name
    for suffix in (".lin", ".procc"):
        if stem.with_suffix(suffix).exists():
            raise ValueError(f"Unexpected compiler output for {stem}: {suffix}")
    files = {}
    for suffix, magic in HEADERS.items():
        path = stem.with_suffix("." + suffix)
        with path.open("rb") as stream:
            header = stream.read(128).split()
        if len(header) < 3 or header[0] != magic or not header[2].isdigit() or int(header[2]) > 0xffffffff:
            raise ValueError(f"Invalid compiler header: {path}")
        files[suffix] = dict(sha256=sha256_file(path), bytes=path.stat().st_size, crc=int(header[2]))
    return files


def reference(setup, name):
    outputs = prepared_outputs(setup, name)
    manifests = [setup / key for key in outputs if key.endswith("/manifest")]
    if len(manifests) != 1:
        raise ValueError(f"Expected one prepared generation for {name}: {manifests}")
    directory = resolved_root(manifests[0].parent)
    if not re.fullmatch("[0-9a-f]{64}", directory.name):
        raise ValueError(f"Invalid generation name: {directory}")
    check_compiled_manifest(directory, name)
    return directory.name, describe(directory / "jkx", name)


def loose_inputs(root, cache, packages):
    # Keep every member byte-identical, including all declaration dependencies.
    # Use a new directory and exclusive creation, never extract over an install.
    game = cache / "jkx"
    game.mkdir(parents=True)
    total = 0
    available = shutil.disk_usage(cache).free - 1024**3
    for pack in packages:
        with ZipFile(root / pack) as archive:
            for entry in archive.infolist():
                key = entry.filename
                path = game / key
                if (not normalized_path(key) or entry.orig_filename != key or entry.is_dir()
                        or game not in path.parents or path.is_reserved()
                        or path.suffix in {".pk4", ".dll", ".exe", ".cfg", ".proc", ".procc", ".cm", ".lin", ".mapc"}
                        or path.suffix.startswith(".aas") or entry.file_size > 512 * 1024**2):
                    raise ValueError(f"Unsafe or already compiled input: {pack}/{key}")
                total += entry.file_size
                if total > available:
                    raise ValueError(f"Insufficient scratch space under {cache}")
                path.parent.mkdir(parents=True, exist_ok=True)
                with archive.open(entry) as source, path.open("xb") as target:
                    shutil.copyfileobj(source, target, 1024**2)
                    if target.tell() != entry.file_size:
                        raise ValueError(f"Short input: {pack}/{key}")
    return total


def first_difference(packed, loose):
    limit = min(len(packed), len(loose))
    offset = 0
    while offset + 65536 <= limit and packed[offset:offset + 65536] == loose[offset:offset + 65536]:
        offset += 65536
    while offset < limit and packed[offset] == loose[offset]:
        offset += 1
    start = max(0, offset - 48)
    return dict(byte_offset=offset, line=packed.count(b"\n", 0, offset) + 1,
                column=offset - packed.rfind(b"\n", 0, offset),
                packed=packed[start:offset + 96].decode("utf-8", "replace"),
                loose=loose[start:offset + 96].decode("utf-8", "replace"))


def proc_sections(data):
    # dmap writes each named model and shadow on a fresh line. Do not
    # split at closing braces, which also delimit individual surfaces.
    markers = list(PROC_SECTION.finditer(data))
    sections = {}
    seen = Counter()
    for i, marker in enumerate(markers):
        kind = marker[1].decode("ascii")
        name = (marker[2] or b"").decode("utf-8", "replace")
        seen[kind, name] += 1
        key = (name, seen[kind, name])
        end = markers[i + 1].start() if i + 1 < len(markers) else len(data)
        sections.setdefault(kind, {})[key] = data[marker.start():end]
    return sections


def section_diff(packed, loose):
    old, new = list(packed), list(loose)
    removed = [key for key in old if key not in loose]
    added = [key for key in new if key not in packed]
    changed = [key for key in old if key in loose and packed[key] != loose[key]]
    samples = [dict(key=key, first=first_difference(packed[key], loose[key])) for key in changed[:SAMPLES]]
    result = dict(packed=len(old), loose=len(new), added=len(added), removed=len(removed),
                  added_sample=added[:SAMPLES], removed_sample=removed[:SAMPLES],
                  changed=len(changed), changed_sample=samples, same_order=old == new)
    if old != new:
        index = next((i for i, pair in enumerate(zip(old, new)) if pair[0] != pair[1]), min(len(old), len(new)))
        result["first_order_change"] = dict(index=index, packed=old[index:index + SAMPLES],
                                            loose=new[index:index + SAMPLES])
    return result


def proc_diff(setup, generation, profile, name, logs, label):
    leaf = f"jkx/maps/{name}.proc"
    original = setup / "maps" / generation / leaf
    generated = profile / leaf
    packed, loose = original.read_bytes(), generated.read_bytes()
    for tag, data in (("packed", packed), ("loose", loose)):
        with (logs / f"{label}-{tag}.proc").open("xb") as target:
            target.write(data)
    left, right = proc_sections(packed), proc_sections(loose)
    return dict(first=first_difference(packed, loose), sections={
        kind: section_diff(left.get(kind, {}), right.get(kind, {}))
        for kind in ("model", "shadowModel", "interAreaPortals", "nodes")
    })


def compare(q4, scratch, cache, setup, logs, name):
    generation, packed = reference(setup, name)
    label = name.replace("/", "_")
    profile = scratch / label
    profile.mkdir()
    command = ["+set", "jkx_worker", "1", "+dmap", "savePath", "shadowOpt", "1", f"maps/{name}"]
    text, worker = launch(q4, profile, cache, logs, label, command)
    required = ("dmap output root: fs_savepath", "shadowOpt = 1", "seconds for dmap",
                "seconds to create collision map", "seconds to create AAS")
    if (not all(marker in text for marker in required)
            or re.search(r"\*{3,}\s+leaked|AAS navigation for .* was not fully rebuilt", text, re.I)):
        raise ValueError(f"Incomplete dmap for {name}, see {logs / (label + '.log')}")
    loose = describe(profile / "jkx", name)
    differences = [ext for ext in HEADERS if packed[ext] != loose[ext]]
    crcs = {item["crc"] for files in (packed, loose) for item in files.values()}
    if len(crcs) != 1:
        differences.append("geometry_crc")
    print(name, differences or "identical", flush=True)
    result = dict(generation=generation, worker=worker, packed=packed, loose=loose, differences=differences,
                  map_sha256=sha256_file(cache / "jkx/maps" / (name + ".map")))
    if "proc" in differences:
        result["proc_diff"] = proc_diff(setup, generation, profile, name, logs, label)
    return result


def run(q4, profiles, names):
    scratch = resolved_root(SCRATCH)
    reports = ROOT / ".tmp/jkx/scene-compile"
    reports.mkdir(exist_ok=True)
    logs = resolved_root(reports) / datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S.%fZ")
    logs.mkdir()
    print(logs, flush=True)
    summary = dict(client=sha256_file(CLIENT), profiles={}, maps={})
    try:
        for profile in profiles:
            profile = resolved_root(profile)
            if scratch not in profile.parents:
                raise ValueError(f"Expected retained converter profile below {scratch}")
            key = profile.relative_to(scratch).as_posix()
            setup = resolved_root(profile / "setup")
            root = resolved_root(setup / "content/jkx")
            titles = [title for title in MAPS if (root / f"assets_{title}3.pk4").is_file()]
            scenes = [f"{t}/{m}" for t in titles for m in MAPS[t]]
            selected = [name for name in scenes if (not names or name in names) and name not in summary["maps"]]
            if not selected:
                continue
            evidence = inspect_products(root, titles, install=True, mounted=True)
            summary["profiles"][key] = evidence
            with tempfile.TemporaryDirectory(prefix="loose-", dir=scratch) as tmp:
                directory = resolved_root(Path(tmp))
                cache = directory / "content"
                evidence["loose_bytes"] = loose_inputs(root, cache, evidence["packs"])
                for name in selected:
                    summary["maps"][name] = compare(q4, directory, cache, setup, logs, name)
    finally:
        (logs / "summary.json").write_text(json.dumps(summary, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    if not summary["maps"] or set(names or ()) - summary["maps"].keys():
        raise ValueError("Missing selected maps in retained profiles")
    if any(row["differences"] for row in summary["maps"].values()):
        raise ValueError(f"Loose and packed compiles differ, see {logs / 'summary.json'}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", required=True, type=Path)
    parser.add_argument("--profile", required=True, action="append", type=Path)
    parser.add_argument("--map", action="append", choices=[f"{t}/{m}" for t in MAPS for m in MAPS[t]])
    args = parser.parse_args()
    run(resolved_root(args.q4), args.profile, args.map)
