# Copyright (C) 2026 JKX
"""V10 Academy SP fighter course. Run exclusively on the charge-light test profile."""
import argparse
import os
from pathlib import Path
import re
import uuid

from jkx_academy_force import PROFILE, ROOT, RUNTIME, native_run

UNIT = """
void v10board() {
    $player1.enterVehicle(sys.getEntity("ride"));
}
void v10hull() {
    entity craft = sys.getEntity("wreck");
    sys.println("V10HULL " + craft.getHealth() + " " + craft.getIntKey("vehShields") +
        " " + craft.getIntKey("vehFighterHealth"));
}
void v10pose() {
    entity craft = sys.getEntity("ride");
    vector point = craft.getOrigin();
    sys.println("V10POSE " + craft.getIntKey("fighterPose") + " " + point_z);
}
"""


def verify(log):
    if "could not restore saved state" in log.lower() or not re.search(r"loading a v\d+ savegame", log):
        raise RuntimeError("The save did not load")
    before, after = log.split("loading a v", 1)
    if not re.search(r"mount \d+ ride driver player1", before) or re.search(r"mount \d+ ride (released|destroyed)", log):
        raise RuntimeError("Fighter seat lost")
    deadlines = re.findall(r"mount (\d+) wreck destruction deadline=(\d+)", log)
    events = re.findall(r"mount (\d+) wreck destroyed occupied=(\d+)", after)
    if len(deadlines) != 1 or len(events) != 1 or events[0][1] != "0":
        raise RuntimeError((deadlines, events))
    start, end = map(int, deadlines[0])
    if not (4000 <= end - start <= 5500 and 0 <= int(events[0][0]) - end <= 16):
        raise RuntimeError((start, end, events))

    def samples(branch):
        return [tuple(map(int, x)) for x in re.findall(r"V10HULL (-?\d+) (\d+) (\d+)", branch)]

    if samples(before) != [(1500, 700, 0), (400, 0, 0), (0, 0, 950)] or samples(after) != [(0, 0, 950), (0, 0, 0)]:
        raise RuntimeError((samples(before), samples(after)))
    poses = [(int(mask), float(z)) for mask, z in re.findall(r"V10POSE (\d+) (-?[\d.]+)", after)]
    if not poses or not poses[0][0] & 2 or not any(mask == 1 and z > poses[0][1] + 30 for mask, z in poses[1:]):
        raise RuntimeError(("No gear-to-wings transition after reload", poses))
    print("V10 fighter seat, lift, wing mask, shield split, actor health and restored destruction passed",
          poses, start, end, events)


def run(q4):
    game = PROFILE / "jkx"
    label = "v10sp_" + uuid.uuid4().hex[:8]
    log = game / f"logs/{label}.log"
    cfg = game / f"configs/{label}.cfg"
    script = cfg.with_suffix(".script")
    saves = [game / f"savegames/{name}.{ext}" for name in (label, "Checkpoint0", "Checkpoint1")
             for ext in ("save", "jpg", "txt")]
    for path in (cfg, script, *saves):
        if not path.resolve().is_relative_to(game) or path.is_symlink() or (label in path.name and path.exists()):
            raise FileExistsError(path)
    prior = {p: (p.read_bytes(), p.stat()) for p in saves if p.exists()}
    commands = [
        "com_showFPS 1", "com_showLightCount 1", "developer 1", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1", "timescale 1",
        "devmap jk3/vehicle_course", "waitMsec 1600",
        'spawn "jk3_vehicle_x-wing" name ride angle 0 origin "-2120 -768 0" trace_vehicle 1 neverDormant 1',
        'spawn "jk3_vehicle_x-wing" name wreck angle 180 origin "2200 -768 0" trace_vehicle 1 neverDormant 1',
        "waitMsec 650", f"testMission call v10board configs/{script.name}", "waitMsec 1800",
        "testMission call v10hull", "wait 3", "damage wreck 1800 damage_impact", "wait 3",
        "testMission call v10hull", "wait 3", "damage wreck 550 damage_impact", "wait 3",
        "testMission call v10hull", "waitMsec 300", f"saveGame {label}", "wait 15",
        f"loadGame {label}", "waitMsec 150", "testMission call v10hull", "wait 3",
        "damage wreck 950 damage_impact", "wait 3", "testMission call v10hull", "waitMsec 5800",
        # With both campaign friction terms the previous 760 ms lift could
        # finish below the X-wing's 300-unit landing probe.
        "testMission call v10pose", "wait 3", "openq4_testInput 1200 jump",
        "waitMsec 430", "testMission call v10pose", "waitMsec 290", "testMission call v10pose",
        "waitMsec 240", "testMission call v10pose", "waitMsec 400", "testMission call v10pose", "wait 4", "quit",
    ]
    flags = []
    for key, value in (("in_mouse", 0), ("in_joystick", 0), ("s_noSound", 1), ("win_noActivate", 1),
                       ("r_mode", -1), ("r_windowWidth", 1280), ("r_windowHeight", 720), ("r_screen", 1)):
        flags.extend(["+set", key, str(value)])
    print(log, flush=True)
    try:
        with cfg.open("x", encoding="ascii") as output:
            output.write("\n".join(commands) + "\n")
        with script.open("x", encoding="ascii") as output:
            output.write(UNIT)
        native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True), PROFILE, ROOT / ".tmp/jkx/runtime-cache",
                   label, flags + ["+exec", "configs/" + cfg.name], 240, visible=True, render_api="vulkan")
    finally:
        for path in (cfg, script, *saves):
            if path in prior:
                data, stat = prior[path]
                if not path.exists() or path.read_bytes() != data:
                    path.write_bytes(data)
                    os.utime(path, ns=(stat.st_atime_ns, stat.st_mtime_ns))
            else:
                path.unlink(missing_ok=True)
    verify(log.read_text(errors="replace"))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    run(parser.parse_args().q4)
