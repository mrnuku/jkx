"""Time native JKX scene export from extracted BSPs without publishing or baking maps."""
import argparse
import hashlib
from datetime import datetime, timezone
import json
import os
from pathlib import Path
import re
import shutil
from statistics import median
import tempfile
from time import perf_counter
from zipfile import ZipFile

from jkx_sources import retail_archives
from convert_kejim_campaign import (GROUPED_GRID_LIGHTING, ROOT, native_run, require_file,
                                    resolved_root, scene_arguments, selected_game_module, sha256_file)

TITLES = {"kejim_post": "jk2", "yavin1": "jk3", "yavin1b": "jk3"}
RUNTIME = ROOT / ".install"
CLIENT = RUNTIME / ("jkx.exe" if os.name == "nt" else "openQ4-client_x64")
SCRATCH = ROOT / ".tmp/jkx/test-profiles/converter-export"
# Staged dependencies checked by the JK2 player and campaign entity exporters.
# Copy into scratch before timing, without mounting the existing scene.
KEJIM_INPUTS = """
def/arsenal_pickups.def def/bacta.def def/base_security.def def/bryar_view.def def/cargo.def
def/cinematic2_actors.def def/cinematic_actors.def def/default_imperial.def def/e11_effects.def
def/e11_player.def def/e11_view.def def/floor_stations.def def/gonk_model.def def/interrogator_model.def
def/jan_armed.def def/jan_booth.def def/jan_crouch.def def/jan_lift.def def/kyle_presentation.def
def/light_amp_goggles.def def/player_bryar.def def/post_booth.def def/probe_model.def def/rack_items.def
def/security_cameras.def def/sentry_model.def def/shield_pickups.def def/shuttle_guards.def
effects/jk2/bryar_altflash.fx effects/jk2/bryar_flash.fx effects/jk2/bryar_impact.fx
effects/jk2/post_fuel_jet.fx effects/jk2/post_fuel_jet_large.fx effects/jk2/post_fuel_smoke.fx
effects/jk2/post_generator_trail.fx effects/jk2/post_hall_huge.fx effects/jk2/post_hall_ion.fx
effects/jk2/post_hall_small.fx effects/jk2/post_hall_steam.fx effects/jk2/post_hall_trail.fx
effects/jk2/thermal_explosion.fx materials/jk2/core_beam.mtr materials/jk2/player_bryar.mtr
materials/jk2/target_beam.mtr models/jk2/base_bridge_crate.lwo models/jk2/base_security_officer.md5mesh
models/jk2/bryar_view.md5mesh models/jk2/bryar_view_fire.md5anim models/jk2/bryar_view_idle.md5anim
models/jk2/bryar_view_putaway.md5anim models/jk2/bryar_view_raise.md5anim models/jk2/bryar_world.md5mesh
models/jk2/items/battery.lwo models/jk2/cinematic2_imperial.md5mesh models/jk2/cinematic2_kyle.md5mesh
models/jk2/cinematic_jan.md5mesh models/jk2/cinematic_kyle.md5mesh models/jk2/weapons2/blaster_r/blaster_w.lwo
models/jk2/items/a_pwr_converter.lwo models/jk2/items/a_shield_converter.lwo models/jk2/jan.md5mesh
models/jk2/jan_booth_console.md5anim models/jk2/jan_booth_talk1.md5anim models/jk2/jan_booth_talk4.md5anim
models/jk2/jan_both_headnod.md5anim models/jk2/jan_crouch_idle.md5anim models/jk2/jan_crouch_walk.md5anim
models/jk2/jan_crouch_walk_backwards.md5anim models/jk2/jan_idle.md5anim models/jk2/jan_run.md5anim
models/jk2/jan_walk.md5anim models/jk2/post_generator.lwo models/jk2/post_generator_wreck.lwo
models/jk2/post_radar_dish.lwo models/jk2/items/energy_cell.lwo models/jk2/security_camera_base.lwo
models/jk2/security_camera_head.lwo models/jk2/sentry.md5mesh models/jk2/stormtrooper.md5mesh
models/jk2/stormtrooper_crouch_idle.md5anim models/jk2/stormtrooper_crouch_walk.md5anim
models/jk2/stormtrooper_ranged_attack.md5anim sound/floor_stations.sndshd sound/gonk.sndshd
sound/jk2/weapons/bryar/alt_fire.wav sound/jk2/weapons/bryar/altcharge.wav sound/jk2/weapons/bryar/fire.wav
sound/player_bryar.sndshd sound/security_cameras.sndshd textures/jk2/bryar_blob.tga
textures/jk2/bryar_front.jpg textures/jk2/bryar_glow.jpg textures/jk2/bryar_icon.tga
textures/jk2/bryar_side.jpg textures/jk2/core_beam.jpg
""".split()


