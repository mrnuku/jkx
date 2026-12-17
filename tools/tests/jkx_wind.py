"""Matched Vulkan vegetation runs. Use baseline before staging wind, then paired."""
import argparse
from collections import Counter
import csv
from pathlib import Path
import re
import statistics
import struct
import sys
import time

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import RUNTIME, PROFILE, ROOT, native_run

VIEWS = {"peek": "1296.7 -3747.4 905.6 38.2 162.6 0",
         "forest": "966 -3730 485 -8 167 0",
         "grass": "680 -2750 157 12 150 0"}


def inventory():
    game = RUNTIME / "jkx"
    profiles = (game / "models/vegetation.wind").read_text().splitlines()
    counts = {}
    for row in profiles:
        model, kind = re.fullmatch(r'"(models/[^"]+\.lwo)" (tree|fern|grass)', row).groups()
        assert model not in counts and not re.search("rock|trunk|fallen", model)
        data = (game / model).read_bytes()
        assert data[:4] == b"FORM" and data[8:12] == b"LWO2"
        points = 0
        offset = 12
        while offset < len(data):
            name, size = struct.unpack_from(">4sI", data, offset)
            if name == b"PNTS":
                assert size % 12 == 0
                points += size // 12
            offset += 8 + size + size % 2
        assert points > 0 and offset == len(data)
        counts[model] = (kind, points)
    assert len(counts) == 13
    for scene, expected in (("yavin1", 136), ("yavin1b", 221)):
        text = (game / f"maps/jk3/{scene}.map").read_text()
        instances = Counter()
        vertices = 0
        for block in text.split("\n{\n"):
            fields = dict(re.findall(r'^"([^"]+)" "([^"]*)"', block, re.M))
            model = fields.get("model")
            if model in counts:
                assert fields["classname"] == "func_static" and "bind" not in fields
                kind, points = counts[model]
                instances[kind] += 1
                vertices += points
        assert instances.total() == expected, instances
        print(scene, instances, vertices, "source points across placements")


def summary(label):
    logs = PROFILE / "jkx/logs"
    text = (logs / f"{label}.log").read_text(errors="replace")
    assert '"g_stopTime" is:"0"' in text and "remaining_npcs=0" in text
    if "paired" in label:
        assert "windSelfTest passed" in text
    for setting in ("r_useShadowMap", "r_shadowMapCSM"):
        assert f'"{setting}" is:"1"' in text, setting
    assert "Vulkan shadow cache:" in text
    results = {}
    for view in VIEWS:
        for state in (["base"] if "baseline" in label else ["off", "on"]):
            durations = []
            for rep in range(5):
                with (logs / f"{label}-{view}-{state}-{rep}.csv").open() as stream:
                    rows = list(csv.DictReader(stream))
                assert len(rows) == 256 and all(int(row["cpuUs"]) > 0 for row in rows)
                durations.extend(int(row["cpuUs"]) / 1000 for row in rows)
            stats = text.split(f"START_{view}_{state} ", 1)[1].split("END_STATS", 1)[0]
            gpu = [float(t) for t in re.findall(r"gpuQuery=([\d.]+)/[1-9]", stats)]
            shadow = [float(t) for t in re.findall(r"cpuMs=[\d.]+/([\d.]+) prepare/render", stats)]
            samples = re.findall(r"wind frame=\d+ models=(\d+) vertices=(\d+) vertexBytes=(\d+) cpuUs=(\d+)", stats)
            if state == "on":
                assert samples, "No animated vegetation"
            work = [sum(map(int, col)) / stats.count("wind frame=") for col in zip(*samples)] or [0] * 4
            pct = statistics.quantiles(durations, n=100, method="inclusive")
            median = statistics.median(durations)
            results[view, state] = median
            print(view, state, *(round(x, 3) for x in (1000 / statistics.mean(durations), median, pct[94], pct[98],
                                                       statistics.median(shadow), statistics.median(gpu), *work)))
    return results


