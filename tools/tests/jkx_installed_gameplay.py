# Copyright (C) 2026 JKX
"""Verify offline SP gameplay and actual map ownership in a retained setup test profile."""

import argparse
from contextlib import contextmanager, nullcontext
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path
import re
import shutil
import tempfile
import time
from zipfile import ZipFile

from jkx_retail_pack import (CLIENT, MAPS, ROOT, RUNTIME, SCRATCH, check_compiled_manifest, compiled_fixture,
                             native_run, prepared_outputs, resolved_root, selected_game_module, sha256_file,
                             staged_catalog, staged_grids, temporary_damage)


# Frequently used surface in the shipped scene, its diffuse image and a model.
# The derived Pit uses its parent's material declarations.
SURFACES = {
    "jk2/pit": ("jk2/pit_m9", "jkx/impgarrison/new5.jpg", "jk2/tavion.md5mesh", "assets_jk23"),
    "jk2/kejim_post": ("jk2/kejim_post_m13", "jkx/impdetention/metal.jpg", "jk2/kejim_post_prop_63.lwo", "maps_jk2"),
    "jk3/yavin1": ("jk3/yavin1_m13", "jk3/imperial/outside_wall_base.jpg", "jk3/map_objects/yavin/tree09_b.lwo", "assets_jk31"),
    "jk3/yavin1b": ("jk3/yavin1b_m23", "jk3/yavin/ground.jpg", "jk3/map_objects/yavin/grass_b.lwo", "assets_jk31"),
}
SURFACES["jk2/pit2"] = SURFACES["jk2/pit"]


def commands(name, label, capture, restore, grid):
    material, image, model, model_pack = SURFACES[name]
    pack = "maps_" + name[:3]
    assets = {f"maps/{name}.{ext}": pack for ext in MAPS[name[:3]][name[4:]]}
    assets.update({f"maps/{name}.{ext}": None for ext in ("proc", "cm", "aas32")})
    if grid:
        assets[f"maps/{name}.lightgridpack"] = None
    assets[f"materials/{material}.mtr"] = pack
    assets[f"textures/{image}"] = f"assets_{image[:3]}0"
    assets[f"models/{model}"] = model_pack
    rows = ["developer 1", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
            "com_showFPS 0", "com_showLightCount 0", "con_notifyTime 0", "com_skipModVideos 1", "g_autoSkipCinematics 0",
            "devmap " + name, "waitMsec 1200", "fs_debug 1"]
    rows.extend(f"touchFile {path}" for path in assets)
    rows.extend(["fs_debug 0", f"printMaterial textures/{material}/material", "aiDumpState", "testMission player1", "listThreads"])
    if name == "jk2/kejim_post":
        rows += ['waitMsec 500', 'testMission skipIf "scripts/cinematics/cinematic1_skip.ibi"'] * 16
        rows += ["waitMsec 1500", "testMission q3_jan_347",
                 """script 'sys.println("Q7_GOALS " + $player1.getFloatKey("obj_KEJIM_POST_OBJ1") + " " + $player1.getFloatKey("obj_KEJIM_POST_OBJ2"))'"""]
    elif name == "jk3/yavin1b":
        rows += ["waitMsec 3000", "testMission q3_combat_actor_spawner_616_actor"]
    elif name.startswith("jk2/pit"):
        rows.append("testMission tavion")
    if capture:
        rows += ["waitMsec 1600", f'screenshot "screenshots/{label}.png" 1280 720', "wait 12"]
    if restore:
        # Console scripts register a transient compilation unit that cannot
        # be reloaded from disk. Exercise the saved player transform instead.
        rows += ["god", "notarget", "wait 10", "echo Q9_BEFORE", "testMission player1",
                 f"saveGame {label}", "wait 55",
                 "setviewpos 312 -1080 440", "wait 3", "echo Q9_MOVED", "testMission player1",
                 f"loadGame {label}", "wait 35",
                 "testMission player1", "testMission tavion"]
    return rows + ["wait 10", "echo Q7_GAMEPLAY_DONE", "quit"], assets


def check_campaign_spawn(log, name):
    # The first sample precedes any weapon selection or save/load round trip.
    # Pit2 deliberately overrides vanilla Pit's starting weapon and ranks.
    if "Ambiguous JKX cinematic skip script" in log or "Missing JKX cinematic skip script" in log:
        raise ValueError(f"Unresolved cinematic skip in {name}")
    expected = {"jk2/pit": (0, 5, 2), "jk2/kejim_post": (0, 4097, 0), "jk3/yavin1b": (2, 4, 0)}
    if name not in expected:
        return
    player = re.search(r"testMissionPlayer: name=player1 .*?weapon=(-?\d+) weapons=(\d+)", log)
    jump = re.search(r"testMissionJump: rank=(\d+)", log)
    if not player or not jump:
        raise ValueError(f"Missing spawn sample in {name}")
    actual = tuple(map(int, (*player.groups(), jump[1])))
    if actual != expected[name]:
        raise ValueError(f"{name} selected weapon, inventory and jump rank: {actual}, expected {expected[name]}")


