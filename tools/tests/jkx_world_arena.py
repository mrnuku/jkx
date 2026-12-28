# Copyright (C) 2026 JKX
"""Verify MP world authority, late join and round reset on isolated Pit fixtures."""

import argparse
from contextlib import ExitStack
from pathlib import Path
import re
import shutil
import time

import jkx_mp_prediction as mp
from jkx_world_movers import check_remaps, remap_world


def compile_fixture(args, title, arena, cleanup):
    maps = mp.RUNTIME / "jkx/maps"
    text = mp.arena((maps / "jk2/pit.map").read_text(), use_brush=True, panel_shield=True)
    # Use ordinary DM starting armor, without the weapon prediction loadout.
    text = remap_world(text.replace('"title" "jk2"\n"predictionArsenal" "1"', f'"title" "{title}"', 1))
    text += ('{\n"classname" "world_target"\n"name" "initial_shader"\n"source_classname" "trigger_always"\n'
             '"q3_source_entity" "901"\n}\n'
             '{\n"classname" "world_target"\n"name" "panel_shader"\n"source_classname" "target_relay"\n'
             '"source_targetname" "panel_use"\n"q3_source_entity" "902"\n}\n')
    # Logic entities must also be inside the sealed fixture for dmap flooding.
    origin = re.search(r'"name" "use_panel"\s+"model" "use_panel"\s+("origin" "[^"]+")', text)[1]
    text = text.replace('"classname" "world_target"\n', f'"classname" "world_target"\n{origin}\n')
    (maps / title).mkdir(exist_ok=True)
    definition = mp.RUNTIME / f"jkx/def/{title}_world_arena.def"
    for path, data in ((maps / f"{arena}.map", text),
                       (definition, f'mapDef {arena} {{\n"name" "Pit MP"\n"DM" "1"\n}}\n')):
        with path.open("x") as stream:
            cleanup.callback(path.unlink, missing_ok=True)
            stream.write(data)
    started = time.time()
    proc, path = mp.launch(args, "compile", dict(com_gameMode="SP", si_gameType="singleplayer",
                           r_renderApi="vulkan", ui_autoJoin=0),
                           ["+dmap", "savePath", "noAAS", "shadowOpt", "1", arena, "+quit"])
    try:
        if proc.wait(timeout=180) or "leaked" in path.read_text(errors="replace").lower():
            raise RuntimeError(path)
    finally:
        if proc.poll() is None:
            proc.kill()
            proc.wait()
    for ext in ("proc", "cm"):
        output = path.parents[1] / f"maps/{arena}.{ext}"
        if output.stat().st_mtime < started:
            raise RuntimeError(output)
        target = maps / title / output.name
        with output.open("rb") as source, target.open("xb") as dest:
            cleanup.callback(target.unlink, missing_ok=True)
            shutil.copyfileobj(source, dest)