def run(q4, mode):
    label = f"wind-{mode}-{int(time.time())}"
    print(label, flush=True)
    commands = ["developer 1", "com_skipLoadingContinue 1", "com_showFPS 1", "com_showLightCount 1",
                "devmap jk3/yavin1b", "waitMsec 9700", "god", "notarget", "noclip", "pm_thirdPerson 0",
                "jkxPrepareLightSweep", "g_stopTime 0", "g_stopTime", "com_maxfps 0", "r_renderApi", "r_useShadowMap", "r_shadowMapCSM",
                "r_rendererMetrics 1", "r_rendererGpuTimers 1"]
    views = VIEWS.copy()
    if mode in ("motion", "shadows"):
        commands += ["ui_showGun 0", "g_showHud 0", "r_rendererMetrics 0", "r_rendererGpuTimers 0",
                     "openq4_testInput 32 impulse 2", "waitMsec 900"]
        views["canopy"] = "966 -3730 840 -25 155 0"
        views["shade"] = "940 -3730 595 50 176 0"
    for view, pose in views.items():
        commands += [f"setviewpos {pose}", "waitMsec 1800", "viewpos", "r_viewLightCount"]
        if mode == "shadows":
            commands += ["g_stopTime 1", "wait 15"]
            for shadows in (1, 0):
                for wind in (0, 1):
                    commands += [f"r_shadows {shadows}", f"r_wind {wind}", "wait 20",
                                 f'screenshot "screenshots/{label}-{view}-{shadows}{wind}.png"', "wait 5"]
            commands += ["r_shadows 1", "g_stopTime 0"]
            continue
        if mode == "motion":
            commands += ["g_stopTime 1", "wait 10"]
            for state in ("off", "on"):
                commands += [f"r_wind {int(state == 'on')}", "wait 10",
                             f'screenshot "screenshots/{label}-{view}-{state}.png"', "wait 5"]
            commands += ["g_stopTime 0"]
            for seq in range(24):
                commands += ["waitMsec 80", f'screenshot "screenshots/{label}-{view}-{seq:02}.png"']
            continue
        for rep in range(1 if mode in ("sample", "reference") else 5):
            for state in (["base"] if mode in ("baseline", "reference") else (["off", "on"] if rep % 2 == 0 else ["on", "off"])):
                key = f"{label}-{view}-{state}-{rep}"
                if state != "base":
                    commands += [f"r_wind {int(state == 'on')}"]
                commands += ["wait 320", f'rendererBenchmarkCapture "logs/{key}.csv"']
                if rep == 0:
                    commands += [f'screenshot "screenshots/{key}.png"', "wait 5"]
                    commands += [f"echo START_{view}_{state}", "r_shadowMapReportInterval 1",
                                 "r_shadowMapGpuTimerQueries 1", "r_shadowMapReport 1"]
                    for _ in range(16):
                        commands += ["wait 1"]
                        if state == "on":
                            commands += ["windReport"]
                    commands += ["r_shadowMapReport 0", "wait 5", "echo END_STATS"]
    if mode in ("paired", "sample"):
        commands += ["windSelfTest", "r_windStrength 0", "wait 20", "windReport", "r_windStrength 1",
                     "wait 20", "g_stopTime 1", "wait 24", "windReport", "g_stopTime 0"]
    if mode == "reload":
        commands = ["developer 1", "com_skipLoadingContinue 1", "com_showFPS 1", "com_showLightCount 1",
                    "r_wind 1", "r_checkBounds 1"]
        for scene in ("yavin1", "yavin1b", "yavin1"):
            commands += [f"devmap jk3/{scene}", "waitMsec 3200", "testMission player1", f"echo WIND_MAP_{scene}"]
            commands += ["wait 2", "windReport"] * 8
    cfg = PROFILE / "jkx/configs" / (label + ".cfg")
    cfg.write_text("\n".join(commands + ["quit", ""]))
    args = ["+set", "s_noSound", "1", "+set", "r_shadowMapCSM", "1", "+set", "r_shadows", "1",
            "+set", "r_useShadowMap", "1", "+set", "r_multiSamples", "8", "+set", "r_postAA", "1",
            "+set", "r_swapInterval", "0", "+exec", "configs/" + cfg.name]
    log = native_run(RUNTIME / "openQ4-client_x64.exe", RUNTIME, q4, PROFILE, ROOT / ".tmp/jkx/runtime-cache",
                     label, args, 480, visible=True, render_api="vulkan")
    if mode == "reload":
        sections = log.split("WIND_MAP_")[1:]
        assert len(sections) >= 3 and all(" vertices=" in section for section in sections[:3])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("q4", type=Path)
    parser.add_argument("mode", choices=["baseline", "paired", "sample", "report", "motion", "inventory", "reload", "shadows"])
    parser.add_argument("--logs", nargs=2, metavar=("BASELINE", "PAIRED"))
    args = parser.parse_args()
    if args.mode == "inventory":
        inventory()
    elif args.mode == "report":
        if not args.logs:
            parser.error("report needs --logs with two run labels")
        print("view state fps medianMs p95Ms p99Ms shadowCpuMs shadowGpuMs models vertices vertexBytes cpuUs")
        before, after = map(summary, args.logs)
        for view in VIEWS:
            print(view, "median change vs baseline and disabled",
                  *(f"{after[view, 'on'] / reference - 1:+.1%}"
                    for reference in (before[view, "base"], after[view, "off"])))
    else:
        run(args.q4, args.mode)
