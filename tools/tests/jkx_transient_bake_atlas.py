#!/usr/bin/env python3
"""Qualify native light-grid bake exclusion in three original sealed rooms."""

import argparse
import json
import os
from pathlib import Path
import re
import runpy
import struct
import sys


ROOT = Path(__file__).resolve().parents[2]
DRIVER = runpy.run_path(str(ROOT / "tools/build/convert_kejim_campaign.py"))
PROFILE_ROOT = ROOT / ".tmp/jkx/test-profiles"
SCENE = "q3convert/jkx_transient_atlas"
MATERIAL = "textures/jkx/tests/transient_atlas"
ACTOR_MODEL = "models/jkx/tests/transient_atlas_actor.md5mesh"
VARIANTS = ("reference", "transients", "material_control")
BAKE = "bakeLightGrids force size16 samples4 blends1 bounce1 limit64 grid (96 96 96)"
ADMISSION = re.compile(r"excluded (\d+) transient entity defs and (\d+) non-authored light defs;")
PROBES = re.compile(r"\bprobes total (\d+) valid (\d+) invalid (\d+) relocated (\d+) nearSolid (\d+)")
AREA = re.compile(r"\bareas total (\d+) baked (\d+)")
FAILURE = re.compile(r"(?mi)^(?:\^[0-9])*\s*(?:ERROR:|FATAL:)|\*+ leaked \*+|Couldn.t load (?:image|model)")
MARKER = "JKX_TRANSIENT_ATLAS_DONE"
KINDS = ("amb", "vis", "pos")
WALLS = (
    ((-144, -144, -16), (144, 144, 0)), ((-144, -144, 160), (144, 144, 176)),
    ((-144, -144, 0), (-128, 144, 160)), ((128, -144, 0), (144, 144, 160)),
    ((-128, -144, 0), (128, -128, 160)), ((-128, 128, 0), (128, 144, 160)),
)


def require(condition, message):
    if not condition:
        raise ValueError(message)


def write_new(path, text):
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("x", encoding="ascii", newline="\n") as stream:
        stream.write(text)


def brush(lower, upper, material):
    planes = (
        (1, 0, 0, -upper[0]), (-1, 0, 0, lower[0]),
        (0, 1, 0, -upper[1]), (0, -1, 0, lower[1]),
        (0, 0, 1, -upper[2]), (0, 0, -1, lower[2]),
    )
    sides = "".join(
        f'( {a} {b} {c} {d} ) ( ( 0.03125 0 0 ) ( 0 0.03125 0 ) ) "{material}" 0 0 0\n'
        for a, b, c, d in planes
    )
    return "{\nbrushDef3\n{\n" + sides + "}\n}\n"


def entity(classname, geometry="", **fields):
    fields = {"classname": classname, **fields}
    return "{\n" + "".join(f'"{key}" "{value}"\n' for key, value in fields.items()) + geometry + "}\n"


def prop(name, lower, upper, material, **fields):
    return entity("func_static", brush(lower, upper, f"{MATERIAL}/{material}"), name=name, model=name, **fields)


def scene_text(variant):
    data = "Version 2\n"
    data += entity("worldspawn", "".join(brush(*wall, f"{MATERIAL}/white") for wall in WALLS))
    data += entity("info_player_start", origin="88 -88 8", angle="135")
    data += entity("light", name="permanent_light", origin="-64 -64 120", light_radius="320 320 320",
                   _color="1 1 1", texture="lights/defaultPointLight")
    data += prop("permanent_box", (-100, 20, 0), (-44, 76, 56), "red" if variant == "material_control" else "green")
    if variant == "transients":
        data += prop("temporary_box", (4, -12, 0), (44, 28, 72), "red", lightGridBakeExclude="1")
        data += prop("temporary_child", (44, -12, 48), (60, 4, 72), "red", bind="temporary_box")
        data += entity("light", name="temporary_light", bind="temporary_box", origin="16 16 100",
                       light_radius="140 140 140", _color="0.3 0.1 0.1", texture="lights/defaultPointLight")
        data += entity("jkx_transient_atlas_actor", name="test_actor", origin="48 70 8", cinematic="1")
        data += prop("actor_attachment", (36, 54, 30), (60, 60, 52), "red", bind="test_actor")
    return data


