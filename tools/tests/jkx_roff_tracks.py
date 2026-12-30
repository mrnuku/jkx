# Copyright (C) 2026 JKX
"""Exercise receiver-local ROFF selection, joins and replay in both campaigns."""
import argparse
from pathlib import Path
import re
import uuid

from jkx_scene_owners import ROOT, RUNTIME, native_run


SCRIPT = """void ib8Flush(entity owner) {
    owner.setKey("ib8_flushed", "1");
}

void ib8Tracks() {
    entity carrier = sys.getEntity("ib8carrier");
    entity prop = sys.getEntity("ib8prop");
    if (!carrier || !prop) { return; }
    float first = carrier.jkxStartNamedRoff("fixture/long");
    float other = prop.jkxStartNamedRoff("fixture/long");
    if (first <= 0 || other <= 0) { return; }
    float replacement = carrier.jkxStartNamedRoff("fixture/short");
    if (replacement <= 0 || carrier.jkxRoffStatus(first) != -1) { return; }
    $player1.jkxAffect("ib8other", "ib8Flush", "fixture:8");
    while (carrier.jkxRoffStatus(replacement) > 0) { sys.waitFrame(); }
    if (carrier.jkxRoffStatus(replacement) != 0 || prop.jkxRoffStatus(other) <= 0) { return; }
    if (!prop.getFloatKey("ib8_flushed")) { return; }
    if (prop.getFloatKey("roff_assignment") != other) { return; }
    sys.println("IB8_SHORT " + carrier.getOrigin());
    float second = carrier.jkxStartNamedRoff("fixture/long");
    if (second <= 0 || carrier.jkxRoffStatus(replacement) != -1) { return; }
    while (prop.jkxRoffStatus(other) > 0) { sys.waitFrame(); }
    if (prop.jkxRoffStatus(other) != 0) { return; }
    if (!prop.getFloatKey("roff_complete") || prop.getFloatKey("roff_token") != other) { return; }
    sys.println("IB8_PROP " + prop.getOrigin());
    while (carrier.jkxRoffStatus(second) > 0) { sys.waitFrame(); }
    if (carrier.jkxRoffStatus(second) != 0) { return; }
    sys.println("IB8_LONG " + carrier.getOrigin());
    float replay = carrier.jkxStartNamedRoff("fixture/short");
    if (replay <= 0 || replay == replacement || replay != carrier.getFloatKey("roff_assignment")) { return; }
    while (carrier.jkxRoffStatus(replay) > 0) { sys.waitFrame(); }
    if (carrier.jkxRoffStatus(replay) != 0) { return; }
    sys.println("IB8_REPLAY " + carrier.getOrigin());
    sys.println("IB8_STILL " + prop.getOrigin());
}
"""


def run(q4, title):
    profile = ROOT / ".tmp/jkx/test-profiles/campaign-world-mode-fixture"
    game = profile / "jkx"
    if not game.is_dir() or game.resolve() != game:
        raise FileNotFoundError(game)
    label = f"roff_{title}_{uuid.uuid4().hex[:8]}"
    script = game / f"configs/{label}.script"
    cfg = script.with_suffix(".cfg")
    academy = title == "jk3"
    x, y, z = (294, -4843, 1100) if academy else (800, -1220, 144)
    # SP stores cumulative offsets. The same path occupies different slots
    # and has different displacement on the two receivers.
    common = 'angle 0 solid 0 mins "-2 -2 -2" maxs "2 2 2" roff_mover 1 roff_named_sp 1'
    commands = [
        "developer 1", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
        "com_showFPS 1", "com_showLightCount 1",
        *(["devmap jk3/yavin1b", "waitMsec 16000"] if academy else
          ["devmap jk2/pit", "waitMsec 1500", "remove tavion"]),
        "notarget", "god",
        f'spawn func_mover name ib8carrier origin "{x} {y} {z}" scripted_mover 1 {common} '
        'roff_0_name "fixture/long" roff_0_frames 3 roff_0_interval 350 '
        'roff_0_0_pos "0 0 0" roff_0_1_pos "0 12 0" roff_0_2_pos "0 24 0" '
        'roff_1_name "fixture/short" roff_1_frames 2 roff_1_interval 100 '
        'roff_1_0_pos "0 0 0" roff_1_1_pos "16 0 0"',
        f'spawn func_static name ib8prop source_script_targetname ib8other origin "{x + 80} {y} {z}" {common} '
        'roff_1_name "fixture/long" roff_1_frames 3 roff_1_interval 350 '
        'roff_1_0_pos "0 0 0" roff_1_1_pos "0 0 9" roff_1_2_pos "0 0 18"',
        "wait 5", f"testMission call ib8Tracks configs/{script.name}", "waitMsec 3000", "quit",
    ]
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
    samples = [(tag, tuple(map(float, re.findall(r"-?\d+(?:\.\d+)?", vector))))
               for tag, vector in re.findall(r"IB8_([A-Z]+) ([^\r\n]+)", log)]
    print(label, samples)
    expected = [("SHORT", (x + 16, y, z)), ("PROP", (x + 80, y, z + 18)),
                ("LONG", (x + 16, y + 24, z)), ("REPLAY", (x + 32, y + 24, z)),
                ("STILL", (x + 80, y, z + 18))]
    if samples != expected:
        raise AssertionError(f"{title} ROFF endpoints {samples}, expected {expected}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--title", choices=("jk2", "jk3", "both"), default="both")
    args = parser.parse_args()
    for title in (("jk2", "jk3") if args.title == "both" else (args.title,)):
        run(args.q4, title)
