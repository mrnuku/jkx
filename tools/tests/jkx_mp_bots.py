# Copyright (C) 2026 JKX
"""Run named or automatically populated bots on staged Raven and Academy trails."""
import argparse
from collections import Counter
import filecmp
import json
import math
import re
import struct
import time
from pathlib import Path

from jkx_mp_prediction import OUT, RUNTIME, check_pickup_joints, launch, position_server_console, wait


def check_gait(text, bots):
    rows = re.findall(r"JKX_GAIT slot=(\d+) time=(\d+) forward=(-?\d+) right=(-?\d+) ground=(\d) "
                      r"speed=([\d.]+) legs=(\S+) frame=(\d+)", text)
    coast = stops = wraps = 0
    for slot in range(bots):
        samples = [row for row in rows if int(row[0]) == slot]
        assert samples, slot
        for a, b in zip(samples, samples[1:]):
            if int(b[1]) - int(a[1]) != 16 or a[4] != "1" or b[4] != "1":
                continue
            if a[6] not in ("BOTH_RUN1", "BOTH_RUN2", "BOTH_RUNBACK1"):
                continue
            if a[6] == b[6] and int(a[7]) == (10 if a[6] == "BOTH_RUNBACK1" else 26) and b[7] == "1":
                wraps += 1
            if b[2:4] != ("0", "0"):
                continue
            if float(b[5]) >= 5:
                assert not b[6].startswith("BOTH_WALK"), (a, b)
                coast += int(a[6] == b[6])
            else:
                stops += int(b[6].startswith(("BOTH_STAND", "BOTH_SABER")))
    print("Gait wraps, coasting ticks, stops", wraps, coast, stops)
    assert wraps and coast and stops


def check_destinations(text):
    deadlines = {}
    goals = {}
    switches = {}
    touches = resumes = drops = follows = 0
    for line in text.splitlines():
        if match := re.match(r"JKX_FFA_START slot=(\d+)", line):
            deadlines.pop(match[1], None)
            goals.pop(match[1], None)
            switches.pop(match[1], None)
        elif match := re.match(r"JKX_BOT_SEARCH slot=(\d+) time=(\d+)", line):
            assert int(match[2]) > deadlines.get(match[1], 0), line
        elif match := re.match(r"JKX_BOT_DROP slot=(\d+) wp=(\d+) reason=(\d+) time=(\d+) seen=(\d+) travel=(\d+)", line):
            slot, _, reason, now, seen, travel = match.groups()
            assert reason in ("1", "2", "3", "4")
            if reason == "1":
                assert int(seen) < int(now) <= int(travel), line
            elif reason == "2":
                assert int(travel) < int(now), line
            else:
                # Shield-ignore allows equality. Destination-grab requires strict expiry.
                deadlines[slot] = max(deadlines.get(slot, 0), int(now) + (4999 if reason == "3" else 10000))
                goals.pop(slot, None)
            drops += 1
        elif match := re.match(r"JK2MP bot (\d+) trail \d+ -> (\d+)", line):
            goals[match[1]] = match[2]
        elif match := re.match(r"JKX_BOT_FOLLOW slot=(\d+) target=(\d+) destination=(\d+) time=(\d+)", line):
            # A grudge or leader order can replace an idle goal without
            # another item search. Only an explicit assignment authorizes it.
            slot, target, destination, now = match.groups()
            assert slot != target and int(now) > switches.get(slot, 0), line
            switches[slot] = int(now) + 5000
            goals[slot] = destination
            follows += 1
        elif match := re.match(r"JKX_BOT_RESTORE slot=(\d+) destination=(\d+)", line):
            goals[match[1]] = match[2]
        elif match := re.match(r"JKX_BOT_RESUME slot=(\d+) from=\d+ destination=(\d+)", line):
            assert goals.get(match[1]) == match[2], line
            resumes += 1
        elif match := re.match(r"JKX_BOT_TOUCH slot=(\d+) wp=(\d+) distance=([\d.]+) time=(\d+) next=(\d+)", line):
            slot, wp, distance, now, deadline = match.groups()
            assert float(distance) <= 32 and int(deadline) - int(now) in (500, 3500), line
            deadlines[slot] = int(deadline)
            goals.pop(slot, None)
            touches += 1
    if "JKX_BOT_SEARCH slot=" in text and not re.search(r"JKX_BOT_SEARCH slot=\d+ time=\d+", text):
        raise AssertionError("Missing destination trace. Rebuild and stage jkx-mod.")
    print(f"Destination touches {touches}, resumed routes {resumes}, dropped points {drops}, follow orders {follows}")


def check_item_poses(remote):
    check_pickup_joints(remote)
    samples = {}
    for line in remote.splitlines():
        if line.startswith("JKX_ITEM_POSE "):
            row = dict(part.split("=", 1) for part in line.split()[1:])
            samples.setdefault(row["id"], []).append(row)
    still = set()
    spinning = set()
    offsets = {"item_seeker": 5, "item_shield": 2, "item_medpak_instant": 2,
               "item_shield_lrg_instant": 7, "item_binoculars": 2}
    for rows in samples.values():
        if len(rows) < 2:
            continue
        first, last = rows[:2]
        kind = first["item"]
        if first["support"] != "1" or last["support"] != "1":
            continue
        if kind.startswith("weapon_") or kind == "item_force_boon":
            delta = (float(last["yaw"]) - float(first["yaw"])) % 360
            elapsed = int(last["tick"]) - int(first["tick"])
            assert abs((delta - elapsed * 360 / 2048 + 180) % 360 - 180) < 1, rows
            spinning.add(kind)
        else:
            assert first["yaw"] == last["yaw"], rows
            assert all(abs(float(r["offset"]) - offsets.get(kind, 0)) < 0.1 for r in rows), rows
            still.add(kind)
    print("Stationary pickups", sorted(still), "rotating pickups", sorted(spinning))
    assert still and spinning, samples


