#!/usr/bin/env python3
# Copyright (C) 2026 JKX
"""Measure existing JKX overlap maps through external PresentMon captures."""

import argparse
from bisect import bisect_left
from collections import defaultdict
import csv
import json
import math
import os
from pathlib import Path
import re
import runpy
import statistics
import subprocess
import sys
import time

from area_sweep import POSE, VIEW_LIGHTS
from overlap_sweep import load_fixture


ROOT = Path(__file__).resolve().parents[2]
DRIVER = runpy.run_path(str(ROOT / "tools/build/convert_kejim_campaign.py"))
PROFILE_ROOT = ROOT / ".tmp/jkx/test-profiles"
PRESENTMON = Path("C:/Program Files/Intel/PresentMon/PresentMonConsoleApplication/PresentMon-2.5.1-x64.exe")
LOST = re.compile(r"(?i)(?:\boverflow(?:ed|ing)?\b.*\b(?:events?|buffers?)\b|"
                  r"\b(?:lost\s*(?:events?|buffers?)|(?:events?|buffers?)\s*lost)\s*[:=]\s*[1-9]\d*|"
                  r"\b(?:lost|missed)\s+[1-9]\d*\s+(?:present\s+)?(?:events?|buffers?)\b|"
                  r"\b[1-9]\d*\s+ETW events?\s+(?:were|was) lost\b|"
                  r"\b(?:events?|buffers?)\b.*\b(?:lost|missed)\s*[:=]\s*[1-9]\d*)")
FATAL = re.compile(r"(?mi)^(?:\^[0-9])*\s*(?:ERROR:|FATAL:)")
QUALITY = re.compile(r"effective=SMAA1xMedium[^\n]*source=_postProcessAlbedo2\(1920x1080\)")
READY = "JKX_OVERLAP_EXTERNAL_READY"
END = "JKX_OVERLAP_EXTERNAL_END"
FRAME_CAP = 250_000
SDL_SWAP_READBACK = re.compile(r"(?m)^SDL3: swap interval set to (-?\d+)[ \t]*\r?$")


def sdl_vsync_off(engine_log):
    if engine_log is None:
        return False
    require(engine_log.is_file() and engine_log.stat().st_size <= 32 * 1024 * 1024,
            "Missing or oversized engine log")
    readbacks = SDL_SWAP_READBACK.findall(engine_log.read_text(encoding="utf-8", errors="replace"))
    return bool(readbacks) and all(value == "0" for value in readbacks)


def require(condition, message):
    if not condition:
        raise ValueError(message)


def finite(value, label):
    result = float(value)
    require(math.isfinite(result), f"PresentMon invalid {label}")
    return result


def check_capture_log(log_path):
    require(log_path.is_file() and log_path.stat().st_size <= 1024 * 1024, "Missing or oversized PresentMon log")
    data = log_path.read_bytes()
    encoding = "utf-16" if data.startswith((b"\xff\xfe", b"\xfe\xff")) else "utf-8-sig"
    require(not LOST.search(data.decode(encoding, errors="replace")),
            "PresentMon reported lost events or buffer overflow")


