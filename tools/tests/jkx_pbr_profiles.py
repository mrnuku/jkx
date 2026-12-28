# Copyright (C) 2026 JKX
"""Vulkan visual comparison of native JK2/JK3 shader profiles in an isolated JKX room."""
import argparse
from pathlib import Path
import struct
import sys
import time

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from vehicle_arena import PROFILE, ROOT, RUNTIME, bake_scene_grid, brush, entity, native_run

# Original shader, expected response. The converter resolves PK3 precedence and image dependencies.
SAMPLES = {
    "trim": ("jk2", "cairn/metalc2", "metal"),
    "stripe": ("jk3", "factory/caution2", "painted"),
    "floor": ("jk3", "factory/inside_floor", "metal"),
    "ceiling": ("jk3", "rocky_ruins/pillar_side", "metal"),
    "rock": ("jk3", "factory/outside_rock1b", "stone"),
    "wood": ("jk3", "factory/basic1", "wood"),
    "pipes": ("jk3", "imperial/pipes", "machinery"),
    "door": ("jk3", "factory/door", None),
    "panel": ("jk2", "kejim/wallpanel11", "machinery"),
    "steps": ("jk2", "kejim/floor_green", "painted"),
    "solid": ("jk3", "kejim/floor_green", "metal"),
    "grass": ("jk3", "yavin/ground", "foliage"),
}
GAME = PROFILE / "jkx"
MAPS = Path("jkx/maps/jk3")
SCENE = "pbr_profiles"


def run(label, command):
    label = f"{label}_{time.time_ns()}"
    options = dict(in_mouse=0, s_noSound=1, r_borderless=1, r_screen=1, r_mode=-1, r_windowWidth=1280, r_windowHeight=720,
                   com_skipLoadingContinue=1, com_loadingContinueAutoAdvance=1)
    args = [v for k, value in options.items() for v in ("+set", k, str(value))]
    print(label, flush=True)
    return native_run(RUNTIME / "jkx.exe", RUNTIME, args_user.q4, PROFILE, ROOT / ".tmp/jkx/runtime-cache",
                      label, args + command, 360, render_api="vulkan", script_quits="+exec" in command)


def convert():
    commands = []
    for key, (title, shader, _) in SAMPLES.items():
        path = GAME / "materials" / title / f"lab_{key}.mtr"
        if not path.exists():
            commands.extend(["+jkxQ3Convert", "--title", title, "material", str(getattr(args_user, title)),
                             "-", "textures/" + shader, "lab_" + key])
    for first in range(0, len(commands), 32):
        run("lab_materials", commands[first:first + 32])
    for key, (title, _, expected) in SAMPLES.items():
        path = GAME / "materials" / title / f"lab_{key}.mtr"
        tags = [s.split()[-1] for s in path.read_text().splitlines() if s.strip().startswith("pbrProfile ")]
        if tags != ([expected] if expected else []):
            raise ValueError(f"{path}: expected {expected}, found {tags}")
    print("Verified", len(SAMPLES), "native declarations")


def compile_room():
    rows = ["Version 3", "{", '"classname" "worldspawn"', '"title" "jk3"', '"player" "player_jaden"']

    def box(key, *bounds):
        title = SAMPLES[key][0]
        name = f"textures/{title}/lab_{key}/material"
        rows.append(brush(*bounds).replace("textures/jk2/pit_m3/material", name))

    box("floor", -272, -336, -16, 272, 336, 0)
    box("ceiling", -272, -336, 192, 272, 336, 208)
    for x in (-272, 256):
        box("trim", x, -336, 0, x + 16, 336, 192)
    for y in (-336, 320):
        box("rock", -256, y, 0, 256, y + 16, 192)
    for x in (-255, 232):
        box("trim", x, -320, 0, x + 22, 320, 16)
        box("trim", x, -320, 152, x + 22, 320, 184)
        box("stripe", x - 1, -320, 10, x + 23, 320, 16)
    for i, (east, west) in enumerate(zip(("rock", "pipes", "door", "wood", "panel"),
                                         ("grass", "steps", "solid", "rock", "wood"))):
        y = -320 + i * 128
        box(east, 245, y, 16, 256, y + 128, 152)
        box(west, -256, y, 16, -245, y + 128, 152)
        for x in (175, -160):
            box("trim", x, y + 18, 185, x + 38, y + 110, 192)
    for y in range(-256, 257, 128):
        box("trim", -256, y - 8, 169, 256, y + 8, 192)
        box("trim", 212, y - 9, 0, 245, y + 9, 169)
        box("trim", 196, y - 12, 0, 232, y + 12, 24)
    rows.extend(["}", entity("info_player_start", "lab_start", (-40, 0, 8), angle="0")])

    def light(x, y, z, radius, color):
        rows.append(entity("light", "lab_light_" + str(len(rows)), (x, y, z), light_radius=radius, _color=color))

    for i, y in enumerate(range(-256, 257, 128)):
        light(203, y - 35, 123, "166 162 178", ["1 .59 .29", "1 .83 .64", ".8 .92 1", ".48 .77 1", ".8 .94 1"][i])
        light(-182, y, 125, "205 178 219", ".65 .74 .86")
    light(55, 0, 142, "288 370 230", ".51 .56 .65")
    path = PROFILE / MAPS / (SCENE + ".map")
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("x", encoding="ascii") as out:
        out.write("\n".join(rows) + "\n")
    run("lab_compile", ["+dmap", "savePath", "shadowOpt", "1", "jk3/" + SCENE])
    print(bake_scene_grid(run, PROFILE, SCENE, bounces=1, map_dir=MAPS))


