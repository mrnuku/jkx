#!/usr/bin/env python3
# Copyright (C) 2026 JKX
"""Compile and measure one opt-in Bespin layout against an existing frozen grid.

The JSON fixture pins source_map_sha256, grid_sha256 (.lightgrid and
.lightgridpack), and views outdoor/atrium/corridor (eye, view_origin, angles).
Validate/qualify also take route (view_origin, angles, waypoints, minimum_legs).
Waypoints are player origins on the same walkable floor, in traversal order.
The first waypoint is the first destination, not the starting pose.
"""

import argparse
from contextlib import contextmanager
import hashlib
import json
import math
import os
from pathlib import Path
import re
import subprocess
import sys
import time

import overlap_presentmon as timing
from area_sweep import POSE, PROC_AREAS, VIEW_LIGHTS, verify_packed_grid


DRIVER = timing.DRIVER
HASH = DRIVER["sha256_file"]
GRIDS = (".lightgrid", ".lightgridpack")
MAP_INPUTS = (".map", ".proc", ".cm", ".entities.json", *GRIDS)
MAP_OUTPUTS = (".map", ".proc", ".cm", ".entities.json", ".script", ".lin", ".lightgridpack")
LIGHT_SURFACES = re.compile(r"surfs\(l=(\d+) g=(\d+) t=(\d+)\) shadowSurfs\(l=(\d+) g=(\d+)\)")
ROUTE = re.compile(r"(?m)^JKX_BESPIN_ROUTE (ready|end) legs=(\d+) distance=([\d.]+)\s*$")
STEM = re.compile(r"[a-z][a-z0-9_]{0,63}")
DIGEST = re.compile(r"[0-9a-f]{64}")


def expect(condition, message):
    if not condition:
        raise ValueError(message)


def read_bounded(path, maximum):
    DRIVER["require_file"](path)
    expect(path.stat().st_size <= maximum, f"Input too large: {path}")
    return path.read_bytes()


def unused(path):
    expect(path.resolve() == path and not path.exists(), f"Existing or redirected output: {path}")


def vector(value):
    expect(isinstance(value, list) and len(value) == 3 and
           all(type(number) in (int, float) and -100000 <= number <= 100000 for number in value),
           "Expected three finite bounded coordinates")
    return value


def load_fixture(path, mode):
    fixture = json.loads(read_bounded(path, 65536))
    expect(fixture["version"] == 1 and DIGEST.fullmatch(fixture["source_map_sha256"]),
           "Expected fixture version 1 and source MAP SHA-256")
    grids = fixture["grid_sha256"]
    expect(set(grids) == set(GRIDS) and all(DIGEST.fullmatch(value) for value in grids.values()),
           "Expected frozen metadata and pack SHA-256 hashes")
    views = fixture["views"]
    expect(set(views) == {"outdoor", "atrium", "corridor"}, "Expected outdoor, atrium and corridor views")
    for view in views.values():
        for key in ("eye", "view_origin", "angles"):
            vector(view[key])
    route = fixture.get("route")
    if mode in ("validate", "qualify"):
        expect(isinstance(route, dict), "This mode requires a walking route")
        vector(route["view_origin"])
        vector(route["angles"])
        waypoints = route["waypoints"]
        expect(isinstance(waypoints, list) and 2 <= len(waypoints) <= 16, "Expected 2–16 route destinations")
        for point in waypoints:
            vector(point)
        expect(all(math.dist(a[:2], b[:2]) >= 48 for a, b in zip(waypoints, waypoints[1:] + waypoints[:1])) and
               math.dist(route["view_origin"][:2], waypoints[0][:2]) >= 48,
               "Consecutive route destinations must be separated by at least 48 horizontal units")
        expect(type(route["minimum_legs"]) is int and 1 <= route["minimum_legs"] <= 64,
               "Invalid route minimum_legs")
    return fixture


def coordinates(values):
    return " ".join(f"{value:.8g}" for value in values)


