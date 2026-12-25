"""Verify offline SP gameplay and actual map ownership in a retained setup test profile."""

import argparse
from datetime import datetime, timezone
import json
from pathlib import Path
import re
import time

from jkx_retail_pack import (CLIENT, MAPS, ROOT, RUNTIME, SCRATCH, native_run, prepared_outputs,
                             resolved_root, selected_game_module, sha256_file, staged_catalog)


def commands(name):
    rows = ["developer 1", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
            "com_showFPS 1", "com_showLightCount 1", "com_skipModVideos 1", "g_autoSkipCinematics 0",
            "devmap " + name, "waitMsec 1200", "fs_debug 1"]
    suffixes = ["map", "proc", "cm", "aas32"]
    if "script" in MAPS[name[:3]][name[4:]]:
        suffixes.append("script")
    rows.extend(f"touchFile maps/{name}.{ext}" for ext in suffixes)
    rows.extend(["fs_debug 0", "aiDumpState", "testMission player1", "listThreads"])
    if name == "jk2/kejim_post":
        rows += ['waitMsec 500', 'testMission skipIf "scripts/cinematics/cinematic1_skip.ibi"'] * 16
        rows += ["waitMsec 1500", "testMission q3_jan_347",
                 """script 'sys.println("Q7_GOALS " + $player1.getFloatKey("obj_KEJIM_POST_OBJ1") + " " + $player1.getFloatKey("obj_KEJIM_POST_OBJ2"))'"""]
    elif name == "jk3/yavin1b":
        rows += ["waitMsec 3000", "testMission q3_combat_actor_spawner_616_actor"]
    elif name.startswith("jk2/pit"):
        rows.append("testMission tavion")
    return rows + ["wait 10", "echo Q7_GAMEPLAY_DONE", "quit"], suffixes


def check(log, name, suffixes, setup, generation):
    if "Q7_GAMEPLAY_DONE" not in log or re.search(
            r"FATAL|ERROR:|JKX_BRUSH_FRAME_INVALID|Couldn't load sound|Couldn't load AAS|Unknown command", log):
        raise ValueError(f"Gameplay errors in {name}")
    origins = {}
    for ext in suffixes:
        key = f"maps/{name}.{ext}"
        pack = "maps_" + name.replace("/", "_") + ".pk4"
        expected = (setup / "content/jkx" / pack if ext in ("map", "script")
                    else setup / "maps" / generation / "jkx")
        found = re.findall(r"idFileSystem::OpenFileRead: " + re.escape(key) + r" \(found in '([^']+)'\)", log)
        if not found or any(Path(path).resolve() != expected for path in found):
            raise ValueError(f"Unexpected origin for {key}: {found}, expected {expected}")
        origins[key] = str(expected)
    aas = re.search(r"aas32 file=maps/" + re.escape(name) +
                    r"\.aas32 areas=([1-9]\d*) reachabilities=([1-9]\d*).*badFeatureSpans=0", log)
    if not aas or not re.search(r"testMission: name=player1 health=[1-9]", log):
        raise ValueError(f"Missing player or navigation in {name}")
    if "script" in suffixes and not re.search(r"Compiled '[^'\n]*" + name.split("/")[1] + r"\.script'", log):
        raise ValueError(f"Missing compiled script for {name}")
    if name == "jk2/kejim_post" and ("Q7_GOALS 1 1" not in log or "testMission: skipped" not in log
                                    or "testMission: name=q3_jan_347" not in log):
        raise ValueError("Kejim intro failed to hand control to Jan and Kyle")
    if name == "jk3/yavin1b" and "testMission: name=q3_combat_actor_spawner_616_actor" not in log:
        raise ValueError("Missing Rosh")
    if name.startswith("jk2/pit") and "testMission: name=tavion" not in log:
        raise ValueError("Missing Tavion")
    return dict(origins=origins, areas=int(aas[1]), reachabilities=int(aas[2]))


def run(profile, q4, names):
    setup = profile / "setup"
    config = setup / "setup.cfg"
    original = config.read_bytes()
    fields = original.decode("utf-8").splitlines()
    if len(fields) != 7 or fields[0] != "setup1" or any(
            Path(row.strip('"')).exists() for row in fields[2:4] if row != '""'):
        raise ValueError("Use an isolated setup fixture with offline source paths")
    fields[4] = '"original"'
    reports = ROOT / ".tmp/jkx/installed-gameplay" / datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S.%fZ")
    reports.mkdir(parents=True)
    print(reports, flush=True)
    summary = dict(client=sha256_file(CLIENT), maps={})
    try:
        config.write_text("\n".join(fields) + "\n", encoding="utf-8", newline="\n")
        for name in names:
            outputs = prepared_outputs(setup, name)
            generation, = {Path(key).parts[1] for key in outputs}
            label = f"{name.replace('/', '_')}_{time.time_ns()}"
            cfg = profile / "jkx" / (label + ".cfg")
            rows, suffixes = commands(name)
            with cfg.open("x", encoding="ascii") as stream:
                stream.write("\n".join(rows) + "\n")
            print(name, flush=True)
            try:
                text = native_run(CLIENT, RUNTIME, q4, profile, setup / "content", label,
                                  ["+set", "jkx_configured", "1", "+set", "win_allowMultipleInstances", "1",
                                   "+set", "r_screen", "1", "+set", "r_mode", "-1",
                                   "+set", "r_windowWidth", "1280", "+set", "r_windowHeight", "720", "+exec", cfg.name],
                                  300, render_api="vulkan", script_quits=True, cinematics=True)
            finally:
                cfg.unlink()
                path = profile / "jkx/logs" / (label + ".log")
                if path.exists():
                    (reports / (label + ".log")).write_bytes(path.read_bytes())
            summary["module"] = sha256_file(selected_game_module(text, RUNTIME))
            log = path.read_text(encoding="utf-8", errors="replace")
            summary["maps"][name] = check(log, name, suffixes, setup, generation)
            if prepared_outputs(setup, name) != outputs:
                raise ValueError(f"Game changed cached outputs for {name}")
            (reports / "summary.json").write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8")
            print(name, "passed", flush=True)
    finally:
        config.write_bytes(original)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", required=True, type=Path)
    parser.add_argument("--profile", required=True, type=Path)
    parser.add_argument("--maps", required=True, nargs="+", choices=[f"{t}/{m}" for t in MAPS for m in MAPS[t]])
    args = parser.parse_args()
    root = resolved_root(args.profile)
    if resolved_root(SCRATCH) not in root.parents:
        parser.error("Use a retained converter scratch profile")
    with staged_catalog():
        run(root, resolved_root(args.q4), args.maps)
