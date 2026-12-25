"""Verify native retail media or full campaign packages in both installation and removal orders."""

import argparse
from contextlib import nullcontext
from datetime import datetime, timezone
import json
from pathlib import Path
import re
import shutil
import sys
import tempfile
import time
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from inventory_jkx_pk3 import CLIENT, RUNTIME, SCRATCH, native_run, resolved_root, selected_game_module, sha256_file
from jkx_setup_recipes import staged_catalog
from jkx_setup_scenes import scene_files

SHARED = "assets_jkx0.pk4"
SHARED_CAMPAIGN = "assets_jkx3.pk4"
UNRELATED = "user-notes.txt"
NOTES = b"Preserve this unrelated file during retail installation and removal.\n"
MAPS = {
    "jk2": {
        "pit": ("map", "entities.json", "waypoints"),
        "pit2": ("map",),
        "kejim_post": ("map", "entities.json", "script", "sightgrid", "waypoints"),
    },
    "jk3": {
        "yavin1": ("map", "entities.json", "script", "foliage"),
        "yavin1b": ("map", "entities.json", "script", "foliage", "sightgrid"),
    },
}


def check_install_paths(owners, titles):
    for title in titles:
        for stem, suffixes in MAPS[title].items():
            pack = f"maps_{title}_{stem}.pk4"
            for suffix in suffixes:
                path = f"maps/{title}/{stem}.{suffix}"
                if owners.get(path) != pack:
                    raise ValueError(f"Expected {path} in {pack}, found {owners.get(path)}")


def inspect_products(root, titles, install=False):
    if (root / UNRELATED).read_bytes() != NOTES:
        raise ValueError(f"Unrelated file modified in {root}")
    files = {path.relative_to(root).as_posix(): path for path in root.rglob("*")
             if path.is_file() and path != root / "jkx-publish.lock"}
    packs = sorted(name for name in files if name.endswith(".pk4"))
    if not titles:
        if files.keys() != {UNRELATED}:
            raise ValueError(f"Unremoved installation files: {sorted(files.keys() - {UNRELATED})}")
        return dict(sha256={UNRELATED: sha256_file(files[UNRELATED])}, packs={})
    if files.keys() != set(packs) | {UNRELATED, "installation.cfg", "installation.sha256"}:
        raise ValueError(f"Unexpected installation contents: {sorted(files)}")
    indices = (0, 2, 3) if install else (0, 2)
    shared = {SHARED, SHARED_CAMPAIGN} if install else {SHARED}
    if not shared <= files.keys() or any(f"assets_{title}{index}.pk4" not in packs
                                         for title in titles for index in indices):
        raise ValueError(f"Missing retail media packages for {titles}: {packs}")
    digests = {name: sha256_file(path) for name, path in files.items()}
    expected = [f"{digests[name]}  {name}" for name in packs]
    if files["installation.sha256"].read_text(encoding="ascii").splitlines() != expected:
        raise ValueError(f"Incorrect installation checksums at {root}")
    cfg = files["installation.cfg"].read_text(encoding="utf-8")
    records = re.findall(r'^pack "([^"]+)" "[a-f0-9]{64}" "([123])"$', cfg, re.MULTILINE)
    if [name for name, _ in records] != packs:
        raise ValueError(f"Package records disagree with installed files at {root}")
    details = {}
    owners = {}
    for name, consumers in records:
        mask = sum(bit for title, bit in (("jk2", 1), ("jk3", 2))
                   if title in titles and (name in shared or name.startswith(f"assets_{title}")
                                           or (install and name.startswith(f"maps_{title}_"))))
        if mask != int(consumers):
            raise ValueError(f"Incorrect title ownership for {name} in {titles}")
        with ZipFile(files[name]) as archive:
            count = len(archive.infolist())
            if not count:
                raise ValueError(f"Empty package {name}")
            if install:
                for entry in archive.infolist():
                    key = entry.filename
                    if (key != key.lower() or "\\" in key or key.startswith(("jobs/", "q3campaign/"))
                            or key.endswith(".pending") or any(p in {"", ".", ".."} for p in key.split("/"))):
                        raise ValueError(f"Invalid installation member {name}/{key}")
                    if key in owners:
                        raise ValueError(f"Duplicate installation path {key} in {owners[key]} and {name}")
                    if key.startswith("maps/") and not entry.file_size:
                        raise ValueError(f"Empty map output {key} in {name}")
                    owners[key] = name
        details[name] = dict(bytes=files[name].stat().st_size, members=count)
    if install:
        check_install_paths(owners, titles)
    return dict(sha256=digests, packs=details)


