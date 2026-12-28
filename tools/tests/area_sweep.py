#!/usr/bin/env python3
# Copyright (C) 2026 JKX
"""Prepare and summarize a one-session JKX area rotation benchmark."""

import argparse
import csv
import hashlib
import json
import math
from pathlib import Path
import re
import statistics


VIEW_LIGHTS = re.compile(
    r"ViewLights frame=\d+ origin=\(([^)]+)\) area=(-?\d+) affecting=\d+ visible=(\d+)"
)
MARKER = re.compile(r"(?m)^JKX_AREA_SWEEP (begin|end) (\d+)\s*$")
POSE = re.compile(r"origin: \(([^)]+)\) angles: \(([^)]+)\)")
MAP_NAME = re.compile(r"[A-Za-z0-9_-]+(?:/[A-Za-z0-9_-]+)*")
PROC_AREAS = re.compile(rb"^interAreaPortals\s*\{\s*/\*\s*numAreas\s*=\s*\*/\s*(\d+)")


def load_views(path, proc):
    document = json.loads(path.read_text(encoding="utf-8"))
    if not isinstance(document, dict) or not isinstance(document.get("views"), list):
        raise ValueError("expected a map, area count and views")
    map_name = document.get("map")
    if not isinstance(map_name, str) or not MAP_NAME.fullmatch(map_name):
        raise ValueError("invalid map name")
    area_count = document.get("area_count")
    views = document["views"]
    if type(area_count) is not int or not 1 <= area_count <= 512 or len(views) != area_count:
        raise ValueError("expected exactly one view per native area")
    for view in views:
        if not isinstance(view, dict) or type(view.get("area")) is not int:
            raise ValueError("invalid view area")
        for key in ("eye", "angles"):
            vector = view.get(key)
            if (not isinstance(vector, list) or len(vector) != 3
                    or any(type(value) not in (int, float) or not -100000 <= value <= 100000 for value in vector)):
                raise ValueError(f"invalid {key} vector")
    if sorted(view["area"] for view in views) != list(range(area_count)):
        raise ValueError("view areas must uniquely cover every native area")
    with proc.open("rb") as stream:
        actual = next((match for line in stream if (match := PROC_AREAS.match(line))), None)
        if actual is None or int(actual[1]) != area_count:
            raise ValueError("native PROC area count differs from the manifest")
        stream.seek(0)
        if hashlib.file_digest(stream, "sha256").hexdigest() != document.get("proc_sha256"):
            raise ValueError("native PROC identity differs from the manifest")
    return map_name, views


def build_cfg(map_name, views, samples, require_grid=False):
    # Keep metrics on for the native timing ring. Light diagnostics only run
    # before warm-up, because per-frame logging changes the workload.
    commands = [
        "set r_rendererMetrics 1", "set r_rendererGpuTimers 0", "set r_swapInterval 0",
        "set com_maxfps 0", "set r_showViewLightsInterval 1",
    ]
    if require_grid:
        commands.extend(("set developer 1", "set r_useLightGrid 1", "set r_lightGridPreload 1"))
    commands.extend((f"map {map_name}", "wait 120"))
    if require_grid:
        commands.append("set developer 0")
    commands.extend(("noclip", "notarget"))
    for view in views:
        area = view["area"]
        pose = " ".join(f"{value:g}" for value in view["eye"] + view["angles"])
        commands.extend((
            f"echo JKX_AREA_SWEEP begin {area}", f"setviewpos {pose}", "wait 6",
            "r_showViewLights 2", "wait 2", "r_showViewLights 0",
            "openq4_testInput 120000 yaw 60", "wait 120", "viewpos",
            f"wait {samples}", "viewpos",
            f'rendererBenchmarkCapture "logs/jkx-area-{area}.csv"',
            "openq4_testInput 0", f"echo JKX_AREA_SWEEP end {area}",
        ))
    return "\n".join(commands + ["quit", ""])


