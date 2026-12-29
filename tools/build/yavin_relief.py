# Copyright (C) 2026 JKX
"""Build a Yavin relief study in the existing development runtime and capture matched Vulkan views."""
from pathlib import Path
import argparse
import shutil
import time

from vehicle_arena import PROFILE, ROOT, RUNTIME, entity, brush, native_run

GAME = PROFILE / "jkx"
SCENE = "jk3/yavin_relief"
SAMPLES = {
    "bark": "jkx/models/map_objects/yavin/tree2b",
    "wood": "jk2/yavin/woodwall_flat", "blocks": "jk2/yavin/temple_basicwall",
    "leaves": "jk3/yavin/ground", "rock": "jk3/yavin/rock_mayan4",
}
VIEWS = {
    "tree": "-110 -173 84 -13 62 0",
    "bark": "60 -24 52 6 121 0",
    "hall": "-139 -112 69 5 29 0",
    "wood": "159 -60 87 3 48 0",
    "blocks": "159 202 86 4 -39 0",
    "leaves": "-79 14 42 27 9 0",
    "rock": "-55 161 78 4 43 0",
}


def room():
    rows = ['Version 3', '{', '"classname" "worldspawn"', '"title" "jk3"', '"player" "player_jaden"']

    def box(sample, x, y, z, end_x, end_y, top):
        size = dict(wood=128, blocks=192, leaves=192, rock=192)[sample]
        shape = brush(x, y, z, end_x, end_y, top)
        rows.append(shape.replace("textures/jk2/pit_m3/material", "textures/relief_lab/" + sample)
                    .replace("0.0078125", f"{1 / size:.9f}"))

    box("leaves", -240, -240, -16, 240, 240, 0)
    box("wood", -240, -240, 416, 240, 240, 432)
    box("blocks", 224, -240, 0, 240, 240, 416)
    box("blocks", -240, -240, 0, -224, 240, 416)
    box("rock", -224, 224, 0, 224, 240, 416)
    box("wood", -224, -240, 0, 224, -224, 416)
    box("wood", 212, -72, 0, 224, 72, 144)
    box("blocks", 165, -100, 0, 224, 100, 8)
    box("blocks", 184, -94, 8, 224, 94, 16)
    box("blocks", 198, -108, 144, 224, 108, 161)
    for y in (-83, 83):
        box("rock", 200, y-11, 16, 224, y+11, 144)
        for z in (16, 132):
            box("blocks", 195, y-15, z, 224, y+15, z+12)
    for x in (-176, -64, 48, 160):
        box("wood", x-7, -224, 394, x+7, 224, 416)
    rows += ['}', entity("info_player_start", "start", (-144, -64, 4), angle="0")]

    # Use the existing scaled Academy model. Its pivot is near the middle of the trunk.
    rows.append(entity("func_static", "lab_tree", (14, 46, 191),
                       model="models/jk3/map_objects/yavin/tree02_b_0.75x.lwo",
                       skin="jk3/relief_lab_tree", solid="0", noclipmodel="1"))

    def light(x, y, z, radius, color):
        rows.append(entity("light", f"light_{len(rows)}", (x, y, z), light_radius=radius, _color=color))

    light(-69, -46, 261, "305 310 283", ".85 .92 .73")
    light(140, -121, 127, "225 310 235", ".78 .57 .34")
    light(175, 168, 126, "228 220 213", ".6 .52 .39")
    light(-86, 145, 117, "276 209 200", ".46 .63 .79")
    light(-111, -128, 112, "240 223 218", ".83 .74 .58")
    light(20, 0, 155, "365 365 345", ".38 .44 .55")
    return "\n".join(rows) + "\n"


