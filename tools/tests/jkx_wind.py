# Copyright (C) 2026 JKX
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
    roots = {}
    for row in profiles:
        if ' treePart ' in row:
            name, values = row.split(' treePart ')
            offset = tuple(map(float, values.strip('() ').split()))
            assert len(offset) == 4 and offset[3] > 0
            roots[name.strip('"')] = offset
            row = name + " tree"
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
    assert len(counts) == 37 and len(roots) == 18
    assert {name for name in counts if '/compiled/' in name} == {
        f'models/jk3/compiled/surface_yavin1b_{i}.lwo' for i in [43, 44, 77, 78, 79, *range(110, 128)]}
    pivots = []
    for scene, expected in (("yavin1", 139), ("yavin1b", 247)):
        text = (game / f"maps/jk3/{scene}.map").read_text()
        instances = Counter()
        vertices = 0
        for block in text.split("\n{\n"):
            fields = dict(re.findall(r'^"([^"]+)" "([^"]*)"', block, re.M))
            model = fields.get("model")
            if model in counts:
                assert fields["classname"] == "func_static" and "bind" not in fields
                if model in roots:
                    origin = tuple(map(float, fields["origin"].split()))
                    pivots.append(tuple(x + y for x, y in zip(origin, roots[model])) + (roots[model][3],))
                kind, points = counts[model]
                instances[kind] += 1
                vertices += points
        assert instances.total() == expected, instances
        print(scene, instances, vertices, "source points across placements")
    assert len(pivots) == 18 and all(max(axis) - min(axis) < .002 for axis in zip(*pivots))


SPRITES = {"none": (0, 2), "retail": (1, 1), "on": (1, 2), "far": (1, 3), "unshadowed": (1, 2)}