def route_script(route):
    destinations = "\n".join(f"        if (leg == {i}) {{ target = '{coordinates(point)}'; }}"
                             for i, point in enumerate(route["waypoints"]))
    return f"""
float jkxBespinWalking;
float jkxBespinLegs;
float jkxBespinDistance;
void jkxBespinWalkReady() {{
    sys.println("JKX_BESPIN_ROUTE ready legs=" + jkxBespinLegs + " distance=" + jkxBespinDistance);
}}
void jkxBespinStopWalking() {{
    jkxBespinWalking = 0;
}}
void jkxBespinWalk() {{
    entity player = sys.getEntity("*0");
    vector previous = player.getOrigin();
    vector position;
    vector target;
    vector delta;
    vector aim;
    float leg = 0;
    jkxBespinLegs = 0;
    jkxBespinDistance = 0;
    jkxBespinWalking = 1;
    while (jkxBespinWalking) {{
{destinations}
        position = player.getOrigin();
        delta = position - previous;
        delta_z = 0;
        jkxBespinDistance += sys.vecLength(delta);
        previous = position;
        delta = target - position;
        delta_z = 0;
        if (sys.vecLength(delta) < 18) {{
            jkxBespinLegs++;
            leg++;
            if (leg >= {len(route["waypoints"])}) {{ leg = 0; }}
        }} else {{
            aim = sys.VecToAngles(delta);
            player.setViewAngles(aim);
        }}
        sys.wait(0.10);
    }}
    sys.println("JKX_BESPIN_ROUTE end legs=" + jkxBespinLegs + " distance=" + jkxBespinDistance);
}}
""".encode("ascii")


def phases_for(fixture, mode):
    names = ("outdoor", "atrium") if mode == "screen" else ("outdoor", "atrium", "corridor")
    repeats = 2 if mode == "qualify" else 1
    phases = [(name, fixture["views"][name], False, 20 if mode == "qualify" else 10)
              for name in names for _ in range(repeats)]
    if mode in ("validate", "qualify"):
        phases.extend(("route", fixture["route"], True, 30) for _ in range(repeats))
    return phases


def write_configs(directory, relative, scene, phases):
    directory.mkdir(parents=True, exist_ok=False)
    for i, (_, pose, walking, _) in enumerate(phases):
        prefix = ["set r_useLightGrid 1", "set r_lightGridPreload 1", "set developer 1",
                  f"devmap {scene}", "wait 120", "set developer 0", "noclip"] if i == 0 else []
        commands = prefix + ["set g_stopTime 0",
                             "setviewpos " + coordinates(pose["view_origin"] + pose["angles"]), "wait 6"]
        if walking:
            if not phases[i - 1][2]:
                commands.append("noclip")
        else:
            commands.append("set g_stopTime 1")
        commands.extend(("r_showViewLights 3", "wait 2", "r_showViewLights 0"))
        if walking:
            commands.extend(("call jkxBespinWalk", "openq4_testInput 90000 forward 80"))
        commands.append("wait 120")
        if walking:
            commands.extend(("call jkxBespinWalkReady", "wait 1"))
        commands.extend(("viewpos", f"echo {timing.READY} {i}", f'exec "{relative}/gate-{i}.cfg"'))
        (directory / f"case-{i}.cfg").write_text("\n".join((*commands, "")), encoding="ascii")
        gate = f'{relative}/gate-{i}.cfg'
        (directory / f"gate-{i}.cfg").write_text(f'wait 240\nexec "{gate}"\n', encoding="ascii")


def release(directory, relative, index, walking, more):
    if not walking:
        timing.release_gate(directory, relative, index, index, more)
        return
    gate = directory / f"gate-{index}.cfg"
    temp = gate.with_suffix(".new")
    advance = f'exec "{relative}/case-{index + 1}.cfg"' if more else "quit"
    with temp.open("x", encoding="ascii") as stream:
        stream.write(f"openq4_testInput 0\ncall jkxBespinStopWalking\nwait 30\nviewpos\n"
                     f"echo {timing.END} {index}\n{advance}\n")
    # Same short Windows file sharing retry as the overlap driver's static gate.
    for attempt in range(10):
        try:
            temp.replace(gate)
            return
        except PermissionError:
            if attempt == 9:
                raise
            time.sleep(0.025)


