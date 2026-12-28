# Copyright (C) 2026 JKX
"""Verify standalone Outcast X-wing flight on a fresh Pit without loading an escort map."""
import argparse
from contextlib import ExitStack
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run


SCRIPT = """
void wingSample() {
    entity craft;
    vector angles;
    if ($player1.getKey("xWingId") == "") {
        if ($player1.getKey("xWingSpeed") == "" && $player1.getKey("xWingShot") == "") {
            sys.println("XC7_WING_OFF");
        }
        return;
    }
    craft = sys.getEntity("*" + ($player1.getIntKey("xWingId") & 4095));
    if (!craft || craft.getKey("model") != "models/map_objects/ships/x_wing.lwo") { return; }
    angles = craft.getAngles();
    sys.println("XC7_WING " + $player1.getKey("xWingId") + " " + $player1.getKey("xWingSpeed")
        + " " + angles_z + " " + $player1.getIntKey("ammo_emplaced") + " " + $player1.getIntKey("xWingShot"));
}
"""


def run(q4):
    label = "xc7_xwing"
    sample = "testMission call wingSample"
    commands = [
        "developer 1", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
        "com_showFPS 1", "com_showLightCount 1", "devmap jk2/pit", "waitMsec 1600",
        "god", "notarget", "remove tavion", "wait 6", "setviewpos 800 -1220 60 0 90 0",
        "fly_xwing", "wait 3", sample + " configs/xc7_xwing.script", "wait 2",
        "openq4_testInput 260 forward 127 right 127 attack", "waitMsec 160", sample,
        "waitMsec 180", sample, "waitMsec 1100", sample, "waitMsec 100", sample,
        "wait 2", "fly_xwing", "wait 6", sample, "wait 4", "quit",
    ]
    config = PROFILE / "jkx/configs"
    config.mkdir(parents=True, exist_ok=True)
    with ExitStack() as stack:
        for extension, data in ((".script", SCRIPT), (".cfg", "\n".join(commands) + "\n")):
            path = config / (label + extension)
            with path.open("x", encoding="ascii") as stream:
                stack.callback(path.unlink)
                stream.write(data)
        (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True), PROFILE,
                         ROOT / ".tmp/jkx/runtime-cache", label,
                         ["+set", "s_noSound", "1", "+set", "r_screen", "1", "+set", "r_mode", "-1",
                          "+set", "r_windowWidth", "1280", "+set", "r_windowHeight", "720",
                          "+set", "in_mouse", "0", "+exec", "configs/xc7_xwing.cfg"], 180, render_api="vulkan")
    samples = re.findall(r"^XC7_WING (.*)", log, re.M)
    print(label, samples)
    if len(samples) != 5 or len(re.findall(r"^XC7_WING_OFF", log, re.M)) != 1:
        raise RuntimeError(f"Check entry and exit in {label}.log")
    entry, bank, released, coast, steady = [list(map(float, row.split())) for row in samples]
    if not entry[0] or any(row[0] != entry[0] for row in (bank, released, coast, steady)):
        raise RuntimeError("The X-wing attachment changed")
    if bank[1] <= entry[1] or abs(bank[2]) < 1:
        raise RuntimeError("No forward acceleration or sideways bank")
    if entry[4] or released[4] <= 0 or released[3] >= entry[3]:
        raise RuntimeError("No accepted side-gun ammo debit and launch deadline")
    if coast[1] != max(800, released[1]) or steady[1] != coast[1]:
        raise RuntimeError("Coasting did not retain speed above cruise or settle at cruise")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("q4", type=Path)
    run(parser.parse_args().q4)