def sprite_inventory():
    for scene, expected in (("yavin1", (1133, 271)), ("yavin1b", (1872, 0))):
        root = RUNTIME / "jkx"
        cells = (root / f"maps/jk3/{scene}.foliage").read_text().splitlines()
        assert len(set(cells)) == len(cells)
        grass = vines = 0
        for cell in cells:
            header, *cards = (root / cell.strip('"')).read_text().splitlines()
            material, start, end, wind, idle = header.split()
            assert (root / (material.strip('"') + ".tga")).is_file()
            assert 0 < float(start) < float(end) and 0 < float(wind) <= 1
            assert 0 < len(cards) <= 8000
            for card in cards:
                x, y, z, width, height, angle, fade, *rgb = map(float, card.split())
                assert 0 <= fade <= 1 and width and len(rgb) == 3 and all(0 <= c <= 255 for c in rgb)
                assert (height < 0) == ("hangvine" in material)
                grass += height > 0
                vines += height < 0
        assert (grass, vines) == expected
        print(scene, len(cells), "cells", grass, "grass", vines, "vines")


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
    for view in [*VIEWS, *(["bank"] if "START_bank_" in text else [])]:
        for state in (["base"] if "baseline" in label else list(SPRITES) if "sprites" in label else ["off", "on"]):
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
            cards = list(map(int, re.findall(r"foliage cards=(\d+)", stats)))
            work.append(sum(cards) / max(1, stats.count("wind frame=")))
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
    if mode == "sprites":
        views["bank"] = "2420 -2770 324 14 190 0"
    if mode in ("preview", "shade", "pieces"):
        views = {"meadow": "1800 -2900 362 17 45 0", "ground": "-770 -2250 215 18 215 0",
                 "bank": "2420 -2770 324 14 190 0", "slope": "0 -2960 345 25 270 0"}
        commands += ["openq4_testInput 32 impulse 2", "waitMsec 900", "g_showHud 0", "ui_showGun 0", "windSelfTest", "r_checkBounds 1"]
    if mode == "preview":
        views["shuttle"] = "294.7 -4843.4 479.2 18.4 25 0"
    if mode == "pieces":
        views = {"waterfall": "966 -3730 485 -8 167 0", "plant": "940 -3730 595 50 176 0",
                 "fern": "-730 -590 500 17 90 0", "tree": "-200 -4220 707 -5 -90 0",
                 "ground": "-770 -2250 215 18 215 0"}
    if mode == "vines":
        commands[4:6] = ["g_stopTime 1", "devmap jk3/yavin1", "wait 15"]
        commands.remove("g_stopTime 0")
        views = {"vines": "2250 285 451 -6 15 0", "ceiling": "2390 235 390 -25 130 0"}
        commands += ["testMission player1", "g_showHud 0", "ui_showGun 0"]
    if mode in ("motion", "shadows"):
        commands += ["ui_showGun 0", "g_showHud 0", "r_rendererMetrics 0", "r_rendererGpuTimers 0",
                     "openq4_testInput 32 impulse 2", "waitMsec 900"]
        views["canopy"] = "966 -3730 840 -25 155 0"
        views["shade"] = "940 -3730 595 50 176 0"
    if mode == "stress":
        views.clear()
    for view, pose in views.items():
        commands += [f"setviewpos {pose}", "waitMsec 1800", "viewpos", "r_viewLightCount"]
        if mode == "shade":
            commands += ["g_stopTime 1", "wait 20", "r_shadowMapReportInterval 1", "r_shadowMapReport 2"]
            for shadows, sprites in ((1, 0), (1, 1), (0, 1), (0, 0)):
                commands += [f"echo SHADE_{view}_{shadows}{sprites}", f"r_surfaceSprites {sprites}", f"r_surfaceSpriteShadows {shadows}", "wait 20",
                             f'screenshot "screenshots/{label}-{view}-{shadows}{sprites}.png"']
            commands += ["r_shadowMapReport 0", "g_stopTime 0"]
            continue
        if mode in ("preview", "vines", "pieces"):
            for value in (0, 1):
                commands += [f"r_surfaceSprites {value}", "wait 24", "windReport cells",
                             f'screenshot "screenshots/{label}-{view}-{value}.png"']
            for seq in range(12):
                commands += ["waitMsec 90", "windReport cells", f'screenshot "screenshots/{label}-{view}-m{seq:02}.png"']
            continue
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
            states = ["base"] if mode == "baseline" else ["off", "on"]
            if mode == "sprites":
                states = list(SPRITES)
            for state in (states if rep % 2 == 0 else states[::-1]):
                key = f"{label}-{view}-{state}-{rep}"
                if mode == "sprites":
                    enabled, distance = SPRITES[state]
                    commands += [f"r_surfaceSprites {enabled}", f"r_surfaceSpriteDistance {distance}",
                                 f"r_surfaceSpriteShadows {int(state != 'unshadowed')}"]
                elif state != "base":
                    commands += [f"r_wind {int(state == 'on')}"]
                commands += ["wait 320", f'rendererBenchmarkCapture "logs/{key}.csv"']
                if rep == 0:
                    commands += [f'screenshot "screenshots/{key}.png"', "wait 5"]
                    commands += [f"echo START_{view}_{state}", "r_shadowMapReportInterval 1",
                                 "r_shadowMapGpuTimerQueries 1", "r_shadowMapReport 1"]
                    for _ in range(16):
                        commands += ["wait 1"]
                        if state == "on" or mode == "sprites":
                            commands += ["windReport"]
                    commands += ["r_shadowMapReport 0", "wait 5", "echo END_STATS"]
    if mode in ("paired", "sample"):
        commands += ["windSelfTest", "r_windStrength 0", "wait 20", "windReport", "r_windStrength 1",
                     "wait 20", "g_stopTime 1", "wait 24", "windReport", "g_stopTime 0"]
    if mode == "stress":
        commands += ["setviewpos 2420 -2770 324 14 190 0", "wait 200"]
        for index in range(8):
            x = 1700 + 100 * (index % 4)
            y = -2880 + 110 * (index // 4)
            commands.append(f'spawn academy_reborn title jk3 name guest{index} team {index % 2} '
                            f'health 2000 origin "{x} {y} 270" neverDormant 1')
        for rep in range(5):
            for value in (rep % 2, 1 - rep % 2):
                commands += [f"r_windInteraction {value}", "wait 320",
                             f'rendererBenchmarkCapture "logs/{label}-{value}-{rep}.csv"', "windReport"]
        commands += ["r_windInteraction 1", "r_windTrace 1", "waitMsec 500", "r_windTrace 0"]
    if mode == "interact":
        commands = commands[:commands.index("noclip")] + [
            "jkxPrepareLightSweep", "g_stopTime 0", "give all", "r_windTrace 1",
            "testWeaponScope weapon_saber", "pm_thirdPerson 1",
            "setviewpos 2420 -2770 324 14 190 0", "waitMsec 1600"]
        fixture = PROFILE / "jkx/configs" / (label.replace("-", "_") + ".script")
        fixture.write_text('void windRanks() { $player1.setKey("forcePower", "100"); '
                           '$player1.setKey("force_push_level","3"); $player1.setKey("force_pull_level","3"); }\n'
                           "void windVehicle() { $player1.enterVehicle($ride); }\n")
        commands += ["testMission call windRanks configs/" + fixture.name, "waitMsec 200"]
        for impulse in (54, 55):
            commands += [f"echo cast_{impulse}", f"openq4_testInput 50 impulse {impulse}",
                         "waitMsec 100", "windReport", "waitMsec 1700"]
        for config in ("single_2", "single_2 single_3", "dual_1"):
            commands += ["echo style_" + config, "saber " + config, "waitMsec 900",
                         "openq4_testInput 1050 attack", "waitMsec 400", "windReport", "waitMsec 1300"]
        commands += ["openq4_testInput 700 forward 127 run", "waitMsec 1300", "echo rocket",
                     "setviewpos 2420 -2770 324 55 190 0", "testWeaponScope weapon_rocket", "waitMsec 1600",
                     "openq4_testInput 220 attack", "waitMsec 1300", "echo agents",
                     'spawn academy_reborn title jk3 name guest team 1 origin "2010 -2840 250" neverDormant 1',
                     'spawn luke title jk2 name ally team 0 origin "2220 -2840 250" neverDormant 1',
                     "waitMsec 4500", "remove guest", "remove ally", "echo vehicle",
                     'spawn jk3_vehicle_swoop name ride angle 180 origin "2200 -2830 260" trace_vehicle 1 neverDormant 1 focusLength_enter 80',
                     "waitMsec 600", "setviewpos 2252 -2830 305 32 180 0", "waitMsec 400",
                     "testMission call windVehicle", "waitMsec 1100", "openq4_testInput 1300 forward 127 run",
                     "waitMsec 2000",
                     "windReport", "windSelfTest", "r_windTrace 0"]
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
    log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4, PROFILE, ROOT / ".tmp/jkx/runtime-cache",
                     label, args, 480, visible=True, render_api="vulkan", cinematics=mode == "vines")
    if mode in ("pieces", "sprites", "preview", "vines", "shade", "interact"):
        assert '"r_renderApi" is:"vulkan"' in log or mode == "interact"
        assert "Surface sprites: " + ("47" if mode == "vines" else "69") + " cells" in log
    if mode == "pieces":
        assert "windSelfTest passed" in log and "Invalid wind root" not in log
        assert "Invalid vegetation profile" not in log
    if mode in ("preview", "vines", "pieces"):
        states = re.findall(r"wind cell state displaced=(\d+) tinted=(\d+)", log)
        assert states and all(state == ("0", "0") for state in states), states
    if mode == "preview":
        counts = re.findall(r"wind cells=69 active=\d+ drawn=(\d+) .*enabled=1", log)
        assert len(counts) >= 4 and all(int(n) for n in counts), counts
    if mode == "shade":
        for view in views:
            active = log.split(f"SHADE_{view}_11 ")[1].split(f"SHADE_{view}_01 ")[0]
            assert "SM pass light" in active and "csm=1" in active and "fresh=0/0" not in active, view
    if mode == "stress":
        assert "wind impulse" in log
        for value in (0, 1):
            times = []
            for rep in range(5):
                with (PROFILE / f"jkx/logs/{label}-{value}-{rep}.csv").open() as stream:
                    times.extend(int(row["cpuUs"]) / 1000 for row in csv.DictReader(stream))
            assert len(times) == 1280
            print(value, statistics.median(times), statistics.quantiles(times, n=100)[94])
    if mode == "interact":
        kinds = Counter(re.findall(r"wind impulse time=\d+ kind=(\d+)", log))
        print(kinds)
        assert "windSelfTest passed" in log
        assert set(kinds) == set("012345")
    if mode == "reload":
        sections = log.split("WIND_MAP_")[1:]
        assert len(sections) >= 3 and all(" vertices=" in section for section in sections[:3])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("q4", type=Path)
    parser.add_argument("mode", choices=["pieces", "stress", "interact", "shade", "sprites", "preview", "vines", "baseline", "paired", "sample", "report", "motion", "inventory", "reload", "shadows"])
    parser.add_argument("--logs", nargs=2, metavar=("BASELINE", "PAIRED"))
    args = parser.parse_args()
    if args.mode == "inventory":
        inventory()
        sprite_inventory()
    elif args.mode == "report":
        if not args.logs:
            parser.error("report needs --logs with two run labels")
        print("view state fps medianMs p95Ms p99Ms shadowCpuMs shadowGpuMs models vertices vertexBytes cpuUs cards")
        before, after = map(summary, args.logs)
        for view in VIEWS:
            print(view, "median change vs baseline and disabled",
                  *(f"{after[view, 'on'] / reference - 1:+.1%}"
                    for reference in (before[view, "base"], after[view, "none" if "sprites" in args.logs[1] else "off"])))
    else:
        run(args.q4, args.mode)
