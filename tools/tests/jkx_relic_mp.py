# Copyright (C) 2026 JKX
"""Two clients take, observe and drop real JKX Holocrons on the Pit contact platform."""

import argparse
from contextlib import ExitStack
from pathlib import Path
import re

import jkx_mp_prediction as net
from mp_round_remote_smoke import write_script


POWERS = (0, 7, 14)  # Heal, Lightning and Sight exercise all three orbital paths.
MASK = sum(1 << power for power in POWERS)
START = "relic_start.cfg"
GO = "relic_go.cfg"
DROP = "relic_drop.cfg"
JOIN = f"""set ui_spectate Spectate
waitMsec 9500
set ui_spectate Play
waitMsec 3500
openq4_reportMPState
echo RELIC_READY
exec {GO}
"""
TAKE = ["set in_movementProbe _forward", "waitMsec 380", 'set in_movementProbe ""',
        "waitMsec 1100", "viewpos", "echo RELIC_WALKED", f"exec {DROP}"]


def fixture_map(title):
    stem = "pit_mp_contact" if title == "jk3" else "pit_mp"
    source = net.RUNTIME / "jkx/maps" / title / f"{stem}.map"
    data = source.read_bytes()
    if data.count(f'"title" "{title}"'.encode()) != 1:
        raise ValueError(f"Unexpected Pit worldspawn in {source}")
    # The Outcast prediction arsenal explicitly disables special rules.
    data = data.replace(b'"predictionArsenal" "1"', b"")
    if b"predictionArsenal" in data or b"arena_relic" in data:
        raise ValueError(f"Unexpected Pit rules in {source}")
    # Both starts look toward the same pickup group, independent of the
    # randomized spawn order. The observer remains at their start.
    for index, (y, angle, yaw) in enumerate(((-1128, 90, 31.6), (-1032, 270, -31.6))):
        start = f'"name" "duel_start_{index}"\n"origin" "312 {y} 216"\n"angle" "{angle}"'
        data = data.replace(b"\r\n", b"\n")
        if data.count(start.encode()) != 1:
            raise ValueError(f"Unexpected Pit starts in {source}")
        data = data.replace(start.encode(), start.replace(f'"{angle}"', f'"{yaw}"').encode())
    data += b"""
{
"classname" "func_static"
"name" "relic_pad"
"origin" "390 -1080 176"
"solid" "1"
"mins" "-110 -96 0"
"maxs" "120 96 16"
}
"""
    for power, x in zip(POWERS, (372, 390, 408), strict=True):
        directory = net.RUNTIME / f"jkx/models/{title}/deployables"
        for kind in ("pickup", "orbit"):
            if not (directory / f"{kind}{power}.md3").is_file():
                raise FileNotFoundError(f"Refresh {title} via stage_jk2_bots.py --deployables-only")
        data += f"""
{{
"classname" "arena_relic"
"name" "test_relic_{power}"
"title" "{title}"
"arena_power" "{power}"
"count" "{power}"
"model" "models/{title}/deployables/pickup{power}.md3"
"origin" "{x} -1080 224"
}}
""".encode()
    return source, data


def prepare(cleanup, title):
    source, data = fixture_map(title)
    arena = f"{title}/pit_mp_relic"
    for role in ("server", "client1", "client2"):
        root = net.OUT / role / "jkx"
        if not root.is_dir():
            raise FileNotFoundError(f"Missing existing isolated profile {root}")
        files = {f"maps/{arena}.map": data}
        for suffix in (".cm", ".proc"):
            files[f"maps/{arena}{suffix}"] = source.with_suffix(suffix).read_bytes()
        if role != "server":
            files[START] = JOIN.encode()
            for gate in (GO, DROP):
                files[gate] = f"waitMsec 100\nexec {gate}\n".encode()
                if (root / gate).with_suffix(".tmp").exists():
                    raise FileExistsError((root / gate).with_suffix(".tmp"))
        for key, payload in files.items():
            dest = root / key
            dest.parent.mkdir(parents=True, exist_ok=True)
            with dest.open("xb") as stream:
                cleanup.callback(dest.unlink, missing_ok=True)
                stream.write(payload)
    return arena


