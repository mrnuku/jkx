# Copyright (C) 2026 JKX
"""Exercise Kejim Post's installed actors, security codes and monitor films offline."""

import argparse
from datetime import datetime, timezone
import json
from pathlib import Path
import re
import time
from zipfile import ZipFile

from jkx_installed_gameplay import check, commands, isolated_saves
from jkx_retail_pack import (CLIENT, ROOT, RUNTIME, SCRATCH, kejim_media, native_run, prepared_outputs,
                             resolved_root, selected_game_module, sha256_file, staged_catalog, temporary_damage)


MAP = "jk2/kejim_post"
TURRET = "q3_ceiling_turret_925"
PANE = "q3_breakable_150"


def probes(setup):
    assets = {
        "def/jk2_turret_canon.def": "assets_jk23",
        "models/jk2/base_ceiling_turret.md5mesh": "assets_jk23",
        "models/jk2/turret_canon_idle.md5anim": "assets_jk23",
        "models/jk2/base_ceiling_turret_damage.lwo": "assets_jk23",
        "materials/jk2/kejim_post_glass_shard.mtr": "maps_jk2",
        "effects/jk2/kejim_post_glass_shard_impact.fx": "maps_jk2",
    }
    films = {}
    for path in (setup / "content/jkx").glob("assets_jk22*.pk4"):
        if not re.fullmatch(r"assets_jk22(?:_\d+)?\.pk4", path.name):
            continue
        with ZipFile(path) as bank:
            for member in bank.namelist():
                if member.startswith("video/jk2/mon_mothma"):
                    if member in films:
                        raise ValueError(f"Duplicate film {member}")
                    films[member] = path.stem
    rows = ["god", "notarget", "wait 5", f"testMission {TURRET}", f"testMission {PANE}",
            f"damage {PANE} 1 map_turret_damage", "wait 5", f"testMission {PANE}",
            f"damage {TURRET} 1 map_turret_damage", "wait 5", f"testMission {TURRET}",
            f"damage {TURRET} 100 map_turret_damage", "wait 10", f"testMission {TURRET}"]
    bindings = {}
    for index, (loose, member, source) in enumerate(kejim_media()):
        video = member.endswith(".roq")
        shader = ("textures/" + source.removeprefix("materials/").removesuffix(".mtr") + "/material"
                  if video else loose.removesuffix(".jpg"))
        assets[source] = "maps_jk2" if video else "assets_jk23"
        assets[member] = films[member] if video else "assets_jk20"
        bindings[shader] = (member, source)
        rows += [f"echo KEJIM_BEGIN_{index}", f"touch material {shader}", f"printMaterial {shader}"]
        if video:
            # testVideo always requests a WAV. These silent monitor loops have no
            # matching track, so supply an installed sound on the muted client.
            rows += ["fs_debug 1", f"testVideo {member} sound/jk2/weapons/saber/saberhit.wav",
                     "fs_debug 0", "waitMsec 350", "testVideo", "wait 4"]
        rows.append(f"echo KEJIM_END_{index}")
    # Film origins must come from the decoder itself, never a separate file probe.
    touches = [f"touchFile {path}" for path in assets if path not in films]
    return ["fs_debug 1", *touches, "fs_debug 0", *rows], assets, bindings