def summarize_capture(csv_path, log_path, pid, seconds, engine_log=None):
    check_capture_log(log_path)
    require(csv_path.is_file() and csv_path.stat().st_size <= 64 * 1024 * 1024, "Missing or oversized PresentMon CSV")
    chains = defaultdict(list)
    with csv_path.open(encoding="utf-8-sig", newline="") as stream:
        rows = csv.DictReader(stream)
        columns = {"ProcessID", "SwapChainAddress", "Runtime", "TimeInSeconds", "msBetweenPresents", "SyncInterval"}
        require(rows.fieldnames is not None and columns <= set(rows.fieldnames), "Expected PresentMon v1 metrics")
        for row_index, row in enumerate(rows):
            require(row_index < FRAME_CAP, "PresentMon frame budget exceeded")
            require(int(row["ProcessID"]) == pid, "PresentMon captured another process")
            timestamp = finite(row["TimeInSeconds"], "timestamp")
            interval = finite(row["msBetweenPresents"], "interval")
            sync = int(row["SyncInterval"])
            present_runtime = row["Runtime"].strip()
            gpu_raw = row.get("msGPUActive", "").strip()
            gpu = finite(gpu_raw, "GPU-active time") if gpu_raw.casefold() not in ("", "na", "n/a") else None
            chain = row["SwapChainAddress"].strip()
            require(chain and present_runtime and interval >= 0 and sync >= -1 and (gpu is None or gpu >= 0),
                    "Invalid PresentMon interval, runtime, swapchain, sync or GPU-active value")
            chains[chain].append((timestamp, interval, sync, gpu, row.get("Dropped") == "1", present_runtime))

    require(chains, "PresentMon captured no frames")
    address, frames = max(chains.items(), key=lambda item: (len(item[1]), item[0]))
    require(len(frames) * 10 >= sum(map(len, chains.values())) * 9, "No dominant PresentMon swapchain")
    timestamps = [frame[0] for frame in frames]
    require(all(right > left for left, right in zip(timestamps, timestamps[1:])),
            "PresentMon timestamps are not strictly increasing")
    require(timestamps[-1] - timestamps[0] >= seconds, "PresentMon capture did not cover the requested interval")
    start = bisect_left(timestamps, timestamps[-1] - seconds)
    window = frames[start + 1:]
    duration = timestamps[-1] - timestamps[start]
    require(duration >= seconds - 0.15 and len(window) >= 100, "Truncated or undersampled PresentMon window")
    require(all(frame[1] > 0 for frame in window), "Zero PresentMon frame interval")
    sync_observations = {(frame[5], frame[2]) for frame in window}
    unknown_sync = any(sync == -1 for _, sync in sync_observations)
    require(all(sync == 0 or (runtime == "Other" and sync == -1) for runtime, sync in sync_observations),
            "Synchronized capture or unsupported PresentMon sync observation")
    require(not unknown_sync or sdl_vsync_off(engine_log),
            "PresentMon cannot observe OpenGL sync; matching SDL3 swap-interval-zero readback is required")
    for previous, frame in zip(frames[start:], window):
        measured = (frame[0] - previous[0]) * 1000
        require(abs(measured - frame[1]) <= max(0.15, measured * 0.03),
                "PresentMon submission timestamp gap does not match the reported frame interval")

    intervals = sorted(frame[1] for frame in window)
    mean = statistics.fmean(intervals)
    gpu = [frame[3] for frame in window if frame[3] is not None and frame[3] > 0]
    return {
        "frames": len(window), "seconds": duration, "mean_ms": mean, "mean_fps": 1000 / mean,
        "p95_ms": intervals[math.ceil(0.95 * len(intervals)) - 1],
        "p99_ms": intervals[math.ceil(0.99 * len(intervals)) - 1],
        "gpu_active_mean_ms": statistics.fmean(gpu) if gpu else None, "gpu_active_rows": len(gpu),
        "sync_interval_observations": [list(item) for item in sorted(sync_observations)],
        "sync_interval_evidence": "SDL3 readback plus PresentMon" if unknown_sync else "PresentMon",
        "presented_but_not_displayed": sum(frame[4] for frame in window), "swapchain": address,
    }


def validate_pose(section, count, eye, angles):
    visible = VIEW_LIGHTS.findall(section)
    poses = POSE.findall(section)
    require(visible and int(visible[-1][2]) == count and int(visible[-1][1]) >= 0,
            f"{count} lights: renderer visibility or area differs from the fixture")
    require(math.dist(tuple(map(float, visible[-1][0].split())), eye) <= 2,
            f"{count} lights: diagnostic eye differs from the fixture")
    require(len(poses) == 2 and poses[0] == poses[1], f"{count} lights: capture pose changed")
    actual_eye, actual_angles = (tuple(map(float, part.split())) for part in poses[0])
    require(math.dist(actual_eye, eye) <= 2 and len(actual_angles) == 3 and
            all(abs((actual - expected + 180) % 360 - 180) <= 1
                for actual, expected in zip(actual_angles, angles, strict=True)),
            f"{count} lights: capture pose differs from the fixture")


