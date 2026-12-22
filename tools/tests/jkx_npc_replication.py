"""Verify Academy NPC authority and animation clocks on two staged Vulkan clients."""

import argparse
from contextlib import ExitStack
import math
from pathlib import Path
import re

import jkx_mp_prediction as net


ARENA = "jk3/pit_mp_replication"
ACTORS = {"r5d2": 1100, "wampa": 128}
POSE = re.compile(
    r"JKX_NPC_POSE role=(\w+) entity=(\d+) spawn=(-?\d+) name=(\S+) type=(\w+) model=(\S+) "
    r"time=(\d+) origin=([-\d.,]+) yaw=[-\d.]+ channel=(\d+) anim=(\S+) start=(-?\d+) frame=(\d+)"
)


def overlay(cleanup):
    relative = Path("jkx/maps") / (ARENA + ".map")
    # Packaged maps take precedence over a same-name profile map.
    source = net.RUNTIME / "jkx/maps/jk3/pit_mp_contact.map"
    data = source.read_bytes()
    for kind, x in ACTORS.items():
        data += (f'\n{{\n"classname" "jk3_arena_npc_{kind}"\n"name" "probe_{kind}"\n'
                 f'"origin" "{x} -1080 220"\n}}\n').encode()
    # Keep the staged geometry, collision and declarations identical on all peers.
    for role in ("server", "client1", "client2"):
        path = net.OUT / role / relative
        path.parent.mkdir(parents=True, exist_ok=True)
        for suffix in (".cm", ".proc"):
            companion = path.with_suffix(suffix)
            with companion.open("xb") as stream:
                cleanup.callback(companion.unlink, missing_ok=True)
                stream.write(source.with_suffix(suffix).read_bytes())
        with path.open("xb") as stream:
            cleanup.callback(path.unlink, missing_ok=True)
            stream.write(data)


def samples(log, role, kind):
    result = {}
    for side, entity, spawn, name, actor, model, tick, origin, channel, anim, start, frame in POSE.findall(log):
        if side != role or actor != kind:
            continue
        if model != f"jk3_arena_npc_{kind}_model" or int(frame) < 1:
            raise RuntimeError(f"{kind} invalid {role} model or frame: {model} {frame}")
        key = (entity, spawn, channel, anim, start)
        result.setdefault(key, []).append((int(tick), tuple(map(float, origin.split(","))), int(frame), name))
    return result


def verify(server_log, clients):
    authority = server_log.read_text(errors="replace")
    peers = [path.read_text(errors="replace") for path in clients]
    for path, data in zip(clients, peers):
        if re.search(r"JKX_NPC_(?:AI |BEGIN |POSE role=server )", data):
            raise RuntimeError(f"Replica executed authoritative NPC logic in {path}")
    for kind in ACTORS:
        server = samples(authority, "server", kind)
        if kind == "wampa":
            # A short pursuit can finish between run samples. Measure travel
            # independently from the clip and clock comparison below.
            for side, poses in (("server", server), ("client1", samples(peers[0], "replica", kind))):
                xs = [pos[0] for group in poses.values() for _, pos, _, _ in group]
                if not xs or max(xs) - min(xs) < 48:
                    raise RuntimeError(f"No Wampa travel on {side}")
                print(f"{side} Wampa x travel {max(xs) - min(xs):.2f}")
        first = None
        for index, data in enumerate(peers, 1):
            replica = samples(data, "replica", kind)
            for key in sorted(server.keys() & replica.keys(), key=lambda k: (int(k[4]), k[2])):
                entity, spawn, channel, anim, start = key
                if first and first != (entity, spawn):
                    continue
                if f"JKX_NPC_AI role=server entity={entity} " not in authority:
                    continue
                # The replica eases toward the latest snapshot. Match the same
                # animation start and channel, allowing one pose sample of motion.
                for tick, pos, frame, name in replica[key]:
                    # The R5 must stay on the platform. A pursuing Wampa can
                    # reach the lower floor before the late joiner arrives.
                    if name != "probe_" + kind or (kind == "r5d2" and pos[2] < 192):
                        continue
                    if kind == "wampa" and pos[0] < 176:
                        continue
                    match = min((s for s in server[key] if s[3] == name and abs(s[0] - tick) <= 160 and
                                 math.dist(s[1], pos) <= 24), key=lambda s: abs(s[0] - tick), default=None)
                    if match:
                        first = (entity, spawn)
                        print(f"client{index} {kind} entity={entity} spawn={spawn} names={match[3]}/{name} "
                              f"channel={channel} anim={anim} start={start} frames={match[2]}/{frame} origin={pos}")
                        break
                else:
                    continue
                break
            else:
                raise RuntimeError(f"Missing matching {kind} authority/replica pose in {clients[index-1]}: "
                                   f"server={list(server)[-6:]} replica={list(replica)[-6:]}")


def run(args):
    settings = dict(r_renderApi="vulkan", developer=1, com_showFPS=1, com_showLightCount=1,
                    net_clientServerTimeout=240, net_serverClientTimeout=240)
    with ExitStack() as cleanup:
        overlay(cleanup)
        jobs = []
        logs = []
        try:
            server, log = net.launch(args, "server", dict(settings, net_port=28990, net_serverDedicated=1,
                                     si_pure=0, si_maxPlayers=4, si_warmup=0, si_timeLimit=0, bot_minPlayers=0,
                                     g_mapRotation=0, g_mapQueue=0, g_mapPick=0, si_mapCycle=ARENA),
                                     ["+spawnServer", ARENA])
            jobs.append(server)
            net.position_server_console(server, args.x)
            net.wait(server, log, "Server spawned on port 28990", timeout=420)
            for slot in (0, 1):
                role = f"client{slot+1}"
                client, path = net.launch(args, role, dict(settings, net_port=28991+slot, ui_name=role,
                                          ui_spectate="Play"), ["+connect", "127.0.0.1:28990"])
                jobs.append(client)
                logs.append(path)
                net.wait(client, path, f"JKX_STYLE_SPAWN slot={slot} ", timeout=420, server=server)
                # Only launch the late joiner after both actors are already
                # animating on the first client, beyond the initial snap.
                for kind in ACTORS:
                    row = rf"JKX_NPC_POSE role=replica [^\n]* type={kind} model=\S+ time="
                    net.wait(client, path, re.compile(row + r"(\d+) .*?" + row + r"(?!\1 )\d+ ", re.S),
                             timeout=60, server=server)
            if any(job.poll() is not None for job in jobs):
                raise RuntimeError("A peer exited before late-join verification")
            verify(log, logs)
        finally:
            for proc in reversed(jobs):
                if proc.poll() is None:
                    proc.kill()
                proc.wait()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--x", type=int, default=3840)
    parser.set_defaults(lock=None, hud=None, hud_arena=False, deploy=False, packs=False, empty=False,
                        charge_guard=False, kick=False)
    options = parser.parse_args()
    options.q4 = options.q4.resolve()
    run(options)
