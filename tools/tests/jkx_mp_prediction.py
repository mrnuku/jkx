# Copyright (C) 2026 JKX
"""Run isolated native loopback sessions on Pit fixtures and staged Academy arenas."""
import argparse
import math
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import time
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from jkx_runtime import WINDOWS_CLIENT, WINDOWS_SERVER

RUNTIME = ROOT / ".install"
OUT = ROOT / ".tmp/jkx/test-profiles/prediction"
MAP = "jk2/pit_mp"


def practice_wall(x, y, z, side, *, transpose=False):
    # A waist-high trace should reach the wall from either spawn. Leave overhead clearance.
    inner = x + 26 * side
    outer = inner + 8 * side
    planes = ((-1, 0, 0, min(inner, outer)), (1, 0, 0, -max(inner, outer)),
              (0, -1, 0, y - 240), (0, 1, 0, -y - 240), (0, 0, -1, z - 24), (0, 0, 1, -z - 192))
    if transpose:
        planes = [(b, a, c, d) for a, b, c, d in planes]
    return "{\nbrushDef3\n{\n" + "".join(
        f'( {a} {b} {c} {d:g} ) ( ( 0.015625 0 0 ) ( 0 0.015625 0 ) ) "textures/jk2/pit_m9/material"\n'
        for a, b, c, d in planes) + "}\n}\n"


# Test the six additional FFA2 pickups through native touches on either spawn draw.
STORES = {"ammo_rockets": (8, 3), "weapon_disruptor": (3, 100), "weapon_demp2": (6, 100),
          "ammo_thermal": (9, 4), "ammo_tripmine": (10, 3), "weapon_rocket_launcher": (8, 3)}


def store_pickups():
    arena_map = (RUNTIME / "jkx/maps/jk3/ffa2.map").read_text()
    models = dict(re.findall(r'"arena_item" "(\w+)"\n"model" "([^"]+)"', arena_map))
    return {name: models[name] for name in STORES}


def check_body_shots(data, player, weapons, scoped=False):
    # A weapon view-model cue does not establish a third-person torso attack.
    # Check the animator after admission and reject restarts on replay.
    events = re.findall(rf"JKX_BODY_SHOT slot={player} time=(\d+) weapon=(\d+) torso=(\S+) legs=(\S+)", data)
    attacks = {0: "BOTH_ATTACK2", 9: "BOTH_THERMAL_THROW"}
    if scoped:
        attacks[3] = "BOTH_ATTACK4"
    expected = [(weapon, attacks.get(weapon, "BOTH_ATTACK3")) for weapon in weapons]
    actual = [(int(weapon), torso) for _, weapon, torso, _ in events]
    if actual != expected or len({time for time, *_ in events}) != len(events) or any(
            torso == legs for _, _, torso, legs in events):
        raise RuntimeError(f"Incorrect multiplayer body attacks on slot {player}: {events}, expected {expected}")


def check_stores(log, path):
    server = log.read_text(errors="replace")
    rows = re.findall(r"JKX_RESERVE slot=0 item=(\w+) before=(\d+) after=(\d+) owned=(\d)", server)
    if sorted(row[0] for row in rows) != sorted(STORES):
        raise RuntimeError(f"Incorrect grants {rows}")
    for item, before, after, owned in rows:
        if int(after) - int(before) != STORES[item][1] or (item != "ammo_rockets" and owned != "1"):
            raise RuntimeError(f"Unexpected quantity or ownership {rows}")
    print("Arena grants", rows)
    for record in (log, path):
        data = record.read_text(errors="replace")
        shots = re.findall(r"JKX_SHOT slot=0 frame=\d+ weapon=(\d+) alt=0 cost=(\d+) remaining=(\d+)", data)
        pools = {3: 200, 8: 6, 9: 4, 10: 3}
        if [(int(w), int(c)) for w, c, _ in shots] != [(3, 5), (6, 8), (8, 1), (10, 1), (9, 1)]:
            raise RuntimeError(f"Missing attack in {record} {shots}")
        for slot, cost, remaining in shots:
            key = 3 if slot == "6" else int(slot)
            pools[key] -= int(cost)
            if int(remaining) != pools[key]:
                raise RuntimeError(f"Reserve mismatch in {record} {shots}")
        drains = re.findall(r"JKX_DRAIN slot=0 weapon=6 time=\d+ cost=3 remaining=(\d+)", data)
        release = re.findall(r"JKX_SHOT slot=0 frame=\d+ weapon=6 alt=1 cost=6 remaining=(\d+)", data)
        if drains != ["184", "181", "178"] or release != ["172"]:
            raise RuntimeError(f"DEMP2 charge mismatch in {record} {drains} {release}")
        check_body_shots(data, 0, [3, 6, 6, 8, 8, 10, 9, 9])
        print(record.parents[2].name, shots, drains, release)


def check_fallers(authority, local, first_use):
    starts = re.findall(r"JKX_FALLER source=(\d+) named=([01]) child=(\d+) time=(\d+)", authority)
    timed = [int(t) for _, named, _, t in starts if named == "0" and int(t) >= first_use]
    named_children = [(child, int(t)) for _, named, child, t in starts if named == "1"]
    if len(named_children) != 1 or named_children[0][1] != first_use:
        raise RuntimeError(f"Incorrect target-only faller {named_children} at {first_use}")
    if len(timed) < 2 or any(not 1600 <= b - a <= 1850 + 16 for a, b in zip(timed, timed[1:])):
        raise RuntimeError(f"Incorrect timed faller intervals {timed}")
    child, start = named_children[0]
    color = re.search(rf"JKX_FALLER spawn={child} time={start} tint=(\d+,\d+,\d+)", authority)
    if (not color or any(not 1 <= int(v) <= 255 for v in color[1].split(","))
            or f"JKX_FALLER visual={child} rag=1 tint={color[1]}" not in local
            or re.search(r"JKX_FALLER (spawn|source|impact|expire)=", local)):
        raise RuntimeError(f"Faller {child} did not receive the authority tint and a client-only pose")
    instance = authority[color.end():].split(f"JKX_FALLER spawn={child} ", 1)[0]
    impacts = re.findall(rf"JKX_FALLER impact={child} time=(\d+) end=(\d+) pain=(\d+)", instance)
    deadlines = [(int(t), int(end), int(pain)) for t, end, pain in impacts if int(t) >= start]
    if (not deadlines or any(end - t != 3000 or pain not in (25, 50, 75) for t, end, pain in deadlines)
            or any(b[0] - a[0] <= 200 for a, b in zip(deadlines, deadlines[1:]))):
        raise RuntimeError(f"Incorrect impact or debounce for faller {child} {deadlines}")
    expiry = re.search(rf"JKX_FALLER expire={child} time=(\d+) end={deadlines[-1][1]}\b", instance)
    if not expiry or not 0 < int(expiry[1]) - deadlines[-1][1] <= 32:
        raise RuntimeError(f"Faller {child} missed terminal deadline {deadlines[-1]}")
    print("Academy fallers", timed, named_children, deadlines)


def breakable_chain(x, y, z):
    # Join the movers' delayed relay. A pane must forward the original use
    # to the last brush before it vanishes. Keep all three out of the lane.
    # Grant a real timed pickup at the start of the chain. Glass forwards
    # the original player to target_remove_powerups when the first brush opens.
    result = ('{\n"classname" "world_target"\n"name" "motion_grant"\n'
              '"source_classname" "target_give"\n"source_targetname" "motion_go"\n'
              '"source_target" "motion_powerup"\n}\n'
              '{\n"classname" "arena_pickup"\n"name" "motion_boon"\n'
              '"source_targetname" "motion_powerup"\n"arena_item" "item_force_boon"\n'
              '"model" "models/map_objects/mp/force_boon.lwo"\n"spawnflags" "1"\n'
              f'"origin" "{x-192:g} {y:g} {z+144:g}"\n' + '}\n'
              '{\n"classname" "world_target"\n"name" "motion_strip"\n'
              '"source_classname" "target_remove_powerups"\n"source_targetname" "motion_finish"\n}\n')
    for i, (kind, name, source, target, wait, delay) in enumerate((
        ("siege_brush", "motion_brush", "motion_go", "motion_shatter", 208, 0.32),
        ("glass_pane", "motion_pane", "motion_shatter", "motion_finish", 0, 0),
        ("siege_brush", "motion_endcap", "motion_finish", "", 80, 0.08),
    )):
        result += ('{\n' + f'"classname" "{kind}"\n"name" "{name}"\n'
                   f'"source_targetname" "{source}"\n"source_target" "{target}"\n'
                   f'"origin" "{x-96-i*32:g} {y:g} {z+144:g}"\n'
                   '"mins" "-8 -8 -8"\n"maxs" "8 8 8"\n"solid" "1"\n'
                   f'"health" "10"\n"wait" "{wait}"\n"delay" "{delay}"\n' + '}\n')
    return result


def breakable_sample(label):
    commands = [f"echo BEGIN_BREAKABLE_{label}"]
    commands += [f'script "sys.println($motion_{part}.isHidden())"' for part in ("brush", "pane", "endcap")]
    return "\n".join(commands + [f"echo END_BREAKABLE_{label}", ""])


def check_lock_cost(trace, pushes):
    # WP_ForcePowersUpdate allows regeneration between pressure taps.
    # Check the immediate debit against the previous command, before
    # the current command can receive its own regeneration pulse.
    energy = {int(frame): int(value) for frame, value in re.findall(
        r"JKX_MOVE client=1 life=\d+ frame=(\d+) replay=0 .*?energy=(\d+) ", trace)}
    for tick, remaining, _ in pushes:
        frame = int(tick) // 16
        if energy.get(frame - 1) != int(remaining) + 20:
            raise RuntimeError(f"Incorrect lock cost at {tick}: {energy.get(frame - 1)} -> {remaining}")
    return energy


def check_lock_regeneration(data, local, pushes, predicted):
    authority = check_lock_cost(data, pushes)
    owner = check_lock_cost(local, predicted)
    for server, client in zip(pushes, predicted, strict=True):
        # A reliable impulse can straddle a regeneration pulse. Compare the
        # resulting balance at the same command after both debits instead.
        first, last = sorted((int(server[0]) // 16, int(client[0]) // 16))
        pulses = (last - first + 12) // 13
        if abs(int(server[1]) - int(client[1])) > pulses:
            raise RuntimeError(f"Unexpected Force difference {server} vs {client}")
        for frame in range(last + 8, last + 11):
            if frame not in authority or authority[frame] != owner.get(frame):
                raise RuntimeError(f"Lock Force at {frame}: {authority.get(frame)} vs {owner.get(frame)}")


def check_breakables(authority, client, academy):
    from jkx_world_log import sample_section

    starts = re.findall(r"JKX_SIEGE_BREAK entity=motion_(\w+) time=(\d+) delay=(\d+)", authority)
    opens = re.findall(r"JKX_SIEGE_OPEN entity=motion_(\w+) time=(\d+) hidden=1 contents=0", authority)
    if [name for name, *_ in starts] != ["brush", "endcap"] or [name for name, _ in opens] != ["brush", "endcap"]:
        raise RuntimeError(f"Incorrect brush to glass to endcap activation: {starts}, {opens}")
    for (_, start, delay), (_, opened), expected in zip(starts, opens, (320 if academy else 208, 80)):
        if int(delay) != expected or not expected <= int(opened) - int(start) <= expected + 16:
            raise RuntimeError(f"Incorrect multiplayer brush delay: {starts}, {opens}")
    if int(starts[1][1]) != int(opens[0][1]):
        raise RuntimeError(f"Glass failed to forward the brush activation immediately: {starts}, {opens}")
    given = re.findall(r"JKX_PICKUP slot=0 item=item_force_boon .*? time=(\d+)", authority)
    removed = re.findall(r"JKX_REMOVE_POWERUPS slot=0 time=(\d+) flag=-1 boon=1 active=0 powerups=0", authority)
    if given != [starts[0][1]] or removed != [opens[0][1]] or "JKX_REMOVE_POWERUPS " in client:
        raise RuntimeError(f"Incorrect authority-only powerup grant or removal: {given}, {removed}")
    for label, expected in (("before", "0"), ("after", "1")):
        section = sample_section(client, f"BREAKABLE_{label}")
        hidden = re.findall(r"^([01])(?:\.0*)?$", section, re.M)
        if hidden != [expected] * 3:
            raise RuntimeError(f"Incorrect replicated brush, pane, endcap visibility {label}: {hidden}")
    print("MP breakable and glass chain", starts, opens)


def check_mover_startup(data):
    remap = re.search(r"JKX_REMAP server slot=0 arena=0 source=901 ms=(\d+) ", data)
    state = re.search(r"MP_STATE time=(\d+) gametype=1 .*? pause=0 ", data)
    platform = re.search(r"MP_WORLD entity=\d+ name=motion_plat type=\S+ engine=(\d+) ", data)
    if (not remap or not state or not platform or not remap.start() < state.start() < platform.start()
            or not 300 <= int(remap[1]) <= int(state[1]) == int(platform[1]) or "MP_PLAYER slot=" in data):
        raise RuntimeError("Expected initial shader activation and an unpaused, empty DM platform before joining")
    print("Pre-join platform and shader times", platform[1], remap[1])


def arena(source, walls=False, rear=False, fanout=False, bacta=False, binoculars=False, sentry=False, rifle=False, stores=False,
          use_brush=False, fallers=False, world_movers=False, panel_shield=False, *, lightning_fanout=False,
          lock_push=False, held_guard=False, panel_title="jk2"):
    entities = re.split(r'(?m)(?=^\{\n"classname" )', source)
    header = entities.pop(0)
    # Native conversion preserves campaign waypoints as non-playing markers.
    # Keep only the known Pit layout eligible for replacement with duel starts.
    marker_keys = {'"source_class" "waypoint"', '"hide" "1"', '"solid" "0"'}
    entities = [e for e in entities if not (e.startswith('{\n"classname" "info_map_marker"\n')
                                           and marker_keys.issubset(e.splitlines()))]
    world, = [e for e in entities if e.startswith('{\n"classname" "worldspawn"')]
    # The use panel checks one-cell grants from the normal 100-cell FFA
    # reserve. Outcast's prediction arsenal starts at the 300-cell cap.
    if not world_movers:
        world = world.replace('"title" "jk2"', '"title" "jk2"\n"predictionArsenal" "1"', 1)
    start, = [e for e in entities if e.startswith('{\n"classname" "info_player_start"')]
    lights = [e for e in entities if e.startswith('{\n"classname" "light"')]
    if (len(entities) != len(lights) + 3 or not any(e.startswith('{\n"classname" "tavion"\n') for e in entities)
            or '"title" "jk2"' not in world or '"player" "player_kyle"' not in world):
        raise ValueError("Pit entity layout changed")
    x, y, z = map(float, re.search(r'"origin" "([^"]+)"', start)[1].split())
    if sentry == "expiry":
        # Cover the lower floor on both sides of the raised walkway.
        wall = practice_wall(y - 30, x, z - 192, 1, transpose=True)
        world = world.rstrip().removesuffix("}") + wall + "}\n"
    if walls:
        base = world.rstrip().removesuffix("}")
        world = base + practice_wall(x, y, z, -1) + practice_wall(x, y, z, 1) + "}\n"
    if world_movers:
        from jkx_world_movers import remap_world
        world = remap_world(world)
    result = header + world.replace('"player" "player_kyle"\n', '') + ''.join(lights)
    if use_brush:
        # Both native spawns face a repeatable, solid func_usable. The
        # 50 ms rearm completes before the next 112 ms server attempt.
        result += ('{\n"classname" "world_usable"\n"name" "use_panel"\n"model" "use_panel"\n'
                   f'"origin" "{x:g} {y:g} {z:g}"\n"source_classname" "func_usable"\n"source_spawnflags" "72"\n'
                   '"source_target" "panel_use"\n'
                   '"solid" "1"\n"wait" "0.05"\n' + practice_wall(-30, 0, 0, 1, transpose=True) + '}\n')
        # Source order matters. Each use attempts a grant before releasing the
        # named pickup. Only Academy consumes a wait=-1 MP relay after one use.
        # Ammo honors count, so seven successful grants stay below capacity.
        # The shorter late-join probe uses shields to observe replicated armor.
        item, model = (("item_shield_sm_instant", "map_objects/mp/psd_sm") if panel_shield
                       else ("ammo_blaster", "items/energy_cell"))
        if world_movers and not panel_shield:
            model = f"{panel_title}/{model}"
        result += ('{\n"classname" "world_target"\n"name" "panel_give"\n"source_classname" "target_give"\n'
                   '"source_targetname" "panel_use"\n"source_target" "panel_stock"\n}\n'
                   '{\n"classname" "world_target"\n"name" "panel_release"\n"source_classname" "target_relay"\n'
                   '"source_targetname" "panel_use"\n"source_target" "panel_stock"\n"wait" "-1"\n}\n'
                   '{\n"classname" "arena_pickup"\n"name" "panel_pickup"\n"source_targetname" "panel_stock"\n'
                   f'"arena_item" "{item}"\n"count" "1"\n"model" "models/{model}.lwo"\n'
                   '"triggerFirst" "1"\n"start_off" "1"\n"spawnflags" "1"\n'
                   f'"origin" "{x+96:g} {y:g} {z+32:g}"\n' + '}\n')
    if world_movers:
        from jkx_world_movers import arena_movers
        result += arena_movers(x, y, z)
        result += breakable_chain(x, y, z)
    if fallers:
        result += ('{\n"classname" "world_target"\n"name" "panel_drop"\n"source_classname" "target_relay"\n'
                   '"source_targetname" "panel_use"\n"source_target" "drop_once"\n"wait" "-1"\n}\n'
                   '{\n"classname" "misc_faller"\n"name" "named_faller"\n"source_targetname" "drop_once"\n'
                   f'"origin" "{x+320:g} {y:g} {z+280:g}"\n' + '}\n'
                   '{\n"classname" "misc_faller"\n"name" "timed_faller"\n"interval" "1600"\n"fudgefactor" "250"\n'
                   f'"origin" "{x+320:g} {y+180:g} {z+280:g}"\n' + '}\n')
    # Face both other corners regardless of the native spawn draw.
    starts = [(0, -48, 120), (0, 48, 240), (-80, 0, 0)] if fanout else [(0, -48, 90), (0, 48, 270)]
    if held_guard:
        # The Outcast guard extends eight units around the raised blade.
        # Align the running overhead cut on either spawn draw. A timed strafe
        # can drift clear of the blade before the first active command.
        starts = [(-9, -55, 90), (9, 55, 270)]
    if lightning_fanout or lock_push:
        # Keep the original spawn spacing on the lower landing (x=96..352, floor z=8).
        # Lightning pulses and saber cuts before lock entry can knock a living
        # opponent off the raised walkway, 184 units below the next attack.
        x, y, z = x - 48, y - 8, z - 184
    if sentry:
        # Keep both players on the upper walkway, clear of the 184-unit drop.
        starts = [(0, -64, 90), (0, 56, 270)]
    if sentry == "expiry":
        # Aim inward from opposite sides, with room for the deployment throw.
        starts = [(0, -160, 90), (0, 160, 270)]
    for i, (dx, offset, angle) in enumerate(starts):
        if walls == "front":
            angle = 0
        if rear:
            angle = (angle + 180) % 360
        facing = f'"angle" "{angle}"'
        if sentry == "destroy":
            # Both spawn draws look down at the opposing deployment.
            side = 1 if angle == 90 else -1
            facing = (f'"rotation" "0 {side * 0.788011} -0.615661 {-side} 0 0 '
                      f'0 {side * 0.615661} 0.788011"')
        result += ('{\n"classname" "info_player_deathmatch"\n'
                   f'"name" "duel_start_{i}"\n"origin" "{x+dx:g} {y+offset:g} {z:g}"\n'
                   f'{facing}\n' + '}\n')
        if stores and i == 0:
            for name, model in store_pickups().items():
                result += ('{\n"classname" "arena_pickup"\n"spawnflags" "1"\n'
                           f'"arena_item" "{name}"\n"model" "{model}"\n"name" "{name}_{i}"\n'
                           f'"origin" "{x:g} {y:g} {z:g}"\n' + '}\n')
        if rifle:
            result += ('{\n"classname" "arena_pickup"\n"arena_item" "weapon_blaster"\n'
                       '"model" "e11_world_model"\n'
                       f'"name" "rifle_{i}"\n"origin" "{x:g} {y+offset:g} {z:g}"\n' + '}\n')
        if sentry:
            result += ('{\n"classname" "item_sentry_gun"\n"respawn" "1"\n'
                       f'"name" "pas_{i}"\n"origin" "{x:g} {y+offset:g} {z:g}"\n' + '}\n')
        if binoculars:
            result += ('{\n"classname" "item_binoculars"\n'
                       f'"name" "optics_{i}"\n"origin" "{x:g} {y+offset:g} {z:g}"\n' + '}\n')
        if sentry == "exhaust":
            result += ('{\n"classname" "bacta"\n"respawn" "1"\n'
                       f'"name" "recovery_{i}"\n"origin" "{x:g} {y+offset:g} {z:g}"\n' + '}\n')
        if bacta:
            result += ('{\n"classname" "bacta"\n'
                       f'"name" "medpac_{i}"\n"origin" "{x:g} {y+offset:g} {z:g}"\n' + '}\n')
    return result


class PitLayoutTests(unittest.TestCase):
    def test_only_map_markers_are_optional(self):
        source = ('Version 3\n{\n"classname" "worldspawn"\n"title" "jk2"\n"player" "player_kyle"\n}\n'
                  '{\n"classname" "light"\n}\n{\n"classname" "tavion"\n}\n'
                  '{\n"classname" "info_player_start"\n"origin" "0 0 0"\n}\n')
        marker = '{\n"classname" "info_map_marker"\n"hide" "1"\n"solid" "0"\n"source_class" "waypoint"\n}\n'
        expected = arena(source)
        self.assertEqual(expected.count('"classname" "info_player_deathmatch"'), 2)
        self.assertEqual(arena(source + marker * 2), expected)
        for changed in (source + marker.replace('info_map_marker', 'trigger_once'),
                        source + marker.replace('waypoint', 'target_relay'),
                        source + marker.replace('"solid" "0"', '"solid" "1"'),
                        source + marker.replace('"hide" "1"', '"hide" "0"'),
                        source.replace('"tavion"', '"trigger_once"'), source.replace('"tavion"', '"info_map_marker"')):
            with self.subTest(source=changed), self.assertRaisesRegex(ValueError, "Pit entity layout changed"):
                arena(changed)


def style_attacks():
    for cycle in (True, True, False):
        # A windup commits its strike. Release before a short strike can
        # repeat, keeping the busy style request at 240 ms and the same cadence.
        yield from ("set in_presentationViewProbeAttack 1", "waitMsec 128",
                    "set in_presentationViewProbeAttack 0", "waitMsec 112")
        if cycle:
            yield "_impulse59"
        yield "waitMsec 3940"


class StyleAttackTests(unittest.TestCase):
    def test_single_cut_inputs_and_busy_queue(self):
        elapsed = 0
        events = []
        for command in style_attacks():
            if command.startswith("waitMsec "):
                elapsed += int(command.split()[1])
            else:
                events.append((elapsed, command))
        attack = "set in_presentationViewProbeAttack "
        self.assertEqual(events, [(0, attack + "1"), (128, attack + "0"), (240, "_impulse59"),
                                  (4180, attack + "1"), (4308, attack + "0"), (4420, "_impulse59"),
                                  (8360, attack + "1"), (8488, attack + "0")])
        self.assertEqual(elapsed, 12540)


def academy_saber_damage(incoming, region):
    # G_LocationBasedDamageModifier truncates before CheckArmor. Region numbers
    # follow hitLoc_t (none, feet, legs, trunk, arms, hands, head, generic).
    if not 0 <= region <= 18:
        raise RuntimeError(f"Unknown Academy hit region {region}")
    if incoming <= 1:
        return incoming
    scale = {1: .5, 2: .5, 3: .7, 4: .7, 12: .85, 13: .85, 14: .6, 15: .6, 16: 1.3}
    return int(incoming * scale.get(region, 1))


def saber_pass_pattern(style):
    return (rf"SABER_PLAYER_PASS t=(\d+) attacker=player2 armed=0 incoming=(\d+) "
            rf"move=(\d+) style={style} trace=(\d+)")


def academy_saber_splits(data, hits, style):
    # A pass reports the unscaled sweep. Bind the final victim region and
    # armor row within that pass so missing events cannot shift later hits.
    events = [line for line in data.splitlines()
              if line.startswith("SABER_PLAYER_PASS ") or
              (line.startswith("JKX_HIT_REGION slot=0 ") and " def=damage_saber_" in line) or
              (line.startswith("client:0 health:") and " attacker:player2 " in line)]
    if len(events) != 3 * len(hits):
        raise RuntimeError(f"Expected pass, region and damage for each Academy hit: {events}")
    shield = 25
    rows = []
    for i, hit in enumerate(hits):
        tick, incoming, _, _ = hit
        contact, location, split = events[3 * i:3 * i + 3]
        blade = re.fullmatch(saber_pass_pattern(style), contact)
        region = re.fullmatch(r"JKX_HIT_REGION slot=0 region=(\d+) posed=\d+ joint=-?\d+ "
                              r"def=(damage_saber_(?:[123]|contact))", location)
        row = re.fullmatch(r"client:0 health:(-?\d+) damage:(\d+) armor:(\d+) "
                           r"attacker:player2 inflictor:player2 def:(\S+)", split)
        if (not blade or tuple(map(int, blade.groups())) != hit
                or not region or not row or region[2] != row[4]):
            raise RuntimeError(f"Unmatched Academy hit at {tick}: {contact}, {location}, {split}")
        before, taken, absorbed = map(int, row.group(1, 2, 3))
        scaled = academy_saber_damage(incoming, int(region[1]))
        if absorbed != min(shield, scaled) or taken + absorbed != scaled:
            raise RuntimeError(f"Incorrect Academy split at {tick} for {incoming} scaled to {scaled}: {split}")
        shield -= absorbed
        rows.append((before, taken, absorbed))
    return rows


def between_saber_replays(server, victim, life, tick, next_tick, before, intermediate, after):
    # ClientReadSnapshot resets framenum and ClientPrediction increments it
    # before movement. A rewind starts with the accepted snapshot's health.
    # Require two successive rewinds and a complete server history between them.
    if tick % 16 or next_tick % 16 or next_tick <= tick + 16:
        return False
    pattern = rf"JKX_MOVE client=0 life={life} frame=(\d+) replay=(\d) .*?hp=(-?\d+)\b"
    local = [tuple(map(int, row)) for row in re.findall(pattern, victim)]
    rewinds = [i for i, (frame, replay, _) in enumerate(local)
               if i and replay and frame <= local[i - 1][0]]
    first, last = tick // 16, next_tick // 16
    for left, right in zip(rewinds, rewinds[1:]):
        start, _, old = local[left]
        end, _, new = local[right]
        if start <= first < last < end and (old, new) == (before, after):
            if any(frame != start + offset or hp != before
                   for offset, (frame, _, hp) in enumerate(local[left:right])):
                return False
            actual = [(int(f), int(h)) for f, r, h in re.findall(pattern, server)
                      if r == "0" and start <= int(f) <= end]
            return actual == [(f, before if f <= first else intermediate if f <= last else after)
                              for f in range(start, end + 1)]
    return False


def check_coalesced_pain(server, victim, attacker, life, pending, tick, health):
    for sent, remaining in pending:
        if re.search(rf"JKX_PAIN slot=0 life={life} time=\d+ health={remaining}\b", victim):
            continue
        # PainEventMP suppresses playback once the victim is dead. Only a
        # fatal endpoint of this same uninterrupted snapshot chain qualifies.
        pose = rf"JKX_DEATH_POSE slot=0 life={life} pose=(\d+) time={tick}\b"
        selected = re.findall(pose, server)
        if (health > 0 or sent >= tick or len(selected) != 1
                or any(re.findall(pose, peer) != selected for peer in (victim, attacker))):
            raise RuntimeError(f"Missing reliable pain for coalesced hit at {sent}")


def skipped_saber_samples(server, victim, attacker, life, hits, damage_rows):
    """Prove missed intermediate health only across a gap in first-pass movement."""
    pattern = r"^JKX_MOVE client=0 life=(\d+) frame=(\d+) replay=(\d) .*?hp=(-?\d+)\b"
    local = [tuple(map(int, row)) for row in re.findall(pattern, victim, re.M)]
    authority = [tuple(map(int, row)) for row in re.findall(pattern, server, re.M) if int(row[0]) == int(life)]
    vitals = re.findall(rf"^JKX_ARENA_VITALS slot=0 life={life} health=(\d+) max=(\d+) armor=25 decay=1000\b",
                        server, re.M)
    if not authority or len(vitals) != 1 or len(hits) != len(damage_rows):
        return set()
    initial, maximum = map(int, vitals[0])
    spawn = authority[0][1]
    if initial != authority[0][3]:
        return set()
    strikes = {tick // 16: (before, taken) for (tick, *_), (before, taken, _) in zip(hits, damage_rows)
               if tick % 16 == 0}
    if len(strikes) != len(hits) or list(strikes) != sorted(strikes):
        return set()
    pain = [tuple(map(int, row)) for row in re.findall(
        rf"^JKX_PAIN_SENT slot=0 life={life} time=(\d+) health=(-?\d+)\b", server, re.M)]
    observed = {hp for actor, _, _, hp in local if actor == int(life)}
    skipped = set()
    for (old_life, start, replay, old), (new_life, end, next_replay, new) in zip(local, local[1:]):
        if (old_life != int(life) or new_life != old_life or replay or next_replay
                or end <= start + 1 or not 0 < new < old):
            continue
        cuts = [frame for frame in strikes if start <= frame < end]
        if len(cuts) < 2 or any(start < frame < end for actor, frame, _, _ in local if actor == old_life):
            continue
        # EndMove logs before damage. ElapsedPulses uses the spawn clock,
        # so a one-point FFA bonus decay is independent of saber contact.
        actual = [(frame, flag, hp) for _, frame, flag, hp in authority if start <= frame <= end]
        if len(actual) != end - start + 1:
            continue
        hp = old
        results = {}
        for frame in range(start, end):
            if actual[frame - start] != (frame, 0, hp):
                break
            if frame in strikes:
                before, taken = strikes[frame]
                if hp != before:
                    break
                hp -= taken
                results[frame * 16] = hp
            elapsed = (frame - spawn) * 16
            if hp > maximum and elapsed // 1000 > max(0, elapsed - 16) // 1000:
                hp -= 1
        else:
            if actual[-1] != (end, 0, new) or hp != new or results[cuts[-1] * 16] != new:
                continue
            missing = {tick for tick, hp in results.items() if hp not in observed}
            if not missing:
                continue
            pending = [(t, hp) for t, hp in pain if start * 16 <= t < end * 16]
            if any(results.get(t) != hp for t, hp in pending):
                raise RuntimeError(f"Pain disagrees with authoritative saber damage {pending}")
            for peer in (victim, attacker):
                check_coalesced_pain(server, peer, attacker, life, pending, cuts[-1] * 16, new)
            skipped.update(missing)
    return skipped


class AcademySaberTests(unittest.TestCase):
    def test_intermediate_health_between_replays(self):
        def move(frame, replay, hp):
            return f"JKX_MOVE client=0 life=2 frame={frame} replay={replay} up=0 hp={hp}\n"
        server = "".join(move(f, 0, 60 if f == 1018 else 57 if f <= 1024 else 56)
                         for f in range(1018, 1031))
        client = (move(1041, 0, 112) + "".join(move(f, int(f <= 1041), 60) for f in range(1018, 1059))
                  + move(1030, 1, 56))
        args = (2, 16288, 16384, 60, 57, 56)
        self.assertTrue(between_saber_replays(server, client, *args))
        for authority, victim in ((server.replace(move(1021, 0, 57), ""), client),
                                  (server.replace("hp=57", "hp=58"), client),
                                  (server, client.replace("hp=56", "hp=55")),
                                  (server, client.replace(move(1021, 1, 60), "")),
                                  (server, client.replace("replay=1", "replay=0")),
                                  (server, client.replace("frame=1030", "frame=1024")),
                                  (server, client.replace(move(1058, 0, 60),
                                                          move(1042, 0, 60) + move(1022, 1, 60)
                                                          + move(1058, 0, 60)))):
            self.assertFalse(between_saber_replays(authority, victim, *args))

    def test_saber_first_pass_gap(self):
        def move(frame, hp, replay=0):
            return f"JKX_MOVE client=0 life=2 frame={frame} replay={replay} up=0 hp={hp}\n"
        # A pulse at frame 163 precedes three hits, two ticks apart.
        server = ("JKX_ARENA_VITALS slot=0 life=2 health=105 max=100 armor=25 decay=1000\n"
                  + move(100, 105) + move(162, 105) + move(163, 105) + move(164, 104)
                  + move(165, 100) + move(166, 100) + move(167, 97) + move(168, 97) + move(169, 95)
                  + "JKX_PAIN_SENT slot=0 life=2 time=2624 health=100 direction=0\n")
        pain = "JKX_PAIN slot=0 life=2 time=2640 health=100 band=100\n"
        client = move(162, 105) + pain + move(169, 95)
        hits = [(f * 16, 0, 0, 0) for f in (164, 166, 168)]
        rows = [(104, 4, 0), (100, 3, 0), (97, 2, 0)]
        self.assertEqual(skipped_saber_samples(server, client, pain, 2, hits, rows), {2624, 2656})
        for authority, victim in ((server.replace(move(165, 100), ""), client),
                                  (server.replace(move(167, 97), move(167, 98)), client),
                                  (server.replace(move(168, 97), move(168, 97, 1)), client),
                                  (server.replace(move(100, 105), move(101, 105)), client),
                                  (server, client.replace("hp=105", "hp=106")),
                                  (server, client.replace("hp=95", "hp=94")),
                                  (server, client.replace("life=2 frame=169", "life=3 frame=169")),
                                  (server, client.replace("replay=0", "replay=1", 1)),
                                  (server, client.replace(move(169, 95), move(169, 95, 1))),
                                  (server, client.replace(pain, move(165, 99) + pain)),
                                  (server, client + move(165, 100, 1))):
            with self.subTest(authority=authority, victim=victim):
                self.assertFalse(skipped_saber_samples(authority, victim, pain, 2, hits, rows))
        with self.assertRaises(RuntimeError):
            skipped_saber_samples(server, client.replace(pain, ""), pain, 2, hits, rows)
        with self.assertRaises(RuntimeError):
            skipped_saber_samples(server, client, "", 2, hits, rows)
        with self.assertRaises(RuntimeError):
            skipped_saber_samples(server.replace("health=100 direction", "health=99 direction"), client, pain, 2, hits, rows)

    def test_pain_suppressed_only_on_matching_fatal_snapshot(self):
        death = "JKX_DEATH_POSE slot=0 life=2 pose=17 time=17024"
        pain = "JKX_PAIN slot=0 life=2 time=17008 health=31 band=50"
        pending = [(16976, 31)]
        check_coalesced_pain("", pain, "", 2, pending, 17024, 7)
        check_coalesced_pain(death, death, death, 2, pending, 17024, -6)
        for victim, attacker, hp in ((death, death, 7), (pain.replace("31", "30"), "", 7),
                                     (death.replace("17024", "17040"), death, -6),
                                     (death.replace("life=2", "life=3"), death, -6),
                                     (death, death.replace("17 ", "18 "), -6), (death, "", -6)):
            with self.subTest(victim=victim, attacker=attacker, hp=hp), self.assertRaises(RuntimeError):
                check_coalesced_pain(death, victim, attacker, 2, pending, 17024, hp)

    def test_region_scaling(self):
        expected = [19, 9, 9, 13, 13, 19, 19, 19, 19, 19, 19, 19, 16, 16, 11, 11, 24, 19, 19]
        for region, damage in enumerate(expected):
            with self.subTest(region=region):
                self.assertEqual(academy_saber_damage(19, region), damage)
                self.assertEqual(academy_saber_damage(1, region), 1)
        for region in (-1, 19):
            with self.assertRaises(RuntimeError):
                academy_saber_damage(1, region)

    def test_splits_follow_each_pass(self):
        hits = [(16, 19, 10, 10), (32, 10, 10, 10)]
        first = ("SABER_PLAYER_PASS t=16 attacker=player2 armed=0 incoming=19 move=10 style=6 trace=10\n"
                 "JKX_HIT_REGION slot=0 region=16 posed=16 joint=-1 def=damage_saber_2\n"
                 "client:0 health:100 damage:0 armor:24 attacker:player2 inflictor:player2 def:damage_saber_2\n")
        second = ("SABER_PLAYER_PASS t=32 attacker=player2 armed=0 incoming=10 move=10 style=6 trace=10\n"
                  "JKX_HIT_REGION slot=0 region=14 posed=14 joint=-1 def=damage_saber_2\n"
                  "client:0 health:100 damage:5 armor:1 attacker:player2 inflictor:player2 def:damage_saber_2\n")
        self.assertEqual(academy_saber_splits(first + second, hits, 6), [(100, 0, 24), (100, 5, 1)])
        region = first.splitlines(keepends=True)[1]
        for changed in (first.replace(region, ""), first + region, region + first.replace(region, ""),
                        first.replace("style=6", "style=7"), first.replace("slot=0", "slot=1"),
                        first.replace("def:damage_saber_2", "def:damage_saber_1"),
                        first.replace("region=16", "region=14"), first.replace("t=16 ", "t=32 "),
                        first.replace("damage:0 armor:24", "damage:1 armor:23")):
            with self.subTest(changed=changed), self.assertRaises(RuntimeError):
                academy_saber_splits(changed + second, hits, 6)


def lightning_loadout(rank, melee):
    # BG_LegalizedForcePowers. Dark side, FP_LIGHTNING in slot 7, no
    # saber offense for a caster who needs WP_MELEE on spawn.
    return f"7-2-0100000{rank}0000000" + ("000" if melee else "111")


def launch(args, role, options, commands):
    profile = OUT / role
    game = profile / "jkx"
    game.mkdir(exist_ok=True, parents=True)
    log = game / "logs/prediction.log"
    log.unlink(missing_ok=True)
    settings = dict(fs_basepath=args.q4, fs_game="jkx", fs_homepath=profile, fs_devpath=profile,
                    fs_savepath=profile, fs_cachepath=profile / "cache", logFile=2,
                    logFileName="logs/prediction.log", s_noSound=1, s_volume=0, s_musicVolume=0,
                    in_mouse=0, in_joystick=0, com_skipLoadingContinue=1, com_skipModVideos=1,
                    win_allowMultipleInstances=1, net_ip="127.0.0.1", net_enableIPv6=0,
                    g_spawnInvulnerability=60000 if getattr(args, 'protected_contact', False) else 0,
                    net_LANServer=1, net_allowCheats=1, net_clientDownload=0, ui_autoJoin=1, si_gameType="Duel" if args.lock or args.hud == "duel" else "DM",
                    com_gameMode="MP", r_renderApi=os.environ.get("JKX_TEST_RENDER_API", "gl"),
                    win_noActivate=1, r_fullscreen=0, r_fullscreenDesktop=0,
                    r_borderless=0, r_borderlessDefaultMigrated=1, r_mode=-1, r_screen=1,
                    r_customWidth=1280, r_customHeight=720, r_windowWidth=1280, r_windowHeight=720,
                    # Keep each 720p client inside a 1080p secondary display.
                    win_xpos=args.x + (540 if role in ('client2', 'client3') else 0),
                    win_ypos=290 if role in ('client3', 'client4') else 80,
                    d_predictionLog=1, r_swapInterval=0, com_maxfps=60)
    if getattr(args, "fallers", False) and role.startswith("client"):
        settings["broadsword"] = 1
    if getattr(args, "trick", None):
        settings.update(cg_hudStyle="classic", cg_draw2D=1, com_showFPS=1, com_showLightCount=1)
    if getattr(args, "limb_contact", False):
        if role == "server":
            settings["g_dismember"] = 100
        else:
            settings["cg_dismember"] = 2
    if getattr(args, 'academy_contact', False):
        pair = ("staff" if getattr(args, "gesture", False) else args.paired_contact) if role == "client2" else None
        if role == "client2" and getattr(args, "dual_throw", False):
            pair = "dual"
        if role.startswith("client"):
            settings.update(saber1="dual_1" if pair == "staff" else "Kyle", saber2="single_2" if pair == "dual" else "none")
        allocation = f"7-1-01000{args.trick}000000000111" if args.trick else "7-1-032330000000001333"
        if args.recovery:
            allocation = (f"7-1-{args.recovery}13000000000000111" if role == "client1"
                          else "7-2-010000030000000111")
        if args.grip:
            allocation = (f"7-2-010000{args.grip}00000000111" if role == "client2"
                          else "7-1-010000000000000111")
            if args.grip_absorb and role == "client1":
                allocation = "7-1-010000000020000111"
        if args.lightning:
            allocation = (lightning_loadout(args.lightning, args.melee_lightning) if role == "client2"
                          else "7-1-010000000000000111")
        if getattr(args, "drain", None):
            # Dark side FP_DRAIN is index 13 in both MP allocation strings.
            allocation = (f"7-2-0100000000000{args.drain}0111" if role == "client2"
                          else "7-1-010000000000000111")
        if args.punch_contact:
            allocation = "7-1-010000000000000000"
        if args.seeing and role == "client1":
            allocation = f"7-1-01000000000000{args.seeing}111"
        settings.update(forcepowers=allocation, g_debugDamage=1, win_noActivate=1, com_showFPS=1,
                        com_showLightCount=1, net_clientServerTimeout=240, net_serverClientTimeout=240)
    if (getattr(args, "landing", False) or getattr(args, "gesture", False) or getattr(args, "roll", False)
            or getattr(args, "death_packs", False) or getattr(args, "disarm", False)):
        settings.update(com_showFPS=1, com_showLightCount=1)
    if getattr(args, "use_repeat", False):
        settings.update(com_showFPS=1, com_showLightCount=1)
    if getattr(args, "gait_fix", None) is not None:
        # Force clients to start opposite the server. Matching the clip
        # without receiving its authoritative cvar must not pass.
        settings["g_fixRunWalkAnims"] = args.gait_fix if role == "server" else 1 - args.gait_fix
    if getattr(args, "landing", False) and role == "server":
        # Probe replication on an otherwise stationary jump. Only the server
        # receives the non-default cap, so a client-side default will diverge.
        settings["g_speed"] = 317
    if getattr(args, "academy_stores", False):
        settings.update(win_noActivate=1, com_showFPS=1, com_showLightCount=1)
    if getattr(args, "academy_pickup", False) and role != "compile":
        settings.update(si_gameType="Team DM", si_warmup=0, win_noActivate=1,
                        com_showFPS=1, com_showLightCount=1, forcepowers="7-1-032330000000001333")
    if getattr(args, "outcast_teams", False):
        settings.update(si_gameType="Team DM", win_noActivate=1, com_showFPS=1, com_showLightCount=1,
                        r_useLightGrid=1, net_clientServerTimeout=240, net_serverClientTimeout=240)
    if getattr(args, "appearance_swap", False) and (role == "server" or not args.academy_spawn):
        # Record actual gait contacts on the replacement body alongside its clock.
        settings.update(developer=1, d_animation=3)
    if getattr(args, "world_movers", False):
        settings.update(developer=1, com_showFPS=1, com_showLightCount=1)
    if args.hud_arena:
        settings.update(developer=1, r_useLightGrid=1)
    if args.hud:
        # Windows can stall both clients for over 40 seconds during cold asset verification.
        settings.update(net_clientServerTimeout=240, net_serverClientTimeout=240, win_noActivate=1,
                        com_showFPS=1, com_showLightCount=1, con_notifyTime=0)
    if (args.deploy or args.packs or getattr(args, "death_packs", False) or args.empty or args.charge_guard
            or getattr(args, "academy_stores", False)):
        settings.update(developer=1, d_weapon=2)
        settings["g_debugWeapon"] = 1
    if getattr(args, "academy_hilts", False):
        settings["d_weapon"] = 3
    if getattr(args, "lightning", False):
        settings.update(d_assets=2, d_weapon=2)
    if args.kick and role != "server":
        settings.update(s_noSound=0, s_showStartSound=1)
    settings.update(options)
    mutual = getattr(args, "guard", None) in ("mutual", "flash")
    if role.startswith("client") and (mutual or getattr(args, "hud_only", False) or getattr(args, "foundations", None)):
        # Leave room for connect under the engine's 64-command limit.
        # Dedicated rules arrive from the server. These hidden clients use
        # window dimensions and never enter a custom fullscreen mode.
        for key in ("g_spawnInvulnerability", "si_gameType",
                    "r_customWidth", "r_customHeight", "net_serverClientTimeout"):
            settings.pop(key, None)
        settings.update(r_renderApi="vulkan", r_hiddenWindow=1, win_viewlog=0, ui_retained=1,
                        fs_screenshotPath="savepath", r_screenshotCopyClipboard=0)
    if role == "server":
        # The dedicated process has no renderer. Keep room for mode-specific rules.
        settings = {k: v for k, v in settings.items() if not k.startswith("r_")}
        # WinMain reads this window flag even without a renderer. Hide the
        # console before startup so moving it later cannot steal input focus.
        settings.update(r_hiddenWindow=1, win_viewlog=0)
        # A previous admission test may have archived its server password.
        settings.setdefault("g_password", "none")
        if getattr(args, "private_duel", False):
            settings["g_privateDuel"] = 1
        settings.setdefault("si_teamDamage", 0)
    cmd = [RUNTIME / (WINDOWS_SERVER if role == "server" else WINDOWS_CLIENT)]
    for k, v in settings.items():
        cmd.extend(["+set", k, str(v)])
    with (profile / "console.log").open("wb") as stream:
        env = os.environ.copy()
        if args.kick and role != "server":
            env["ALSOFT_DRIVERS"] = "null"
        return subprocess.Popen(cmd + commands, cwd=RUNTIME, stdout=stream, stderr=subprocess.STDOUT, env=env,
                                creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0)), log


def position_server_console(server, x):
    """The native WinConsole centers on the primary independently of win_xpos."""
    if os.name != "nt":
        return
    import ctypes
    from ctypes import wintypes as wt

    user = ctypes.WinDLL("user32", use_last_error=True)
    user.FindWindowExW.argtypes = [wt.HWND, wt.HWND, wt.LPCWSTR, wt.LPCWSTR]
    user.FindWindowExW.restype = wt.HWND
    user.GetWindowThreadProcessId.argtypes = [wt.HWND, ctypes.POINTER(wt.DWORD)]
    user.IsWindowVisible.argtypes = [wt.HWND]
    user.GetWindowRect.argtypes = [wt.HWND, ctypes.POINTER(wt.RECT)]
    user.SetWindowPos.argtypes = [wt.HWND, wt.HWND, ctypes.c_int, ctypes.c_int,
                                  ctypes.c_int, ctypes.c_int, wt.UINT]
    end = time.monotonic() + 10
    while server.poll() is None and time.monotonic() < end:
        window = None
        while window := user.FindWindowExW(None, window, "openQ4 WinConsole", None):
            pid = wt.DWORD()
            user.GetWindowThreadProcessId(window, ctypes.byref(pid))
            if pid.value != server.pid:
                continue
            if not user.IsWindowVisible(window):
                return
            # Keep the console below the two 720p clients without taking focus.
            no_size_order_activate = 0x0001 | 0x0004 | 0x0010
            if not user.SetWindowPos(window, None, x, 845, 0, 0, no_size_order_activate):
                raise ctypes.WinError(ctypes.get_last_error())
            rect = wt.RECT()
            if user.GetWindowRect(window, ctypes.byref(rect)) and rect.left == x:
                print("Dedicated console", server.pid, "at", rect.left, rect.top, flush=True)
                return
        time.sleep(0.05)
    raise RuntimeError("Could not position the dedicated test console")


def wait(proc, log, token, timeout=60, server=None, poll_interval=0.25):
    end = time.monotonic() + timeout
    while time.monotonic() < end:
        if log.exists():
            data = log.read_text(errors="replace")
            error = re.search(r"^ERROR: .*|server sent malformed snapshot \d+; disconnecting safely", data, re.M)
            if error:
                raise RuntimeError(f"{log}: {error[0]}")
            if "extra commands were ignored" in data:
                raise RuntimeError(f"Truncated command line in {log}")
            if (token.search(data) if isinstance(token, re.Pattern) else token in data):
                return
        if proc.poll() is not None or (server and server.poll() is not None):
            break
        time.sleep(poll_interval)
    raise RuntimeError(f"Missing {token} in {log}")


# JK2MP bg_weapons.c costs and g_weapon.c launch counts (Disruptor is hitscan).
ARSENAL = [(1, 1, 3, 1), (5, 0, 1, 1), (7, 1, 15, 2), (5, 1, 8, 1), (7, 0, 10, 5),
           (4, 1, 5, 1), (6, 0, 8, 1), (3, 0, 5, 0), (8, 0, 1, 1), (1, 0, 2, 1), (8, 1, 2, 1), (0, 0, 2, 1)]


def check_thermal(log, clients):
    data = log.read_text(errors="replace")
    launched = re.findall(r"THERMAL_EVENT (\d+) (\d+) launch ([01])", data)
    if [alt for _, _, alt in launched] != ["0", "1"]:
        raise RuntimeError(f"Thermal launch sequence {launched}")
    for start, spawn, alt in launched:
        events = re.findall(rf"THERMAL_EVENT (\d+) {spawn} (\w+)", data)
        times = [int(t) - int(start) for t, _ in events]
        print("Thermal", spawn, events, times)
        if alt == "0":
            if ([event for _, event in events] != ["launch", "warning", "fuse"] or
                    not 3000 <= times[1] < 3016 or not 500 <= times[2] - times[1] < 516):
                raise RuntimeError(f"Timed thermal sequence {events}")
        elif [event for _, event in events] != ["launch", "impact"] or times[1] >= 3000:
            raise RuntimeError(f"Impact thermal sequence {events}")
        for client in clients:
            if client:
                seen = re.findall(rf"THERMAL_EVENT \d+ {spawn} (\w+)", client.read_text(errors="replace"))
                if seen != ["launch", "confirmed"]:
                    raise RuntimeError(f"Thermal {spawn} on {client}: {seen}")


def check_mounts(log, clients, count):
    mount = r"JKX_MOUNT spawn=(\d+) armed=(\d+) origin=\(([^)]+)\) axis=\(([^)]+)\)"
    expected = re.findall(mount, log.read_text(errors="replace"))
    if len(expected) != count or len({key for key, *_ in expected}) != count:
        raise RuntimeError(f"Expected {count} distinct server mounts, saw {expected}")
    for client in clients:
        if client is None:
            continue
        data = client.read_text(errors="replace")
        actual = re.findall(mount, data)
        if "JKX_DEPLOY_STUCK" in data or len(actual) != len(expected):
            raise RuntimeError(f"Local collision or wrong mount count on {client}: {actual}")
        for sent, seen in zip(sorted(expected), sorted(actual), strict=True):
            if sent[:3] != seen[:3] or any(abs(float(a) - float(b)) > 0.001
                                           for a, b in zip(sent[3].split(), seen[3].split(), strict=True)):
                raise RuntimeError(f"Mount mismatch on {client}: {sent} / {seen}")


def check_deployment(log, path, observer):
    check_thermal(log, (path, observer))
    check_mounts(log, (path, observer), 3)
    slot = int(observer is not None)
    weapons = [("9", "0", "9"), ("9", "1", "8"), ("11", "0", "4"), ("10", "0", "4"), ("10", "1", "3")]
    cues = [(name, mode) for name in ("thermal", "detpack", "tripmine") for mode in ("0", "1")]
    for trace in (log, path, observer):
        if trace is None:
            continue
        data = trace.read_text(errors="replace")
        shots = re.findall(rf"JKX_SHOT slot={slot} frame=\d+ weapon=(\d+) alt=(\d) cost=1 remaining=(\d+)", data)
        launches = re.findall(rf"JKX_LAUNCH slot={slot} weapon=(\d+) spawn=(\d+)", data)
        feedback = re.findall(r"WEAPON_CUE actor=\S+ weapon=weapon_(thermal|detpack|tripmine) alt=(\d)", data)
        remote = re.findall(r"JKX_DETPACK_REMOTE count=(\d+) ammo=(\d+)", data)
        print(trace.parents[2].name, shots, "launches", len(launches), "remote", remote, "cues", feedback)
        if shots != ([] if trace == observer else weapons) or feedback != cues:
            raise RuntimeError(f"Incorrect ammo or presentation on {trace}")
        check_body_shots(data, slot, [9, 9, 11, 11, 10, 10])
        if trace == log:
            if [s for s, _ in launches] != [s for s, _, _ in weapons] or len(set(k for _, k in launches)) != 5:
                raise RuntimeError("Incorrect server projectile identities")
            stuck = re.findall(r"JKX_DEPLOY_STUCK name=\S+ role=(\d) proximity=(\d)", data)
            if stuck != [("2", "0"), ("1", "0"), ("1", "1")] or remote != [("1", "4")]:
                raise RuntimeError(f"Deployment or detonation failed {stuck}")
        elif launches or remote != ([] if trace == observer else [("0", "4")]) or "JKX_DEPLOY_TRIGGER" in data:
            raise RuntimeError(f"Unexpected client simulation on {trace}")


def check_rocket(server, held, released, observer, duration):
    shot = r"JKX_SHOT slot=1 frame=(\d+) weapon=8 alt=1 cost=2 remaining=8 projectiles=1"
    launches = r"JKX_LAUNCH slot=1 weapon=8 spawn=(\d+)"
    feedback = r"JKX_ROCKET_LOCK slot=1 target=0 elapsed=(\d+)"
    pose = r"JKX_FIRE_POSE slot=1 frame=(\d+) weapon=8 alt=1 replay=0"
    if len(re.findall(launches, server)) != 1 or re.search(launches, held + released + observer):
        raise RuntimeError("Rocket launch authority")
    for data in (server, held + released):
        shots = re.findall(shot, data)
        locks = re.findall(feedback, data)
        if len(shots) != 1 or re.findall(pose, data) != shots:
            raise RuntimeError(f"Rocket shot or pose count {shots}, {re.findall(pose, data)}")
        if len(locks) != int(duration >= 600) or any(not 600 <= int(t) < 630 for t in locks):
            raise RuntimeError(f"Rocket lock feedback {locks}")
    result = re.findall(r"JKX_ROCKET_RELEASE slot=1 target=0 elapsed=(\d+) guided=(\d)", server)
    # waitMsec advances on the console clock. Compare the simulated interval
    # to the actual held commands, including the first frame before charging.
    for data in (server, held + released):
        press = re.search(r"JKX_TRIGGER slot=1 frame=(\d+) weapon=8 ammo=10 deadline=0 charge=-1", data)
        if not press:
            raise RuntimeError("Missing rocket press")
        elapsed = (int(re.search(shot, data)[1]) - int(press[1])) * 16
        if result != [(str(elapsed), str(int(duration >= 750)))] or (elapsed >= 750) != (duration >= 750):
            raise RuntimeError(f"Rocket guidance {result}, held {elapsed} ms")
    if len(re.findall(pose, observer)) != 1 or "JKX_ROCKET_RELEASE " in held + released + observer:
        raise RuntimeError(f"Incorrect remote presentation or guidance {re.findall(pose, observer)}")
    for data in (server, held + released, observer):
        check_body_shots(data, 1, [8])
    aim = r"JKX_ROCKET_AIM slot=1 hit=0 eligible=1 start=\(([^)]+)\)"
    starts = set(re.findall(aim, server))
    if len(starts) != 1 or set(re.findall(aim, held)) != starts:
        raise RuntimeError(f"Stationary aim mismatch {starts} vs {set(re.findall(aim, held))}")
    victims = []
    for data in (server, observer):
        hp = [int(h) for h in re.findall(r"JKX_MOVE client=0 .*?replay=0 .*?hp=(-?\d+)", data)]
        victims.append(min(hp))
    if victims[0] != victims[1] or victims[0] >= 100:
        raise RuntimeError(f"Damage did not reconcile {victims}")
    print("Rocket release", result, "aim", starts, "victim HP", victims)


def check_bolt_graphics(log, path, shooter=0, *, charge_sequence=False):
    # A server launch alone doesn't prove the model-less projectile reached Present.
    slots = {"0", "1", "4", "5", "6"}
    expected = {spawn: slot for slot, spawn in re.findall(
        rf"JKX_LAUNCH slot={shooter} weapon=(\d+) spawn=(\d+)", log.read_text(errors="replace")) if slot in slots}
    data = path.read_text(errors="replace")
    rendered = set(re.findall(r"JKX_BOLT_RENDER spawn=(\d+) profile=\S+ layers=[1-9]\d*", data))
    if charge_sequence:
        # WP_DEMP2_AltFire traces immediately. Its validated server launch produces
        # a shell event, unlike the travelling primary in the arsenal scenario.
        shells = {spawn for spawn, slot in expected.items() if slot == "6"}
        if len(shells) != 1 or shells & rendered:
            raise RuntimeError(f"Expected one non-travelling DEMP2 alternate: {shells}, rendered {rendered}")
        del expected[shells.pop()]
    if path.parents[2].name == f"client{shooter + 1}":
        previews = data.count("JKX_BOLT_PREVIEW ")
        confirmed = data.count("JKX_BOLT_HANDOFF ")
        if previews != len(expected) or confirmed != previews:
            raise RuntimeError(f"Bolt prediction and handoff counts {previews}, {confirmed}, expected {len(expected)}")
    completed = set(re.findall(rf"JKX_BOLT_TERMINAL spawn=(\d+) owner={shooter}\b", data)) & expected.keys()
    if completed & rendered:
        raise RuntimeError(f"Already completed bolts rendered again: {completed & rendered}")
    missing = {spawn: slot for spawn, slot in expected.items() if spawn not in rendered | completed}
    if not expected or missing:
        raise RuntimeError(f"Missing client bolt graphics by spawn and weapon: {missing}")
    print("Client rendered", len(expected) - len(completed), "model-less projectiles, terminal only", len(completed))


def check_arsenal(log, path):
    expected = [(s, a, cost) for s, a, cost, count in ARSENAL]
    launches = [s for s, a, cost, count in ARSENAL for _ in range(count)]
    for trace in (log, path):
        data = trace.read_text(errors="replace")
        if re.search(r"EVENT_ACK seq -?\d+ while not expecting one", data):
            raise RuntimeError(f"Unmatched weapon acknowledgement on {trace}")
        shots = re.findall(r"JKX_SHOT slot=0 frame=(\d+) weapon=(\d+) alt=(\d) cost=(\d+) remaining=(\d+)", data)
        fired = [(int(s), int(a), int(cost)) for _, s, a, cost, _ in shots]
        actual = re.findall(r"JKX_LAUNCH slot=0 weapon=(\d+) spawn=(\d+)", data)
        # Check shared pools across switches, including the return to blaster and rockets.
        reserves = [int(row[4]) for row in shots]
        print(trace.parents[2].name, "remaining", reserves, "launches", len(actual))
        if reserves != [297, 399, 384, 376, 366, 295, 287, 282, 9, 295, 7, 293]:
            raise RuntimeError(f"Incorrect ammunition after switching on {trace}: {shots}")
        if fired != expected or [int(s) for s, _ in actual] != (launches if trace == log else []):
            raise RuntimeError(f"Incorrect firing sequence on {trace}")
        if len(set(spawn for _, spawn in actual)) != len(actual):
            raise RuntimeError("Repeated projectile launch")
        poses = re.findall(r"JKX_FIRE_POSE slot=0 frame=(\d+) weapon=(\d+) alt=(\d) replay=(\d)", data)
        # Bryar owns its firing animation outside jkxWeapon::FireShot's pose trace.
        if poses != [(frame, s, a, "0") for frame, s, a, _, _ in shots if s != "0"]:
            raise RuntimeError(f"Incorrect firing poses {poses}")
        check_body_shots(data, 0, [slot for slot, *_ in ARSENAL])


def check_input_rejection(authority, local):
    rejected = re.findall(r"JKX_DENY slot=0 life=(\d+) frame=(\d+) action=(\w+)", authority)
    if len(rejected) != 2 or {row[2] for row in rejected} != {"jump", "attack"} or "JKX_DENY" in local:
        raise RuntimeError(f"Missing server rejections {rejected}")
    life, frame, _ = rejected[0]
    movement = rf"JKX_MOVE client=0 life={life} frame=(\d+) replay=0 up=(-?\d+) z=([\d.]+) jump=(\d) force=(\d) energy=(\d+)"
    reserve = rf"JKX_RESERVE slot=0 life={life} frame=(\d+) ammo=(\d+) deadline=(\d+)"
    shots = r"JKX_SHOT slot=0 frame=(\d+) weapon=1 alt=0 cost=(\d+) remaining=(\d+) projectiles=1"
    poses = r"JKX_FIRE_POSE slot=0 frame=(\d+) weapon=1 alt=0 replay=(\d)"
    denied, retry = local.split("INPUT_DENIED", 1)[1].split("INPUT_RETRY", 1)
    first = re.findall(shots, denied)
    second = re.findall(shots, retry)
    accepted = re.findall(shots, authority)
    _, veto, after = denied.partition(f"JKX_VETO slot=0 life={life} ")
    # A full round trip can exceed the E-11's 350 ms refire interval.
    # Only new shots before receipt are legal. Never replay a pose.
    if not veto or not first or re.findall(shots, after) or len(second) != 1 or len(accepted) != 1 or (
            first[0][1:] != second[0][1:] or first[0][1:] != accepted[0][1:]):
        raise RuntimeError(f"Charge or duplicate shot {first}, {second}, {accepted}")
    for data, fired in ((denied, first), (retry, second), (authority, accepted)):
        if re.findall(poses, data) != [(row[0], "0") for row in fired]:
            raise RuntimeError(f"Unexpected playback {re.findall(poses, data)}")
    launches = r"JKX_LAUNCH slot=0 weapon=1 spawn=(\d+)"
    if re.search(launches, local) or len(re.findall(launches, authority)) != 1:
        raise RuntimeError("Only the accepted server shot should launch a projectile")
    ammo = int(first[0][2]) + int(first[0][1])
    for i, (tick, cost, remaining) in enumerate(first):
        if int(cost) != 2 or int(remaining) != ammo - 2 * (i + 1) or (i and int(tick) - int(first[i-1][0]) < 21):
            raise RuntimeError(f"Incorrect pre-veto refire {first}")
    held = denied.split("RELEASE_DENIED", 1)[0]
    reserves = re.findall(reserve, held)
    moves = re.findall(movement, held)
    if not moves or not reserves or not any(m[3] == "1" for m in moves):
        raise RuntimeError("Client never predicted the rejected jump")
    floor = next(float(m[2]) for m in re.findall(movement, authority) if m[0] == frame)
    if not any(int(a) < ammo for _, a, _ in reserves) or int(reserves[-1][1]) != ammo or int(reserves[-1][2]):
        raise RuntimeError(f"Shot recovery failed {reserves[-2:]}")
    if any(abs(float(m[2]) - floor) > 0.1 or m[3:] != ("0", "0", "100") for m in moves[-10:]):
        raise RuntimeError(f"Rejected movement survived correction {moves[-1]}")
    for data in (authority, retry):
        rows = re.findall(movement, data)
        if not any(m[4] == "1" for m in rows) or rows[-1][3:5] != ("0", "0"):
            raise RuntimeError("Retry did not complete a Force jump")
    if any(m[3] != "0" for m in re.findall(movement, authority) if int(frame) <= int(m[0]) < int(accepted[0][0])):
        raise RuntimeError("Rejected jump ran on authority")
    print("Denied", rejected, "predicted", first, "restored", reserves[-1], "retry", second, "server", accepted)


def check_landing(trace):
    data = trace.read_text(errors="replace")
    movement = {int(frame) * 16: (int(up), float(z)) for frame, up, z in re.findall(
        r"JKX_MOVE client=0 life=\d+ frame=(\d+) replay=0 up=(-?\d+) z=(-?[\d.]+)", data)}
    gait = {int(t): (int(ground), legs.upper()) for t, ground, legs in re.findall(
        r"JKX_GAIT slot=0 time=(\d+) .*?ground=(\d) .*?legs=(\w+)", data)}
    launches = [t for t, (up, _) in movement.items() if up > 0 and movement.get(t - 16, (0,))[0] <= 0]
    if len(launches) != 3:
        raise RuntimeError(f"Expected three jump presses on {trace}, got {launches}")
    contacts = []
    for i, t in enumerate(launches):
        floor = movement[t - 16][1]
        contact = next((now for now, (ground, _) in gait.items()
                        if now > t and ground and gait.get(now - 16, (1,))[0] == 0), None)
        if not contact or contact >= t + 1800:
            raise RuntimeError(f"Missing landing after {t} on {trace}")
        height = max(z for now, (_, z) in movement.items() if t <= now <= contact) - floor
        if height <= 0 or (height >= 64) != bool(i):
            raise RuntimeError(f"Unexpected jump clearance {height} on {trace} after {t}")
        contacts.append(contact)
        print(trace.parents[2].name, "takeoff", t, "height", round(height, 2), "touchdown", contact)
    # Both titles use TIMER_LAND = 130. At 16 ms ticks the last held
    # sample is +128, and ordinary locomotion must resume at +144.
    shots = [int(t) for t in re.findall(
        r"JKX_BODY_SHOT slot=0 time=(\d+) weapon=0 torso=(?i:BOTH_ATTACK2)\b", data) if int(t) >= launches[0]]
    if len(shots) != 1 or not 0 < contacts[2] - shots[0] <= 200:
        raise RuntimeError(f"Expected a pistol shot during final descent before {contacts[2]} on {trace}: {shots}")
    expected = [t for c in contacts[1:] for t in range(c, c + 130, 16)]
    samples = [(int(t), int(start), clip, legs.upper(), torso.upper()) for t, start, clip, legs, torso in re.findall(
        r"JKX_AIR slot=0 time=(\d+) start=(\d+) request=(BOTH_LAND\w+) legs=(\w+) torso=(\w+)", data)
        if int(t) >= launches[0]]
    if samples != [(t, c, "BOTH_LAND1", "BOTH_LAND1", "TORSO_WEAPONREADY2")
                   for c in contacts[1:] for t in range(c, c + 130, 16)]:
        raise RuntimeError(f"Incorrect landing hold or torso at {contacts} on {trace}: {samples}")
    actual = [t for t, (_, legs) in gait.items() if t >= launches[0] and legs.startswith("BOTH_LAND")]
    if actual != expected or any(gait.get(c + 144) != (1, "BOTH_STAND1") for c in contacts[1:]):
        raise RuntimeError(f"Landing recovery at {contacts} on {trace}: {actual}, {gait.get(expected[-1] + 16)}")
    return contacts


def check_jump(log, slot):
    states = [dict(re.findall(r"(\w+)=([-\d.]+)", line))
              for line in log.read_text(errors="replace").splitlines()
              if line.startswith(f"JKX_MOVE client={slot} ")]
    airborne = [s for s in states if s["force"] == "1"]
    if not airborne or min(int(s["energy"]) for s in airborne) >= 100:
        raise RuntimeError(f"No Force jump cost on {log}")
    if states[-1]["force"] != "0" or states[-1]["jump"] != "0":
        raise RuntimeError(f"No landing on {log}")
    result = (airborne[0]["frame"], max(float(s["z"]) for s in airborne),
              min(int(s["energy"]) for s in airborne))
    print(log.parents[2].name, slot, result, "replayed", sum(s["replay"] == "1" for s in states))
    return result


def check_combat(path, server, slot):
    results = []
    for trace in (path, server):
        data = trace.read_text(errors="replace")
        casts = re.findall(rf"JKX_CAST slot={slot} .*?replay=0 impulse=56 energy=(\d+)", data)
        if len(casts) != 2 or (trace == server and casts[0] != casts[1]):
            raise RuntimeError(f"Speed activation or cancellation failed on {trace}: {casts}")
        settled = {int(frame): int(energy) for frame, energy in re.findall(
            rf"JKX_MOVE client={slot} life=\d+ frame=(\d+).*?energy=(\d+) speed=[1-9]\d*", data)}
        ammo = [int(a) for a in re.findall(rf"JKX_TRIGGER slot={slot} .*?weapon=1 ammo=(\d+)", data)]
        if not ammo or ammo[-1] >= ammo[0]:
            raise RuntimeError(f"E-11 did not spend ammunition on {trace}")
        strikes = set(re.findall(rf"JKX_CUT slot={slot} .*?move=(\d+) start=(\d+) end=(\d+) phase=2", data))
        if not strikes:
            raise RuntimeError(f"No saber strike on {trace}")
        results.append((casts, settled, ammo[-1], strikes))
    client, authority = results
    print("speed energy", client[0], authority[0], "E-11 remaining", client[2], authority[2])
    print("Saber strike move, start and end", client[3], authority[3])
    if not client[3] & authority[3]:
        raise RuntimeError("No matching authoritative saber strike")
    common = sorted(client[1].keys() & authority[1].keys())
    if not common or client[1][common[-1]] != authority[1][common[-1]] or client[2] != authority[2]:
        raise RuntimeError("Force or ammo did not reconcile")


def aerial_samples(data, slot, move, start):
    launches = re.findall(rf"JKX_SABER_LAUNCH slot={slot} time=(\d+) move=(\d+) velocity=(\S+)", data)
    if len(launches) != 1 or launches[0][:2] != (str(start), move):
        raise RuntimeError(f"Unexpected launch count or timing {launches}")
    x, y, z = map(float, launches[0][2].split(","))
    if x or abs(y) != (300 if move == "15" else 50) or not (z == 280 if move == "15" else 200 <= z <= 400):
        raise RuntimeError(f"Unexpected launch velocity {launches}")
    samples = [(int(f) * 16, float(h), float(pos)) for f, h, pos in re.findall(
        rf"JKX_MOVE client={slot} life=\d+ frame=(\d+) replay=0 up=-?\d+ z=(-?[\d.]+) .*? y=(-?[\d.]+)", data)
        if int(f) * 16 >= start]
    apex = max(samples, key=lambda row: row[1])
    if samples[0][0] != start or apex[1] <= samples[0][1] or samples[-1][1] >= samples[0][1]:
        raise RuntimeError(f"Missing ascent or descent {samples[0]} {apex} {samples[-1]}")
    return launches, samples[0], apex


def check_special_input(data, slot, move, start, end):
    rows = [(int(t), int(f)) for t, f in re.findall(
        rf"JKX_SPECIAL_INPUT slot={slot} time=(\d+) move={move} forward=(-?\d+) right=0 up=0", data)]
    if not rows or rows[0][0] > start + 32 or rows[-1][0] < end - 32:
        raise RuntimeError(f"Missing special input interval {start}..{end}: {rows[:1]} {rows[-1:]}")
    if any(not start < t < end or f != (127 if move == 14 and end - t > 500 else 0) for t, f in rows):
        raise RuntimeError(f"Bad special input {rows}")


def check_lock_preview(client, outcome, start, end, event="PREVIEW", slot=1):
    rows = re.findall(rf"JKX_BREAK_{event} slot={slot} release=(\d+) start=(\d+) until=(\d+) torso=(\w+) legs=(\w+)", client)
    clip = {"1": "BOTH_A3_T__B_", "2": "BOTH_K1_S1_T_", "3": "BOTH_CWCIRCLEBREAK",
            "4": "BOTH_CCWCIRCLEBREAK"}[outcome]
    if rows != [(outcome, str(start), end, clip, clip)]:
        raise RuntimeError(f"{event} break {rows} vs {clip} {start}..{end}")
    print("Lock break", event, rows)


def check_clash_frames(owner, start, end, *, require_decay=False):
    """JK2MP cg_event.c overwrites one g_saberFlashPos before CG_SaberClashFlare."""
    latest = None
    clock = None
    draws = 0
    shown = 0
    shrinking = False
    previous = None
    for event in re.finditer(r"JKX_CLASH_RECEIPT contact=(\d+) present=(\d+)\s+"
                             r"JKX_CLASH slot=\d+ life=\d+ contact=\1 point=([^\r\n]+)"
                             r"|JKX_CLASH_DRAW age=(\d+) size=([.\d]+) point=([^\r\n]+)", owner):
        contact, present, point, age, size, rendered = event.groups()
        if contact:
            if latest and not shown and int(present) != clock:
                raise RuntimeError(f"No clash flash at {latest} before the next presentation tick")
            if int(contact) >= end:
                break
            if int(contact) >= start:
                latest, clock, shown = point, int(present), 0
                previous = None
        elif latest:
            if rendered != latest or not 0 <= int(age) < 100 or float(size) <= 0:
                raise RuntimeError(f"Stale clash flash at {rendered}, age {age}, expected {latest}")
            if previous and int(age) > previous[0] and float(size) < previous[1]:
                shrinking = True
            previous = int(age), float(size)
            shown += 1
            draws += 1
    if not shown:
        raise RuntimeError(f"No clash flash for the last received point {latest}")
    if require_decay and not shrinking:
        raise RuntimeError("No visible shrink between redraws of the same clash")
    return draws


def check_clash_delivery(authority, peers, start, end, *, require_decay=False):
    # The other blade can take an independent idle sample 16 ms after a
    # strike. Require a separate trace for every impact, including idle ones.
    impacts = [int(t) for t in re.findall(r"SABER_CLASH t=(\d+)", authority) if start <= int(t) < end]
    if not impacts or impacts[0] != start or len(set(impacts)) != len(impacts):
        raise RuntimeError(f"Expected a single first impact at {start}, saw {impacts}")
    for t in impacts[1:]:
        if not re.search(rf"SABER_PLAYER_SWEEP t={t} .*baseDamage=5\.00 .*guard=1", authority):
            raise RuntimeError(f"Unexpected second strike at {t}")

    def contacts(data, tag):
        return [row for row in re.findall(rf"{tag} slot=(\d+) life=(\d+) contact=(\d+) point=([^\r\n]+)", data)
                if start <= int(row[2]) < end]

    sent = contacts(authority, "JKX_CLASH_SENT")
    if [int(row[2]) for row in sent] != impacts:
        raise RuntimeError(f"Clash send mismatch {sent} vs {impacts}")
    for slot, owner in enumerate(peers):
        received = contacts(owner, "JKX_CLASH")
        if sent != received:
            raise RuntimeError(f"Slot {slot} clash delivery {received} vs {sent}")
        for _, _, _, point in received:
            if not re.search(rf"SABER_HILT_SOUND .*sample=sound/jk2/weapons/saber/saberblock[1-9]\.wav "
                             rf"origin={re.escape(point)} duration=", owner):
                raise RuntimeError(f"Slot {slot} missing block sound request at {point}")
        draws = check_clash_frames(owner, start, end, require_decay=require_decay)
        print("Impact feedback", slot, received, "drawn frames", draws)


def check_clash_hud(authority, peers):
    # The flash follows confirmed contact, including idle blade crossings.
    # Mutual guard independently requires a damaging cut and both recoils.
    contact = re.search(r"SABER_CLASH t=(\d+)", authority)
    if not contact or any("Vulkan: created swapchain 1280x720" not in peer or
                          "RETAINED_GUI_LOADED guis/hud/status_flash.rui" not in peer for peer in peers):
        raise RuntimeError("Missing server contact or client flash document")
    start = int(contact[1])
    check_clash_delivery(authority, peers, start, start + 100, require_decay=True)


def check_recoil_receipt(slot, owner, start, end):
    """Distinguish late confirmation, wrong prediction and expired state."""
    seeds = re.findall(rf"JKX_SWEEP_SEED slot={slot} tick=(\d+) snapshot=(\d+) contact=([01]) distance=(\S+)", owner)
    for tick, snapshot, contact, distance in seeds:
        if int(tick) - int(snapshot) != 16:
            raise RuntimeError(f"Discontinuous guard sweep on {slot} at {snapshot}..{tick}")
        if int(tick) == start and contact == "1":
            print("Guard on first replayed command", slot, tick, "separation", distance)
    acks = re.findall(rf"JKX_HELD_ACK slot={slot} command=(\d+) present=(\d+) move=26 "
                      rf"start={start} end={end} local=(\d+) since=(\d+)", owner)
    if not acks:
        raise RuntimeError(f"No authoritative recoil receipt for slot {slot} at {start}")
    command, present, local, since = map(int, acks[0])
    cuts = [(int(frame) * 16, int(move), int(begin), int(finish), clip)
            for frame, move, begin, finish, clip in re.findall(
                rf"JKX_CUT slot={slot} frame=(\d+) move=(\d+) start=(\d+) end=(\d+) .*?clip=(\w+)", owner)]
    seen = [(time, begin) for time, move, begin, finish, clip in cuts
            if time <= present and begin < end and finish > start and move == 26 and clip == "BOTH_R2__R_S1"]
    print("Owner recoil", slot, "first ACK", command, "present", present, "ms remaining", end - present,
          "local", local, "since", since, "first predicted frame/start", seen[:1])
    replay = re.findall(rf"JKX_REPLAY_(CLASH|RETIME) slot={slot} tick=(\d+) present=(\d+)", owner)
    if replay:
        binds = re.findall(rf"SABER_BIND actor=player{slot+1} move=26 .*?event=blade_contact", owner)
        played = [(int(t), int(begin)) for t, begin in re.findall(
            rf"SABER_POSE t=(\d+) actor=player{slot+1} move=26 torso=BOTH_R2__R_S1 frame=\d+ start=(\d+)", owner)
            if start <= int(t) < end]
        if len(binds) != 1 or not played or sum(event == "CLASH" for event, _, _ in replay) > 1:
            raise RuntimeError(f"Owner {slot} recoil binds {len(binds)}, poses {played}, replay {replay}")
        print("Owner return", slot, "poses", len(played), "exact poses", sum(b == start for _, b in played),
              "replay", replay)
    views = [(int(t), int(frame), int(begin), int(finish)) for t, frame, begin, finish in re.findall(
        rf"JKX_SABER_VIEW slot={slot} time=(\d+) torso=BOTH_R2__R_S1 frame=(\d+) start=(\d+) end=(\d+)", owner)
        if start <= int(t) < end and int(begin) <= int(t) < int(finish)]
    if not views:
        raise RuntimeError(f"No owner return reached the view during {start}..{end} on {slot}")
    exact = [v for v in views if v[2:] == (start, end)]
    print("Owner view", slot, "draws", len(views), "first", views[0], "exact", len(exact), "last", views[-1])
    if present < end:
        return
    # Require a later pose sample. A truncated trace cannot demonstrate cleanup.
    poses = [(int(t), int(move)) for t, move in re.findall(
        rf"SABER_POSE t=(\d+) actor=player{slot+1} move=(\d+)", owner) if int(t) > present]
    if not poses:
        raise RuntimeError(f"No owner pose after late confirmation for {slot}")
    stale = [(time, move) for time, move, begin, _, _ in cuts
             if time > present and begin < end and move in (8, 26, 29)]
    if stale or poses[0][1] in (8, 26, 29):
        raise RuntimeError(f"Expired cut or return survived confirmation on {slot}: {poses[:1]}, {stale[:2]}")
    print("Owner after late ACK", slot, poses[0])


def check_remote_approach(authority, owner, remote, begin, start, end):
    """Match physical positions on the contact tick, independently of the rendered pose."""
    actual = re.search(rf"JKX_MOVE client={remote} life=(\d+) frame={start // 16} replay=0 .*?"
                       r"x=(\S+) y=(\S+) yaw=", authority)
    if not actual:
        raise RuntimeError(f"No authoritative position for slot {remote} at contact")
    life, x, y = actual.groups()
    samples = re.findall(rf"JKX_REMOTE_MOTION slot={remote} life={life} snapshot=(\d+) present=(\d+) "
                         r"x=(\S+) y=(\S+) vx=(\S+) vy=(\S+) yaw=", owner)
    approach = [(int(t), int(now), float(vy)) for t, now, _, _, _, vy in samples
                if begin - 160 <= int(t) <= start and float(vy) != 0]
    if not samples:
        raise RuntimeError(f"No remote snapshots for slot {remote} life {life}")
    replay = re.findall(rf"JKX_REPLAY_MOTION slot={remote} life={life} tick={start} present=(\d+) snapshot=(\d+) "
                        r"x=(\S+) y=(\S+) forward=(-?\d+) move=8\b", owner)
    positions = [(int(now), int(snapshot), float(px), float(py), int(forward))
                 for now, snapshot, px, py, forward in replay if int(now) < end]
    print("Remote", remote, "first moving snapshot", approach[:1], "server XY", x, y,
          "replayed at contact before expiry", positions)


def check_mutual_guard(authority, peers):
    clash = re.search(r"SABER_PLAYER_SWEEP t=(\d+) move=8 power=2 baseDamage=60\.00 .*guard=1", authority)
    if not clash:
        raise RuntimeError("No direct blade interception during a damaging cut")
    start = int(clash[1])
    end = start + 350
    # Raven visits every active player each server frame. An earlier
    # accepted body hit can put just that attacker on a 100 ms cooldown.
    strikes = [(slot, int(t)) for slot, t in re.findall(
        r"SABER_BIND actor=player([12]) move=8 .*?start=(\d+) end=\d+ event=advance", authority)
        if int(t) <= start]
    wounds = [(slot, int(t)) for t, slot in re.findall(
        r"SABER_PLAYER_PASS t=(\d+) attacker=player([12]) .*?move=8 style=2 trace=60\b", authority)
        if int(t) < start]
    sweeps = [int(t) for t in re.findall(r"SABER_PLAYER_SWEEP t=(\d+) move=8 power=2 baseDamage=60\.00", authority)
              if int(t) <= start]
    expected = sorted(t for slot, begin in strikes for t in range(begin, start + 1, 16)
                      if not any(actor == slot and hit < t <= hit + 100 for actor, hit in wounds))
    if len(strikes) != 2 or {slot for slot, _ in strikes} != {"1", "2"} or sweeps != expected:
        raise RuntimeError(f"Mutual sweep schedule {sweeps} vs {expected} for {strikes}")
    check_clash_delivery(authority, peers, start, end)
    missing = []
    for slot, owner in enumerate(peers):
        remote = 1 - slot
        strike = re.search(rf"SABER_BIND actor=player{remote+1} move=8 clip=(\w+) .*?"
                           r"start=(\d+) end=(\d+) event=advance", authority)
        if not strike:
            raise RuntimeError(f"No authoritative strike for {remote}")
        preview = re.findall(rf"JKX_REMOTE_STRIKE slot={remote} time=(\d+) move=(\d+) start=(\d+) end=(\d+) clip=(\w+)", owner)
        stale = [(tick, deadline) for tick, deadline in re.findall(
            rf"SABER_POSE t=(\d+) actor=player{remote+1} move=22 .*?end=(\d+)", owner)
            if int(deadline) <= int(tick) <= start]
        if stale:
            raise RuntimeError(f"Expired remote windup on {remote} at {stale[0]}")
        if preview:
            clip, begin, finish = strike.groups()
            if len(preview) != 1 or preview[0][1:] != ("8", begin, finish, clip):
                raise RuntimeError(f"Remote windup mismatch {preview} vs {strike.groups()}")
            shown = int(preview[0][0])
            sample = re.search(rf"SABER_POSE t={start} actor=player{remote+1} move=8 torso={clip} .*?start={begin} end={finish} ", owner)
            if shown <= start and not sample:
                actual = re.findall(rf"SABER_POSE t={start} actor=player{remote+1} .*", owner)
                raise RuntimeError(f"Remote strike {remote} lost before contact {start}, preview {preview}, pose {actual}")
            print("Remote strike", remote, begin, finish, "shown", shown)
        for action in ("attack=1", "forward=127"):
            relay = re.search(rf"JKX_RELAY slot={remote} .*?present=(\d+) .*?{action}\b", owner)
            print("First relayed", remote, action, "relative to clash", int(relay[1]) - start if relay else None)
        check_remote_approach(authority, owner, remote, int(strike[2]), start, end)
        check_recoil_receipt(slot, owner, start, end)
        corrected = re.findall(rf"JKX_RECOVERY slot={slot} strike=(\d+) local=(\d+) move=26 "
                               rf"start={start} end={end} present=(\d+)", owner)
        if len(corrected) > 1:
            raise RuntimeError(f"Repeated correction for {slot}: {corrected}")
        for strike, previous, present in corrected:
            print("Reconciled", slot, strike, previous, start, end, present)
            if int(present) >= end:
                frames = re.findall(rf"JKX_CUT slot={slot} frame=(\d+) move={previous} start=(\d+)", owner)
                if any(int(frame) * 16 > int(present) and int(t) < int(present) for frame, t in frames):
                    raise RuntimeError(f"Expired recovery kept running on {slot}")
        binds = re.findall(rf"SABER_BIND actor=player{slot+1} move=26 clip=BOTH_R2__R_S1 .*"
                           rf"start={start} end={end} event=blade_contact", authority)
        if len(binds) != 1:
            raise RuntimeError(f"Slot {slot} expected one recoil at {start}, got {binds}")
        if not re.search(rf"JKX_REMOTE slot={slot} move=26 end={end} style=2 clip=BOTH_R2__R_S1\b", peers[1-slot]):
            raise RuntimeError(f"Missing remote recoil for {slot}")
        if not re.search(rf"JKX_CUT slot={slot} .* move=26 start={start} end={end} .* clip=BOTH_R2__R_S1\b", owner):
            missing.append(slot)
    if missing:
        raise RuntimeError(f"Missing owner recoil for {missing} during {start}..{end}")
    print("Mutual recoil", start, end)


def held_guard_presentations(authority, defender, binds):
    # Player snapshots carry one guardTime/guardMove. An independent idle
    # contact on the next command can replace the strike before the snapshot.
    # Require both clash deliveries and acknowledgement of the exact later
    # bind on that same presentation tick before expecting one guard pose.
    receipts = re.findall(r"JKX_CLASH_RECEIPT contact=(\d+) present=(\d+)\s+"
                          r"JKX_CLASH slot=1 life=\d+ contact=\1 ", defender)
    acks = re.findall(r"JKX_HELD_ACK slot=0 command=\d+ present=(\d+) move=(\d+) start=(\d+) end=(\d+) ", defender)
    expected = []
    for move, clip, start, end in binds:
        if expected and expected[-1] == (str(int(start) - 16), move, clip):
            previous = expected[-1][0]
            pair = [(t, frame) for t, frame in receipts if t in (previous, start)]
            if ([t for t, _ in pair] == [previous, start] and pair[0][1] == pair[1][1]
                    and (pair[0][1], move, start, end) in acks and not any(a[2] == previous for a in acks)
                    and re.search(rf"SABER_PLAYER_SWEEP t={start} .*baseDamage=5\.00 .*guard=1", authority)):
                expected.pop()
        expected.append((start, move, clip))
    return expected


class HeldGuardTests(unittest.TestCase):
    def test_only_coalesced_idle_rebind_uses_one_pose(self):
        binds = [("109", "BOTH_P1_S1_TR", str(t), str(t + 150)) for t in (320, 336)]
        authority = "SABER_PLAYER_SWEEP t=336 move=51 baseDamage=5.00 victims=0 guard=1"
        ack = "JKX_HELD_ACK slot=0 command=368 present=512 move=109 start=336 end=486 local=1\n"
        contacts = "".join(f"JKX_CLASH_RECEIPT contact={t} present=512\n"
                           f"JKX_CLASH slot=1 life=2 contact={t} point=0 0 0\n" for t in (320, 336))
        both = [(start, move, clip) for move, clip, start, _ in binds]
        self.assertEqual(held_guard_presentations(authority, ack + contacts, binds), both[1:])
        for owner in (contacts, ack, ack + contacts.replace("present=512", "present=496", 1),
                      ack + ack.replace("start=336 end=486", "start=320 end=470") + contacts,
                      ack.replace("move=109", "move=108") + contacts):
            with self.subTest(owner=owner):
                self.assertEqual(held_guard_presentations(authority, owner, binds), both)
        self.assertEqual(held_guard_presentations(authority.replace("5.00", "60.00"), ack + contacts, binds), both)


def check_guard(authority, attacker, defender, mode):
    binds = re.findall(r"SABER_BIND actor=player1 move=(\d+) clip=(\w+) .*?start=(\d+) end=(\d+) event=blade_contact", authority)
    shown = re.findall(r"JKX_GUARD slot=0 time=\d+ contact=(\d+) move=(\d+) clip=(\w+)", defender)
    responses = re.findall(r"SABER_BIND actor=player2 move=(\d+) clip=(\w+) .*?start=(\d+) end=(\d+) event=blade_contact", authority)
    print("Held blade", mode, "guards", binds, "presented", shown, "attacker", responses)
    if "SABER_WOUND " in authority:
        raise RuntimeError("Campaign pain replaced the multiplayer cut")
    if not binds or any(not clip.startswith("BOTH_P1_S1_") or int(end) - int(start) != 150
                        for move, clip, start, end in binds):
        raise RuntimeError("Missing or non-MP parry")
    expected_guards = (held_guard_presentations(authority, defender, binds) if mode == "held" else
                       [(start, move, clip) for move, clip, start, end in binds])
    if shown != expected_guards:
        raise RuntimeError("Missing, repeated or wrong local guard")
    if mode == "approach":
        starts = re.findall(r"SABER_BIND actor=player2 move=24 .*?start=(\d+) end=(\d+) event=advance", authority)
        if not starts or not re.search(r"SABER_BIND actor=player2 move=10 .*?event=advance", authority):
            raise RuntimeError("Approach parry suppressed the overhead cut")
        if any(int(start) <= int(t) < int(end) for start, end in starts for _, _, t, _ in responses):
            raise RuntimeError("Idle guard interrupted a committed windup")
        return
    if not responses or "DUEL_KNOCKAWAY" in authority or "DUEL_GLANCE" in authority:
        raise RuntimeError("Missing attack bounce or campaign outcome")
    move, clip, start, end = responses[0]
    expected = "BOTH_R2_TR_S1"
    if mode == "held":
        # Raven PM_irand_timesync(Q_BR, Q_BL) rejects a repeated top cut.
        request = re.search(rf"SABER_BOUNCE_INPUT slot=1 time={start} command=(\d+) forward=([1-9]\d*) right=0", authority)
        if not request:
            raise RuntimeError(f"Missing forward attack command at {start}")
        seed = int(request[1])
        quadrant = 3
        while quadrant == 3:
            seed = (69069 * seed + 1) & 0xffff
            quadrant = int((seed / 65536) * 6)
        expected = "BOTH_T2_T__" + ("BR", "_R", "TR", "T_", "TL", "_L")[quadrant]
    if clip != expected:
        raise RuntimeError(f"Incorrect {mode} bounce {clip}, expected {expected}")
    for peer in (authority, attacker):
        frames = re.findall(r"JKX_MOVE client=1 .*?frame=(\d+) replay=0", peer)
        cuts = re.findall(r"JKX_CUT slot=1 frame=(\d+)", peer)
        if not cuts or not frames or int(frames[-1]) - int(cuts[-1]) < 30:
            raise RuntimeError("Held saber did not settle after release")
    if not re.search(rf"JKX_REMOTE slot=1 move={move} end={end} style=2 clip={clip}\b", defender):
        raise RuntimeError("Missing remote bounce")
    if not re.search(rf"JKX_CUT slot=1 .* move={move} start={start} end={end} .* clip={clip}\b", attacker):
        raise RuntimeError("Missing owner bounce")


def check_crossing(authority, owner, victim, leg):
    launch, = map(int, re.findall(r"JKX_THROW slot=1 time=(\d+) launch", authority))
    hit, = map(int, re.findall(r"JKX_THROW_CONTACT slot=1 time=(\d+) target=0 block=0 hp=70\b", authority))
    turn, catch = map(int, re.findall(r"JKX_CATCH slot=1 turn=(\d+) catch=(\d+)", authority)[0])
    if not launch < hit < catch or (hit > turn) != (leg == "return"):
        raise RuntimeError(f"Incorrect {leg} contact {launch} {hit} {turn} {catch}")
    # Contact on the outbound leg turns the hilt on that command. A returning
    # hit follows the 500 ms minimum flight and must not restart the return.
    if (leg == "outbound" and hit != turn) or (leg == "return" and turn - launch != 512):
        raise RuntimeError(f"Incorrect {leg} turn {launch} {hit} {turn}")
    positions = {int(f) * 16: (float(x), float(z)) for f, z, x in re.findall(
        r"JKX_MOVE client=0 life=\d+ frame=(\d+) replay=0 .*? z=(\S+) .*? x=(\S+)", authority)}
    before, floor = positions[hit - 64]
    after, height = positions[hit]
    if after - before < 3 or height != floor or floor != positions[launch][1]:
        raise RuntimeError(f"Target did not cross on foot {before} {after} {floor} {height}")
    for peer in (owner, victim):
        if peer.count("JKX_CATCH slot=1 ") != 1 or f"JKX_CATCH slot=1 turn={turn} catch={catch}" not in peer:
            raise RuntimeError(f"Unreconciled catch {re.findall('JKX_CATCH .*', peer)}")
    frames = []
    for peer in (authority, owner):
        frames.append({int(f): int(e) for f, e in re.findall(
            r"JKX_MOVE client=1 life=\d+ frame=(\d+) replay=0 .*? energy=(\d+)", peer)})
    common = max(frames[0].keys() & frames[1].keys())
    if common * 16 <= catch or frames[0][common] != frames[1][common] or frames[0][common] <= 80:
        raise RuntimeError(f"Unreconciled throw cost at {common}")
    print(leg, "turn/hit/catch", turn - launch, hit - launch, catch - launch, "target X", before, after)


def check_reciprocal(log, clients, first):
    authority = log.read_text(errors="replace")
    second = 1 - first
    starts = re.findall(r"JKX_GRIP slot=(\d+) time=(\d+) active=1 energy=70 rank=2", authority)
    if [int(slot) for slot, _ in starts] != [first, second]:
        raise RuntimeError(f"Expected overlapping Grip casts in input order {starts}")
    start = int(starts[0][1])
    reply = int(starts[1][1])
    stops = re.findall(r"JKX_GRIP slot=(\d+) time=(\d+) active=0 energy=70 cooldown=3000", authority)
    squeeze = re.findall(r"JKX_SQUEEZE target=(\d+) time=(\d+) damage=(\d+) hp=(\d+)", authority)
    if (not start < reply < start + 3008 or authority.count("JKX_GRIP slot=") != 4
            or stops != [(str(second), str(start + 3008)), (str(first), str(start + 4016))]
            or squeeze != [(str(second), str(start + 3008), "20", "74")]):
        raise RuntimeError(f"Incorrect squeeze interruption {starts} {stops} {squeeze}")
    for slot, trace in enumerate(clients):
        local = trace.read_text(errors="replace")
        if any(event in local for event in ("JKX_LIFT ", "JKX_GRIPPED ", "JKX_SQUEEZE ")):
            raise RuntimeError("Client applied Grip outcomes")
        if local.count(f"JKX_GRIP slot={slot} time=") < 1 or local.count("active=1 energy=70 rank=2") != 1:
            raise RuntimeError(f"Missing or repeated local Grip on {slot}")
        for actor in (first, second):
            if f"JKX_HAND slot={actor} pose=BOTH_FORCEGRIP_HOLD" not in local:
                raise RuntimeError(f"Missing Grip pose for {actor} on {slot}")
        if f"JKX_HAND slot={second} pose=BOTH_CHOKE3" not in local:
            raise RuntimeError(f"Missing choke on {slot}")
        ticks = re.findall(rf"JKX_GRIPPED target={slot} time=(\d+) hp=\d+ z=(\S+)", authority)
        expected = 3 if slot == first else 4
        if len(ticks) != expected or any(int(t) != (reply if slot == first else start) + i * 1008
                                         for i, (t, _) in enumerate(ticks)):
            raise RuntimeError(f"Unexpected Grip damage {ticks}")
        pattern = rf"JKX_MOVE client={slot} life=\d+ frame=(\d+) replay=0 .* z=(\S+) .* energy=(\d+) .* hp=(\d+)"
        states = [{int(f): (float(z), int(e), int(h)) for f, z, e, h in re.findall(pattern, data)}
                  for data in (authority, local)]
        frame = max(states[0].keys() & states[1].keys())
        z, energy, hp = states[0][frame]
        if (states[1][frame] != states[0][frame] or hp != (94 if slot == first else 72)
                or abs(z - float(ticks[0][1])) > 1 or energy <= 70):
            raise RuntimeError(f"Grip recovery diverged at {frame} {states[0][frame]} {states[1][frame]}")
        print("Grip recovery", slot, frame, z, energy, hp)


def check_lightning_victim(authority, peers, caster, victim):
    target = peers[victim]
    hits = re.findall(rf"JKX_SHOCK slot={caster} target={victim} time=(\d+) before=(\d+) hp=(-?\d+)", authority)
    if (not hits or len(hits) != len({row[0] for row in hits})
            or int(hits[-1][2]) >= int(hits[0][1])
            or not re.search(rf"JKX_MOVE client={victim} .* hp={hits[-1][2]}\b", target)):
        raise RuntimeError(f"Lightning damage failed {hits[:1]} {hits[-1:]}")
    extensions = []
    until = 0
    for hit, _, _ in hits:
        if until < int(hit) + 400:
            until = int(hit) + 800
            extensions.append((int(hit), until))
    shocks = [tuple(map(int, row)) for row in re.findall(
        rf"JKX_ELECTRIFY slot={victim} life=(\d+) time=(\d+) until=(\d+)", authority)]
    if ([(t, end) for _, t, end in shocks] != extensions or len({life for life, _, _ in shocks}) != 1
            or "JKX_ELECTRIC " in authority):
        raise RuntimeError(f"Lightning victim deadlines {shocks}, expected {extensions}")
    for role, data in enumerate(peers):
        frames = [tuple(map(int, row)) for row in re.findall(
            rf"JKX_ELECTRIC slot=({victim}) life=(\d+) frame=(\d+) time=(\d+) until=(\d+) active=(\d) drawn=(\d)", data)]
        if (not frames or frames[-1][4:] != (until, 0, 0) or not any(row[-1] for row in frames)
                or len({row[2] for row in frames}) != len(frames)
                or any(row[:2] != (victim, shocks[0][0]) or row[4] not in {e for _, e in extensions}
                       or not row[5] for row in frames[:-1])):
            raise RuntimeError(f"{role} victim effect {frames[:2]} ... {frames[-2:]} for {shocks}")
        print(role, "shock overlays", sum(row[-1] for row in frames), "in", len(frames)-1,
              "frames, released at", frames[-1][3])
    print("Authoritative hits", len(hits), "victim", victim, "HP", hits[-1][2])
    return [int(t) for t, _, _ in hits], int(hits[-1][2])


def check_grip_absorb(authority, owner, target):
    # Rank two Absorb costs 25 and spends one immediately. The next
    # 25-point drop is its reactivation during the same held Grip.
    def samples(data, slot):
        return [(int(frame) * 16, int(energy), int(hp)) for frame, energy, hp in re.findall(
            rf"JKX_MOVE client={slot} life=\d+ frame=(\d+) replay=0 .*? energy=(\d+) .*? hp=(\d+)", data)]

    victim = samples(authority, 0)
    casts = re.findall(r"JKX_GRIP slot=1 time=(\d+) active=(\d) energy=(\d+) (\w+)=(\d+)", authority)
    if (len(casts) != 2 or casts[0][1:] != ("1", "70", "rank", "3")
            or casts[1][1] != "0" or casts[1][3:] != ("cooldown", "3000")):
        raise RuntimeError(f"Expected one Grip across Absorb toggles: {casts}")
    start, stop = int(casts[0][0]), int(casts[1][0])
    payments = [row[0] for prev, row in zip(victim, victim[1:]) if prev[1] - row[1] >= 25]
    if (len(payments) != 2 or start - payments[0] < 1500 or not start < payments[1] < start + 1000
            or abs(stop - payments[1]) > 16
            or int(casts[1][2]) != 69 - (stop - start) // 112):
        raise RuntimeError(f"Grip payment or Absorb recheck failed: {payments} {casts}")
    ticks = re.findall(r"JKX_GRIPPED target=0 time=(\d+) hp=(\d+)", authority)
    if (ticks != [(str(start), "98")] or "JKX_SQUEEZE " in authority
            or any(marker in owner + target for marker in ("JKX_GRIPPED ", "JKX_LIFT ", "JKX_SQUEEZE "))):
        raise RuntimeError(f"Expected just the unprotected Grip tick: {ticks}")
    for data in (authority, target):
        after = [row for row in samples(data, 0) if row[0] >= stop + 500]
        if not after or after[-1][2] != 98 or after[-1][1] > 60:
            raise RuntimeError(f"Absorb or damage did not reconcile: {after[-1:]}")
    for data in (authority, owner):
        protected = [e for t, e, _ in samples(data, 1) if payments[0] + 500 <= t <= start - 300]
        if not protected or min(protected) != 100:
            raise RuntimeError("Protected Grip attempt consumed reserve")
    print("Academy Absorb payments", payments, "Grip start/stop", casts)


def check_grip_posture(data, role):
    # Hold duck throughout. A free PM_FLOAT victim stands despite that input,
    # then crouches again as soon as the caster releases control.
    rows = [tuple(map(int, row)) for row in re.findall(
        r"JKX_POSTURE slot=0 life=(\d+) frame=(\d+) up=(-?\d+) lifted=(\d) top=(\d+) eye=(\d+)", data)]
    floating = [row for row in rows if row[3]]
    if not floating:
        raise RuntimeError(f"No Grip posture on {role}: {rows[-2:]}")
    life, start = floating[0][:2]
    end = floating[-1][1]
    crouched = [frame for actor, frame, up, lifted, top, eye in rows
                if actor == life and up < 0 and not lifted and (top, eye) == (40, 36)]
    if not any(frame < start for frame in crouched) or not any(frame > end for frame in crouched):
        raise RuntimeError(f"Missing held crouch around Grip on {role} life {life} frames {start}-{end}")
    for row in floating:
        if row[0] != life or row[2] >= 0 or row[4:] != (64, 60):
            raise RuntimeError(f"Incorrect lifted hull or released crouch input on {role}: {row}")
    print(role, "Grip crouch, stand, crouch", life, start, end)


def check_idle_variation(log, owner):
    # The first long crouch spans overhealth decay. The second must end
    # BOTH_STAND1IDLE1 well before the clip's 150 frames at 20 Hz expire.
    authority = log.read_text(errors="replace")
    duck = [16 * int(frame) for frame in re.findall(
        r"JKX_POSTURE slot=1 life=\d+ frame=(\d+) up=-\d+ lifted=0 top=40 eye=36", authority)]
    gaps = [(a, b) for a, b in zip(duck, duck[1:]) if b - a > 5000]
    if len(gaps) != 1 or gaps[0][0] - duck[0] < 25000 or duck[-1] - gaps[0][1] < 500:
        raise RuntimeError(f"Expected two crouches separated by an idle window, got {gaps}")
    released, interrupted = gaps[0]
    expected_start = None
    clip = "BOTH_STAND1IDLE1"
    observer = OUT / "client1/jkx/logs/prediction.log"
    for role, record in (("authority", log), ("owner", owner), ("observer", observer)):
        data = record.read_text(errors="replace")
        samples = [(int(t), int(start), legs, torso, cycles) for t, start, legs, torso, cycles in re.findall(
            r"JKX_IDLE slot=1 time=(\d+) start=(\d+) legs=(\S+) torso=(\S+) cycles=(-?\d+)", data)]
        if not samples or samples[-1][0] - samples[0][0] < 500:
            raise RuntimeError(f"Missing sustained idle on {role}: {samples[:2]}")
        first, start = samples[0][:2]
        if role == "authority":
            expected_start = start
            if first != start or not 5000 < start - released <= 5032:
                raise RuntimeError(f"Incorrect idle deadline after {released}: {samples[0]}")
        if (any(row[1:] != (expected_start, clip, clip, "1") for row in samples)
                or not start <= first <= start + 250 or abs(samples[-1][0] - interrupted) > 250):
            raise RuntimeError(f"{role} missed replicated idle or interruption at {interrupted}: "
                               f"{samples[0]}, {samples[-1]}")
        poses = [(int(t), pose) for t, pose in re.findall(
            r"JKX_GAIT slot=1 time=(\d+) [^\n]*?legs=(\S+) frame=", data)]
        if (not any(interrupted <= t <= interrupted + 500 and pose == "BOTH_CROUCH1IDLE" for t, pose in poses)
                or not any(t > duck[-1] + 500 and pose == "BOTH_STAND1" for t, pose in poses)
                or any(t > interrupted + 250 and pose == clip for t, pose in poses)):
            raise RuntimeError(f"{role} missing crouch or retained stale idle after {interrupted}")
        print(role, clip, "authority start", start, "first", first, "last", samples[-1][0],
              "last duck before idle", released, "interrupted", interrupted)


def check_gait_fix(log, owner, fixed):
    observer = OUT / "client1/jkx/logs/prediction.log"
    expected = "1" if fixed else "2"
    for role, record in (("authority", log), ("owner", owner), ("observer", observer)):
        samples = re.findall(r"JKX_BODY_POSE slot=1 .*?weapon=0 fixed=(\d) gait=BOTH_(?:WALK|RUN)([12])\b",
                             record.read_text(errors="replace"))
        if len(samples) < 2 or set(samples) != {(str(fixed), expected)}:
            raise RuntimeError(f"{role} unexpected Academy pistol gaits for g_fixRunWalkAnims={fixed}: {samples}")
        print(role, "Academy pistol gait", samples)


def check_gestures(log, owner, academy):
    # The staged Academy staff clip has 101 frames at 20 Hz. PM_Animate
    # instead holds the Outcast torso for a fixed second, even while ducking.
    clip, duration, count = ("BOTH_STAFF_TAUNT", 5050, 2) if academy else ("BOTH_ENGAGETAUNT", 1000, 3)
    authority = log.read_text(errors="replace")
    accepted = [(int(start), pose, int(end)) for start, pose, end in re.findall(
        r"JKX_TAUNT slot=1 time=(\d+) clip=(\S+) until=(\d+)", authority)]
    duck = [16 * int(frame) for frame in re.findall(
        r"JKX_POSTURE slot=1 life=\d+ frame=(\d+) up=-\d+ lifted=0 top=40 eye=36", authority)]
    if not duck or len(accepted) != count or any(pose != clip or end - start != duration
                                                for start, pose, end in accepted):
        raise RuntimeError(f"Incorrect gesture admission {accepted}, duck samples {len(duck)}")
    if (duck[0] <= accepted[0][0] <= duck[-1]) == academy or accepted[-1][0] < accepted[-2][2] + 300:
        raise RuntimeError(f"Incorrect duck or busy gate {accepted}, duck {duck[0]}..{duck[-1]}")
    print("Gesture admissions", accepted, "crouch", duck[0], duck[-1])
    observer = OUT / "client1/jkx/logs/prediction.log"
    for role, record in (("authority", log), ("owner", owner), ("observer", observer)):
        data = record.read_text(errors="replace")
        if role != "authority" and "JKX_TAUNT slot=" in data:
            raise RuntimeError(f"Non-authoritative gesture admission on {role}")
        if role == "owner" and "GESTURE_BUSY" not in data:
            raise RuntimeError("Missing duplicate request during the hand hold")
        # The two Pit starts face one another 96 units apart. Both observers
        # must resolve the same Academy gaze target and native joint owners.
        joint_sample = "0 channels=1/1/1" if academy else "-1 channels=2/1/1"
        if not re.search(rf"JKX_BODY_POSE slot=1 life=[1-9]\d* target={joint_sample} ", data):
            raise RuntimeError(f"{role} missed remote target or lower/upper/Motion binding {joint_sample}")
        # UpdateAnimState logs the actual gait immediately before the hand.
        # Group by gait time so a single long hold cannot stand in for recovery.
        samples = []
        last_idle = -1
        for match in re.finditer(r"JKX_GAIT slot=1 time=(\d+) [^\n]*?legs=(\S+) frame=\d+\s*"
                                 r"(?:JKX_HAND slot=1 pose=(\S+) legs=(\S+) )?", data):
            tick, legs, pose, lower = match.groups()
            tick = int(tick)
            if not pose:
                if legs != clip:
                    last_idle = tick
                continue
            if pose != clip or (lower == clip) != academy:
                raise RuntimeError(f"{role} unexpected gesture at {tick}: {pose} / {lower}")
            if not samples or last_idle > samples[-1][1] + 300:
                samples.append([tick, tick])
            else:
                samples[-1][1] = tick
        if (len(samples) != count or last_idle < samples[-1][1] + 300
                or any(abs(end - start - duration) > 250 for start, end in samples)):
            raise RuntimeError(f"{role} missed gesture, expiry or recovery {samples}, last free {last_idle}")
        print(role, clip, samples, "recovered", last_idle)


def check_choke_channels(data, academy):
    # PM_Weapon grants Academy the lower channel only while suspended.
    rows = re.findall(r"JKX_HAND slot=0 pose=BOTH_CHOKE3 legs=(\S+) ground=(\d)", data)
    if not any(ground == "0" for _, ground in rows):
        raise RuntimeError(f"No suspended choke samples: {rows[:3]}")
    for legs, ground in rows:
        if (legs == "BOTH_CHOKE3") != (academy and ground == "0"):
            raise RuntimeError(f"Incorrect choke channels on ground={ground}: {legs}")
    print("Choke samples", len(rows), "airborne", sum(ground == "0" for _, ground in rows))


def check_lightning_pose(args, data, caster):
    # PM_Weapon uses the ordinary grip hold for Outcast. Only the Academy
    # rank-three melee path can play the two-handed version.
    expected = "BOTH_FORCEGRIP_HOLD"
    if args.academy_contact:
        expected = ("BOTH_FORCE_2HANDEDLIGHTNING_HOLD" if args.melee_lightning and args.lightning == 3
                    else "BOTH_FORCELIGHTNING_HOLD")
    rows = re.findall(rf"JKX_HAND slot={caster} pose=(\S+) legs=(\S+) ground=\d weapon=(-?\d+) "
                      r"cycles=(-?\d+) frame=(\d+)", data)
    frames = set()
    for pose, legs, weapon, cycles, frame in rows:
        if pose != expected or legs == pose:
            raise RuntimeError(f"Incorrect Lightning channels {pose}/{legs}, expected torso {expected}")
        if args.academy_contact and ((weapon == "12") != args.melee_lightning or cycles != "-1"):
            raise RuntimeError(f"Incorrect Lightning weapon {weapon} or loop count {cycles}")
        frames.add(frame)
    if len(frames) < 2:
        raise RuntimeError(f"Missing or frozen Lightning pose: {rows[:3]}")
    print("Lightning pose", expected, "distinct frames", len(frames))


def check_private_duel(clients, server, exit_mode):
    # The Pit starts face each other 96 units apart. Wait for both weapons
    # before opening the five-second invitation, independent of load time.
    logs = [OUT / f"client{i}/jkx/logs/prediction.log" for i in (1, 2)]

    def engage(slot):
        game = logs[slot].parents[1]
        pending = game / "pending.cfg"
        command = "engage_duel\n"
        if slot == 0 and exit_mode in ("spectator", "disconnect"):
            (game / "duel_exit.cfg").write_text("waitMsec 100\nexec duel_exit.cfg\n")
            command += "exec duel_exit.cfg\n"
        pending.write_text(command)
        pending.replace(game / "challenge.cfg")

    def both(pattern):
        for proc, log in zip(clients, logs):
            wait(proc, log, pattern, timeout=20, server=server)

    invite = re.compile(r"JKXDUEL actor=1 opponent=0 challenge=1 until=([1-9]\d*) result=0\b")
    engage(1)
    both(invite)
    engage(0)
    active = []
    draws = []
    for slot in (0, 1):
        prefix = rf"JKXDUEL actor={slot} opponent={2 - slot} challenge=0 until="
        active.append(re.compile(prefix + r"([1-9]\d*) result=0\b"))
        draws.append(re.compile(prefix + r"0 result=0\b"))
        both(draws[-1])

    deadlines = []
    for log in logs:
        trace = log.read_text(errors="replace")
        challenge = invite.search(trace)
        acceptance = [pattern.search(trace, challenge.end()) for pattern in active]
        if not all(acceptance) or any(not draw.search(trace, ready.end())
                                      for draw, ready in zip(draws, acceptance)):
            raise RuntimeError(f"Missing private duel countdown or draw in {log}")
        acceptor, challenger = (int(match[1]) for match in acceptance)
        # Both release pins overwrite the accepting actor's two-second
        # countdown with five seconds. The first draw still activates both.
        if acceptor - challenger != 3000 or not 0 <= acceptor - int(challenge[1]) <= 5000:
            raise RuntimeError(f"Invalid duel deadlines {challenge[1]} {acceptor} {challenger} in {log}")
        deadlines.append((int(challenge[1]), acceptor, challenger))
    if deadlines[0] != deadlines[1]:
        raise RuntimeError(f"Private duel clocks diverged: {deadlines}")
    print("Both peers received the challenge, acceptance and draw", deadlines[0])
    if not exit_mode:
        return

    # Both kills must run in a single server command buffer to exercise
    # simultaneous death independently of client network scheduling.
    authority = OUT / "server/jkx/logs/prediction.log"
    combat = exit_mode in ("victory", "draw")
    game = authority.parents[1] if combat else logs[0].parents[1]
    command = {"victory": "kill 0", "draw": "kill 0\nkill 1", "disconnect": "disconnect",
               "spectator": "set ui_spectate Spectate\nwaitMsec 2500\nopenq4_reportMPState"}[exit_mode]
    pending = game / "pending.cfg"
    pending.write_text(command + "\n")
    pending.replace(game / "duel_exit.cfg")
    if exit_mode == "spectator":
        wait(clients[0], logs[0], re.compile(r"MP_LOCAL client=0 entity=0 .*?spectating=1 "), server=server)
    if exit_mode == "disconnect":
        wait(server, authority, "client 0 disconnected")
    finish = re.compile(r"JKX_DUEL_FINISH actor=(\d+) peer=(\d+) finished=(\d+) draw=(\d+) peerHealth=(-?\d+)")
    wait(server, authority, finish, timeout=20)
    outcomes = finish.findall(authority.read_text(errors="replace"))
    if len(outcomes) != 1:
        raise RuntimeError(f"Expected exactly one private duel result, got {outcomes}")
    actor, peer, finished, draw, hp = map(int, outcomes[0])
    if ({actor, peer} != {0, 1} or finished != combat or draw != (exit_mode == "draw")
            or (draw and hp > 0) or (exit_mode == "victory" and (actor != 0 or hp < 100))):
        raise RuntimeError(f"Invalid {exit_mode} result {outcomes}")
    results = (2, 1) if exit_mode == "victory" else (3, 3) if draw else (0, 0)
    for slot in ((0, 1) if combat else (1,)):
        # After disconnect only the remaining player's entity is guaranteed.
        for actor in ((0, 1) if combat else (1,)):
            pattern = re.compile(draws[actor].pattern + r"[\s\S]*?"
                                 + rf"JKXDUEL actor={actor} opponent=0 challenge=0 until=0 result={results[actor]}\b")
            wait(clients[slot], logs[slot], pattern, timeout=20, server=server)
    print("Authoritative private duel exit and client cleanup passed", exit_mode)


def check_drain(args, authority):
    victim, owner = [(OUT / role / "jkx/logs/prediction.log").read_text(errors="replace")
                     for role in ("client1", "client2")]
    if any("JKX_DRAIN_HIT " in data for data in (victim, owner)):
        raise RuntimeError("Client authored a Force Drain transfer")
    charge = 5 if args.academy_contact else 1
    transfer = args.drain + 1
    pattern = (rf"JKX_DRAIN slot=1 time=(\d+) rank={args.drain} hit=(\d+) "
               r"cost=(\d+) energy=(\d+) until=(\d+)")
    rows = [tuple(map(int, row)) for row in re.findall(pattern, authority)]
    hits = [tuple(map(int, hit)) for hit in re.findall(
        r"JKX_DRAIN_HIT slot=1 target=0 time=(\d+) hp=(\d+) victimEnergy=(\d+)", authority)]
    if not 3 <= len(rows) <= 16 or len(rows) != len(hits):
        raise RuntimeError(f"Drain did not acquire the stationary opponent once per tick: {rows} {hits}")
    for index, ((now, hit, cost, energy, until), (stamp, _, reserve)) in enumerate(zip(rows, hits), 1):
        deadline = (rows[0][0] if args.drain == 1 else now) + 500
        if (stamp != now or hit != 1 or cost != charge or energy != 100 - charge * index
                or until != deadline or reserve != 100 - transfer * index
                or (index > 1 and now != rows[index - 2][0] + 16)):
            raise RuntimeError(f"Incorrect Drain payment or target transfer: {rows} {hits}")
    predicted = [tuple(map(int, row)) for row in re.findall(pattern, owner)]
    if not predicted or any(row[2] != charge for row in predicted):
        raise RuntimeError(f"Owner failed to predict Drain costs: {predicted}")
    # Reconciliation can replay a different number of commands. Check each
    # local player's observed plateau before the +500/+800 regen deadlines.
    for slot, data, expected in ((0, victim, hits[-1][2]), (1, owner, rows[-1][3])):
        levels = [int(value) for value in re.findall(
            rf"JKX_MOVE client={slot} life=\d+ frame=\d+ replay=0 .*?energy=(\d+) speed=", data)]
        if levels.count(expected) < 3 or not any(level > expected for level in levels[levels.index(expected):]):
            raise RuntimeError(f"Drain reserve failed to settle and recover on slot {slot}: {expected}, {levels[-90:]}")
    print("Force Drain", args.drain, "payments", len(rows), "power", rows[-1][3], "target", hits[-1][2])


def check_lightning(args, authority):
    peers = [(OUT / f"client{i+1}/jkx/logs/prediction.log").read_text(errors="replace")
             for i in range(args.clients)]
    caster = args.clients - 1
    owner = peers[caster]
    decisions = []
    for data in (authority, owner):
        casts = re.findall(rf"JKX_LIGHTNING slot={caster} rank={args.lightning} time=(\d+) active=(\d) "
                           r"energy=(\d+) ready=(\d+)", data)
        if [row[1] for row in casts] != ["1", "0"] or casts[0][2] != "98":
            raise RuntimeError(f"Lightning activation or release mismatch {casts}")
        duration = int(casts[1][0]) - int(casts[0][0])
        cooldown = int(casts[1][3]) - int(casts[1][0])
        windows = {1: (500, 516), 2: (0, 500), 3: (516, 1200)}
        minimum, maximum = windows[args.lightning]
        if cooldown != (3000 if args.lightning == 1 else 1500) or not minimum < duration <= maximum:
            raise RuntimeError(f"Lightning timing {casts}")
        if not decisions:
            ticks = list(range(int(casts[0][0]), int(casts[1][0]), 16))
        decisions.append((duration, int(casts[1][2])))
        print("Lightning", args.lightning, casts)
    if decisions[0] != decisions[1] or (args.lightning == 2 and decisions[0][1] <= 24):
        raise RuntimeError(f"Lightning release or energy failed {decisions}")
    if any("JKX_SHOCK" in peer or "JKX_ELECTRIFY" in peer for peer in peers):
        raise RuntimeError("Client authored Lightning damage or shock")
    if any(f"JKX_ELECTRIC slot={caster} " in peer for peer in peers):
        raise RuntimeError("Caster received self damage feedback")
    if args.charge_guard:
        mounted = re.findall(r"JKX_DEPLOY_STUCK name=\S+_(\d+) role=2 ", authority)
        skipped = re.findall(r"JKX_LIGHTNING_OWNED slot=0 target=(\d+) time=(\d+) hp=(\d+)", authority)
        if (len(mounted) != 1 or "JKX_SHOCK" in authority or "JKX_LIGHTNING_OWNED" in owner
                or skipped != [(mounted[0], str(t), "1") for t in ticks]):
            raise RuntimeError(f"Lightning vs own detpack {mounted}, {skipped[:2]} ... {skipped[-2:]}")
        print("Visible owned detpack excluded for", len(skipped), "ticks at 1 HP")
    victims = [check_lightning_victim(authority, peers, caster, slot) for slot in range(caster)]
    if args.shock_respawn:
        if victims[0][1] > 0:
            raise RuntimeError("Lightning failed to kill the victim")
        life = int(re.search(r"JKX_ELECTRIFY slot=0 life=(\d+)", authority)[1])
        for data in (authority, peers[0]):
            rows = re.findall(r"JKX_MOVE client=0 life=(\d+) frame=(\d+) replay=0 .*?energy=(\d+) speed=(\d+) .*?hp=(-?\d+)", data)
            fresh = [row for row in rows if int(row[0]) == life + 1 and int(row[-1]) > 0]
            if (not fresh or int(fresh[-1][1]) - int(fresh[0][1]) < 63
                    or any(row[2:] != ("100", "0", "100") for row in fresh)):
                raise RuntimeError(f"Lightning respawn failed {rows[-2:]}")
            print("Lightning respawn", life, fresh[0])
        snapshots = re.findall(rf"JKX_REMOTE_MOTION slot=0 life={life+1} snapshot=(\d+)", peers[1])
        if not snapshots or int(snapshots[-1]) - int(snapshots[0]) < 1000:
            raise RuntimeError("Missing one second of remote respawn snapshots")
        for role, data in enumerate(peers):
            prefix = "JKX_REMOTE_MOTION slot=0" if role else "JKX_MOVE client=0"
            after = data.partition(f"{prefix} life={life+1} ")[2]
            if not after or "JKX_ELECTRIC slot=0 " in after or "JKX_ARC_START slot=1 " in after:
                raise RuntimeError(f"Missing fresh life or stale Lightning on client {role}")
    if args.fanout:
        for hits, hp in victims:
            if hits != ticks[:len(hits)] or (hp > 0 and hits != ticks):
                raise RuntimeError(f"Lightning fanout missed hits {hits}, HP {hp}, expected {ticks}")
        print("Concurrent victim ticks", min(len(hits) for hits, _ in victims))
    for data in (authority, *peers):
        check_lightning_pose(args, data, caster)
        if args.academy_contact:
            levels = lightning_loadout(args.lightning, args.melee_lightning)[4:]
            marker = "JKX_LOADOUT" if data is authority else "JKX_LOADOUT_ACK"
            if f"{marker} slot={caster} side=2 powers={levels}" not in data:
                raise RuntimeError(f"Missing accepted Lightning loadout {levels}")
    for data in (authority, *peers):
        if re.search(r"non pre-cached .*decl (?:damage_lightning_mp|force_assets|effects/jk2/force_arc|lights/charge|jkx/jk2/force/lightning)\b", data):
            raise RuntimeError("Lightning media loaded during combat")
    if "JKX_ARC" in authority:
        raise RuntimeError("Dedicated server presented Lightning")
    for role, data in enumerate(peers):
        starts = re.findall(rf"JKX_ARC_START slot={caster} life=(\d+) time=(\d+) rank=(\d+) cue=(\d+)", data)
        stops = re.findall(rf"JKX_ARC_STOP slot={caster} time=(\d+) light=(-?\d+)", data)
        pulses = [tuple(map(int, row)) for row in re.findall(
            rf"JKX_ARC slot={caster} time=(\d+) arcs=(\d+) light=(-?\d+)", data)]
        if (len(starts) != 1 or starts[0][2:] != (str(args.lightning), "1") or len(stops) != 1
                or stops[0][1] != "-1" or not pulses):
            raise RuntimeError(f"{role} Lightning lifecycle {starts}, {stops}, pulses={len(pulses)}")
        counts = (2, 3, 4) if args.lightning == 3 else (1,)
        if (len({t for t, _, _ in pulses}) != len(pulses) or any(
                n not in counts or light < 0 or not int(starts[0][1]) <= t < int(stops[0][0])
                for t, n, light in pulses)):
            raise RuntimeError(f"{role} incorrect Lightning pulses {pulses}")
        print(role, "lightning pulses", len(pulses), "arcs", sum(n for _, n, _ in pulses))


def check_sentry_lifetime(mode):
    instances = None
    for role in ("server", "client1", "client2"):
        data = (OUT / role / "jkx/logs/prediction.log").read_text(errors="replace")
        actions = re.findall(r"JKX_SENTRY_USE slot=0 accepted=(\d) carried=(\d) active=(\d)", data)
        if actions != ([] if role == "client2" else [("1", "0", "1")] * 2):
            raise RuntimeError(f"Sentry {role} initial use and redeployment {actions}")
        placed = re.findall(r"JKX_SENTRY_SPAWN id=\d+ owner=0 spawn=(-?\d+)", data)
        if len(set(placed)) != 2:
            raise RuntimeError(f"Sentry {role} expected two distinct lifetimes {placed}")
        if mode == "destroy":
            fired = re.findall(r"JKX_SHOT slot=1 frame=(\d+) weapon=8 alt=0 cost=1 remaining=9 projectiles=1", data)
            launches = re.findall(r"JKX_LAUNCH slot=1 weapon=8 spawn=(-?\d+)", data)
            if len(re.findall(r"JKX_SHOT slot=1 .*?weapon=8\b", data)) != len(fired):
                raise RuntimeError(f"Extra or incorrectly charged rocket on {role}")
            if role == "server":
                if len(fired) != 1 or len(launches) != 1:
                    raise RuntimeError(f"Sentry destruction launch {fired} {launches}")
                frame = fired[0]
            elif launches or (role == "client2" and fired != [frame]):
                raise RuntimeError(f"Incorrect rocket prediction on {role}: {fired} {launches}")
        if role == "server":
            instances = placed
            created = [int(t) for t in re.findall(r"JKX_SENTRY_CREATE time=(\d+)", data)]
            first, _, second = data.partition("JKX_SENTRY_REMOVE reason=destroyed")
            if len(created) != 2 or not second or "JKX_SENTRY_REMOVE reason=owner" not in second:
                raise RuntimeError(f"Sentry removal order {created}")
            shots = [int(x) for x in re.findall(r"JKX_SENTRY_FIRE target=1 ammo=(\d+)", first)]
            destroyed, = re.findall(r"JKX_SENTRY_REMOVE reason=destroyed id=\d+ spawn=(-?\d+) time=(\d+)", data)
            if mode == "destroy":
                killed = re.findall(r"JKX_SENTRY_KILLED attacker=1 spawn=(-?\d+) time=(\d+) health=(-?\d+)", data)
                if (len(killed) != 1 or killed[0][:2] != destroyed or int(killed[0][2]) > 0
                        or destroyed[0] != placed[0] or "JKX_SENTRY_SHUTDOWN" in data):
                    raise RuntimeError(f"Sentry lethal damage {killed} vs {destroyed}")
                print("Destroyed by opponent after", int(destroyed[1]) - created[0], "ms", killed)
            else:
                if shots != (list(range(39, 0, -1)) if mode == "exhaust" else []):
                    raise RuntimeError(f"Sentry {mode} magazine {shots}")
                shutdown, = re.findall(r"JKX_SENTRY_SHUTDOWN time=(\d+) ammo=(\d+) spawn=(-?\d+)", data)
                when, ammo, serial = shutdown
                lifetime = int(when) - created[0]
                delay = int(destroyed[1]) - int(when)
                if serial != placed[0] or destroyed[0] != serial or not 2000 <= delay < 2016:
                    raise RuntimeError(f"Wrong shutdown sequence {shutdown} {destroyed}")
                if mode == "expiry" and not (60000 < lifetime <= 60112 and ammo == "40"):
                    raise RuntimeError(f"Expiry {lifetime} ms with {ammo} rounds")
                if mode == "exhaust" and (ammo != "0" or lifetime >= 60000):
                    raise RuntimeError(f"Exhaustion {lifetime} ms with {ammo} rounds")
                print(mode, "lifetime", lifetime, "shutdown", delay, "shots before shutdown", len(shots))
        elif any(event in data for event in ("JKX_SENTRY_FIRE", "JKX_SENTRY_CREATE", "JKX_SENTRY_KILLED")):
            raise RuntimeError(f"Client executed sentry gameplay in {role}")
        else:
            if mode == "destroy":
                stale = re.findall(rf"JKX_SENTRY_STALE spawn={placed[0]} time=(\d+) visible=(\d) linked=(\d)", data)
                if len(stale) != 1 or stale[0][1:] != ("0", "0") or not int(destroyed[1]) <= int(stale[0][0]) < created[1]:
                    raise RuntimeError(f"Sentry remained visible or solid on {role}: {stale}")
                print(role, "stale after", int(stale[0][0]) - int(destroyed[1]), "snapshot ms")
            deleted = re.findall(r"JKX_SENTRY_DELETE spawn=(-?\d+) time=", data)
            effects = re.findall(r"JKX_SENTRY_EXPLOSION spawn=(-?\d+) effect=(\d)", data)
            if not deleted or deleted[0] != placed[0] or deleted.count(placed[0]) != 1 or effects != [(placed[0], "1")]:
                raise RuntimeError(f"Sentry {role} lifecycle {placed} {deleted} {effects}")
        if len(placed) != 2 or placed != instances:
            raise RuntimeError(f"Sentry {role} instances {placed} vs {instances}")
        print(role, "sentry", actions, placed)


def check_hud(data, slot, clients, mode):
    """Match the idle HUD to the last local movement sample and the held board."""
    frame = None
    samples = 0
    captures = []
    for line in data.splitlines():
        if line.startswith(f"JKX_MOVE client={slot} "):
            frame = dict(re.findall(r"(\w+)=(-?\d+)", line))
        elif line.startswith(f"JKX_MP_HUD local={slot} view={slot} ") and frame:
            hud = dict(re.findall(r"(\w+)=(-?\d+)", line))
            if (hud["hp"], hud["force"]) != (frame["hp"], frame["energy"]):
                raise AssertionError((line, frame))
            samples += 1
        elif line.startswith(f"Wrote screenshots/mp-{mode}-"):
            captures.append(line.strip().split("-")[-1])
    if not samples or f"JKX_MP_BOARD rows={clients} local={slot} " not in data:
        raise AssertionError(f"Missing live player or board samples for slot {slot}")
    if captures != ["hud.png", "board.png", "scale.png", "stock.png"]:
        raise AssertionError(captures)
    after_stock = data.split(f"Wrote screenshots/mp-{mode}-stock.png")[-1]
    if f"JKX_MP_HUD local={slot} " not in after_stock:
        raise AssertionError("Classic did not resume after Stock")
    print(mode, slot, samples, "HUD samples matched", captures)


def check_pickup_joints(text, *, saber_only=False):
    if "NULL joints on renderEntity" in text:
        raise RuntimeError("Missing animated model joints")
    if "JKX_ITEM_POSE " not in text:
        raise RuntimeError("No arena pickup sampled")
    weapons = re.findall(r"JKX_ITEM_POSE id=\d+ item=(weapon_\w+)", text)
    if bool(weapons) == saber_only:
        raise RuntimeError(f"Unexpected weapon samples for {saber_only=}: {weapons}")


def academy_duel_drop(jobs, clients, log, departing):
    """Leave a live Duel from either seat or the waiting line."""
    opponent = 1 - departing
    for slot, path in enumerate(clients):
        # Give the survivor a negative round score so the reset is observable.
        setup = ("kill\nwaitMsec 3200\nset in_presentationViewProbeAttack 1\nwaitMsec 160\n"
                 "set in_presentationViewProbeAttack 0\n" if slot == opponent else "waitMsec 3360\n")
        finish = ("disconnect\n" if slot == departing else
                  "waitMsec 8500\nopenq4_reportMPState\necho DUEL_SURVIVOR\n")
        (path.parent.parent / "duel_action.cfg").write_text(
            'set duelPump ""\n' + setup + 'waitMsec 4500\nopenq4_reportMPState\nwaitMsec 1500\n' + finish)
    for slot, path in enumerate(clients):
        if slot != departing:
            wait(jobs[slot + 1], path, "DUEL_SURVIVOR", timeout=60, server=jobs[0])
    authority = log.read_text(errors="replace")
    for slot in (0, 1):
        lives = re.findall(rf"JKX_DUEL_LOADOUT slot={slot} life=(\d+)", authority)
        if not lives:
            raise RuntimeError(f"No initial Duel spawn for slot {slot}")
    after = authority.partition(f"client {departing} disconnected")[2]
    starts = re.findall(r"JKX_DUEL_START slot=(\d+)", after)
    if starts != (["2"] if departing != 2 else []):
        raise RuntimeError(f"Unexpected spawn wave after departure: {starts}")
    if f"client {departing} disconnected" not in authority or "JKX_DUEL_RESULT" in authority:
        raise RuntimeError("Missing server departure or duplicate round review")
    for slot, path in enumerate(clients):
        if slot == departing:
            continue
        reports = path.read_text(errors="replace").split("MP_STATE time=")
        for report, finished in zip(reports[-2:], (False, True), strict=True):
            watching = int(slot == 2 and not finished)
            wins = int(finished and slot == opponent)
            record = f"JKX_DUEL_RECORD slot={slot} wins={wins} losses=0"
            if " phase=3 " not in report.splitlines()[0] or record not in report or not re.search(
                    rf"MP_LOCAL client={slot} entity={slot} .*?spectating={watching} ", report):
                raise RuntimeError(f"Expected {record} watching={watching}, got {report[:550]}")
            if slot == opponent:
                score = 0 if finished else -1
                if not re.search(rf"MP_PLAYER slot={slot} .*?score={score} ", report):
                    raise RuntimeError(f"Expected survivor score {score} in {report[:1200]}")
    print("Duel disconnect", departing, "winner", opponent if opponent >= 0 else "none")


def check_ctf_presentation(teams, runner, clients, jobs, flags, step):
    """Keep the red teammate stationary while the runner touches both real flags."""
    from png_codec import read_png

    if sorted(teams) != [0, 0, 1, 1]:
        raise RuntimeError(f"Expected two players on each team: {teams}")
    peer = teams.index(0, runner + 1)
    log = clients[peer]
    profile = log.parent.parent
    tag = f"ctf_{time.time_ns()}"
    captures = {}

    def shot(label):
        path = profile / "screenshots" / f"{tag}_{label}.png"
        captures[label] = path
        return f'screenshot "screenshots/{path.name}"'

    def observe(label, commands, score, state):
        marker = f"CTF_HUD_{label}"
        pump = profile / "ctf_hud.cfg"
        batch = ['set ctfHudPump ""', "forceMenu cancel", f"echo {marker}_BEGIN", "waitMsec 2200",
                 "openq4_reportMPState", *commands, "wait 6", f"echo {marker}_END"]
        if not score:
            batch.append('set ctfHudPump "exec ctf_hud_pump.cfg"')
        pump.with_suffix(".tmp").write_text("\n".join(batch) + "\n")
        pump.with_suffix(".tmp").replace(pump)
        wait(jobs[peer + 1], log, marker + "_END", timeout=90, server=jobs[0])
        pump.with_suffix(".tmp").write_text("// Await next flag transition\n")
        pump.with_suffix(".tmp").replace(pump)
        data = log.read_text(errors="replace").partition(marker + "_BEGIN")[2].partition(marker + "_END")[0]
        # DrawMatch emits its debug sample only on multiples of 30. A busy
        # client can skip every such frame. Query the actual view at capture.
        if (not re.search(rf"MP_LOCAL client={peer} entity={peer} .*? spectating=0 ", data) or
                f"MP_VIEW followView=0 camera=0 vitals={peer} " not in data or
                not re.search(rf"MP_STATE .*?phase=3 .*?marine={score} strogg=0 ", data) or
                f"MP_FLAG team=1 state={state} " not in data or "MP_FLAG team=0 state=0 " not in data):
            raise RuntimeError(f"CTF peer {peer} did not see {label} in active play")
        return data

    step(["openq4_reportMPState", f"teleport {runner} {flags[1]}", "waitMsec 1600",
          "openq4_reportMPState"], "CTF_PICKUP_END")
    taken = observe("TAKEN", ["set cg_drawTeamOverlay 0", "waitMsec 800", shot("plain"),
                              "set cg_drawTeamOverlay 1", "waitMsec 1100", shot("taken")], 0, 2)
    step([f"teleport {runner} {flags[0]}", "waitMsec 1600", "openq4_reportMPState"], "CTF_CAPTURE_END")
    home = observe("HOME", [shot("home"), "wait 6", "testScoreboard 5500", "waitMsec 2100", shot("board")], 1, 0)
    rows = {(int(slot), int(team), int(spec)) for slot, team, spec in
            re.findall(r"JKX_SCORE_MEMBERSHIP slot=(\d+) team=(\d+) spectator=(\d+)", home)}
    if (f"JKX_MP_BOARD rows=4 local={peer} review=0" not in home or
            rows != {(slot, team, 0) for slot, team in enumerate(teams)}):
        raise RuntimeError(f"CTF peer {peer} scoreboard disagrees with active rosters: {rows}")

    def pixels(label):
        path = captures[label]
        if f"Wrote screenshots/{path.name}" not in (taken if label in ("plain", "taken") else home):
            raise RuntimeError(f"Missing CTF capture {path}")
        width, height, _, rgba = read_png(path.read_bytes())
        if (width, height) != (1280, 720):
            raise RuntimeError(f"Unexpected CTF capture dimensions {width}x{height}")
        return rgba

    # At HUD scale 1 the two CTF status lines put the team rows at y=78.
    # Check that both 8-unit rows acquire red shading when the overlay opens.
    plain = pixels("plain")
    overlay = pixels("taken")
    shaded = []
    for top in (117, 129):
        count = 0
        for y in range(top, top + 11):
            for x in range(1080, 1280):
                p = (1280 * y + x) * 4
                count += overlay[p] - overlay[p + 1] > plain[p] - plain[p + 1] + 12
        shaded.append(count)
    if min(shaded) < 80:
        raise RuntimeError(f"Missing red team overlay rows: {shaded}")
    del plain
    # FlagStatusMP anchors the stolen blue flag at (60, 288), scaled by height.
    captured = pixels("home")
    blue = 0
    for y in range(432, 480):
        for x in range(90, 138):
            p = (1280 * y + x) * 4
            blue += (overlay[p + 2] - max(overlay[p], overlay[p + 1]) >
                     max(0, captured[p + 2] - max(captured[p], captured[p + 1])) + 30)
    if blue < 100:
        raise RuntimeError(f"Missing stolen blue flag transition: {blue}")
    del overlay, captured
    pixels("board")
    print("CTF HUD", peer, "overlay", shaded, "flag", blue, "captures", profile / "screenshots", tag)


def academy_ctf_starts(jobs, clients, log, arena, hud=False):
    """Wait for both teams to join before exercising ordinary death and respawn."""
    start = log.stat().st_size
    for path in clients:
        game = path.parent.parent
        (game / "respawn.cfg").write_text("// Wait for the authoritative death interval\n")
        (game / "respawn_pump.cfg").write_text("waitMsec 250\nexec respawn.cfg\nvstr respawnPump\n")
        batch = game / "duel_action.cfg"
        batch.with_suffix(".tmp").write_text(
            'set duelPump ""\nwaitMsec 8500\nopenq4_reportMPState\nkill\n'
            'set respawnPump "exec respawn_pump.cfg"\nvstr respawnPump\n')
        batch.with_suffix(".tmp").replace(batch)
    # Client waitMsec advances on wall time. Wait for a new server life
    # before sampling gear, even if a busy client missed an entire press.
    dead = {}
    presses = {}
    pending = set(range(len(clients)))
    deadline = time.monotonic() + 60
    with log.open("rb") as stream:
        stream.seek(start)
        while pending:
            if time.monotonic() > deadline or any(job.poll() is not None for job in jobs):
                raise RuntimeError(f"No authoritative CTF respawn window for {pending}: {dead}")
            offset = stream.tell()
            line = stream.readline()
            if not line.endswith(b"\n"):
                stream.seek(offset)
                time.sleep(0.1)
                continue
            row = re.search(rb"JKX_MOVE client=(\d+) life=(\d+) frame=(\d+) .*? hp=(-?\d+)", line)
            if not row:
                continue
            slot, life, frame, hp = map(int, row.groups())
            if slot not in pending:
                continue
            action = clients[slot].parent.parent / "respawn.cfg"
            if hp <= 0:
                first = dead.setdefault((slot, life), frame)
                if (frame - first) * 16 <= 3000 or slot in presses:
                    continue
                presses[slot] = life
                action.with_suffix(".tmp").write_text(
                    'set in_presentationViewProbeAttack 1\nwaitMsec 350\n'
                    'set in_presentationViewProbeAttack 0\nwaitMsec 500\n')
                action.with_suffix(".tmp").replace(action)
                continue
            if slot not in presses or life == presses[slot]:
                continue
            resume = ""
            if hud:
                (action.parent / "ctf_hud.cfg").write_text("// Wait for CTF HUD sample\n")
                (action.parent / "ctf_hud_pump.cfg").write_text("waitMsec 500\nexec ctf_hud.cfg\nvstr ctfHudPump\n")
                resume = 'set ctfHudPump "exec ctf_hud_pump.cfg"\nvstr ctfHudPump\n'
            action.with_suffix(".tmp").write_text(
                'set respawnPump ""\n'
                'set in_presentationViewProbeAttack 0\nwaitMsec 2500\nopenq4_reportMPState\necho CTF_RESPAWN_END\n' + resume)
            action.with_suffix(".tmp").replace(action)
            pending.remove(slot)
    for job, path in zip(jobs[1:], clients, strict=True):
        wait(job, path, "CTF_RESPAWN_END", timeout=90, server=jobs[0])
    authority = log.read_text(errors="replace")
    teams = []
    for slot, path in enumerate(clients):
        starts = re.findall(rf"JKX_CTF_START slot={slot} team=(\d+) role=team_CTF_(\w+) entity=q3_start_(\d+) candidates=(\d+)", authority)
        gear = re.findall(rf"JKX_FFA_START slot={slot} life=(\d+) weapons=(\d+) ammo=(\d+)", authority)
        if len(starts) < 2 or len(gear) < 2:
            raise RuntimeError(f"Missing CTF respawn for client {slot}: {starts}, {gear}")
        side = int(starts[-1][0])
        color = ("red", "blue")[side]
        if [row[1] for row in starts[-2:]] != [color + "player", color + "spawn"] or not all(
                int(row[3]) > 0 and int(row[0]) == side for row in starts[-2:]):
            raise RuntimeError(f"Wrong team starts for {slot}: {starts}")
        if gear[-1][1:] != gear[-2][1:] or gear[-1][2] != "100" or gear[-1][0] == gear[-2][0]:
            raise RuntimeError(f"Wrong CTF inventory for {slot}: {gear}")
        owner = path.read_text(errors="replace")
        poses = rf"JKX_DEATH_POSE slot={slot} life={gear[-2][0]} pose=(\d+) time=(\d+)"
        selected = re.findall(poses, authority)
        received = re.findall(poses, owner)
        if len(selected) != 1 or not 1 <= int(selected[0][0]) <= 41 or received != selected:
            raise RuntimeError(f"Academy death pose mismatch on {slot}: {selected}, {received}")
        print("Academy death pose", slot, selected[0])
        if "MP_STATE time=" not in owner:
            raise RuntimeError(f"Missing local match state on {slot}")
        teams.append(side)
        print("CTF spawn and respawn", slot, starts[-2:], gear[-2:])
    if set(teams) != {0, 1}:
        raise RuntimeError(f"Missing CTF team: {teams}")

    # Server-only cheat placement. Leave touches and all scoring to ordinary match code.
    source = (RUNTIME / f"jkx/maps/{arena}.map").read_text(errors="replace")
    flags = [re.search(rf'"classname" "mp_ctf_{side}_flag"[^{{}}]*?"name" "(\w+)"', source)[1]
             for side in ("marine", "strogg")]
    runner = teams.index(0)
    def step(commands, marker, *, last=False):
        action = log.parent.parent / 'ctf_action.cfg'
        # Install each batch atomically, then wait for its final server marker.
        batch = ['set ctfPump ""', *commands, f'echo {marker}']
        if not last:
            batch += ['set ctfPump "exec ctf_pump.cfg"']
        action.with_suffix(".tmp").write_text("\n".join(batch) + "\n")
        action.with_suffix(".tmp").replace(action)
        wait(jobs[0], log, marker, timeout=60)
        action.with_suffix(".tmp").write_text("// Wait for next step\n")
        action.with_suffix(".tmp").replace(action)

    actions = ['openq4_reportMPState']
    for flag in reversed(flags):
        actions += [f'teleport {runner} {flag}', 'waitMsec 1600', 'openq4_reportMPState']
    if hud:
        check_ctf_presentation(teams, runner, clients, jobs, flags, step)
    else:
        step(actions, 'CTF_CAPTURE_END')
    authority = log.read_text(errors="replace")
    scores = re.findall(r"MP_STATE .*?marine=(-?\d+) strogg=(-?\d+)", authority)[-3:]
    if scores != [('0','0'), ('0','0'), ('1','0')]:
        raise RuntimeError(f"CTF team capture failed: {scores}")
    for slot, team in enumerate(teams):
        points = list(map(int, re.findall(rf"MP_PLAYER slot={slot} .*?teamScore=(-?\d+)", authority)[-3:]))
        expected = [10, 110] if slot == runner else [0, 0 if team else 25]
        if len(points) != 3 or [value - points[0] for value in points[1:]] != expected:
            raise RuntimeError(f"CTF bonus mismatch for {slot}: {points}, expected deltas {expected}")
        print("CTF points", slot, points)

    defender = teams.index(1)
    # kill is a suicide. Both Raven versions return the flag directly and
    # never award a recovery bonus to the defending team.
    step([f"teleport {runner} {flags[1]}", "waitMsec 1000", "openq4_reportMPState",
          f"kill {runner}", "waitMsec 2200", "openq4_reportMPState"], "CTF_SUICIDE_END", last=arena != "jk3/ctf1")
    authority = log.read_text(errors="replace")
    state = re.findall(r"MP_FLAG team=1 state=(\d+) entity=(\S+)", authority)
    if [v for v, name in state[-5:]] != ["0", "2", "0", "2", "0"] or state[-1][1] != flags[1]:
        raise RuntimeError(f"Incorrect suicide flag return: {state}")
    returned = re.findall(rf"MP_PLAYER slot={defender} .*?teamScore=(-?\d+)", authority)
    if len(returned) < 2 or returned[-1] != returned[-2]:
        raise RuntimeError(f"Unexpected recovery bonus on suicide: {returned}")
    print("CTF suicide return", state[-2:], returned[-2:])
    if arena == "jk3/ctf1":
        def observe(marker, milliseconds):
            # Use server command frames for observation, even when rendering four
            # clients takes longer than one physics tick per host frame.
            deadline = time.monotonic() + 60
            while jobs[0].poll() is None and time.monotonic() < deadline:
                segment = log.read_text(errors="replace").rsplit(marker, 1)[-1]
                frames = re.findall(rf"JKX_MOVE client={defender} life=\d+ frame=(\d+)", segment)
                if frames and (int(frames[-1]) - int(frames[0])) * 16 >= milliseconds:
                    return segment
                time.sleep(0.25)
            raise RuntimeError(f"Server failed to advance {milliseconds} ms after {marker}")

        step([f"teleport {defender} q3_trigger_110"], "CTF_LIFT_START")
        segment = observe("CTF_LIFT_START", 4500)
        # Door 205 spans z=-136..64. CM adds one unit at either end before subtracting lip 8.
        samples = re.findall(rf"JKX_MOVE client={defender} .*? z=(-?[.\d]+) .*? x=(-?[.\d]+) y=(-?[.\d]+)", segment)
        heights = [float(z) for z, x, y in samples if abs(float(x)) <= 60 and 420 <= float(y) <= 540]
        bottom = next((i for i, z in enumerate(heights) if abs(z - 64) < 1), None)
        if bottom is None or not any(abs(z - 258) < 1 for z in heights[bottom + 1:]):
            raise RuntimeError(f"CTF lift travel {min(heights, default=None)}..{max(heights, default=None)}")
        print("CTF lift travel", min(heights), max(heights))
        step([f"teleport {defender} {flags[0]}", "waitMsec 1000", "openq4_reportMPState",
              f"teleport {defender} q3_trigger_198"], "CTF_FALL_START")
        segment = observe("CTF_FALL_START", 3700)
        events = re.findall(rf"JKX_FALL slot={defender} life=(\d+) (start|finish)=(\d+)", segment)
        if (len(events) != 2 or events[0][0] != events[1][0] or [e[1] for e in events] != ["start", "finish"]
                or not 3000 < int(events[1][2]) - int(events[0][2]) <= 3016
                or not re.search(rf"JKX_MOVE client={defender} life={events[0][0]} .*? hp=(?:0|-[1-9]\d*)\b",
                                 segment.split("finish=")[-1])):
            raise RuntimeError(f"Incorrect fall events {events}")
        print("CTF fall deadline", events)
        step(["openq4_reportMPState"], "CTF_FALL_END", last=True)
        states = re.findall(r"MP_FLAG team=0 state=(\d+) entity=(\S+)", log.read_text(errors="replace"))
        if len(states) < 2 or states[-2][0] != "2" or states[-1] != ("0", flags[0]):
            raise RuntimeError(f"Incorrect fall flag return: {states}")
        print("CTF fall return", states[-2:])



def academy_power_targets(jobs, clients, log):
    """Move the lone duelist into range of both partners, then cast from a double."""
    for slot, path in enumerate(clients):
        action = ('set in_movementProbe _forward\nwaitMsec 1100\nset in_movementProbe ""\n' if slot == 1
                  else 'waitMsec 3000\n_impulse58\n' if slot == 0 else '')
        (path.parent.parent / "duel_action.cfg").write_text(
            'set duelPump ""\nwaitMsec 4500\n' + action + 'waitMsec 4200\necho POWER_TARGET_END\n')
    for job, path in zip(jobs[1:], clients, strict=True):
        wait(job, path, "POWER_TARGET_END", timeout=60, server=jobs[0])
    for path in (log, clients[0]):
        casts = re.findall(r"JKX_TRICK slot=0 rank=3 time=\d+ until=\d+ mask=(\d+) energy=(\d+)",
                           path.read_text(errors="replace"))
        if casts != [("2", "80")]:
            raise RuntimeError(f"Expected lone target only on {path}, got {casts}")
    print("Power Duel Mind Trick accepted only slot 1 on server and caster")


def academy_power_regen(jobs, clients, log):
    """Stop Speed on each player, then compare the authoritative and predicted recharge clocks."""
    for path in clients:
        (path.parent.parent / "duel_action.cfg").write_text(
            'set duelPump ""\nwaitMsec 4500\n_impulse56\nwaitMsec 2300\n_impulse56\n'
            'waitMsec 11900\necho POWER_REGEN_END\n')
    for job, path in zip(jobs[1:], clients, strict=True):
        wait(job, path, "POWER_REGEN_END", timeout=60, server=jobs[0])
    authority = log.read_text(errors="replace")
    for slot, path in enumerate(clients):
        pattern = rf"JKX_REGEN slot={slot} time=(\d+) interval=(\d+) next=(\d+) energy=(\d+) gain=(\d+)"
        interval = 120 if slot == 1 else 200
        server = [tuple(map(int, row)) for row in re.findall(pattern, authority)]
        local = [tuple(map(int, row)) for row in re.findall(pattern, path.read_text(errors="replace"))]
        if [row[3] for row in server] != list(range(51, 101)):
            raise RuntimeError(f"Bad recharge on slot {slot}: {server[:4]} .. {server[-2:]}")
        for index, (now, period, deadline, energy, gained) in enumerate(server):
            if (period != interval or gained != 1 or deadline != server[0][2] + index * interval
                    or not 0 < now - (deadline - interval) <= 16):
                raise RuntimeError(f"Bad server cadence on slot {slot}: {server[index]}")
        matched = len(set(local) & set(server))
        if matched < 40 or any(row[1] != interval for row in local):
            raise RuntimeError(f"Prediction mismatch on {slot}: {matched} matches, samples {local[:3]}")
        print("Power Duel regeneration", slot, "interval", interval, "matched", matched, "of", len(server))


def academy_power_drop(jobs, clients, log, departing):
    """Drop a live duelist or a queued observer while the remaining peers sample the match."""
    for slot, path in enumerate(clients):
        action = ("disconnect\n" if slot == departing else
                  "waitMsec 500\nopenq4_reportMPState\n" * 22 + "echo POWER_DROP_END\n")
        # A waiting double must not replace a single departed partner mid-round.
        request = "duelteam double\n" if slot == 3 and departing in (0, 2) else ""
        (path.parent.parent / "duel_action.cfg").write_text(
            'set duelPump ""\n' + request + 'waitMsec 4000\nopenq4_reportMPState\nwaitMsec 1500\n' + action)
    for slot, path in enumerate(clients):
        if slot == departing:
            continue
        wait(jobs[slot + 1], path, "POWER_DROP_END", timeout=60, server=jobs[0])
        reports = path.read_text(errors="replace").split("MP_STATE time=")[-23:]
        phases = [int(re.search(r" phase=(\d+) ", r.splitlines()[0])[1]) for r in reports]
        if phases != [3] * 23 or any(f"JKX_DUEL_RECORD slot={slot} wins=0 losses=0" not in r for r in reports):
            raise RuntimeError(f"Unintended transition or score on slot {slot} {phases}")
        expected = ["3" if departing == 1 else "1", "-1" if departing == 0 else "0",
                    "-1" if departing == 2 else "2"]
        spectator = int(str(slot) not in expected)
        if (f"JKX_POWER_DUEL slot={slot} lone={expected[0]} pair={expected[1]},{expected[2]} "
                f"spectator={spectator}") not in reports[-1]:
            raise RuntimeError(f"Bad Power Duel roster {reports[-1][:450]}")
    authority = log.read_text(errors="replace")
    _, marker, after = authority.partition(f"client {departing} disconnected")
    if departing in (0, 2) and "JKX_DUEL_TEAM slot=3 role=2" not in authority:
        raise RuntimeError("No waiting double during partial departure")
    starts = re.findall(r"JKX_DUEL_START slot=(\d+)", after)
    if not marker or "JKX_POWER_RESULT" in authority or sorted(starts) != (["0", "2", "3"] if departing == 1 else []):
        raise RuntimeError(f"Unexpected spawn wave after Power Duel disconnect {starts}")
    print("Power Duel departure", departing, "respawns", starts, "no review or record change")


def academy_power_timeout(jobs, clients, log, partial):
    """Wait for an unscored time limit and verify the lone seat changes on restart."""
    for slot, path in enumerate(clients):
        setup = "duelteam double\n" if partial and slot == 3 else ""
        death = "kill\n" if partial and slot == 0 else ""
        (path.parent.parent / "duel_action.cfg").write_text(
            'set duelPump ""\n' + setup + 'openq4_reportMPState\n' +
            'waitMsec 2000\nopenq4_reportMPState\n' * 3 + death +
            'waitMsec 2000\nopenq4_reportMPState\n' * 37 + 'echo POWER_TIME_END\n')
    for slot, (job, path) in enumerate(zip(jobs[1:], clients, strict=True)):
        wait(job, path, "POWER_TIME_END", timeout=175, server=jobs[0])
        reports = path.read_text(errors="replace").split("MP_STATE time=")[-41:]
        phases = []
        for report in reports:
            phase = int(re.search(r" phase=(\d+) ", report.splitlines()[0])[1])
            if phase not in (3, 5):
                continue
            if not phases or phases[-1] != phase:
                phases.append(phase)
            lone = 1 if partial or len(phases) < 3 else 3
            pair = "3,2" if partial and len(phases) == 3 else "0,2"
            if (f"JKX_DUEL_RECORD slot={slot} wins=0 losses=0" not in report or
                    f"JKX_POWER_DUEL slot={slot} lone={lone} pair={pair}" not in report):
                raise RuntimeError(f"Bad timed seats or result {report[:550]}")
        if phases != [3, 5, 3]:
            raise RuntimeError(f"Incomplete time limit rotation {slot} {phases}")
        print("Power Duel time limit", slot, phases)
    if partial and "client1 was killed by client1" not in clients[2].read_text(errors="replace"):
        raise RuntimeError("Missing partner elimination")
    if "JKX_POWER_RESULT" in log.read_text(errors="replace"):
        raise RuntimeError("Unscored time limit awarded elimination points")


def academy_power_roles(jobs, clients, log):
    """Clear a waiting role, debounce re-entry, then swap the active lone player."""
    for slot, path in enumerate(clients):
        actions = ['set duelPump ""', 'waitMsec 5000', 'duelteam']
        if slot == 3:
            actions += ['duelteam single', 'duelteam invalid', 'duelteam free',
                        'waitMsec 1200', 'duelteam double', 'waitMsec 1500', 'duelteam',
                        'waitMsec 3500', 'duelteam SINGLE', 'waitMsec 1700', 'duelteam']
        elif slot == 1:
            actions += ['waitMsec 9500', 'duelteam double']
        actions += ['waitMsec 16500' if slot == 1 else 'waitMsec 18100' if slot == 3 else 'waitMsec 26000',
                    'openq4_reportMPState', 'duelteam', 'echo POWER_ROLES_END']
        (path.parent.parent / "duel_action.cfg").write_text("\n".join(actions) + "\n")
    for slot, (job, path) in enumerate(zip(jobs[1:], clients, strict=True)):
        wait(job, path, "POWER_ROLES_END", timeout=110, server=jobs[0])
        data = path.read_text(errors="replace")
        roles = re.findall(r"^duelteam (free|single|double)\s*$", data, re.MULTILINE)
        expected = (["single", "free", "single", "single"] if slot == 3 else
                    ["single", "double"] if slot == 1 else ["double", "double"])
        report = data.split("MP_STATE time=")[-1]
        if roles != expected or f"JKX_POWER_DUEL slot={slot} lone=3 pair=0,2 spectator={int(slot == 1)}" not in report:
            raise RuntimeError(f"Bad Power Duel requests {slot} {roles} {report[:440]}")
        if f"JKX_DUEL_RECORD slot={slot} wins={int(slot in (0, 2))} losses=0" not in report:
            raise RuntimeError(f"Bad Power Duel record {report[:440]}")
        print("Power Duel roles", slot, roles)
    requests = re.findall(r"JKX_DUEL_TEAM slot=(\d+) role=(\d+) time=(\d+)", log.read_text(errors="replace"))
    if [(slot, role) for slot, role, _ in requests] != [("3", "0"), ("3", "1"), ("1", "2")] or (
            int(requests[1][2]) - int(requests[0][2]) < 5000):
        raise RuntimeError(f"Unexpected accepted role changes {requests}")
    print("Power Duel accepted changes", requests)


def academy_power_rounds(jobs, clients, log):
    """Eliminate the lone player, then eliminate both partners in the next round."""
    for slot, path in enumerate(clients):
        actions = ['set duelPump ""', 'waitMsec 5500', 'openq4_reportMPState']
        for target, delay in ((1, 1500), (0, 15500), (2, 6500)):
            actions.append(f"waitMsec {delay}")
            if slot == target:
                actions.append("kill")
            actions += ["waitMsec 1800", "openq4_reportMPState"]
        actions += ["waitMsec 15000", "openq4_reportMPState", "echo POWER_ROUNDS_END"]
        (path.parent.parent / "duel_action.cfg").write_text("\n".join(actions) + "\n")
    for job, path in zip(jobs[1:], clients, strict=True):
        wait(job, path, "POWER_ROUNDS_END", timeout=140, server=jobs[0])
    authority = log.read_text(errors="replace")
    results = re.findall(r"JKX_POWER_RESULT slot=(\d+) loneWon=(\d) eliminated=(\d) wins=(\d+) losses=(\d+)", authority)
    expected = ["1 0 1 0 1", "0 0 0 1 0", "2 0 0 1 0", "3 1 0 1 0", "0 1 1 1 1", "2 1 1 1 1"]
    if [" ".join(row) for row in results] != expected:
        raise RuntimeError(f"Incorrect Power Duel results {results}")
    for slot, path in enumerate(clients):
        reports = path.read_text(errors="replace").split("MP_STATE time=")[-5:]
        for report, (phase, lone) in zip(reports, ((3, 1), (5, 1), (3, 3), (5, 3), (3, 3)), strict=True):
            if f" phase={phase} " not in report.splitlines()[0] or f"JKX_POWER_DUEL slot={slot} lone={lone} pair=0,2" not in report:
                raise RuntimeError(f"Unexpected Power Duel phase or seats {report[:600]}")
        if slot == 3 and "spectator=0 health=144 max=144" not in reports[-1]:
            raise RuntimeError(f"Missing winner health reduction {reports[-1][:600]}")
    print("Power Duel rounds", results, "lone winner retained with 144 health")


def academy_power_duel(jobs, clients, log, arena_name):
    """Check all three remote seats, role spawns, health and a waiting challenger."""
    for path in clients:
        (path.parent.parent / "duel_action.cfg").write_text(
            'set duelPump ""\nwaitMsec 6000\nopenq4_reportMPState\necho POWER_DUEL_END\n')
    for slot, (job, path) in enumerate(zip(jobs[1:], clients, strict=True)):
        wait(job, path, "POWER_DUEL_END", timeout=60, server=jobs[0])
        data = path.read_text(errors="replace")
        rows = re.findall(r"JKX_POWER_DUEL slot=(\d+) lone=(-?\d+) pair=(-?\d+),(-?\d+) spectator=(\d) health=(-?\d+)", data)
        if not rows or rows[-1][:5] != (str(slot), "1", "0", "2", str(int(slot == 3))):
            raise RuntimeError(f"Bad Power Duel seats on {slot}: {rows}")
        if slot < 3 and int(rows[-1][5]) != (150 if slot == 1 else 100):
            raise RuntimeError(f"Bad Power Duel client health {rows}")
        print("Power Duel", rows[-1])
    authority = log.read_text(errors="replace")
    starts = dict(re.findall(r"JKX_DUEL_START slot=(\d+) source=(-?\d+)", authority))
    arena = (RUNTIME / f"jkx/maps/{arena_name}.map").read_text()
    for role, slots in ((1, ("1",)), (2, ("0", "2"))):
        expected = set(re.findall(rf'"classname" "info_player_duel{role}"\n"name" "q3_start_(\d+)"', arena))
        if not expected or {starts.get(slot) for slot in slots} != expected:
            raise RuntimeError(f"Power Duel role {role} expected {expected}, got {starts}")
    vitals = re.findall(r"JKX_DUEL_LOADOUT slot=(\d+) life=\d+ health=(\d+) max=(\d+) armor=(\d+)", authority)
    if set(vitals) != {("0", "100", "100", "0"), ("1", "150", "150", "0"), ("2", "100", "100", "0")}:
        raise RuntimeError(f"Incorrect Power Duel starting health {vitals}")
    print("Power Duel starts", starts, "health", vitals)


def academy_duel_series(jobs, clients, log):
    """Two challengers concede in sequence. Check review, next seats and record reset."""
    for slot, path in enumerate(clients):
        actions = ['set duelPump ""', 'openq4_reportMPState']
        for challenger in (0, 2):
            actions.append("waitMsec 1500")
            if slot == challenger:
                actions.append("forfeit")
            actions.extend(("waitMsec 2400", "openq4_reportMPState"))
            # The first bout rotates automatically. A completed series waits
            # for a fresh ready edge from the players still on the server.
            if challenger == 2:
                actions.extend(("set in_presentationViewProbeAttack 1", "waitMsec 160",
                                "set in_presentationViewProbeAttack 0"))
            actions.extend(("waitMsec 11000", "openq4_reportMPState"))
        actions.append("echo DUEL_SERIES_END")
        (path.parent.parent / "duel_action.cfg").write_text("\n".join(actions) + "\n")
    for job, path in zip(jobs[1:], clients, strict=True):
        wait(job, path, "DUEL_SERIES_END", timeout=90, server=jobs[0])
    authority = log.read_text(errors="replace")
    results = re.findall(r"JKX_DUEL_RESULT winner=1 loser=(\d+) wins=(\d+) losses=1 .*?forfeit=(\d+)", authority)
    if results != [("0", "1", "0"), ("2", "2", "2")] or authority.count("JKX_DUEL_RESET limit=2") != 1:
        raise RuntimeError(f"Incorrect series awards or reset {results}")
    for slot, path in enumerate(clients):
        reports = path.read_text(errors="replace").split("MP_STATE time=")[-5:]
        for report, (phase, wins, lost, seats) in zip(reports, (
                (3, 0, (), (0, 1)), (5, 1, (0,), ()), (3, 1, (0,), (1, 2)),
                (5, 2, (0, 2), ()), (3, 0, (), (0, 1))), strict=True):
            record = f"JKX_DUEL_RECORD slot={slot} wins={wins if slot == 1 else 0} losses={int(slot in lost)}"
            if f" phase={phase} " not in report.splitlines()[0] or record not in report or not re.search(
                    rf"MP_LOCAL client={slot} entity={slot} .*?spectating={int(slot not in seats)} ", report):
                raise RuntimeError(f"Expected phase {phase}, seats {seats}, {record}. Got {report[:550]}")
    print("Duel series", results, "records cleared for all three clients")


def check_academy_punches(slot, authority, local):
    pattern = rf"JKX_PUNCH slot={slot} frame=(\d+) punch=(\d) alt=(\d) deadline=(\d+)"
    punches = re.findall(pattern, authority)
    if not punches or punches != re.findall(pattern, local):
        raise RuntimeError(f"Punch prediction slot {slot}: {punches} vs {re.findall(pattern, local)}")
    if [(p, alt) for _, p, alt, _ in punches] != [("1", "0"), ("2", "0"), ("1", "0"), ("2", "0"), ("1", "1")]:
        raise RuntimeError(f"Incorrect punch order {punches}")
    for i, (frame, _, _, deadline) in enumerate(punches):
        if int(deadline) - int(frame) * 16 != 400 or (0 < i < 4 and int(frame) - int(punches[i-1][0]) != 25):
            raise RuntimeError(f"Incorrect melee cadence {punches}")
    for log in (authority, local):
        poses = re.findall(rf"JKX_PUNCH_POSE slot={slot} time=(\d+) torso=(\S+) legs=(\S+)", log)
        if [(t, torso) for t, torso, _ in poses] != [(str(int(f)*16), "BOTH_MELEE"+p) for f,p,_,_ in punches] or any(
                "MELEE" in legs for _, _, legs in poses):
            raise RuntimeError(f"Incorrect melee channels {poses}")
    print("Predicted punches", slot, punches)


def check_academy_attack_bindings():
    game = RUNTIME / "jkx"
    definition = (game / "def/jk3_jaden.def").read_text()
    for name in ("BOTH_MELEE1", "BOTH_MELEE2", "BOTH_ATTACK2", "BOTH_ATTACK3",
                 "BOTH_ATTACK4", "BOTH_THERMAL_THROW"):
        paths = re.findall(rf'^anim {name} "([^"]+)"', definition, re.M)
        if len(paths) != 1 or not (game / paths[0]).is_file():
            raise RuntimeError(f"Academy player attack binding {name}: {paths}")
    # MP bodies inherit these on the Academy humanoid. This verifies the
    # animation library, independently of weapon availability in a match.
    for i, frame in enumerate((7, 7, 5), 1):
        clip = f"BOTH_TUSKENATTACK{i}"
        pattern = rf'^anim {clip} "[^"]+"\n\{{\nframe {frame} sound_upper jk3/anim/weapons/tusken_staff/swing\n\s*\}}'
        if len(re.findall(pattern, definition, re.M)) != 1:
            raise RuntimeError(f"Missing Academy staff cue for {clip}")
    bodies = (game / "def/jk3mp_models.def").read_text()
    bodies += (game / "def/jk3mp_team_models.def").read_text()
    models = re.findall(r"^model (mp3bot_\S+)\s*\{([^}]*)\}", bodies, re.M)
    if not models or any("inherit jaden_model" not in body for _, body in models):
        raise RuntimeError("Missing Academy multiplayer player library")
    skeletons = {}
    for model, body in models:
        mesh = re.search(r"^mesh (\S+)", body, re.M)
        if not mesh or Path(mesh[1]).stem + "_model" != model:
            raise RuntimeError(f"Incorrect Academy mesh for {model}")
        text = (game / mesh[1]).read_text()
        joints = re.findall(r'^"([^"]+)" (-?\d+) \(', text, re.M)
        if len(joints) != 54 or model in skeletons:
            raise RuntimeError(f"Missing joints or duplicate model for {model}")
        skeletons[model] = joints
    defaults = [key.removesuffix("_default_model") for key in skeletons if key.endswith("_default_model")]
    if len(defaults) != 41 or len(models) != len(defaults) * 3:
        raise RuntimeError(f"Unexpected Academy body count {len(defaults)} in {len(models)}")
    for stem in defaults:
        for skin in ("red", "blue"):
            if skeletons.get(f"{stem}_{skin}_model") != skeletons[f"{stem}_default_model"]:
                raise RuntimeError(f"Incompatible Academy team skeleton {stem}/{skin}")
    print("Academy attack bindings", len(models), "models")


def check_arena_vitals(authority, clients):
    # Check every active life before overhealth decay, pickups or damage.
    vitals = re.findall(r"JKX_ARENA_VITALS slot=(\d+) life=\d+ health=(-?\d+) max=(-?\d+) "
                        r"armor=(-?\d+) decay=(-?\d+)", authority)
    if set(vitals) != {(str(slot), "125", "100", "25", "1000") for slot in range(clients)}:
        raise RuntimeError(f"Incorrect arena spawn health or armor: {vitals}")
    print("Arena health, maximum, armor and first decay delay", vitals)


def check_ffa_starts(authority, clients):
    text = (RUNTIME / "jkx/maps/jk3/ffa2.map").read_text()
    starts = set(re.findall(r'"classname" "info_player_(?:deathmatch|start)"\n"name" "q3_start_(\d+)"', text))
    picks = re.findall(r"JKX_ARENA_START slot=(\d+) source=(-?\d+) candidates=(\d+) index=(\d+)", authority)
    if {int(slot) for slot, *_ in picks} != set(range(clients)):
        raise RuntimeError(f"Missing FFA2 spawn decisions: {picks}")
    for slot, source, count, index in picks:
        if source not in starts or not 0 <= int(index) < max(1, int(count) // 2):
            raise RuntimeError(f"Unexpected FFA2 furthest-half selection: {picks}")
    if max(int(count) for _, _, count, _ in picks) != len(starts):
        raise RuntimeError(f"First player never saw all {len(starts)} FFA2 starts: {picks}")
    print("FFA2 spawn pool", len(starts), "selections", picks)


def deferred_model_gate(game):
    (game / "model_gate.cfg").write_text("waitMsec 100\nexec model_gate.cfg\n")
    return "set cg_deferPlayers 1\nexec model_gate.cfg\n"


def running_model_gate(game):
    (game / "running_model.cfg").write_text("waitMsec 100\nexec running_model.cfg\n")
    return "exec running_model.cfg\n"


def continue_after_swap(owner, path, server):
    # A cold load can skip more than one gait cycle. The first leading sample
    # after the swap can still precede the hitch. Start the fixed run interval
    # after two leading samples, independently of any footstep result.
    wait(owner, path, "JKX_PLAYER_SWAP slot=1 ", timeout=420, server=server)
    gait = r"JKX_GAIT slot=1 time=\d+ forward=127 right=0 ground=1 "
    wait(owner, path, re.compile(r"JKX_PLAYER_SWAP slot=1 .*?" + gait + ".*?" + gait, re.S), timeout=30, server=server)
    gate = path.parent.parent / "running_model.ready"
    gate.write_text("waitMsec 1000\n")
    gate.replace(path.parent.parent / "running_model.cfg")


def drain_deferred_model(jobs, server_log, scoreboard):
    game = OUT / "client1/jkx"
    peer = game / "logs/prediction.log"
    wait(jobs[1], peer, "JKX_MODEL_DEFER slot=1 ", timeout=25, server=jobs[0])
    if "JKX_PLAYER_SWAP slot=1 " in peer.read_text(errors="replace"):
        raise RuntimeError("Cold appearance changed before the deferred load")
    ready = game / "model_gate.ready"
    ready.write_text("testScoreboard 3000\n" if scoreboard else "loaddeferred\n")
    ready.replace(game / "model_gate.cfg")
    wait(jobs[1], peer, "JKX_PLAYER_SWAP slot=1 ", timeout=25, server=jobs[0])
    data = peer.read_text(errors="replace")
    if (data.count("JKX_MODEL_LOAD slot=1\n") != 1
            or data.index("JKX_MODEL_LOAD slot=1\n") > data.index("JKX_PLAYER_SWAP slot=1 ")):
        raise RuntimeError("Deferred appearance did not load exactly once before the live swap")
    for path in (server_log, OUT / "client2/jkx/logs/prediction.log"):
        if "JKX_MODEL_DEFER slot=1 " in path.read_text(errors="replace"):
            raise RuntimeError(f"Authority or local owner deferred an appearance on {path}")


def check_body_swap(data, peer, model, run_clip):
    swaps = re.findall(rf"JKX_PLAYER_SWAP slot=1 model={re.escape(model)} restored=(\d+) bound=(\d+) "
                       r"legs=(\S+) before=(-?\d+) after=(-?\d+)", data)
    if not swaps or any(int(count) < 1 or bound != "1" or before != after
                        for count, bound, _, before, after in swaps):
        raise RuntimeError(f"Lost pose or weapon on {peer} after changing to {model}: {swaps}")
    if peer.parent.parent.parent.name in ("server", "client2"):
        # Dedicated audio is muted. Both tracks must actually cross a contact
        # on the replacement body, irrespective of how long the load took.
        owner = peer.parent.parent.parent.name == "client2"
        tag = rf"JKX_STEP time=(\d+) clip={run_clip} cue=\S+ water=\d+ played={int(owner)} actor=player2\b"
        contacts = re.findall(tag, data)
        after = data.rsplit("JKX_PLAYER_SWAP slot=1 ", 1)[1]
        if not re.search(tag, after) or len(contacts) != len(set(contacts)):
            raise RuntimeError(f"Missing post-swap or duplicate gait contacts on {peer}: {contacts}")
        print(peer.parent.parent.parent.name, "gait contacts", contacts)
    print("Live body switch", peer, swaps)


def check_academy_dual_jump(authority, local):
    results = []
    for role, data in (("server", authority), ("client", local)):
        if "JKX_HILTS slot=0 primary=single_2 secondary=single_3 masks=1/1" not in data:
            raise RuntimeError(f"{role} did not equip both hilts")
        cuts = set(re.findall(
            r"JKX_CUT slot=0 frame=\d+ move=(\d+) start=(\d+) end=(\d+) phase=7 style=6 clip=BOTH_JUMPATTACK6\b",
            data))
        if len(cuts) != 1:
            raise RuntimeError(f"{role} expected one dual jump attack, got {cuts}")
        move, start, end = map(int, cuts.pop())
        # EndMove logs the original command before the weapon accepts the attack.
        # The next command must carry its debit, even during snapshot replay.
        samples = {int(frame) * 16: (int(up), float(z), int(jump), int(energy))
                   for frame, up, z, jump, energy in re.findall(
                       r"JKX_MOVE client=0 life=\d+ frame=(\d+) replay=0 up=(-?\d+) z=(-?[\d.]+) "
                       r"jump=(\d) force=\d energy=(\d+)", data)}
        if start not in samples or samples[start][0] <= 0 or samples[start][2] or not re.search(
                rf"JKX_TRIGGER slot=0 frame={start // 16} weapon=2 ", data):
            raise RuntimeError(f"{role} missing simultaneous attack and deferred jump at {start}: {samples.get(start)}")
        before = samples[start][3]
        during = {row[3] for time, row in samples.items() if start < time < end}
        if before < 25 or during != {before - 25}:
            raise RuntimeError(f"{role} expected one 25-point debit, got {before} -> {during}")
        launches = [(int(t), float(vz)) for t, vz in re.findall(
            rf"JKX_SABER_LAUNCH slot=0 time=(\d+) move={move} velocity=[^,]+,[^,]+,(-?[\d.]+)", data)]
        if len(launches) != 2:
            raise RuntimeError(f"{role} expected two delayed launches at {start}..{end}, got {launches}")
        for (time, vz), (elapsed, remaining) in zip(launches, ((400, 1600), (950, 900))):
            if vz != 250 or time - start < elapsed or end - time < remaining:
                raise RuntimeError(f"{role} wrong dual jump launch at {start}..{end}: {launches}")
            if time not in samples or not any(row[1] > samples[time][1] for tick, row in samples.items()
                                              if time < tick <= time + 160):
                raise RuntimeError(f"{role} dual jump launched without ascending at {time}")
        results.append((move, start, end, launches, before, before - 25))
    if results[0] != results[1]:
        raise RuntimeError(f"Dual jump prediction disagrees with authority: {results}")
    print("Academy dual jump move, start, end, launches and energy", results[0])


def saber_menu_actions(game):
    """Edit a pending pair, discard it, then confirm a pair and a staff."""
    for kind in ("dual", "staff"):
        (game / f"screenshots/mp-saber-{kind}.png").unlink(missing_ok=True)
    actions = []

    def menu(*commands):
        actions.extend(f"saberMenu {command}" for command in commands)
        actions.append("waitMsec 600")

    def capture(kind):
        actions.extend([f'screenshot "screenshots/mp-saber-{kind}.png"', "waitMsec 500"])

    menu("open")
    # Up and Down select within the focused hilt list. Tab leaves the list.
    menu("right", "tab", "tab", "tab", "right")
    menu("cancel")
    menu("open")
    # Change both hilts and colors. Select the final hilt last so the new
    # scene records both pending colors before the screenshot.
    menu("right", "tab", "down", "tab", "down", "tab", "right", "tab", "left",
         "up", "up", "down")
    capture("dual")
    menu("tab", "tab", "tab", "enter")
    menu("open")
    # Staff skips the second hilt and its color, but preserves that preference.
    menu("right", "tab", "tab", "right", "up", "down")
    capture("staff")
    menu("commit")
    menu("open")
    menu("cancel")
    return "\n".join(actions) + "\n"


def check_saber_menu(authority, local, game):
    closes = re.findall(r"Saber menu (cancel|apply) (\S+) (\S+) (\d+) (\d+)", local)
    expected = [("cancel", "single_5", "none", "4", "4"),
                ("apply", "single_2", "single_3", "3", "0"),
                ("apply", "dual_2", "none", "1", "0"),
                ("cancel", "dual_2", "none", "1", "0")]
    if closes != expected:
        raise RuntimeError(f"Saber menu userinfo mismatch: {closes}")
    events = (
        "Saber loadout [single_5] [] blades=1 colors=blue/none",
        "Saber loadout [single_1] [single_1] blades=2 colors=green/blue",
        "Saber menu cancel single_5 none 4 4",
        "Saber loadout [single_5] [] blades=1 colors=blue/none",
        "Saber loadout [single_2] [single_3] blades=2 colors=green/red",
        "Wrote screenshots/mp-saber-dual.png",
        "Saber menu apply single_2 single_3 3 0",
        "Saber loadout [single_2] [single_3] blades=2 colors=green/red",
        "Saber loadout [dual_2] [] blades=2 colors=orange/none",
        "Wrote screenshots/mp-saber-staff.png",
        "Saber menu apply dual_2 none 1 0",
        "Saber loadout [dual_2] [] blades=2 colors=orange/none",
        "Saber menu cancel dual_2 none 1 0",
    )
    remaining = local
    for event in events:
        _, found, remaining = remaining.partition(event)
        if not found:
            raise RuntimeError(f"Missing ordered saber preview event: {event}")
    # FFA accepts colors on userinfo change, deferring hilt replacement to spawn.
    changes = re.findall(r"JKX_HILTS slot=0 primary=(\S+) secondary=(\S+) masks=\d+/\d+ colors=(\S+)", authority)
    # The server may first bind Kyle before receiving the joining userinfo.
    if changes[:1] == [("kyle", "none", "blue/blue")]:
        changes = changes[1:]
    if changes != [("single_5", "none", color) for color in ("blue/blue", "green/red", "orange/red")]:
        raise RuntimeError(f"Unexpected live FFA saber changes: {changes}")
    captures = [game / f"screenshots/mp-saber-{kind}.png" for kind in ("dual", "staff")]
    images = [path.read_bytes() for path in captures]
    if any(not data.startswith(b"\x89PNG\r\n\x1a\n") for data in images) or images[0] == images[1]:
        raise RuntimeError(f"Invalid or identical saber previews: {captures}")
    print("Saber menu cancel, dual and staff confirmed", *captures)


def academy_spawn(args):
    """Check authoritative FFA loadouts and receipt of local player commands for every slot."""
    if args.academy_models:
        check_academy_attack_bindings()
    paired_swap = args.appearance_swap and not (args.academy_hilts or args.academy_teams or args.academy_melee)
    # Request and expected server correction, in retail MP power order.
    allocations = (
        ("7-1-032330000000001333", "1", "032330000000001333", 5),
        ("7-2-111111111111111111", "2", "011110111000011111", 5),
        ("7-1-010000000000000033", "1", "010000000000000000", 4097),
        ("7-1-111111111111111111", "1", "111111000110001111", 5),
    )
    if args.academy_melee:
        allocations = (allocations[2],) * args.clients
    if args.power_targets:
        allocations = (("7-1-030003000000000333", "1", "030003000000000333", 5),) * 3
    if args.power_regen:
        allocations = (allocations[0],) * 3
    if args.academy_teams:
        # MPMatchCommandSide maps Marine to red and Strogg to blue. Request the opposite
        # side on purpose and include both team powers to exercise the server filter.
        allocations = (
            ("7-1-111111111111111111", "2", "011110111000111111", 5),
            ("7-2-111111111111111111", "1", "111111000111001111", 5),
        ) * 2
    combat = (
        'waitMsec 1000\nset in_presentationViewProbeAttack 1\nwaitMsec 110\n'
        'set in_presentationViewProbeAttack 0\nwaitMsec 1500\n_impulse0\nwaitMsec 1400\n'
        'set in_presentationViewProbeAttack 1\nwaitMsec 1350\nset in_presentationViewProbeAttack 0\n'
        'waitMsec 1100\nset in_presentationViewProbeZoom 1\nwaitMsec 740\n'
        'set in_presentationViewProbeZoom 0\nwaitMsec 1300\n')
    if args.team_power:
        # Request rank-three offense to test a committed stance across the team-change respawn.
        request = "7-1-011000000001000333" if args.team_power == "heal" else "7-2-011000000000100333"
        allocations = ((request,),) * 2
    ctf = args.academy_spawn.startswith("ctf")
    duel = args.academy_spawn.startswith("duel")
    rotation = duel and (args.clients == 3 or args.power_duel)
    loser = 1 if args.duel_draw else 0
    winner = 1 - loser
    restrictions = {"selective": (1 << 6) | (1 << 11), "saber": (1 << 19) - 1 - 9}
    arena_name = "jk3/" + args.academy_spawn
    if not (RUNTIME / f"jkx/maps/{arena_name}.proc").is_file():
        raise FileNotFoundError(arena_name)
    jobs = []
    clients = []
    settings = dict(win_noActivate=1, com_showFPS=1, com_showLightCount=1, r_useLightGrid=1,
                    net_clientServerTimeout=240, net_serverClientTimeout=240, si_warmup=0)
    if duel:
        settings.update(si_gameType="Duel", si_powerDuel=int(args.power_duel), g_duelWeaponDisable=1 << 4, g_gameReviewPause=5,
                        duel_fraglimit=2 if args.duel_series else 10,
                        si_timeLimit=1 if args.duel_draw or args.power_timeout or args.power_partial else 0, si_fragLimit=10)
    if args.academy_hilts:
        settings["developer"] = 1
    if ctf:
        settings.update(si_gameType="CTF")
        if args.ctf_hud:
            settings.update(r_renderApi="vulkan", com_showFPS=0, com_showLightCount=0)
    elif args.academy_teams:
        settings["si_gameType"] = "Team DM"
    if args.team_power:
        settings.update(si_autoBalance=0, si_teamDamage=1)
    try:
        server_commands = ["+spawnServer", arena_name]
        server_settings = settings.copy()
        server_settings["com_showAsyncStats"] = 1
        if ctf:
            game = OUT / "server/jkx"
            game.mkdir(parents=True, exist_ok=True)
            (game / "ctf_action.cfg").write_text("// Wait for live players\n")
            (game / "ctf_pump.cfg").write_text("waitMsec 500\nexec ctf_action.cfg\nvstr ctfPump\n")
            (game / "ctf_start.cfg").write_text('set ctfPump "exec ctf_pump.cfg"\nvstr ctfPump\n')
            server_commands += ["+exec", "ctf_start.cfg"]
            server_settings.update(developer=1, si_timeLimit=0, si_autoBalance=0)
            if args.ctf_hud:
                server_settings.update(si_warmup=1, si_minPlayers=2, si_useReady=0, bot_enable=0)
        server, log = launch(args, "server", dict(server_settings, net_port=28990, net_serverDedicated=1,
                             g_maxForceRank=0 if args.academy_rank_reset else 7,
                             g_forceBasedTeams=int(args.academy_teams and not args.team_power),
                             g_weaponDisable=restrictions.get(args.academy_restrictions, 0),
                             si_pure=0, si_maxPlayers=4, si_countDown=4, si_mapCycle=arena_name,
                             g_mapRotation=0, g_mapQueue=0, g_mapPick=0, bot_minPlayers=0),
                             server_commands)
        jobs.append(server)
        position_server_console(server, args.x)
        wait(server, log, "Server spawned on port 28990", timeout=420)
        if duel:
            for name in ("si_powerDuel", "g_gameReviewPause", "g_duelWeaponDisable", "si_timeLimit", "si_fragLimit", "duel_fraglimit"):
                del settings[name]
        models = (("alora/default", "alora", "Alora"), ("TAVION_NEW", "tavion_new", "Tavion"),
                  ("unknown_model", "kyle", "Kyle_Katarn"), ("luke", "luke", "Luke_Skywalker"))
        if args.academy_models and (args.academy_teams or args.academy_skins):
            # Request the opposite of the assigned team. FFA should keep the request.
            models = (("alora/blue", "alora", "Alora"), ("TAVION_NEW/RED", "tavion_new", "Tavion"), *models[2:])
        if args.academy_appearances:
            models = (("jedi_tf/head_a2|torso_a1|lower_a1", "jedi_tf", "human_jedi_tf"),
                      ("lando/default", "lando", "human_lando"),
                      ("imperial/officer", "imperial", "human_imperial"),
                      ("jedi_hm/head_a1|torso_a1|lower_a1", "jedi_hm", "human_jedi_hm"))
        if args.academy_fallback:
            models = (("jedi_tf/head_missing|torso_a1|lower_a1", "jedi_tf", "human_jedi_tf"),
                      ("lando/menu", "kyle", "Kyle_Katarn"),
                      ("imperial/missing", "imperial", "Imperial_Officer"),
                      ("jedi_hm/siege", "jedi_hm", "human_jedi_hm"))
        for i in range(1, args.clients + 1):
            role = f"client{i}"
            game = OUT / role / "jkx"
            game.mkdir(parents=True, exist_ok=True)
            actions = (
                'waitMsec 6000\nset in_movementProbe _moveUp\nwaitMsec 100\nset in_movementProbe ""\n'
                'waitMsec 1800\nset in_movementProbe _forward\nwaitMsec 500\nset in_movementProbe ""\n'
                + (combat if args.academy_combat else 'waitMsec 1000\n') + 'echo ACADEMY_SPAWN_END\n')
            if args.academy_melee:
                actions = actions.replace('echo ACADEMY_SPAWN_END', (
                    '_impulse12\nwaitMsec 1600\nset in_presentationViewProbeAttack 1\n'
                    'waitMsec 1410\nset in_presentationViewProbeAttack 0\nwaitMsec 1300\n'
                    'set in_presentationViewProbeZoom 1\nwaitMsec 150\nset in_presentationViewProbeZoom 0\n'
                    'waitMsec 1000\necho ACADEMY_SPAWN_END'))
            if args.academy_hilts and i <= 2:
                actions = actions.replace("_impulse0", "_impulse59\nwaitMsec 850\n_impulse59\nwaitMsec 850\n_impulse0")
            if args.academy_dual_jump:
                actions = actions.replace('echo ACADEMY_SPAWN_END', (
                    'set in_movementProbe _forward,_moveUp\nset in_presentationViewProbeAttack 1\nwaitMsec 130\n'
                    'set in_movementProbe ""\nset in_presentationViewProbeAttack 0\nwaitMsec 3200\necho ACADEMY_SPAWN_END'))
            if args.team_power:
                command = 'force_healother' if args.team_power == 'heal' else 'force_forcepowerother'
                prepare = ('set in_presentationViewProbeAttack 1\nwaitMsec 4500\nset in_presentationViewProbeAttack 0\n'
                           if args.team_power == 'heal' else 'waitMsec 2500\n')
                actions = ('waitMsec 1500\n_impulse59\nwaitMsec 1000\nset ui_team Marine\nwaitMsec 4500\n_impulse0\nwaitMsec 2000\n' +
                           (prepare + f'{command}\nwaitMsec 500\n{command}\n' if i == 2 else
                            ('_impulse56\nwaitMsec 5000\n' * 8 if args.team_power == 'energy' else 'waitMsec 7000\n')) +
                           'waitMsec 1800\necho ACADEMY_SPAWN_END\n')
            if rotation or ctf:
                actions = 'waitMsec 2000\nopenq4_reportMPState\necho ACADEMY_SPAWN_END\n'
                if args.ctf_hud:
                    side = "red" if i % 2 else "blue"
                    actions = ('set fs_screenshotPath savepath\nset r_screenshotCopyClipboard 0\n'
                               'set cg_hudStyle classic\nset ui_hudScale 1\nset cg_draw2D 1\nset cg_drawRadar 0\n'
                               'set con_notifyTime 0\nset ui_ready Ready\nwaitMsec 1600\n'
                               f'team {side}\nwaitMsec 1000\nforceMenu cancel\n' + actions)
                (game / "duel_action.cfg").write_text('// Waiting for challenger\n')
                (game / "duel_pump.cfg").write_text('waitMsec 500\nexec duel_action.cfg\nvstr duelPump\n')
                actions += 'set duelPump "exec duel_pump.cfg"\nvstr duelPump\n'
            if args.appearance_swap and i == 2:
                # The body can change this life, but ClientSpawn must admit the staff first.
                pending = "set saber1 dual_1\nset saber2 none\n" if paired_swap else ""
                actions = actions.replace('waitMsec 500\nset in_movementProbe ""',
                                          f'waitMsec 180\n{pending}set model {models[1][0]}\n'
                                          + running_model_gate(game) + 'set in_movementProbe ""')
            if args.appearance_swap and i == 1:
                actions += deferred_model_gate(game)
            if args.appearance_swap:
                # Academy clients already use all 64 startup command slots.
                actions = "set developer 1\n" + actions
            if args.saber_menu:
                actions = actions.replace('echo ACADEMY_SPAWN_END', saber_menu_actions(game) + 'echo ACADEMY_SPAWN_END')
                settings.update(r_renderApi="vulkan", com_showFPS=0, com_showLightCount=0)
            (game / "academy_spawn.cfg").write_text(actions)
            equipment = (("single_2", "single_3", 3, 5), ("dual_1", "single_1", 2, 1),
                         ("tavion", "dual_2", 4, 5), ("SINGLE_9", "remove", 0, 3))
            first, second, color, other = (equipment[i-1] if args.academy_hilts or args.academy_dual_jump
                                           else ("Kyle", "none", 4, 4))
            if args.saber_menu:
                first = "single_5"
            if paired_swap and i == 2:
                first, second, color, other = equipment[0]
            appearance = models[i - 1][0] if args.academy_models and not (args.appearance_swap and i == 2) else "kyle"
            connect = ["+connect", "127.0.0.1:28990"]
            if args.academy_appearances:
                # Set the entire appearance before connecting without exceeding
                # Q4's 64 startup commands. The fourth tint should become white.
                (game / "academy_appearance.cfg").write_text(
                    f'set model "{appearance}"\nset char_color_red 16\nset char_color_green 24\n'
                    f'set char_color_blue {4 if i == 4 else 160}\n')
                connect[:0] = ["+exec", "academy_appearance.cfg"]
            else:
                settings["model"] = appearance
            # Keep the connection below Q4's startup command limit even with Vulkan overrides.
            (game / "academy_network.cfg").write_text(
                f"set net_forceLatency {args.latency}\nset net_forceJitter {args.jitter}\n"
                f"set net_forceDrop {args.drop}\nset net_forceSeed 40708\n" +
                ("set developer 1\nset con_notifyTime 0\n" if args.saber_menu else ""))
            connect[:0] = ["+exec", "academy_network.cfg"]
            client, path = launch(args, role, dict(settings, net_port=28990+i, saber1=first, saber2=second,
                                  color1=color, color2=other, ui_name=role, ui_spectate="Play",
                                  forcepowers=allocations[i - 1][0], ui_team="Marine" if i % 2 else "Strogg",
                                  g_autoExecAfterMapLoad="academy_spawn.cfg", g_autoExecAfterMapLoadDelayMs=500),
                                  connect)
            jobs.append(client)
            clients.append(path)
            if args.appearance_swap and i == 2:
                continue_after_swap(client, path, server)
            token = "JKX_MOVE client=0" if args.team_power and i == 1 else "ACADEMY_SPAWN_END"
            wait(client, path, token, timeout=420, server=server)
        if args.appearance_swap:
            drain_deferred_model(jobs, log, scoreboard=True)
        if args.academy_models:
            for peer in (log, *clients):
                data = peer.read_text(errors="replace")
                for slot, (request, model, voice) in enumerate(models[:args.clients]):
                    choices = re.findall(rf"JKX_PLAYER_BODY slot={slot} model=(\S+) voice=(\S+) joints=(\d+)", data)
                    skin = "default"
                    if args.academy_teams:
                        skin = ("red", "blue")[slot % 2]
                    elif args.academy_skins and slot < 2:
                        skin = ("blue", "red")[slot]
                    elif args.academy_appearances and not args.academy_fallback:
                        skin = request.split("/")[1]
                    body = f"mp3bot_{model}_{skin}_model"
                    if args.academy_appearances and model.startswith("jedi_"):
                        body = f"{model}_model"
                        expected_skin = f"jk3/{request.replace('|', '_')}"
                        if args.academy_fallback:
                            expected_skin = f"jk3/{model}/model_default_model_default_model_default"
                        tint = ("16 24 160" if slot == 0 else "255 255 255")
                        if args.academy_teams:
                            tint = ("255 0 0", "0 0 255")[slot % 2]
                        parts = re.findall(rf"JKX_PLAYER_PARTS slot={slot} skin=(\S+) tint=(\d+ \d+ \d+)", data)
                        if not parts or parts[-1] != (expected_skin, tint):
                            raise RuntimeError(f"Academy parts on {peer} slot {slot}: {parts}, wanted {expected_skin} {tint}")
                    expected = (body, f"jk3mp/voice/{voice}/death", "54")
                    if not choices or choices[-1] != expected:
                        raise RuntimeError(f"Academy body on {peer} slot {slot}: {choices}, wanted {expected}")
                    if args.appearance_swap and slot == 1:
                        check_body_swap(data, peer, body, "BOTH_RUN_DUAL" if paired_swap else
                                        "BOTH_RUN_STAFF" if args.academy_hilts or args.academy_dual_jump else "BOTH_RUN2")
                        if paired_swap:
                            pair = "primary=single_2 secondary=single_3 masks=1/1 colors=green/purple"
                            hilts = re.findall(r"JKX_HILTS slot=1 ([^\r\n]+)", data)
                            # Before userinfo arrives the spectator shell has Kyle's default hilt.
                            shell = "primary=kyle secondary=none masks=1/0 colors=blue/blue"
                            if (hilts not in ([pair], [shell, pair]) or
                                    data.index("JKX_HILTS slot=1 " + pair) > data.index("JKX_PLAYER_SWAP slot=1 ")):
                                raise RuntimeError(f"Lost admitted hilts across Academy body swap on {peer}: {hilts}")
                print("Academy bodies and voices", peer, args.clients)
        # Dedicated servers have no views. A remote arena builds one lookup per map,
        # even if it is still waiting for the first replicated lights.
        if "idRenderWorld::GenerateAllInteractions," in log.read_text(errors="replace"):
            raise RuntimeError("Dedicated server generated view interactions")
        for path in clients:
            text = path.read_text(errors="replace")
            tables = re.findall(r"interactionTable size: (\d+) bytes", text)
            if len(tables) != 1 or int(tables[0]) <= 0 or "dropping the table" in text:
                raise RuntimeError(f"Invalid arena interaction table on {path}: {tables}")
        if ctf:
            return academy_ctf_starts(jobs, clients, log, arena_name, args.ctf_hud)
        if args.power_targets:
            return academy_power_targets(jobs, clients, log)
        if args.power_regen:
            return academy_power_regen(jobs, clients, log)
        if args.power_drop is not None:
            return academy_power_drop(jobs, clients, log, args.power_drop)
        if args.power_timeout or args.power_partial:
            return academy_power_timeout(jobs, clients, log, args.power_partial)
        if args.power_roles:
            return academy_power_roles(jobs, clients, log)
        if args.power_rounds:
            return academy_power_rounds(jobs, clients, log)
        if args.power_duel:
            return academy_power_duel(jobs, clients, log, arena_name)
        if args.duel_series:
            return academy_duel_series(jobs, clients, log)
        if args.duel_drop is not None:
            return academy_duel_drop(jobs, clients, log, args.duel_drop)
        if rotation:
            for slot, path in enumerate(clients):
                concede = 'forfeit\n' if not args.duel_draw and slot == loser else ''
                delay = 54000 if args.duel_draw else 13500
                (path.parent.parent / "duel_action.cfg").write_text(
                    'set duelPump ""\nopenq4_reportMPState\nwaitMsec 1500\n' + concede +
                    f'waitMsec {delay}\nopenq4_reportMPState\necho DUEL_ROTATED\n')
            for job, path in zip(jobs[1:], clients, strict=True):
                wait(job, path, "DUEL_ROTATED", timeout=110, server=server)
        authority = log.read_text(errors="replace")
        if args.academy_spawn == "ffa2":
            check_ffa_starts(authority, args.clients)
            check_arena_vitals(authority, args.clients)
        if rotation:
            # Each client can omit players outside its PVS. Read its own competitive seat.
            for slot, path in enumerate(clients):
                reports = path.read_text(errors="replace").split("MP_STATE time=")
                for report, expected in zip(reports[-2:], ({0, 1}, {winner, 2}), strict=True):
                    watching = int(slot not in expected)
                    if " phase=3 " not in report.splitlines()[0] or not re.search(
                            rf"MP_LOCAL client={slot} entity={slot} .*?spectating={watching} ", report):
                        raise RuntimeError(f"Slot {slot} expected live seats {expected}, got {report[:600]}")
                    finished = 2 in expected
                    record = f"JKX_DUEL_RECORD slot={slot} wins={int(finished and slot == winner)} losses={int(finished and slot == loser)}"
                    if record not in report:
                        raise RuntimeError(f"Missing {record} in {report[:550]}")
            challenger = clients[2].read_text(errors="replace").split("MP_STATE time=")[-1]
            if not re.search(r"MP_LOADOUT slot=2 weapons=0x1000 current=12 ammo=0 ", challenger):
                raise RuntimeError("Missing melee-only challenger loadout")
            before, marker, after = authority.partition("JKX_DUEL_RESULT ")
            forfeit = -1 if args.duel_draw else loser
            result = f"winner={winner} loser={loser} wins=1 losses=1 vitality=100/100 forfeit={forfeit}"
            if not marker or not after.startswith(result) or marker in after or "JKX_DUEL_START slot=2 " in before:
                raise RuntimeError(f"Expected a single {result}, got {after[:160]}")
            starts = re.findall(r"JKX_DUEL_START slot=(\d+) source=(\d+)", after)
            if {slot for slot, _ in starts} != {str(winner), "2"}:
                raise RuntimeError(f"Unexpected respawn {starts}")
            print("Duel result", result, starts)
            return
        if duel:
            arena_text = (RUNTIME / f"jkx/maps/{arena_name}.map").read_text()
            expected = set(re.findall(r'"classname" "info_player_duel"\n"name" "q3_start_(\d+)"', arena_text))
            starts = re.findall(r"JKX_DUEL_START slot=(\d+) source=(-?\d+) candidates=(\d+)", authority)
            selected = {slot: source for slot, source, _ in starts}
            if set(selected) != {"0", "1"} or set(selected.values()) != expected:
                raise RuntimeError(f"Expected both authored starts {expected}, got {starts}")
            vitals = re.findall(r"JKX_DUEL_LOADOUT slot=(\d+) life=\d+ health=(\d+) max=(\d+) armor=(\d+)", authority)
            if set(vitals) != {(slot, "100", "100", "0") for slot in selected}:
                raise RuntimeError(f"Incorrect duel spawn health or armor: {vitals}")
            print("Duel starts", starts, "health, maximum and armor", vitals)
        if args.team_power:
            heal = int(args.team_power == "heal")
            events = re.findall(rf"JKX_TEAM_POWER slot=1 target=0 heal={heal} time=(\d+) energy=(\d+) before=(\d+) after=(\d+) count=1", authority)
            if len(events) != 1:
                raise RuntimeError(f"Expected one team cast, got {events}")
            time_ms, remaining, before, after = map(int, events[0])
            if remaining != 50 or before >= after or after != min(100, before + 50):
                raise RuntimeError(events)
            styles = re.findall(r"JKX_FFA_START slot=1 life=\d+ weapons=5 ammo=100 style=(\d+)", authority)
            if styles[-2:] != ["1", "2"]:
                raise RuntimeError(f"Expected fresh fast stance then retained medium stance, got {styles}")
            key = "hp" if heal else "energy"
            recipient = clients[0].read_text(errors="replace")
            samples = re.findall(rf"JKX_MOVE client=0 .*?frame=(\d+) replay=0 .*?{key}=(\d+)", recipient)
            if not any(time_ms <= int(frame) * 16 <= time_ms + 1400 and int(value) == after
                       for frame, value in samples):
                raise RuntimeError(f"No replicated {key}={after} after {time_ms}")
            print(args.team_power, events)
            return
        for slot, path in enumerate(clients):
            _, side, powers, weapons = allocations[slot]
            expected = f"slot={slot} side={side} powers={powers}"
            if args.academy_teams and f"JKX_LOADOUT {expected} team={slot % 2}" not in authority:
                raise RuntimeError(f"Incorrect Academy team assignment for {expected}")
            if f"JKX_LOADOUT {expected}" not in authority or f"JKX_LOADOUT_ACK {expected}" not in path.read_text(errors="replace"):
                raise RuntimeError(f"Allocation mismatch for {expected} in {path} or {log}")
            if duel or args.academy_restrictions == "saber":
                weapons = 4
            if not re.search(rf"JKX_FFA_START slot={slot} life=\d+ weapons={weapons} ammo=100\b", authority):
                raise RuntimeError(f"Incorrect Academy loadout for {slot} in {log}")
            sizes = [(int(used), int(limit)) for used, limit in re.findall(
                rf"JKX_SNAPSHOT slot={slot} bits=(\d+) capacity=(\d+)", authority)]
            if not sizes or any(used <= 0 or used > limit for used, limit in sizes):
                raise RuntimeError(f"Missing or oversized snapshot for slot {slot}")
            print(f"Slot {slot} largest baseline {max(sizes)}")
            local = path.read_text(errors="replace")
            if args.saber_menu:
                check_saber_menu(authority, local, path.parent.parent)
            if args.academy_melee:
                check_academy_punches(slot, authority, local)
            if args.academy_dual_jump:
                check_academy_dual_jump(authority, local)
            if args.academy_hilts:
                profile = ("single_2 secondary=single_3 masks=1/1 colors=green/purple",
                           "dual_1 secondary=none masks=3/0 colors=yellow/orange",
                           "kyle secondary=none masks=1/0 colors=blue/purple",
                           "single_9 secondary=none masks=1/0 colors=red/green")[slot]
                line = f"JKX_HILTS slot={slot} primary={profile}"
                if line not in authority or any(line not in peer.read_text(errors="replace") for peer in clients):
                    raise RuntimeError(f"Missing replicated loadout {line}")
                if slot < 2:
                    expected = (["1", "6"], ["2", "7"])[slot]
                    for trace in (authority, local):
                        toggles = re.findall(rf"JKX_STYLE slot={slot} time=\d+ style=(\d+) queue=0", trace)
                        if toggles != expected:
                            raise RuntimeError(f"Blade toggle styles {toggles} vs {expected}")
                    for trace in [authority, local] + ([clients[0].read_text(errors="replace")] if slot else []):
                        disabled = f"JKX_BLADE slot={slot} active=0 masks=1/0"
                        enabled = f"JKX_BLADE slot={slot} active=1 masks=" + ("1/1", "3/0")[slot]
                        if disabled not in trace or enabled not in trace.split(disabled, 1)[1]:
                            raise RuntimeError(f"Missing blade mask cycle for slot {slot}")
                    extra = ("SABER_EXTRA slot=2 blade=1", "SABER_EXTRA slot=1 blade=2")[slot]
                    if extra not in local or extra not in authority:
                        raise RuntimeError(f"Missing blade {extra}")
            if args.academy_combat:
                if weapons & (1 << 2):
                    cut = rf"JKX_CUT slot={slot} frame=\d+ move=(\d+) start=(\d+) end=(\d+) phase=(\d+) style=(\d+) clip=(\w+)"
                    phases = list(dict.fromkeys(re.findall(cut, authority)))
                    predicted = list(dict.fromkeys(re.findall(cut, local)))
                    if phases != predicted or [row[3] for row in phases] != ["1", "2", "4"]:
                        raise RuntimeError(f"Saber sequence mismatch {phases} vs {predicted}")
                    if phases[1][0] != "10" or not phases[1][5].endswith("_T__B_"):
                        raise RuntimeError(f"Academy idle input must open overhead: {phases}")
                    style = (6, 7, 1, 1)[slot] if args.academy_hilts else 1
                    if any(int(row[4]) != style or not row[5].startswith(f"BOTH_{prefix}{style}_")
                           for prefix, row in zip("SAR", phases)):
                        raise RuntimeError(f"Saber pose mismatch for style {style} in {phases}")
                    if args.academy_hilts and slot == 1:
                        observer = clients[0].read_text(errors="replace")
                        move, _, end, _, style, clip = phases[1]
                        if f"JKX_REMOTE slot=1 move={move} end={end} style={style} clip={clip}" not in observer:
                            raise RuntimeError("Staff strike was not replicated to observer")
                    print(f"Slot {slot} saber windup, strike and recovery {phases}")
                pattern = rf"JKX_SHOT slot={slot} frame=(\d+) weapon=0 alt=(\d) cost=0 remaining=100 projectiles=1"
                shots = re.findall(pattern, authority)
                # A player without saber offense already has the pistol out for the first attack.
                expected_fire = ["0", "0", "1"] if weapons & (1 << 2) else ["0", "0", "0", "1"]
                if [alt for _, alt in shots] != expected_fire or shots != re.findall(pattern, local):
                    raise RuntimeError(f"Academy pistol prediction mismatch {shots} vs {re.findall(pattern, local)}")
                if int(shots[-2][0]) - int(shots[-3][0]) != 50:
                    raise RuntimeError(f"Expected an 800 ms pistol interval at 16 ms ticks, got {shots}")
                check_bolt_graphics(log, path, slot)
                print(f"Slot {slot} pistol primary and charged frames {shots}")
            if not duel:
                check_pickup_joints(local, saber_only=args.academy_restrictions == "saber")
            if args.academy_spawn == "ffa2":
                expected_items = {"weapon_blaster", "weapon_bowcaster", "weapon_repeater", "weapon_flechette",
                                  "weapon_disruptor", "weapon_demp2", "weapon_rocket_launcher",
                                  "ammo_tripmine", "ammo_thermal", "ammo_rockets"}
                sampled = set(re.findall(r"JKX_ITEM_POSE id=\d+ item=(\w+)", local))
                if args.academy_restrictions:
                    disabled = ({"weapon_disruptor", "weapon_rocket_launcher"}
                                if args.academy_restrictions == "selective" else
                                {item for item in sampled | expected_items if item.startswith(("weapon_", "ammo_"))})
                    if sampled & disabled:
                        raise RuntimeError(f"Disabled pickups rendered: {sampled & disabled}")
                    expected_items -= disabled
                    expected_items.update(("item_medpak_instant", "item_shield_sm_instant", "item_shield_lrg_instant"))
                    if args.academy_restrictions == "selective":
                        expected_items.update(("ammo_blaster", "ammo_powercell", "ammo_metallic_bolts"))
                if expected_items - sampled:
                    raise RuntimeError(f"Missing FFA2 pose samples {expected_items - sampled}")
                print(f"FFA2 rendered pickup types {len(sampled)}")
            missing = re.search(r"Couldn't load (?:cube )?image: (?:lights|textures)/jk3/[^\r\n]+", local)
            if missing:
                raise RuntimeError(f"{path}: {missing[0]}")
            positions = []
            jumps = []
            for data in (authority, local):
                if not re.search(rf"JKX_GAIT slot={slot} .*forward=127 ", data):
                    raise RuntimeError(f"Missing forward input for slot {slot} in {path} or {log}")
                airborne = re.findall(rf"JKX_MOVE client={slot} life=\d+ frame=(\d+) replay=0 .*?z=([-\d.]+) jump=1 ", data)
                if not airborne:
                    trace = log if data is authority else path
                    pressed = re.findall(rf"JKX_MOVE client={slot} life=\d+ frame=(\d+) replay=0 up=[1-9]", local)
                    late = re.findall(rf"client {slot}: frames (\d+)-(\d+) .*ran on a repeated command", authority)
                    raise RuntimeError(f"No jump for slot {slot} in {trace}, local input {pressed}, recent repeated frames {late[-8:]}")
                jumps.append((airborne[0][0], max(float(z) for _, z in airborne)))
                samples = re.findall(rf"JKX_MOVE client={slot} life=\d+ frame=\d+ replay=0 .*? x=([-\d.]+) y=([-\d.]+)", data)
                if len(set(samples)) < 2:
                    raise RuntimeError(f"No movement for slot {slot} in {path} or {log}")
                positions.append(samples[-1])
            print(f"Slot {slot} jump frames and apex heights {jumps}")
            if jumps[0] != jumps[1]:
                raise RuntimeError(f"Jump disagreement for {slot}")
            if positions[0] != positions[1]:
                raise RuntimeError(f"Settled coordinates differ for {slot}: {positions}")
        if any(job.poll() is not None for job in jobs):
            raise RuntimeError("Loopback process exited before all clients joined")
        print(f"{arena_name} passed spawn and movement for {args.clients} clients")
    finally:
        for job in reversed(jobs):
            if job.poll() is None:
                job.terminate()
                job.wait(timeout=10)


def report_scope_timing(server, owner):
    """Match local Disruptor inputs to Q4's actual repeated commands, excluding speculative copies."""
    pattern = r"JKX_TRIGGER slot=0 frame=(\d+) weapon=3 "
    sent = {int(frame) for frame in re.findall(pattern, owner)}
    received = {int(frame) for frame in re.findall(pattern, server)}
    repeats = [(int(start), int(end)) for start, end in re.findall(
        r"client 0: frames (\d+)-(\d+) .* ran on a repeated command", server)]
    overlap = [(start, end) for start, end in repeats if any(start <= frame <= end for frame in sent)]
    print("Scope first local/server input", min(sent, default=None), min(received, default=None),
          "overlapping repeated command ranges", overlap)


def reconnect_bodies(academy):
    """Use distinct body and voice profiles for consecutive owners of slot 2."""
    if academy:
        return (("alora/default", "mp3bot_alora_default_model", "jk3mp/voice/Alora/death", "54"),
                ("tavion_new/default", "mp3bot_tavion_new_default_model", "jk3mp/voice/Tavion/death", "54"))
    return (("Tavion/default", "mpbot_tavion_default_model", "jk2mp/voice/Tavion/death", "73"),
            ("Morgan/default_mp", "mpbot_morgan_default_mp_model", "jk2mp/voice/Morgan/death", "73"))


def check_reconnect_body(peer, data, expected):
    bodies = re.findall(r"JKX_PLAYER_BODY slot=2 model=(\S+) voice=(\S+) joints=(\d+)", data)
    if not bodies or bodies[-1] != expected[1:]:
        raise RuntimeError(f"Reconnect media on {peer}: {bodies}, expected {expected}")
    print(peer.parents[2].name, "slot 2", *bodies[-1])


def check_pause_feedback(arena, jobs, log, path, gate):
    """Damage the host before, immediately after, and well after a match pause."""
    host, peer = jobs
    # ConfigureTimeouts gives an admin time-in a five-second countdown.
    # Do all three hits in one host command buffer to avoid polling delays.
    hit = "damage player1 25 damage_force_lightning"
    report = "openq4_reportMPState"
    # FFA starts at up to 125 health. Let the one-second excess-health
    # pulses finish before asserting that a paused pain event preserved HP.
    commands = [
        "waitMsec 27000", "echo G3_BEFORE", report, hit, "waitMsec 120", report,
        "pause", "waitMsec 1800", report, "timein", "waitMsec 5400",
        "echo G3_RESUME", report, hit, "waitMsec 150", report, "waitMsec 900",
        "echo G3_RECOVER", hit, "waitMsec 300", report, "echo G3_END",
    ]
    gate.with_suffix(".tmp").write_text("\n".join(commands) + "\n")
    gate.with_suffix(".tmp").replace(gate)
    wait(host, log, "G3_END", server=peer, timeout=80)
    text = log.read_text(errors="replace").split("G3_BEFORE", 1)[1].split("G3_END", 1)[0]
    states = re.findall(r"MP_STATE time=(\d+) .*? phase=(\d+) .*? pause=(\d+)", text)
    if any(s[1] != "3" for s in states) or [s[2] for s in states] != ["0", "0", "2", "0", "0", "0"]:
        raise AssertionError(("pause transitions", states))
    before, rest = text.split("G3_RESUME")
    resumed, recovered = rest.split("G3_RECOVER")
    for section, expected in ((before, 1), (resumed, 0), (recovered, 1)):
        if section.count("JKX_PAIN_SENT slot=0 ") != expected:
            raise AssertionError(("wrong number of reactions", expected, states))
    hp = [int(x) for x in re.findall(r"MP_PLAYER slot=0 .*? health=(\d+)", text)]
    armor = re.findall(r"MP_LOADOUT slot=0 .*? armor=(\d+)", text)
    if armor != ["25", "0", "0", "0", "0", "0"]:
        raise AssertionError(("first hit must deplete shields", armor))
    if len(hp) != 6 or not (hp[1] == hp[2] == hp[3] and hp[3] > hp[4] > hp[5] > 0):
        raise AssertionError(("missing damage or health drift", hp))
    wait(peer, path, re.compile(r"JKX_PAIN slot=0 .*?JKX_PAIN slot=0 ", re.S), server=host, timeout=10)
    observer = path.read_text(errors="replace")
    for data in (log.read_text(errors="replace"), observer):
        if "Renderer API: vulkan" not in data or "Vulkan: created swapchain 1280x720" not in data:
            raise AssertionError("Expected Vulkan 720p")
    sent = re.findall(r"JKX_PAIN_SENT slot=0 life=(\d+) time=\d+ health=(\d+) direction=(\d+)", text)
    heard = re.findall(r"JKX_PAIN slot=0 life=(\d+) time=\d+ health=(\d+) band=\d+ direction=(\d+)", observer)
    if len(sent) != 2 or heard != sent:
        raise AssertionError(("remote reaction mismatch", sent, heard))
    print(arena, "pause and pain recovery", states, hp)


def check_team_review(arena, jobs, log, path, gate):
    gate.with_suffix(".tmp").write_text(
        "waitMsec 13000\nforceteam 0 red\nforceteam 1 blue\nwaitMsec 6500\nopenq4_reportMPState\n"
        "spawn world_target name end_score source_classname target_score count 5\ntrigger end_score\n"
        "waitMsec 9500\nopenq4_reportMPState\necho REVIEW_DONE\n")
    gate.with_suffix(".tmp").replace(gate)
    wait(jobs[0], log, "REVIEW_DONE", timeout=110, server=jobs[1])
    final = log.read_text(errors="replace").split("spawned entity 'end_score'")[-1]
    if "phase=5 " not in final or "marine=5 strogg=0" not in final or final.count("spectating=1 wantSpectate=0") != 2:
        raise AssertionError("Expected two forced review cameras and a 5:0 result")
    for index, file in enumerate((log, path)):
        data = file.read_text(errors="replace")
        if f"JKX_MP_BOARD rows=2 local={index} review=1" not in data:
            raise AssertionError(("missing Classic review", index))
        scores = re.findall(r"JKX_SCORE_ROW stats=1 (\d+) (\d+)", data)
        if scores[-2:] != [("0", "5"), ("1", "0")]:
            raise AssertionError(("review standings", scores[-2:]))
        rows = re.findall(r"JKX_SCORE_MEMBERSHIP slot=(\d+) team=(-?\d+) spectator=(\d)", data)
        if rows[-2:] != [("0", "0", "0"), ("1", "1", "0")]:
            raise AssertionError(("review membership", rows[-4:]))
    print(arena, "both clients retained review teams", rows[-2:])


def check_team_notices(arena, jobs, log, path, gate):
    commands = ["waitMsec 11000", "forceteam 0 red", "forceteam 1 blue"]
    for phase, change in enumerate(("", "forceteam 1 spectator", "forceteam 1 red")):
        if change:
            commands.append(change)
        commands += ["waitMsec 2500", "openq4_reportMPState"]
        for audience in (1, 2, 4, 0):
            token = f"R4_{phase}_{audience}"
            commands += [f"spawn world_target name {token} source_classname target_print "
                         f"source_spawnflags {audience} message {token}", f"trigger {token}", "waitMsec 400"]
    commands += ["waitMsec 1500", "echo R4_DONE"]
    gate.with_suffix(".tmp").write_text("\n".join(commands) + "\n")
    gate.with_suffix(".tmp").replace(gate)
    wait(jobs[0], log, "R4_DONE", timeout=90, server=jobs[1])
    teams = re.findall(r"MP_PLAYER slot=1 .*?team=(\d+) .*?spectating=(\d) wantSpectate=(\d)",
                       log.read_text(errors="replace"))
    if teams[-3:] != [("1", "0", "0"), ("1", "1", "1"), ("0", "0", "0")]:
        raise AssertionError(("team changes", teams[-3:]))
    for index, file in enumerate((log, path)):
        text = file.read_text(errors="replace")
        observed = re.findall(rf"JKX_CENTER_PRINT slot={index} .*?notice=R4_(\d)_(\d)", text)
        expected = [(str(i), str(flag)) for i, flags in enumerate(
            ((2, 0), (0,), (1, 0)) if index else ((1, 4, 0),) * 3) for flag in flags]
        if observed != expected:
            raise AssertionError((index, observed, expected))
        print(arena, index, "team, private and public prints", observed)


def listen_defer(args):
    """Observe a deferred body swap or damage reactions on a two-player listen server."""
    academy = (args.listen_defer or args.pause_feedback or args.team_notices or args.team_review) == "jk3"
    arena = "jk3/ffa2" if academy else "jk2/ffa_raven"
    bot = "Kyle Katarn" if academy else "Kyle"
    observer, target = reconnect_bodies(academy)
    settings = dict(net_clientServerTimeout=240, net_serverClientTimeout=240, com_showFPS=1,
                    com_showLightCount=1, ui_spectate="Play", ui_ready="Ready", cg_deferPlayers=1,
                    saber1="Kyle", saber2="none", forcepowers="7-1-032330000000001333")
    # Keep both rendered clients on the secondary display. Only the host executes gates.
    game = OUT / "client1/jkx"
    game.mkdir(exist_ok=True, parents=True)
    change = game / "listen_change.cfg"
    release = game / "listen_release.cfg"
    setup = game / "listen_setup.cfg"
    jobs = []
    try:
        for gate in (change, release):
            gate.write_text(f"waitMsec 250\nexec {gate.name}\n")
        # Keep the listen host under Q4's 64 startup command limit.
        # A previous Team DM session can leave team damage enabled. Native
        # match rules reject that combination for a non-team listen host.
        rules = dict(si_pure=0, si_maxPlayers=4, si_countDown=4, si_warmup=0, si_timeLimit=0, si_teamDamage=0,
                     g_mapRotation=0, g_mapQueue=0, g_mapPick=0, bot_enable=1, bot_pause=1, bot_minPlayers=0)
        if args.pause_feedback:
            rules.update(si_minPlayers=2, si_useReady=0, g_doWarmup=0, developer=1, g_debugDamage=1,
                         g_spawnInvulnerability=0, bot_enable=0, bot_pause=0)
        if args.team_notices or args.team_review:
            settings.update(si_gameType="Team DM", ui_team="Marine")
            rules.update(si_minPlayers=3, si_warmup=1, developer=1, bot_enable=0)
        if args.team_review:
            rules.update(si_minPlayers=2, si_warmup=0, si_useReady=0, g_doWarmup=0, si_fragLimit=5,
                         g_gameReviewPause=30, cg_hudStyle="classic")
        setup.write_text("".join(f"set {key} {value}\n" for key, value in rules.items())
                         + f"spawnServer {arena}\nexec {change.name}\n")
        host, log = launch(args, "client1", dict(settings, net_port=28990, net_serverDedicated=0,
                           model="kyle", ui_name="host"), ["+exec", setup.name])
        jobs.append(host)
        wait(host, log, "Server spawned on port 28990", timeout=420)
        if args.team_notices or args.team_review:
            settings["ui_team"] = "Strogg"
        peer, path = launch(args, "client2", dict(settings, net_port=28991, ui_name="observer",
                            model=observer[0], win_xpos=args.x + 440, win_ypos=210),
                            ["+connect", "127.0.0.1:28990"])
        jobs.append(peer)
        if args.team_notices or args.team_review:
            wait(host, log, "client 1 (observer^0) has identity", timeout=420, server=peer)
            if args.team_review:
                return check_team_review(arena, jobs, log, path, change)
            return check_team_notices(arena, jobs, log, path, change)
        wait(host, log, "JKX_FFA_START slot=1 ", timeout=420, server=peer)
        wait(peer, path, re.compile(r"JKX_PLAYER_BODY slot=0 model=\S*kyle\S*"), timeout=420, server=host)
        if args.pause_feedback:
            return check_pause_feedback(arena, jobs, log, path, change)
        change.with_suffix(".tmp").write_text(
            f"waitMsec 2500\nopenq4_reportMPState\nset model {target[0]}\nexec {release.name}\n")
        change.with_suffix(".tmp").replace(change)
        wait(host, log, re.compile(r"MP_LOCAL client=0 entity=0 .*spectating=0 "), server=peer)
        wait(peer, path, "JKX_MODEL_DEFER slot=0 ", server=host)
        body = f"JKX_PLAYER_BODY slot=0 model={target[1]} voice={target[2]} joints={target[3]}"
        wait(host, log, body, server=peer)
        before = path.read_text(errors="replace")
        if "JKX_MODEL_LOAD slot=0" in before or body in before:
            raise RuntimeError("The observing peer loaded the requested body before addbot")
        release.with_suffix(".tmp").write_text(f'addbot "{bot}" 3 exact\n')
        release.with_suffix(".tmp").replace(release)
        wait(host, log, f"addbot: '{bot}' joined as client 2 ", server=peer)
        wait(peer, path, body, server=host)
        data = path.read_text(errors="replace")
        segment = data.split("JKX_MODEL_DEFER slot=0 ", 1)[1]
        swap = re.search(rf"JKX_PLAYER_SWAP slot=0 model={re.escape(target[1])} restored=([1-9]\d*) bound=1 "
                         r"legs=\S+ before=(-?\d+) after=\2\b", segment)
        if (segment.count("JKX_MODEL_LOAD slot=0\n") != 1 or not swap
                or not segment.index("JKX_MODEL_LOAD slot=0\n") < swap.start() < segment.index(body)
                or "JKX_MODEL_DEFER" in log.read_text(errors="replace")):
            raise RuntimeError(f"Incorrect listen-host deferred appearance handoff on {arena}")
        print(arena, bot, "drained deferred host body", target[1], "retained pose", swap.groups())
    finally:
        for job in reversed(jobs):
            if job.poll() is None:
                job.terminate()
                job.wait(timeout=10)
        for gate in (change, release, setup):
            gate.unlink(missing_ok=True)
            gate.with_suffix(".tmp").unlink(missing_ok=True)


def style_travel(args):
    """Retain two human seats through a full nextMap reinitialization of the same server."""
    academy = args.style_travel == "jk3"
    source, destination = (("jk3/pit_mp_contact", "jk3/ffa2") if academy else ("jk2/pit_mp", "jk2/ffa_raven"))
    for arena in (source, destination):
        if not (RUNTIME / f"jkx/maps/{arena}.proc").is_file():
            raise RuntimeError(f"Missing staged arena {arena}")
    bodies = reconnect_bodies(academy)
    # Outcast's prediction arena explicitly starts in medium. Normal Academy starts in fast.
    starts = 1 if academy else 2
    levels = (2, 3) if academy else (3, 2)
    settings = dict(net_clientServerTimeout=240, net_serverClientTimeout=240, com_showFPS=1, com_showLightCount=1)
    jobs = []
    clients = []
    try:
        game = OUT / "server/jkx"
        game.mkdir(parents=True, exist_ok=True)
        gate = game / "travel_gate.cfg"
        gate.write_text("waitMsec 500\nexec travel_gate.cfg\n")
        server, log = launch(args, "server", dict(settings, net_port=28990, net_serverDedicated=1,
                             si_pure=0, si_maxPlayers=4, si_countDown=4, si_warmup=0, si_timeLimit=0,
                             g_mapRotation=0, g_mapQueue=0, g_mapPick=0, bot_minPlayers=0, g_maxForceRank=7),
                             ["+spawnServer", source, "+exec", gate.name])
        jobs.append(server)
        position_server_console(server, args.x)
        wait(server, log, "Server spawned on port 28990", timeout=420)
        for slot, level in enumerate(levels):
            role = f"client{slot+1}"
            game = OUT / role / "jkx"
            game.mkdir(parents=True, exist_ok=True)
            steps = "_impulse59\nwaitMsec 750\n" * (level - starts)
            # AutoExecAfterMapLoad also runs if armed on a live map. Poll the
            # client report and require an active local seat after the map header.
            (game / "depart.cfg").write_text("waitMsec 2500\n" + steps +
                                             "openq4_reportMPState\necho TRAVEL_READY\nexec arrive.cfg\n")
            (game / "arrive.cfg").write_text("waitMsec 1500\nopenq4_reportMPState\nexec arrive.cfg\n")
            proc, path = launch(args, role, dict(settings, net_port=28991+slot, ui_name=role, ui_spectate="Play",
                                model=bodies[slot][0], saber1="Kyle", saber2="none", forcepowers="7-1-032330000000001333",
                                g_autoExecAfterMapLoad="depart.cfg", g_autoExecAfterMapLoadDelayMs=500),
                                ["+connect", "127.0.0.1:28990"])
            jobs.append(proc)
            clients.append(path)
            wait(proc, path, "TRAVEL_READY", timeout=420, server=server)
            if steps:
                wait(server, log, f"JKX_STYLE slot={slot} ", timeout=30)
        gate.with_suffix(".tmp").write_text(f"set si_map {destination}\nnextMap\n")
        gate.with_suffix(".tmp").replace(gate)
        for slot, (proc, path) in enumerate(zip(jobs[1:], clients, strict=True)):
            active = re.compile(rf"^Map: {re.escape(destination)}\s.*?^MP_LOCAL client={slot} entity={slot} "
                                rf"[^\n]*spectating=0 ", re.MULTILINE | re.DOTALL)
            wait(proc, path, active, timeout=420, server=server)
        for slot, level in enumerate(levels):
            for peer in (log, clients[slot]):
                data = peer.read_text(errors="replace")
                maps = re.findall(r"^Map: (\S+)", data, re.MULTILINE)
                if maps != [source, destination]:
                    raise RuntimeError(f"Expected a single {source} -> {destination} on {peer}, got {maps}")
                before, after = data.split(f"Map: {destination}\n")
                for phase in (before, after):
                    media = re.findall(rf"JKX_PLAYER_BODY slot={slot} model=(\S+) voice=(\S+) joints=(\d+)", phase)
                    if not media or media[-1] != bodies[slot][1:]:
                        raise RuntimeError(f"Unexpected actor for seat {slot} on {peer}: {media}")
                    if peer != log and not re.search(rf"MP_LOCAL client={slot} entity={slot} .*?spectating=0 ", phase):
                        raise RuntimeError(f"Lost local seat {slot} on {peer}")
                events = re.findall(rf"JKX_STYLE(?:_SPAWN)? slot={slot} \w+=\d+ style=(\d+) queue=(\d+)", before)
                restored = re.findall(rf"JKX_STYLE_SPAWN slot={slot} life=\d+ style=(\d+) queue=(\d+)", after)
                if not events or events[-1] != (str(level), "0") or not restored or restored[-1] != events[-1]:
                    raise RuntimeError(f"Seat {slot} on {peer} expected {level}: {events} -> {restored}")
                if peer == log and not re.search(rf"JKX_FFA_START slot={slot} life=\d+ .*?style={level}\b", after):
                    raise RuntimeError(f"Missing active FFA style {level} for seat {slot}")
                print(peer.parents[2].name, slot, maps, media[-1], events[-1], restored[-1])
    finally:
        for job in reversed(jobs):
            if job.poll() is None:
                job.terminate()
                job.wait(timeout=10)


def arena_settings(args, jobs):
    """Compare the operator's pending restrictions with the lobby's active dictionary."""
    arena = args.arena_settings
    initial = dict(g_maxForceRank=0, g_forcePowerDisable=0, g_forceBasedTeams=0,
                   g_weaponDisable=0, g_duelWeaponDisable=1)
    pending = dict(g_maxForceRank=3, g_forcePowerDisable=8, g_forceBasedTeams=1,
                   g_weaponDisable=16, g_duelWeaponDisable=32)
    commands = ["waitMsec 2000", "echo G0_START", "serverInfo"]
    commands.extend(f"set {name} {value}" for name, value in pending.items())
    commands.extend(["set d_saberSPStyleDamage 2", "set g_allowNPC 0", "set g_saberRealisticCombat 1",
                     "set g_saberLockRandomNess 5", "set g_mp_gravity 640", "set g_knockback 960",
                     "set g_locationBasedDamage 0", "set g_stepSlideFix 0", "publishSI " + " ".join(pending),
                     "echo G0_PUBLISHED", "serverInfo", "rescanSI", "waitMsec 250",
                     "echo G0_RESCANNED", "serverInfo", "serverMapRestart", "waitMsec 1500",
                     "echo G0_RESTARTED", "serverInfo", "set g_mp_gravity 640", "waitMsec 500", "echo G0_DONE"])
    script = OUT / "server/jkx/test_arena_settings.cfg"
    script.parent.mkdir(parents=True, exist_ok=True)
    with script.open("x", encoding="ascii") as output:
        output.write("\n".join(commands) + "\n")
    try:
        server, path = launch(args, "server", dict(initial, net_port=28990, net_serverDedicated=1,
                              sv_cheats=0, net_allowCheats=0, d_saberSPStyleDamage=1, si_pure=0,
                              g_stepSlideFix=1, bot_minPlayers=0, si_warmup=1, si_minPlayers=3, si_mapCycle=arena),
                              ["+spawnServer", arena, "+exec", script.name])
        jobs.append(server)
        position_server_console(server, args.x)
        wait(server, path, "G0_DONE", timeout=240)
        text = path.read_text(errors="replace")
        for name in ("d_saberSPStyleDamage", "g_allowNPC", "g_saberRealisticCombat", "g_saberLockRandomNess"):
            if f"{name} cannot be changed in multiplayer." not in text:
                raise AssertionError(("Server cheat protection did not reject the override", name))
        for name in ("g_mp_gravity", "g_knockback", "g_locationBasedDamage", "g_stepSlideFix"):
            if f"{name} cannot be changed in multiplayer." in text:
                raise AssertionError(("Host setting unexpectedly protected", name))
        stages = re.split(r"^G0_(?:START|PUBLISHED|RESCANNED|RESTARTED|DONE)\s*$", text, flags=re.M)
        # SlideMove reads the Academy switch from gameLocal.serverInfo. The
        # shared MP dictionary carries it on Outcast too, where it is inert.
        # publishSI targets only the five restrictions, rescanSI picks up
        # the step edit immediately, and only the restrictions await restart.
        for data, expected, step in zip(stages[1:-1], (initial, initial, initial, pending), (1, 1, 0, 0), strict=True):
            for name, value in dict(expected, g_stepSlideFix=step, d_saberSPStyleDamage=1, g_allowNPC=1,
                                    g_saberRealisticCombat=0, g_saberLockRandomNess=2).items():
                if not re.search(rf"^{name} = {value}\s*$", data, re.M | re.I):
                    raise AssertionError((arena, name, value))
        # A late join must receive the host's current physics even when its
        # local worldspawn initialized gravity to the map default.
        probe = OUT / "client1/jkx/test_arena_peer.cfg"
        probe.parent.mkdir(parents=True, exist_ok=True)
        with probe.open("x", encoding="ascii") as output:
            output.write("waitMsec 2500\necho G0_CLIENT\ng_mp_gravity\ng_knockback\necho G0_SYNCED\n")
        try:
            client, log = launch(args, "client1", dict(net_port=28991, ui_spectate="Play",
                                 net_allowCheats=0, sv_cheats=0, r_renderApi="vulkan",
                                 com_showFPS=1, com_showLightCount=1, net_clientServerTimeout=240,
                                 g_autoExecAfterMapLoad=probe.name), ["+connect", "127.0.0.1:28990"])
            jobs.append(client)
            wait(client, log, "G0_SYNCED", timeout=420, server=server)
            data = log.read_text(errors="replace")
            for marker in (f"Map: {arena}\n", "Renderer API: vulkan", "Vulkan: created swapchain 1280x720"):
                if marker not in data:
                    raise AssertionError((arena, marker))
            peer = data.partition("G0_CLIENT")[2]
            for name, value in (("g_mp_gravity", 640), ("g_knockback", 960)):
                if not re.search(rf'"{name}" is:"{value}(?:\.0+)?"', peer):
                    raise AssertionError((arena, name, peer[:300]))
        finally:
            probe.unlink(missing_ok=True)
        print(arena, "protected damage, five latched restrictions and late-join physics passed")
    finally:
        script.unlink(missing_ok=True)


def foundation_retry(data, marker):
    """Require a grounded correction followed by a fresh launch in the same life."""
    events = list(re.finditer(rf"JKX_{marker} slot=0 life=(\d+) frame=(\d+) .*(?:action=jump|jump=1)", data))
    if not events:
        raise AssertionError(("missing jump rejection", marker))
    life, frame = events[-1].groups()
    grounded = False
    for sample in re.finditer(rf"JKX_MOVE client=0 life={life} frame=(\d+) replay=0 up=(-?\d+) z=([-\d.]+) jump=(\d)",
                              data, re.MULTILINE):
        tick, up, z, jumping = sample.groups()
        if int(tick) <= int(frame) or sample.start() < events[-1].end():
            continue
        if jumping == "0" and int(up) == 0:
            grounded = True
            rest = float(z)
        if grounded and jumping == "1" and int(up) > 0 and float(z) > rest:
            return int(tick)
    raise AssertionError(("missing retry after correction", marker, life, frame))


def check_held_input(log, end):
    samples = [(int(tick), int(forward)) for tick, forward in
               re.findall(r"JKX_GAIT slot=1 time=(\d+) forward=(-?\d+)", log) if end-2500 <= int(tick) <= end]
    if not samples or samples[-1][0] - samples[0][0] <= 2000 or any(value != 127 for _, value in samples):
        raise AssertionError(("held input before loss", samples[:2], samples[-2:]))


def check_stale_commands(step, arena, authority):
    """Unchanged commands are fresh. Only transport silence should expire a player."""
    def report(delay, expected):
        state = step("server", f"waitMsec {delay}", "openq4_reportMPState")
        rows = re.findall(r"MP_PLAYER slot=(\d+) .*?spectating=(\d) wantSpectate=(\d) ingame=(\d)", state)
        if rows != [("0", "0", "0", "1"), ("1", expected, expected, "1")]:
            raise AssertionError((delay, expected, rows))
        return int(re.search(r"MP_STATE time=(\d+)", state)[1])

    # A local map-load hook can precede the identity handshake. Request
    # play after both connections are established, before arming the timer.
    # Allow Q4's eight-second spectator-change guard to expire. Toggling
    # Spectate here would itself restart that guard for active clients.
    step("server", "waitMsec 11000")
    for role in ("client1", "client2"):
        step(role, "set ui_spectate Play")
    report(3000, "0")
    step("client2", "set in_movementProbe _forward")
    try:
        step("server", "set g_inactivity 0", "set g_timeouttospec 2")
        running = report(3500, "0")
        step("client2", "set net_forceDrop 100")
        early = report(500, "0")
        late = report(2500, "1")
        if early - running >= 2000 or late - early <= 2000:
            raise AssertionError(("timeout samples", running, early, late))
    finally:
        step("client2", "set net_forceDrop 0", 'set in_movementProbe ""')
        step("server", "reset g_timeouttospec", "reset g_inactivity")
    result = step("client2", "waitMsec 2000", "openq4_reportMPState")
    check_held_input(authority.read_text(errors="replace"), running)
    if not re.search(r"MP_LOCAL client=1 .*spectating=1", result):
        raise AssertionError("Spectator transition was not replicated")
    step("client2", "set ui_spectate Play")
    restored = report(3000, "0")
    print(arena, "held command, loss, timeout and active return", running, early, late, restored)


def foundation_settings(args, jobs, settings, evidence):
    """Run the two live Team DM clients through map-start rules and rotation."""
    from mp_map_rotation_smoke import Role
    from mp_round_remote_smoke import write_script

    arena = args.foundations
    outcast = arena.startswith("jk2/")
    arenas = (arena,) if outcast else (arena, "jk3/ctf1")
    for token in arenas:
        title, stem = token.split("/")
        decl = (RUNTIME / f"jkx/def/{title}_{stem}.def").read_text(errors="replace")
        if (f"mapDef {token} " not in decl or f'"title" "{title}"' not in decl
                or not re.search(r'"arenaOrder"\s+"\d+"', decl) or '"Team DM" "1"' not in decl
                or not all((RUNTIME / f"jkx/maps/{token}.{ext}").is_file() for ext in ("map", "proc"))):
            raise RuntimeError(f"Restage the compiled Team DM arena and rotation metadata for {token}")

    evidence.mkdir(parents=True, exist_ok=True)
    roles = {}
    processes = {}
    for name in ("server", "client1", "client2"):
        game = OUT / name / "jkx"
        game.mkdir(parents=True, exist_ok=True)
        role = Role("g0_" + name, game)
        role.log = game / "logs/prediction.log"
        write_script(game / "g0_start.cfg", role.start_lines())
        roles[name] = role
    # Keep the implicit rotation so Raven's arena selection runs. Explicitly
    # exclude every other map, even if a regression uses native rotation.
    # Only arena selection ignores the deliberately unmet population bounds.
    server = roles["server"]
    write_script(server.game / "g0_maps.txt", ["defaults { rotation 0 }"] +
                 [f"map {token} {{ rotation 1 players 8 16 }}" for token in arenas])
    settings = dict(settings, si_gameType="Team DM", g_autoExecAfterMapLoad="g0_start.cfg",
                    g_autoExecAfterMapLoadDelayMs=500, sys_lang="english")

    def start(name, opts, commands):
        proc, path = launch(args, name, dict(settings, **opts), commands)
        jobs.append(proc)
        processes[name] = proc
        if name == "server":
            position_server_console(proc, args.x)
        wait(proc, path, f"ROT_G0_{name.upper()}_MAP_LOADED", timeout=420, server=processes["server"])

    def step(name, *commands):
        role = roles[name]
        begin, end = role.inject(list(commands))
        # Echo_f appends one space after its final argument.
        wait(processes[name], role.log, "\n" + end + " \n", timeout=420, server=processes["server"])
        return role.log.read_text(errors="replace").partition("\n" + begin + " \n")[2].partition("\n" + end)[0]

    def joined(phase):
        for name in roles:
            until = time.monotonic() + 120
            while True:
                report = step(name, "openq4_reportMPState")
                state = re.search(r"MP_STATE time=(\d+) gametype=3 phase=(\d+) session_phase=(\d+)", report)
                if name == "server":
                    players = re.findall(r"MP_PLAYER slot=[01] bot=0 team=(\d) .*spectating=0 wantSpectate=0 ingame=1",
                                         report)
                    active = sorted(players) == ["0", "1"] and state and int(state[3]) == phase
                else:
                    active = re.search(r"MP_LOCAL client=[01] .*spectating=0", report)
                if active and state and int(state[2]) == phase:
                    break
                if time.monotonic() > until:
                    raise AssertionError((name, "expected two active teams in phase", phase, report[:900]))
                time.sleep(0.5)

    def forecast(current, destination):
        text = step("server", "mapdb rotation")
        listing = re.search(r"rotation \(every map\), 2 players, Team DM:\n(.*?)\nnext: ([^\n]+)", text, re.S)
        expected = "the same map" if current == destination else destination
        if not listing or listing[2] != f"{expected} (rotation)":
            raise AssertionError(("unexpected rotation", text))
        entries = listing[1].splitlines()
        if (len(entries) != len(arenas) or not any(line.startswith("> " + current + " ") for line in entries)
                or {line[2:].split()[0] for line in entries} != set(arenas)
                or not all(line.endswith("outside its player bounds") for line in entries)):
            raise AssertionError(("unsafe rotation", entries))

    def notice(key, value, count):
        token = f"Server: {key} = {value}"
        for name, role in roles.items():
            pattern = re.compile(r"[\s\S]*?".join([re.escape(token) + r"\n"] * count))
            wait(processes[name], role.log, pattern, timeout=30, server=processes["server"])
            lines = role.log.read_text(errors="replace").splitlines()
            if sum(line.endswith(token) for line in lines) != count:
                raise AssertionError((name, token, count))

    try:
        if args.stale_commands:
            settings["si_gameType"] = "DM"
            start("server", dict(net_port=28990, net_serverDedicated=1, si_pure=0, si_maxPlayers=4,
                                 si_spectators=1, si_warmup=1, si_minPlayers=3, bot_minPlayers=0,
                                 g_mapRotation=0, g_mapQueue=0, g_mapPick=0, si_mapCycle=arena),
                  ["+spawnServer", arena])
            for i in (1, 2):
                start(f"client{i}", dict(net_port=28990+i, ui_name=f"client{i}", ui_spectate="Play",
                                         ui_ready="Not Ready", net_forceDrop=0, win_xpos=args.x + 450 * (i-1),
                                         win_ypos=60 + 180 * (i-1)), ["+connect", "127.0.0.1:28990"])
                wait(processes["server"], server.log, f"client {i-1} (client{i}^0) has identity",
                     timeout=120, server=processes[f"client{i}"])
            return check_stale_commands(step, arena, server.log)
        start("server", dict(net_port=28990, net_serverDedicated=1, si_pure=0, si_maxPlayers=4,
                             si_timeLimit=0, si_warmup=0, si_mapCycle="", g_mapCycleFile="",
                             g_mapDatabase="g0_maps.txt", g_mapRotation=1, g_mapQueue=0, g_mapPick=0,
                             bot_enable=1, bot_minPlayers=0, g_autoMapCycle=1, g_doWarmup=1, g_warmup=300,
                             g_redteam="Empire", g_blueteam="Rebellion"),
              ["+spawnServer", arena])
        for i, side in enumerate(("Marine", "Strogg"), 1):
            start(f"client{i}", dict(net_port=28990+i, ui_name=f"client{i}", ui_team=side, ui_spectate="Play",
                                     ui_ready="Not Ready", net_forceLatency=args.latency, net_forceJitter=args.jitter,
                                     net_forceDrop=args.drop, net_forceSeed=40708, win_xpos=args.x + 450 * (i-1),
                                     win_ypos=60 + 180 * (i-1)), ["+connect", "127.0.0.1:28990"])
        # The Academy release registers both cvars but suppresses its warmup.
        joined(1 if outcast else 3)
        step("server", "set g_doWarmup 0", "set g_autoMapCycle 0", "set g_redteam Imperials",
             "set g_blueteam Rebels", "waitMsec 500")
        notice("g_redteam", "Imperials", 1)
        notice("g_blueteam", "Rebels", 1)
        notice("g_doWarmup", 0, 1)
        notice("g_autoMapCycle", 0, 1)
        # G_UpdateCvars walks the table, not the command buffer. The
        # automatic cycle change comes before warmup in both releases.
        for name, role in roles.items():
            lines = role.log.read_text(errors="replace").splitlines()
            keys = ("g_autoMapCycle = 0", "g_doWarmup = 0", "g_redteam = Imperials", "g_blueteam = Rebels")
            positions = [next(i for i, line in enumerate(lines) if line.endswith("Server: " + key)) for key in keys]
            if positions != sorted(positions):
                raise AssertionError((name, "incorrect setting announcement order", positions))
        joined(1 if outcast else 3)
        forecast(arena, arenas[-1])
        step("server", "set g_doWarmup 1", "set g_autoMapCycle 1", "set g_warmup 4", "waitMsec 500")
        notice("g_warmup", 4, 1)
        joined(3)

        # Restart with both clients already present. A same-frame 4→8→4
        # restarts Outcast's timer and sends one final-value notice on both.
        restart = step("server", "serverMapRestart", "waitMsec 1000", "openq4_reportMPState",
                       "set g_warmup 8", "set g_warmup 4", "waitMsec 4500", "openq4_reportMPState")
        states = re.findall(r"MP_STATE time=(\d+) gametype=3 phase=(\d+) session_phase=(\d+)", restart)
        phases = re.findall(r"MP match phase: (\d+) -> (\d+) at (\d+)", restart)
        if ("Game Map Restart (all instances)" not in restart or len(states) != 2
                or states[0][1:] != (("1", "1") if outcast else ("3", "3")) or states[1][1:] != ("3", "3")
                or [(a, b) for a, b, _ in phases] != [("0", "1"), ("1", "2"), ("2", "3")]):
            raise AssertionError(("unexpected restarted match", states, phases))
        elapsed = int(phases[1][2]) - int(states[0][0])
        if outcast and not 3000 < elapsed < 3300:
            raise AssertionError(("Outcast did not restart its four-second warmup", elapsed))
        notice("g_warmup", 4, 2)
        joined(3)

        history = [arena]
        for destination in (arenas[1:] + (arena,)):
            forecast(history[-1], destination)
            before = len(server.log.read_text(errors="replace"))
            step("server", "serverNextMap")
            if destination != history[-1]:
                history.append(destination)
                for name, role in roles.items():
                    pattern = re.compile(rf"(?m)^Map: {re.escape(destination)}\n")
                    until = time.monotonic() + 420
                    while len(pattern.findall(role.log.read_text(errors="replace"))) < history.count(destination):
                        if processes[name].poll() is not None or time.monotonic() > until:
                            raise AssertionError((name, "did not load", destination))
                        time.sleep(0.5)
            joined(3)
            result = server.log.read_text(errors="replace")[before:]
            if (f"map database: next map {destination} (rotation, 2 players)" not in result
                    or (outcast and "Game Map Restart (all instances)" not in result)):
                raise AssertionError(("missing authoritative rotation", destination, result[:600]))
        for name, role in roles.items():
            text = role.log.read_text(errors="replace")
            if re.findall(r"(?m)^Map: (\S+)$", text) != history or "Server: g_warmup = 8" in text:
                raise AssertionError((name, "wrong map history or transient warmup notice", history))
            if name != "server" and ("Renderer API: vulkan" not in text or "Vulkan: created swapchain 1280x720" not in text):
                raise AssertionError((name, "missing Vulkan client"))
        print(arena, "G0 warmup, coalesced notices, restart and rotation passed", evidence)
    finally:
        for name in processes:
            if roles[name].log.exists():
                shutil.copyfile(roles[name].log, evidence / f"{name}.log")


def check_foundation_admission(host, requested, alternate):
    """Verify the actual UDP peers. Clients may use ephemeral source ports."""
    events = re.findall(r"game denied connection for \S+|sending connect response to \S+", host)
    if not events or not events[0].startswith("game denied"):
        raise AssertionError(("expected rejection before admission", events))
    peers = [event.split()[-1] for event in events if event.startswith("sending")]
    if len(peers) != 3 or peers[1] == peers[2]:
        raise AssertionError(("expected observer on a new endpoint", peers))
    admissions = re.findall(r"^client ([01]) \((.*?)\^0\) has identity (\w+) on this server", host, re.M)
    if [(slot, name) for slot, name, _ in admissions] != [
            ("0", requested), ("1", alternate), ("1", alternate)]:
        raise AssertionError(("server name ownership", [(s, n) for s, n, _ in admissions]))
    if admissions[0][2] == admissions[1][2] or admissions[1][2] != admissions[2][2]:
        raise AssertionError("Unexpected identity after changing client port")
    print("Distinct full-length names and returning identity passed")


def foundations(args, jobs):
    """Keep the original two peers in the same match through correction and follow."""
    arena = args.foundations
    settings = dict(r_renderApi="vulkan", com_showFPS=1, com_showLightCount=1, cg_hudStyle="classic",
                    net_clientServerTimeout=240, net_serverClientTimeout=240, win_noActivate=1,
                    r_useLightGrid=1, developer=1)
    evidence = ROOT / ".tmp/jkx/foundations" / arena / f"{args.latency}-{args.jitter}-{args.drop}"
    if args.g0 or args.stale_commands:
        return foundation_settings(args, jobs, settings, evidence / ("g0" if args.g0 else "stale"))
    evidence.mkdir(parents=True, exist_ok=True)
    logs = {}
    # Fill every visible character slot. A reconnect changes transport port
    # and resubmits the name that the server assigned after the collision.
    requested = "Foundation" + "x" * 22
    alternate = requested[:-1] + "_"
    password = "FoundationTest"

    def connect(peer, label):
        role = f"client{peer}"
        game = OUT / role / "jkx"
        gate = game / "foundation_gate.cfg"
        gate.write_text("waitMsec 250\nexec foundation_gate.cfg\n")
        (game / "foundation.cfg").write_text("waitMsec 3500\necho FOUNDATION_READY\nexec foundation_gate.cfg\n")
        returning = label == "rejoined"
        opts = dict(settings, net_port=28990 + peer + int(returning), ui_name=alternate if returning else requested,
                    ui_spectate="Play", ui_joined=1, ui_ready="Not Ready", password=password,
                    net_forceLatency=args.latency, net_forceJitter=args.jitter, net_forceDrop=args.drop,
                    net_forceSeed=40708, g_autoExecAfterMapLoad="foundation.cfg", g_autoExecAfterMapLoadDelayMs=500,
                    win_xpos=args.x + 450 * (peer - 1), win_ypos=60 + 180 * (peer - 1))
        proc, path = launch(args, role, opts, ["+connect", "127.0.0.1:28990"])
        jobs.append(proc)
        logs[label] = path
        wait(proc, path, "FOUNDATION_READY", timeout=420, server=server)
        print(arena, label, "ready", flush=True)
        return proc, path, gate

    def issue(client, commands):
        gate = client[2]
        pending = gate.with_suffix(".ready")
        pending.write_text(commands + "\n")
        pending.replace(gate)

    def finished(client):
        proc, path, _ = client
        wait(proc, path, "FOUNDATION_END", timeout=100, server=server)
        return path.read_text(errors="replace").split("FOUNDATION_READY", 1)[1]

    # Restart while client 1 is watching client 0. Gate the restart on
    # actual client follow state so shader warmup cannot race admission.
    server_game = OUT / "server" / "jkx"
    server_game.mkdir(parents=True, exist_ok=True)
    server_gate = server_game / "foundation_restart.cfg"
    server_gate.write_text("waitMsec 250\nexec foundation_restart.cfg\n")
    # Stay in warmup. With only two players, switching one to spectator
    # during a ranked round sends the other into match review as well.
    server, authority = launch(args, "server", dict(settings, net_port=28990, net_serverDedicated=1,
                               si_spectators=1, si_warmup=1, si_minPlayers=3, bot_minPlayers=0, si_maxPlayers=4, si_pure=0,
                               g_mapRotation=0, g_mapQueue=0, g_mapPick=0,
                               d_rejectFirstInput=1, si_mapCycle=arena, g_password=password,
                               g_autoExecAfterMapLoad=server_gate.name, g_autoExecAfterMapLoadDelayMs=500), ["+spawnServer", arena])
    jobs.append(server)
    logs["server"] = authority
    try:
        position_server_console(server, args.x)
        wait(server, authority, "Server spawned on port 28990", timeout=420)
        # Reject the same profile before its successful join. Check the
        # server decision rather than waiting on a localized client prompt.
        denied, path = launch(args, "client1", dict(settings, net_port=28991, ui_name=requested,
                              password=password.lower()), ["+connect", "127.0.0.1:28990"])
        jobs.append(denied)
        wait(server, authority, "game denied connection for", timeout=120, server=denied)
        denied.terminate()
        denied.wait(timeout=30)
        shutil.copyfile(path, evidence / "denied.log")
        if "has identity" in authority.read_text(errors="replace"):
            raise AssertionError("Wrong password allocated a player")
        print(arena, "rejected different-case password before identity assignment", flush=True)
        owner = connect(1, "owner")
        observer = connect(2, "observer")
        board = 'set in_movementProbe _showScores\nwaitMsec 3000\nset in_movementProbe ""\n'
        jump = 'set in_movementProbe _moveUp\nwaitMsec 400\nset in_movementProbe ""\nwaitMsec 2000\n'
        report = "waitMsec 2500\nopenq4_reportMPState\n"
        issue(owner, "team free\nwaitMsec 3000\n" + board + jump + jump + "waitMsec 9000\n" + jump + report +
              "echo FOUNDATION_END")
        resume = observer[2].with_name("foundation_resume.cfg")
        resume.write_text("waitMsec 250\nexec foundation_resume.cfg\n")
        issue(observer, "waitMsec 3000\n" + board + "set ui_spectate Spectate\nwaitMsec 8500\n" +
              "set in_presentationViewProbeAttack 1\nwaitMsec 120\nset in_presentationViewProbeAttack 0\n" +
              report + "echo FOUNDATION_WATCHING\nwaitMsec 500\nexec foundation_resume.cfg")
        wait(observer[0], observer[1], "FOUNDATION_WATCHING", timeout=100, server=server)
        # A restart establishes a new prediction life. Complete the rejection
        # and retry in the original life before replacing the arena.
        local = finished(owner)
        issue((server, authority, server_gate), "serverMapRestart\nwaitMsec 3000\necho FOUNDATION_RESTARTED")
        wait(server, authority, "FOUNDATION_RESTARTED", timeout=100)
        issue((observer[0], observer[1], resume), report + "echo FOUNDATION_RESUMED\n" + jump + report +
              "echo FOUNDATION_END\nwaitMsec 1800\ndisconnect\nwaitMsec 1500\nquit")
        remote = finished(observer)
        before, _, after = remote.partition("FOUNDATION_WATCHING")
        resumed, _, released = after.partition("FOUNDATION_RESUMED")
        for sample in (before, resumed):
            if not re.search(r"MP_LOCAL client=1 .*spectator=0 .*spectating=1", sample):
                raise AssertionError("Observer did not retain the followed slot through restart")
            if "JKX_MP_HUD local=1 view=0 " not in sample:
                raise AssertionError("Observer HUD did not follow the viewed player")
        if "JKX_MP_HUD local=1 view=1 " not in released:
            raise AssertionError("Free camera retained the previous HUD owner")
        if "Game Map Restart (all instances)" not in authority.read_text(errors="replace"):
            raise AssertionError("Missing server restart")
        observer[0].wait(timeout=45)
        shutil.copyfile(logs.pop("observer"), evidence / "observer.log")
        rejoined = connect(2, "rejoined")
        issue(rejoined, report + "echo FOUNDATION_RETURN\nteam free\nwaitMsec 6000\n" + report + board + "echo FOUNDATION_END")
        entry, separator, again = finished(rejoined).partition("FOUNDATION_RETURN")
        if not separator or not re.search(r"MP_LOCAL client=1 .*spectator=1 ", entry):
            raise AssertionError("Reconnected slot inherited another player camera")
        host = authority.read_text(errors="replace")
        check_foundation_admission(host, requested, alternate)
        for label, data in (("owner", local), ("observer", remote), ("rejoined", again)):
            text = (evidence / "observer.log" if label == "observer" else logs[label]).read_text(errors="replace")
            for marker in (f"Map: {arena}\n", "Renderer API: vulkan", "Vulkan: created swapchain 1280x720"):
                if marker not in text:
                    raise AssertionError((label, marker))
            rows = set(re.findall(r"JKX_SCORE_ROW stats=1 (\d+) ", data))
            if rows != {"0", "1"}:
                raise AssertionError((label, "score rows", rows))
        restart = "Game Map Restart (all instances)"
        print("Retry frames", foundation_retry(host.partition(restart)[0], "DENY"),
              foundation_retry(local.partition(restart)[0], "VETO"))
        for data, marker in ((remote, r"MP_LOCAL client=1 .*spectator=0 .*spectating=1"),
                             (released, r"MP_LOCAL client=1 .*spectator=1 .*spectating=1"),
                             (again, r"MP_LOCAL client=1 .*spectating=0")):
            if not re.search(marker, data):
                raise AssertionError(marker)
        print(arena, "rejection, retry, retained follow across restart, free camera, reconnect and score rows passed", evidence)
    finally:
        for label, path in logs.items():
            if path.exists():
                shutil.copyfile(path, evidence / f"{label}.log")


def teleporter_fixture(source, title):
    # One known approach on Pit's upper walkway. The destination faces down
    # the lower landing used by the lock and lightning fixtures.
    fixture = arena(source).replace('"title" "jk2"', f'"title" "{title}"', 1)
    fixture, removed = re.subn(r'(?m)^\{\n"classname" "info_player_deathmatch"\n"name" "duel_start_1"\n[^}]+\}\n',
                               "", fixture)
    if removed != 1 or '"origin" "312 -1128 216"' not in fixture:
        raise ValueError("Unexpected Pit spawn layout")
    planes = ((-1, 0, 0, -32), (1, 0, 0, -32), (0, -1, 0, -48), (0, 1, 0, -48),
              (0, 0, -1, -32), (0, 0, 1, -64))
    fixture += ('{\n"classname" "world_teleport"\n"name" "portal"\n"model" "portal"\n'
                '"origin" "312 -1040 216"\n"source_class" "trigger_teleport"\n'
                '"brush_trigger" "1"\n"spawnflags" "128"\n"source_targetname" "entry"\n'
                '"source_target" "exit_pad"\n{\nbrushDef3\n{\n')
    fixture += "".join(
        f'( {a} {b} {c} {d} ) ( ( 0.015625 0 0 ) ( 0 0.015625 0 ) ) "textures/jk2/pit_m9/material"\n'
        for a, b, c, d in planes)
    fixture += ('}\n}\n}\n{\n"classname" "info_map_marker"\n"name" "arrival"\n'
                '"origin" "264 -1088 32"\n"source_targetname" "exit_pad"\n"source_angles" "0 180 0"\n}\n')
    if title == "jk3":
        # Entering the same volume arms the server-side target_activate.
        # FL_INACTIVE gates Touch_Teleport but never hides the client brush.
        fixture += ('{\n"classname" "trigger_multiple"\n"name" "delay_entry"\n'
                    '"origin" "312 -1040 216"\n"mins" "-32 -48 -32"\n"maxs" "32 48 64"\n'
                    '"wait" "-1"\n"delay" "1.5"\n"target" "enable_entry"\n}\n'
                    '{\n"classname" "siege_target"\n"name" "enable_entry"\n'
                    '"source_classname" "target_activate"\n"set_active" "1"\n"source_target" "entry"\n}\n')
    return fixture


def check_teleporter(title, authority, local):
    def samples(data):
        return [(int(frame), float(z), float(x), float(y)) for frame, z, x, y in re.findall(
            r"JKX_MOVE client=0 life=\d+ frame=(\d+) replay=0 up=-?\d+ z=(\S+) .*? x=(\S+) y=(\S+) ", data)]

    for role, text in (("server", authority), ("client", local)):
        departure = f"JKX_TELEPORT side={role} in=0 "
        if text.count(departure) != 1:
            raise AssertionError((role, "expected one portal exit pulse"))
        before, after = text.split(departure)
        if not re.search(rf"JKX_TELEPORT side={role} in=1 instance=\d+ origin=264 -1088 32\b", after):
            raise AssertionError((role, "missing arrival at authored destination"))
        landing = [(frame, x) for frame, z, x, y in samples(after)
                   if abs(z - 8) < 3 and abs(y + 1088) < 2 and x < 264]
        if not landing:
            raise AssertionError((role, "no movement along the lower landing after transfer"))
        if role == "server":
            # At 16 ms per command the Academy delay lasts about 94 frames.
            inside = [frame for frame, z, x, y in samples(before) if z > 180 and y > -1090]
            if (title == "jk3" and len(inside) < 75) or (title == "jk2" and len(inside) > 3):
                raise AssertionError((title, "unexpected inactive server dwell", len(inside)))

    predicted = [int(frame) for frame, x, y, z in re.findall(
        r"JKX_HYPERSPACE frame=(\d+) origin=([-\d.]+) ([-\d.]+) ([-\d.]+)", local)
        if abs(float(x) - 312) < 2 and float(y) > -1100 and float(z) > 180]
    if not predicted or (title == "jk3" and max(predicted) - min(predicted) < 60):
        raise AssertionError((title, "missing predicted brush presentation", predicted))
    settled = local.partition("R2_SETTLED")[2]
    if "JKX_HYPERSPACE" in settled or not samples(settled):
        raise AssertionError("Hyperspace did not clear during continued client play")
    print(title, "server dwell commands", len(inside), "predicted frames", len(predicted),
          "last client landing sample", landing[-1], flush=True)


def teleport_trial(args, jobs, arena_name):
    server, authority = launch(args, "server", dict(net_port=28990, net_serverDedicated=1,
                               si_warmup=1, si_minPlayers=3, si_maxPlayers=4, si_pure=0, bot_minPlayers=0,
                               g_mapRotation=0, g_mapQueue=0, g_mapPick=0, si_mapCycle=arena_name),
                               ["+spawnServer", arena_name])
    jobs.append(server)
    position_server_console(server, args.x)
    wait(server, authority, "Server spawned on port 28990", timeout=120)
    probe = OUT / "client1/jkx/teleport_probe.cfg"
    probe.parent.mkdir(parents=True, exist_ok=True)
    with probe.open("x", encoding="ascii") as output:
        output.write('waitMsec 3500\necho R2_ENTER\nset in_movementProbe _forward\nwaitMsec 200\n'
                     'set in_movementProbe ""\nwaitMsec 3500\necho R2_SETTLED\nwaitMsec 600\necho R2_DONE\n')
    try:
        client, log = launch(args, "client1", dict(net_port=28991, ui_spectate="Play", ui_ready="Not Ready",
                             r_renderApi="vulkan", com_showFPS=1, com_showLightCount=1, pm_thirdPerson=0,
                             net_forceLatency=100, net_forceJitter=0, net_forceDrop=0, net_forceSeed=40708,
                             g_autoExecAfterMapLoad=probe.name, g_autoExecAfterMapLoadDelayMs=500),
                             ["+connect", "127.0.0.1:28990"])
        jobs.append(client)
        wait(client, log, "R2_DONE", timeout=180, server=server)
        data = log.read_text(errors="replace")
        for marker in (f"Map: {arena_name}\n", "Renderer API: vulkan", "Vulkan: created swapchain 1280x720"):
            if marker not in data:
                raise AssertionError(marker)
        check_teleporter(args.teleport, authority.read_text(errors="replace"), data.partition("R2_ENTER")[2])
    finally:
        probe.unlink(missing_ok=True)


def siege_korriban(args, jobs):
    """Exercise Korriban starts directly or through the objective chain on a listen server with two opposing players."""
    import json
    from mp_map_rotation_smoke import Role
    from mp_round_remote_smoke import write_script

    arena = "jk3/siege_korriban"
    # SetupGameDirectories searches cache after save. The dev path is not a
    # search root and the engine pins cdpath to the staged executable's cwd.
    roots = {"installed": RUNTIME / "jkx", "compile": OUT / "compile/jkx",
             "charge-light": OUT.parent / "charge-light/jkx"}
    published = (roots["installed"] / f"maps/{arena}.map").exists()
    if args.siege_content:
        if published and args.siege_content != "installed":
            raise ValueError("The installed Siege map takes priority over fs_cachepath")
        content = roots[args.siege_content]
    elif published:
        content = roots["installed"]
    else:
        content = next((root for root in roots.values() if (root / f"maps/{arena}.proc").is_file()), roots["compile"])
    for suffix in ("map", "proc", "cm"):
        path = content / f"maps/{arena}.{suffix}"
        if not path.is_file():
            raise FileNotFoundError(f"Missing compiled Siege input {path}")
    decl = (content / "def/jk3_siege_korriban.def").read_text()
    if not re.search(r'"Siege"\s+"1"', decl):
        raise AssertionError("Korriban lacks Siege rules")
    # The converter publishes the native .map, leaving the full BSP entity
    # inventory in its conversion profile. Keep the same source IDs in either case.
    starts = {}
    text = (content / f"maps/{arena}.map").read_text()
    for block in re.findall(r'(?m)^\{\n"classname" "info_player_team"\n([^{}]+)^}', text):
        fields = dict(re.findall(r'^"(\w+)" "([^"]*)"', block, re.M))
        index = int(fields["q3_source_entity"])
        if fields["name"] != f"q3_start_{index}" or index in starts:
            raise AssertionError(("Invalid Siege start identity", fields))
        starts[index] = (fields["arena_start"], fields["source_targetname"])
    if content.parent != RUNTIME:
        source = json.loads((content / f"maps/{arena}.entities.json").read_text())
        authored = {}
        for entity in source["entities"]:
            fields = dict(entity["pairs"])
            if fields.get("classname") in ("info_player_siegeteam1", "info_player_siegeteam2"):
                authored[entity["id"]] = (fields["classname"], fields["targetname"])
        if starts != authored:
            raise AssertionError("Siege start groups differ from the original BSP inventory")
    print("Siege content", content, flush=True)
    roles = []
    for slot, team in enumerate(("Marine", "Strogg")):
        name = f"client{slot + 1}"
        game = OUT / name / "jkx"
        game.mkdir(parents=True, exist_ok=True)
        role = Role(f"siege{slot}", game)
        roles.append(role)
        options = dict(net_port=28990 + slot, net_serverDedicated=0, net_clientServerTimeout=240,
                       net_serverClientTimeout=240, si_gameType="Team DM", ui_team=team, ui_name=name,
                       ui_spectate="Play", ui_ready="Ready", model="kyle", developer=1,
                       r_renderApi="vulkan", r_useLightGrid=0, com_showFPS=1, com_showLightCount=1,
                       g_autoExecAfterMapLoad="siege_ready.cfg",
                       g_autoExecAfterMapLoadDelayMs=500, net_forceDrop=0)
        if content.parent != RUNTIME:
            options["fs_cachepath"] = content.parent
        # Both consoles run independent gates. Keep long startup options in
        # configs so the renderer and network commands fit the startup limit.
        write_script(game / "siege_ready.cfg", role.start_lines())
        actions = ["set siegeclass none", "set in_presentationViewProbeAttack 0", 'set in_movementProbe ""']
        if not slot:
            actions += ["set si_pure 0", "set si_maxPlayers 4", "set si_minPlayers 2", "set si_teamDamage 0",
                        "set si_useReady 0", "set si_countDown 3", "set si_warmup 0", "set si_timeLimit 0",
                        "set g_doWarmup 0", "set g_siegeRespawn 2", "set bot_enable 0", "set bot_minPlayers 0",
                        "set g_mapRotation 0", "set g_mapQueue 0", "set g_mapPick 0", "set g_password none",
                        f"spawnServer {arena}"]
        else:
            actions.append("connect 127.0.0.1:28990")
        write_script(game / "siege_start.cfg", actions)
        proc, role.log = launch(args, name, options, ["+exec", "siege_start.cfg"])
        jobs.append(proc)
        wait(proc, role.log, f"ROT_SIEGE{slot}_MAP_LOADED", timeout=420, server=jobs[0])

    def step(slot, *commands):
        role = roles[slot]
        begin, end = role.inject(list(commands))
        wait(jobs[slot], role.log, "\n" + end + " \n", timeout=90, server=jobs[1 - slot])
        text = role.log.read_text(errors="replace").partition("\n" + begin + " \n")[2].partition("\n" + end)[0]
        if "entity not found" in text or "not found" in text and "damage def" in text:
            raise AssertionError(text[-1500:])
        return text

    def active():
        for slot in (0, 1):
            until = time.monotonic() + 120
            while True:
                report = step(slot, "openq4_reportMPState")
                local = re.search(rf"MP_LOCAL client={slot} .*spectating=0", report)
                players = re.findall(r"MP_PLAYER slot=(\d+) bot=0 team=(\d+) health=[1-9]\d* "
                                     r"spectating=0 wantSpectate=0 ingame=1", report)
                if (local and re.search(r"MP_STATE time=\d+ gametype=3 phase=3 ", report)
                        and (slot or players == [("0", "0"), ("1", "1")] and " bot=1 " not in report)):
                    break
                if time.monotonic() >= until:
                    raise AssertionError(("Siege teams not active", slot, report[-1600:]))
                time.sleep(0.5)

    def check_spawn(text, slot, group):
        role = f"info_player_siegeteam{slot + 1}"
        pool = {i for i, entry in starts.items() if entry == (role, f"spawnset{group}")}
        matches = re.findall(rf"JKX_SIEGE_START slot={slot} team={slot} role={role} "
                             r"entity=q3_start_(\d+) candidates=(\d+)", text)
        if not matches or int(matches[-1][0]) not in pool or int(matches[-1][1]) != len(pool):
            raise AssertionError(("Siege spawn pool", slot, group, matches, sorted(pool)))
        print("Siege spawn", slot, group, matches[-1])
        return int(matches[-1][0])

    active()
    initial = []
    for slot in (0, 1):
        if content.as_posix().lower() not in step(slot, "path").replace("\\", "/").lower():
            raise AssertionError(("Siege content not mounted", slot, content))
        initial.append(check_spawn(roles[0].log.read_text(errors="replace"), slot, 1))

    # The native damage and trigger commands require the local player on
    # the authority. Keep both teams occupied by respawning on their own side.
    if args.siege_objectives:
        first = step(0, "damage q3_breakable_579 1 damage_bryar_player",
                     "damage q3_breakable_579 1499 damage_saber_brush", "wait 2")
        if "JKX_SIEGE_BREAK" in first or "JKX_SIEGE_OBJECTIVE" in first:
            raise AssertionError(("Gate admitted the pistol or broke early", first[-1000:]))
    start = len(roles[0].log.read_text(errors="replace"))
    for group, slot in ((2, 1), (3, 0)):
        if args.siege_starts:
            # EV_Activate toggles an individual point. Disable the previous
            # set and enable the next for both teams without scoring.
            actions = [f"trigger q3_start_{index}" for index, (_, target) in starts.items()
                       if target in (f"spawnset{group - 1}", f"spawnset{group}")]
        elif group == 2:
            actions = ["damage q3_breakable_579 1 damage_saber_brush", "waitMsec 1000"]
        else:
            actions = ["trigger q3_siege_286", "trigger q3_siege_602", "trigger q3_siege_603", "waitMsec 5500"]
        step(0, *actions)
        # Korriban's second and third groups overlap. Clear the opposing
        # player's hull before asserting the entire enabled pool is free.
        if group == 3:
            step(0, f"teleport 1 q3_start_{initial[1]}", "wait 4")
        before = len(roles[0].log.read_text(errors="replace"))
        step(slot, "kill")
        wait(jobs[0], roles[0].log, re.compile(rf"(?s)\A.{{{before}}}.*?JKX_SIEGE_START slot={slot} "),
             timeout=40, server=jobs[1])
        check_spawn(roles[0].log.read_text(errors="replace")[before:], slot, group)
        active()

    log = roles[0].log.read_text(errors="replace")[start:]
    events = re.findall(r"JKX_SIEGE_(REVEAL|OBJECTIVE) side=1 objective=(\d+)", log)
    counter = re.findall(r"JKX_SIEGE_COUNTER entity=q3_siege_604 remaining=(\d+)", log)
    if args.siege_starts:
        if events or counter or "JKX_SIEGE_BREAK" in log:
            raise AssertionError(("Direct start toggles activated an objective", events, counter))
        print("Siege start activation confirmed for all three pools")
        return
    if (sorted(i for event, i in events if event == "REVEAL") != ["2", "3", "4", "5"] or
            events[-1] != ("REVEAL", "5") or
            [i for event, i in events if event == "OBJECTIVE"] != ["1", "2", "3", "4"] or
            counter != ["2", "1", "0"]):
        raise AssertionError(("Siege objectives or crystal counter", events, counter))
    breaks = re.findall(r"JKX_SIEGE_BREAK entity=q3_breakable_(\d+) time=(\d+) delay=(\d+)", log)
    opens = re.findall(r"JKX_SIEGE_OPEN entity=q3_breakable_(\d+) time=(\d+) hidden=1 contents=0", log)
    # Event_DieGo clears collision, activates targets synchronously, then logs OPEN.
    if ([i for i, _, _ in breaks] != ["579", "585"] or [i for i, _ in opens] != ["579", "585"] or
            not log.index("JKX_SIEGE_BREAK entity=q3_breakable_585") <
            log.index("JKX_SIEGE_REVEAL side=1 objective=5") < log.index("JKX_SIEGE_OPEN entity=q3_breakable_585")):
        raise AssertionError(("Siege brush order", breaks, opens))
    for (_, start_time, delay), (_, opened), expected in zip(breaks, opens, (0, 5000)):
        if int(delay) != expected or not expected <= int(opened) - int(start_time) <= expected + 16:
            raise AssertionError(("Siege brush delay", breaks, opens))
    print("Siege objectives", events, counter, "brushes", breaks, opens)


def run(args):
    jobs = []
    try:
        if args.siege_objectives or args.siege_starts:
            return siege_korriban(args, jobs)
        if args.arena_settings:
            return arena_settings(args, jobs)
        if args.foundations:
            return foundations(args, jobs)
        rear = bool(args.rear and args.rear != "empty")
        walls = "front" if args.charge_guard or args.sentry == "blocked" else args.acrobatics
        # Reuse the Academy full-arsenal arena. Ordinary FFA does not grant a disruptor.
        academy_arsenal = args.academy_contact and (args.reconnect or args.scope or args.death_packs or args.disarm)
        three_spawns = args.fanout or args.reconnect or (academy_arsenal and not args.disarm)
        arena_name = MAP + ("_sentry_" + ("clear" if args.sentry == "reject" else args.sentry) if args.sentry else "_optics" if args.binoculars == "pickup" else "_bacta" if args.bacta else "_fanout" if three_spawns else "_rear" if rear else "_front" if walls == "front" else "_walls" if walls else "")
        if args.fanout:
            arena_name = MAP + "_lightning"
        elif args.lock == "push":
            arena_name = MAP + "_lock_push"
        elif args.guard == "held":
            arena_name = MAP + "_guard"
        elif args.outcast_teams:
            arena_name = "jk2/ffa_raven"
        elif args.academy_stores:
            arena_name = "jk3/pit_mp_stores"
        elif args.academy_pickup:
            arena_name = "jk3/pit_mp_pickup"
        elif args.academy_contact:
            if args.disarm:
                # The pull probe requires directly opposed starts, not the three-client triangle.
                arena_name = "jk3/pit_mp_disarm"
            elif academy_arsenal:
                arena_name = "jk3/pit_mp_reconnect"
            elif args.acrobatics:
                arena_name = "jk3/pit_mp_front" if walls == "front" else "jk3/pit_mp_walls"
            elif args.binoculars == "selector":
                arena_name = "jk3/pit_mp_selector"
            elif args.binoculars == "pickup":
                arena_name = "jk3/pit_mp_optics"
            else:
                arena_name = "jk3/pit_mp_bacta" if args.bacta else "jk3/pit_mp_contact"
        if args.use_brush:
            arena_name = "jk3/pit_mp_use" if args.academy_contact else "jk2/pit_mp_use"
        if args.fallers:
            arena_name = "jk3/pit_mp_fallers"
        if args.world_movers:
            arena_name = "jk3/pit_mp_movers" if args.academy_contact else "jk2/pit_mp_movers"
        if args.teleport:
            arena_name = args.teleport + "/pit_mp_teleport"
        if args.hud_arena:
            if not args.hud or args.compile or arena_name != MAP or not re.fullmatch(r"(?:jk[23]/)?[a-z0-9_]+", args.hud_arena):
                raise ValueError("A staged arena requires --hud without compilation or fixture geometry")
            arena_name = args.hud_arena if "/" in args.hud_arena else "jk2/" + args.hud_arena
        elif args.lock or args.hud or three_spawns or args.teleport:
            declarations = RUNTIME / "jkx/def"
            declarations.mkdir(exist_ok=True)
            leaf = arena_name.replace("/", "_") if args.teleport else Path(arena_name).name
            (declarations / f"{leaf}.def").write_text(
                f'mapDef {arena_name} {{\n"name" "Pit MP"\n"DM" "1"\n"Duel" "1"\n"Tourney" "1"\n}}\n')
        if (args.reconnect or academy_arsenal or args.fanout) and not args.compile:
            fixture_map = RUNTIME / f"jkx/maps/{arena_name}.map"
            if not fixture_map.is_file() or '"predictionArsenal" "1"' not in fixture_map.read_text():
                raise RuntimeError(f"Missing or outdated full-arsenal fixture {fixture_map}. Rerun with --compile.")
        if args.compile:
            directory = RUNTIME / "jkx/maps/jk2"
            fixture = arena((directory / "pit.map").read_text(), walls, rear, three_spawns, args.bacta or args.binoculars == "selector",
                            args.binoculars in ("pickup", "selector"), args.sentry, args.academy_pickup, args.academy_stores,
                            args.use_brush, args.fallers, args.world_movers, lightning_fanout=args.fanout,
                            lock_push=args.lock == "push", held_guard=args.guard == "held",
                            panel_title="jk3" if args.academy_contact else "jk2")
            if args.teleport:
                fixture = teleporter_fixture((directory / "pit.map").read_text(), args.teleport)
                directory = RUNTIME / f"jkx/maps/{args.teleport}"
                directory.mkdir(exist_ok=True)
            elif args.academy_contact or args.academy_pickup or args.academy_stores:
                directory = RUNTIME / "jkx/maps/jk3"
                directory.mkdir(exist_ok=True)
                if academy_arsenal or args.world_movers:
                    # Preserve the selected loadout for both titles.
                    fixture = fixture.replace('"title" "jk2"', '"title" "jk3"', 1)
                else:
                    fixture = fixture.replace('"title" "jk2"\n"predictionArsenal" "1"', '"title" "jk3"', 1)
            (RUNTIME / f"jkx/maps/{arena_name}.map").write_text(fixture)
            started = time.time()
            proc, log = launch(args, "compile", dict(com_gameMode="SP", si_gameType="singleplayer", ui_autoJoin=0),
                               ["+dmap", "savePath", "noAAS", "shadowOpt", "1", arena_name, "+quit"])
            jobs.append(proc)
            if proc.wait(timeout=120) or "leaked" in log.read_text(errors="replace").lower():
                raise RuntimeError(log)
            for ext in ("proc", "cm"):
                file = log.parents[1] / f"maps/{arena_name}.{ext}"
                if file.stat().st_mtime < started:
                    raise RuntimeError(file)
                shutil.move(file, directory / file.name)
        if args.teleport:
            return teleport_trial(args, jobs, arena_name)
        rank = (2 if args.guard == "mutual" or args.bacta else 0) or args.throw_guard or (3 if args.disarm or args.getup else 0) or (2 if args.escape or args.reciprocal else 0) or args.grip or args.lightning or args.drain or args.expiry or args.recovery or args.mobility or args.trick or args.push or args.pull or (3 if args.lock == "push" else 0)
        server_commands = ["+spawnServer", arena_name]
        startup = {}
        if args.world_movers:
            # Empty dedicated servers pause after pending map-load checks.
            # Sample the platform after trigger_always and before the late join.
            report = OUT / "server/jkx/mover_startup.cfg"
            report.parent.mkdir(parents=True, exist_ok=True)
            report.write_text("openq4_reportMPState\nopenq4_reportMPWorld motion_plat\n")
            startup.update(g_autoExecAfterMapLoad=report.name, g_autoExecAfterMapLoadDelayMs=1000)
        if args.private_duel_exit in ("victory", "draw"):
            game = OUT / "server/jkx"
            game.mkdir(parents=True, exist_ok=True)
            (game / "duel_exit.cfg").write_text("waitMsec 100\nexec duel_exit.cfg\n")
            server_commands += ["+exec", "duel_exit.cfg"]
        server, log = launch(args, "server", dict(net_port=28990, d_predictionForceRank=rank, com_showAsyncStats=1,
                             d_saberSPStyleDamage=args.saber_damage_mode,
                                          d_rejectFirstForceImpulse=int(args.reject), d_rejectFirstInput=int(args.reject_input or args.reject_saber or args.sentry == "reject"),
                             d_saberBattleLog=int(args.contact or args.idle_blade or bool(args.guard) or bool(args.lock)), net_serverDedicated=1, si_pure=0,
                             si_maxPlayers=4, si_countDown=4, si_mapCycle=arena_name, g_mapRotation=0, g_mapQueue=0, g_mapPick=0,
                             g_gameReviewPause=8 if args.lock == "disconnect" else 30,
                             # Keep charge and Trick probes in warmup while their two clients load.
                             # An empty live round can reach GAMEREVIEW before the first release.
                             si_warmup=int(bool(args.lock) or args.hud == "duel" or args.charge or bool(args.trick)),
                             bot_minPlayers=0, **startup), server_commands)
        jobs.append(server)
        position_server_console(server, args.x)
        wait(server, log, "Server spawned on port 28990", timeout=420 if args.hud or args.outcast_teams else 60)
        if args.world_movers:
            wait(server, log, re.compile(r"MP_WORLD entity=\d+ name=motion_plat type=\S+ engine=\d+ "), timeout=60)
            check_mover_startup(log.read_text(errors="replace"))
        for i in range(1, args.clients + 1):
            role = f"client{i}"
            game = OUT / role / "jkx"
            game.mkdir(parents=True, exist_ok=True)
            (game / "actions.cfg").write_text("waitMsec 2000\necho PREDICT_START\nset in_movementProbe _moveUp\nwaitMsec 750\n"
                                              'set in_movementProbe ""\nwaitMsec 2000\n_impulse56\nwaitMsec 500\n'
                                              '_impulse56\nwaitMsec 1400\n_impulse56\nwaitMsec 800\n'
                                              '_impulse1\nwaitMsec 1200\nset in_presentationViewProbeAttack 1\n'
                                              'waitMsec 920\nset in_presentationViewProbeAttack 0\nwaitMsec 500\n_impulse2\nwaitMsec 1400\n'
                                              'set in_presentationViewProbeAttack 1\nwaitMsec 1150\n'
                                              'set in_presentationViewProbeAttack 0\nwaitMsec 900\necho PREDICT_END\n')
            if args.contact or args.idle_blade or args.push or args.pull or args.throw_guard:
                actions = "_impulse1\nwaitMsec 2000\n" if i == 1 else (
                    "_impulse2\nwaitMsec 1500\nset in_movementProbe _forward\nwaitMsec 300\n"
                    'set in_movementProbe ""\nset in_presentationViewProbeAttack 1\n'
                    "waitMsec 2000\nset in_presentationViewProbeAttack 0\nwaitMsec 800\n")
                if args.limb_contact and i == 1:
                    (game / "reattach.cfg").write_text("waitMsec 100\nexec reattach.cfg\n")
                    actions += "exec reattach.cfg\n"
                if args.limb_contact and not args.academy_contact and i == 2:
                    # The 60-point medium cut knocks the victim beyond reach of
                    # the follow-up. Use Outcast's lethal 100-point strong cut.
                    actions = actions.replace("waitMsec 1500", "waitMsec 900\n_impulse59\nwaitMsec 600")
                if args.academy_contact:
                    # FFA starts with the saber equipped. Keep the target on its free pistol.
                    # Keep the existing medium contact baseline by cycling from fast.
                    actions = actions.replace("_impulse1", "_impulse0").replace("_impulse2", "" if args.paired_contact else "_impulse59")
                    if args.contact and i == 2:
                        # The return is still an active blade in mode one. Finish it before
                        # sampling the final authoritative health, not just the strike.
                        actions += "waitMsec 1000\n"
                if args.pistol_contact and i == 2:
                    actions = ('_impulse0\nwaitMsec 1600\nset in_movementProbe _forward\nwaitMsec 800\n'
                               'set in_movementProbe ""\nset in_presentationViewProbeAttack 1\nwaitMsec 1050\n'
                               'set in_presentationViewProbeAttack 0\nwaitMsec 1200\n')
                if args.punch_contact and i == 2:
                    actions = ('_impulse12\nwaitMsec 1600\nset in_movementProbe _forward\nwaitMsec 800\n'
                               'set in_movementProbe ""\nset in_presentationViewProbeAttack 1\nwaitMsec 650\n'
                               'set in_presentationViewProbeAttack 0\nwaitMsec 1100\n')
                if args.idle_blade and i == 2:
                    actions = ("waitMsec 1500\nset in_movementProbe _forward\nwaitMsec 800\n"
                               'set in_movementProbe ""\nwaitMsec 2200\n')
                if (args.push or args.pull) and i == 2:
                    actions = f"_impulse{55 if args.pull else 54}\nwaitMsec 2000\n"
                (game / "actions.cfg").write_text("waitMsec 2000\necho PREDICT_START\n" + actions + "echo PREDICT_END\n")
            if args.getup:
                commands = ["waitMsec 2000", "echo PREDICT_START"]
                (game / "approach.cfg").write_text("waitMsec 50\nexec approach.cfg\n")
                commands.append("exec approach.cfg")
                (game / "actions.cfg").write_text("\n".join(commands + ["echo PREDICT_END", ""]))
            if args.disarm:
                commands = ["waitMsec 2000", "echo PREDICT_START", "_impulse1"]
                if i == 1:
                    (game / "approach.cfg").write_text("waitMsec 100\nexec approach.cfg\n")
                    commands.append("exec approach.cfg")
                else:
                    commands.extend(["waitMsec 1300", "set in_presentationViewProbeAttack 1", "waitMsec 75",
                                     "set in_presentationViewProbeAttack 0", "waitMsec 900", "_impulse55", "waitMsec 4000"])
                (game / "actions.cfg").write_text("\n".join(commands + ["echo PREDICT_END", ""]))
            if args.recovery:
                # Let Academy spawn overhealth decay before measuring damage.
                commands = ["waitMsec 18000" if args.academy_contact else "waitMsec 2000", "echo PREDICT_START"]
                if i == 1:
                    (game / "heal.cfg").write_text("waitMsec 100\nexec heal.cfg\n")
                    commands.extend(["exec heal.cfg"])
                else:
                    # Academy armor absorbs the first hits.
                    shock = 720 if args.academy_contact else 580
                    commands.extend(["set in_forceProbe 2", f"waitMsec {shock}", "set in_forceProbe 0", "waitMsec 8200"])
                (game / "actions.cfg").write_text("\n".join(commands + ["echo PREDICT_END", ""]))
            if args.escape:
                commands = ["waitMsec 2000", "echo PREDICT_START"]
                if i == 1:
                    (game / "escape.cfg").write_text("waitMsec 100\nexec escape.cfg\n")
                    commands.append("exec escape.cfg")
                else:
                    commands.extend(["set in_forceProbe 1", "waitMsec 1600", "set in_forceProbe 0", "waitMsec 3500"])
                (game / "actions.cfg").write_text("\n".join(commands + ["echo PREDICT_END", ""]))
            if args.reciprocal:
                commands = ["waitMsec 2000", "echo PREDICT_START"]
                (game / "reply.cfg").write_text("waitMsec 32\nexec reply.cfg\n")
                commands.append("exec reply.cfg")
                (game / "actions.cfg").write_text("\n".join(commands + ["echo PREDICT_END", ""]))
            if args.idle_variation:
                commands = ["waitMsec 2400", "echo PREDICT_START", "_impulse0"]
                if i == 2:
                    # FFA starts at 125 HP. Each one-second drain resets the
                    # inactivity timer, so finish the 25 pulses while crouched.
                    commands.extend(["set in_movementProbe _moveDown", "waitMsec 27000",
                                     'set in_movementProbe ""', "waitMsec 6400",
                                     "set in_movementProbe _moveDown", "waitMsec 900",
                                     'set in_movementProbe ""', "waitMsec 1700"])
                (game / "actions.cfg").write_text("\n".join(commands + ["echo PREDICT_END", ""]))
            if args.gait_fix is not None:
                # Switch directly from an ignited single saber to the free
                # pistol. Strafe instead of running into the other player.
                commands = ["waitMsec 2400", "echo PREDICT_START"]
                if i == 2:
                    commands.extend(["_impulse0", "waitMsec 2000", "set in_movementProbe _moveRight",
                                     "waitMsec 430", 'set in_movementProbe ""', "waitMsec 500",
                                     "set in_movementProbe _moveLeft", "waitMsec 430",
                                     'set in_movementProbe ""', "waitMsec 900"])
                (game / "actions.cfg").write_text("\n".join(commands + ["echo PREDICT_END", ""]))
            if args.gesture:
                commands = ["waitMsec 2400", "echo PREDICT_START"]
                if i == 2:
                    # The repeated request clears Q4's 500 ms flood gate but
                    # falls inside both games' holds. FFA must decline a Duel-only bow.
                    commands.extend(["set in_movementProbe _moveDown", "waitMsec 450", "taunt",
                                     "waitMsec 900", 'set in_movementProbe ""', "waitMsec 900", "bow",
                                     "waitMsec 900", "emote taunt", "waitMsec 650", "echo GESTURE_BUSY", "taunt",
                                     "waitMsec 5300", "taunt", "waitMsec 6100"])
                (game / "actions.cfg").write_text("\n".join(commands + ["echo PREDICT_END", ""]))
            if args.grip_absorb:
                # Defer both peers until the second client is fully in game.
                (game / "absorb.cfg").write_text("waitMsec 100\nexec absorb.cfg\n")
                (game / "actions.cfg").write_text(
                    "waitMsec 18000\necho PREDICT_START\nexec absorb.cfg\necho PREDICT_END\n")
            elif args.grip:
                # Let Academy spawn overhealth decay before measuring damage.
                commands = ["waitMsec 18000" if args.academy_contact else "waitMsec 2000", "echo PREDICT_START"]
                if args.grip == 2:
                    # Both players crouch so the horizontal acquisition trace hits.
                    # Keep the victim's command held across the entire lift.
                    commands.extend(["set in_movementProbe _moveDown", "waitMsec 800"])
                if i == 2:
                    hold = 1750 if args.grip == 1 else 6000
                    commands.extend(["set in_forceProbe 1", f"waitMsec {hold}", "set in_forceProbe 0", "waitMsec 3500"])
                (game / "actions.cfg").write_text("\n".join(commands + ["echo PREDICT_END", ""]))
            if args.drain:
                commands = ["waitMsec 2000", "echo PREDICT_START"]
                if i == 2:
                    # Keep both players stationary at the opposed starts.
                    # Release before rank one expires or Academy runs dry.
                    commands.extend(["set in_forceProbe 3", "waitMsec 160", "set in_forceProbe 0", "waitMsec 2000"])
                (game / "actions.cfg").write_text("\n".join(commands + ["echo PREDICT_END", ""]))
            if args.lightning:
                commands = ["waitMsec 18000" if args.academy_contact else "waitMsec 2000", "echo PREDICT_START"]
                if args.melee_lightning and i == 2:
                    commands.extend(["_impulse12", "waitMsec 1600"])
                if args.shock_respawn and i == 1:
                    (game / "revive.cfg").write_text("waitMsec 100\nexec revive.cfg\n")
                    commands.append("exec revive.cfg")
                if i == args.clients:
                    hold = 320 if args.lightning == 2 else 1600
                    commands.extend(["set in_forceProbe 2", f"waitMsec {hold}", "set in_forceProbe 0", "waitMsec 3200"])
                (game / "actions.cfg").write_text("\n".join(commands + ["echo PREDICT_END", ""]))
            if args.bacta:
                commands = ["waitMsec 2000", "echo PREDICT_START"]
                if i == 1:
                    (game / "bacta.cfg").write_text("waitMsec 100\nexec bacta.cfg\n")
                    if args.academy_contact:
                        commands[:0] = ["_impulse0"]
                    delay = 11200 if args.academy_contact else 3000
                    commands.extend(["exec bacta.cfg", "use_bacta", f"waitMsec {delay}", "use_bacta",
                                     "waitMsec 1200", "use_bacta", "waitMsec 1200"])
                elif args.academy_contact:
                    # Allow for starting armor so the deficit exceeds a small pack before use.
                    commands.extend(["_impulse0", "waitMsec 1600", "set in_presentationViewProbeAttack 1",
                                     "waitMsec 7100", "set in_presentationViewProbeAttack 0", "waitMsec 6000"])
                else:
                    commands.extend(["waitMsec 1400", "set in_forceProbe 2", "waitMsec 320",
                                     "set in_forceProbe 0", "waitMsec 5500"])
                (game / "actions.cfg").write_text("\n".join(commands + ["echo PREDICT_END", ""]))
            if args.charge_guard:
                commands = ["waitMsec 2000", "echo PREDICT_START", "_impulse11", "waitMsec 1500",
                            "set in_presentationViewProbeAttack 1", "waitMsec 90",
                            "set in_presentationViewProbeAttack 0", "waitMsec 1200",
                            "set in_movementProbe _back", "waitMsec 240", 'set in_movementProbe ""', "waitMsec 500",
                            "set in_forceProbe 2", "waitMsec 1600", "set in_forceProbe 0", "waitMsec 3200"]
                (game / "actions.cfg").write_text("\n".join(commands + ["echo PREDICT_END", ""]))
            if args.trick:
                commands = ["waitMsec 2000", "echo PREDICT_START"]
                if i == 2:
                    commands.extend(["_impulse58", "waitMsec 6500"] if args.seeing else
                                    ["_impulse58", "waitMsec 4200", "_impulse58", "waitMsec 1800"])
                elif args.seeing:
                    (game / "seeing.cfg").write_text("waitMsec 100\nexec seeing.cfg\n")
                    commands.append("exec seeing.cfg")
                (game / "actions.cfg").write_text("\n".join(commands + ["echo PREDICT_END", ""]))
            if args.guard:
                commands = ["waitMsec 2000", "echo PREDICT_START"]
                if args.guard in ("mutual", "flash"):
                    (game / "mutual.cfg").write_text("waitMsec 16\nexec mutual.cfg\n")
                    commands[0:0] = ["cg_hudStyle classic", "cg_draw2D 1", "com_showFPS 1", "com_showLightCount 1"]
                    commands.append("exec mutual.cfg")
                    if args.guard == "mutual":
                        commands.extend(["set in_movementProbe _moveLeft", "set in_presentationViewProbeAttack 1",
                                         "waitMsec 32", 'set in_movementProbe ""', "waitMsec 176",
                                         "set in_presentationViewProbeAttack 0"])
                    else:
                        # Cross the idle blades without a strike knocking the players apart.
                        commands.extend(["set in_movementProbe _moveLeft", "waitMsec 32",
                                         'set in_movementProbe ""', "waitMsec 300"])
                    commands.extend(["set in_movementProbe _forward", "waitMsec 80", 'set in_movementProbe ""'])
                elif i == 2:
                    # Contact during approach can put the cut on cooldown before its strike.
                    # Keep that input separately and start the bounce probes out of reach.
                    approach = {"approach": 270, "release": 60, "held": 0}[args.guard]
                    if args.guard == "release":
                        # Offset the running overhead cut toward the defender's raised blade.
                        commands.extend(["set in_movementProbe _moveLeft", "waitMsec 90", 'set in_movementProbe ""'])
                    forward = 600 if args.guard == "held" else 450
                    commands.extend(["waitMsec 1500", "set in_movementProbe _forward"])
                    if approach:
                        commands.append(f"waitMsec {approach}")
                    commands.extend(["set in_presentationViewProbeAttack 1", "waitMsec 180"])
                    if args.guard == "release":
                        commands.extend(["waitMsec 10", "set in_presentationViewProbeAttack 0"])
                    commands.extend([f"waitMsec {max(0, forward - approach - (190 if args.guard == 'release' else 180))}",
                                     'set in_movementProbe ""', "waitMsec 310", "set in_presentationViewProbeAttack 0",
                                     "waitMsec 900", "set in_movementProbe _back", "waitMsec 600", 'set in_movementProbe ""'])
                (game / "actions.cfg").write_text("\n".join(commands + ["waitMsec 2500", "echo PREDICT_END", ""]))
            if args.lock:
                commands = ["waitMsec 2000", "echo PREDICT_START", "waitMsec 11000", "openq4_reportMPState"]
                if i == 2:
                    # Swing before the approaching idle blade can spend the attack cooldown.
                    if args.lock in ("cw", "ccw"):
                        side = "_moveRight" if args.lock == "cw" else "_moveLeft"
                        commands.extend([f"set in_movementProbe _forward,{side}", "set in_presentationViewProbeAttack 1",
                                         "waitMsec 32", "set in_movementProbe _forward", "waitMsec 288"])
                    else:
                        commands.extend(["set in_movementProbe _forward", "set in_presentationViewProbeAttack 1",
                                         "waitMsec 320"])
                    if args.lock != "push":
                        commands.extend(['set in_movementProbe ""', "waitMsec 940"])
                    if args.lock == "disconnect":
                        (game / "depart.cfg").write_text("waitMsec 100\nexec depart.cfg\n")
                        (game / "rejoined.cfg").write_text("waitMsec 2500\necho REJOINED\nopenq4_reportMPState\n")
                        commands.append("exec depart.cfg")
                    elif args.lock == "push":
                        # Alternate planted swings with approach steps. Staying in
                        # forward run repeats a vertical cut outside the idle guard.
                        (game / "lock.cfg").write_text(
                            'set in_movementProbe ""\nwaitMsec 1000\n'
                            'set in_movementProbe _forward\nwaitMsec 320\nexec lock.cfg\n')
                        commands.append("exec lock.cfg")
                    elif args.lock == "timeout":
                        commands.extend(["waitMsec 4000", "set in_presentationViewProbeAttack 0", "waitMsec 30000"])
                    else:
                        commands.extend(["set in_presentationViewProbeAttack 1", "waitMsec 200",
                                         "set in_presentationViewProbeAttack 0", "waitMsec 200"] * 75)
                elif args.lock == "push":
                    # Meet the approach with a planted cut. Holding attack
                    # supplies contact without tapping for lock pressure.
                    commands.append("set in_presentationViewProbeAttack 1")
                elif args.lock == "disconnect":
                    (game / "resume.cfg").write_text("waitMsec 100\nexec resume.cfg\n")
                    commands.append("exec resume.cfg")
                (game / "actions.cfg").write_text("\n".join(commands + ["waitMsec 1500", "echo PREDICT_END", ""]))
            if args.cartwheel:
                commands = ["waitMsec 2000", "echo PREDICT_START"]
                if i == 2:
                    side = "_moveRight" if args.cartwheel == "right" else "_moveLeft"
                    commands.extend(["set in_movementProbe _moveUp," + side,
                                     "set in_presentationViewProbeAttack 1", "waitMsec 64",
                                     'set in_movementProbe ""', "set in_presentationViewProbeAttack 0",
                                     "waitMsec 3200"])
                (game / "actions.cfg").write_text("\n".join(commands + ["echo PREDICT_END", ""]))
            if args.kick:
                commands = ["waitMsec 18000" if args.academy_contact else "waitMsec 2000", "echo PREDICT_START"]
                if i == 2:
                    commands.extend(["set in_movementProbe _forward", "waitMsec 650",
                                     "set in_movementProbe _moveUp,_forward", "waitMsec 160",
                                     'set in_movementProbe ""', "waitMsec 1800"])
                (game / "actions.cfg").write_text("\n".join(commands + ["echo PREDICT_END", ""]))
            if args.acrobatics:
                side = "_moveRight" if args.acrobatics.endswith("right") else "_moveLeft"
                direction = {"back": "_back", "front": "_forward"}.get(args.acrobatics, side)
                if args.acrobatics.startswith("run"):
                    direction += ",_forward"
                commands = ["waitMsec 2000", "echo PREDICT_START", "_impulse2", "waitMsec 1600",
                            "set in_movementProbe _moveUp," + direction, "waitMsec 160",
                            'set in_movementProbe ""', "waitMsec 330"]
                if args.academy_contact and args.acrobatics == "front":
                    # Academy enters a vertical run only on a second airborne press.
                    commands[4:] = ["set in_movementProbe _moveUp,_forward", "waitMsec 48",
                                    "set in_movementProbe _forward", "waitMsec 48",
                                    "set in_movementProbe _moveUp,_forward", "waitMsec 176",
                                    'set in_movementProbe ""']
                elif args.acrobatics.startswith("rebound"):
                    # Approach before jumping straight up to exclude the ground side flip.
                    commands[4:] = ["set in_movementProbe " + side, "waitMsec 192",
                                    "set in_movementProbe _moveUp", "waitMsec 48",
                                    "set in_movementProbe " + side, "waitMsec 48",
                                    "set in_movementProbe _moveUp," + side, "waitMsec 80",
                                    'set in_movementProbe ""']
                if args.speed_jump:
                    commands[4:4] = ["_impulse56", "waitMsec 320"]
                if args.acrobatics.startswith("run"):
                    commands += ["set in_movementProbe _moveUp", "waitMsec 100", 'set in_movementProbe ""']
                (game / "actions.cfg").write_text("\n".join(commands + ["waitMsec 1600", "echo PREDICT_END", ""]))
            if args.roll:
                commands = ["waitMsec 2000", "echo PREDICT_START", "_impulse2", "waitMsec 1600"]
                if i == args.clients:
                    # Release movement while the roll still owns the command.
                    commands.extend(["set in_movementProbe _forward", "waitMsec 260",
                                     "set in_movementProbe _forward,_moveDown", "waitMsec 160",
                                     'set in_movementProbe ""', "waitMsec 1800"])
                    if args.roll_stab:
                        commands[-1:] = ["waitMsec 670", "set in_presentationViewProbeAttack 1", "waitMsec 120",
                                         "set in_presentationViewProbeAttack 0", "waitMsec 1600"]
                (game / "actions.cfg").write_text("\n".join(commands + ["echo PREDICT_END", ""]))
            if args.use_repeat:
                # A miss still consumes the strict 100 ms server deadline.
                # Release between two bursts to detect latched use requests.
                finish = f'waitMsec {6000 if args.fallers else 600}\n'
                if args.world_movers:
                    from jkx_world_movers import mp_commands
                    finish = breakable_sample("before") + mp_commands() + breakable_sample("after")
                (game / "actions.cfg").write_text(
                    "waitMsec 2000\necho PREDICT_START\nwaitMsec 600\n"
                    'set in_movementProbe _use\nwaitMsec 496\nset in_movementProbe ""\nwaitMsec 400\n'
                    'set in_movementProbe _use\nwaitMsec 288\nset in_movementProbe ""\n'
                    + finish + 'echo PREDICT_END\n')
            if args.landing:
                # A shallow hop and a clear descent without directional flips,
                # using the stock pistol to observe an independent torso.
                # A 32 ms pulse can span three commands and clear 64 units
                # with Academy levitation. Request one tick for the short hop.
                (game / "actions.cfg").write_text(
                    "waitMsec 2000\necho PREDICT_START\n_impulse0\nwaitMsec 1600\n"
                    'set in_movementProbe _moveUp\nwaitMsec 16\nset in_movementProbe ""\nwaitMsec 1500\n'
                    'set in_movementProbe _moveUp\nwaitMsec 320\nset in_movementProbe ""\nwaitMsec 2200\n'
                    # Academy stays aloft about 80 ms longer on this course.
                    'set in_movementProbe _moveUp\nwaitMsec 320\nset in_movementProbe ""\nwaitMsec %d\n'
                    "set in_presentationViewProbeAttack 1\nwaitMsec 64\nset in_presentationViewProbeAttack 0\n"
                    "waitMsec 1400\necho PREDICT_END\n" % (784 if args.academy_contact else 704))
            if args.flips:
                commands = ["waitMsec 2000", "echo PREDICT_START", "_impulse1", "waitMsec 1500"]
                directions = ("_moveLeft", "_moveRight", "_forward", "_back,_moveRight") if i == args.clients else ()
                for direction in directions:
                    commands += ["set in_movementProbe _moveUp", "waitMsec 50",
                                 "set in_movementProbe _moveUp," + direction, "waitMsec 250",
                                 'set in_movementProbe ""', "waitMsec 1400"]
                (game / "actions.cfg").write_text("\n".join(commands + ["echo PREDICT_END", ""]))
            if args.mobility:
                # The standing hull at duel_start_0 overlaps the edge of Pit beam 61 at Z=640.
                # Walk out from under it before measuring unobstructed rank-three travel.
                approach = ('set in_movementProbe _back\nwaitMsec 150\nset in_movementProbe ""\nwaitMsec 900\n'
                            if args.mobility == 3 else "")
                (game / "actions.cfg").write_text(
                    "waitMsec 2000\necho PREDICT_START\nset in_presentationViewProbeZoom 1\nwaitMsec 430\n"
                    f"set in_presentationViewProbeZoom 0\nwaitMsec 2100\n{approach}set in_movementProbe _moveUp\n"
                    "waitMsec 2250\nset in_movementProbe \"\"\nwaitMsec 1800\necho PREDICT_END\n")
            if args.throw or args.throw_guard or args.crossing or args.dual_throw:
                commands = ["waitMsec 2000", "echo PREDICT_START"]
                if args.crossing:
                    (game / "crossing.cfg").write_text("waitMsec 16\nexec crossing.cfg\n")
                    if i == 1:
                        commands.append("_impulse1")
                    commands.append("exec crossing.cfg")
                if i == args.clients:
                    if args.crossing:
                        commands.append("waitMsec 1500")
                    if args.dual_throw:
                        # The contact spawns put the target hull 78 units into the 80-unit launch trace.
                        commands += ["set in_movementProbe _back", "waitMsec 240",
                                     'set in_movementProbe ""', "waitMsec 500"]
                    commands += ["set in_presentationViewProbeZoom 1", "waitMsec 430",
                                 "set in_presentationViewProbeZoom 0", "waitMsec 2200"]
                elif not args.throw_guard and not args.crossing:
                    commands += ["_impulse0" if args.dual_throw else "_impulse1"]
                (game / "actions.cfg").write_text("\n".join(commands + ["echo PREDICT_END", ""]))
            if args.aerial:
                commands = ["waitMsec 2000", "echo PREDICT_START"]
                if i == args.clients:
                    if args.aerial == "leap":
                        commands += ["_impulse59", "waitMsec 800"]
                    if args.aerial in ("cut", "leap"):
                        commands += ["set in_movementProbe _forward", "set in_presentationViewProbeAttack 1",
                                     "waitMsec 80", 'set in_movementProbe ""',
                                     "waitMsec 740" if args.aerial == "leap" else "waitMsec 220"]
                    commands += ["set in_movementProbe _moveUp" if args.aerial == "cut" else "set in_movementProbe _forward,_moveUp",
                                 "set in_presentationViewProbeAttack 1", "waitMsec 130",
                                 'set in_movementProbe ""', "set in_presentationViewProbeAttack 0", "waitMsec 3200"]
                (game / "actions.cfg").write_text("\n".join(commands + ["echo PREDICT_END", ""]))
            if args.lunge:
                commands = ["waitMsec 2000", "echo PREDICT_START", "_impulse59", "waitMsec 600", "_impulse59",
                            "waitMsec 600", "set in_movementProbe _moveDown,_forward", "waitMsec 160",
                            "set in_presentationViewProbeAttack 1", "waitMsec 120", "set in_presentationViewProbeAttack 0",
                            'set in_movementProbe ""', "waitMsec 2500", "echo PREDICT_END", ""]
                (game / "actions.cfg").write_text("\n".join(commands))
            if args.rear:
                commands = ["waitMsec 2000", "echo PREDICT_START"]
                if i == 2:
                    for _ in range({"strong": 1, "fast": 2}.get(args.rear, 0)):
                        commands.extend(["_impulse59", "waitMsec 600"])
                    move = "_back,_moveDown" if args.rear == "crouch" else "_back"
                    commands.extend([f"set in_movementProbe {move}", "waitMsec 80",
                                     "set in_presentationViewProbeAttack 1", "waitMsec 140",
                                     "set in_presentationViewProbeAttack 0", 'set in_movementProbe ""', "waitMsec 2900"])
                (game / "actions.cfg").write_text("\n".join(commands + ["echo PREDICT_END", ""]))
            if args.styles:
                commands = ["waitMsec 2000", "echo PREDICT_START", "_impulse2", "waitMsec 1600"]
                if i == args.clients:
                    commands.extend(style_attacks())
                (game / "actions.cfg").write_text("\n".join(commands + ["echo PREDICT_END", ""]))
            if args.reject_saber:
                commands = ["waitMsec 2000", "echo PREDICT_START", "_impulse2", "waitMsec 1600"]
                if i == args.clients:
                    commands += ["echo DENIED_SWING", "set in_presentationViewProbeAttack 1", "waitMsec 1500",
                                 "set in_presentationViewProbeAttack 0", "waitMsec 1700", "echo RETRY_SWING",
                                 "set in_presentationViewProbeAttack 1", "waitMsec 160",
                                 "set in_presentationViewProbeAttack 0", "waitMsec 2500"]
                (game / "actions.cfg").write_text("\n".join(commands + ["echo PREDICT_END", ""]))
            if args.reject_input:
                commands = ["waitMsec 2000", "echo PREDICT_START", "_impulse1", "waitMsec 1500"]
                for attempt in ("DENIED", "RETRY"):
                    commands += [f"echo INPUT_{attempt}", "set in_movementProbe _moveUp",
                                 "set in_presentationViewProbeAttack 1",
                                 "waitMsec 950" if attempt == "DENIED" else "waitMsec 130",
                                 f"echo RELEASE_{attempt}",
                                 "set in_presentationViewProbeAttack 0", "waitMsec 420",
                                 'set in_movementProbe ""', "waitMsec 2200"]
                (game / "actions.cfg").write_text("\n".join(commands + ["echo PREDICT_END", ""]))
            if args.expiry:
                commands = ["waitMsec 2000", "echo PREDICT_START", "_impulse56", "waitMsec 1000",
                            "set in_movementProbe _forward", "waitMsec 260", 'set in_movementProbe ""',
                            f"waitMsec {5000 * (args.expiry + 1)}", "set in_movementProbe _back",
                            "waitMsec 260", 'set in_movementProbe ""', "waitMsec 1400", "echo PREDICT_END", ""]
                (game / "actions.cfg").write_text("\n".join(commands))
            if args.reject:
                (game / "actions.cfg").write_text("waitMsec 2000\necho PREDICT_START\n_impulse56\nwaitMsec 1800\n"
                                                  "_impulse56\nwaitMsec 1400\necho PREDICT_END\n")
            if args.sentry:
                weapon = "_impulse8" if args.sentry == "destroy" and i == 2 else "_impulse1"
                commands = ["waitMsec 2000", "echo PREDICT_START", weapon, "waitMsec 1500"]
                if i == 1:
                    (game / "sentry.cfg").write_text("waitMsec 100\nexec sentry.cfg\n")
                    delay = {"expiry": 69000, "exhaust": 14500, "destroy": 5500}.get(args.sentry, 2000)
                    commands.extend(["exec sentry.cfg", "use_sentry", f"waitMsec {delay}", "use_sentry",
                                     "waitMsec 2500", "disconnect"])
                elif args.sentry == "destroy":
                    commands.extend(["waitMsec 500", "set in_presentationViewProbeAttack 1", "waitMsec 96",
                                     "set in_presentationViewProbeAttack 0", "waitMsec 6900"])
                elif args.sentry == "exhaust":
                    # Keep the second player alive through the full retail magazine.
                    commands.extend(["waitMsec 1700", "use_bacta"] * 9)
                elif args.sentry == "expiry":
                    commands.append("waitMsec 68000")
                commands += ["waitMsec 5800", "echo PREDICT_END"]
                (game / "actions.cfg").write_text("\n".join(commands + [""]))
            if args.binoculars:
                commands = ["waitMsec 2000", "echo PREDICT_START", "_impulse2", "waitMsec 1300",
                            "use_electrobinoculars", "waitMsec 1000", "_impulse1", "waitMsec 1300",
                            "use_electrobinoculars", "waitMsec 1400", "use_electrobinoculars",
                            "waitMsec 1000", "use_electrobinoculars", "waitMsec 1400", "_impulse3",
                            "waitMsec 1400", "set in_presentationViewProbeZoom 1", "waitMsec 600",
                            "set in_presentationViewProbeZoom 0", "waitMsec 800", "use_electrobinoculars",
                            "waitMsec 1050", "echo PREDICT_END"]
                if args.academy_contact:
                    # Zoom with the starting saber, switch to pistol while zoomed, toggle twice.
                    commands = ["waitMsec 2200", "echo PREDICT_START", "use_electrobinoculars",
                                "waitMsec 1500", "_impulse0", "waitMsec 1500", "use_electrobinoculars",
                                "waitMsec 1500", "use_electrobinoculars", "waitMsec 1300", "echo PREDICT_END"]
                if args.binoculars == "selector":
                    commands = ["set cg_hudStyle classic", "waitMsec 2200", "echo PREDICT_START",
                                "invnext", "waitMsec 550", "invnext", "waitMsec 550",
                                "invprev", "waitMsec 550", "invprev", "waitMsec 550",
                                'screenshot "screenshots/academy-selector.png"', "waitMsec 550", "invuse",
                                "waitMsec 1500", "_impulse0", "waitMsec 1500", "invuse",
                                "waitMsec 1500", "invuse", "waitMsec 1300", "echo PREDICT_END"]
                (game / "actions.cfg").write_text("\n".join(commands + [""]))
            if args.scope:
                commands = ["waitMsec 2000", "echo PREDICT_START", "_impulse3", "waitMsec 1400",
                            "set in_presentationViewProbeZoom 1", "waitMsec 600", "set in_presentationViewProbeZoom 0",
                            "waitMsec 200", "set in_presentationViewProbeAttack 1", "waitMsec 900",
                            "set in_presentationViewProbeAttack 0", "waitMsec 1700", "set in_presentationViewProbeAttack 1",
                            "waitMsec 450", "set in_movementProbe _forward", "set in_presentationViewProbeAttack 0",
                            "waitMsec 250", 'set in_movementProbe ""', "waitMsec 1400", "echo PREDICT_END", ""]
                (game / "actions.cfg").write_text("\n".join(commands))
            if args.rocket:
                commands = ["waitMsec 2000", "echo PREDICT_START"]
                if i == 2:
                    commands.extend(["_impulse8", "waitMsec 1800", "echo AIM_START", "set in_presentationViewProbeZoom 1",
                                     f"waitMsec {args.rocket}", "echo AIM_RELEASE", "set in_presentationViewProbeZoom 0",
                                     "waitMsec 2400"])
                (game / "actions.cfg").write_text("\n".join(commands + ["echo PREDICT_END", ""]))
            if args.empty:
                commands = ["waitMsec 2000", "echo PREDICT_START"]
                if i == args.clients:
                    if i == 2:
                        commands += ["set in_movementProbe _moveRight", "waitMsec 320", 'set in_movementProbe ""',
                                     "waitMsec 700"]
                    commands += [f"_impulse{args.empty}", "waitMsec 1500"]
                    for index in range(5 if args.empty == 10 else 10):
                        if args.last_alt and index == 9:
                            commands += ["set in_presentationViewProbeZoom 1", "waitMsec 320",
                                         "set in_presentationViewProbeZoom 0", "waitMsec 1300"]
                            break
                        commands += ["set in_presentationViewProbeAttack 1",
                                     "waitMsec 600" if args.empty == 9 else "waitMsec 90",
                                     "set in_presentationViewProbeAttack 0", "waitMsec 1300"]
                    commands += ["waitMsec 1400", "set in_presentationViewProbeAttack 1", "waitMsec 90",
                                 "set in_presentationViewProbeAttack 0", "waitMsec 1300"]
                (game / "actions.cfg").write_text("\n".join(commands + ["echo PREDICT_END", ""]))
            if args.death_packs:
                (game / "actions.cfg").write_text(
                    "waitMsec 2000\necho PREDICT_START\n_impulse11\nwaitMsec 1500\n"
                    "set in_presentationViewProbeAttack 1\nwaitMsec 90\nset in_presentationViewProbeAttack 0\n"
                    "waitMsec 1800\nkill\nwaitMsec 3500\necho PREDICT_END\n")
            if args.packs:
                commands = ["waitMsec 2000", "echo PREDICT_START"]
                if i == args.clients:
                    commands.extend(["_impulse11", "waitMsec 1500"])
                    for _ in range(5):
                        commands.extend(["set in_presentationViewProbeAttack 1", "waitMsec 90",
                                         "set in_presentationViewProbeAttack 0", "waitMsec 1400"])
                    if args.clients == 2:
                        # Packs deflected off the other player can land beside the thrower.
                        # Clear the blast before testing the living player's replacement weapon.
                        commands.extend(["set in_movementProbe _moveRight", "waitMsec 450",
                                         'set in_movementProbe ""', "waitMsec 1200"])
                    commands.extend(["_impulse1", "waitMsec 1500", "_impulse11", "waitMsec 1500",
                                     "set in_presentationViewProbeAttack 1", "waitMsec 90",
                                     "set in_presentationViewProbeAttack 0", "waitMsec 900",
                                     "set in_presentationViewProbeZoom 1", "waitMsec 90",
                                     "set in_presentationViewProbeZoom 0", "waitMsec 2100",
                                     "set in_presentationViewProbeAttack 1", "waitMsec 90",
                                     "set in_presentationViewProbeAttack 0", "waitMsec 1200"])
                (game / "actions.cfg").write_text("\n".join(commands + ["echo PREDICT_END", ""]))
            if args.deploy:
                commands = ["waitMsec 2000", "echo PREDICT_START"]
                if i == 2:
                    commands.extend(["set in_movementProbe _moveRight", "waitMsec 320", 'set in_movementProbe ""',
                                     "waitMsec 700"])
                for slot in ((9, 11, 10) if i == args.clients else ()):
                    commands.extend([f"_impulse{slot}", "waitMsec 1500"])
                    for button in ("Attack", "Zoom"):
                        probe = "in_presentationViewProbe" + button
                        commands.extend([f"set {probe} 1", "waitMsec 540" if slot == 9 else "waitMsec 90",
                                         f"set {probe} 0", "waitMsec 1800"])
                (game / "actions.cfg").write_text("\n".join(commands + ["waitMsec 1800", "echo PREDICT_END", ""]))
            if args.bolt_hit:
                commands = ["waitMsec 2000", "echo PREDICT_START", "_impulse0", "waitMsec 1300"]
                if i == 2:
                    # Face the standing player's torso from a crouch on the opposite spawn.
                    commands += ["set in_movementProbe _moveDown", "waitMsec 650",
                                 "set in_presentationViewProbeAttack 1", "waitMsec 60",
                                 "set in_presentationViewProbeAttack 0"]
                    if args.capture_bolts:
                        # Capture the local bolt before waiting for a snapshot.
                        commands += ['screenshot "screenshots/close-bolt.png"']
                    commands += ["waitMsec 1100", "echo PREDICT_END"]
                (game / "actions.cfg").write_text("\n".join(commands + [""]))
            if args.arsenal:
                commands = ["waitMsec 2000", "echo PREDICT_START"]
                if args.retail_selection:
                    # Equip then toggle before leaving the saber for the first shot.
                    commands.extend(["weapon 1", "waitMsec 1500", "weapon 1", "waitMsec 1500"])
                for slot, alt, *_ in ARSENAL:
                    select = f"_impulse{slot}"
                    if args.retail_selection:
                        number = {0: 2, 1: 3, 3: 4, 4: 5, 5: 6, 6: 7, 7: 8, 8: 9}[slot]
                        select = f"weapon {number}"
                    probe = "in_presentationViewProbe" + ("Zoom" if alt else "Attack")
                    commands += [select, "waitMsec 1100", f"set {probe} 1", "waitMsec 60",
                                 f"set {probe} 0"]
                    if args.capture_bolts and slot in (0, 1, 4, 5, 6):
                        commands += [f'screenshot "screenshots/bolt-{slot}-{alt}.png"', "waitMsec 1350"]
                    else:
                        commands.append("waitMsec 1350")
                (game / "actions.cfg").write_text("\n".join(commands + ["echo PREDICT_END", ""]))
            if args.charge and i < args.clients:
                observer = "waitMsec 2000\necho PREDICT_START\n"
                if args.capture_bolts:
                    # Leave the firing lane clear long enough to receive a flight snapshot.
                    observer += 'set in_movementProbe _moveDown\n'
                (game / "actions.cfg").write_text(observer)
            if args.charge and i == args.clients:
                commands = ["waitMsec 2000", "echo PREDICT_START"]
                for slot, trigger in ((0, "Zoom"), (4, "Attack"), (6, "Zoom")):
                    probe = "in_presentationViewProbe" + trigger
                    capture = args.capture_bolts and slot == 0
                    commands += [f"_impulse{slot}", "waitMsec 1400", f"set {probe} 1",
                                 "waitMsec 1200" if capture else "waitMsec 870", f"set {probe} 0"]
                    if capture:
                        commands += ["waitMsec 28", 'screenshot "screenshots/mpcharge.png"']
                    commands += ["waitMsec 1300"]
                (game / "actions.cfg").write_text("\n".join(commands + ["echo PREDICT_END", ""]))
            if args.respawn:
                (game / "actions.cfg").write_text(
                    "waitMsec 2000\necho PREDICT_START\n_impulse59\nwaitMsec 600\n_impulse56\nwaitMsec 600\nkill\nwaitMsec 4500\n"
                    "set in_presentationViewProbeAttack 1\nset in_movementProbe _moveUp\nwaitMsec 1100\n"
                    "set in_presentationViewProbeAttack 0\nwaitMsec 240\nset in_movementProbe \"\"\n"
                    "waitMsec 2000\necho PREDICT_END\n")
            if args.reconnect and i != args.clients:
                # The third client releases follow from standing and crouched players.
                pose = "set in_movementProbe _moveDown\n" if i == 2 else ""
                (game / "actions.cfg").write_text("waitMsec 2000\necho PREDICT_START\n" + pose)
            if args.reconnect and i == args.clients:
                original, rejoined = reconnect_bodies(args.academy_contact)
                # Gate the two manual releases independently. Entering spectator
                # mode and reconnecting can also release a followed camera.
                for step in range(3):
                    (game / f"camera{step}.cfg").write_text(f"waitMsec 100\nexec camera{step}.cfg\n")
                (game / "actions.cfg").write_text(
                    "waitMsec 2000\necho PREDICT_START\n_impulse56\nwaitMsec 900\n"
                    "set ui_spectate Spectate\nwaitMsec 9500\nopenq4_reportMPState\n"
                    "echo CAMERA_READY\nexec camera0.cfg\n"
                    "set ui_spectate Play\nwaitMsec 5000\nopenq4_reportMPState\n"
                    f"set model {rejoined[0]}\nset g_autoExecAfterMapLoad rejoined.cfg\nreconnect\n")
                (game / "rejoined.cfg").write_text(
                    "waitMsec 2500\nopenq4_reportMPState\necho PREDICT_END\n")
            if args.hud:
                prefix = f"mp-{args.hud}"
                commands = ["set cg_hudStyle classic", "waitMsec 2000", "echo PREDICT_START",
                            "set d_predictionLog 1", "d_predictionLog", "waitMsec 8500", "say JKX", "waitMsec 600", f'screenshot "screenshots/{prefix}-hud.png"',
                            "testScoreboard 3000", "waitMsec 1200", f'screenshot "screenshots/{prefix}-board.png"',
                            "waitMsec 2300", "set ui_hudScale 1.25", "waitMsec 600", f'screenshot "screenshots/{prefix}-scale.png"',
                            "set ui_hudScale 1", "set cg_hudStyle stock", "waitMsec 700",
                            f'screenshot "screenshots/{prefix}-stock.png"', "set cg_hudStyle classic", "waitMsec 1200",
                            "echo PREDICT_END", ""]
                (game / "hud_gate.cfg").write_text("waitMsec 500\nexec hud_gate.cfg\n")
                (game / "hud_gate.ready").write_text("\n".join(commands[3:]))
                (game / "actions.cfg").write_text("\n".join(commands[:3] + ["exec hud_gate.cfg", ""]))
            if args.academy_stores:
                commands = ["waitMsec 3000", "echo PREDICT_START", "set in_movementProbe _forward",
                            "waitMsec 610", 'set in_movementProbe ""', "waitMsec 1000"]
                for slot in (3, 6, 8, 10, 9):
                    commands.extend([f"_impulse{slot}", "waitMsec 1700", "set in_presentationViewProbeAttack 1",
                                     "waitMsec 125", "set in_presentationViewProbeAttack 0", "waitMsec 1400"])
                    if slot in (6, 8):
                        commands.extend(["set in_presentationViewProbeZoom 1", "waitMsec 870",
                                         "set in_presentationViewProbeZoom 0", "waitMsec 1400"])
                commands.extend(["waitMsec 2500", "set in_presentationViewProbeZoom 1", "waitMsec 6200",
                                 "set in_presentationViewProbeZoom 0", "waitMsec 2900"])
                (game / "actions.cfg").write_text("\n".join(commands + ["echo PREDICT_END", ""]))
            if args.academy_pickup:
                (game / "actions.cfg").write_text(
                    "waitMsec 3000\necho PREDICT_START\n_impulse1\nwaitMsec 1800\n"
                    "set in_presentationViewProbeAttack 1\nwaitMsec 350\n"
                    "set in_presentationViewProbeAttack 0\nwaitMsec 1000\necho PREDICT_END\n")
            if (args.trick or args.charge or args.academy_pickup or (args.contact and args.academy_contact)
                    or (args.binoculars == "pickup" and not args.academy_contact)):
                # The initial Force prompt owns attack/zoom and may hold the client as a spectator.
                # Keep the assigned side in Team DM. Switching sides discards the first rifle grant.
                join = "set ui_spectate Play" if args.academy_pickup else "team free"
                script = game / "actions.cfg"
                setup = (f"waitMsec 1600\nforceMenu commit\n{join}\nwaitMsec 4000\n"
                         "forceMenu commit\nopenq4_reportMPState\n")
                script.write_text(setup + script.read_text())
            appearance = {"model": ("Tavion/default", "Morgan/default_mp")[i-1]} if args.outcast_models else {}
            if args.reconnect and i == args.clients:
                appearance = {"model": original[0]}
            if args.appearance_swap and i == 1:
                (game / "actions.cfg").write_text("waitMsec 2000\necho PREDICT_START\n" + deferred_model_gate(game))
            if args.appearance_swap and i == 2:
                appearance = {"model": "kyle"}
                (game / "actions.cfg").write_text(
                    'waitMsec 2000\necho PREDICT_START\nwaitMsec 3500\nset in_movementProbe _forward\n'
                    'waitMsec 180\nset model Morgan/default_mp\n' + running_model_gate(game) +
                    'set in_movementProbe ""\nwaitMsec 1800\necho PREDICT_END\n')
            if args.outcast_teams:
                # The team selection must override both the FFA body and the opposite requested color.
                appearance = dict(model="kyle", team_model=("Tavion/blue", "Morgan/red")[i-1],
                                  ui_team=("Marine", "Strogg")[i-1])
                (game / "actions.cfg").write_text("waitMsec 2000\necho PREDICT_START\nwaitMsec 2500\necho PREDICT_END\n")
            if args.private_duel:
                # Academy FFA starts armed with a saber. Outcast uses slot 2.
                equip = "" if args.academy_contact else "_impulse2\n"
                (game / "challenge.cfg").write_text("waitMsec 100\nexec challenge.cfg\n")
                (game / "actions.cfg").write_text(
                    "waitMsec 2000\n" + equip + "waitMsec 1500\necho PREDICT_START\n"
                    "exec challenge.cfg\necho PREDICT_END\n")
            proc, path = launch(args, role, dict(appearance, net_port=28990+i, ui_name=role, ui_spectate="Play",
                                d_saberBattleLog=int(args.guard in ("mutual", "flash") or args.shock_respawn),
                                net_forceLatency=args.latency, net_forceJitter=args.jitter,
                                net_forceDrop=args.drop, net_forceSeed=40708,
                                g_autoExecAfterMapLoad="actions.cfg", g_autoExecAfterMapLoadDelayMs=500),
                                ["+connect", "127.0.0.1:28990"])
            jobs.append(proc)
            # Academy Grip waits 18 simulation seconds after each cold map load
            # for overhealth decay. Keep startup latency out of the cast checks.
            cold_start = args.hud or args.outcast_teams or (args.academy_contact and (args.grip or args.private_duel))
            wait(proc, path, "PREDICT_START", timeout=420 if cold_start else 60, server=server)
            if args.appearance_swap and i == 2:
                continue_after_swap(proc, path, server)
            if args.bacta and i == 1:
                # The spectator also has 100 HP. Require the pickup life to lose spawn overhealth.
                wait(server, log, re.compile(
                    r"JKX_MEDPAC_PICKUP slot=0 life=(\d+)\b[\s\S]*?JKX_MOVE client=0 life=\1 .*?hp=100\b"))
        if args.private_duel:
            check_private_duel(jobs[-2:], server, args.private_duel_exit)
            return
        if args.grip_absorb:
            victim = OUT / "client1/jkx"
            pending = victim / "pending.cfg"
            pending.write_text("force_absorb\nwaitMsec 100\nexec recast.cfg\n")
            (victim / "recast.cfg").write_text("waitMsec 100\nexec recast.cfg\n")
            pending.replace(victim / "absorb.cfg")
            wait(server, log, re.compile(r"JKX_MOVE client=0 .*?replay=0 .*? energy=74\b"))
            # Keep pressing through cancellation and the recheck. Waiting
            # for the owner's marker proves the initial attempt took place.
            cast = game / "pending.cfg"
            cast.write_text("waitMsec 400\nset in_forceProbe 1\nwaitMsec 1600\necho GRIP_HELD\n"
                            "waitMsec 2400\nset in_forceProbe 0\nwaitMsec 1500\n")
            cast.replace(game / "absorb.cfg")
            wait(proc, path, "GRIP_HELD", server=server)
            if "JKX_GRIP slot=1 " in log.read_text(errors="replace"):
                raise RuntimeError("Academy Grip began through active Absorb")
            pending.write_text("force_absorb\nwaitMsec 480\nforce_absorb\nwaitMsec 2000\n")
            pending.replace(victim / "recast.cfg")
            wait(jobs[1], victim / "logs/prediction.log", "PREDICT_END", server=server)
        if args.seeing:
            viewer = OUT / "client1/jkx"
            wait(jobs[1], viewer / "logs/prediction.log", "JKX_TRICK_VIEW slot=1 viewer=0 hidden=1", server=server)
            pending = viewer / "pending.cfg"
            pending.write_text("force_seeing\nwaitMsec 500\nforce_seeing\nwaitMsec 2200\nforce_seeing\nwaitMsec 700\n")
            pending.replace(viewer / "seeing.cfg")
            wait(jobs[1], viewer / "logs/prediction.log", "PREDICT_END", server=server)
        if args.academy_stores:
            wait(proc, path, "PREDICT_END", server=server)
            check_stores(log, path)
            for record in (log, path):
                data = record.read_text(errors="replace")
                releases = re.findall(r"JKX_SHOT slot=0 frame=(\d+) weapon=8 alt=1 cost=2 remaining=3 ", data)
                poses = re.findall(r"JKX_FIRE_POSE slot=0 frame=(\d+) weapon=8 alt=1 replay=0", data)
                if len(releases) != 1 or poses != releases:
                    raise RuntimeError(f"Academy alternate release or pose mismatch {releases}, {poses}")
                charge = re.search(r"JKX_TRIGGER slot=0 frame=(\d+) weapon=8 ammo=5 .*?charge=\d+", data)
                if not charge or (int(releases[0]) - int(charge[1])) * 16 < 750:
                    raise RuntimeError(f"Academy alternate fired before release on {record}")
                charges = re.findall(r"JKX_TRIGGER slot=0 frame=(\d+) weapon=9 ammo=3 .*?charge=\d+", data)
                shots = re.findall(r"JKX_SHOT slot=0 frame=(\d+) weapon=9 alt=1 cost=1 remaining=2 ", data)
                if not charges or len(shots) != 1 or (int(shots[0]) - int(charges[0])) * 16 <= 5000:
                    raise RuntimeError(f"Academy thermal hold not sustained on {record}: {charges[:1]}, {shots}")
            check_thermal(log, (path,))
            check_mounts(log, (path,), 1)
            held = re.findall(r"JKX_THERMAL_SHOT \d+ 1 (\d+) ", log.read_text(errors="replace"))
            if len(held) != 1 or int(held[0]) <= 5000:
                raise RuntimeError(f"Academy thermal released prematurely: {held}")
            return
        if args.academy_pickup:
            wait(proc, path, "PREDICT_END", server=server)
            for record in (log, path):
                text = record.read_text(errors="replace")
                shot = re.search(r"JKX_SHOT slot=0 frame=\d+ weapon=1 alt=0 cost=(\d+) remaining=(\d+)", text)
                if not shot or sum(map(int, shot.groups())) != 200:
                    raise RuntimeError(f"Team rifle grant should yield 200 before firing, got {shot} in {record}")
                if record == path:
                    check_pickup_joints(text)
                print(record.name, shot.group())
            return
        if args.hud:
            for i in range(1, args.clients+1):
                gate = OUT / f"client{i}/jkx/hud_gate.cfg"
                gate.with_suffix(".ready").replace(gate)
            for i in range(1, args.clients+1):
                wait(jobs[i], OUT / f"client{i}/jkx/logs/prediction.log", "PREDICT_END", server=server)
            for i in range(1, args.clients+1):
                log = OUT / f"client{i}/jkx/logs/prediction.log"
                data = log.read_text(errors="replace")
                # Classic samples every 30 game frames. A stalled capture can skip
                # all those draw frames even when the command queue has finished.
                deadline = time.monotonic() + 20
                stock = f"Wrote screenshots/mp-{args.hud}-stock.png"
                while (stock in data and f"JKX_MP_HUD local={i-1} " not in data.split(stock)[-1]
                       and time.monotonic() < deadline and jobs[i].poll() is None):
                    time.sleep(0.25)
                    data = log.read_text(errors="replace")
                if args.hud_arena:
                    if f"Map: {arena_name}\n" not in data or (not args.hud_only and
                            f"LightGrid setup for maps/{arena_name} used packed data" not in data):
                        raise AssertionError(f"Staged arena or grid not loaded: {log}")
                    if args.hud_only and ("Renderer API: vulkan" not in data or
                                          "RETAINED_GUI_LOADED guis/hud/status_" not in data):
                        raise AssertionError(f"Missing Vulkan retained HUD: {log}")
                check_hud(data, i-1, args.clients, args.hud)
            return
        if args.sentry:
            game = OUT / "client1/jkx"
            pending = game / "pending.cfg"
            pending.write_text("echo SENTRY_START\n")
            pending.replace(game / "sentry.cfg")
        if args.bacta:
            victim = OUT / "client1/jkx"
            pending = victim / "pending.cfg"
            pending.write_text("echo BACTA_START\n")
            pending.replace(victim / "bacta.cfg")
            wait(jobs[1], victim / "logs/prediction.log", "PREDICT_END", server=server)
        if args.guard in ("mutual", "flash"):
            for peer in ("client1", "client2"):
                pending = OUT / peer / "jkx/pending.cfg"
                pending.write_text("echo MUTUAL_START\n")
                pending.replace(pending.with_name("mutual.cfg"))
        if args.crossing:
            victim = OUT / "client1/jkx"
            pending = victim / "pending.cfg"
            # The two opposing spawns share a platform that extends west of both.
            positions = re.findall(r"JKX_MOVE client=0 .* yaw=(\S+)", log.read_text(errors="replace"))
            west, east = ("_moveLeft", "_moveRight") if float(positions[-1]) > 0 else ("_moveRight", "_moveLeft")
            # Release both command queues together so log polling latency cannot
            # change which leg crosses the target. Leave time to receive the strafe.
            runup, delay = (450, 1160) if args.crossing == "return" else (700, 230)
            pending.write_text(f'set in_movementProbe {west}\nwaitMsec {runup}\nset in_movementProbe ""\n'
                               f'waitMsec {delay}\nset in_movementProbe {east}\nwaitMsec 850\n'
                               'set in_movementProbe ""\nwaitMsec 500\n')
            release = OUT / "client2/jkx/pending.cfg"
            release.write_text("echo CROSSING_START\n")
            pending.replace(victim / "crossing.cfg")
            release.replace(release.with_name("crossing.cfg"))
        if args.getup:
            victim = OUT / "client1/jkx"
            # Keep forward held until the server accepts the shove. First-use
            # effects can stall a caster between prediction and transmission.
            def release_input(profile, name, commands):
                pending = profile / "pending.cfg"
                pending.write_text(commands)
                pending.replace(profile / name)

            for name in ("recover.cfg", "attack.cfg"):
                (victim / name).write_text(f"waitMsec 16\nexec {name}\n")
            release_input(victim, "approach.cfg", "set in_movementProbe _forward\nexec recover.cfg\n")
            wait(server, log, re.compile(r"JKX_GAIT slot=0 time=\d+ forward=127 right=0 ground=1 "),
                 timeout=15, poll_interval=0.016)
            release_input(OUT / "client2/jkx", "approach.cfg", "_impulse54\nwaitMsec 5300\n")
            wait(server, log, "JKX_SHOVE slot=1 target=0 pull=0", timeout=15, poll_interval=0.016)
            recover = "_moveUp" if args.getup == "force" else '""'
            release_input(victim, "recover.cfg", f"set in_movementProbe {recover}\nexec attack.cfg\n")
            wait(server, log, "JKX_GETUP slot=0 time=", timeout=10, poll_interval=0.016)
            release_input(victim, "attack.cfg",
                          'set in_movementProbe ""\nset in_presentationViewProbeAttack 1\nwaitMsec 120\n'
                          'set in_presentationViewProbeAttack 0\nwaitMsec 1800\n'
                          'set in_presentationViewProbeAttack 1\nwaitMsec 300\n'
                          'set in_presentationViewProbeAttack 0\nwaitMsec 1200\n')
            wait(jobs[1], victim / "logs/prediction.log", "PREDICT_END", server=server)
        if args.disarm:
            victim = OUT / "client1/jkx"
            pending = victim / "pending.cfg"
            pending.write_text('waitMsec 1600\nset in_movementProbe _forward\nwaitMsec 900\n'
                               'set in_movementProbe ""\nwaitMsec 2000\nset in_presentationViewProbeAttack 1\n'
                               'waitMsec 250\nset in_presentationViewProbeAttack 0\n')
            pending.replace(victim / "approach.cfg")
        if args.shock_respawn:
            victim = OUT / "client1/jkx"
            wait(server, log, "JKX_SHOCK slot=1 target=0", server=server)
            pending = victim / "pending.cfg"
            pending.write_text("waitMsec 5600\nset in_presentationViewProbeAttack 1\nwaitMsec 500\n"
                               "set in_presentationViewProbeAttack 0\nwaitMsec 2200\n")
            pending.replace(victim / "revive.cfg")
            wait(jobs[1], victim / "logs/prediction.log", "PREDICT_END", server=server)
        if args.recovery:
            victim = OUT / "client1/jkx"
            wait(server, log, "JKX_SHOCK slot=1 target=0", server=server)
            pending = victim / "pending.cfg"
            sequence = "waitMsec 2300\n_impulse57\n"
            if args.academy_contact:
                sequence += "waitMsec 3500\n"
            else:
                sequence += ("waitMsec 1200\n_impulse56\nwaitMsec 500\n"
                             "_impulse56\nwaitMsec 1500\n_impulse56\nwaitMsec 1400\n")
            pending.write_text(sequence)
            pending.replace(victim / "heal.cfg")
        if args.reciprocal:
            victim = OUT / "client1/jkx"
            wait(proc, path, "PREDICT_START", server=server)
            for index, directory in enumerate((victim, game), 1):
                delay = 50 if index == args.reciprocal else 130
                pending = directory / "pending.cfg"
                pending.write_text(f"waitMsec {delay}\nset in_forceProbe 1\nwaitMsec 4600\nset in_forceProbe 0\nwaitMsec 3500\n")
                pending.replace(directory / "reply.cfg")
            wait(jobs[1], victim / "logs/prediction.log", "PREDICT_END", server=server)
        if args.escape:
            victim = OUT / "client1/jkx"
            wait(jobs[1], victim / "logs/prediction.log", "JKX_HAND slot=1 pose=BOTH_FORCEGRIP_HOLD", server=server)
            pending = victim / "pending.cfg"
            pending.write_text("_impulse54\nwaitMsec 3000\n")
            pending.replace(victim / "escape.cfg")
        if args.reconnect:
            wait(proc, path, "CAMERA_READY", server=server)
            for target, crouched, eye in ((0, 0, 60), (1, 1, 36)):
                offset = log.stat().st_size
                pending = game / "pending.cfg"
                pending.write_text(f"follow {target}\nwaitMsec 850\nfollow free\nwaitMsec 850\n"
                                   f"echo CAMERA_DONE_{target}\nexec camera{target + 1}.cfg\n")
                pending.replace(game / f"camera{target}.cfg")
                wait(proc, path, f"CAMERA_DONE_{target}", server=server)
                with log.open("rb") as stream:
                    stream.seek(offset)
                    window = stream.read().decode(errors="replace")
                expected = f"JKX_FREEFLY slot=2 target={target} crouched={crouched} eye={eye} "
                if expected not in window:
                    raise RuntimeError(f"Missing manual spectator release {expected}")
            # The observer never disconnects. Check the same slot on that
            # peer, the authority and the rejoining client across map inits.
            media_offsets = {}
            for peer in (log, path, OUT / "client1/jkx/logs/prediction.log"):
                with peer.open("rb") as stream:
                    check_reconnect_body(peer, stream.read().decode(errors="replace"), original)
                    if peer != log:
                        media_offsets[peer] = stream.tell()
            pending.write_text("waitMsec 100\n")
            pending.replace(game / "camera2.cfg")
        if args.lock == "disconnect":
            survivor = OUT / "client1/jkx"
            local = survivor / "logs/prediction.log"
            wait(proc, path, "JKX_LOCK slot=1 ", timeout=90, server=server)
            wait(jobs[1], local, "JKX_LOCK slot=0 ", server=server)
            pending = game / "pending.cfg"
            pending.write_text("set in_presentationViewProbeAttack 0\nset g_autoExecAfterMapLoad rejoined.cfg\nreconnect\n")
            pending.replace(game / "depart.cfg")
            wait(proc, path, "REJOINED", server=server)
            # Duel forfeits enter game review. Wait for the new playable life
            # before sending input, since spectators only cycle cameras.
            end = time.monotonic() + 60
            while time.monotonic() < end:
                joined = log.read_text(errors="replace").split("client 1 connected.")
                if any(job.poll() is not None for job in jobs):
                    raise RuntimeError("Duel peer exited during game review")
                if len(joined) == 3 and all(re.search(
                        rf"JKX_MOVE client={slot} .*?z=192\.25 .*?hp=100", joined[-1]) for slot in (0, 1)):
                    break
                time.sleep(0.25)
            else:
                raise RuntimeError("Duel did not return to the arena after reconnect")
            pending = survivor / "pending.cfg"
            # Use Next Game (Escape) on the retained summary before checking input.
            pending.write_text('waitMsec 6500\nopenq4_retainedGui menu back 1\nopenq4_retainedGui menu back 0\n'
                               'waitMsec 500\necho SURVIVOR\nset in_movementProbe _back\nwaitMsec 250\n'
                               'set in_movementProbe ""\nwaitMsec 300\nset in_presentationViewProbeAttack 1\n'
                               'waitMsec 800\nset in_presentationViewProbeAttack 0\nwaitMsec 1500\n')
            pending.replace(survivor / "resume.cfg")
            wait(jobs[1], local, "PREDICT_END", server=server)
        elif args.lock:
            if args.lock == "push":
                wait(proc, path, "JKX_LOCK slot=1 ", timeout=90, server=server)
                # Send each edge through the regular buffered command path. Allow
                # enough simulation time for the server and client cooldowns.
                for step in range(3):
                    gate = game / f"lock{step or ''}.cfg"
                    following = game / f"lock{step + 1}.cfg"
                    following.write_text(f"waitMsec 100\nexec {following.name}\n")
                    pending = game / "pending.cfg"
                    pending.write_text('set in_movementProbe ""\nset in_presentationViewProbeAttack 0\n'
                                       "waitMsec 250\necho LOCK_FIRE\n_impulse54\n"
                                       f"waitMsec 100\nexec {following.name}\n")
                    pending.replace(gate)
                    end = time.monotonic() + 25
                    while time.monotonic() < end:
                        current = log.read_text(errors="replace")
                        times = re.findall(r"JKX_LOCK_PUSH slot=1 time=(\d+)", current)
                        ticks = re.findall(r"SABER_LOCK_TICK t=(\d+)", current)
                        if "JKX_UNLOCK slot=" in current or (
                                len(times) > step and ticks and int(ticks[-1]) >= int(times[-1]) + 2000):
                            break
                        time.sleep(0.1)
                    if "JKX_UNLOCK slot=" in current:
                        break
                    if len(times) <= step:
                        raise RuntimeError(f"No lock Push {step + 1}")
            wait(server, log, "JKX_UNLOCK slot=", timeout=105)
            for slot in (0, 1):
                for i in (1, 2):
                    wait(jobs[i], OUT / f"client{i}/jkx/logs/prediction.log", f"JKX_UNLOCK slot={slot} ", server=server)
            if args.lock != "timeout":
                wait(server, log, "until=0 rise=0", timeout=10)
                wait(jobs[1], OUT / "client1/jkx/logs/prediction.log", "until=0 rise=0", timeout=10, server=server)
        else:
            wait(proc, path, "PREDICT_END", timeout=105 if args.sentry == "expiry" else 60, server=server)
        budgets = [(int(bits), int(cap)) for bits, cap in re.findall(
            r"JKX_SNAPSHOT slot=\d+ bits=(\d+) capacity=(\d+)", log.read_text(errors="replace"))]
        if not budgets or any(bits <= 0 or bits > cap for bits, cap in budgets):
            raise RuntimeError("Missing or oversized player state")
        print("Largest player baseline in bits (used, available)", max(budgets))
        if args.idle_variation:
            check_idle_variation(log, path)
            return
        if args.gait_fix is not None:
            check_gait_fix(log, path, args.gait_fix)
            return
        if args.gesture:
            check_gestures(log, path, args.academy_contact)
            return
        if args.outcast_models or args.outcast_teams:
            if args.appearance_swap:
                drain_deferred_model(jobs, log, scoreboard=False)
            if args.outcast_teams:
                authority = log.read_text(errors="replace")
                check_arena_vitals(authority, args.clients)
                for slot in range(args.clients):
                    styles = re.findall(rf"JKX_STYLE_SPAWN slot={slot} life=\d+ style=(\d+) queue=(\d+)", authority)
                    if not styles or any(entry != ("1", "0") for entry in styles):
                        raise RuntimeError(f"Expected fresh Outcast fast stance on slot {slot}: {styles}")
            first, second = ("red", "blue") if args.outcast_teams else ("default", "default_mp")
            expected = ((f"mpbot_tavion_{first}_model", "jk2mp/voice/Tavion/death", "73"),
                        (f"mpbot_morgan_{second}_model", "jk2mp/voice/Morgan/death", "73"))
            for peer in (log, OUT / "client1/jkx/logs/prediction.log", OUT / "client2/jkx/logs/prediction.log"):
                data = peer.read_text(errors="replace")
                for slot, body in enumerate(expected):
                    choices = re.findall(rf"JKX_PLAYER_BODY slot={slot} model=(\S+) voice=(\S+) joints=(\d+)", data)
                    if not choices or choices[-1] != body:
                        raise RuntimeError(f"Outcast body on {peer} slot {slot}: {choices}, wanted {body}")
                    if args.appearance_swap and slot == 1:
                        check_body_swap(data, peer, body[0], "BOTH_RUN1")
                print("Outcast bodies and voices", peer, expected)
            if args.outcast_teams or args.appearance_swap:
                return
        if args.getup:
            authority = log.read_text(errors="replace")
            defender = (OUT / "client1/jkx/logs/prediction.log").read_text(errors="replace")
            caster = path.read_text(errors="replace")
            shoves = re.findall(r"JKX_SHOVE slot=1 target=0 pull=0 rank=3 counter=2 .* hand=1100 .* frame=(\d+)", authority)
            if len(shoves) != 1:
                raise RuntimeError(f"Expected a single knockdown {shoves}")
            start = int(shoves[0]) * 16 + 1104
            duration, rise, clip = (800, 300, "BOTH_FORCE_GETUP_B1") if args.getup == "force" else (600, 200, "BOTH_FORCE_GETUP_B3")
            end = start + (duration // 16 + 1) * 16
            for data in (authority, defender, caster):
                for pose in ("BOTH_KNOCKDOWN1", clip):
                    if f"JKX_HAND slot=0 pose={pose} legs={pose}" not in data:
                        raise RuntimeError(f"Missing full-body {pose}")
            for data in (authority, defender):
                transitions = re.findall(r"JKX_GETUP slot=0 time=(\d+) until=(\d+) rise=(\d+)", data)
                if transitions != [(str(start), str(start + duration), str(rise)), (str(end), "0", "0")]:
                    raise RuntimeError(f"Wrong recovery timing {transitions}, expected {start}..{end}")
                blocked = re.findall(r"JKX_GETUP_BLOCK slot=0 time=(\d+)", data)
                cuts = re.findall(r"JKX_CUT slot=0 frame=(\d+) .* phase=2 ", data)
                if not any(start <= int(t) < end for t in blocked) or not cuts or int(cuts[0]) * 16 < end:
                    raise RuntimeError(f"Attack arbitration {blocked} {cuts[:1]}")
            print(clip, start, end, "rise", rise)
            return
        if args.disarm:
            authority = log.read_text(errors="replace")
            defender = (OUT / "client1/jkx/logs/prediction.log").read_text(errors="replace")
            caster = path.read_text(errors="replace")
            launches = re.findall(r"JKX_LAUNCH_ITEM slot=0 item=(\d+) weapon=1 offset=24\.00 speed=500\.00 "
                                  r"pitch=0 roll=-90 until=(\d+) time=(\d+)", authority)
            if (len(launches) != 1 or int(launches[0][1]) - int(launches[0][2]) != 1500
                    or f"owned=0 item={launches[0][0]} time={launches[0][2]}" not in authority
                    or "JKX_LAUNCH_ITEM " in defender + caster):
                raise RuntimeError(f"Incorrect server-only pull launch {launches}")
            reserve = 100 if args.academy_contact else 300
            pickups = re.findall(r"JKX_RECLAIM slot=1 weapon=1 before=(\d+) reserve=(\d+) ", authority)
            if ("JKX_SHOVE slot=1 target=0 pull=1 rank=3 counter=2" not in authority
                    or authority.count("JKX_DISARM ") != 1 or authority.count("JKX_RECLAIM ") != 1
                    or f"JKX_DISARM slot=0 weapon=1 count=100 reserve={reserve - 100} owned=0 " not in authority
                    or not pickups or not reserve - 10 <= int(pickups[0][0]) < reserve
                    or int(pickups[0][1]) != min(300, int(pickups[0][0]) + 100)
                    or re.search(r"JKX_(DISARM|RECLAIM) ", defender + caster)):
                raise RuntimeError(f"Incorrect server-only disarm or pickup {re.findall('JKX_(?:DISARM|RECLAIM|SHOVE) .*', authority)}")
            # CG_OutOfAmmoChange scans downward. Academy's old Bryar shares
            # the exhausted E-11 reserve, leaving the concussion rifle next.
            replacement = "14" if args.academy_contact else "7"
            for data in (authority, defender):
                fired = set(re.findall(r"JKX_TRIGGER slot=0 frame=\d+ weapon=(\d+) ", data))
                if fired != {replacement}:
                    raise RuntimeError(f"Disarmed player fired {fired} instead of slot {replacement}")
            for data in (authority, caster):
                ammo = re.findall(r"JKX_RESERVE slot=1 .*? ammo=(\d+) ", data)
                if not ammo or ammo[-1] != pickups[0][1] or min(map(int, ammo)) >= reserve:
                    raise RuntimeError(f"Disarmer reserve failed to reconcile {ammo[-2:]}")
            print(f"One E-11 disarm and pickup, server and defender fired slot {replacement}")
            return
        if args.expiry:
            samples = []
            for trace in (log, path):
                data = trace.read_text(errors="replace")
                casts = re.findall(r"JKX_CAST slot=0 life=\d+ frame=(\d+) replay=0 impulse=56 energy=50\b", data)
                if len(casts) != 1:
                    raise RuntimeError(f"Expected one Speed cast, saw {casts}")
                start = int(casts[0])
                rows = {int(f): (int(e), int(s), float(y)) for f, e, s, y in re.findall(
                    r"JKX_MOVE client=0 life=\d+ frame=(\d+) replay=0 .*energy=(\d+) speed=(\d+) x=\S+ y=(\S+)", data)}
                deadline = rows[start + 60][1]
                end = deadline // 16
                if abs(deadline - start * 16 - 5000 * (args.expiry + 1)) > 64:
                    raise RuntimeError(f"Incorrect Speed duration {start} {deadline}")
                if any(rows[f][:2] != (50, deadline) for f in range(start + 60, end + 1)):
                    raise RuntimeError("Force regenerated during Speed or Speed expired early")
                if rows[end + 1][:2] != (51, 0) or any(s for f, (_, s, _) in rows.items() if f > end):
                    raise RuntimeError(f"Speed expiry failed {rows[end + 1]}")
                # Both spawns face along Y. Measure peak ground travel per simulation tick.
                def peak(first, last):
                    return max(abs(rows[f][2] - rows[f - 1][2]) for f in range(first, last))
                boosted = peak(start + 40, end)
                normal = peak(end + 1, max(rows))
                print(trace.parents[2].name, start, deadline, end + 1, boosted, normal)
                if not boosted > normal > 0:
                    raise RuntimeError("Speed did not accelerate and release")
                samples.append(rows)
            common = max(samples[0].keys() & samples[1].keys())
            if samples[0][common][:2] != samples[1][common][:2] or samples[0][common][0] <= 51:
                raise RuntimeError("Post-expiry resource mismatch")
            return
        if args.recovery:
            authority = log.read_text(errors="replace")
            target = (OUT / "client1/jkx/logs/prediction.log").read_text(errors="replace")
            hits = re.findall(r"JKX_SHOCK slot=1 target=0 time=\d+ before=\d+ hp=(\d+)", authority)
            if not hits or not 0 < int(hits[-1]) < 100:
                raise RuntimeError(f"No surviving injured player: {hits[-1:]}")
            injured = int(hits[-1])
            awards = (0, 5, 10, 25) if args.academy_contact else (0, 10, 25, 50)
            cost = (0, 65, 60, 50)[args.recovery] if args.academy_contact else 25
            healed = min(100, injured + awards[args.recovery])
            samples = []
            for data in (authority, target):
                casts = re.findall(r"JKX_CAST slot=0 life=\d+ frame=(\d+) replay=0 impulse=(\d+) energy=(\d+)", data)
                states = [(int(f), int(e), int(s), int(h)) for f, e, s, h in re.findall(
                    r"JKX_MOVE client=0 life=\d+ frame=(\d+) replay=0 .*energy=(\d+) speed=(\d+) .*hp=(\d+)", data)]
                print("Recovery", args.recovery, injured, healed, casts, states[-1:])
                if args.academy_contact:
                    if (len(casts) != 1 or casts[0][1:] != ("57", str(100 - cost)) or not states
                            or states[-1][3] != healed or states[-1][1] <= 100 - cost):
                        raise RuntimeError(f"Academy Heal mismatch: {casts}, {states[-1:]}")
                    stop = int(casts[0][0])
                    samples.append({f: (e, s, h) for f, e, s, h in states})
                    continue
                if [c[1] for c in casts] != ["57", "56", "56"] or int(casts[0][2]) != 100 - cost:
                    raise RuntimeError(f"Heal or Speed input arbitration: {casts}")
                start, stop = int(casts[1][0]), int(casts[2][0])
                active = [(f, e, s, h) for f, e, s, h in states if start + 35 < f < stop - 5]
                duration = (args.recovery + 1) * 5000
                if not active or any(h != healed or abs(s - start * 16 - duration) > 64 for f, e, s, h in active):
                    raise RuntimeError(f"Health or Speed mismatch: {active[:2]}")
                if states[-1][2:] != (0, healed) or states[-1][1] <= int(casts[2][2]):
                    raise RuntimeError(f"Speed cancellation or regeneration failed: {states[-1]}")
                samples.append({f: (e, s, h) for f, e, s, h in states})
            server_frames, local_frames = samples
            common = max(server_frames.keys() & local_frames.keys())
            if server_frames[common] != local_frames[common] or common <= stop + 35:
                raise RuntimeError(f"Recovery mismatch at {common}: {server_frames[common]} / {local_frames[common]}")
            print("Reconciled", common, server_frames[common])
            return
        if args.escape:
            authority = log.read_text(errors="replace")
            target = (OUT / "client1/jkx/logs/prediction.log").read_text(errors="replace")
            if (authority.count("JKX_GRIP slot=1 ") != 2 or "active=0 energy=70 cooldown=1000" not in authority
                    or "JKX_SQUEEZE" in authority or "JKX_SHOVE slot=0 target=1 pull=0 rank=2 counter=0" not in authority):
                raise RuntimeError("Counter Push did not break Grip")
            for data in (authority, target):
                if len(re.findall(r"JKX_CAST slot=0 .*replay=0 impulse=54 energy=80", data)) != 1:
                    raise RuntimeError("Missing or repeated escape cost")
                positions = re.findall(r"JKX_MOVE client=0 .*?replay=0 .*? z=([\d.]+)", data)
                if max(map(float, positions)) <= float(positions[-1]) + 1:
                    raise RuntimeError("No lift and landing")
            print("Grip interrupted by Push, 1000 ms cooldown and one payment")
            return
        if args.reciprocal:
            check_reciprocal(log, (OUT / "client1/jkx/logs/prediction.log", path), args.reciprocal - 1)
            return
        if args.grip:
            authority = log.read_text(errors="replace")
            owner = path.read_text(errors="replace")
            target = (OUT / "client1/jkx/logs/prediction.log").read_text(errors="replace")
            if args.grip_absorb:
                check_grip_absorb(authority, owner, target)
                return
            for data in (authority, owner):
                casts = re.findall(r"JKX_GRIP slot=1 time=(\d+) active=(\d) energy=(\d+) (\w+)=(\d+)", data)
                expected = 70
                if args.academy_contact and len(casts) == 2:
                    # Academy debits the first held command, then the first
                    # 16 ms tick strictly past each 100 ms deadline. Rank one
                    # is released by input. Higher ranks end in DoGripAction.
                    elapsed = int(casts[1][0]) - int(casts[0][0])
                    expected -= 1 + (elapsed - int(args.grip == 1)) // 112
                if (len(casts) != 2 or casts[0][1:] != ("1", "70", "rank", str(args.grip))
                        or casts[1][1:] != ("0", str(expected), "cooldown", "3000")):
                    raise RuntimeError(f"Grip failed {casts}")
                print("Grip", casts)
            for data in (authority, owner, target):
                if "JKX_HAND slot=1 pose=BOTH_FORCEGRIP_HOLD" not in data:
                    raise RuntimeError("Missing caster grip pose")
            ticks = re.findall(r"JKX_GRIPPED target=0 time=(\d+) hp=(\d+) z=([\d.]+)", authority)
            lifts = [int(x) for x in re.findall(r"JKX_LIFT target=0 time=(\d+)", authority)]
            squeeze = re.findall(r"JKX_SQUEEZE target=0 time=(\d+) damage=(\d+) hp=(\d+)", authority)
            if (not ticks or any(marker in owner + target for marker in ("JKX_LIFT ", "JKX_GRIPPED ", "JKX_SQUEEZE "))
                    or any(int(b[0]) - int(a[0]) != 1008 for a, b in zip(ticks, ticks[1:]))):
                raise RuntimeError(f"Grip damage schedule {ticks}")
            if args.grip == 1:
                if lifts or squeeze or len(ticks) < 2:
                    raise RuntimeError(f"Rank one lift or damage {lifts} {squeeze} {ticks}")
            elif (not lifts or any(b - a != 304 for a, b in zip(lifts, lifts[1:])) or len(squeeze) != 1
                  or int(squeeze[0][0]) - int(ticks[0][0]) != 3008 or int(squeeze[0][1]) != 20 * (args.grip - 1)
                  or len(ticks) != 4 or "JKX_HAND slot=0 pose=BOTH_CHOKE3" not in target):
                raise RuntimeError(f"Squeeze, pose or movement failed {ticks} {squeeze} {lifts}")
            if args.grip > 1:
                for data in (authority, owner, target):
                    check_choke_channels(data, args.academy_contact)
            if args.grip == 2:
                check_grip_posture(authority, "server")
                check_grip_posture(target, "victim")
            expected = 100 - len(ticks) * 2 - (int(squeeze[0][1]) if squeeze else 0)
            for data in (authority, target):
                rows = re.findall(r"JKX_MOVE client=0 .*?replay=0 .*? z=([\d.]+) .*?hp=(\d+)", data)
                base = float(ticks[0][2])
                rise = max(float(z) for z, hp in rows if int(hp) < 100) - base
                if (int(rows[-1][1]) != expected or abs(float(rows[-1][0]) - base) > 1
                        or (rise > 3) != (args.grip > 1)):
                    raise RuntimeError(f"Grip lift, recovery or damage failed {rise} {rows[-1]} expected {expected}")
                print("Grip rise", rise, "HP", expected)
            return
        if args.sentry in ("expiry", "exhaust", "destroy"):
            check_sentry_lifetime(args.sentry)
            return
        if args.sentry:
            deployed = args.sentry != "blocked"
            instance = None
            minimum = None
            for role in ("server", "client1", "client2"):
                data = (OUT / role / "jkx/logs/prediction.log").read_text(errors="replace")
                actions = re.findall(r"JKX_SENTRY_USE slot=0 accepted=(\d) carried=(\d) active=(\d)", data)
                # The one-second pickup respawns beneath the player before deployment.
                # A second item may be carried, but not deployed while the first is live.
                expected = ([("1", "0", "1"), ("0", "1", "1")] if deployed else [("0", "1", "0")] * 2)
                if args.sentry == "reject":
                    first = ("0", "1", "0") if role == "server" else ("1", "0", "1")
                    expected = [first, ("1", "0", "1")]
                    if role == "server" and data.count("JKX_SENTRY_REJECT slot=0") != 1:
                        raise RuntimeError("Missing server veto")
                if actions != ([] if role == "client2" else expected):
                    raise RuntimeError(f"Sentry {role} requests {actions}")
                placed = re.findall(r"JKX_SENTRY_SPAWN id=(\d+) owner=0", data)
                if role == "server":
                    instance = placed
                if len(placed) != int(deployed) or placed != instance:
                    raise RuntimeError(f"Sentry {role} instances {placed}")
                if role != "server" and ("JKX_SENTRY_FIRE" in data or "JKX_SENTRY_CREATE" in data):
                    raise RuntimeError(f"Client executed sentry gameplay in {role}")
                if role == "server" and deployed:
                    if data.count("JKX_SENTRY_CREATE") != 1 or "JKX_SENTRY_FIRE target=1" not in data:
                        raise RuntimeError("Missing server placement or fire")
                    if "JKX_SENTRY_REMOVE reason=owner" not in data:
                        raise RuntimeError("Sentry outlived its owner")
                if role != "server":
                    ack = re.findall(r"JKX_HOLDABLE_ACK slot=0 seq=\d+ sentry=(\d) deployed=(\d)", data)
                    if ack != [("1", str(int(args.sentry == "clear"))), ("1", str(int(deployed)))]:
                        raise RuntimeError(f"Sentry acknowledgements {ack}")
                if role != "client1":
                    hp = [int(x) for x in re.findall(r"JKX_MOVE client=1 .*?hp=(\d+)", data)]
                    if role == "server" and hp:
                        minimum = min(hp)
                    if not hp or (min(hp) < 100) != deployed or min(hp) != minimum:
                        raise RuntimeError(f"Sentry health {role} {min(hp, default=None)}")
                    print(role, "target health", min(hp))
                print(role, "sentry", actions, placed)
            return
        if args.binoculars:
            if not args.academy_contact:
                report_scope_timing(log.read_text(errors="replace"), path.read_text(errors="replace"))
            carried = int(args.binoculars != "empty")
            for role, trace in (("server", log), ("owner", path)):
                data = trace.read_text(errors="replace")
                actions = re.findall(r"JKX_BINOCULARS slot=0 weapon=(\d+) carried=(\d) active=(\d)", data)
                expected = [(str(slot), str(carried), str(active * carried))
                            for slot, active in ((2, 0), (1, 1), (1, 0), (1, 1), (3, 0))]
                if args.academy_contact:
                    expected = [("2", str(carried), str(carried)), ("0", str(carried), str(carried)),
                                ("0", str(carried), "0")]
                if actions != expected:
                    raise RuntimeError(f"{role} binoculars {actions} vs {expected}")
                scope = re.findall(r"JKX_SCOPE slot=0 time=\d+ active=(\d) locked=(\d)", data)
                if scope != ([] if args.academy_contact else [("1", "0"), ("1", "1")]):
                    raise RuntimeError(f"{role} binoculars interfered with scope {scope}")
                print(role, "binoculars", actions)
            if args.binoculars == "selector":
                icons = re.findall(r"JKX_MP_ITEM tag=(\d+) icon=jk3/classic/i_icon_(\w+) count=(\d+)", data)
                if icons != [("3", "bacta", "2"), ("5", "zoom", "2")] * 2:
                    raise RuntimeError(f"Academy selected icons {icons}")
                print("Academy selected icons", icons)
            acks = re.findall(r"JKX_ITEM_ACK slot=0 .* binoculars=(\d) active=(\d)", data)
            if acks[-len(expected):] != [(owned, active) for _, owned, active in expected]:
                raise RuntimeError(f"Optics acknowledgements {acks}")
            feedback = re.findall(r"JKX_OPTICS slot=0 active=(\d)", data)
            if feedback != ["1", "0", "1", "0"] * carried:
                raise RuntimeError(f"Optics feedback {feedback}")
            if data.count("JKX_OPTICS_FOV slot=0 fov=40.0") != 2 * carried:
                raise RuntimeError("Optics did not settle once at 40 degrees per use")
            return
        if args.bacta:
            server_hp = [int(x) for x in re.findall(r"JKX_MOVE client=0 .*?hp=(-?\d+)", log.read_text(errors="replace"))]
            low = min(server_hp)
            if low <= 0 or low >= (75 if args.academy_contact else 100):
                raise AssertionError(f"Insufficient injury for medpac test: {low}")
            restored = low + 25 if args.academy_contact else 100
            for role in ("server", "client1", "client2"):
                data = (OUT / role / "jkx/logs/prediction.log").read_text(errors="replace")
                uses = [tuple(map(int, row)) for row in re.findall(
                    r"JKX_MEDPAC slot=0 life=\d+ time=\d+ amount=(\d+) carried=(\d+) hp=(\d+)", data)]
                if role != "server":
                    acks = re.findall(r"JKX_ITEM_ACK slot=0 life=\d+ seq=(\d+) medpac=(\d+) hp=(\d+)", data)
                    if acks != [("1", "1", "100"), ("2", "0", str(restored)), ("3", "0", str(restored))]:
                        raise RuntimeError(f"Bacta {role} acknowledgements {acks}")
                    if "JKX_MEDPAC_PICKUP" in data:
                        raise RuntimeError(f"Client granted a pickup in {role}")
                if role == "client2":
                    if uses:
                        raise RuntimeError(f"Observer executed item use {uses}")
                    continue
                hp = [int(x) for x in re.findall(r"JKX_MOVE client=0 .*?hp=(\d+)", data)]
                if not hp or min(hp) != low or hp[-1] != restored:
                    raise RuntimeError(f"Bacta {role}: HP range {min(hp, default=None)}, final {hp[-1:]}")
                expected = [(0, 1, 100), (restored-low, 0, restored if role == "server" else low), (0, 0, restored)]
                if uses != expected:
                    raise RuntimeError(f"Bacta {role}: {uses} vs {expected}")
                print(role, "medpac uses", uses)
            return
        if args.drain:
            check_drain(args, log.read_text(errors="replace"))
            return
        if args.lightning:
            check_lightning(args, log.read_text(errors="replace"))
            return
        if args.trick:
            aims = []
            for role in ("server", "client2"):
                data = (OUT / role / "jkx/logs/prediction.log").read_text(errors="replace")
                casts = re.findall(r"JKX_TRICK slot=1 rank=(\d) time=(\d+) until=(\d+) mask=1 energy=80", data)
                if len(casts) != 1 or int(casts[0][0]) != args.trick or (
                        int(casts[0][2]) - int(casts[0][1]) != 15000 + 5000 * args.trick):
                    raise RuntimeError(f"{role} Mind Trick {casts}")
                if args.trick == 1:
                    aim = re.search(r"JKX_AIM slot=1 time=\d+ eye=(.*?) hit=0 end=(.*?) fraction=", data)
                    if not aim:
                        raise RuntimeError(f"{role} missed aimed player")
                    aims.append(aim.groups())
            if aims and aims[0] != aims[1]:
                raise RuntimeError(f"Static command trace mismatch {aims}")
            victim = (OUT / "client1/jkx/logs/prediction.log").read_text(errors="replace")
            changes = re.findall(r"JKX_TRICK_VIEW slot=1 viewer=0 hidden=(\d)", victim)
            if changes != ["1", "0"]:
                raise RuntimeError(f"Incorrect viewer transitions {changes}")
            if args.seeing:
                authority = log.read_text(errors="replace")
                if authority.count("JKX_SEE_COUNTER caster=1 viewer=0 ") != 1:
                    raise RuntimeError("Missing or repeated Seeing counter")
                for trace in (authority, victim):
                    casts = [tuple(map(int, row)) for row in re.findall(
                        r"JKX_SEE slot=0 time=(\d+) until=(\d+) energy=(\d+)", trace)]
                    if (len(casts) != 2 or casts[0][1] - casts[0][0] != args.seeing * 10000
                            or casts[0][2] != 80 or casts[1][1:] != (0, 80) or casts[1][0] - casts[0][0] <= 1500):
                        raise RuntimeError(f"Incorrect Seeing toggle {casts}")
                    print("Seeing", casts)
            # Seeing breaks the caster's trick immediately. Sample the longer
            # duration on the viewer in that case, and the caster otherwise.
            slot, power = (0, 14) if args.seeing else (1, 5)
            icons = [bool(int(mask) & (1 << power)) for mask in re.findall(
                rf"^JKX_MP_POWERS local={slot} view={slot} time=\d+ active=(\d+)", victim if args.seeing else data, re.M)]
            if not any(icons) or icons[-1]:
                raise RuntimeError(f"Classic Force strip did not show and release power {power}: {icons}")
            print("Classic Force strip", slot, power, "active samples", sum(icons), "then clear")
            print("Mind Trick", args.trick, "predicted and replicated, viewer", changes)
            return
        if args.lock == "disconnect":
            data = log.read_text(errors="replace")
            joins = data.split("client 1 connected.")
            if len(joins) != 3 or "SABER_LOCK time=" not in joins[1]:
                raise RuntimeError("Missing original lock or second join")
            if set(re.findall(r"^Map: (\S+)", data, re.M)) != {arena_name}:
                raise RuntimeError("Duel left the test map")
            before, departure, review = joins[1].partition("client 1 disconnected.")
            contest = before.split("SABER_LOCK time=")[-1]
            ticks = re.findall(r"SABER_LOCK_TICK t=(\d+) .*?end=(\d+) hp=(\d+),(\d+)", contest)
            if (not departure or not ticks or int(ticks[-1][0]) >= int(ticks[-1][1])
                    or "SABER_PLAYER_PASS " in contest or "JKX_UNLOCK " in contest):
                raise RuntimeError(f"Expected a live, undamaged contest at departure {ticks[-1:]}")
            for peer in (review + joins[-1], local.read_text(errors="replace").split("SURVIVOR")[-1],
                         path.read_text(errors="replace").split("REJOINED")[-1]):
                if re.search(r"SABER_LOCK_TICK|JKX_LOCK slot=|JKX_UNLOCK slot=", peer):
                    raise RuntimeError("Old lock survived a player lifetime")
            for peer in (joins[-1], local.read_text(errors="replace").split("SURVIVOR")[-1]):
                positions = re.findall(r"JKX_MOVE client=0 .*? x=(\S+) y=(\S+)", peer)
                if len(set(positions)) < 2:
                    raise RuntimeError("Survivor failed to move")
                if not re.search(r"JKX_CUT slot=0 .*? phase=2 ", peer):
                    raise RuntimeError("Survivor failed to attack")
            return
        if args.lock:
            data = log.read_text(errors="replace")
            releases = re.findall(r"JKX_UNLOCK slot=(\d+) release=(\d+) until=(\d+)", data)
            if "SABER_LOCK time=" not in data or len(releases) < 2:
                raise RuntimeError(f"No completed duel lock: {releases}")
            started = int(re.search(r"SABER_LOCK time=(\d+)", data)[1])
            if f"SABER_PLAYER_PASS t={started} " in data:
                raise RuntimeError("Lock partners applied damage on entry")
            ticks = [int(x) for x in re.findall(r"SABER_LOCK_TICK t=(\d+)", data)]
            if args.lock == "push":
                local = path.read_text(errors="replace")
                pattern = r"JKX_LOCK_PUSH slot=1 time=(\d+) hits=6 energy=(\d+) ready=(\d+)"
                server_pushes = re.findall(pattern, data)
                predicted = re.findall(pattern, local)
                for pushes in (server_pushes, predicted):
                    if not pushes or any(int(r) - int(t) != 1500 for t, _, r in pushes):
                        raise RuntimeError(f"Incorrect lock pressure or cooldown {pushes}")
                # A normal Push before entry would invalidate this fixture.
                first_lock = local.index("JKX_LOCK slot=1 ")
                initial = re.findall(r"JKX_CAST slot=1 .*?replay=0 impulse=54 energy=(\d+)", local[:first_lock])
                expected = [energy for _, energy, _ in server_pushes]
                if (len(expected) not in (2, 3) or expected[0] != "80" or predicted[0][1] != "80"
                        or len(predicted) != len(expected) or initial
                        or "JKX_SHOVE" in data or "JKX_HAND slot=1" in data):
                    raise RuntimeError(f"Incorrect lock reconciliation {initial}, {predicted}, {server_pushes}")
                check_lock_regeneration(data, local, server_pushes, predicted)
                print("Lock Push", server_pushes, "predicted before lock", initial, "during", predicted)
            if args.lock == "timeout":
                if not ticks or not 10000 <= ticks[-1] - started < 10032 or releases[0][1] != releases[1][1]:
                    raise RuntimeError(f"Incorrect lock deadline or release: {started} {ticks[-1:]} {releases}")
                for slot, outcome, until in releases:
                    for viewer in (0, 1):
                        peer = (OUT / f"client{viewer + 1}/jkx/logs/prediction.log").read_text(errors="replace")
                        event = "PREVIEW" if viewer == int(slot) else "REMOTE"
                        check_lock_preview(peer, outcome, ticks[-1], until, event, slot)
            else:
                # Taps and Push exercise pressure on whichever lock the first contact entered.
                # The diagonal probes additionally require the requested direction.
                entry = re.search(r"SABER_LOCK time=\d+ actors=([^ ]+) clips=([^ ]+)", data)
                poses = dict(zip(entry[1].split(","), entry[2].split(","), strict=True))
                win, loss = {"BOTH_BF2LOCK": ("1", "5"), "BOTH_BF1LOCK": ("2", "5"),
                             "BOTH_CWCIRCLELOCK": ("3", "6"), "BOTH_CCWCIRCLELOCK": ("4", "7")}[poses["player2"]]
                if args.lock in ("cw", "ccw") and win != {"cw": "3", "ccw": "4"}[args.lock]:
                    raise RuntimeError(f"Wrong diagonal lock {poses}")
                if sorted((slot, move) for slot, move, _ in releases) != [("0", loss), ("1", win)]:
                    raise RuntimeError(f"Unexpected lock outcome {releases}")
                deadline = int(next(t for slot, _, t in releases if slot == "0"))
                if not ticks or deadline != ticks[-1] + 1100:
                    raise RuntimeError(f"Wrong knockdown deadline {ticks[-1:]} -> {deadline}")
                until = next(t for slot, _, t in releases if slot == "1")
                # Reliable impulses can reach the server on a different tick.
                # Compare the consumed pressure tick relative to each local cast.
                offset = 0
                if args.lock == "push":
                    offset = int(predicted[-1][0]) - int(server_pushes[-1][0])
                    if ticks[-1] - int(server_pushes[-1][0]) not in (0, 16):
                        raise RuntimeError(f"Unexpected Push advance {ticks[-1]} vs {server_pushes}")
                check_lock_preview(path.read_text(errors="replace"), win, ticks[-1] + offset, str(int(until) + offset))
                remote = (OUT / "client1/jkx/logs/prediction.log").read_text(errors="replace")
                check_lock_preview(remote, win, ticks[-1], until, "REMOTE")
                # Both hand phases expire strictly after their deadline on a 16 ms tick.
                start = (deadline // 16 + 1) * 16
                end = ((start + 1000) // 16 + 1) * 16
                for role in ("server", "client1", "client2"):
                    peer = (OUT / role / "jkx/logs/prediction.log").read_text(errors="replace")
                    for pose in ("BOTH_KNOCKDOWN1", "BOTH_GETUP1"):
                        if f"JKX_HAND slot=0 pose={pose} legs={pose}" not in peer:
                            raise RuntimeError(f"{role} missing full-body {pose}")
                    if role != "client2":
                        recovery = re.findall(r"JKX_GETUP slot=0 time=(\d+) until=(\d+) rise=0", peer)
                        if recovery != [(str(start), str(start + 1000)), (str(end), "0")]:
                            raise RuntimeError(f"{role} recovery {recovery}, expected {start}..{end}")
            for role in ("client1", "client2"):
                client = (OUT / role / "jkx/logs/prediction.log").read_text(errors="replace")
                observed = re.findall(r"JKX_UNLOCK slot=(\d+) release=(\d+) until=(\d+)", client)
                if sorted(releases) != sorted(observed) or any(
                        f"JKX_LOCK slot={slot} " not in client for slot in (0, 1)):
                    raise RuntimeError(f"{role} unlocks {observed} vs server {releases}")
            print("Both clients replicated lock and releases", releases)
            return
        if args.cartwheel:
            authority = log.read_text(errors="replace")
            owner = path.read_text(errors="replace")
            observer = (OUT / "client1/jkx/logs/prediction.log").read_text(errors="replace")
            staff = args.paired_contact == "staff"
            right = args.cartwheel == "right"
            clip = ("BOTH_BUTTERFLY_" if staff else "BOTH_ARIAL_") + args.cartwheel.upper()
            lift = (350 if right else 250) if staff else (300 if right else 350)
            for role, data in (("authority", authority), ("owner", owner)):
                launches = re.findall(r"JKX_CARTWHEEL slot=1 time=(\d+) clip=(\w+) power=(\d+) "
                                      r"lateral=([\d.]+) lift=([\d.]+)", data)
                if len(launches) != 1 or launches[0][1:] != (clip, "90", "190.0", f"{lift}.0"):
                    raise RuntimeError(f"Incorrect {role} cartwheel {launches}")
                if not staff:
                    start = int(launches[0][0])
                    deadlines = [int(deadline) for frame, deadline in re.findall(
                        r"JKX_TRIGGER slot=1 frame=(\d+) weapon=2 ammo=-?\d+ deadline=(\d+)", data)
                        if start < int(frame) * 16 < start + 100]
                    if not deadlines or any(end != start + 100 for end in deadlines):
                        raise RuntimeError(f"Lost {role} aerial recovery after {start}: {deadlines}")
                    if any(start <= int(t) < start + 100 for t in re.findall(r"JKX_CUT slot=1 .*?start=(\d+)", data)):
                        raise RuntimeError(f"Spurious {role} saber cut during aerial recovery at {start}")
            if "JKX_CARTWHEEL slot=1" in observer:
                raise RuntimeError("The observing client spent Force on a remote cartwheel")
            if staff:
                if not re.search(rf"JKX_STAFF_AIR slot=1 start=\d+ legs={clip} torso={clip}", observer, re.I):
                    raise RuntimeError(f"Missing remote staff pose {clip}")
            else:
                for role, data in (("authority", authority), ("owner", owner), ("observer", observer)):
                    poses = re.findall(rf"JKX_AIR slot=1 time=\d+ start=\d+ request={clip} legs={clip} torso=(\w+)",
                                       data, re.I)
                    if not poses or clip in (pose.upper() for pose in poses):
                        raise RuntimeError(f"Missing or full-body {role} aerial {clip}")
            print(clip, "authority, owner and observer", lift, "vertical", 190, "lateral")
            return
        if args.kick:
            authority = log.read_text(errors="replace")
            victim = (OUT / "client1/jkx/logs/prediction.log").read_text(errors="replace")
            owner = path.read_text(errors="replace")
            contacts = re.findall(r"JKX_FLIP_CONTACT slot=1 target=0 time=(\d+) kick=([01]) launch=([\d.]+)", authority)
            if args.academy_contact:
                # The initial forward jump at another player is ordinary in Academy.
                positions = {(int(slot), int(frame)): (float(x), float(y), int(up), int(jump))
                             for slot, frame, up, jump, x, y in re.findall(
                                 r"JKX_MOVE client=([01]) life=\d+ frame=(\d+) replay=0 up=(-?\d+) "
                                 r"z=\S+ jump=(\d) .*? x=(\S+) y=(\S+)", authority)}
                if not any(slot == 1 and jump and up > 0 and (0, frame) in positions and
                           (x - positions[0, frame][0]) ** 2 + (y - positions[0, frame][1]) ** 2 <= 46 ** 2
                           for (slot, frame), (x, y, up, jump) in positions.items()):
                    raise RuntimeError("Missing Academy forward jump at player contact")
                if any(marker in authority + owner + victim for marker in
                       ("JKX_FLIP_CONTACT ", "JKX_KICK ", "request=BOTH_WALL_FLIP_BACK1")):
                    raise RuntimeError("Academy admitted an Outcast ground flip or kick")
                print("Academy ordinary jump at player contact")
                return
            if len(contacts) != 1 or "JKX_FLIP_CONTACT " in owner + victim:
                raise RuntimeError(f"Expected one authority flip contact {contacts}")
            start, allowed, launch_speed = contacts[0]
            clip = "BOTH_WALL_FLIP_BACK1"
            for data in (authority, owner, victim):
                if f"start={start} request={clip} legs={clip} torso={clip}" not in data:
                    raise RuntimeError("Missing kick pose or inconsistent launch time")
            kicks = re.findall(rf"JKX_KICK slot=1 target=0 time={start} strength=(\d+) hp=(\d+) "
                               r"knockdown=([01]) vz=200\.0 speed=([\d.]+)", authority)
            if allowed != "1" or len(kicks) != 1 or authority.count("JKX_KICK ") != 1 or "JKX_KICK " in owner + victim:
                raise RuntimeError(f"Expected one server kick {kicks}")
            strength, remaining, knockdown, speed = kicks[0]
            # AirMove accelerates into the flip and applies gravity before the
            # server samples the speed. A constant takeoff speed hides that order.
            if (not 0 < float(speed) < float(launch_speed) or int(strength) != int(float(speed)) // 20
                    or int(remaining) != 100 - int(strength)):
                raise RuntimeError(f"Incorrect post-move kick {launch_speed} -> {kicks}")
            impact = re.findall(rf"JKX_KICK_SOUND target=0 time={start} punch=([1-4])", authority)
            if len(impact) != 1 or "JKX_KICK_SOUND " in owner + victim:
                raise RuntimeError(f"Expected a single server impact cue {impact}")
            for data in (owner, victim):
                heard = re.findall(r"Playing sound/jk2/weapons/melee/punch([1-4])(?:\.wav)? @", data, re.I)
                if heard != impact:
                    raise RuntimeError(f"Kick sound starts {heard}, expected {impact}")
            print("Kick sound on both clients", impact)
            landings = []
            for data in (authority, victim):
                rows = re.findall(r"JKX_MOVE client=0 .*?replay=0 .*? z=(\S+) .*? y=(\S+) .*?hp=(\d+)", data)
                # The first trace belongs to a falling spawn. Use the last healthy position before impact.
                base, origin = next((float(z), float(y)) for z, y, hp in reversed(rows) if hp == "100")
                if not any(hp == remaining and float(z) > base + 3 and abs(float(y) - origin) > 3 for z, y, hp in rows):
                    raise RuntimeError(f"Kick failed to lift and displace the target {rows[-1:]}")
                landings.append(rows[-1])
            if landings[0] != landings[1]:
                raise RuntimeError(f"Kick landing diverged {landings}")
            for data in (owner, victim):
                if ("JKX_HAND slot=0 pose=BOTH_KNOCKDOWN1" in data) != (knockdown == "1"):
                    raise RuntimeError("Knockdown differs from server decision")
            print("Kick at", start, "knockdown", knockdown)
            return
        if args.acrobatics:
            side = "RIGHT" if args.acrobatics.endswith("right") else "LEFT"
            expected = ["BOTH_FLIP_BACK1"] if args.acrobatics == "back" else ["BOTH_WALL_FLIP_" + side]
            if args.acrobatics == "front":
                expected = ["BOTH_WALL_FLIP_BACK1"]
            rebound = args.acrobatics.startswith("rebound")
            vertical = args.academy_contact and args.acrobatics == "front"
            if vertical:
                expected = ["BOTH_FORCEWALLRUNFLIP_START", "BOTH_FORCEWALLRUNFLIP_END"]
            if rebound:
                expected = ["BOTH_FORCEWALLREBOUND_" + side, "BOTH_FORCEJUMP1"]
            if args.acrobatics.startswith("run"):
                expected = ["BOTH_WALL_RUN_" + side, "BOTH_WALL_RUN_" + side + "_FLIP"]
            holds = {"BOTH_FLIP_BACK1": 750, "BOTH_WALL_FLIP_BACK1": 1350,
                     f"BOTH_WALL_FLIP_{side}": 850, f"BOTH_WALL_RUN_{side}": 1850,
                     f"BOTH_WALL_RUN_{side}_FLIP": 714}
            holds.update({"BOTH_FORCEWALLRUNFLIP_START": 1350, "BOTH_FORCEWALLRUNFLIP_END": 950,
                          "BOTH_FORCEWALLREBOUND_" + side: 600, "BOTH_FORCEJUMP1": 850})
            accelerated = args.speed_jump and not args.academy_contact
            if accelerated:
                holds = {clip: int(ms / 1.7) for clip, ms in holds.items()}
            for trace in (path, log):
                data = trace.read_text(errors="replace")
                if args.speed_jump:
                    if not re.search(r"JKX_MOVE client=0 .*?speed=[1-9]", data):
                        raise RuntimeError(f"No Speed cast on {trace}")
                    if trace == path:
                        received = re.findall(r"JKX_SPEED_JUMP slot=0 .*?request=(\w+)", data)
                        if received != (expected if accelerated else []):
                            raise RuntimeError(f"Incorrect Speed admissions on {trace}: {received}")
                if trace == log:
                    # The authority starts every move. A late client may observe an
                    # already-started move through a snapshot without replaying it.
                    durations = re.findall(r"JKX_AIR_HOLD slot=0 request=(\w+) msec=(\d+)", data)
                    if [(clip, int(ms)) for clip, ms in durations] != [(clip, holds[clip]) for clip in expected]:
                        raise RuntimeError(f"Incorrect nominal acrobatic holds on {trace}: {durations}")
                if vertical or rebound:
                    if trace == log:
                        events = re.findall(r"JKX_WALL slot=0 time=(\d+) move=(\w+) energy=(\d+) vz=([-\d.]+)", data)
                        if [event[1] for event in events] != expected:
                            raise RuntimeError(f"Incorrect Academy wall events: {events}")
                        first, last = events
                        if vertical and (float(first[3]) != 420 or float(last[3]) != 200 or
                                         int(first[2]) > 94 or (not args.speed_jump and int(first[2]) != 94)):
                            raise RuntimeError(f"Incorrect wall launch or automatic exit: {events}")
                        if rebound and (float(last[3]) != 336 or int(last[2]) != int(first[2]) - 6
                                        or not 500 <= int(last[0]) - int(first[0]) <= 516):
                            raise RuntimeError(f"Incorrect timed rebound: {events}")
                    wall_poses = re.findall(r"JKX_AIR slot=0 time=\d+ start=(\d+) request=(\w+) legs=(\w+) torso=(\w+)", data)
                    observed = list(dict.fromkeys(clip for _, clip, legs, torso in wall_poses
                                                  if clip in expected and legs.upper() == clip and
                                                  (torso.upper() == clip or rebound and clip == "BOTH_FORCEJUMP1")))
                    if observed != expected:
                        raise RuntimeError(f"Incorrect wall poses on {trace}: {wall_poses[:2]}")
                    print(trace.parents[2].name, observed, "samples", len(wall_poses))
                    continue

                poses = re.findall(r"JKX_AIR slot=0 time=\d+ start=(\d+) request=(\w+) legs=(\w+) torso=(\w+)", data)
                # Landing is a separate legs-only decision checked by --landing.
                poses = [row for row in poses if not row[1].startswith("BOTH_LAND")]
                observed = list(dict.fromkeys((start, clip) for start, clip, legs, torso in poses
                                              if legs.upper() == clip and torso.upper() == clip))
                print(trace.parents[2].name, observed, "samples", len(poses))
                if [clip for _, clip in observed] != expected:
                    raise RuntimeError(f"Incorrect acrobatics on {trace}: {poses[:2]}")
                check_jump(trace, 0)
            return
        if args.roll:
            slot = args.clients - 1
            traces = [log, path]
            if args.clients == 2:
                traces.append(OUT / "client1/jkx/logs/prediction.log")
            expected = None
            for trace in traces:
                data = trace.read_text(errors="replace")
                starts = re.findall(rf"JKX_ROLL slot={slot} time=(\d+) landing=0 direction=0 duration=(\d+)", data)
                if trace in (log, path):
                    if len(starts) != 1 or (expected is not None and starts[0] != expected):
                        raise RuntimeError(f"Incorrect roll admission on {trace}: {starts}, expected {expected}")
                    expected = starts[0]
                start, duration = map(int, expected)
                poses = re.findall(rf"JKX_AIR slot={slot} time=(\d+) start=(\d+) request=BOTH_ROLL_F "
                                   r"legs=(\w+) torso=(\w+)", data)
                print(trace.parents[2].name, "roll", expected, "samples", len(poses), poses[:1], poses[-1:])
                if not poses or any(int(origin) != start or not start <= int(now) < start + duration
                                    or legs.upper() != "BOTH_ROLL_F" or torso.upper() != "BOTH_ROLL_F"
                                    for now, origin, legs, torso in poses):
                    raise RuntimeError(f"Incorrect roll playback on {trace}: {poses[:3]}")
                if args.roll_stab and trace in (log, path):
                    moves = set(re.findall(rf"JKX_CUT slot={slot} frame=\d+ move=\d+ start=(\d+) end=(\d+) "
                                           r".*?clip=BOTH_ROLL_STAB\b", data))
                    if len(moves) != 1:
                        raise RuntimeError(f"Roll stab on {trace}: {moves}")
                    stab_time, end = map(int, next(iter(moves)))
                    remaining = start + duration - stab_time
                    energy = re.findall(rf"JKX_MOVE client={slot} .*?frame={stab_time // 16} .*?energy=(\d+)", data)
                    if not (1 <= remaining <= 250 and end > stab_time > int(poses[-1][0])) or set(energy) != {"75"}:
                        raise RuntimeError(f"Roll stab on {trace}: {moves}, {remaining} ms remaining, energy {energy}")
                    if trace == log:
                        expected_move = moves
                    elif moves != expected_move:
                        raise RuntimeError(f"Predicted roll stab {moves} differs from server {expected_move}")
                    print("Roll stab", moves, "remaining", remaining, "energy", energy)
                elif trace in (log, path) and int(poses[-1][0]) < start + duration - 64:
                    raise RuntimeError(f"Roll did not survive input release on {trace}: {poses[-1]}")
            return
        if args.use_repeat:
            pattern = r"JKX_USE slot=0 time=(\d+) target=\d+ valid=[01]"
            if re.search(pattern, path.read_text(errors="replace")):
                raise RuntimeError("Observed a client-side use trace")
            times = [int(t) for t in re.findall(pattern, log.read_text(errors="replace"))]
            # At 16 ms ticks, 6 commands are too early. The seventh may try again.
            intervals = [b - a for a, b in zip(times, times[1:])]
            if (len(times) != 8 or intervals[:4] != [112] * 4 or intervals[4] < 400
                    or intervals[5:] != [112] * 2):
                raise RuntimeError(f"Incorrect server use cadence or release: {times}")
            authority = log.read_text(errors="replace")
            valid = [int(value) for value in re.findall(r"JKX_USE slot=0 time=\d+ target=\d+ valid=([01])", authority)]
            if valid != [int(args.use_brush)] * 8:
                raise RuntimeError(f"Incorrect acceptance for use brush={args.use_brush}: {valid}")
            if args.fallers:
                check_fallers(authority, path.read_text(errors="replace"), times[0])
            if args.world_movers:
                from jkx_world_movers import check as check_movers, check_remaps
                client = path.read_text(errors="replace")
                if not re.search(r"JKX_FFA_START slot=0 life=\d+ weapons=\d+ ammo=100 ", authority):
                    raise RuntimeError("Panel requires the normal FFA reserve. Refresh the fixture with --compile.")
                check_remaps(authority, client, times)
                check_movers(client, "motion_", True)
                check_breakables(authority, client, args.academy_contact)
            if args.use_brush:
                grants = [int(value) for value in re.findall(
                    r"JKX_PICKUP slot=0 item=ammo_blaster .*? time=(\d+)", authority)]
                expected_grants = times[1:2] if args.academy_contact else times[1:]
                if grants != expected_grants:
                    raise RuntimeError(f"Incorrect hidden/released target_give grants: {grants}, expected {expected_grants}")
                reserves = re.findall(r"JKX_RESERVE slot=0 item=ammo_blaster before=(\d+) after=(\d+)", authority)
                if reserves != [(str(100+i), str(101+i)) for i in range(len(expected_grants))]:
                    raise RuntimeError(f"Incorrect count on repeated ammo grants: {reserves}")
            holds = re.findall(r"JKX_USE_HOLD slot=0 life=\d+ time=(\d+) until=(\d+) console=0", authority)
            lengths = [int(end) - int(begin) for begin, end in holds]
            academy_use = args.academy_contact and args.use_brush
            if lengths != ([350] + [500] * 7 if academy_use else []):
                raise RuntimeError(f"Incorrect button hold timing: {lengths}")
            for trace in (log, path):
                posed = "JKX_HAND slot=0 pose=BOTH_BUTTON_HOLD " in trace.read_text(errors="replace")
                if posed != academy_use:
                    raise RuntimeError(f"Incorrect upper body use animation on {trace}")
            print("Two held use commands, authority-only attempts", times, "button holds", lengths)
            return
        if args.landing:
            for trace in (log, path):
                caps = re.findall(r"JKX_MOVE client=0 .*?replay=0 up=127 .*?moveCap=([\d.]+)", trace.read_text(errors="replace"))
                if not caps or any(float(cap) not in (317.0, round(317 * 64 / 127, 2)) for cap in caps):
                    raise RuntimeError(f"Incorrect server or predicted g_speed on {trace}: {caps[:8]}")
            contacts = check_landing(log), check_landing(path)
            if contacts[0] != contacts[1]:
                raise RuntimeError(f"Authority and predicted landings diverged: {contacts}")
            return
        if args.flips:
            slot = args.clients - 1
            traces = [path, log]
            if args.clients == 2:
                traces.append(OUT / "client1/jkx/logs/prediction.log")
            expected = None
            for trace in traces:
                data = trace.read_text(errors="replace")
                poses = re.findall(rf"JKX_AIR slot={slot} time=\d+ start=(\d+) request=(\w+) legs=(\w+) torso=(\w+)", data)
                # Landing is a separate legs-only decision checked by --landing.
                poses = [row for row in poses if not row[1].startswith("BOTH_LAND")]
                observed = list(dict.fromkeys((start, clip) for start, clip, legs, torso in poses
                                              if legs.upper() == clip and torso.upper() == clip))
                print(trace.parents[2].name, observed, "samples", len(poses))
                if [clip for _, clip in observed] != ["BOTH_FLIP_" + direction for direction in "LRFB"]:
                    raise RuntimeError(f"Incorrect jump pose on {trace}: {poses[:2]}")
                if any(legs.upper() != clip or torso.upper() != clip for _, clip, legs, torso in poses):
                    raise RuntimeError(f"Interrupted jump animation on {trace}")
                if expected is not None and observed != expected:
                    raise RuntimeError(f"Jump timing diverged on {trace}: {expected} vs {observed}")
                expected = observed
                if trace in (path, log):
                    check_jump(trace, slot)
            return
        if args.mobility:
            results = []
            for trace in (log, path):
                data = trace.read_text(errors="replace")
                flight_launch = re.findall(r"JKX_THROW slot=0 time=\d+ launch rank=(\d+) energy=(\d+)", data)
                outbound = re.findall(r"JKX_THROW slot=0 time=(\d+) steer speed=500 returning=0", data)
                phases = re.findall(r"JKX_HILT slot=0 time=\d+ phase=(\d)", data)
                rows = [(int(f), float(z), int(active), int(e)) for f, z, active, e in re.findall(
                    r"JKX_MOVE client=0 life=\d+ frame=(\d+) replay=0 up=-?\d+ z=(-?[\d.]+) jump=\d force=(\d) energy=(\d+)", data)]
                # Ignore spawn settling. Measure from the last grounded frame before the jump press.
                press = int(re.search(r"JKX_MOVE client=0 life=\d+ frame=(\d+) replay=0 up=[1-9]", data)[1])
                ground = next(z for f, z, _, _ in reversed(rows) if f < press)
                first = next(i for i, row in enumerate(rows) if row[2])
                height = max(z for f, z, _, _ in rows if f >= press) - ground
                drain = rows[first - 1][3] - min(row[3] for row in rows[first:])
                print(trace.parents[2].name, flight_launch, outbound, phases, height, drain)
                if flight_launch != [(str(args.mobility), "80")] or phases != ["1", "2", "0"]:
                    raise RuntimeError("Incorrect flight rank, cost or return")
                launch_time = int(re.search(r"JKX_THROW slot=0 time=(\d+) launch", data)[1])
                catch = int(re.search(r"JKX_THROW slot=0 time=(\d+) catch", data)[1])
                airborne = [e for f, _, _, e in rows if launch_time <= f * 16 < catch]
                if not airborne or set(airborne) != {80} or not any(e > 80 for f, _, _, e in rows if catch <= f * 16 and f < press):
                    raise RuntimeError(f"Force regeneration during flight or missing after catch {airborne}")
                if bool(outbound) != (args.mobility > 1):
                    raise RuntimeError("Incorrect outbound steering")
                if outbound:
                    start = int(re.search(r"JKX_THROW slot=0 time=(\d+) launch", data)[1])
                    if not 100 <= int(outbound[0]) - start < 116:
                        raise RuntimeError(f"Incorrect first steering tick: {start}, {outbound}")
                    period = 100 if args.mobility == 3 else 400
                    if any(not period < int(b) - int(a) <= period + 16 for a, b in zip(outbound, outbound[1:])):
                        raise RuntimeError(f"Incorrect steering cadence: {outbound}")
                threshold = (0, 96, 192, 384)[args.mobility]
                if not threshold <= height < threshold + 48:
                    raise RuntimeError(f"Jump height {height} outside rank {args.mobility} range")
                if rows[-1][2] or drain <= 0 or abs(rows[-1][1] - ground) > 1:
                    raise RuntimeError("Jump did not drain or land")
                results.append((round(height, 1), drain))
            if results[0] != results[1]:
                raise RuntimeError(f"Different jump outcomes: {results}")
            return
        if args.dual_throw:
            for trace in (log, path, OUT / "client1/jkx/logs/prediction.log"):
                data = trace.read_text(errors="replace")
                phases = re.findall(r"JKX_HILT slot=1 time=\d+ phase=(\d)", data)
                if phases != ["1", "2", "0"] or "JKX_HILTS slot=1 primary=kyle secondary=single_2" not in data:
                    raise RuntimeError(f"Incorrect Academy dual throw on {trace}: {phases}")
                if trace == log:
                    continue  # The dedicated server has no rendered models.
                poses = re.findall(r"JKX_OFFHAND slot=1 phase=(\d) hilt=(\d) blade=(\d) source=(\w+) time=(\d+)", data)
                # ReadHeldMove can apply a complete return between local input
                # ticks. Verify the held handles on both paths and every phase.
                if (list(dict.fromkeys(row[0] for row in poses)) != ["1", "2"] or
                        any(row[1:3] != ("1", "1") for row in poses)):
                    raise RuntimeError(f"Missing Academy left hilt or blade during flight on {trace}: {poses}")
                ticks = sum(row[3] == "tick" for row in poses)
                print(trace.parents[2].name, "dual throw", phases, "visible offhand ticks", ticks,
                      "snapshots", len(poses) - ticks)
            return
        if args.throw or args.throw_guard or args.crossing:
            slot = args.clients - 1
            for trace in [log, path] + ([OUT / "client1/jkx/logs/prediction.log"] if slot else []):
                data = trace.read_text(errors="replace")
                phases = re.findall(rf"JKX_HILT slot={slot} time=\d+ phase=(\d)", data)
                hits = re.findall(rf"JKX_THROW_CONTACT slot={slot} time=\d+ target=0 block=0 hp=(\d+)", data)
                print(trace.parents[2].name, phases, hits)
                if phases != ["1", "2", "0"]:
                    raise RuntimeError(f"Incorrect hilt transitions on {trace}")
                if trace in (log, path):
                    launches = re.findall(rf"JKX_THROW slot={slot} time=\d+ launch rank={args.throw_guard or 3} energy=(\d+)", data)
                    catches = re.findall(rf"JKX_CATCH slot={slot} turn=(\d+) catch=(\d+)", data)
                    if launches != ["80"] or len(catches) != 1 or int(catches[0][0]) >= int(catches[0][1]):
                        raise RuntimeError(f"Invalid throw or catch on {trace}: {launches}")
                    if not slot and not re.search(rf"JKX_THROW slot={slot} time=\d+ steer speed=500", data):
                        raise RuntimeError(f"No outbound steering on {trace}")
                if trace in (log, path) and slot:
                    times = re.findall(rf"JKX_HILT slot={slot} time=(\d+) phase=[12] ", data)
                    turn = int(times[1]) - int(times[0])
                    print("Contact turn after launch (ms)", turn)
                    if trace == log:
                        server_turn = turn
                    elif abs(turn - server_turn) > 48:
                        raise RuntimeError(f"Local turn missed contact: {turn} ms vs {server_turn} ms")
                if trace == log and args.throw_guard:
                    blocks = re.findall(r"JKX_THROW_CONTACT slot=1 time=\d+ target=0 block=1 hp=(\d+)", data)
                    if blocks != ["100"] or hits or not re.search(r"JKX_CUT slot=0 .*clip=BOTH_P1_S1_", data):
                        raise RuntimeError(f"Expected a single parry without damage: {blocks}, {hits}")
                    parries = re.findall(r"JKX_CUT slot=0 .*start=(\d+) end=(\d+) phase=6 .*clip=(BOTH_P1_S1_\w+)", data)
                    contact, end, clip = parries[0]
                    victim = (OUT / "client1/jkx/logs/prediction.log").read_text(errors="replace")
                    presented = re.findall(r"JKX_GUARD slot=0 time=\d+ contact=(\d+) move=\d+ clip=(\w+)", victim)
                    if presented != [(contact, clip)] or int(end) - int(contact) != 150:
                        raise RuntimeError(f"Guard pose mismatch: {contact} {clip} vs {presented}")
                    print("Defender presented", presented)
                elif trace == log and slot:
                    if len(hits) != 1 or int(hits[0]) >= 100:
                        raise RuntimeError(f"Expected a single authoritative throw hit: {hits}")
                    victim = (OUT / "client1/jkx/logs/prediction.log").read_text(errors="replace")
                    if not re.search(rf"JKX_MOVE client=0 .* hp={hits[0]}\b", victim):
                        raise RuntimeError("Victim health did not reconcile")
                elif "JKX_THROW_CONTACT" in data:
                    raise RuntimeError("Unexpected local contact")
            if args.crossing:
                check_crossing(log.read_text(errors="replace"), path.read_text(errors="replace"), victim, args.crossing)
            return
        if args.aerial:
            slot = args.clients - 1
            for trace in (log, path):
                data = trace.read_text(errors="replace")
                poses = list(dict.fromkeys(re.findall(
                    rf"JKX_CUT slot={slot} frame=\d+ move=(1[567]) start=(\d+) end=(\d+) phase=7 style=(\d) clip=(\w+)", data)))
                if args.aerial == "empty":
                    if poses or "JKX_SABER_LAUNCH" in data or not re.search(rf"JKX_CUT slot={slot} .*move=10 .*phase=2 ", data):
                        raise RuntimeError(f"Unexpected empty forward attack {poses}")
                    continue
                if len(poses) != 1 or "JKX_CUT_LOST" in data:
                    raise RuntimeError(f"Incorrect aerial attack on {trace}: {poses}")
                move, start, end, style, clip = poses[0]
                expected = {"15": "BOTH_FORCELEAP2_T__B_", "16": "BOTH_JUMPFLIPSTABDOWN",
                            "17": "BOTH_JUMPFLIPSLASHDOWN1"}
                if clip != expected[move] or (move == "15") != (args.aerial == "leap"):
                    raise RuntimeError(f"Unexpected aerial move {poses}")
                check_special_input(data, slot, int(move), int(start), int(end))
                trajectory = aerial_samples(data, slot, move, int(start))
                if trace == log:
                    server_launch = trajectory
                    server_poses = poses
                elif trajectory != server_launch:
                    raise RuntimeError(f"Aerial velocity or apex {trajectory} vs {server_launch}")
                elif poses != server_poses:
                    raise RuntimeError(f"Aerial timing {poses} vs {server_poses}")
                print(trace.parents[2].name, poses)
            if slot:
                observer = (OUT / "client1/jkx/logs/prediction.log").read_text(errors="replace")
                if f"JKX_REMOTE slot={slot} move={move} end={end} style={style} clip={clip}\n" not in observer:
                    raise RuntimeError(f"Missing remote aerial attack {clip}")
            return
        if args.lunge:
            for trace in (log, path):
                data = trace.read_text(errors="replace")
                poses = list(dict.fromkeys(re.findall(
                    r"JKX_CUT slot=0 frame=\d+ move=14 start=(\d+) end=(\d+) phase=7 style=1 clip=BOTH_LUNGE2_B__T_", data)))
                if len(poses) != 1 or "JKX_CUT_LOST" in data:
                    raise RuntimeError(f"Incorrect lunge on {trace}: {poses}")
                start, end = map(int, poses[0])
                check_special_input(data, 0, 14, start, end)
                positions = [(int(frame), float(y), float(z)) for frame, z, y in re.findall(
                    r"JKX_MOVE client=0 life=\d+ frame=(\d+) replay=0 up=-?\d+ z=(-?[\d.]+) .*? y=(-?[\d.]+)", data)
                    if start <= int(frame) * 16 < end]
                if (len(positions) < 2 or abs(positions[-1][1] - positions[0][1]) < 10
                        or any(z != positions[0][2] for _, _, z in positions)):
                    raise RuntimeError(f"Expected a grounded lunge: {positions}")
                if trace == log:
                    server_poses, server_positions = poses, positions
                elif (poses, positions) != (server_poses, server_positions):
                    raise RuntimeError(f"Lunge movement {poses} {positions} vs {server_poses} {server_positions}")
                print(trace.parents[2].name, "lunge", start, end)
            return
        if args.rear:
            style = {"fast": 1, "strong": 3}.get(args.rear, 2)
            move, clip = {"fast": (11, "BOTH_A2_STABBACK1"), "empty": (10, "BOTH_A2_T__B_"),
                          "crouch": (13, "BOTH_CROUCHATTACKBACK1")}.get(args.rear, (12, "BOTH_ATTACK_BACK"))
            for trace in (log, path):
                data = trace.read_text(errors="replace")
                poses = list(dict.fromkeys(re.findall(
                    rf"JKX_CUT slot=1 frame=\d+ move={move} start=(\d+) end=(\d+) phase=\d style={style} clip={clip}\b", data)))
                if len(poses) != 1 or "JKX_CUT_LOST" in data:
                    raise RuntimeError(f"Incorrect {args.rear} attack on {trace}: {poses}")
                if args.rear != "empty":
                    check_special_input(data, 1, move, *map(int, poses[0]))
                if trace == log:
                    server_poses = poses
                elif poses != server_poses:
                    raise RuntimeError(f"Rear attack timing {poses} vs {server_poses}")
            remote = (OUT / "client1/jkx/logs/prediction.log").read_text(errors="replace")
            if f"JKX_REMOTE slot=1 move={move} end={poses[0][1]} style={style} clip={clip}\n" not in remote:
                raise RuntimeError(f"Missing remote rear attack {clip}")
            print("Matched rear attack", clip, poses)
            return
        if args.styles:
            slot = args.clients - 1
            traces = [path, log]
            if args.clients == 2:
                traces.append(OUT / "client1/jkx/logs/prediction.log")
            for trace in traces:
                data = trace.read_text(errors="replace")
                requests = re.findall(rf"JKX_STYLE slot={slot} time=\d+ style=(\d+) queue=(\d+)", data)
                prefix = "JKX_CUT" if trace in (path, log) else "JKX_REMOTE"
                samples = re.findall(rf"{prefix} slot={slot} .*?style=(\d+) clip=(BOTH_A[123]_\w+)", data)
                moves = list(dict.fromkeys(samples))
                print(trace.parents[2].name, requests, moves)
                if trace in (path, log) and requests != [("2", "3"), ("3", "1")]:
                    raise RuntimeError(f"Incorrect busy style queue on {trace}")
                if trace in (path, log):
                    choices = re.findall(rf"JKX_NEUTRAL slot={slot} time=(\d+) command=(\d+) move=(\d+)", data)
                    windups = re.findall(rf"JKX_CUT slot={slot} .*?move=(\d+) start=(\d+) end=\d+ phase=1 style=(\d+)", data)
                    starts = list(dict.fromkeys(windups))
                    if [style for _, _, style in starts] != ["2", "3", "1"] or len(choices) != 3:
                        raise RuntimeError(f"Missing or restarted saber windup on {trace}: {starts}, {choices}")
                    cuts = re.findall(rf"JKX_CUT slot={slot} .*?move=(\d+) start=(\d+) end=(\d+) phase=2 style=(\d+) clip=(\w+)", data)
                    strikes = list(dict.fromkeys(cuts))
                    for (decision_time, command, cut), (windup, start, style) in zip(choices, starts, strict=True):
                        seed = 69069 * int(command) + 1
                        if int(style) >= 2:
                            seed = 69069 * seed + 1
                        index = ((seed & 0xffff) * 6) >> 16
                        direction = ("TL_BR", "_L__R", "BL_TR", "BR_TL", "_R__L", "TR_BL")[index]
                        first = next((row for row in strikes if row[3] == style), None)
                        if (decision_time != start or not int(command) or int(cut) != 4 + index or int(windup) != 18 + index
                                or not first or first[0] != cut or first[4] != f"BOTH_A{style}_{direction}"):
                            raise RuntimeError(f"Wrong neutral decision on {trace}: {choices}, {starts}, {strikes}")
                    if trace == path:
                        local_choices, local_strikes = choices, strikes
                    elif (choices, strikes) != (local_choices, local_strikes):
                        raise RuntimeError(f"Neutral prediction mismatch: {local_choices} {local_strikes} vs {choices} {strikes}")
                    print("Neutral requests", choices, "strikes", strikes)
                    blade = re.findall(rf"JKX_BLADE slot={slot} time=\d+ active=(\d)", data)
                    if blade != ["1", "0", "1"] or "JKX_CUT_LOST " in data:
                        raise RuntimeError(f"Unexpected blade transitions on {trace}: {blade}")
                    for old, new in (("2", "3"), ("3", "1")):
                        ends = re.findall(rf"JKX_CUT slot={slot} .*?end=(\d+) phase=4 style={old} ", data)
                        applied = re.findall(rf"JKX_STYLE_APPLY slot={slot} time=(\d+) style={new}\b", data)
                        if not ends or not applied or min(map(int, applied)) < max(map(int, ends)):
                            raise RuntimeError(f"Incorrect style handoff on {trace}: {ends[-1:]}, {applied}")
                else:
                    for move, _, end, style, clip in local_strikes:
                        if f"JKX_REMOTE slot={slot} move={move} end={end} style={style} clip={clip}\n" not in data:
                            raise RuntimeError(f"Missing remote strike {move} {end} {clip}")
                if list(dict.fromkeys(style for style, _ in moves)) != ["2", "3", "1"] or any(
                        not clip.startswith(f"BOTH_A{style}_") for style, clip in moves):
                    raise RuntimeError(f"Incorrect attack styles on {trace}")
            return
        if args.reject_saber:
            slot = args.clients - 1
            owner = path.read_text(errors="replace")
            server_data = log.read_text(errors="replace")
            denied, retry = owner.split("DENIED_SWING")[-1].split("RETRY_SWING")
            veto = re.search(rf"JKX_VETO slot={slot} .* attack=1", denied)
            rejected = re.findall(rf"JKX_DENY slot={slot} .* frame=(\d+) action=attack", server_data)
            cut = rf"JKX_CUT slot={slot} frame=(\d+) move=(\d+) start=(\d+) end=(\d+) phase=(\d+) style=(\d+) clip=(\w+)"
            if len(rejected) != 1 or not veto or not re.search(cut, denied[:veto.start()]):
                raise RuntimeError(f"Saber rejection missing prediction or veto {rejected}, {veto}")
            stale = re.findall(cut, denied[veto.end():])
            if stale:
                raise RuntimeError(f"Denied cut survived authority {stale[0]} .. {stale[-1]}")
            def phases(data):
                return list(dict.fromkeys(row[1:] for row in re.findall(cut, data)))
            accepted = phases(server_data)
            if accepted != phases(retry) or [row[3] for row in accepted] != ["1", "2", "4"]:
                raise RuntimeError(f"Retry mismatch {accepted} vs {phases(retry)}")
            if args.clients == 2:
                peer = (OUT / "client1/jkx/logs/prediction.log").read_text(errors="replace")
                observed = set(re.findall(rf"JKX_REMOTE slot={slot} move=(\d+) end=(\d+) style=(\d+) clip=(\w+)", peer))
                if observed != {(move, end, style, clip) for move, _, end, _, style, clip in accepted}:
                    raise RuntimeError(f"Incorrect remote cuts {observed}")
            print("Denied saber", rejected, "retry", accepted)
            return
        if args.reject_input:
            check_input_rejection(log.read_text(errors="replace"), path.read_text(errors="replace"))
            return
        if args.reject:
            authority = log.read_text(errors="replace")
            local = path.read_text(errors="replace")
            rejected = re.findall(r"JKX_REJECT slot=0 life=(\d+) frame=(\d+) impulse=56 energy=100", authority)
            if len(rejected) != 1:
                raise RuntimeError(f"Expected one rejection at full energy: {rejected}")
            life, frame = rejected[0]
            cast = rf"JKX_CAST slot=0 life={life} frame=(\d+) replay=0 impulse=56 energy=50\b"
            attempts = re.findall(cast, local)
            accepted = re.findall(cast, authority)
            if len(attempts) != 2 or len(accepted) != 1 or int(accepted[0]) <= int(frame):
                raise RuntimeError(f"Unexpected Speed attempts/acceptances: {attempts}, {accepted}")
            states = rf"JKX_MOVE client=0 life={life} frame=(\d+) replay=0 .*energy=(\d+) speed=(\d+)"
            first, second = map(int, attempts)
            corrected = [int(f) for f, energy, speed in re.findall(states, local)
                         if first < int(f) < second and energy == "100" and speed == "0"]
            if not corrected:
                raise RuntimeError("The rejected Speed request left predicted state behind")
            if any(energy != "100" or speed != "0" for f, energy, speed in re.findall(states, local)
                   if corrected[0] <= int(f) < second):
                raise RuntimeError("Replay resurrected rejected Speed")
            for data in (local, authority):
                samples = re.findall(states, data)
                if not samples or int(samples[-1][2]) <= 0 or int(samples[-1][1]) >= 100:
                    raise RuntimeError("The subsequent Speed cast did not remain active")
            print("Speed frames", first, "rejected", frame, "restored", corrected[0], "retry", second, accepted)
            return
        if args.scope:
            for trace in (path, log):
                data = trace.read_text(errors="replace")
                events = re.findall(r"JKX_SCOPE slot=0 time=\d+ active=(\d) locked=(\d)", data)
                shots = re.findall(r"JKX_SHOT slot=0 frame=(\d+) weapon=3 alt=(\d) cost=(\d+)", data)
                drains = data.split("JKX_SHOT slot=0")
                feedback = re.findall(r"JKX_SCOPE_FEEDBACK slot=0 life=\d+ frame=\d+ active=(\d)", data)
                # The second release coincides with forward input. Outcast consumes
                # movement before the scope check, Academy cancels only the charge.
                commands = re.findall(
                    r"JKX_SCOPE_INPUT slot=0 frame=\d+ forward=(-?\d+) right=0 up=0 cancel=(\d) slow=(\d) recovery=(\d+)", data)
                if not commands or any(
                        (int(forward), cancel, slow, delay) != (
                            (127, "1", "1", "1000") if args.academy_contact else (0, "0", "0", "0"))
                        for forward, cancel, slow, delay in commands):
                    raise RuntimeError(f"Incorrect disruptor movement on {trace}: {commands}")
                cues = ["1"] if args.academy_contact else ["1", "0"]
                if feedback != (cues if trace == path else []):
                    raise RuntimeError(f"Incorrect scope feedback on {trace}: {feedback}")
                print(trace.parents[2].name, events, shots, feedback)
                transitions = [("1", "0"), ("1", "1")]
                if not args.academy_contact:
                    transitions.append(("0", "0"))
                if events != transitions:
                    raise RuntimeError(f"Incorrect scope transitions on {trace}")
                zoom = data.split("JKX_SCOPE slot=0", 2)[1]
                if not re.search(r"JKX_GAIT slot=0 time=\d+ forward=0 right=0 ground=1 speed=[0-4]\.\d+ "
                                 r"legs=(?i:TORSO_WEAPONREADY4)\b", zoom):
                    raise RuntimeError(f"Missing stationary scoped leg pose on {trace}")
                count = 1 if args.academy_contact else 2
                if len(shots) != count or any(shot[1:] != ("1", "6") for shot in shots) or len(drains) != count + 1 or not all(
                        "JKX_DRAIN slot=0 weapon=3" in part for part in drains[:2]):
                    raise RuntimeError(f"Incorrect disruptor releases on {trace}")
                check_body_shots(data, 0, [3] * count, scoped=True)
            return
        if args.rocket:
            local = path.read_text(errors="replace")
            held, released = local.split("AIM_START", 1)[1].split("AIM_RELEASE", 1)
            if "JKX_SHOT slot=1 " in held:
                raise RuntimeError("Rocket fired before release")
            check_rocket(log.read_text(errors="replace"), held, released,
                         (OUT / "client1/jkx/logs/prediction.log").read_text(errors="replace"), args.rocket)
            return
        if args.empty:
            player = args.clients - 1
            capacity = 5 if args.empty == 10 else 10
            count = capacity - int(args.last_alt)
            name = {8: "rocket", 9: "thermal", 10: "tripmine"}[args.empty]
            traces = [log, path]
            if args.clients == 2:
                traces.append(OUT / "client1/jkx/logs/prediction.log")
            for trace in traces:
                data = trace.read_text(errors="replace")
                shots = re.findall(rf"JKX_SHOT slot={player} frame=\d+ weapon=(\d+) alt=0 cost=(\d+) remaining=(\d+)", data)
                launches = re.findall(rf"JKX_LAUNCH slot={player} weapon={args.empty} spawn=(\d+)", data)
                cues = re.findall(rf"WEAPON_CUE actor=\S+ weapon=weapon_{name} alt=(\d)", data)
                print(trace.parent.parent.parent.name, name, shots, len(launches), len(cues), flush=True)
                expected = [(str(args.empty), "1", str(capacity - index - 1)) for index in range(count)]
                expected.append(("7", "10", "390"))
                changes = re.findall(rf"JKX_NOAMMO slot={player} weapon={args.empty} ammo=(\d+) requested=(\d) alt=(\d)", data)
                switch = ("1", "1", "1") if args.last_alt else ("0", "0", "0")
                if changes != ([switch] if trace in (log, path) else []):
                    raise RuntimeError(f"Incorrect dry selection {changes}")
                if shots != (expected if trace in (log, path) else []):
                    raise RuntimeError("Incorrect reserve, number of shots or automatic replacement")
                if len(set(launches)) != (count if trace == log else 0) or len(set(launches)) != len(launches):
                    raise RuntimeError("Incorrect authoritative launch count")
                if trace != log and cues != ["0"] * count:
                    raise RuntimeError("Missing or repeated shot presentation")
            return
        if args.death_packs:
            authority = log.read_text(errors="replace")
            local = path.read_text(errors="replace")
            death = re.findall(r"JKX_DETPACK_DEATH slot=0 life=(\d+) count=(\d+) planted=(\d+)", authority)
            if len(death) != 1 or death[0][1:] != ("1", "0") or "JKX_DETPACK_DEATH" in local:
                raise RuntimeError(f"Expected server-only priming on death, got {death}")
            before = authority.split("JKX_DETPACK_DEATH", 1)[0]
            drops = re.findall(r"JKX_DEATH_DROP slot=0 item=(\d+) weapon=11 count=3 time=(\d+)", before)
            launches = re.findall(r"JKX_LAUNCH_ITEM slot=0 item=(\d+) weapon=11 offset=24\.00 speed=[\d.]+ "
                                  r"pitch=-90 roll=0 until=0 time=(\d+)", before)
            if len(drops) != 1 or drops != launches or re.search(r"JKX_(LAUNCH_ITEM|DEATH_DROP) ", local):
                raise RuntimeError(f"Incorrect unclaimed death drop {drops} vs {launches}")
            launched = re.findall(r"JKX_LAUNCH slot=0 weapon=11 spawn=(\d+)", before)
            if len(launched) != 1 or re.findall(r"JKX_MOUNT spawn=(\d+)", before) != launched:
                raise RuntimeError(f"Missing attached charge before death {launched}")
            for trace in (authority, local):
                if "JKX_DETPACK_REMOTE" in trace or trace.count(f"JKX_DEATH_POSE slot=0 life={death[0][0]} ") != 1:
                    raise RuntimeError("Unexpected manual detonation or missing death")
            print("Owner death primed planted charge", launched, death)
            return
        if args.packs:
            slot = args.clients - 1
            for trace in (log, path):
                data = trace.read_text(errors="replace")
                ammo = re.findall(rf"JKX_SHOT slot={slot} frame=\d+ weapon=11 alt=0 cost=1 remaining=(\d+)", data)
                remote = re.findall(r"JKX_DETPACK_REMOTE count=(\d+) ammo=(\d+)", data)
                print(trace, ammo, remote)
                if ammo != list("43210") or remote != [("5" if trace == log else "0", "0")]:
                    raise RuntimeError("Last pack could not be detonated")
                before, after = data.split("JKX_DETPACK_REMOTE", 1)
                if trace == log:
                    launches = re.findall(rf"JKX_LAUNCH slot={slot} weapon=11 spawn=(\d+)", before)
                    mounts = re.findall(r"JKX_MOUNT spawn=(\d+)", before)
                    if len(set(launches)) != 5 or sorted(launches) != sorted(mounts):
                        raise RuntimeError(f"Lost pack before remote detonation: {launches} / {mounts}")
                    if args.clients == 2:
                        flight = before.split("weapon=11 alt=0 cost=1 remaining=4", 1)[1]
                        health = set(re.findall(r"JKX_MOVE client=0 .* hp=(-?\d+)", flight))
                        if health != {"100"}:
                            raise RuntimeError(f"Premature damage on player contact: {health}")
                before = before.rsplit("weapon=11 alt=0 cost=1 remaining=0", 1)[1]
                if f"JKX_RESERVE slot={slot} " not in before:
                    raise RuntimeError("Did not switch away from the empty detonator")
                if not re.search(rf"JKX_TRIGGER slot={slot} frame=\d+ weapon=11 ammo=0 ", before):
                    raise RuntimeError("Last pack was unavailable")
                triggers = re.findall(rf"JKX_TRIGGER slot={slot} frame=(\d+) weapon=(\d+)", after)
                following = [w for t, w in triggers if int(t) > int(triggers[0][0]) + 60]
                if not following or set(following) != {"7"}:
                    raise RuntimeError(f"No automatic switch after the last detonation: {following}")
                if len(re.findall(rf"JKX_SHOT slot={slot} frame=\d+ weapon=7 alt=0 cost=10 remaining=390 ", after)) != 1:
                    raise RuntimeError("Replacement weapon did not fire exactly once")
            if args.clients == 2:
                data = (OUT / "client1/jkx/logs/prediction.log").read_text(errors="replace")
                cues = re.findall(r"WEAPON_CUE actor=\S+ weapon=weapon_detpack alt=(\d)", data)
                if cues != ["0"] * 5 + ["1"] or "JKX_DETPACK_REMOTE" in data:
                    raise RuntimeError(f"Incorrect observer remote feedback: {cues}")
            return
        if args.deploy:
            observer = OUT / "client1/jkx/logs/prediction.log" if args.clients == 2 else None
            check_deployment(log, path, observer)
            return
        if args.bolt_hit:
            target = OUT / "client1/jkx/logs/prediction.log"
            if len(re.findall(r"JKX_LAUNCH slot=1 weapon=0 ", log.read_text(errors="replace"))) != 1:
                raise RuntimeError("Expected one Bryar shot")
            health = []
            for trace in (log, target):
                samples = re.findall(r"JKX_MOVE client=0 .*?replay=0 .*?hp=(-?\d+)", trace.read_text(errors="replace"))
                health.append(min(map(int, samples)))
            if health[0] != health[1] or not 0 < health[0] < 100:
                raise RuntimeError(f"Bryar damage mismatch {health}")
            for peer in (target, path):
                check_bolt_graphics(log, peer, 1)
            print("Close Bryar hit, server and target HP", health)
            return
        if args.arsenal:
            check_arsenal(log, path)
            if not (args.drop or args.jitter or args.latency):
                check_bolt_graphics(log, path)
            return
        if args.charge:
            shooter = args.clients - 1
            shots = []
            for trace in (path, log):
                data = trace.read_text(errors="replace")
                releases = re.findall(
                    rf"JKX_SHOT slot={shooter} frame=(\d+) weapon=(\d+) alt=(\d+) cost=(\d+) remaining=(\d+) projectiles=(\d+)", data)
                if [(slot, alt) for _, slot, alt, *_ in releases] != [("0", "1"), ("4", "0"), ("6", "1")]:
                    raise RuntimeError(f"Missing or duplicate charge releases on {trace}: {releases}")
                shots.append([release[1:] for release in releases])
                for frame, slot, _, release_cost, remaining, count in releases:
                    interval, step, final = {"0": (200, 1, 2), "4": (400, 5, 5), "6": (250, 3, 6)}[slot]
                    drains = [(int(t), int(cost), int(left)) for t, cost, left in re.findall(
                        rf"JKX_DRAIN slot={shooter} weapon={slot} time=(\d+) cost=(\d+) remaining=(\d+)", data)]
                    if not drains or int(release_cost) != final or drains[-1][2] - final != int(remaining):
                        raise RuntimeError(f"Incorrect charge/release cost for {slot}: {drains}, {release_cost}")
                    for j, (time_ms, cost, left) in enumerate(drains):
                        if cost != step or (j and (time_ms - drains[j-1][0] <= interval or left != drains[j-1][2] - step)):
                            raise RuntimeError(f"Incorrect charge cadence for {slot}: {drains}")
                    starts = re.findall(rf"JKX_TRIGGER slot={shooter} .*?weapon={slot} .*?charge=(\d+)", data)
                    if not starts:
                        raise RuntimeError(f"No charge for weapon {slot} on {trace}")
                    launches = re.findall(rf"JKX_LAUNCH slot={shooter} weapon={slot} spawn=(\d+)", data)
                    expected = int(count) if trace == log else 0
                    if len(launches) != expected or len(set(launches)) != expected:
                        raise RuntimeError(f"Unexpected launches on {trace}: {launches}")
                    print(trace.parents[2].name, slot, "charge start", starts[0], starts[-1], "release", frame)
            if shots[0] != shots[1]:
                raise RuntimeError(f"Charge costs or pellet counts disagree: {shots}")
            if not (args.drop or args.jitter or args.latency) and (args.clients == 1 or args.capture_bolts):
                check_bolt_graphics(log, path, shooter, charge_sequence=True)
                if args.capture_bolts:
                    local = path.read_text(errors="replace")
                    for phase in ("PREVIEW", "RENDER"):
                        if not re.search(rf"JKX_BOLT_{phase} spawn=\d+ profile=bolt_bryar_charge layers=11\b", local):
                            raise RuntimeError(f"Full Bryar charge lost its original layers during {phase}")
                    if args.clients == 2:
                        observer = OUT / "client1/jkx/logs/prediction.log"
                        check_bolt_graphics(log, observer, shooter, charge_sequence=True)
                        remote = observer.read_text(errors="replace")
                        if not re.search(r"JKX_BOLT_RENDER spawn=\d+ profile=bolt_bryar_charge layers=11\b", remote):
                            raise RuntimeError("Observer did not receive full Bryar charge")
            print("Charge checks passed. Closing loopback.")
            return
        if args.reconnect:
            local = path.read_text(errors="replace")
            server_data = log.read_text(errors="replace")
            states = re.findall(r"MP_PLAYER slot=2 .*?spectating=(\d+) wantSpectate=(\d+)", local)
            phases = re.findall(r"MP_STATE time=\d+ gametype=\d+ phase=(\d+)", local)
            joins = server_data.split("client 2 connected.")
            if (len(joins) != 3 or states[-3:] != [("1", "1"), ("0", "0"), ("0", "0")]
                    or phases[-3:] != ["3"] * 3):
                raise RuntimeError(f"Spectator/reconnect failed {states}, phases {phases}, joins {len(joins)-1}")
            if "JKX_BOT_FORGET slot=2\n" not in joins[1]:
                raise RuntimeError("Human disconnect did not clear bot grudges before slot reuse")
            cameras = re.findall(r"JKX_FREEFLY slot=(\d+) target=(\d+) crouched=(\d) eye=(-?\d+) ", server_data)
            if any((pose, eye) not in {("0", "60"), ("1", "36")} for _, _, pose, eye in cameras):
                raise RuntimeError(f"Incorrect follow release eye heights {cameras}")
            check_reconnect_body(log, joins[2], rejoined)
            for peer, offset in media_offsets.items():
                with peer.open("rb") as stream:
                    stream.seek(offset)
                    check_reconnect_body(peer, stream.read().decode(errors="replace"), rejoined)
            print("Standing and crouched spectator releases", cameras)
            for trace in (server_data, local):
                rows = [tuple(map(int, row)) for row in re.findall(
                    r"JKX_MOVE client=2 life=(\d+) frame=(\d+) replay=0 .*?energy=(\d+) speed=(\d+) .*?hp=(-?\d+)", trace)]
                active = [i for i, row in enumerate(rows) if row[3]]
                if not active or active[-1] + 1 >= len(rows):
                    raise RuntimeError("Missing Speed activation or release")
                life, _, _, deadline, _ = rows[active[-1]]
                released = rows[active[-1] + 1]
                returned = [row for row in rows if row[0] > life]
                if (released[0] != life or released[1] * 16 >= deadline or not returned
                        or returned[0][2:] != (100, 0, 100) or rows[-1][2:] != (100, 0, 100)
                        or rows[-1][0] >= returned[0][0]):
                    raise RuntimeError(f"Stale player state {deadline} {released} {returned[:1]} {rows[-1:]}")
                print("Speed cleared", released[1] * 16, "before", deadline, "play", returned[0], "rejoin", rows[-1])
            print("Spectate, play and reconnect passed. Closing loopback.")
            return
        if args.respawn:
            for trace in (log, path):
                data = trace.read_text(errors="replace")
                rows = re.findall(r"JKX_MOVE client=0 life=(\d+) .*?energy=(\d+) speed=(\d+) .*?hp=(-?\d+)",
                                  data)
                active = [int(life) for life, _, speed, hp in rows if int(speed) and int(hp) > 0]
                if not active or not any(int(life) > active[0] and int(hp) > 0 and energy == "100" and speed == "0"
                                         for life, energy, speed, hp in rows):
                    raise RuntimeError(f"Missing respawn reset on {trace}")
                life = rows[-1][0]
                held = re.findall(rf"JKX_SPAWN_PRESS slot=0 life={life} frame=(\d+) up=(-?\d+) attack=(\d+)", data)
                if not held or any((up, attack) != ("0", "0") for _, up, attack in held):
                    raise RuntimeError(f"Unmasked respawn press on {trace}: {held[:3]}")
                jumps = re.findall(rf"JKX_MOVE client=0 life={life} frame=(\d+) replay=0 .*?jump=1 ", data)
                if not jumps or int(jumps[0]) <= int(held[-1][0]):
                    raise RuntimeError(f"Jump did not wait for attack release on {trace}: {jumps[:3]}")
                pattern = rf"JKX_DEATH_POSE slot=0 life={active[0]} pose=(\d+) time=(\d+)"
                poses = re.findall(pattern, data)
                if len(poses) != 1 or not 1 <= int(poses[0][0]) <= 41 or poses != re.findall(pattern, log.read_text(errors="replace")):
                    raise RuntimeError(f"Authority death mismatch on {trace}: {poses}")
                queue = r"JKX_CORPSE slot=0 seq=(\d+) source=(\d+) pose=(\d+) limb=(\d+) time=(\d+)"
                bodies = re.findall(queue, data)
                if (len(bodies) != 1 or bodies != re.findall(queue, log.read_text(errors="replace"))
                        or bodies[0][2:4] != (poses[0][0], "0") or int(bodies[0][4]) <= int(poses[0][1])):
                    raise RuntimeError(f"Independent corpse copy mismatch on {trace}: {bodies} for {poses}")
                print("Independent corpse copy", trace, bodies[0])
                if args.academy_contact:
                    print("Academy respawn press and release", life, len(held), jumps[0])
                    continue
                if not re.search(r"JKX_STYLE slot=0 time=\d+ style=3 queue=0\b", data):
                    raise RuntimeError(f"Strong style did not commit before death on {trace}")
                if not re.search(rf"JKX_STYLE_SPAWN slot=0 life={rows[-1][0]} style=3 queue=0\b", data):
                    raise RuntimeError(f"Strong style did not survive respawn on {trace}")
                print("Life after Speed and death", active[0], rows[-1], "retained style 3")
            print("Respawn checks passed. Closing loopback.")
            return
        if args.push or args.pull:
            rank = args.push or args.pull
            impulse = 55 if args.pull else 54
            pose = "BOTH_FORCEPULL" if args.pull else "BOTH_FORCEPUSH"
            duration = 400 if args.pull else 1000
            server_data = log.read_text(errors="replace")
            owner_data = path.read_text(errors="replace")
            victim = (OUT / "client1/jkx/logs/prediction.log").read_text(errors="replace")
            for data in (server_data, owner_data):
                costs = re.findall(rf"JKX_CAST slot=1 .*?replay=0 impulse={impulse} energy=(\d+)", data)
                if costs != ["80"] or f"JKX_HAND slot=1 pose={pose}" not in data:
                    raise RuntimeError(f"Unexpected cast pose, cost or duplicate command {costs}")
            hits = re.findall(rf"JKX_SHOVE slot=1 target=0 pull={int(bool(args.pull))} rank={rank} counter={rank} "
                              rf"speed=16 vz=128.00 hand={duration} ready={duration + 200} frame=(\d+)", server_data)
            if "JKX_DISARM " in server_data:
                raise RuntimeError("Fully resisted throw stripped a weapon")
            if len(hits) != 1 or "JKX_SHOVE" in owner_data + victim:
                raise RuntimeError("Expected one resisted shove on authority only")
            frame = int(hits[0])
            movement = r"JKX_MOVE client=0 .*?frame=(\d+) replay=0 .*?energy=(\d+) .*? y=(-?[\d.]+)"
            rows = re.findall(movement, server_data)
            before = next(float(y) for t, _, y in reversed(rows) if int(t) < frame)
            caster = next(float(y) for t, _, y in re.findall(
                movement.replace("client=0", "client=1"), server_data) if int(t) >= frame)
            for data in (server_data, victim):
                final = re.findall(movement, data)[-1]
                delta = float(final[2]) - before
                if int(final[1]) != 100 or (delta if args.pull else -delta) * (caster - before) <= 0 or f"JKX_HAND slot=0 pose={pose}" not in data:
                    raise RuntimeError(f"Counter pose, energy or displacement mismatch {final}, delta {delta}")
                print(pose, "rank", rank, "resisted displacement", delta)
            return
        if args.guard:
            authority = log.read_text(errors="replace")
            defender = (OUT / "client1/jkx/logs/prediction.log").read_text(errors="replace")
            attacker = (OUT / "client2/jkx/logs/prediction.log").read_text(errors="replace")
            if args.guard == "flash":
                check_clash_hud(authority, (defender, attacker))
                return
            if args.guard == "mutual":
                check_mutual_guard(authority, (defender, attacker))
                return
            check_guard(authority, attacker, defender, args.guard)
            return
        if args.contact or args.idle_blade:
            data = log.read_text(errors="replace")
            health = [int(x) for x in re.findall(r"JKX_MOVE client=0 .*?hp=(-?\d+)", data)]
            victim_log = OUT / "client1/jkx/logs/prediction.log"
            if health and args.academy_contact and not (args.pistol_contact or args.punch_contact):
                # PREDICT_END belongs to the attacker. The victim may still be one
                # snapshot behind the final return hit when that command completes.
                life, final_hp = re.findall(r"JKX_MOVE client=0 life=(\d+) .*?hp=(-?\d+)", data)[-1]
                wait(jobs[1], victim_log, re.compile(
                    rf"JKX_MOVE client=0 life={life} .*?hp={final_hp}\b"), timeout=10, server=server)
            remote = victim_log.read_text(errors="replace")
            observed = [int(x) for x in re.findall(r"JKX_MOVE client=0 .*?hp=(-?\d+)", remote)]
            if args.academy_contact and "def:damage_telefrag" in data:
                raise RuntimeError("Two combatants overlapped at spawn with an available second start")
            if args.pistol_contact:
                owner_log = (OUT / "client2/jkx/logs/prediction.log").read_text(errors="replace")
                pattern = r"JKX_SHOT slot=1 frame=(\d+) weapon=0 alt=0"
                shots = re.findall(pattern, data)
                if len(shots) != 2 or shots != re.findall(pattern, owner_log):
                    raise RuntimeError(f"Pistol command mismatch {shots} vs {re.findall(pattern, owner_log)}")
                damage = re.findall(r"client:0 health:-?\d+ damage:(\d+) armor:(\d+) attacker:player2 ", data)
                if len(damage) != 2 or any(int(taken) + int(absorbed) != 10 for taken, absorbed in damage):
                    raise RuntimeError(f"Incorrect pistol damage {damage}")
                accuracy = r"JKX_ACCURACY slot=1 target=0 weapon=0 eligible=(\d+) hits=(\d+)"
                credits = re.findall(accuracy, data)
                if credits != [("1", "1"), ("1", "2")] or any(re.search(accuracy, log) for log in (owner_log, remote)):
                    raise RuntimeError(f"Incorrect authoritative pistol accuracy {credits}")
                previews = owner_log.count("JKX_BOLT_PREVIEW ")
                receipts = owner_log.count("JKX_BOLT_HANDOFF ")
                print("Close pistol", shots, damage, "accuracy", credits, "preview", previews, "handoff", receipts)
                if previews != 2 or receipts != 2:
                    raise RuntimeError("Missing predicted or confirmed close pistol shots")
                launches = re.findall(r"JKX_LAUNCH slot=1 weapon=0 spawn=(\d+)", data)
                if len(set(launches)) != 2:
                    raise RuntimeError(f"Incorrect close shot identities {launches}")
                for trace in (owner_log, remote):
                    terminal = re.findall(r"JKX_BOLT_TERMINAL spawn=(\d+) owner=1", trace)
                    if terminal != launches or any(f"JKX_BOLT_RENDER spawn={spawn} " in trace for spawn in terminal):
                        raise RuntimeError(f"Incorrect first-impact snapshots {terminal} for {launches}")
                return
            if args.punch_contact:
                owner_log = (OUT / "client2/jkx/logs/prediction.log").read_text(errors="replace")
                pattern = r"JKX_PUNCH slot=1 frame=(\d+) punch=(\d) alt=0"
                strikes = re.findall(pattern, data)
                if [p for _, p in strikes] != ["1", "2"] or strikes != re.findall(pattern, owner_log):
                    raise RuntimeError(f"Melee command mismatch {strikes} vs {re.findall(pattern, owner_log)}")
                damage = re.findall(r"client:0 health:-?\d+ damage:(\d+) armor:(\d+) attacker:player2 ", data)
                if damage != [("10", "0"), ("12", "0")] or min(observed) != min(health):
                    raise RuntimeError(f"Melee damage {damage}, health {min(observed)} vs {min(health)}")
                for trace in (owner_log, data, remote):
                    poses = re.findall(r"JKX_PUNCH_POSE slot=1 .*?torso=(\S+)", trace)
                    if poses != ["BOTH_MELEE1", "BOTH_MELEE2"]:
                        raise RuntimeError(f"Melee playback {poses}")
                print("Predicted and remote punches", strikes, "server health and armor costs", damage)
                return
            style = {"dual": 6, "staff": 7, None: 2}[args.paired_contact]
            if args.idle_blade and args.academy_contact:
                # The idle sequence never sends the attack fixture's style cycle.
                # A ready blade has a remote stance, not an active JKX_REMOTE cut.
                style = 1
                if (not re.search(r"JKX_STYLE_SPAWN slot=1 life=\d+ style=1 queue=0\b", data)
                        or not re.search(r"JKX_BODY_POSE slot=1 .*?weapon=2 .*?gait=BOTH_SABERFAST_STANCE\b", remote)):
                    raise RuntimeError("Missing Academy fast ready blade on the server or observer")
            if args.limb_contact and not args.academy_contact:
                style = 3
                if not re.search(r"JKX_STYLE slot=1 time=\d+ style=3 queue=0\b", data):
                    raise RuntimeError("The Outcast attacker did not commit strong style")
            hits = [tuple(map(int, hit)) for hit in re.findall(saber_pass_pattern(style), data)]
            attacker = (OUT / "client2/jkx/logs/prediction.log").read_text(errors="replace")
            if args.limb_contact:
                event = r"JKX_LIMB slot=0 life=(\d+) region=(\d+) point=(\S+ \S+ \S+) velocity=(\S+ \S+ \S+) shown=(\d)"
                sent = re.findall(event, data)
                if len(sent) != 1 or sent[0][-1] != "0":
                    raise RuntimeError(f"Expected a single dedicated server cut on the victim, got {sent}")
                pose = rf"JKX_DEATH_POSE slot=0 life={sent[0][0]} pose=(\d+) time=(\d+)"
                selected = re.findall(pose, data)
                for peer in (remote, attacker):
                    if re.findall(event, peer) != [(*sent[0][:-1], "1")]:
                        raise RuntimeError(f"Cut disagreement {sent} vs {re.findall(event, peer)}")
                    if len(selected) != 1 or re.findall(pose, peer) != selected:
                        raise RuntimeError(f"Fatal contact pose mismatch {selected} vs {re.findall(pose, peer)}")
                print("Fatal saber pose and severed limb", selected, sent)
                # Wait until both peers present the actual cut. Inspect the victim
                # on each side of an ordinary respawn in the same client slot.
                victim = OUT / "client1/jkx"
                advance = victim / "reattach.next"
                advance.write_text("echo CUT_START\nlistSpawnArgs player1\necho CUT_END\n"
                                   "waitMsec 4500\nset in_presentationViewProbeAttack 1\nwaitMsec 400\n"
                                   "set in_presentationViewProbeAttack 0\nwaitMsec 1200\n"
                                   "echo LIVE_START\nlistSpawnArgs player1\necho LIVE_END\n")
                advance.replace(victim / "reattach.cfg")
                wait(jobs[1], victim_log, "LIVE_END", server=server)
                restored = victim_log.read_text(errors="replace")
                cut = restored.partition("CUT_START")[2].partition("CUT_END")[0]
                live = restored.partition("LIVE_START")[2].partition("LIVE_END")[0]
                for key in ('"limbOriginalMask"', '"limbBodyModel"'):
                    if key not in cut or key in live or '"classname"' not in live:
                        raise RuntimeError(f"Failed to restore {key} after cut")
                if not re.search(rf"JKX_MOVE client=0 life={int(sent[0][0])+1} .*?hp=[1-9]", restored):
                    raise RuntimeError("Missing new life after limb removal")
                print("Restored limb and cleared mask on respawn")
            swept = args.academy_contact and args.saber_damage_mode != 0
            if args.academy_contact and args.idle_blade and args.saber_damage_mode == 1:
                if (not health or not observed or min(health) < 100 or min(observed) < 100
                        or any("SABER_PLAYER_PASS " in trace for trace in (data, remote, attacker))
                        or "attacker:player2 " in data):
                    raise RuntimeError(f"Expected no ready-blade damage in Academy mode one {hits}")
                print("Academy mode one ready blade remained harmless")
                return
            if (not health or not observed or not hits or min(observed) != min(health)
                    or "SABER_PLAYER_PASS " in remote or "SABER_PLAYER_PASS " in attacker):
                raise RuntimeError(f"Missing or client-generated damage {hits}")
            if args.protected_contact:
                if not any(damage > (1 if args.academy_contact else 5) for _, damage, _, _ in hits) or set(health) != {100} or set(observed) != {100}:
                    raise RuntimeError(f"Expected protected contact, got {hits} at {set(health)} and {set(observed)}")
                print("Protected saber contacts", hits, "server and client health 100")
                return
            if args.academy_contact:
                # The FFA spawn bonus decays independently of damage. Compare each actual split,
                # then verify the resulting health on both machines rather than charging decay to the blade.
                damage_rows = academy_saber_splits(data, hits, style)
                transitions = [hp for i, hp in enumerate(observed) if not i or hp != observed[i - 1]]
                skipped = skipped_saber_samples(data, remote, attacker, life, hits, damage_rows) if swept else set()
                coalesced_from = None
                pending_pain = []
                for i, ((tick, _, _, _), (before, taken, _)) in enumerate(zip(hits, damage_rows)):
                    after = before - taken
                    if after not in health:
                        raise RuntimeError(f"Missing authoritative health {after}")
                    if after not in observed and tick in skipped and coalesced_from is None:
                        continue
                    # Adjacent hits can land in one snapshot. For a longer
                    # interval prove both hits fell between consecutive replays.
                    if (swept and after not in observed and i + 1 < len(hits)
                            and damage_rows[i + 1][0] == after
                            and (hits[i + 1][0] == tick + 16 or between_saber_replays(
                                data, remote, life, tick, hits[i + 1][0], before, after, after - damage_rows[i + 1][1]))):
                        if coalesced_from is None:
                            coalesced_from = before
                        if re.search(rf"JKX_PAIN_SENT slot=0 life={life} time={tick} health={after}\b", data):
                            pending_pain.append((tick, after))
                        continue
                    if after not in observed:
                        raise RuntimeError(f"Missing replicated health {after}")
                    if coalesced_from is not None:
                        if (coalesced_from, after) not in zip(transitions, transitions[1:]):
                            raise RuntimeError(f"Missing coalesced health transition {coalesced_from} to {after}")
                        check_coalesced_pain(data, remote, attacker, life, pending_pain, tick, after)
                        pending_pain.clear()
                        print("Coalesced hits", coalesced_from, "to", after)
                        coalesced_from = None
                print(f"Academy health before hit, damage and shield spent {damage_rows}")
            expected = [health[0]]
            idle_damage, idle_delay = (1, 350) if args.academy_contact else (5, 200)
            last_hit = last_idle = -1000
            totals = {}
            if swept:
                for t, rate, length, fraction, raw, amount in re.findall(
                        r"JKX_SABER_RAY t=(\d+) attacker=player2 target=player1 rate=([\d.]+) length=([\d.]+) "
                        r"fraction=([\d.]+) trace=(\d+) damage=(\d+)", data):
                    value = float(rate) * float(length) * (1 - float(fraction)) * 0.1 * 0.33
                    if float(rate) == 1:
                        value = 1
                    if not math.ceil(value - 1e-5) <= int(raw) <= math.ceil(value + 1e-5):
                        raise RuntimeError(f"Incorrect Academy ray at {t} expected {value}, got {raw}")
                    if int(amount) != int(raw) * 3 // 2:
                        raise RuntimeError(f"Incorrect unarmed defender scaling at {t}: {raw} to {amount}")
                    totals[int(t)] = totals.get(int(t), 0) + int(amount)
            strikes = {tuple(map(int, row)) for row in re.findall(
                rf"JKX_CUT slot=1 frame=\d+ move=(\d+) start=(\d+) end=(\d+) phase=2 style={style} ", data)}
            for time_ms, damage, move, trace in hits:
                if swept:
                    if totals.get(time_ms) != damage:
                        raise RuntimeError(f"Incorrect Academy sweep {totals} vs {hits}")
                elif args.paired_contact and damage != idle_damage:
                    start, end = next((a, b) for m, a, b in strikes if m == move and a <= time_ms <= b)
                    ramp = max(2, 140 * min(time_ms - start, end - time_ms) // (end - start))
                    if abs(trace - ramp) > 1 or damage != trace * 3 // 2:
                        raise RuntimeError(f"Incorrect paired ramp {ramp} for {hits}")
                elif damage != (trace * 3 // 2 if args.academy_contact else trace) or trace not in (idle_damage, 100 if style == 3 else 60):
                    raise RuntimeError(f"Incorrect damage for style {style}: {hits}")
                if trace == idle_damage:
                    if time_ms <= last_idle + idle_delay:
                        raise RuntimeError(f"Idle deadline {hits}")
                    last_idle = time_ms
                elif not swept and time_ms <= last_hit + 100:
                    raise RuntimeError(f"Attack deadline {hits}")
                last_hit = time_ms
                if args.academy_contact:
                    last_idle = time_ms
                expected.append(expected[-1] - damage)
            changes = [hp for i, hp in enumerate(health) if not i or hp != health[i - 1]]
            if not args.academy_contact and changes[:len(expected)] != expected:
                raise RuntimeError(f"Server health {changes} vs hits {hits}")
            if args.idle_blade:
                if len(hits) < 2 or any(damage != idle_damage or move != 1 for _, damage, move, _ in hits):
                    raise RuntimeError(f"Missing sustained ready-blade contact {hits}")
            elif "JKX_REMOTE slot=1 " not in remote or not any(damage > idle_damage for _, damage, _, _ in hits):
                raise RuntimeError(f"Missing remote saber attack {hits}")
            print("Server hits", hits, "health", changes, "replicated minimum", min(observed))
            return
        for slot in range(args.clients):
            path = OUT / f"client{slot+1}/jkx/logs/prediction.log"
            if "cannot be changed in multiplayer" in path.read_text(errors="replace"):
                raise RuntimeError("Movement input rejected")
            local = check_jump(path, slot)
            authority = check_jump(log, slot)
            check_combat(path, log, slot)
            if not (args.latency or args.drop or args.jitter) and local != authority:
                raise RuntimeError(f"Clean loopback diverged {local} vs {authority}")
        print(log)
        print('Prediction checks passed. Closing loopback clients and server.', flush=True)
    finally:
        for job in reversed(jobs):
            if job.poll() is None:
                job.terminate()
                job.wait(timeout=10)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--compile", action="store_true")
    parser.add_argument("--hud-arena", help="Staged Classic HUD map, e.g. ffa_raven or jk3/ffa2")
    parser.add_argument("--hud", choices=("ffa","duel"))
    parser.add_argument("--hud-only", action="store_true",
                        help="Check hidden Vulkan HUD on a staged arena without qualifying packed lighting")
    parser.add_argument("--clients", type=int, choices=[1, 2, 3, 4], default=1)
    parser.add_argument("--x", type=int, required=True, help="Secondary display window X")
    for option in ("latency", "jitter", "drop"):
        parser.add_argument("--" + option, type=int, default=0)
    scenario = parser.add_mutually_exclusive_group()
    scenario.add_argument("--teleport", choices=("jk2", "jk3"),
                          help="Predict an inactive-flag portal and verify authoritative arrival on Pit")
    parser.add_argument("--siege-content", choices=("installed", "compile", "charge-light"),
                        help="Siege arena source (default: installed, then compile or charge-light)")
    scenario.add_argument("--siege-starts", action="store_true",
                          help="Two-player Vulkan Korriban activation of authored spawn pools without objectives")
    scenario.add_argument("--siege-objectives", action="store_true",
                          help="Two-player Vulkan Korriban gate, objectives, counter and Siege respawns")
    scenario.add_argument("--arena-settings", choices=("jk2/ffa_raven", "jk3/ffa2"),
                          help="Check effective server restrictions before and after a global restart")
    scenario.add_argument("--foundations", choices=("jk2/ffa_raven", "jk3/ffa2"),
                          help="Two-client Vulkan rejection, scoreboard and spectator handoff on staged arenas")
    parser.add_argument("--g0", action="store_true", help="Run the arena warmup, notice and rotation checks with --foundations")
    parser.add_argument("--stale-commands", action="store_true", help="Test held input and loss with --foundations")
    parser.add_argument("--academy-teams", action="store_true", help="Check Team FFA spawns and forced alignment")
    parser.add_argument("--academy-combat", action="store_true", help="Exercise saber and pistol after Academy spawn")
    scenario.add_argument("--academy-spawn", choices=("ffa3", "ffa1", "ffa2", "ffa4", "ffa5", "duel8", "ctf1"))
    parser.add_argument("--ctf-hud", action="store_true", help="Capture Academy CTF team HUD and flag transitions")
    scenario.add_argument("--saber-menu", action="store_true", help="Check Academy FFA2 saber previews and pending userinfo")
    scenario.add_argument("--lock", nargs="?", const="taps", choices=("taps", "cw", "ccw", "timeout", "push", "disconnect"))
    scenario.add_argument("--guard", choices=("held", "release", "approach", "mutual", "flash"))
    parser.add_argument("--paired-contact", choices=("dual", "staff"))
    parser.add_argument("--limb-contact", action="store_true", help="Require a replicated lethal saber cut")
    parser.add_argument("--academy-contact", action="store_true", help="Run the Pit contact fixture with Academy FFA gear")
    parser.add_argument("--saber-damage-mode", type=int, choices=(0, 1, 2), default=1,
                        help="Academy saber damage policy, timed ramp (0), swept (1), swept plus idle (2)")
    scenario.add_argument("--contact", action="store_true")
    parser.add_argument("--protected-contact", action="store_true",
                        help="Check server and client health under spawn protection in Outcast contact")
    scenario.add_argument("--idle-blade", action="store_true")
    scenario.add_argument("--disarm", action="store_true")
    scenario.add_argument("--escape", action="store_true")
    scenario.add_argument("--recovery", type=int, choices=(1, 2, 3))
    scenario.add_argument("--getup", choices=("quick", "force"))
    scenario.add_argument("--kick", action="store_true")
    scenario.add_argument("--cartwheel", choices=("left", "right"),
                          help="Check lateral Academy saber attacks with an observing client")
    scenario.add_argument("--reciprocal", type=int, choices=(1, 2), help="Client that initiates reciprocal Grip")
    scenario.add_argument("--idle-variation", action="store_true", help="Check Academy MP idle timing and interruption on two clients")
    scenario.add_argument("--gesture", action="store_true", help="Check shared MP gestures with a second observer")
    scenario.add_argument("--gait-fix", type=int, choices=(0, 1),
                          help="Check Academy pistol run/walk limits with server-selected g_fixRunWalkAnims")
    scenario.add_argument("--grip", type=int, choices=(1, 2, 3))
    scenario.add_argument("--grip-absorb", action="store_true",
                          help="Check Academy Absorb denial and interruption during one held Grip")
    scenario.add_argument("--charge-guard", action="store_true", help="Cast Lightning toward an owned wall charge")
    scenario.add_argument("--sentry", choices=["clear", "blocked", "reject", "expiry", "exhaust", "destroy"])
    scenario.add_argument("--binoculars", choices=["pickup", "empty", "selector"])
    scenario.add_argument("--bacta", action="store_true", help="Pick up and use a medpac after Lightning")
    scenario.add_argument("--fanout", action="store_true", help="Rank-three Lightning against two live players")
    parser.add_argument("--private-duel-exit", choices=("victory", "draw", "disconnect", "spectator"),
                        help="After --private-duel, verify the server decision and replicated cleanup")
    scenario.add_argument("--private-duel", action="store_true",
                          help="Challenge, accept and draw both sabers in FFA on two peers")
    scenario.add_argument("--drain", type=int, choices=(1, 2, 3), help="Check Drain payment, transfer and reconciliation")
    scenario.add_argument("--lightning", type=int, choices=(1, 2, 3))
    parser.add_argument("--seeing", type=int, choices=(1, 2, 3))
    parser.add_argument("--outcast-seeing", action="store_true", help="Use the same test rank for Mind Trick and Seeing on Outcast")
    scenario.add_argument("--trick", type=int, choices=(1, 2, 3))
    for power in ("--push", "--pull"):
        scenario.add_argument(power, nargs="?", const=1, type=int, choices=(1, 2, 3))
    scenario.add_argument("--reject-saber", action="store_true")
    scenario.add_argument("--reject-input", action="store_true")
    scenario.add_argument("--reject", action="store_true")
    parser.add_argument("--speed-jump", action="store_true", help="Cast Speed before the acrobatics fixture")
    scenario.add_argument("--acrobatics", choices=("back", "front", "left", "right", "runleft", "runright",
                                                  "reboundleft", "reboundright"))
    scenario.add_argument("--roll-stab", action="store_true", help="Attack during the final 250 ms of an Academy forward roll")
    scenario.add_argument("--roll", action="store_true", help="Check predicted running roll and remote playback in Pit")
    scenario.add_argument("--use-repeat", action="store_true", help="Check repeated use and release on a Pit server")
    parser.add_argument("--use-brush", action="store_true", help="Aim --use-repeat at a repeatable solid panel")
    parser.add_argument("--fallers", action="store_true", help="Add timed and panel-activated Academy fallers")
    parser.add_argument("--world-movers", action="store_true", help="Verify replicated mover poses and brush/glass activation")
    scenario.add_argument("--landing", action="store_true", help="Check shallow and ordinary landing channels in Pit")
    scenario.add_argument("--flips", action="store_true")
    scenario.add_argument("--expiry", type=int, choices=(1, 2, 3))
    scenario.add_argument("--mobility", type=int, choices=(1, 2, 3))
    scenario.add_argument("--crossing", choices=("outbound", "return"))
    scenario.add_argument("--throw", action="store_true")
    scenario.add_argument("--dual-throw", action="store_true", help="Check Academy offhand retention during a throw")
    scenario.add_argument("--throw-guard", type=int, nargs="?", const=3, choices=(1, 2, 3))
    scenario.add_argument("--styles", action="store_true")
    scenario.add_argument("--lunge", action="store_true")
    scenario.add_argument("--aerial", choices=("flip", "cut", "leap", "empty"))
    scenario.add_argument("--rear", choices=("fast", "medium", "strong", "crouch", "empty"))
    scenario.add_argument("--scope", action="store_true")
    scenario.add_argument("--rocket", type=int, choices=(350, 680, 1700))
    scenario.add_argument("--deploy", action="store_true")
    scenario.add_argument("--empty", type=int, choices=(8, 9, 10))
    scenario.add_argument("--packs", action="store_true")
    scenario.add_argument("--death-packs", action="store_true", help="Prime the owner's deployed detpack on death")
    scenario.add_argument("--arsenal", action="store_true")
    parser.add_argument("--retail-selection", action="store_true",
                        help="Use Outcast weapon numbers instead of slot impulses during --arsenal")
    scenario.add_argument("--bolt-hit", action="store_true", help="Check a close Bryar hit on both clients")
    parser.add_argument("--capture-bolts", action="store_true", help="Capture graphics during --arsenal, --charge or --bolt-hit")
    scenario.add_argument("--charge", action="store_true")
    scenario.add_argument("--shock-respawn", action="store_true")
    scenario.add_argument("--respawn", action="store_true")
    scenario.add_argument("--outcast-models", action="store_true", help="Check Outcast model and voice on both peers")
    scenario.add_argument("--outcast-teams", action="store_true", help="Check team_model and team skins on Imperial Labs")
    scenario.add_argument("--reconnect", action="store_true")
    scenario.add_argument("--listen-defer", choices=("jk2", "jk3"), help="Release queued bodies via listen-server addbot")
    scenario.add_argument("--pause-feedback", choices=("jk2", "jk3"), help="Check pain cooldown through a match pause")
    scenario.add_argument("--team-notices", choices=("jk2", "jk3"), help="Check private and team print recipients")
    scenario.add_argument("--team-review", choices=("jk2", "jk3"), help="Check team membership through match review")
    scenario.add_argument("--style-travel", choices=("jk2", "jk3"), help="Carry two distinct saber styles across FFA maps")
    parser.add_argument("--last-alt", action="store_true", help="Request guided fire with one remaining rocket")
    parser.add_argument("--academy-restrictions", choices=("selective", "saber"))
    parser.add_argument("--academy-rank-reset", action="store_true")
    parser.add_argument("--pistol-contact", action="store_true")
    parser.add_argument("--punch-contact", action="store_true")
    parser.add_argument("--melee-lightning", action="store_true",
                        help="Use Academy's unarmed caster with --lightning")
    parser.add_argument("--academy-melee", action="store_true")
    parser.add_argument("--academy-skins", action="store_true", help="Request red and blue Academy roster skins")
    parser.add_argument("--academy-appearances", action="store_true",
                        help="Check modular Jedi, tint, non-roster bodies and alternate skins on FFA2")
    parser.add_argument("--academy-fallback", action="store_true",
                        help="Check rejected menu skins, absent parts and Jedi siege defaults on FFA2")
    parser.add_argument("--academy-models", action="store_true")
    parser.add_argument("--appearance-swap", action="store_true",
                        help="Replace the second player's model while moving and verify the pose and weapon on each peer")
    parser.add_argument("--academy-hilts", action="store_true")
    parser.add_argument("--academy-dual-jump", action="store_true",
                        help="Check ordinary forward+jump+attack selection, both impulses and Force cost on FFA2")
    scenario.add_argument("--academy-stores", action="store_true")
    scenario.add_argument("--academy-pickup", action="store_true")
    scenario.add_argument("--team-power", choices=("energy", "heal"))
    duel_test = parser.add_mutually_exclusive_group()
    duel_test.add_argument("--power-targets", action="store_true")
    duel_test.add_argument("--power-regen", action="store_true")
    duel_test.add_argument("--power-drop", type=int, choices=range(4))
    duel_test.add_argument("--power-partial", action="store_true")
    duel_test.add_argument("--power-timeout", action="store_true")
    duel_test.add_argument("--power-roles", action="store_true")
    duel_test.add_argument("--power-rounds", action="store_true")
    duel_test.add_argument("--power-duel", action="store_true")
    duel_test.add_argument("--duel-series", action="store_true")
    duel_test.add_argument("--duel-drop", type=int, choices=(0, 1, 2))
    duel_test.add_argument("--duel-draw", action="store_true", help="Resolve a scoreless one-minute Academy Duel")
    args = parser.parse_args()
    if args.hud_only and not (args.hud and args.hud_arena):
        parser.error("--hud-only requires --hud and --hud-arena")
    if args.siege_content and not (args.siege_starts or args.siege_objectives):
        parser.error("--siege-content requires --siege-starts or --siege-objectives")
    if args.g0 and not args.foundations:
        parser.error("--g0 requires --foundations")
    if args.stale_commands and (not args.foundations or args.g0 or args.latency or args.jitter or args.drop):
        parser.error("--stale-commands controls loss and requires --foundations alone")
    if args.saber_menu:
        if (args.clients != 1 or args.latency or args.jitter or args.drop or args.academy_teams
                or args.academy_combat or args.academy_hilts or args.academy_restrictions or args.academy_models
                or args.academy_dual_jump or args.academy_melee or args.academy_rank_reset or args.academy_contact):
            parser.error("--saber-menu uses one unimpaired Academy FFA2 client with the default loadout")
        args.academy_spawn = "ffa2"
    if args.grip_absorb:
        if args.hud or args.latency or args.jitter or args.drop or args.academy_spawn:
            parser.error("--grip-absorb uses the unimpaired Academy contact arena")
        args.grip = 3
        args.academy_contact = True
    if args.retail_selection and not args.arsenal:
        parser.error("--retail-selection requires --arsenal")
    if args.acrobatics and args.acrobatics.startswith("rebound") and not args.academy_contact:
        parser.error("Wall rebounds require --academy-contact")
    if args.speed_jump and not args.acrobatics:
        parser.error("--speed-jump needs --acrobatics")
    if (args.duel_series or args.duel_draw or args.duel_drop is not None) and (args.academy_spawn != "duel8" or args.clients != 3):
        parser.error("Duel rotation requires --academy-spawn duel8 --clients 3")
    if args.power_regen or args.power_targets:
        args.power_duel = True
        if args.clients != 3:
            parser.error("Power Duel regeneration and targeting need three clients")
    if args.power_rounds or args.power_roles or args.power_timeout or args.power_partial or args.power_drop is not None:
        args.power_duel = True
        if args.clients != 4:
            parser.error("Power Duel round rotation needs four clients")
    if args.power_duel and (args.academy_spawn != "duel8" or args.clients not in (3, 4)):
        parser.error("Power Duel requires three or four clients on duel8")
    if args.academy_rank_reset and args.academy_spawn != "ffa2":
        parser.error("--academy-rank-reset requires --academy-spawn ffa2")
    if args.academy_melee and (args.academy_spawn != "ffa2" or args.academy_combat or args.academy_teams
                               or args.academy_hilts or args.academy_restrictions):
        parser.error("--academy-melee requires ordinary FFA2 starts")
    if args.academy_fallback:
        args.academy_appearances = True
    if args.academy_appearances and args.academy_skins:
        parser.error("Choose either --academy-appearances or --academy-skins")
    if args.academy_skins or args.academy_appearances:
        args.academy_models = True
    if args.appearance_swap:
        if not (args.outcast_models or (args.academy_models and args.academy_spawn == "ffa2" and
                                        not args.academy_fallback and not args.academy_combat and not args.team_power)):
            parser.error("--appearance-swap requires --outcast-models or --academy-models --academy-spawn ffa2")
        args.clients = 2
    if args.academy_models and args.academy_spawn != "ffa2":
        parser.error("--academy-models requires --academy-spawn ffa2")
    if args.ctf_hud and (args.academy_spawn != "ctf1" or args.clients != 4):
        parser.error("--ctf-hud requires --academy-spawn ctf1 --clients 4")
    if args.academy_spawn == "ctf1" and (args.clients not in (2, 4) or args.academy_combat or args.academy_hilts or args.academy_teams):
        parser.error("CTF spawn checks require two or four clients without FFA options")
    if args.academy_spawn == "duel8" and ((not args.power_duel and args.clients not in (2, 3)) or args.academy_teams or args.academy_combat):
        parser.error("Duel requires two or three clients without teams or pistol combat")
    if args.academy_restrictions and (args.academy_spawn != "ffa2" or args.clients != 1 or args.academy_combat
                                      or args.academy_teams or args.academy_hilts):
        parser.error("--academy-restrictions requires one --academy-spawn ffa2 client without combat")
    if args.academy_dual_jump and (args.academy_spawn != "ffa2" or args.clients != 1 or args.academy_hilts
                                   or args.academy_combat or args.academy_teams or args.academy_restrictions
                                   or args.academy_melee or args.team_power or args.academy_rank_reset):
        parser.error("--academy-dual-jump requires one unrestricted --academy-spawn ffa2 client")
    if args.academy_hilts:
        if not args.academy_spawn or args.academy_teams:
            parser.error("--academy-hilts requires --academy-spawn in FFA")
        args.academy_combat = True
    if args.team_power:
        args.clients = 2
        args.academy_spawn = "pit_mp_contact"
        args.academy_teams = True
    if args.outcast_seeing:
        if not args.trick or args.seeing or args.academy_contact:
            parser.error("--outcast-seeing requires --trick and an Outcast arena")
        args.seeing = args.trick
    elif args.seeing:
        if not args.trick:
            parser.error("--seeing requires --trick")
        args.academy_contact = True
    if args.limb_contact and (not args.contact or args.pistol_contact or args.punch_contact or args.protected_contact):
        parser.error("--limb-contact needs a damaging saber --contact scenario")
    if args.protected_contact and (not args.contact or args.academy_contact or args.pistol_contact
                                   or args.punch_contact or args.paired_contact):
        parser.error("--protected-contact needs the Outcast --contact scenario")
    if args.pistol_contact:
        if not args.contact or args.paired_contact or args.punch_contact:
            parser.error("--pistol-contact needs --contact without saber pairs or punches")
        args.academy_contact = True
    if args.punch_contact:
        if not args.contact or args.paired_contact:
            parser.error("--punch-contact needs --contact without saber pairs")
        args.academy_contact = True
    if args.dual_throw:
        if args.hud or args.latency or args.jitter or args.drop or args.academy_spawn or args.paired_contact:
            parser.error("--dual-throw needs the unimpaired Academy contact pair")
        args.academy_contact = True
        args.clients = 2
    if args.cartwheel:
        if args.academy_spawn or args.hud:
            parser.error("--cartwheel uses the Academy contact arena without HUD capture")
        args.clients = 2
        args.academy_contact = True
    if args.paired_contact:
        if not (args.contact or args.cartwheel):
            parser.error("--paired-contact requires --contact or --cartwheel")
        args.academy_contact = True
    if args.roll_stab:
        args.roll = args.academy_contact = True
    if args.binoculars == "selector":
        args.academy_contact = True
    if args.melee_lightning:
        if not args.lightning:
            parser.error("--melee-lightning requires --lightning")
        args.academy_contact = True
    if args.roll and (args.hud or args.latency or args.jitter or args.drop or args.academy_spawn):
        parser.error("--roll requires an unimpaired Pit arena without HUD capture")
    if args.world_movers and (not args.use_brush or args.fallers):
        parser.error("--world-movers requires --use-repeat --use-brush without --fallers")
    if args.fallers and not (args.use_brush and args.academy_contact):
        parser.error("--fallers requires --academy-contact --use-repeat --use-brush")
    if args.use_brush and not args.use_repeat:
        parser.error("--use-brush requires --use-repeat")
    if args.use_repeat and (args.clients != 1 or args.hud or args.latency or args.jitter or args.drop or args.academy_spawn):
        parser.error("--use-repeat requires one unimpaired local client in the Pit contact arena")
    if args.landing and (args.clients != 1 or args.hud or args.latency or args.jitter or args.drop):
        parser.error("--landing requires a single unimpaired local client without HUD capture")
    if args.gait_fix is not None:
        if args.hud or args.latency or args.jitter or args.drop:
            parser.error("--gait-fix requires an unimpaired loopback pair without HUD probes")
        args.academy_contact = True
        args.clients = 2
    if args.idle_variation:
        if args.hud or args.latency or args.jitter or args.drop or args.academy_spawn:
            parser.error("--idle-variation requires the unimpaired contact arena without HUD probes")
        args.academy_contact = True
        args.clients = 2
    if args.gesture:
        if args.hud or args.latency or args.jitter or args.drop:
            parser.error("--gesture requires an unimpaired loopback pair without HUD probes")
        args.clients = 2
    if args.academy_contact and args.lightning and args.academy_spawn:
        parser.error("Academy Lightning needs the dedicated contact arena without --academy-spawn")
    if args.death_packs and args.clients != 1:
        parser.error("--death-packs requires a single client")
    if args.private_duel_exit and not args.private_duel:
        parser.error("--private-duel-exit requires --private-duel")
    if args.private_duel:
        if args.hud or args.hud_arena or args.latency or args.jitter or args.drop or args.clients > 2:
            parser.error("--private-duel requires two unimpaired FFA clients")
        args.clients = 2
    if args.academy_contact and not (args.private_duel or args.death_packs or args.disarm or args.scope or args.respawn or args.reconnect or args.contact or args.idle_blade or args.trick or args.bacta or args.binoculars
                                     or args.kick or args.cartwheel or args.recovery or args.grip or args.gesture or args.gait_fix is not None or args.idle_variation or args.dual_throw or args.lightning or args.drain or args.acrobatics or args.landing or args.use_repeat or args.roll):
        parser.error("--academy-contact requires --private-duel, --death-packs, --disarm, --scope, --respawn, --reconnect, --contact, --kick, --cartwheel, --idle-blade, --trick, --bacta, --recovery, --grip, --gesture, --gait-fix, --idle-variation, --dual-throw, --lightning, --drain, --acrobatics, --landing, --use-repeat, --roll or --binoculars")
    if (args.academy_teams or args.academy_combat) and not args.academy_spawn:
        parser.error("--academy-teams and --academy-combat require --academy-spawn")
    if args.listen_defer or args.pause_feedback or args.team_notices or args.team_review:
        if args.compile or args.hud or args.hud_arena or args.clients != 1 or args.academy_contact:
            parser.error("Listen scenarios use an existing FFA arena, one host and one observer")
        listen_defer(args)
        raise SystemExit(0)
    if args.style_travel:
        if args.compile or args.hud or args.hud_arena:
            parser.error("--style-travel uses two existing staged FFA maps")
        style_travel(args)
        raise SystemExit(0)
    if args.academy_spawn:
        if args.compile or args.hud or args.hud_arena:
            parser.error("--academy-spawn uses an existing staged map without Pit or HUD setup")
        academy_spawn(args)
        raise SystemExit(0)
    if args.clients > 2:
        parser.error("More than two explicit clients requires --academy-spawn")
    if (args.expiry or args.mobility) and args.clients != 1:
        parser.error("--expiry and --mobility measure a single local player")
    if args.last_alt and args.empty != 8:
        parser.error("--last-alt requires --empty 8")
    if args.lunge and args.clients != 1:
        parser.error("--lunge checks unobstructed single-client movement")
    if args.sentry or args.bacta or args.aerial in ("cut", "flip") or args.rear or args.guard or args.crossing or args.getup or args.kick or args.rocket or args.disarm or args.escape or args.reciprocal or args.grip or args.lightning or args.drain or args.recovery or args.trick or args.lock or args.contact or args.idle_blade or args.push or args.pull or args.throw_guard:
        args.clients = 2
    if args.outcast_teams and (args.compile or args.hud or args.hud_arena):
        parser.error("--outcast-teams uses the staged Imperial Labs map")
    if args.bolt_hit or args.outcast_models or args.outcast_teams:
        args.clients = 2
    if args.charge_guard:
        if args.clients != 1:
            parser.error("--charge-guard requires one player")
        args.lightning = 3
    if args.reconnect:
        # Keep two active peers in DM while the third watches and reconnects.
        args.clients = 3
    if args.shock_respawn:
        args.lightning = 3
        args.clients = 2
    if args.fanout:
        args.lightning = 3
        args.clients = 3
    run(args)
