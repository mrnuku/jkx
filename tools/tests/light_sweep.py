#!/usr/bin/env python3
# Copyright (C) 2026 JKX
"""Generate and verify a fixed-camera JKX per-light diagnostic."""

import argparse
import csv
import hashlib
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

SOURCE = re.compile(r"(?m)^JKX_LIGHT_SWEEP_SOURCE handle=(\d+) name_hex=([0-9a-f]*)$")
MAP_ENTITY = re.compile(r'(?m)^\{\n((?:"[^"\n]*" "[^"\n]*"\n)+)\}')
MAP_FIELD = re.compile(r'(?m)^"([^"\n]*)" "([^"\n]*)"$')


def attribute_rows(map_path, text, source_log, rows):
    maps = re.findall(r"(?m)^Map: ([A-Za-z0-9_/-]+)$", text)
    if len(maps) != 1 or map_path.name != Path(maps[0]).name + ".map":
        raise ValueError("MAP filename does not match the logged map")
    data = map_path.read_bytes()
    map_lights = {}
    for block in MAP_ENTITY.findall(data.decode("utf-8").replace("\r\n", "\n")):
        fields = dict(MAP_FIELD.findall(block))
        if fields.get("classname") == "light" and fields.get("name"):
            map_lights.setdefault(fields["name"].casefold(), []).append(fields)
    if not map_lights:
        raise ValueError("MAP contains no named converted light entities")
    source_names = {}
    for handle, hex_name in SOURCE.findall(source_log):
        name = bytes.fromhex(hex_name).decode("utf-8", errors="replace")
        source_names.setdefault(int(handle), []).append(name)
    if not source_names:
        raise ValueError("sweep has no game-side light ownership receipts")
    results = []
    for row in rows[1:]:
        handle = int(row["handle"])
        names = source_names.get(handle, [])
        entry = {"handle": handle, "visible_lights": int(row["visible_lights"]),
                 "interactions": int(row["interactions"]), "shadow_triangles": int(row["shadow_triangles"])}
        if len(names) != 1:
            entry["status"] = "ambiguous_handle" if names else "unowned"
        else:
            entry["entity_name"] = names[0]
            candidates = map_lights.get(names[0].casefold(), [])
            if len(candidates) != 1 or candidates[0]["name"] != names[0]:
                entry["status"] = "ambiguous_map_name" if candidates else "runtime_only"
            else:
                fields = candidates[0]
                entry.update(status="matched", source_entity=fields.get("q3_source_entity"),
                             surface=fields.get("surface_light") == "1",
                             group=fields.get("light_group"), parent_light=fields.get("parent_light"))
        results.append(entry)
    return {"map": maps[0], "map_sha256": hashlib.sha256(data).hexdigest(), "lights": results}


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
        "set r_surfaceLights 1", "set r_untaggedLights 1", "set r_subLights 1",
        "set r_useLightGrid 1", "set r_lightGridPreload 1",
        "set r_swapInterval 0", "set com_maxfps 0",
        f"map {map_name}", "wait 120", "noclip", "notarget",
        f"setviewpos {position}", "wait 12", "viewpos", "jkxPrepareLightSweep", "wait 8",
        f'sweepRenderLights "{REPORT}" {maximum}', f"wait {maximum + 120}",
        "set g_stopTime 0", "quit", "",
    ))


def verify(log_path, expected_lights, map_path=None, attribution_path=None):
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
    summary = {
        "lights": lights,
        "visible_from_camera": sum(visible),
        "maximum_interactions": max(int(row["interactions"]) for row in rows[1:]),
        "maximum_shadow_triangles": max(int(row["shadow_triangles"]) for row in rows[1:]),
        "removed_npcs": int(prepared[0][1]),
        "removed_attachments": int(prepared[0][2]),
        "removed_projectiles": int(prepared[0][3]),
        "removed_spawners": int(prepared[0][4]),
    }

    if map_path is not None:
        attribution = attribute_rows(map_path, text, text[prepared[0].end():starts[0].start()], rows)
        with attribution_path.open("x", encoding="utf-8") as stream:
            json.dump(attribution, stream, indent=2)
            stream.write("\n")
        summary["attributed_lights"] = sum(row["status"] == "matched" for row in attribution["lights"])
    return summary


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
    validate.add_argument("--map-file", type=Path)
    validate.add_argument("--write-attribution", type=Path)
    args = parser.parse_args()
    try:
        if args.command == "write-cfg":
            args.cfg.write_text(build_cfg(args.map, args.pose, args.maximum_lights), encoding="ascii")
        else:
            if not 1 <= args.expect_lights <= 4096:
                raise ValueError("expected light count must be 1..4096")
            if (args.map_file is None) != (args.write_attribution is None):
                raise ValueError("--map-file and --write-attribution must be supplied together")
            print(json.dumps(verify(args.log, args.expect_lights, args.map_file, args.write_attribution), indent=2))
    except (KeyError, OSError, ValueError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
