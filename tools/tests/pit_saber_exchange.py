# Copyright (C) 2026 JKX
"""Trace Pit encounters in JKX, with optional Outcast reference runs and explicit clip capture."""

import argparse
import math
from collections import Counter
from contextlib import contextmanager
from pathlib import Path
import re
import shutil
import subprocess
import sys
import threading
import wave


# A standalone number can be printed from a console script without nested string quoting.
CONTROLLED_LEDGE_MARKER = 841027


def check_player_pass_damage(trace, hits):
    # WP_SaberApplyDamage caps the incoming pass. G_Damage then applies armor
    # and the anatomical multiplier, so a head strike can take over 50 health.
    player_passes = re.findall(
        r"^SABER_PLAYER_PASS t=(\d+) attacker=(\S+) armed=([01]) incoming=(\d+)$", trace, re.M)
    for tick, attacker, armed, incoming in player_passes:
        low, high = (5, 50) if armed == "1" else (25, 100)
        if not low <= int(incoming) <= high:
            raise RuntimeError(f"At {tick} ms {attacker} dealt {incoming} before armor and location, expected {low}..{high}")
    prepared = Counter((tick, attacker) for tick, attacker, _, _ in player_passes)
    reported = Counter((tick, attacker) for attacker, victim, tick, _ in hits if victim == "player1")
    if reported - prepared:
        raise RuntimeError(f"Player damage missing a corresponding capped pass: {reported - prepared}")
    print(f"Verified incoming damage limits on {len(player_passes)} player passes.")


def check_shielded_contact(trace):
    # Compare actual health and shield loss with Outcast's two successive location rules.
    samples = {}
    flight_rates = {}
    shield = 25
    qualified = 0
    pending = None
    for line in trace.splitlines():
        flight = re.match(r"SABER_NPC_FLIGHT t=(\d+) baseDamage=([\d.]+) .* actor=tavion$", line)
        if flight:
            flight_rates[flight[1]] = float(flight[2])
        sample = re.match(r"SABER_HIT_LOCATION t=(\d+) victim=player1 .*?fraction=([\d.]+) quarters=(\d+)", line)
        if sample:
            samples.setdefault(sample[1], []).append((float(sample[2]), int(sample[3])))
        split = re.match(r"client:\d+ health:(-?\d+) damage:(\d+) armor:(\d+) attacker:tavion .* def:(damage_saber_\w+)", line)
        if split:
            pending = (int(split[1]), int(split[2]), int(split[3]), split[4], shield)
            shield -= int(split[3])
        hit = re.match(r"JKX_DUELIST_HIT tavion player1 (-?\d+) t=(\d+) damage=(\d+) power=(\d+) .* total=([\d.]+)", line)
        if not hit or pending is None:
            continue
        before, damage, spent, definition, initial = pending
        pending = None
        regions = samples.get(hit[2], [])
        if initial <= 0 or not regions or not regions[0][0]:
            continue
        fraction, critical = max(regions, key=lambda region: region[0])
        base = flight_rates.get(hit[2], 0.1 if definition == "damage_saber_contact" else 2.5 * int(hit[4]))
        raw = math.ceil(max(5, min(50, 50 * fraction * base, float(hit[5]) * critical / 4)))
        absorbed = min(initial, math.ceil(raw * 0.4))
        expected = math.ceil((raw - absorbed) * regions[0][1] / 4)
        applied = min(expected, before - 1) if definition == "damage_saber_contact" else expected
        if (spent, damage, before - int(hit[1])) != (absorbed, expected, applied):
            raise RuntimeError(f"At {hit[2]} ms expected shield loss {absorbed} and health loss {applied}, got {split or line}, shield loss {spent}, damage {damage}")
        if spent and regions[0][1] != 4:
            qualified += 1
            print(f"At {hit[2]} ms, {raw} incoming damage spent {spent} shield and took {applied} health.")
    if not qualified:
        raise RuntimeError("No shielded strike with a non-neutral anatomical damage multiplier")


@contextmanager
def pit_fixture_script(profile, obstruction, functions):
    if not obstruction and not functions:
        yield
        return
    script = profile / "jkx/maps/jk2/pit.script"
    script.parent.mkdir(parents=True, exist_ok=True)
    with script.open("x", encoding="ascii") as output:
        output.write("\n".join(functions))
        if obstruction:
            output.write("""
void obstructReturn() {
    entity caster;
    while (!caster) {
        if ($luke.getIntKey("npc_saber_return")) {
            caster = $luke;
        } else if ($desann.getIntKey("npc_saber_return")) {
            caster = $desann;
        } else {
            sys.waitFrame();
        }
    }
    float joint = caster.getJointHandle("rhand");
    while (sys.vecLength(caster.getJointPos(joint) - caster.getVectorKey("npc_saber_position")) > 32
           || caster.getKey("saberDroppedVelocity") != "") {
        sys.waitFrame();
    }
    sys.println("WRIST_BLOCK " + caster.getName());
    float until = sys.getTime() + 3.3;
    while (sys.getTime() < until) {
        $wrist_panel.setOrigin(caster.getJointPos(joint));
        sys.waitFrame();
    }
    $wrist_panel.remove();
    sys.println("WRIST_CLEAR");
}

void obstructHiltReturn() {
    while (!$desann.getIntKey("npc_saber_return") || $desann.getKey("saberDroppedVelocity") != "") {
        sys.waitFrame();
    }
    vector hilt = $desann.getVectorKey("npc_saber_position");
    vector hand = $desann.getJointPos($desann.getJointHandle("rhand"));
    $return_panel.setOrigin((hand + hilt) * 0.5);
    if ($return_panel.getIntKey("testExhaust")) {
        float deadline = sys.getTime() + 30;
        while ($desann.getKey("saberDroppedVelocity") == "" && sys.getTime() < deadline) {
            sys.waitFrame();
        }
    }
    sys.wait(0.25);
    $return_panel.remove();
    $luke.becomePassive(0);
    $desann.setKey("no_enemy_chase", "0");
    $desann.setKey("no_acrobatics", "0");
}

void obstructSettledHilt() {
    while ($desann.getKey("saberDroppedVelocity") == "") {
        sys.waitFrame();
    }
    if ($hilt_panel.getIntKey("testLedge")) {
        vector shelf = $desann.getOrigin() + '120 0 288';
        $hilt_panel.setOrigin(shelf);
        $desann.setKey("npc_saber_position", shelf + '0 0 28');
        $desann.setKey("saberDroppedVelocity", "0 0 0");
        $desann.setKey("no_acrobatics", "0");
        $desann.setKey("no_enemy_chase", "0");
        $desann.setKey("jumpChaseDebounce", "-1");
        $desann.setLeader($player1);
        sys.println("HILT_LEDGE");
        return;
    }
    if ($hilt_panel.getIntKey("testFollower")) {
        while ($desann.getIntKey("saberSettledTime") <= 0) {
            sys.waitFrame();
        }
        $hilt_panel.setOrigin($desann.getVectorKey("npc_saber_position"));
        $desann.becomePassive(1);
        $desann.setEnemy($null_entity);
        $desann.setLeader($player1);
        sys.println("HILT_OBSTRUCTED");
        sys.wait(5.5);
        $hilt_panel.remove();
        return;
    }
    $desann.setKey("no_enemy_chase", "0");
    $desann.setKey("no_ranged_fire", "1");
    $desann.setKey("walking", "-1");
    $desann.setKey("taunting", "-1");
    $luke.becomePassive(0);
    sys.setSpawnArg("origin", "826 -1218 -31.75");
    sys.setSpawnArg("name", "alternate");
    entity other = sys.spawn("luke");
    other.becomePassive(1);
    while (other.getIntKey("firstThinkTime") > 0) {
        sys.waitFrame();
    }
    $desann.setKey("enemyCheckDebounceTime", "0");
    while ($desann.getIntKey("saberSettledTime") <= 0) {
        sys.waitFrame();
    }
    $hilt_panel.setOrigin($desann.getVectorKey("npc_saber_position"));
    $desann.setKey("enemyCheckDebounceTime", "0");
    sys.println("HILT_OBSTRUCTED");
    sys.wait(0.35);
    float hit;
    for (hit = 0; hit < 4; hit++) {
        sys.radiusDamage($desann.getOrigin() + '0 0 20', other, other, other, "damage_saber_1", 0.5);
        sys.wait(0.3);
    }
    if ($hilt_panel.getIntKey("testAirPain")) {
        vector before = $desann.getOrigin();
        $desann.setLinearVelocity('0 0 240');
        vector launch = $desann.getLinearVelocity();
        float apex = before_z;
        float until = sys.getTime() + 1;
        while (sys.getTime() < until) {
            sys.waitFrame();
            vector sample = $desann.getOrigin();
            sys.println("PAIN_HEIGHT t=" + sys.getTime() + " dz=" + (sample_z - before_z));
            if (sample_z > apex) {
                apex = sample_z;
            }
        }
        vector after = $desann.getOrigin();
        sys.println("PAIN_IMPULSE end=" + sys.getTime() + " startZ=" + before_z + " vz=" + launch_z + " apex=" + apex + " endZ=" + after_z);
        sys.wait(3);
    } else {
        sys.wait(4);
    }
    $hilt_panel.remove();
}
""")
    try:
        yield
    finally:
        script.unlink()


@contextmanager
def battle_clock(enabled, cfg, logfile, commands, death, limit, observation=None):
    """Observe the live log and let the engine finish through its normal command queue."""
    if not enabled:
        yield
        return
    filename = "duel_clock.cfg"
    clock = cfg.parent / filename
    native = cfg.parent.name == "configs"
    successor = ("configs/" if native else "") + filename
    stop = threading.Event()
    with clock.open("x", encoding="ascii") as file:
        file.write("echo DUEL_CLOCK\n" + commands + "\nexec " + successor + "\n")

    def watch():
        offset = 0
        tail = ""
        started = None
        remaining = list(observation) if isinstance(observation, tuple) else [observation] if observation else []
        clock_time = re.compile(r"testMissionPlayer: .*?time=(\d+)" if native else r"DUEL_TICK t=(\d+)")
        while not stop.wait(0.15):
            if not logfile.is_file():
                continue
            with logfile.open("rb") as stream:
                stream.seek(offset)
                new = stream.read()
                offset = stream.tell()
            if not new:
                continue
            lines = (tail + new.decode("ascii", errors="replace")).split("\n")
            tail = lines.pop()
            times = [int(match[1]) for line in lines if (match := clock_time.search(line))]
            if times and started is None:
                started = times[0]
            ended = any(death.search(line) for line in lines)
            for line in lines:
                if remaining and remaining[0].search(line):
                    remaining.pop(0)
            observed = observation and not remaining
            if ended or observed or (times and times[-1] - started >= 1000 * limit):
                replacement = clock.with_suffix(".next")
                reason = "death" if ended else "observation" if observed else "limit"
                replacement.write_text(f"echo DUEL_FINISHED_{reason}\n", encoding="ascii")
                replacement.replace(clock)
                return

    monitor = threading.Thread(target=watch)
    monitor.start()
    try:
        yield
    finally:
        stop.set()
        monitor.join()
        clock.unlink(missing_ok=True)


def report_swing_reach(trace, strikes):
    """Horizontal distance from Tavion's origin to the finite blade at attack sample times."""
    origins = {m[1]: tuple(map(float, m.groups()[1:3])) for m in re.finditer(
        r"^DUEL_MOVE_STATE t=(\d+) actor=tavion pos=([-\d.]+) ([-\d.]+) ", trace, re.M)}
    poses = {m[1]: tuple(map(float, m.groups()[1:])) for m in re.finditer(
        r"^SABER_POSE t=(\d+) actor=player1 .*? base=([-\d.]+) ([-\d.]+) [-\d.]+ "
        r"tip=([-\d.]+) ([-\d.]+) [-\d.]+$", trace, re.M)}
    distances = []
    for tick, *_ in strikes:
        if tick not in origins or tick not in poses:
            continue
        x, y = origins[tick]
        ax, ay, bx, by = poses[tick]
        dx, dy = bx - ax, by - ay
        length2 = dx * dx + dy * dy
        u = max(0, min(1, ((x-ax)*dx + (y-ay)*dy) / length2)) if length2 else 0
        distances.append((math.hypot(ax + u*dx - x, ay + u*dy - y), int(tick)))
    if distances:
        nearest, tick = min(distances)
        print(f"Blade to Tavion's origin in XY at {len(distances)}/{len(strikes)} attack samples: "
              f"closest {nearest:.1f} units at {tick} ms, farthest {max(distances)[0]:.1f}")


def check_fast_player_sweeps(trace, sweeps):
    poses = {}
    for match in re.finditer(r"^SABER_POSE t=(\d+) actor=player1 move=\d+ torso=(BOTH_A[123]_\S+) "
                             r".*? base=([^\r\n]+?) tip=([^\r\n]+)$", trace, re.M):
        poses[int(match[1])] = (match[2], tuple(map(float, match[3].split())),
                                tuple(map(float, match[4].split())))
    ticks = sorted({int(t) for t in re.findall(r"^SABER_POSE t=(\d+) actor=player1 ", trace, re.M)})
    indices = {t: i for i, t in enumerate(ticks)}
    passes = {int(row[0]) for row in sweeps}
    checked = 0
    for start in passes.intersection(indices):
        index = indices[start]
        end = index + 1
        while end < len(ticks) and ticks[end] - start < 50:
            end += 1
        if end == len(ticks):
            continue
        interval = ticks[index:end + 1]
        if any(b - a > 16 for a, b in zip(interval, interval[1:])):
            continue
        frames = [poses.get(t) for t in interval]
        if any(frame is None or frame[0] != frames[0][0] for frame in frames):
            continue
        if any(math.dist(frames[0][1], frame[1]) >= 63.9 for frame in frames[1:]):
            continue
        if math.dist(frames[0][2], frames[-1][2]) <= 64.1:
            continue
        if ticks[end] not in passes:
            raise RuntimeError(f"Missing fast player blade sweep at {ticks[end]} during {frames[0][0]}")
        checked += 1
    print(f"Uninterrupted player cuts with tip travel above 64 units: {checked} damage passes")


def check_pit_force_speed(trace, sweeps, rank):
    energy = re.search(r"^SPEED_ENERGY initial=(\d+) maxActive=(\d+) expiry=(\d+)$", trace, re.M)
    if not energy or int(energy[1]) >= 100 or energy[1] != energy[2]:
        raise RuntimeError(f"Player Force energy rose during Speed or was not sampled: {energy}")
    scale = 1 - 0.25 * rank
    duration = int(10000 * scale)
    tick = int(16 * scale)
    poses = sorted({int(t) for t in re.findall(r"^SABER_POSE t=(\d+) actor=player1 ", trace, re.M)})
    slow = [(a, b) for a, b in zip(poses, poses[1:]) if b - a == tick]
    if not slow:
        raise RuntimeError(f"Rank {rank} Speed never produced a {tick} ms tick")
    first, last = slow[0][0], slow[-1][1]
    if abs(last - first - duration) > 16:
        raise RuntimeError(f"Rank {rank} Speed covered {last - first} game ms, expected {duration}")
    if not any(b - a == 16 and a >= last for a, b in zip(poses, poses[1:])):
        raise RuntimeError("Simulation did not return to full speed")
    scaled = [s for s in sweeps if first < int(s[0]) < last and float(s[3]) >= 1]
    if not scaled or any(int(s[2]) != 3 or abs(float(s[3]) - 7.5 * (1 - scale)) > 0.006 for s in scaled):
        raise RuntimeError(f"Expected rank {rank} Speed cuts at power 3 and base damage {7.5 * (1 - scale)}")
    binds = [(int(t), float(rate)) for rate, t in re.findall(
        r"^SABER_BIND actor=player1 .*?clip=BOTH_A[123]_\S+ .*?rate=([\d.]+) start=(\d+)", trace, re.M)]
    if not any(first < t < last and abs(rate - 1 / scale) < 0.001 for t, rate in binds):
        raise RuntimeError(f"No player cut with rank {rank} playback rate")
    if not any(t > last and rate == 1 for t, rate in binds):
        raise RuntimeError("No normal-rate player cut after Speed expired")
    print(f"Rank {rank} Force Speed: {last - first} game ms, {len(scaled)} powered damage passes, normal clock and cuts resumed")


def check_torso_power(trace, retail_game, fighters):
    """Compare the staged sweeps with PM_PowerLevelForSaberAnim in retail enum order."""
    names = re.findall(r"^\s*(BOTH_[A-Z0-9_]+),", (retail_game / "anims.h").read_text(), re.M)
    powers = {}
    for group, power in enumerate((1, 2, 3, 4, 2), start=1):
        for name in names[names.index(f"BOTH_A{group}_T__B_"):names.index(f"BOTH_D{group}_B____") + 1]:
            powers[name] = power
    for name in names[names.index("BOTH_P1_S1_T_"):names.index("BOTH_H1_S1_BR") + 1]:
        powers[name] = 1
    source = (retail_game / "bg_panimate.cpp").read_text()
    special = source.split("qboolean PM_SaberInSpecialAttack( int anim )", 1)[1].split("return qtrue;", 1)[0]
    powers.update((name, 3) for name in re.findall(r"case (BOTH_\w+):", special))
    poses = {(actor, t): (name, int(start), int(end)) for t, actor, name, start, end in re.findall(
        r"^SABER_POSE t=(\d+) actor=(\S+) move=\d+ torso=(\S+) frame=-?\d+ start=(-?\d+) end=(-?\d+)", trace, re.M)}
    sweeps = [("player1", t, power) for t, power in re.findall(
        r"^SABER_PLAYER_SWEEP t=(\d+) move=\d+ power=(\d+)", trace, re.M)]
    sweeps.extend((actor, t, power) for t, actor, power in re.findall(
        r"^SABER_NPC_SWEEP t=(\d+) actor=(\S+) move=\d+ power=(\d+)", trace, re.M))
    counts = {}
    flips = {}
    for actor, t, power in sweeps:
        if actor not in fighters:
            continue
        if (actor, t) not in poses:
            raise RuntimeError(f"Missing {actor} torso pose for sweep at {t} ms")
        name, start, end = poses[actor, t]
        expected = powers.get(name, 0)
        if name in ("BOTH_JUMPFLIPSLASHDOWN1", "BOTH_JUMPFLIPSTABDOWN"):
            elapsed, remaining = int(t) - start, end - int(t)
            expected = 3 if elapsed >= 300 and remaining > 300 else 0
            phase = "start" if elapsed < 300 else "end" if remaining <= 300 else "strike"
            key = (actor, name, phase)
            flips[key] = flips.get(key, 0) + 1
        if int(power) != expected:
            raise RuntimeError(f"{actor} at {t} ms: {name} reported power {power}, retail {expected}")
        samples = counts.setdefault(actor, {})
        samples[expected] = samples.get(expected, 0) + 1
    for actor in fighters:
        samples = counts.get(actor, {})
        if not samples.get(0) or not any(p > 0 for p in samples):
            raise RuntimeError(f"{actor} missing either an unpowered pose or powered cut: {samples}")
        print(f"{actor} sweeps matched by torso power:", sorted(samples.items()))
    if flips:
        print("Flip sweeps by actor, clip and phase:", sorted(flips.items()))


def check_player_style_contact(trace, style, strikes):
    """Join damage to an active sweep and the torso pose actually played on that tick."""
    poses = {int(t): (int(move), clip) for t, move, clip in re.findall(
        r"^SABER_POSE t=(\d+) actor=player1 move=(\d+) torso=(\w+) ", trace, re.M)}
    cuts = {t: (move, clip) for t, (move, clip) in poses.items()
            if re.fullmatch(r"BOTH_A[1-5]_[A-Z_]+", clip)}
    if not cuts or any(not clip.startswith(f"BOTH_A{style}_") for _, clip in cuts.values()):
        raise RuntimeError(f"Expected player style {style}, observed basic cuts {sorted({clip for _, clip in cuts.values()})}")
    passes = {(int(row[0]), int(row[1])) for row in strikes if int(row[7])}
    contacts = []
    for t, damage, move in re.findall(
            r"^JKX_DUELIST_HIT player1 tavion -?\d+ t=(\d+) damage=(\d+) .*? move=(\d+)$", trace, re.M):
        tick = int(t)
        if (tick, int(move)) in passes and tick in cuts and cuts[tick][0] == int(move):
            contacts.append((tick, cuts[tick][1], int(damage)))
    if not contacts:
        raise RuntimeError(f"No damaging style-{style} basic cut confirmed by pose and active sweep")
    print(f"Style {style} basic cut contacts: {contacts}")


def wound_timing_commands():
    commands = ["set com_fixedTic 1", "loadGame pit_wounded_duel", "wait 1",
                "openq4_testInput 0", "saberStyle 1", "wait 3"]
    attack = "openq4_testInput 480 attack aim tavion joint thoracic"
    pulse = [attack, "wait 30", "openq4_testInput 0", "wait 5", "testMission player1"]
    commands.extend(pulse * 12)
    commands.append("saveGame pit_wounded_cut_timing")
    for delay in range(8):
        commands.extend([f"echo CUT_TIMING_{delay}", "loadGame pit_wounded_cut_timing",
                         "testMission player1", "testMission tavion"])
        if delay:
            commands.append(f"wait {delay}")
        commands.extend(pulse * 14)
        commands.extend(["testMission tavion", "echo CUT_TIMING_END"])
    return commands + ["echo EXCHANGE_DONE", "wait 5"]


def report_wound_timing(trace):
    trials = re.findall(r"^CUT_TIMING_(\d+) *$([\s\S]*?)^CUT_TIMING_END *$", trace, re.M)
    assert [int(delay) for delay, _ in trials] == list(range(8))
    initial = None
    for delay, trial in trials:
        states = []
        for actor in ("player1", "tavion"):
            samples = re.findall(rf"^testMission: name={actor} health=(-?\d+).*? origin=\(([-.\d ]+)\)", trial, re.M)
            assert samples and all(float(position.split()[2]) >= -60 for _, position in samples)
            states.append(samples[0])
        assert 0 < int(states[0][0]) <= 25 and int(states[1][0]) > 0
        assert initial is None or initial == states
        initial = states
        assert "SABER_PLAYER_SWEEP " in trial
        print(f"Delay {delay} ticks: {trial.count('SABER_LOCK_ALIGN ')} locks, {trial.count('SABER_LOCK_FINISH ')} finishers")
        health_at_release = report_player_lock_results(trial)
        if delay == "0":
            assert health_at_release == [int(states[0][0])], "The unshifted input must reproduce the wounded lock"
        pushes = re.findall(r"^SABER_LOCK_PUSH t=(\d+) actor=tavion peer=player1 .* cast=1$", trial, re.M)
        for tick in pushes:
            assert re.search(rf"^SABER_LOCK_INTERRUPTED t={tick} actor=player1 .*linked=0 ", trial, re.M)
            print(f"Tavion escaped with Force Push at {tick} ms")
        for event in re.findall(r"^SABER_LOCK_FINISH .+$", trial, re.M):
            print(event)


def wound_replay_commands(style, directional=False, disarm=False, rest_before_attack=0, cut_pulse=None):
    commands = ["set com_fixedTic 1"]
    timings = ((0, 8, 2), (3, 8, 2), (7, 8, 2), (0, 30, 5), (3, 30, 5), (7, 30, 5))
    trials = [(delay, hold, rest, "stationary") for delay, hold, rest in timings]
    trials.extend([(3, 8, 2, "approach"), (3, 30, 5, "step")])
    directions = {"left": "left 4", "right": "right 4", "top": "forward 4",
                  "diagonal_left": "forward 4 left 4", "diagonal_right": "forward 4 right 4",
                  "lower_left": "back 4 left 4", "lower_right": "back 4 right 4"}
    if directional:
        trials = [(3, 30, 5, movement) for movement in ("stationary", *directions)]
    if cut_pulse is not None:
        trials = [(0, 30, 5, movement) for movement in ("stationary", *directions)]
    if disarm:
        # Replay the input trials leading up to the observed medium-style disarm.
        trials = trials[:5] if disarm in ("death", "evade", "push") else trials[:4]
    for delay, hold, rest, movement in trials:
        # The first restored simulation tick already reads this archived stance setting.
        if style:
            commands.append(f"saberStyle {style}")
        commands.extend([f"echo WOUND_INPUT_{delay}_{hold}_{movement}", "loadGame pit_wounded_duel", "wait 1",
                         "testMission player1", "testMission tavion", "openq4_testInput 0"])
        if style:
            # A checkpoint can contain a different style from the one under test.
            commands.append(f"saberStyle {style}")
        if rest_before_attack and movement in ("approach", "step"):
            # Briefly give ground on the upper floor before the existing approach inputs.
            commands.append(f"openq4_testInput {min(rest_before_attack, 16) * 16} back 127 aim tavion joint thoracic")
        if delay + rest_before_attack:
            commands.append(f"wait {delay + rest_before_attack}")
        disarm_trial = disarm and (delay, hold) == (0 if disarm == "recover" else 3, 30)
        restore_lock = disarm_trial or (directional and style == 1 and movement == "stationary")
        replay_start = None
        pulses = (750 + hold + rest - 1) // (hold + rest)
        if disarm_trial:
            pulses += 8
        directed_pulse = cut_pulse if cut_pulse is not None else (12 if style == 1 else 2)
        save_pulse = {"death": 5, "evade": 5, "push": 5, "recover": 18}.get(disarm, 14)
        pulse_count = pulses + (4 if restore_lock else 0)
        for pulse in range(pulse_count):
            if pulse == cut_pulse:
                commands.append("echo WOUND_PULSE_BOUNDARY")
            if restore_lock and pulse == save_pulse:
                commands.extend(["saveGame pit_natural_lock_fixture", "echo NATURAL_LOCK_LIVE"])
                replay_start = len(commands)
            if movement == "approach" or (movement == "step" and pulse == 0):
                commands.extend(["set pit_duel_side 0", f"set pit_duel_hold {hold * 16}",
                                 "testMission call choosePlayerDuelInput", "wait 2",
                                 "openq4_testInput $ pit_duel_ms forward $ pit_duel_forward attack aim tavion joint thoracic"])
            elif disarm_trial and disarm in ("evade", "push") and 9 <= pulse <= 11:
                commands.append(f"openq4_testInput {hold * 16} back 127 crouch attack aim tavion joint thoracic")
            # Fast and medium reach their candidate clashes on different attack pulses.
            elif movement in directions and pulse == directed_pulse:
                commands.extend(["echo WOUND_DIRECTED_CUT",
                                 f"openq4_testInput {hold * 16} {directions[movement]} attack aim tavion joint thoracic"])
            else:
                commands.append(f"openq4_testInput {hold * 16} attack aim tavion joint thoracic")
            if cut_pulse is not None and pulse == 0:
                commands[-1] += " reportAim"
            commands.extend([f"wait {hold}", "openq4_testInput 0", f"wait {rest}", "testMission player1"])
        if directional and style == 1 and movement == "diagonal_left":
            commands.append("echo WOUND_PUSH_RECOVERY")
            for _ in range(20):
                commands.extend(["testMission player1", "wait 10"])
        commands.extend(["testMission player1", "testMission tavion", "echo WOUND_INPUT_END"])
        if restore_lock:
            replay = commands[replay_start:-1]
            commands.extend(["loadGame pit_natural_lock_fixture", "echo NATURAL_LOCK_RESTORED",
                             *replay, "echo NATURAL_LOCK_END"])
    return commands + ["echo EXCHANGE_DONE", "wait 5"]


def desann_guard_commands():
    commands = ["set com_fixedTic 1"]
    for mode in ("guard", "counter", "tap"):
        commands.extend([f"echo DESANN_PLAYER_{mode}", "loadGame pit_wounded_duel", "wait 1",
                         "openq4_testInput 0", "remove tavion", "wait 2",
                         'spawn desann name desann origin "606 -898 -31.75" angle 308',
                         "wait 1", "testMission player1", "testMission desann"])
        for pulse in range(30):
            attack = " attack" if mode == "tap" or (mode == "counter" and pulse % 3 == 2) else ""
            commands.extend([f"openq4_testInput 128{attack} aim desann joint thoracic", "wait 8",
                             "openq4_testInput 400 aim desann joint thoracic", "wait 25",
                             "testMission player1"])
        commands.extend(["openq4_testInput 0", "echo DESANN_PLAYER_END"])
    return commands + ["echo EXCHANGE_DONE", "wait 5"]


def report_desann_guard(trace):
    trials = re.findall(r"^DESANN_PLAYER_(guard|counter|tap) *$([\s\S]*?)^DESANN_PLAYER_END *$", trace, re.M)
    assert len(trials) == 3 and "EXCHANGE_DONE" in trace
    for mode, trial in trials:
        assert re.search(r"^SABER_POSE .*actor=desann .*torso=BOTH_A4_", trial, re.M), mode
        falls = re.findall(r"^DUEL_PARRY_FALL .*actor=player1 attacker=desann .*", trial, re.M)
        strikes = re.findall(r"^JKX_DUELIST_HIT desann player1 .*", trial, re.M)
        positions = re.findall(r"^testMission: name=player1 .*?origin=\(([-.\d ]+)\)", trial, re.M)
        assert positions and all(float(pos.split()[2]) >= -60 for pos in positions), mode
        assert strikes, f"No player body contact during {mode}"
        poses = dict(re.findall(r"^SABER_POSE t=(\d+) actor=player1 move=\d+ torso=(\w+)", trial, re.M))
        contacts = re.findall(r"^SABER_LOCK_CHANCE t=(\d+) trace=desann other=player1", trial, re.M)
        print(f"{mode} player poses at Desann lock checks: {[(tick, poses[tick]) for tick in contacts]}")
        print(f"{mode}: {len(strikes)} Desann damage passes, {len(falls)} player parry knockdowns")
        for fall in falls:
            print(fall)


def neutral_aim_commands(style):
    commands = ["set com_fixedTic 1"]
    for enabled in (1, 0):
        commands.extend([f"echo NEUTRAL_AIM_{enabled}", "loadGame pit_wounded_duel", "wait 1",
                         f"saberStyle {style}", f"set g_saberAutoAim {enabled}", "testMission player1"])
        for _ in range(22):
            commands.extend(["openq4_testInput 480 attack aim tavion joint thoracic", "wait 30",
                             "openq4_testInput 0", "wait 5", "testMission player1"])
        commands.append("echo NEUTRAL_AIM_END")
    for enemy, enabled in (("trooper", 1), ("trooper", 0), ("tavion", 1)):
        commands.extend([f"echo ADVANCE_AIM_{enemy}_{enabled}", "loadGame pit_wounded_duel", "wait 1",
                         f"saberStyle {style}", f"set g_saberAutoAim {enabled}"])
        if enemy == "trooper":
            commands.extend(["remove tavion", "wait 2",
                             'spawn stormtrooper name trooper health 5000 origin "605 -900 -31" behavior bs_wait ignoreEnemies 1',
                             "wait 3", "openq4_testInput 1250 aim trooper joint thoracic", "wait 80"])
        commands.extend([f"testMission {enemy}", "testMission player1"])
        for _ in range(7):
            commands.extend([f"openq4_testInput 480 forward 4 attack aim {enemy} joint thoracic", "wait 30",
                             "openq4_testInput 0", "wait 5", "testMission player1"])
        commands.append("echo ADVANCE_AIM_END")
    commands.extend(["echo LOOK_SETUP", "loadGame pit_wounded_duel", "wait 1", "remove tavion", "wait 2",
                     'spawn stormtrooper name look_first health 5000 origin "605 -900 -31" behavior bs_wait ignoreEnemies 1',
                     "openq4_testInput 1500 aim look_first joint thoracic", "wait 94",
                     'spawn stormtrooper name look_second health 5000 origin "655 -915 -31" behavior bs_wait ignoreEnemies 1',
                     "openq4_testInput 0", "wait 2", "testMission player1", "saveGame pit_look_debounce", "wait 1"])
    for attempt in ("original", "restored"):
        if attempt == "restored":
            commands.extend(["loadGame pit_look_debounce", "wait 1"])
        commands.extend([f"echo LOOK_{attempt}", "openq4_testInput 1300 aim look_second joint thoracic",
                         "wait 80", "testMission player1", "echo LOOK_END"])
    commands.extend(["echo LOOK_OCCLUDED", "remove look_first",
                     'spawn func_static name look_barrier solid 1 angle 0 origin "658 -942 -31" mins "-50 -3 0" maxs "50 3 120"',
                     "wait 2", "script '$look_barrier.setContents(3)'", "testMission look_barrier", "testMission look_second", "testMission player1",
                     "wait 85", "echo LOOK_REACQUIRE", "remove look_second", "remove look_barrier", "wait 2",
                     'spawn stormtrooper name look_replacement health 5000 origin "655 -915 -31" behavior bs_wait ignoreEnemies 1',
                     "wait 80", "echo LOOK_CHECK_DONE"])
    return commands + ["set g_saberAutoAim 1", "echo EXCHANGE_DONE", "wait 5"]


def check_swing_audio(trace, root, required):
    samples = root / ".install/jkx/sound/jk2/weapons/saber"
    durations = {}
    for cue in range(1, 10):
        with wave.open(str(samples / f"saberhup{cue}.wav")) as sound:
            durations[cue] = 1000 * sound.getnframes() / sound.getframerate()
    observed = set()
    for actor, move, style, cue, duration in re.findall(
            r"^SABER_SWING_SOUND actor=(\S+) move=(\d+) style=(\d+) cue=(\d+) duration=(\d+)$", trace, re.M):
        move, style, cue, duration = map(int, (move, style, cue, duration))
        if 4 <= move <= 10:  # LS_A_TL2BR through LS_A_T2B
            first = {1: 1, 2: 4, 3: 7, 4: 7, 5: 1}[style]
            observed.add((actor, style))
        elif 11 <= move <= 17 or (18 <= move <= 24 and style == 3):
            first = 1
        else:
            raise AssertionError(f"Unexpected swing cue on move {move}, style {style}")
        assert first <= cue < first + 3 and abs(duration - durations[cue]) < 2, (actor, move, style, cue, duration)
    assert required <= observed, (required, observed)
    print(f"Verified retail swing groups and sample durations for {sorted(observed)}")


def check_neutral_aim(trace):
    for enabled in (1, 0):
        trial = trace.split(f"NEUTRAL_AIM_{enabled} ", 1)[1].split("NEUTRAL_AIM_END", 1)[0]
        poses = re.findall(r"^SABER_POSE .*?actor=player1 .*?torso=(BOTH_A2_[A-Z_]+) ", trial, re.M)
        if enabled:
            assert re.search(r"^SABER_NEUTRAL .*?enemy=tavion cut=\d+", trial, re.M)
            assert "BOTH_A2_T__B_" in poses, poses
        else:
            choices = re.findall(r"^SABER_NEUTRAL .*?random=BOTH_A1(_[A-Z_]+)$", trial, re.M)
            assert choices and any("BOTH_A2" + suffix in poses for suffix in choices), (choices, poses)
        samples = re.findall(r"^testMission: name=player1 .*?origin=\(([-.\d ]+)\)", trial, re.M)
        assert samples and all(float(pos.split()[2]) >= -60 for pos in samples)
        print(f"Auto-aim {enabled}, played medium cuts: {sorted(set(poses))}")

    for enemy, enabled in (("trooper", 1), ("trooper", 0), ("tavion", 1)):
        trial = trace.split(f"ADVANCE_AIM_{enemy}_{enabled} ", 1)[1].split("ADVANCE_AIM_END", 1)[0]
        assert re.search(rf"^testMission: name={enemy} health=[1-9]", trial, re.M)
        poses = set(re.findall(r"^SABER_POSE .*?actor=player1 .*?torso=(BOTH_A2_[A-Z_]+) ", trial, re.M))
        if enemy == "trooper" and enabled:
            assert re.search(r"^SABER_ADVANCE_AIM .*?enemy=trooper cut=[1-9]", trial, re.M)
            assert poses.intersection({"BOTH_A2_TL_BR", "BOTH_A2_TR_BL"}), poses
        else:
            assert "SABER_ADVANCE_AIM " not in trial and "BOTH_A2_T__B_" in poses, poses
        samples = re.findall(r"^testMission: name=player1 .*?origin=\(([-.\d ]+)\)", trial, re.M)
        assert samples and all(float(pos.split()[2]) >= -60 for pos in samples)
        print(f"Forward against {enemy}, auto-aim {enabled}: {sorted(poses)}")

    setup = trace.split("LOOK_SETUP ", 1)[1].split("LOOK_original ", 1)[0]
    acquired = re.search(r"^SABER_LOOK t=(\d+) old=\w+ new=look_first$", setup, re.M)
    assert acquired, "First opponent was never selected"
    changes = []
    for attempt in ("original", "restored"):
        replay = trace.split(f"LOOK_{attempt} ", 1)[1].split("LOOK_END", 1)[0]
        switch = re.findall(r"^SABER_LOOK t=(\d+) old=look_first new=look_second$", replay, re.M)
        assert len(switch) == 1, (attempt, switch)
        changes.append(int(switch[0]))
    assert changes[0] == changes[1] and 1000 < changes[0] - int(acquired[1]) <= 1016, changes
    print(f"Player target changed at {changes[0]} ms on both timelines; first selected at {acquired[1]} ms")
    retained = trace.split("LOOK_OCCLUDED ", 1)[1].split("LOOK_REACQUIRE ", 1)[0]
    assert "enemy=look_second" in retained and re.search(r"^SABER_LOOK_RETAIN .*enemy=look_second$", retained, re.M)
    replaced = trace.split("LOOK_REACQUIRE ", 1)[1].split("LOOK_CHECK_DONE", 1)[0]
    assert re.search(r"^SABER_LOOK .*old=none new=look_replacement$", replaced, re.M)
    print("Occluded opponent retained; removed opponent replaced through fresh acquisition")


def check_natural_lock_restore(trace, disarm=False):
    delay = 0 if disarm == "recover" else 3
    first_trial = trace.split(f"WOUND_INPUT_{delay}_30_stationary ", 1)[1].split("NATURAL_LOCK_LIVE", 1)[0]
    lock = re.findall(r"^SABER_LOCK_TICK .+$", first_trial, re.M)
    if not lock or "Not playing a game." in first_trial:
        health = re.findall(r"^testMission: name=player1 health=(-?\d+)", first_trial, re.M)
        raise RuntimeError(f"No live lock checkpoint in stationary trial; player health samples {health}, "
                           f"paired ticks {len(lock)}")
    live = trace.split("NATURAL_LOCK_LIVE", 1)[1].split("WOUND_INPUT_END", 1)[0]
    restored = trace.split("NATURAL_LOCK_RESTORED", 1)[1].split("NATURAL_LOCK_END", 1)[0]
    if disarm == "push":
        events = re.compile(r"^(?:SABER_(?:LOCK_TICK|LOCK_INPUT|LOCK_STRENGTH|LOCK_INTERRUPTED|LOCK_PUSH|"
                            r"FALL_REQUEST|POSE)|JKX_DUELIST_HIT) .+$", re.M)
        push = re.search(r"^SABER_LOCK_PUSH t=(\d+) actor=tavion peer=player1 remaining=(\d+) cast=1$", live, re.M)
        assert push and 0 < int(push[2]) < 5000, "Expected Tavion to break the live lock with Force push"
        assert re.search(rf"^SABER_FALL_REQUEST t={push[1]} actor=player1 clip=BOTH_KNOCKDOWN", live, re.M)
        assert re.search(rf"^SABER_LOCK_INTERRUPTED t={push[1]} actor=player1 ", live, re.M)
        assert re.search(r"^JKX_DUELIST_HIT tavion player1 ", live[push.end():], re.M)
        assert events.findall(live) == events.findall(restored), "Push replay diverged"
        print(f"Tavion interrupted the lock at {push[1]} ms with {push[2]} ms left. "
              f"Matched {len(events.findall(live))} lock, pose and damage records after reload.")
        return
    if "SABER_LOCK_PUSH " in live and "SABER_RELEASE " not in live:
        raise AssertionError("Force push interrupted the lock before a finisher. This trial cannot verify disarm.")
    for event in ("SABER_LOCK_TICK", "SABER_LOCK_INPUT", "SABER_LOCK_STRENGTH", "SABER_RELEASE",
                  "SABER_LOCK_LOSS_VOICE", "JKX_DUELIST_HIT"):
        original = re.findall(rf"^{event} .+$", live, re.M)
        assert original and original == re.findall(rf"^{event} .+$", restored, re.M), event
    poses = re.compile(r"^(SABER_POSE .+?) base=(.+)$", re.M)
    before = poses.findall(live)
    after = poses.findall(restored)
    assert before and [frame for frame, _ in before] == [frame for frame, _ in after]
    endings = re.findall(r"^SABER_RELEASE t=\d+ actor=(\S+) .*?clipEnd=(\d+)", live, re.M)
    assert {actor for actor, _ in endings} == {"player1", "tavion"}, endings
    for actor, end in endings:
        actor_ticks = [int(frame.split()[1][2:]) for frame, _ in before if f" actor={actor} " in frame]
        if disarm == "death" and actor == "player1":
            hits = re.findall(r"^JKX_DUELIST_HIT tavion player1 (-?\d+) t=(\d+)", live, re.M)
            assert any(int(hp) <= 0 and int(t) < int(end) for hp, t in hits), hits
            continue
        assert actor_ticks and max(actor_ticks) >= int(end), (actor, end, actor_ticks[-1:])
    if disarm:
        terminal_event = "JKX_PLAYER_SABER_CLEAR" if disarm == "death" else "JKX_PLAYER_SABER_CATCH"
        for event in ("SABER_UNLOCK", "SABER_LOCK_FINISH", "SABER_HILT_SOUND", "SABER_FLIGHT_AXIS", terminal_event):
            pattern = rf"^{event}\b.*$"
            original = re.findall(pattern, live, re.M)
            assert original and original == re.findall(pattern, restored, re.M), event
        # Per-event comparisons alone can miss a catch, bind or hit moving across another event.
        timeline = re.compile(r"^(?:SABER_(?:LOCK_TICK|LOCK_INPUT|LOCK_STRENGTH|LOCK_FINISH|RELEASE|UNLOCK|"
                              r"BIND|HILT_SOUND)|JKX_DUELIST_HIT|JKX_PLAYER_SABER_(?:CLEAR|CATCH))\b.*$", re.M)
        expected = timeline.findall(live)
        actual = timeline.findall(restored)
        if expected != actual:
            index = next((i for i, pair in enumerate(zip(expected, actual)) if pair[0] != pair[1]),
                         min(len(expected), len(actual)))
            raise AssertionError(f"Lock reload event {index}: live {expected[index:index+2]}, "
                                 f"restored {actual[index:index+2]}")
        print(f"Matched {len(actual)} ordered lock, damage and weapon events")
    for (frame, blade), (_, replayed) in zip(before, after):
        assert blade == replayed, (frame, blade, replayed)
    print(f"Compared {len(before)} complete fighter poses across lock reload")


def report_wound_trials(trace, style, require_lock=False, directional=False, rest_before_attack=0, cut_pulse=None):
    if directional and style == 1:
        check_natural_lock_restore(trace)
    trials = re.findall(r"^WOUND_INPUT_(\d+)_(\d+)_([a-z_]+) *$([\s\S]*?)^WOUND_INPUT_END *$", trace, re.M)
    assert len(trials) == 8 and "EXCHANGE_DONE" in trace
    saved = None
    wounded_lock = False
    played_style = False
    control_poses = None
    control_aim = None
    divergences = []
    for delay, hold, movement, trial in trials:
        delay = int(delay) + rest_before_attack
        state = []
        for actor in ("player1", "tavion"):
            samples = re.findall(rf"^testMission: name={actor} health=(-?\d+).*? origin=\(([-.\d ]+)\)", trial, re.M)
            assert samples and all(float(pos.split()[2]) >= -60 for _, pos in samples)
            if len(samples) == 1:
                assert re.search(r"^JKX_DUELIST_HIT tavion player1 (?:0|-\d+) ", trial, re.M), "Missing terminal health"
            state.append(samples[0])
        assert 0 < int(state[0][0]) <= 25 and int(state[1][0]) > 0
        assert not saved or saved == state
        saved = state
        assert "SABER_PLAYER_SWEEP " in trial
        if cut_pulse is not None:
            before, boundary, after = trial.partition("WOUND_PULSE_BOUNDARY")
            poses = re.findall(r"^SABER_POSE .+$", before, re.M)
            aim = re.findall(r"^TEST_AIM .+$", before, re.M)
            assert boundary and poses and ("WOUND_DIRECTED_CUT" in after) == (movement != "stationary"), movement
            assert aim or cut_pulse == 0, f"{movement}: missing first-attack aim trace"
            if movement == "stationary":
                control_poses = poses
                control_aim = aim
            elif aim != control_aim:
                first = next(((a, b) for a, b in zip(aim, control_aim) if a != b), None)
                divergences.append(f"{movement}: first-attack aim differs before the input change, "
                                   f"{len(aim)}/{len(control_aim)} samples. Trial/control: {first}")
            if poses != control_poses:
                different = [sample for sample, control in zip(poses, control_poses) if sample != control]
                divergences.append(f"{movement}: {len(different)} changed poses, {len(poses)}/{len(control_poses)} "
                                   f"samples. First difference: {different[:1]}")
        if style:
            cuts = re.findall(r"^SABER_POSE .*?actor=player1 .*?torso=BOTH_A([1-5])_[A-Z_]+ ", trial, re.M)
            if str(style) in cuts:
                played_style = True
            else:
                print(f"Delay {delay}, attack {hold} ticks, {movement}: no completed style change to a basic cut")
        if directional and movement != "stationary":
            # A committed transition can complete during the next input interval.
            samples = trial.split("WOUND_DIRECTED_CUT", 1)[1].split("testMission: name=player1", 2)
            pulse = "".join(samples[:2])
            clips = list(dict.fromkeys(re.findall(r"^SABER_POSE .*?actor=player1 .*?torso=(\w+)", pulse, re.M)))
            expected = {"left": f"BOTH_A{style}__R__L", "right": f"BOTH_A{style}__L__R", "top": f"BOTH_A{style}_T__B_",
                        "diagonal_left": f"BOTH_A{style}_TR_BL", "diagonal_right": f"BOTH_A{style}_TL_BR",
                        "lower_left": f"BOTH_A{style}_BR_TL", "lower_right": f"BOTH_A{style}_BL_TR"}
            if movement.startswith("lower_"):
                quadrant = "BR" if movement == "lower_left" else "BL"
                transition = re.search(rf"^SABER_POSE t=(\d+) actor=player1 .*?torso=BOTH_T{style}_[A-Z_]+_{quadrant} .*?end=(\d+)", pulse, re.M)
                assert transition, clips
                after = pulse[transition.end():]
                cut = re.search(rf"^SABER_POSE t=(\d+) actor=player1 .*?torso={expected[movement]} ", after, re.M)
                if cut is None:
                    fatal = re.search(r"^JKX_DUELIST_HIT tavion player1 (-?\d+) t=(\d+) ", after, re.M)
                    assert fatal and int(fatal[1]) <= 0 and int(transition[1]) <= int(fatal[2]) < int(transition[2])
                    print(f"{movement}: fatal contact at {fatal[2]} ms during transition ending at {transition[2]} ms")
                else:
                    assert int(transition[2]) <= int(cut[1]) < int(transition[2]) + 16
            else:
                assert expected[movement] in clips, f"{movement} expected {expected[movement]}, played {clips}"
            print(f"Directed {movement} pulse: {clips}")
        if directional and style == 1 and movement == "diagonal_left":
            push = re.search(r"^SABER_LOCK_PUSH t=(\d+) actor=tavion peer=player1 .* cast=1$", trial, re.M)
            assert push and f"SABER_FALL_REQUEST t={push[1]} actor=player1 clip=BOTH_KNOCKDOWN2 " in trial
            poses = re.findall(r"^testMissionAnim: name=player1 .*?legsClip=(\w+) torsoClip=(\w+)",
                               trial.split("WOUND_PUSH_RECOVERY", 1)[1], re.M)
            fall = poses.index(("BOTH_KNOCKDOWN2", "BOTH_KNOCKDOWN2"))
            recovery = poses.index(("BOTH_GETUP2", "BOTH_GETUP2"), fall + 1)
            assert any(torso.startswith("BOTH_A1_") for _, torso in poses[recovery + 1:]), poses
            print(f"Tavion pushed at {push[1]} ms; player fell, stood and resumed attacking")
        draws = re.findall(r"^SABER_LOCK_CHANCE .* eligible=([01])$", trial, re.M)
        print(f"Delay {delay}, attack {hold} ticks, {movement}: {draws.count('1')}/{len(draws)} eligible, "
              f"{trial.count('SABER_LOCK_ALIGN ')} locks, {trial.count('SABER_LOCK_FINISH ')} finishers")
        for player_hp in report_player_lock_results(trial):
            if 0 < player_hp <= 25:
                wounded_lock = True
        for failure in re.findall(r"^SABER_LOCK_REJECT .+$", trial, re.M):
            print(failure)
        for finish in re.findall(r"^SABER_LOCK_FINISH .+$", trial, re.M):
            print(finish)

    if divergences:
        raise RuntimeError(f"Replays diverged before pulse {cut_pulse}:\n" + "\n".join(divergences))
    if require_lock and not wounded_lock:
        raise RuntimeError("No completed Tavion lock with a living player at 25 HP or less")
    assert not style or played_style, f"No style-{style} cut played in the replay suite"


def check_hilt_rebounds(trace, hilt, settled):
    poses = {int(t): tuple(map(float, point.split())) for t, point in re.findall(
        rf"^SABER_FLIGHT_AXIS t=(\d+) hilt={re.escape(hilt)} .*?position=([^\n]+)$", trace, re.M)}
    impacts = re.findall(r"^SABER_HILT_BOUNCE t=(\d+) owner=desann previous=(\d+) fraction=(\S+) "
                         r"base=(.*?) velocity=(.*?) gravity=(.*?)$", trace, re.M)
    contacts = {int(row[0]) for row in impacts} | {settled}
    errors = []
    for tick, previous, fraction, base, velocity, gravity in impacts:
        tick, previous = int(tick), int(previous)
        following = min(t for t in poses if t > tick)
        if following in contacts:
            continue
        hit_time = previous + int((tick - previous) * float(fraction))
        dt = (following - hit_time + 10) / 1000
        expected = [float(x) + dt * float(v) + 0.5 * dt * dt * float(g)
                    for x, v, g in zip(base.split(), velocity.split(), gravity.split(), strict=True)]
        errors.append(math.dist(expected, poses[following]))
    assert errors and max(errors) < 0.01, ("Post-impact hilt trajectory", errors)
    print(f"{len(errors)} free-flight samples after rebound, max position error {max(errors):.4f} units")


def check_wound_movement(trace):
    for case in ("heavy", "repeat", "running", "light"):
        section = trace.split("WOUND_MOVE_" + case + " ", 1)[1].split("WOUND_MOVE_END ", 1)[0]
        wound = re.search(r"^SABER_WOUND t=(\d+) actor=player1 damage=(\d+) clip=(BOTH_PAIN[23]) both=(\d) end=(\d+)", section, re.M)
        assert wound and int(wound[4]) == int(case != "running"), (case, wound)
        assert int(wound[2]) == {"heavy": 40, "repeat": 20, "running": 40, "light": 30}[case]
        positions = [tuple(map(float, p.split())) for p in
                     re.findall(r"^testMission: name=player1 .*?origin=\(([^)]+)\)", section, re.M)]
        assert len(positions) == 3 and min(p[2] for p in positions) > -60, (case, positions)
        during = math.dist(positions[0], positions[1])
        after = math.dist(positions[1], positions[2])
        assert (during > 8 if case in ("running", "light") else during < 1) and after > 8, (case, positions)
        if case == "running":
            assert re.search(rf"actor=player1 move=1 torso={wound[3]} .*?legs=BOTH_RUN\w* frame=", section)
        print(f"{case}: {wound[3]}, movement {during:.1f} units during the hold, {after:.1f} to the final sample")


def check_pain_reload(trace):
    original, marker, restored = trace.partition("PIT_PAIN_RELOAD ")
    wound = re.search(r"^PIT_PAIN_SAVE hp=(\d+) end=(\d+)", original, re.M)
    assert marker and wound and "Savegame script checksum mismatch" not in restored, "Missing flinch save or reload"
    deadline = int(wound[2])
    pattern = (r"^SABER_POSE t=(\d+) actor=player1 move=(\d+) torso=(\w+) frame=(\d+) "
               r"start=(-?\d+) end=(-?\d+) legs=(\w+) frame=(\d+)")
    live = {int(p[0]): p[1:] for p in re.findall(pattern, original, re.M) if int(p[5]) == deadline}
    replay = re.findall(pattern, restored, re.M)
    hp = re.search(r"^testMission: name=player1 health=(\d+)", restored, re.M)
    assert hp and hp[1] == wound[1] and replay, "Player health or pose missing after reload"
    inside = [p for p in replay if int(p[0]) < deadline]
    assert len(inside) >= 5 and int(inside[0][3]) > 1, "Expected a partly played flinch on restore"
    ticks = [int(p[0]) for p in inside]
    assert ticks == sorted(t for t in live if ticks[0] <= t < deadline), "Missing or repeated pose sample"
    assert not re.search(rf"^SABER_WOUND t={inside[0][4]} actor=player1 ", restored, re.M), "Replayed wound event"
    for tick, *pose in inside:
        assert pose[1] in ("BOTH_PAIN2", "BOTH_PAIN3") and tuple(pose) == live.get(int(tick)), (tick, pose)
    assert deadline - int(inside[-1][0]) <= 16
    assert any(deadline <= int(p[0]) <= deadline + 64 and p[2] != inside[0][2] for p in replay)
    print(f"Restored {inside[0][2]} at frame {inside[0][3]} with {hp[1]} health; "
          f"{len(inside)} pose samples matched through the deadline at {deadline} ms")
    return original


def check_wounded_replay(trace):
    original, marker, replay = trace.partition("WOUND_REPLAY ")
    wound = re.search(r"^PIT_WOUNDED hp=(\d+) opponent=(\d+)", original, re.M)
    if not wound:
        hits = re.findall(r"^JKX_DUELIST_HIT tavion player1 (-?\d+) t=(\d+)", original, re.M)
        raise AssertionError(f"No live wound checkpoint. Player hit history (health, ms): {hits}")
    assert marker and 0 < int(wound[1]) <= 25 and int(wound[2]) > 0
    assert original.count("PIT_WOUNDED hp=") == 1 and "WOUND_REPLAY_END" in replay
    for actor, hp in (("player1", wound[1]), ("tavion", wound[2])):
        restored = re.search(rf"^testMission: name={actor} health=(-?\d+)", replay, re.M)
        assert restored and restored[1] == hp, (actor, hp, restored)
        definition = re.search(rf"^testMissionDef: name={actor} def=(\S+)", replay, re.M)
        original_def = re.search(rf"^testMissionDef: name={actor} def=(\S+)", original, re.M)
        if actor == "tavion":
            assert definition and definition[1] == "tavion", definition
        else:
            assert original_def and definition and original_def[1] == definition[1], (original_def, definition)
    positions = re.findall(r"^testMission: name=player1 .*?origin=\(([-.\d ]+)\)", replay, re.M)
    assert positions and all(float(point.split()[2]) >= -60 for point in positions)
    assert "SABER_PLAYER_SWEEP " in replay, "Player failed to resume blade contact tracing"
    chances = re.findall(r"^SABER_LOCK_CHANCE .*? eligible=([01])$", replay, re.M)
    print(f"Replayed natural wound: player {wound[1]} HP, Tavion {wound[2]} HP, "
          f"{chances.count('1')} of {len(chances)} lock draws eligible")
    report_player_lock_results(replay)
    return original


def check_player_finisher_health(trace):
    """Use both fighters' health before the finisher; a lethal result already reports negative HP."""
    ticks = {}
    for line in trace.splitlines():
        if line.startswith("SABER_LOCK_TICK "):
            state = re.search(r"t=(\d+) actor=(\w+) peer=(\w+) .*?hp=(-?\d+),(-?\d+)", line)
            if state:
                ticks[int(state[1])] = {state[2]: int(state[4]), state[3]: int(state[5])}
        elif line.startswith("SABER_LOCK_FINISH "):
            finish = re.search(r"t=(\d+) victor=(\w+) loser=(\w+) outcome=(hand|disarm)", line)
            if finish and {finish[2], finish[3]} == {"player1", "tavion"}:
                hp = ticks[int(finish[1])][finish[3]]
                limit = 50 if finish[3] == "tavion" else 10 if finish[4] == "hand" else 25
                assert 0 < hp <= limit, f"Ineligible {finish[4]} against {finish[3]} at {hp} HP: {line}"


def report_player_lock_results(trace):
    player_health = []
    for result in re.finditer(r"^SABER_UNLOCK time=(\d+) actors=(\w+),(\w+) result=(\d+) frame=-?\d+ winner=(\w+) strength=(\d+)$", trace, re.M):
        tick, first, second, outcome, winner, strength = result.groups()
        state = re.search(rf"^SABER_LOCK_TICK t={tick} actor={first} peer={second} .*?hp=(-?\d+),(-?\d+)$",
                          trace[:result.start()], re.M)
        assert state, f"Missing paired health at lock release {tick}"
        entries = re.finditer(
            r"^SABER_LOCK time=(\d+) actors=(\w+),(\w+) clips=(\w+),(\w+) frame=\d+$",
            trace[:result.start()], re.M)
        entry = next((row for row in reversed(list(entries))
                      if {row[2], row[3]} == {first, second}), None)
        assert entry, f"Missing lock entry for {first} and {second} before {tick}"
        print(f"Lock {entry[1]} to {tick} ms ({int(tick) - int(entry[1])} ms): "
              f"{first} {state[1]} HP, {second} {state[2]} HP at release, winner {winner}, strength {strength}")
        if {first, second} == {"player1", "tavion"}:
            player_health.append(int(state[1] if first == "player1" else state[2]))
        if outcome == "0" and winner in (first, second):
            winning_pose = entry[4] if entry[2] == winner else entry[5]
            if winning_pose == "BOTH_CCWCIRCLELOCK":
                print("Counterclockwise winner release excludes a retail finisher")

    return player_health


def check_npc_lock_finishers(trace):
    """Follow each recorded NPC finisher back to the same pair's most recent contest."""
    entries = list(re.finditer(r"^SABER_LOCK time=(\d+) actors=(\w+),(\w+) ", trace, re.M))
    seen = set()
    for finish in re.finditer(r"^SABER_LOCK_FINISH t=(\d+) victor=(\w+) loser=(\w+) outcome=(hand|disarm) "
                              r"applied=([01]) hp=(-?\d+) clip=(\w*)$", trace, re.M):
        t, winner, loser, outcome, applied, hp, clip = finish.groups()
        pair = {winner, loser}
        entry = next((e for e in reversed(entries) if e.start() < finish.start() and set(e.groups()[1:]) == pair), None)
        if entry is None or entry.start() in seen:
            raise RuntimeError(f"Missing or already resolved contest for {finish[0]}")
        seen.add(entry.start())
        contest = trace[entry.end():finish.start()]
        first, second = entry.groups()[1:]
        releases = re.findall(rf"^SABER_UNLOCK time={t} actors={first},{second} result=0 frame=-?\d+ "
                              rf"winner={winner} strength=(\d+)$", contest, re.M)
        if len(releases) != 1 or int(releases[0]) < 1:
            raise RuntimeError(f"Missing winning pressure for {finish[0]}")
        if applied == "1":
            if outcome == "hand" and (int(hp) > 0 or clip != "BOTH_RIGHTHANDCHOPPEDOFF"):
                raise RuntimeError(f"Hand finisher did not produce its death pose: {finish[0]}")
            if outcome == "disarm" and not re.search(rf"^DUEL_HELD_DISARM t={t} actor={loser} cause=lock ", contest, re.M):
                raise RuntimeError(f"No hilt release for {finish[0]}")
        print(f"NPC lock {entry[1]} to {t} ms: {winner} beat {loser}, strength {releases[0]}, {outcome} applied={applied}")


def report_battle_timeout(trace, opponent):
    actors = ("luke", opponent)
    snapshots = {}
    goals = {}
    for line in trace.splitlines():
        state = re.match(r"DUEL_STATE t=(\d+) actor=(\S+) .*? goal=([-\d.]+ [-\d.]+ [-\d.]+)(?: |$)", line)
        if state and state[2] in actors:
            goals[state[2]] = f"{state[3]} at {state[1]} ms"
        sample = re.match(r"testMission: name=(\S+) health=(-?\d+) .*? origin=\(([^)]+)\)", line)
        if sample and sample[1] in actors:
            snapshots[sample[1]] = (sample[2], float(sample[3].split()[2]))
    for actor in actors:
        if actor in snapshots:
            hp, height = snapshots[actor]
            print(f"Timeout: {actor} health={hp} Z={height:g} last goal={goals.get(actor, 'unsampled')}")
    if all(actor in snapshots for actor in actors):
        print(f"Final sampled elevation (Luke minus {opponent}): {snapshots['luke'][1] - snapshots[opponent][1]:g}")
    hits = re.findall(r"^JKX_DUELIST_HIT (\S+) (\S+) -?\d+ t=(\d+) damage=([1-9]\d*) ", trace, re.M)
    last = next((hit for hit in reversed(hits) if set(hit[:2]) == set(actors)), None)
    if last:
        print(f"Last damaging saber exchange: {last[0]} hit {last[1]} for {last[3]} at {last[2]} ms")
    else:
        print("No damaging saber exchange recorded between the duelists.")
    pain = re.findall(r"^DUEL_PAIN t=(\d+) actor=(\S+) damage=([1-9]\d*) ", trace, re.M)
    latest = next((event for event in reversed(pain) if event[1] in actors), None)
    if latest:
        print(f"Last pain event: {latest[1]} took {latest[2]} at {latest[0]} ms")


def check_force_during_throw(trace):
    pending = {}
    for row in trace.splitlines():
        power = re.match(r"DUEL_FORCE_START t=(\d+) actor=(\S+) power=(\S+)", row)
        catch = re.match(r"DUEL_SABER_CATCH t=(\d+) actor=(\S+)", row)
        if power and power[3] == "force_saber_throw_level":
            pending[power[2]] = [power[1]]
        elif power and power[2] in pending:
            pending[power[2]].append(f"{power[3]} at {power[1]} ms")
        elif catch:
            actions = pending.pop(catch[2], [])
            if len(actions) > 1:
                print(f"{catch[2]} threw at {actions[0]} ms, used {actions[1]}, caught at {catch[1]} ms")
                break
    else:
        raise RuntimeError("No fighter caught its saber after starting another Force action in flight")


def check_throw_tracking(trace, required):
    latest = {}
    decisions = 0
    for line in trace.splitlines():
        target = re.match(r"DUEL_THROW_TARGET t=(\d+) actor=(\S+) target=\S+ command=([\d.]+) hand=(.*?) origin=(.*)$", line)
        if target:
            hand, origin = (tuple(map(float, point.split())) for point in target.groups()[3:])
            command = float(target[3])
            if abs(math.dist(hand, origin) - command) > 0.025:
                raise RuntimeError(f"Rank-three throw lost the hand-to-target distance: {line}")
            latest[target[2]] = int(target[1]), command
        decision = re.match(r"DUEL_THROW_DISTANCE t=(\d+) actor=(\S+) reach=-?\d+ desired=([\d.]+) direction=-?\d+ returning=0$", line)
        if decision and decision[2] in latest:
            tick, command = latest[decision[2]]
            if 0 < int(decision[1]) - tick <= 16:
                if abs(float(decision[3]) - command) > 0.011:
                    raise RuntimeError(f"Jedi footwork ignored the last homing command: {line}")
                decisions += 1
    if required and not decisions:
        raise RuntimeError("No outbound footwork decision followed a sampled rank-three homing target")
    if decisions:
        print(f"Rank-three homing distance verified in {decisions} outbound footwork decisions")

    steps = re.findall(r"^DUEL_HILT_STEP t=(\d+) actor=(\w+) rank=(\d+) returning=([01]) target=([01]) "
                       r"maxX=([\d.]+) distance=([\d.]+) steeringDistance=([\d.]+) speed=([\d.]+) dt=(\d+) fraction=([\d.]+) travel=([\d.]+)$",
                       trace, re.M)
    if required and not steps:
        raise RuntimeError("No measured hilt travel")
    ranges = {}
    for tick, actor, rank, returning, target, max_x, distance, steering, speed, dt, fraction, travel in steps:
        distance, speed, fraction, travel = map(float, (distance, speed, fraction, travel))
        steering = float(steering)
        if (rank != "1" or returning == "1") and steering != distance:
            raise RuntimeError(f"Stale steering distance for {actor} at {tick}")
        mode = "return" if returning == "1" else "outbound"
        expected = 500.0
        if returning == "0":
            if rank == "3" and target == "0":
                if steering < 200:
                    mode, expected = "unguided near goal", 400 - 2 * steering
            elif steering < 50:
                expected = 30 + 2 * steering
                if steering > (float(max_x) if target == "1" else 24):
                    expected = max(expected, 120.0)
                mode = "approach"
        displacement = min(distance, expected * int(dt) / 1000) * fraction
        if abs(expected - speed) > 0.002 or abs(travel - displacement) > 0.002:
            raise RuntimeError(f"Hilt step at {tick} for {actor}: {speed=} {expected=} {travel=} {displacement=}")
        ranges[mode] = ranges.get(mode, 0) + 1
    if steps:
        print(f"Verified hilt displacement by flight phase: {ranges}")


def check_flight_strafe(held):
    catch = re.search(r"^DUEL_SABER_CATCH t=(\d+) actor=desann$", held, re.M)
    if not catch or re.search(r"^DUEL_HILT_DROP .*actor=desann ", held[:catch.start()], re.M):
        raise RuntimeError("Expected Desann to recover the same throw without a disarm")
    samples = re.findall(r"^DUEL_FLIGHT_STRAFE t=(\d+) actor=desann right=127 origin=([-\d.]+) ", held[:catch.start()], re.M)
    if len(samples) < 2 or float(samples[0][1]) - min(float(x) for _, x in samples) < 4:
        raise RuntimeError("Expected supported rightward travel toward decreasing X before the catch")
    print(f"In-flight right strafe: X {samples[0][1]} to {min(float(x) for _, x in samples):.2f}, catch at {catch[1]} ms")


def check_guided_release(trace, start, sustained=False):
    release = re.search(rf"^DUEL_THROW_RELEASE t=(\d+) actor=desann launch={start} rank=2 dontFire={int(not sustained)}$", trace, re.M)
    if not release:
        raise RuntimeError("Desann never recalled the guided saber after fire was disabled")
    tick = int(release[1])
    steps = [(int(t), int(returning), int(dt), float(fraction)) for t, returning, dt, fraction in re.findall(
        r"^DUEL_HILT_STEP t=(\d+) actor=desann rank=2 returning=([01]) .*?dt=(\d+) fraction=([\d.]+)", trace, re.M)]
    inbound = [s for s in steps if s[1]]
    outbound = [s for s in steps if s[0] < tick]
    catch = re.search(r"^DUEL_SABER_CATCH t=(\d+) actor=desann$", trace, re.M)
    deadline = start + (3000 if sustained else 1000)
    if (not inbound or inbound[0][0] != tick or not outbound or any(s[1] or s[3] < 1.0 for s in outbound) or
            not tick - inbound[0][2] <= deadline < tick or not catch or int(catch[1]) <= tick):
        raise RuntimeError("Expected uninterrupted outbound flight, release on the first eligible tick, then a catch")
    if sustained:
        # This level, stationary Desann is the only duelist in flight in this fixture.
        facing = {int(t): float(yaw) for t, yaw in re.findall(
            r"^DUEL_MOVE_STATE t=(\d+) actor=desann .*? view=([-\d.]+)", trace, re.M)}
        axes = {int(t): tuple(map(float, angles.split())) for t, angles in re.findall(
            r"^SABER_FLIGHT_AXIS t=(\d+) hilt=\S*duelist_hilt_\d+ angles=([^\r\n]+?) socket=", trace, re.M)}
        if start not in facing:
            raise RuntimeError("Missing Desann's facing at saber launch")
        for t, returning, _, _ in steps:
            if t not in axes or t not in facing:
                raise RuntimeError(f"Missing hilt orientation or wielder facing at {t}")
            yaw = facing[t] if returning else facing[start] + 0.8 * (t - start)
            expected = (8 if returning else 0, yaw + 180, 0)
            if any(abs((a - b + 180) % 360 - 180) > 0.02 for a, b in zip(axes[t], expected)):
                raise RuntimeError(f"Hilt at {t}: observed {axes[t]}, expected {expected}")
        held = [(int(t), int(until)) for t, until in re.findall(
            r"^JEDI_STYLE_THROW t=(\d+) actor=desann primary=0 weaponBusy=0 until=(\d+)$", trace, re.M)]
        if not any(start < t < tick and 1000 <= until - t <= 5000 for t, until in held):
            raise RuntimeError("Guiding alone never refreshed the saber-style deadline")
        if any(tick < int(t) < int(catch[1]) for t in re.findall(r"^JEDI_STYLE_THROW t=(\d+) actor=desann ", trace, re.M)):
            raise RuntimeError("Returning saber still supplied alternate attack")
        checks = [int(t) for t in re.findall(r"^DUEL_RECHECK t=(\d+) actor=desann ", trace, re.M)]
        if any(start <= t < tick for t in checks) or not any(tick < t < int(catch[1]) for t in checks):
            raise RuntimeError("Expected enemy search to resume between guided recall and catch")
    print(f"Guided saber returned after {tick - start} ms and was caught after {int(catch[1]) - start} ms")
    return tick


def check_flight_reload(trace):
    before, replay = trace.split("FLIGHT_RELOAD_BEGIN", 1)
    initial, uninterrupted = before.split("FLIGHT_SAVE_BEGIN", 1)
    if "Saved 'jedi_flight_fixture'" not in uninterrupted or not re.search(r"loading a v\d+ savegame", replay):
        raise RuntimeError("Missing successful save or load")
    check_force_during_throw(before)
    if not re.search(r"^DUEL_GRIP_REPEL .*actor=luke caster=tavion rank=1 pushed=1", initial, re.M):
        raise RuntimeError("Save did not follow Luke's successful Grip counter")
    if "DUEL_SABER_CATCH" in initial or "DUEL_FORCE_START" in replay:
        raise RuntimeError("Save missed the active throw or replay restarted a Force action")
    def distance_requests(segment):
        pattern = (r"^DUEL_THROW_DISTANCE t=(\d+) actor=luke reach=(-?\d+) desired=([\d.]+) "
                   r"direction=(-?\d+) returning=(\d)$")
        return re.findall(pattern, segment, re.M)
    if not any(direction == "-1" and returning == "0" for _, _, _, direction, returning in distance_requests(initial)):
        raise RuntimeError("Luke never requested a retreat while the saber was outbound")
    def outcome(segment):
        catches = re.findall(r"^DUEL_SABER_CATCH t=(\d+) actor=(\S+)", segment, re.M)
        if len(catches) != 1 or catches[0][1] != "luke":
            raise RuntimeError(f"Expected one catch by Luke, got {catches}")
        health = re.findall(r"^testMission: name=(luke|tavion) health=(-?\d+)", segment, re.M)
        if len(health) != 2:
            raise RuntimeError(f"Missing post-catch health sample: {health}")
        after = segment.split(f"DUEL_SABER_CATCH t={catches[0][0]} actor=luke", 1)[1]
        pose = re.search(r"^SABER_POSE t=\d+ actor=luke .+$", after, re.M)
        if not pose:
            raise RuntimeError("No held blade sampled after catch")
        decisions = distance_requests(segment)
        if not any(direction == "1" and returning == "1" for _, _, _, direction, returning in decisions):
            raise RuntimeError("Luke never requested an advance on the return")
        return catches, health, pose[0], decisions
    baseline = outcome(uninterrupted)
    restored = outcome(replay)
    if baseline != restored:
        raise RuntimeError(f"Mid-flight reload changed the outcome: {baseline} -> {restored}")
    print(f"Original and restored catch at {baseline[0][0][0]} ms, health {dict(baseline[1])}")


def check_dropped_hilt_reload(trace):
    initial, comparison = trace.split("HILT_SAVE_BEGIN", 1)
    original, replay = comparison.split("HILT_RELOAD_BEGIN", 1)
    if not re.search(r"^DUEL_HILT_DROP .*actor=desann target=luke$", initial, re.M) or "DUEL_HILT_SETTLE" in initial:
        raise RuntimeError("Save missed the falling hilt")
    if "Saved 'jedi_hilt_fixture'" not in original or not re.search(r"loading a v\d+ savegame", replay):
        raise RuntimeError("Missing successful save or reload")

    def outcome(segment):
        next_throw = re.search(r"^DUEL_FORCE_START t=(\d+) actor=desann power=force_saber_throw_level ", segment, re.M)
        if next_throw:
            segment = segment[:next_throw.start()]
            print(f"Subsequent independent Desann throw at {next_throw[1]} ms")
        samples = re.findall(r"^HILT_SAMPLE (\S+) position=(.+?) velocity=(.+)$", segment, re.M)
        if len(samples) < 3 or len({sample[1] for sample in samples}) < 3:
            raise RuntimeError(f"Missing falling trajectory samples: {samples}")
        events = re.findall(r"^DUEL_(HILT_SETTLE|HILT_PULL|SABER_CATCH) t=(\d+) actor=desann(.*)$", segment, re.M)
        if [event[0] for event in events] != ["HILT_SETTLE", "HILT_PULL", "SABER_CATCH"]:
            raise RuntimeError(f"Incomplete hilt recovery: {events}")
        if "DUEL_HILT_DROP" in segment:
            raise RuntimeError("Impact replayed after the save")
        pull, catch = int(events[1][1]), int(events[2][1])
        steps = re.findall(r"^DUEL_HILT_STEP t=(\d+) actor=desann rank=\d+ returning=([01]) (.+)$", segment, re.M)
        returning = [(int(tick), details) for tick, state, details in steps if pull < int(tick) < catch and state == "1"]
        if not returning or len({tick for tick, _ in returning}) != len(returning):
            raise RuntimeError(f"Missing or duplicated return steps between pull and catch: {returning}")
        if not re.search(rf"^DUEL_IGNITE t={catch} actor=desann ", segment, re.M):
            raise RuntimeError("The catch did not reactivate Desann's recovered weapon")
        return events, samples, returning

    uninterrupted = outcome(original)
    restored = outcome(replay)
    if restored != uninterrupted:
        raise RuntimeError(f"Restored hilt diverged: {uninterrupted} -> {restored}")
    print(f"Matched {len(restored[1])} falling samples, {len(restored[2])} returning steps and recovery: {restored[0]}")


def report_jedi_decisions(trace, opponent="tavion"):
    """Separate AI requests, moves that started, and safety vetoes in the staged game."""
    cancellations = re.findall(r"^JEDI_JUMP_CANCEL t=(\d+) actor=(\w+) charge=(\d+) enemyClip=(\w+)$", trace, re.M)
    for tick, actor, charge, clip in cancellations:
        safe = rf"^DUEL_JUMP t={tick} actor={actor} request=evasion charge={charge} safe=1 "
        response = rf"^JEDI_ENEMY_MOVEMENT t={tick} actor={actor} enemy=\w+ clip={clip} "
        takeoff = rf"^DUEL_TAKEOFF t={tick} actor={actor} "
        if not re.search(safe, trace, re.M) or not re.search(response, trace, re.M) or re.search(takeoff, trace, re.M):
            raise RuntimeError(f"Inconsistent cancellation of {actor}'s {charge}-charge jump at {tick}")
    if cancellations:
        print(f"Enemy special attack cancelled {len(cancellations)} otherwise safe evasion jumps")
    catches = re.findall(r"^DUEL_SABER_CATCH t=(\d+) actor=(\S+)", trace, re.M)
    for actor in sorted({name for _, name in catches}):
        if re.search(rf"^SABER_POSE t=\d+ actor={re.escape(actor)} .*?(?:torso|legs)=BOTH_SABERTHROW1STOP\b",
                     trace, re.M):
            raise RuntimeError(f"{actor} played the cinematic throw recovery during a duel")
        print(f"Saber catches: {actor} x{sum(name == actor for _, name in catches)}")
    spawn_clocks = {(actor, int(due)): int(tick) for tick, actor, due in re.findall(
        r"^JEDI_SPAWN_CLOCK t=(\d+) actor=(\S+) due=(\d+)$", trace, re.M)}
    first_ticks = {(actor, int(due)): int(tick) for tick, actor, due in re.findall(
        r"^JEDI_FIRST_THINK t=(\d+) actor=(\S+) due=(\d+) grounded=[01]$", trace, re.M)}
    for (actor, due), spawned in spawn_clocks.items():
        if not 100 <= due - spawned <= 200:
            raise RuntimeError(f"{actor} scheduled its first think {due - spawned} ms after spawn")
        first = first_ticks.get((actor, due))
        if first is None or first < due:
            raise RuntimeError(f"{actor} missing first think at or after its {due} ms deadline")
        if any(spawned <= int(tick) < first for tick in re.findall(
                rf"^DUEL_DECIDE t=(\d+) actor={re.escape(actor)} ", trace, re.M)):
            raise RuntimeError(f"{actor} made a combat decision before its first think at {first}")
        print(f"{actor} spawned at {spawned}, first think due {due}, executed {first}")
    decision_counts = Counter()
    last_decision = {}
    for timestamp, actor, request, interval, due, enemy in re.findall(
            r"^DUEL_DECIDE t=(\d+) actor=(\S+) request=(\d+) interval=(\d+) due=(\d+) enemy=(\d+)", trace, re.M):
        now = int(timestamp)
        if int(due) > now or now < last_decision.get(actor, 0):
            raise RuntimeError(f"{actor} reran a duel decision before its behavior deadline at {now}")
        last_decision[actor] = int(due) + int(interval)
        decision_counts[("hold", "cut", "counter", "press_lock")[int(request)]] += 1
    if decision_counts:
        print("Duel decisions: " + ", ".join(f"{key} {value}" for key, value in sorted(decision_counts.items())))
    facing_checks = Counter()
    for stamp, actor, yaw, pitch, cmd_yaw, cmd_pitch, facing in re.findall(
            r"^DUEL_CHASE_AIM t=(\d+) actor=(\w+) yaw=([\d.]+) pitch=([\d.]+) "
            r"cmdYaw=([\d.]+) cmdPitch=([\d.]+) facing=([01])", trace, re.M):
        yaw_error = (float(yaw) - float(cmd_yaw)) % 360
        pitch_error = abs(float(pitch) - float(cmd_pitch))
        if (yaw_error <= 2 and pitch_error <= 2) != (facing == "1"):
            raise RuntimeError(f"{actor} used the wrong chase-facing decision at {stamp}")
        facing_checks[actor, "ready" if facing == "1" else "turning"] += 1
    for (actor, result), count in sorted(facing_checks.items()):
        print(f"Chase facing: {actor} {result} x{count}")
    strafe_deadlines = {}
    strafe_counts = Counter()
    for event in re.finditer(r"^DUEL_STRAFE_TIMER t=(\d+) actor=(\w+) right=(-?\d+) duration=(\d+) walking=([01]) next=(\d+)|"
                             r"^JEDI_ENEMY_MOVEMENT t=(\d+) actor=(\w+) .* noStrafe=(\d+)$|"
                             r"^DUEL_STRAFE_REJECT t=(\d+) actor=(\w+) owned=\d left=0 right=0 ", trace, re.M):
        if event[10]:
            actor = event[11]
            _, cooldown = strafe_deadlines.get(actor, (0, 0))
            strafe_deadlines[actor] = int(event[10]), cooldown
            continue
        if event[7]:
            now, actor, due = int(event[7]), event[8], int(event[9])
            if not 500 <= due - now <= 1000:
                raise RuntimeError(f"{actor} set an invalid noStrafe deadline at {now}")
            strafe_deadlines[actor] = now - 1, due
            continue
        stamp, actor, right, duration, walking, cooldown = event.groups()[:6]
        now, span, due = int(stamp), int(duration), int(cooldown)
        old_end, old_due = strafe_deadlines.get(actor, (0, 0))
        normal = walking == "1"
        low, high, pause = (1000, 3000, 4000) if normal else (300, 1000, 1000)
        if (abs(int(right)) != 127 or not low <= span <= high or not 0 <= due - now - span <= pause or
                now < old_end or (normal and now < old_due)):
            raise RuntimeError(f"{actor} started an invalid timed strafe at {now}")
        strafe_deadlines[actor] = now + span, due
        strafe_counts[actor, "ordinary" if normal else "evasive"] += 1
    for (actor, kind), count in sorted(strafe_counts.items()):
        print(f"Timed strafes: {actor} {kind} x{count}")
    steps = Counter()
    for actor, forward, right, travel, result in re.findall(
            r"^DUEL_STRAFE t=\d+ actor=(\S+) forward=(-?\d+) right=(-?\d+) travel=([\d.]+) result=(\w+)$",
            trace, re.M):
        if int(forward) not in (-127, 0, 127) or abs(int(right)) != 127:
            raise RuntimeError(f"{actor} tested an invalid strafe command ({forward}, {right})")
        fraction = float(travel)
        # The trace prints three decimals. Both branches can print 0.600.
        if result in ("wall", "goal"):
            valid = 0 <= fraction <= 0.600
        else:
            valid = result in ("support", "drop") and 0.600 <= fraction <= 1
        if not valid:
            raise RuntimeError(f"{actor} reported {result} after travelling {travel} of a step")
        steps[result] += 1
    if steps:
        print("Strafe hull tests: " + ", ".join(f"{key} {value}" for key, value in sorted(steps.items())))
    gait_poses = Counter()
    leg_poses = {(actor, int(tick)): clip.lower() for tick, actor, clip in re.findall(
        r"^SABER_POSE t=(\d+) actor=(\S+) .*? legs=(\w+)", trace, re.M)}
    for tick, actor, forward, until, taunt, run in re.findall(
            r"^DUEL_GAIT t=(\d+) actor=(\S+) forward=(-?\d+) walking=(\d+) taunt=([01]) run=([01])$", trace, re.M):
        walking = taunt == "1" or (int(forward) == 0 and int(tick) < int(until))
        if walking == (run == "1"):
            raise RuntimeError(f"{actor} used the wrong strafe gait at {tick}")
        gait = "walk" if walking else "run"
        # The SDK posts Legs_Move from Legs_MoveThink. Allow the state to run,
        # and report when a combat clip takes the legs during the same interval.
        poses = [leg_poses.get((actor, int(tick) + delta), "") for delta in (0, 16, 32)]
        observed = next((pose for pose in poses if gait in pose), None)
        gait_poses[gait, observed or (poses[-1] or "unsampled")] += 1
    for (gait, clip), count in sorted(gait_poses.items()):
        print(f"Sampled legs within 32 ms of {gait} request: {clip} x{count}")
    powers = Counter()
    for actor, rule, power, started, reach, busy in re.findall(
            r"^DUEL_FORCE t=\d+ actor=(\S+) rule=(\S+) request=(\S+) started=([01]) reach=(-?[\d.]+)"
            r"(?: weaponBusy=([01]))?$", trace, re.M):
        # The native trace rounds predicted reach to one decimal.
        if not 50.0 <= float(reach) <= 256.0:
            raise RuntimeError(f"{actor} chose {rule} at {reach} units, outside the retail mid-range branch")
        if busy == "1" and (rule == "enemy_throw" or (power == "force_grip_level" and started == "1")):
            raise RuntimeError(f"{actor} bypassed the busy-weapon Grip check in {rule}")
        powers[actor, rule, power, "started" if started == "1" else "declined"] += 1
    for key, count in sorted(powers.items()):
        print("Force decision:", *key, count)
    for taunt in re.finditer(r"^JEDI_GRIP_TAUNT t=(\d+) actor=(\S+) rule=(\S+) event=([123]) until=(\d+) sound=(\d+)$", trace, re.M):
        tick, actor, rule, event, until, sound = taunt.groups()
        decision = re.search(rf"^DUEL_FORCE t={tick} actor={re.escape(actor)} rule={re.escape(rule)} "
                             r"request=force_grip_level started=([01]) ", trace[taunt.end():], re.M)
        if not decision or int(until) != int(tick) + 3000:
            raise RuntimeError(f"{actor} Grip taunt at {tick} has no matching decision or incorrect deadline")
        print(f"Grip taunt: {actor} event {event} at {tick} ms, sound {sound} ms, cast started={decision[1]}")
    grip_ticks = Counter()
    for actor, rank, player, damage, delay in re.findall(
            r"^DUEL_GRIP_TICK t=\d+ actor=(\S+) rank=([123]) player=([01]) damage=(\d+) delay=(\d+)$", trace, re.M):
        low, high = (100, 600) if player == "1" else (150, 750) if rank == "3" else (250, 1000)
        if int(damage) != (0, 0, 6, 9)[int(rank)] or not low <= int(delay) <= high:
            raise RuntimeError(f"{actor} used {damage} damage and {delay} ms delay for rank {rank} Grip")
        grip_ticks[actor, rank] += 1
    for (actor, rank), count in sorted(grip_ticks.items()):
        print(f"Grip damage ticks: {actor} rank {rank} x{count}")
    requests = Counter((actor, int(time), clip) for time, actor, clip in re.findall(
        r"DUEL_REQUEST t=(\d+) actor=(\S+) .*?clip=(\S+)", trace))
    starts = Counter((actor, int(time), clip) for actor, clip, time in re.findall(
        r"JKX_DUELIST (\S+) (\S+) origin [^\n]*?time=(\d+)", trace))
    rejected = Counter((actor, int(time), clip) for time, actor, clip in re.findall(
        r"DUEL_REJECT t=(\d+) actor=(\S+) clip=(\S+)", trace))
    unaccounted = requests - starts - rejected
    print(f"AI clip requests: {requests.total()}, started {(requests & starts).total()}, "
          f"rejected {(requests & rejected).total()}, without an outcome {unaccounted.total()}")
    if unaccounted:
        raise RuntimeError(f"Missing playback outcome for {next(iter(unaccounted))}")
    bindings = {}
    for actor, stamp in re.findall(r"^SABER_BIND actor=(\w+) .*? start=(\d+) end=\d+ event=advance$", trace, re.M):
        bindings.setdefault(actor, []).append(int(stamp))
    for stamp, actor, move, end, request in re.findall(
            r"^DUEL_RECOVERY_END t=(\d+) actor=(\w+) move=(\d+) end=(-?\d+) request=(\d+)", trace, re.M):
        if int(move) <= 1:
            continue
        if int(stamp) < int(end):
            raise RuntimeError(f"{actor} returned to stance at {stamp} before move {move} ended at {end}")
        next_bind = next((time for time in bindings.get(actor, ()) if time >= int(stamp)), None)
        if next_bind is not None and next_bind - int(stamp) < 150:
            print(f"Recovery at {stamp}: {actor} finished move {move}, next bind after {next_bind-int(stamp)} ms")
    flips = Counter((actor, stamp, move) for stamp, actor, move in re.findall(
        r"^DUEL_FLIP_CHOICE t=(\d+) actor=(\w+) from=\d+ request=(\d+) ", trace, re.M))
    launches = Counter()
    for stamp, actor, move, velocity in re.findall(
            r"^DUEL_FLIP_LAUNCH t=(\d+) actor=(\w+) move=(\d+) velocity=(.*)$", trace, re.M):
        vx, vy, vz = map(float, velocity.split())
        if abs(math.hypot(vx, vy) - 150) > 0.02 or not 50 <= vz <= 400:
            raise RuntimeError(f"Incorrect flip attack velocity for {actor} at {stamp}: {velocity}")
        launches[actor, stamp, move] += 1
    if launches - flips:
        raise RuntimeError(f"Flip attack launched without its decision: {launches - flips}")
    if flips:
        print(f"Positional and forward flip choices: {flips.total()}, launched: {launches.total()}")
    samples = Counter()
    for stamp, actor, clip, launch, elapsed, actual in re.findall(
            r"^DUEL_FLIP_YAW t=(\d+) actor=(\w+) clip=(\w+) launch=([-\d.]+) elapsed=(\d+) actual=([-\d.]+)",
            trace, re.M):
        if clip not in ("BOTH_JUMPFLIPSTABDOWN", "BOTH_JUMPFLIPSLASHDOWN1"):
            continue  # The SDK changed the leg clip during this frame.
        phase = int(elapsed)
        expected = float(launch) + 180 * (phase - 300) / 1100
        error = abs((float(actual) - expected + 180) % 360 - 180)
        if not 300 <= phase <= 1400 or error > 0.03:
            raise RuntimeError(f"{actor} {clip} at {stamp}: yaw {actual}, expected {expected:.2f}")
        samples[actor, clip] += 1
    for (actor, clip), count in sorted(samples.items()):
        print(f"Measured flip facing: {actor} {clip}, {count} frames")
    pushes = Counter()
    for stamp, actor, due, remaining, before, after in re.findall(
            r"^DUEL_FLIP_PUSH t=(\d+) actor=(\w+) due=(\d+) remaining=(\d+) before=([-\d.]+) after=([-\d.]+)",
            trace, re.M):
        if (int(stamp) < int(due) or int(remaining) <= 300 or float(before) > 100.0 or
                abs(float(after) - float(before) - 10) > 0.02):
            raise RuntimeError(f"{actor} applied an incorrect flip push at {stamp}")
        pushes[actor] += 1
    for actor, count in sorted(pushes.items()):
        print(f"Forward flip impulses: {actor} x{count}")
    # Read the actual launch, pose, and native physics samples from each wall evasion.
    for m in re.finditer(r"^DUEL_WALL t=(\d+) actor=(\w+) clip=(\w+) legsOnly=([01]) fraction=([\d.]+) "
                         r"side=(-?[\d.]+) velocity=(.*)$", trace, re.M):
        stamp, actor, clip, legs_only, fraction, side, velocity = m.groups()
        vx, vy, vz = map(float, velocity.split())
        if not (0 <= float(fraction) <= 1 and abs(math.hypot(vx, vy) - 150) < 0.03 and
                abs(vz - 590 / 2.25) < 0.02):
            raise RuntimeError(f"Incorrect wall flip launch: {m[0]}")
        pose = re.search(rf"^SABER_POSE t={stamp} actor={actor} .*?torso=(\w+) .*?legs=(\w+)", trace[m.end():], re.M)
        if not pose or pose[2] != clip or (legs_only == "0" and pose[1] != clip):
            raise RuntimeError(f"{actor} did not bind the requested {clip} channels at {stamp}")
        first = re.search(rf"^DUEL_SLOW_FALL t=(\d+) actor={actor} z=([\d.-]+) vz=([\d.-]+) "
                          rf"ground=([01]) gravity=([\d.-]+)", trace[m.end():], re.M)
        if not first:
            raise RuntimeError(f"Missing physics sample after {actor}'s wall flip at {stamp}")
        tick = int(first[1]) - int(stamp)
        if not 0 < tick <= 100:
            raise RuntimeError(f"Missing next movement tick after {actor}'s wall flip at {stamp}")
        predicted_vz = vz + float(first[5]) * tick / 1000
        if first[4] == "0" and float(first[3]) > 0 and abs(float(first[3]) - predicted_vz) > 0.1:
            raise RuntimeError(f"Incorrect airborne velocity after {actor}'s wall flip at {stamp}")
        print(f"Wall flip: {actor} {clip} at {stamp} ms, probe fraction {fraction}, "
              f"{'legs only' if legs_only == '1' else 'full body'}, velocity {velocity}")
    takeoffs = Counter()
    for jump in re.finditer(r"^DUEL_TAKEOFF t=(\d+) actor=(\w+) clip=(\w+) both=([01])", trace, re.M):
        stamp, actor, clip, both = jump.groups()
        pose = re.search(rf"^DUEL_TAKEOFF_POSE t={stamp} actor={actor} torso=(\w+) legs=(\w+)", trace[jump.end():], re.M)
        expected_legs = clip
        expected_torso = clip if both == "1" else None
        if pose:
            intervening = trace[jump.end():jump.end() + pose.start()]
            for binding in re.finditer(
                    rf"^SABER_BIND actor={actor} .*?clip=(\w+) both=([01]) .*?start={stamp} |"
                    rf"^JEDI_RESIST_POSE t={stamp} actor={actor} both=([01])$|"
                    rf"^DUEL_HILT_GUIDE t={stamp} actor={actor} torso=(BOTH_SABERPULL)$", intervening, re.M):
                # Raven PM_WeaponLightsaber can guide a flying hilt after takeoff.
                # Only a logged torso write on this tick can supersede the flip.
                successor = binding[1] or binding[4] or "BOTH_RESISTPUSH"
                full_body = binding[2] or binding[3]
                expected_torso = successor
                if full_body == "1":
                    expected_legs = successor
        if not pose or pose[2] != expected_legs or (expected_torso and pose[1] != expected_torso):
            raise RuntimeError(f"{actor} takeoff {clip} at {stamp} expected legs {expected_legs}, "
                               f"torso {expected_torso}, observed {pose.groups() if pose else None}")
        if expected_legs != clip:
            print(f"{actor} takeoff superseded by full-body {expected_legs} at {stamp}")
            continue
        takeoffs[(actor, clip)] += 1
    for (actor, clip), count in sorted(takeoffs.items()):
        print(f"Takeoff pose: {actor} {clip} x{count}")
    for run in re.finditer(r"^DUEL_WALL_RUN t=(\d+) actor=(\w+) clip=(\w+) legsOnly=([01]) .*?velocity=(.*)$", trace, re.M):
        stamp, actor, clip, legs_only, velocity = run.groups()
        pose = re.search(rf"^SABER_POSE t={stamp} actor={actor} .*?torso=(\w+) .*?legs=(\w+)", trace[run.end():], re.M)
        expected_torso = clip
        if pose and legs_only == "0":
            before_pose = trace[run.end():run.end() + pose.start()]
            later_cuts = re.findall(rf"^SABER_BIND actor={actor} move=\d+ clip=(BOTH_[AST][1-5]_\w+) both=0 .*? "
                                    rf"start={stamp} end=\d+ event=advance$", before_pose, re.M)
            if later_cuts:
                expected_torso = later_cuts[-1]
        if abs(float(velocity.split()[2]) - 590 / 2.25) > 0.02 or not pose or pose[2] != clip or (legs_only == "0" and pose[1] != expected_torso):
            raise RuntimeError(f"Incorrect wall-run launch or playback: {run[0]}")
        print(f"Wall run: {actor} {clip} at {stamp} ms")
    for step in re.finditer(r"^DUEL_WALL_STEP t=(\d+) actor=(\w+) side=(-?1) tangent=(\d+) velocity=([\d. -]+)", trace, re.M):
        vx, vy, vz = map(float, step[5].split())
        speed = int(step[4])
        if speed not in (100, 175, 250) or vz > 295.01 or abs(math.hypot(vx, vy) - math.hypot(speed, 128)) > 0.03:
            raise RuntimeError(f"Incorrect wall-follow velocity: {step[0]}")
    accepted_chases = set()
    arc_speeds = (300, 200, 400, 500, 600, 700, 800)
    arc_attempts = {}
    final_landings = set()
    for arc in re.finditer(r"^JEDI_CHASE_ARC t=(\d+) actor=(\w+) speed=(\d+) clear=([01]) reason=(\w+) "
                           r"hit=\S+ normalZ=([-\d.]+) dist=([\d.]+)", trace, re.M):
        tick, actor, speed, clear, reason, normal_z, distance = arc.groups()
        key = (tick, actor)
        # Native clearance checks the retail chord solver's choice first,
        # then the remaining candidate velocities in their authored order.
        velocity = int(speed)
        if velocity not in arc_speeds:
            raise RuntimeError(f"Unknown chase speed: {arc[0]}")
        if key not in arc_attempts:
            arc_attempts[key] = [velocity, *(v for v in arc_speeds if v != velocity)]
        remaining = arc_attempts[key]
        if velocity != remaining.pop(0) or (clear == "1" and reason == "startsolid"):
            raise RuntimeError(f"Invalid Jedi chase arc attempt: {arc[0]}")
        if reason == "short_landing" and (clear != "1" or velocity != 800 or float(normal_z) < 0.7 or float(distance) < 64):
            raise RuntimeError(f"Invalid final-arc landing: {arc[0]}")
        if reason == "wall_landing" and (clear != "1" or velocity != 800 or abs(float(normal_z)) > 0.01 or " hit=world " not in arc[0]):
            raise RuntimeError(f"Invalid wall-intercepted final arc: {arc[0]}")
        if reason in ("short_landing", "wall_landing"):
            final_landings.add((tick, actor, reason))
        if clear == "1" or not remaining:
            del arc_attempts[key]
    for decision in re.finditer(r"^DUEL_(SHORT_CHASE|HUNT) t=(\d+) actor=(\w+) (.*)$", trace, re.M):
        rule, stamp, actor, fields = decision.groups()
        if rule == "HUNT":
            if (stamp, actor) in accepted_chases:
                raise RuntimeError(f"{actor} replaced an accepted short chase with navigation at {stamp}")
            continue
        command = re.fullmatch(r"launched=[01] forward=127 retry=(\d+)", fields)
        if not command or not 2000 <= int(command[1]) - int(stamp) <= 5000:
            raise RuntimeError(f"Invalid short chase command: {decision[0]}")
        accepted_chases.add((stamp, actor))
    for kind in ("pursuit", "evasion"):
        decisions = re.findall(rf"DUEL_JUMP t=\d+ actor=\S+ request={kind} charge=-?\d+ safe=([01])", trace)
        print(f"{kind.capitalize()} jump clearance: {decisions.count('1')} accepted, {decisions.count('0')} rejected")
        reasons = Counter(re.findall(rf"DUEL_JUMP t=\d+ actor=\S+ request={kind} charge=\d+ safe=0 reason=(\S+)", trace))
        for reason, count in sorted(reasons.items()):
            print(f"  {reason}: {count}")
    for tick, actor, reason in re.findall(r"^DUEL_JUMP t=(\d+) actor=(\w+) request=pursuit charge=-?\d+ safe=1 reason=(short_landing|wall_landing)$", trace, re.M):
        if (tick, actor, reason) not in final_landings:
            raise RuntimeError(f"{actor} launched without a supported final arc at {tick}")
    if "DUEL_FINISHED_limit" in trace:
        hits = re.findall(r"^(?:JKX_DUELIST_HIT [^\r\n]+|DUEL_GRIP_TICK [^\r\n]* damage=[1-9]\d* [^\r\n]+)", trace, re.M)
        print(f"Last damaging exchange: {hits[-1] if hits else 'none'}")
        heights = {}
        for actor in ("luke", opponent):
            poses = re.findall(rf"testMission: name={actor} health=(-?\d+) .*?origin=\(([^)]+)\)", trace)
            goals = re.findall(rf"DUEL_STATE t=\d+ actor={actor} .*?goal=([^\r\n]+)", trace)
            if poses and goals:
                health, origin = poses[-1]
                heights[actor] = float(origin.split()[2])
                print(f"{actor} at timeout: health {health}, origin {origin}, movement goal {goals[-1]}")
        if len(heights) == 2:
            print(f"Elevation difference at timeout: {abs(heights['luke'] - heights[opponent]):.2f} units")


def check_wall_chase(trace, mode):
    before, marker, after = trace.partition("\nWALL_CHASE_TARGET ")
    runs = re.findall(r"^DUEL_WALL_RUN t=(\d+) actor=luke clip=(BOTH_WALL_RUN_(?:LEFT|RIGHT)) ", before, re.M)
    chase = re.search(r"^DUEL_SHORT_CHASE t=(\d+) actor=luke launched=([01]) ", after, re.M)
    if not marker or not runs or not chase:
        raise RuntimeError("Missing wall run, changed target or subsequent chase decision")
    began, clip = runs[-1]
    tick = int(chase[1])
    elapsed = tick - int(began)
    release = re.search(rf"^DUEL_WALL_RELEASE t={tick} actor=luke clip={clip}_FLIP velocity=(.*)$", after, re.M)
    if mode == "boundary":
        if elapsed != 400 or chase[2] != "0" or release:
            raise RuntimeError(f"Expected rejected push-off at 400 ms, elapsed={elapsed} launch={chase[2]}")
        return
    if mode in ("feet", "waist"):
        liquid = re.search(rf"^DUEL_WALL_WATER t={tick} actor=luke feetZ=([-\d.]+) waistZ=([-\d.]+) waistWet=([01])$", after, re.M)
        if not liquid or float(liquid[2]) <= float(liquid[1]) or (liquid[3] == "1") != (mode == "waist"):
            raise RuntimeError(f"Missing {mode}-depth water sample on the chase tick")
    if mode == "waist":
        if elapsed <= 400 or chase[2] != "0" or release:
            raise RuntimeError(f"Missing waist-deep push-off rejection at {elapsed} ms")
        print(f"Luke stayed on the wall at {elapsed} ms with both feet and waist submerged")
        return
    if elapsed <= 400 or chase[2] != "1" or not release:
        raise RuntimeError(f"Missing eligible push-off, elapsed={elapsed} launch={chase[2]}")
    pose = r"^SABER_POSE t=(\d+) actor=luke move=\d+ torso=(\w+) frame=\d+ start=(\d+) end=(\d+) legs=(\w+)"
    samples = {int(t): (torso, start, end, legs) for t, torso, start, end, legs in re.findall(pose, after, re.M)}
    previous = samples[tick - 16]
    if previous[3] != clip or int(previous[2]) <= tick or samples[tick] != (*previous[:3], clip + "_FLIP"):
        raise RuntimeError("Wall push-off failed to preserve the occupied torso while flipping the legs")
    vertical = re.search(rf"^DUEL_SLOW_FALL t={tick} actor=luke .*? vz=([-\d.]+) ground=0 ", after, re.M)
    vx, vy, vz = map(float, release[1].split())
    if not vertical or abs(vz - float(vertical[1])) > 0.02 or abs(vx - 87.5) > 0.2 or abs(vy + 150) > 0.2:
        raise RuntimeError(f"Wrong wall push-off velocity in the aligned lane: {release[1]}")
    print(f"Luke released the wall after {elapsed} ms with {previous[0]} still on the torso")


def check_player_jump_attack(trace):
    starts = re.findall(r"^SABER_BIND actor=player1 move=15 clip=BOTH_FORCELEAP2_T__B_ both=1 .*start=(\d+) .*event=jump_attack$", trace, re.M)
    sounds = re.findall(r"^SABER_SPECIAL_TAKEOFF t=(\d+) actor=player1 move=15 jump=([1-9]\d*) force=([1-9]\d*)$", trace, re.M)
    if not starts or starts != [tick for tick, _, _ in sounds]:
        raise RuntimeError("Expected both takeoff sounds once per full-body player jump attack")
    binds = re.findall(r"^SABER_BIND actor=player1 move=\d+ clip=(\S+) .*start=(\d+) end=(\d+) event=(\w+)$", trace, re.M)
    if not any(clip.startswith("BOTH_S3_") and jump == "BOTH_FORCELEAP2_T__B_" and event == "jump_attack"
               and 0 < int(tick) - int(start) < 500 and int(tick) < int(end)
               for (clip, start, end, _), (jump, tick, _, event) in zip(binds, binds[1:])):
        raise RuntimeError("No player jump attack interrupted the opening 500 ms of a strong windup")
    print(f"Player jump attacks: {len(starts)}, first at {starts[0]} ms, jump and Force sounds {sounds[0][1:]} ms")
    samples = [tuple(map(float, row)) for row in re.findall(
        r"^PLAYER_LEAP t=(\S+) p=\S+ \S+ (\S+) v=(\S+) (\S+) (\S+) slow=([01])$", trace, re.M)]
    first = next(i for i, row in enumerate(samples) if round(row[0] * 1000) == int(starts[0]))
    launch = samples[first]
    assert math.isclose(math.hypot(launch[2], launch[3]), 200, abs_tol=0.02) and launch[4:] == (180, 1), launch
    gravity = float(re.search(r"^PLAYER_LEAP_GRAVITY (\S+)", trace, re.M)[1])
    airborne = []
    for row in samples[first:]:
        if row[5] == 0:
            break
        airborne.append(row)
    assert len(airborne) >= 8 and first + len(airborne) < len(samples), "Missing airborne arc or landing"
    for prev, curr in zip(airborne[:7], airborne[1:8]):
        measured = (prev[4] - curr[4]) / (curr[0] - prev[0])
        assert math.isclose(measured, gravity / 2, abs_tol=1), (curr, measured, gravity)
    landed = samples[first + len(airborne)]
    assert abs(landed[4]) < 1 and landed[1] < max(row[1] for row in airborne)
    print(f"Strong leap: horizontal {math.hypot(*launch[2:4]):.2f}, vertical {launch[4]:g}, "
          f"gravity {measured:.1f}, apex Z {max(row[1] for row in airborne):.2f}, landing Z {landed[1]:.2f}")


def check_player_lunge(log):
    lunges = re.findall(r"^SABER_BIND actor=player1 move=14 clip=BOTH_LUNGE2_B__T_ .*start=(\d+)", log, re.M)
    if not lunges:
        raise RuntimeError("No player-input lunge bound on the safe-left approach")
    takeoffs = re.findall(r"^SABER_SPECIAL_TAKEOFF t=(\d+) actor=player1 move=14 jump=([1-9]\d*) force=0$", log, re.M)
    if [tick for tick, _ in takeoffs] != lunges:
        raise RuntimeError("Expected one player jump sound for each bound lunge")
    print(f"Lunge takeoff sound lengths (ms): {sorted({int(duration) for _, duration in takeoffs})}")
    for tick, recoil in re.findall(r"^DUEL_DEFLECTION t=(\d+) actor=player1 cut=14 recoil=(\d+) bound=1", log, re.M):
        if not re.search(rf"^SABER_INTERCEPT t={tick} attacker=player1 guard=tavion ", log, re.M):
            raise RuntimeError(f"Lunge recoil at {tick} ms without Tavion intercepting the blade")
        if not re.search(rf"^SABER_BIND actor=player1 move={recoil} .*start={tick} .*event=blade_contact", log, re.M):
            raise RuntimeError(f"Lunge recoil at {tick} ms did not bind its contact animation")
        print(f"Tavion intercepted the player's lunge at {tick} ms, recoil move {recoil}")
    print(f"Player-input lunges: {len(lunges)}, first at {lunges[0]} ms")
    poses = set(re.findall(r"^SABER_POSE t=(\d+) actor=player1 move=14 torso=BOTH_LUNGE2_B__T_ ", log, re.M))
    contacts = set(re.findall(r"^SABER_INTERCEPT t=(\d+) attacker=player1 guard=tavion ", log, re.M))
    contacts.update(re.findall(r"^JKX_DUELIST_HIT player1 tavion -?\d+ t=(\d+) damage=[1-9]", log, re.M))
    if not poses & contacts:
        raise RuntimeError("No lunge contacted Tavion or her blade during the exchange")


def check_lunge_travel(trace):
    lunges = {}
    for stamp, actor, duration, forward, speed, origin in re.findall(
            r"^DUEL_SPECIAL_STEP t=(\d+) actor=(\w+) move=14 remaining=(\d+) forward=(\d+) speed=([\d.]+) origin=([^\r\n]+)", trace, re.M):
        remaining = int(duration)
        if int(forward) != (127 if remaining > 500 else 0):
            raise RuntimeError(f"{actor} lunge at {stamp} used forward={forward} with {remaining} ms left")
        lunges.setdefault((actor, int(stamp) + remaining), []).append(
            (remaining, float(speed), tuple(map(float, origin.split()))))
    for (actor, end), samples in lunges.items():
        advance = [s for s in samples if s[0] > 500]
        recovery = [s for s in samples if s[0] <= 500]
        if len(advance) < 2 or not recovery:
            continue
        distance = sum((a - b) ** 2 for a, b in zip(advance[0][2][:2], recovery[0][2][:2])) ** 0.5
        if distance > 1 and recovery[-1][1] < recovery[0][1]:
            print(f"{actor} lunge ending {end}: advanced {distance:.1f} units before recovery, "
                  f"speed {recovery[0][1]:.1f} to {recovery[-1][1]:.1f} during recovery")
            return
    raise RuntimeError("No grounded lunge showed forward travel followed by deceleration during recovery")


def check_rear_attacks(trace):
    requests = re.findall(r"^DUEL_REAR_CUT t=(\d+) actor=(\w+) request=(\d+) ", trace, re.M)
    poses = set(re.findall(r"^SABER_POSE t=(\d+) actor=(\w+) move=(\d+) torso=(\w+) frame=\d+ .*?legs=\4 ", trace, re.M))
    starts = {(stamp, actor, move, clip) for actor, move, clip, stamp in re.findall(
        r"^SABER_BIND actor=(\w+) move=(\d+) clip=(\w+) both=1 .*?start=(\d+) ", trace, re.M)}
    played = [pose for pose in starts & poses if pose[:3] in requests]
    if not played:
        raise RuntimeError("No requested rear attack started on both animation channels")
    samples = re.findall(r"^DUEL_REAR_FACING t=(\d+) actor=(\w+) clip=(\w+) actual=([-\d.]+) ideal=([-\d.]+) away=([-\d.]+)", trace, re.M)
    settled = set()
    previous = {}
    for stamp, actor, clip, actual, ideal, away in samples:
        key = (actor, clip)
        prior = previous.get(key)
        previous[key] = (int(stamp), float(away))
        if not prior or int(stamp) - prior[0] != 16 or abs(float(away) - prior[1]) > 0.02:
            continue
        if abs((float(ideal) - float(away) + 180) % 360 - 180) > 0.1:
            raise RuntimeError(f"{actor} {clip} at {stamp} aimed at {ideal}, expected {away}")
        if abs((float(actual) - float(away) + 180) % 360 - 180) <= 1:
            settled.add(key)
    if not settled:
        raise RuntimeError("No rear strike settled facing away from its opponent")
    print(f"Rear attacks with measured reverse facing: {sorted(settled)}")
    print(f"Rear attacks requested: {len(requests)}, started on both channels: {len(played)}")


def compare_combat_decisions(baseline, trace):
    # Compare one actor's decisions in the context of the whole simulation tick.
    events = re.compile(
        r"^(?:DUEL_(?:DECIDE|STATE|HUNT|CHASE_FACING|BLOCKED_DEST|FOOTWORK|STRAFE_TIMER|"
        r"ATTACK_STRAFE|GRIP_FACING|FORCE_START)|JEDI_(?:GRIP_RECOVERY|ROAM|PULL_INPUT)|"
        r"DUEL_TAUNT_CLOSE) .+$", re.M)
    expected = events.findall(baseline)
    actual = events.findall(trace)
    if not expected or len(expected) != len(actual):
        raise RuntimeError(f"Combat trace length differs or is empty: baseline={len(expected)}, current={len(actual)}")
    for previous, current in zip(expected, actual):
        if previous != current:
            raise RuntimeError(f"First changed combat decision:\nbaseline: {previous}\ncurrent:  {current}")
    print(f"Matched {len(actual)} decision, movement and timer events against the supplied Pit trace.")


def check_combat_early_returns(trace):
    air_hunts = set(re.findall(r"^DUEL_AIR_HUNT t=(\d+) actor=(\w+) wall=0$", trace, re.M))
    launches = set(re.findall(r"^DUEL_CHASE_LAUNCH t=(\d+) actor=(\w+) ", trace, re.M))
    if air_hunts & launches:
        raise RuntimeError(f"Second chase launch during an unsupported hunt: {sorted(air_hunts & launches)[0]}")
    rejected = re.findall(r"^DUEL_STRAFE_REJECT t=(\d+) actor=(\w+) owned=\d left=(-?\d+) right=(-?\d+)", trace, re.M)
    for tick, actor, left, right in rejected:
        if (left, right) != ("0", "0"):
            raise RuntimeError(f"{actor} retained a rejected strafe at {tick}: {left}, {right}")
    print(f"Unsupported hunts: {len(air_hunts)}. Rejected strafe orders: {len(rejected)}.")
    # A chase in flight can attack. Following a hunt route consumes the tick.
    events = re.compile(r"^(DUEL_CHASE_FACING|DUEL_HUNT|JEDI_ROAM|DUEL_FOOTWORK|DUEL_DECIDE) "
                        r"t=(\d+) actor=(\w+) (.*)$", re.M)
    early = {}
    checked = Counter()
    for event, tick, actor, fields in events.findall(trace):
        key = (actor, tick)
        if event == "DUEL_CHASE_FACING":
            early[key] = "jump"
        elif event == "DUEL_HUNT" and fields.split()[0] in ("result=1", "result=3"):
            early[key] = "hunt"
        elif key in early:
            if event in ("JEDI_ROAM", "DUEL_FOOTWORK"):
                raise RuntimeError(f"{actor} reached {event} during a {early[key]} return at {tick}")
            if event == "DUEL_DECIDE":
                reason = early.pop(key)
                if reason == "hunt" and fields.split()[0] != "request=0":
                    raise RuntimeError(f"{actor} requested an attack while following a hunt route at {tick}")
                checked[reason] += 1
    if early:
        raise RuntimeError(f"Missing decision after combat early return: {next(iter(early))}")
    print(f"Observed combat early returns: {dict(checked)}")


def report_ledge_exchange(trace, placement, require_trade=False, controlled=False):
    lower, upper = ("luke", "tavion") if placement == "bridge" else ("tavion", "luke")
    heights = {}
    pose_trace = trace
    if controlled:
        marker = re.search(rf"^{CONTROLLED_LEDGE_MARKER}(?:\.0+)?\s*$", trace, re.M)
        if not marker:
            raise RuntimeError("The controlled ledge placement did not execute")
        pose_trace = trace[marker.end():]
    for tick, actor, z in re.findall(r"^DUEL_STATE t=(\d+) actor=(luke|tavion) .*? grounded=1 z=(-?[\d.]+) ", pose_trace, re.M):
        heights.setdefault(int(tick), {})[actor] = float(z)
    for tick, actor, z, opponent, other_z in re.findall(
            r"^DUEL_GROUNDED_PAIR t=(\d+) actor=(luke|tavion) z=(-?[\d.]+) opponent=(luke|tavion) otherZ=(-?[\d.]+)$", pose_trace, re.M):
        heights[int(tick)] = {actor: float(z), opponent: float(other_z)}
    hits = [(int(tick), attacker, victim) for attacker, victim, tick in re.findall(
        r"^JKX_DUELIST_HIT (luke|tavion) (luke|tavion) -?\d+ t=(\d+) damage=[1-9]", trace, re.M) if attacker != victim]
    for tick, actors in sorted(heights.items()):
        if not (lower in actors and upper in actors and actors[upper] - actors[lower] >= 79):
            continue
        before_first_hit = not hits or tick < hits[0][0]
        if (placement == "bridge") != before_first_hit:
            continue
        if require_trade and {actor for time, actor, _ in hits if time < tick} != {lower, upper}:
            continue
        hit = next((hit for hit in hits if hit[0] > tick), None)
        print(f"Grounded ledge at {tick} ms: {lower} below {upper} by {actors[upper] - actors[lower]:.1f} units")
        if not hit:
            raise RuntimeError("Both duelists reached the specified ledge separation without a subsequent saber hit")
        print(f"Next saber hit: {hit[1]} hit {hit[2]} at {hit[0]} ms")
        return
    if require_trade:
        raise RuntimeError("No grounded reverse ledge separation after both fighters dealt damage")
    print("No paired grounded sample of the specified ledge encounter")


def check_npc_grip(trace, rank):
    holds = re.findall(rf"^DUEL_GRIP_HOLD t=(\d+) actor=desann target=luke rank={rank} position=(.*?) speed=([\d.]+)$",
                       trace, re.M)
    if rank == 1:
        if holds or not re.search(r"DUEL_GRIP_REPEL .*actor=luke caster=desann rank=1", trace):
            raise RuntimeError("Luke did not repel Desann's rank-one Grip")
        repel = re.search(r"^DUEL_GRIP_REPEL t=(\d+) actor=luke caster=desann rank=1", trace, re.M)
        reset = re.search(r"^JEDI_GRIP_RECOVERY t=(\d+) actor=desann attackUntil=(\d+)", trace[repel.end():], re.M)
        if not reset or not int(repel[1]) < int(reset[1]) < int(repel[1]) + 3000 or not 0 <= int(reset[2]) - int(reset[1]) <= 1000:
            raise RuntimeError(f"Missing short attack delay after a repelled Grip: {repel[0]}, {reset}")
        print(f"Desann's Grip was repelled at {repel[1]}, request cleared at {reset[1]}, attackDelay expires at {reset[2]}")
    else:
        starts = [int(t) for t in re.findall(r"^DUEL_FORCE t=(\d+) actor=desann .*?request=force_grip_level started=1 ", trace, re.M)]
        rises, lateral, hold_intervals = [], [], []
        for begin, end in zip(starts, starts[1:] + [float("inf")]):
            cast = [(int(stamp), tuple(map(float, pos.split()))) for stamp, pos, _ in holds if begin <= int(stamp) < end]
            positions = [p for _, p in cast]
            if len(positions) < 2:
                continue
            x, y, z = positions[0]
            hold_intervals.append((cast[0][0], cast[-1][0]))
            rises.append(max(p[2] - z for p in positions))
            lateral.append(max(((p[0]-x)**2 + (p[1]-y)**2)**0.5 for p in positions))
        if not rises or max(rises) < 1:
            raise RuntimeError("Grip did not lift Luke within a single hold")
        caster_poses = re.findall(r"^SABER_POSE t=(\d+) actor=desann .*?torso=BOTH_FORCEGRIP_HOLD .*?legs=(\w+)", trace, re.M)
        decisions = re.findall(r"^DUEL_DECIDE t=(\d+) actor=desann request=(\d+)", trace, re.M)
        for first, last in hold_intervals:
            if last - first < 200:
                continue
            legs = [clip for stamp, clip in caster_poses if first < int(stamp) < last]
            requests = [request for stamp, request in decisions if first < int(stamp) < last]
            if not legs or "BOTH_FORCEGRIP_HOLD" in legs or not requests or any(r != "0" for r in requests):
                raise RuntimeError("Caster must keep deciding during Grip with independent legs and no melee request")
        facing = [(int(t), tuple(map(float, angles))) for t, *angles in re.findall(
            r"^DUEL_GRIP_FACING t=(\d+) actor=luke yaw=([-\d.]+) pitch=([-\d.]+) desiredYaw=([-\d.]+) desiredPitch=([-\d.]+)",
            trace, re.M)]
        def angle_error(actual, desired):
            return abs((desired - actual + 180) % 360 - 180)
        aligned = False
        for first, last in hold_intervals:
            samples = [angles for stamp, angles in facing if first < stamp <= last]
            if len(samples) < 2:
                continue
            errors = [max(angle_error(y, dy), angle_error(p, dp)) for y, p, dy, dp in samples]
            if any(error <= 0.03 for error in errors):
                aligned = True
            for before, after in zip(samples, samples[1:]):
                if before[2:] == after[2:] and any(angle_error(after[i], after[i+2]) >
                        angle_error(before[i], before[i+2]) + 0.03 for i in (0, 1)):
                    raise RuntimeError(f"Gripped Luke turned away from a fixed caster bearing: {before} -> {after}")
        if not aligned:
            raise RuntimeError("No held sample reached the caster-facing yaw and pitch")
        if rank == 3 and max(lateral) < 1:
            raise RuntimeError("Rank-three Grip did not carry Luke horizontally")
        releases = re.findall(r"^DUEL_GRIP_RELEASE .*?actor=desann target=luke speed=([\d.]+) after=([\d.]+)$", trace, re.M)
        if not releases or any(abs(min(float(before), 500) - float(after)) > 0.02 for before, after in releases):
            raise RuntimeError("NPC Grip release velocity did not follow the retail cap")
        poses = re.findall(r"^DUEL_GRIPPED_POSE t=(\d+) actor=luke torso=(\w+) start=(-?\d+) frame=(\d+) legs=(\w+) legFrame=(\d+) recover=(\d+) blade=(\d+)", trace, re.M)
        held = [pose for pose in poses if pose[6] == "0" and any(
            first < int(pose[0]) <= last for first, last in hold_intervals)]
        if not held or any(p[1] != "BOTH_CHOKE3" or p[4] != p[1] or p[3] != p[5] or p[7] != "0" for p in held):
            raise RuntimeError("Armed Grip victim lost the shared choke frame or lit his saber during the hold")
        if len({p[3] for p in held}) < 2:
            raise RuntimeError("Grip victim did not advance the choke animation")
        released_at = {int(t) for t in re.findall(r"^DUEL_GRIP_RELEASE t=(\d+) actor=desann target=luke ", trace, re.M)}
        resumed = re.search(r"^DUEL_GRIP_RECOVERED t=(\d+) actor=luke due=(\d+) torso=(\w+) legs=(\w+) choked=1", trace, re.M)
        if not resumed or int(resumed[2]) - 200 * rank not in released_at or not 0 <= int(resumed[1])-int(resumed[2]) <= 16:
            raise RuntimeError("Luke did not leave Grip recovery at the retail saber-wielder deadline")
        if any(clip.startswith("BOTH_CHOKE") for clip in resumed.groups()[2:]):
            raise RuntimeError(f"Luke retained a choke pose after recovery: {resumed[0]}")
        release_tick = int(resumed[2]) - 200 * rank
        recovery = [(int(t), torso, legs, int(due)) for t, torso, legs, due in re.findall(
            rf"^DUEL_GRIPPED_POSE t=(\d+) actor=luke torso=(\w+) .*?legs=(\w+) .*?recover={resumed[2]} blade=0 torsoDue=(\d+)", trace, re.M)]
        if not recovery or any(legs.startswith("BOTH_CHOKE") or not release_tick <= due <= int(resumed[2])
                               or (t < due) != torso.startswith("BOTH_CHOKE") for t, torso, legs, due in recovery):
            raise RuntimeError(f"Released Grip pose disagrees with the per-channel deadlines: {recovery[:3]}")
        cast_start = max(t for t in starts if t < release_tick)
        if not any(cast_start < int(p[0]) <= release_tick for p in held):
            raise RuntimeError("Recovery sample did not follow a sampled choke on the same cast")
        print(f"NPC Grip rank {rank}: {len(holds)} samples, {len(releases)} releases, "
              f"largest within-hold rise {max(rises):.2f}, horizontal displacement {max(lateral):.2f}")


def check_lightning_resistance(trace):
    dodges = set(re.findall(r"^JEDI_SHOT_DODGE t=(\d+) actor=luke ", trace, re.M))
    resists = set(re.findall(r"^JEDI_LIGHTNING_RESIST t=(\d+) caster=desann target=luke$", trace, re.M))
    poses = re.findall(r"^SABER_POSE t=(\d+) actor=luke .*?torso=BOTH_RESISTPUSH frame=\d+ start=(\d+) ", trace, re.M)
    hits = set(re.findall(r"^JEDI_LIGHTNING_HIT t=(\d+) caster=desann target=luke ", trace, re.M))
    if hits & resists:
        raise RuntimeError("A resisted Desann Lightning tick also applied a damage roll to Luke")
    for tick, start in poses:
        if start in resists and start in dodges and int(tick) >= int(start):
            print(f"Luke dodged and resisted Desann's Lightning at {start} ms, posed at {tick} ms")
            return
    raise RuntimeError("No narrow Lightning dodge and resistance with a matching Luke pose")


def check_npc_lightning(trace, rank):
    for torso, legs in re.findall(r"^SABER_POSE .*? actor=desann .*?torso=(BOTH_FORCELIGHTNING\w*) .*? legs=(\w+)", trace, re.M):
        if torso == legs:
            raise RuntimeError(f"NPC Lightning replaced the leg animation with {torso}")
    starts = [int(tick) for tick in re.findall(
        r"^DUEL_FORCE t=(\d+) actor=desann rule=combat_distance request=force_lightning_level started=1 ", trace, re.M)]
    poses = [(int(tick), clip, int(frame), int(end)) for tick, clip, frame, end in re.findall(
        r"^SABER_POSE t=(\d+) actor=desann move=\d+ torso=(\w+) frame=(\d+) start=-?\d+ end=(-?\d+)", trace, re.M)]
    for start, next_start in zip(starts, starts[1:] + [float("inf")]):
        cast = [p for p in poses if start <= p[0] < next_start]
        if not cast:
            continue
        if rank == 1:
            burst = [p for p in cast if p[1] == "BOTH_FORCELIGHTNING"]
            if any(p[1].startswith("BOTH_FORCELIGHTNING_") for p in cast):
                raise RuntimeError("Short NPC Lightning burst played a sustained-cast clip")
            if burst and burst[-1][0] >= burst[0][3] - 16 and len({p[2] for p in burst}) > 1:
                print(f"Desann rank {rank}: short burst {start}â€“{burst[0][3]} ms")
                return
        else:
            startup = next((p for p in cast if p[1] == "BOTH_FORCELIGHTNING_START"), None)
            hold = next((p for p in cast if p[1] == "BOTH_FORCELIGHTNING_HOLD"), None)
            release = next((p for p in cast if p[1] == "BOTH_FORCELIGHTNING_RELEASE"), None)
            if startup and hold and hold[0] < startup[3]:
                raise RuntimeError("NPC Lightning advanced before its startup animation ended")
            if startup and hold and release and startup[0] < hold[0] < release[0]:
                print(f"Desann rank {rank}: start {startup[0]}, hold {hold[0]}, release {release[0]} ms")
                return
    raise RuntimeError(f"No complete rank-{rank} NPC Lightning sequence observed in {len(starts)} casts")


def check_attack_voices(trace, stage):
    played = 0
    decisions = {(tick, actor) for tick, actor in re.findall(
        r"^DUEL_DECIDE t=(\d+) actor=(\w+) request=[123] ", trace, re.M)}
    for tick, actor, variant, duration, until in re.findall(
            r"^JEDI_ATTACK_VOICE t=(\d+) actor=(\w+) event=([123]) health=\d+ style=\d+ sound=(\d+) until=(\d+)$",
            trace, re.M):
        if (tick, actor) not in decisions or actor == "luke" or int(until) != int(tick) + 1000:
            raise RuntimeError(f"Invalid attack speech for {actor} at {tick}")
        declaration = (stage / "def" / f"{actor}.def").read_text()
        profile = re.search(r'"voice_profile"\s+"([^"]+)"', declaration)[1]
        folder = stage / "sound/jk2/chars" / profile / "misc"
        sample = folder / f"combat{variant}.wav"
        if not sample.is_file():
            sample = folder / "combat1.wav"
        expected = 0
        if sample.is_file():
            with wave.open(str(sample)) as sound:
                expected = 1000 * sound.getnframes() / sound.getframerate()
        if abs(int(duration) - expected) > 2:
            raise RuntimeError(f"{actor} combat{variant} lasted {duration} ms, expected {expected:.1f}")
        played += int(duration) > 0
        print(f"Attack speech at {tick}: {actor} event {variant}, playback {duration} ms")
    return played


def check_hilt_deflection_voices(trace, voices):
    slaps = {(tick, defender) for tick, defender in re.findall(
        r"^DUEL_HILT_DROP t=(\d+) actor=\w+ target=(\w+)$", trace, re.M)}
    for tick, actor, variant, duration, until in re.findall(
            r"^JEDI_DEFLECT_VOICE t=(\d+) actor=(\w+) event=([123]) sound=(\d+) until=(\d+)$", trace, re.M):
        if (tick, actor) not in slaps:
            continue
        if int(until) != int(tick) + 3000:
            raise RuntimeError(f"Incorrect speech deadline for {actor}'s hilt deflection at {tick}")
        if int(duration):
            sample = voices / actor / "misc" / f"deflect{variant}.wav"
            if not sample.is_file():
                sample = voices / actor / "misc" / "deflect1.wav"
            with wave.open(str(sample)) as sound:
                expected = 1000 * sound.getnframes() / sound.getframerate()
            if abs(int(duration) - expected) > 2:
                raise RuntimeError(f"{actor} deflect{variant} lasted {duration} ms, expected {expected:.1f}")
        print(f"Hilt deflection at {tick}: {actor} event {variant}, playback {duration} ms, deadline {until}")


def report_deflections(trace):
    bindings = {
        (actor, move, tick): (float(rate), int(end))
        for actor, move, rate, tick, end in re.findall(
            r"^SABER_BIND actor=(\w+) move=(\d+) clip=\w+ .*? rate=([\d.]+) start=(\d+) end=(\d+) event=blade_contact$",
            trace, re.M)
    }
    decisions = re.findall(r"^DUEL_GLANCE t=(\d+) actor=(\w+) .*? move=(\d+)$", trace, re.M)
    accepted = set(re.findall(
        r"^DUEL_DEFLECTION t=(\d+) actor=(\w+) cut=\d+ recoil=(\d+) bound=1$", trace, re.M))
    for tick, actor, move in accepted:
        if (actor, move, tick) not in bindings:
            raise RuntimeError(f"{actor} accepted recoil {move} at {tick} without binding its clip")
        rate, end = bindings[actor, move, tick]
        if rate == 1.0 and end <= int(tick):
            raise RuntimeError(f"{actor}'s normal-speed recoil {move} had no playback time at {tick}")
    played = sum(decision in accepted for decision in decisions)
    print(f"Glancing blade deflections: {len(decisions)} selected, {played} bound on contact")


def check_single_frame_recoil(trace):
    binding = re.search(r"^SABER_BIND actor=(\w+) move=(\d+) clip=(BOTH_D1_[TB][RL]___) .* rate=1.000 start=(\d+) end=(\d+) event=blade_contact$", trace, re.M)
    if not binding:
        raise RuntimeError("No normal-speed single-frame deflection was observed")
    actor, move, clip, start, end = binding.groups()
    # Retail _humanoid/animation.cfg uses 20 FPS for bottom left, 30 for the other diagonals.
    expected = 50 if clip == "BOTH_D1_BL___" else 34
    if int(end) - int(start) != expected:
        raise RuntimeError(f"{clip} lasted {int(end) - int(start)} ms, expected {expected}")
    poses = re.findall(rf"^SABER_POSE t=(\d+) actor={actor} move={move} torso={clip} frame=\d+ start={start} ", trace, re.M)
    if not any(int(start) < int(t) < int(end) for t in poses):
        raise RuntimeError(f"No post-contact pose held {clip} between {start} and {end}")
    print(f"{actor} held {clip} from {start} to {end} ms, pose samples {poses}")


def check_parry_fall(trace, actor, tick):
    phases = [(clip, int(start), int(end)) for clip, end, start in re.findall(
        rf"^JKX_DUELIST {actor} (\w+) origin .*? end=(\d+) time=(\d+)$", trace, re.M)]
    for index, (clip, start, end) in enumerate(phases[:-1]):
        if start != int(tick) or clip not in ("BOTH_KNOCKDOWN1", "BOTH_KNOCKDOWN4"):
            continue
        getup, rise, ready = phases[index + 1]
        if "GETUP" not in getup or rise < end or ready <= rise:
            raise RuntimeError(f"{actor} replaced {clip} (due {end}) with {getup} at {rise}")
        fall_samples = re.findall(rf"^SABER_POSE t=(\d+) actor={actor} move=\d+ torso=(\w+) frame=\d+ "
                                  rf"start=\d+ end=-?\d+ legs=(\w+) ", trace, re.M)
        during = [(torso, legs) for stamp, torso, legs in fall_samples if start < int(stamp) < end]
        if not during or any(channels != (clip, clip) for channels in during):
            raise RuntimeError(f"{actor} lacked the full-body {clip} pose before {end}")
        if not any(next_start >= ready and next_clip.startswith("BOTH_A")
                   for next_clip, next_start, _ in phases[index + 2:]):
            raise RuntimeError(f"{actor} never attacked after {getup} (due {ready})")
        print(f"{actor} fell at {start}, got up at {rise}, and attacked after {ready} ms")
        return
    raise RuntimeError(f"Missing knockdown or recovery for {actor} at {tick}")


def check_held_disarm(trace, cause):
    if cause == "broken-guard":
        decision = re.search(r"^DUEL_BROKEN_GUARD_DISARM t=(\d+) attacker=luke .*defender=reborn .*released=1$", trace, re.M)
        family = "H1"
    else:
        decision = next((m for m in re.finditer(r"^DUEL_KNOCKAWAY t=(\d+) defender=luke .*attacker=reborn .*bound=1$", trace, re.M)
                         if re.search(rf"^DUEL_HELD_DISARM t={m[1]} actor=reborn ", trace, re.M)), None)
        family = "V1"
    if not decision:
        raise RuntimeError(f"Reborn never lost the saber on {cause}")
    released = re.search(rf"^DUEL_HELD_DISARM t=({decision[1]}) actor=reborn ", trace, re.M)
    if not released:
        raise RuntimeError("Missing same-tick physical release")
    recoil = re.search(rf"^SABER_BIND actor=reborn move=(\d+) clip=BOTH_{family}_\S+ "
                       rf".*start={released[1]} end=(\d+) event=blade_contact$", trace, re.M)
    flight = trace[released.end():]
    next_release = re.search(r"^DUEL_HELD_DISARM .*actor=reborn ", flight, re.M)
    if next_release:
        flight = flight[:next_release.start()]
    if re.search(rf"^DUEL_PARRY_FALL t={released[1]} actor=reborn .* disarm=1$", trace, re.M):
        if recoil or not re.search(r"^DUEL_(SABER_CATCH|HILT_RECOVER) .*actor=reborn\b", flight, re.M):
            raise RuntimeError("Disarmed Reborn retained a recoil or never retrieved the hilt")
        check_parry_fall(trace, "reborn", released[1])
        return
    if not recoil:
        raise RuntimeError("Missing Reborn recoil deadline at disarm")
    finished = re.search(rf"^DUEL_RECOVERY_END t=(\d+) actor=reborn move={recoil[1]} "
                         rf"end={recoil[2]} ", flight, re.M)
    recovered = re.search(r"^DUEL_(SABER_CATCH|HILT_RECOVER) t=(\d+) actor=reborn\b", flight, re.M)
    pain = re.search(rf"^JEDI_PAIN_BIND t=(\d+) actor=reborn previous={recoil[1]} end={recoil[2]} "
                     rf"parts=(?:both|torso) clip=(BOTH_PAIN\w+) .*prior=BOTH_{family}_\S+:{released[1]}$", flight, re.M)
    if pain and not finished and int(released[1]) <= int(pain[1]) < int(recoil[2]):
        hold = re.search(rf"^JEDI_PAIN_POSE t={pain[1]} actor=reborn selected={pain[2]} until=(\d+)$", flight, re.M)
        pull = re.search(r"^DUEL_HILT_PULL t=(\d+) actor=reborn ", flight, re.M)
        if not hold or not recovered or int(hold[1]) <= int(pain[1]) or int(recovered[2]) < int(pain[1]):
            raise RuntimeError("Missing pain recovery after an interrupted disarm")
        if int(recovered[2]) < int(hold[1]):
            # WP_SaberDrop marks the hilt returning immediately. WP_SaberThrow
            # checks hand proximity and clearance before processing pull input.
            catch = re.search(rf"^DUEL_CATCH_CHECK t={recovered[2]} actor=reborn distance=([\d.]+) "
                              r"startSolid=0 fraction=1\.0000 broken=0$", flight[:recovered.start()], re.M)
            if recovered[1] != "SABER_CATCH" or not catch or float(catch[1]) > 16:
                raise RuntimeError("Early recovery lacked an unobstructed catch at the hand")
            # Outcast requests TORSO_HANDRETRACT1, which has no frames in
            # _humanoid/animation.cfg. A catch alone cannot replace the pose.
            after = flight[recovered.end():]
            pose = re.search(r"^SABER_POSE t=(\d+) actor=reborn move=\d+ torso=(\w+) frame=\d+ start=(\d+)", after, re.M)
            replacement = re.search(r"^(?:SABER_BIND actor=reborn |JEDI_PAIN_BIND t=\d+ actor=reborn )", after, re.M)
            if pose and int(pose[1]) < int(hold[1]) and (not replacement or pose.start() < replacement.start()):
                if pose[2] != pain[2] or pose[3] != pain[1]:
                    raise RuntimeError("Passive catch replaced or restarted the interrupted fighter's pain pose")
        if pull and not int(hold[1]) <= int(pull[1]) <= int(recovered[2]):
            raise RuntimeError("Disarmed Reborn pulled the hilt during pain")
        print(f"Reborn recoil due {recoil[2]} interrupted by {pain[2]} at {pain[1]}; "
              f"pain deadline {hold[1]}, hilt recovered via {recovered[1]} at {recovered[2]} ms")
        return
    if not recovered or not finished or not int(recoil[2]) <= int(finished[1]) <= int(recovered[2]):
        raise RuntimeError("Reborn did not finish the recoil and recover the hilt in order")
    print(f"Reborn disarmed at {released[1]}, finished recoil at {finished[1]} "
          f"and recovered via {recovered[1]} at {recovered[2]} ms")


def report_held_fire(native_trace):
    suppressed = re.findall(r"^DUEL_ATTACK_SUPPRESSED t=(\d+) actor=tavion request=(\d+) water=0 dontFire=1$", native_trace, re.M)
    if not suppressed:
        raise RuntimeError("Tavion never requested a cut or counter while fire was disabled")
    for tick, request in suppressed:
        if f"DUEL_DECIDE t={tick} actor=tavion request=0 " not in native_trace:
            raise RuntimeError(f"Suppressed request {request} survived arbitration at {tick}")
    first = int(suppressed[0][0])
    for tick, request in re.findall(r"^DUEL_DECIDE t=(\d+) actor=tavion request=(\d+) ", native_trace, re.M):
        if int(tick) >= first and request != "0":
            raise RuntimeError(f"Tavion requested attack {request} after fire was disabled at {tick}")
    for clip, start in re.findall(r"^SABER_BIND actor=tavion .*?clip=(BOTH_A[1-5]_\w+) .*?start=(\d+) ", native_trace, re.M):
        if int(start) >= first:
            raise RuntimeError(f"Tavion played {clip} with fire disabled at {start}")
    print(f"Tavion attack requests suppressed: {suppressed}")


def report_attack_playback(trace):
    # A contact-selected recoil must have an intercepted blade on this tick.
    # A stagger deadline can still be active when an unrelated new cut starts.
    intersections = set()
    intercepted_pairs = set()
    emitted_pairs = set()
    for line in trace.splitlines():
        contact = re.match(r"SABER_INTERCEPT t=(\d+) attacker=(\S+) guard=(\S+) ", line)
        if contact:
            intersections.update((actor, contact[1]) for actor in contact.groups()[1:])
            intercepted_pairs.add((contact[1], frozenset(contact.groups()[1:])))
        clash = re.fullmatch(r"SABER_CLASH t=(\d+) attacker=(\S+) guard=(\S+)", line)
        if clash:
            pair = (clash[1], frozenset(clash.groups()[1:]))
            if pair not in intercepted_pairs or pair in emitted_pairs:
                raise RuntimeError(f"Unmatched or duplicate clash: {line}")
            emitted_pairs.add(pair)
        recoil = re.match(r"SABER_BIND actor=(\S+) move=\d+ clip=BOTH_B[1-5]_\w+ .*?start=(\d+) .*event=blade_contact$", line)
        if recoil and recoil.groups() not in intersections:
            raise RuntimeError(f"{recoil[1]} started attack recoil before a blade interception at {recoil[2]}")

    cleared = {(tick, attacker, victim) for tick, attacker, victim in re.findall(
        r"^SABER_CLEAR_DAMAGE t=(\d+) attacker=(\w+) victim=(\w+) ", trace, re.M)}
    damages = {(tick, attacker, victim) for attacker, victim, tick in re.findall(
        r"^JKX_DUELIST_HIT (\w+) (\w+) -?\d+ t=(\d+) damage=[1-9]", trace, re.M)}
    if re.search(r'^"g_saberRealisticCombat" is:"[01]"', trace, re.M):
        incoming = {}
        for tick, attacker, guard in re.findall(r"^SABER_INTERCEPT t=(\d+) attacker=(\w+) guard=(\w+) ", trace, re.M):
            incoming.setdefault((tick, guard), set()).add(attacker)
        for guard, tick in re.findall(
                r"^SABER_BIND actor=(\w+) move=\d+ clip=BOTH_(?:P1|K1)_\S+ .*?start=(\d+) .*event=blade_contact$",
                trace, re.M):
            attackers = incoming.get((tick, guard), set())
            if len(attackers) == 1 and (tick, next(iter(attackers)), guard) in damages:
                raise RuntimeError(f"{guard} took damage from the cut it parried at {tick}")
    if cleared & damages:
        raise RuntimeError(f"A parried cut still damaged its defender: {sorted(cleared & damages)[0]}")
    if cleared:
        print(f"Parries clearing accumulated victim damage: {len(cleared)}")

    held_ducks = {}
    released_ducks = 0
    for tick, actor, until, decision, replay, release, crouch, hull in re.findall(
            r"^JEDI_DUCK_BOUNDARY t=(\d+) actor=(\S+) until=(\d+) nextThink=(\d+) replay=([01]) "
            r"release=([01]) crouching=([01]) hull=([\d.]+)$", trace, re.M):
        tick, until, decision = int(tick), int(until), int(decision)
        if release == "1" and (tick <= until or replay == "1"):
            raise RuntimeError(f"{actor} released defensive crouch during the active command at {tick}")
        if until < tick < decision and replay == "1" and crouch == "1":
            held_ducks[actor, until] = float(hull)
        if (release == "1" and (actor, until) in held_ducks and tick >= decision and crouch == "0"
                and float(hull) > held_ducks[actor, until]):
            released_ducks += 1
    if released_ducks:
        print(f"Expired defensive crouches held until a decision, then measured standing: {released_ducks}")
    for decision in re.finditer(r"^JEDI_UNARMED_EVASION t=(\d+) actor=(\w+) acted=([01]) duckUntil=(\d+) move=\d+$",
                                trace, re.M):
        tick, actor, acted, until = decision.groups()
        duck = re.search(rf"^DUEL_DUCK t={tick} actor={actor} duration=(\d+) height=[-\d.]+ hull=([\d.]+)$", trace, re.M)
        if duck and (acted != "1" or int(until) != int(tick) + int(duck[1])):
            raise RuntimeError(f"{actor} crouched without a matching unarmed evasion decision at {tick}")
        if re.search(rf"^SABER_POSE t={tick} actor={actor} ", trace, re.M):
            raise RuntimeError(f"{actor} submitted a held blade during unarmed evasion at {tick}")
        if duck:
            print(f"{actor} ducked unarmed at {tick} ms, hull {duck[2]}, until {until}")
    contact_binds = {(actor, tick, move): clip for actor, move, clip, tick in re.findall(
        r"^SABER_BIND actor=(\S+) move=(\d+) clip=(\S+) .*?start=(\d+) end=\d+ event=blade_contact$", trace, re.M)}
    deflections = {}
    for tick, actor, recoil in re.findall(r"^DUEL_DEFLECTION t=(\d+) actor=(\w+) cut=\d+ recoil=(\d+) bound=1$", trace, re.M):
        if (actor, tick, recoil) in contact_binds:
            deflections.setdefault(tick, set()).add(actor)
    contact_guards = {(actor, tick, clip) for (actor, tick, _), clip in contact_binds.items()
                      if clip.startswith("BOTH_P1_") and deflections.get(tick, set()) - {actor}}
    knockaways = re.findall(r"^DUEL_KNOCKAWAY t=(\d+) defender=(\S+) move=(\d+) attacker=(\S+) "
                            r"cut=(\d+) recoil=(\d+) bound=([01])$", trace, re.M)
    for tick, defender, move, attacker, cut, recoil, bound in knockaways:
        if (bound != "1" or not contact_binds.get((defender, tick, move), "").startswith("BOTH_K1_")
                or not contact_binds.get((attacker, tick, recoil), "").startswith("BOTH_V1_")):
            raise RuntimeError(f"Knockaway at {tick} did not bind both retail poses for {defender} and {attacker}")
        if 11 <= int(cut) <= 17:
            pose = re.search(rf"^SABER_POSE t={tick} actor={attacker} move={cut} torso=(\S+) frame=(\d+) ", trace, re.M)
            if not pose or not re.search(rf"^SABER_INTERCEPT t={tick} attacker={attacker} guard={defender} ", trace, re.M):
                raise RuntimeError(f"Missing special-attack pose or blade interception for knockaway at {tick}")
            print(f"{defender} knocked aside {attacker}'s {pose[1]} on frame {pose[2]} at {tick} ms")
        contact_guards.add((defender, tick, contact_binds[defender, tick, move]))
    if knockaways:
        print(f"Confirmed {len(knockaways)} knockaways with same-tick defender and attacker animation bindings")
    power_clips = {"force_saber_throw_level": ("BOTH_SABERPULL",), "force_pull_level": ("BOTH_FORCEPULL",),
                   "force_lightning_level": ("BOTH_FORCELIGHTNING", "BOTH_FORCELIGHTNING_START")}
    started_powers = {(actor, tick, clip): power for tick, actor, power in re.findall(
        r"^DUEL_FORCE t=(\d+) actor=(\S+) rule=(?:combat_distance|gripped_enemy) request=(\S+) started=1 ", trace, re.M)
        for clip in power_clips.get(power, ())}
    force_casts = {(tick, actor, power) for tick, actor, power in re.findall(
        r"^DUEL_FORCE_START t=(\d+) actor=(\w+) power=(force_(?:push|pull)_level) ", trace, re.M)}
    # A later-thinking caster can interrupt a defender after its pose was sampled that tick.
    resist_poses = {(start, actor) for tick, actor, start in re.findall(
        r"^SABER_POSE t=(\d+) actor=(\w+) move=\d+ torso=BOTH_RESISTPUSH frame=\d+ start=(\d+) ", trace, re.M)
        if int(tick) - int(start) in (0, 16)}
    resisted_throws = {(actor, tick): caster for tick, actor, caster, pull in re.findall(
        r"^JEDI_THROW_RESIST t=(\d+) actor=(\w+) caster=(\w+) pull=([01]) ", trace, re.M)
        if (tick, actor) in resist_poses and (tick, caster, "force_pull_level" if pull == "1" else "force_push_level") in force_casts}
    for tick, actor, clip in re.findall(r"^JEDI_THROW_POSE t=(\d+) actor=(\w+) clip=(BOTH_FORCE(?:PUSH|PULL)) ", trace, re.M):
        power = "force_push_level" if clip == "BOTH_FORCEPUSH" else "force_pull_level"
        if (tick, actor, power) in force_casts:
            started_powers[actor, tick, clip] = power
    aerial_poses = {(actor, tick, torso) for tick, actor, torso, start, legs in re.findall(
        r"^SABER_POSE t=(\d+) actor=(\w+) move=\d+ torso=(BOTH_(?:ARIAL|CARTWHEEL)_(?:LEFT|RIGHT)) "
        r"frame=\d+ start=(\d+) end=\d+ legs=(\w+) ", trace, re.M) if legs == torso and start == tick}
    recoil_aerials = {(actor, tick, clip): move for tick, actor, move, clip, height in re.findall(
        r"^JEDI_AERIAL t=(\d+) actor=(\w+) previousMove=(\d+) clip=(\w+) height=([-\d.]+)$", trace, re.M)
        if float(height) <= -22 and (actor, tick, clip) in aerial_poses}
    recoil_moves = {(actor, tick, clip): move for (actor, tick, move), clip in contact_binds.items()
                    if clip.startswith("BOTH_B")}
    previous_bind = {}
    resist_starts = set()
    last_pose = {}
    chain_boundaries = 0
    recoil_end = {}
    pending_attack = {}
    completed_cuts = 0
    interrupted_cuts = 0
    unclassified_cuts = 0
    observed_cut = {}
    pose_samples = 0
    leg_evasions = {}
    throw_channels = {}
    throw_guard_binds = {}
    throw_deadlines = {}
    dodge_requests = {}
    lateral_samples = 0
    butterflies = {}
    butterfly_samples = 0
    spin_samples = 0
    flip_samples = 0
    takeoff_samples = 0
    jump_legs = {}
    landed_moving = {}
    landed_duck = {}
    wall_legs = {}
    wall_spin_samples = 0
    wall_stops = {}
    wall_attack_poses = {}
    accepted_pain = {(actor, int(tick), clip): int(until) for tick, actor, clip, until in re.findall(
        r"^JEDI_PAIN_POSE t=(\d+) actor=(\w+) selected=(BOTH_PAIN[23]) until=(\d+)$", trace, re.M)}
    for (actor, tick, clip), until in accepted_pain.items():
        # Both Reborn pain clips in the retail humanoid table have 19 frames at 20 fps.
        if actor == "reborn" and until - tick != 950:
            raise RuntimeError(f"{actor} {clip} pain decision delay was {until - tick} ms, expected 950")
    legs_only_pain = {}
    landings = {(actor, stamp, clip) for stamp, actor, clip in re.findall(
        r"^DUEL_LANDING_FALL t=(\d+) actor=(\w+) jumper=\w+ clip=(BOTH_KNOCKDOWN[134])$", trace, re.M)}
    # PM_SpinningSaberAnim's transitions on all styles, plus the fast-style set.
    spins = {"BR__L", "BR_BL", "_R_BL", "_L_BR", "BL_BR", "BL__R"}
    fast_spins = {"_R__L", "TR_BL", "BR_TL", "TL_BR", "_L__R", "BL_TR"}
    def resumed_gait(actor, legs):
        # PM_Footsteps checks the current leg clip. A moving landing can yield to gait
        # after a leg-only jump while the original torso binding keeps playing.
        crouch = landed_duck.get(actor)
        if crouch and crouch[0] == previous_bind.get(actor) and last_pose[actor][0] < crouch[1]:
            return legs in ("BOTH_CROUCH1", "BOTH_CROUCH1WALK", "BOTH_CROUCH1WALKBACK")
        return (actor in landed_moving and landed_moving[actor] == previous_bind.get(actor)
                and (legs in ("BOTH_RUNBACK1", "BOTH_WALKBACK1")
                     or re.fullmatch(r"(walk|run)(_(backwards|left|right))?", legs)))
    for line in trace.splitlines():
        resist = re.fullmatch(r"JEDI_RESIST_POSE t=(\d+) actor=(\w+) both=([01])", line)
        if resist:
            resist_starts.add((resist[2], resist[1]))
        resist_pose = re.match(r"SABER_POSE t=\d+ actor=(\w+) move=\d+ torso=BOTH_RESISTPUSH frame=\d+ "
                               r"start=(\d+) end=(\d+) ", line)
        if resist_pose and (resist_pose[1], resist_pose[2]) in resist_starts:
            actor, start, end = resist_pose.groups()
            previous_bind[actor] = ("BOTH_RESISTPUSH", int(start), int(end))
            resist_starts.remove((actor, start))
        flinch = re.match(r"JEDI_PAIN_BIND t=(\d+) actor=(\w+) previous=(\d+) end=(\d+) parts=(legs|both) "
                          r"clip=(BOTH_PAIN[23]) style=1 torso=(\w+:\d+) legs=(\w+):\d+ prior=(\w+:\d+)$", line)
        if line.startswith("JEDI_PAIN_BIND ") and not flinch:
            raise RuntimeError(f"Unexpected pain binding: {line}")
        if flinch:
            tick, actor, previous, deadline, parts, clip, torso, legs, prior = flinch.groups()
            now = int(tick)
            if legs != clip or (parts == "both" and torso.split(":")[0] != clip) or (parts == "legs" and prior != torso):
                raise RuntimeError(f"Wrong animation channels after pain: {line}")
            if (actor, now, clip) not in accepted_pain:
                raise RuntimeError(f"Pain binding has no accepted hit: {line}")
            if parts == "legs" and torso != f"{clip}:{now}":
                legs_only_pain[actor] = (clip, now, prior, accepted_pain[actor, now, clip])
            else:
                legs_only_pain.pop(actor, None)
            if parts == "both":
                if actor in pending_attack:
                    old_clip, end, _ = pending_attack.pop(actor)
                    if now < end:
                        if int(deadline) != end or previous_bind.get(actor, ("",))[0] != old_clip:
                            raise RuntimeError(f"Pain replaced a different swing than the one being measured: {line}")
                        interrupted_cuts += 1
                        print(f"{actor} {old_clip} -> {clip}: expected end {end}, replaced {now}, event pain ({parts})")
                    else:
                        completed_cuts += 1
                observed_cut.pop(actor, None)
                previous_bind.pop(actor, None)
                recoil_end.pop(actor, None)
            leg_evasions.pop(actor, None)
        damage = re.match(r"JKX_DUELIST_HIT \S+ \S+ (-?\d+) ", line)
        if damage and int(damage[1]) <= 0:
            break
        wall = re.match(r"DUEL_(?:WALL|WALL_RUN) t=(\d+) actor=(\w+) clip=(\w+) legsOnly=1 ", line)
        if wall:
            wall_legs[wall[2]] = (previous_bind.get(wall[2]), wall[3])
        takeoff = re.match(r"DUEL_TAKEOFF t=(\d+) actor=(\w+) clip=(\w+) both=0 ", line)
        if takeoff:
            landed_moving.pop(takeoff[2], None)
            landed_duck.pop(takeoff[2], None)
            jump_legs[takeoff[2]] = (previous_bind.get(takeoff[2]), takeoff[3])
        air_duck = re.fullmatch(r"DUEL_AIR_DUCK t=(\d+) actor=(\w+) from=(BOTH_JUMP\w+)", line)
        if air_duck and jump_legs.get(air_duck[2]) == (previous_bind.get(air_duck[2]), air_duck[3]):
            jump_legs[air_duck[2]] = (previous_bind.get(air_duck[2]), "BOTH_CROUCH1")
        landing = re.match(r"DUEL_LAND t=(\d+) actor=(\w+) from=(\w+) clip=(BOTH_(?:FORCE)?LAND(?:BACK|LEFT|RIGHT)?1)$", line)
        if landing and jump_legs.get(landing[2]) == (previous_bind.get(landing[2]), landing[3]):
            jump_legs[landing[2]] = (previous_bind.get(landing[2]), landing[4])
        gait = re.fullmatch(r"DUEL_LAND_MOVE t=(\d+) actor=(\w+) from=(\w+)", line)
        if gait and gait[2] in previous_bind and jump_legs.get(gait[2]) == (previous_bind[gait[2]], gait[3]):
            landed_moving[gait[2]] = previous_bind[gait[2]]
        crouch = re.fullmatch(r"DUEL_LAND_DUCK t=(\d+) actor=(\w+) from=(\w+) until=(\d+)", line)
        if crouch and crouch[2] in previous_bind and jump_legs.get(crouch[2]) == (previous_bind[crouch[2]], crouch[3]):
            landed_duck[crouch[2]] = (previous_bind[crouch[2]], int(crouch[4]))
        lost = re.match(r"DUEL_WALL_LOST t=(\d+) actor=(\w+) side=(-?1) fraction=([\d.]+) normalZ=([-\d.]+) end=(\d+)", line)
        if lost:
            stamp, actor, side, fraction, normal_z, end = lost.groups()
            if float(fraction) < 1 and float(normal_z) == 0:
                raise RuntimeError(f"{actor} abandoned a vertical wall still in range: {line}")
            if actor in pending_attack and int(stamp) < pending_attack[actor][1]:
                if int(end) != pending_attack[actor][1]:
                    raise RuntimeError(f"Wall stop has the wrong interrupted cut deadline: {line}")
            wall_stops[actor] = (int(stamp), "BOTH_WALL_RUN_LEFT_STOP" if side == "-1" else "BOTH_WALL_RUN_RIGHT_STOP")
        evasion = re.match(r"DUEL_EVASION t=(\d+) actor=(\S+) legs=(\w+) until=(\d+) torso=(\w+) move=(\d+)", line)
        if evasion:
            now, actor, legs, until, torso, move = evasion.groups()
            if not re.fullmatch(r"BOTH_(?:A[1-5]_[A-Z_]+|S[1-5]_S1[A-Z_]+)", torso) or int(until) <= int(now):
                raise RuntimeError(f"Leg-only evasion has no active saber cut or windup: {line}")
            leg_evasions[actor] = (int(now), int(until), torso, legs, int(move))
        replacement = re.match(r"SABER_REPLACE actor=(\S+) .*? end=(\d+) time=(\d+) event=(\S+)", line)
        if replacement and replacement[1] in leg_evasions and replacement[4] in ("blade_contact", "saber_lock"):
            del leg_evasions[replacement[1]]
        if replacement and replacement[1] in pending_attack:
            actor, expected_end, actual_start, event = replacement.groups()
            clip, end, _ = pending_attack[actor]
            if end != int(expected_end) or int(actual_start) >= end or event not in {"blade_contact", "jump_attack", "saber_lock"}:
                raise RuntimeError(f"Unexpected committed cut replacement: {line}")
            pending_attack[actor] = (clip, end, event)
            observed_cut.pop(actor, None)
        pose = re.match(r"SABER_POSE t=(\d+) actor=(\S+) move=\d+ torso=(\w+)", line)
        if pose:
            last_pose[pose[2]] = (int(pose[1]), pose[3])
            expected = wall_attack_poses.pop((pose[2], int(pose[1])), None)
            if expected and (pose[3] != expected[0] or f" legs={expected[1]} " not in line):
                raise RuntimeError(f"Wall attack expected torso/legs {expected}: {line}")
            if pose[2] in legs_only_pain:
                clip, tick, _, _ = legs_only_pain[pose[2]]
                if pose[3] == clip and f" start={tick} " in line and int(pose[1]) >= tick:
                    raise RuntimeError(f"{pose[2]}'s torso copied the leg-only pain from {tick}: {line}")
        binding = re.match(r"SABER_BIND actor=(\w+) .*?clip=(\w+) .*? start=(\d+) end=(\d+) event=(\w+)", line)
        if binding:
            actor, clip, start, end, event = binding.groups()
            if ((actor, start) in throw_channels and event == "predicted_guard"
                    and clip in ("BOTH_P1_S1_BL", "BOTH_P1_S1_BR") and " both=0 " in line):
                guard_move = re.search(r" move=(\d+) ", line)[1]
                throw_guard_binds[actor, start, guard_move] = clip
            prior, began, deadline = previous_bind.get(actor, ("", 0, 0))
            if prior in ("BOTH_WALL_RUN_LEFT_STOP", "BOTH_WALL_RUN_RIGHT_STOP") and event == "advance" and int(start) < deadline:
                # A wall stop does not set weaponTime. Torso-only attacks preserve the moving legs.
                wall_attack_poses[actor, int(start)] = (clip, clip if " both=1 " in line else prior)
            if prior.startswith(("BOTH_CARTWHEEL_", "BOTH_ARIAL_")) and event == "advance" and int(start) < deadline:
                raise RuntimeError(f"{actor} attacked before the end of {prior} at {deadline}")
            if event == "jump_attack" and actor in ("tavion", "luke", "desann", "reborn"):
                if not (re.fullmatch(r"BOTH_[AT][1-5]_[A-Z_]+", prior) and
                        0 <= int(start) - began < 500 and int(start) < deadline and
                        clip in ("BOTH_JUMPFLIPSTABDOWN", "BOTH_JUMPFLIPSLASHDOWN1", "BOTH_FORCELEAP2_T__B_")):
                    raise RuntimeError(f"{actor} started {clip} outside the jump-attack window of {prior}")
            if re.fullmatch(r"BOTH_[ST][1-5]_\w+", prior) and clip.startswith("BOTH_A") and event == "advance":
                if actor in leg_evasions:
                    deadline = max(deadline, leg_evasions[actor][1])
                if not 0 <= int(start) - deadline < 16:
                    raise RuntimeError(f"{actor} missed the first simulation tick for {prior} -> {clip}")
                sample, torso = last_pose.get(actor, (-1, ""))
                if deadline <= sample <= int(start) and torso not in (prior, clip):
                    raise RuntimeError(f"{actor} passed through {torso} at the boundary of {prior} -> {clip}")
                chain_boundaries += 1
            previous_bind[actor] = (clip, int(start), int(end))
            if actor in leg_evasions:
                if int(start) < leg_evasions[actor][1] and event not in ("blade_contact", "saber_lock"):
                    raise RuntimeError(f"{actor} started {clip} during a leg-only evasion")
                del leg_evasions[actor]
        resist = re.match(r"JEDI_THROW_RESIST t=(\d+) actor=(\w+) caster=(\w+) pull=[01] both=0 ", line)
        if resist:
            stamp, actor, caster = resist.groups()
            if actor in leg_evasions and resisted_throws.get((actor, stamp)) == caster:
                began, until, _, legs, _ = leg_evasions[actor]
                leg_evasions[actor] = (began, until, "BOTH_RESISTPUSH", legs, 1)
        if pose and pose[2] in leg_evasions:
            began, until, torso, legs, move = leg_evasions[pose[2]]
            if began <= int(pose[1]) < until:
                actual = re.search(r" move=(\d+) torso=(\w+).*? legs=(\w+)", line)
                if not actual or (int(actual[1]), actual[2], actual[3]) != (move, torso, legs):
                    raise RuntimeError(f"{pose[2]} lost its independent saber/leg pose: {line}")
                lateral_samples += 1
        hold = re.fullmatch(r"JEDI_THROW_HOLD t=(\d+) actor=(\w+) pull=([01]) speed=([01]) "
                            r"scale=([\d.]+) until=(\d+) animEnd=(-?\d+)", line)
        if hold:
            stamp, actor, pull, speed, scale, until, _ = hold.groups()
            duration = 200 if pull == "1" else 650
            if speed == "1":
                duration = int(duration * float(scale))
            if int(until) != int(stamp) + duration:
                raise RuntimeError(f"Wrong Force throw weapon deadline: {line}")
            throw_deadlines[actor] = int(until)
        dodge = re.fullmatch(r"DUEL_REQUEST t=(\d+) actor=(\w+) phase=3 move=0 event=0 clip=(BOTH_DODGE_\w+)", line)
        if dodge:
            dodge_requests[dodge[2], dodge[1]] = dodge[3]
        dodge_pose = re.match(r"SABER_POSE t=(\d+) actor=(\w+) move=1 torso=(BOTH_DODGE_\w+) frame=\d+ "
                              r"start=(\d+) end=(\d+) legs=(\w+) ", line)
        if dodge_pose:
            stamp, actor, torso, start, end, legs = dodge_pose.groups()
            if dodge_requests.pop((actor, stamp), None) == torso and start == stamp and legs == torso:
                # Jedi_SaberBlockGo replaces weaponTime with the accepted full-body dodge's torso timer.
                if int(stamp) < throw_deadlines.get(actor, 0):
                    throw_deadlines[actor] = int(end)
                previous_bind[actor] = (torso, int(start), int(end))
        recovery = re.match(r"DUEL_RECOVERY_END t=(\d+) actor=(\w+) move=1 ", line)
        if recovery and recovery[2] in throw_deadlines:
            if int(recovery[1]) < throw_deadlines.pop(recovery[2]):
                raise RuntimeError(f"Released Force throw recovery early: {line}")
        force_pose = re.fullmatch(r"JEDI_THROW_POSE t=(\d+) actor=(\w+) clip=(BOTH_FORCE(?:PUSH|PULL)) "
                                  r"torsoOnly=([01]) moving=([01]) ducked=([01]) down=([01])", line)
        if force_pose:
            stamp, actor, clip, torso_only, moving, ducked, down = force_pose.groups()
            if (torso_only == "1") != ("1" in (moving, ducked, down)):
                raise RuntimeError(f"Wrong Force throw channels: {line}")
            throw_channels[actor, stamp] = clip, torso_only
            if actor in leg_evasions and int(stamp) < leg_evasions[actor][1]:
                began, until, _, legs, _ = leg_evasions[actor]
                if torso_only == "1":
                    leg_evasions[actor] = (began, until, clip, legs, 1)
                else:
                    del leg_evasions[actor]
                print(f"{actor} started {clip} at {stamp} during {legs}, torso only={torso_only}")
        jump_guard = re.fullmatch(r"DUEL_JUMP_GUARD t=(\d+) actor=(\w+) forward=-?\d+ delay=\d+ jumped=[01] move=(\d+) accepted=1", line)
        if jump_guard:
            stamp, actor, move = jump_guard.groups()
            guard = throw_guard_binds.get((actor, stamp, move))
            if guard:
                original, torso_only = throw_channels[actor, stamp]
                throw_channels[actor, stamp] = original, torso_only, guard
        if pose and (pose[2], pose[1]) in throw_channels:
            clip, torso_only, *replacement = throw_channels[pose[2], pose[1]]
            legs = re.search(r" legs=(\w+)", line)[1]
            if pose[3] != (replacement[0] if replacement else clip) or (torso_only == "0" and legs != clip):
                raise RuntimeError(f"Force throw channels disagree with the playing pose: {line}")
        spin = re.search(r"actor=(?:luke|tavion|desann|reborn) move=\d+ torso=(BOTH_T([1-5])_([A-Z_]+)) frame=(\d+) "
                         r"start=-?\d+ end=(-?\d+) legs=(\w+) frame=(\d+)", line) if pose else None
        if spin and int(pose[1]) < int(spin[5]) and (spin[3] in spins or
                (spin[2] in ("1", "5") and spin[3] in fast_spins)):
            # Jedi_CheckFlipEvasions explicitly overrides the legs while weaponTime is active.
            # Match the exact requested wall clip and the same uninterrupted torso binding.
            wall_override = wall_legs.get(pose[2]) == (previous_bind.get(pose[2]), spin[6])
            if wall_override:
                wall_spin_samples += 1
            elif jump_legs.get(pose[2]) == (previous_bind.get(pose[2]), spin[6]) or resumed_gait(pose[2], spin[6]):
                takeoff_samples += 1
            elif spin[1] == spin[6] and spin[4] == spin[7]:
                spin_samples += 1
            elif pose[2] in legs_only_pain:
                clip, tick, torso, until = legs_only_pain[pose[2]]
                binding = re.search(r" move=1 torso=(\w+) frame=\d+ start=(\d+)", line)
                if (not binding or f"{binding[1]}:{binding[2]}" != torso or spin[6] != clip
                        or not tick <= int(pose[1]) < until):
                    raise RuntimeError(f"Spin channels disagree with the recorded leg-only pain: {line}")
            else:
                raise RuntimeError(f"Full-body saber spin diverged on torso and legs: {line}")
        if pose and pose[3] in ("BOTH_JUMPFLIPSTABDOWN", "BOTH_JUMPFLIPSLASHDOWN1", "BOTH_FORCELEAP2_T__B_"):
            frames = re.search(r"frame=(\d+) start=-?\d+ end=(-?\d+) legs=(\w+) frame=(\d+)", line)
            if frames and int(pose[1]) < int(frames[2]):
                if pose[3] == frames[3] and frames[1] == frames[4]:
                    flip_samples += 1
                elif jump_legs.get(pose[2]) == (previous_bind.get(pose[2]), frames[3]):
                    takeoff_samples += 1
                elif resumed_gait(pose[2], frames[3]):
                    takeoff_samples += 1
                else:
                    raise RuntimeError(f"Flip attack diverged on torso and legs: {line}")
        if pose and pose[2] in butterflies:
            expected, deadline = butterflies[pose[2]]
            if int(pose[1]) < deadline:
                frames = re.search(r"torso=(\w+) frame=(\d+).*?legs=(\w+) frame=(\d+)", line)
                if not frames or frames[1] != expected or frames[3] != expected or frames[2] != frames[4]:
                    raise RuntimeError(f"{pose[2]} lost its butterfly before {deadline}: {line}")
                butterfly_samples += 1
            else:
                del butterflies[pose[2]]
        if pose and pose[2] in observed_cut:
            end = pending_attack[pose[2]][1]
            if int(pose[1]) < end:
                pose_samples += 1
                if pose[3].casefold() != observed_cut[pose[2]].casefold():
                    raise RuntimeError(f"{pose[2]} at {pose[1]} expected {observed_cut[pose[2]]} through {end}, saw {pose[3]}")
        move = re.match(r"JKX_DUELIST (\S+) (\S+) origin .*? end=(-?\d+) time=(\d+)$", line)
        if not move:
            continue
        actor, clip, end, start = move.groups()
        wall_stop = wall_stops.get(actor) == (int(start), clip)
        if wall_stop:
            del wall_stops[actor]
            previous_bind[actor] = (clip, int(start), int(end))
        if (actor, start, clip) in landings:
            previous_bind[actor] = (clip, int(start), int(end))
        if clip in ("BOTH_ARIAL_LEFT", "BOTH_ARIAL_RIGHT", "BOTH_CARTWHEEL_LEFT", "BOTH_CARTWHEEL_RIGHT"):
            prior, _, deadline = previous_bind.get(actor, ("", 0, 0))
            # Jedi_CheckFlipEvasions preserves cuts and starts on the torso. A transition allows both channels.
            if re.fullmatch(r"BOTH_T[1-5]_\w+", prior):
                previous_bind[actor] = (clip, int(start), int(end))
        if clip in ("BOTH_BUTTERFLY_LEFT", "BOTH_BUTTERFLY_RIGHT"):
            prior, _, deadline = previous_bind.get(actor, ("", 0, 0))
            if int(start) < deadline:
                if re.fullmatch(r"BOTH_[AS][1-5]_\w+", prior):
                    raise RuntimeError(f"{actor} replaced an active cut or start {prior} with {clip} at {start}")
                if re.fullmatch(r"BOTH_T[1-5]_\w+", prior):
                    print(f"{actor} replaced {prior} (due {deadline}) with {clip} at {start} for low-blade evasion")
            previous_bind[actor] = (clip, int(start), int(end))
            butterflies[actor] = (clip, int(end))
        observed_cut.pop(actor, None)
        if actor in pending_attack:
            old_clip, end_time, contacted = pending_attack.pop(actor)
            if int(start) >= end_time:
                completed_cuts += 1
            elif ((actor, start, clip) in contact_guards and actor in legs_only_pain
                  and legs_only_pain[actor][2].split(":")[0] == old_clip
                  and legs_only_pain[actor][1] <= int(start) < legs_only_pain[actor][3]
                  and last_pose.get(actor) == (int(start), old_clip)):
                interrupted_cuts += 1
                print(f"{actor} {old_clip} -> {clip}: expected end {end_time}, replaced {start}, event blade contact after leg pain")
            elif clip == "BOTH_RESISTPUSH" and (actor, start) in resisted_throws:
                interrupted_cuts += 1
                print(f"{actor} {old_clip} -> {clip}: expected end {end_time}, replaced {start}, "
                      f"event resisted_throw caster={resisted_throws[actor, start]}")
            elif (actor, start, clip) in started_powers:
                interrupted_cuts += 1
                power = started_powers[actor, start, clip]
                print(f"{actor} {old_clip} -> {clip}: expected end {end_time}, replaced {start}, event {power}")
            elif (actor, start, clip) in landings:
                interrupted_cuts += 1
                print(f"{actor} {old_clip} -> {clip}: expected end {end_time}, replaced {start}, event actor_landing")
            elif wall_stop:
                interrupted_cuts += 1
                print(f"{actor} {old_clip} -> {clip}: expected end {end_time}, replaced {start}, event wall_lost")
            elif contacted:
                interrupted_cuts += 1
                print(f"{actor} {old_clip} -> {clip}: expected end {end_time}, replaced {start}, event {contacted}")
            else:
                unclassified_cuts += 1
                print(f"{actor} {old_clip} -> {clip}: expected end {end_time}, replaced {start}, no logged cause")
        recoil_deadline, recoil_move = recoil_end.pop(actor, (0, None))
        if int(start) < recoil_deadline:
            if not recoil_move or recoil_aerials.get((actor, start, clip)) != recoil_move:
                raise RuntimeError(f"{actor} began {clip} before its attack recoil ended")
            print(f"{actor} left recoil {recoil_move} for {clip} at {start}, due {recoil_deadline}, event low_blade_evasion")
        if re.fullmatch(r"BOTH_B[1-5]_[A-Z_]+", clip):
            recoil_end[actor] = (int(end), recoil_moves.get((actor, start, clip)))
        if re.fullmatch(r"BOTH_A[1-5]_[A-Z_]+", clip):
            pending_attack[actor] = (clip, int(end), None)
            observed_cut[actor] = clip
    print(f"Ordinary cuts followed by another move: {completed_cuts} reached end, "
          f"{interrupted_cuts} replaced early by a logged event, {unclassified_cuts} unclassified")
    print(f"Committed torso samples matching the requested cut before its end or clash: {pose_samples}")
    print(f"Full-body spin samples with matching torso and leg frames: {spin_samples}")
    print(f"Spin samples with an explicit leg-only wall maneuver: {wall_spin_samples}")
    print(f"Spin or flip samples with an explicit leg-only takeoff: {takeoff_samples}")
    print(f"Independent torso and lateral evasion samples: {lateral_samples}")
    print(f"Full-body butterfly samples with matching torso and leg frames: {butterfly_samples}")
    print(f"Full-body jump attack samples with matching torso and leg frames: {flip_samples}")
    print(f"Windup or transition to cut on the first eligible tick: {chain_boundaries}")
    if wall_attack_poses:
        raise RuntimeError(f"Missing wall attack pose samples: {wall_attack_poses}")
    if unclassified_cuts:
        raise RuntimeError("Unclassified early saber cut replacement")


def check_blade_length(trace, actor, expected):
    # TracePose prints world coordinates to hundredths, after clipping against solids.
    samples = []
    for base, tip in re.findall(rf"^SABER_POSE .*? actor={actor} .*? base=([^\r\n=]+) tip=([^\r\n]+)$", trace, re.M):
        samples.append(math.dist(tuple(map(float, base.split())), tuple(map(float, tip.split()))))
    if not samples or abs(max(samples) - expected) > 0.02:
        raise RuntimeError(f"{actor} maximum sampled blade length {max(samples, default=None)}, expected {expected}")
    print(f"{actor} maximum blade length {max(samples):.2f} across {len(samples)} poses")


def blade_intervals(trace, retail):
    """Measure blade turn between two authored torso frames of the same ordinary cut."""
    prefix = "DUEL_POSE" if retail else "SABER_POSE"
    number = r"(-?[0-9.]+)"
    vector = " ".join([number] * 3)
    samples = {}
    intervals = {}
    for line in trace.splitlines():
        pose = re.search(rf"{prefix} t=(\d+) actor=(\w+) move=(\d+) torso=(\w+) frame=([0-9.]+)(?: range=(\d+),\d+)?", line)
        if not pose:
            continue
        t, actor, move, clip, frame, first = pose.groups()
        if actor == "player1":
            actor = "player"
        if actor not in ("luke", "tavion", "desann", "reborn", "player"):
            continue
        prev = samples.get(actor)
        if not re.fullmatch(r"BOTH_A[1-5]_[A-Z_]+", clip):
            samples.pop(actor, None)
            continue
        coords = re.search(rf"base={vector} tip={vector}", line)
        if not coords:
            continue
        values = tuple(map(float, coords.groups()))
        direction = tuple(values[i + 3] - values[i] for i in range(3))
        length = math.hypot(*direction)
        if length < 1:
            continue
        direction = tuple(x / length for x in direction)
        frame = math.floor(float(frame) - int(first)) + 1 if retail else int(frame)
        t = int(t)
        if not prev or prev[0] != (move, clip) or frame < prev[1]:
            prev = ((move, clip), frame, {})
        frames = prev[2]
        if frame not in frames:
            for earlier, (oldtime, axis) in frames.items():
                if frame - earlier < 3:
                    continue
                dot = max(-1, min(1, sum(x*y for x, y in zip(direction, axis))))
                intervals.setdefault((actor, clip, earlier, frame), []).append(
                    (t - oldtime, math.degrees(math.acos(dot))))
            frames[frame] = (t, direction)
        samples[actor] = ((move, clip), frame, frames)
    return intervals


def report_running_cut_phase(reference, native):
    """Compare blade elevation only where both logs sampled the same authored phase."""
    samples = []
    for trace, retail in ((reference, True), (native, False)):
        phases = {}
        timing = r"range=(\d+),\d+ rate=[\d.]+" if retail else r"start=(\d+) end=(\d+)"
        pattern = (r"(?:DUEL|SABER)_POSE t=(\d+) actor=player1? move=10 torso=BOTH_A2_T__B_ "
                   rf"frame=([\d.]+) {timing} legs=BOTH_RUN2? .*?base=([\d. -]+) tip=([\d. -]+)$")
        for match in re.finditer(pattern, trace, re.M):
            values = match.groups()
            if retail:
                phase = float(values[1]) - int(values[2]) + 1
            else:
                # The 11-frame non-looping MD5 spans ten intervals from start to end.
                tick, frame, start, end = map(int, values[:4])
                phase = 1 + 10 * (tick - start) / (end - start)
                if not math.isclose(phase, 11) and math.floor(phase) != frame:
                    raise RuntimeError(f"Overhead cut phase {phase} disagrees with native frame {frame}")
            delta = [b - a for a, b in zip(map(float, values[-2].split()), map(float, values[-1].split()))]
            if math.hypot(*delta) > 1:
                phases.setdefault(round(phase, 2), []).append(math.degrees(math.atan2(delta[2], math.hypot(*delta[:2]))))
        samples.append(phases)
    retail, native = samples
    shared = sorted(retail.keys() & native.keys())
    if not shared:
        print("Running cut: no coincident fractional frame recorded")
    for phase in shared:
        print(f"Running cut at frame {phase:.2f}, blade elevation in degrees: "
              f"OpenJK2 {[round(a, 1) for a in retail[phase]]}, JKX {[round(a, 1) for a in native[phase]]}")


def report_matched_blades(reference, native):
    retail = blade_intervals(reference, True)
    staged = blade_intervals(native, False)
    for actor in sorted({key[0] for key in retail} & {key[0] for key in staged}):
        shared = [key for key in retail.keys() & staged.keys() if key[0] == actor]
        if not shared:
            print(f"{actor}: no shared authored frame interval available")
            continue
        key = max(sorted(shared), key=lambda k: (k[3]-k[2], min(len(staged[k]), len(retail[k]))))
        def describe(observations):
            return ", ".join(f"{time} ms/{angle:.1f} deg" for time, angle in observations)
        print(f"{actor} {key[1]} frames {key[2]}-{key[3]}, elapsed and blade turn: "
              f"OpenJK2 [{describe(retail[key])}], JKX [{describe(staged[key])}]")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--openjo", type=Path)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--check-swing-audio", action="store_true", help="verify style-specific sounds for the player and Tavion or for Desann in a spectator battle")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--from-spawn", action="store_true",
                        help="play from the authored Pit spawn and loadout without repositioning Kyle")
    parser.add_argument("--engage-tavion", action="store_true", help="aim movement and player swings at Tavion from the authored start and require damaging contact")
    parser.add_argument("--trace-pose", action="store_true", help="log joint matrices for offline saber mesh comparisons")
    parser.add_argument("--running-cut", action="store_true", help="sample a medium overhead cut on running legs from the left of Pit spawn")
    parser.add_argument("--check-shielded-contact", action="store_true", help="check Tavion's saber damage against the player's partial shields on the safe-left route")
    parser.add_argument("--check-torso-power", action="store_true", help="compare unboosted safe-left sweeps with the local retail animation enum")
    parser.add_argument("--check-neutral-aim", action="store_true", help="compare neutral medium cuts with and without target selection on the saved Pit floor")
    parser.add_argument("--desann-guard", action="store_true", help="face a normally fighting Desann from the wounded Pit checkpoint")
    parser.add_argument("--wound-timing", action="store_true", help="delay the fast cut from a shared pre-clash Pit checkpoint")
    parser.add_argument("--wound-directions", action="store_true", help="vary the direction of the cut at the wounded fast- or medium-style clash")
    parser.add_argument("--require-wounded-lock", action="store_true", help="require a paired lock to resolve while the player is alive at 25 HP or less")
    wounded_lock = parser.add_mutually_exclusive_group()
    wounded_lock.add_argument("--wounded-disarm", nargs="?", const="recover", choices=("recover", "death", "evade"),
                        help="replay a medium-style Tavion disarm through hilt recovery or a lethal follow-up")
    wounded_lock.add_argument("--wounded-lock-push", dest="wounded_disarm", action="store_const", const="push",
                              help="verify Tavion breaking a natural lock with Force push through save/load")
    parser.add_argument("--replay-wound", action="store_true", help="compare player input timings from the isolated naturally wounded Pit checkpoint")
    parser.add_argument("--reload-player-pain", action="store_true", help="compare a partly played saber wound before and after loading")
    parser.add_argument("--wound-movement", action="store_true", help="apply controlled standing and running saber wounds on the upper Pit floor")
    parser.add_argument("--check-player-pain", action="store_true",
                        help="require a saber wound to play through its final torso frame and release during the player exchange")
    parser.add_argument("--wound-rest", type=int, default=0, metavar="TICKS",
                        help="wait this many simulation ticks before the first attack in each wounded input trial")
    parser.add_argument("--wound-cut-pulse", type=int, metavar="INDEX",
                        help="change one zero-based attack pulse in seven directions from the same wounded checkpoint")
    parser.add_argument("--wounded-checkpoint", action="store_true", help="save the first live player at 25 HP or less during the Pit fight and replay from that wound")
    parser.add_argument("--tap-attacks", action="store_true", help="use short repeated attack presses throughout the safe-left Pit fight, including locks")
    parser.add_argument("--lateral-cuts", action="store_true", help="approach on foot and alternate left and right attacks with released input between cuts")
    mode.add_argument("--spectator", action="store_true", help="watch Luke fight Tavion with Kyle untargetable")
    placements = {"near": (795, -1092), "bridge": (706, -1092), "flank": (810, -1250), "walkway": (751, -1092),
                  "ranged": (825, -1359)}
    mode.add_argument("--battle", choices=placements, help="run a full Pit duel from the selected Luke placement")
    parser.add_argument("--require-rear", action="store_true", help="require a rear attack to start on both animation channels in a native battle")
    parser.add_argument("--second-opponent", action="store_true", help="place a second Jedi behind Tavion for a rear-target trace")
    parser.add_argument("--chase-voice", action="store_true",
                        help="hold a visible opponent at long range and check the retail numbered chase sample")
    parser.add_argument("--player-jump-attack", action="store_true", help="jump forward during a strong-style attack start on the safe-left Pit route")
    parser.add_argument("--retail-leap-gravity", action="store_true",
                        help="compare the upper-floor leap at Pit's retail world gravity after the approach")
    parser.add_argument("--locked-jump-attack", action="store_true", help="repeat the player jump-attack inputs with scripted weapons locked")
    parser.add_argument("--player-lunge", action="store_true", help="perform fast-style crouch lunges on the authored left approach to Tavion")
    parser.add_argument("--require-lunge", action="store_true", help="check grounded lunge travel and recovery in a native battle")
    parser.add_argument("--taunt-approach", action="store_true", help="start Luke mid-taunt and check his next close-range attack request")
    parser.add_argument("--landing-voice", choices=("ready", "busy"), help="exercise pushed speech eligibility during the support landing")
    parser.add_argument("--cross-throws", action="store_true", help="throw the player saber across Desann's airborne saber")
    parser.add_argument("--flight-missiles", action="store_true", help="fire direct and explosive projectiles across a lit returning saber")
    parser.add_argument("--throw-owner-death", action="store_true", help="kill Desann during a real throw and observe his extinguished hilt settle and expire")
    parser.add_argument("--return-victim", nargs="?", const="jan", choices=("jan", "reborn"),
                        help="place a grounded gunner or wounded saber wielder across Desann's returning rank-two saber")
    parser.add_argument("--flight-realism", type=int, choices=range(4),
                        help="check Desann's outgoing and returning damage rates against a grounded gunner")
    parser.add_argument("--wrist-wall", action="store_true", help="test a close saber return with the caster wrist obstructed")
    parser.add_argument("--return-wall", nargs="?", const="solid", choices=("solid", "brush", "glass"), help="move a solid behind an outbound saber in the ranged Desann fixture")
    parser.add_argument("--exhaust-return", action="store_true", help="keep the return path blocked until all 300 solid impacts are consumed")
    parser.add_argument("--require-throw-tracking", action="store_true", help="require a measured rank-three homing distance in a Jedi footwork decision")
    parser.add_argument("--throw-alternate", choices=("clear", "covered", "body-visible", "head-visible", "gunner"),
                        help="introduce a second enemy after Desann throws and check homing with optional cover")
    parser.add_argument("--hilt-recovery", choices=("clear", "blocked", "airborne", "reload", "follower", "ledge"), help="qualify a boss slapping a thrown saber down in the ranged encounter")
    parser.add_argument("--require-catch", action="store_true", help="require a live NPC saber return in a native battle")
    parser.add_argument("--reload-flight-audio", action="store_true", help="reload Desann during his sustained rank-two throw")
    parser.add_argument("--reload-throw", action="store_true", help="save and restore Luke's throw during his Grip counter")
    parser.add_argument("--require-force-during-throw", action="store_true",
                        help="require one fighter to throw, start another Force action, then catch the same saber")
    parser.add_argument("--walkway-edge", action="store_true", help="start Tavion on the walkway lip and require re-engagement after a trade")
    parser.add_argument("--separate-after-trade", action="store_true",
                        help="controlled walkway test: place the wounded fighters across the ledge once")
    parser.add_argument("--actor-landing", action="store_true", help="place Luke just above Tavion and verify his jump off a grounded actor")
    parser.add_argument("--lost-walkway", action="store_true",
                        help="reproduce the two grounded positions from the five-minute walkway timeout after a trade")
    parser.add_argument("--parry-fall", action="store_true", help="observe strong-style guard knockdown and recovery")
    parser.add_argument("--held-disarm", nargs="?", const="knockaway", choices=("knockaway", "broken-guard"),
                        help="give Luke and Reborn extra health and observe a specific disarm and recovery")
    parser.add_argument("--check-blade-length", action="store_true", help="measure fully extended blades in a native fight")
    parser.add_argument("--rank-style", choices=("civilian", "crewman", "ensign", "ltjg", "lt"),
                        help="check Reborn cut selection with a different retail rank on the same actor definition")
    parser.add_argument("--boss-class", choices=("tavion", "desann"),
                        help="check the boss class overrides the Reborn's rank when selecting a saber style")
    parser.add_argument("--defender-leg-pose", choices=("BOTH_ROLL_F", "BOTH_KNOCKDOWN1", "BOTH_GETUP1"),
                        help="test full-body dodge exclusion during an independently bound leg pose")
    parser.add_argument("--busy-guard", action="store_true", help="pose a long Reborn torso clip while Luke attacks and verify the busy defense")
    parser.add_argument("--weak-guard", action="store_true", help="observe a medium cut breaking Reborn's low defense")
    parser.add_argument("--single-frame-recoil", action="store_true", help="measure a fast-style one-frame deflection from actual blade contact")
    parser.add_argument("--duck-landing", action="store_true", help="check the leg pose after landing with an active defensive crouch")
    parser.add_argument("--injured-chase", action="store_true", help="start Tavion at 29 health above Luke on the bridge")
    parser.add_argument("--overlap-path", action="store_true", help="test initial overlap during a Pit pursuit")
    parser.add_argument("--wall-lane", action="store_true",
                        help="add two solid side walls to the native walkway fight for wall-running diagnostics")
    parser.add_argument("--wall-chase", choices=("boundary", "eligible", "waist", "feet"),
                        help="present a grounded target behind cover during Luke's actual wall run")
    parser.add_argument("--compare-combat-log", type=Path, help="compare decision events with a saved log of the same native Pit battle")
    parser.add_argument("--require-library-moves", action="store_true",
                        help="require both duelists to bind a named Outcast move during a native battle")
    parser.add_argument("--battle-limit", type=int, default=300, help="game seconds before reporting an unfinished fight")
    parser.add_argument("--trial", type=int, choices=(1, 2, 3), help="retain separate evidence for repeated battles")
    parser.add_argument("--skill", type=int, choices=(0, 1, 2), default=1)
    parser.add_argument("--style", type=int, choices=(1, 2, 3), help="Kyle's stance for the authored Pit start")
    parser.add_argument("--player-speed", type=int, nargs="?", const=2, choices=(1, 2, 3), help="activate Force Speed during the authored Pit exchange")
    parser.add_argument("--player-grip", type=int, choices=(1, 2, 3),
                        help="grant this Grip rank and aim the actual input at Tavion from the authored start")
    parser.add_argument("--player-lightning", action="store_true",
                        help="grant rank two and hold Force Lightning during the native authored-start defense check")
    parser.add_argument("--npc-lightning", type=int, choices=(1, 2, 3),
                        help="observe the specified Lightning rank in a controlled ranged Desann decision fixture")
    parser.add_argument("--require-lightning-resist", action="store_true",
                        help="require Luke's posed resistance to a confirmed narrow Lightning hit")
    parser.add_argument("--require-lightning-cone", action="store_true",
                        help="require Desann to hit an off-axis receiver while Luke resists the same tick")
    parser.add_argument("--npc-pull", type=int, choices=(0, 3),
                        help="check the duck and attack requests after a ranged Pull attempt at this rank")
    parser.add_argument("--protected-pull", action="store_true", help="check a falling protected bystander during Desann's Pull on Luke")
    parser.add_argument("--turn-grip", action="store_true", help="turn Desann during a held Grip and check Luke follows the changed bearing")
    parser.add_argument("--require-grip-voice", action="store_true", help="verify the numbered Desann Grip taunt against its retail sample duration")
    parser.add_argument("--require-pull-resist", nargs="?", const="running", choices=("running", "stationary"),
                        help="verify Luke's resistance pose and recovery after Desann's Pull")
    parser.add_argument("--require-choke-voice", action="store_true", help="check Luke's numbered pain sound while Desann holds him")
    parser.add_argument("--require-deflect-voice", action="store_true", help="check Tavion's Grip repulsion voice with combat chatter suppressed")
    parser.add_argument("--npc-grip", type=int, choices=(1, 2, 3),
                        help="observe Desann's Grip selection and Luke's resulting displacement in Pit")
    parser.add_argument("--clip-ffmpeg", type=Path, help="encode silent spectator footage at one frame per two 16 ms simulation steps")
    parser.add_argument("--opponent", choices=("tavion", "desann", "reborn", "shadowtrooper", "shadowtrooper2"), default="tavion")
    engine = parser.add_mutually_exclusive_group()
    engine.add_argument("--native-only", action="store_true", help="repeat the JKX half of an existing battle")
    engine.add_argument("--reference-only", action="store_true",
                        help="repeat an unfinished OpenJK2 battle and preserve the completed JKX run")
    parser.add_argument("--openjo-trace-module", type=Path,
                        help="instrumented OpenJK2 SP module built with openjo_duel_trace.patch")
    parser.add_argument("--held-hunt", action="store_true", help="hold Luke below the Pit bridge with chase and acrobatics disabled")
    parser.add_argument("--hold-reborn", action="store_true", help="verify a grounded Reborn cancels an ordinary evasion jump when chase is disabled")
    parser.add_argument("--hold-fire", action="store_true", help="verify Tavion can parry but cannot attack under SET_DONT_FIRE")
    parser.add_argument("--hold-throw", nargs="?", const=3, type=int, choices=(1, 2, 3),
                        help="toggle fire permission during Desann's ranged saber throw at the given rank")
    parser.add_argument("--sustain-throw", action="store_true", help="let Desann hold the rank-two throw until its retail timeout")
    parser.add_argument("--after-catch-disarm", action="store_true", help="check Desann's retained hilt orientation after turning and reloading")
    parser.add_argument("--impact-tick", action="store_true", help="intercept the outbound hilt on a blade damage tick")
    parser.add_argument("--flight-strafe", action="store_true", help="enable movement and a right strafe timer after launch")
    parser.add_argument("--attack-voice", action="store_true", help="check a wounded Reborn's numbered attack voice in a duel")
    args = parser.parse_args()
    if args.require_library_moves and not (args.battle and args.native_only):
        parser.error("--require-library-moves requires --native-only and --battle")

    if args.flight_realism is not None and (args.return_victim != "jan" or args.impact_tick or
                                           args.cross_throws or args.throw_owner_death or args.flight_missiles):
        parser.error("--flight-realism requires --return-victim jan without another contact fixture")
    if (args.impact_tick or args.return_victim or args.flight_missiles or args.cross_throws or args.throw_owner_death) and (args.hold_throw != 2 or args.sustain_throw or args.flight_strafe):
        parser.error("Flight contact fixtures require the ordinary --hold-throw 2 fixture")
    if args.reload_flight_audio and not args.sustain_throw:
        parser.error("--reload-flight-audio requires --sustain-throw and --hold-throw 2")
    if args.after_catch_disarm and (not args.sustain_throw or args.reload_flight_audio):
        parser.error("--after-catch-disarm requires the sustained throw with the battle clock")
    if args.sustain_throw and args.hold_throw != 2:
        parser.error("--sustain-throw requires --hold-throw 2")
    if args.flight_strafe and (args.hold_throw != 2 or args.sustain_throw):
        parser.error("--flight-strafe requires --hold-throw 2 without --sustain-throw")
    if args.hold_throw and not (args.native_only and args.battle == "ranged" and args.opponent == "desann"):
        parser.error("--hold-throw requires a native ranged Lukeâ€“Desann duel")
    if args.attack_voice and not (args.native_only and args.battle == "near" and args.opponent == "reborn"):
        parser.error("--attack-voice requires a native near Lukeâ€“Reborn duel")
    if args.hold_fire and not (args.native_only and args.battle == "near" and args.opponent == "tavion"):
        parser.error("--hold-fire requires a native near Lukeâ€“Tavion duel")
    if args.held_hunt and not (args.native_only and args.battle == "bridge" and args.opponent == "tavion"):
        parser.error("--held-hunt requires the native Luke-Tavion bridge encounter")
    if args.hold_reborn and not (args.native_only and args.battle == "near" and args.opponent == "reborn"):
        parser.error("--hold-reborn requires a native near Lukeâ€“Reborn duel")
    if args.throw_alternate and (args.chase_voice or args.npc_pull is not None or args.npc_lightning or args.npc_grip
                                 or args.hilt_recovery or args.wrist_wall or args.return_wall or not (
                                     args.native_only and args.opponent == "desann" and args.battle == "ranged")):
        parser.error("--throw-alternate requires a separate native ranged Desann battle")
    if args.chase_voice and not (args.native_only and args.battle == "ranged" and args.opponent in ("desann", "reborn")):
        parser.error("--chase-voice requires a native ranged Desann or Reborn trial")
    if args.locked_jump_attack and not args.player_jump_attack:
        parser.error("--locked-jump-attack requires --player-jump-attack")
    if args.retail_leap_gravity and (not args.player_jump_attack or args.locked_jump_attack):
        parser.error("--retail-leap-gravity requires an unlocked --player-jump-attack")
    if args.player_jump_attack and not (args.engage_tavion and args.style == 3 and not args.tap_attacks and not args.lateral_cuts):
        parser.error("--player-jump-attack requires --engage-tavion --style 3 and its own attack inputs")
    if args.player_lunge and not (args.engage_tavion and args.style == 1 and not args.tap_attacks and not args.lateral_cuts):
        parser.error("--player-lunge requires --engage-tavion --style 1 and its own attack inputs")
    if args.desann_guard and (not args.replay_wound or args.check_neutral_aim or args.wound_directions or args.require_wounded_lock or args.style):
        parser.error("--desann-guard requires the ordinary --replay-wound checkpoint with its saved style")
    if args.check_swing_audio and not (args.native_only and (
            (args.engage_tavion and args.style) or (args.battle and args.opponent == "desann"))):
        parser.error("--check-swing-audio requires a native styled player encounter or a Desann battle")
    if args.check_neutral_aim and not (args.replay_wound and args.style == 2 and not args.require_wounded_lock and not args.wound_directions):
        parser.error("--check-neutral-aim requires a medium-style wounded replay on its own")
    if args.wound_timing and not (args.replay_wound and args.style == 1 and not (args.wound_directions or args.require_wounded_lock or args.desann_guard or args.check_neutral_aim)):
        parser.error("--wound-timing requires --replay-wound --style 1 as the sole wound check")
    if args.wound_directions and not (args.replay_wound and args.style in (1, 2)):
        parser.error("--wound-directions requires --replay-wound and fast or medium style")
    if args.require_wounded_lock and not args.replay_wound:
        parser.error("--require-wounded-lock requires --replay-wound")
    separate_wound_trial = any((args.wound_timing, args.desann_guard, args.check_neutral_aim,
                                args.wounded_disarm, args.wound_directions))
    if args.wound_rest < 0 or (args.wound_rest and (not args.replay_wound or separate_wound_trial)):
        parser.error("--wound-rest requires a nonnegative delay and the ordinary wounded attack trials")
    if args.wound_cut_pulse is not None and (not args.replay_wound or separate_wound_trial or not 0 <= args.wound_cut_pulse < 22):
        parser.error("--wound-cut-pulse requires an ordinary wounded replay and a pulse from 0 to 21")
    if args.wounded_disarm and not (args.replay_wound and args.style == 2 and not any((
            args.check_neutral_aim, args.wound_directions, args.wound_timing, args.desann_guard))):
        parser.error("Wounded lock checks require a medium-style wounded replay")
    if args.wounded_checkpoint and args.replay_wound:
        parser.error("Choose checkpoint creation or replay")
    if (args.wounded_checkpoint or args.replay_wound) and not (args.engage_tavion and not args.tap_attacks and not args.clip_ffmpeg):
        parser.error("--wounded-checkpoint requires a normal aimed player exchange")
    if args.tap_attacks and (not args.engage_tavion or args.lateral_cuts or args.clip_ffmpeg or
                             args.player_grip or args.player_lightning or args.player_speed):
        parser.error("--tap-attacks requires --engage-tavion and uses its own melee input sequence")
    if args.lateral_cuts and not args.engage_tavion:
        parser.error("--lateral-cuts requires --engage-tavion")
    if args.check_shielded_contact and not (args.engage_tavion and args.style == 2 and args.skill == 1):
        parser.error("--check-shielded-contact requires --engage-tavion --style 2 --skill 1")
    if args.trace_pose and not args.engage_tavion:
        parser.error("--trace-pose requires --engage-tavion")
    if args.running_cut and (not args.from_spawn or args.engage_tavion or args.style != 2):
        parser.error("--running-cut requires --from-spawn --style 2")
    if args.engage_tavion and not (args.native_only and args.from_spawn):
        parser.error("--engage-tavion requires --native-only --from-spawn")
    if args.exhaust_return and args.return_wall != "solid":
        parser.error("--exhaust-return needs --return-wall")
    reload_hilt = args.hilt_recovery == "reload"
    if args.landing_voice and not args.actor_landing:
        parser.error("--landing-voice requires --actor-landing")
    if sum(map(bool, (args.return_wall, args.wrist_wall, args.hilt_recovery))) > 1:
        parser.error("select one saber collision fixture per run")
    if (args.return_wall or args.wrist_wall or args.hilt_recovery) and not (args.native_only and args.battle == "ranged" and args.opponent == "desann" and args.trial == 2):
        parser.error("the wall fixtures require the native ranged Desann encounter at trial 2")
    if args.reload_throw:
        if not (args.native_only and args.battle == "walkway" and args.opponent == "tavion"
                and args.trial in (None, 1) and args.skill == 1):
            parser.error("--reload-throw requires a native medium walkway fight with Tavion, trial one")
        args.require_force_during_throw = True
    if args.lost_walkway and not (args.native_only and args.battle == "walkway" and args.opponent == "tavion"
                                 and not (args.walkway_edge or args.actor_landing)):
        parser.error("--lost-walkway requires the ordinary native Luke-Tavion walkway placement")
    if args.actor_landing and not (args.native_only and args.battle and args.opponent == "tavion"):
        parser.error("--actor-landing requires a native Luke-Tavion battle")
    if args.separate_after_trade and not args.walkway_edge:
        parser.error("--separate-after-trade requires --walkway-edge")
    if args.parry_fall and not (args.native_only and args.battle and args.opponent == "reborn"):
        parser.error("--parry-fall requires --native-only --battle and --opponent reborn")
    if args.held_disarm and not (args.native_only and args.battle and args.opponent == "reborn"):
        parser.error("--held-disarm requires a native Reborn battle")
    if args.overlap_path and not (args.native_only and args.battle and args.opponent == "tavion"):
        parser.error("--overlap-path requires a native Luke-Tavion battle")
    if args.check_blade_length and not (args.native_only and args.battle and args.opponent in ("desann", "reborn", "tavion")):
        parser.error("--check-blade-length requires a native battle against Desann, Reborn or Tavion")
    if args.rank_style and not (args.native_only and args.battle and args.opponent == "reborn"):
        parser.error("--rank-style requires a native Reborn battle")
    if args.boss_class and not args.rank_style:
        parser.error("--boss-class requires --rank-style")
    if args.defender_leg_pose and (args.busy_guard or not (args.native_only and args.battle and args.opponent == "reborn")):
        parser.error("--defender-leg-pose requires a native Reborn battle with independent leg control")
    if args.busy_guard and not (args.native_only and args.battle and args.opponent == "reborn" and args.skill in (0, 2)):
        parser.error("--busy-guard requires a native easy or hard Reborn battle")
    if args.weak_guard and not (args.native_only and args.battle and args.opponent == "reborn" and not args.held_disarm):
        parser.error("--weak-guard requires a separate native Reborn battle")
    if args.single_frame_recoil and not (args.native_only and args.battle == "near" and args.opponent == "reborn"
                                        and not (args.weak_guard or args.held_disarm or args.duck_landing)):
        parser.error("--single-frame-recoil requires a separate native near Reborn encounter")
    if args.duck_landing and not (args.native_only and args.battle and args.opponent == "reborn" and not args.held_disarm and not args.weak_guard):
        parser.error("--duck-landing requires a separate native Reborn battle")
    if args.injured_chase and not (args.native_only and args.battle == "bridge" and args.opponent == "tavion"):
        parser.error("--injured-chase requires a native Tavion bridge fight")
    if args.turn_grip and args.npc_grip not in (2, 3):
        parser.error("--turn-grip requires --npc-grip 2 or 3")
    if args.require_grip_voice and not args.npc_grip:
        parser.error("--require-grip-voice requires --npc-grip")
    if args.require_deflect_voice and args.player_grip != 1:
        parser.error("--require-deflect-voice requires --player-grip 1")
    if args.require_choke_voice and (args.npc_grip not in (2, 3) or args.require_grip_voice):
        parser.error("--require-choke-voice requires a separate rank-two or rank-three Grip encounter")
    if args.npc_grip and (args.npc_lightning or not (args.native_only and args.opponent == "desann" and args.battle == "ranged")):
        parser.error("--npc-grip requires --native-only --opponent desann --battle ranged and a separate trial from Lightning")
    if args.require_lightning_resist and args.npc_lightning not in (1, 2):
        parser.error("--require-lightning-resist requires narrow --npc-lightning 1 or 2")
    if args.require_lightning_cone and args.npc_lightning != 3:
        parser.error("--require-lightning-cone requires --npc-lightning 3")
    if args.npc_lightning and not (args.native_only and args.opponent == "desann" and args.battle == "ranged"):
        parser.error("--npc-lightning requires --native-only --opponent desann --battle ranged")
    if args.npc_pull is not None and (args.npc_lightning or args.npc_grip or args.hilt_recovery
                                      or args.wrist_wall or args.return_wall or not (
            args.native_only and args.opponent == "desann" and args.battle == "ranged")):
        parser.error("--npc-pull requires a separate native ranged Desann trial")
    if args.wall_lane and not (args.native_only and args.battle == "walkway"):
        parser.error("--wall-lane requires --native-only --battle walkway")
    if args.wall_chase and not (args.wall_lane and args.opponent == "tavion"):
        parser.error("--wall-chase requires the Lukeâ€“Tavion wall lane")
    if (args.require_rear or args.require_lunge or args.require_catch or args.require_force_during_throw) and not (args.native_only and args.battle):
        parser.error("saber movement checks require --native-only --battle")
    if args.second_opponent and not (args.native_only and args.battle and args.opponent == "tavion"):
        parser.error("--second-opponent requires a native Tavion battle")
    if args.walkway_edge and not (args.native_only and args.battle == "walkway" and args.opponent == "tavion" and not args.wall_lane):
        parser.error("--walkway-edge requires a native Lukeâ€“Tavion walkway battle without added walls")
    if args.player_speed and not args.from_spawn:
        parser.error("--player-speed requires --from-spawn")
    if args.player_lightning and not (args.from_spawn and args.native_only):
        parser.error("--player-lightning requires --from-spawn --native-only")
    if args.player_grip and not (args.native_only and args.from_spawn):
        parser.error("--player-grip requires --from-spawn --native-only")
    if args.style and not args.from_spawn:
        parser.error("--style requires --from-spawn")
    if args.clip_ffmpeg and not args.spectator:
        parser.error("--clip-ffmpeg requires --spectator")
    if args.opponent != "tavion" and not (args.spectator or args.battle):
        parser.error("--opponent requires --spectator or --battle")
    if not args.native_only and not args.openjo:
        parser.error("--openjo is required for a reference run")
    if args.compare_combat_log and not (args.battle and args.native_only):
        parser.error("--compare-combat-log requires --battle and --native-only")
    if args.compare_combat_log:
        baseline_combat = args.compare_combat_log.read_text(encoding="utf-8", errors="replace")
    if args.battle:
        if (not args.openjo_trace_module and not args.native_only) or not 10 <= args.battle_limit <= 600:
            parser.error("--battle requires the OpenJK2 trace module and a limit of 10 to 600 seconds")
        args.spectator = True
    if args.openjo_trace_module and not (args.spectator or args.from_spawn):
        parser.error("--openjo-trace-module requires a spectator or authored-start fight")
    if args.reload_player_pain and not (args.engage_tavion and args.tap_attacks and args.native_only):
        parser.error("--reload-player-pain requires --engage-tavion --tap-attacks --native-only")
    if args.wound_movement and not (args.from_spawn and args.native_only and not args.engage_tavion):
        parser.error("--wound-movement requires --from-spawn --native-only")
    if args.check_player_pain and not args.engage_tavion:
        parser.error("--check-player-pain requires --engage-tavion")
    if args.check_torso_power and not ((args.battle and args.native_only) or (args.engage_tavion and args.tap_attacks)):
        parser.error("--check-torso-power requires a native battle or --engage-tavion and --tap-attacks")
    root = Path(__file__).resolve().parents[2]
    sys.path.insert(0, str(root / "tools/build"))
    from convert_kejim_campaign import native_run
    if args.hilt_recovery and not args.reference_only:
        from stage_pit_duelists import check_pit_navigation
        check_pit_navigation(root / ".install")

    profiles = root / ".tmp/jkx/test-profiles"
    home = profiles / "saber-parity/openjk"
    profile = profiles / "charge-light"
    stem = "npc_exchange" if args.spectator else "spawn_exchange" if args.from_spawn else "exchange"
    if args.wound_movement:
        stem += "_wound_movement"
    if args.engage_tavion:
        stem += "_aimed"
        if args.wounded_checkpoint:
            stem += "_wounded"
        if args.desann_guard:
            stem += "_desann_guard"
        elif args.check_neutral_aim:
            stem += "_neutral_aim"
        elif args.wounded_disarm:
            stem += "_wounded_lock_push" if args.wounded_disarm == "push" else "_wounded_disarm"
        elif args.replay_wound:
            stem += "_cut_timing" if args.wound_timing else "_replay_wound_directions" if args.wound_directions else "_replay_wound"
        if args.player_jump_attack:
            stem += "_jump_attack_locked" if args.locked_jump_attack else "_jump_attack"
            if args.retail_leap_gravity:
                stem += "_gravity800"
        if args.player_lunge:
            stem += "_lunge"
        if args.tap_attacks:
            stem += "_taps"
        if args.reload_player_pain:
            stem += "_pain_reload"
        if args.lateral_cuts:
            stem += "_lateral"
    if args.style:
        stem += f"_style{args.style}_skill{args.skill}"
    if args.player_speed:
        stem += "_speed" if args.player_speed == 2 else f"_speed{args.player_speed}"
    if args.player_lightning:
        stem += "_lightning"
    if args.player_grip:
        stem += f"_grip{args.player_grip}"
    if args.battle:
        stem = "battle_" + args.battle
        if args.trial:
            stem += f"_trial{args.trial}"
    if args.opponent != "tavion":
        stem += "_" + args.opponent
    if args.wrist_wall:
        stem += "_wrist_wall"
    if args.hilt_recovery:
        stem += "_hilt_" + args.hilt_recovery
    if args.return_wall:
        stem += "_return_wall_" + args.return_wall
        if args.exhaust_return:
            stem += "_exhaust"
    if args.wall_lane:
        stem += "_wall_lane"
    if args.wall_chase:
        stem += "_chase_" + args.wall_chase
    if args.overlap_path:
        stem += "_overlap"
    if args.walkway_edge:
        stem += "_edge"
    if args.separate_after_trade:
        stem += "_controlled"
    if args.actor_landing:
        stem += "_actor_landing"
        if args.landing_voice:
            stem += "_" + args.landing_voice
    if args.lost_walkway:
        stem += "_lost"
    if args.held_hunt:
        stem += "_held_hunt"
    if args.hold_reborn:
        stem += "_hold_reborn"
    if args.hold_fire:
        stem += "_hold_fire"
    if args.hold_throw:
        stem += "_hold_throw" if args.hold_throw == 3 else f"_hold_throw{args.hold_throw}"
        if args.impact_tick:
            stem += "_impact"
        if args.cross_throws:
            stem += "_cross"
        if args.throw_owner_death:
            stem += "_owner_death"
        if args.flight_missiles:
            stem += "_missiles"
        if args.return_victim:
            stem += "_receiver" if args.return_victim == "jan" else "_wounded_jedi"
            if args.flight_realism is not None:
                stem += f"_realism{args.flight_realism}"
        if args.sustain_throw:
            stem += "_sustained"
        if args.flight_strafe:
            stem += "_strafe"
    if args.attack_voice:
        stem += "_attack_voice"
    if args.parry_fall:
        stem += "_parry_fall"
    if args.held_disarm:
        stem += "_disarm"
        if args.held_disarm == "broken-guard":
            stem += "_guard"
    if args.injured_chase:
        stem += "_injured"
    if args.rank_style:
        stem += "_rank_" + args.rank_style
        if args.boss_class:
            stem += "_" + args.boss_class
    if args.defender_leg_pose:
        stem += "_" + args.defender_leg_pose.lower()
    if args.busy_guard:
        stem += f"_busy_guard_skill{args.skill}"
    if args.weak_guard:
        stem += "_weak_guard"
    if args.single_frame_recoil:
        stem += "_single_frame"
    if args.duck_landing:
        stem += "_duck_landing"
    if args.second_opponent:
        stem += "_second"
    if args.require_force_during_throw:
        stem += "_grip_counter"
    if args.taunt_approach:
        if not (args.battle and args.native_only):
            parser.error("--taunt-approach requires --native-only and --battle")
        stem += "_taunt"
    if args.reload_throw:
        stem += "_reload"
    label = f"pit-saber-{stem}"
    if args.running_cut:
        label += "_running_cut"
    if args.throw_alternate:
        label += f"_alternate_{args.throw_alternate}"
    if args.chase_voice:
        label += "_chase_voice"
    if args.npc_lightning:
        label += f"_lightning{args.npc_lightning}"
    if args.npc_grip:
        label += f"_grip{args.npc_grip}" + ("_turn" if args.turn_grip else "")
    if args.npc_pull is not None:
        label += f"_pull{args.npc_pull}"
    if args.protected_pull:
        if args.npc_pull != 3 or not args.native_only:
            parser.error("--protected-pull requires a native rank-three NPC Pull")
        label += "_protected"
    if args.require_pull_resist and args.npc_pull != 3:
        parser.error("--require-pull-resist needs --npc-pull 3")
    reference = ["wait 100", "cg_thirdPerson 1"]
    native = ["devmap jk2/pit", "waitMsec 1600", "pm_thirdPerson 1"]
    if args.spectator:
        native.remove("waitMsec 1600")
        if args.trial and args.trial > 1:
            # SP resets idGameLocal::random to zero at map start. Advance its stream
            # in this diagnostic session before the actors get a simulation frame.
            draws = (args.trial - 1) * 4096
            native.append(f'script "float i; for (i = 0; i < {draws}; i++) {{ sys.random(1); }}"')
            native.append(f"echo DUEL_RNG_OFFSET {draws}")
        x, y = placements[args.battle] if args.battle else (751, -1092)
        if args.chase_voice:
            x, y = 336, -1092
        if args.walkway_edge:
            x, y = placements["near"]
            native.append('script "$tavion.setOrigin(\'738 -1092 -10\'); $tavion.setAngles(\'0 0 0\');"')
        reference.extend(["notarget", "noclip", "cg_drawGun 0", "cg_thirdPerson 0", f"setviewpos {x-64} {y} 12 0",
                          "wait 2", "npc spawn luke luke", "setviewpos 806 -1370 4 90"])
        observer = "620 -1360 76 15 45 0" if args.flight_realism is not None else "806 -1370 4 0 90 0"
        native.extend(["notarget", "noclip", "ui_showGun 0", "pm_thirdPerson 0", f"setviewpos {observer}",
                       "ai_debugActions *", f'spawn luke name luke origin "{x} {y} -10" angle 0'])
        if args.held_hunt:
            native[-1] += " no_enemy_chase 1 no_acrobatics 1"
        if args.taunt_approach:
            native[-1] += " taunting 10000 saber_active 0"
        if args.held_disarm == "broken-guard":
            native[-1] += " saber_style 3"
        if args.parry_fall:
            native[-1] += " saber_style 3 ignore_pain 1"
        if args.weak_guard or args.duck_landing:
            native[-1] += " saber_style 2"
        if args.single_frame_recoil:
            native[-1] += " saber_style 1"
        if args.require_pull_resist == "stationary":
            native[-1] += " force_push_level 1 force_pull_level 1"
        if args.npc_grip:
            native[-1] += " force_push_level 0"
        if args.require_force_during_throw:
            # Retail ranked Jedi repel rank-one Grip with Push even while guiding their saber.
            native.extend([f'spawn target_setkeyval name grant_grip target {args.opponent} keyval "force_grip_level;1"',
                           "wait 2", "trigger grant_grip", "wait 2"])
        if args.injured_chase:
            native.append('script "$tavion.setHealth(29);"')
        if args.hold_fire:
            native.extend(['spawn target_setkeyval name hold_fire target tavion keyval "no_ranged_fire;1"',
                           "wait 2", "trigger hold_fire"])
        if args.lost_walkway:
            native.append(
                'script "float t = $tavion.getHealth(); float l = $luke.getHealth(); '
                'while ($tavion.getHealth() >= t || $luke.getHealth() >= l) { sys.waitFrame(); } '
                'if ($luke.getHealth() > 0 && $tavion.getHealth() > 0) { '
                " $luke.setOrigin('684.76 -1051.56 -111.75'); $luke.setLinearVelocity('0 0 0'); "
                " $tavion.setOrigin('984.85 -619.10 8.25'); $tavion.setLinearVelocity('0 0 0'); "
                'sys.println(473120); }"')
        if args.actor_landing:
            if args.landing_voice:
                deadline = 0 if args.landing_voice == "ready" else 100000
                native.extend(['spawn target_setkeyval name landing_silence target tavion keyval "no_combat_talk;1"',
                               f'spawn target_setkeyval name landing_voice target tavion keyval "voice_next;{deadline}"',
                               "wait 2", "trigger landing_silence", "trigger landing_voice", "wait 2"])
            native.append(
                'script "vector spot = $tavion.getOrigin(); vector top = $tavion.getMaxs(); '
                'vector bottom = $luke.getMins(); spot_z = spot_z + top_z - bottom_z + 1; '
                '$luke.setOrigin(spot); $luke.setLinearVelocity(\'0 0 0\');"')
        if args.overlap_path:
            native.append("testMission call obstructPath")
        if args.separate_after_trade:
            # Keep the ordinary encounter untouched until both have lost health. The trace
            # verifier separately requires actual saber hits in both directions.
            # Luke's post-spawn skill adjustment raises his health on the next tick.
            native.append("wait 2")
            native.append(
                'script "float t = $tavion.getHealth(); float l = $luke.getHealth(); '
                'while ($tavion.getHealth() >= t || $luke.getHealth() >= l) { sys.waitFrame(); } '
                'if ($luke.getHealth() > 0 && $tavion.getHealth() > 0) { '
                " $luke.setOrigin('795 -1092 -31'); $luke.setLinearVelocity('0 0 0'); "
                " $tavion.setOrigin('706 -1092 -111'); $tavion.setLinearVelocity('0 0 0'); "
                f'sys.println({CONTROLLED_LEDGE_MARKER}); }}"')
        if args.second_opponent:
            native.append('spawn luke name rear_opponent origin "925 -1092 -10" angle 180')
        if args.wall_lane:
            for which, offset in (("left", 42), ("right", -42)):
                native.append(f'spawn func_static name wall_lane_{which} solid 1 angle 0 origin "{x} {y+offset} -128" '
                              'mins "-384 -4 0" maxs "384 4 320"')
            # Probe both ends of the fighting space. Cmd_Spawn_f otherwise rotates
            # these long walls with the spectator's yaw and traps Luke at spawn.
            for station in (x - 64, x + 64):
                for which, side in (("left", 1), ("right", -1)):
                    start = f"'{station} {y} 64'"
                    end = f"'{station} {y + side * 64} 64'"
                    probe = f"sys.trace({start}, {end}, '0 0 0', '0 0 0', 1, $player1)"
                    native.append(f'script "float f = {probe}; if (sys.getTraceEntity() == $wall_lane_{which} '
                                  '&& f > 0.57 && f < 0.61) { sys.println(473121); }"')
            if args.wall_chase:
                native.append("testMission call presentWallChase")
        if args.opponent != "tavion":
            reference.extend(["npc kill tavion", "setviewpos 924 -1092 12 180", "wait 2",
                              f"npc spawn {args.opponent} {args.opponent}", "setviewpos 806 -1370 4 90"])
            native.extend(['script "$tavion.remove()"', "wait 2",
                           f'spawn {args.opponent} name {args.opponent} origin "860 -1092 -8" angle 180'])
            opponent_spawn = len(native) - 1
            if args.rank_style:
                native[opponent_spawn] += f" npc_rank {args.rank_style} health 1000"
                if args.boss_class:
                    native[opponent_spawn] += f" npc_class {args.boss_class}"
            if args.busy_guard or args.defender_leg_pose:
                if args.defender_leg_pose:
                    native[opponent_spawn] += " npc_rank ltjg"
                native[opponent_spawn] += " no_ranged_fire 1 ignore_pain 1 saber_defense 3"
                native.append("testMission call poseBusyGuard")
            if args.single_frame_recoil:
                native[opponent_spawn] += " saber_style 1 npc_rank ensign"
            if args.hold_reborn:
                native[opponent_spawn] += " no_enemy_chase 1"
            if args.attack_voice:
                native[opponent_spawn] += " health 1000"
            if args.hold_throw:
                native[opponent_spawn] += (" no_enemy_chase 1 no_acrobatics 1 no_ranged_fire 1 force_attack_chance_scale 1"
                               f" force_saber_throw_level {args.hold_throw} force_pull_level 0 force_grip_level 0 force_lightning_level 0")
                native.extend(['script "$luke.becomePassive(1);"', "testMission call toggleThrow"])
                if args.cross_throws:
                    native.extend(["noclip", "give all", "testWeaponScope weapon_saber",
                                   "testMission call crossThrowSetup", "set pit_cross_input 0", "waitMsec 7950"])
                    native.extend(["openq4_testInput $ pit_cross_input zoom", "waitMsec 32"] * 128)
                    native.append("openq4_testInput 0")
            if args.throw_alternate:
                native[opponent_spawn] += (" no_enemy_chase 1 no_acrobatics 1 force_pull_level 0"
                               " force_grip_level 0 force_lightning_level 0")
                native.extend(['script "$luke.becomePassive(1);"', "testMission call presentAlternateTarget"])
            if args.chase_voice:
                native[opponent_spawn] += " no_enemy_chase 1"
                native.append('script "$luke.becomePassive(1);"')
            if args.hilt_recovery or args.return_wall:
                # Hold a ranged encounter until a real throw connects, independent of
                # which competing power Desann considers on his first decision tick.
                native[opponent_spawn] += (" no_enemy_chase 1 no_acrobatics 1 force_pull_level 0"
                               " force_grip_level 0 force_lightning_level 0")
                native.append('script "$luke.becomePassive(1);"')
            if args.hilt_recovery == "clear":
                native.append("testMission call sampleHiltEnergy")
            if args.npc_pull is not None:
                native[opponent_spawn] += (f" no_enemy_chase 1 force_pull_level {args.npc_pull}"
                               " force_lightning_level 0 force_grip_level 0 force_saber_throw_level 0")
                native.append('script "$luke.becomePassive(1);"')
                if args.protected_pull:
                    native.append("testMission call sampleProtectedFall")
                if args.require_pull_resist:
                    native.append("testMission call facePullCaster")
            if args.wrist_wall:
                native.extend(['spawn func_static name wrist_panel solid 1 origin "400 -750 -100" mins "-7 -7 -7" maxs "7 7 7"',
                               'testMission call obstructReturn'])
            if args.hilt_recovery in ("blocked", "airborne", "follower", "ledge"):
                native.extend([f'spawn func_static name hilt_panel solid 1 testAirPain {int(args.hilt_recovery == "airborne")} testFollower {int(args.hilt_recovery == "follower")} testLedge {int(args.hilt_recovery == "ledge")} origin "400 -750 -100" mins "-20 -20 -20" maxs "20 20 20"',
                               'testMission call obstructSettledHilt'])
            if args.return_wall:
                panel = "func_static"
                if args.return_wall != "solid":
                    panel += f" spawnclass idDamagable breakable 1 health 100 breakable_glass {int(args.return_wall == 'glass')}"
                span = 512 if args.exhaust_return else 20
                native.extend([f'spawn {panel} name return_panel solid 1 angle 0 origin "400 -750 -100" mins "-{span} -20 -{span}" maxs "{span} 20 {span}" testExhaust {int(args.exhaust_return)}',
                               'testMission call obstructHiltReturn'])
            if args.npc_lightning or args.npc_grip:
                native[-1] += (f" force_lightning_level {args.npc_lightning or 0} no_ranged_fire 1"
                               " no_acrobatics 1 no_enemy_chase 1 force_saber_throw_level 0 force_pull_level 0"
                               f" force_grip_level {args.npc_grip or 0}")
                native.append('script "$luke.becomePassive(1);"')
                if args.turn_grip:
                    native.append("testMission call turnGripCaster")
                if args.require_lightning_cone:
                    native.append('spawn func_static name cone_receiver spawnclass idDamagable health 100 solid 1 '
                                  'origin "895 -1240 0" mins "-8 -8 -16" maxs "8 8 16"')
        if args.held_disarm or args.weak_guard or args.duck_landing or args.single_frame_recoil or args.parry_fall:
            native.extend(["waitMsec 250", 'script "$luke.setHealth(5000); $reborn.setHealth(5000);"'])
    elif not args.from_spawn:
        reference.extend(["setviewpos 790 -1092 20 0", "give weaponnum 1", "weapon 1"])
        native.append("setviewpos 790 -1092 20 0 0 0")
    if args.style:
        reference.extend(["give weaponnum 1", "wait 5", "weapon 1", "wait 60"])
        # Pit opens in medium. Outcast's attack-cycle order is medium, strong, fast.
        reference.extend(["saberAttackCycle", "wait 10"] * ((args.style - 2) % 3))
        native.append(f"saberStyle {args.style}")
    if args.from_spawn:
        native.append("ai_debugActions tavion")
    if args.player_speed and args.player_speed != 2:
        native.extend([f'spawn target_setkeyval name grant_speed target player1 keyval "force_speed_level;{args.player_speed}"',
                       "wait 2", "trigger grant_speed", "wait 2"])
        reference.append(f"setForceSpeed {args.player_speed}")
    if args.player_lightning:
        native.extend(['spawn target_setkeyval name grant_lightning target player1 keyval "force_lightning_level;2"',
                       "wait 2", "trigger grant_lightning", "wait 2", "listSpawnArgs player1"])
    if args.player_grip:
        native.extend([f'spawn target_setkeyval name grant_grip target player1 keyval "force_grip_level;{args.player_grip}"',
                       "wait 2", "trigger grant_grip", "wait 2"])
    if args.openjo_trace_module:
        reference.insert(0, "set d_saberBattleLog 1")
    reference.append("wait 60")
    if not reload_hilt and not args.throw_owner_death and not args.reload_flight_audio:
        native.append("waitMsec 1000")
    exchanges = [("forward", False, 25), ("moveleft", True, 28), ("back", False, 20),
                 ("moveright", True, 40), ("forward", True, 30)]
    if args.from_spawn:
        exchanges = [("forward", False, 90), ("forward", True, 35), ("moveleft", True, 28),
                     ("back", False, 30), ("moveright", True, 40), ("forward", False, 130),
                     ("forward", True, 48), ("moveleft", True, 40), ("back", True, 35)]
    if args.running_cut:
        reference.append("set cl_run 1")
        exchanges = [("moveleft", False, 24), ("forward", False, 48), ("", False, 72),
                     ("forward", False, 12), ("forward", True, 60)]
    if args.engage_tavion:
        # Start diagonally left relative to the authored spawn view, before locking aim.
        if args.check_shielded_contact:
            native.extend(["g_debugDamage 1", "testMission call equipPartialShield"])
        if args.trace_pose:
            native.append("d_saberTracePose 1")
        native.extend(["set g_saberAutoBlocking 1", "set com_fixedTic 1", "wait 3", "getviewpos",
                       "openq4_testInput 1200 forward 90 left 90", "wait 78", "getviewpos",
                       "openq4_testInput 1600 forward 127", "wait 104", "getviewpos",
                       "openq4_testInput 1300 forward 90 left 90", "wait 85", "getviewpos",
                       "openq4_testInput 1600 forward 127", "wait 104", "getviewpos",
                       "openq4_testInput 900 left 127", "wait 60", "getviewpos",
                       "openq4_testInput 1000 forward 127", "wait 66", "getviewpos"])
        native.append("testMission call reportPlayerOffense")
        exchanges = [(None, True, 60), (None, False, 12)] * 30
        if args.player_jump_attack:
            native.extend(['spawn target_setkeyval name jump_landing origin "860 -1092 24"', "wait 2"])
            if args.retail_leap_gravity:
                native.extend(["g_gravity 800", "wait 2"])
            native.extend([f"set pit_weapon_lock {int(args.locked_jump_attack)}",
                           "testMission call setJumpAttackWeaponLock", "wait 2"])
            exchanges = [(None, False, 64), (None, True, 5), (None, True, 14), (None, False, 100)]
        if args.player_lunge:
            exchanges = [(None, False, 45), (None, True, 16)] * 24
        if args.tap_attacks:
            exchanges = [("moveleft", True, 8), (None, False, 5),
                         ("moveright", True, 8), (None, False, 5)]
        if args.lateral_cuts:
            exchanges = [("moveleft", True, 8), (None, True, 30),
                         ("moveright", True, 8), (None, True, 30)] * 18
    if args.spectator:
        exchanges = [(None, False, 36)] * 12
    if args.clip_ffmpeg:
        reference.append("set fixedtime 16")
        native.append("set com_fixedTic 1")
        exchanges = [(None, False, 2)] * 150
    if args.battle:
        exchanges = [(None, False, 60)] * 6
        native.extend(["testMission player1", "testMission luke", f"testMission {args.opponent}"])
    if args.reload_flight_audio:
        exchanges = []
        native.insert(0, "set com_fixedTic 1")
        outbound = ["wait 20", "listSoundVoices", "wait 152"]
        returning = ["wait 8", "listSoundVoices", "wait 90", "listSoundVoices"]
        native.extend(["wait 545", "saveGame desann_flight_audio", "echo NPC_FLIGHT_ORIGINAL", *outbound,
                       "saveGame desann_return_audio", "echo NPC_RETURN_ORIGINAL", *returning,
                       "loadGame desann_flight_audio", "echo NPC_FLIGHT_RESTORED", "ai_debugActions *", *outbound, *returning,
                       "loadGame desann_return_audio", "echo NPC_RETURN_RESTORED", "ai_debugActions *", *returning])
    if args.reload_throw:
        exchanges = []
        sample = ["waitMsec 950", "testMission luke", "testMission tavion"]
        native.extend(["waitMsec 800", "echo FLIGHT_SAVE_BEGIN", "saveGame jedi_flight_fixture", *sample,
                       "echo FLIGHT_RELOAD_BEGIN", "loadGame jedi_flight_fixture", "wait 1", "ai_debugActions *", *sample])
    if reload_hilt:
        exchanges = []
        native.extend(["testMission call sampleFallingHilt", "exec configs/duel_clock.cfg",
                       "echo HILT_SAVE_BEGIN", "saveGame jedi_hilt_fixture", "waitMsec 2000",
                       "echo HILT_RELOAD_BEGIN", "loadGame jedi_hilt_fixture", "wait 1",
                       "ai_debugActions *", "waitMsec 2000"])
    if args.throw_owner_death:
        exchanges = []
        native.extend(["set com_fixedTic 1", "exec configs/duel_clock.cfg", "echo DEAD_HILT_SAVE", "saveGame dead_hilt_fixture",
                       "testMission call touchDeadHilt", "wait 360", "echo DEAD_HILT_LOAD",
                       "loadGame dead_hilt_fixture", "testMission call touchDeadHilt", "wait 360"])
    capture_indices = range(len(exchanges)) if args.clip_ffmpeg else ()
    if args.wound_movement:
        exchanges = []
        native.extend(["remove tavion", "set com_fixedTic 1", "openq4_testInput 350 forward 90 left 90",
                       "wait 90", "saveGame pit_wound_movement"])
        for case in ("heavy", "repeat", "running", "light"):
            native.extend(["loadGame pit_wound_movement", "wait 5", "echo WOUND_MOVE_" + case])
            if case == "running":
                native.extend(["openq4_testInput 1600 run forward 127", "wait 12"])
            scale = {"repeat": 0.5, "light": 0.75}.get(case, 1)
            native.append(f"damage player1 {scale} damage_saber_1")
            if case == "repeat":
                native.extend(["wait 8", "damage player1 0.5 damage_saber_1"])
            if case != "running":
                native.append("openq4_testInput 1600 left 127")
            native.extend(["testMission player1", "wait 20", "testMission player1", "wait 56",
                           "testMission player1", "echo WOUND_MOVE_END"])
    tap_cycles = 60
    if args.wounded_checkpoint:
        native.extend(["set pit_wound_action echo", 'set pit_wound_arg ""', "set pit_wound_load echo",
                       "testMission call checkpointWoundedPlayer"])
        wound_configs = profile / "jkx/configs"
        (wound_configs / "pit_wound_save.cfg").write_text(
            'set pit_wound_action echo\nset pit_wound_arg ""\nsaveGame pit_wounded_duel\n', encoding="ascii")
        wound_waits = set()
    if args.reload_player_pain:
        native.extend(["set pit_pain_saved 0", "set pit_pain_load echo"])
    input_start = len(native)
    wound_replay = []
    for i, (movement, attack, frames) in enumerate(exchanges):
        interval_start = len(native)
        if args.require_deflect_voice and i == 2:
            native.extend(['spawn target_setkeyval name quiet_tavion target tavion keyval "no_combat_talk;1" keyval2 "voice_next;0"',
                           "wait 2", "trigger quiet_tavion", "wait 2"])
        if args.hilt_recovery == "blocked" and i == 4:
            native.extend(["setviewpos 935 -1260 40 0 110 0", "openq4_testInput 120 aim desann joint thoracic",
                           "wait 5", 'screenshot "screenshots/desann-settled-hilt.png"'])
        if args.player_grip and i in (2, 5, 7):
            native.extend(["openq4_testInput 250 aim tavion", "waitMsec 250",
                           "openq4_testInput 1800 forcegrip aim tavion", "waitMsec 1250",
                           "listSpawnArgs player1", "waitMsec 600", "echo GRIP_RELEASE_PLAYER",
                           "listSpawnArgs player1", "echo GRIP_RELEASE_TAVION", "listSpawnArgs tavion",
                           "echo GRIP_RELEASE_END"])
        if args.player_lightning and i in (2, 6):
            native.extend(["openq4_testInput 1800 forcelightning aim tavion", "waitMsec 1850"])
        if args.player_speed and i == 2:
            reference.extend(["force_speed", "wait 4"])
            native.extend(["openq4_testInput 50 impulse 56", "waitMsec 80", "testMission call observeSpeedEnergy"])
        if movement:
            reference.append("+" + movement)
        if attack:
            reference.append("+attack")
        reference.append(f"wait {frames}")
        if movement:
            reference.append("-" + movement)
        if attack:
            reference.append("-attack")
        if i in capture_indices:
            reference.append(f"screenshot_png {stem}_{i}")
        ms = round(frames * 1000 / 60)
        if args.player_jump_attack:
            controls = ("forward 127 jump attack" if frames == 14 else "forward 127 attack") if attack else ""
            if frames == 14:
                native.append("testMission call samplePlayerLeap")
            native.append(f"openq4_testInput {ms} {controls} aim jump_landing")
        elif args.player_lunge:
            controls = "forward 127 crouch attack" if attack else ""
            native.append(f"openq4_testInput {ms} {controls} aim tavion joint thoracic")
        elif args.engage_tavion and attack:
            side = {"moveleft": 1, "moveright": -1}.get(movement, 0)
            native.extend([f"set pit_duel_side {side}", f"set pit_duel_hold {ms}",
                           "testMission call choosePlayerDuelInput", "wait 2",
                           "openq4_testInput $ pit_duel_ms forward $ pit_duel_forward "
                           "$ pit_duel_strafe $ pit_duel_amount attack aim tavion joint thoracic"])
        elif movement:
            direction = movement.removeprefix("move")
            native.append(f"openq4_testInput {ms} {direction} 127" + (" run" if args.running_cut else "") + (" attack" if attack else "")
                          + (" aim tavion joint thoracic" if args.engage_tavion else ""))
        elif args.tap_attacks:
            native.append("openq4_testInput 0")
        if args.running_cut and attack:
            native.extend(["wait 5", "testMission player1"] * 12)
        else:
            native.append(f"wait {frames}" if args.clip_ffmpeg or args.player_jump_attack else f"waitMsec {ms}")
        if args.engage_tavion:
            native.append("testMission player1")
        if args.wounded_checkpoint:
            wound_replay.extend(native[interval_start:])
            wound_replay.append("wait 1")
            # One wound can last only four ticks between consecutive saber hits.
            # Keep the input held while checking the scheduled save each tick.
            polling = wound_configs / f"pit_wound_wait_{frames}.cfg"
            if frames not in wound_waits:
                polling.write_text("wait 1\n$ pit_wound_action $ pit_wound_arg\n" * max(1, round(ms / 16)), encoding="ascii")
                wound_waits.add(frames)
            interval = native[interval_start:]
            native[interval_start:] = ["exec configs/" + polling.name if cmd == f"waitMsec {ms}" else cmd for cmd in interval]
        if args.reload_player_pain:
            native.extend(["testMission call savePlayerPain", "wait 1", "$ pit_pain_action pit_player_pain"])
        if i in capture_indices:
            native.append(f'screenshot "screenshots/{stem}_{i}.png"')
        if args.battle:
            native.extend(["testMission player1", "testMission luke", f"testMission {args.opponent}"])
    if args.wounded_checkpoint:
        (wound_configs / "pit_wound_replay.cfg").write_text(
            "\n".join(["loadGame pit_wounded_duel", "wait 1", "testMission player1", "testMission tavion",
                       *wound_replay, "echo WOUND_REPLAY_END"]) + "\n", encoding="ascii")
        native.extend(["echo WOUND_REPLAY", "$ pit_wound_load configs/pit_wound_replay.cfg"])
    if args.tap_attacks:
        # Expand one cycle at a time inside the console command buffer.
        cycle = profile / "jkx/configs/pit_attack_taps.cfg"
        cycle.write_text("\n".join(native[input_start:]) + "\n", encoding="ascii")
        native[input_start:] = ["exec configs/pit_attack_taps.cfg"] * tap_cycles
    if args.reload_player_pain:
        native.extend(["echo PIT_PAIN_RELOAD", "$ pit_pain_load pit_player_pain", "wait 1",
                       "testMission player1", "wait 75"])
    if args.battle and not (args.reload_flight_audio or args.reload_throw or reload_hilt or args.throw_owner_death):
        reference.append('exec "duel_clock.cfg"')
        native.append('exec "configs/duel_clock.cfg"')
    if args.after_catch_disarm:
        native.extend(["testMission call turnAfterCatch", "wait 2", "saveGame desann_caught_hilt",
                       "echo DISARM_ORIGINAL", "testHitMaterials desann saberDisarm", "wait 2",
                       "loadGame desann_caught_hilt", "echo DISARM_RESTORED",
                       "testHitMaterials desann saberDisarm", "wait 2"])
    reference.append("quit")
    native.extend(["echo EXCHANGE_DONE", "waitMsec 100"])
    functions = []
    if args.after_catch_disarm:
        functions.append("""
void turnAfterCatch() {
    vector facing = $desann.getAngles();
    $desann.setAngles(facing + '0 90 0');
    sys.println("CAUGHT_HILT angles=" + $desann.getKey("saberLastFlightAngles") + " facing=" + facing + " turned=" + $desann.getAngles());
}
""")
    if args.reload_player_pain:
        functions.append("""
void savePlayerPain() {
    float expiry = $player1.getIntKey("saberPainUntil");
    float left = expiry - sys.getTime() * 1000;
    sys.setcvar("pit_pain_action", "echo");
    if (sys.getcvar("pit_pain_saved") == "0" && $player1.getIntKey("saberPainPose") && left > 250 && left < 650) {
        sys.println("PIT_PAIN_SAVE hp=" + $player1.getHealth() + " end=" + expiry);
        sys.setcvar("pit_pain_action", "saveGame");
        sys.setcvar("pit_pain_load", "loadGame");
        sys.setcvar("pit_pain_saved", "1");
    }
}
""")
    if args.player_speed:
        functions.append("""
void observeSpeedEnergy() {
    float expiry = $player1.getIntKey("force_speed_until");
    float energy = $player1.getIntKey("forcePower");
    float maxEnergy = energy;
    while (sys.getTime() * 1000 < expiry) {
        float current = $player1.getIntKey("forcePower");
        if (current > maxEnergy) {
            maxEnergy = current;
        }
        sys.waitFrame();
    }
    sys.println("SPEED_ENERGY initial=" + energy + " maxActive=" + maxEnergy + " expiry=" + expiry);
}
""")
    if args.wounded_checkpoint or args.replay_wound:
        functions.append("""
void checkpointWoundedPlayer() {
    while ($player1.getHealth() > 25 && $tavion.getHealth() > 0) {
        sys.waitFrame();
    }
    if ($player1.getHealth() > 0 && $tavion.getHealth() > 0) {
        sys.println("PIT_WOUNDED hp=" + $player1.getHealth() + " opponent=" + $tavion.getHealth());
        sys.setcvar("pit_wound_action", "exec");
        sys.setcvar("pit_wound_arg", "configs/pit_wound_save.cfg");
        sys.setcvar("pit_wound_load", "exec");
    }
}
""")
    if args.engage_tavion:
        functions.append("""
void reportPlayerOffense() {
    sys.println("DUEL_PLAYER_OFFENSE " + $player1.getIntKey("saber_offense"));
}

void equipPartialShield() {
    $player1.setArmor(25);
}

void setJumpAttackWeaponLock() {
    $player1.setKey("lock_player_weapons", sys.getcvar("pit_weapon_lock"));
    sys.println("DUEL_WEAPON_LOCK " + $player1.getIntKey("lock_player_weapons"));
}

void samplePlayerLeap() {
    float i;
    sys.println("PLAYER_LEAP_GRAVITY " + sys.getcvar("g_gravity"));
    for (i = 0; i < 80; i++) {
        sys.println("PLAYER_LEAP t=" + sys.getTime() + " p=" + $player1.getOrigin()
                    + " v=" + $player1.getLinearVelocity() + " slow=" + $player1.getIntKey("slowMoFall"));
        sys.waitFrame();
    }
}

void choosePlayerDuelInput() {
    vector duelStart = $player1.getOrigin();
    vector duelOffset = $tavion.getOrigin() - duelStart;
    duelOffset_z = 0;
    float duelSide = sys.strToFloat(sys.getcvar("pit_duel_side"));
    sys.setcvar("pit_duel_ms", sys.getcvar("pit_duel_hold"));
    sys.setcvar("pit_duel_forward", "0");
    sys.setcvar("pit_duel_amount", "0");
    sys.setcvar("pit_duel_strafe", "left");
    if ($player1.getHealth() <= 0 || $tavion.getHealth() <= 0) {
        sys.setcvar("pit_duel_ms", "0");
        return;
    }
    vector duelStep = sys.vecNormalize(duelOffset) * 24;
    if (sys.vecLength(duelOffset) <= 48) {
        if (!duelSide) {
            return;
        }
        duelStep = sys.CrossProduct('0 0 1', duelStep) * duelSide;
    } else {
        duelSide = 0;
    }
    vector duelNearFloor = duelStart + duelStep;
    vector duelFarFloor = duelNearFloor + duelStep;
    if (sys.tracePoint(duelNearFloor + '0 0 16', duelNearFloor - '0 0 20', 1, $player1) < 1 &&
        sys.tracePoint(duelFarFloor + '0 0 16', duelFarFloor - '0 0 20', 1, $player1) < 1) {
        if (duelSide != 0) {
            if (duelSide < 0) {
                sys.setcvar("pit_duel_strafe", "right");
            }
            sys.setcvar("pit_duel_amount", "127");
        } else {
            sys.setcvar("pit_duel_ms", "150");
            sys.setcvar("pit_duel_forward", "110");
        }
    }
}
""")
    if args.overlap_path:
        functions.append("""
void obstructPath() {
    sys.wait(0.8);
    sys.setSpawnArg("name", "path_blocker");
    sys.setSpawnArg("origin", $luke.getOrigin() + '0 0 35');
    sys.setSpawnArg("mins", "-32 -32 -4");
    sys.setSpawnArg("maxs", "32 32 4");
    sys.setSpawnArg("solid", "1");
    entity blocker = sys.spawn("func_static");
    blocker.setContents(1);
    sys.wait(0.4);
    blocker.remove();
    sys.println("PATH_BLOCKER_REMOVED");
}
""")
    if args.busy_guard or args.defender_leg_pose:
        channel = 2 if args.defender_leg_pose else 1
        # Allow the 1.5-second get-up to finish so the actors can re-engage.
        interval = 2.0 if args.defender_leg_pose == "BOTH_GETUP1" else 0.25
        functions.append("""
void poseBusyGuard() {
    $reborn.setHealth(1000);
    while ($reborn.getHealth() > 0 && $luke.getHealth() > 0) {
        $reborn.playAnim(%d, "%s");
        sys.wait(%s);
    }
}
""" % (channel, args.defender_leg_pose or "BOTH_ROLL_F", interval))
    if args.wall_chase:
        water = ""
        drain = ""
        if args.wall_chase in ("feet", "waist"):
            height = 12 if args.wall_chase == "feet" else 60
            water = f'''
    sys.setSpawnArg("origin", wallOrigin);
    sys.setSpawnArg("mins", "-64 -64 -48");
    sys.setSpawnArg("maxs", "64 64 {height}");
    sys.setSpawnArg("solid", "1");
    entity liquid = sys.spawn("func_static");
    liquid.setContents(4);
'''
            drain = "sys.wait(0.2); liquid.remove();"
        functions.append("""
void presentWallChase() {
    while (!$luke.getIntKey("wallRunSide")) { sys.waitFrame(); }
    sys.wait(%s);
    if (!$luke.getIntKey("wallRunSide")) { return; }
    vector wallOrigin = $luke.getOrigin();
    vector wallAngles = $luke.getAngles();
    wallAngles_x = 0;
    wallAngles_z = 0;
    vector wallForward = sys.angToForward(wallAngles);
    vector wallColumn = wallOrigin + wallForward * 112;
    float wallFloor = sys.trace(wallColumn + '0 0 64', wallColumn - '0 0 160', $tavion.getMins(), $tavion.getMaxs(), 273, $tavion);
    vector wallRest = sys.getTraceEndPos() + '0 0 0.25';
    vector wallNormal = sys.getTraceNormal();
    if (wallFloor <= 0 || wallFloor >= 1 || wallNormal_z <= 0.7) { return; }
    $tavion.setOrigin(wallRest);
    $tavion.setLinearVelocity('0 0 0');
    sys.setSpawnArg("origin", wallOrigin + wallForward * 72);
    sys.setSpawnArg("mins", "-3 -16 -64");
    sys.setSpawnArg("maxs", "3 16 32");
    sys.setSpawnArg("solid", "1");
    entity wallScreen = sys.spawn("func_static");
    %s
    $luke.setKey("jumpChaseDebounce", "0");
    sys.println("WALL_CHASE_TARGET " + wallRest);
    %s
}
""" % ("0.32" if args.wall_chase == "boundary" else "0.42", water, drain))
    if args.turn_grip:
        functions.append("""
void turnGripCaster() {
    while (!$luke.getIntKey("force_grip_owner")) {
        sys.waitFrame();
    }
    sys.wait(0.3);
    vector view = $desann.getAngles();
    view_y += 30;
    $desann.setAngles(view);
    sys.wait(0.3);
    vector current = $desann.getAngles();
    vector facing = $luke.getVectorKey("gripFacing");
    sys.println("GRIP_TURN expected=" + view_y + " current=" + current_y + " victim=" + facing_y + " held=" + $luke.getIntKey("force_grip_owner"));
}
""")
    if args.protected_pull:
        functions.append("""
scriptEvent float jkxSetActor(string field, float value);
void sampleProtectedFall() {
    vector top = $desann.getOrigin() + '0 84 100';
    sys.setSpawnArg("name", "bystander");
    sys.setSpawnArg("origin", top);
    sys.setSpawnArg("team", "1");
    sys.setSpawnArg("notarget", "1");
    entity actor = sys.spawn("reborn");
    actor.becomePassive(1);
    actor.jkxSetActor("SET_NO_FORCE", 1);
    float raised = 0;
    while (actor.getHealth() > 0 && $desann.getHealth() > 0 && $luke.getHealth() > 0) {
        vector p = actor.getOrigin();
        vector velocity = actor.getLinearVelocity();
        float hand = actor.getFloatKey("forcePushUntil");
        sys.println("PROTECTED_FALL t=" + sys.getTime() + " z=" + p_z + " vz=" + velocity_z + " move=" + actor.getFloatKey("dodgeMoveUntil") + " hand=" + hand + " raised=" + raised);
        if (p_z < top_z - 80) {
            actor.setOrigin(top);
            actor.setLinearVelocity('0 0 0');
            raised += 1;
        }
        sys.waitFrame();
    }
}
""")
    if args.require_pull_resist:
        functions.append("""
void facePullCaster() {
    sys.wait(0.5);
    vector origin = $luke.getOrigin();
    while ($luke.getHealth() > 0 && $desann.getHealth() > 0) {
        if (sys.vecLength($luke.getOrigin() - origin) > 48) {
            $luke.setOrigin(origin);
            $luke.setLinearVelocity('0 0 0');
        }
        $luke.setAngles('0 82 0');
        sys.wait(0.25);
    }
}
""")
    if args.cross_throws:
        functions.append("""
void crossThrowSetup() {
    $player1.setOrigin('894 -1300 -23.75');
    $player1.setViewAngles('-7 117 0');
    $player1.setKey("saber_throw", "2");
    $player1.setKey("saber_active", "1");
    $player1.setKey("forcePower", "100");
}
""")
    if args.throw_owner_death:
        functions.append("""
void touchDeadHilt() {
    entity hilt = sys.getEntity("*" + ($desann.getIntKey("looseSaberId") & 4095));
    while (hilt) {
        if (hilt.getKey("throw_settled") != "" && hilt.getIntKey("throw_settled") >= 0) { break; }
        sys.waitFrame();
    }
    if (!hilt) { return; }
    vector socket = hilt.getVectorKey("throw_position");
    if (socket_z < -60) { return; }
    $player1.setOrigin(socket - '0 0 3');
    sys.wait(0.16);
    if (!hilt) { return; }
    vector offset = hilt.getVectorKey("throw_position") - $player1.getOrigin();
    sys.println("DEAD_HILT_CONTACT offset=" + offset + " mins=" + $player1.getMins() +
                " maxs=" + $player1.getMaxs() + " ownerSlot=" + ($desann.getIntKey("looseSaberId") & 4095));
}
""")
    if args.hold_throw:
        functions.append("""
void toggleThrow() {
    sys.wait(8);
    $desann.setKey("no_ranged_fire", "0");
    sys.println("DUEL_THROW_ALLOWED");
    while ($desann.getFloatKey("saberLaunchDistance") <= 0) {
        sys.waitFrame();
    }
""" + ('''    $desann.setKey("no_enemy_chase", "0");
    $desann.setKey("strafeLeft", "0");
    $desann.setKey("strafeRight", "20000");
''' if args.flight_strafe else "") + ('''    $desann.setKey("enemyCheckDebounceTime", "0");
    while (!$desann.getIntKey("npc_saber_return") || !$desann.getIntKey("enemyCheckDebounceTime")) {
        sys.waitFrame();
    }
''' if args.sustain_throw else "") + """
    $desann.setKey("no_ranged_fire", "1");
    sys.println("DUEL_THROW_DISABLED");
""" + ("""
    vector first = $desann.getVectorKey("npc_saber_position");
    sys.waitFrame();
    vector second = $desann.getVectorKey("npc_saber_position");
    sys.setSpawnArg("mins", "-3 -3 -3");
    sys.setSpawnArg("maxs", "3 3 3");
    sys.setSpawnArg("solid", "1");
    entity panel = sys.spawn("func_static");
    panel.setOrigin(second + sys.vecNormalize(second - first) * 58);
    panel.setContents(1);
    while (!$desann.getIntKey("npc_saber_return")) { sys.waitFrame(); }
    panel.remove();
""" if args.impact_tick else "") + """
""" + ('''    sys.setcvar("pit_cross_input", "1200");
''' if args.cross_throws else "") + ('''    sys.wait(0.12);
    $desann.kill();
''' if args.throw_owner_death else "") + """
""" + (r"""
    while (!$desann.getIntKey("npc_saber_return")) { sys.waitFrame(); }
    vector hand = $desann.getJointPos($desann.getJointHandle("rhand"));
    vector blade = $desann.getVectorKey("npc_saber_position");
    vector middle = hand + (blade - hand) * """ + ("0.12" if args.return_victim == "reborn" else "0.20") + r""";
    float support = sys.trace(middle + '0 0 16', middle - '0 0 112', '-14 -14 0', '14 14 1', 1, $desann);
    vector normal = sys.getTraceNormal();
    if (support <= 0 || support >= 1 || normal_z < 0.7) {
        sys.println("NO_RETURN_VICTIM_FLOOR");
        return;
    }
    vector standing = sys.getTraceEndPos() + '0 0 0.5';
    sys.setSpawnArg("origin", standing);
    sys.setSpawnArg("name", "return_receiver");
""" + ('    sys.setSpawnArg("spawnflags", "32");\n    sys.setSpawnArg("leader", "");\n' if args.flight_realism is not None else "") + r"""
""" + ('    sys.setSpawnArg("cinematic", "1");\n    sys.setSpawnArg("team", "0");\n    sys.setSpawnArg("health", "3");\n' if args.return_victim == "reborn" else "") + r"""
    entity receiver = sys.spawn(""" + f'"{args.return_victim}"' + r""");
    receiver.becomePassive(1);
    receiver.setHealth(""" + ("3" if args.return_victim == "reborn" else "250") + r""");
    sys.println("RETURN_VICTIM floor=" + standing + " blade=" + blade + " hand=" + hand);
    while ($desann.getKey("saberFlightBase") != "" && $desann.getIntKey("npc_saber_return")) {
        sys.println("RETURN_SAMPLE base=" + $desann.getVectorKey("saberFlightBase") + " tip=" + $desann.getVectorKey("saberFlightTip") + " target=" + receiver.getOrigin());
        sys.wait(0.064);
    }
""" if args.return_victim else "") + (r"""
    while (!$desann.getIntKey("npc_saber_return")) { sys.waitFrame(); }
    sys.setSpawnArg("spawnclass", "rvTarget_LaunchProjectile");
    sys.setSpawnArg("def_projectile", "e11_bolt_projectile");
    entity emitter = sys.spawn("info_player_start");
    emitter.setAngles('-90 0 0');
    emitter.setOrigin($desann.getVectorKey("npc_saber_position") + '0 0 50');
    emitter.activate($player1);
    sys.println("FLIGHT_MISS");
    sys.wait(0.10);
    emitter.setOrigin($desann.getVectorKey("npc_saber_position") - '0 0 8');
    emitter.activate($player1);
    sys.println("FLIGHT_BOLT");
    sys.wait(0.10);
    emitter.setKey("def_projectile", "rocket_projectile");
    emitter.setOrigin($desann.getVectorKey("npc_saber_position") - '0 0 6');
    emitter.activate($player1);
    sys.println("FLIGHT_ROCKET");
""" if args.flight_missiles else "") + """
}
""")
    if args.spectator and args.opponent != "tavion":
        # The replacement has its own collision hull. An eye-height or mesh origin
        # cannot establish whether that hull fits on the chosen piece of walkway.
        spawn = next(i for i, command in enumerate(native) if command.startswith(
            f"spawn {args.opponent} name {args.opponent} "))
        native.insert(spawn + 1, "testMission call groundOpponent")
        functions.append("""
void groundOpponent() {
    entity opponent = $OPPONENT;
    vector origin = opponent.getOrigin();
    float support = sys.trace(origin + '0 0 32', origin - '0 0 128',
                              opponent.getMins(), opponent.getMaxs(), 273, opponent);
    vector normal = sys.getTraceNormal();
    vector rest = sys.getTraceEndPos() + '0 0 0.25';
    if (support <= 0 || support >= 1 || normal_z < 0.7) {
        sys.println("DUEL_PLACEMENT_REJECT support=" + support + " normal=" + normal);
        return;
    }
    float clear = sys.trace(rest, rest + '0 0 2', opponent.getMins(), opponent.getMaxs(), 273, opponent);
    if (clear < 1) {
        sys.println("DUEL_PLACEMENT_REJECT clearance=" + clear);
        return;
    }
    opponent.setOrigin(rest);
    opponent.setLinearVelocity('0 0 0');
    sys.println("DUEL_PLACEMENT actor=" + opponent.getName() + " origin=" + rest + " normal=" + normal);
}
""".replace("$OPPONENT", "$" + args.opponent))
    if args.hilt_recovery == "clear":
        functions.append("""
void sampleHiltEnergy() {
    while ($desann.getKey("npc_saber_position") == "") { sys.waitFrame(); }
    $desann.setKey("forcePower", "50");
    float dropped = 0;
    while (!dropped || !$desann.getIntKey("saber_active")) {
        if ($desann.getKey("saberDroppedVelocity") != "") { dropped = 1; }
        sys.println("HILT_ENERGY loose=" + ($desann.getKey("saberDroppedVelocity") != "")
                    + " energy=" + $desann.getIntKey("forcePower"));
        sys.waitFrame();
    }
}
""")
    if reload_hilt:
        functions.append("""
void sampleFallingHilt() {
    float deadline = sys.getTime() + 20;
    while ($desann.getKey("saberDroppedVelocity") == "" && sys.getTime() < deadline) {
        sys.waitFrame();
    }
    while ($desann.getKey("saberDroppedVelocity") != "" && $desann.getKey("saberSettledTime") == "") {
        sys.waitFrame();
        sys.println("HILT_SAMPLE " + sys.getTime() + " position=" + $desann.getKey("npc_saber_position")
                    + " velocity=" + $desann.getKey("saberDroppedVelocity"));
    }
}
""")
    if args.throw_alternate:
        cover = ""
        if args.throw_alternate not in ("clear", "gunner"):
            bottom = 12 if args.throw_alternate == "body-visible" else -48
            top = 12 if args.throw_alternate == "head-visible" else 100
            cover = f"""
    sys.setSpawnArg("name", "throw_screen");
    sys.setSpawnArg("origin", "831 -1200 0");
    sys.setSpawnArg("mins", "-7 -3 {bottom}");
    sys.setSpawnArg("maxs", "7 3 {top}");
    sys.setSpawnArg("solid", "1");
    entity screen = sys.spawn("func_static");
    screen.setContents(3); // CONTENTS_SOLID | CONTENTS_OPAQUE
"""
        functions.append("""
void presentAlternateTarget() {
    while ($desann.getKey("npc_saber_position") == "") { sys.waitFrame(); }
    sys.waitFrame();
    $desann.setKey("no_enemy_chase", "0");
    $desann.setKey("no_ranged_fire", "1");
    $desann.setKey("walking", "-1");
    $desann.setKey("taunting", "-1");
    $luke.becomePassive(0);
    sys.setSpawnArg("origin", "826 -1218 -31.75");
    sys.setSpawnArg("name", "alternate");
    entity other = sys.spawn("ALTERNATE_ACTOR");
    other.becomePassive(1);
""" + cover + """
    sys.println("HOMING_ALTERNATE designatedLuke=" + ($desann.getEnemy() == $luke));
}
""")
        functions[-1] = functions[-1].replace("ALTERNATE_ACTOR", "jan" if args.throw_alternate == "gunner" else "luke")
    if reload_hilt or args.reload_throw or args.reload_flight_audio or args.throw_owner_death or args.after_catch_disarm:
        # Save restoration recompiles script sources by filename. Give setup commands
        # a real map script so the snapshot can recreate its original program.
        for index, command in enumerate(native):
            if command.startswith('script "') and command.endswith('"'):
                name = f"setupExchange{index}"
                functions.append(f"void {name}() {{ {command[8:-1]}; }}\n")
                native[index] = f"testMission call {name}"
    cfg = home / "OpenJK" / f"{label}.cfg"
    if not args.native_only:
        cfg.write_text("\n".join(reference) + "\n", encoding="ascii")
    game = args.openjo.resolve().parent if args.openjo else None
    opts = dict(fs_basepath=str(game), fs_homepath=str(home), fs_game="OpenJK", r_fullscreen="0",
                r_mode="-1", r_customwidth="1920", r_customheight="1080", s_initsound="0", s_volume="0",
                s_musicvolume="0", s_volumeVoice="0", in_mouse="0", com_maxfps="60",
                com_maxfpsUnfocused="60", g_spskill=str(args.skill), con_notifytime="0")
    windows = {}
    if sys.platform == "win32":
        startup = subprocess.STARTUPINFO()
        startup.dwFlags |= subprocess.STARTF_USESHOWWINDOW
        startup.wShowWindow = 4
        windows = dict(startupinfo=startup, creationflags=subprocess.CREATE_NO_WINDOW)
    settings = [part for key, value in opts.items() for part in ("+set", key, value)]
    reference_files = [cfg.parent / "screenshots" / f"{stem}_{i}.png" for i in capture_indices]
    native_files = [profile / "jkx/screenshots" / f"{stem}_{i}.png" for i in capture_indices]
    for path in ([] if args.native_only else reference_files) + ([] if args.reference_only else native_files):
        path.unlink(missing_ok=True)
    reference_log = home / f"{label}.log"
    if not args.native_only:
        override = None
        try:
            if args.openjo_trace_module:
                source = args.openjo_trace_module.resolve(strict=True)
                destination = cfg.parent / source.name
                with source.open("rb") as src, destination.open("xb") as dst:
                    override = destination
                    shutil.copyfileobj(src, dst)
            with reference_log.open("wb") as log, battle_clock(
                    args.battle, cfg, reference_log, "wait 60", re.compile(rf"DUEL_DEATH .*actor=(?:luke|{args.opponent})\b", re.I),
                    args.battle_limit):
                subprocess.run([str(args.openjo.resolve()), *settings, "+devmap", "pit", "+exec", cfg.name],
                               cwd=home, stdout=log, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL,
                               timeout=120 + (len(exchanges) if args.clip_ffmpeg else 0) + (args.battle_limit * 3 if args.battle else 0), check=True, **windows)
        finally:
            if override:
                override.unlink()
        if args.openjo_trace_module:
            trace = reference_log.read_text(encoding="utf-8", errors="replace")
            for actor in (() if args.running_cut else ("luke", args.opponent) if args.spectator else (args.opponent,)):
                ticks = re.findall(rf"DUEL_TICK t=(\d+) actor={actor} .*?legs=(\w+)", trace, re.I)
                if not ticks:
                    raise RuntimeError(f"Missing instrumented OpenJK2 combat ticks for {actor}")
                entries = Counter(legs for i, (_, legs) in enumerate(ticks) if not i or ticks[i - 1][1] != legs)
                print(f"OpenJK2 {actor}: {len(ticks)} AI ticks, {int(ticks[-1][0])-int(ticks[0][0])} ms; "
                      f"leg clip entries {dict(entries)}")
            if args.from_spawn and not re.search(r"DUEL_POSE .*?actor=player .*?torso=BOTH_A", trace):
                raise RuntimeError("Authored-start player did not reach a sampled saber attack")
            if args.running_cut and not re.search(r"DUEL_POSE .*actor=player .*torso=BOTH_A2_T__B_ .*legs=BOTH_RUN2 ", trace):
                raise RuntimeError("OpenJK2 did not cut while running with the active saber")
            if "DUEL_POSE " not in trace:
                raise RuntimeError("Reference module did not report real Ghoul2 pose samples")
            if args.battle:
                deaths = re.findall(r"DUEL_DEATH .*", trace)
                if not deaths and "DUEL_FINISHED_limit" not in trace:
                    raise RuntimeError("OpenJK2 exited before a death or the observation limit")
                print(deaths[0] if deaths else "OpenJK2 observation limit reached with no recorded death")
    if args.reference_only:
        return
    native_cfg = profile / "jkx/configs" / cfg.name
    if args.replay_wound:
        save = profile / "jkx/savegames/pit_wounded_duel.save"
        if not save.is_file():
            raise RuntimeError("Run --wounded-checkpoint first to capture a real low-health Pit encounter")
        if args.wounded_disarm or (args.wound_directions and args.style == 1):
            # A failed save after death must never replay an earlier run's lock.
            save.with_name("pit_natural_lock_fixture.save").unlink(missing_ok=True)
        native = (wound_timing_commands() if args.wound_timing else
                  desann_guard_commands() if args.desann_guard else
                  neutral_aim_commands(args.style) if args.check_neutral_aim else
                  wound_replay_commands(args.style, args.wound_directions, args.wounded_disarm, args.wound_rest, args.wound_cut_pulse))
    # Damage and aiming experiments share this writable profile with ordinary duels.
    combat_mode = args.flight_realism or 0
    combat_settings = {"g_saberRealisticCombat": combat_mode, "g_saberAutoAim": 1, "g_saberAutoBlocking": 1}
    native[:0] = [command for key, value in combat_settings.items() for command in (f"set {key} {value}", key)]
    if args.flight_realism:
        native.append("set g_saberRealisticCombat 0")
    native_cfg.write_text("\n".join(native) + "\n", encoding="ascii")
    (profile / f"{label}-process.log").unlink(missing_ok=True)
    engine_log = profile / "jkx/logs" / f"{label}.log"
    engine_log.unlink(missing_ok=True)
    observation = None
    if args.sustain_throw or args.return_victim or args.impact_tick:
        observation = (re.compile(r"^DUEL_THROW_DISABLED"), re.compile(r"^DUEL_SABER_CATCH .*actor=desann"))
    if args.busy_guard and args.skill == 2:
        observation = re.compile(r"^SABER_BIND actor=reborn .*event=predicted_guard")
    elif args.busy_guard:
        observation = (re.compile(r"^JEDI_BUSY_GUARD .*actor=reborn clip=BOTH_ROLL_F .*moveEnd=0\b"),
                       re.compile(r"^DUEL_DUCK .*actor=reborn "),
                       re.compile(r"^SABER_POSE .*actor=reborn .*torso=BOTH_ROLL_F .*legs=BOTH_CROUCH"))
    if args.defender_leg_pose:
        observation = re.compile(rf"^JEDI_DODGE_LEGS .*actor=reborn clip={args.defender_leg_pose} ")
    if args.rank_style:
        expected_style = {"civilian": 1, "ltjg": 1, "crewman": 2, "ensign": 2, "lt": 3}[args.rank_style]
        if args.boss_class:
            expected_style = {"tavion": 5, "desann": 4}[args.boss_class]
        observation = re.compile(rf"^SABER_POSE .* actor=reborn .* torso=BOTH_A{expected_style}_")
    if args.duck_landing:
        observation = re.compile(r"^DUEL_LAND_DUCK .*actor=reborn ")
    if args.weak_guard:
        observation = re.compile(r"^DUEL_GUARD_BREAK .*attacker=luke defender=reborn power=2 defense=1 ")
    if args.single_frame_recoil:
        observation = re.compile(r"^SABER_BIND .* clip=BOTH_D1_[TB][RL]___ .* rate=1.000 .*event=blade_contact")
    if args.held_disarm:
        release = rf"^DUEL_HELD_DISARM .*actor=reborn cause={args.held_disarm} "
        observation = (re.compile(release),
                       re.compile(r"^DUEL_(?:SABER_CATCH|HILT_RECOVER) .*actor=reborn\b"),
                       re.compile(r"^JKX_DUELIST reborn BOTH_A"))
    if args.chase_voice:
        observation = re.compile(rf"^JEDI_PURSUIT_SPEECH .*actor={args.opponent} hunt=0 .*sound=[1-9]")
    if args.parry_fall:
        observation = (re.compile(r"^DUEL_PARRY_FALL .*actor=reborn "),
                       re.compile(r"^JKX_DUELIST reborn BOTH_A"))
    if args.npc_pull is not None:
        observation = re.compile(rf"^JEDI_PULL_INPUT .*actor=desann .*started={int(bool(args.npc_pull))}$")
        if args.protected_pull:
            observation = re.compile(r"^JEDI_THROW_RESIST .*actor=bystander caster=desann pull=1 .*noPenalty=1$")
        if args.require_pull_resist:
            running = int(args.require_pull_resist == "running")
            observation = re.compile(rf"^JEDI_THROW_RESIST .*actor=luke caster=desann pull=1 both={1-running} running={running} ")
    if args.npc_grip:
        if args.npc_grip == 1:
            observation = (re.compile(r"^DUEL_GRIP_REPEL .*actor=luke caster=desann rank=1"),
                           re.compile(r"^JEDI_GRIP_RECOVERY .*actor=desann"))
        else:
            observation = re.compile(r"^DUEL_GRIP_RECOVERED .*actor=luke .*choked=1")
    if args.require_grip_voice:
        observation = re.compile(r"^JEDI_GRIP_TAUNT .*actor=desann .*sound=[1-9]")
    if args.require_choke_voice:
        observation = re.compile(r"^JEDI_CHOKE_PAIN .*actor=luke .*sound=[1-9]")
    clock_commands = f"waitMsec 1000\ntestMission player1\ntestMission luke\ntestMission {args.opponent}"
    if reload_hilt:
        observation = re.compile(r"^DUEL_HILT_DROP .*actor=desann target=luke")
        clock_commands = "waitMsec 32\ntestMission player1"
    if args.throw_owner_death:
        observation = re.compile(r"^LOOSE_SABER_RELEASE .*owner=desann hp=-?\d+ ")
        clock_commands = "wait 2\ntestMission player1"
    with pit_fixture_script(profile, args.wrist_wall or args.hilt_recovery in ("blocked", "airborne", "follower", "ledge") or args.return_wall, functions), battle_clock(args.battle and not (args.reload_throw or args.reload_flight_audio), native_cfg, engine_log,
                      clock_commands, re.compile(r"^LOOSE_SABER_EXPIRE " if args.throw_owner_death else rf"testMission: name=(?:luke|{args.opponent}) health=(?:0\b|-\d+)"),
                      20 if reload_hilt else args.battle_limit, observation):
        log = native_run(root / ".install/jkx.exe", root / ".install", args.q4.resolve(),
                     profile, root / ".tmp/jkx/runtime-cache", label,
                     ["+set", "g_skill", str(args.skill), "+set", "developer", "1",
                      "+set", "d_animation", "3", "+set", "d_ai", "2", "+set", "d_weapon", "2",
                      "+set", "d_saberBattleLog", "1", "+set", "com_skipLoadingContinue", "1",
                      "+set", "com_loadingContinueAutoAdvance", "1", "+set", "r_mode", "-1",
                      "+set", "r_windowWidth", "1920", "+set", "r_windowHeight", "1080",
                      "+exec", f"configs/{cfg.name}"], 150 + (args.battle_limit * 3 if args.battle else 0), visible=True)
    if re.search(r"(?m)^(?:FATAL|ERROR):", log):
        raise RuntimeError(f"Engine error in {engine_log}")
    if args.after_catch_disarm:
        trace = engine_log.read_text(errors="replace")
        before, replay = trace.split("DISARM_RESTORED ", 1)
        launch = re.search(r"^DUEL_FORCE_START t=\d+ actor=desann power=force_saber_throw_level ", before, re.M)
        assert launch
        flight, caught = re.split(r"(?m)^DUEL_SABER_CATCH t=\d+ actor=desann$", before[launch.end():], maxsplit=1)
        angles = re.findall(r"^SABER_FLIGHT_AXIS .*? angles=(.+?) socket=", flight, re.M)[-1]
        sample = re.search(r"^CAUGHT_HILT angles=(.+?) facing=(.+?) turned=(.+)$", caught, re.M)
        assert sample and sample[1] == angles
        def yaw(value):
            return float(value.strip("' ").split()[1])
        assert abs((yaw(sample[3]) - yaw(sample[2])) % 360 - 90) < 0.1, sample[0]
        for segment in (caught.split("DISARM_ORIGINAL ", 1)[1], replay):
            assert re.findall(r"^TEST_SABER_DISARM actor=desann dropped=1 angles=(.+)$", segment, re.M) == [angles]
        print(f"Desann retained the caught orientation {angles} on both held disarms after turning 90 degrees.")
    for key, value in combat_settings.items():
        receipt = re.search(rf'^"{key}" is:"([^"]*)"', log, re.M)
        if not receipt or receipt[1] != str(value):
            raise RuntimeError(f"Pit duel did not start with {key}={value}")
    if args.check_swing_audio:
        required = {("desann", 4)} if args.battle else {("player1", args.style), ("tavion", 5)}
        check_swing_audio(engine_log.read_text(encoding="utf-8", errors="replace"), root, required)
    if args.wound_movement:
        check_wound_movement(engine_log.read_text(encoding="utf-8", errors="replace"))
        return
    if args.replay_wound or args.wounded_checkpoint:
        wound_log = engine_log.read_text(encoding="utf-8", errors="replace")
        if "Savegame script checksum mismatch" in wound_log:
            raise RuntimeError("Pit restarted instead of restoring the duel. Regenerate the isolated save with --wounded-checkpoint.")
        check_player_finisher_health(wound_log)
    if args.desann_guard:
        report_desann_guard(engine_log.read_text(encoding="utf-8", errors="replace"))
        return
    if args.check_neutral_aim:
        check_neutral_aim(engine_log.read_text(encoding="utf-8", errors="replace"))
        return
    if args.wound_timing:
        report_wound_timing(engine_log.read_text(encoding="utf-8", errors="replace"))
        return
    if args.replay_wound:
        if args.wounded_disarm:
            trace = engine_log.read_text(encoding="utf-8", errors="replace")
            check_natural_lock_restore(trace, disarm=args.wounded_disarm)
            if args.wounded_disarm == "push":
                return
            delay = 0 if args.wounded_disarm == "recover" else 3
            trial = trace.split(f"WOUND_INPUT_{delay}_30_stationary ", 1)[1].split("WOUND_INPUT_END", 1)[0]
            health = report_player_lock_results(trial)
            disarm = re.search(r"^SABER_LOCK_FINISH t=(\d+) victor=tavion loser=player1 outcome=disarm applied=1 hp=(\d+)", trial, re.M)
            assert disarm and int(disarm[2]) in health and 0 < int(disarm[2]) <= 25
            assert re.search(rf"^SABER_UNLOCK time={disarm[1]} .*result=0 .*winner=tavion strength=[1-9]", trial, re.M)
            assert re.search(rf"^SABER_HILT_SOUND t={disarm[1]} owner=player1 sample=saber_off ", trial, re.M)
            later = trial[disarm.end():]
            release = re.search(rf"^SABER_RELEASE t={disarm[1]} actor=player1 .*?clipEnd=(\d+)", trial, re.M)
            attack = re.search(r"^SABER_BIND actor=player1 .*?clip=BOTH_[SA]2_\S+ .*?start=(\d+)", later, re.M)
            if args.wounded_disarm == "death":
                hits = re.findall(r"^JKX_DUELIST_HIT tavion player1 (-?\d+) t=(\d+)", later, re.M)
                assert release and hits and int(hits[-1][0]) <= 0
                assert int(disarm[1]) < int(hits[-1][1]) < int(release[1])
                assert not attack and "JKX_PLAYER_SABER_CATCH" not in later
                print(f"Tavion disarmed the player at {disarm[1]} ms and landed a lethal hit at {hits[-1][1]} ms")
                return
            assert release and attack and int(attack[1]) >= int(release[1]), (release, attack)
            if args.wounded_disarm == "evade":
                strike = re.search(r"^SABER_BIND actor=player1 .*?clip=BOTH_A2_.*?start=(\d+)", later, re.M)
                assert strike and int(strike[1]) >= int(attack[1])
                health_at_end = re.findall(r"^testMission: name=player1 health=(-?\d+)", later, re.M)
                assert health_at_end and min(map(int, health_at_end)) > 0, health_at_end
            recovery = later[:attack.start()]
            catches = re.findall(r"^SABER_HILT_SOUND t=(\d+) owner=player1 sample=sound/jk2/weapons/saber/saber_catch.wav ", recovery, re.M)
            assert len(catches) == 1 and recovery.count("JKX_PLAYER_SABER_CATCH") == 1
            assert int(disarm[1]) < int(release[1]) <= int(catches[0]) <= int(attack[1])
            heights = re.findall(r"^testMission: name=player1 .*?origin=\([-\d.]+ [-\d.]+ ([-\d.]+)\)", trial, re.M)
            assert heights and min(map(float, heights)) >= -60
            print(f"Player release ended at {release[1]} ms, next attack started at {attack[1]} ms")
            print(disarm[0])
            for event in re.findall(r"^(?:PLAYER_HILT_SETTLE|JKX_PLAYER_SABER_CATCH|SABER_HILT_SOUND|JKX_DUELIST_HIT)\b.*$", later, re.M):
                print(event)
            return
        report_wound_trials(engine_log.read_text(encoding="utf-8", errors="replace"), args.style,
                            args.require_wounded_lock, args.wound_directions, args.wound_rest, args.wound_cut_pulse)
        return
    if args.spectator and args.opponent != "tavion":
        placed = re.search(rf"^DUEL_PLACEMENT actor={args.opponent} origin=.+$", log, re.M)
        if not placed:
            raise RuntimeError(f"No verified standing room for {args.opponent} in {engine_log}")
        print(placed[0])
    if args.check_torso_power and args.battle:
        check_torso_power(engine_log.read_text(encoding="utf-8", errors="replace"),
                          root / "references/OpenJK/codeJK2/game", ("luke", args.opponent))
    if args.battle and "DUEL_FINISHED_limit" in log:
        report_battle_timeout(engine_log.read_text(encoding="utf-8", errors="replace"), args.opponent)
    if "EXCHANGE_DONE" not in log or any(not p.is_file() for p in native_files + ([] if args.native_only else reference_files)):
        raise RuntimeError("Incomplete Pit capture sequence")
    if args.running_cut and not re.search(r"testMissionAnim: name=player1 .*legsClip=BOTH_RUN2 torsoClip=BOTH_A2_T__B_", log):
        raise RuntimeError("JKX did not cut while running with the active saber")
    if args.taunt_approach:
        trace = engine_log.read_text(encoding="utf-8", errors="replace")
        close = re.search(r"^DUEL_TAUNT_CLOSE t=(\d+) actor=luke reach=(-?\d+)$", trace, re.M)
        if not close or int(close[2]) > 64 or not re.search(
                rf"^DUEL_DECIDE t={close[1]} actor=luke request=[1-9]\d* ", trace, re.M):
            raise RuntimeError("Luke failed to request an attack on the decision tick that ended his taunt")
        if not re.search(rf"^DUEL_BLADE_TRAVEL t={close[1]} actor=luke active=1 .*torso=BOTH_S[123]_",
                         trace, re.M):
            raise RuntimeError("Luke's blade or attack startup pose failed to follow the close-range request")
        print(f"Luke broke his taunt and requested attack at {close[1]} ms, predicted reach {close[2]}")
    if args.rank_style:
        trace = engine_log.read_text(encoding="utf-8", errors="replace")
        if not re.search(rf"^JEDI_OPENING_STYLE actor=reborn rank={args.rank_style} style={expected_style}$", trace, re.M):
            raise RuntimeError(f"Missing opening style {expected_style} for Reborn rank {args.rank_style}")
        for tick, clip in re.findall(rf"^SABER_POSE t=(\d+) actor=reborn .*?torso=(BOTH_A{expected_style}_\w+) ", trace, re.M):
            if re.search(rf"^SABER_BIND actor=reborn .*?clip={clip} .*? start={tick} ", trace, re.M):
                print(f"Reborn rank {args.rank_style} bound and played {clip} at {tick} ms")
                break
        else:
            raise RuntimeError(f"No same-tick style {expected_style} cut on rank {args.rank_style}")
    if args.overlap_path:
        trace = engine_log.read_text(encoding="utf-8", errors="replace")
        before, removed, after = trace.partition("PATH_BLOCKER_REMOVED")
        if not removed or not re.search(r"^JEDI_DIRECT_PATH .* actor=luke result=startsolid hit=path_blocker$", before, re.M):
            raise RuntimeError("Luke did not reject the direct path while the fixture intersected his hull")
        if not re.search(r"^JKX_DUELIST_HIT luke tavion ", after, re.M):
            raise RuntimeError("Luke did not reach and damage Tavion after removing the obstacle")
    if args.reload_flight_audio:
        trace = engine_log.read_text(encoding="utf-8", errors="replace")
        original, restored = trace.split("NPC_FLIGHT_ORIGINAL ", 1)[1].split("NPC_FLIGHT_RESTORED ", 1)
        restored, return_only = restored.split("NPC_RETURN_RESTORED ", 1)
        return_original = original.split("NPC_RETURN_ORIGINAL ", 1)[1]
        catch = r"^DUEL_SABER_CATCH t=(\d+) actor=desann$"
        catch_time = re.search(catch, original, re.M)[1]
        for section, cues in ((original, ("saberspin2", "saberhum2")),
                              (restored, ("saberspin2", "saberhum2")),
                              (return_only, ("saberhum2",))):
            assert not re.search(r"^SABER_HELD_HUM .*actor=player1 ", section, re.M), "Idle spectator hum restarted"
            completed = re.search(catch, section, re.M)
            assert completed and completed[1] == catch_time
            snapshots = re.findall(r"SOUND_OUTPUT .*?SOUND_VOICES_END", section[:completed.start()], re.S)
            assert len(snapshots) == len(cues)
            for snapshot, cue in zip(snapshots, cues, strict=True):
                voices = re.findall(r"^SOUND_VOICE .+?state=playing .+?sample=sound/jk2/weapons/saber/(saberspin2|saberhum2)\.wav$", snapshot, re.M)
                assert len(re.findall(r"^SOUND_VOICE .+?state=playing .+?sample=sound/jk2/weapons/saber/saberhum4\.wav$", snapshot, re.M)) == 1
                assert voices == [cue], (cue, voices)
            assert f"SABER_HELD_HUM t={int(catch_time) + 16} actor=desann sample=" in section
        recheck = r"^DUEL_RECHECK .*actor=desann .+$"
        decisions = re.findall(recheck, original, re.M)
        assert decisions and decisions == re.findall(recheck, restored, re.M), decisions
        for section in (original, restored):
            assert section.count("DUEL_THROW_DISABLED") == 1
            assert not re.search(r"^DUEL_FORCE_START .*actor=desann power=force_saber_throw_level ", section, re.M)
        transition = r"^SABER_FLIGHT_SOUND .* actor=desann .*"
        def before_catch(section, pattern):
            return re.findall(pattern, section[:re.search(catch, section, re.M).start()], re.M)
        events = before_catch(original, transition)
        assert len(events) == 1 and events == before_catch(restored, transition)
        assert not before_catch(return_only, transition)
        poses = r"^SABER_FLIGHT_AXIS t=(\d+) hilt=\S+ (.+)$"
        first = before_catch(original, poses)
        tail = before_catch(return_original, poses)
        assert first and first == before_catch(restored, poses)
        assert tail and tail == before_catch(return_only, poses)
        print(f"Desann restored both flight loops and caught on the same tick; {len(first)} matching poses from outbound and {len(tail)} from return.")
        return
    if args.reload_throw:
        check_flight_reload(engine_log.read_text(encoding="utf-8", errors="replace"))
        return
    if args.defender_leg_pose:
        trace = engine_log.read_text(encoding="utf-8", errors="replace")
        gates = re.findall(rf"^JEDI_DODGE_LEGS t=(\d+) actor=reborn clip={args.defender_leg_pose} end=(\d+)", trace, re.M)
        if not any(int(end) > int(tick) and re.search(
                rf"^SABER_POSE t={tick} actor=reborn .*?torso=(?!BOTH_DODGE_)\w+ ", trace, re.M) for tick, end in gates):
            raise RuntimeError("No eligible body dodge rejected during the specified leg pose with a sampled torso")
        print(f"Reborn {args.defender_leg_pose} dodge exclusions (decision, clip end):", gates[:4])
    if args.busy_guard and args.skill == 2:
        trace = engine_log.read_text(encoding="utf-8", errors="replace")
        if re.search(r"^JEDI_BUSY_GUARD .*actor=reborn ", trace, re.M):
            raise RuntimeError("The rank-three hard defender missed the quick-reaction exception")
        for clip, tick in re.findall(r"^SABER_BIND actor=reborn .*?clip=(\w+) .*?start=(\d+) .*?event=predicted_guard$", trace, re.M):
            previous = re.search(rf"^SABER_POSE t={int(tick)-16} actor=reborn .*?torso=BOTH_ROLL_F .*?end=(\d+) ", trace, re.M)
            if previous and int(previous[1]) - int(tick) > 300 and re.search(
                    rf"^SABER_POSE t={tick} actor=reborn .*?torso={clip} ", trace, re.M):
                print(f"Quick reaction at {tick} ms: Reborn played {clip} with the prior roll due at {previous[1]}")
                break
        else:
            raise RuntimeError("No hard-difficulty predicted parry replacing the long roll")
    elif args.busy_guard:
        trace = engine_log.read_text(encoding="utf-8", errors="replace")
        busy = re.findall(r"^JEDI_BUSY_GUARD t=(\d+) actor=reborn clip=BOTH_ROLL_F move=\d+ torsoEnd=(\d+) moveEnd=(-?\d+)$", trace, re.M)
        for tick, end, move_end in busy:
            if int(end) - int(tick) <= 300 or int(move_end) - int(tick) > 300:
                continue
            duck = re.search(rf"^DUEL_DUCK t={tick} actor=reborn duration=\d+ height=([-\d.]+) ", trace, re.M)
            if not duck or float(duck[1]) <= -22:
                continue
            if re.search(rf"^SABER_BIND actor=reborn .*? start={tick} .*?event=predicted_guard$", trace, re.M):
                raise RuntimeError(f"Reborn started a predicted parry during the occupied torso at {tick}")
            if re.search(rf"^SABER_POSE t={int(tick)+16} actor=reborn .*?torso=BOTH_ROLL_F .*?end={end} legs=BOTH_CROUCH", trace, re.M):
                print(f"Reborn ducked at {tick} ms with roll torso until {end} and saber move until {move_end}")
                break
        else:
            raise RuntimeError("No confirmed independent torso busy defense and duck against Luke")
    if args.engage_tavion:
        trace = engine_log.read_text(encoding="utf-8", errors="replace")
        if args.trace_pose:
            from saber_pose_replay import compare_actor
            skipped = re.findall(r"^SABER_BOUNDS_SKIP t=(\d+) target=tavion posedHit=(\d+) wall=(\S+)$", trace, re.M)
            missed = [(tick, wall) for tick, hit, wall in skipped if int(hit)]
            print(f"Player rays omitted by the actor bounds query while Tavion held a saber: {len(skipped)}, "
                  f"posed hits on the unobstructed segment: {len(missed)}")
            if missed:
                raise RuntimeError(f"Actor bounds excluded posed Tavion contacts (time, wall fraction): {missed}")
            compare_actor(trace, root / ".install/jkx/models/jk2", "tavion", "tavion")
        if args.check_shielded_contact:
            check_shielded_contact(trace)
            return
        if args.wounded_checkpoint:
            trace = check_wounded_replay(trace)
        if args.reload_player_pain:
            trace = check_pain_reload(trace)
        if args.check_player_pain:
            wounds = re.findall(r"^SABER_WOUND t=(\d+) actor=player1 damage=(\d+) clip=(BOTH_PAIN[23]) both=(\d) end=(\d+)$", trace, re.M)
            poses = re.findall(r"^SABER_POSE t=(\d+) actor=player1 move=(\d+) torso=(\S+) frame=(\d+) start=(-?\d+) end=-?\d+ legs=(\S+) frame=(\d+)", trace, re.M)
            completed = []
            for start, damage, clip, both, end in wounds:
                frames = [p for p in poses if int(start) < int(p[0]) < int(end)]
                if not frames or any(p[1] != "1" or p[2] != clip or p[4] != start for p in frames):
                    continue
                if both == "1" and any(p[5] != clip or p[3] != p[6] for p in frames):
                    continue
                if int(frames[-1][3]) > int(frames[0][3]) and int(end) - int(frames[-1][0]) <= 16 and any(
                        int(end) <= int(p[0]) <= int(end) + 64 and p[2] != clip for p in poses):
                    completed.append((clip, int(damage), int(end) - int(start)))
            if not completed:
                raise RuntimeError("No complete player saber pain pose with timed release")
            print("Verified player saber wound clips, damage and duration:", completed)
        offense = re.search(r"^DUEL_PLAYER_OFFENSE (\d+)", trace, re.M)
        assert offense, "Missing player saber offense rank"
        locks = re.findall(r"^SABER_LOCK_ALIGN .+$", trace, re.M)
        finishers = re.findall(r"^SABER_LOCK_FINISH .+$", trace, re.M)
        print(f"Player offense {offense[1]}, lock entries {len(locks)}, finishers {len(finishers)}")
        report_player_lock_results(trace)
        for event in finishers:
            print(event)
        positions = re.findall(r"^testMission: name=player1 .*? origin=\(([-.\d ]+)\)", trace, re.M)
        if not positions or any(float(position.split()[2]) < -60 for position in positions):
            raise RuntimeError("Player left the upper arena floor or no route samples were recorded")
        sweeps = re.findall(r"^SABER_PLAYER_SWEEP t=(\d+) move=(\d+) power=(\d+) baseDamage=([\d.]+) "
                            r"hiltBlocked=(\d) rays=(\d+) actorTests=(\d+) victims=(\d+) guard=(\d)$", trace, re.M)
        strikes = [s for s in sweeps if float(s[3]) >= 1]
        report_swing_reach(trace, strikes)
        check_fast_player_sweeps(trace, sweeps)
        if args.player_speed and args.style == 2:
            check_pit_force_speed(trace, sweeps, args.player_speed)
        if not strikes:
            raise RuntimeError("No player damage-trace pass during a committed attack")
        obstructed = [s for s in strikes if s[4] == "1"]
        if any(int(s[5]) == 0 for s in obstructed):
            raise RuntimeError("An obstructed wrist cancelled a committed blade sweep")
        print(f"Blade rays sampled with an obstructed wrist: {sum(int(s[5]) for s in obstructed)}")
        rays = re.findall(r"^SABER_PLAYER_RAY t=(\d+) target=(\S+) localStart=\([^)]+\) localEnd=\([^)]+\) "
                          r"bounds=(\d) front=(\d) back=(\d) spans=(-?\d+)$", trace, re.M)
        if len(rays) != sum(int(s[6]) for s in strikes):
            raise RuntimeError("Missing posed-ray diagnostics for a player attack candidate")
        tavion_rays = [r for r in rays if r[1] == "tavion"]
        surface_hits = re.findall(
            r"^SABER_HIT_LOCATION t=\d+ victim=tavion surface=(\w+) fraction=([\d.]+) quarters=(\d+) "
            r"crossed=([01]) normal=\(([^)]+)\) sweep=\(([^)]+)\)$", trace, re.M)
        locations = [hit[:3] for hit in surface_hits]
        oblique = 0
        crossings = 0
        for _, _, _, crossed, normal_text, sweep_text in surface_hits:
            if crossed == "1":
                normal = tuple(map(float, normal_text.split()))
                sweep = tuple(map(float, sweep_text.split()))
                if len(normal) != 3 or abs(math.hypot(*normal) - 1.0) > 0.003:
                    raise RuntimeError(f"Invalid posed surface normal {normal_text}")
                crossings += 1
                if abs(sum(a * b for a, b in zip(normal, sweep, strict=True))) < 0.95:
                    oblique += 1
        print(f"Tavion posed surface crossings: {crossings}, oblique to blade travel: {oblique}")
        print(f"Tavion contact surfaces, health fractions and quarter-damage weights: {sorted(set(locations))}")
        print(f"Attacking rays tested against Tavion: {len(tavion_rays)}, crossing render bounds "
              f"{sum(r[2] == '1' for r in tavion_rays)}, hitting a posed triangle in either direction "
              f"{sum('1' in r[3:5] for r in tavion_rays)}, with body intervals "
              f"{sum(int(r[5]) > 0 for r in tavion_rays)}")
        for tick, target, _, front, back, spans in rays:
            if int(spans) < 0 or ("1" in (front, back) and int(spans) == 0):
                print(f"Inspect candidate at {tick} ms against {target}: front={front}, back={back}, spans={spans}")
        print(f"Player attack passes: {len(strikes)}, obstructed hilt {sum(int(s[4]) for s in strikes)}, "
              f"posed actor tested {sum(int(s[6]) > 0 for s in strikes)}, "
              f"victim contact {sum(int(s[7]) > 0 for s in strikes)}, "
              f"blade interception {sum(int(s[8]) for s in strikes)}")
        hits = re.findall(r"^JKX_DUELIST_HIT (player1|tavion) (player1|tavion) -?\d+ t=(\d+) damage=([1-9]\d*)", trace, re.M)
        check_player_pass_damage(trace, hits)
        if not args.player_jump_attack and not any(float(fraction) > 0 for _, fraction, _ in locations):
            raise RuntimeError("Player exchange produced no classified Tavion surface contact. "
                               f"Recorded damaging contacts: {hits}")
        if not args.player_jump_attack and {(attacker, victim) for attacker, victim, _, _ in hits} != {("player1", "tavion"), ("tavion", "player1")}:
            raise RuntimeError(f"Missing reciprocal damage in the player-Tavion exchange: {hits}")
        print("Damaging player-Tavion contacts:", hits)
        if args.check_torso_power:
            check_torso_power(trace, root / "references/OpenJK/codeJK2/game", ("player1", "tavion"))
        if args.locked_jump_attack:
            assert "DUEL_WEAPON_LOCK 1" in trace
            assert re.search(r"^SABER_BIND actor=player1 .*clip=BOTH_S3_", trace, re.M)
            assert not re.search(r"^SABER_BIND actor=player1 .*event=jump_attack$", trace, re.M)
            print("Scripted weapon lock allowed the strong windup and withheld its jump attack.")
        elif args.player_jump_attack:
            assert "DUEL_WEAPON_LOCK 0" in trace
            assert float(re.search(r"^PLAYER_LEAP_GRAVITY (\S+)", trace, re.M)[1]) == 800
            check_player_jump_attack(trace)
        elif args.player_lunge:
            check_player_lunge(trace)
        elif args.style:
            check_player_style_contact(trace, args.style, strikes)
    if reload_hilt:
        check_dropped_hilt_reload(engine_log.read_text(encoding="utf-8", errors="replace"))
        return
    for actor, power, before, after in re.findall(
            r"^DUEL_FORCE_START t=\d+ actor=(\w+) power=(\w+) energy=(\d+) after=(\d+)", log, re.M):
        if before != after:
            raise RuntimeError(f"{actor} spent Force energy starting {power}: {before} -> {after}")
        print(f"{actor} started {power} at {before} energy and kept {after}")
    if args.player_speed and "power=force_speed_level energy=" not in log:
        raise RuntimeError("Missing Force energy observation for the speed response")
    if args.player_speed and "JKX_DUELIST_FORCE tavion force_speed_level" not in log:
        raise RuntimeError("Tavion did not match the player's Force Speed")
    if args.player_lightning:
        trace = engine_log.read_text(encoding="utf-8", errors="replace")
        guards = re.findall(r"^DUEL_JUMP_GUARD t=(\d+) actor=tavion .*? move=(\d+) accepted=1$", trace, re.M)
        if not guards:
            raise RuntimeError("Tavion never accepted a jump guard in the lightning exchange")
        for tick, move in guards:
            if not re.search(rf"^SABER_POSE t={tick} actor=tavion move={move} torso=BOTH_P1_S1_B[LR] ", trace, re.M):
                raise RuntimeError(f"Tavion lost her lower guard on its starting tick at {tick} ms")
        print(f"Tavion retained {len(guards)} lower jump guards through the sampled pose")
    if args.player_grip:
        trace = engine_log.read_text(encoding="utf-8", errors="replace")
        repelled = re.findall(r"^DUEL_GRIP_REPEL t=(\d+) actor=tavion caster=player1 rank=1 pushed=(\d)", trace, re.M)
        if args.require_deflect_voice:
            spoken = re.findall(r"^JEDI_DEFLECT_VOICE t=(\d+) actor=tavion event=([123]) sound=([1-9]\d*) until=(\d+)$", trace, re.M)
            if not spoken:
                raise RuntimeError("No numbered deflection voice played on repulsion")
            for tick, event, duration, until in spoken:
                with wave.open(str(root / f".install/jkx/sound/jk2/chars/tavion/misc/deflect{event}.wav")) as sound:
                    expected = 1000 * sound.getnframes() / sound.getframerate()
                if tick not in {t for t, _ in repelled} or abs(int(duration) - expected) > 2 or int(until) - int(tick) != 3000:
                    raise RuntimeError(f"Deflection voice mismatch: {tick}, {event}, {duration}, {until}")
                print(f"Tavion spoke deflect{event} at {tick} ms for {duration} ms")
        captured = re.findall(r'^"force_grip_target"\s+(?:\^7)?"([1-9]\d*)"', trace, re.M)
        if args.player_grip == 1 and (not repelled or captured):
            raise RuntimeError("The rank-one Grip input did not produce the expected repulsion")
        escapes = re.findall(r"^DUEL_GRIP_ESCAPE t=(\d+) actor=tavion caster=player1 evasion=(\d+) skill=(\d+) pushed=(\d)", trace, re.M)
        if args.player_grip > 1 and not (captured or escapes):
            raise RuntimeError("The player never held Tavion with the granted Grip rank")
        released = re.findall(r"^GRIP_RELEASE_PLAYER\s*$(.*?)^GRIP_RELEASE_TAVION\s*$(.*?)^GRIP_RELEASE_END\s*$",
                              trace, re.M | re.S)
        if len(released) != 3:
            raise RuntimeError("Missing one of the three post-release samples")
        for player, defender in released:
            for key, state in (("force_grip_target", player), ("force_grip_owner", defender),
                               ("force_grip_until", defender)):
                if re.search(rf'^"{key}"\s+(?:\^7)?"[1-9]\d*"', state, re.M):
                    raise RuntimeError(f"{key} remained active after releasing Grip")
        print(f"Grip rank {args.player_grip}: {len(repelled)} repulsions, {len(captured)} held samples, {len(escapes)} escapes")
    if args.spectator and not args.battle and any(f"JKX_DUELIST {actor} BOTH_A" not in log for actor in ("luke", args.opponent)):
        raise RuntimeError("Expected both duelists to attack in the spectator run")
    if args.spectator and args.skill < 2:
        last_guard = {}
        trace = engine_log.read_text(encoding="utf-8", errors="replace")
        deadlines = {(actor, int(now)): int(due) for now, actor, due in re.findall(
            r"^DUEL_DECIDE t=(\d+) actor=(\S+) .*? due=(\d+) ", trace, re.M)}
        # Jedi_SaberBlock evaluates predicted threats at the AI decision interval.
        # An actual blade impact may legally select a parry between those decisions.
        for actor, timestamp in re.findall(r"^SABER_BIND actor=(\S+) .*? start=(\d+) end=\d+ event=predicted_guard$", trace, re.M):
            # A 100 ms decision can land 96 or 112 ms after the previous one
            # when sampled on 16 ms physics frames. Check the actual AI clock.
            now = deadlines[actor, int(timestamp)] if deadlines else int(timestamp)
            if actor in last_guard and now - last_guard[actor] < 100:
                raise RuntimeError(f"{actor} restarted predicted guard after {now - last_guard[actor]} ms")
            last_guard[actor] = now
    if args.spectator or args.openjo_trace_module:
        native_trace = engine_log.read_text(encoding="utf-8", errors="replace")
        if args.require_library_moves:
            for actor in ("luke", args.opponent):
                if not re.search(rf"^SABER_BIND actor={re.escape(actor)} .*?clip=BOTH_\w+ ", native_trace, re.M):
                    raise RuntimeError(f"No Outcast saber animation bound for {actor}")

        if args.compare_combat_log:
            compare_combat_decisions(baseline_combat, native_trace)
        if args.opponent == "tavion" and args.battle in ("bridge", "walkway"):
            check_combat_early_returns(native_trace)
        if args.after_catch_disarm:
            # The ordinary fight has one timeline. The paired disarm assertions above cover the replay.
            native_trace = native_trace.split("DISARM_RESTORED ", 1)[0]
        if args.battle:
            check_npc_lock_finishers(native_trace)
        if args.wall_chase:
            check_wall_chase(native_trace, args.wall_chase)
        if args.wall_lane and len(re.findall(r"^473121(?:\.0+)?\s*$", native_trace, re.M)) != 4:
            raise RuntimeError("Pit wall lane did not present both inner faces 38 units from its centerline at both stations")
        if args.check_blade_length:
            check_blade_length(native_trace, "luke", 40)
            check_blade_length(native_trace, args.opponent, {"desann": 48, "reborn": 32, "tavion": 40}[args.opponent])
        if args.lost_walkway:
            marker = re.search(r"^473120(?:\.0+)?\s*$", native_trace, re.M)
            if not marker:
                raise RuntimeError("The actors never reached the controlled walkway separation")
            after = native_trace[marker.end():]
            hit = re.search(r"^JKX_DUELIST_HIT (luke tavion|tavion luke) \d+ t=(\d+) damage=[1-9]\d* ", after, re.M)
            if not hit:
                raise RuntimeError("No damaging saber exchange observed after the controlled walkway separation")
            heights = {}
            for tick, actor, height in re.findall(r"^DUEL_STATE t=(\d+) actor=(luke|tavion) .*? grounded=1 z=([-\d.]+)",
                                                  after[:hit.start()], re.M):
                heights.setdefault(tick, {})[actor] = float(height)
            if not any("luke" in pair and "tavion" in pair and abs(pair["tavion"] - pair["luke"] - 120) < 1
                       for pair in heights.values()):
                raise RuntimeError("No grounded sample of the original 120-unit walkway separation")
            print(f"After the 120-unit walkway separation: {hit[1]} damaging contact at {hit[2]} ms")
        if args.spectator:
            report_attack_playback(native_trace)
            if args.hold_throw:
                if args.flight_realism is not None and re.search(r"^JKX_DUELIST_HIT player1 ", native_trace, re.M):
                    raise RuntimeError("The spectator's saber hit a participant in the flight fixture")
                before, allowed, after = native_trace.partition("DUEL_THROW_ALLOWED")
                launch, disabled, held = after.partition("DUEL_THROW_DISABLED")
                starts = r"^DUEL_FORCE_START t=(\d+) actor=desann power=force_saber_throw_level "
                if not (allowed and disabled and "DUEL_THROW_SUPPRESSED " in before and
                        not re.search(starts, before + held, re.M) and len(re.findall(starts, launch, re.M)) == 1):
                    raise RuntimeError("Expected one authorized launch between the two scripted holds")
                print("Desann suppressed an eligible throw, launched once with permission, then held fire again")
                if args.flight_strafe:
                    check_flight_strafe(held)
                elif args.throw_owner_death:
                    release = re.search(r"^LOOSE_SABER_RELEASE t=(\d+) owner=desann hp=(-?\d+) ", held, re.M)
                    expiry = re.search(r"^LOOSE_SABER_EXPIRE t=(\d+) death=(\d+) settled=(\d+)", held, re.M)
                    if not release or int(release[2]) > 0 or not expiry:
                        raise RuntimeError("Desann's airborne hilt did not survive his death through expiry")
                    end, death, settled = map(int, expiry.groups())
                    if death != int(release[1]) or not death < settled <= end or end - death <= 5000:
                        raise RuntimeError("Dead owner's saber expired before settlement or retail timeout")
                    first, separator, replay = held.partition("DEAD_HILT_LOAD")
                    for interval in (first, replay):
                        touch = re.search(r"^DEAD_HILT_CONTACT offset=(.*?) mins=(.*?) maxs=(.*?) ownerSlot=(\d+)", interval, re.M)
                        assert touch and int(touch[4]) > 0, "Missing non-owner contact with settled hilt"
                        offset, mins, maxs = (list(map(float, re.findall(r"-?\d+(?:\.\d+)?", v))) for v in touch.groups()[:3])
                        assert len(offset) == len(mins) == len(maxs) == 3
                        assert all(lo <= p <= hi for p, lo, hi in zip(offset, mins, maxs)), touch[0]
                    saved = re.search(r"^LOOSE_SABER_SAVE (.+)$", first, re.M)
                    restored = re.search(r"^LOOSE_SABER_RESTORE (.+)$", replay, re.M)
                    if not separator or not saved or not restored or saved[1] != restored[1]:
                        raise RuntimeError("Loose saber position, velocity, owner or lifetime changed on reload")
                    if "settled=-1" not in saved[1]:
                        raise RuntimeError("Owner-death checkpoint missed the airborne hilt")
                    if any(re.findall(r"^LOOSE_SABER_EXPIRE .+$", timeline, re.M) != [expiry[0]]
                           for timeline in (first, replay)):
                        raise RuntimeError("Restored hilt settled or expired on a different tick")
                    if end != max(settled, death + (5000 // 16 + 1) * 16):
                        raise RuntimeError("Staged hilt did not expire on the first eligible simulation tick")
                    print("Airborne dead-owner save/load:", saved[1])
                    print(release[0], expiry[0], sep="\n")
                elif args.cross_throws:
                    intercept = re.search(r"^SABER_FLIGHT_INTERCEPT t=(\d+) owner=(player1|desann) other=(player1|desann)$", native_trace, re.M)
                    if not intercept or intercept[2] == intercept[3]:
                        raise RuntimeError("No interception between the player's and Desann's two lit throws")
                    print(intercept[0])
                elif args.impact_tick:
                    impact = next((m for m in re.finditer(r"^DUEL_HILT_STEP t=(\d+) actor=desann rank=2 returning=0 .*?fraction=([\d.]+)", held, re.M)
                                   if float(m[2]) < 1), None)
                    if not impact or not re.search(rf"^SABER_NPC_FLIGHT t={impact[1]} baseDamage=0\.10 .*actor=desann$", held, re.M):
                        raise RuntimeError(f"No returning damage pass on Desann's impact tick: {impact}")
                    if not re.search(r"^DUEL_SABER_CATCH .*actor=desann$", held[impact.end():], re.M):
                        raise RuntimeError("Desann did not recover the intercepted hilt")
                    print(f"Desann switched to returning damage on the impact tick at {impact[1]} ms and caught the hilt")
                elif args.hold_throw == 2:
                    for wielder in ("desann", "luke"):
                        stem = f"saber_hilt_{wielder}"
                        expected = f"JEDI_HILT actor={wielder} definition={stem} mesh=models/jk2/{stem}.md5mesh"
                        if expected not in native_trace.splitlines():
                            raise RuntimeError(f"Missing retail hilt on {wielder}")
                    flight = launch + held
                    release_tick = check_guided_release(flight, int(re.search(starts, launch, re.M)[1]), args.sustain_throw)
                    realism = args.flight_realism or 0
                    outgoing = "25.00" if realism >= 2 else "2.50"
                    returning = "25.00" if realism >= 3 else "0.10"
                    passes = re.findall(r"^SABER_NPC_FLIGHT t=(\d+) baseDamage=([\d.]+) .*actor=desann$", flight, re.M)
                    for inbound, expected in ((False, outgoing), (True, returning)):
                        rates = [rate for tick, rate in passes if (int(tick) >= release_tick) == inbound]
                        if set(rates) != {expected}:
                            raise RuntimeError(f"Desann inbound={inbound}: expected {expected}, observed {rates}")
                        print(f"Desann inbound={inbound}: {len(rates)} damage passes at {expected}")
                    if args.flight_missiles:
                        miss, bolt = held.split("FLIGHT_BOLT", 1)
                        bolt, rocket = bolt.split("FLIGHT_ROCKET", 1)
                        if "SABER_FLIGHT_REFLECT" in miss.partition("FLIGHT_MISS")[2]:
                            raise RuntimeError("An E-11 bolt outside the blade radius was reflected")
                        match = re.search(r"SABER_FLIGHT_REFLECT .*owner=desann .*gap=([\d.]+) speed=([\d.]+) after=([\d.]+)", bolt)
                        if not match or float(match[1]) > 32 or abs(float(match[2]) - float(match[3])) > 0.02:
                            raise RuntimeError("Missing speed-preserving blade reflection")
                        cue = re.search(r"SABER_HILT_SOUND .*owner=desann sample=sound/jk2/weapons/blaster/reflect[123]\.wav .*duration=(\d+)", bolt)
                        if not cue or int(cue[1]) <= 0:
                            raise RuntimeError("The retail blaster deflection cue did not play")
                        splash = re.search(r"SABER_FLIGHT_DETONATE .*owner=desann .*distance=([\d.]+)", rocket)
                        if not splash or float(splash[1]) >= 16:
                            raise RuntimeError("Missing rocket detonation near the hilt")
                        print(match[0], splash[0], sep="\n")
                    if args.return_victim:
                        hits = re.findall(r"^JKX_DUELIST_HIT desann return_receiver (-?\d+) t=(\d+) damage=(\d+)", held, re.M)
                        if not any(int(tick) >= release_tick and int(damage) > 0 and re.search(rf"^SABER_NPC_FLIGHT t={tick} baseDamage={re.escape(returning)} victims=[1-9]\d* blocked=0 actor=desann$", held, re.M) for _, tick, damage in hits):
                            raise RuntimeError(f"No returning blade damage to the grounded receiver: {hits}")
                        print(f"Returning blade hits (health, tick, damage): {hits}")
                        if args.return_victim == "reborn" and [(hp, damage) for hp, _, damage in hits] != [("1", "2")]:
                            raise RuntimeError(f"Mild return contact failed to spare the wounded Jedi: {hits}")
            if args.hold_fire:
                report_held_fire(native_trace)
            if args.held_hunt:
                holds = re.findall(r"^DUEL_HUNT t=(\d+) actor=luke result=3 ", native_trace, re.M)
                if not holds:
                    raise RuntimeError("Luke never faced the blocked approach under the hold order")
                for tick in holds:
                    if (f"DUEL_DECIDE t={tick} actor=luke request=0 " not in native_trace or
                            f"DUEL_FOOTWORK t={tick} actor=luke " in native_trace):
                        raise RuntimeError(f"Luke continued ordinary combat after the held hunt at {tick}")
                print("Blocked hunt holds:", len(holds))
            if args.hold_reborn:
                decisions = re.findall(r"^JEDI_CHASE_DISABLED t=(\d+) actor=reborn cancelledCharge=(\d+)$", native_trace, re.M)
                if not decisions:
                    raise RuntimeError("Reborn never reached the chase-disabled jump decision")
                for tick, charge in decisions:
                    if (f"DUEL_JUMP t={tick} actor=reborn request=evasion charge={charge} safe=1 " not in native_trace or
                            f"DUEL_TAKEOFF t={tick} actor=reborn " in native_trace):
                        raise RuntimeError(f"Expected a safe evasion request without takeoff at {tick}")
                print("Chase-disabled Reborn evasion cancellations:", decisions)
            report_deflections(native_trace)
            played = check_attack_voices(native_trace, root / ".install/jkx")
            if args.attack_voice and not played:
                raise RuntimeError("Wounded Reborn produced no audible attack voice")
            check_hilt_deflection_voices(native_trace, root / ".install/jkx/sound/jk2/chars")
            if args.single_frame_recoil:
                check_single_frame_recoil(native_trace)
            if args.duck_landing:
                landing = re.search(r"^DUEL_LAND_DUCK t=(\d+) actor=reborn from=(\w+) until=(\d+)$", native_trace, re.M)
                if not landing:
                    raise RuntimeError("Reborn never landed with an active defensive crouch")
                pose = re.search(r"^SABER_POSE t=(\d+) actor=reborn .*? legs=(\w+)", native_trace[landing.end():], re.M)
                if (not pose or int(pose[1]) - int(landing[1]) not in (0, 16)
                        or pose[2] not in ("BOTH_CROUCH1", "BOTH_CROUCH1WALK", "BOTH_CROUCH1WALKBACK")):
                    raise RuntimeError(f"Reborn failed to take a crouched gait on landing: {landing[0]}, {pose}")
                if int(pose[1]) > int(landing[3]) and not re.search(
                        rf"^JEDI_DUCK_BOUNDARY t={pose[1]} actor=reborn until={landing[3]} nextThink=\d+ "
                        r"replay=1 release=0 crouching=1 ", native_trace, re.M):
                    raise RuntimeError("Expired landing crouch had no replayed movement command")
                print(landing[0], "legs=" + pose[2])
            if args.weak_guard:
                decision = re.search(r"^DUEL_GUARD_BREAK t=(\d+) attacker=luke defender=reborn power=2 defense=1 dot=([-\d.]+) follow=([01])$", native_trace, re.M)
                if not decision or abs(float(decision[2])) > 0.25:
                    raise RuntimeError("No perpendicular medium cut broke Reborn's guard")
                tick = decision[1]
                if not re.search(rf"^SABER_BIND actor=reborn .*clip=BOTH_H1_\w+ .*start={tick} .*event=blade_contact$", native_trace, re.M):
                    raise RuntimeError("Reborn did not play the broken guard on the contact tick")
                bounced = re.search(rf"^SABER_BIND actor=luke .*clip=BOTH_B[1-5]_\w+ .*start={tick} .*event=blade_contact$", native_trace, re.M)
                if bool(bounced) != (decision[3] == "0"):
                    raise RuntimeError("Attacker recoil disagreed with the follow-through decision")
                print(decision[0])
            if args.held_disarm:
                check_held_disarm(native_trace, args.held_disarm)
            if args.parry_fall:
                fall = re.search(r"^DUEL_PARRY_FALL t=(\d+) actor=reborn ", native_trace, re.M)
                if not fall:
                    raise RuntimeError("No strong attack knocked Reborn down through his guard")
                check_parry_fall(native_trace, "reborn", fall[1])
            if args.hilt_recovery:
                drop = re.search(r"^DUEL_HILT_DROP t=(\d+) actor=desann target=luke$", native_trace, re.M)
                if not drop:
                    raise RuntimeError("Luke never intercepted Desann's hilt")
                flight = native_trace[drop.end():]
                settle = re.search(r"^DUEL_HILT_SETTLE t=(\d+) actor=desann ", flight, re.M)
                end = re.search(r"^DUEL_(SABER_CATCH|HILT_RECOVER) t=(\d+) actor=desann\b", flight, re.M)
                if not settle or not end or not int(drop[1]) < int(settle[1]) < int(end[2]):
                    raise RuntimeError("Hilt did not fall, settle and return in order")
                for tick, pattern in ((drop[1], "enemy_saber_off"), (settle[1], "bounce[123]"), (end[2], "saber_catch")):
                    cue = re.search(rf"^SABER_HILT_SOUND t={tick} owner=desann sample=(sound/jk2/weapons/saber/{pattern}\.wav) origin=.* duration=(\d+)$", native_trace, re.M)
                    if not cue:
                        raise RuntimeError(f"Missing positional {pattern} at {tick}")
                    with wave.open(str(root / ".install/jkx" / cue[1])) as wav:
                        if abs(int(cue[2]) - round(1000 * wav.getnframes() / wav.getframerate())) > 1:
                            raise RuntimeError(f"Incorrect playback duration for {cue[1]}")
                if args.hilt_recovery == "clear" and not re.search(rf"^DUEL_IGNITE t={end[2]} actor=desann ", native_trace, re.M):
                    raise RuntimeError("Recovered saber was not active on the catch tick")
                flight = flight[:end.start()]
                if args.hilt_recovery in ("clear", "blocked"):
                    poses = re.findall(r"^SABER_FLIGHT_AXIS t=(\d+) hilt=(\S+) angles=([^\n]+?) socket=([^\n]+?) position=[^\n]+$", flight, re.M)
                    # A blade interception can be resolved after the hilt was presented on that tick.
                    mounted = re.search(rf"^SABER_FLIGHT_AXIS t={drop[1]} hilt=(\S+) ", native_trace, re.M)[1]
                    falling = [angles for tick, name, angles, _ in poses if name == mounted and int(tick) < int(settle[1])]
                    if len({angles.split()[0] for angles in falling}) < 2 or len({angles.split()[2] for angles in falling}) < 2:
                        raise RuntimeError("Dropped Jedi saber failed to tumble about pitch and roll")
                    if args.hilt_recovery == "clear":
                        check_hilt_rebounds(flight, mounted, int(settle[1]))
                    if args.hilt_recovery == "blocked":
                        resting = {socket for tick, name, _, socket in poses if name == mounted and int(tick) >= int(settle[1])}
                        if len(resting) != 1 or float(next(iter(resting)).split()[2]) != 0:
                            raise RuntimeError("Grounded Jedi hilt moved or settled at an angle")
                pull = re.search(r"^DUEL_HILT_PULL t=(\d+) actor=desann settled=(\d+)$", flight, re.M)
                held_ticks = re.findall(r"^(?:DUEL_IGNITE|SABER_POSE) t=(\d+) actor=desann\b", flight, re.M)
                if any(int(t) < int(end[2]) for t in held_ticks):
                    raise RuntimeError("Desann ignited or submitted a held blade before recovery")
                if args.hilt_recovery == "clear":
                    samples = re.findall(r"^HILT_ENERGY loose=([01]) energy=(\d+)$", native_trace, re.M)
                    guided, loose, recalled = [], [], []
                    for dropped, energy in samples:
                        phase = loose if dropped == "1" else recalled if loose else guided
                        phase.append(int(energy))
                    if (not guided or set(guided) != {50} or not loose or max(loose) <= 50
                            or not recalled or len(set(recalled)) != 1):
                        raise RuntimeError(f"Unexpected hilt Force recovery: {guided}, {loose}, {recalled}")
                    print(f"Desann Force: outbound 50, loose {min(loose)}..{max(loose)}, returning {recalled[0]}")
                    if end[1] != "SABER_CATCH" or not pull or pull[2] != settle[1]:
                        raise RuntimeError("Missing a clear pull followed by wrist catch")
                    guide = re.findall(r"^DUEL_HILT_GUIDE t=(\d+) actor=desann torso=BOTH_SABERPULL$", flight[pull.end():], re.M)
                    if guide != [pull[1]]:
                        raise RuntimeError(f"Expected one guiding pose at pull {pull[1]}, got {guide}")
                elif args.hilt_recovery == "ledge":
                    launch = re.search(r"^DUEL_CHASE_LAUNCH t=(\d+) actor=desann ", flight[settle.end():], re.M)
                    if not launch or "HILT_LEDGE" not in flight or not re.search(
                            rf"^JEDI_HILT_GOAL t={launch[1]} actor=desann .* routed=0 .* follower=1$", flight, re.M):
                        raise RuntimeError("Follower never jump-chased the hilt after failing to route to its shelf")
                    landed = re.search(r"^DUEL_STATE t=(\d+) actor=desann .* grounded=1 .* support=hilt_panel ",
                                       native_trace[drop.end():], re.M)
                    if (end[1] != "SABER_CATCH" or not landed or not pull or
                            not int(launch[1]) < int(pull[1]) < int(end[2]) <= int(landed[1])):
                        raise RuntimeError("Follower did not pull, catch and land on the raised hilt's shelf")
                    print(f"Follower launched at {launch[1]}, caught hilt at {end[2]}, grounded on shelf by {landed[1]}")
                elif end[1] != "HILT_RECOVER" or pull or "HILT_OBSTRUCTED" not in flight or not 5000 < int(end[2]) - int(settle[1]) <= 5016:
                    raise RuntimeError("Obstructed hilt missed its five-second settlement deadline")
                elif args.hilt_recovery == "follower":
                    hilt = re.match(r"pos=(.*)$", flight[settle.end():].splitlines()[0])
                    rows = re.findall(r"^JEDI_FOLLOW_HILT t=(\d+) actor=desann hilt=(.*?) guide=(.*?) routed=([01])$",
                                      flight[settle.end():], re.M)
                    if not rows or not hilt or any(goal != hilt[1] or guide == goal for _, goal, guide, _ in rows):
                        raise RuntimeError(f"Follower did not choose its own settled hilt: {rows}")
                    print(f"Follower chose the settled hilt for {len(rows)} decisions, first and last: {rows[0]}, {rows[-1]}")
                elif not re.search(r"^DUEL_RECHECK t=\d+ actor=desann previous=luke selected=alternate ", flight[:settle.start()], re.M):
                    raise RuntimeError("Desann did not switch to the closer opponent while the hilt fell")
                else:
                    grounded = flight[settle.end():]
                    pain = [(int(t), int(end)) for t, end in re.findall(
                        r"^JEDI_PAIN_POSE t=(\d+) actor=desann .*?until=(\d+)", flight, re.M)]
                    goals = set(re.findall(r"^JEDI_HILT_GOAL t=(\d+) actor=desann ", grounded, re.M))
                    decisions = set(re.findall(r"^DUEL_DECIDE t=(\d+) actor=desann ", grounded, re.M))
                    in_pain = {t for t in decisions if any(start <= int(t) < end for start, end in pain)}
                    pain_decisions = set(re.findall(r"^JEDI_PAIN_DECISION t=(\d+) actor=desann ", grounded, re.M))
                    if pain_decisions != in_pain:
                        raise RuntimeError(f"Pain decision ticks {pain_decisions} differ from pose deadlines {in_pain}")
                    for t in re.findall(r"^DUEL_(?:FOOTWORK|HUNT|FORCE) t=(\d+) actor=desann ", grounded, re.M):
                        if t in pain_decisions:
                            raise RuntimeError(f"Desann ran ordinary combat during pain at {t}")
                    if not goals or decisions - in_pain != goals:
                        raise RuntimeError(f"Wrong hilt pursuit decisions: missing={decisions-in_pain-goals}, extra={goals-(decisions-in_pain)}")
                    for t in re.findall(r"^DUEL_(?:RECHECK|FOOTWORK|HUNT) t=(\d+) actor=desann ", grounded, re.M):
                        if t in goals:
                            raise RuntimeError(f"Desann also searched or pursued his enemy on hilt decision {t}")
                    coasts = re.findall(r"^JEDI_PAIN_COAST t=(\d+) actor=desann cmd=(\d+) origin=([^\n]+?) "
                                        r"input=([^\n]+?) speed=([\d.]+) coast=([\d.]+) dt=([\d.]+)$", grounded, re.M)
                    stationary = []
                    if args.hilt_recovery == "airborne":
                        elevated = {round(float(t) * 1000) for t, dz in re.findall(
                            r"^PAIN_HEIGHT t=([\d.]+) dz=([-\d.]+)$", native_trace, re.M) if float(dz) > 12}
                        aloft = elevated.intersection(map(int, pain_decisions))
                        if len(aloft) < 2 or aloft.intersection(int(row[0]) for row in coasts):
                            raise RuntimeError(f"Invalid airborne pain decisions or grounded coast while elevated: {sorted(aloft)}")
                        print(f"Airborne pain decisions above launch: {sorted(aloft)}")
                    moving_on_route = False
                    for tick, command, origin, route_delta, speed, coast, dt in coasts:
                        speed, coast, dt = float(speed), float(coast), float(dt)
                        expected = max(0, speed - max(100, speed) * 6 * dt) if speed >= 1 else 0
                        if abs(coast - expected) > 0.003:
                            raise RuntimeError(f"Desann accelerated during pain at {tick}: {speed} -> {coast}")
                        moving_on_route |= int(command) != 0 and speed > 1 and coast > 0 and math.hypot(*map(float, route_delta.split()[:2])) > 0.1
                        if coast == 0 and int(command) != 0:
                            stationary.append((int(tick), tuple(map(float, origin.split()[:2]))))
                    if args.hilt_recovery == "blocked" and (not moving_on_route or not any(0 < t2-t1 <= 16 and math.dist(p1, p2) < 0.01
                                             for (t1, p1), (t2, p2) in zip(stationary, stationary[1:]))):
                        raise RuntimeError("Desann did not coast to a physical stop with the route still active")
                    if args.hilt_recovery == "blocked":
                        recovery = max(end for _, end in pain)
                        locomotion = [(legs, torso) for t, legs, torso in re.findall(
                            r"^testMissionAnim: name=desann .*?time=(\d+) .*?legsClip=(\S+) torsoClip=(\S+)", flight, re.M)
                            if int(t) > recovery and re.search("run|walk", legs, re.I)]
                        assert locomotion and all(legs == torso for legs, torso in locomotion), locomotion
                        print("Settled-hilt pursuit after pain:", locomotion)
                    print(f"Grounded pain motion: {len(coasts)} samples, {len(stationary)} stopped with pending movement")
                    print(f"Obstructed hilt received {len(goals)} decisions; {len(in_pain)} decisions during pain")
                print(f"Disarmed at {drop[1]}, settled at {settle[1]}, {end[1]} at {end[2]} ms")
            if args.wrist_wall:
                marked = re.search(r"^WRIST_BLOCK (\w+)$", native_trace, re.M)
                if not marked or "WRIST_CLEAR" not in native_trace:
                    raise RuntimeError("Wrist obstruction did not run through removal")
                caster = re.escape(marked[1])
                checks = {}
                denied = []
                for match in re.finditer(rf"^DUEL_CATCH_CHECK t=(\d+) actor={caster} distance=([\d.]+) "
                                         r"startSolid=([01]) fraction=([\d.]+) broken=([01])$", native_trace, re.M):
                    tick = int(match[1])
                    if float(match[2]) > 16.0:
                        raise RuntimeError("Catch attempted beyond retail reach")
                    clear = match[3] == "0" and float(match[4]) == 1 and match[5] == "0"
                    checks[tick] = clear
                    if marked.end() < match.start() < native_trace.index("WRIST_CLEAR", marked.end()):
                        if match[3] == "1" or float(match[4]) < 1:
                            denied.append(tick)
                catches = [int(t) for t in re.findall(rf"^DUEL_SABER_CATCH t=(\d+) actor={caster}$", native_trace, re.M)]
                if not denied or not all(checks.get(tick) for tick in catches) or not any(tick > denied[0] for tick in catches):
                    raise RuntimeError(f"Missing obstructed catch and subsequent clear return for {marked[1]}")
                print(f"{marked[1]} rejected {len(denied)} obstructed catch checks, first at {denied[0]} ms")
            if args.return_wall in ("brush", "glass"):
                impact = re.search(r"^SABER_HILT_BRUSH t=(\d+) owner=desann target=return_panel damage=(\d+) health=(-?\d+)", native_trace, re.M)
                if not impact or int(impact[2]) != (200 if args.return_wall == "glass" else 20):
                    raise RuntimeError(f"Unexpected {args.return_wall} impact: {impact}")
                if args.return_wall == "brush" and int(impact[3]) != 80:
                    raise RuntimeError("The first impact failed to remove 20 health from the solid brush")
                if not re.search(r"^DUEL_SABER_CATCH .*actor=desann", native_trace[impact.end():], re.M):
                    raise RuntimeError("Desann failed to recover his saber after the brush impact")
                print(impact[0])
            if args.return_wall == "solid":
                dropped = re.search(r"^DUEL_HILT_DROP t=(\d+) actor=desann target=luke\n(.*?)^DUEL_SABER_CATCH [^\n]*actor=desann", native_trace, re.M | re.S)
                if not dropped or re.search(r"^JKX_DUELIST_HIT desann luke ", native_trace[:dropped.start()], re.M):
                    raise RuntimeError("Luke did not knock aside Desann's throw without taking blade damage")
                if not re.search(r"^SABER_NPC_FLIGHT .*baseDamage=2\.50 .*actor=desann$", native_trace[:dropped.start()], re.M):
                    raise RuntimeError("Missing Desann's outbound blade sweeps before knockaway")
                if re.search(r"^SABER_NPC_FLIGHT .*blocked=0 actor=desann$", dropped[2], re.M):
                    raise RuntimeError("Dropped hilt contributed another blade pass before the catch")
                pattern = (r"^DUEL_THROW_WALL t=(\d+) actor=desann returning=1 distance=([\d.]+) "
                           r"command=([\d.]+) clearance=([\d.]+) solid=return_panel$")
                walls = re.findall(pattern, native_trace, re.M)
                if not walls or not any(float(distance) > 50 for _, distance, _, _ in walls):
                    raise RuntimeError("No returning Desann saber hit the fixture panel beyond 50 units")
                for tick, distance, command, clearance in walls:
                    if abs(max(0, float(distance) - 50) - float(command)) > 0.011 or not 0 <= float(clearance) <= 10.02:
                        raise RuntimeError(f"Invalid impact command or clearance at {tick} ms")
                if not any(float(clearance) > 0 for _, _, _, clearance in walls):
                    raise RuntimeError("The return panel never permitted any outward clearance")
                print(f"Verified {len(walls)} returning saber contacts with the test panel")
                if args.exhaust_return:
                    before, marker, after = native_trace.partition("DUEL_HILT_EXHAUST ")
                    budgets = re.findall(r"^DUEL_HILT_BOUNCE .*actor=desann visible=1 remaining=(\d+) solid=return_panel$", before, re.M)
                    if not marker or list(map(int, budgets)) != list(range(299, 0, -1)):
                        raise RuntimeError(f"Expected 299 visible contacts before exhaustion, observed {len(budgets)}")
                    after = marker + after
                    required = (r"DUEL_HILT_EXHAUST .*actor=desann solid=return_panel", r"DUEL_HILT_SETTLE .*actor=desann",
                                r"DUEL_HILT_PULL .*actor=desann", r"DUEL_SABER_CATCH .*actor=desann")
                    for pattern in required:
                        match = re.search("^" + pattern, after, re.M)
                        if not match:
                            raise RuntimeError(f"Missing exhaustion sequence at {pattern}")
                        print(match[0])
                        after = after[match.end():]
            check_throw_tracking(native_trace, args.require_throw_tracking)
            if args.throw_alternate:
                before, placed, after = native_trace.partition("HOMING_ALTERNATE designatedLuke=1")
                if not placed or not re.search(r"^DUEL_THROW_TARGET .*actor=desann target=luke ", before, re.M):
                    raise RuntimeError("Desann did not acquire the designated enemy before introducing the alternate")
                flight = re.split(r"^DUEL_(?:SABER_CATCH|HILT_DROP) t=\d+ actor=desann\b", after, maxsplit=1, flags=re.M)[0]
                targets = re.findall(r"^DUEL_THROW_TARGET t=(\d+) actor=desann target=(\w+) ", flight, re.M)
                visibility = {"clear": (1, 1), "covered": (0, 0), "body-visible": (1, 0),
                              "head-visible": (0, 1), "gunner": (1, 1)}[args.throw_alternate]
                sampled = re.search(r"^DUEL_THROW_SIGHT t=(\d+) actor=desann designated=luke candidate=alternate "
                                    rf"origin={visibility[0]} head={visibility[1]}$", flight, re.M)
                if not sampled:
                    raise RuntimeError(f"Missing origin/head visibility {visibility} during the outbound throw")
                expected = "luke" if args.throw_alternate == "covered" else "alternate"
                if dict(targets).get(sampled[1]) != expected:
                    raise RuntimeError(f"Unexpected first-flight targets with {args.throw_alternate} cover: {targets}")
                if args.throw_alternate == "gunner":
                    hits = re.findall(r"^JKX_DUELIST_HIT desann alternate (-?\d+) t=(\d+) damage=(\d+)", flight, re.M)
                    if not any(int(damage) > 0 and re.search(rf"^SABER_NPC_FLIGHT t={tick} baseDamage=(?:2\.50|0\.10) victims=[1-9]\d* blocked=0 actor=desann$", flight, re.M) for _, tick, damage in hits):
                        raise RuntimeError("No damaging thrown-blade pass on the non-duelist")
                    print(f"Desann thrown blade hit alternate (health, tick, damage): {hits}")
                print(f"Desann first-flight homing, {args.throw_alternate}: {targets[:8]}")
            report_jedi_decisions(native_trace, args.opponent)
            if args.chase_voice:
                origins = re.findall(rf"^testMission: name={args.opponent} .*?origin=\(([-\d.]+) ([-\d.]+) [-\d.]+\)", native_trace, re.M)
                if not origins or any(math.hypot(float(x) - 860, float(y) + 1092) > 0.5 for x, y in origins):
                    raise RuntimeError(f"Chase-disabled Jedi left the spawn point: {origins}")
                events = re.findall(rf"^JEDI_PURSUIT_SPEECH t=(\d+) actor={args.opponent} hunt=0 reach=(\d+) event=([123]) sound=([1-9]\d*) until=(\d+)$", native_trace, re.M)
                if not events:
                    raise RuntimeError("No audible long-range chase event")
                profile_name = "desann" if args.opponent == "desann" else "reborn1"
                for tick, reach, variant, duration, until in events:
                    folder = root / ".install/jkx/sound/jk2/chars" / profile_name / "misc"
                    sample = folder / f"jchase{variant}.wav"
                    with wave.open(str(sample if sample.exists() else folder / "jchase1.wav")) as sound:
                        expected = 1000 * sound.getnframes() / sound.getframerate()
                    if int(reach) <= 384 or int(until) - int(tick) != 3000 or abs(int(duration) - expected) > 2:
                        raise RuntimeError(f"Unexpected chase sample or timing: {events}, sample duration {expected}")
                print(f"Chase speech (tick, reach, variant, duration, deadline): {events}")
            if args.require_force_during_throw:
                check_force_during_throw(native_trace)
            if args.require_catch and not re.search(rf"^DUEL_SABER_CATCH t=\d+ actor=(?:luke|{args.opponent})$",
                                                    native_trace, re.M):
                raise RuntimeError("No NPC saber catch observed in this battle")
            if args.require_rear:
                check_rear_attacks(native_trace)
            if args.require_lunge:
                check_lunge_travel(native_trace)
            if args.actor_landing:
                jump = re.search(r"^DUEL_SUPPORT_JUMP t=(\d+) actor=luke support=tavion forward=(-?\d+) "
                                 r"right=(-?\d+) velocity=([\d. -]+)", native_trace, re.M)
                if not jump:
                    raise RuntimeError("Luke never jumped off Tavion's collision body")
                tick, forward, right, velocity = jump.groups()
                if args.landing_voice:
                    played = re.search(rf"^JEDI_PUSHED t={tick} actor=tavion event=([1-3]) sound=(\d+) until=(\d+)$", native_trace, re.M)
                    held = re.search(rf"^JEDI_PUSHED_HOLD t={tick} actor=tavion event=[1-3] until=100000 speaking=[01]$", native_trace, re.M)
                    if args.landing_voice == "ready":
                        if not played or int(played[2]) <= 0 or int(played[3]) != int(tick) + 2000:
                            raise RuntimeError("The eligible landing did not play a numbered pushed cue with its retail cooldown")
                        print(f"Tavion played pushed{played[1]} at {tick} ms for {played[2]} ms")
                    elif not held or played:
                        raise RuntimeError("The speaker deadline did not suppress pushed speech at landing")
                if not (int(forward) or int(right)) or float(velocity.split()[2]) <= 0:
                    raise RuntimeError("The support jump had no directional command or upward velocity")
                supports = re.findall(r"^DUEL_STATE t=(\d+) actor=luke .*? support=(\S+)", native_trace, re.M)
                if not any(int(tick) < int(t) <= int(tick) + 1000 and support != "tavion"
                           for t, support in supports):
                    raise RuntimeError("Luke did not separate from Tavion after the support jump")
                print(f"Luke jumped off Tavion at {tick} ms, velocity {velocity}")
                fall = re.search(rf"^DUEL_LANDING_FALL t={tick} actor=tavion jumper=luke clip=(\w+)$",
                                 native_trace, re.M)
                if fall:
                    phases = re.findall(r"^JKX_DUELIST tavion (\w+) origin .*? end=(\d+) time=(\d+)$",
                                        native_trace, re.M)
                    phases = [(clip, int(end), int(start)) for clip, end, start in phases if int(start) >= int(tick)]
                    if (len(phases) < 3 or phases[0][0] != fall[1] or phases[0][2] != int(tick)
                            or "GETUP" not in phases[1][0] or phases[1][2] < phases[0][1]
                            or phases[2][2] < phases[1][1]):
                        raise RuntimeError(f"Incomplete opening landing recovery: {phases[:3]}")
                    for clip, end, start in phases[:2]:
                        poses = re.findall(rf"^SABER_POSE t=(\d+) actor=tavion .*?torso={clip} frame=(\d+) "
                                           rf".*?legs={clip} frame=(\d+)", native_trace, re.M)
                        samples = [(int(torso), int(legs)) for t, torso, legs in poses if start <= int(t) < end]
                        if any(len({sample[channel] for sample in samples}) < 2 for channel in (0, 1)):
                            raise RuntimeError(f"Missing full-body playback for {clip} at {start}")
                    print(f"Tavion played {phases[0][0]} and {phases[1][0]}, then started {phases[2][0]}")
            if args.injured_chase:
                steps = re.findall(r"^DUEL_CHASE_ADVANCE t=(\d+) actor=tavion health=(\d+) rise=([-\d.]+) retry=(\d+)", native_trace, re.M)
                if not steps:
                    raise RuntimeError("No wounded downhill pursuit was observed")
                jumps = [int(t) for t in re.findall(r"^DUEL_JUMP t=(\d+) actor=tavion request=pursuit .*?safe=1", native_trace, re.M)]
                travel = {}
                for end, pos in re.findall(r"^DUEL_CHASE_STEP .*?actor=tavion until=(\d+) origin=([\d. -]+) speed=", native_trace, re.M):
                    travel.setdefault(end, []).append(tuple(map(float, pos.split()))[:2])
                if not any(math.dist(points[0], points[-1]) > 1 for points in travel.values()):
                    raise RuntimeError("Injured Tavion never advanced along the floor during her forward command")
                for tick, health, rise, retry in steps:
                    if not (0 < int(health) < 30 and float(rise) < 0 and 2000 <= int(retry)-int(tick) <= 5000):
                        raise RuntimeError(f"Invalid injured pursuit decision: {tick, health, rise, retry}")
                    if any(int(tick) <= jump < int(retry) for jump in jumps):
                        raise RuntimeError("Tavion chase-jumped before the injured approach cooldown expired")
                    print(f"Injured pursuit at {tick} ms: drop {-float(rise):.1f}, next jump eligible at {retry}")
            if args.second_opponent:
                hits = re.findall(r"^DUEL_REAR_TARGET t=(\d+) actor=(\w+) enemy=(\w+) behind=(\w+) range=(\d+) request=(\d+)", native_trace, re.M)
                started = [(actor, behind, distance) for stamp, actor, enemy, behind, distance, move in hits
                           if enemy != behind and re.search(rf"^SABER_BIND actor={actor} move={move} .*?start={stamp} ", native_trace, re.M)]
                print(f"Secondary rear-target traces with an attack start: {started}")
            if args.opponent == "tavion" and args.battle in ("bridge", "walkway"):
                report_ledge_exchange(native_trace, args.battle, args.walkway_edge, args.separate_after_trade)
            if args.npc_lightning:
                check_npc_lightning(native_trace, args.npc_lightning)
                if args.require_lightning_resist:
                    check_lightning_resistance(native_trace)
                if args.require_lightning_cone:
                    resists = set(re.findall(r"^JEDI_LIGHTNING_RESIST t=(\d+) caster=desann target=luke$", native_trace, re.M))
                    hits = set(re.findall(r"^JEDI_LIGHTNING_HIT t=(\d+) caster=desann target=cone_receiver damage=[1-5]$", native_trace, re.M))
                    if not resists & hits:
                        raise RuntimeError("No Desann cone tick reached both the receiver and Luke's resistance")
                    print("First simultaneous Desann cone hit and Luke resistance:", min(map(int, resists & hits)))
            if args.npc_pull is not None:
                pulls = re.findall(r"^JEDI_PULL_INPUT t=(\d+) actor=desann reach=(\d+) duckUntil=(\d+) attack=([01]) started=([01])$", native_trace, re.M)
                if not pulls or not any(int(started) == bool(args.npc_pull) for _, _, _, _, started in pulls):
                    raise RuntimeError(f"No expected Pull activation outcome at rank {args.npc_pull}: {pulls}")
                if any(int(until) - int(tick) != 3 * int(reach) for tick, reach, until, _, _ in pulls):
                    raise RuntimeError(f"Pull duck deadline disagrees with predicted reach: {pulls}")
                for tick, _, _, attack, _ in pulls:
                    if attack == "1" and not re.search(
                            rf"^DUEL_DECIDE t={tick} actor=desann request=[1-9]\d* ", native_trace, re.M):
                        raise RuntimeError(f"Desann lost the ranged Pull attack request at {tick} ms")
                print(f"Desann Pull inputs (tick, reach, duck deadline, attack, started): {pulls}")
                if args.protected_pull:
                    casts = {int(t) for t, _, _, _, started in pulls if started == "1"}
                    reactions = {int(t) for t in re.findall(r"^JEDI_THROW_RESIST t=(\d+) actor=bystander caster=desann pull=1 both=0 running=0 .*noPenalty=1$", native_trace, re.M)}
                    samples = [(round(float(t)*1000), float(z), float(vz), float(move), float(hand), int(float(raised)))
                               for t, z, vz, move, hand, raised in re.findall(r"^PROTECTED_FALL t=(\S+) z=(\S+) vz=(\S+) move=(\S+) hand=(\S+) raised=(\S+)$", native_trace, re.M)]
                    by_tick = {row[0]: row for row in samples}
                    for tick in sorted(casts & reactions):
                        frames = [by_tick.get(tick + offset) for offset in (-32, -16, 0, 16)]
                        if any(row is None for row in frames):
                            continue
                        initial, prior, contact, after = frames
                        dv = prior[2] - initial[2]
                        if (dv >= 0 or initial[2] >= -30 or initial[5] != after[5]
                                or any(row[3] != 0 for row in frames) or contact[4] <= tick
                                or any(abs(end[2] - start[2] - dv) > 0.01 or
                                       abs(end[1] - start[1] - start[2] * 0.016) > 0.01
                                       for start, end in ((prior, contact), (contact, after)))):
                            continue
                        if not re.search(r"^JKX_FACE bystander .* BOTH_RESISTPUSH (?!BOTH_RESISTPUSH )\w+ \|", native_trace, re.M):
                            raise RuntimeError("The airborne bystander did not play the torso-only pose")
                        print(f"Protected bystander at {tick} ms: vertical speed {prior[2]} -> {after[2]}, height {prior[1]} -> {after[1]}")
                        break
                    else:
                        raise RuntimeError(f"No uninterrupted fall spanning a protected reaction; reactions={reactions}, casts={casts}")
                if args.require_pull_resist:
                    running = int(args.require_pull_resist == "running")
                    resist = re.search(rf"^JEDI_THROW_RESIST t=(\d+) actor=luke caster=desann pull=1 both={1-running} running={running} until=(\d+)", native_trace, re.M)
                    if not resist or int(resist[2]) - int(resist[1]) != (600 if running else 1000):
                        raise RuntimeError(f"Incorrect {args.require_pull_resist} Pull resistance deadline")
                    legs = r"(?!BOTH_RESISTPUSH)\w+" if running else "BOTH_RESISTPUSH"
                    if not re.search(rf"^SABER_POSE t=(?:{resist[1]}|{int(resist[1])+16}) actor=luke .*torso=BOTH_RESISTPUSH .*start={resist[1]} .*legs={legs} ", native_trace, re.M):
                        raise RuntimeError(f"Incorrect {args.require_pull_resist} Pull resistance channels")
                    if not running:
                        samples = re.findall(rf"^SABER_POSE t=(\d+) actor=luke .*torso=BOTH_RESISTPUSH frame=(\d+) start={resist[1]} end={resist[2]} legs=BOTH_RESISTPUSH frame=(\d+) ", native_trace, re.M)
                        if not any(0 < int(resist[2]) - int(t) <= 16 and torso == leg and int(torso) > 1
                                   for t, torso, leg in samples):
                            raise RuntimeError("Luke did not hold the synchronized resistance through its last frame interval")
                        releases = re.findall(r"^DUEL_RECOVERY_END t=(\d+) actor=luke move=1 ", native_trace, re.M)
                        release = next((int(t) for t in releases if int(t) > int(resist[1])), None)
                        if release is None or not 0 <= release - int(resist[2]) < 16:
                            raise RuntimeError(f"Luke released stationary resistance at {release}, expected {resist[2]}")
                    print(f"Luke resisted at {resist[1]} with {args.require_pull_resist} recovery until {resist[2]}")
            if args.npc_grip:
                if args.require_choke_voice:
                    played = re.findall(r"^JEDI_CHOKE_PAIN t=(\d+) actor=luke event=([123]) sound=([1-9]\d*) until=(\d+)$",
                                        native_trace, re.M)
                    if not played:
                        raise RuntimeError("Luke never played a choke sound during Grip")
                    for tick, event, duration, until in played:
                        sample = root / f".install/jkx/sound/jk2/chars/luke/misc/choke{event}.wav"
                        with wave.open(str(sample)) as sound:
                            expected = 1000 * sound.getnframes() / sound.getframerate()
                        if abs(int(duration) - expected) > 2 or int(until) != int(tick) + 5000:
                            raise RuntimeError(f"Incorrect choke sample or speech deadline for {sample.name} at {tick}")
                        if not re.search(rf"^DUEL_GRIP_TICK t={tick} actor=desann .* damage=[1-9]\d* ", native_trace, re.M):
                            raise RuntimeError(f"Choke speech at {tick} had no damaging Grip tick")
                        if re.search(rf"^JEDI_PAIN_POSE t={tick} actor=luke ", native_trace, re.M):
                            raise RuntimeError(f"Luke selected an ordinary pain clip during Grip at {tick}")
                        print(f"Luke played {sample.name} at {tick} ms for {duration} ms, speech resumes at {until}")
                elif args.require_grip_voice:
                    played = re.findall(r"^JEDI_GRIP_TAUNT t=(\d+) actor=desann .*?event=([123]) .*?sound=([1-9]\d*)$", native_trace, re.M)
                    if not played:
                        raise RuntimeError("Desann never delivered a Grip taunt during the observation")
                    for tick, event, duration in played:
                        sample = root / f".install/jkx/sound/jk2/chars/desann/misc/taunt{event}.wav"
                        with wave.open(str(sample)) as sound:
                            expected = 1000 * sound.getnframes() / sound.getframerate()
                        if abs(int(duration) - expected) > 2:
                            raise RuntimeError(f"Desann played {duration} ms for {sample.name}, expected {expected:.1f}")
                        print(f"Desann played {sample.name} at {tick} ms for {duration} ms")
                else:
                    check_npc_grip(native_trace, args.npc_grip)
                if args.turn_grip:
                    sample = re.search(r"^GRIP_TURN expected=([-\d.]+) current=([-\d.]+) victim=([-\d.]+) held=(\d+)$", native_trace, re.M)
                    if not sample or not int(sample[4]):
                        raise RuntimeError("No live Grip target after turning the caster")
                    expected, current, victim = map(float, sample.groups()[:3])
                    if abs((current - expected + 180) % 360 - 180) > 1 or abs((victim - current) % 360 - 180) > 1:
                        raise RuntimeError(f"Grip facing diverged after turning the caster: {sample[0]}")
                    poses = re.findall(r"^DUEL_GRIP_FACING t=\d+ actor=luke yaw=([-\d.]+) .*?desiredYaw=([-\d.]+) ", native_trace[:sample.start()], re.M)
                    if not poses or any(abs((float(yaw) - current) % 360 - 180) > 1 for yaw in poses[-1]):
                        raise RuntimeError(f"Luke did not face back along Desann's changed bearing: {poses[-1:]}")
                    print(f"{sample[0]} actual victim yaw={poses[-1][0]}")
        if args.openjo_trace_module and not args.native_only:
            reference_trace = reference_log.read_text(errors="replace")
            report_matched_blades(reference_trace, native_trace)
            if args.running_cut:
                report_running_cut_phase(reference_trace, native_trace)
    if args.battle:
        if any(f"testMission: name={actor} health=" not in log for actor in ("luke", args.opponent)):
            raise RuntimeError("Both duelists must be present for a full battle")
        if "DUEL_FINISHED_" not in log:
            raise RuntimeError("Battle observation stopped before its terminal condition")
        defeat = re.search(rf"testMission: name=(luke|{args.opponent}) health=(0\b|-\d+)", log)
        if "DUEL_FINISHED_observation" in log:
            print("Controlled battle observation completed")
        else:
            print(f"JKX defeated actor: {defeat[1]}" if defeat else "JKX observation limit reached with no recorded death")
    else:
        cycles = log.count("execing configs/pit_attack_taps.cfg") if args.tap_attacks else 1
        if args.tap_attacks and cycles != tap_cycles:
            raise RuntimeError(f"Only {cycles} of {tap_cycles} attack cycles executed")
        print(f"Completed {len(exchanges) * cycles} input intervals.")
    if args.clip_ffmpeg:
        encoder_list = subprocess.check_output([str(args.clip_ffmpeg.resolve()), "-hide_banner", "-encoders"],
                                               text=True, stderr=subprocess.STDOUT)
        codec = "libx264" if " libx264 " in encoder_list else "libopenh264" if " libopenh264 " in encoder_list else "mpeg4"
        recordings = [("jkx", native_files)] if args.native_only else [("openjk2", reference_files), ("jkx", native_files)]
        for engine, frames in recordings:
            output = root / ".tmp/jkx" / f"pit-saber-{engine}.mp4"
            subprocess.run([str(args.clip_ffmpeg.resolve()), "-nostdin", "-loglevel", "error", "-y", "-framerate", "125/4",
                            "-i", str(frames[0].parent / f"{stem}_%d.png"), "-frames:v", str(len(frames)), "-vf", "scale=960:540",
                            "-c:v", codec, "-b:v", "4M", "-pix_fmt", "yuv420p", "-movflags", "+faststart", str(output)], check=True)
            for path in frames:
                path.unlink()


if __name__ == "__main__":
    main()