def check_probes(log, bindings):
    states = {}
    for name, definition, model in ((TURRET, "map_turret", "jk2_turret_canon_model"), (PANE, "glass_pane", PANE)):
        if (f"testMissionDef: name={name} def={definition} " not in log
                or not re.search(rf"testMissionTitle: name={name} [^\n]+ model={model}\s", log)):
            raise ValueError(f"Missing Kejim actor binding for {name}")
        states[name] = [tuple(map(int, row)) for row in re.findall(
            rf"testMission: name={name} health=(-?\d+) hidden=(\d+) contents=(-?\d+)", log)]
    if "JKX_TURRET_UNBOUND" in log or [state[:2] for state in states[TURRET]] != [(100, 0), (95, 0), (0, 0)]:
        raise ValueError(f"Expected intact, damaged and wrecked turret: {states[TURRET]}")
    pane = states[PANE]
    if (len(pane) != 2 or pane[0][:2] != (1, 0) or not pane[0][2]
            or pane[1][0] > 0 or pane[1][1:] != (1, 0)):
        raise ValueError(f"Expected solid then shattered glass: {pane}")
    materials = {}
    for index, (shader, (member, source)) in enumerate(bindings.items()):
        section, end, _ = log.partition(f"KEJIM_BEGIN_{index}")[2].partition(f"KEJIM_END_{index}")
        video = member.endswith(".roq")
        directive = r"videoMap\s+loop" if video else "map"
        if (not end or f"material {shader}:" not in section or f"source: {source}:" not in section
                or not re.search(r"Parsed\.\s+Currently referenced this level\.", section)
                or not re.search(rf'\b{directive}\s+"?{re.escape(member)}"?(?=\s|$)', section)):
            raise ValueError(f"Missing live binding {shader} -> {member}")
        materials[shader] = dict(source=source, member=member)
        if video:
            image = re.search(r"([1-9]\d*) x ([1-9]\d*) images\s+[\d.]+ seconds of video", section)
            if not image or f"idFileSystem::OpenFileRead: {member} (found in '" not in section:
                raise ValueError(f"No decoded frame from {member}")
            materials[shader]["decoded"] = list(map(int, image.groups()))
    return dict(actors=states, materials=materials)


def run(profile, q4):
    setup = profile / "setup"
    config = setup / "setup.cfg"
    fields = config.read_text(encoding="utf-8").splitlines()
    if len(fields) != 7 or fields[0] != "setup1" or any(
            Path(row.strip('"')).exists() for row in fields[2:4] if row != '""'):
        raise ValueError("Use a retained setup profile with offline source paths")
    fields[4] = '"original"'
    outputs = prepared_outputs(setup, MAP)
    generation, = {Path(key).parts[1] for key in outputs}
    label = f"kejim_packed_{time.time_ns()}"
    rows, assets = commands(MAP, label, False, False, False)
    extra, paths, bindings = probes(setup)
    assets.update(paths)
    finish = rows.index("echo Q7_GAMEPLAY_DONE")
    rows[finish:finish] = extra
    reports = ROOT / ".tmp/jkx/kejim-packed" / datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S.%fZ")
    reports.mkdir(parents=True)
    print(reports, flush=True)
    cfg = profile / "jkx" / (label + ".cfg")
    path = profile / "jkx/logs" / (label + ".log")
    with temporary_damage(profile, config, ("\n".join(fields) + "\n").encode()), isolated_saves(profile):
        with cfg.open("x", encoding="ascii") as stream:
            stream.write("\n".join(rows) + "\n")
        try:
            text = native_run(CLIENT, RUNTIME, q4, profile, setup / "content", label,
                              ["+set", "jkx_configured", "1", "+set", "win_allowMultipleInstances", "1",
                               "+set", "in_mouse", "0", "+set", "in_joystick", "0", "+set", "r_screen", "1",
                               "+set", "r_mode", "-1", "+set", "r_windowWidth", "1280", "+set", "r_windowHeight", "720",
                               "+exec", cfg.name], 300, render_api="vulkan", script_quits=True, cinematics=True)
        finally:
            cfg.unlink()
            if path.exists():
                (reports / path.name).write_bytes(path.read_bytes())
    log = path.read_text(encoding="utf-8", errors="replace")
    summary = check(log, MAP, assets, setup, generation)
    summary.update(check_probes(log, bindings))
    summary.update(client=sha256_file(CLIENT), module=sha256_file(selected_game_module(text, RUNTIME)))
    if prepared_outputs(setup, MAP) != outputs:
        raise ValueError("Kejim changed cached outputs")
    (reports / "summary.json").write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8")
    print(MAP, "packed probes passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", required=True, type=Path)
    parser.add_argument("--profile", required=True, type=Path)
    args = parser.parse_args()
    root = resolved_root(args.profile)
    if resolved_root(SCRATCH) not in root.parents:
        parser.error("Use a retained converter scratch profile")
    with staged_catalog():
        run(root, resolved_root(args.q4))
