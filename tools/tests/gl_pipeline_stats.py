#!/usr/bin/env python3
# Copyright (C) 2026 JKX
"""Verify and summarize an opt-in OpenGL pipeline counter capture."""

import argparse
import json
from pathlib import Path
import re
import statistics


BEGIN = re.compile(r"(?m)^GL_PIPELINE_STATS begin mode=([12]) samples=(\d+)\s*$")
DONE = re.compile(r"(?m)^GL_PIPELINE_STATS done samples=(\d+)\s*$")
ROW = re.compile(
    r"(?m)^GL_PIPELINE_STATS sample=(\d+) scope=(frame|receiver|stencil) "
    r"batches=(\d+) fragment=(\d+) vertex=(\d+) primitives=(\d+) samples_passed=(\d+)\s*$"
)
FAILURE = re.compile(r"GL_PIPELINE_STATS (?:cancelled|unsupported|timed out|rejected)")


def summarize(text, mode, count):
    scopes = ("frame",) if mode == 1 else ("receiver", "stencil")
    if FAILURE.search(text) or BEGIN.findall(text) != [(str(mode), str(count))] or DONE.findall(text) != [str(count)]:
        raise ValueError("Expected one complete pipeline capture with the requested mode and sample count")
    rows = ROW.findall(text)
    expected = [(str(index), scope) for index in range(1, count + 1) for scope in scopes]
    if [row[:2] for row in rows] != expected:
        raise ValueError("Pipeline samples are missing, duplicate or out of order")
    values = {scope: [] for scope in scopes}
    for index, scope, *counters in rows:
        data = tuple(map(int, counters))
        if data[0] == 0 and any(data[1:]):
            raise ValueError(f"Unscoped driver counts in sample {index} for {scope}")
        if scope == "frame" and data[0] != 1:
            raise ValueError(f"Expected a single whole-frame bracket for sample {index}")
        values[scope].append(data)
    columns = ("batches", "fragment_invocations", "vertex_invocations", "primitives_submitted", "samples_passed")
    return {
        scope: {
            label: {"min": min(series), "mean": statistics.fmean(series), "max": max(series)}
            for label, series in zip(columns, zip(*samples), strict=True)
        }
        for scope, samples in values.items()
    }


def read_capture(path, mode, count):
    if not path.is_file() or path.stat().st_size > 32 * 1024 * 1024:
        raise ValueError(f"Missing or oversized renderer log: {path}")
    return summarize(path.read_text(encoding="utf-8", errors="replace"), mode, count)


def verify_stencil_pair(on, off):
    if (on["stencil"]["batches"]["min"] <= 0 or on["stencil"]["primitives_submitted"]["min"] <= 0 or
            any(metric["max"] != 0 for metric in off["stencil"].values()) or
            any(result["receiver"]["primitives_submitted"]["min"] <= 0 for result in (on, off))):
        raise ValueError("Expected receiver work in both cases and stencil geometry only in the shadow-on case")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("--mode", choices=("frame", "passes"), required=True)
    parser.add_argument("--samples", type=int, default=1)
    parser.add_argument("--shadow-off-log", type=Path, help="paired shadow-off capture from the same fixture and pose")
    args = parser.parse_args()
    try:
        if not 1 <= args.samples <= 256 or (args.shadow_off_log is not None and args.mode != "passes"):
            raise ValueError("Expected 1 to 256 samples; shadow pairing requires passes mode")
        mode = 1 if args.mode == "frame" else 2
        result = {"mode": args.mode, "samples": args.samples, "capture": read_capture(args.log, mode, args.samples)}
        if args.shadow_off_log is not None:
            result["shadow_off"] = read_capture(args.shadow_off_log, mode, args.samples)
            verify_stencil_pair(result["capture"], result["shadow_off"])
        print(json.dumps(result, indent=2))
    except (OSError, ValueError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
