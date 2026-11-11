#!/usr/bin/env python3
"""Bake and reload an all-live compiled Kejim scene in a disposable JKX test profile."""

import argparse
import json
import os
from pathlib import Path
import re
import runpy
import sys


ROOT = Path(__file__).resolve().parents[2]
PROFILE_ROOT = ROOT / ".tmp/jkx/test-profiles"
DRIVER = runpy.run_path(str(ROOT / "tools/build/convert_kejim_campaign.py"))
SWEEP = runpy.run_path(str(ROOT / "tools/tests/jkx_light_sweep.py"))
MAP_STEM = re.compile(r"[a-z0-9_]+")
AREA_HEADER = re.compile(r"interAreaPortals\s*\{\s*/\* numAreas = \*/\s*(\d+)")
LIGHT_STATE = re.compile(r"(?m)^JKX_ALL_LIVE (before|after|reload) ([a-zA-Z0-9_]+) ([01])(?:\.0+)?$")
DIAGNOSTIC = rb'''
void jkxAllLiveAudit(string stage) {
    entity emitter;
    float index;
    for (index = 0; index < 4096; index++) {
        emitter = sys.getEntity("*" + index);
        if (emitter != $null_entity && emitter.getKey("classname") == "light" &&
            (emitter.getKey("q3_light_style") != "" || emitter.getKey("jkx_surface_light") == "1")) {
            sys.println("JKX_ALL_LIVE " + stage + " " + emitter.getName() + " " + emitter.isOn());
        }
    }
}
'''


def expect(condition, message):
    if not condition:
        raise RuntimeError(message)


def unused(path):
    expect(not path.exists() and not path.is_symlink(), f"Refusing existing output {path}")


def source_lights(path, expected_retained, expected_surface):
    states = {}
    counts = [0, 0]
    for block in SWEEP["MAP_ENTITY"].findall(path.read_text(encoding="utf-8")):
        fields = dict(SWEEP["MAP_FIELD"].findall(block))
        if fields.get("classname") != "light":
            continue
        retained = "q3_light_style" in fields
        surface = fields.get("jkx_surface_light") == "1"
        if not (retained or surface):
            continue
        name = fields.get("name", "")
        expect(not (retained and surface) and MAP_STEM.fullmatch(name) and name not in states,
               f"Ambiguous authored light {name!r}")
        expect(fields.get("jkx_bake_only", "0") == "0" and
               not fields.get("texture", "").endswith(("/jkx_bake_point", "/jkx_live_direct")),
               f"Not an all-live scene: {name}")
        states[name] = int(fields.get("start_off", "0") != "1")
        counts[int(surface)] += 1
    expect(counts == [expected_retained, expected_surface],
           f"Unexpected source light counts {counts}, expected {[expected_retained, expected_surface]}")
    return states


