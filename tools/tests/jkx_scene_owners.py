# Copyright (C) 2026 JKX
"""Check campaign entity startup and scripted door travel in the isolated SP runtime."""
import argparse
from pathlib import Path
import re
import sys
import uuid

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import ROOT, RUNTIME, native_run

SCRIPT = """void sceneSetup() {
    sys.println("IB7_READY");
}
void sceneStartup(entity owner) {
    sys.println("IB7_SPAWN " + owner.getKey("scriptOriginalAlias") + " " + owner.getKey("source_parm16"));
}
void sceneUse(entity owner) {
    sys.println("IB7_USE " + owner.getKey("scriptOriginalAlias"));
    sys.waitFrame();
    if (!owner.jkxMoveToTagParameter(16, 0.4)) { return; }
    sys.wait(0.7);
    sys.println("IB7_END " + owner.getOrigin() + " travel=" + owner.getFloatKey("script_travel"));
}
void walkerGuard(entity owner) {
    sys.println("IB7_START " + owner.getName());
    if (!owner.jkxSetActor("SET_CHASE_ENEMIES", 0)) { return; }
    if (!owner.jkxSetScriptActorValue("SET_HEALTH", 2000)) { return; }
    sys.println("IB7_GUARD " + owner.getKey("source_script_targetname") + " " + owner.getHealth());
}
void walkerOrder(entity owner) {
    if (!owner.jkxSetActor("SET_BEHAVIOR_STATE", 7)) { return; }
    sys.println("IB7_ORDER " + owner.getKey("behavior"));
}
void walkerActivate() {
    entity gate = sys.getEntity("ib7walker");
    sys.println("IB7_GATE " + gate.getKey("def_vehicle") + " " + gate.getKey("count"));
    gate.activate($player1);
    sys.wait(0.25);
    sys.println("IB7_AFTER");
    $player1.jkxAffect("ib7unit", "walkerOrder", "fixture:1");
}
void sceneActivate() {
    entity door = sys.getEntity("ib7door");
    door.activate($player1);
}
"""


def run(q4, title):
    profile = ROOT / ".tmp/jkx/test-profiles/campaign-world-mode-fixture"
    game = profile / "jkx"
    label = f"owners_{title}_{uuid.uuid4().hex[:8]}"
    script = game / f"configs/{label}.script"
    cfg = script.with_suffix(".cfg")
    academy = title == "jk3"
    x, y, z = (294, -4843, 1100) if academy else (800, -1220, 144)
    walker = "academy_droid_atst" if academy else "npc_droid_atst"
    commands = [
        "developer 1", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
        "com_showFPS 1", "com_showLightCount 1",
        *(["devmap jk3/yavin1b", "waitMsec 16000"] if academy else
          ["devmap jk2/pit", "waitMsec 1500", "remove tavion"]),
        "notarget", "god", f"testMission call sceneSetup configs/{script.name}", "wait 5",
        f'spawn info_map_marker name q3_ref_tag_ib7end ref_tag_name ib7end ref_tag 1 origin "{x} {y + 90} {z}"',
        f'spawn func_door name ib7door source_classname func_door source_targetname ib7cart '
        f'origin "{x} {y} {z}" mins "-10 -10 -10" maxs "10 10 10" no_touch 1 '
        'movedir 0 speed 100 wait 0.1 source_parm16 ib7end entity_spawn_function sceneStartup '
        'mover_use_function sceneUse',
        "waitMsec 300", "testMission call sceneActivate", "waitMsec 1500",
        f'spawn vehicle_spawner name ib7walker def_vehicle {walker} source_targetname ib7gate '
        f'spawn_actor_alias ib7unit vehicle_spawn_function walkerGuard origin "{x + 200} {y} {z}"',
        "wait 5", "testMission call walkerActivate", "wait 75", "waitMsec 1200", "quit",
    ]
    if not game.is_dir() or game.resolve() != game:
        raise FileNotFoundError(game)
    files = [game / f"savegames/Checkpoint{i}.{ext}" for i in range(2) for ext in ("save", "txt", "jpg")] if academy else []
    for path in files:
        if not path.resolve().is_relative_to(game) or path.exists() or path.is_symlink():
            raise FileExistsError(path)
    try:
        for path, data in ((script, SCRIPT), (cfg, "\n".join(commands) + "\n")):
            with path.open("x", encoding="ascii") as output:
                files.append(path)
                output.write(data)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4, profile, ROOT / ".tmp/jkx/runtime-cache",
                         label, ["+set", "sys_allowMultipleInstances", "1", "+set", "win_allowMultipleInstances", "1",
                                 "+set", "in_mouse", "0", "+set", "in_joystick", "0",
                                 "+set", "r_screen", "1", "+set", "r_mode", "-1",
                                 "+set", "r_windowWidth", "1280", "+set", "r_windowHeight", "720",
                                 "+exec", "configs/" + cfg.name], 240, visible=False, render_api="vulkan")
    finally:
        for path in files:
            path.unlink(missing_ok=True)
    print(label, [line for line in log.splitlines() if "IB7_" in line])
    end = re.search(r"IB7_END (.*?) travel=0", log)
    if log.count("IB7_SPAWN ib7cart ib7end") != 1 or log.count("IB7_USE ib7cart") != 1 or not end:
        raise AssertionError("Expected one spawn, one use and completed tag motion")
    if log.count("IB7_GUARD ib7unit 2000") != 1 or log.count("IB7_ORDER bs_cinematic") != 1:
        raise AssertionError("Expected the spawned walker to receive startup and AFFECT")
    position = tuple(map(float, re.findall(r"-?\d+(?:\.\d+)?", end.group(1))))
    if position != (x, y + 90, z):
        raise AssertionError(position)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--title", choices=("jk2", "jk3", "both"), default="both")
    args = parser.parse_args()
    for title in (("jk2", "jk3") if args.title == "both" else (args.title,)):
        run(args.q4, title)
