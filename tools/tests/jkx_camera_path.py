# Copyright (C) 2026 JKX
"""Exercise the Academy camera event ABI and saved game-time cue cursor on Yavin1b."""
import argparse
from pathlib import Path
import re
import uuid

from jkx_task_restore import PROFILE, ROOT, RUNTIME, native_run


def run(q4):
    name = "camera_path_" + uuid.uuid4().hex
    config = PROFILE / "jkx/configs"
    config.mkdir(parents=True, exist_ok=True)
    script = config / (name + ".script")
    cfg = config / (name + ".cfg")
    source = (RUNTIME / "jkx/maps/jk3/yavin1b.script").read_text(encoding="utf-8", errors="replace")
    declaration = "" if re.search(r"scriptEvent\s+float\s+jkxCameraSample\s*\(", source) else (
        "scriptEvent float jkxCameraSample(vector position, vector rotation, float interval, "
        "float cut, vector lens, float duration, float accelerated);\n")
    # Match the longest shipped lens track. Register every sample in one turn.
    samples = ["    if (!sys.jkxCameraSample('0 0 1', '0 0 0', 50, 1, '60 60 0', 0, 0)) { return; }",
               "    if (!sys.jkxCameraSample('0 0 2', '0 1 0', 0, 0, '60 75 0', 500, 0)) { return; }"]
    samples.extend("    if (!sys.jkxCameraSample('0 0 3', '0 2 0', 0, 0, '0 0 0', 0, 0)) { return; }"
                   for _ in range(498))
    body = """
void cameraPathTest() {
    entity cam;
    if (!sys.jkxCameraBegin("", 90)) { return; }
    cam = sys.getEntity("q3_ref_tag_");
@SAMPLES@
    if (cam.getFloatKey("camera_roff_count") != 500) { return; }
    sys.wait(0.65);
    if (cam.getFloatKey("camera_roff_next") < 3) { return; }
    sys.println("CAMERA_PATH advanced");
    if (!sys.jkxCameraVector(0, cam.getOrigin(), 0)) { return; }
    if (cam.getFloatKey("camera_roff_count")) { return; }
    if (!sys.jkxCameraSample('0 0 1', '0 0 0', 50, 1, '70 -2 1', 800, 1)) { return; }
    if (!sys.jkxCameraSample('0 0 2', '0 0 0', 0, 0, '0 0 0', 0, 0)) { return; }
    sys.wait(0.3);
    if (cam.getFloatKey("camera_roff_count") || !cam.getFloatKey("camera_roff_accel_length")) { return; }
    sys.wait(0.75);
    if (cam.getKey("camera_roff_accel") != "") { return; }
    sys.println("CAMERA_PATH complete");
}
"""
    commands = ["developer 1", "timescale 1", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
                "com_showFPS 1", "com_showLightCount 1", "devmap jk3/yavin1b", "waitMsec 10000",
                f"testMission call cameraPathTest configs/{script.name}", "waitMsec 3500", "quit"]
    try:
        script.write_text(declaration + body.replace("@SAMPLES@", "\n".join(samples)), encoding="ascii")
        cfg.write_text("\n".join(commands) + "\n", encoding="ascii")
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", name,
                         ["+exec", "configs/" + cfg.name], 180, visible=True)
    finally:
        cfg.unlink(missing_ok=True)
        script.unlink(missing_ok=True)
    if re.findall(r"^CAMERA_PATH (\w+)", log, re.M) != ["advanced", "complete"]:
        raise RuntimeError(f"Camera path failed, see {PROFILE}/jkx/logs/{name}.log")
    print("Academy camera path passed", name)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    run(parser.parse_args().q4)