def timing_stats(path, samples):
    with path.open(encoding="utf-8", newline="") as stream:
        rows = list(csv.DictReader(stream))[-samples:]
    frames = [int(row["cpuFrame"]) for row in rows]
    times = sorted(int(row["cpuUs"]) / 1000 for row in rows)
    if (len(times) != samples or times[0] <= 0
            or any(b != a + 1 for a, b in zip(frames, frames[1:]))):
        raise ValueError(f"{path.name}: incomplete or discontinuous timing trace")
    return {
        "frames": len(times), "mean_ms": statistics.fmean(times),
        "p95_ms": times[math.ceil(.95 * len(times)) - 1],
        "p99_ms": times[math.ceil(.99 * len(times)) - 1],
    }


def verify_packed_grid(startup, map_name, area_count):
    map_path = re.escape(f"maps/{map_name}")
    setup = re.findall(rf"LightGrid setup for {map_path} ([^\r\n]+)", startup)
    policy = re.findall(rf"LightGrid load policy for {map_path}: ([^\r\n]+)", startup)
    if (len(setup) != 1 or not setup[0].startswith("used packed data in ")
            or len(policy) != 1 or not re.fullmatch(
                rf"preload 1, token \d+, preloaded, {area_count}/{area_count} areas resident", policy[0])):
        raise ValueError(f"{map_name}: expected one packed light-grid load with all {area_count} areas resident")


def summarize(log, views, samples, grid_map=None):
    text = log.read_text(encoding="utf-8", errors="replace")
    if re.search(r"(?mi)^(?:ERROR:|FATAL:)", text):
        raise ValueError("engine reported a failure")
    markers = list(MARKER.finditer(text))
    expected = [(kind, str(view["area"])) for view in views for kind in ("begin", "end")]
    if [marker.groups() for marker in markers] != expected:
        raise ValueError("missing, repeated, or out-of-order area markers")
    if grid_map is not None:
        verify_packed_grid(text[:markers[0].start()], grid_map, len(views))
    results = []
    for index, view in enumerate(views):
        area = view["area"]
        section = text[markers[2 * index].end():markers[2 * index + 1].start()]
        lights = list(VIEW_LIGHTS.finditer(section))
        # A queued renderer view can finish after the game sets the new pose.
        # The final light report and both timed poses must agree.
        if not lights or int(lights[-1][2]) != area:
            raise ValueError(f"area {area}: camera did not report the expected native area")
        camera = tuple(map(float, lights[-1][1].split()))
        if math.dist(camera, view["eye"]) > 2:
            raise ValueError(f"area {area}: camera position differs from the manifest")
        poses = POSE.findall(section)
        if len(poses) != 2 or poses[0][1] == poses[1][1]:
            raise ValueError(f"area {area}: could not verify camera rotation")
        if any(math.dist(tuple(map(float, pose[0].split())), camera) > 2 for pose in poses):
            raise ValueError(f"area {area}: camera moved during the timing interval")
        if not re.search(rf"(?m)^Renderer timing trace: \d+ samples written to logs/jkx-area-{area}\.csv\s*$", section):
            raise ValueError(f"area {area}: no timing trace was written")
        result = timing_stats(log.parent / f"jkx-area-{area}.csv", samples)
        result.update(area=area, camera=camera, visible_lights_snapshot=int(lights[-1][3]),
                      average_fps=1000 / result["mean_ms"])
        results.append(result)
    return results


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("manifest", type=Path)
    parser.add_argument("--proc", type=Path, required=True)
    parser.add_argument("--samples", type=int, default=128)
    parser.add_argument("--require-grid", action="store_true",
                        help="preload the packed light grid and require a full residency receipt")
    action = parser.add_mutually_exclusive_group(required=True)
    action.add_argument("--write-cfg", type=Path)
    action.add_argument("--read-log", type=Path)
    args = parser.parse_args()
    if not 30 <= args.samples <= 240:
        parser.error("--samples must be between 30 and 240")
    try:
        map_name, views = load_views(args.manifest, args.proc)
        if args.write_cfg:
            args.write_cfg.write_text(build_cfg(map_name, views, args.samples, args.require_grid), encoding="ascii")
        else:
            grid_map = map_name if args.require_grid else None
            print(json.dumps(summarize(args.read_log, views, args.samples, grid_map), indent=2))
    except (KeyError, OSError, ValueError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
