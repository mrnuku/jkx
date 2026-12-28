# Copyright (C) 2026 JKX
"""V7 Academy MP Lambda passenger promotion on the isolated contact fixture."""

import argparse
from contextlib import ExitStack
from pathlib import Path
import re

import jkx_mp_prediction as net
from mp_round_remote_smoke import write_script


ARENA = "jk3/pit_mp_passenger"
START = "passenger_start.cfg"
GATE = "passenger_gate.cfg"
REPORT = ["openq4_reportMPState", "openq4_reportMPWorld shuttle"]
USE = ["set in_movementProbe _use", "waitMsec 160", 'set in_movementProbe ""']


def overlay(cleanup):
    source = net.RUNTIME / "jkx/maps/jk3/pit_mp_contact.map"
    data = source.read_bytes()
    for key in (b'"title" "jk3"', b'"origin" "312 -1128 216"', b'"origin" "312 -1032 216"',
                b'"angle" "90"', b'"angle" "270"'):
        if data.count(key) != 1:
            raise RuntimeError(f"Unexpected contact map {key!r}")
    # GAMEON may exchange the two starts. Both look at the aft face, 36 units
    # away. Lambda's level hull has half extents 250,320,124 and center z + 24.
    data = data.replace(b'"angle" "90"', b'"angle" "0"').replace(b'"angle" "270"', b'"angle" "0"')
    data += b"""
{
"classname" "func_static"
"name" "passenger_pad"
"solid" "1"
"origin" "598 -1080 176"
"mins" "-250 -320 0"
"maxs" "250 320 16"
}
{
"classname" "jk3_vehicle_lambdashuttle"
"name" "shuttle"
"origin" "598 -1080 292.25"
"angle" "0"
"trace_vehicle" "1"
"neverDormant" "1"
}
"""
    for role in ("server", "client1", "client2"):
        profile = net.OUT / role / "jkx"
        if not profile.is_dir():
            raise RuntimeError(f"Missing isolated profile {profile}")
        for suffix in (".map", ".cm", ".proc"):
            path = (profile / "maps" / ARENA).with_suffix(suffix)
            path.parent.mkdir(parents=True, exist_ok=True)
            with path.open("xb") as stream:
                cleanup.callback(path.unlink, missing_ok=True)
                stream.write(data if suffix == ".map" else source.with_suffix(suffix).read_bytes())
        if role == "server":
            continue
        join = ["set ui_spectate Spectate", "waitMsec 9500", "set ui_spectate Play", "waitMsec 3500",
                "echo SHUTTLE_READY", f"exec {GATE}"]
        if (profile / GATE).with_suffix(".tmp").exists():
            raise RuntimeError("Gate temporary file already exists")
        for name, lines in ((START, join), (GATE, ["waitMsec 100", f"exec {GATE}"])):
            path = profile / name
            with path.open("x", encoding="ascii") as stream:
                cleanup.callback(path.unlink, missing_ok=True)
                stream.write("\n".join(lines) + "\n")


def commands(slot):
    yield "echo SHUTTLE_BEGIN"
    yield "_impulse1"
    yield "waitMsec 1800"
    yield from REPORT
    # The same lift input must be inert as a passenger and effective as pilot.
    for step, actor in enumerate((0, 1, 0)):
        yield from (USE if slot == actor else ["waitMsec 160"])
        if step == 1 and slot:
            yield "waitMsec 1650"
            yield "set in_movementProbe _moveUp"
            yield "waitMsec 240"
            yield 'set in_movementProbe ""'
            yield "waitMsec 460"
        else:
            yield "waitMsec 2350"
        yield from REPORT
    if slot:
        yield "set in_movementProbe _moveUp"
    yield "waitMsec 240"
    yield 'set in_movementProbe ""'
    yield "waitMsec 280" if slot else "waitMsec 480"
    yield from REPORT
    yield "waitMsec 2900"
    yield from REPORT
    yield "echo SHUTTLE_DONE"


def verify_server(data):
    if "idBitMsg::WriteBits: value overflow" in data:
        raise AssertionError("Invalid snapshot field")
    events = re.findall(r"\b(mount|passenger|promote) (\d+) shuttle (driver player\d+|released force=\d+)(?: seat=(\d+))?", data)
    print("authority", events, flush=True)
    if (len(events) != 4 or events[0][0::2] != ("mount", "driver player1")
            or events[1][0::2] != ("passenger", "driver player2") or int(events[1][3]) < 1
            or {(row[0], row[2], row[3]) for row in events[2:]} != {
                ("mount", "released force=0", ""), ("promote", "driver player2", "0")}):
        raise AssertionError("Expected ordinary boarding, passenger admission, Use exit and promotion")
    drives = [(int(t), float(z)) for t, z in re.findall(
        r"drive (\d+) shuttle speed=\S+ origin=\S+ \S+ ([-.\d]+)", data)]
    handoff = int(events[-1][1])
    if not drives or max(z for _, z in drives) <= 302 or any(z > 302 for t, z in drives if t <= handoff):
        raise AssertionError(("Expected lift only under promoted pilot", drives))
    print("lift", max(z for _, z in drives), flush=True)


