# Copyright (C) 2026 JKX
"""Exercise SP touch gates, target fan-out, delayed target2 and saved rearm on Pit and Yavin1b."""
import argparse
from pathlib import Path
import re
import sys
import uuid

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import ROOT, RUNTIME, native_run

SCRIPT = """void enterTrigger() {
    entity gate = sys.getEntity("repeat_brush");
    gate.activate($player1);
    gate.activate($player1);
}
void crossTrigger() {
    $player1.setOrigin('ORIGIN');
    $player1.setLinearVelocity('8000 0 0');
    sys.waitFrame();
    sys.println("TRIGGER_CROSS " + $player1.getOrigin());
    $player1.setLinearVelocity('0 0 0');
}
void checkOnce() {
    entity gate = sys.getEntity("once_brush");
    sys.println("TRIGGER_RETIRED " + gate.getFloatKey("trigger_retired"));
    gate.activate($player1);
}
"""


def run(q4, title):
    profile = ROOT / ".tmp/jkx/test-profiles/campaign-world-mode-fixture"
    game = profile / "jkx"
    label = f"triggers_{title}_{uuid.uuid4().hex[:8]}"
    script = game / f"configs/{label}.script"
    cfg = script.with_suffix(".cfg")
    academy = title == "jk3"
    names = (label, "Checkpoint0", "Checkpoint1") if academy else (label,)
    saves = [game / f"savegames/{name}.{ext}" for name in names for ext in ("save", "txt", "jpg")]
    if not game.is_dir() or game.resolve() != game:
        raise FileNotFoundError(game)
    for path in (script, cfg, *saves):
        if not path.resolve().is_relative_to(game) or path.exists() or path.is_symlink():
            raise FileExistsError(path)
    commands = [
        "developer 1", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
        "com_showFPS 1", "com_showLightCount 1",
        *(["devmap jk3/yavin1b", "waitMsec 16000"] if academy else
          ["devmap jk2/pit", "waitMsec 1500", "remove tavion"]),
        "notarget", "god", "spawn target_score source_targetname entered count 1",
        "spawn target_score source_targetname cleared count 10",
        "spawn target_score source_targetname crossed count 100",
        "spawn target_score source_targetname crossed count 200",
        "spawn target_score source_targetname rejected count 1000",
        "spawn target_score source_targetname accepted count 20",
    ]
    x, y, z = (294, -4843, 900) if academy else (800, -1220, -30)
    if academy:
        commands.append(
            f'spawn func_static name pad angle 0 origin "{x} {y} {z}" mins "-400 -400 -10" maxs "400 450 0" solid 1'
        )
    box = 'brush_trigger 1 mins "-1 -32 -24" maxs "1 32 24"'
    score = "npc score player1"
    enter = "testMission call enterTrigger"
    commands.extend([
        f'spawn trigger_multiple name repeat_brush {box} origin "{x} {y} {z + 300}" '
        'source_target entered exit_target cleared exit_delay 1 delay 0.6 wait 1.5',
        "waitMsec 500", "echo REARM_BEGIN", score, f"{enter} configs/{script.name}",
        "waitMsec 240", score, "waitMsec 640", score, f"saveGame {label}", "waitMsec 2400",
        score, f"loadGame {label}", "waitMsec 1100", score, enter, "waitMsec 800", score,
        "waitMsec 800", enter, "waitMsec 1900", score,
        f'spawn trigger_multiple name once_brush {box} origin "{x + 48} {y} {z + 48}" '
        'source_target crossed wait -1 exit_target rejected exit_delay 0.1',
        # The gates see the same swept crossing as once_brush. No input
        # buttons are held. One rejected use is worth more than both targets.
        *(f'spawn trigger_multiple name deny_{flag} {box} origin "{x + 48} {y} {z + 48}" '
          f'source_target {target} wait -1 source_classname trigger_once source_spawnflags {flag} {extra}'
          for flag, target, extra in (
              (4, "accepted", "require_use 1 actor_touch 1 anyTouch 1"),
              (8, "rejected", ""), (128, "rejected", "inactive 1"),
              (16, "rejected", "npc_touch 1 noClient 1"),
              (0, "rejected", "npc_touch_name nonmatching_actor"),
          )),
        "wait 10", "testMission call crossTrigger", "waitMsec 300", score, "testMission call checkOnce",
        "waitMsec 200", score,
        # The second pass presses Use on the same volume as the first.
        "set in_movementProbe _use", "wait 6", "testMission call crossTrigger", "waitMsec 300",
        'set in_movementProbe ""', score, "echo REARM_END", "quit",
    ])
    script.parent.mkdir(parents=True, exist_ok=True)
    created = []
    try:
        for path, data in ((script, SCRIPT.replace("ORIGIN", f"{x} {y} {z + 16}")), (cfg, "\n".join(commands) + "\n")):
            with path.open("x", encoding="ascii") as output:
                created.append(path)
                output.write(data)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4, profile, ROOT / ".tmp/jkx/runtime-cache",
                         label, ["+set", "in_mouse", "0", "+set", "in_joystick", "0",
                                 "+set", "r_screen", "1", "+set", "r_mode", "-1",
                                 "+set", "r_windowWidth", "1280", "+set", "r_windowHeight", "720",
                                 "+exec", "configs/" + cfg.name], 240, visible=False, render_api="vulkan")
    finally:
        for path in (*created, *saves):
            path.unlink(missing_ok=True)
    data = log.partition("REARM_BEGIN")[2].partition("REARM_END")[0]
    scores = [int(value) for value in re.findall(r"^player1: (-?\d+)\s*$", data, re.M)]
    crossed = re.search(r"TRIGGER_CROSS [^0-9-]*(-?[0-9.]+)", data)
    print(game / f"logs/{label}.log", scores, crossed and crossed.group(1))
    if not crossed or float(crossed.group(1)) <= x + 70 or "TRIGGER_RETIRED 1" not in data:
        raise AssertionError("One tick must cross the whole brush and leave its one-shot receiver alive")
    if scores != [0, 0, 1, 11, 11, 11, 22, 322, 322, 342] or log.count(f"Saved '{label}'") != 1:
        raise AssertionError(scores)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--title", choices=("jk2", "jk3", "both"), default="both")
    args = parser.parse_args()
    for title in (("jk2", "jk3") if args.title == "both" else (args.title,)):
        run(args.q4, title)
