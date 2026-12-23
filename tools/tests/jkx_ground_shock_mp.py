"""Fire a real DEMP2 bolt and charged shell at unmanned Academy ground mounts."""

import argparse
from contextlib import ExitStack
from pathlib import Path
import re

import jkx_mp_prediction as net


ARENA = "jk3/pit_mp_ground_shock"
START = "ground_shock.cfg"
TARGETS = {"swoop": ("swoop", "VH_SPEEDER"), "walker": ("atst_vehicle", "VH_WALKER")}
REPORT = "openq4_reportMPState\nopenq4_reportMPWorld shock_target"
HIT = re.compile(
    r"JKX_VEHICLE_DEMP actor=(\d+) type=(\w+) phase=(\w+) now=(\d+) before=(-?\d+) until=(\d+) name=shock_target\b"
)


def commands():
    # The charged shell must find an expired timer, even if the primary
    # impact took the full four seconds. Keep the player still throughout.
    return f"""waitMsec 9000
set ui_spectate Play
waitMsec 3500
set in_movementProbe _forward
waitMsec 250
set in_movementProbe ""
waitMsec 750
_impulse6
waitMsec 1800
echo SHOCK_BEGIN
{REPORT}
viewpos
set in_presentationViewProbeAttack 1
waitMsec 125
set in_presentationViewProbeAttack 0
waitMsec 2000
{REPORT}
waitMsec 3200
set in_presentationViewProbeZoom 1
waitMsec 870
set in_presentationViewProbeZoom 0
waitMsec 2500
{REPORT}
echo SHOCK_DONE
"""


def overlay(cleanup, family):
    profile, _ = TARGETS[family]
    source = net.RUNTIME / "jkx/maps/jk3/pit_mp_contact.map"
    data = source.read_bytes()
    data, removed = re.subn(rb'\{[^{}]*"name" "duel_start_1"[^{}]*\}', b"", data)
    if (removed != 1 or data.count(b'"title" "jk3"') != 1 or data.count(b'"angle" "90"') != 1
            or data.count(b'"origin" "312 -1128 216"') != 1):
        raise ValueError("Unexpected Academy contact fixture")
    # Keep the pickup beyond the initial spawn and walk into it after joining. The hover pad places the speeder's
    # 32-unit hull across the standing shot line above the 192-unit floor.
    model = net.store_pickups()["weapon_demp2"]
    top = 207 if family == "swoop" else 192
    height = top + (24 if family == "swoop" else 3)
    # Shoot into the walker's body above the gap between its legs.
    rise = 128 if family == "walker" else 0
    data = data.replace(b'"origin" "312 -1128 216"', f'"origin" "312 -1128 {216 + rise}"'.encode())
    data = data.replace(b'"angle" "90"', b'"angle" "0"') + f"""
{{
"classname" "arena_pickup"
"name" "shock_weapon"
"arena_item" "weapon_demp2"
"model" "{model}"
"spawnflags" "1"
"origin" "388 -1128 {216 + rise}"
"no_respawn" "1"
}}
{{
"classname" "func_static"
"name" "firing_step"
"origin" "390 -1128 {176 + rise}"
"solid" "1"
"mins" "-110 -64 0"
"maxs" "44 64 16"
}}
{{
"classname" "func_static"
"name" "shock_pad"
"origin" "578 -1128 {top - 16}"
"solid" "1"
"mins" "-144 -144 0"
"maxs" "144 144 16"
}}
{{
"classname" "jk3_vehicle_{profile}"
"name" "shock_target"
"origin" "578 -1128 {height}"
"angle" "0"
"trace_vehicle" "1"
"neverDormant" "1"
}}
""".encode("ascii")
    for role in ("server", "client1"):
        root = net.OUT / role / "jkx"
        if not root.is_dir():
            raise RuntimeError(f"Missing isolated profile {root}")
        for suffix in (".map", ".cm", ".proc"):
            path = (root / "maps" / ARENA).with_suffix(suffix)
            path.parent.mkdir(parents=True, exist_ok=True)
            with path.open("xb") as stream:
                cleanup.callback(path.unlink, missing_ok=True)
                stream.write(data if suffix == ".map" else source.with_suffix(suffix).read_bytes())
        if role == "client1":
            cfg = root / START
            with cfg.open("x", encoding="ascii") as stream:
                cleanup.callback(cfg.unlink, missing_ok=True)
                stream.write(commands())


