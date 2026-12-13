"""Run two native bot slots against the staged Imperial Labs trail."""
import argparse
import math
import re
import time
from pathlib import Path

from jkx_mp_prediction import RUNTIME, launch, position_server_console, wait


def check_trace(text, source):
    roster = (RUNTIME / "jkx/def/jk2mp_roster.def").read_text(encoding="ascii")
    names = set(re.findall(r'entityDef "jk2mp_bot_([^"]+)"', roster))
    assert len(names) == 28 and "@STOPHERE" not in names
    assert not re.search(r"WARNING: .*file def/jk2mp_roster.def", text)
    joined = re.findall(r"addbot: '([^']+)' joined as client", text)
    assert len(set(joined)) >= 2 and set(joined) <= names, joined
    items = [dict(re.findall(r'"([^"]+)"\s+"([^"]*)"', block))
             for block in re.findall(r"\{([^{}]+)\}", source) if '"arena_item"' in block]
    assert len(items) == len({row["q3_source_entity"] for row in items}) == 36
    assert len({row["arena_item"] for row in items}) == 15
    assert all(row["classname"] == "arena_pickup" and float(row["respawn"]) > 0 for row in items)
    starts = re.findall(r"JKX_FFA_START slot=(\d+) life=(\d+) weapons=(\d+) ammo=(\d+)", text)
    assert len({slot for slot, *_ in starts}) >= 2, starts
    assert all(int(bits) in (5, 4097) and ammo == "100" for _, _, bits, ammo in starts), starts
    rows = [dict(re.findall(r'"([^"]+)"\s+"([^"]*)"', block))
            for block in re.findall(r"\{([^{}]+)\}", source)
            if '"bot_waypoint"' in block]
    assert len(rows) == 214 and f"JK2MP bot trail: {len(rows)} waypoints" in text
    assert "LightGrid setup for maps/jk2/ffa_raven used packed data" in text
    assert len(re.findall(r"addbot: .* joined as client \d+", text)) == 2
    assert "rvNavMesh:" in text
    assert "ERROR:" not in text
    # The fixture expects the original trail topology and reads coordinates from the map.
    points = {row["name"]: row for row in rows}
    assert len(points) == len(rows)
    assert sum("target" in row for row in rows) == 213
    assert sum(sum(bool(re.fullmatch(r"target\d+", k)) for k in row) for row in rows) == 282
    assert sum(bool(int(row["flags"]) & 65536) for row in rows) == 10
    for i in range(len(rows)):
        assert points[f"wp_{i}"].get("target") == (f"wp_{i+1}" if i < 213 else None)
    origins = [tuple(map(float, points[f"wp_{i}"]["origin"].split())) for i in range(len(rows))]
    cumulative = [0.0]
    for a, b in zip(origins, origins[1:]):
        cumulative.append(cumulative[-1] + math.dist(a, b))
    choices = re.findall(r"JK2MP bot (\d+) trail (\d+) -> (\d+) weight (\d+)", text)
    if not choices:
        raise AssertionError("Neither bot accepted an authored idle goal")
    eligible = {}
    for line in text.splitlines():
        search = re.search(r"JKX_BOT_SEARCH slot=(\d+)", line)
        if search:
            eligible[search[1]] = []
        candidate = re.search(r"JKX_BOT_ELIGIBLE slot=(\d+) wp=(\d+) item=(\w+)", line)
        if candidate:
            slot, wp, kind = candidate.groups()
            assert any(row["arena_item"] == kind and
                       math.dist(origins[int(wp)], tuple(map(float, row["origin"].split()))) < 64
                       for row in items)
            eligible.setdefault(slot, []).append(int(wp))
        decision = re.search(r"JK2MP bot (\d+) trail (\d+) -> (\d+) weight (\d+)", line)
        if not decision:
            continue
        slot, current, target, weight = decision.groups()
        def score(i):
            penalty = int(abs(cumulative[i] - cumulative[int(current)])) // 10000
            return int(float(points[f"wp_{i}"]["weight"]) - penalty)
        best = max(eligible.pop(slot), key=score)
        assert (int(target), int(weight)) == (best, score(best)), (slot, current, target, weight)
    print("Authored goal requests", choices[:8])
    for match in re.finditer(r"JK2MP bot (\d+) trail \d+ -> (\d+) weight \d+", text):
        slot, target = match.groups()
        x, y, z = origins[int(target)]
        segment = text[match.end():].split(f"JK2MP bot {slot} trail", 1)[0]
        positions = re.findall(rf"JKX_MOVE client={slot} life=(\d+) .*? z=(-?[\d.]+) .*? x=(-?[\d.]+) y=(-?[\d.]+)", segment)
        if positions:
            gaps = [math.dist((float(px), float(py), float(pz)), (x, y, z - 24))
                    for life, pz, px, py in positions if life == positions[0][0]]
            print(f"Bot {slot} to {target} gap {gaps[0]:.1f}, closest {min(gaps):.1f}")
    for slot in (0, 1):
        samples = re.findall(rf"JKX_MOVE client={slot} life=(\d+) .*? x=(-?[\d.]+) y=(-?[\d.]+)", text)
        ranges = []
        for life in {s[0] for s in samples}:
            positions = [(float(x), float(y)) for l, x, y in samples if l == life]
            ranges.append(max(math.dist(positions[0], xy) for xy in positions))
        if not ranges or max(ranges) < 128:
            raise AssertionError(f"Bot {slot} failed to move")
        print(f"Bot {slot} max XY displacement in one life {max(ranges):.1f}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--x", type=int, required=True)
    args = parser.parse_args()
    args.hud_arena = "ffa_raven"
    args.hud = "ffa"
    args.lock = args.deploy = args.packs = args.empty = args.charge_guard = args.kick = False
    options = dict(net_port=28990, net_serverDedicated=1, si_pure=0, si_maxPlayers=4, si_warmup=0,
                   bot_enable=1, bot_minPlayers=2, bot_debug=1, g_mapRotation=0, g_mapQueue=0, g_mapPick=0)
    server, log = launch(args, "server", options, ["+spawnServer", "jk2/ffa_raven"])
    try:
        position_server_console(server, args.x)
        wait(server, log, "Server spawned on port 28990", timeout=180)
        wait(server, log, "joined as client 1", timeout=60)
        if server.poll() is not None:
            raise RuntimeError(log)
        time.sleep(25)
        if server.poll() is not None:
            raise RuntimeError(log)
        check_trace(log.read_text(errors="replace"), (RUNTIME / "jkx/maps/jk2/ffa_raven.map").read_text())
    finally:
        if server.poll() is None:
            server.terminate()
            server.wait(timeout=10)


if __name__ == "__main__":
    main()
