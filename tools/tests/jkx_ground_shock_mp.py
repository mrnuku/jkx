# Copyright (C) 2026 JKX
"""Fire a real DEMP2 bolt and charged shell at Academy ground mounts."""

import argparse
from contextlib import ExitStack
from pathlib import Path
import re

import jkx_mp_prediction as net
from mp_round_remote_smoke import write_script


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


def overlay(cleanup, family, occupied, pause, reboard):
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
    roles = ["server", "client1"]
    if occupied:
        roles.append("client2")
        # Give the driver a clear level Use ray and room to accelerate.
        data = data.replace(b'"maxs" "144 144 16"', b'"maxs" "850 144 16"')
        if family == "swoop":
            data = data.replace(b'"mins" "-144 -144 0"', b'"mins" "-32 -144 0"')
            data = data.replace(b'"maxs" "44 64 16"', b'"maxs" "156 64 16"')
        else:
            data = data.replace(b'"maxs" "44 64 16"', b'"maxs" "140 64 16"')
        start = 518 if family == "swoop" else 500
        data += (f'{{\n"classname" "info_player_deathmatch"\n"name" "pilot_start"\n'
                 f'"origin" "{start} -1128 {216 + rise}"\n"angle" "0"\n}}\n').encode()
    if reboard and family == "swoop":
        # The side exit leaves the original driver outside Use range. Two
        # players face the hull from opposite ends of the same firing step.
        data = re.sub(rb'"origin" "312 -1128 216"\s+"angle" "0"',
                      b'"origin" "518 -1148 216"\n"angle" "18.435"', data)
        data = data.replace(b'"origin" "518 -1128 216"\n"angle" "0"',
                            b'"origin" "518 -1108 216"\n"angle" "-18.435"')
        if data.count(b'"origin" "518 -11') != 2:
            raise ValueError("Missing converging starts")
    if pause:
        # The match rules require declared DM support before entering GAMEON.
        definition = net.RUNTIME / "jkx/def/jk3_pit_mp_ground_shock.def"
        with definition.open("x", encoding="ascii") as stream:
            cleanup.callback(definition.unlink, missing_ok=True)
            stream.write(f'mapDef {ARENA} {{\n"name" "Pit MP"\n"DM" "1"\n}}\n')
    for role in roles:
        root = net.OUT / role / "jkx"
        if not root.is_dir():
            raise RuntimeError(f"Missing isolated profile {root}")
        for suffix in (".map", ".cm", ".proc"):
            path = (root / "maps" / ARENA).with_suffix(suffix)
            path.parent.mkdir(parents=True, exist_ok=True)
            with path.open("xb") as stream:
                cleanup.callback(path.unlink, missing_ok=True)
                stream.write(data if suffix == ".map" else source.with_suffix(suffix).read_bytes())
    install_scripts(cleanup, roles, occupied, pause)


def install_scripts(cleanup, roles, occupied, pause):
    for role in roles:
        root = net.OUT / role / "jkx"
        if pause and role == "server":
            cfg = root / GATE
            with cfg.open("x", encoding="ascii") as stream:
                cleanup.callback(cfg.unlink, missing_ok=True)
                stream.write(POLL)
        elif occupied and role != "server":
            scripts = [(START, JOIN), (GATE, POLL), (WAIT_GATE, f"waitMsec 100\nexec {WAIT_GATE}\n")]
            if pause:
                scripts.append(("ground_live.cfg", "waitMsec 100\nexec ground_live.cfg\n"))
            for name, body in scripts:
                cfg = root / name
                with cfg.open("x", encoding="ascii") as stream:
                    cleanup.callback(cfg.unlink, missing_ok=True)
                    stream.write(body)
        elif role == "client1":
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


GATE = "ground_gate.cfg"
WAIT_GATE = "ground_wait.cfg"
POLL = f"waitMsec 100\nexec {GATE}\n"
JOIN = f"""set ui_spectate Spectate
waitMsec 9500
set ui_spectate Play
waitMsec 3500
{REPORT}
echo SEAT_READY
exec {GATE}
"""