def run(args, title, cleanup):
    arena = f"{title}/pit_mp_world"
    compile_fixture(args, title, arena, cleanup)
    gate = mp.OUT / "server/jkx/world_gate.cfg"
    gate.parent.mkdir(parents=True, exist_ok=True)
    gate.write_text("waitMsec 500\nexec world_gate.cfg\n")
    settings = dict(net_serverClientTimeout=240, net_clientServerTimeout=240, developer=1,
                    r_renderApi="vulkan", com_showFPS=1, com_showLightCount=1)
    server, log = mp.launch(args, "server", dict(settings, net_port=28990, net_serverDedicated=1,
                            si_pure=0, si_maxPlayers=4, si_warmup=int(args.warmup), si_timeLimit=0, bot_minPlayers=0,
                            si_minPlayers=3 if args.warmup else 2, si_warmupWeapons=0,
                            # Let trigger_always fire before empty-server suspension.
                            g_autoExecAfterMapLoad=gate.name, g_autoExecAfterMapLoadDelayMs=1000,
                            g_mapRotation=0, g_mapQueue=0, g_mapPick=0, si_mapCycle=arena),
                            ["+spawnServer", arena])
    peers = []
    try:
        mp.position_server_console(server, args.x)
        mp.wait(server, log, "JKX_REMAP server slot=0 arena=0 source=901 ", timeout=180)
        for slot in (0, 1):
            role = f"client{slot+1}"
            game = mp.OUT / role / "jkx"
            game.mkdir(parents=True, exist_ok=True)
            use = ('set in_movementProbe _use\nwaitMsec 288\nset in_movementProbe ""\n' if not slot else "")
            (game / "world_join.cfg").write_text("waitMsec 2500\nopenq4_reportMPState\n" + use + "exec world_sample.cfg\n")
            (game / "world_sample.cfg").write_text("waitMsec 750\nopenq4_reportMPState\nexec world_sample.cfg\n")
            proc, path = mp.launch(args, role, dict(settings, net_port=28991+slot, ui_name=role, win_xpos=args.x + 600 * slot,
                                   ui_spectate="Play", g_autoExecAfterMapLoad="world_join.cfg",
                                   g_autoExecAfterMapLoadDelayMs=500), ["+connect", "127.0.0.1:28990"])
            peers.append((proc, path))
            active = rf"MP_LOCAL client={slot} entity={slot} [^\n]*spectating=0 "
            mp.wait(proc, path, re.compile(active), timeout=420, server=server)
            if not slot:
                # Pickup_Armor ignores count. Small shields give 25 each and
                # stay below the decay threshold even on the second grant.
                final = 50 if title == "jk3" else 75
                mp.wait(proc, path, re.compile(rf"MP_LOADOUT slot=0 .* armor={final}\b"), server=server)
                authority = log.read_text(errors="replace")
                times = list(map(int, re.findall(r"JKX_USE slot=0 time=(\d+) target=\d+ valid=1", authority)))
                gains = re.findall(r"JKX_PICKUP slot=0 item=item_shield_sm_instant .* armor=(\d+) time=(\d+)", authority)
                expected = times[1:2] if title == "jk3" else times[1:]
                if len(times) != 3 or gains != [(str(50+25*i), str(ms)) for i, ms in enumerate(expected)]:
                    raise RuntimeError(f"{title} incorrect grants {gains} for uses {times}")
                client = path.read_text(errors="replace")
                check_remaps(authority, client, times)
                armor = re.findall(r"MP_LOADOUT slot=0 .* armor=(\d+)", client)
                if not armor or armor[0] != "25" or int(armor[-1]) != final:
                    raise RuntimeError(f"{title} pickup did not replicate")
                latest = re.findall(r"JKX_REMAP server (slot=0 arena=0 source=902 .*destination=\S+)", authority)[-1]
            else:
                mp.wait(proc, path, "JKX_REMAP apply " + latest, server=server)
                if "JKX_REMAP replay " + latest not in log.read_text(errors="replace"):
                    raise RuntimeError(f"{title} missing initial server replay")

        # Restart only after the second client actually applied the original clock.
        gate.with_suffix(".tmp").write_text("echo WORLD_RESET\nserverMapRestart\n")
        gate.with_suffix(".tmp").replace(gate)
        mp.wait(server, log, re.compile(r"WORLD_RESET.*JKX_REMAP server slot=0 arena=0 source=901 ", re.S))
        for slot, (proc, path) in enumerate(peers):
            reset = (r"JKX_REMAP apply " + re.escape(latest) + r".*JKX_REMAP apply slot=0 arena=0 source=901 "
                     rf".*MP_LOCAL client={slot} entity={slot} [^\n]*spectating=0 .*MP_LOADOUT slot={slot} [^\n]* armor=25\b")
            mp.wait(proc, path, re.compile(reset, re.S), timeout=180, server=server)
            if re.search(r"JKX_PICKUP slot=|JKX_REMAP server ", path.read_text(errors="replace")):
                raise RuntimeError(f"Client executed server world logic in {path}")
        print(title, "authoritative grants", gains, "late join", latest, "reset both peers")
    finally:
        for proc in [p for p, _ in peers] + [server]:
            if proc.poll() is None:
                proc.kill()
            proc.wait()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--x", type=int, default=3840)
    parser.add_argument("--title", choices=("jk2", "jk3", "both"), default="both")
    parser.add_argument("--warmup", action="store_true",
                        help="Measure the explicit restart separately from the additional GAMEON restart")
    parser.set_defaults(lock=None, hud=None, hud_arena=False, deploy=False, packs=False, empty=False,
                        charge_guard=False, kick=False)
    options = parser.parse_args()
    for variant in ("jk2", "jk3") if options.title == "both" else (options.title,):
        with ExitStack() as stack:
            run(options, variant, stack)