def proc_geometry(path):
    contents = read_bounded(path, 128 * 1024 * 1024)
    # dmap writes models, interAreaPortals and nodes before any shadow model.
    geometry, delimiter, shadows = contents.partition(b"\nshadowModel {")
    expect(not delimiter or re.fullmatch(rb"(?:shadowModel \{[^{}]*\}\s*)+", delimiter[1:] + shadows),
           f"Unexpected data after the first shadow model: {path}")
    areas = re.search(PROC_AREAS.pattern, geometry, re.M)
    area_count = int(areas[1]) if areas else 1
    models = re.findall(rb'^model \{ /\* name = \*/ "_area(\d+)"', geometry, re.M)
    nodes = re.search(rb"^nodes \{", geometry, re.M)
    # The native writer omits both tables for a single-area world.
    expect(1 <= area_count <= 512 and sorted(map(int, models)) == list(range(area_count)) and
           ((areas is None and nodes is None) or (areas is not None and area_count > 1 and nodes is not None)),
           f"Missing or invalid native area models or tables: {path}")
    return hashlib.sha256(geometry.rstrip()).hexdigest(), area_count


@contextmanager
def candidate_slots(profile, outputs, keep):
    lease = profile / ".bespin-layout-benchmark.lock"
    with lease.open("x", encoding="ascii") as stream:
        stream.write(f"{os.getpid()}\n")
    success = False
    try:
        for path in outputs:
            unused(path)
        try:
            yield
            success = True
        finally:
            if not success or not keep:
                for path in outputs:
                    path.unlink(missing_ok=True)
    finally:
        lease.unlink()


def section_results(log, phases, results, scene, area_count):
    markers = list(re.finditer(rf"(?m)^({timing.READY}|{timing.END}) (\d+)[ \t]*$", log))
    expected = [(kind, str(i)) for i in range(len(phases)) for kind in (timing.READY, timing.END)]
    expect([match.groups() for match in markers] == expected, "Missing or misordered benchmark gates")
    verify_packed_grid(log[:markers[0].start()], scene, area_count)
    offset = 0
    for i, ((name, pose, walking, _), result) in enumerate(zip(phases, results, strict=True)):
        end = markers[2 * i + 1].end()
        section = log[offset:end]
        offset = end
        lights = list(VIEW_LIGHTS.finditer(section))
        expect(lights and 0 <= int(lights[-1][2]) < area_count, f"{name}: missing native view diagnostics")
        snapshot = lights[-1]
        surfaces = LIGHT_SURFACES.findall(section[snapshot.end():])
        submitted = int(snapshot[3])
        expect(len(surfaces) == submitted, f"{name}: incomplete renderer interaction snapshot")
        if walking:
            receipt = ROUTE.findall(section)
            poses = POSE.findall(section)
            expect(len(poses) == 2 and [row[0] for row in receipt] == ["ready", "end"],
                   "Walking route lacks start/end receipts")
            legs = int(receipt[1][1]) - int(receipt[0][1])
            distance = float(receipt[1][2]) - float(receipt[0][2])
            expect(legs >= pose["minimum_legs"] and distance >= 30 * pose["minimum_legs"],
                   "Walking route did not reach its destinations during capture")
            result.update(movement_legs=legs, movement_units=distance)
        else:
            timing.validate_pose(section, submitted, pose["eye"], pose["angles"])
        result.update(phase=name, snapshot_area=int(snapshot[2]), submitted_lights_snapshot=submitted,
                      receiver_surfaces_snapshot=sum(sum(map(int, row[:3])) for row in surfaces),
                      shadow_surfaces_snapshot=sum(sum(map(int, row[3:])) for row in surfaces))
    return results