def check_light_states(log, phase, expected):
    rows = [(name, int(state)) for tag, name, state in LIGHT_STATE.findall(log) if tag == phase]
    observed = dict(rows)
    missing = sorted(set(expected) - observed.keys())
    extra = sorted(set(observed) - expected.keys())
    changed = sorted(name for name, state in observed.items() if name in expected and state != expected[name])
    expect(len(rows) == len(observed) and not missing and not extra and not changed,
           f"{phase} light state mismatch: {len(rows)} rows, missing={missing[:8]}, "
           f"extra={extra[:8]}, changed={changed[:8]}")
    return len(rows), sum(observed.values())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--profile", required=True, type=Path, help="existing disposable profile under .tmp/jkx/test-profiles")
    parser.add_argument("--scene", required=True, help="source leaf stem in jkx/maps/q3convert")
    parser.add_argument("--output", required=True, help="unused jkx_all_live_* leaf stem in the same profile")
    parser.add_argument("--q4", required=True, type=Path, help="Quake 4 retail installation root")
    parser.add_argument("--runtime", type=Path, default=ROOT / "builddir")
    parser.add_argument("--retained", type=int, default=301)
    parser.add_argument("--surface", type=int, default=405)
    parser.add_argument("--timeout", type=int, default=5400)
    args = parser.parse_args()
    if (not MAP_STEM.fullmatch(args.scene) or not MAP_STEM.fullmatch(args.output) or
            not args.output.startswith("jkx_all_live_") or args.scene == args.output or
            not 1 <= args.timeout <= 10800 or not 1 <= args.retained <= 4096 or
            not 1 <= args.surface <= 4096 or args.retained + args.surface > 4096):
        parser.error("invalid source/output stem, timeout or expected light counts")

    profile = args.profile.resolve(strict=True)
    profile_root = PROFILE_ROOT.resolve(strict=True)
    expect(profile.parent == profile_root, f"Expected a dedicated scratch profile directly under {profile_root}")
    game = profile / "jkx"
    maps = game / "maps/q3convert"
    atlas = game / "env/maps/q3convert" / args.output
    runtime = args.runtime.resolve(strict=True)
    expect(runtime in ((ROOT / "builddir").resolve(), (ROOT / ".install").resolve()), "Use the stable project runtime")
    cache = (ROOT / ".tmp/jkx/runtime-cache").resolve()
    expect(cache.is_relative_to((ROOT / ".tmp").resolve()), "Expected project-local cache")
    client = runtime / ("openQ4-client_x64.exe" if os.name == "nt" else "openQ4-client_x64")
    q4 = args.q4.resolve(strict=True)
    DRIVER["require_file"](client)
    DRIVER["require_file"](q4 / "q4base/pak001.pk4")
    hash_file = DRIVER["sha256_file"]
    navigation = tuple(ext for ext in (".aas48", ".aas96", ".aas128", ".aas250")
                       if (maps / (args.scene + ext)).exists())
    extensions = (".map", ".proc", ".cm", ".aas32", *navigation, ".script")
    sources = {ext: maps / (args.scene + ext) for ext in extensions}
    destinations = {ext: maps / (args.output + ext) for ext in extensions + (".lightgrid", ".lightgridpack")}
    labels = (args.output + "-bake", args.output + "-reload")
    cfg = game / (args.output + ".cfg")
    report = profile / (args.output + ".json")
    for ext, source in sources.items():
        DRIVER["require_file"](source)
        expect(source.resolve() == source, f"Expected regular profile input {source}")
    for path in [*destinations.values(), cfg, report, atlas]:
        expect(path.resolve().is_relative_to(profile), f"Output escapes scratch profile: {path}")
        unused(path)
    for label in labels:
        for path in (profile / f"{label}-process.log", game / "logs" / f"{label}.log"):
            expect(path.resolve() == path, f"Redirected log destination: {path}")
            unused(path)
    for ext in destinations:
        for layer in (runtime / "jkx", runtime / "baseoq4", q4 / "q4base"):
            unused(layer / "maps/q3convert" / (args.output + ext))

    expected = source_lights(sources[".map"], args.retained, args.surface)
    area_match = AREA_HEADER.search(sources[".proc"].read_text(encoding="utf-8"))
    expect(area_match is not None, "Compiled scene lacks native area metadata")
    areas = int(area_match[1])
    expect(1 <= areas <= 8192, f"Invalid native area count: {areas}")
    limit = 8192 // areas
    source_hashes = {ext: hash_file(path) for ext, path in sources.items()}
    client_hash = hash_file(client)
    scene = f"q3convert/{args.output}"
    bake_command = f"bakeLightGrids force size64 samples64 blends1 bounce1 limit{limit} grid (64 64 128)"
    settings = [
        "+set", "developer", "1", "+set", "com_skipLoadingContinue", "1",
        "+set", "r_useLightPortalFlow", "1", "+set", "r_jkxSurfaceLights", "1",
        "+set", "r_jkxUntaggedLights", "1", "+set", "r_jkxSubLights", "1",
        "+set", "r_shadows", "1", "+set", "r_useShadowMap", "0",
    ]
    runner = DRIVER["native_run"]

    # Immutable level files are linked, never recompiled by this runner. The alias script is the
    # only input copy and adds a read-only state audit while retaining the authored map callbacks.
    for ext in extensions[:-1]:
        os.link(sources[ext], destinations[ext])
    with destinations[".script"].open("xb") as stream:
        stream.write(sources[".script"].read_bytes() + b"\n" + DIAGNOSTIC)
    state_counts = {}
    selected_module = None
    for phase, label in zip(("bake", "reload"), labels, strict=True):
        is_bake = phase == "bake"
        commands = [f"devmap {scene}", "wait 160"]
        if is_bake:
            commands += ["call jkxAllLiveAudit before", "wait 1", "set g_stopTime 1",
                         bake_command, "set g_stopTime 0", "call jkxAllLiveAudit after", "wait 1"]
        else:
            commands += ["call jkxAllLiveAudit reload", "wait 1"]
        with cfg.open("x", encoding="ascii") as stream:
            stream.write("\n".join(commands + [f"echo JKX_ALL_LIVE_{phase.upper()}_END", "quit", ""]))
        try:
            run_log = runner(client, runtime, q4, profile, cache, label,
                   settings + ["+set", "r_useLightGrid", "0" if is_bake else "1",
                               "+set", "r_lightGridPreload", "0" if is_bake else "1", "+exec", cfg.name],
                   args.timeout if is_bake else 180)
        finally:
            cfg.unlink()
        module = DRIVER["selected_game_module"](run_log, runtime)
        receipt = (module.name, hash_file(module))
        expect(selected_module is None or receipt == selected_module, "Game module changed between runs")
        selected_module = receipt
        log = (game / "logs" / f"{label}.log").read_text(encoding="utf-8", errors="replace")
        expect(f"JKX_ALL_LIVE_{phase.upper()}_END" in log, f"Missing {phase} completion marker")
        if is_bake:
            expect("bakeLightGrids: phase timings" in log and
                   f"LightGrid setup for maps/{scene} found no baked assets" in log and
                   "another copy comes first" not in log, "No clean, fresh bake receipt")
            for tag in ("before", "after"):
                state_counts[tag] = check_light_states(log, tag, expected)
            for ext in (".lightgrid", ".lightgridpack"):
                DRIVER["require_file"](destinations[ext])
            metadata = destinations[".lightgrid"].read_text(encoding="utf-8")
            expect(metadata.startswith("LGRID 8") and f'map "maps/{scene}"' in metadata,
                   "Fresh metadata did not identify the alias map")
            probes = re.search(r"\bprobes total (\d+) valid (\d+) invalid (\d+)", metadata)
            area_stats = re.search(r"\bareas total (\d+) baked (\d+)", metadata)
            expect(probes is not None and area_stats is not None, "Native bake metadata lacks counts")
            total, valid, invalid = map(int, probes.groups())
            area_total, baked = map(int, area_stats.groups())
            expect(0 < valid <= total <= 8192 and total == valid + invalid and area_total == baked == areas,
                   "Bake exceeded the probe budget or did not cover all native areas")
            grid_hashes = {ext: hash_file(destinations[ext]) for ext in (".lightgrid", ".lightgridpack")}
        else:
            state_counts["reload"] = check_light_states(log, "reload", expected)
            chunks = areas * 3
            expect(f"Loaded light-grid pack maps/{scene}.lightgridpack: {areas} areas, {chunks}/{chunks} chunks" in log and
                   f"LightGrid preloaded {areas}/{areas} areas for maps/{scene}" in log,
                   "Fresh process did not load every new grid chunk and area")

    expect(all(hash_file(path) == source_hashes[ext] for ext, path in sources.items()) and
           all(hash_file(destinations[ext]) == digest for ext, digest in grid_hashes.items()) and
           hash_file(client) == client_hash, "Runtime or input/output identities changed during qualification")
    result = {
        "schema": 1, "source": args.scene, "scene": scene, "source_sha256": source_hashes,
        "client_sha256": client_hash, "game_module": selected_module[0], "game_module_sha256": selected_module[1],
        "grid_sha256": grid_hashes, "bake_command": bake_command,
        "areas": areas, "probe_limit_per_area": limit, "probe_count": total, "valid_probes": valid,
        "retained": args.retained, "surface": args.surface, "light_counts_total_on": state_counts,
        "log_sha256": {label: hash_file(game / "logs" / f"{label}.log") for label in labels},
    }
    with report.open("x", encoding="utf-8") as stream:
        json.dump(result, stream, indent=2, sort_keys=True)
        stream.write("\n")
    print(f"PASS {areas} areas, {valid}/{total} valid probes, {sum(expected.values())} authored lights on. {report}")


if __name__ == "__main__":
    try:
        main()
    except (OSError, RuntimeError, ValueError) as error:
        sys.exit(str(error))
