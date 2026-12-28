# Copyright (C) 2026 JKX
"""Compile a sealed Academy corridor with one skill- or team-only wall."""
import argparse
from pathlib import Path
from struct import pack
from tempfile import TemporaryDirectory
import time
from zipfile import ZipFile

from jkx_storm_media import PROFILE, ROOT, RUNTIME, native_run


def corridor(arena, child):
    lumps = [b""] * 18
    entities = '{ "classname" "worldspawn" "message" "Test" }\n'
    if child:
        boxes = [(-8, -144, 0, 8, 144, 192)]
        entities += '{ "classname" "fx_runner" "fxFile" "env/small_fire" "origin" "64 0 56" "targetname" "testgate" }\n'
    else:
        boxes = [(-272, -144, -16, 272, 144, 0), (-272, -144, 192, 272, 144, 208),
                 (-272, -144, 0, -256, 144, 192), (256, -144, 0, 272, 144, 192),
                 (-256, -144, 0, 256, -128, 192), (-256, 128, 0, 256, 144, 192)]
        spawn = "info_player_deathmatch" if arena else "info_player_start"
        for x in (-128, 128):
            entities += f'{{ "classname" "{spawn}" "origin" "{x} 0 56" }}\n'
        exclusion = '"notfree" "1"' if arena else '"spawnflags" "256"'
        entities += f'{{ "classname" "misc_bsp" "bspmodel" "testgate" "origin" "0 0 0" {exclusion} }}\n'
    lumps[0] = entities.encode() + b"\0"
    lumps[1] = pack("<64sii", b"textures/common/caulk", 128, 1)
    for i, box in enumerate(boxes):
        lumps[8] += pack("<3i", i * 6, 6, 0)
        for axis in range(3):
            for sign in (1, -1):
                normal = [0, 0, 0]
                normal[axis] = sign
                lumps[9] += pack("<3i", len(lumps[2]) // 16, 0, -1)
                lumps[2] += pack("<4f", *normal, sign * box[axis + (3 if sign > 0 else 0)])
    lumps[7] = pack("<6f4i", -272, -144, -16, 272, 144, 208, 0, 0, 0, len(boxes))
    header = b"RBSP" + pack("<i", 1)
    body = b""
    for lump in lumps:
        header += pack("<ii", 8 + 8 * len(lumps) + len(body), len(lump))
        body += lump + b"\0" * (-len(lump) % 4)
    return header + body


def run(args, folder, arena):
    stem = f"corridor_{time.time_ns()}"
    bsp = folder / "testcorridor.bsp"
    bsp.write_bytes(corridor(arena, False))
    with ZipFile(folder / "conditional.pk3", "w") as archive:
        archive.writestr("maps/testgate.bsp", corridor(arena, True))
        if arena:
            archive.writestr("scripts/testcorridor.arena", '{ map "mp/testcorridor" longname "Test" type "ffa team" }')
            archive.write(bsp, "maps/mp/testcorridor.bsp")
    command = ["+set", "r_screen", "1", "+set", "r_mode", "-1", "+set", "r_windowWidth", "1280",
               "+set", "r_windowHeight", "720", "+set", "in_mouse", "0", "+set", "s_noSound", "1",
               "+jkxQ3Convert", "--title", "jk3", "--mod", "conditional.pk3", "--namespace", "jk3",
               "scene", str(bsp), "0", stem, str(folder), "trim-lights", "8", "64", "surface-lights",
               "group-points", "brush-world", "+dmap", "savePath", "jk3/" + stem, "+quit"]
    native_run(RUNTIME / "jkx.exe", RUNTIME, args.q4.resolve(strict=True), PROFILE,
               ROOT / ".tmp/jkx/runtime-cache", stem, command, 180, visible=False, render_api="vulkan")
    folder = PROFILE / "jkx/maps/jk3"
    base = folder / stem
    assert base.with_suffix(".submaps").stat().st_size == 4
    for suffix in (["", "__bsp_team"] if arena else ["", "__bsp_medium", "__bsp_hard"]):
        name = folder / (stem + suffix)
        scene = name.with_suffix(".map").read_text()
        assert scene.count("brushDef3") == 6 + bool(suffix), name
        assert ("testgate" in scene) == bool(suffix), name
        for ext in (".cm", ".proc", ".aas32"):
            data = name.with_suffix(ext).read_bytes()
            assert data, name
            if ext == ".aas32":
                # Cluster zero is reserved. The wall splits the playable cluster in two.
                assert f"clusters {2 + bool(suffix)} {{".encode() in data, name
            if ext == ".cm" and suffix:
                assert data != base.with_suffix(ext).read_bytes(), name
        print(name.name, scene.count("brushDef3"))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--academy-base", type=Path, required=True)
    args = parser.parse_args()
    with TemporaryDirectory(dir=ROOT / ".tmp") as work:
        for path in args.academy_base.glob("assets[01235].pk3"):
            (Path(work) / path.name).hardlink_to(path)
        for multiplayer in (False, True):
            run(args, Path(work), multiplayer)