def scene(stem, bsp, base):
    if base is None:
        title = TITLES[stem]
        return ["+jkxQ3Convert", "--title", title, "--namespace", title, "scene", str(bsp), "0", stem]
    if TITLES[stem] == "jk2":
        return scene_arguments(base, "post", bsp, GROUPED_GRID_LIGHTING, link_base=False)
    return ["+jkxQ3Convert", "--title", "jk3", "--namespace", "jk3", "scene", str(bsp),
            "0", stem, str(base), "trim-lights", "8", "64", "surface-lights", "group-points", "brush-world"]


def measure(log, stem):
    marks = re.findall(r"^\[(-?\d+)\]JKX_BSP_(BEGIN|END)\b", log, re.M)
    if [name for _, name in marks] != ["BEGIN", "END"]:
        raise ValueError(f"Missing or duplicate benchmark markers for {stem}: {marks}")
    elapsed = int(marks[1][0]) - int(marks[0][0])
    section = log.split("]JKX_BSP_BEGIN", 1)[1].split("]JKX_BSP_END", 1)[0]
    if "omits incomplete first walkway" in section:
        raise ValueError(f"Incomplete {stem} scene, check the staged dependencies")
    path = f"maps/{TITLES[stem]}/{stem}.map"
    receipts = re.findall(r"jkxQ3Convert: wrote " + re.escape(path) + r" \((\d+) brushes:", section)
    if elapsed <= 0 or len(receipts) != 1 or not int(receipts[0]):
        raise ValueError(f"Invalid export receipt for {stem}")
    return elapsed, int(receipts[0])


def archive_command(stem, base, packed):
    title = TITLES[stem]
    if packed:
        return ["+jkxQ3Convert", "--title", title, "pack-scene", f"{title}/{stem}", str(base)]
    return scene(stem, f"@{title}/{stem}", base)


def packed_outputs(game, stem, extensions):
    title = TITLES[stem]
    pack = game / "products" / f"maps_{title}_{stem}.pk4"
    for path in game.rglob("*"):
        key = path.relative_to(game)
        if key.parts[0] in {"_oq4", "cache", "configs", "generated", "logs", "products"}:
            continue
        if path.parent == game and (path.name == "config.spec" or path.suffix == ".cfg"):
            continue
        if path.is_file() and not (title == "jk2" and key.as_posix() in KEJIM_INPUTS):
            raise ValueError(f"Unexpected loose output {key}")
    files = {}
    with ZipFile(pack) as archive:
        names = archive.namelist()
        if len(set(name.casefold() for name in names)) != len(names) or archive.testzip() is not None:
            raise ValueError(f"Duplicate or corrupt member in {pack}")
        for ext in extensions:
            member = archive.getinfo(f"maps/{title}/{stem}.{ext}")
            with archive.open(member) as stream:
                files[ext] = dict(bytes=member.file_size, sha256=hashlib.file_digest(stream, "sha256").hexdigest())
    return files, dict(bytes=pack.stat().st_size, sha256=sha256_file(pack), members=len(names))


