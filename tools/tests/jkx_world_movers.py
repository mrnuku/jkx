# Copyright (C) 2026 JKX
"""Probe both SP mover dispatches on Pit and provide MP loopback pose checks."""

import argparse
from pathlib import Path
import re
import struct
import sys

from jkx_world_log import sample_section

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run


def remap_world(world):
    # Use three drawn surfaces in the native Pit arena. Both title variants
    # use this same geometry and the same converted material declarations.
    bindings = (
        '"remap_901" "textures/impgarrison/new5 textures/impgarrison/floor01 '
        'textures/jk2/pit_m13/material textures/jk2/pit_m9/material"\n'
        '"remap_902" "textures/IMPGARRISON/new5 textures/tests/floor_wedges '
        'textures/jk2/pit_m14/material textures/jk2/pit_m9/material"\n')
    for index in (9, 13, 14):
        if f'"textures/jk2/pit_m{index}/material"' not in world:
            raise ValueError(f"Missing Pit material {index} for MP shader state")
    key = '"classname" "worldspawn"\n'
    return world.replace(key, key + bindings, 1)


def check_remaps(authority, client, uses):
    def entries(log, phase):
        return [(int(slot), int(arena), int(source), int(ms), offset, material, destination)
                for slot, arena, source, ms, offset, material, destination in re.findall(
                    rf"JKX_REMAP {phase} slot=(\d+) arena=(\d+) source=(\d+) ms=(\d+) "
                    r"offset=(\d+\.\d+) material=(\S+) destination=(\S+)", log)]

    def expected(index, ms, destination):
        # BuildShaderStateConfig rounds single-precision seconds.
        seconds, = struct.unpack("f", struct.pack("f", ms * 0.001))
        return (0, 0, index, ms, f"{seconds:.2f}", "textures/jk2/pit_m9/material",
                f"textures/jk2/pit_m{destination}/material")

    activated = entries(authority, "server")
    replayed = entries(authority, "replay")
    applied = entries(client, "apply")
    if not replayed or not applied or not 300 <= replayed[0][3] < uses[0]:
        raise RuntimeError(f"Missing startup shader replay: {replayed} applied={applied}")
    initial = expected(901, replayed[0][3], 13)
    if initial not in activated or replayed[0] != initial or applied[0] != initial:
        raise RuntimeError(f"Wrong initial shader state: {activated}, {replayed}, {applied}")
    # A new round can legitimately run trigger_always again. Each use in
    # this round must update the original slot, even for an unchanged pair.
    updates = [expected(902, ms, 14) for ms in uses]
    for label, rows in (("authority", activated), ("client", applied)):
        if [entry for entry in rows if entry[2] == 902] != updates:
            raise RuntimeError(f"Wrong repeated shader state on {label}: {rows}, expected {updates}")
    if entries(client, "server"):
        raise RuntimeError("Client independently activated a shader remap")
    print("MP shader state", initial, updates)


def movers(prefix, x, y, z, multiplayer):
    for i, (kind, flags, settings) in enumerate((
        ("plat", 0, {"height": 48, "speed": 240, "wait": 5}),
        ("button", 0, {"source_angles": "0 -1 0", "lip": 4, "speed": 60}),
        ("bobbing", 5, {"speed": 2, "height": 24, "phase": 0.25}),
        ("rotating", 4, {"speed": 100}),
        ("pendulum", 0, {"speed": 30}),
    )):
        # MP ignores the campaign start-off flag on the bobber and always
        # spins the rotor. Keep these out of the panel's binary target group.
        yield dict(classname="world_binary" if i < 2 else "world_periodic",
                   name=prefix + kind, source_classname="func_" + kind,
                   source_spawnflags=flags, source_targetname=prefix + ("go" if i < 2 else "aux"),
                   angle=0, origin=f"{x + i*96:g} {y:g} {z:g}", mins="-8 -8 -8",
                   maxs="8 8 8", solid=1, **settings)