def command_config(directory, relative, view_origin, angles, cases):
    pose = " ".join(f"{value:g}" for value in view_origin + angles)
    directory.mkdir(parents=True, exist_ok=False)
    for index, case in enumerate(cases):
        count = case["lights"]
        gate = f"{relative}/gate-{count}.cfg"
        commands = (
            "set g_stopTime 0", f'map "{case["map"]}"', "wait 120", "noclip", f"setviewpos {pose}",
            "wait 6", "set g_stopTime 1", "r_showViewLights 2", "wait 2", "r_showViewLights 0",
            "wait 120", "viewpos", f"echo {READY} {count}", f'exec "{gate}"',
        )
        (directory / f"case-{index}.cfg").write_text("\n".join((*commands, "")), encoding="ascii")
        (directory / f"gate-{count}.cfg").write_text(f'wait 240\nexec "{gate}"\n', encoding="ascii")


def release_gate(directory, relative, index, count, more):
    gate = directory / f"gate-{count}.cfg"
    temporary = gate.with_suffix(".new")
    advance = f'exec "{relative}/case-{index + 1}.cfg"' if more else "quit"
    with temporary.open("x", encoding="ascii") as stream:
        stream.write(f"viewpos\necho {END} {count}\n{advance}\n")
    for attempt in range(10):
        try:
            temporary.replace(gate)
            return
        except PermissionError:
            if attempt == 9:
                raise
            time.sleep(0.025)


def await_ready(path, engine, count, timeout):
    deadline = time.monotonic() + timeout
    marker = re.compile(rf"(?m)^{READY} {count}[ \t]*\r?$")
    while time.monotonic() < deadline:
        require(engine.poll() is None, f"Client exited before {count} lights were ready")
        if path.is_file():
            text = path.read_text(encoding="utf-8", errors="replace")
            require(not FATAL.search(text), f"Engine error before {count} lights")
            if marker.search(text):
                return
        time.sleep(0.15)
    raise TimeoutError(f"Timed out waiting for the {count}-light camera")


def stop(process):
    if process.poll() is None:
        process.terminate()
        try:
            process.wait(5)
        except subprocess.TimeoutExpired:
            process.kill()
            process.wait(5)


def engine_command(client, runtime, q4, profile, relative, label):
    cache = (ROOT / ".tmp/jkx/runtime-cache").resolve()
    roots = {"fs_basepath": q4, "fs_homepath": profile, "fs_savepath": profile, "fs_cachepath": cache,
             "fs_cdpath": runtime, "fs_devpath": profile}
    settings = {
        **{key: value for key, value in roots.items() if key != "fs_cdpath"},
        "fs_game": "jkx", "fs_copyfiles": "0", "com_BinaryRead": "0", "com_BinaryWrite": "0",
        "r_hiddenWindow": "0", "r_fullscreen": "0", "r_fullscreenDesktop": "0", "r_borderless": "0",
        "r_borderlessDefaultMigrated": "1", "r_renderApi": "gl", "win_noActivate": "1", "win_viewlog": "0",
        "r_mode": "-1", "r_customWidth": "1920", "r_customHeight": "1080", "r_windowWidth": "1920",
        "r_windowHeight": "1080", "r_multiSamples": "8", "r_postAA": "1", "r_shadows": "1", "r_useShadowMap": "0",
        "r_usePortals": "1", "r_useLightGrid": "0", "r_lightGridPreload": "0",
        "r_rendererMetrics": "0", "r_rendererGpuTimers": "0", "r_swapInterval": "0", "com_maxfps": "0",
        "ui_autoJoin": "0", "com_skipLoadingContinue": "1", "r_showViewLights": "0", "r_showViewLightsInterval": "1",
        "r_showLights": "0", "r_showLightOrigins": "0", "r_showLightCount": "0", "g_showDebugHud": "0",
        "logFile": "2", "logFileName": f"logs/{label}.log", "in_mouse": "0",
    }
    command = [str(client)]
    for key, value in settings.items():
        command.extend(("+set", key, str(value)))
    command.extend(f"+{key}" for key in (*roots, "fs_game"))
    command.extend(DRIVER["test_config_arguments"](profile, False))
    command.extend(("+exec", f"{relative}/case-0.cfg"))
    return command, roots


