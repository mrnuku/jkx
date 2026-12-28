# Copyright (C) 2026 JKX
"""Build the same editable driver course for each SP title in the isolated profile."""
import argparse
from math import hypot
from pathlib import Path
import re

from convert_kejim_campaign import GRID_SUFFIXES, bake_scene_grid, compiled_geometry_crc
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run


def brush(x, y, z, end_x, end_y, top, *, rise=0, bank=0, material=3):
    dx = rise / (end_x - x)
    dy = bank / (end_y - y)
    scale = hypot(dx, dy, 1)
    planes = [(-1, 0, 0, x), (1, 0, 0, -end_x), (0, -1, 0, y), (0, 1, 0, -end_y),
              (0, 0, -1, z), (-dx / scale, -dy / scale, 1 / scale, (x * dx + y * dy - top) / scale)]
    rows = ["{", "brushDef3", "{"]
    for plane in planes:
        normal = " ".join(f"{n:.10g}" for n in plane)
        rows.append(f'( {normal} ) ( ( 0.0078125 0 0 ) ( 0 0.0078125 0 ) ) "textures/jk2/pit_m{material}/material"')
    return "\n".join(rows + ["}", "}"])


def entity(kind, name, origin, **fields):
    keys = dict(classname=kind, name=name, origin=" ".join(map(str, origin)), **fields)
    return "{\n" + "".join(f'"{k}" "{v}"\n' for k, v in keys.items()) + "}"


def arena(title):
    player = {"jk2": "player_pit", "jk3": "player_jaden"}[title]
    rows = ['Version 3', '{', '"classname" "worldspawn"', f'"title" "{title}"', f'"player" "{player}"']
    for z in (-64, 640):
        rows.append(brush(-3136, -1344, z, 3136, 1344, z + 64))
    for x in (-3136, 3072):
        rows.append(brush(x, -1280, 0, x + 64, 1280, 640))
    for y in (-1344, 1280):
        rows.append(brush(-3136, y, 0, 3136, y + 64, 640))
    # Leave the south lane clear for top-speed runs. North loop has a bank and jump.
    rows.extend([brush(-1408, 448, 0, -640, 960, 8, rise=128, material=7),
                 brush(-640, 448, 0, -128, 960, 136, material=7),
                 brush(128, 448, 0, 768, 960, 72, material=7),
                 brush(768, 448, 0, 1536, 960, 72, rise=-64, material=7),
                 brush(2048, 128, 0, 2560, 1024, 8, bank=128, material=7)])
    # Two gates with different headroom, one with an obstructed side exit.
    for x, height in ((-1792, 112), (1152, 304)):
        for y in (-304, 240):
            rows.append(brush(x, y, 0, x + 384, y + 64, height, material=7))
        rows.append(brush(x, -304, height, x + 384, 304, height + 48))
    rows.append(brush(-1792, -96, 0, -1408, -48, 96))
    rows.append("}")
    rows.append(entity("info_player_start", "driver_start", (-2624, -768, 8), angle="0"))
    for i, x in enumerate(range(-2560, 3072, 1024)):
        for j, y in enumerate((-640, 640)):
            rows.append(entity("light", f"light_{i}_{j}", (x, y, 504), light_radius="900 1060 960",
                               _color="0.88 0.91 1"))
    return "\n".join(rows) + "\n"


def build(q4, title, navigation_only=False):
    folder = Path("jkx/maps") / title
    maps = PROFILE / folder
    maps.mkdir(exist_ok=True, parents=True)
    name = "vehicle_course"
    scene = f"{title}/{name}"

    def run(label, commands):
        label = f"{title}-{label}"
        (PROFILE / f"{label}-process.log").unlink(missing_ok=True)
        (PROFILE / f"jkx/logs/{label}.log").unlink(missing_ok=True)
        return native_run(RUNTIME / "jkx.exe", RUNTIME, q4, PROFILE,
                          ROOT / ".tmp/jkx/runtime-cache", label,
                          ["+set", "com_showFPS", "1", "+set", "com_showLightCount", "1", *commands],
                          1200, visible=True)

    source = maps / (name + ".map")
    text = arena(title)
    if source.exists() and source.read_text() != text:
        raise FileExistsError(f"Preserving edited {source}")
    if not navigation_only:
        source.write_text(text)
        for suffix in (".proc", ".cm", ".aas32", *GRID_SUFFIXES):
            (maps / (name + suffix)).unlink(missing_ok=True)
        log = run(name, ["+dmap", "savePath", "shadowOpt", "1", scene])
        if re.search(r"\*{3,}\s+leaked|ERROR:|AAS navigation for .* was not fully rebuilt", log, re.I):
            raise RuntimeError(f"Check {title}-{name}.log")
    if not source.exists() or len({compiled_geometry_crc(maps / (name + ext)) for ext in (".proc", ".cm", ".aas32")}) != 1:
        raise ValueError(f"Inconsistent geometry {scene}")
    # Vehicles are spawned at test time. Flood their hulls from the existing course start.
    types = ["aas_walker"] + (["aas_swoop"] if title == "jk3" else [])
    # Standalone runAAS writes to fs_cdpath. Only publish validated course hulls.
    commands = []
    outputs = [RUNTIME / folder / f"{name}.{hull}" for hull in types]
    for hull, path in zip(types, outputs):
        if path.exists():
            raise FileExistsError(f"Preserving existing {path}")
        commands += ["+runAAS", "-type", hull, "-playerFlood", scene]
    run("vehicle-nav", commands + ["+quit"])
    for hull, path in zip(types, outputs):
        areas = re.search(r"^areas (\d+)", path.read_text(), re.M)
        if not areas or int(areas[1]) < 2 or compiled_geometry_crc(path) != compiled_geometry_crc(maps / (name + ".proc")):
            raise ValueError(f"Invalid navigation {path}")
        print(scene, hull, areas[1], "areas")
    for path in outputs:
        path.replace(maps / path.name)
    if navigation_only:
        return
    print(scene, bake_scene_grid(run, PROFILE, name, bounces=1, map_dir=folder))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--title", choices=("jk2", "jk3", "both"), default="both")
    parser.add_argument("--navigation-only", action="store_true")
    args = parser.parse_args()
    for variant in (("jk2", "jk3") if args.title == "both" else (args.title,)):
        build(args.q4.resolve(strict=True), variant, args.navigation_only)
