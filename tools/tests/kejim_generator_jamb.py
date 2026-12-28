# Copyright (C) 2026 JKX
"""Exercise opposite-side and same-jamb movement at the Kejim generator doorway."""
import argparse
from pathlib import Path
import re
import sys

from renderer_shared_domain_qualification import _brush
from saber_maglock_gallery import entity
from kejim_corridor_geometry import LOW, HIGH, chunks, collision_inside, crop_mesh, overlaps, point_bounds, world_points

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from convert_kejim_campaign import native_run

MAP = "jk2/generator_jamb"
# Far and near are relative to the camera looking north, as in capture 123.
LANES = {"left": (3424, 3424), "center": (3512, 3512), "right": (3600, 3600)}


# West wall x=3408, far face y=-288. Allow the standing 16-unit half hull
# and half a unit of clearance on each face.
LEFT_START = "3424.5 -271.5 -831"


def build_map(game):
    source = (game / "maps/jk2/kejim_post.map").read_text()
    bodies = re.split(r'\n\}\n\{\n(?="classname")', source.removeprefix("Version 3\n{\n").removesuffix("}\n"))
    primitive = r"^\{\n((?:brushDef3|patchDef[23])\n\{.*?^\})\n\}"
    world = [block for block in re.findall(primitive, bodies[0], re.M | re.S) if collision_inside(block)]
    # Seal only the cuts at the boundary of the extract.
    for axis in range(3):
        for upper in (False, True):
            lo, hi = list(LOW), list(HIGH)
            if upper:
                lo[axis], hi[axis] = HIGH[axis], HIGH[axis] + 16
            else:
                lo[axis], hi[axis] = LOW[axis] - 16, LOW[axis]
            world.append(_brush(*lo, *hi))
    mesh = "models/jk2/generator_jamb.lwo"
    count = crop_mesh(game / "models/jk2/kejim_post.lwo", game / mesh)
    objects = [entity(dict(classname="worldspawn", title="jk2", player="player_kyle", q3_source_model="0"), world),
               entity(dict(classname="info_player_start", origin="3512 -225 -798", angle="90")),
               entity(dict(classname="stormtrooper", name="runnerleft", origin=LEFT_START, angle="270",
                           behavior="bs_wait", ignoreEnemies="1")),
               entity(dict(classname="func_static", name="corridor_world", model=mesh, inline="1", noclipmodel="1"))]
    entries = {}
    for body in bodies[1:]:
        keys = dict(re.findall(r'^"([^"]+)" "([^"]*)"', body, re.M))
        if "name" in keys:
            entries[keys["name"]] = (keys, body)
    selected = set()
    for name, (keys, body) in entries.items():
        kind = keys["classname"]
        if kind not in ("func_static", "light", "speaker") or name == "q3_source_world":
            continue
        origin = tuple(map(float, keys.get("origin", "0 0 0").split()))
        inside = overlaps(origin, origin)
        model = keys.get("model", "")
        if not inside and origin == (0, 0, 0) and model.endswith(".lwo"):
            data = dict(chunks((game / model).read_bytes()))
            inside = overlaps(*point_bounds(world_points(data[b"PNTS"])))
        if inside:
            selected.add(name)
            if keys.get("clipmodel") in entries:
                selected.add(keys["clipmodel"])
    if "q3_usable_286" not in selected or "q3_usable_clip_286" not in selected:
        raise ValueError("Generator field and collision are required")
    for name in entries:
        if name in selected:
            objects.append("{\n" + entries[name][1].strip() + "\n}\n")
    print(f"Extracted {count} textured triangles, {len(world)-6} collision primitives and {len(selected)} entities")
    (game / f"maps/{MAP}.script").write_text("scriptEvent float jkxStartNavGoal( string goal );\n", encoding="ascii")
    (game / f"maps/{MAP}.map").write_text("Version 3\n" + "".join(objects), encoding="ascii")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    args = parser.parse_args()
    runtime = ROOT / ".install"
    game = runtime / "jkx"
    profile = ROOT / ".tmp/jkx/test-profiles/charge-light"
    scratch = profile / "jkx"
    build_map(game)

    def run(label, commands, visible=False):
        label = "generator-jamb-" + label
        (profile / (label + "-process.log")).unlink(missing_ok=True)
        return native_run(runtime / "jkx.exe", runtime, args.q4.resolve(), profile,
                          ROOT / ".tmp/jkx/runtime-cache", label, commands, 180, visible=visible)

    for command, extensions in [(["+dmap", "shadowOpt", "1", MAP], (".proc", ".cm")),
                                (["+runAAS", "-type", "aas32", "-playerFlood", MAP], (".aas32",))]:
        for ext in extensions:
            (scratch / f"maps/{MAP}{ext}").unlink(missing_ok=True)
        log = run(command[0][1:], command)
        if "map leaked" in log.lower():
            raise RuntimeError("Fixture leaked")
        for ext in extensions:
            built = scratch / f"maps/{MAP}{ext}"
            staged = game / f"maps/{MAP}{ext}"
            if built.exists():
                built.replace(staged)
            if staged.stat().st_mtime_ns < (game / f"maps/{MAP}.map").stat().st_mtime_ns:
                raise RuntimeError(f"Stale fixture product {staged}")
    bake = scratch / "configs/generator-jamb-grid.cfg"
    bake.write_text(f"devmap {MAP}\nwait 1\nremove runnerleft\nwait 160\nset g_stopTime 1\nbakeLightGrids force size64 samples64 blends1 bounce2 limit256 grid (64 64 128)\nquit\n")
    bake_log = run("bake", ["+set", "r_surfaceLights", "3", "+set", "r_subLights", "1",
                           "+set", "r_untaggedLights", "1", "+set", "r_shadows", "1",
                           "+set", "r_useLightGrid", "0", "+set", "com_skipLoadingContinue", "1",
                           "+exec", "configs/" + bake.name])
    if "bakeLightGrids: phase timings" not in bake_log:
        raise RuntimeError("Corridor grid did not finish baking")
    for suffix in (".lightgrid", ".lightgridpack"):
        src = scratch / f"maps/{MAP}{suffix}"
        if src.exists():
            src.replace(game / f"maps/{MAP}{suffix}")
        if (game / f"maps/{MAP}{suffix}").stat().st_mtime_ns < (game / f"maps/{MAP}.proc").stat().st_mtime_ns:
            raise RuntimeError(f"Stale grid {suffix}")
    commands = [f"devmap {MAP}", "waitMsec 1500", "god", "notarget", "noclip", "setviewpos 3400 -510 -766 7 61 0"]
    for lane, (start, end) in LANES.items():
        if lane == "left":
            commands += ["setviewpos 3480 -115 -766 8 247 0", "waitMsec 500",
                         'screenshot "screenshots/generator_jamb_left_start.png"',
                         "setviewpos 3500 -485 -758 8 104 0"]
        else:
            commands.append(f'spawn stormtrooper name runner{lane} origin "{start} -180 -828" angle 270')
        commands += [f'spawn func_static name marker navgoal_name dest navgoal_radius 12 solid 0 origin "{end} -468 -832"',
                     "waitMsec 400", f"testMission runner{lane}", f"""script '$runner{lane}.jkxStartNavGoal("dest")'"""]
        for tick in range(18):
            commands += ["waitMsec 500", f"testMission runner{lane}"]
            if tick == 4 and lane == "left":
                commands += ['screenshot "screenshots/generator_jamb_left.png"']
        commands += [f"remove runner{lane}", "remove marker", "waitMsec 100"]
    commands += ["setviewpos 3512 84 -764 5 270 0", "waitMsec 500",
                 'screenshot "screenshots/generator_jamb_field.png"', "testMission q3_usable_286"]
    cfg = scratch / "configs/generator-jamb.cfg"
    cfg.write_text("\n".join(commands) + "\n", encoding="ascii")
    log = run("play", ["+set", "r_useLightGrid", "1", "+set", "r_untaggedLights", "1", "+set", "r_surfaceLights", "3", "+set", "com_skipLoadingContinue", "1", "+exec", "configs/" + cfg.name], visible=True)
    check_crossings(log)


def check_crossings(log):
    if "Error: Unknown value" in log:
        raise RuntimeError("Navigation script failed")
    for lane, (_, end) in LANES.items():
        samples = [tuple(map(float, pos.split())) for pos in re.findall(
            rf"testMission: name=runner{lane} .*?origin=\(([^)]+)\)", log)]
        if len(samples) != 19:
            raise RuntimeError(f"{lane}: missing actor samples ({len(samples)})")
        crossing = [x for x, y, _ in samples if -352 <= y <= -288]
        final_x, final_y, _ = samples[-1]
        if not crossing or (final_x - end)**2 + (final_y + 468)**2 > 16**2:
            raise RuntimeError(f"{lane}: crossing samples {crossing}, final position {samples[-1]}")
        print(f"{lane}: crossed at x={crossing}, ended at {samples[-1]}")


if __name__ == "__main__":
    main()