def check_trace(text, source, count=2, aliases=None):
    roster = (RUNTIME / "jkx/def/jk2mp_roster.def").read_text(encoding="ascii")
    names = set(re.findall(r'entityDef "jk2mp_bot_([^"]+)"', roster))
    assert len(names) == 28 and "@STOPHERE" not in names
    assert not re.search(r"WARNING: .*file def/jk2mp_roster.def", text)
    assert "file sound/jk2mp_voices.sndshd" not in text and "No multiplayer voice" not in text
    joined = re.findall(r"addbot: '([^']+)' joined as client", text)
    if aliases:
        assert joined == [f"Alias{i}" for i in range(count)], joined
        joined = aliases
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
    assert len(re.findall(r"addbot: .* joined as client \d+", text)) == count
    assert "rvNavMesh:" in text
    assert "ERROR:" not in text
    # The fixture expects the original trail topology and reads coordinates from the map.
    points = {row["name"]: row for row in rows}
    assert len(points) == len(rows)
    assert sum("target" in row for row in rows) == 213
    assert sum(sum(bool(re.fullmatch(r"target\d+", k)) for k in row) for row in rows) == 282
    assert "JK2MP bot shortcuts: 282" in text
    assert "extra commands were ignored" not in text
    assert sum(bool(int(row["flags"]) & 65536) for row in rows) == 10
    for i in range(len(rows)):
        assert points[f"wp_{i}"].get("target") == (f"wp_{i+1}" if i < 213 else None)
    origins = [tuple(map(float, points[f"wp_{i}"]["origin"].split())) for i in range(len(rows))]
    legs = []
    for i, (start, end) in enumerate(zip(origins, origins[1:])):
        a, b = points[f"wp_{i}"], points[f"wp_{i + 1}"]
        if (a.get("sourceTarget") == b["name"] and a.get("sourceOrigin") == a["origin"]
                and b.get("sourceOrigin") == b["origin"] and float(a.get("disttonext", -1)) >= 0):
            legs.append(float(a["disttonext"]))
        else:
            legs.append(math.dist(start, end))

    def single(number):
        return struct.unpack("f", struct.pack("f", number))[0]

    def trail_distance(start: int, end: int) -> float:
        forbidden = 0x8000 if start < end else 0x4000
        distance = 0.0
        for i in range(min(start, end), max(start, end)):
            if int(points[f"wp_{i}"]["flags"]) & forbidden:
                return -1.0
            distance = single(distance + single(legs[i]))
        return distance

    shortcuts = {}
    for slot, current, via, destination, now in re.findall(
            r"JKX_BOT_SHORTCUT slot=(\d+) from=(\d+) via=(\d+) destination=(\d+) time=(\d+)", text):
        point = points[f"wp_{current}"]
        assert any(point.get(f"target{i}") == f"wp_{via}" and int(point.get(f"forceJump{i}", 0)) <= 3
                   for i in range(1, 33))
        # Compare in neighbor order. An intermediate -1 can make a later
        # edge win even when it would lose against the original distance.
        neighbors = [(int(point[f"target{i}"][3:]), int(point.get(f"forceJump{i}", 0)))
                     for i in range(1, 33) if f"target{i}" in point]

        def winner(rank, avoided):
            selected = int(current)
            best = trail_distance(selected, int(destination))
            for neighbor, required in neighbors:
                if neighbor == avoided or required > rank:
                    continue
                remaining = trail_distance(neighbor, int(destination))
                if best == -1 or remaining < single(best - 64):
                    best, selected = remaining, neighbor
            return selected

        # The trace does not include effective rank or the failed leg.
        # Require a legal winner under at least one such combination.
        assert any(winner(rank, avoided) == int(via)
                   for avoided in [-1, *(n for n, _ in neighbors)] for rank in range(4)), (
            current, via, destination, neighbors)
        shortcuts[slot, now] = int(current), int(via), int(destination)
    steps = re.findall(r"JKX_BOT_STEP slot=(\d+) from=(\d+) to=(\d+) distance=([\d.]+) "
                       r"destination=(-?\d+) time=(\d+)", text)
    if not steps:
        raise AssertionError("No ordered waypoint touches")
    for slot, current, following, distance, destination, now in steps:
        index, other = int(current), int(following)
        assert abs(index - other) == 1 and float(distance) <= 32
        assert 0 <= other < len(rows)
        if (slot, now) in shortcuts:
            # WPTouchRoutine changes the cursor but retains the direction
            # from before the shortcut, even when it overshoots the goal.
            origin, via, target = shortcuts[slot, now]
            assert (index, int(destination)) == (via, target)
            assert other == via + (1 if origin < target else -1)
        elif int(destination) >= 0:
            assert abs(other - int(destination)) < abs(index - int(destination))
    print("Ordered legs", len(steps))
    # Measure restarts separately from normal changes of direction.
    recent = {}
    longest = 0
    for slot, current, other, now in re.findall(
            r"JKX_BOT_STEP slot=(\d+) from=(\d+) to=(\d+) .*? time=(\d+)", text):
        key = slot, current, other
        recent[key] = [t for t in recent.get(key, []) if int(now) - t <= 2500] + [int(now)]
        longest = max(longest, len(recent[key]))
    print("Maximum same directed leg in 2500 ms", longest)
    choices = re.findall(r"JK2MP bot (\d+) trail (\d+) -> (\d+) weight (\d+)", text)
    if not choices:
        raise AssertionError("Neither bot accepted an authored idle goal")
    # CalculateWeightGoals replaces stored trail weights after matching the
    # authored pickup. Health and instant armor never become idle goals.
    goal_weights = {
        "weapon_blaster": 3, "weapon_bowcaster": 4, "weapon_repeater": 6, "weapon_flechette": 8,
        "ammo_blaster": 3, "ammo_metallic_bolts": 3, "ammo_powercell": 3, "item_force_boon": 5,
        "item_medpac": 2, "item_seeker": 2, "item_sentry_gun": 2, "item_shield": 2,
    }
    # Raven reserves 214 inhibited waypoint slots before these items.
    # Require the entire weighted set even when no waypoint is in sight.
    expected = Counter(row["arena_item"] for row in items if row["arena_item"] in goal_weights)
    bindings = re.findall(r"JKX_BOT_BIND item=(\w+) wp=(-?\d+) weight=(\d+)", text)
    observed = Counter(kind for kind, _, _ in bindings)
    assert not expected - observed, expected - observed
    for kind, point, weight in bindings:
        assert int(weight) == goal_weights[kind] and -1 <= int(point) < len(rows)
    for slot, random, now, until in re.findall(
            r"JKX_BOT_RANDOM slot=(\d+) random=(\d+) time=(\d+) until=(\d+)", text):
        assert random in ("0", "1") and 5000 <= int(until) - int(now) <= 15000, slot
    eligible = {}
    for line in text.splitlines():
        search = re.search(r"JKX_BOT_SEARCH slot=(\d+)", line)
        if search:
            eligible[search[1]] = {}
        candidate = re.search(r"JKX_BOT_ELIGIBLE slot=(\d+) wp=(\d+) item=(\w+) weight=(\d+)", line)
        if candidate:
            slot, wp, kind, value = candidate.groups()
            assert int(value) == goal_weights[kind], candidate.groups()
            assert any(row["arena_item"] == kind and
                       abs(origins[int(wp)][2] - float(row["origin"].split()[2])) < 15 and
                       math.dist(origins[int(wp)], tuple(map(float, row["origin"].split()))) < 64
                       for row in items)
            assert int(wp) not in eligible[slot]
            eligible[slot][int(wp)] = goal_weights[kind]
        decision = re.search(r"JK2MP bot (\d+) trail (\d+) -> (\d+) weight (\d+)", line)
        if not decision:
            continue
        slot, current, target, weight = decision.groups()
        scores = {}
        for index, value in eligible.pop(slot).items():
            distance = trail_distance(int(current), index)
            if distance >= 0:
                scores[index] = value - int(distance) // 10000
        best = max(scores, key=scores.get)
        assert scores[best] > 0 and (int(target), int(weight)) == (best, scores[best]), (
            slot, current, target, weight, scores)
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
    for slot in range(count):
        samples = re.findall(rf"JKX_MOVE client={slot} life=(\d+) .*? x=(-?[\d.]+) y=(-?[\d.]+)", text)
        ranges = []
        for life in {s[0] for s in samples}:
            positions = [(float(x), float(y)) for l, x, y in samples if l == life]
            ranges.append(max(math.dist(positions[0], xy) for xy in positions))
        if not ranges or max(ranges) < 128:
            raise AssertionError(f"Bot {slot} failed to move")
        print(f"Bot {slot} max XY displacement in one life {max(ranges):.1f}")