def check(log, name, assets, setup, generation):
    check_campaign_spawn(log, name)
    if "Q7_GAMEPLAY_DONE" not in log or re.search(
            r"FATAL|ERROR:|JKX_BRUSH_FRAME_INVALID|Couldn't load sound|Couldn't load AAS|Unknown command", log):
        raise ValueError(f"Gameplay errors in {name}")
    origins = {}
    for key, pack in assets.items():
        expected = (setup / "content/jkx" / (pack + ".pk4") if pack
                    else setup / "maps" / generation / "jkx")
        found = re.findall(r"idFileSystem::OpenFileRead: " + re.escape(key) + r" \(found in '([^']+)'\)", log)
        if not found or any(Path(path).resolve() != expected for path in found):
            raise ValueError(f"Unexpected origin for {key}: {found}, expected {expected}")
        origins[key] = str(expected)
    aas = re.search(r"aas32 file=maps/" + re.escape(name) +
                    r"\.aas32 areas=([1-9]\d*) reachabilities=([1-9]\d*).*badFeatureSpans=0", log)
    if not aas or not re.search(r"testMission: name=player1 health=[1-9]", log):
        raise ValueError(f"Missing player or navigation in {name}")
    if f"maps/{name}.script" in assets and not re.search(r"Compiled '[^'\n]*" + name.split("/")[1] + r"\.script'", log):
        raise ValueError(f"Missing compiled script for {name}")
    if name == "jk2/kejim_post" and ("Q7_GOALS 1 1" not in log or "testMission: skipped" not in log
                                    or "testMission: name=q3_jan_347" not in log):
        raise ValueError("Kejim intro failed to hand control to Jan and Kyle")
    if name == "jk3/yavin1b" and "testMission: name=q3_combat_actor_spawner_616_actor" not in log:
        raise ValueError("Missing Rosh")
    if name.startswith("jk2/pit") and "testMission: name=tavion" not in log:
        raise ValueError("Missing Tavion")
    material, image, _, _ = SURFACES[name]
    source = f"materials/{material}.mtr"
    printed = log.partition(f"source: {source}:")[2]
    if not re.search(r"Parsed\.\s+Currently referenced this level\.", printed):
        raise ValueError(f"No live parsed material from {source}")
    with ZipFile(origins[source]) as archive:
        if f'map "textures/{image}"'.encode() not in archive.read(source):
            raise ValueError(f"Missing expected diffuse image in {source}")
    return dict(origins=origins, areas=int(aas[1]), reachabilities=int(aas[2]), material=material)


@contextmanager
def trial_grid(profile, name, directory, grids):
    member = f"maps/{name}.lightgridpack"
    with ZipFile(grids) as archive, archive.open(member) as stream:
        digest = hashlib.file_digest(stream, "sha256").hexdigest()
    with compiled_fixture(profile, directory):
        rows, _ = check_compiled_manifest(directory, name)
        grid = directory / "jkx" / member
        # Strip only local lighting from the trial. Preserve every AAS hull,
        # including those beyond the AAS32 gameplay probe.
        for path in (grid, grid.with_suffix(".lightgrid"), directory / "done--1"):
            path.unlink(missing_ok=True)
        skip = (f'"{member}"'.encode(), f'"maps/{name}.lightgrid"'.encode())
        (directory / "manifest").write_bytes(b"".join(row for row in rows if not row.strip().endswith(skip)))
        stem = grid.with_suffix("")
        hulls = {path.name: sha256_file(path) for path in stem.parent.glob(stem.name + ".aas*")}
        yield digest
        if sha256_file(grid) != digest or (directory / "done--1").exists():
            raise ValueError(f"{name} did not install the packaged lighting")
        if hulls != {path.name: sha256_file(path) for path in stem.parent.glob(stem.name + ".aas*")}:
            raise ValueError(f"{name} lost or altered navigation during lighting refresh")


@contextmanager
def isolated_saves(profile):
    # devmap can also rotate checkpoints. Keep the existing tree out of reach.
    saves = profile / "jkx/savegames"
    if saves.is_symlink() or saves.resolve() != saves:
        raise ValueError(f"Unsafe save directory: {saves}")
    original = profile / f"original-saves-{time.time_ns()}"
    with tempfile.TemporaryDirectory(dir=profile, prefix="trial-saves-") as tmp:
        existing = saves.exists()
        if existing:
            saves.rename(original)
        try:
            saves.mkdir()
            yield saves
        finally:
            if saves.exists():
                saves.rename(Path(tmp) / "trial")
            if existing:
                original.rename(saves)