def run(q4, label, lines):
    label = f"relief-{label}-{time.time_ns()}"
    cfg = GAME / "configs" / (label + ".cfg")
    cfg.parent.mkdir(exist_ok=True, parents=True)
    cfg.write_text("\n".join(lines + ["quit", ""]), encoding="ascii")
    options = dict(in_mouse=0, s_noSound=1, r_screen=1, r_mode=-1, r_borderless=1, r_borderlessDefaultMigrated=1, r_windowWidth=1280, r_windowHeight=720,
                   r_pbrMaterials=1, r_parallaxOcclusion=1, r_useShadowMap=1, r_shadows=1, r_multiSamples=0,
                   r_rendererModernQuality=1, jkx_enhanceModel="original", r_bloom=0, r_hdrSceneTarget=0,
                   com_skipLoadingContinue=1, com_loadingContinueAutoAdvance=1)
    args = [v for k, value in options.items() for v in ("+set", k, str(value))]
    print(label, flush=True)
    return native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True), PROFILE, ROOT / ".tmp/jkx/runtime-cache",
                      label, args + ["+exec", "configs/" + cfg.name], 240, render_api="vulkan", script_quits=True)


def build(q4):
    log = run(q4, "materials", [f'jkxQ3Convert relief "textures/{src}.jpg" {key} {key}'
                               for key, src in SAMPLES.items()])
    for key in SAMPLES:
        if f"Exported relief sample {key}" not in log:
            raise RuntimeError(key)
    skin = GAME / "skins/yavin_relief.skin"
    skin.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(Path(__file__).with_suffix(".skin"), skin)
    source = GAME / "maps" / (SCENE + ".map")
    source.parent.mkdir(parents=True, exist_ok=True)
    source.write_text(room(), encoding="ascii")
    # dmap resolves its input through the mounted game before the scratch profile.
    for path in [skin, source,
                 *(GAME / "materials").glob("relief_lab_*.mtr"), *(GAME / "textures/relief_lab").glob("*.tga")]:
        dest = RUNTIME / "jkx" / path.relative_to(GAME)
        dest.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(path, dest)
    log = run(q4, "compile", ["dmap savePath shadowOpt 1 " + SCENE])
    if "LEAKED" in log or not all(source.with_suffix(s).is_file() for s in (".cm", ".proc")):
        raise RuntimeError("Room compilation failed")
    for path in [source.with_suffix(".cm"), source.with_suffix(".proc"), *source.parent.glob(source.stem + ".aas*")]:
        shutil.copyfile(path, RUNTIME / "jkx" / path.relative_to(GAME))


def capture(q4):
    commands = ["devmap " + SCENE, "waitMsec 2000", "god", "_impulse2", "waitMsec 900", "noclip", "pm_thirdPerson 0", "jkxPrepareLightSweep",
                "g_showHud 0", "ui_showGun 0", "com_showFPS 0", "com_showLightCount 0", "g_fov 76",
                "r_pbrDebug 0", "r_parallaxSamples 48", "waitMsec 500"]
    for name, pose in VIEWS.items():
        commands += ["setviewpos " + pose, "waitMsec 250"]
        for mode, pom, shadows in (("flat", 0, 0), ("pom", 1, 0), ("shadow", 1, 1)):
            commands += [f"r_parallaxOcclusion {pom}", f"r_parallaxShadows {shadows}", "wait 8", "waitMsec 500",
                         "gfxInfo", f"screenshot relief_{name}_{mode}.png", "waitMsec 100"]
    log = run(q4, "capture", commands)
    for view in VIEWS:
        for mode in ("flat", "pom", "shadow"):
            filename = f"relief_{view}_{mode}.png"
            if f"Wrote {filename}" not in log or not (GAME / filename).is_file():
                raise RuntimeError(f"No capture for {filename}")
    for line in log.splitlines():
        if "Renderer parallax" in line or "Wrote " in line and "relief_" in line:
            print(line)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("q4", type=Path)
    parser.add_argument("--capture-only", action="store_true")
    args = parser.parse_args()
    if not args.capture_only:
        build(args.q4)
    capture(args.q4)