def occupied_run(args, family, jobs, authority, common):
    server = jobs[0]
    clients = []
    for slot in range(2):
        role = f"client{slot + 1}"
        settings = dict(common, net_port=28991 + slot, ui_name=role, ui_autoJoin=1, ui_spectate="Play",
                        net_forceLatency=args.latency, g_autoExecAfterMapLoad=START,
                        g_autoExecAfterMapLoadDelayMs=1000)
        client, path = net.launch(args, role, settings, ["+connect", "127.0.0.1:28990"])
        jobs.append(client)
        net.wait(client, path, "SEAT_READY", timeout=240, server=server)
        clients.append((client, path))

    if args.pause:
        # GAMEON respawns both players and may exchange their start points.
        net.wait(server, authority, "MP match phase: 2 -> 3", timeout=35)
        for job, path in clients:
            write_script(path.parent.parent / GATE, ["waitMsec 1600", REPORT, "echo LIVE_START",
                                                      "exec ground_live.cfg"])
            net.wait(job, path, "LIVE_START", server=server, timeout=15)

    def step(slot, lines, marker):
        job, path = clients[slot]
        write_script(path.parent.parent / ("ground_live.cfg" if args.pause else GATE), [*lines, f"echo {marker}", f"exec {WAIT_GATE}"])
        net.wait(job, path, marker, server=server)

    if family == "outcast":
        # Pit MP grants its prediction arsenal. No Academy mounts or pickups.
        step(0, ["_impulse6", "waitMsec 2000"], "ARMED_CHECK")
        shooter, path = clients[0]
        write_script(path.parent.parent / WAIT_GATE, [
            "set in_presentationViewProbeAttack 1", "waitMsec 1100",
            "set in_presentationViewProbeAttack 0", "openq4_reportMPWorld player1",
            "waitMsec 9000", "echo RELEASE_DONE",
        ])
        net.wait(server, authority, "JKX_SHOT slot=0", timeout=10, poll_interval=0.01)
        write_script(authority.parent.parent / GATE, [
            "pause", "waitMsec 1800", "openq4_reportMPState", "timein",
            "waitMsec 5500", "openq4_reportMPState", "echo FREEZE_DONE",
        ])
        net.wait(server, authority, "FREEZE_DONE", timeout=20)
        net.wait(shooter, path, "RELEASE_DONE", timeout=20, server=server)
        client = path.read_text(errors="replace").split("ARMED_CHECK", 1)[-1]
        host = authority.read_text(errors="replace")
        if not re.search(r"MP_WORLD .*? frozen=1 ", client):
            raise AssertionError("Outcast release outside timeout")
        if re.findall(r"MP_STATE .*? phase=3 .*? pause=(\d+)", host) != ["2", "0"]:
            raise AssertionError("Outcast match did not pause and resume")
        for log in (host, client):
            shots = re.findall(r"JKX_SHOT slot=0 frame=\d+ weapon=6 alt=0 cost=8 remaining=(\d+)", log)
            if shots != ["292"]:
                raise AssertionError(("Outcast DEMP2 through timeout", shots))
        print("Outcast server and shooter released with 292 cells")
        return

    # Admission and respawn may randomize which client got the closer start.
    positions = []
    for slot, (_, path) in enumerate(clients):
        data = path.read_text(errors="replace")
        if not re.search(rf"MP_LOCAL client={slot} .*? spectating=0", data):
            raise AssertionError(("not in play", slot))
        positions.append(float(re.findall(rf"MP_POSE slot={slot} .*?origin=([-\d.]+)", data)[-1]))
    print(family, "starts", positions, flush=True)
    pilot = positions.index(max(positions))
    shooter = 1 - pilot
    if args.reboard and family == "swoop":
        if positions != [518, 518]:
            raise AssertionError(("unexpected swoop starts", positions))
        step(shooter, ["_impulse1", "waitMsec 1800"], "NEXT_DRIVER")
    elif not positions[shooter] < 350 < positions[pilot]:
        raise AssertionError(("unexpected starts", positions))
    step(pilot, ["_impulse1", "waitMsec 1800", "set in_movementProbe _use", "waitMsec 192",
                 'set in_movementProbe ""', "waitMsec 2500", REPORT], "BOARD_CHECK")
    net.wait(server, authority, "shock_target driver ", timeout=5)
    if not re.search(r"mount \d+ shock_target driver ", authority.read_text(errors="replace")):
        raise AssertionError("Server rejected Use")
    if args.reboard:
        return check_reboard(family, pilot, server, authority, clients)
    step(shooter, ["set in_movementProbe _forward", "waitMsec 250", 'set in_movementProbe ""',
                   "waitMsec 750", "_impulse6", "waitMsec 1800", REPORT], "ARMED_CHECK")
    # Exercise packet loss on impact or immediately after the timeout.
    drive = ["set net_forceDrop 100", "net_forceDrop", "waitMsec 320", "set net_forceDrop 0",
             "net_forceDrop", "waitMsec 420", "set in_movementProbe _forward"]
    if family == "walker":
        drive.extend(["waitMsec 500", "set in_presentationViewProbeAttack 1"])
    drive += ["waitMsec 4400", 'set in_movementProbe ""', "set in_presentationViewProbeAttack 0",
              "waitMsec 950", REPORT, "echo SHOCK_DONE"]
    fire = ["set in_presentationViewProbeAttack 1", "waitMsec 125", "set in_presentationViewProbeAttack 0",
            "waitMsec 6400", REPORT, "echo SHOCK_DONE"]
    if args.pause:
        # Keep the pilot still until the competitive timeout and countdown end.
        fire[3] = "waitMsec 14800"
    if args.pause_on_hit:
        # Keep attack down across the freeze boundary. Release during the
        # timeout so the first live input has no preceding button edge.
        fire[1] = "waitMsec 1100"
        fire.insert(3, REPORT)
    write_script(clients[shooter][1].parent.parent / WAIT_GATE, fire)
    if args.pause:
        net.wait(server, authority, HIT, timeout=10, poll_interval=0.01)
        write_script(authority.parent.parent / GATE, [
            # Let the server receive the release after the 125 ms trigger pulse.
            *([] if args.pause_on_hit else ["waitMsec 350"]),
            "echo FREEZE_BEGIN", REPORT, "pause", "waitMsec 350", REPORT,
            "waitMsec 1450", REPORT, "timein", "waitMsec 700", REPORT,
            "waitMsec 4600", REPORT, "echo FREEZE_DONE",
        ])
        net.wait(server, authority, "FREEZE_DONE", timeout=20)
    write_script(clients[pilot][1].parent.parent / WAIT_GATE, drive)
    for job, path in clients:
        net.wait(job, path, "SHOCK_DONE", server=server)
    verify_occupied(family, pilot, authority.read_text(errors="replace"),
                    [path.read_text(errors="replace") for _, path in clients], args.pause, args.pause_on_hit)