def route_fixture(mode):
    """Keep the compiled arena. Give only the isolated server synthetic waypoint flags."""
    source = (RUNTIME / "jkx/maps/jk2/ffa_raven.map").read_text()
    depth = points = 0
    entities = []
    for line in source.splitlines():
        line = line.strip()
        if line == "{":
            depth += 1
            if depth == 1:
                entities.append([])
        elif line == "}":
            depth -= 1
        elif depth == 1 and line.startswith('"'):
            if line.startswith('"flags"') and '"classname" "bot_waypoint"' in entities[-1]:
                flags = int(line.split('"')[3])
                bit = {"stand": 0x800, "crouch": 0x2000, "blocked": 0x1000, "jump": 0, "hazard": 0, "shield": 0}[mode]
                line = f'"flags" "{flags | bit}"'
                points += 1
            entities[-1].append(line)
    assert depth == 0 and points == 214 and '"classname" "worldspawn"' in entities[0]
    if mode == "shield":
        starts = [fields for fields in entities if '"classname" "info_player_deathmatch"' in fields]
        entities = [fields for fields in entities if fields not in starts]
        entities.extend(starts[:2])
        start = starts[1]
        origin = next(line for line in start if line.startswith('"origin"'))
        start[start.index(origin)] = '"origin" "-1385 1459 24"'
        point = next(fields for fields in entities if '"name" "wp_6"' in fields)
        point[:] = [field for field in point if not re.match(r'"target\d+', field)]
        entities.append(['"classname" "portable_shield_mp"', '"name" "test_field"',
                         '"origin" "-1346 1460 1"'])
    if mode == "hazard":
        starts = [fields for fields in entities if '"classname" "info_player_deathmatch"' in fields]
        entities = [fields for fields in entities if fields not in starts]
        for index, y in enumerate((896, 1088)):
            fields = starts[index]
            origin = next(line for line in fields if line.startswith('"origin"'))
            fields[fields.index(origin)] = f'"origin" "-1344 {y} 24"'
            entities.append(fields)
            entities.append(['"classname" "arena_pickup"', f'"name" "test_sentry_{index}"',
                             '"arena_item" "item_sentry_gun"', '"model" "psgun"',
                             f'"origin" "-1344 {y} 0"', '"respawn" "60"'])
    if mode == "jump":
        waypoints = [fields for fields in entities if '"classname" "bot_waypoint"' in fields]
        first, second = waypoints[:2]
        first[first.index('"flags" "0"')] = '"flags" "16"'
        origin = next(line for line in first if line.startswith('"origin"'))
        first[first.index(origin)] = origin.rsplit(" ", 1)[0] + ' 153.125"'
        second.append('"forceJump1" "999"')
    return "".join("{\n" + "\n".join(fields) + "\n}\n" for fields in entities)