def verify(family, server, client):
    _, vehicle = TARGETS[family]
    if not re.search(r"JKX_RESERVE slot=0 item=weapon_demp2 before=\d+ after=\d+ owned=1", server):
        raise AssertionError("Server did not grant the DEMP2 pickup")
    if re.search(r"mount \d+ shock_target driver ", server):
        raise AssertionError("Target acquired a pilot")
    window = client.partition("SHOCK_BEGIN")[2].partition("SHOCK_DONE")[0]
    if "Renderer API: vulkan" not in client or len(re.findall(r"MP_LOCAL client=0 .*? spectating=0", window)) != 3:
        raise AssertionError("Missing Vulkan client or active shooter")
    for role, data in (("authority", server), ("client", window)):
        shots = re.findall(r"JKX_SHOT slot=0 frame=\d+ weapon=(\d+) alt=(\d) cost=(\d+)", data)
        if shots != [("6", "0", "8"), ("6", "1", "6")] or "JKX_DRAIN slot=0 weapon=6 " not in data:
            raise AssertionError((role, "expected primary and charged DEMP2 shots", shots))
    samples = re.findall(
        r'MP_WORLD entity=(\d+) name=shock_target type=jkxMount .*?health=(-?\d+) origin="(\S+) (\S+) (\S+)"',
        window)
    health = [int(row[1]) for row in samples]
    # The stock 80-point swoop is destroyed by the overlapping pulse.
    if len(samples) != 3 or not health[0] > health[1] > health[2] >= 0:
        raise AssertionError(("missing replica hull damage", samples))
    if (family == "swoop" and health != [80, 45, 0]) or (family == "walker" and health[2] == 0):
        raise AssertionError(("missing replica hull damage", samples))
    rows = HIT.findall(server)
    if not rows or len({row[0] for row in samples + rows}) != 1 or any(row[1] != vehicle for row in rows):
        raise AssertionError(("actor mismatch", samples, rows))
    events = [(phase, int(now), int(before), int(until)) for _, _, phase, now, before, until in rows]
    direct = ["damage", "impact"] if family == "swoop" else ["damage"]
    pulses = events[len(direct):]
    if ([row[0] for row in events[:len(direct)]] != direct or not pulses
            or any(row[0] != "pulse" for row in pulses)):
        raise AssertionError(("unexpected event sequence", events))
    _, start, before, base = events[0]
    if before >= start or not 3000 <= base - start <= 4000:
        raise AssertionError(("base shock duration", events))
    deadline = base
    if family == "swoop":
        _, impact, previous, deadline = events[1]
        if (impact != start or previous != base
                or not min(base + 200, start + 4000) <= deadline <= min(base + 500, start + 4000)):
            raise AssertionError(("speeder extension", events))
    _, pulse, previous, until = pulses[0]
    if previous != deadline or pulse <= deadline or not 3000 <= until - pulse <= 4000:
        raise AssertionError(("pulse did not renew expired shock", events))
    # MP deliberately overlaps successive radius bands. A second touch
    # within the same pulse must not extend or reroll its active deadline.
    if any(not pulse <= tick < until or old != until or new != until for _, tick, old, new in pulses[1:]):
        raise AssertionError(("overlapping pulse renewed active shock", events))
    print(family, "entity", samples[0][0], "health", health, "events", events, flush=True)


def run(args, family):
    common = dict(r_renderApi="vulkan", developer=1, com_showFPS=1, com_showLightCount=1, net_forceDrop=0,
                  net_clientServerTimeout=240, net_serverClientTimeout=240)
    with ExitStack() as cleanup:
        overlay(cleanup, family)
        jobs = []
        try:
            settings = dict(common, net_port=28990, net_serverDedicated=1, si_pure=0, si_maxPlayers=4,
                            si_warmup=0, si_minPlayers=2, si_timeLimit=0, bot_minPlayers=0,
                            g_mapRotation=0, g_mapQueue=0, g_mapPick=0, si_mapCycle=ARENA)
            server, log = net.launch(args, "server", settings, ["+spawnServer", ARENA])
            jobs.append(server)
            net.position_server_console(server, args.x)
            net.wait(server, log, "Server spawned on port 28990", timeout=420)
            net.wait(server, log, " entities spawned, ", timeout=420)
            settings = dict(common, net_port=28991, ui_name="client1", ui_autoJoin=1, ui_spectate="Play",
                            net_forceLatency=args.latency, g_autoExecAfterMapLoad=START,
                            g_autoExecAfterMapLoadDelayMs=500)
            client, path = net.launch(args, "client1", settings, ["+connect", "127.0.0.1:28990"])
            jobs.append(client)
            net.wait(client, path, "SHOCK_DONE", timeout=420, server=server)
            verify(family, log.read_text(errors="replace"), path.read_text(errors="replace"))
        finally:
            for job in reversed(jobs):
                if job.poll() is None:
                    job.kill()
                job.wait()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--family", choices=TARGETS, help="Defaults to both targets in separate sessions")
    parser.add_argument("--x", type=int, default=3840)
    parser.add_argument("--latency", type=int, default=100)
    parser.set_defaults(lock=None, hud=None, hud_arena=False, deploy=False, packs=False, empty=False,
                        charge_guard=False, kick=False)
    options = parser.parse_args()
    options.q4 = options.q4.resolve()
    for selected in ([options.family] if options.family else TARGETS):
        run(options, selected)