def check_reboard(family, pilot, server, authority, clients):
    # The walker exits facing the hull. The swoop uses the second player.
    candidate = pilot if family == "walker" else 1 - pilot
    driver = clients[pilot][1].parent.parent
    job, path = clients[candidate]
    write_script(driver / "ground_live.cfg", ["waitMsec 100", "exec ground_live.cfg"])
    write_script(driver / WAIT_GATE, [
        "set in_movementProbe _use", "waitMsec 80", 'set in_movementProbe ""',
        "waitMsec 100", "exec ground_live.cfg",
    ])
    net.wait(server, authority, "shock_target released force=0", poll_interval=0.01, timeout=6)
    write_script(authority.parent.parent / GATE, [
        "echo EMPTY_BEGIN", REPORT, "pause", "waitMsec 350", REPORT,
        "waitMsec 1450", REPORT, "timein", "waitMsec 700", REPORT, "echo EMPTY_COUNTDOWN",
        "waitMsec 4600", REPORT, "echo EMPTY_DONE",
    ])
    net.wait(server, authority, "EMPTY_COUNTDOWN", timeout=10)
    # Start holding Use during the countdown, through the first live second.
    gate = "ground_live.cfg" if candidate == pilot else WAIT_GATE
    write_script(path.parent.parent / gate, [
        "waitMsec 3600", "set in_movementProbe _use", "waitMsec 1950",
        'set in_movementProbe ""', "waitMsec 2800", REPORT, "echo REBOARD_DONE",
    ])
    net.wait(job, path, "REBOARD_DONE", timeout=20, server=server)
    verify_reboard(family, pilot, candidate, authority.read_text(errors="replace"),
                   [log.read_text(errors="replace") for _, log in clients])