def check_route_fixture(text, mode):
    assert "Entity string: replaced with" in text and "ERROR:" not in text
    if mode == "shield":
        assert "JKX_SHIELD_FIELD" in text
        drop = re.search(r"JKX_BOT_DROP slot=(\d+) wp=7 reason=3 time=(\d+)", text)
        assert drop, "Expected shield interception on the 6 to 7 leg"
        slot, now = drop.groups()
        assert re.search(rf"JKX_BOT_STEP slot={slot} from=6 to=7 ", text[:drop.start()])
        reverse = re.search(rf"JKX_BOT_STEP slot={slot} from=6 to=5 .*destination=-1 time=(\d+)", text[drop.end():])
        search = re.search(rf"JKX_BOT_SEARCH slot={slot} time=(\d+)", text[drop.end():])
        assert reverse and search and int(now) < int(reverse[1]) < int(now) + 5000 <= int(search[1])
        print("Shield interception, reversal and search", now, reverse[1], search[1])
        return
    if mode == "hazard":
        events = re.findall(r"JKX_BOT_ESCAPE slot=(\d+) danger=jkxPortableSentry from=(\d+) to=(\d+) "
                            r"stored=(-?\d+) time=(\d+) hold=(\d+) reverse=(\d+)", text)
        assert events, "No sentry evasion"
        for slot, start, end, stored, now, hold, reverse in events:
            assert int(hold) - int(now) == 1500
            if start != end:
                assert abs(int(start) - int(end)) == 1 and 500 <= int(reverse) - int(now) <= 1000
        assert any(start != end and re.search(
            rf"JKX_BOT_STEP slot={slot} from={end} to={2 * int(end) - int(start)} .*destination=-1 ",
            text) for slot, start, end, *_ in events), "No escape continued along the reversed trail"
        print("Hazard avoidance", events[:6])
        return
    if mode == "jump":
        assert "JK2MP bot automatic jump exclusions: 1\n" in text
        assert "JK2MP bot shortcuts: 282" in text and "Invalid bot shortcut" not in text
        return
    if mode == "blocked":
        drops = re.findall(r"JKX_BOT_DROP slot=(\d+) wp=(\d+) reason=2 time=(\d+)", text)
        assert drops, "Expected a travel timeout during the forced platform wait"
        for slot, point, now in drops:
            resumed = re.search(rf"JKX_BOT_RESUME slot={slot} from=(\d+) .*time={now}\b", text)
            assert resumed and resumed[1] != point, (slot, point, now)
            step = re.search(rf"JKX_BOT_STEP slot={slot} from={resumed[1]} to=(\d+) .*time=(\d+)",
                             text[resumed.end():])
            assert step and step[1] != point and int(step[2]) > int(now), (slot, point, now)
        print("Timed out", drops[:6])
        return
    camps = re.findall(r"JKX_BOT_CAMP slot=(\d+) wp=(\d+) face=(\d+) crouch=(\d+) time=(\d+) until=(\d+)", text)
    assert camps, "No ranged bot entered the camp"
    points = dict(re.findall(r'"name" "wp_(\d+)"\s+"origin" "([^"]+)"',
                             (RUNTIME / "jkx/maps/jk2/ffa_raven.map").read_text()))
    aligned = expired = 0
    last_tick = max(int(frame) for frame in re.findall(r"JKX_MOVE client=\d+ life=\d+ frame=(\d+)", text)) * 16
    for slot, point, face, crouch, now, until in camps:
        assert abs(int(point) - int(face)) == 1 and int(face) > 0
        assert int(crouch) == (mode == "crouch") and 30000 <= int(until) - int(now) < 45000
        if last_tick > int(until) + 32:
            interruptions = re.findall(rf"JKX_BOT_TARGET slot={slot} target=\d+ react=\d+ time=(\d+)", text)
            if not any(int(now) <= int(t) <= int(until) for t in interruptions):
                exits = re.findall(rf"JKX_BOT_(?:STEP|SHORTCUT) slot={slot} from={point} .*?time=(\d+)", text)
                assert any(0 < int(t) - int(until) <= 16 for t in exits), (slot, point, until)
                expired += 1
        tx, ty, _ = map(float, points[face].split())
        px, py, _ = map(float, points[point].split())
        for frame, up, x, y, yaw in re.findall(
                rf"JKX_MOVE client={slot} life=\d+ frame=(\d+) .*? up=(-?\d+) .*? x=(-?[\d.]+) y=(-?[\d.]+) yaw=(-?[\d.]+)", text):
            if not int(now) + 3000 < int(frame) * 16 < int(until):
                continue
            x, y = float(x), float(y)
            delta = math.degrees(math.atan2(ty - y, tx - x)) - float(yaw)
            if math.hypot(px - x, py - y) < 64 and abs(math.remainder(delta, 360)) < 5 and int(up) == -127 * int(crouch):
                aligned += 1
                break
    assert aligned, "No camp reached the requested facing and movement input"
    print("Aligned camps", aligned, "natural exits", expired)
    print("Camps", camps[:6])