def capture(enabled):
    group = "after" if enabled else "before"
    poses = {"room": "-65 -172 85 4 28 0", "wood": "112 42 79 4 32 0",
             "rock": "102 -192 79 7 -26 0", "floor": "-38 62 57 54 13 0",
             "pair": "-86 -64 82 0 180 0", "grass": "-139 -180 82 4 -146 0"}
    settings = dict(r_useShadowMap=1, r_shadowMapCSM=1, r_shadows=1, r_rendererModernQuality=1,
                    r_pbrMaterials=1, r_pbrDebug=0, r_bloom=0, r_hdrSceneTarget=0, r_hdrToneMap=0,
                    r_useLightGrid=1, r_forceAmbient=0, r_screenshotCopyClipboard=0, r_postAA=0,
                    r_skipBump=0, r_skipDiffuse=0, r_skipSpecular=0, r_screenFraction=100,
                    jkx_traceEnhancement=1, com_showLightCount=0, com_showFPS=0, g_fov=80)
    lines = [f"set {k} {v}" for k, v in settings.items()]
    lines += ["r_pbrProfiles", "devmap jk3/" + SCENE, "waitMsec 1200", "god", "_impulse2", "waitMsec 1000", "noclip", "notarget",
              "jkxPrepareLightSweep", "pm_thirdPerson 0", "g_showHud 0", "ui_showGun 0",
              "jkxEnhanceMap span", "waitMsec 1200"]
    for name, pose in poses.items():
        lines += ["setviewpos " + pose, "waitMsec 550", "viewpos", f"screenshot response_{group}_{name}.png 1280 720",
                  "waitMsec 150"]
    for debug in (3, 4, 7):
        lines += ["setviewpos " + poses["pair"], f"r_pbrDebug {debug}", "waitMsec 400",
                  f"screenshot response_{group}_debug{debug}.png 1280 720", "waitMsec 150"]
    cfg = GAME / f"lab_{group}.cfg"
    with cfg.open("x", encoding="ascii") as output:
        output.write("\n".join(lines + ["r_pbrDebug 0", "quit", ""]))
    started = time.time() - 1
    try:
        log = run("lab_" + group, ["+set", "r_pbrProfiles", str(int(enabled)), "+set", "r_multiSamples", "0",
                                   "+set", "jkx_enhanceModel", "original", "+exec", cfg.name])
        if f'"r_pbrProfiles" is:"{int(enabled)}"' not in log:
            raise RuntimeError("Unexpected profile setting")
        for shot in [*poses, "debug3", "debug4", "debug7"]:
            path = GAME / f"response_{group}_{shot}.png"
            with path.open("rb") as image:
                size = struct.unpack(">II", image.read(24)[16:])
            if path.stat().st_mtime < started or size != (1280, 720):
                raise RuntimeError(f"Stale or incorrectly sized screenshot {path}")
        for key, (title, _, _) in SAMPLES.items():
            if not any(f"Enhance textures/{title}/lab_{key}/material cached=" in line and "applied=1" in line
                       for line in log.splitlines()):
                raise RuntimeError(f"No enhancement trace for {key}")
        if "0 failed or skipped" not in log or "Vulkan: native PBR direct interactions active" not in log:
            raise RuntimeError("Missing or incomplete Vulkan PBR run")
        for line in log.splitlines():
            if "JKX PBR:" in line or "response_" in line and "Wrote" in line:
                print(line[:170])
    finally:
        cfg.unlink()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("q4", "jk2", "jk3"):
        parser.add_argument("--" + name, type=Path, required=True)
    parser.add_argument("steps", nargs="+", choices=("convert", "room", "bake", "before", "after"))
    args_user = parser.parse_args()
    if "convert" in args_user.steps:
        convert()
    if "room" in args_user.steps:
        compile_room()
    elif "bake" in args_user.steps:
        print(bake_scene_grid(run, PROFILE, SCENE, bounces=1, map_dir=MAPS))
    for mode in ("before", "after"):
        if mode in args_user.steps:
            capture(mode == "after")