def verify_reboard(family, pilot, candidate, host, clients):
    if "EMPTY_BEGIN" not in host or "EMPTY_DONE" not in host:
        raise AssertionError("Missing server pause window")
    interval = host.split("EMPTY_BEGIN", 1)[1].split("EMPTY_DONE", 1)[0]
    states = re.findall(r"MP_STATE time=(\d+) .*? phase=3 .*? pause=(\d+)", interval)
    if [v for _, v in states] != ["0", "2", "2", "3", "0"]:
        raise AssertionError(("timeout failed", states))
    left = re.findall(r"mount (\d+) shock_target released force=(\d+)", host)
    mounts = re.findall(r"mount (\d+) shock_target driver player(\d+)", host)
    denies = re.findall(r"reboardBlocked (\d+) shock_target driver player(\d+) until=(\d+)", host)
    print(family, "exit", left, "admitted", mounts, "first and last denial", denies[:1], denies[-1:])
    if len(left) != 1 or left[0][1] != "0" or [int(slot) - 1 for _, slot in mounts] != [pilot, candidate]:
        raise AssertionError("Unexpected driver handoff")
    after = [(int(t), int(end)) for t, slot, end in denies
             if int(slot) == candidate + 1 and int(t) > int(states[3][0])]
    if len(after) < 2 or any(t >= end or end != after[0][1] for t, end in after):
        raise AssertionError(("missing cooldown rejection", after))
    deadline = after[0][1]
    shift = deadline - int(left[0][0]) - 1000
    # timein follows the third sample and starts a five-second countdown.
    # The next 16 ms simulation frame consumes the transition.
    elapsed = int(states[2][0]) + 5000 - int(states[0][0])
    accepted = int(mounts[-1][0])
    if abs(shift - elapsed) > 16 or not deadline <= accepted <= deadline + 112:
        raise AssertionError(("re-entry deadline", shift, elapsed, accepted, deadline))
    if any("Renderer API: vulkan" not in log for log in clients):
        raise AssertionError("Missing Vulkan client")
    if any(int(t) > accepted for _, _, t, *_ in GROUND.findall(clients[1 - candidate])):
        raise AssertionError("Observer still predicting the mount")
    for label, log in (("authority", host), ("candidate", clients[candidate])):
        if not any(int(slot) == candidate and int(t) > accepted for _, slot, t, *_ in GROUND.findall(log)):
            raise AssertionError(("second driver failed to control vehicle", label))
    print("frozen", shift, "ms, admitted", accepted - deadline, "ms after expiry")


GROUND = re.compile(
    r"JKX_GROUND actor=(\d+) pilot=(\d+) time=(\d+) until=(\d+) forward=(-?\d+) "
    r"fire=(\d+) speed=([-\d.]+) yaw=([-\d.]+)"
)