def check_team_targets(text, bots):
    """Use the team at acquisition, including changes across native match restarts."""
    teams = {}
    enemies = 0
    for line in text.splitlines():
        if spawn := re.match(r"JKX_LOADOUT slot=(\d+) .* team=([01])", line):
            teams[int(spawn[1])] = int(spawn[2])
        elif target := (re.match(r"JKX_BOT_TARGET slot=(\d+) target=(\d+) ", line)
                        or re.match(r"JKX_BOT_NOTICE slot=(\d+) source=(\d+) ", line)):
            actor, other = map(int, target.groups())
            if actor not in teams or other not in teams or teams[actor] == teams[other]:
                raise RuntimeError(f"Bad team selection {line} with {teams}")
            enemies += 1
    if not enemies or sorted(teams.get(slot, -1) for slot in range(bots)) != [0, 0, 1, 1]:
        raise RuntimeError(f"Incomplete Team FFA evidence: {teams}, {enemies} acquisitions")
    return enemies


def check_academy_profiles(names, expected, authority, peer, team_game):
    """Match network definitions with the selected roster, even for shared meshes."""
    if len(names) != expected or len(set(names)) != expected:
        raise RuntimeError(f"Unexpected Academy roster: {names}")
    defs = RUNTIME / "jkx/def"
    profiles = (defs / "jk3mp_roster.def").read_text(encoding="ascii")
    for slot, name in enumerate(names):
        key = name.replace(" ", "_")
        block = re.search(rf'entityDef "jk3mp_bot_{re.escape(key)}"\s*{{([^}}]*)}}', profiles)
        if not block:
            raise RuntimeError(f"Missing profile {name}")
        fields = dict(re.findall(r'^"([^"]+)" "([^"]*)"', block[1], re.M))
        if fields["bot_name"] != name:
            raise RuntimeError(f"Inconsistent roster identity for {name}")
        stem = fields["bot_model"].lower()
        skin = "default"
        if team_game:
            teams = re.findall(rf"JKX_LOADOUT slot={slot} .* team=([01])", authority)
            if not teams:
                raise RuntimeError(f"No team assignment for {name}")
            skin = ("red", "blue")[int(teams[-1])]
        body = f"JKX_BOT_BODY slot={slot} def=player_bot_jk3_{key.lower()} model=mp3bot_{stem}_"
        hilts = f'JKX_HILTS slot={slot} primary={fields["saber1"]} secondary={fields["saber2"]} '
        for text in (authority, peer):
            if text is not None and team_game:
                applied = re.findall(rf"JKX_PLAYER_BODY slot={slot} model=(\S+) voice=(\S+) joints=(\d+)", text)
                target = (f"mp3bot_{stem}_{skin}_model", f"jk3mp/voice/{key}/death", "54")
                if not applied or applied[-1] != target:
                    raise RuntimeError(f"Incorrect final team binding for {name}: {applied} vs {target}")
            # Server Spawn precedes the team assignment. Validate the final
            # JKX_PLAYER_BODY above and keep the initial identity check separate.
            initial = "(?:red|blue|default)" if team_game else "default"
            binding = rf"{re.escape(body)}{initial}_model voice=jk3mp/voice/{re.escape(key)}/death"
            if text is not None and (not re.search(binding, text) or hilts not in text):
                raise RuntimeError(f"Missing {body} or {hilts} on {'server' if text is authority else 'client'}")
        if f"JKX_LOADOUT slot={slot} " not in authority or f"JKX_FFA_START slot={slot} " not in authority:
            raise RuntimeError(f"Missing accepted player inventory for {name}")
        print("Academy roster", slot, name, fields["saber1"], fields["saber2"])


def check_command_use(text, bots):
    seen = set()
    outcomes = set()
    slots = set()
    for match in re.finditer(r"JKX_BOT_USE slot=(\d+) frame=(\d+) time=(\d+) deadline=(\d+) roll=(\d+) use=(\d+)", text):
        slot, frame, now, deadline, roll, use = map(int, match.groups())
        if (slot, frame) in seen or deadline >= now or not 1 <= roll <= 10 or use != int(roll < 5):
            raise AssertionError(match.group())
        seen.add((slot, frame))
        slots.add(slot)
        outcomes.add(use)
    if len(slots) != bots or outcomes != {0, 1}:
        raise AssertionError((slots, outcomes))
    return len(seen)


