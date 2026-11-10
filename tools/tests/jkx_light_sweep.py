#!/usr/bin/env python3
"""Generate and verify a fixed-camera JKX per-light diagnostic."""

import argparse
import csv
import json
import math
from pathlib import Path
import re


REPORT = "logs/jkx-light-sweep.csv"
MAP_NAME = re.compile(r"[A-Za-z0-9_-]+(?:/[A-Za-z0-9_-]+)*")
PREPARED = re.compile(
    r"(?m)^JKX_LIGHT_SWEEP_PREPARED npcs=(\d+) attachments=(\d+) projectiles=(\d+) "
    r"spawners=(\d+) remaining_npcs=0 frozen=1$"
)
START = re.compile(r"(?m)^LIGHT_SWEEP_START lights=(\d+) frames=(\d+)$")
DONE = re.compile(rf"(?m)^LIGHT_SWEEP_DONE rows=(\d+) file={re.escape(REPORT)}$")


def build_cfg(map_name, pose, maximum):
    if not MAP_NAME.fullmatch(map_name):
        raise ValueError("invalid map name")
    if not 1 <= maximum <= 4096:
        raise ValueError("maximum light count must be 1..4096")
    if len(pose) != 6 or any(not math.isfinite(value) or abs(value) > 100000 for value in pose):
        raise ValueError("camera requires six finite coordinates and angles")
    position = " ".join(f"{value:g}" for value in pose)
    return "\n".join((
        "set g_stopTime 0", "set r_singleLight -1", "set r_usePortals 0",
        "set r_jkxSurfaceLights 1", "set r_jkxUntaggedLights 1", "set r_jkxSubLights 1",
        "set r_useLightGrid 1", "set r_lightGridPreload 1",
        "set r_swapInterval 0", "set com_maxfps 0",
        f"map {map_name}", "wait 120", "noclip", "notarget",
        f"setviewpos {position}", "wait 12", "viewpos", "jkxPrepareLightSweep", "wait 8",
        f'sweepRenderLights "{REPORT}" {maximum}', f"wait {maximum + 120}",
        "set g_stopTime 0", "quit", "",
    ))


def verify(log_path, expected_lights):
    text = log_path.read_text(encoding="utf-8", errors="replace")
    if re.search(r"(?mi)^(?:ERROR:|FATAL:|LIGHT_SWEEP_CANCELLED)", text):
        raise ValueError("engine reported a failed sweep")
    prepared = list(PREPARED.finditer(text))
    starts = list(START.finditer(text))
    ends = list(DONE.finditer(text))
    if (len(prepared) != 1 or len(starts) != 1 or len(ends) != 1
            or not prepared[0].start() < starts[0].start() < ends[0].start()):
        raise ValueError("missing or repeated preparation, start or completion receipt")
    lights = int(starts[0][1])
    if lights != expected_lights or int(starts[0][2]) != lights + 1 or int(ends[0][1]) != lights + 1:
        raise ValueError("receipt does not cover the expected light count")
    with (log_path.parent / Path(REPORT).name).open(encoding="utf-8", newline="") as stream:
        rows = list(csv.DictReader(stream))
    if len(rows) != lights + 1:
        raise ValueError("CSV row count differs from the completion receipt")
    handles = [int(row["handle"]) for row in rows]
    frames = [int(row["frame"]) for row in rows]
    visible = [int(row["visible_lights"]) for row in rows]
    if (handles[0] != -1 or visible[0] != 0 or any(handle < 0 for handle in handles[1:])
            or len(set(handles)) != len(handles) or any(value not in (0, 1) for value in visible)
            or any(int(row["case"]) != index for index, row in enumerate(rows))
            or any(right != left + 1 for left, right in zip(frames, frames[1:]))):
        raise ValueError("CSV lacks a zero-light baseline or has repeated handles or discontinuous frames")
    return {
        "lights": lights,
        "visible_from_camera": sum(visible),
        "maximum_interactions": max(int(row["interactions"]) for row in rows[1:]),
        "maximum_shadow_triangles": max(int(row["shadow_triangles"]) for row in rows[1:]),
        "removed_npcs": int(prepared[0][1]),
        "removed_attachments": int(prepared[0][2]),
        "removed_projectiles": int(prepared[0][3]),
        "removed_spawners": int(prepared[0][4]),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    generate = commands.add_parser("write-cfg")
    generate.add_argument("map")
    generate.add_argument("cfg", type=Path)
    generate.add_argument("--pose", nargs=6, type=float, required=True)
    generate.add_argument("--maximum-lights", type=int, default=4096)
    validate = commands.add_parser("verify")
    validate.add_argument("log", type=Path)
    validate.add_argument("--expect-lights", type=int, required=True)
    args = parser.parse_args()
    try:
        if args.command == "write-cfg":
            args.cfg.write_text(build_cfg(args.map, args.pose, args.maximum_lights), encoding="ascii")
        else:
            if not 1 <= args.expect_lights <= 4096:
                raise ValueError("expected light count must be 1..4096")
            print(json.dumps(verify(args.log, args.expect_lights), indent=2))
    except (KeyError, OSError, ValueError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
