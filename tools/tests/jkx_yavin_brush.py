# Copyright (C) 2026 JKX
"""Exercise all fourteen retail brush USE callbacks on Outcast Yavin Final."""
import argparse
from contextlib import ExitStack
from pathlib import Path
import re

from jkx_campaign_brush import PROFILE, ROOT, RUNTIME, native_run

THROWS = (19, 20, 21, 22, 788)
BRICKS = (101, 102, 103, 104, 105, 106)
COLUMNS = (50, 711, 736)
OWNERS = THROWS + BRICKS + COLUMNS

DRIVER = """
void startBrush(entity brush) {
    if (!brush || !brush.getFloatKey("scripted_mover") || brush.getKey("function") == "") { return; }
    brush.activate(sys.getEntity("player1"));
}
void sampleBrush(entity brush, float thrown) {
    if (!brush) { return; }
    vector delta = brush.getOrigin() - brush.getVectorKey("source_origin");
    sys.println("BRUSH_SAMPLE " + brush.getName() + " " + delta + " angles " + brush.getAngles());
    if (!brush.getFloatKey("script_travel")) { return; }
    if (thrown) {
        if (brush.getFloatKey("q3_spawnflags") != 70 || !brush.getFloatKey("script_rotate") ||
            sys.vecLength(brush.getAngles()) < 1 || sys.vecLength(delta) < 1) { return; }
    } else {
        if (brush.getKey("function") != "" || delta_z >= 0) { return; }
    }
    sys.println("BRUSH_MOVING " + brush.getName());
}
void checkLinked(entity brush, entity tag, float moves) {
    if (!brush || !tag) { return; }
    sys.println("BRUSH_END " + brush.getName() + " " + brush.getOrigin() + " " + brush.getKey("navgoal_serial"));
    if (brush.getFloatKey("navgoal_serial") == moves && brush.getKey("mover_use_function") == "" &&
        sys.vecLength(brush.getOrigin() - tag.getOrigin()) < 0.1) {
        sys.println("BRUSH_LINKED " + brush.getName());
    }
}
void runBrushes() {
    START
    sys.wait(0.10);
    @SAMPLE@
    sys.wait(1.50);
    FINISH
    sys.wait(3.0);
    checkLinked(sys.getEntity("q3_mover_701"), sys.getEntity("q3_ref_tag_tag_se_col_plat2"), 1);
    checkLinked(sys.getEntity("q3_mover_706"), sys.getEntity("q3_ref_tag_tag_se_col_top4"), 2);
    checkLinked(sys.getEntity("q3_mover_708"), sys.getEntity("q3_ref_tag_tag_se_col_mid4"), 2);
    sys.println("BRUSH_COMPLETE");
}
"""


def run(q4):
    label = "jk2sp_yavin_brush"
    driver = DRIVER.replace("START", "\n".join(f'startBrush(sys.getEntity("q3_breakable_{i}"));' for i in OWNERS))
    driver = driver.replace("@SAMPLE@", "\n".join(
        f'sampleBrush(sys.getEntity("q3_breakable_{i}"), {int(i in THROWS)});' for i in OWNERS))
    driver = driver.replace("FINISH", "\n".join(
        f'if (sys.getEntity("q3_breakable_{i}")) {{ sys.println("BRUSH_REMAINS {i}"); }}' for i in OWNERS))
    commands = [
        "developer 1", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
        "com_showFPS 1", "com_showLightCount 1", "devmap jk2/yavin_final", "waitMsec 5000",
        "god", f"testMission call runBrushes configs/{label}.script", "waitMsec 6500", "quit",
    ]
    with ExitStack() as cleanup:
        for ext, contents in (("cfg", "\n".join(commands) + "\n"), ("script", driver)):
            path = PROFILE / "jkx/configs" / f"{label}.{ext}"
            path.parent.mkdir(exist_ok=True, parents=True)
            with path.open("x", encoding="ascii") as output:
                cleanup.callback(path.unlink)
                output.write(contents)
        (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True), PROFILE,
                         ROOT / ".tmp/jkx/runtime-cache", label,
                         ["+set", "s_noSound", "1", "+set", "r_screen", "1", "+set", "r_mode", "-1",
                          "+set", "r_windowWidth", "1280", "+set", "r_windowHeight", "720",
                          "+set", "in_mouse", "0", "+exec", f"configs/{label}.cfg"], 180, render_api="vulkan")
    moved = re.findall(r"^BRUSH_MOVING q3_breakable_(\d+)", log, re.M)
    remains = re.findall(r"^BRUSH_REMAINS (\d+)", log, re.M)
    linked = re.findall(r"^BRUSH_LINKED q3_mover_(\d+)", log, re.M)
    print("Moving", moved, "remaining", remains, "linked", linked)
    unsupported = re.findall(r"Function 'jkx\w+' not supported on entity '[^']+'", log)
    if unsupported:
        raise RuntimeError(f"Unresolved linked callbacks {unsupported}")
    if (list(map(int, moved)) != list(OWNERS) or remains or linked != ["701", "706", "708"]
            or "BRUSH_COMPLETE" not in log):
        raise RuntimeError(f"Incorrect brush sequence in {label}.log")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("q4", type=Path)
    run(parser.parse_args().q4)