def fixture_model():
    return f'''MD5Version 10
commandline ""
numJoints 1
numMeshes 1
joints {{
    "origin" -1 ( 0 0 0 ) ( 0 0 0 )
}}
mesh {{
    shader "{MATERIAL}/red"
    numverts 4
    vert 0 ( 0 0 ) 0 1
    vert 1 ( 1 0 ) 1 1
    vert 2 ( 0 1 ) 2 1
    vert 3 ( 1 1 ) 3 1
    numtris 4
    tri 0 0 2 1
    tri 1 0 1 3
    tri 2 0 3 2
    tri 3 1 2 3
    numweights 4
    weight 0 0 1 ( -14 -14 0 )
    weight 1 0 1 ( 14 -14 0 )
    weight 2 0 1 ( 0 14 0 )
    weight 3 0 1 ( 0 0 56 )
}}
'''


def prepare(profile):
    profile.mkdir(parents=True, exist_ok=False)
    game = profile / "jkx"
    write_new(game / "materials/jkx_transient_atlas.mtr", f"""
{MATERIAL}/white {{ bumpmap _flat diffusemap _white }}
{MATERIAL}/red {{ bumpmap _flat {{ blend diffusemap map _white red 1 green 0.1 blue 0.1 }} }}
{MATERIAL}/green {{ bumpmap _flat {{ blend diffusemap map _white red 0.1 green 1 blue 0.1 }} }}
""")
    write_new(game / "def/jkx_transient_atlas.def", f'''
entityDef jkx_transient_atlas_actor {{
    "spawnclass" "idActor"
    "model" "{ACTOR_MODEL}"
    "noclipmodel" "1"
    "health" "100"
}}
''')
    write_new(game / ACTOR_MODEL, fixture_model())
    for variant in VARIANTS:
        write_new(game / f"maps/{SCENE}/{variant}.map", scene_text(variant))
        write_new(game / f"maps/{SCENE}/{variant}.script", "void main() {}\n")
        write_new(game / f"jkx_transient_atlas_{variant}.cfg",
                  f"devmap {SCENE}/{variant}\nwait 120\nset g_stopTime 1\n{BAKE}\n"
                  f"echo {MARKER} {variant}\nset g_stopTime 0\nquit\n")


def digest(path):
    DRIVER["require_file"](path)
    return DRIVER["sha256_file"](path)


def log_text(game, label):
    path = game / f"logs/{label}.log"
    DRIVER["require_file"](path)
    text = path.read_text(encoding="utf-8", errors="replace")
    require(not FAILURE.search(text), f"Runtime failure in {path}")
    return text


def verify(profile):
    game = profile / "jkx"
    results = {}
    for variant in VARIANTS:
        label = f"bake-{variant}"
        scene = f"maps/{SCENE}/{variant}"
        log = log_text(game, label)
        require(f"{MARKER} {variant}" in log and "bakeLightGrids: phase timings" in log,
                f"{variant} did not complete its bake")
        require(f"LightGrid setup for {scene} found no baked assets" in log and "another copy comes first" not in log,
                f"{variant} did not bake from a clean scene")
        matches = ADMISSION.findall(log)
        require(len(matches) == 1, f"{variant} lacks exactly one capture admission receipt")
        entities, lights = map(int, matches[0])
        metadata_path = game / f"{scene}.lightgrid"
        meta = metadata_path.read_text(encoding="utf-8")
        probes = PROBES.search(meta)
        area = AREA.search(meta)
        require(meta.startswith("LGRID 8") and f'map "{scene}"' in meta and
                probes is not None and area is not None, f"{variant} lacks current native bake metadata")
        require(tuple(map(int, probes.groups())) == (18, 18, 0, 0, 0) and area.groups() == ("1", "1"),
                f"{variant} changed the expected one-area, 18-valid-probe layout")
        atlas_hashes = {}
        for kind in KINDS:
            path = game / f"env/{scene}/area0_lightgrid_{kind}.tga"
            atlas_hashes[kind] = digest(path)
            with path.open("rb") as stream:
                header = stream.read(18)
            require(len(header) == 18 and header[2] == 2 and all(struct.unpack_from("<HH", header, 12)),
                    f"{variant} wrote an invalid {kind} atlas")
        results[variant] = {
            "excluded_entities": entities, "excluded_lights": lights, "valid_probes": 18,
            "atlas_sha256": atlas_hashes, "map_sha256": digest(game / f"{scene}.map"),
            "proc_sha256": digest(game / f"{scene}.proc"), "metadata_sha256": digest(metadata_path),
            "pack_sha256": digest(game / f"{scene}.lightgridpack"),
            "log_sha256": digest(game / f"logs/{label}.log"),
        }
    reference, transients, control = (results[variant] for variant in VARIANTS)
    require(transients["excluded_entities"] == reference["excluded_entities"] + 4 and
            control["excluded_entities"] == reference["excluded_entities"], "Transient render-handle count mismatch")
    require([reference["excluded_lights"], transients["excluded_lights"], control["excluded_lights"]] == [0, 1, 0],
            "Bound light exclusion mismatch")
    require(reference["atlas_sha256"] == transients["atlas_sha256"], "Transient scene changed baked atlas bytes")
    require(reference["atlas_sha256"]["amb"] != control["atlas_sha256"]["amb"] and
            all(reference["atlas_sha256"][kind] == control["atlas_sha256"][kind] for kind in ("vis", "pos")),
            "Permanent material control must change irradiance only")
    return results


