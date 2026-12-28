# Copyright (C) 2026 JKX
"""Skip Kejim Post via its ICARUS callback, then cross the retail exit to Kejim Base."""
import argparse
import math
import os
from pathlib import Path
import re
import sys
import uuid

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from convert_kejim_campaign import native_run

PROFILE = ROOT / ".tmp/jkx/test-profiles/charge-light"
RUNTIME = ROOT / ".install"
SKIP = "scripts/cinematics/cinematic1_skip.ibi"
PLAYER = re.compile(r"^testMission: name=player1 health=[1-9]\d* hidden=0 contents=\d+ origin=\(([^)]+)\)", re.M)


def commands() -> list[str]:
    cfg = [
        "com_showFPS 1", "com_showLightCount 1", "developer 1", "com_skipLoadingContinue 1",
        "com_loadingContinueAutoAdvance 1", "com_skipModVideos 1", "g_autoSkipCinematics 0",
        "s_logSpeech 1", "ui_subtitles 1", "timescale 1", "devmap jk2/kejim_post",
    ]
    # Poll the registered callback rather than guessing when the camera becomes active.
    # Further requests must do nothing once the first one consumes the callback.
    for _ in range(16):
        cfg.extend(["waitMsec 500", f'testMission skipIf "{SKIP}"'])
    cfg.extend([
        "waitMsec 1500", "testMission q3_cinematic_jan_1407", "testMission q3_cinematic_kyle_1409",
        "testMission q3_jan_347",
        """script 'sys.println("KEJIM_GOALS " + $player1.getFloatKey("obj_KEJIM_POST_OBJ1") + " " + $player1.getFloatKey("obj_KEJIM_POST_OBJ2"))'""",
        "wait 10", "testMission player1", "openq4_testInput 300 forward 127", "waitMsec 450",
        "openq4_testInput 0", "testMission player1", "echo KEJIM_EXIT",
        # Eye position inside q3_trigger_279. Its one-shot target to_kejim_base
        # resolves q3_exit_278. Never issue a map command for the destination.
        "setviewpos 5271 576 -550 0", "waitMsec 12000", "testMission player1", "echo KEJIM_ARRIVED", "quit", "",
    ])
    return cfg


def verify(log: str) -> None:
    if "ERROR:" in log or re.findall(r"^Map: (\S+)", log, re.M) != ["jk2/kejim_post", "jk2/kejim_base"]:
        raise RuntimeError("Expected a single Post to Base transition without errors")
    post, _, base = log.partition("Map: jk2/kejim_base")
    before, _, after = post.partition(f"testMission: skipped {SKIP}")
    if not after or log.count("testMission: skipped ") != 1 or "KEJIM_EXIT" not in after:
        raise RuntimeError("Expected exactly one accepted Kejim opening skip before the exit")
    if "JKX cinematic skip lost" in before or not re.search(r"^KEJIM_GOALS 1 1\s*$", after, re.M):
        raise RuntimeError("Skip did not restore the two Post objectives")
    for puppet in ("q3_cinematic_jan_1407", "q3_cinematic_kyle_1409"):
        if f"testMission: missing={puppet}" not in after:
            raise RuntimeError(f"Opening actor survived skip: {puppet}")
    if not re.search(r"^testMission: name=q3_jan_347 health=[1-9]\d* hidden=0 ", after, re.M):
        raise RuntimeError("The live companion is unavailable after skipping")
    positions = [tuple(map(float, value.split())) for value in PLAYER.findall(after)]
    if len(positions) != 2 or math.dist(positions[0][:2], positions[1][:2]) < 8:
        raise RuntimeError(f"Kyle did not regain movement after skip: {positions}")
    arrival, marker, _ = base.partition("KEJIM_ARRIVED")
    if not marker or not PLAYER.search(arrival) or "testMissionTitle: name=player1 mission=jk2 effective=jk2" not in arrival:
        raise RuntimeError("Missing playable Outcast arrival in Kejim Base")
    print("Kejim opening skipped once, objectives and control restored, entered Base via Post exit", positions)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    args = parser.parse_args()
    label = "kejim-travel-" + uuid.uuid4().hex[:8]
    cfg = PROFILE / "jkx/configs" / (label + ".cfg")
    client = RUNTIME / ("jkx.exe" if os.name == "nt" else "openQ4-client_x64")
    print(PROFILE / f"jkx/logs/{label}.log", flush=True)
    with cfg.open("x", encoding="ascii") as output:
        output.write("\n".join(commands()))
    try:
        log = native_run(client, RUNTIME, args.q4.resolve(strict=True), PROFILE, ROOT / ".tmp/jkx/runtime-cache",
                         label, ["+set", "in_mouse", "0", "+set", "in_joystick", "0", "+exec", "configs/" + cfg.name],
                         240, cinematics=True, visible=True, render_api="vulkan")
    finally:
        cfg.unlink(missing_ok=True)
    verify(log)


if __name__ == "__main__":
    main()
