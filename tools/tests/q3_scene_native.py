#!/usr/bin/env python3
# Copyright (C) 2026 JKX
"""Qualify native material-bound scene export and dmap with original fixtures.

Requires a matching staged JKX rebuild runtime. Does not stage binaries, touch
playable content, mount Raven archives or qualify gameplay/rendered appearance.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
from pathlib import Path
import struct
import subprocess
import zipfile

ROOT = Path(__file__).resolve().parents[2]
STEM = "q3_bound_scene"
# Serialized Raven values, matching Q3 converter RavenFlags.h (not Q3 flags).
RAVEN_SURF_NODRAW = 0x200000
RAVEN_SOLID_OPAQUE = 0x8001
RAVEN_SURF_SKY = 0x2000
ANIMATIONS = ("once", "loop", "clamp_loop", "frozen", "once_diffuse")
STRETCH_WAVES = {"square": "square", "triangle": "triangle", "saw": "sawtooth", "inverse": "inversesawtooth", "noise": "noise", "random": "random"}
RAVEN_FEEDBACK = 0x4000 | 0x8000 | 0x40000 | 0x80000 | 0x100000 | 0x400000


def digest(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def fixture(second: str = "textures/fixture/cutout", third: str = "TEXTURES/FIXTURE/METAL",
            third_flags: int | None = None, second_flags: int | None = None,
            sprite_patch: bool = False, fog_volume: bool = False, script_root: bool = False,
            runner_entities: bool = False, breakable_flags: int = 32, visible_breakable: bool = False,
            breakable_health: int | None = 10) -> bytes:
    lumps = [b""] * 18
    world = (b'{"classname" "worldspawn" "ambient" "51" "_color" "1 .5 0"}\n'
             if fog_volume else b'{"classname" "worldspawn"}\n')
    if script_root:
        world = b'{"classname" "worldspawn" "UseScript" "Scripts/Fixture/A.IBI"}\n'
    lumps[0] = (world +
                (b'{"classname" "info_player_start" "origin" "0 0 48" "target" "level_start"}\n'
                 if runner_entities else b'{"classname" "info_player_start" "origin" "0 0 48"}\n') +
                b'{"classname" "target_speaker" "targetname" "deferred_audio"}\n'
                b'{"classname" "light" "origin" "0 0 64" "scale" "0"}\n'
                b'{"classname" "light" "origin" "0 0 64" "scale" ".1"}\n'
                b'{"classname" "light" "origin" "0 0 64" "target" "fixture_aim"}\n'
                b'{"classname" "info_null" "targetname" "fixture_aim" "origin" "64 0 64"}\0')
    if runner_entities:
        lumps[0] = (lumps[0][:-1] +
                    b'\n{"classname" "target_scriptrunner" "targetname" "fixture_runner" '
                    b'"usescript" "Fixture/runner_ok" "delay" "0.125" "count" "2" "spawnflags" "129"}\n'
                    b'{"classname" "target_scriptrunner" "targetname" "level_start" '
                    b'"usescript" "fixture/level_start"}\n'
                    b'{"classname" "target_scriptrunner" "targetname" "fixture_armor" '
                    b'"usescript" "fixture/armor" "count" "-1"}\n'
                    b'{"classname" "target_scriptrunner" "targetname" "fixture_force_boost" '
                    b'"usescript" "fixture/force_boost"}\n'
                    b'{"classname" "target_scriptrunner" "targetname" "fixture_force_reset" '
                    b'"usescript" "fixture/force_reset"}\n'
                    b'{"classname" "target_scriptrunner" "targetname" "fixture_throw_grant" '
                    b'"usescript" "fixture/throw_grant"}\n'
                    b'{"classname" "target_scriptrunner" "targetname" "fixture_throw_clear" '
                    b'"usescript" "fixture/throw_clear"}\n'
                    b'{"classname" "target_scriptrunner" "targetname" "fixture_self_grant" '
                    b'"usescript" "fixture/self_grant"}\n'
                    b'{"classname" "target_scriptrunner" "targetname" "fixture_self_clear" '
                    b'"usescript" "fixture/self_clear"}\n'
                    b'{"classname" "target_scriptrunner" "targetname" "fixture_grip_grant" '
                    b'"usescript" "fixture/grip_grant"}\n'
                    b'{"classname" "target_scriptrunner" "targetname" "fixture_grip_clear" '
                    b'"usescript" "fixture/grip_clear"}\n'
                    b'{"classname" "target_scriptrunner" "targetname" "fixture_light_mind_grant" '
                    b'"usescript" "fixture/light_mind_grant"}\n'
                    b'{"classname" "target_scriptrunner" "targetname" "fixture_light_mind_clear" '
                    b'"usescript" "fixture/light_mind_clear"}\n'
                    b'{"classname" "target_scriptrunner" "usescript" "fixture/a"}\n'
                    b'{"classname" "target_scriptrunner" "usescript" "fixture/task_without_wait"}\n'
                    b'{"classname" "target_relay" "targetname" "fixture_entry" "target" "fixture_runner" '
                    b'"delay" "0.25" "wait" "-1"}\n'
                    b'{"classname" "target_activate" "targetname" "enable" "target" "fixture_entry"}\n'
                    b'{"classname" "target_deactivate" "targetname" "disable" "target" "fixture_entry"}\n'
                    b'{"classname" "target_counter" "targetname" "counter" "target" "fixture_entry" '
                    b'"target2" "progress" "count" "7"}\n'
                    b'{"classname" "target_counter" "targetname" "callback_counter" '
                    b'"usescript" "fixture/counter" "count" "2"}\n'
                    b'{"classname" "trigger_once" "model" "*1" "targetname" "switch" '
                    b'"spawnflags" "7" "angle" "270" "usescript" "fixture/counter" "target" "panel"}\n'
                    b'{"classname" "func_usable" "model" "*1" "targetname" "panel"}\n'
                    b'{"classname" "func_usable" "model" "*1" "targetname" "panel" "spawnflags" "1"}\n'
                    b'{"classname" "func_static" "model" "*1" "script_targetname" "fixture_pipe" "endframe" "2"}\n'
                    b'{"classname" "func_usable" "model" "*5" "targetname" "fixture_code_panel" '
                    b'"usescript" "fixture/code_panel" "target" "fixture_code_display" "endframe" "1"}\n'
                    b'{"classname" "func_usable" "model" "*5" "targetname" "fixture_code_display" "endframe" "1"}\n'
                    b'{"classname" "target_scriptrunner" "targetname" "door_opening" "usescript" "fixture/door_opening"}\n'
                    b'{"classname" "target_scriptrunner" "targetname" "door_opened" "usescript" "fixture/door_opened"}\n'
                    b'{"classname" "target_scriptrunner" "targetname" "door_closed" "usescript" "fixture/door_closed"}\n'
                    b'{"classname" "func_door" "model" "*2" "targetname" "panel" '
                    b'"target" "door_opening" "opentarget" "door_opened" "closetarget" "door_closed" '
                    b'"spawnflags" "20" "angle" "-1" "lip" "-8" "soundset" "fixture_door"}\n'
                    b'{"classname" "trigger_once" "model" "*3" "spawnflags" "16" '
                    b'"NPC_targetname" "fixture_jan" "target" "npc_arrived"}\n'
                    b'{"classname" "target_scriptrunner" "targetname" "npc_arrived" '
                    b'"usescript" "fixture/npc_arrived"}\n'
                    b'{"classname" "waypoint_navgoal_4" "targetname" "leave_lift" "origin" "-88 24 3" '
                    b'"spawnflags" "1"}\n'
                    b'{"classname" "waypoint_navgoal" "targetname" "control" "origin" "0 32 3" "radius" "48"}\n'
                    b'{"classname" "target_scriptrunner" "targetname" "nav_runner" "count" "2" '
                    b'"usescript" "fixture/navgoal"}\n'
                    b'{"classname" "target_autosave" "targetname" "fixture_checkpoint" "origin" "-80 -64 20"}\n'
                    + f'{{"classname" "func_breakable" "model" "*4" "spawnflags" "{breakable_flags}" '.encode()
                    + (b'' if breakable_health is None else f'"health" "{breakable_health}" '.encode()) +
                    b'"target" "breakable_done"}\n'
                    b'{"classname" "target_scriptrunner" "targetname" "breakable_done" '
                    b'"usescript" "fixture/breakable_done"}\n'
                    b'{"classname" "func_usable" "model" "*6" "script_targetname" "fixture_render_pipe" "endframe" "2"}\0')
    shaders = ["textures/fixture/metal", second, third, "textures/absent/nodraw"]
    lumps[1] = b"".join(name.encode().ljust(64, b"\0") + struct.pack("<II", RAVEN_SURF_NODRAW if i == 3 else
                            second_flags if i == 1 and second_flags is not None else
                            third_flags if i == 2 and third_flags is not None else RAVEN_FEEDBACK,
                            0x80000008 if fog_volume and i == 1 else RAVEN_SOLID_OPAQUE) for i, name in enumerate(shaders))
    vertices = []
    indices = []
    surfaces = []
    for i in range(4):
        x = -96 + i * 48
        first_vertex, first_index = len(vertices), len(indices)
        patch = sprite_patch and i == 1
        points = ([(x+20*col, -48+48*row, col*.5, row*.5) for row in range(3) for col in range(3)]
                  if patch else [(x, -48, 0, 0), (x+40, -48, 1, 0),
                                 (x+40, 48, 1, 1), (x, 48, 0, 1)])
        for px, py, u, v in points:
            vertices.append(struct.pack("<3f2f8f3f16B", px, py, 1, u, v, *([0.0]*8), 0, 0, 1,
                                        *([100+i*20, 120, 180, 128]*4)))
        if not patch:
            indices.extend([0, 2, 1, 0, 3, 2])
        surface = bytearray(148)
        struct.pack_into("<7i", surface, 0, i, 0 if fog_volume and i < 2 else -1, 2 if patch else 1,
                         first_vertex, len(points), first_index, 0 if patch else 6)
        if patch:
            struct.pack_into("<2i", surface, 140, 3, 3)
        surface[28:36] = b"\xff" * 8
        for slot in range(4):
            struct.pack_into("<i", surface, 36+slot*4, -1)
        surfaces.append(surface)
    # The generic conversion fixture reuses a floor quad for its inline
    # models. The visual saber check needs the six actual box faces.
    box_surface = len(surfaces)
    if visible_breakable:
        low = (80, -112, 0)
        high = (112, -88, 48)
        for axis in range(3):
            for positive in (False, True):
                face = bytearray(surfaces[0])
                struct.pack_into("<4i", face, 12, len(vertices), 4, len(indices), 6)
                normal = [0, 0, 0]
                normal[axis] = 1 if positive else -1
                for u, v in ((0, 0), (1, 0), (1, 1), (0, 1)):
                    point = list(low)
                    point[axis] = high[axis] if positive else low[axis]
                    for k, upper in (((axis + 1) % 3, u), ((axis + 2) % 3, v)):
                        point[k] = high[k] if upper else low[k]
                    vertices.append(struct.pack("<3f2f8f3f16B", *point, u, v, *([0.0]*8),
                                                *normal, *([255]*16)))
                indices.extend((0, 2, 1, 0, 3, 2) if positive else (0, 1, 2, 0, 2, 3))
                surfaces.append(face)
    lumps[10] = b"".join(vertices)
    lumps[11] = struct.pack("<"+"i"*len(indices), *indices)
    lumps[13] = b"".join(surfaces)
    boxes = [((-144, -144, -16), (-128, 144, 144)), ((128, -144, -16), (144, 144, 144)),
             ((-128, -144, -16), (128, -128, 144)), ((-128, 128, -16), (128, 144, 144)),
             ((-128, -128, -16), (128, 128, 0)), ((-128, -128, 128), (128, 128, 144))]
    if runner_entities:
        boxes.append(((-48, -48, 24), (48, 48, 112)))
        boxes.append(((88, 72, 24), (104, 104, 48)))
        boxes.append(((-112, 64, 0), (-48, 112, 96)))
        boxes.append(((80, -112, 0), (112, -88, 48)))
        boxes.append(((80, 24, 24), (112, 48, 88)))
    planes = []
    sides = []
    brushes = []
    for low, high in boxes:
        first = len(sides)
        for axis in range(3):
            for sign in (1, -1):
                normal = [0.0]*3
                normal[axis] = float(sign)
                sides.append(struct.pack("<iii", len(planes), 0, -1))
                planes.append(struct.pack("<4f", *normal, high[axis] if sign == 1 else -low[axis]))
        brushes.append(struct.pack("<iii", first, 6, 0))
    if fog_volume:
        low, high = (-64, -32, 16), (48, 64, 80)
        first = len(sides)
        for axis in range(3):
            for sign in (-1, 1):
                normal = [0.0]*3
                normal[axis] = float(sign)
                sides.append(struct.pack("<iii", len(planes), 1, -1))
                planes.append(struct.pack("<4f", *normal, -low[axis] if sign < 0 else high[axis]))
        lumps[12] = struct.pack("<64sii", second.encode(), len(brushes), 0)
        brushes.append(struct.pack("<iii", first, 6, 1))
    lumps[2] = b"".join(planes)
    lumps[8] = b"".join(brushes)
    lumps[9] = b"".join(sides)
    world_brushes = len(brushes) - 5 * int(runner_entities)
    lumps[7] = struct.pack("<6f4i", -144, -144, -16, 144, 144, 144, 0, 4, 0, world_brushes)
    if runner_entities:
        lumps[7] += struct.pack("<6f4i", -48, -48, 24, 48, 48, 112, 0, 1, world_brushes, 1)
        lumps[7] += struct.pack("<6f4i", 88, 72, 24, 104, 104, 48, 0, 1, world_brushes + 1, 1)
        lumps[7] += struct.pack("<6f4i", -112, 64, 0, -48, 112, 96, 0, 0, world_brushes + 2, 1)
        lumps[7] += struct.pack("<6f4i", 80, -112, 0, 112, -88, 48, box_surface if visible_breakable else 0, 6 if visible_breakable else 1, world_brushes + 3, 1)
        lumps[7] += struct.pack("<6f4i", 80, 24, 24, 112, 48, 88, 0, 1, world_brushes + 4, 1)
        lumps[7] += struct.pack("<6f4i", -96, -48, 0, -56, 48, 0, 0, 1, 0, 0)
    header = bytearray(b"RBSP" + struct.pack("<i", 1) + b"\0"*144)
    offset = len(header)
    for i, data in enumerate(lumps):
        struct.pack_into("<ii", header, 8+i*8, offset, len(data))
        offset += len(data)
    return bytes(header) + b"".join(lumps)


def chunks(data: bytes) -> dict[str, list[bytes]]:
    if data[:4] != b"FORM" or data[8:12] != b"LWO2" or struct.unpack_from(">I", data, 4)[0] != len(data)-8:
        raise AssertionError("Invalid generated LWO envelope")
    result: dict[str, list[bytes]] = {}
    at = 12
    while at < len(data):
        size = struct.unpack_from(">I", data, at+4)[0]
        if at+8+size > len(data):
            raise AssertionError("Truncated LWO chunk")
        result.setdefault(data[at:at+4].decode("ascii"), []).append(data[at+8:at+8+size])
        at += 8+size+(size & 1)
    return result


def sky_tga(face: int, edge: int) -> bytes:
    header = struct.pack("<BBBHHBHHHHBB", 0, 0, 2, 0, 0, 0, 0, 0, edge, edge, 32, 0x28)
    return header + bytes(channel for y in range(edge) for x in range(edge)
                          for channel in (30+y*17, 20+x*15, 40+face*20, 255))


def expected_sky_pixels(face: int, source_edge: int, edge: int) -> bytes:
    source = sky_tga(face, source_edge)[18:]
    step = (source_edge << 16) // edge
    result = bytearray()
    for y in range(edge):
        y1 = ((y*4+1)*source_edge) // (edge*4)
        y2 = ((y*4+3)*source_edge) // (edge*4)
        for x in range(edge):
            x1 = ((step >> 2)+x*step) >> 16
            x2 = (3*(step >> 2)+x*step) >> 16
            for channel in range(4):
                result.append(sum(source[(sy*source_edge+sx)*4+channel] for sy in (y1, y2) for sx in (x1, x2)) >> 2)
    return bytes(result)


def write_commands(path: Path, commands: list[str]) -> None:
    # A CFG keeps the fixture below Q4's startup command limit.
    lines = []
    command = []
    for argument in commands:
        if argument.startswith("+"):
            if command:
                lines.append(" ".join(command))
            command = [argument[1:]]
        else:
            if any(character in argument for character in ('"', "\n", "\r")):
                raise ValueError("Fixture argument cannot be represented safely in native CFG")
            command.append('"'+argument.replace("\\", "/")+'"')
    if command:
        lines.append(" ".join(command))
    path.write_text("\n".join(lines)+"\n", encoding="utf-8")


def run(args: list[str], runtime: Path, log: Path, process_log: Path) -> str:
    options = {"creationflags": subprocess.CREATE_NO_WINDOW} if os.name == "nt" else {}
    with process_log.open("w", encoding="utf-8") as output:
        process = subprocess.Popen(args, cwd=runtime, stdout=output, stderr=subprocess.STDOUT, **options)
        print(f"Native fixture process {process.pid}", flush=True)
        code = process.wait()
    text = log.read_text(encoding="utf-8", errors="replace")
    if code or "Ignoring fs_game" in text or "execing q3_scene_test.cfg" not in text:
        raise AssertionError(f"Native fixture launch/configuration failed ({code})")
    return text


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--runtime", type=Path, required=True)
    parser.add_argument("--q4-base", type=Path, required=True)
    parser.add_argument("--test-cfg", type=Path, required=True)
    args = parser.parse_args()
    runtime = args.runtime.resolve()
    if runtime != ROOT / ".tmp/runtime/baseline":
        raise ValueError("Use the reusable baseline runtime; playable runtime paths are protected")
    scratch = ROOT / ".tmp/jkx-rebuild/bound-scene"
    profile = ROOT / ".tmp/jkx/test-profiles/converter-export"
    game = profile / "jkx"
    for path in (scratch, game):
        path.mkdir(parents=True, exist_ok=True)
        if path.is_symlink() or not path.resolve().is_relative_to(ROOT / ".tmp"):
            raise ValueError("Unexpected fixture output directory")
    light_assets = game / f"lights/jk2/{STEM}"
    for path in light_assets.glob("surface_light_*"):
        if path.is_file() and path.resolve().is_relative_to(game):
            path.unlink()
    stems = [STEM, "q3_bound_missing", "q3_bound_unsupported", "q3_bound_existing", "q3_bound_implicit",
             "q3_bound_feedback", "q3_implicit_direct", "q3_effect_glass", "q3_effect_floor", "q3_effect_constant",
             "q3_effect_wave", "q3_effect_noise", "q3_effect_random", "q3_effect_random_limits", "q3_effect_square", "q3_effect_triangle", "q3_effect_saw", "q3_effect_inverse", "q3_effect_stretch", "q3_effect_stretch_order", "q3_effect_motion", "q3_effect_rotate", "q3_effect_turb", "q3_effect_force", "q3_effect_water",
             "q3_sky_day", "q3_sky_sparse", "q3_sky_missing", "q3_sky_nonsquare", "q3_sky_corrupt",
             "q3_bound_sky", "q3_bound_sky_implicit", "q3_bound_sprite", "q3_bound_fog", "q3_bound_runners"]
    stems += ["q3_effect_stretch_"+kind for kind in STRETCH_WAVES]
    stems += ["q3_animation_"+kind for kind in (*ANIMATIONS, "missing")]
    for path in (game / "sound").glob("jk2_q3_bound_runners_cue_*.sndshd"):
        if path.is_file() and path.resolve() == path:
            path.unlink()
    for stem in stems:
        for directory in ("maps/q3convert", "models/jk2", "materials/jk2", "source/jk2",
                          "sound/jk2"):
            parent = game / directory
            for path in parent.glob(stem+"*") if parent.exists() else []:
                if path.is_file() and path.resolve().is_relative_to(game):
                    path.unlink()
        for i in range(4):
            parent = game / "textures/jk2" / f"{stem}_m{i}"
            for path in parent.iterdir() if parent.exists() else []:
                if path.is_file() and path.resolve().is_relative_to(game):
                    path.unlink()
        parent = game / "textures/jk2" / stem
        for path in parent.iterdir() if parent.exists() else []:
            if path.is_file() and path.resolve().is_relative_to(game):
                path.unlink()
    for suffix in (".proc", ".lin", ".aas32", ".aas48", ".aas96"):
        path = runtime / "jkx/maps/q3convert" / (STEM+suffix)
        if not path.resolve().is_relative_to(runtime):
            raise ValueError("Unexpected compiler output path")
        path.unlink(missing_ok=True)
    cfg = game / "q3_scene_test.cfg"
    cfg.write_bytes(args.test_cfg.read_bytes())
    inputs = []
    for name, second in (("valid", "textures/fixture/cutout"), ("missing", "textures/fixture/missing"),
                          ("unsupported", "textures/fixture/unsupported")):
        path = scratch / (name+".bsp")
        path.write_bytes(fixture(second))
        inputs.append(path)
    path = scratch / "implicit.bsp"
    path.write_bytes(fixture("textures/panel", "TEXTURES\\PANEL"))
    inputs.append(path)
    sky_inputs = []
    for name, shader in (("sky", "textures/fixture/sky"), ("sky_implicit", "textures/panel")):
        path = scratch / (name+".bsp")
        path.write_bytes(fixture(shader, second_flags=RAVEN_SURF_SKY))
        sky_inputs.append(path)
    path = scratch / "feedback.bsp"
    path.write_bytes(fixture(third_flags=1))  # Serialized Raven solidwood material.
    inputs.append(path)
    panel = struct.pack("<BBBHHBHHHHBB", 0, 0, 2, 0, 0, 0, 0, 0, 2, 2, 32, 0x28) + bytes([20, 50, 180, 255])*4
    archive_path = scratch / "assets0.pk3"
    with zipfile.ZipFile(archive_path, "w", compression=zipfile.ZIP_DEFLATED) as archive:
        archive.writestr("maps/icarus_fixture.bsp", fixture(script_root=True))
        value = b"fixture_target\0"
        cue = struct.pack("<IIB", 20, 2, 0)
        for field in (b"CHAN_AUTO\0", b"sound/fixture.wav\0"):
            cue += struct.pack("<II", 4, len(field)) + field
        wav = struct.pack("<4sI8sIHHIIHH4sIhh", b"RIFF", 40, b"WAVEfmt ", 16,
                          1, 1, 44100, 88200, 2, 16, b"data", 4, 3000, -3000)
        archive.writestr("sound/fixture.wav", wav)
        archive.writestr("sound/sound.txt", "; comment\nbmodelSet fixture_door\n"
                         "subWaves movers/doors start loop end start end\n")
        door_pcm = struct.pack("<hh", 3000, -3000) * 2205
        door_wav = struct.pack("<4sI8sIHHIIHH4sI", b"RIFF", 36 + len(door_pcm), b"WAVEfmt ", 16,
                               1, 1, 44100, 88200, 2, 16, b"data", len(door_pcm)) + door_pcm
        for cue_name in ("start", "loop", "end"):
            archive.writestr(f"sound/movers/doors/{cue_name}.wav", door_wav)
        def string_block(opcode, *values):
            fields = [value.encode() + b"\0" for value in values]
            return struct.pack("<IIB", opcode, len(fields), 0) + b"".join(
                struct.pack("<II", 4, len(field)) + field for field in fields)

        script_header = b"IBI\0" + struct.pack("<f", 1.57)
        archive.writestr("scripts/fixture/runner_ok.ibi", script_header +
                         struct.pack("<IIBII", 30, 1, 0, 4, len(value)) + value + cue + cue +
                         string_block(32, "fixture/run_child") + string_block(29, "JKX_RUN_PARENT_CONTINUED"))
        archive.writestr("scripts/fixture/run_child.ibi", script_header +
                         struct.pack("<IIBIIf", 23, 1, 0, 6, 4, 100) + string_block(29, "JKX_RUN_CHILD_FINISHED"))

        def float_branch(variable, literal, then, otherwise=None):
            get = struct.pack("<IIBIIfIIf", 38, 5, 0, 36, 4, 36, 6, 4, 6)
            test = string_block(38, variable)[9:] + struct.pack("<IIIIIf", 17, 4, 0, 6, 4, literal)
            end = struct.pack("<IIB", 25, 0, 0)
            branch = get + test + then + end
            return branch if otherwise is None else branch + struct.pack("<IIB", 39, 0, 0) + otherwise + end

        pipe_affect = (struct.pack("<IIB", 19, 2, 0) + string_block(19, "fixture_pipe")[9:]
                       + struct.pack("<IIf", 6, 4, 56))
        pipe_end = (struct.pack("<IIB", 26, 2, 0) + string_block(26, "SET_ENDFRAME")[9:]
                    + struct.pack("<IIf", 6, 4, 1))
        pipe_frame = (struct.pack("<IIB", 26, 2, 0) + string_block(26, "SET_ANIMFRAME")[9:]
                      + struct.pack("<IIf", 6, 4, 3))
        archive.writestr("scripts/fixture/breakable_done.ibi", b"IBI\0" + struct.pack("<f", 1.57) +
                         string_block(29, "JKX_HEAVY_BREAKABLE_TARGET") + pipe_affect +
                         string_block(26, "SET_SHADER_ANIM", "false") + pipe_end + pipe_frame +
                         string_block(26, "SET_FUNC_USABLE_VISIBLE", "false") +
                         struct.pack("<IIB", 25, 0, 0))
        archive.writestr("scripts/fixture/level_start.ibi", b"IBI\0" + struct.pack("<f", 1.57) +
                         string_block(29, "JKX_AUTHORED_LEVEL_START"))
        archive.writestr("scripts/fixture/code_panel.ibi", b"IBI\0" + struct.pack("<f", 1.57) +
                         string_block(26, "fixture_code_uses", "+1"))
        armor_affect = (struct.pack("<IIB", 19, 2, 0) + string_block(19, "kyle")[9:]
                        + struct.pack("<IIf", 6, 4, 56))
        def armor_set(value):
            return (struct.pack("<IIB", 26, 2, 0) + string_block(26, "SET_ARMOR")[9:]
                    + struct.pack("<IIf", 6, 4, value))
        armor_script = float_branch("SET_SKILL", 0, armor_set(100),
                                    float_branch("SET_SKILL", 1, armor_set(50)))
        archive.writestr("scripts/fixture/armor.ibi", b"IBI\0" + struct.pack("<f", 1.57) + armor_affect +
                         armor_script + struct.pack("<IIB", 25, 0, 0))
        for phase, level in (("boost", "2"), ("reset", "0")):
            archive.writestr(f"scripts/fixture/force_{phase}.ibi", b"IBI\0" + struct.pack("<f", 1.57)
                             + armor_affect + string_block(26, "SET_FORCE_JUMP_LEVEL", level)
                             + struct.pack("<IIB", 25, 0, 0))
        for phase, level in (("grant", "1"), ("clear", "0")):
            archive.writestr(f"scripts/fixture/throw_{phase}.ibi", b"IBI\0" + struct.pack("<f", 1.57)
                             + armor_affect + string_block(26, "SET_FORCE_PUSH_LEVEL", level)
                             + string_block(26, "SET_FORCE_PULL_LEVEL", level) + struct.pack("<IIB", 25, 0, 0))
        for phase, level in (("grant", "2"), ("clear", "0")):
            archive.writestr(f"scripts/fixture/self_{phase}.ibi", b"IBI\0" + struct.pack("<f", 1.57)
                             + armor_affect + string_block(26, "SET_FORCE_SPEED_LEVEL", level)
                             + string_block(26, "SET_FORCE_HEAL_LEVEL", level) + struct.pack("<IIB", 25, 0, 0))
        for phase, level in (("grant", "2"), ("clear", "0")):
            archive.writestr(f"scripts/fixture/grip_{phase}.ibi", b"IBI\0" + struct.pack("<f", 1.57)
                             + armor_affect + string_block(26, "SET_FORCE_GRIP_LEVEL", level)
                             + struct.pack("<IIB", 25, 0, 0))
        for phase, level in (("grant", "2"), ("clear", "0")):
            archive.writestr(f"scripts/fixture/light_mind_{phase}.ibi", b"IBI\0" + struct.pack("<f", 1.57)
                             + armor_affect + string_block(26, "SET_FORCE_MINDTRICK_LEVEL", level)
                             + string_block(26, "SET_FORCE_LIGHTNING_LEVEL", level) + struct.pack("<IIB", 25, 0, 0))
        message = b"counter fixture\0"
        archive.writestr("scripts/fixture/counter.ibi", b"IBI\0" + struct.pack("<f", 1.57) +
                         struct.pack("<IIBIIf", 43, 2, 0, 6, 4, 6)
                         + string_block(43, "fixture_global")[9:] + string_block(26, "fixture_global", "2")
                         + struct.pack("<IIBII", 29, 1, 0, 4, len(message)) + message)
        message = b"JKX_NAMED_NPC_TRIGGER\0"
        archive.writestr("scripts/fixture/npc_arrived.ibi", b"IBI\0" + struct.pack("<f", 1.57) +
                         struct.pack("<IIBII", 29, 1, 0, 4, len(message)) + message)
        voice_pcm = struct.pack("<hh", 3000, -3000) * (44100 * 15 // 2)
        voice_wav = struct.pack("<4sI8sIHHIIHH4sI", b"RIFF", 36 + len(voice_pcm), b"WAVEfmt ", 16,
                                1, 1, 44100, 88200, 2, 16, b"data", len(voice_pcm)) + voice_pcm
        archive.writestr("sound/fixture_long_voice.wav", voice_wav)
        for phase in ("opening", "opened", "closed"):
            message = f"JKX_DOOR_{phase.upper()}_TARGET".encode() + b"\0"
            body = struct.pack("<IIBII", 29, 1, 0, 4, len(message)) + message
            wrong_branch = string_block(29, "JKX_ICARUS_WRONG_BRANCH")
            if phase == "opening":
                body = (string_block(26, "fixture_global", "+3.5")
                        + float_branch("fixture_global", 5.5, body, wrong_branch))
            if phase == "closed":
                body = float_branch("fixture_global", 0, wrong_branch, body)
                task = b"fixture_task\0"
                declaration, dispatch, join = (
                    struct.pack("<IIBII", op, 1, 0, 4, len(task)) + task for op in (41, 42, 23)
                )
                wait = struct.pack("<IIBIIf", 23, 1, 0, 6, 4, 100)
                after = b"JKX_DOOR_TASK_JOINED\0"
                close_block = struct.pack("<IIB", 25, 0, 0)
                speech = (string_block(41, "speech") + string_block(20, "CHAN_VOICE", "sound/fixture_long_voice.wav")
                          + close_block)
                body = (declaration + wait + body + close_block + speech + dispatch + join + string_block(42, "speech")
                        + struct.pack("<IIBII", 29, 1, 0, 4, len(after)) + after)
            archive.writestr(f"scripts/fixture/door_{phase}.ibi", b"IBI\0" + struct.pack("<f", 1.57) + body)
        archive.writestr("scripts/fixture/task_without_wait.ibi", b"IBI\0" + struct.pack("<f", 1.57)
                         + declaration + wait + struct.pack("<IIB", 25, 0, 0) + dispatch)
        affect = (struct.pack("<IIB", 19, 2, 0) + string_block(19, "fixture_jan")[9:]
                  + struct.pack("<IIf", 6, 4, 56))
        end = struct.pack("<IIB", 25, 0, 0)
        archive.writestr("scripts/fixture/navgoal.ibi", b"IBI\0" + struct.pack("<f", 1.57)
                         + affect + string_block(26, "SET_BEHAVIOR_STATE", "BS_DEFAULT")
                         + string_block(26, "SET_WALKING", "false") + string_block(26, "SET_RUNNING", "true")
                         + string_block(26, "SET_LOOK_FOR_ENEMIES", "true")
                         + string_block(26, "SET_CHASE_ENEMIES", "false") + string_block(26, "SET_DONTFIRE", "true")
                         + string_block(26, "SET_IGNOREALERTS", "true")
                         + string_block(26, "SET_NO_COMBAT_TALK", "true")
                         + struct.pack("<IIB", 26, 2, 0) + string_block(26, "SET_VISRANGE")[9:]
                         + struct.pack("<IIf", 6, 4, 512.5)
                         + struct.pack("<IIB", 26, 2, 0) + string_block(26, "SET_EARSHOT")[9:]
                         + struct.pack("<IIf", 6, 4, 256)
                         + struct.pack("<IIB", 26, 2, 0) + string_block(26, "SET_HEALTH")[9:]
                         + struct.pack("<IIf", 6, 4, 78)
                         + struct.pack("<IIB", 26, 2, 0) + string_block(26, "SET_AIM")[9:]
                         + struct.pack("<IIf", 6, 4, 4)
                         + string_block(41, "go") + string_block(26, "SET_NAVGOAL", "leave_lift")
                         + string_block(29, "JKX_ICARUS_NAVGOAL_ARRIVED") + end
                         + string_block(42, "go") + string_block(23, "go")
                         + string_block(29, "JKX_ICARUS_NAVGOAL_JOINED") + end)
        for script, dependencies in (("a", ("fixture/b",)), ("b", ("fixture/a", "fixture/missing"))):
            blocks = bytearray(b"IBI\0" + struct.pack("<f", 1.57))
            for dependency in dependencies:
                value = dependency.encode() + b"\0"
                blocks.extend(struct.pack("<IIBII", 32, 1, 0, 4, len(value)) + value)
            blocks.extend(struct.pack("<IIB", 50, 0, 0))
            archive.writestr(f"scripts/fixture/{script}.ibi", blocks)
        archive.writestr("shaders/fixture.shader", "textures/fixture/metal {\nmaterial hollowmetal\nsurfaceparm metalsteps\n"
                          "q3map_nolightmap\nq3map_surfacelight 80\n"
                          "{map $lightmap}\n{map textures/panel.tga blendFunc filter}\n}\n"
                          "textures/fixture/cutout {{map textures/panel.tga alphaFunc GE128}}\n"
                          "textures/fixture/unsupported {{videoMap missing.roq}}\n"
                          "textures/fixture/fog {\nsurfaceparm fog\nsurfaceparm nonsolid\nfogparms ( .25 .5 1 ) 4000\n}\n"
                          "textures/fixture/sprite {\ndeformVertexes autoSprite\n{map textures/panel.tga blendFunc add alphaFunc GE128}\n}\n"
                          + "".join(f"textures/fixture/animation_{kind} {{\n{{map textures/panel.tga}}\n{{{directive} {rate} textures/panel.tga textures/anim_second.tga textures/panel.tga\nblendFunc add}}\n}}\n"
                                    for kind, directive, rate in (("once", "oneShotAnimMap", 2), ("loop", "animMap", 2),
                                                                  ("clamp_loop", "clampAnimMap", 2), ("frozen", "animMap", 0)))
                          + "textures/fixture/animation_once_diffuse {\n{oneShotAnimMap 2 textures/panel.tga textures/anim_second.tga textures/panel.tga}\n}\n"
                          "textures/fixture/animation_missing {\n{oneShotAnimMap 1 textures/panel.tga textures/missing_frame.tga}\n}\n"
                          + "textures/fixture/glass {\nsurfaceparm trans\n"
                          "{map textures/panel.tga blendFunc GL_ZERO GL_ONE_MINUS_SRC_COLOR}\n"
                          "{map textures/absent_environment.tga blendFunc add tcGen environment}\n"
                          "{map textures/panel.tga blendFunc blend}\n}\n"
                          "textures/fixture/floor {\n{map $lightmap}\n{map textures/panel.tga blendFunc filter}\n"
                          "{map textures/absent_environment.tga blendFunc GL_SRC_ALPHA GL_ONE detail alphaGen const .25 tcGen environment}\n}\n"
                          "textures/fixture/constant {{map textures/panel.tga rgbGen const (.5 1 .25) alphaGen const .5 blendFunc blend}}\n"
                          "textures/fixture/motion {\nq3map_tesssize 64\n{map textures/panel.tga\n"
                          "tcMod scroll .25 -.5\ntcMod scale 2 3\ntcMod rotate 90\n}}\n"
                          "textures/fixture/square {{map textures/panel.tga\nrgbGen wave square .5 .5 .125 -2\n}}\n"
                          "textures/fixture/triangle {{map textures/panel.tga\nrgbGen wave triangle .5 .5 .125 -2\n}}\n"
                          "textures/fixture/saw {{map textures/panel.tga\nrgbGen wave sawtooth .5 .5 .125 -2\n}}\n"
                          "textures/fixture/inverse {{map textures/panel.tga\nalphaGen wave inversesawtooth .5 .5 .125 -2\n}}\n"
                          "textures/fixture/random {{map textures/panel.tga\nrgbGen wave random .2 .7 1.25 1\nalphaGen wave random .1 .8 17.5 .5\n}}\n"
                          "textures/fixture/random_limits {{map textures/panel.tga\nrgbGen wave random .2 .7 0 -1\nalphaGen wave random .1 .8 0 3\n}}\n"
                          "textures/fixture/wave {{map textures/panel.tga\nrgbGen wave sin .5 .75 0 1\nalphaGen wave sin .5 .5 -.25 1\n}}\n"
                          "textures/fixture/noise {{map textures/panel.tga\nrgbGen wave noise .5 .5 0 1\n}}\n"
                          + "".join(f"textures/fixture/stretch_{kind} {{{{map textures/panel.tga\ntcMod stretch {wave} 1 .1 0 .5\n}}}}\n"
                                    for kind, wave in STRETCH_WAVES.items())
                          + "textures/fixture/stretch {{map textures/panel.tga\ntcMod stretch sin 0 .2 0 1\n}}\n"
                          "textures/fixture/stretch_order {{map textures/panel.tga\ntcMod scroll .25 -.5\ntcMod stretch sin 0 .2 0 1\n}}\n"
                          "textures/fixture/rotate {{map textures/panel.tga\ntcMod rotate 90\n}}\n"
                          "textures/fixture/turb {{map textures/panel.tga\ntcMod turb 7 .125 0 .25\n}}\n"
                          "textures/fixture/force {\nsurfaceparm forcefield\n{map textures/panel.tga}\n}\n"
                          "textures/fixture/water {\nsurfaceparm water\nq3map_novertexshadows\nsort seeThrough\n"
                          "deformvertexes wave 100 sin 0 1 0 1\n{map $lightmap}\n"
                          "{map textures/panel.tga blendFunc filter}\n}\n"
                          "textures/fixture/sky {\nsurfaceparm sky\nnotc\n"
                          "q3map_sun 1 .5 .25 100 0 90\nq3map_sun 1 .5 .25 100 0 90\n"
                          "skyParms textures/fixture/day 512 -\n}\n"
                          + "".join(f"textures/fixture/sky_{name} {{\nsurfaceparm sky\nnotc\n"
                                    f"skyParms textures/fixture/{name} 512 -\n}}\n"
                                    for name in ("sparse", "missing", "nonsquare", "corrupt")))
        archive.writestr("textures/panel.tga", panel)
        archive.writestr("textures/anim_second.tga", panel[:18]+bytes([180, 190, 30, 255])*4)
        # A readable image must not hide an unsupported explicit shader.
        archive.writestr("textures/fixture/unsupported.tga", panel)
        for face, suffix in enumerate(("rt", "lf", "bk", "ft", "up", "dn")):
            archive.writestr(f"textures/fixture/day_{suffix}.tga", sky_tga(face, 2 if face == 5 else 4))
            archive.writestr(f"textures/fixture/corrupt_{suffix}.tga", b"bad" if face == 5 else sky_tga(face, 4))
        archive.writestr("textures/fixture/sparse_rt.tga", sky_tga(0, 4))
        nonsquare = bytearray(sky_tga(0, 4))
        struct.pack_into("<H", nonsquare, 12, 2)
        archive.writestr("textures/fixture/nonsquare_rt.tga", nonsquare)
    inputs.append(archive_path)
    inputs += sky_inputs
    sprite_source = scratch / "sprite.bsp"
    sprite_source.write_bytes(fixture(second="textures/fixture/sprite", sprite_patch=True))
    inputs.append(sprite_source)
    fog_source = scratch / "fog.bsp"
    fog_source.write_bytes(fixture(second="textures/fixture/fog", fog_volume=True))
    inputs.append(fog_source)
    runner_source = scratch / "runner.bsp"
    runner_source.write_bytes(fixture(runner_entities=True))
    inputs.append(runner_source)
    before = {str(path): digest(path) for path in inputs}
    sentinel = game / "maps/q3convert/q3_bound_existing.map"
    sentinel.parent.mkdir(parents=True, exist_ok=True)
    sentinel.write_bytes(b"original caller-owned output\n")
    client = runtime / ("jkx.exe" if os.name == "nt" else "openQ4-client_x64")
    base = [str(client), "+set", "fs_basepath", str(args.q4_base.resolve()), "+set", "fs_savepath", str(profile),
            "+set", "fs_cachepath", str(ROOT / ".tmp/jkx/runtime-cache"), "+set", "fs_game", "jkx",
            "+set", "r_hiddenWindow", "1", "+set", "r_fullscreen", "0", "+set", "win_viewlog", "0",
            "+set", "ui_autoJoin", "0", "+set", "logFile", "2", "+set", "logFileName", "logs/q3-scene.log",
            "+exec", "q3_scene_test.cfg"]
    commands = []
    for source, stem in zip(inputs[:3]+inputs[:1]+inputs[3:5], stems[:6]):
        commands += ["+jkxQ3Convert", "scene", str(source), "0", stem, str(scratch)]
        if stem == STEM:
            commands += ["surface-lights"]
    commands += ["+jkxQ3Convert", "lights-info", str(inputs[0])]
    commands += ["+jkxQ3Convert", "icarus-map-info", str(scratch), "maps/icarus_fixture.bsp"]
    commands += ["+jkxQ3Convert", "scene", str(runner_source), "0", "q3_bound_runners", str(scratch), "jk2-runners"]
    commands += ["+rendererMaterialImageInfo", f"lights/jk2/{STEM}/surface_light_0", "0"]
    commands += ["+jkxQ3Convert", "material", str(scratch), "-", "textures/panel", "q3_implicit_direct"]
    for effect in ("glass", "floor", "constant", "motion", "rotate", "turb", "stretch", "stretch_order", "wave", "noise", "random", "random_limits", "square", "triangle", "saw", "inverse", "force", "water"):
        commands += ["+jkxQ3Convert", "material", str(scratch), "-", "textures/fixture/"+effect, "q3_effect_"+effect]
    for kind in STRETCH_WAVES:
        commands += ["+jkxQ3Convert", "material", str(scratch), "-", "textures/fixture/stretch_"+kind, "q3_effect_stretch_"+kind]
    for kind in (*ANIMATIONS, "missing"):
        commands += ["+jkxQ3Convert", "material", str(scratch), "-", "textures/fixture/animation_"+kind, "q3_animation_"+kind]
    for name in ("day", "sparse", "missing", "nonsquare", "corrupt"):
        shader = "textures/fixture/sky" + ("" if name == "day" else "_"+name)
        commands += ["+jkxQ3Convert", "material", str(scratch), "-", shader, "q3_sky_"+name]
    for source, stem in zip(sky_inputs, ("q3_bound_sky", "q3_bound_sky_implicit")):
        commands += ["+jkxQ3Convert", "scene", str(source), "0", stem, str(scratch)]
    for stem in ("q3_sky_day", "q3_sky_sparse", "q3_bound_sky_m1"):
        commands += ["+rendererMaterialImageInfo", f"textures/jk2/{stem}/material", "0"]
    uv_cases = [("motion", 1, .25, .5, 0, 0), ("motion", -1, .25, .5, -2, 0),
                ("rotate", 1, 1, .5, .5, 0), ("rotate", -1, 1, .5, .5, 1),
                ("turb", 1, .25, .5, .375, .625),
                ("stretch", 0, .25, .75, .25, .75),
                ("stretch", .25, .25, .75, -.75, 1.75),
                ("stretch", -.25, .25, .75, 1.75, -.75),
                ("stretch_order", .25, .25, .75, -.4375, 1.125)]
    noise_values = []
    seed = 0x31415926
    for _ in range(256):
        seed = (69069*seed+1) & 0xffffffff
        noise_values.append(2*((seed & 0x7fff)/32768-.5))
    color_cases = [("wave", 0, .5, 0), ("wave", .25, 1, .5), ("wave", .75, 0, .5)]
    for time in (0, 1, 1.5, -.5):
        integer = int(time//1)
        fraction = time-integer
        wave = noise_values[integer % 256]*(1-fraction)+noise_values[(integer+1) % 256]*fraction
        color_cases.append(("noise", time, .5+.5*wave, 1))
    periodic_tables = {
        "square": [1 if i < 512 else -1 for i in range(1024)],
        "triangle": [i/256 if i < 256 else (2-i/256 if i < 768 else i/256-4) for i in range(1024)],
        "saw": [i/1024 for i in range(1024)],
        "inverse": [1-i/1024 for i in range(1024)],
    }
    for effect, values in periodic_tables.items():
        for time in (0, .0625, .1875, .3125, .5, -.25, .1875-1/4096, .1875+1/4096):
            index = int(((.125-2*time) % 1)*1024)
            value = .5+.5*values[index]
            color_cases.append((effect, time, 1 if effect == "inverse" else value, value if effect == "inverse" else 1))
    for time in (0, 1/1024, 2/1024, -1/1024, 100/1024):
        rgb = .2+.7*(1+noise_values[int((time*1000+1.25)//1) % 256] <= 1)
        alpha = .1+.8*(1+noise_values[int((time*1000+17.5)//1) % 256] <= .5)
        color_cases.append(("random", time, rgb, alpha))
    color_cases.append(("random_limits", .75, .2, .9))
    for kind in STRETCH_WAVES:
        for time in (0, .5, 1, 1.5, 2, -.5):
            phase = time*.5
            if kind == "random":
                value = float(1+noise_values[int((time*1000)//1) % 256] <= .5)
            elif kind == "noise":
                integer = int(phase//1)
                fraction = phase-integer
                value = noise_values[integer % 256]*(1-fraction)+noise_values[(integer+1) % 256]*fraction
            else:
                value = periodic_tables[kind][int((phase % 1)*1024)]
            scale = 1/(1+.1*value)
            uv_cases.append(("stretch_"+kind, time, .25, .75, .5-.25*scale, .5+.25*scale))
    uv_cases += [(effect, time, .25, .5, .25, .5) for effect, time, _, _ in color_cases]
    for effect, time, s, t, _, _ in uv_cases:
        commands += ["+rendererMaterialUv", f"textures/jk2/q3_effect_{effect}/material",
                     "1", str(time), str(s), str(t)]
    animation_cases = []
    for kind in ANIMATIONS:
        for time in (-1, 0, .499, .5, .501, .999, 1, 1.499, 1.5, 10):
            index = 0 if time < 0 or kind == "frozen" else int(time*2)
            index = min(index, 2) if kind in ("once", "once_diffuse") else index % 3
            first_stage = 1 if kind == "once_diffuse" else 0
            for frame in range(3):
                animation_cases.append((first_stage+frame, time, int(frame == index)))
                commands += ["+rendererMaterialUv", f"textures/jk2/q3_animation_{kind}/material",
                             str(first_stage+frame), str(time), "0", "0"]
        for manual_frame in (0, 1, 2, 4, 65535):
            index = min(manual_frame, 2) if kind in ("once", "once_diffuse") else manual_frame % 3
            for frame in range(3):
                animation_cases.append((first_stage+frame, 0, int(frame == index)))
                commands += ["+rendererMaterialUv", f"textures/jk2/q3_animation_{kind}/material",
                             str(first_stage+frame), "0", "0", "0", "1", str(manual_frame)]
    for frame in range(3):
        commands += ["+rendererMaterialImageInfo", "textures/jk2/q3_animation_once/material", str(frame)]
    commands += ["+jkxQ3Convert", "scene", str(sprite_source), "0", "q3_bound_sprite", str(scratch)]
    commands += ["+jkxQ3Convert", "scene", str(fog_source), "0", "q3_bound_fog", str(scratch)]
    for stem in (STEM, "q3_bound_implicit", "q3_bound_feedback", "q3_bound_sprite"):
        commands += ["+touchModel", f"models/jk2/{stem}.lwo", "+printModel", f"models/jk2/{stem}.lwo"]
    commands += ["+quit"]
    log = game / "logs/q3-scene.log"
    write_commands(game / "q3_scene_commands.cfg", commands)
    text = run(base+["+exec", "q3_scene_commands.cfg"], runtime, log, scratch / "export-process.log")
    if ("1 roots, 2 decoded scripts, 5 blocks, 1 missing, 0 invalid, 0 unresolved RUN" not in text
            or "scripts/fixture/b.ibi:8 -> scripts/fixture/a.ibi" not in text
            or "missing ICARUS dependency 'scripts/fixture/missing.ibi'" not in text):
        raise AssertionError("ICARUS closure lost canonical roots, cyclic edges or missing dependencies")
    runner_map = game / "maps/q3convert/q3_bound_runners.map"
    runner_text = runner_map.read_text()
    runner_script = runner_map.with_suffix(".script").read_text()
    if 'sys.strToFloat( sys.getcvar( "g_skill" ) ) == 0' not in runner_script:
        raise AssertionError("Authored SET_SKILL must read the native difficulty")
    child = re.search(r'void (icarus_runner_\d+_run_1)\( entity owner \) \{\s*'
                      r'sys\.wait\( 0\.100000000 \);\s*sys\.println\( "JKX_RUN_CHILD_FINISHED" \);', runner_script)
    if child is None or not re.search(re.escape(child[1]) + r'\( owner \);\s*'
                                     r'sys\.println\( "JKX_RUN_PARENT_CONTINUED" \);', runner_script):
        raise AssertionError("Campaign RUN lost the child's wait or the parent's continuation")
    if (runner_text.count('"classname" "script_runner"') != 19
            or runner_text.count('"classname" "relay"') != 3
            or runner_text.count('"classname" "world_target"') != 3
            or 'prepared 4 native JK2 point relays, 0 deferred' not in text
            or '"set_active" "1"' not in runner_text or '"set_active" "0"' not in runner_text
            or '"count" "7"' not in runner_text or '"counter_target2" "progress"' not in runner_text
            or '"source_targetname" "callback_counter"' not in runner_text
            or 'sys.println( "counter fixture" );' not in runner_script
            or 'prepared 19 native JK2 script runners, 2 deferred' not in text
            or any(key not in runner_text for key in ('"title" "jk2"', '"delay" "0.125"', '"count" "2"',
                                                      '"inactive" "1"', '"run_on_activator" "1"',
                                                      '"source_targetname" "fixture_runner"',
                                                      '"source_target" "fixture_runner"', '"wait" "-1"'))
            or 'owner.useNamedTarget( "fixture_target"' not in runner_script):
        raise AssertionError("Native runner export lost source identity, policy or callback")
    trigger = re.search(r'"classname" "trigger_multiple"\n"name" "(q3_trigger_\d+)"\n"model" "\1"(.*?)trigmulti',
                        runner_text, re.S)
    if (trigger is None or any(key not in trigger[2] for key in
                              ('"require_use" "1"', '"angleFacing" "270"', '"angleLimit" "60"', '"call" '))):
        raise AssertionError("Native trigger lost its inline model, callback or authored touch conditions")
    if '"spawn_target" "level_start"' not in runner_text:
        raise AssertionError("Native player start lost its authored output")
    usable = re.findall(r'"name" "q3_usable_(\d+)"\n"clipmodel" "q3_usable_clip_\1"\n"model" "[^"]+_b1\.lwo"'
                        r'\n"solid" "1"\n"hide" "([01])"', runner_text)
    pipe = re.search(r'"name" "(q3_usable_\d+)"([^}]*"source_script_targetname" "fixture_pipe"[^}]*)}', runner_text)
    render_pipe = re.search(r'"name" "(q3_usable_\d+)"([^}]*"source_script_targetname" "fixture_render_pipe"[^}]*)}', runner_text)
    if render_pipe is None or '"solid" "0"' not in render_pipe[2] or '"clipmodel"' in render_pipe[2]:
        raise AssertionError("Render-only pipe must not acquire a collision model")
    if pipe is None or '"anim_end" "2"' not in pipe[2] or '"shaderParm8" "1"' not in pipe[2]:
        raise AssertionError("The script-only usable lost its shader frame state")
    code_panel = re.search(r'"name" "(q3_usable_\d+)"([^}]*"source_targetname" "fixture_code_panel"[^}]*)}', runner_text)
    code_display = re.search(r'"name" "(q3_usable_\d+)"([^}]*"source_targetname" "fixture_code_display"[^}]*)}', runner_text)
    if (code_panel is None or code_display is None or '"function" "icarus_runner_' not in code_panel[2]
            or '"source_target" "fixture_code_display"' not in code_panel[2]):
        raise AssertionError("The usable panel lost its callback or display output")
    if len(usable) != 3 or {state for _, state in usable} != {"0", "1"}:
        raise AssertionError("The paired usable brush states did not share a native render model")
    if not (game / "models/jk2/q3_bound_runners_b1.lwo").is_file():
        raise AssertionError("The usable brush render asset is missing")
    door = re.search(r'"classname" "func_door"\n"name" "(q3_door_\d+)"(.*?)\n}', runner_text, re.S)
    if door is None or any(key not in door[2] for key in
                           ('"unpadded_travel" "1"', '"movedir" "-1"', '"lip" "-8"', '"locked" "2"',
                            '"crusher" "1"', '"wait" "2"')):
        raise AssertionError("The sliding door lost its travel or unlock-only initial state")
    door_cues = dict(re.findall(r'"(snd_\w+)" "(sound/jk2/[^"]+)"', door[2]))
    samples = {}
    for shader in (game / "sound").glob("jk2_q3_bound_runners_cue_*.sndshd"):
        text_body = shader.read_text()
        cue, = re.findall(r"^(sound/jk2/q3_bound_runners_cue_\d+)\s*\{", text_body, re.M)
        sample, = re.findall(r"^\s*(sound/jk2/[\w./-]+\.wav)\s*$", text_body, re.M)
        if cue in samples or shader.stem != "jk2_" + cue.split("/")[-1] or ".." in sample:
            raise AssertionError(f"Incorrect fixture cue binding {shader}")
        samples[cue] = sample
    if (set(door_cues) != {"snd_open", "snd_close", "snd_move", "snd_opened", "snd_closed"}
            or door_cues["snd_open"] != door_cues["snd_close"]
            or door_cues["snd_opened"] != door_cues["snd_closed"]
            or len(set(door_cues.values())) != 3
            or any(samples[door_cues[key]] != f"sound/jk2/movers/doors/{name}.wav"
                   for key, name in (("snd_open", "start"), ("snd_move", "loop"), ("snd_opened", "end")))
            or any((game / samples[cue_path]).read_bytes() != door_wav for cue_path in door_cues.values())):
        raise AssertionError("The native door did not retain its three authored sound samples")
    callback_cues = re.findall(r'owner\.startSoundShader\( "(sound/jk2/[^"]+)", 0 \)', runner_script)
    if (len(samples) != 5 or len(callback_cues) != 2 or callback_cues[0] != callback_cues[1]
            or samples[callback_cues[0]] != "sound/jk2/fixture.wav"
            or (game / samples[callback_cues[0]]).read_bytes() != wav
            or "sound/jk2/fixture_long_voice.wav" not in samples.values()
            or (game / "sound/jk2/fixture_long_voice.wav").read_bytes() != voice_wav):
        raise AssertionError("Map-bound runner did not share its exported native sound sample")
    npc_triggers = re.findall(r'"name" "(q3_trigger_\d+)"\n"model" "\1"([^{]+)', runner_text)
    npc_trigger = next((args for _, args in npc_triggers if '"npc_touch" "1"' in args), "")
    if any(key not in npc_trigger for key in ('"npc_touch_name" "fixture_jan"', '"noClient" "1"')):
        raise AssertionError("NPC-only trigger lost the authored script identity")
    goals = {label: (native, data) for native, label, data in re.findall(
        r'"name" "(q3_navgoal_\d+)"\n"hide" "1"\n"solid" "0".*?'
        r'"navgoal_name" "([^"]+)"(.*?)\n}', runner_text, re.S)}
    if (set(goals) != {"leave_lift", "control"} or "prepared 2 native JK2 navigation goals" not in text
            or not all(key in goals["leave_lift"][1] for key in
                       ('"navgoal_half_width" "4"', '"navgoal_solid_ok" "1"', '"origin" "-88 24 3"'))
            or '"navgoal_radius" "48"' not in goals["control"][1]):
        raise AssertionError("Native marker lost source navigation goal identity or shape")
    nav_runner = next(name for name, fields in re.findall(r'"name" "(q3_runner_\d+)"(.*?)\n}', runner_text, re.S)
                      if '"source_targetname" "nav_runner"' in fields)
    breakable = re.search(r'"classname" "breakable"\n"name" "(q3_breakable_\d+)"(.*?)\n}', runner_text, re.S)
    if not breakable or any(key not in breakable[2] for key in
                           ('"health" "10"', '"damage_filter" "heavy"', '"source_target" "breakable_done"')):
        raise AssertionError("The heavy breakable lost its damage policy or authored target")
    (scratch / "export.log").write_text(text, encoding="utf-8")
    if "lit scene bound 2 native materials" not in text or "lit scene failed" not in text:
        raise AssertionError("Native scene success/failure paths were not exercised")
    if "3 retained lights, 1 targeted, 1 zero-contribution, 0 start-off, 0 subtractive" not in text:
        raise AssertionError("Native retained-light command omitted or misclassified authored lights")
    cube_uploads = re.findall(r"IMAGE_RESULT stage=0 width=4 height=4 type=2 defaulted=0 image=([^\r\n]+)", text)
    if len(cube_uploads) != 3:
        raise AssertionError("Generated sky cubemaps did not upload without default substitution")
    for stem, sparse in (("q3_sky_day", False), ("q3_sky_sparse", True), ("q3_bound_sky_m1", False)):
        report = json.loads((game / f"source/jk2/{stem}.sky.json").read_text())
        if report["edge"] != 4 or len(report["faces"]) != 6 or report["peakWorkingBytes"] > 512*1024*1024:
            raise AssertionError("Sky report dimensions, identities or working budget invalid")
        for face, record in enumerate(report["faces"]):
            source_face = 0 if sparse else face
            source_edge = 2 if source_face == 5 else 4
            if record["sha256"] != hashlib.sha256(sky_tga(source_face, source_edge)).hexdigest():
                raise AssertionError("Sky source hash changed or mapped to wrong face")
            if record["fallback"] != (sparse and face > 0):
                raise AssertionError("Sparse sky fallback was hidden or changed")
            raw = (game / record["native"]).read_bytes()
            if raw[2] != 2 or raw[16:18] != bytes((32, 40)) or raw[18:] != expected_sky_pixels(source_face, source_edge, 4):
                raise AssertionError("Native sky pixels/orientation/resizing differ")
    sky_map = (game / "maps/q3convert/q3_bound_sky.map").read_text(encoding="utf-8")
    sky_lights = (game / "materials/jk2/q3_bound_sky.mtr").read_text(encoding="utf-8")
    if (sky_map.count('"name" "q3_sun_') != 1 or '"parallel" "1"' not in sky_map
            or not re.search(r'"light_center" "[0-9.e+-]+ 0 1"', sky_map)
            or '/sun\n{\nlightFalloffImage _white' not in sky_lights):
        raise AssertionError("Authored sun was not deduplicated and bound as a native parallel light")
    for stem in ("q3_sky_missing", "q3_sky_nonsquare", "q3_sky_corrupt", "q3_bound_sky_implicit"):
        for directory in ("materials/jk2", "source/jk2", "models/jk2", "maps/q3convert"):
            if list((game / directory).glob(stem+"*")):
                raise AssertionError("Failed sky conversion left owned outputs")
        if any(path.is_file() for path in (game / "textures/jk2").glob(stem+"*/*")):
            raise AssertionError("Failed sky conversion left texture dependencies")
    native_surfaces = re.findall(r"^\s*\d+:\s*(\d+)\s+(\d+)\s+(textures/jk2/q3_bound_scene_m[01]/material)",
                                 text, flags=re.MULTILINE)
    if native_surfaces != [("8", "4", f"textures/jk2/{STEM}_m0/material"),
                           ("4", "2", f"textures/jk2/{STEM}_m1/material")]:
        raise AssertionError("Native model loader did not retain expected bound geometry/materials")
    model = game / f"models/jk2/{STEM}.lwo"
    tags = chunks(model.read_bytes())["TAGS"][0]
    for i in (0, 1):
        name = f"textures/jk2/{STEM}_m{i}/material"
        if name.encode()+b"\0" not in tags:
            raise AssertionError("Generated material not bound to model")
        if (game / f"textures/jk2/{STEM}_m{i}/image_0.tga").read_bytes() != panel:
            raise AssertionError("Generated scene image identity changed")
    if f"{STEM}_m2".encode() in tags or b"textures/fixture/" in tags:
        raise AssertionError("Alias generated duplicate material or retained unresolved source material")
    if b"q3map_surfacelight 80" not in (game / f"source/jk2/{STEM}_m0.shader").read_bytes():
        raise AssertionError("Source lighting descriptor did not survive scene export")
    material_text = (game / f"materials/jk2/{STEM}_m0.mtr").read_text()
    for keyword in ("metal", "slick", "nodamage", "noimpact", "noOverlays", "nosteps"):
        if keyword+"\n" not in material_text:
            raise AssertionError("Native material lost compiled surface feedback")
    if "blend diffusemap" not in material_text or "noDynamicInteractions" in material_text:
        raise AssertionError("Bake-only metadata disabled native lighting")
    if "surface type 1," not in text:
        raise AssertionError("Native parser did not verify metal feedback type")
    implicit_tags = chunks((game / "models/jk2/q3_bound_implicit.lwo").read_bytes())["TAGS"][0]
    if b"textures/jk2/q3_bound_implicit_m1/material\0" not in implicit_tags or b"_m2/" in implicit_tags:
        raise AssertionError("Implicit source alias did not share a native material")
    for stem in ("q3_bound_implicit_m1", "q3_implicit_direct"):
        if (game / f"source/jk2/{stem}.image").read_bytes() != b"textures/panel":
            raise AssertionError("Implicit source provenance was forged or lost")
        if (game / f"source/jk2/{stem}.shader").exists():
            raise AssertionError("Implicit material generated a fake authored shader")
        if (game / f"textures/jk2/{stem}/image_0.tga").read_bytes() != panel:
            raise AssertionError("Implicit material copied the wrong image")
    implicit_surfaces = re.findall(r"^\s*\d+:\s*(\d+)\s+(\d+)\s+(textures/jk2/q3_bound_implicit_m[01]/material)",
                                   text, flags=re.MULTILINE)
    if implicit_surfaces != [("4", "2", "textures/jk2/q3_bound_implicit_m0/material"),
                             ("8", "4", "textures/jk2/q3_bound_implicit_m1/material")]:
        raise AssertionError("Native model did not load implicit material bindings")
    if not re.search(r"^\s*\d+:\s*4\s+2\s+textures/jk2/q3_bound_sprite_m1/material",
                     text, flags=re.MULTILINE):
        raise AssertionError("Native LWO loader did not retain the sprite quad")
    sprite_material = (game / "materials/jk2/q3_bound_sprite_m1.mtr").read_text(encoding="utf-8")
    if "deform sprite" not in sprite_material or "blend add" not in sprite_material:
        raise AssertionError("Native billboard lost deformation or authored blend")
    fog_map = (game / "maps/q3convert/q3_bound_fog.map").read_text(encoding="utf-8")
    fog_material = (game / "materials/jk2/q3_bound_fog.mtr").read_text(encoding="utf-8")
    fog_tags = chunks((game / "models/jk2/q3_bound_fog.lwo").read_bytes())["TAGS"][0]
    for expected in ('"name" "q3_fog_0"', '"origin" "-8 16 48"', '"light_radius" "48 32 56"',
                     '"light_rotation" "0 1 0 0 0 -1 -1 0 0"', '"_color" "0.25 0.5 1"',
                     '"shaderParm3" "4000"'):
        if expected not in fog_map:
            raise AssertionError(f"Fog light binding missing {expected}")
    if "\nfogLight\n" not in fog_material or b"q3_bound_fog_m1" in fog_tags:
        raise AssertionError("Fog volume material missing or source boundary survived")
    if ('"name" "q3_ambient"' not in fog_map or '"nospecular" "1"' not in fog_map
            or "\nambientLight\n" not in fog_material):
        raise AssertionError("Authored world ambient did not bind a native ambient light")
    feedback_surfaces = re.findall(r"^\s*\d+:\s*(\d+)\s+(\d+)\s+(textures/jk2/q3_bound_feedback_m[012]/material)",
                                  text, flags=re.MULTILINE)
    if feedback_surfaces != [("4", "2", f"textures/jk2/q3_bound_feedback_m{i}/material") for i in range(3)]:
        raise AssertionError("Material alias collapsed distinct compiled surface feedback")
    wood = (game / "materials/jk2/q3_bound_feedback_m2.mtr").read_text()
    if "\nwood\n" not in wood or "\nmetal\n" in wood:
        raise AssertionError("Compiled surface metadata did not override source shader feedback")
    effects = {effect: (game / f"materials/jk2/q3_effect_{effect}.mtr").read_text()
               for effect in ("glass", "floor", "constant")}
    if "blend gl_zero, gl_one_minus_src_color" not in effects["glass"] or "translucent" not in effects["glass"]:
        raise AssertionError("Glass attenuation or transparent coverage changed")
    if "blend specularmap" not in effects["glass"] or "absent_environment" in effects["glass"]:
        raise AssertionError("Glass environment replacement did not use native specular")
    floor = effects["floor"]
    gain = float(re.search(r"\bred\s+([0-9.eE+-]+)", floor).group(1))
    if abs(gain-.06*63/255) > 1e-7 or floor.count("blend specularmap") != 1 or "translucent" in floor:
        raise AssertionError("Floor detail/specular replacement or byte alpha conversion incorrect")
    if "absent_environment" in floor or "blend diffusemap" not in floor:
        raise AssertionError("Environment approximation removed native diffuse receiver")
    constant = effects["constant"]
    alpha = float(re.search(r"\balpha\s+([0-9.eE+-]+)", constant).group(1))
    if abs(alpha-127/255) > 1e-7 or "translucent" not in constant:
        raise AssertionError("Constant alpha byte conversion or blending changed")
    for effect in effects:
        if f"generated native material textures/jk2/q3_effect_{effect}/material" not in text:
            raise AssertionError("Effect did not pass native declaration validation")
        if (game / f"textures/jk2/q3_effect_{effect}/image_1.tga").exists():
            raise AssertionError("Environment proxy copied an unused image")
    evaluated_uvs = re.findall(r"rendererMaterialUv: UV_RESULT stage=1 time=([^ ]+) uv=([^ ]+) ([^\s]+)", text)
    if len(evaluated_uvs) < len(uv_cases):
        raise AssertionError("Renderer UV evaluation did not exercise every native matrix")
    for actual, case in zip(evaluated_uvs[:len(uv_cases)], uv_cases):
        time, s, t = map(float, actual)
        if max(abs(time-case[1]), abs(s-case[4]), abs(t-case[5])) > 1e-5:
            raise AssertionError(f"Native texture matrix order/sign differs: {case}: {actual}")
    colors = re.findall(r"UV_RESULT stage=1 time=[^ ]+ uv=[^ ]+ [^ ]+ rgba=([^ ]+) ([^ ]+) ([^ ]+) ([^\s]+)", text)
    if len(colors) < len(uv_cases):
        raise AssertionError("Native diagnostic omitted stage color values")
    for actual, (_, _, rgb, alpha) in zip(colors[len(uv_cases)-len(color_cases):len(uv_cases)], color_cases):
        if max(abs(value-expected) for value, expected in zip(map(float, actual), (rgb, rgb, rgb, alpha))) > 1e-5:
            raise AssertionError(f"Native wave/clamp evaluation differs: {actual}: {(rgb, alpha)}")
    noise = (game / "materials/jk2/q3_effect_noise.mtr").read_text(encoding="utf-8")
    values = re.search(r"_waveNoise \{ \{ (.*?) \} \}", noise).group(1)
    if max(abs(float(actual)-expected) for actual, expected in zip(values.split(","), noise_values)) > 1e-7 or len(values.split(",")) != 256:
        raise AssertionError("Native deterministic noise table changed")
    random_material = (game / "materials/jk2/q3_effect_random.mtr").read_text(encoding="utf-8")
    random_values = re.search(r"_waveRandom \{ snap \{ (.*?) \} \}", random_material).group(1).split(",")
    if len(random_values) != 256 or max(abs(float(a)-(b+1)) for a, b in zip(random_values, noise_values)) > 1e-7:
        raise AssertionError("Native random threshold table changed")
    for effect, suffix in (("square", "Square"), ("triangle", "Triangle"), ("saw", "Saw"), ("inverse", "InverseSaw")):
        material = (game / f"materials/jk2/q3_effect_{effect}.mtr").read_text(encoding="utf-8")
        values = re.search(rf"_wave{suffix} \{{ snap \{{ (.*?) \}} \}}", material).group(1).split(",")
        if len(values) != 1024 or max(abs(float(a)-b) for a, b in zip(values, periodic_tables[effect])) > 1e-7:
            raise AssertionError(f"Native {effect} table changed source sample values")
    conditions = re.findall(r"UV_RESULT stage=(\d+) time=([^ ]+) uv=[^ ]+ [^ ]+ rgba=[^ ]+ [^ ]+ [^ ]+ [^ ]+ condition=([^\s]+)", text)
    if len(conditions) != len(uv_cases)+len(animation_cases):
        raise AssertionError("Animation conditions were not evaluated for every native stage")
    for actual, expected in zip(conditions[len(uv_cases):], animation_cases):
        stage, time, condition = map(float, actual)
        if stage != expected[0] or abs(time-expected[1]) > 1e-6 or condition != expected[2]:
            raise AssertionError(f"Native animation selection differs: {actual}: {expected}")
    animation_images = re.findall(r"IMAGE_RESULT stage=[012] width=2 height=2 type=1 defaulted=0 image=(textures/jk2/q3_animation_once/[^\s]+)", text)
    if [image.rsplit("/", 1)[-1] for image in animation_images] != ["image_0", "image_1", "image_0"]:
        raise AssertionError("Animation image binding or native upload failed")
    for kind in ANIMATIONS:
        parent = game / "textures/jk2" / ("q3_animation_"+kind)
        if (parent / "image_2.tga").exists() or (parent / "image_1.tga").read_bytes() != panel[:18]+bytes([180, 190, 30, 255])*4:
            raise AssertionError("Frame dependencies were changed or not deduplicated")
        material = (game / f"materials/jk2/q3_animation_{kind}.mtr").read_text(encoding="utf-8")
        if (kind == "clamp_loop") != ("\nclamp\n" in material):
            raise AssertionError("Animation sampler clamp policy changed")
    for directory in ("materials/jk2", "source/jk2", "textures/jk2/q3_animation_missing"):
        parent = game / directory
        if any(path.is_file() for path in parent.glob("q3_animation_missing*" if "textures/" not in directory else "*")):
            raise AssertionError("Missing animation frame left incomplete owned output")
    for effect in ("force", "water"):
        if f"generated native material textures/jk2/q3_effect_{effect}/material" not in text:
            raise AssertionError("Source surface/deformation policy failed native parsing")
    water = (game / "materials/jk2/q3_effect_water.mtr").read_text()
    if "\nwater\n" not in water or "deform expand" not in water or "noShadows" in water:
        raise AssertionError("Water expansion or baked-shadow metadata changed native shadows")
    for stem in stems[1:4]:
        for directory in ("materials/jk2", "source/jk2", "models/jk2"):
            if list((game / directory).glob(stem+"*")):
                raise AssertionError("Failed scene left generated dependencies")
        for i in range(4):
            if list((game / "textures/jk2" / f"{stem}_m{i}").glob("image_*")):
                raise AssertionError("Failed scene left generated images")
        for path in (game / "maps/q3convert").glob(stem+"*"):
            if path != sentinel:
                raise AssertionError("Failed scene left a partial map/provenance set")
    if sentinel.read_bytes() != b"original caller-owned output\n":
        raise AssertionError("Existing caller-owned output changed")
    map_path = game / f"maps/q3convert/{STEM}.map"
    match = re.search(r'"name" "q3_surface_light_0"\n([^}]+)', map_path.read_text())
    if match is None:
        raise AssertionError("Authored emitting surface did not export a projector")
    emitter = dict(re.findall(r'^"([^"]+)" "([^"]+)"$', match[1], flags=re.M))
    rgb = [float(value) for value in emitter["_color"].split()]
    if (emitter.get("surface_light") != "1" or emitter["light_origin"] == emitter["origin"]
            or len(rgb) != 3 or any(abs(value - channel * 80 / (255 * 510)) > 1e-6
                                    for value, channel in zip(rgb, (180, 50, 20)))):
        raise AssertionError("Surface projector lost its tag, offset apex or source image color")
    light_material = f"lights/jk2/{STEM}/surface_light_0"
    material_text = (game / f"materials/jk2/{STEM}.mtr").read_text()
    if (emitter.get("texture") != light_material or
            f"lightFalloffImage {light_material}_z.tga" not in material_text or
            f"map {light_material}_xy.tga" not in material_text):
        raise AssertionError("Surface projector attenuation material was not bound")
    if not re.search(r"IMAGE_RESULT stage=0 width=256 height=256 type=\d+ defaulted=0 image="
                     + re.escape(light_material) + r"_xy(?:\.tga)?(?:\s|$)", text, flags=re.I):
        raise AssertionError("Renderer did not load the surface projector XY image")
    for suffix, height in (("_xy", 256), ("_z", 1)):
        raw = (game / f"{light_material}{suffix}.tga").read_bytes()
        width, actual_height = struct.unpack_from("<HH", raw, 12)
        if (width != 256 or actual_height != height or raw[16] != 24
                or len(raw) != 18 + width * height * 3):
            raise AssertionError("Surface attenuation image dimensions changed")
        pixels = raw[18:]
        for row in range(height):
            scan = pixels[row * width * 3:(row + 1) * width * 3]
            if any(scan[:3]) or any(scan[-3:]) or (height > 1 and row in (0, height - 1) and any(scan)):
                raise AssertionError("Surface attenuation edge must be black")
        if not any(pixels):
            raise AssertionError("Surface attenuation has no interior response")
    if "/opaque/surface_95\"" not in map_path.read_text():
        raise AssertionError("Collision planes lost typed feedback")
    provenance = json.loads(map_path.with_suffix(".entities.json").read_text())
    if provenance["sourceBspSha256"] != before[str(inputs[0])] or "deferred_audio" in map_path.read_text():
        raise AssertionError("Source provenance or deferred entity behavior changed")
    fog_proc = runtime / "jkx/maps/q3convert/q3_bound_fog.proc"
    if not fog_proc.resolve().is_relative_to(runtime):
        raise ValueError("Unexpected fog compiler output path")
    fog_proc.unlink(missing_ok=True)
    # Seed the compiler with the same native actor class the fixture will route.
    with runner_map.open("a", encoding="utf-8") as output:
        output.write('\n{\n"classname" "char_marine"\n"name" "fixture_routed_actor"\n'
                     '"origin" "-88 -72 32"\n"ignoreEnemies" "1"\n}\n')
        # Map spawning keeps an empty entity slot for each inhibited object.
        for i in range(64):
            output.write(f'\n{{\n"classname" "func_static"\n"name" "fixture_inhibited_{i}"\n'
                         '"not_easy" "1"\n"not_medium" "1"\n"not_hard" "1"\n}\n')
        output.write('\n{\n"classname" "func_static"\n"name" "fixture_late_navgoal"\n'
                     '"navgoal_name" "late_fixture_goal"\n"navgoal_half_width" "4"\n'
                     '"hide" "1"\n"solid" "0"\n"origin" "-88 24 3"\n}\n')
    text = run(base+["+dmap", "shadowOpt", "1", f"maps/q3convert/{STEM}",
                     "+dmap", "shadowOpt", "1", "maps/q3convert/q3_bound_fog",
                     "+dmap", "shadowOpt", "1", "maps/q3convert/q3_bound_runners", "+quit"], runtime,
               log, scratch / "dmap-process.log")
    collision = runner_map.with_suffix(".cm").read_text(encoding="utf-8")
    if f'collisionModel "{trigger[1]}"' not in collision:
        raise AssertionError("dmap did not produce the exported trigger collision model")
    if any(f'collisionModel "q3_usable_clip_{source_id}"' not in collision for source_id, _ in usable):
        raise AssertionError("dmap did not retain the usable brush collision models")
    if f'collisionModel "q3_usable_clip_{door[1].removeprefix("q3_door_")}"' not in collision:
        raise AssertionError("dmap did not retain the sliding door collision model")
    visible, hidden = (next(f"q3_usable_{source_id}" for source_id, state in usable if state == value)
                       for value in ("0", "1"))
    with runner_map.with_suffix(".script").open("a", encoding="utf-8") as output:
        output.write(f'''
void main() {{
    entity visible = sys.getEntity("{visible}");
    entity hidden = sys.getEntity("{hidden}");
    entity door = sys.getEntity("{door[1]}");
    vector closed = door.getOrigin();
    entity jkxGoal = sys.getEntity("{goals["leave_lift"][0]}");
    if (jkxGoal.isHidden() && jkxGoal.getOrigin() == '-88 24 3') {{
        sys.println("JKX_NAVGOAL_NATIVE_POSITION");
    }}
    if (!visible.isHidden() && hidden.isHidden() && door.getKey("locked") == "2") {{
        sys.println("JKX_USABLE_INITIAL");
    }}
    entity pipe = sys.getEntity("{pipe[1]}");
    entity renderPipe = sys.getEntity("{render_pipe[1]}");
    if (renderPipe.getKey("solid") == "0" && renderPipe.getKey("clipmodel") == "" &&
        renderPipe.jkxSetBrushFrame(0, 2) && renderPipe.getShaderParm(9) == 2) {{
        sys.println("JKX_RENDER_ONLY_PIPE_FRAME");
    }}
    if ($player1.jkxFloatVar("panel_state", 0, 0) && $player1.jkxFloatVar("panel_state", 1, 1.75) &&
        renderPipe.jkxSetScriptField("GET:SET_ANIMFRAME", "panel_state") &&
        renderPipe.getShaderParm(9) == 1 && $player1.jkxFloatVar("panel_state", 3, 0)) {{
        sys.println("JKX_PANEL_REGISTER_FRAME");
    }}
    if (pipe.getShaderParm(8) == 1 && pipe.getShaderParm(9) == 0) {{
        sys.println("JKX_PIPE_INITIAL_FRAME");
    }}
    sys.wait(1);
    entity fixtureSpawnPoint = sys.getEntity("q3_start_1");
    sys.println("JKX_AUTHORED_LEVEL_START_RETRY");
    fixtureSpawnPoint.activateTargets($player1);
    if (pipe.getShaderParm(8) == 0 && pipe.getShaderParm(9) == 1 &&
        pipe.getFloatKey("anim_end") == 1) {{
        sys.println("JKX_PIPE_AUTHORED_FRAME");
    }}
    // Ignore the other brush at the same coordinates to isolate the pipe's solid collision.
    if (pipe.isHidden() && sys.tracePoint('-70 0 64', '-20 0 64', 1, hidden) < 1 &&
        sys.getTraceEntity() == pipe && pipe.jkxSetBrushVisible(1) && !pipe.isHidden()) {{
        sys.println("JKX_PIPE_VISIBILITY_ONLY");
    }}
    if (visible.isHidden() && !hidden.isHidden() && door.getKey("locked") == "0" && door.getOrigin() == closed) {{
        sys.println("JKX_SWITCH_TOGGLED_AND_UNLOCKED");
    }}
    sys.println("JKX_DOOR_USE");
    door.activate(door);
    sys.wait(0.5);
    vector opened = door.getOrigin();
    if (opened_z - closed_z >= 31 && opened_z - closed_z <= 33) {{
        sys.println("JKX_DOOR_AUTHORED_TRAVEL");
    }}
    if ($player1.jkxGetFloatVar("fixture_global") == 5.5 &&
        $player1.jkxFloatVar("Fixture_Global", 0, 0) &&
        $player1.jkxGetFloatVar("Fixture_Global") == 0 &&
        $player1.jkxGetFloatVar("fixture_global") == 5.5) {{
        sys.println("JKX_ICARUS_FLOAT_SHARED_AND_CASE_SENSITIVE");
    }}
    $player1.setOrigin('-80 88 2');
    sys.wait(0.2);
    $player1.setOrigin('0 -88 2');
    sys.setSpawnArg("origin", "-80 88 2");
    sys.setSpawnArg("ignoreEnemies", "1");
    sys.setSpawnArg("use_aas", "aas48");
    sys.setSpawnArg("source_script_targetname", "other_npc");
    entity npc = sys.spawn("char_marine");
    sys.wait(0.3);
    sys.println("JKX_NPC_MATCH_NEXT");
    npc.setKey("source_script_targetname", "FIXTURE_JAN");
    npc.setOrigin('-80 88 24');
    sys.wait(0.5);
    if (npc.jkxStartNavGoal("missing") < 0 && npc.jkxStartNavGoal("leave_lift") < 0) {{
        sys.println("JKX_NAVGOAL_REJECTS_UNREACHABLE");
    }}
    entity jkxNavRunner = sys.getEntity("{nav_runner}");
    jkxNavRunner.activate($player1);
    sys.wait(0.2);
    sys.println("JKX_ICARUS_NAVGOAL_RETRY");
    npc.setOrigin('-88 24 3');
    jkxNavRunner.activate($player1);
    if (npc.jkxStartNavGoal("LEAVE_LIFT") == 1 && npc.jkxNavGoalStatus("leave_lift") == 1) {{
        sys.println("JKX_NAVGOAL_ARRIVAL");
    }}
    if (npc.jkxStartNavGoal("late_fixture_goal") == 1) {{
        sys.println("JKX_NAVGOAL_AFTER_INHIBITED_ENTITIES");
    }}
    sys.wait(0.2);
    if (npc.getHealth() == 78 && npc.getKey("no_enemy_chase") == "1" &&
        npc.getKey("no_ranged_fire") == "1" && npc.getKey("ignore_alerts") == "1" &&
        npc.getKey("no_combat_talk") == "1" && npc.getFloatKey("vis_range") == 512.5 &&
        npc.getFloatKey("earRange") == 256 && npc.getFloatKey("attack_accuracy") == 4) {{
        sys.println("JKX_ICARUS_ACTOR_SET_APPLIED");
    }}
    entity panel = sys.getEntity("{code_panel[1]}");
    entity display = sys.getEntity("{code_display[1]}");
    if ($player1.jkxFloatVar("fixture_code_uses", 0, 0)) {{
        $player1.useNamedTarget("fixture_code_panel", "fixture:code_panel");
        sys.waitFrame();
        if (panel.getShaderParm(9) == 1 && display.getShaderParm(9) == 1 &&
            $player1.jkxGetFloatVar("fixture_code_uses") == 1) {{
            $player1.useNamedTarget("fixture_code_panel", "fixture:code_panel");
            sys.waitFrame();
            if (panel.getShaderParm(9) == 0 && display.getShaderParm(9) == 0 &&
                !panel.isHidden() && !display.isHidden() && $player1.jkxGetFloatVar("fixture_code_uses") == 2) {{
                sys.println("JKX_CODE_PANEL_CALLBACK_AND_OUTPUT");
            }}
        }}
    }}
    if ($player1.jkxGetArmor() == 0) {{
        sys.println("JKX_INITIAL_ARMOR_ZERO");
    }}
    string originalSkill = sys.getcvar("g_skill");
    sys.setcvar("g_skill", "2");
    $player1.setArmor(17);
    $player1.useNamedTarget("fixture_armor", "fixture:armor");
    sys.wait(0.1);
    if ($player1.jkxGetArmor() == 17) {{
        sys.println("JKX_HARD_ARMOR_UNCHANGED");
    }}
    sys.setcvar("g_skill", "1");
    $player1.useNamedTarget("fixture_armor", "fixture:armor");
    sys.wait(0.1);
    if ($player1.jkxGetArmor() == 50) {{
        sys.println("JKX_MEDIUM_ARMOR_50");
    }}
    sys.setcvar("g_skill", "0");
    $player1.useNamedTarget("fixture_armor", "fixture:armor");
    sys.wait(0.1);
    if ($player1.jkxGetArmor() == 100) {{
        sys.println("JKX_EASY_ARMOR_100");
    }}
    sys.setcvar("g_skill", originalSkill);
    npc.setOrigin('80 -64 3');
    entity jkxRoutedActor = sys.getEntity("fixture_routed_actor");
    float jkxRouteStatus = jkxRoutedActor.jkxStartNavGoal("leave_lift");
    if (jkxRouteStatus == 0) {{
        sys.println("JKX_NAVGOAL_ROUTE_STARTED");
        while (jkxRouteStatus == 0) {{
            sys.waitFrame();
            jkxRouteStatus = jkxRoutedActor.jkxNavGoalStatus("leave_lift");
        }}
        if (jkxRouteStatus == 1) {{
            vector jkxRoutedOrigin = jkxRoutedActor.getOrigin();
            if (jkxRoutedOrigin_y > 0) {{
                sys.println("JKX_NAVGOAL_ROUTE_ARRIVED");
                $player1.useNamedTarget("fixture_checkpoint", "fixture:checkpoint");
            }}
        }}
    }}
    $player1.setOrigin('0 -88 2');
    $player1.setLinearVelocity('0 0 0');
    while (sys.getcvar("fixture_force_phase") == "wait") {{
        sys.waitFrame();
    }}
    $player1.useNamedTarget("fixture_force_boost", "fixture:force");
    float boostVelocity = 0;
    float lowestEnergy = 100;
    while (sys.getcvar("fixture_force_phase") == "boost") {{
        vector velocity = $player1.getLinearVelocity();
        if (velocity_z > boostVelocity) {{
            boostVelocity = velocity_z;
        }}
        float energy = $player1.getFloatKey("forcePower");
        if (energy < lowestEnergy) {{
            lowestEnergy = energy;
        }}
        sys.waitFrame();
    }}
    if ($player1.getFloatKey("force_jump_level") == 2 && lowestEnergy == 90) {{
        sys.println("JKX_FORCE_JUMP_BOOST_COST");
    }}
    $player1.useNamedTarget("fixture_force_reset", "fixture:force");
    float resetVelocity = 0;
    while (sys.getcvar("fixture_force_phase") == "reset") {{
        vector resetSample = $player1.getLinearVelocity();
        if (resetSample_z > resetVelocity) {{
            resetVelocity = resetSample_z;
        }}
        sys.waitFrame();
    }}
    if ($player1.getFloatKey("force_jump_level") == 0 && resetVelocity > 0 &&
        boostVelocity > resetVelocity * 2) {{
        sys.println("JKX_FORCE_JUMP_NATIVE_RESET");
    }}
    while (sys.getcvar("fixture_force_phase") == "done") {{
        sys.waitFrame();
    }}
    $player1.setOrigin('-96 -96 2');
    $player1.setLinearVelocity('0 0 0');
    sys.setSpawnArg("name", "force_fixture_barrel");
    sys.setSpawnArg("origin", "0 64 2");
    entity forceBarrel = sys.spawn("moveable_barrel_medium1a");
    $player1.useNamedTarget("fixture_throw_grant", "fixture:force");
    while (sys.getcvar("fixture_force_phase") == "blocked") {{
        sys.waitFrame();
    }}
    vector blockedOrigin = forceBarrel.getWorldOrigin();
    if (blockedOrigin_y > 62 && blockedOrigin_y < 66 && $player1.getFloatKey("forcePower") == 100) {{
        sys.println("JKX_FORCE_THROW_BLOCKED");
    }}
    forceBarrel.setOrigin('-96 -36 2');
    forceBarrel.setLinearVelocity('0 0 0');
    float pushPeak = 0;
    while (sys.getcvar("fixture_force_phase") == "push") {{
        vector pushSample = forceBarrel.getLinearVelocity();
        if (pushSample_y > pushPeak) {{
            pushPeak = pushSample_y;
        }}
        sys.waitFrame();
    }}
    if (pushPeak > 100 && $player1.getFloatKey("forcePower") < 90) {{
        sys.println("JKX_FORCE_THROW_PUSH");
    }}
    forceBarrel.setOrigin('-96 -36 2');
    forceBarrel.setLinearVelocity('0 0 0');
    float pullPeak = 0;
    while (sys.getcvar("fixture_force_phase") == "pull") {{
        vector pullSample = forceBarrel.getLinearVelocity();
        if (pullSample_y < pullPeak) {{
            pullPeak = pullSample_y;
        }}
        sys.waitFrame();
    }}
    if (pullPeak < -25 && $player1.getFloatKey("forcePower") < 78) {{
        sys.println("JKX_FORCE_THROW_PULL");
    }}
    $player1.useNamedTarget("fixture_throw_clear", "fixture:force");
    sys.wait(0.1);
    if ($player1.getFloatKey("force_push_level") == 0 &&
        $player1.getFloatKey("force_pull_level") == 0) {{
        sys.println("JKX_FORCE_THROW_RANKS_RESET");
    }}
    forceBarrel.remove();
    $player1.setOrigin('-96 -96 2');
    $player1.setLinearVelocity('0 0 0');
    $player1.useNamedTarget("fixture_self_grant", "fixture:force");
    while (sys.getcvar("fixture_force_phase") == "complete") {{
        sys.waitFrame();
    }}
    float baseSpeedSquared = 0;
    while (sys.getcvar("fixture_force_phase") == "run_base") {{
        vector baseRun = $player1.getLinearVelocity();
        float baseXY = baseRun_x * baseRun_x + baseRun_y * baseRun_y;
        if (baseXY > baseSpeedSquared) {{
            baseSpeedSquared = baseXY;
        }}
        sys.waitFrame();
    }}
    $player1.setOrigin('-96 -96 2');
    $player1.setLinearVelocity('0 0 0');
    float energyBeforeSpeed = $player1.getFloatKey("forcePower");
    float boostSpeedSquared = 0;
    while (sys.getcvar("fixture_force_phase") == "run_boost") {{
        vector boostRun = $player1.getLinearVelocity();
        float boostXY = boostRun_x * boostRun_x + boostRun_y * boostRun_y;
        if (boostXY > boostSpeedSquared) {{
            boostSpeedSquared = boostXY;
        }}
        sys.waitFrame();
    }}
    if (baseSpeedSquared > 0 && boostSpeedSquared > baseSpeedSquared * 1.3 &&
        $player1.getFloatKey("forcePower") <= energyBeforeSpeed - 48) {{
        sys.println("JKX_FORCE_SPEED_NATIVE");
    }}
    $player1.setHealth(50);
    float energyBeforeHeal = $player1.getFloatKey("forcePower");
    while (sys.getcvar("fixture_force_phase") == "heal") {{
        sys.waitFrame();
    }}
    if ($player1.getHealth() > 50 && $player1.getFloatKey("forcePower") < energyBeforeHeal) {{
        sys.println("JKX_FORCE_HEAL_NATIVE");
    }}
    $player1.useNamedTarget("fixture_self_clear", "fixture:force");
    sys.wait(0.1);
    float stoppedHealth = $player1.getHealth();
    sys.wait(0.4);
    if ($player1.getFloatKey("force_speed_level") == 0 &&
        $player1.getFloatKey("force_speed_until") == 0 &&
        $player1.getFloatKey("force_heal_level") == 0 &&
        $player1.getHealth() == stoppedHealth) {{
        sys.println("JKX_FORCE_SELF_RANKS_RESET");
    }}
    while (sys.getcvar("fixture_force_phase") == "stop_heal") {{
        sys.waitFrame();
    }}
    npc.remove();
    jkxRoutedActor.remove();
    $player1.setOrigin('-96 -96 2');
    $player1.setLinearVelocity('0 0 0');
    sys.setSpawnArg("name", "fixture_grip_target");
    sys.setSpawnArg("origin", "-96 -36 2");
    sys.setSpawnArg("health", "100");
    sys.setSpawnArg("team", "1");
    sys.setSpawnArg("ignoreEnemies", "1");
    sys.setSpawnArg("force_grippable", "1");
    entity gripTarget = sys.spawn("char_marine");
    $player1.useNamedTarget("fixture_grip_grant", "fixture:force");
    float gripHeight = 0;
    float gripHealth = gripTarget.getHealth();
    float energyBeforeGrip = $player1.getFloatKey("forcePower");
    while (sys.getcvar("fixture_force_phase") == "grip") {{
        vector gripOrigin = gripTarget.getWorldOrigin();
        if (gripOrigin_z > gripHeight) {{
            gripHeight = gripOrigin_z;
        }}
        sys.waitFrame();
    }}
    if (gripHeight > 24 && gripTarget.getHealth() < gripHealth &&
        $player1.getFloatKey("forcePower") <= energyBeforeGrip - 20) {{
        sys.println("JKX_FORCE_GRIP_LIFT_AND_DAMAGE");
    }}
    $player1.useNamedTarget("fixture_grip_clear", "fixture:force");
    sys.wait(0.1);
    if ($player1.getFloatKey("force_grip_level") == 0 &&
        $player1.getFloatKey("force_grip_target") == 0 &&
        gripTarget.getFloatKey("force_grip_until") == 0) {{
        sys.println("JKX_FORCE_GRIP_RESET_RELEASE");
    }}
    while (sys.getcvar("fixture_force_phase") == "clear_grip") {{
        sys.waitFrame();
    }}
    $player1.setKey("forcePower", "100");
    gripTarget.setOrigin('-96 -36 2');
    gripTarget.setLinearVelocity('0 0 0');
    gripTarget.setKey("mind_trickable", "1");
    gripTarget.jkxSetActor("SET_DONTFIRE", 1);
    gripTarget.jkxSetActor("SET_CHASE_ENEMIES", 0);
    gripTarget.setEnemy($player1);
    float establishedEnemy = 0;
    if (gripTarget.getEnemy() == $player1) {{
        establishedEnemy = 1;
    }}
    $player1.useNamedTarget("fixture_light_mind_grant", "fixture:force");
    while (sys.getcvar("fixture_force_phase") == "mind") {{
        sys.waitFrame();
    }}
    gripTarget.setEnemy($player1);
    if (establishedEnemy && gripTarget.getEnemy() != $player1 &&
        gripTarget.getFloatKey("mind_trick_until") > 0 &&
        $player1.getFloatKey("forcePower") == 80) {{
        sys.println("JKX_MIND_TRICK_NATIVE");
    }}
    float healthBeforeLightning = gripTarget.getHealth();
    float energyBeforeLightning = $player1.getFloatKey("forcePower");
    while (sys.getcvar("fixture_force_phase") == "lightning") {{
        sys.waitFrame();
    }}
    if (gripTarget.getHealth() < healthBeforeLightning &&
        $player1.getFloatKey("forcePower") < energyBeforeLightning &&
        gripTarget.getFloatKey("mind_trick_until") == 0) {{
        sys.println("JKX_LIGHTNING_NATIVE");
    }}
    $player1.useNamedTarget("fixture_light_mind_clear", "fixture:force");
    sys.wait(0.1);
    gripTarget.setEnemy($player1);
    if (gripTarget.getEnemy() == $player1 &&
        $player1.getFloatKey("force_mindtrick_level") == 0 &&
        $player1.getFloatKey("force_lightning_level") == 0 &&
        $player1.getFloatKey("force_lightning_until") == 0) {{
        sys.println("JKX_LIGHT_MIND_RANKS_RESET");
    }}
}}
''')
    fixture_def = game / "def/q3convert/fixture_breakable.def"
    fixture_def.parent.mkdir(parents=True, exist_ok=True)
    fixture_def.write_text('entityDef damage_fixture_heavy { "damage" "30" "filter_heavy" "1" }\n',
                           encoding="ascii")
    trigger_commands = ["+set", "com_skipLoadingContinue", "1", "+set", "s_showStartSound", "1",
                            "+set", "fixture_force_phase", "wait",
                            "+map", "q3convert/q3_bound_runners",
                            "+setviewpos", "0", "0", "105", "90", "+trigger", trigger[1], "+wait", "10",
                            "+echo", "JKX_TRIGGER_CORRECT_FACING",
                            "+setviewpos", "0", "0", "105", "270", "+trigger", trigger[1],
                            "+damage", breakable[1], "100", "damage_moverCrush", "+wait", "10",
                            "+echo", "JKX_HEAVY_BREAKABLE_HIT", "+damage", breakable[1], "1", "damage_fixture_heavy",
                            "+wait", "10", "+damage", breakable[1], "1", "damage_fixture_heavy",
                            "+wait", "520", "+set", "fixture_force_phase", "boost", "+wait", "15",
                            "+openq4_testInput", "100", "jump", "+wait", "65",
                            "+set", "fixture_force_phase", "reset", "+wait", "15",
                            "+openq4_testInput", "100", "jump", "+wait", "65",
                            "+set", "fixture_force_phase", "done", "+wait", "130",
                            "+set", "fixture_force_phase", "blocked", "+wait", "15",
                            "+openq4_testInput", "200", "aim", "force_fixture_barrel", "+wait", "8",
                            "+openq4_testInput", "100", "impulse", "54", "aim", "force_fixture_barrel",
                            "+wait", "44", "+set", "fixture_force_phase", "push", "+wait", "15",
                            "+openq4_testInput", "200", "aim", "force_fixture_barrel", "+wait", "8",
                            "+openq4_testInput", "100", "impulse", "54", "aim", "force_fixture_barrel",
                            "+wait", "44", "+set", "fixture_force_phase", "pull", "+wait", "15",
                            "+openq4_testInput", "200", "aim", "force_fixture_barrel", "+wait", "8",
                            "+openq4_testInput", "100", "impulse", "55", "aim", "force_fixture_barrel",
                            "+wait", "44", "+set", "fixture_force_phase", "complete", "+wait", "90",
                            "+set", "fixture_force_phase", "run_base", "+wait", "12",
                            "+openq4_testInput", "350", "forward", "127", "+wait", "30",
                            "+set", "fixture_force_phase", "run_boost", "+wait", "12",
                            "+openq4_testInput", "100", "impulse", "56", "+wait", "7",
                            "+openq4_testInput", "350", "forward", "127", "+wait", "30",
                            "+set", "fixture_force_phase", "heal", "+wait", "12",
                            "+openq4_testInput", "100", "impulse", "57", "+wait", "31",
                            "+set", "fixture_force_phase", "stop_heal", "+wait", "320",
                            "+set", "fixture_force_phase", "grip", "+wait", "15",
                            "+openq4_testInput", "250", "aim", "fixture_grip_target", "+wait", "8",
                            "+openq4_testInput", "1200", "forcegrip", "aim", "fixture_grip_target",
                            "+wait", "53", "+set", "fixture_force_phase", "clear_grip", "+wait", "40",
                            "+set", "fixture_force_phase", "mind", "+wait", "15",
                            "+openq4_testInput", "250", "aim", "fixture_grip_target", "+wait", "8",
                            "+openq4_testInput", "100", "impulse", "58", "aim", "fixture_grip_target", "+wait", "18",
                            "+set", "fixture_force_phase", "lightning", "+wait", "10",
                            "+openq4_testInput", "650", "forcelightning", "aim", "fixture_grip_target", "+wait", "24",
                            "+set", "fixture_force_phase", "clear_light_mind", "+wait", "25", "+quit"]
    trigger_cfg = game / "q3_scene_trigger.cfg"
    try:
        write_commands(trigger_cfg, trigger_commands)
        trigger_log = run(base + ["+exec", trigger_cfg.name], runtime, log, scratch / "trigger-process.log")
    finally:
        fixture_def.unlink()
        trigger_cfg.unlink(missing_ok=True)
    lines = [line.strip() for line in trigger_log.splitlines()]
    start_events = ("JKX_AUTHORED_LEVEL_START", "JKX_AUTHORED_LEVEL_START_RETRY")
    if [line for line in lines if line in start_events] != list(start_events):
        raise AssertionError("The authored player-start output must fire once")
    if not {"JKX_FORCE_JUMP_BOOST_COST", "JKX_FORCE_JUMP_NATIVE_RESET"}.issubset(lines):
        raise AssertionError("The authored Force Jump rank did not change native takeoff and charge exactly once")
    throw_events = {"JKX_FORCE_THROW_BLOCKED", "JKX_FORCE_THROW_PUSH", "JKX_FORCE_THROW_PULL",
                    "JKX_FORCE_THROW_RANKS_RESET"}
    if not throw_events.issubset(lines):
        raise AssertionError("The authored Force Throw ranks failed bounded prop interaction or reset")
    if not {"JKX_FORCE_SPEED_NATIVE", "JKX_FORCE_HEAL_NATIVE", "JKX_FORCE_SELF_RANKS_RESET"}.issubset(lines):
        raise AssertionError("The authored Force Speed and Heal ranks failed native movement, health or reset")
    if not {"JKX_FORCE_GRIP_LIFT_AND_DAMAGE", "JKX_FORCE_GRIP_RESET_RELEASE"}.issubset(lines):
        raise AssertionError("Authored Force Grip failed native lift, damage, energy or rank reset")
    if not {"JKX_MIND_TRICK_NATIVE", "JKX_LIGHTNING_NATIVE", "JKX_LIGHT_MIND_RANKS_RESET"}.issubset(lines):
        raise AssertionError("Authored Mind Trick and Lightning failed native threat, damage, energy or reset")
    armor_events = {"JKX_INITIAL_ARMOR_ZERO", "JKX_HARD_ARMOR_UNCHANGED",
                    "JKX_MEDIUM_ARMOR_50", "JKX_EASY_ARMOR_100"}
    if not armor_events.issubset(lines):
        raise AssertionError("The translated Kyle initializer did not apply native skill-dependent armor")
    break_events = ("JKX_HEAVY_BREAKABLE_HIT", "JKX_HEAVY_BREAKABLE_TARGET")
    if [line for line in lines if line in break_events] != list(break_events):
        raise AssertionError("Heavy breakable accepted ordinary damage or fired its target more than once")
    if not {"JKX_PIPE_INITIAL_FRAME", "JKX_PIPE_AUTHORED_FRAME", "JKX_RENDER_ONLY_PIPE_FRAME",
            "JKX_PANEL_REGISTER_FRAME"}.issubset(lines):
        raise AssertionError("The authored callback did not update and clamp the pipe's shader frame")
    if "JKX_PIPE_VISIBILITY_ONLY" not in lines:
        raise AssertionError("The authored visibility change must preserve solid collision")
    if (lines.count("counter fixture") != 1 or "JKX_TRIGGER_CORRECT_FACING" not in lines
            or lines.index("counter fixture") < lines.index("JKX_TRIGGER_CORRECT_FACING")):
        raise AssertionError("The compiled trigger did not reject wrong facing or dispatch its callback once")
    if "JKX_USABLE_INITIAL" not in lines or "JKX_SWITCH_TOGGLED_AND_UNLOCKED" not in lines:
        raise AssertionError("The native switch did not toggle both panels and unlock its door without opening it")
    if "JKX_ICARUS_WRONG_BRANCH" in lines:
        raise AssertionError("A translated float comparison executed the wrong branch")
    if "JKX_ICARUS_FLOAT_SHARED_AND_CASE_SENSITIVE" not in lines:
        raise AssertionError("Translated float variable did not survive callback boundaries or preserve case")
    if "JKX_NAVGOAL_NATIVE_POSITION" not in lines:
        raise AssertionError("The native map did not spawn the hidden navigation marker at the authored origin")
    if "JKX_DOOR_AUTHORED_TRAVEL" not in lines:
        raise AssertionError("The unlocked native door did not move its authored distance")
    door_events = ("JKX_SWITCH_TOGGLED_AND_UNLOCKED", "JKX_DOOR_USE", "JKX_DOOR_OPENING_TARGET",
                   "JKX_DOOR_OPENED_TARGET", "JKX_DOOR_AUTHORED_TRAVEL", "JKX_DOOR_CLOSED_TARGET",
                   "JKX_DOOR_TASK_JOINED")
    if [line for line in lines if line in door_events] != list(door_events):
        raise AssertionError("Door targets fired out of order or more than once")
    if [line for line in lines if line in ("JKX_NPC_MATCH_NEXT", "JKX_NAMED_NPC_TRIGGER")] != [
            "JKX_NPC_MATCH_NEXT", "JKX_NAMED_NPC_TRIGGER"]:
        raise AssertionError("NPC-only trigger admitted the player or wrong actor, or missed the matching actor")
    if not {"JKX_NAVGOAL_REJECTS_UNREACHABLE", "JKX_NAVGOAL_ARRIVAL"}.issubset(lines):
        raise AssertionError("Native navgoal API confused a missing route with arrival")
    if "JKX_NAVGOAL_AFTER_INHIBITED_ENTITIES" not in lines:
        raise AssertionError("Native navgoal lookup missed a live marker after inhibited entity slots")
    route_events = ("JKX_NAVGOAL_ROUTE_STARTED", "JKX_NAVGOAL_ROUTE_ARRIVED")
    if [line for line in lines if line in route_events] != list(route_events):
        raise AssertionError("The native actor did not walk its compiled AAS route to the Raven navgoal")
    if "JKX_CODE_PANEL_CALLBACK_AND_OUTPUT" not in lines:
        raise AssertionError("The native code panel did not run its callback and cycle its output")
    if "JKX_ICARUS_ACTOR_SET_APPLIED" not in lines:
        raise AssertionError("Translated actor state did not apply native health and combat controls")
    if not re.search(r"Saved 'Checkpoint[01]'", trigger_log, re.I):
        raise AssertionError("Authored checkpoint did not write a native checkpoint save")
    nav_events = ("JKX_ICARUS_NAVGOAL_RETRY", "JKX_ICARUS_NAVGOAL_ARRIVED", "JKX_ICARUS_NAVGOAL_JOINED")
    if [line for line in lines if line in nav_events] != list(nav_events):
        raise AssertionError("Translated navgoal resumed a failed task or missed the successful join")
    voice_name = "sound/jk2/fixture_long_voice"
    if not re.search(r"Playing " + re.escape(voice_name) + r"(?:\.wav)? @", trigger_log):
        raise AssertionError("Unjoined task failed to start its voice sample")
    for cue_key in ("snd_open", "snd_move", "snd_opened"):
        if not re.search(r"Playing " + re.escape(samples[door_cues[cue_key]].removesuffix(".wav")) + r"(?:\.wav)? @", trigger_log):
            raise AssertionError(f"The native mover did not play {cue_key}")
    (scratch / "dmap.log").write_text(text, encoding="utf-8")
    proc = runtime / f"jkx/maps/q3convert/{STEM}.proc"
    if ("leaked" in text.lower() or text.count("4 inside leafs") != 3 or not proc.is_file()
            or not fog_proc.is_file() or not map_path.with_suffix(".cm").is_file()
            or not (game / "maps/q3convert/q3_bound_fog.cm").is_file()):
        raise AssertionError("Material-bound native scene failed structural compilation")
    if before != {str(path): digest(path) for path in inputs}:
        raise AssertionError("Conversion modified source inputs")
    outputs = [model, map_path, map_path.with_suffix(".entities.json"), proc, map_path.with_suffix(".cm"),
               fog_proc, game / "maps/q3convert/q3_bound_fog.map",
               game / "materials/jk2/q3_bound_fog.mtr",
               game / "models/jk2/q3_bound_fog.lwo"]
    outputs += sorted((game / "materials/jk2").glob(STEM+"*.mtr"))
    outputs += sorted((game / "source/jk2").glob(STEM+"*.shader"))
    for i in (0, 1):
        outputs += sorted((game / "textures/jk2" / f"{STEM}_m{i}").glob("image_*"))
    outputs += [game / "models/jk2/q3_bound_implicit.lwo",
                game / "source/jk2/q3_bound_implicit_m1.image", game / "source/jk2/q3_implicit_direct.image"]
    outputs += [game / "models/jk2/q3_bound_feedback.lwo",
                game / "models/jk2/q3_bound_sprite.lwo",
                game / "materials/jk2/q3_bound_sprite_m1.mtr"]
    outputs += [game / f"materials/jk2/q3_effect_{effect}.mtr"
                for effect in (*effects, "stretch", "stretch_order", "wave", "noise", "random", "random_limits", "square", "triangle", "saw", "inverse")]
    outputs += [game / f"materials/jk2/q3_effect_stretch_{kind}.mtr" for kind in STRETCH_WAVES]
    for kind in ANIMATIONS:
        outputs += [game / f"materials/jk2/q3_animation_{kind}.mtr"]
        outputs += sorted((game / f"textures/jk2/q3_animation_{kind}").glob("image_*"))
    for stem in ("q3_sky_day", "q3_sky_sparse", "q3_bound_sky_m1"):
        outputs += [game / f"materials/jk2/{stem}.mtr", game / f"source/jk2/{stem}.sky.json"]
        outputs += sorted((game / f"textures/jk2/{stem}").glob("sky_*.tga"))
    report = {"schema": 1, "passed": True,
              "scope": "Native scene/material/sky pixel binding, cubemap upload and dmap; no gameplay or rendered sky orientation qualification",
              "clientSha256": digest(client), "inputs": before, "outputs": {str(path): digest(path) for path in outputs}}
    (scratch / "report.json").write_text(json.dumps(report, indent=2)+"\n", encoding="utf-8")
    print("Native scene binding, failure ownership and sealed dmap checks passed", flush=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