def verify_occupied(family, pilot, server, clients, pause=False, release=False):
    rows = HIT.findall(server)
    phases = ["damage", "impact"] if family == "swoop" else ["damage"]
    if [row[2] for row in rows] != phases:
        raise AssertionError(("expected one primary hit", rows))
    actor = rows[0][0]
    start, before, base = map(int, rows[0][3:])
    until = int(rows[-1][-1])
    if (before >= start or not 3000 <= base - start <= 4000
            or any(row[:2] != (actor, TARGETS[family][1]) for row in rows)):
        raise AssertionError(("incorrect vehicle or deadline", rows))
    if family == "swoop" and (int(rows[1][3]) != start or int(rows[1][4]) != base
                              or not min(base + 200, start + 4000) <= until <= min(base + 500, start + 4000)):
        raise AssertionError(("bad extension", rows))
    if len(re.findall(rf"JKX_SHOT slot={1 - pilot} frame=\d+ weapon=6 alt=0 cost=8 ", server)) != 1:
        raise AssertionError("Expected one shooter command to produce a DEMP2 shot")
    # A recovered speeder can reach the course wall before the final
    # replica report. Account only for separately logged world damage.
    impacts = re.findall(r"impactMP (\d+) shock_target target=4094 .*?damage=(\d+) health=", server)
    collision = sum(int(damage) for tick, damage in impacts if int(tick) > start)
    if release:
        shooter = clients[1 - pilot].split("ARMED_CHECK", 1)[-1]
        if not re.search(r"MP_WORLD .*? frozen=1 ", shooter):
            raise AssertionError("Trigger release missed the frozen interval")
        for log in (server, shooter):
            shots = re.findall(rf"JKX_SHOT slot={1 - pilot} frame=\d+ weapon=6 alt=0 cost=8 remaining=(\d+)", log)
            if shots != ["92"]:
                raise AssertionError(("expected one DEMP2 shot through timeout", shots))
    for slot, data in enumerate(clients):
        health = re.findall(rf"MP_WORLD entity={actor} name=shock_target type=jkxMount .*?health=(\d+)", data)
        extra = int(release and slot != pilot)
        if ("Renderer API: vulkan" not in data or len(health) != (4 if pause else 3) + extra
                or int(health[-2 - extra]) - int(health[-1]) != 35 + collision):
            raise AssertionError(("unexpected replica health", health))
    if GROUND.search(clients[1 - pilot]) or not re.search(
            r'"net_forceDrop" is:"100".*?"net_forceDrop" is:"0"', clients[pilot], re.S):
        raise AssertionError("Wrong predictor or packet loss sequence")

    def commands(data):
        # Replayed commands replace earlier predictions for the same tick.
        return {int(t): (int(d), int(f), int(b), float(s), float(y))
                for a, p, t, d, f, b, s, y in GROUND.findall(data) if a == actor and int(p) == pilot}

    authority = commands(server)
    predicted = commands(clients[pilot])
    if pause:
        if "FREEZE_BEGIN" not in server or "FREEZE_DONE" not in server:
            raise AssertionError("Missing server timeout")
        window = server.split("FREEZE_BEGIN", 1)[1].split("FREEZE_DONE", 1)[0]
        states = re.findall(r"MP_STATE time=(\d+) .*? phase=(\d+) .*? pause=(\d+)", window)
        print("pause", states, flush=True)
        if [row[2] for row in states] != ["0", "2", "2", "3", "0"] or any(row[1] != "3" for row in states):
            raise AssertionError(("pause transitions", states))
        frozen = re.findall(rf'MP_WORLD entity={actor} .*?frozen=1 .*?(health=.*)', window)
        if len(frozen) != 3 or len(set(frozen)) != 1:
            raise AssertionError(("mount changed during pause", frozen))
        if any(int(states[1][0]) <= t <= int(states[3][0]) for t in authority):
            raise AssertionError("Pilot input executed while frozen")
        left = max(t for t in authority if t < int(states[1][0]))
        right = min(t for t in authority if t > int(states[3][0]))
        shifted = authority[right][0]
        print("gap", left, right, until, shifted, flush=True)
        if abs((shifted - until) - (right - left - 16)) > 16 or shifted <= right:
            raise AssertionError("Shock time elapsed during timeout")
        until = shifted
    active = [t for t, cmd in authority.items() if start < t < until and cmd[1] > 0]
    resumed = [t for t, cmd in authority.items() if t >= until and cmd[1] > 0]
    for ticks in (active, resumed):
        if len(ticks) < 10 or any(authority[t][0] != until for t in ticks):
            raise AssertionError(("missing drive or deadline", ticks[:3], rows))
        common = [t for t in ticks if t in predicted]
        matches = [t for t in common if authority[t] == predicted[t]]
        print(family, pilot, start, until, "matched", len(matches), "overlap", len(common), "ticks", len(ticks))
        # Allow a one-tick input edge or correction, never a sustained mismatch.
        if len(matches) < 10 or any(a not in matches and b not in matches for a, b in zip(ticks, ticks[1:])):
            raise AssertionError(("no convergence", ticks[-1], predicted.get(ticks[-1]), authority[ticks[-1]]))
    peak = max(authority[t][3] for t in active)
    recovered = max(authority[t][3] for t in resumed)
    if family == "walker":
        shots = [int(t) for t in re.findall(r"vehicleShot (\d+) shock_target ", server)]
        if (peak != 175 or recovered <= peak or not any(authority[t][2] for t in active)
                or any(start < t < until for t in shots) or not any(t >= until for t in shots)):
            raise AssertionError(("walker throttle or fire gate", peak, recovered, shots))
    elif not (0 < peak < 1 and recovered > 1 and any(authority[t][4] for t in active)):
        raise AssertionError(("missing speeder disruption", peak, recovered))