def worker(q4, base, profile, logs, label, title, titles, install=False):
    mode = "remove" if base is None else "pack-install" if install else "pack"
    command = ["+set", "jkx_worker", "1", "+jkxQ3Convert", "--title", title, mode]
    if base is not None:
        command.append(str(base))
    engine = profile / f"jkx/logs/{label}.log"
    print(label, flush=True)
    start = time.monotonic()
    try:
        text = native_run(CLIENT, RUNTIME, q4, profile, profile / "cache", label, command, 1200, render_api="vulkan")
    finally:
        elapsed = time.monotonic() - start
        for path in (engine, profile / f"{label}-process.log"):
            if path.is_file() and not path.is_symlink():
                shutil.copyfile(path, logs / path.name)
    log = engine.read_text(encoding="utf-8", errors="replace")
    if (re.search(r"extra commands were ignored|(?:FATAL )?ERROR:", text, re.I)
            or f"jkxQ3Convert: {mode} failed for {title}" in log):
        raise RuntimeError(f"Check worker diagnostics in {logs / engine.name}")
    if any((profile / "jkx").rglob("*.pending")):
        raise RuntimeError(f"{label} left pending files")
    if install:
        loose = [key for key, _ in scene_files(profile / "jkx")]
        if loose:
            raise RuntimeError(f"{label} left loose files: {loose[:5]}")
    result = inspect_products(profile / "jkx/products", titles, install)
    result.update(seconds=round(elapsed, 3), command=command, module=sha256_file(selected_game_module(text, RUNTIME)))
    print(label, result["seconds"], "seconds", result["packs"], flush=True)
    return result


def run(q4, bases, install=False):
    scratch = resolved_root(SCRATCH)
    logs = ROOT / ".tmp/jkx/retail-pack" / datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S.%fZ")
    logs.mkdir(parents=True)
    print(logs, flush=True)
    results = {}
    summary = dict(client=sha256_file(CLIENT), install=install, workers=results)
    snapshots = {}
    for first, second in (("jk2", "jk3"), ("jk3", "jk2")):
        # Retain hashes across runs so only one retail installation occupies disk.
        with tempfile.TemporaryDirectory(prefix=f"retail-{first}-", dir=scratch) as tmp:
            profile = Path(tmp)
            (profile / "cache").mkdir()
            products = profile / "jkx/products"
            products.mkdir(parents=True)
            (products / UNRELATED).write_bytes(NOTES)
            steps = [
                (f"only_{first}", first, bases[first], (first,)),
                (f"{first}_then_{second}", second, bases[second], ("jk2", "jk3")),
                (f"remove_{first}", first, None, (second,)),
            ]
            if install:
                steps.append((f"remove_last_{second}", second, None, ()))
            for label, title, base, titles in steps:
                result = worker(q4, base, profile, logs, label, title, titles, install)
                results[label] = result
                (logs / "summary.json").write_text(json.dumps(summary, indent=2, sort_keys=True) + "\n", encoding="utf-8")
                current = result["sha256"]
                previous = snapshots.setdefault(titles, current)
                if current != previous:
                    changed = sorted(k for k in current.keys() | previous.keys() if current.get(k) != previous.get(k))
                    raise ValueError(f"Order-dependent files after {label}: {changed}")
    standalone = {}
    for title in ("jk2", "jk3"):
        for name, digest in snapshots[(title,)].items():
            if name.endswith(".pk4") and standalone.setdefault(name, digest) != digest:
                raise ValueError(f"{name} differs between the two standalone installations")
    combined = {k: v for k, v in snapshots["jk2", "jk3"].items() if k.endswith(".pk4")}
    if standalone != combined:
        different = sorted(k for k in standalone.keys() | combined.keys() if standalone.get(k) != combined.get(k))
        raise ValueError(f"Combined packages differ from the standalone union: {different}")
    print("Retail installation checks passed" if install else "Retail media package checks passed", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--outcast", type=Path, required=True, help="Outcast GameData/base")
    parser.add_argument("--academy", type=Path, required=True, help="Academy GameData/base")
    parser.add_argument("--install", action="store_true", help="Include campaign assets and playable maps")
    args = parser.parse_args()
    bases = {"jk2": args.outcast.resolve(strict=True), "jk3": args.academy.resolve(strict=True)}
    with staged_catalog() if args.install else nullcontext():
        run(args.q4.resolve(strict=True), bases, args.install)