def sample(stem, bsp, base, q4, output, label, from_pk3=False, packed=False):
    args = archive_command(stem, base, packed) if from_pk3 else scene(stem, bsp, base)
    with tempfile.TemporaryDirectory(prefix="bsp-", dir=SCRATCH) as tmp:
        profile = Path(tmp)
        cache = profile / "cache"
        cache.mkdir()
        if base is not None and TITLES[stem] == "jk2":
            for name in KEJIM_INPUTS:
                target = profile / "jkx" / name
                target.parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(RUNTIME / "jkx" / name, target)
        # Match installer isolation. Mounted developer outputs otherwise make
        # the converter reject its own destination as already published.
        config = profile / "jkx/configs/bsp_timer.cfg"
        config.parent.mkdir(parents=True)
        config.write_text("set logFile 1\nset com_timestampPrints 2\necho JKX_BSP_BEGIN\n", encoding="ascii")
        command = ["+set", "jkx_worker", "1", "+exec", "configs/bsp_timer.cfg",
                   *args, "+echo", "JKX_BSP_END"]
        start = perf_counter()
        try:
            text = native_run(CLIENT, RUNTIME, q4, profile, cache, label, command, 1800, render_api="vulkan")
        finally:
            wall = perf_counter() - start
            for source in (profile / "jkx/logs" / f"{label}.log", profile / f"{label}-process.log"):
                if source.is_file():
                    (output / source.name).write_bytes(source.read_bytes())
        log = (output / f"{label}.log").read_text(encoding="utf8", errors="replace")
        if re.search(r"extra commands were ignored|(?:FATAL )?ERROR:", text, re.I):
            raise RuntimeError(f"Check conversion diagnostics in {output}")
        if from_pk3:
            receipt = f"jkxQ3Convert: scene input maps/{stem}.bsp {bsp.stat().st_size} {sha256_file(bsp)}"
            if log.count(receipt) != (2 if packed and stem == "yavin1b" else 1):
                raise ValueError(f"{stem} PK3 source differs from the reference BSP, see {output}")
        warnings = re.findall(r"WARNING: .*?jkxQ3Convert: (.*)", log, re.I)
        if warnings:
            print(f"{label} conversion warnings: {len(warnings)} (see {label}.log)", flush=True)
        elapsed, brushes = measure(log, stem)
        files = {}
        extensions = ("map", "entities.json", "script") if base else ("map", "entities.json")
        extra = {}
        if packed:
            files, extra["pack"] = packed_outputs(profile / "jkx", stem, extensions)
        else:
            for ext in extensions:
                path = profile / "jkx/maps" / TITLES[stem] / f"{stem}.{ext}"
                require_file(path)
                files[ext] = dict(bytes=path.stat().st_size, sha256=sha256_file(path))
        return dict(label=label, scene_ms=elapsed, wall_ms=round(wall * 1000), brushes=brushes,
                    module=sha256_file(selected_game_module(text, RUNTIME)), outputs=files, warnings=warnings, **extra)


def comparison_bases(report, paths):
    """Require one compatible baseline per selected map before starting any worker."""
    bases = {}
    for path in paths:
        prior = json.loads(path.read_text(encoding="utf-8"))
        for stem in report["maps"].keys() & prior["maps"].keys():
            if stem in bases:
                raise ValueError(f"Multiple baselines for {stem}")
            title = TITLES[stem]
            row = prior["maps"][stem]
            current = report["maps"][stem]
            # The first Q0 Yavin campaign report predates the mode field.
            mode = prior.get("mode")
            if "mode" not in prior and prior["archives"].get(title) and "brush-world" in row["command"]:
                mode = "campaign-scene"
            if mode != report["mode"]:
                raise ValueError(f"{path}: {stem} mode mismatch")
            for key in ("source", "bytes", "command"):
                if row.get(key) != current[key]:
                    raise ValueError(f"{path}: {stem} {key} mismatch")
            if prior["archives"].get(title) != report["archives"].get(title):
                raise ValueError(f"{path}: {stem} archives mismatch")
            if stem == "kejim_post" and prior.get("kejim_inputs") != report.get("kejim_inputs"):
                raise ValueError(f"{path}: {stem} staged dependencies mismatch")
            samples = row["samples"]
            if not samples or row.get("stable") is False or any(
                    s[key] != samples[0][key] for s in samples[1:] for key in ("module", "outputs", "brushes")):
                raise ValueError(f"{path}: {stem} missing or unstable baseline samples")
            bases[stem] = dict(path=str(path.resolve()), client=prior["client"], module=samples[0]["module"],
                               outputs=samples[0]["outputs"], brushes=samples[0]["brushes"],
                               median_ms=median(s["scene_ms"] for s in samples),
                               median_wall_ms=median(s["wall_ms"] for s in samples))
    missing = report["maps"].keys() - bases.keys()
    if missing:
        raise ValueError(f"Missing baselines for {', '.join(sorted(missing))}")
    return bases