def verify_client(slot, log):
    data = log.partition("SHUTTLE_BEGIN")[2].partition("SHUTTLE_DONE")[0]
    if "Renderer API: vulkan" not in log or re.findall(r"MP_LOCAL client=(\d+) .*? spectating=(\d)", data) != [
            (str(slot), "0")] * 6:
        raise AssertionError(f"Client {slot} missing Vulkan or active participation")
    for actor, expected in enumerate(("011000", "001111")):
        hidden = re.findall(rf"MP_POSE slot={actor} .*? hidden=(\d)", data)
        health = re.findall(rf"MP_PLAYER slot={actor} .*?health=(-?\d+) spectating=0", data)
        if "".join(hidden) != expected or len(health) != 6 or min(map(int, health)) <= 0:
            raise AssertionError(("seat visibility or survival", slot, actor, hidden, health))
    worlds = re.findall(r'MP_WORLD entity=(\d+) name=shuttle type=jkxMount .*?health=(-?\d+) '
                        r'origin="\S+ \S+ ([-.\d]+)"', data)
    print("client", slot, worlds, flush=True)
    if len(worlds) != 6 or len({row[0] for row in worlds}) != 1 or min(int(row[1]) for row in worlds) <= 0:
        raise AssertionError(("Missing live shuttle", slot))
    heights = [float(row[2]) for row in worlds]
    if heights[4] <= heights[3] + 10 or abs(heights[5] - heights[3]) > 5:
        raise AssertionError(("Promoted pilot lift and landing", slot, heights))
    return worlds[0][0]


def stop(job):
    if job.poll() is None:
        job.kill()
    job.wait()


def run(args):
    common = dict(r_renderApi="vulkan", developer=1, com_showFPS=1, com_showLightCount=1, ui_ready="Ready",
                  in_mouse=0, in_joystick=0, net_forceDrop=0, net_clientServerTimeout=240, net_serverClientTimeout=240)
    with ExitStack() as cleanup:
        overlay(cleanup)
        settings = dict(common, net_port=28990, net_serverDedicated=1, si_pure=0, si_maxPlayers=4,
                        si_warmup=0, si_minPlayers=2,
                        si_timeLimit=0, si_fragLimit=10, bot_minPlayers=0, bot_enable=0,
                        g_mapRotation=0, g_mapQueue=0, g_mapPick=0, si_mapCycle=ARENA)
        server, authority = net.launch(args, "server", settings, ["+spawnServer", ARENA])
        cleanup.callback(stop, server)
        net.position_server_console(server, args.x)
        net.wait(server, authority, "Server spawned on port 28990", timeout=420)
        net.wait(server, authority, " entities spawned, ", timeout=420)
        clients = []
        for slot, role in enumerate(("client1", "client2")):
            settings = dict(common, net_port=28991 + slot, ui_name=role, ui_autoJoin=1, ui_spectate="Play",
                            net_forceLatency=args.latency, g_autoExecAfterMapLoad=START,
                            g_autoExecAfterMapLoadDelayMs=1000)
            client, path = net.launch(args, role, settings, ["+connect", "127.0.0.1:28990"])
            cleanup.callback(stop, client)
            clients.append((client, path))
            net.wait(client, path, "SHUTTLE_READY", timeout=420, server=server)
        for slot, (_, path) in enumerate(clients):
            write_script(path.parent.parent / GATE, ["waitMsec 1600", *commands(slot)])
        for client, path in clients:
            net.wait(client, path, "SHUTTLE_DONE", timeout=90, server=server)
        verify_server(authority.read_text(errors="replace"))
        if len({verify_client(i, path.read_text(errors="replace")) for i, (_, path) in enumerate(clients)}) != 1:
            raise AssertionError("Different mount entity numbers")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--x", type=int, default=3840)
    parser.add_argument("--latency", type=int, default=100)
    parser.set_defaults(lock=None, hud=None, hud_arena=False, deploy=False, packs=False, empty=False,
                        charge_guard=False, kick=False)
    run(parser.parse_args())
