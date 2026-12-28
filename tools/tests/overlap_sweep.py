#!/usr/bin/env python3
# Copyright (C) 2026 JKX
"""Prepare or summarize a fixed-camera JKX light-overlap timing sweep."""

import argparse
import json
import math
from pathlib import Path
import re

from area_sweep import MAP_NAME, POSE, VIEW_LIGHTS, timing_stats


MARKER = re.compile(r"(?m)^JKX_OVERLAP (begin|end) (\d+)\s*$")


def load_fixture(path):
    fixture = json.loads(path.read_text(encoding="utf-8"))
    eye, view_origin, angles = (fixture[key] for key in ("eye", "view_origin", "angles"))
    for vector in (eye, view_origin, angles):
        if (not isinstance(vector, list) or len(vector) != 3
                or any(type(value) not in (int, float) or not -100000 <= value <= 100000 for value in vector)):
            raise ValueError("expected finite eye, setviewpos origin and angle vectors")
    cases = fixture["cases"]
    if not isinstance(cases, list) or not cases:
        raise ValueError("expected at least one overlap case")
    counts = set()
    maps = set()
    for case in cases:
        count, name = case["lights"], case["map"]
        if type(count) is not int or not 0 <= count <= 25 or count in counts:
            raise ValueError("expected distinct light counts between 0 and 25")
        if not isinstance(name, str) or not MAP_NAME.fullmatch(name) or name in maps:
            raise ValueError("expected distinct portable map names")
        counts.add(count)
        maps.add(name)
    return eye, view_origin, angles, cases


def build_cfg(view_origin, angles, cases, samples):
    pose = " ".join(f"{value:g}" for value in view_origin + angles)
    commands = [
        "set r_rendererMetrics 1", "set r_rendererGpuTimers 0", "set r_swapInterval 0",
        "set com_maxfps 0", "set r_useLightGrid 0", "set r_lightGridPreload 0",
        "set r_showViewLightsInterval 1",
    ]
    for case in cases:
        count = case["lights"]
        commands.extend((
            f"echo JKX_OVERLAP begin {count}", "set g_stopTime 0", f'map "{case["map"]}"',
            "wait 120", "noclip", f"setviewpos {pose}", "wait 6", "set g_stopTime 1",
            "r_showViewLights 2", "wait 2", "r_showViewLights 0", "wait 120", "viewpos",
            f"wait {samples}", "viewpos", f'rendererBenchmarkCapture "logs/jkx-overlap-{count}.csv"',
            f"echo JKX_OVERLAP end {count}",
        ))
    return "\n".join(commands + ["quit", ""])


def summarize(log, eye, angles, cases, samples):
    text = log.read_text(encoding="utf-8", errors="replace")
    if re.search(r"(?mi)^(?:ERROR:|FATAL:)", text):
        raise ValueError("engine reported a failure")
    if ("actualSamples=8" not in text
            or not re.search(r"effective=SMAA1xMedium[^\n]*source=_postProcessAlbedo2\(1920x1080\)", text)):
        raise ValueError("expected a 1920x1080 framebuffer with 8x MSAA and SMAA medium")
    markers = list(MARKER.finditer(text))
    expected = [(kind, str(case["lights"])) for case in cases for kind in ("begin", "end")]
    if [marker.groups() for marker in markers] != expected:
        raise ValueError("missing, repeated, or out-of-order overlap markers")
    results = []
    for index, case in enumerate(cases):
        count = case["lights"]
        section = text[markers[2 * index].end():markers[2 * index + 1].start()]
        lights = VIEW_LIGHTS.findall(section)
        if not lights or int(lights[-1][2]) != count:
            raise ValueError(f"{count} lights: renderer reported a different visible count")
        if math.dist(tuple(map(float, lights[-1][0].split())), eye) > 2:
            raise ValueError(f"{count} lights: renderer eye differs from the fixture")
        poses = POSE.findall(section)
        if len(poses) != 2 or poses[0] != poses[1]:
            raise ValueError(f"{count} lights: camera changed during timing")
        if math.dist(tuple(map(float, poses[0][0].split())), eye) > 2:
            raise ValueError(f"{count} lights: timing eye differs from the fixture")
        actual_angles = tuple(map(float, poses[0][1].split()))
        if any(abs((actual - target + 180) % 360 - 180) > 1 for actual, target in zip(actual_angles, angles)):
            raise ValueError(f"{count} lights: camera angles differ from the fixture")
        trace = f"jkx-overlap-{count}.csv"
        if not re.search(rf"(?m)^Renderer timing trace: \d+ samples written to logs/{re.escape(trace)}\s*$", section):
            raise ValueError(f"{count} lights: timing trace was not written")
        result = timing_stats(log.parent / trace, samples)
        result.update(lights=count, map=case["map"], average_fps=1000 / result["mean_ms"])
        results.append(result)
    return results


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("fixture", type=Path)
    parser.add_argument("--samples", type=int, choices=range(30, 241), metavar="30-240", default=128)
    action = parser.add_mutually_exclusive_group(required=True)
    action.add_argument("--write-cfg", type=Path)
    action.add_argument("--read-log", type=Path)
    args = parser.parse_args()
    try:
        eye, view_origin, angles, cases = load_fixture(args.fixture)
        if args.write_cfg is not None:
            args.write_cfg.write_text(build_cfg(view_origin, angles, cases, args.samples), encoding="ascii")
        else:
            results = summarize(args.read_log, eye, angles, cases, args.samples)
            print(json.dumps({"metric": "engine CPU frame time", "cases": results}, indent=2))
    except (OSError, KeyError, TypeError, ValueError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