def arena_movers(x, y, z):
    # The last panel pulse replaces the previous delayed activation.
    result = ('{\n"classname" "world_target"\n"name" "panel_motion"\n"source_classname" "target_delay"\n'
              '"source_targetname" "panel_use"\n"source_target" "motion_go"\n"delay" "1.4"\n}\n')
    # Neither activation needs an outgoing entity target. The first owner
    # removes itself before connection, so the baseline must be map-owned.
    result += ('{\n"classname" "world_target"\n"name" "initial_shader"\n"source_classname" "trigger_always"\n'
               '"q3_source_entity" "901"\n}\n'
               '{\n"classname" "world_target"\n"name" "panel_shader"\n"source_classname" "target_relay"\n'
               '"source_targetname" "panel_use"\n"q3_source_entity" "902"\n}\n')
    for spec in movers("motion_", x + 96, y, z + 144, True):
        result += "{\n" + "".join(f'"{key}" "{value}"\n' for key, value in spec.items()) + "}\n"
    return result


def sample(prefix, label):
    commands = [f"echo BEGIN_MOVER_{prefix}{label}"]
    for kind in ("plat", "button", "bobbing", "rotating", "pendulum"):
        getter = "getAngles" if kind in ("rotating", "pendulum") else "getOrigin"
        commands.append(f'script "sys.println(${prefix}{kind}.{getter}())"')
    return commands + [f"echo END_MOVER_{prefix}{label}"]


def read_sample(log, prefix, label):
    tag = f"MOVER_{prefix}{label}"
    section = sample_section(log, tag)
    vectors = [tuple(map(float, match)) for match in
               re.findall(r"^([-\d.]+) ([-\d.]+) ([-\d.]+)$", section, re.M)]
    if len(vectors) != 5:
        raise RuntimeError(f"{tag} incomplete mover poses: {vectors}")
    return vectors[0][2], vectors[1][2], vectors[2][0], vectors[3][2], vectors[4][2]


def check(log, prefix, multiplayer):
    low, high, returned = (read_sample(log, prefix, name) for name in ("low", "high", "returned"))
    if (abs(high[0]-low[0]-48) > 0.1 or abs(high[1]-low[1]-12) > 0.1
            or any(abs(returned[i]-low[i]) > 0.1 for i in (0, 1))):
        raise RuntimeError(f"{prefix} wrong binary movement: {low}, {high}, {returned}")
    if not multiplayer and (abs(low[2]-1016) > 0.1 or abs(low[3]) > 0.1):
        raise RuntimeError(f"{prefix} expected stationary SP rotor and positive initial phase: {low}")
    for axis in (2, 3, 4):
        values = [sample[axis] for sample in (low, high, returned)]
        if max(values) - min(values) < 0.1 or (axis == 4 and max(map(abs, values)) > 30.1):
            raise RuntimeError(f"{prefix} wrong periodic motion: {axis} {values}")
    print(prefix, low, high, returned)


def mp_commands():
    commands = ["waitMsec 160"] + sample("motion_", "low")
    commands += ["waitMsec 1840"] + sample("motion_", "high")
    commands += ["waitMsec 1350"] + sample("motion_", "returned")
    return "\n".join(commands) + "\n"


def run(q4):
    label = "world_movers"
    cfg = PROFILE / "jkx/configs/world_movers.cfg"
    cfg.parent.mkdir(parents=True, exist_ok=True)
    commands = ["developer 1", "timescale 1", "com_skipLoadingContinue 1",
                "com_loadingContinueAutoAdvance 1", "com_showFPS 1", "com_showLightCount 1",
                "devmap jk2/pit", "waitMsec 1000", "god", "notarget", "remove tavion", "wait 6"]
    for i, title in enumerate(("jk2", "jk3")):
        prefix = title + "_"
        for spec in movers(prefix, 800, -1220 + i*120, 160, False):
            kind = spec.pop("classname")
            commands.append(f"spawn {kind} title {title} " +
                            " ".join(f'{key} "{value}"' for key, value in spec.items()))
        commands += ["waitMsec 160"] + sample(prefix, "low")
        for kind in ("plat", "button", "bobbing", "rotating"):
            commands.append("trigger " + prefix + kind)
        commands += ["waitMsec 650"] + sample(prefix, "high")
        commands += ["waitMsec 1200"] + sample(prefix, "returned")
    commands.append("quit")
    with cfg.open("x", encoding="ascii") as output:
        output.write("\n".join(commands) + "\n")
    try:
        (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label,
                         ["+set", "win_xpos", "7680", "+set", "win_ypos", "80",
                          "+exec", "configs/" + cfg.name], 180, visible=True, render_api="vulkan")
    finally:
        cfg.unlink()
    for prefix in ("jk2_", "jk3_"):
        check(log, prefix, False)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    run(parser.parse_args().q4)
