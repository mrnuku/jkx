# Copyright (C) 2026 JKX
"""Verify Academy target4 launch and repeated activation in a mixed-title Pit session."""
import argparse
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run


def run(q4):
    label = "model_throw"
    cfg = PROFILE / "jkx/configs" / (label + ".cfg")
    cfg.parent.mkdir(parents=True, exist_ok=True)
    aim = "spawn world_target title jk3 source_classname target_relay source_targetname aim"
    model = ('spawn thrown_model title jk3 model models/jk2/items/battery.lwo '
             'mins "-4 -4 -4" maxs "4 4 4" nodrop 1 angle 90')
    commands = [
        "developer 1", "d_physics 2", "timescale 1", "g_knockback 1000", "com_skipLoadingContinue 1",
        "com_loadingContinueAutoAdvance 1", "com_showFPS 1", "com_showLightCount 1",
        "devmap jk2/pit", "waitMsec 1200", "god", "notarget", "remove tavion", "wait 6",
        f'{aim} name first origin "900 -1220 80"', f'{aim} name second origin "1000 -1220 80"',
        f'{model} name missing source_target4 absent solid 1 origin "800 -1100 80"',
        f'{model} name thrown source_target4 aim solid 0 mass 100 origin "800 -1220 80"',
        f'{model} name gravity_aim source_targetname floor_aim solid 0 source_gravity 1 origin "800 -1168 80"',
        f'{model} name gravity_body source_target4 floor_aim solid 1 source_gravity 1 origin "800 -1218 80"',
        f'{model.replace("title jk3", "title jk2")} name outcast source_target4 aim source_spawnflags 64 '
        'solid 1 source_gravity 1 mass 120 origin "860 -1092 80"',
        # Two simultaneous uses add momentum. The horizontal throw has a
        # minimum upward speed, not an extra vertical impulse on each use.
        "trigger missing", "trigger outcast", "trigger thrown", "trigger thrown", "trigger gravity_body",
        "waitMsec 500", "quit",
    ]
    with cfg.open("x", encoding="ascii") as output:
        output.write("\n".join(commands) + "\n")
    try:
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label,
                         ["+set", "win_xpos", "7680", "+set", "win_ypos", "80",
                          "+exec", "configs/" + cfg.name], 180, visible=True, render_api="vulkan")
    finally:
        cfg.unlink()
    traces = re.findall(r"JKX_MODEL_THROW model=(\S+) target=(\S+) velocity=(\S+ \S+ \S+) spin=(\S+) "
                        r"solid=(\d+) time=(\d+) until=(\d+)", log)
    if [row[0] for row in traces] != ["thrown", "thrown", "gravity_body"]:
        raise AssertionError(traces)
    for row, expected in zip(traces, [(800, 0, 100), (1600, 0, 100), (0, 2400, 150)]):
        name, target, velocity, spin, solid, time, until = row
        gravity = name == "gravity_body"
        if (target != ("gravity_aim" if gravity else "first") or int(until) - int(time) != 600 or bool(int(solid)) != gravity
                or abs(float(spin)) > (0 if gravity else 800)
                or any(abs(float(v) - value) > 0.1 for v, value in zip(velocity.split(), expected))):
            raise AssertionError((row, expected))
    for name in ("gravity_aim", "gravity_body", "outcast"):
        rest = re.search(rf"JKX_MODEL_REST model={name} origin=([^\n]+?) angles=([^\n]+?) mass=(\S+)", log)
        if (not rest or abs(float(rest[3]) - 13.86) > 0.01 or abs(float(rest[2].split()[1]) - 90) > 0.01
                or abs(float(rest[1].split()[2]) + 27.75) > 0.1):
            raise AssertionError((name, rest))
    print(label, traces)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    run(parser.parse_args().q4)
