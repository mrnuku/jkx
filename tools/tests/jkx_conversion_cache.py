# Copyright (C) 2026 JKX
"""Verify staged native conversion identities and source-free cache replay."""

import argparse
from collections import Counter
import csv
from datetime import datetime, timezone
from pathlib import Path
import re
import shutil
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from inventory_jkx_pk3 import (CLIENT, RUNTIME, SCRATCH, native_run, normalized_path,
                               require_file, resolved_root, selected_game_module, sha256_file)

TITLES = ("jk2", "jk3")
HEADER = "output owner handler version source_digest fingerprint decision".split()
SHARED = {"assets_jkx0", "pbr_jkx"}


def check_owner(title, key, owner, handler):
    if key.startswith("textures/jkx/"):
        return owner == "assets_jkx0" and handler in ("jpeg", "png", "tga")
    if key.startswith("pbr/textures/jkx/"):
        return owner == "pbr_jkx" and handler == "pbr"
    if key.startswith(f"pbr/{title}/"):
        return owner == f"pbr_{title}" and handler == "pbr"
    if key.startswith(f"{title}/"):
        if handler in ("jpeg", "png", "tga", "material_stages"):
            return owner == f"assets_{title}0"
        if handler in ("md3", "ghoul_mesh", "ghoul_animation", "surface_bindings",
                       "character_profile", "clip_table", "clip_events"):
            return owner == f"assets_{title}1"
        if handler in ("wave_pcm", "decode_mp3", "dynamic_music", "sound_sets", "roq"):
            return owner == f"assets_{title}2"
        return owner == f"assets_{title}3"
    scene = re.fullmatch(rf"maps/{title}/([a-z0-9_]+)\.(map|proc)", key)
    if scene:
        compiled = scene[2] == "proc"
        expected = f"compiled_{title}_{scene[1]}" if compiled else f"maps_{title}"
        return owner == expected and (handler == "dmap") == compiled
    binding = re.fullmatch(rf"material/maps/{title}/([a-z0-9_]+)\.map/[0-9]+", key)
    return bool(binding and handler == "bind_shader" and owner == f"maps_{title}")


def read_plan(path):
    jobs = {}
    with path.open(encoding="utf-8", newline="") as stream:
        rows = csv.reader(stream, delimiter="\t", quoting=csv.QUOTE_NONE)
        if next(rows, []) != "tier output handler source archive ordinal dependencies".split():
            raise ValueError(f"Bad plan header in {path}")
        for _, key, handler, *_ in rows:
            if key in jobs:
                raise ValueError(f"Duplicate plan key {key}")
            jobs[key] = handler
    return jobs


def read_keys(folder, title, log, decision):
    suffix = "keys" if decision == "build" else "reuse"
    path = folder / f"{title}_{suffix}.tsv"
    jobs = {}
    with path.open(encoding="utf-8", newline="") as stream:
        rows = csv.reader(stream, delimiter="\t", quoting=csv.QUOTE_NONE)
        if next(rows, None) != HEADER:
            raise ValueError(f"Bad cache header in {path}")
        for line, row in enumerate(rows, 2):
            key, owner, handler, version, digest, fingerprint, action = row
            if (not normalized_path(key) or key in jobs or action != decision
                    or not check_owner(title, key, owner, handler)
                    or not re.fullmatch(r"[1-9][0-9]*", version)
                    or not all(re.fullmatch(r"[0-9a-f]{64}", s) for s in (digest, fingerprint))):
                raise ValueError(f"{path}:{line}: invalid or duplicate job {row}")
            jobs[key] = (owner, handler, version, digest, fingerprint)
    receipts = re.findall(rf"jkxQ3Convert: cache {title} jobs=(\d+) reuse=(\d+) build=(\d+)\b", log)
    count = len(jobs)
    expected = (count, count, 0) if decision == "reuse" else (count, 0, count)
    if not count or len(receipts) != 1 or tuple(map(int, receipts[0])) != expected:
        raise ValueError(f"{title} {decision} expected {expected}, got {receipts}")
    print(title, decision, count, Counter(sig[0] for sig in jobs.values()), flush=True)
    return jobs


def identical(label, first, second):
    if first != second:
        key = min(k for k in first.keys() | second.keys() if first.get(k) != second.get(k))
        raise ValueError(f"{label} mismatch at {key}: {first.get(key)} vs {second.get(key)}")


