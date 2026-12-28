# Copyright (C) 2026 JKX
"""Verify Academy rail scheduling, lane timing and ICARUS center locks in Pit."""
import argparse
from contextlib import ExitStack
from pathlib import Path
import re
import sys
import time

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run

SCRIPT = """scriptEvent void jkxRailCenter( string track, float locked );
namespace testRail {
void block() {
    entity track = sys.getEntity( "main_track" );
    track.jkxRailCenter( "main", 1 );
}
void release() {
    entity track = sys.getEntity( "main_track" );
    track.jkxRailCenter( "main", 0 );
}
}
"""


def run(q4):
    label = f"rail_tracks_{time.time_ns()}"
    cfg = PROFILE / "jkx/configs" / (label + ".cfg")
    cfg.parent.mkdir(parents=True, exist_ok=True)
    script = cfg.with_suffix(".script")
    mover = ('spawn rail_mover title jk3 model models/jk2/items/battery.lwo mins "-4 -4 -4" maxs "4 4 4" '
             'rail_mins "-4 -4 -4" rail_maxs "4 4 4"')
    track = ('spawn rail_track title jk3 speed 8 radius 32 rail_mins "768 -1280 0" rail_maxs "1280 -1152 128"')
    # A fixture-only cue exercises single playback without requiring an unconverted rail map's sound bank.
    cues = " ".join(f"snd_woosh{i} jk3/steps/stone_run" for i in (7, 8, 9, 24, 25))
    commands = [
        "developer 1", "d_world 2", "r_weatherScale 1", "timescale 1", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
        "com_showFPS 1", "com_showLightCount 1", f"devmap jk2/{label}", "waitMsec 1200", "god", "notarget",
        "remove tavion", "wait 6", "setviewpos 820 -1220 80 0",
        f"{mover} name bridge source_target main source_spawnflags 1",
        f"{mover} name traffic source_target west",
        'spawn rail_lane title jk3 name west_lane source_targetname west source_target side delay 150 '
        'rail_mins "768 -1280 0" rail_maxs "1280 -1248 128"',
        f"{track} name side_track source_targetname side delay 5000",
        f"{track} name main_track source_targetname main delay 500 {cues}",
        "wait 2", f"testMission call testRail::block configs/{script.name}", "waitMsec 900",
        "testMission call testRail::release", "waitMsec 650", "quit",
    ]
    # Use the staged Pit geometry unchanged. A temporary worldspawn in the
    # isolated profile exercises mixed-title weather and the real outdoor gate.
    relative = Path("jkx/maps/jk2/pit.map")
    original = (RUNTIME / relative).read_bytes()
    world = b'"classname" "worldspawn"'
    if original.count(world) != 1 or b'"weatherBrush_' in original:
        raise AssertionError("Unexpected Pit worldspawn")
    weather = (b'\n"weatherBrush_0_0" "outside 1 0 0 960 -1 0 0 -704 0 1 0 -1088 '
               b'0 -1 0 1344 0 0 1 224 0 0 -1 224"\n'
               b'"weather_901" "fx_snow 0 32 0 0 0 0"\n'
               b'"weather_902" "fx_snow 0 32 0 0 0 0"\n"mtr_snow" "_white"\n'
               b'"weather_903" "fx_cloudlayer 0 0 0 0 0 0"\n"mtr_haze" "_white"\n'
               b'"weather_904" "fx_cloudlayer 3 0 0 0 0 0"\n"mtr_haze2" "_white"')
    # The package precedes the writable profile in the search path.
    # A same-name overlay silently runs the unmodified map instead.
    overlay = PROFILE / relative.with_name(label + ".map")
    overlay.parent.mkdir(parents=True, exist_ok=True)
    with ExitStack() as cleanup:
        navigation = [path.suffix for path in (RUNTIME / relative).parent.glob("pit.aas*")]
        for suffix in (".proc", ".cm", *navigation, ".lightgrid", ".lightgridpack"):
            sidecar = overlay.with_suffix(suffix)
            with sidecar.open("xb") as output:
                cleanup.callback(sidecar.unlink)
                output.write((RUNTIME / relative).with_suffix(suffix).read_bytes())
        with overlay.open("xb") as output:
            cleanup.callback(overlay.unlink)
            output.write(original.replace(world, world + weather))
        for path, text in ((cfg, "\n".join(commands) + "\n"), (script, SCRIPT)):
            with path.open("x", encoding="ascii") as output:
                cleanup.callback(path.unlink)
                output.write(text)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label,
                         ["+set", "win_xpos", "7680", "+set", "win_ypos", "80",
                          "+exec", "configs/" + cfg.name], 180, visible=True, render_api="vulkan")
    if not re.search(r"JKX_WEATHER clouds=1 winds=\d+ layers=2\b.*count=32\b", log):
        raise AssertionError("Expected one deduplicated snow cloud and two distinct campaign layers")
    locks = re.findall(r"JKX_RAIL_LOCK track=main_track locked=(\d) time=(\d+)", log)
    if [lock for lock, _ in locks] != ["1", "0"]:
        raise AssertionError(locks)
    # g_rail divides 512 by the float rate 0.256f, truncates to
    # 1999 ms, then adds one grid row (125 ms).
    passes = re.findall(r"JKX_RAIL_PASS track=(\w+) mover=(\w+) row=\d+ col=(\d+) width=1 length=1 "
                        r"duration=2124 time=(\d+)", log)
    if [row[:3] for row in passes] != [("side_track", "traffic", "0"), ("main_track", "bridge", "2")]:
        raise AssertionError(passes)
    if not int(locks[0][1]) <= int(passes[0][3]) < int(locks[1][1]) <= int(passes[1][3]):
        raise AssertionError((locks, passes))
    if log.count("JKX_RAIL_SOUND track=main_track mover=bridge") != 1 or "JKX_RAIL_SOUND track=side_track" in log:
        raise AssertionError("Only one exterior pass should produce sound")
    print("Academy rail lane launched during the center lock, bridge crossed once after release")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    run(parser.parse_args().q4)