def capture_once(presentmon, engine, csv_path, log_path, seconds, session, present_only, display_only, engine_log):
    command = [
        str(presentmon), "--process_id", str(engine.pid), "--output_file", str(csv_path),
        "--no_console_stats", "--v1_metrics", "--set_circular_buffer_size", "16384",
        "--timed", str(seconds + 5), "--terminate_after_timed", "--session_name", session,
    ]
    if present_only or display_only:
        command.extend(("--no_track_gpu", "--no_track_input"))
    if present_only:
        command.append("--no_track_display")
    with log_path.open("xb") as report:
        process = subprocess.Popen(command, stdout=report, stderr=subprocess.STDOUT,
                                   creationflags=subprocess.CREATE_NO_WINDOW)
        try:
            deadline = time.monotonic() + seconds + 25
            while process.poll() is None:
                require(engine.poll() is None, "Client exited during PresentMon capture")
                if time.monotonic() >= deadline:
                    check_capture_log(log_path)
                    raise TimeoutError("PresentMon capture timed out")
                time.sleep(0.15)
            check_capture_log(log_path)
            require(process.returncode == 0, f"PresentMon exited with code {process.returncode}: {log_path}")
        finally:
            stop(process)
    return summarize_capture(csv_path, log_path, engine.pid, seconds, engine_log)