def run(args, family):
    common = dict(r_renderApi="vulkan", developer=1, com_showFPS=1, com_showLightCount=1, net_forceDrop=0,
                  net_clientServerTimeout=240, net_serverClientTimeout=240)
    with ExitStack() as cleanup:
        arena = ARENA
        if family == "outcast":
            arena = "jk2/pit_mp"
            install_scripts(cleanup, ("server", "client1", "client2"), True, True)
        else:
            overlay(cleanup, family, args.occupied, args.pause, args.reboard)
        jobs = []
        try:
            settings = dict(common, net_port=28990, net_serverDedicated=1, si_pure=0, si_maxPlayers=4,
                            si_warmup=0, si_minPlayers=2, si_timeLimit=0, bot_minPlayers=0,
                            g_mapRotation=0, g_mapQueue=0, g_mapPick=0, si_mapCycle=arena)
            startup = ["+spawnServer", arena]
            if args.pause:
                settings.update(si_warmup=1, si_useReady=0, g_doWarmup=0, si_countDown=4, si_fragLimit=10, bot_enable=0)
                common.update(ui_ready="Ready")
                startup.extend(["+exec", GATE])
            server, log = net.launch(args, "server", settings, startup)
            jobs.append(server)
            net.position_server_console(server, args.x)
            net.wait(server, log, "Server spawned on port 28990", timeout=420)
            net.wait(server, log, " entities spawned, ", timeout=420)
            if args.occupied:
                return occupied_run(args, family, jobs, log, common)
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
    parser.add_argument("--occupied", action="store_true")
    parser.add_argument("--family", choices=TARGETS, help="Defaults to both targets in separate sessions")
    parser.add_argument("--x", type=int, default=3840)
    parser.add_argument("--latency", type=int, default=100)
    parser.set_defaults(lock=None, hud=None, hud_arena=False, deploy=False, packs=False, empty=False,
                        charge_guard=False, kick=False)
    parser.add_argument("--pause", action="store_true", help="Freeze an occupied mount after impact")
    parser.add_argument("--pause-on-hit", action="store_true", help="Request the timeout before waiting for trigger release")
    parser.add_argument("--outcast-release", action="store_true", help="Check shared trigger release on JK2 Pit MP")
    parser.add_argument("--reboard", action="store_true", help="Hold Use after a vacated-seat timeout")
    options = parser.parse_args()
    if options.reboard:
        if options.outcast_release or options.pause_on_hit:
            parser.error("--reboard is separate from fire tests")
        options.pause = True
    if options.outcast_release:
        options.family = "outcast"
        options.pause = True
    if options.pause_on_hit:
        options.pause = True
    if options.pause:
        options.occupied = True
    options.q4 = options.q4.resolve()
    for selected in ([options.family] if options.family else TARGETS):
        run(options, selected)