def visible(viewer):
    # The owner's own first-person surface is suppressed, while client 2's
    # view ID (2) is not. Both clients must actually submit all three pairs.
    return re.compile(rf"JKX_ORBIT event=show slot=0 held={MASK} submitted={MASK} suppress=1 viewer={viewer}\b")


def verify(authority, clients):
    events = re.findall(r"JKX_RELIC event=(take|drop) slot=0 power=(\d+)\b", authority)
    if (len(events) < 6 or sorted(events[:3]) != sorted(("take", str(i)) for i in POWERS)
            or sorted(events[3:6]) != sorted(("drop", str(i)) for i in POWERS)):
        raise AssertionError(f"Unexpected carrier pickup/death sequence {events}")
    for viewer, client in enumerate(clients):
        show = visible(viewer).search(client)
        if not show or "JKX_ORBIT event=clear slot=0" not in client[show.end():]:
            raise AssertionError(f"Missing held mask, render submissions or subsequent removal on client {viewer}")


def run(args, title):
    common = dict(r_renderApi="vulkan", developer=1, com_showFPS=1, com_showLightCount=1, net_forceDrop=0,
                  net_clientServerTimeout=240, net_serverClientTimeout=240, si_managedMatch=0, si_arenaCampaign=0)
    with ExitStack() as cleanup:
        arena = prepare(cleanup, title)
        jobs = []
        try:
            settings = dict(common, net_port=28990, net_serverDedicated=1, si_pure=0, si_maxPlayers=4,
                            si_warmup=0, si_minPlayers=2, si_timeLimit=0, bot_minPlayers=0, bot_enable=0,
                            g_mapRotation=0, g_mapQueue=0, g_mapPick=0, si_mapCycle=arena, si_jkRules=1,
                            g_maxHolocronCarry=3, g_weaponDisable=0)
            server, authority = net.launch(args, "server", settings, ["+spawnServer", arena])
            jobs.append(server)
            net.position_server_console(server, args.x)
            net.wait(server, authority, "Server spawned on port 28990", timeout=420)
            net.wait(server, authority, " entities spawned, ", timeout=420)
            clients = []
            for slot in range(2):
                role = f"client{slot + 1}"
                settings = dict(common, net_port=28991 + slot, ui_name=role, ui_autoJoin=1, ui_spectate="Play",
                                net_forceLatency=args.latency, g_autoExecAfterMapLoad=START,
                                g_autoExecAfterMapLoadDelayMs=1000)
                client, path = net.launch(args, role, settings, ["+connect", "127.0.0.1:28990"])
                jobs.append(client)
                net.wait(client, path, "RELIC_READY", timeout=300, server=server)
                clients.append((client, path))
            owner, path = clients[0]
            write_script(path.parent.parent / GO, TAKE)
            net.wait(owner, path, "RELIC_WALKED", server=server)
            for viewer, (client, log) in enumerate(clients):
                net.wait(client, log, visible(viewer), server=server)
            write_script(path.parent.parent / DROP, ["kill", "waitMsec 1400", "echo RELIC_DIED"])
            net.wait(owner, path, "RELIC_DIED", server=server)
            for client, log in clients:
                net.wait(client, log, "JKX_ORBIT event=clear slot=0", server=server)
            verify(authority.read_text(errors="replace"), [log.read_text(errors="replace") for _, log in clients])
            print(f"{title} passed carrier mask {MASK}, owner and peer submissions, death drops and cleanup")
        finally:
            for job in reversed(jobs):
                if job.poll() is None:
                    job.kill()
                job.wait()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--title", choices=("jk2", "jk3"), help="Default runs both titles")
    parser.add_argument("--x", type=int, default=3840)
    parser.add_argument("--latency", type=int, default=100)
    parser.set_defaults(lock=None, hud=None, hud_arena=False, deploy=False, packs=False, empty=False,
                        charge_guard=False, kick=False)
    options = parser.parse_args()
    options.q4 = options.q4.resolve()
    for target in ([options.title] if options.title else ("jk2", "jk3")):
        run(options, target)