def run(profile, runtime, q4, timeout):
    client = runtime / ("openQ4-client_x64.exe" if os.name == "nt" else "openQ4-client_x64")
    client_hash = digest(client)
    cache = ROOT / ".tmp/jkx/runtime-cache"
    settings = [
        "+set", "developer", "1", "+set", "com_skipLoadingContinue", "1",
        "+set", "r_useLightGrid", "0", "+set", "r_lightGridPreload", "0",
        "+set", "r_mode", "-1", "+set", "r_customWidth", "1920", "+set", "r_customHeight", "1080",
        "+set", "r_windowWidth", "1920", "+set", "r_windowHeight", "1080", "+set", "r_multiSamples", "8",
        "+set", "r_postAA", "1", "+set", "r_shadows", "1", "+set", "r_useShadowMap", "0",
        "+set", "r_lightGridBakeWorkers", "-1",
    ]
    game = profile / "jkx"
    compile_maps = []
    for variant in VARIANTS:
        compile_maps.extend(("+dmap", "savePath", "shadowOpt", "1", "noAAS", f"maps/{SCENE}/{variant}.map"))
    DRIVER["native_run"](client, runtime, q4, profile, cache, "compile", settings + compile_maps, timeout)
    log_text(game, "compile")
    module_receipt = None
    for variant in VARIANTS:
        DRIVER["require_file"](game / f"maps/{SCENE}/{variant}.proc")
        DRIVER["require_file"](game / f"maps/{SCENE}/{variant}.cm")
        log = DRIVER["native_run"](client, runtime, q4, profile, cache, f"bake-{variant}",
                                   settings + ["+exec", f"jkx_transient_atlas_{variant}.cfg"], timeout)
        module = DRIVER["selected_game_module"](log, runtime)
        receipt = (module.name, digest(module))
        require(module_receipt is None or module_receipt == receipt, "SP module changed during fixture")
        module_receipt = receipt
    require(client_hash == digest(client), "Client binary changed during fixture")
    return {"client_sha256": client_hash, "game_module": module_receipt[0], "game_module_sha256": module_receipt[1]}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--profile", default="transient-bake-atlas", help="fresh test profile leaf")
    parser.add_argument("--runtime", type=Path, default=ROOT / "builddir")
    parser.add_argument("--q4", type=Path, default=Path("D:/games/steam/steamapps/common/Quake 4"))
    parser.add_argument("--timeout", type=int, default=240, help="per-process limit in seconds")
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--prepare-only", action="store_true")
    mode.add_argument("--run", action="store_true", help="launch stable client to compile and bake")
    mode.add_argument("--verify-only", action="store_true")
    args = parser.parse_args()
    require(re.fullmatch(r"transient-bake-atlas(?:-[a-z0-9_]+)?", args.profile) and 10 <= args.timeout <= 900,
            "Invalid transient-bake-atlas profile or timeout")
    profile = PROFILE_ROOT / args.profile
    require(profile.resolve() == profile, "Test profile is redirected")
    runtime = args.runtime.resolve()
    require(runtime in (ROOT / "builddir", ROOT / ".install"), "Use a stable project runtime")
    binary_receipt = {}
    if not args.verify_only:
        prepare(profile)
        if args.prepare_only:
            print(profile)
            return
        binary_receipt = run(profile, runtime, args.q4.resolve(strict=True), args.timeout)
    results = verify(profile)
    report = {
        "schema": 1, "bake_command": BAKE, "runtime": binary_receipt, "variants": results,
        "scope": "OpenGL synthetic bake. Native idActor and static bound attachment, explicit temporary box and "
                 "bound child/light. No retail NPC, weapon animation, GPU timing, or Vulkan runtime validation.",
    }
    if args.run:
        write_new(profile / "verification.json", json.dumps(report, indent=2, sort_keys=True) + "\n")
    print("PASS: 18 probes per room; transient atlas bytes match; permanent material changes irradiance only.")


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, RuntimeError) as error:
        sys.exit(str(error))