def run_capture(args):
    require(os.name == "nt", "Live PresentMon qualification requires Windows")
    eye, view_origin, angles, cases = load_fixture(args.fixture)
    profile = args.profile.resolve(strict=True)
    require(profile.parent == PROFILE_ROOT.resolve(strict=True), "Use an existing isolated JKX test profile")
    runtime = args.runtime.resolve(strict=True)
    require(runtime in (ROOT / "builddir", ROOT / ".install"), "Use a stable project runtime")
    client = runtime / "jkx.exe"
    q4 = args.q4.resolve(strict=True)
    presentmon = args.presentmon.resolve(strict=True)
    game = profile / "jkx"
    label = f"jkx-presentmon-{args.run_id}"
    logs = game / "logs"
    relative = f"configs/{label}"
    configs = game / relative
    engine_log = logs / f"{label}.log"
    process_log = profile / f"{label}-process.log"
    result_path = profile / f"{label}.json"
    captures = {case["lights"]: (logs / f"{label}-{case['lights']}.csv", logs / f"{label}-{case['lights']}.log")
                for case in cases}
    for path in (configs, engine_log, process_log, result_path, *(path for pair in captures.values() for path in pair)):
        require(path.resolve() == path and not path.exists(), f"Output already exists or is redirected: {path}")

    digest = DRIVER["sha256_file"]
    identities = {}
    for case in cases:
        name = case["map"]
        identities[name] = {}
        for extension in (".map", ".proc", ".cm"):
            path = game / f"maps/{name}{extension}"
            require(path.resolve() == path, f"Redirected compiled fixture input: {path}")
            DRIVER["require_file"](path)
            identities[name][extension] = digest(path)

    client_hash = digest(client)
    command_config(configs, relative, view_origin, angles, cases)
    command, roots = engine_command(client, runtime, q4, profile, relative, label)
    results = []
    with process_log.open("xb") as output:
        engine = subprocess.Popen(command, cwd=runtime, stdout=output, stderr=subprocess.STDOUT,
                                  creationflags=subprocess.CREATE_NO_WINDOW)
        try:
            for index, case in enumerate(cases):
                count = case["lights"]
                await_ready(engine_log, engine, count, args.startup_timeout)
                csv_path, capture_log = captures[count]
                result = capture_once(presentmon, engine, csv_path, capture_log, args.seconds,
                                      f"JKXOverlap-{engine.pid}-{index}", args.present_only, args.display_only, engine_log)
                result.update(lights=count, map=case["map"], csv_sha256=digest(csv_path))
                results.append(result)
                release_gate(configs, relative, index, count, index + 1 < len(cases))
            require(engine.wait(args.startup_timeout) == 0, "Client returned an error")
        finally:
            stop(engine)

    text = engine_log.read_text(encoding="utf-8", errors="replace")
    require(not FATAL.search(text) and "actualSamples=8" in text and QUALITY.search(text),
            "Engine failed or did not verify 1920x1080, 8x MSAA and SMAA medium")
    receipts = dict(DRIVER["FS_PATH"].findall(text))
    require(receipts.get("fs_game") == "jkx" and
            all(receipts.get(key) and Path(receipts[key]).resolve() == value for key, value in roots.items()),
            "Engine filesystem roots did not match the isolated profile")
    module = DRIVER["selected_game_module"](text, runtime)
    require(digest(client) == client_hash, "Client changed during capture")
    offset = 0
    for case in cases:
        count = case["lights"]
        begin = re.search(rf"(?m)^Map: {re.escape(case['map'])}\s*$", text[offset:])
        require(begin is not None, f"{count} lights: map load was not logged")
        start = offset + begin.end()
        end = re.search(rf"(?m)^{END} {count}[ \t]*$", text[start:])
        require(end is not None, f"{count} lights: end of capture was not logged")
        offset = start + end.end()
        validate_pose(text[start:offset], count, eye, angles)
        for ext, expected in identities[case["map"]].items():
            require(digest(game / f"maps/{case['map']}{ext}") == expected, "Compiled map changed during capture")

    result = {
        "schema": 1, "metric": "PresentMon presentation submission intervals", "seconds_requested": args.seconds,
        "fixture_sha256": digest(args.fixture), "compiled_scenes_sha256": identities, "client_sha256": client_hash,
        "game_module_sha256": digest(module), "presentmon_sha256": digest(presentmon),
        "present_only": args.present_only, "display_only": args.display_only,
        "notes": "Only positive GPU-active values are summarized. Display drops differ from ETW event loss. Internal profiling disabled.",
        "cases": results,
    }
    with result_path.open("x", encoding="utf-8") as stream:
        json.dump(result, stream, indent=2)
        stream.write("\n")
    print(result_path)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--seconds", type=int, default=10)
    modes = parser.add_subparsers(dest="mode", required=True)
    parse = modes.add_parser("read-capture", help="parse an existing PresentMon v1 CSV and console log")
    parse.add_argument("csv", type=Path)
    parse.add_argument("log", type=Path)
    parse.add_argument("--pid", type=int, required=True)
    parse.add_argument("--engine-log", type=Path, help="matching engine log for OpenGL sync readback")
    run = modes.add_parser("run", help="capture all maps in an existing compiled fixture")
    run.add_argument("fixture", type=Path)
    run.add_argument("--profile", type=Path, required=True)
    run.add_argument("--run-id", required=True)
    run.add_argument("--presentmon", type=Path, default=PRESENTMON)
    tracking = run.add_mutually_exclusive_group()
    tracking.add_argument("--present-only", action="store_true", help="disable GPU, input and display tracking")
    tracking.add_argument("--display-only", action="store_true", help="keep display tracking; disable GPU and input")
    run.add_argument("--runtime", type=Path, default=ROOT / "builddir")
    run.add_argument("--q4", type=Path, default=Path("D:/games/steam/steamapps/common/Quake 4"))
    run.add_argument("--startup-timeout", type=int, default=120)
    args = parser.parse_args()
    try:
        require(5 <= args.seconds <= 60, "Capture duration must be 5–60 seconds")
        if args.mode == "read-capture":
            require(args.pid > 0, "Expected a positive client PID")
            print(json.dumps(summarize_capture(args.csv, args.log, args.pid, args.seconds, args.engine_log), indent=2))
        else:
            require(re.fullmatch(r"[a-z0-9_]{1,32}", args.run_id) and 10 <= args.startup_timeout <= 600,
                    "Invalid run ID or startup timeout")
            run_capture(args)
    except (OSError, subprocess.SubprocessError, KeyError, TypeError, ValueError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
