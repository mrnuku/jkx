# Copyright (C) 2026 JKX
"""Exercise stationary mount command ownership in both Vulkan loopbacks."""

import argparse
from contextlib import ExitStack
from pathlib import Path
import re

import jkx_mp_prediction as net


INPUT = """waitMsec 9000
set ui_spectate Play
waitMsec 3500
_impulse1
waitMsec 1800
openq4_reportMPState
viewpos
openq4_reportMPWorld probe_gun
set in_movementProbe _use
waitMsec 320
set in_movementProbe ""
waitMsec 800
set in_presentationViewProbeAttack 1
waitMsec 1100
set in_presentationViewProbeAttack 0
waitMsec 500
set in_movementProbe _back
waitMsec 128
set in_movementProbe ""
waitMsec 1800
echo MOUNT_DONE
"""


def overlay(cleanup, title, arena, pitched):
    source = net.RUNTIME / "jkx/maps/jk3/pit_mp_contact.map"
    data = source.read_bytes()
    if data.count(b'"title" "jk3"') != 1:
        raise ValueError("Unexpected title in contact fixture")
    data = data.replace(b'"title" "jk3"', f'"title" "{title}"'.encode())
    data, count = re.subn(rb'\{[^{}]*"name" "duel_start_1"[^{}]*\}', b'', data)
    if count != 1 or b'"origin" "312 -1128 216"' not in data:
        raise ValueError("Unexpected contact fixture starts")
    if pitched:
        # 15 degrees down, with room for a second pitch input before the gun clamp.
        data = data.replace(b'"angle" "90"', b'"rotation" "0 0.9659258 -0.258819 -1 0 0 0 0.258819 0.9659258"')
    # A 16-unit firing step puts the barrel at standing eye height.
    data += b"""
{
"classname" "func_static"
"name" "gun_step"
"solid" "1"
"origin" "312 -1083 192"
"mins" "-30 -20 0"
"maxs" "30 20 16"
}
{
"classname" "arena_emplaced"
"name" "probe_gun"
"origin" "312 -1083 216"
"source_angles" "0 90 0"
}
"""
    for role in ("server", "client1"):
        path = net.OUT / role / "jkx/maps" / arena
        path.parent.mkdir(parents=True, exist_ok=True)
        for suffix in (".cm", ".proc", ".map"):
            dest = path.with_suffix(suffix)
            with dest.open("xb") as stream:
                cleanup.callback(dest.unlink, missing_ok=True)
                stream.write(data if suffix == ".map" else source.with_suffix(suffix).read_bytes())
    cfg = net.OUT / "client1/jkx/r5mount.cfg"
    with cfg.open("x") as stream:
        cleanup.callback(cfg.unlink, missing_ok=True)
        stream.write(INPUT.replace("viewpos", """viewpos
set in_pitchspeed 40
set in_movementProbe _lookDown
waitMsec 160
set in_movementProbe ""
waitMsec 900
viewpos""") if pitched else INPUT)


def verify_pitch(log, path):
    views = [float(p) for p in re.findall(r"origin: .* angles: \(([-.\d]+) ", path.read_text(errors="replace"))]
    server = log.read_text(errors="replace")
    uses = re.findall(r"JKX_USE slot=0 .* valid=1 .* aim=\(([-.\d]+) ", server)
    shots = re.findall(r"JKX_EMPLACED shot .* pitch=([-.\d]+)", server)
    if len(views) != 2 or abs(views[0] - 15) > 0.1 or not views[0] < views[1] < 30:
        raise RuntimeError(f"Expected a pitched spawn and downward look input, got {views}")
    if not uses or not shots or any(abs(float(p) - views[1]) > 0.1 for p in uses + shots):
        raise RuntimeError(f"Pitch mismatch: view={views}, use={uses}, shots={shots}")
    print("Pitch", views, "use", uses, "shots", shots, flush=True)


def verify(log, path):
    pattern = re.compile(r"JKX_EMPLACED (\w+) (gun=\d+ slot=0 life=\d+) time=(\d+) (\w+)=(-?\d+)")
    server, client = [pattern.findall(p.read_text(errors="replace")) for p in (log, path)]
    if len(server) < 4 or server[0][0] != "enter" or server[-1][0] != "exit":
        raise RuntimeError(f"Bad authority sequence {server}")
    # Older snapshots can still own the gun. Each replay must relinquish
    # that same seat again without generating another server exit.
    if not client or len(client) % 2 or any(
            event[0] != ("unbind" if i % 2 else "bind") for i, event in enumerate(client)):
        raise RuntimeError(f"Bad replica sequence {client}")
    if len({event[1] for event in server + client}) != 1:
        raise RuntimeError("Gun, occupant or life mismatch")
    shots = server[1:-1]
    if any(s[0] != "shot" or s[3] != "side" for s in shots) or any(
            a[4] == b[4] or int(a[2]) >= int(b[2]) for a, b in zip(shots, shots[1:])):
        raise RuntimeError(f"Bad barrel alternation {shots}")
    if any(event[3:] != server[0][3:] for event in [server[-1], *client]):
        raise RuntimeError("Weapon changed during fixed gun handoff")
    print(server[0][1], len(shots), "shots", server[0][2], "to", server[-1][2],
          len(client) // 2, "replica pairs", flush=True)


def run(args, title):
    arena = title + "/pit_mp_mount"
    settings = dict(r_renderApi="vulkan", developer=1, com_showFPS=1, com_showLightCount=1,
                    net_clientServerTimeout=240, net_serverClientTimeout=240)
    with ExitStack() as cleanup:
        overlay(cleanup, title, arena, args.pitched)
        jobs = []
        try:
            server, log = net.launch(args, "server", dict(settings, net_port=28990, net_serverDedicated=1,
                                     si_pure=0, si_maxPlayers=4, si_warmup=0, si_minPlayers=2, si_timeLimit=0,
                                     bot_minPlayers=0, g_mapRotation=0, g_mapQueue=0, g_mapPick=0, si_mapCycle=arena),
                                     ["+spawnServer", arena])
            jobs.append(server)
            net.position_server_console(server, args.x)
            net.wait(server, log, "Server spawned on port 28990", timeout=420)
            client, path = net.launch(args, "client1", dict(settings, net_port=28991, ui_name="client1",
                                      ui_spectate="Play", net_forceLatency=100, g_autoExecAfterMapLoad="r5mount.cfg",
                                      g_autoExecAfterMapLoadDelayMs=500), ["+connect", "127.0.0.1:28990"])
            jobs.append(client)
            net.wait(client, path, "MOUNT_DONE", timeout=420, server=server)
            print(title, flush=True)
            if args.pitched:
                verify_pitch(log, path)
            verify(log, path)
        finally:
            for job in reversed(jobs):
                if job.poll() is None:
                    job.kill()
                job.wait()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--x", type=int, default=3840)
    parser.add_argument("--pitched", action="store_true")
    parser.set_defaults(lock=None, hud=None, hud_arena=False, deploy=False, packs=False, empty=False,
                        charge_guard=False, kick=False)
    options = parser.parse_args()
    for game in ("jk2", "jk3"):
        run(options, game)