def run(args):
    expect(os.name == "nt", "Live PresentMon acquisition requires Windows")
    fixture = load_fixture(args.fixture, args.mode)
    profile = DRIVER["resolved_root"](args.profile)
    expect(profile.parent == timing.PROFILE_ROOT.resolve(strict=True), "Use a dedicated JKX test profile")
    runtime = DRIVER["resolved_root"](args.runtime)
    expect(runtime == timing.ROOT / "builddir", "Use the stable builddir Release runtime")
    q4 = DRIVER["resolved_root"](args.q4)
    client = runtime / "jkx.exe"
    presentmon = args.presentmon.resolve(strict=True)
    expect(args.source != args.output and all(STEM.fullmatch(value) for value in (args.source, args.output)),
           "Use different portable baseline and candidate stems")
    paths = [args.bsp.resolve(strict=True), args.layout.resolve(strict=True)]
    for path in [client, presentmon, q4 / "q4base/pak001.pk4", *paths]:
        DRIVER["require_file"](path)
    game = profile / "jkx"
    maps = DRIVER["resolved_root"](game / "maps/q3convert")
    materials = DRIVER["resolved_root"](game / "materials/jk2")
    source = maps / args.source
    output = maps / args.output
    scene = f"q3convert/{args.output}"
    label = f"{args.output}-budget"
    relative = f"configs/{label}"
    configs = game / relative
    logs = game / "logs"
    expect(logs.resolve() == logs, f"Redirected logs directory: {logs}")
    logs.mkdir(exist_ok=True)
    engine_log = logs / f"{label}.log"
    process_log = profile / f"{label}-process.log"
    result_path = profile / f"{label}.json"
    phases = phases_for(fixture, args.mode)
    captures = [(logs / f"{label}-{i}.csv", logs / f"{label}-{i}-presentmon.log") for i in range(len(phases))]
    compile_label = f"{label}-compile"
    compile_engine = logs / f"{compile_label}.log"
    compile_process = profile / f"{compile_label}-process.log"
    for path in (configs, engine_log, process_log, result_path, compile_engine, compile_process,
                 *(path for pair in captures for path in pair)):
        unused(path)
    for root in (runtime, q4):
        for stem in (args.source, args.output):
            DRIVER["verify_empty_slots"](root, stem)
    DRIVER["verify_empty_slots"](profile, args.output)
    originals = [source.with_suffix(ext) for ext in MAP_INPUTS]
    if source.with_suffix(".script").exists():
        originals.append(source.with_suffix(".script"))
    for path in originals:
        DRIVER["require_file"](path)
    identities = {path: HASH(path) for path in (*originals, *paths, client, presentmon, args.fixture.resolve())}
    expect(identities[source.with_suffix(".map")] == fixture["source_map_sha256"] and
           all(identities[source.with_suffix(ext)] == fixture["grid_sha256"][ext] for ext in GRIDS),
           "Baseline scene or frozen grid differs from the fixture")
    baseline_geometry, areas = proc_geometry(source.with_suffix(".proc"))
    outputs = [output.with_suffix(ext) for ext in MAP_OUTPUTS]
    outputs.extend((maps / f"{args.output}.map.pending", maps / f"{args.output}.entities.json.pending",
                    maps / f"{args.output}.script.pending"))
    material = materials / f"{args.output}_direct_lights.mtr"
    outputs.extend((material, material.with_suffix(".mtr.pending")))
    with candidate_slots(profile, outputs, args.keep_candidate):
        cache = (timing.ROOT / ".tmp/jkx/runtime-cache").resolve()
        expect(cache.is_relative_to((timing.ROOT / ".tmp").resolve()), "Shared cache must be project-local")
        operation = "light-layout-recipe-refresh" if args.recipe else "light-layout-refresh"
        compile_log = DRIVER["native_run"](
            client, runtime, q4, profile, cache, compile_label,
            ["+jkxQ3Convert", operation, *map(str, paths), args.source, args.output,
             "+dmap", "savePath", "shadowOpt", "1", "noAAS", f"maps/{scene}"], args.timeout)
        expect(not timing.FATAL.search(compile_log) and
               not re.search(r"\*{3,}\s+leaked", compile_log, re.I) and
               all(receipt in compile_log for receipt in
                   (f"jkxQ3Convert: wrote Bespin direct layout maps/{scene}.map",
                    "dmap output root: fs_savepath", "shadowOpt = 1", "seconds to create collision map")),
               "Native refresh or isolated shadow compilation did not finish cleanly")
        DRIVER["verify_empty_slots"](runtime, args.output)
        for ext in (".map", ".proc", ".cm", ".entities.json"):
            DRIVER["require_file"](output.with_suffix(ext))
        DRIVER["require_file"](material)
        expect(proc_geometry(output.with_suffix(".proc")) == (baseline_geometry, areas),
               "Candidate changed non-shadow PROC geometry or native area data")
        expect(HASH(output.with_suffix(".entities.json")) == identities[source.with_suffix(".entities.json")],
               "Candidate provenance differs from source")
        pack = output.with_suffix(".lightgridpack")
        # Pack headers admit aliases with identical native area layouts. No loose fallback.
        os.link(source.with_suffix(".lightgridpack"), pack)
        candidate = {path: HASH(path) for path in (*[output.with_suffix(ext) for ext in
                    (".map", ".proc", ".cm", ".entities.json")], material, pack)}
        expect(candidate[pack] == fixture["grid_sha256"][".lightgridpack"], "Candidate grid identity changed")
        script = output.with_suffix(".script")
        original_script = read_bounded(script, 4 * 1024 * 1024) if script.exists() else None
        source_script_hash = identities.get(source.with_suffix(".script"))
        expect((HASH(script) if original_script is not None else None) == source_script_hash,
               "Candidate script differs from the source")
        route_required = any(phase[2] for phase in phases)
        try:
            if route_required:
                script.write_bytes((original_script or b"") + route_script(fixture["route"]))
            write_configs(configs, relative, scene, phases)
            command, roots = timing.engine_command(client, runtime, q4, profile, relative, label)
            results = []
            with process_log.open("xb") as log:
                engine = subprocess.Popen(command, cwd=runtime, stdout=log, stderr=subprocess.STDOUT,
                                          creationflags=subprocess.CREATE_NO_WINDOW)
                try:
                    for i, (_, _, walking, seconds) in enumerate(phases):
                        timing.await_ready(engine_log, engine, i, args.timeout)
                        csv_path, report = captures[i]
                        result = timing.capture_once(presentmon, engine, csv_path, report, seconds,
                                                     f"JKXBespin-{engine.pid}-{i}", False, False, engine_log)
                        result["csv_sha256"] = HASH(csv_path)
                        results.append(result)
                        release(configs, relative, i, walking, i + 1 < len(phases))
                    expect(engine.wait(args.timeout) == 0, "Client returned an error")
                finally:
                    timing.stop(engine)
        finally:
            if route_required:
                if original_script is None:
                    script.unlink(missing_ok=True)
                else:
                    script.write_bytes(original_script)
        log = read_bounded(engine_log, 32 * 1024 * 1024).decode("utf-8", errors="replace").replace("\r\n", "\n")
        expect(not timing.FATAL.search(log) and timing.QUALITY.search(log) and "actualSamples=8" in log and
               re.search(rf"(?m)^Map: {re.escape(scene)}\s*$", log), "Missing expected framebuffer, AA or map receipt")
        receipts = dict(DRIVER["FS_PATH"].findall(log))
        expect(receipts.get("fs_game") == "jkx" and
               all(receipts.get(key) and Path(receipts[key]).resolve() == value for key, value in roots.items()),
               "Unexpected filesystem roots in benchmark")
        module = DRIVER["selected_game_module"](log, runtime)
        expect(module == DRIVER["selected_game_module"](compile_log, runtime), "Game module changed between phases")
        expect(all(HASH(path) == value for path, value in (identities | candidate).items()),
               "An input, frozen grid or compiled candidate changed during acquisition")
        result = {"version": 1, "mode": args.mode, "scene": scene, "grid_sha256": fixture["grid_sha256"],
                  "input_sha256": {str(path): value for path, value in identities.items()},
                  "candidate_sha256": {path.name: value for path, value in candidate.items()},
                  "game_module_sha256": HASH(module), "candidate_retained": args.keep_candidate,
                  "engine_log_sha256": HASH(engine_log),
                  "captures": section_results(log, phases, results, scene, areas)}
        with result_path.open("x", encoding="utf-8") as stream:
            json.dump(result, stream, indent=2, sort_keys=True)
            stream.write("\n")
        print(result_path)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("fixture", type=Path)
    parser.add_argument("--profile", type=Path, required=True)
    parser.add_argument("--source", required=True, help="existing bake-only Bespin baseline stem")
    parser.add_argument("--output", required=True, help="unused candidate stem")
    parser.add_argument("--bsp", type=Path, required=True, help="retail ffa_bespin BSP extracted locally")
    parser.add_argument("--layout", type=Path, required=True)
    parser.add_argument("--recipe", action="store_true", help="interpret layout as a native recipe")
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--runtime", type=Path, default=timing.ROOT / "builddir")
    parser.add_argument("--presentmon", type=Path, default=timing.PRESENTMON)
    parser.add_argument("--mode", choices=("baseline", "screen", "validate", "qualify"), default="screen")
    parser.add_argument("--timeout", type=int, choices=range(10, 601), default=120, metavar="10-600")
    parser.add_argument("--keep-candidate", action="store_true", help="retain the measured scene in the test profile")
    args = parser.parse_args()
    try:
        run(args)
    except (OSError, KeyError, TypeError, ValueError, RuntimeError, subprocess.SubprocessError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
