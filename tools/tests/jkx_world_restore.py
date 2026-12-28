# Copyright (C) 2026 JKX
"""Replay both campaign platforms and airborne pickups across one Pit save."""

import argparse
from pathlib import Path
import re
import uuid

from jkx_world_movers import PROFILE, ROOT, RUNTIME, movers, native_run


SCRIPT = """
void sampleWorldMotion(string phase, entity platform, entity pickup) {
    vector lift = platform.getOrigin();
    vector point = pickup.getOrigin();
    vector orbVelocity = pickup.getLinearVelocity();
    sys.println("WORLD_MOTION " + platform.getKey("title") + " " + phase + " "
        + sys.getTime() + " " + lift_z + " " + point_x + " " + point_z + " " + orbVelocity_x + " " + orbVelocity_z);
}

void followWorldMotion(entity platform, entity pickup) {
    sys.trigger(platform);
    pickup.setOrigin('720 -1220 64');
    if (platform.getKey("title") == "jk3") {
        pickup.setOrigin('720 -1100 64');
    }
    pickup.setLinearVelocity('48 0 240');
    sys.wait(0.10);
    sampleWorldMotion("before", platform, pickup);
    // The pending wait and both entity references must survive the save.
    sys.wait(0.43);
    sampleWorldMotion("air", platform, pickup);
    sys.wait(0.90);
    sampleWorldMotion("top", platform, pickup);
    sys.wait(1.05);
    sampleWorldMotion("down", platform, pickup);
    sys.wait(1.00);
    sampleWorldMotion("rest", platform, pickup);
}

void beginWorldMotion() {
    thread followWorldMotion(sys.getEntity("jk2_plat"), sys.getEntity("jk2_drop"));
    thread followWorldMotion(sys.getEntity("jk3_plat"), sys.getEntity("jk3_drop"));
}
"""


def samples(log, title, phases):
    rows = re.findall(rf"^WORLD_MOTION {title} (\w+) ([-.\d ]+)$", log, re.M)
    if [phase for phase, _ in rows] != phases:
        raise RuntimeError(f"{title} missing or repeated motion samples: {rows}")
    result = {phase: tuple(map(float, text.split())) for phase, text in rows}
    if any(len(row) != 6 for row in result.values()):
        raise RuntimeError(f"{title} incomplete motion sample: {rows}")
    return result


def check_restore(log, label):
    initial, saved, tail = log.partition(f"Saved '{label}'")
    branch, loading, replay = tail.partition("echo_end_world_branch")
    if not saved or not loading or not re.search(r"loading a v\d+ savegame", replay):
        raise RuntimeError(f"{label} missing save or reload")
    for title in ("jk2", "jk3"):
        start = samples(initial, title, ["before"])["before"]
        phases = ["air", "top", "down", "rest"]
        control = samples(branch, title, phases)
        restored = samples(replay, title, phases)
        air, top, down, rest = (control[phase] for phase in phases)
        # A one-second rise, one-second dwell and one-second return. The
        # item must still be airborne on the far side of the save, then land.
        if not (112 < start[1] < air[1] < 160 and abs(top[1] - 160) < 0.1
                and 112 < down[1] < 160 and abs(rest[1] - 112) < 0.1
                and start[5] > 0 > air[5] and 720 < start[2] < air[2] < top[2]
                and air[3] > top[3] and abs(air[4] - 48) < 0.1
                and top[2:] == down[2:] == rest[2:] and rest[4:] == (0, 0)):
            raise RuntimeError(f"{title} invalid control trajectory: {start}, {control}")
        for phase in phases:
            # Compare at the saved script deadlines, independent of render FPS.
            if any(abs(a - b) > tolerance for a, b, tolerance in
                   zip(control[phase], restored[phase], (0.017, 1, 1, 5, 0.1, 17))):
                raise RuntimeError(f"{title} {phase} replay diverged: {control[phase]}, {restored[phase]}")
        print(title, "restored lift, pickup and velocity", restored)


def run(q4):
    game = PROFILE / "jkx"
    if not game.is_dir() or game.resolve() != game:
        raise FileNotFoundError(game)
    label = "motion_" + uuid.uuid4().hex[:10]
    script = game / f"configs/{label}.script"
    cfg = script.with_suffix(".cfg")
    saves = [game / f"savegames/{label}.{suffix}" for suffix in ("save", "txt", "jpg")]
    for path in (script, cfg, *saves):
        if not path.resolve().is_relative_to(game) or path.exists() or path.is_symlink():
            raise FileExistsError(path)
    commands = [
        "developer 1", "timescale 1", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
        "com_showFPS 1", "com_showLightCount 1", "devmap jk2/pit", "waitMsec 1500",
        "god", "notarget", "remove tavion", "wait 6",
    ]
    for title, y in (("jk2", -1220), ("jk3", -1100)):
        platform = next(movers(title + "_", 800, y, 160, False))
        platform["speed"] = 48
        kind = platform.pop("classname")
        commands.append(f"spawn {kind} title {title} " +
                        " ".join(f'{key} "{value}"' for key, value in platform.items()))
        commands.append(f'spawn item_e11 name {title}_drop title {title} dropped 1 origin "720 {y} 64" '
                        'mins "-15 -15 -15" maxs "15 15 15" physicsBounce 0')
    commands += [
        "wait 4", f"testMission call beginWorldMotion configs/{script.name}", "waitMsec 260",
        f"saveGame {label}", "waitMsec 4200", "echo echo_end_world_branch",
        f"loadGame {label}", "wait 20", "waitMsec 4200", "quit",
    ]
    script.parent.mkdir(parents=True, exist_ok=True)
    created = []
    try:
        for path, data in ((script, SCRIPT), (cfg, "\n".join(commands) + "\n")):
            with path.open("x", encoding="ascii") as output:
                created.append(path)
                output.write(data)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label,
                         ["+set", "win_xpos", "7680", "+set", "win_ypos", "80",
                          "+exec", "configs/" + cfg.name], 180, visible=True, render_api="vulkan")
    finally:
        for path in (*created, *saves):
            path.unlink(missing_ok=True)
    print(game / f"logs/{label}.log")
    check_restore(log, label)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    run(parser.parse_args().q4)