def compare(row, baseline):
    latest = row["samples"][-1]
    changed = [key for key in ("outputs", "brushes") if latest[key] != baseline[key]]
    return dict(baseline=baseline, changed=changed,
                delta_ms=row["median_ms"] - baseline["median_ms"],
                delta_wall_ms=row["median_wall_ms"] - baseline["median_wall_ms"])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--outcast", type=Path, help="Outcast GameData/base")
    parser.add_argument("--academy", type=Path, help="Academy GameData/base")
    parser.add_argument("--bsp-dir", type=Path, default=ROOT / ".tmp/jkx")
    parser.add_argument("--bsp-only", action="store_true", help="Export the BSP without retail scene dependencies")
    parser.add_argument("--packed", action="store_true", help="Export from PK3 and verify native scene PK4s")
    parser.add_argument("--from-pk3", action="store_true",
                        help="Read scenes directly from indexed retail archives and check against reference BSPs")
    parser.add_argument("--map", choices=TITLES, action="append", dest="maps")
    parser.add_argument("--runs", type=int, default=3)
    parser.add_argument("--compare", type=Path, nargs="+", action="extend", metavar="RESULTS",
                        help="Check outputs and compare timings against one or more previous results.json files")
    args = parser.parse_args()
    args.from_pk3 |= args.packed
    if args.from_pk3 and args.bsp_only:
        parser.error("--from-pk3 requires the retail scene dependencies")
    bases = {"jk2": args.outcast, "jk3": args.academy}
    maps = args.maps or [stem for stem in TITLES if args.bsp_only or bases[TITLES[stem]]]
    if not maps or args.runs < 1 or len(set(maps)) != len(maps):
        parser.error("Select a title, distinct maps and a positive run count")
    q4 = args.q4.resolve(strict=True)
    resolved_root(SCRATCH)
    report = dict(client=sha256_file(CLIENT), maps={}, archives={},
                  mode="bsp-only" if args.bsp_only else "campaign-scene")
    for stem in maps:
        title = TITLES[stem]
        if not args.bsp_only and not bases[title]:
            parser.error(f"Missing retail base for {stem}")
        base = None if args.bsp_only else bases[title].resolve(strict=True)
        if base and title not in report["archives"]:
            report["archives"][title] = {p.name: sha256_file(p) for p in retail_archives(base, title)}
        if base and title == "jk2":
            report["kejim_inputs"] = {name: sha256_file(RUNTIME / "jkx" / name) for name in KEJIM_INPUTS}
        bsp = (args.bsp_dir / f"{stem}.bsp").resolve(strict=True)
        require_file(bsp)
        report["maps"][stem] = dict(source=sha256_file(bsp), bytes=bsp.stat().st_size,
                                     command=scene(stem, bsp, base), samples=[])
        if args.from_pk3:
            report["maps"][stem]["archive_command"] = archive_command(stem, base, args.packed)
    try:
        baselines = comparison_bases(report, args.compare) if args.compare else {}
    except (OSError, KeyError, TypeError, ValueError) as error:
        parser.error(f"Cannot compare benchmark: {error}")
    output = ROOT / ".tmp/jkx/bsp-benchmark" / datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S.%fZ")
    output.mkdir(parents=True)
    print(output, flush=True)
    for n in range(args.runs):
        for stem in maps:
            row = report["maps"][stem]
            base = None if args.bsp_only else bases[TITLES[stem]].resolve()
            result = sample(stem, (args.bsp_dir / f"{stem}.bsp").resolve(), base,
                            q4, output, f"{stem}-{n+1}", args.from_pk3, args.packed)
            samples = row["samples"]
            samples.append(result)
            row["median_ms"] = median(s["scene_ms"] for s in samples)
            row["median_wall_ms"] = median(s["wall_ms"] for s in samples)
            keys = ("module", "outputs", "brushes", "pack") if args.packed else ("module", "outputs", "brushes")
            row["stable"] = (all(result[k] == samples[0][k] for k in keys)
                             if len(samples) > 1 else None)
            if baselines:
                row["comparison"] = compare(row, baselines[stem])
            (output / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf8")
            print(result["label"], result["scene_ms"], "ms, median", row["median_ms"], flush=True)
            if row["stable"] is False:
                raise RuntimeError(f"{stem} output or game module changed between samples")
            if baselines:
                comparison = row["comparison"]
                if comparison["changed"]:
                    raise RuntimeError(f"{stem} differs from baseline: {', '.join(comparison['changed'])}")
                print(f"{stem} median change: {comparison['delta_ms']:+g} ms scene, "
                      f"{comparison['delta_wall_ms']:+g} ms wall", flush=True)


if __name__ == "__main__":
    main()
