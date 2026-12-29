# Copyright (C) 2026 JKX
"""Verify Academy brush Z offsets, mid-move restore and ICARUS removal on Yavin1b."""
import argparse
from contextlib import ExitStack
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run

DRIVER = """
void beginBrush() {
    entity brush = sys.getEntity("offset_brush");
    if (!brush || !brush.jkxSetMoverZOffset(96)) { return; }
    brush.setKey("fixture_begin", "" + sys.getTime());
    sys.println("BRUSH_OFFSET started");
}
void markBrush() {
    entity brush = sys.getEntity("offset_brush");
    if (!brush) { return; }
    brush.setKey("fixture_after_save", "1");
    sys.println("BRUSH_OFFSET marked");
}
void checkBrush() {
    entity brush = sys.getEntity("offset_brush");
    if (!brush || brush.getFloatKey("fixture_after_save")) { return; }
    vector delta = brush.getOrigin() - brush.getVectorKey("source_origin");
    float elapsed = sys.getTime() - brush.getFloatKey("fixture_begin");
    sys.println("BRUSH_SAMPLE restored " + delta_z + " after " + elapsed);
    if (!brush.getFloatKey("script_travel") || brush.getFloatKey("navgoal_serial") != 1 ||
        delta_z <= 16 || delta_z >= 96) { return; }
    sys.println("BRUSH_OFFSET restored");
    while (brush.getFloatKey("script_travel") && elapsed < 3.5) {
        sys.waitFrame();
        elapsed = sys.getTime() - brush.getFloatKey("fixture_begin");
    }
    delta = brush.getOrigin() - brush.getVectorKey("source_origin");
    sys.println("BRUSH_SAMPLE stopped " + delta_z + " after " + elapsed);
    if (brush.getFloatKey("script_travel") || brush.getFloatKey("navgoal_serial") != 1 ||
        delta != '0 0 96' || elapsed < 3 || elapsed > 3.1) { return; }
    sys.println("BRUSH_OFFSET stopped");
    if (!brush.jkxSetMoverZOffset(-32)) { return; }
    sys.wait(0.25);
    delta = brush.getOrigin() - brush.getVectorKey("source_origin");
    if (delta_z >= 96 || delta_z <= -32 || !brush.getFloatKey("script_travel")) { return; }
    $player1.removeNamedTarget("offset_test", "brush_fixture");
    sys.wait(0.25);
    if (!sys.getEntity("offset_brush")) { sys.println("BRUSH_OFFSET removed"); }
}
"""


def run(q4):
    label = "jk3sp_brush_offset"
    # Keep the hull above the spawn clearing. Start 16 units above the
    # authored origin to distinguish SET_Z_OFFSET from relative displacement.
    commands = [
        "developer 1", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
        "com_showFPS 1", "com_showLightCount 1", "devmap jk3/yavin1b", "waitMsec 8000",
        'spawn campaign_brush name offset_brush source_targetname offset_test scripted_mover 1 cinematic 1 '
        'origin "294 -4843 916" source_origin "294 -4843 900" source_mover_speed 32 alt_fire 1 '
        'mins "-4 -4 -4" maxs "4 4 4" solid 1 health 20',
        "wait 6", f"testMission call beginBrush configs/{label}.script", "waitMsec 600",
        f"saveGame {label}", "wait 15", "testMission call markBrush", "wait 5",
        f"loadGame {label}", "wait 15", "testMission call checkBrush", "waitMsec 4000", "quit",
    ]
    with ExitStack() as cleanup:
        folder = PROFILE / "jkx/configs"
        folder.mkdir(parents=True, exist_ok=True)
        for extension, contents in (("cfg", "\n".join(commands) + "\n"), ("script", DRIVER)):
            path = folder / f"{label}.{extension}"
            with path.open("x", encoding="ascii") as output:
                cleanup.callback(path.unlink)
                output.write(contents)
        (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True), PROFILE,
                         ROOT / ".tmp/jkx/runtime-cache", label,
                         ["+set", "s_noSound", "1", "+set", "r_screen", "1", "+set", "r_mode", "-1",
                          "+set", "r_windowWidth", "1280", "+set", "r_windowHeight", "720",
                          "+set", "in_mouse", "0", "+exec", f"configs/{label}.cfg"], 180, render_api="vulkan")
    events = re.findall(r"^BRUSH_OFFSET (\w+)", log, re.M)
    print(events, re.findall(r"^BRUSH_SAMPLE (.+)", log, re.M))
    if events != ["started", "marked", "restored", "stopped", "removed"]:
        raise RuntimeError(f"Incorrect Academy brush sequence in {label}.log")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("q4", type=Path)
    run(parser.parse_args().q4)