def check_shared(outcast, academy):
    shared = {key: sig for key, sig in outcast.items() if sig[0] in SHARED}
    identical("shared identities", shared, {key: sig for key, sig in academy.items() if sig[0] in SHARED})
    if {sig[0] for sig in shared.values()} != SHARED or (outcast.keys() & academy.keys()) != shared.keys():
        raise ValueError("Missing shared owners or overlapping title-local outputs")
    if ({sig[0] for sig in outcast.values()} & {sig[0] for sig in academy.values()}) != SHARED:
        raise ValueError("Unexpected overlap between output owners")
    print("Matching shared jobs", len(shared), flush=True)


def worker(q4, output, label, commands, inputs=(), corrupt=False):
    folder = output / label
    folder.mkdir()
    with tempfile.TemporaryDirectory(prefix=f"{label}-", dir=resolved_root(SCRATCH)) as tmp:
        profile = Path(tmp)
        cache = profile / "cache"
        cache.mkdir()
        reports = profile / "jkx/reports"
        reports.mkdir(parents=True)
        for source in inputs:
            require_file(source)
            target = reports / source.name
            shutil.copyfile(source, target)
            if corrupt:
                with target.open("r+b") as stream:
                    stream.truncate(target.stat().st_size // 2)
        engine = profile / f"jkx/logs/{label}.log"
        try:
            text = native_run(CLIENT, RUNTIME, q4, profile, cache, label,
                              ["+set", "jkx_worker", "1", *commands], 1800, render_api="vulkan")
        finally:
            for path in (engine, profile / f"{label}-process.log", *reports.iterdir()):
                if path.is_file() and not path.is_symlink():
                    shutil.copyfile(path, folder / path.name)
        if re.search(r"extra commands were ignored|(?:FATAL )?ERROR:", text, re.I) or list(reports.glob("*.pending")):
            raise RuntimeError(f"Check staged worker diagnostics in {folder}")
        log = engine.read_text(encoding="utf-8", errors="replace")
        print(label, "module", sha256_file(selected_game_module(text, RUNTIME)), flush=True)
        return log


def run(args):
    q4 = args.q4.resolve(strict=True)
    bases = {"jk2": args.outcast.resolve(strict=True), "jk3": args.academy.resolve(strict=True)}
    output = ROOT / ".tmp/jkx/conversion-cache" / datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S.%fZ")
    output.mkdir(parents=True)
    print(output, "client", sha256_file(CLIENT), flush=True)
    commands = ["+jkxQ3Convert", "test-cache"]
    for operation in ("plan", "cache"):
        for title in TITLES:
            commands.extend(("+jkxQ3Convert", "--title", title, operation, str(bases[title])))
    log = worker(q4, output, "initial", commands)
    if "cache fixtures passed" not in log:
        raise RuntimeError("Missing native cache fixture receipt")
    initial = output / "initial"
    keys = {}
    for title in TITLES:
        jobs = read_keys(initial, title, log, "build")
        identical(f"{title} plan", read_plan(initial / f"{title}_plan.tsv"), {k: v[1] for k, v in jobs.items()})
        keys[title] = jobs
    check_shared(keys["jk2"], keys["jk3"])

    # A new worker receives just the two manifests, no retail paths, plan
    # reports, key reports, runtime cache or settings from the first process.
    inputs = [initial / f"{title}_cache.cfg" for title in TITLES]
    commands = []
    for title in TITLES:
        commands.extend(("+jkxQ3Convert", "--title", title, "reuse"))
    log = worker(q4, output, "offline", commands, inputs)
    for title in TITLES:
        identical(f"{title} replay", keys[title], read_keys(output / "offline", title, log, "reuse"))

    log = worker(q4, output, "corrupt", commands, inputs, corrupt=True)
    for title in TITLES:
        if (f"jkxQ3Convert: invalid cache for {title}" not in log
                or (output / "corrupt" / f"{title}_reuse.tsv").exists()
                or f"jkxQ3Convert: cache {title} jobs=" in log):
            raise RuntimeError(f"Truncated {title} cache was not rejected cleanly")
    print("Offline cache checks passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("q4", "outcast", "academy"):
        parser.add_argument("--" + name, type=Path, required=True)
    run(parser.parse_args())
