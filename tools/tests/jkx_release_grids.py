# Copyright (C) 2026 JKX
"""Prepare matching release lighting through the staged native map worker."""

import argparse
from datetime import datetime, timezone
import json
from pathlib import Path
import shutil
import time

from jkx_retail_pack import (CLIENT, ROOT, SCRATCH, check_compiled_manifest, launch,
                             resolved_root, sha256_file, staged_catalog)
from jkx_catalog import lighting_maps
from package_jkx_windows import _grid_generations, _prepared_grid, build_lighting


def prepare(profile, q4, previous, reports):
    setup = profile / "setup"
    names = lighting_maps()
    jobs = _grid_generations(setup, names)
    if previous:
        # Exercise cache reuse across a build change. Only copy verified
        # compiler outputs with the exact key for this installed scene.
        old = _grid_generations(previous / "setup", names)
        for name, (directory, digest) in jobs.items():
            source, prior = old[name]
            if directory.exists() or directory.name != source.name or prior != digest:
                continue
            check_compiled_manifest(source, name)
            if (source / "done--1").exists():
                _prepared_grid(source, name)
            shutil.copytree(source, directory)
    summary = {"client": sha256_file(CLIENT), "maps": {}}
    with staged_catalog():
        for name, (directory, digest) in jobs.items():
            label = f"bake_{name.replace('/', '_')}_{time.time_ns()}"
            before = directory / "done-0"
            stamp = before.stat().st_mtime_ns if before.exists() else None
            log, result = launch(q4, profile, setup / "content", reports, label,
                                 ["+set", "jkx_configured", "1", "+jkxPrepareMap", name, "bake"], timeout=21600)
            if f"JKX prepared {name}" not in log:
                raise ValueError(f"Native preparation failed for {name}: {reports}")
            if stamp is not None and "JKX reusing compiled geometry" not in log and stamp != before.stat().st_mtime_ns:
                raise ValueError(f"Unexpected recompile of {name}")
            stem, hashes = _prepared_grid(directory, name)
            result.update(scene=digest, generation=directory.name, grid=hashes[f"maps/{name}.lightgridpack"],
                          geometry_reused=stamp is not None, metadata=str(stem.with_suffix(".lightgrid")))
            summary["maps"][name] = result
            (reports / "summary.json").write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8")
            print(name, result["seconds"], result["grid"], flush=True)
    build_lighting(reports / "grids.pk4", names, setup)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--profile", type=Path, required=True)
    parser.add_argument("--previous", type=Path, help="Retained profile with identical compiler inputs")
    args = parser.parse_args()
    for path in (args.profile, args.previous):
        if path and resolved_root(SCRATCH) not in resolved_root(path).parents:
            parser.error("Use a retained converter scratch profile")
    reports = ROOT / ".tmp/jkx/release-grids" / datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S.%fZ")
    reports.mkdir(parents=True)
    print(reports, flush=True)
    prepare(resolved_root(args.profile), resolved_root(args.q4),
            resolved_root(args.previous) if args.previous else None, reports)