def roster_commands(args):
    if args.aliases:
        return "".join(f'addbot "{name}" {2.25 + slot * 0.5} free 0 "Alias{slot}"\n'
                       for slot, name in enumerate(args.names))
    if args.names:
        return "".join(f'addbot "{name}" 3\n' for name in args.names)
    if args.observe:
        # Both titles count the observer toward bot_minPlayers.
        # Bare addbot uses the same roster selection without making bot
        # slots depend on when the observer connects.
        return "addbot\n" * args.bots
    return ""


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--x", type=int, required=True)
    parser.add_argument("--bots", type=int, choices=(2, 3, 4), default=2)
    parser.add_argument("--seconds", type=int, default=25)
    parser.add_argument("--academy", action="store_true", help="Check Academy bot profiles on FFA2")
    modes = parser.add_mutually_exclusive_group()
    modes.add_argument("--duel", action="store_true", help="Check Academy duelists on Duel8")
    modes.add_argument("--power-duel", action="store_true", help="Check Academy one-against-two targeting")
    modes.add_argument("--ctf", action="store_true", help="Check flag assignments on Academy CTF1")
    modes.add_argument("--team", action="store_true", help="Check Team FFA target selection on Academy FFA2")
    parser.add_argument("--observe", action="store_true")
    parser.add_argument("--duel-death", action="store_true",
                        help="After a Duel8 observer joins, kill the first bot and check the replicated hilt sound")
    parser.add_argument("--gait", action="store_true", help="Release bot input twice to check gait recovery")
    parser.add_argument("--route-fixture", choices=("stand", "crouch", "blocked", "jump", "hazard", "shield"))
    parser.add_argument("--latency", type=int, choices=(0, 100, 150), default=0)
    parser.add_argument("--quick-bots", action="store_true", help="Exercise the Create Server roster on the two FFA arenas")
    parser.add_argument("--names", nargs="+")
    parser.add_argument("--command-use", action="store_true", help="Check nearby use rolls at command publication")
    parser.add_argument("--aliases", action="store_true", help="Check fractional skill and alternate display names")
    args = parser.parse_args()
    if args.aliases and not args.names:
        parser.error("--aliases requires explicit --names")
    built = RUNTIME.parent / "builddir/jkx/game_x64.dll"
    if built.is_file() and not filecmp.cmp(built, RUNTIME / "jkx/game_x64.dll", shallow=False):
        raise RuntimeError("The JKX DLL differs from builddir/jkx. Stage jkx-mod before running bots.")
    if args.academy and (args.route_fixture or args.gait):
        parser.error("Raven-specific probes require an Outcast arena")
    name_pattern = r"[a-zA-Z0-9_-]+(?: [a-zA-Z0-9_-]+)*" if args.academy else r"[a-zA-Z0-9_-]+"
    if args.names and (len(args.names) != args.bots or not all(re.fullmatch(name_pattern, n) for n in args.names)):
        parser.error("Provide one roster name per bot")
    arena = "jk3/ffa2" if args.academy else "jk2/ffa_raven"
    if args.ctf:
        arena = "jk3/ctf1"
    duel = args.duel or args.power_duel
    if duel:
        if not args.academy or args.bots != (3 if args.power_duel else 2):
            parser.error("Use --academy with two Duel bots or three Power Duel bots")
        arena = "jk3/duel8"
    elif args.bots == 3:
        parser.error("Three bots require --power-duel")
    args.hud_arena = arena.split("/")[1]
    args.hud = "ffa"
    args.lock = args.deploy = args.packs = args.empty = args.charge_guard = args.kick = False
    if args.duel_death and not (args.duel and args.observe and args.seconds >= 12):
        parser.error("--duel-death requires --academy --duel --observe and at least 12 seconds")
    roster = roster_commands(args)
    # The server-info fixture shares this isolated profile and archives
    # weapon/Force masks. Start each arena with retail FFA availability.
    options = dict(d_ai=2, g_weaponDisable=0, g_forcePowerDisable=0, g_forceBasedTeams=0, g_maxForceRank=6,
                   net_port=28990, net_serverDedicated=1, si_pure=0, si_maxPlayers=args.bots + 2, si_timeLimit=0, si_fragLimit=999, si_warmup=0,
                   bot_enable=1, bot_minPlayers=0 if roster else args.bots, bot_chat=1, bot_debug=3 if args.command_use else 1,
                   g_mapRotation=0, g_mapQueue=0, g_mapPick=0)
    if args.team or args.ctf:
        if not args.academy or args.bots != 4:
            parser.error("Team modes require --academy --bots 4")
        options.update(si_gameType="CTF" if args.ctf else "Team DM", si_teamDamage=0, g_forceBasedTeams=1)
    if duel:
        options.update(si_gameType="Duel", si_powerDuel=int(args.power_duel), g_duelWeaponDisable=1 << 4,
                       si_spectators=1, si_autoJoin=0, si_allowNoHumans=1, si_teamDamage=0, duel_fraglimit=10, si_fragLimit=10, g_gameReviewPause=5)
    commands = ["+spawnServer", arena]
    if args.quick_bots:
        if roster or args.gait or args.route_fixture or duel or args.team or args.ctf or args.bots != 2:
            parser.error("--quick-bots needs two FFA bots without other roster options")
        # Leave the first red slot open. A three-seat draft must include
        # blue two and exclude red two, even though it has a valid name.
        options.update(si_maxPlayers=3, bot_minPlayers=0, g_spSkill=3,
                       ui_blueteam1=2, ui_redteam1=1, ui_blueteam2=5, ui_redteam2=4)
        commands.append("quickBots")
        args.names = ["Alora", "Galak Fyarr"] if args.academy else ["Desann", "Reborn"]
    if args.gait:
        if args.names or args.route_fixture or args.seconds < 16:
            parser.error("--gait requires automatic population, no route fixture and at least 16 seconds")
        cfg = OUT / "server/jkx/ffa_gait.cfg"
        cfg.parent.mkdir(exist_ok=True, parents=True)
        cfg.write_text("waitMsec 5000\nbot_pause 1\nwaitMsec 1600\nbot_pause 0\n" * 2)
        commands += ["+exec", cfg.name]
    if roster:
        cfg = OUT / "server/jkx/ffa_roster.cfg"
        cfg.parent.mkdir(exist_ok=True, parents=True)
        delay = 4500 if args.route_fixture == "hazard" else 1000
        cfg.write_text(f"waitMsec {delay}\n" + roster)
        if args.duel_death:
            pump = cfg.with_name("bot_duel_pump.cfg")
            action = cfg.with_name("bot_duel_death.cfg")
            action.write_text("// Waiting for observer\n")
            pump.write_text("waitMsec 250\nexec bot_duel_death.cfg\nvstr botDuelPump\n")
            with cfg.open("a") as stream:
                stream.write('set botDuelPump "exec bot_duel_pump.cfg"\nvstr botDuelPump\n')
        commands += ["+exec", cfg.name]
    client = server = None
    companion = OUT / "server/jkx/maps/jk2/ffa_raven.ent"
    if companion.exists():
        raise FileExistsError(companion)
    if args.route_fixture:
        if args.observe:
            parser.error("Synthetic route flags are server-only. Omit --observe.")
        data = route_fixture(args.route_fixture)
        companion.parent.mkdir(parents=True, exist_ok=True)
    try:
        if args.route_fixture:
            with companion.open("x", encoding="utf8") as stream:
                stream.write(data)
        server, log = launch(args, "server", options, commands)
        position_server_console(server, args.x)
        wait(server, log, "Server spawned on port 28990", timeout=180)
        wait(server, log, f"joined as client {args.bots - 1}", timeout=60)
        if server.poll() is not None:
            raise RuntimeError(log)
        if args.observe:
            shots = OUT / "client1/jkx/ffa_observe.cfg"
            shots.parent.mkdir(exist_ok=True, parents=True)
            shots.write_text('waitMsec 6000\nopenq4_reportMPState\nscreenshot "screenshots/ffa-observe.png"\n'
                             'waitMsec 500\nscreenshot "screenshots/ffa-followup.png"\n')
            client, capture = launch(args, "client1", dict(
                d_assets=0 if args.academy else 3,  # Outcast checks the observer's deployable material load.
                net_port=28991, ui_name="observer", ui_autoJoin=int(not duel),
                ui_spectate="Spectate" if duel else "Play", com_showFPS=1, com_showLightCount=1,
                net_forceLatency=args.latency, net_forceJitter=15 if args.latency else 0,
                net_forceDrop=2 if args.latency else 0, net_forceSeed=40708,
                g_autoExecAfterMapLoad=shots.name), ["+connect", "127.0.0.1:28990"])
            wait(client, capture, f"LightGrid setup for maps/{arena}", timeout=180, server=server)
            if args.duel_death:
                wait(client, capture, "MP_LOCAL client=2", timeout=90, server=server)
                pending = action.with_suffix(".tmp")
                pending.write_text('set botDuelPump ""\necho JKX_DUEL_DEATH_CHECK\nkill 0\n')
                pending.replace(action)
        # Measure actual server ticks, including a slow host, independently of wall time.
        with log.open(errors="replace") as stream:
            start = None
            end = time.monotonic() + 60 + args.seconds * 2
            while time.monotonic() < end:
                if server.poll() is not None or (client and client.poll() is not None):
                    raise RuntimeError(log)
                sample = stream.read()
                for slot in re.findall(r"JKX_BOT_FORGET slot=(\d+)", sample):
                    if int(slot) < args.bots:
                        raise RuntimeError(f"Bot slot {slot} disconnected during the run, see {log}")
                frames = re.findall(r"JKX_MOVE client=0 life=\d+ frame=(\d+)", sample)
                if frames:
                    if start is None:
                        start = int(frames[-1])
                    if (int(frames[-1]) - start) * 16 >= args.seconds * 1000:
                        break
                time.sleep(0.5)
            else:
                raise RuntimeError("Server tick deadline expired")
        text = log.read_text(errors="replace")
        counts = {key: text.count("JKX_" + key + " ") for key in
                  ("PICKUP", "BOT_TARGET", "SHOT", "CAST", "GRIP", "LIGHTNING", "BOT_DEATH", "BOT_CHAT", "FFA_START",
                   "BOT_RETREAT", "SEEKER_USE", "SEEKER_FIRE", "SHIELD_USE", "SHIELD_FIELD")}
        if args.command_use:
            counts["use_draws"] = check_command_use(text, args.bots)
        hops = re.findall(r"JKX_BOT_HOP slot=(\d+) time=(\d+) selected=(\d+) unstick=(\d+) dodge=(\d+)", text)
        counts["route_hops"] = len(hops)
        for slot, now, selected, until, dodge in hops:
            if int(dodge) and int(until) > int(now):
                # Q4 arms a 900 ms recovery window only after a 700 ms progress sample.
                assert int(until) - 900 > int(selected) + 700, (slot, now, selected, until)
        counts["cuts"] = len(set(re.findall(r"JKX_CUT slot=(\d+) .*?start=(\d+) .*?clip=BOTH_A", text)))
        counts["bots"] = re.findall(r"addbot: '([^']+)' joined as client", text)
        if args.aliases:
            for slot, name in enumerate(args.names):
                expected = (f'JKX_BOT_IDENTITY slot={slot} profile="{name}" alias="Alias{slot}" '
                            f'skill={2.25 + slot * 0.5:.2f}')
                if expected not in text:
                    raise RuntimeError(f"Missing server identity {expected}")
            assert counts["bots"] == [f"Alias{i}" for i in range(args.bots)]
            counts["aliases"] = counts["bots"]
            counts["bots"] = args.names
        elif args.names:
            assert counts["bots"] == args.names
        if args.academy:
            if client and not duel and not args.ctf:
                # A bot can take the FFA2 shield before the observer joins.
                # Let it respawn and settle without extending the scoring window.
                wait(client, capture, "JKX_ITEM_POSE id=18 item=item_shield_lrg_instant ",
                     timeout=90, server=server, poll_interval=1)
            remote = capture.read_text(errors="replace") if client else None
            check_academy_profiles(counts["bots"], args.bots, text, remote, args.team or args.ctf)
            waypoints = 84 if duel else 177 if args.ctf else 1707
            assert f"JK3MP bot trail: {waypoints} waypoints" in text
            if remote is not None:
                assert "ERROR:" not in remote and "disconnected from server" not in remote
                if duel:
                    if not re.search(rf"MP_LOCAL client={args.bots} .*? spectating=1\b", remote):
                        raise RuntimeError("Duel observer was not spectating")
                    if "JKX_ITEM_POSE " in remote or "NULL joints on renderEntity" in remote:
                        raise RuntimeError("Unexpected pickup or unbound model on Duel8")
                elif args.ctf:
                    check_pickup_joints(remote)
                else:
                    check_item_poses(remote)
                    # FFA2's large shield on entity 18 has retail yaw -1, a reserved Q4 pitch value.
                    shield = re.findall(r"JKX_ITEM_POSE id=18 item=item_shield_lrg_instant .*?yaw=(-?[\d.]+)", remote)
                    assert shield and all(abs(float(yaw) % 360 - 359) < 0.1 for yaw in shield), shield
            assert "Invalid bot shortcut" not in text
            commands = re.findall(r"JKX_BOT_COMMAND slot=(\d+) frame=(\d+)", text)
            assert len(set(commands)) == len(commands)
            assert {int(slot) for slot, frame in commands} == set(range(args.bots))
            if args.ctf:
                lifts = set(re.findall(r"JKX_BOT_LIFT mover=q3_door_(\d+)", text))
                if lifts != {"17", "204", "205", "208"}:
                    raise RuntimeError(f"Incorrect CTF1 ride surfaces or crusher classification: {lifts}")
                # Stop traces report the expanded bounds of the collision model.
                if "JKX_BOT_LIFT mover=q3_door_204 bottom=71.00 top=961.00" not in text:
                    raise RuntimeError("CTF1 lower lift stop no longer overlaps its trigger")
                if "huge translation for bounds trace" in text:
                    raise RuntimeError("CTF flag route exceeded Q4's sweep length")
                assignments = re.findall(r"JKX_BOT_FLAG slot=(\d+) team=([01]) role=(\d+) wp=(-?\d+)", text)
                bases = {(team, role) for slot, team, role, wp in assignments if 0 <= int(wp) < waypoints}
                if not all((team, role) in bases for team in "01" for role in "12"):
                    raise RuntimeError(f"Missing attack or defense flag routes: {assignments[:12]}")
                counts["flag_orders"] = len(assignments)
            if args.team or args.ctf:
                counts["enemy_selections"] = check_team_targets(text, args.bots)
            if args.duel_death:
                death = text.partition("JKX_DUEL_DEATH_CHECK")[2]
                if "JKX_BOT_DEATH slot=0 " not in death or "sound/jk3/sab_audio_2" not in text:
                    raise RuntimeError("Duel8 did not exercise the Academy death and shutdown cue")
                if any("sound/jk3_sabers.sndshd" not in log_text or "ERROR:" in log_text
                       for log_text in (text, remote)):
                    raise RuntimeError("Missing or unusable network saber sound declarations")
            if duel:
                starts = re.findall(r"JKX_DUEL_LOADOUT slot=(\d+) life=\d+ health=(\d+) max=\d+ armor=0", text)
                health = {}
                for slot, value in starts:
                    health.setdefault(int(slot), int(value))
                if sorted(health.values()) != ([100, 100, 150] if args.power_duel else [100, 100]):
                    raise RuntimeError(f"Unexpected opening seats {health}")
                targets = re.findall(r"JKX_BOT_TARGET slot=(\d+) target=(\d+)", text)
                if not targets or any(a == b or int(b) not in health or
                                      (args.power_duel and health[int(a)] == health[int(b)]) for a, b in targets):
                    raise RuntimeError(f"Invalid duel targets {targets}")
                counts["enemy_selections"] = len(targets)
            counts["command_samples"] = len(commands)
            counts["destinations"] = len(re.findall(r"JK3MP bot \d+ trail ", text))
            print(json.dumps(counts))
            return
        if client:
            remote = capture.read_text(errors="replace")
            assert "loading 'materials/jk2/deployables.mtr'" in remote
            assert "Couldn't load image: textures/jk2/deployables/mp_" not in remote
            assert "file sound/jk2mp_voices.sndshd" not in remote
            check_item_poses(remote)
            assert "ERROR:" not in remote and "disconnected from server" not in remote
            assert re.search(rf"JKX_MOVE client={args.bots} .*frame=\d+", remote)
        counts["jumpFrames"] = [len(re.findall(rf"JKX_MOVE client={i} .*? up=127 ", text))
                                for i in range(args.bots)]
        counts["shortcuts"] = text.count("JKX_BOT_SHORTCUT ")
        counts["hits"] = text.count("JKX_DUELIST_HIT ")
        counts["frames"] = int(frames[-1]) - start
        print(json.dumps(counts))
        if args.gait:
            check_gait(text, args.bots)
            return
        check_destinations(text)
        if args.route_fixture:
            check_route_fixture(text, args.route_fixture)
            return
        check_trace(text, (RUNTIME / "jkx/maps/jk2/ffa_raven.map").read_text(), args.bots,
                    args.names if args.aliases else None)
    finally:
        # Request both shutdowns before waiting for graphics driver cleanup.
        jobs = [job for job in (client, server) if job and job.poll() is None]
        for job in jobs:
            job.terminate()
        for job in jobs:
            job.wait(timeout=45)
        if args.route_fixture and companion.is_file() and companion.read_text(encoding="utf8") == data:
            companion.unlink()


if __name__ == "__main__":
    main()