def check_capture(log, path, reports):
    from PIL import Image, ImageStat
    if f"Wrote screenshots/{path.name}" not in log or "Vulkan:" not in log:
        raise ValueError(f"No Vulkan readback for {path.name}")
    destination = reports / path.name
    shutil.copyfile(path, destination)
    with Image.open(destination) as frame:
        if frame.size != (1280, 720):
            raise ValueError(f"Unexpected frame size: {frame.size}")
        # Ignore HUD, subtitles and cinematic bars when checking for a blank scene.
        center = frame.crop((200, 160, 1080, 550)).convert("RGB")
        deviation = ImageStat.Stat(center.convert("L")).stddev[0]
        colors = len(center.resize((128, 72)).getcolors(128 * 72))
        if deviation < 3 or colors < 64:
            raise ValueError(f"Blank or nearly uniform scene in {destination}")
    return dict(file=path.name, sha256=sha256_file(destination), deviation=round(deviation, 2), colors=colors)


def check_restore(log, slot):
    _, marker, before = log.partition("Q9_BEFORE")
    initial, moved, after = before.partition("Q9_MOVED")
    changed, restored, state = after.partition("Game Map Init SaveGame")
    pattern = r"testMission: name=player1 health=[1-9].*?origin=\(([^)]+)\)"
    positions = [re.search(pattern, section) for section in (initial, changed, state)]
    if (not marker or not moved or not restored or not all(positions)
            or positions[0][1] == positions[1][1] or positions[0][1] != positions[2][1]
            or "testMission: name=tavion" not in state or not slot.stat().st_size):
        raise ValueError(f"Pit save did not restore the player and Tavion: {positions}")
    return dict(slot=slot.name, bytes=slot.stat().st_size, sha256=sha256_file(slot),
                positions=[match[1] for match in positions])


def run(profile, q4, names, capture=False, save_load=False, grids=None):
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
    summary = dict(client=sha256_file(CLIENT), maps={}, release_grids=sha256_file(grids) if grids else None)
    with (temporary_damage(profile, config, ("\n".join(fields) + "\n").encode()),
          isolated_saves(profile) as saves, staged_grids(grids) if grids else nullcontext()):
        for name in names:
            outputs = prepared_outputs(setup, name)
            generation, = {Path(key).parts[1] for key in outputs}
            label = f"{name.replace('/', '_')}_{time.time_ns()}"
            cfg = profile / "jkx" / (label + ".cfg")
            restore = save_load and name == "jk2/pit"
            rows, assets = commands(name, label, capture, restore, grids)
            shot = profile / f"jkx/screenshots/{label}.png"
            if capture and (shot.exists() or shot.is_symlink() or shot.resolve() != shot):
                raise ValueError(f"Unsafe screenshot path: {shot}")
            with cfg.open("x", encoding="ascii") as stream:
                stream.write("\n".join(rows) + "\n")
            print(name, flush=True)
            try:
                directory = setup / "maps" / generation
                context = trial_grid(profile, name, directory, grids) if grids else nullcontext()
                with context as digest:
                    text = native_run(CLIENT, RUNTIME, q4, profile, setup / "content", label,
                                      ["+set", "jkx_configured", "1", "+set", "win_allowMultipleInstances", "1",
                                       "+set", "in_mouse", "0", "+set", "in_joystick", "0",
                                       "+set", "fs_screenshotPath", "savepath", "+set", "r_screenshotCopyClipboard", "0",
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
            result = check(log, name, assets, setup, generation)
            if grids:
                loaded = re.search(r"Loaded light-grid pack maps/" + re.escape(name)
                                   + r"\.lightgridpack: (\d+) areas, ([1-9]\d*)/(\d+) chunks", log)
                if (not loaded or loaded[2] != loaded[3] or f"JKX reusing compiled geometry for {name}" not in log):
                    raise ValueError(f"No complete packed lighting load for {name}")
                result["lighting"] = dict(sha256=digest, areas=int(loaded[1]), chunks=int(loaded[2]))
            if capture:
                result["capture"] = check_capture(log, shot, reports)
                shot.unlink()
            if restore:
                result["restored"] = check_restore(log, saves / f"{label}.save")
            summary["maps"][name] = result
            if prepared_outputs(setup, name) != outputs:
                raise ValueError(f"Game changed cached outputs for {name}")
            (reports / "summary.json").write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8")
            print(name, "passed", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", required=True, type=Path)
    parser.add_argument("--profile", required=True, type=Path)
    parser.add_argument("--maps", required=True, nargs="+", choices=[f"{t}/{m}" for t in MAPS for m in MAPS[t]])
    parser.add_argument("--capture", action="store_true", help="Capture and check each Vulkan scene (requires Pillow)")
    parser.add_argument("--save-load", action="store_true", help="Save and restore Pit in the same gameplay session")
    parser.add_argument("--grids", type=Path, help="Exercise a release grids.pk4 on temporary unlit cache copies")
    args = parser.parse_args()
    if args.save_load and "jk2/pit" not in args.maps:
        parser.error("--save-load requires jk2/pit in --maps")
    root = resolved_root(args.profile)
    if resolved_root(SCRATCH) not in root.parents:
        parser.error("Use a retained converter scratch profile")
    with staged_catalog():
        run(root, resolved_root(args.q4), args.maps, args.capture, args.save_load,
            args.grids.resolve(strict=True) if args.grids else None)
