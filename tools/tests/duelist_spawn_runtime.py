# Copyright (C) 2026 JKX
"""Check Pit's duelist spawn health at each Outcast difficulty in one staged run."""

import argparse
import math
from pathlib import Path
import re
import sys
import wave
import threading
from contextlib import contextmanager, nullcontext


@contextmanager
def schedule_reserve_checkpoint(game, label):
    """Rewind a measured contest to just before its winning input."""
    cfg = game / "configs/disarm_reserve_rewind.cfg"
    log = game / f"logs/{label}.log"
    log.unlink(missing_ok=True)
    cfg.write_text("echo NO_WINNING_TAP_OBSERVED\n", encoding="ascii")
    done = threading.Event()

    def watch():
        while not done.wait(0.1):
            if not log.is_file():
                continue
            start, _, trial = log.read_text(errors="replace").partition("RESERVE_PROBE ")
            ticks = re.findall(r"^SABER_LOCK_TICK t=(\d+)", start, re.M)
            win = re.search(r"^SABER_UNLOCK time=(\d+) .*?winner=lock_target ", trial, re.M)
            if ticks and win:
                wait = (int(win[1]) - int(ticks[-1])) // 16 - 4
                if wait > 0:
                    temp = cfg.with_suffix(".next")
                    temp.write_text(f"wait {wait}\n", encoding="ascii")
                    temp.replace(cfg)
                return

    worker = threading.Thread(target=watch)
    worker.start()
    try:
        yield
    finally:
        done.set()
        worker.join()
        cfg.unlink(missing_ok=True)


@contextmanager
def schedule_loose_hilt(game, label):
    """Replay a real winning tap and save the released hilt while it is still airborne."""
    cfg = game / "configs/player_loose_schedule.cfg"
    log = game / f"logs/{label}.log"
    done = threading.Event()
    cfg.write_text("echo NO_PLAYER_DISARM_OBSERVED\n", encoding="ascii")
    log.unlink(missing_ok=True)

    def watch():
        while not done.wait(0.1):
            if not log.is_file():
                continue
            text = log.read_text(errors="replace")
            before, marker, trials = text.partition("SAVE_DISARM_CONTEST")
            frames = re.findall(r"^SABER_LOCK_TICK t=(\d+)", before, re.M)
            if not marker or not frames:
                continue
            cases = re.split(r"(?m)^DISARM_OFFSET_(\d+) ", trials)
            for offset, trial in zip(cases[1::2], cases[2::2]):
                hit = re.search(r"^SABER_LOCK_FINISH t=(\d+) .*outcome=disarm applied=1 hp=20", trial, re.M)
                if not hit:
                    continue
                wait = (int(hit[1]) - int(frames[-1])) // 16 + 12
                commands = ["loadGame player_disarm_contest"]
                if int(offset):
                    commands += ["testMission call advanceDisarmRandom1"] * int(offset)
                commands += ["testMission call separateDroppedHilt", f"wait {wait}", "echo SAVE_LOOSE_HILT",
                             "saveGame player_loose_hilt", "wait 125", "openq4_testInput 160 attack",
                             "wait 1050", "echo RESTORE_LOOSE_HILT", "loadGame player_loose_hilt",
                             "wait 125", "openq4_testInput 160 attack", "wait 1050",
                             "echo AIRBORNE_PULL", "loadGame player_loose_hilt",
                             "openq4_testInput 160 attack", "wait 12", "echo CLEAR_PULL_PATH",
                             "remove hilt_pull_barrier", "wait 2", "openq4_testInput 160 attack",
                             "wait 160", "echo AIRBORNE_PULL_END", "echo AIRBORNE_NO_INPUT",
                             "loadGame player_loose_hilt", "remove hilt_pull_barrier",
                             "openq4_testInput 0", "wait 160", "echo AIRBORNE_NO_INPUT_END",
                             "echo GROUND_PULL", "openq4_testInput 160 attack", "wait 120",
                             "echo GROUND_PULL_END", "loadGame player_loose_hilt", "remove hilt_pull_barrier",
                             "echo ALT_ONLY", "openq4_testInput 3200 zoom", "wait 210", "echo ALT_ONLY_END"]
                commands += ["loadGame player_disarm_contest", f"echo GOGGLES_DISARM_{hit[1]}",
                             "use_lightamp_goggles"]
                commands += ["testMission call advanceDisarmRandom1"] * int(offset)
                commands += ["testMission call reportDisarmOptics", f"wait {wait}",
                             "testMission call reportDisarmOptics", "wait 2", "echo END_GOGGLES_DISARM"]
                commands += ["loadGame player_disarm_contest", f"echo WEAPON_LOCK_DISARM_{hit[1]}",
                             "testMission call lockPlayerWeapons"]
                commands += ["testMission call advanceDisarmRandom1"] * int(offset)
                commands += ["testMission call reportDisarmOptics", f"wait {wait}",
                             "testMission call reportDisarmOptics", "wait 2", "echo END_WEAPON_LOCK_DISARM"]
                for reserve in (19, 20):
                    commands += ["loadGame player_disarm_contest", f"echo DISARM_RESERVE_{reserve}",
                                 f"testMission call setDisarmReserve{reserve}"]
                    commands += ["testMission call advanceDisarmRandom1"] * int(offset)
                    commands += ["testMission call reportDisarmReserve", f"wait {wait}",
                                 "testMission call reportDisarmReserve", "wait 2", "echo END_DISARM_RESERVE"]
                for health in (25, 26):
                    commands += ["loadGame player_disarm_contest", f"echo DISARM_HEALTH_{health}",
                                 f'script "$player1.setHealth({health});"']
                    commands += ["testMission call advanceDisarmRandom1"] * int(offset)
                    commands += ["testMission player1", f"wait {wait}", "echo END_DISARM_HEALTH"]
                commands += ["loadGame player_loose_hilt", "g_gravity 1066", "testMission call setHiltOwnerGravity",
                             "wait 3", "echo OVERRIDE_HILT_GRAVITY",
                             "testMission call sampleHiltOwnerVelocity", "wait 16", "echo END_OVERRIDE_HILT_GRAVITY"]
                temp = cfg.with_suffix(".next")
                temp.write_text("\n".join(commands) + "\n", encoding="ascii")
                temp.replace(cfg)
                return

    worker = threading.Thread(target=watch)
    worker.start()
    try:
        yield
    finally:
        done.set()
        worker.join()
        cfg.unlink(missing_ok=True)


def check_kejim_routes(root, q4, profile, run, combat, follow_clearance):
    # Luke starts at the ramp to AAS area 7954. The leader waits beyond the turn in area 7513.
    label = "jedi-combat-route" if combat else "jedi-follow-route"
    # Wait for the opening to release the player before assigning an enemy.
    commands = ["developer 1", "devmap jk2/kejim_post", "waitMsec 6500", "god", "notarget", "ai_debugMove 1"]
    for side, origin, bounds in [
        ("west", "-2802 1953 1536", "8 70 168"), ("east", "-2698 1953 1536", "8 70 168"),
        ("north", "-2750 2005 1536", "70 8 168"), ("south", "-2750 1901 1536", "70 8 168"),
    ]:
        x, y, z = map(int, bounds.split())
        if combat or follow_clearance:
            z = 40
        commands.append(f'spawn func_static spawnclass idDamagable breakable 1 solid 1 name route_{side} '
                        f'origin "{origin}" mins "{-x} {-y} -48" maxs "{x} {y} {z}"')
    commands.append("script \"$player1.setOrigin('-2560 2672 1652');\"")
    if combat:
        # Settle Kyle first. The grounded-pair trace fires only on landing,
        # so start above floor snap range but inside the barriers.
        commands.extend(["wait 32", "testMission player1",
                         'spawn reborn name hunter origin "-2750 1953 1568" angle 75 locked_enemy 1',
                         "ai_debugActions hunter", "notarget",
                         'script "$hunter.setEnemy($player1);"', "waitMsec 6000", "testMission hunter"])
    else:
        commands.extend(['spawn luke name follower origin "-2750 1953 1540" leader ""', "waitMsec 400",
                         "ai_debugActions follower", 'script "$follower.becomePassive(1); $follower.setLeader($player1);"',
                         "waitMsec 6000", "testMission follower"])
    game = profile / "jkx"
    (game / "configs" / f"{label}.cfg").write_text("\n".join(commands) + "\n", encoding="ascii")
    (profile / f"{label}-process.log").unlink(missing_ok=True)
    run(root / ".install/jkx.exe", root / ".install", q4.resolve(), profile,
        root / ".tmp/jkx/runtime-cache", label,
        ["+set", "com_skipLoadingContinue", "1", "+set", "com_loadingContinueAutoAdvance", "1",
         "+set", "r_mode", "-1", "+set", "r_windowWidth", "1920", "+set", "r_windowHeight", "1080",
         "+exec", f"configs/{label}.cfg"], 180, visible=True)
    log = (game / "logs" / f"{label}.log").read_text(errors="replace")
    if combat:
        return check_combat_route_trace(log)
    samples = {tick: (start, guide, waypoint) for tick, start, guide, waypoint in re.findall(
        r"^JEDI_FOLLOW_ROUTE t=(\d+) actor=follower command=\d+ guideGoal=1 blocked=1 unreachable=0 "
        r"start=(.*?) guide=(.*?) waypoint=(.*?)$", log, re.M)}
    for tick, point, jumped, end in re.findall(
            r"^JEDI_FOLLOW_BLOCKED t=(\d+) actor=follower dest=(.*?) jumped=([01]) routeEnd=(.*?)$", log, re.M):
        if tick not in samples:
            continue
        start, guide, waypoint = samples[tick]
        dest = tuple(map(float, point.split()))
        if (point == waypoint and abs(dest[2] - float(start.split()[2])) > 64 and
                all(math.dist(dest, tuple(map(float, value.split()))) > 1 for value in (guide, end))):
            if follow_clearance:
                if (jumped != "1" or f"DUEL_JUMP t={tick} actor=follower request=pursuit " not in log or
                        f"DUEL_TAKEOFF_POSE t={tick} actor=follower " not in log):
                    continue
                landings = re.findall(r"^DUEL_STATE t=(\d+) actor=follower target=none .*?grounded=1 z=([-\d.]+)", log, re.M)
                if not any(int(t) > int(tick) and abs(float(z) - float(guide.split()[2])) < 2 and
                           float(z) - float(start.split()[2]) > 64
                           for t, z in landings):
                    continue
            elif jumped != "0":
                continue
            print(f"Luke retried waypoint {point} at {tick} ms, leader {guide}, route end {end}, jumped={jumped}")
            return
    raise RuntimeError("No distinct elevated waypoint with the expected jump outcome")


def check_combat_route_trace(log):
    grounded = [(int(tick), float(z), float(other)) for tick, z, other in re.findall(
        r"^DUEL_GROUNDED_PAIR t=(\d+) actor=hunter z=([-\d.]+) opponent=player1 otherZ=([-\d.]+)$", log, re.M)]
    for tick, waypoint, opponent in re.findall(
            r"^DUEL_BLOCKED_DEST t=(\d+) actor=hunter seen=[01] goal=(.*?) jumped=1 opponent=(.*?)$", log, re.M):
        goal = tuple(map(float, waypoint.split()))
        enemy = tuple(map(float, opponent.split()))
        if (math.dist(goal, enemy) <= 64 or f"DUEL_JUMP t={tick} actor=hunter request=pursuit " not in log or
                f"DUEL_TAKEOFF_POSE t={tick} actor=hunter " not in log):
            continue
        below = [z for t, z, other in grounded if t <= int(tick) and other - z > 64]
        for t, z, other in grounded:
            if below and int(tick) < t and abs(z - other) < 2 and z - below[-1] > 64:
                print(f"Reborn jumped at {tick} ms toward {waypoint}, enemy {opponent}; grounded at {t} ms, Z {z}")
                return
    raise RuntimeError("No distinct combat waypoint jump with grounded recovery on the upper level")


def check_guard_follow(log):
    assert "GUARD_SETUP hp=100 defense=3" in log
    for trial in re.split(r"(?m)^GUARD_TRIAL_\d+ ", log)[1:]:
        for witness in re.finditer(r"^DUEL_PASSIVE_GUARD t=(\d+) attacker=guard_attacker defender=player1 power=2 margin=-2 roll=-1 follow=1$", trial, re.M):
            tick = witness[1]
            before, after = trial[:witness.start()], trial[witness.end():]
            if not re.search(rf"^SABER_INTERCEPT t={tick} attacker=guard_attacker guard=player1 ", before, re.M):
                continue
            bound = re.search(rf"^SABER_BIND actor=player1 .*clip=BOTH_H1_.* start={tick} .*event=blade_contact$", after, re.M)
            pose = re.search(rf"^SABER_POSE t={tick} actor=guard_attacker move=(\d+) torso=(BOTH_A2_\w+) frame=(\d+) start=(\d+) end=(\d+)", before, re.M)
            if not bound or not pose:
                continue
            next_pose = re.search(r"^SABER_POSE t=(\d+) actor=guard_attacker move=(\d+) torso=(\w+) frame=(\d+) start=(\d+) end=(\d+)", after, re.M)
            if (next_pose and int(next_pose[1]) > int(tick) and next_pose.group(2, 3, 5, 6) == pose.group(1, 2, 4, 5)
                    and int(next_pose[4]) >= int(pose[3])):
                print(f"Medium Reborn cut intercepted the released player guard at {tick} ms; offense 1 versus defense 3 rolled -1, broke the guard and continued the same swing")
                return
    raise RuntimeError("No confirmed medium strike with inverted skill range and follow-through")


def check_crossed_guard(log):
    contacts = 0
    upper = 0
    cuts = 0
    falls = 0
    for trial in re.split(r"(?m)^GUARD_TRIAL_\d+ ", log)[1:]:
        poses = {}
        for line in trial.splitlines():
            sample = re.match(r"SABER_POSE t=(\d+) actor=(player1|second_attacker) move=(\d+) torso=(\w+)", line)
            if sample:
                poses[sample[2]] = sample
            contact = re.match(r"SABER_INTERCEPT t=(\d+) attacker=second_attacker guard=player1 ", line)
            if contact:
                contacts += 1
                tick = int(contact[1])
                player = poses.get("player1")
                striker = poses.get("second_attacker")
                # A clip may end before its move timer or remain visible after returning to ready.
                if player and int(player[1]) == tick and player[3] != "1" and player[4] in (
                        "BOTH_P1_S1_T_", "BOTH_P1_S1_TL", "BOTH_P1_S1_TR"):
                    upper += 1
                    if striker and int(striker[1]) == tick and striker[3] != "1" and striker[4].startswith("BOTH_A3_"):
                        cuts += 1
            fall = re.match(r"DUEL_PARRY_FALL t=(\d+) actor=player1 attacker=second_attacker .*style=3 ", line)
            if fall:
                assert re.search(rf"^SABER_INTERCEPT t={fall[1]} attacker=second_attacker guard=player1 ", trial, re.M)
                assert re.search(rf"^SABER_POSE .*actor=player1 .*torso=(BOTH_KNOCKDOWN[14]) .*start={fall[1]} .*legs=\1 ", trial, re.M)
                falls += 1
                print(line)
    print(f"Strong Reborn interceptions {contacts}, active upper parries {upper}, basic strong cuts against those parries {cuts}, confirmed falls {falls}")
    if not falls:
        raise RuntimeError("No player knockdown from a live strong Reborn strike")


def check_player_parry_timing(log):
    assert "GUARD_SETUP hp=100 defense=1" in log
    for trial in re.split(r"(?m)^GUARD_TRIAL_\d+ ", log)[1:]:
        for bind in re.finditer(r"^SABER_BIND actor=player1 move=(\d+) clip=(BOTH_P1_\w+) .*start=(\d+) end=(\d+) event=blade_contact$", trial, re.M):
            move, clip, start, end = bind.groups()
            assert int(end) - int(start) >= 300
            if not re.search(rf"^SABER_INTERCEPT t={start} attacker=guard_attacker guard=player1 ", trial[:bind.start()], re.M):
                continue
            point = re.search(rf"^SABER_PARRY_POINT t={start} actor=player1 posed=1 height=([-\d.]+) hullHeight=([-\d.]+) side=([-\d.]+) broken=0$", trial[:bind.start()], re.M)
            assert point, "Player parry needs a sampled head bolt on the contact tick"
            height, hull_height, side = map(float, point.groups())
            threshold = 0.3 if height > -5 else 0.1
            if height <= -22:
                direction = "BL" if side >= 0 else "BR"
            elif side > threshold:
                direction = "TR"
            elif side < -threshold:
                direction = "TL"
            else:
                direction = "T_"
            assert clip == f"BOTH_P1_S1_{direction}", (point[0], clip)
            samples = re.finditer(r"^SABER_POSE t=(\d+) actor=player1 move=(\d+) torso=(\w+) frame=\d+ start=(-?\d+) ", trial[bind.end():], re.M)
            held = False
            for pose in samples:
                tick, current, torso, origin = pose.groups()
                if int(tick) >= int(end):
                    if held and current != move and int(tick) - int(end) < 16:
                        print(f"Rank-one {clip} intercepted at {start} ms, contact height {height:.2f} (hull {hull_height:.2f}), released at {tick} ms")
                        return
                    break
                if (current, torso, origin) != (move, clip, start):
                    break
                held = int(end) - int(tick) <= 16
    raise RuntimeError("No intercepted rank-one player parry retained beyond 250 ms")


def check_player_knockaway(trace, mode):
    samples = []
    recoveries = []
    trials = re.split(r"^PLAYER_BREAK_TRIAL_\d+ *$", trace, flags=re.M)[1:]
    assert len(trials) == 4
    for number, trial in enumerate(trials):
        first_damage = re.search(r"^SABER_BODY_DAMAGE .*?victim=guard_attacker .*?health=(\d+)->", trial, re.M)
        if first_damage and int(first_damage[1]) != 2000:
            raise RuntimeError(f"Reborn had {first_damage[1]} health at the first blade hit in trial {number}")
        for hit in re.finditer(r"^DUEL_KNOCKAWAY t=(\d+) defender=guard_attacker .* attacker=player1 .* bound=1$", trial, re.M):
            tick = hit[1]
            assert re.search(rf"^SABER_INTERCEPT t={tick} attacker=player1 guard=guard_attacker ", trial, re.M)
            dropped = bool(re.search(rf"^SABER_HILT_SOUND t={tick} owner=player1 sample=saber_off ", trial, re.M))
            samples.append((number, tick, dropped))
            if dropped:
                recoil = re.search(rf"^SABER_BIND actor=player1 move=\d+ clip=(BOTH_V1_\S+) .*start={tick} end=(\d+) event=blade_contact$", trial, re.M)
                assert recoil, f"No recoil bound at knockaway {tick}"
                recovery = trial[hit.end():].partition("DUEL_KNOCKAWAY")[0]
                catches = re.findall(r"^SABER_HILT_SOUND t=(\d+) owner=player1 sample=sound/jk2/weapons/saber/saber_catch.wav ", recovery, re.M)
                assert all(int(t) >= int(recoil[2]) for t in catches), (tick, recoil[2], catches)
                poses = re.findall(rf"^testMissionAnim: name=player1 .* time=(\d+) start={tick} end={recoil[2]} .*torsoClip={recoil[1]}$", recovery, re.M)
                if catches and any(int(tick) < int(t) < int(recoil[2]) for t in poses):
                    recoveries.append((tick, recoil[2], catches[0]))
    if not samples or any(row[2] for row in samples) != (mode == "realistic"):
        raise RuntimeError(f"{mode}: knockaway samples {samples}")
    if mode == "realistic" and not recoveries:
        raise RuntimeError("No sampled broken-parry pose followed by a player catch")
    print(f"{mode}: knockaway samples {samples}")
    if recoveries:
        print(f"Observed player recoil start, end and catch: {recoveries}")


def check_knockaway_restore(trace):
    before, live = trace.split("KNOCKAWAY_LIVE ", 1)
    live, restored = live.split("KNOCKAWAY_RESTORED ", 1)
    pose = re.findall(r"^testMissionAnim: name=player1 .* time=(\d+) start=(\d+) end=(\d+) legsClip=(BOTH_V1_\S+) torsoClip=\4$", before, re.M)
    assert pose and "Saved 'pit_knockaway_recoil'" in before
    saved, start, end, clip = pose[-1]
    assert int(start) < int(saved) < int(end)
    assert re.search(rf"^SABER_HILT_SOUND t={start} owner=player1 sample=saber_off ", before, re.M)
    assert re.search(r"loading a v\d+ savegame", live)
    pattern = re.compile(r"^(?:testMissionAnim: name=player1 |SABER_HILT_SOUND t=\d+ owner=player1 |PLAYER_HILT_GUIDE |JKX_PLAYER_SABER_CATCH$).*", re.M)
    def sequence(interval):
        return pattern.findall(interval.split("KNOCKAWAY_END", 1)[0])
    events = sequence(live)
    assert events == sequence(restored), "Restoring the loose hilt changed its sounds, catch or actor pose"
    flight = re.compile(r"^SABER_FLIGHT_AXIS .*", re.M)
    axes = flight.findall(live.split("KNOCKAWAY_END", 1)[0])
    assert axes and axes == flight.findall(restored.split("KNOCKAWAY_END", 1)[0]), "Loose hilt trajectory changed on reload"
    assert any(f"start={start} end={end} legsClip={clip} torsoClip={clip}" in event for event in events)
    assert all("sample=saber_off " not in event for event in events)
    assert events.count("JKX_PLAYER_SABER_CATCH") == 1
    catch = next(event for event in events if "sample=sound/jk2/weapons/saber/saber_catch.wav " in event)
    assert int(re.search(r"t=(\d+)", catch)[1]) >= int(end)
    for interval in (live, restored):
        after_catch = interval.split("JKX_PLAYER_SABER_CATCH", 1)[1].split("KNOCKAWAY_END", 1)[0]
        assert re.search(r"^JKX_SABER_PRESENTATION active=1 glow=\d+ core=\d+ length=[1-9]", after_catch, re.M), "Recovered saber must render its blade"
    print(f"Saved {clip} at {saved} ms, recoil ended at {end}; {len(events)} matching pose and hilt events. {catch}")


def check_player_broken_guard(trace, mode):
    trials = re.split(r"^PLAYER_BREAK_TRIAL_\d+ *$", trace, flags=re.M)[1:]
    breaks = []
    catches = []
    for trial, interval in enumerate(trials):
        contacts = set(re.findall(r"^SABER_INTERCEPT t=(\d+) attacker=player1 guard=guard_attacker ", interval, re.M))
        broken = set(re.findall(r"^SABER_BIND actor=guard_attacker .*clip=BOTH_H1_.* start=(\d+) .*event=blade_contact$", interval, re.M))
        broken.update(re.findall(r"^DUEL_PARRY_FALL t=(\d+) actor=guard_attacker attacker=player1 .* broken=1 disarm=[01]$", interval, re.M))
        breaks.extend((trial, t) for t in sorted(contacts & broken))
        for drop in re.finditer(r"^DUEL_HELD_DISARM t=(\d+) actor=guard_attacker cause=broken-guard ", interval, re.M):
            tick = drop[1]
            assert tick in contacts & broken
            remaining = interval[drop.end():].partition("DUEL_HELD_DISARM")[0]
            assert re.search(rf"^DUEL_BROKEN_GUARD_DISARM t={tick} attacker=player1 .*defender=guard_attacker .*released=1$", remaining, re.M)
            catch = re.search(r"^DUEL_SABER_CATCH t=(\d+) actor=guard_attacker$", remaining, re.M)
            assert catch and int(catch[1]) > int(tick), f"Missing recovery in trial {trial} after {tick}"
            catches.append((trial, tick, catch[1]))
    if len(trials) != 4 or not breaks or bool(catches) != (mode == "realistic"):
        raise RuntimeError(f"{mode}: {len(trials)} trials, guard breaks {breaks}, recoveries {catches}")
    print(f"{mode}: guard breaks {breaks}, disarm and catch times {catches}")


def check_player_guard_disarm(log, mode):
    marker = re.search(r"^GUARD_MODE (.+)$", log, re.M)
    assert marker and marker[1].replace(" ", "") == mode
    setup = re.search(r"^GUARD_SETUP hp=(\d+) defense=1$", log, re.M)
    assert setup and int(setup[1]) == 100, "Expected a full-health rank-one player"
    for trial in re.split(r"(?m)^GUARD_TRIAL_\d+ ", log)[1:]:
        for release in re.finditer(r"^DUEL_BROKEN_GUARD_DISARM t=(\d+) attacker=guard_attacker .*defender=player1 reaction=(\d+) released=1$", trial, re.M):
            tick, move = release.groups()
            prefix = trial[:release.start()]
            assert re.search(rf"^SABER_INTERCEPT t={tick} attacker=guard_attacker guard=player1 ", prefix, re.M)
            assert re.search(rf"^SABER_BIND actor=player1 move={move} clip=BOTH_H1_.* start={tick} .*event=blade_contact$", prefix, re.M)
            poses = re.findall(r"^SABER_POSE t=\d+ actor=player1 move=(\d+) ", prefix, re.M)
            if not poses or poses[-1] != "1":
                continue
            assert re.search(rf"^SABER_BIND actor=player1 move={move} clip=BOTH_H1_S1_B_ .*start={tick} ", prefix, re.M)
            if mode == "unguarded-medium":
                assert re.search(rf"^SABER_NPC_SWEEP t={tick} actor=guard_attacker move=\d+ power=2$", prefix, re.M)
            flight = trial[release.end():].partition("DUEL_BROKEN_GUARD_DISARM")[0]
            landing = re.search(r"^PLAYER_HILT_SETTLE t=(\d+) ", flight, re.M)
            if landing and int(landing[1]) > int(tick) and "JKX_PLAYER_SABER_CATCH" in flight[landing.end():]:
                print(f"Reborn broke the player's guard at {tick} ms; the hilt landed at {landing[1]} ms and was recovered")
                return
    raise RuntimeError("No confirmed player broken-guard disarm and landed hilt in six trials")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    ambush = parser.add_mutually_exclusive_group()
    ambush.add_argument("--kejim-follow-route", action="store_true", help="check allied blocked waypoints on Kejim Post ramps")
    ambush.add_argument("--kejim-follow-clearance", action="store_true", help="require the follower to jump the lower obstacles and land on the leader's level")
    ambush.add_argument("--kejim-combat-route", action="store_true", help="check a combat jump toward a blocked waypoint on Kejim Post")
    ambush.add_argument("--ambush", action="store_true")
    ambush.add_argument("--ambush-pain", action="store_true")
    ambush.add_argument("--ambush-assigned", action="store_true")
    ambush.add_argument("--ambush-danger", action="store_true")
    ambush.add_argument("--patrol", action="store_true")
    ambush.add_argument("--patrol-erosion", action="store_true", help="toggle retail enemy search on an idle Jedi with a lit saber")
    ambush.add_argument("--ranged-aggression", action="store_true")
    ambush.add_argument("--mind-resist", choices=("tavion", "reborn", "desann"))
    ambush.add_argument("--patrol-watch", action="store_true")
    ambush.add_argument("--patrol-gaze", action="store_true")
    ambush.add_argument("--rear-opponent", action="store_true")
    ambush.add_argument("--submerged-saber", choices=("water", "slime", "lava"))
    ambush.add_argument("--patrol-return", action="store_true", help="acquire a player from the returning saber trajectory")
    ambush.add_argument("--patrol-npc-return", action="store_true", help="acquire Desann from his returning saber")
    ambush.add_argument("--sentry-untargetable-owner", action="store_true", help="keep the deployed sentry owner untargetable after knockdown")
    ambush.add_argument("--sentry-depletion", action="store_true", help="exercise the last ammunition count on an authored PAS")
    ambush.add_argument("--narrow-lightning", choices=("accepted", "declined"), help="trace rank-two lightning through a saber defender in Pit")
    ambush.add_argument("--wide-lightning", action="store_true", help="check simultaneous forward receivers and a rear control")
    ambush.add_argument("--enemy-flip", nargs="?", const="slash", choices=("slash", "wall", "backstab"),
                        help="pose a targeted opponent's special move and check the defending Reborn's response")
    ambush.add_argument("--disruptor-dodge", nargs="?", const="torso", choices=("torso", "leg", "leg-no-acrobatics", "airborne", "pass-through", "scoped"), help="check the Jedi response to aimed Disruptor fire in Pit")
    ambush.add_argument("--sentry-fire", action="store_true", help="observe a deployed sentry firing at a Jedi without assigning either enemy")
    ambush.add_argument("--portable-sentry", action="store_true", help="deploy a PAS and check the Jedi push and owner handoff")
    ambush.add_argument("--nonactor-reach", action="store_true", help="measure combat reach to an SDK object")
    ambush.add_argument("--zero-gravity-chase", choices=("wall", "open", "long", "retry"), help="test short wall pushes, the chase retry deadline and long launches with per-actor zero gravity")
    ambush.add_argument("--unsupported-chase", action="store_true", help="check pursuit rejects an unsupported destination and recovers once it is lowered")
    ambush.add_argument("--force-crystals", action="store_true")
    ambush.add_argument("--shadowtroopers", action="store_true")
    ambush.add_argument("--cloak", action="store_true")
    ambush.add_argument("--cloak-save", action="store_true", help="reload during a wounded Shadowtrooper's cloak transition")
    ambush.add_argument("--gloat", action="store_true")
    ambush.add_argument("--gloat-player", action="store_true", help="allow Tavion to defeat the player at the authored Pit start")
    ambush.add_argument("--gloat-script", action="store_true", help="interrupt an ongoing victory approach with an SDK scripted pose")
    ambush.add_argument("--patrol-targets", action="store_true")
    ambush.add_argument("--retarget", action="store_true")
    ambush.add_argument("--gloat-ally", action="store_true")
    ambush.add_argument("--gloat-third-party", action="store_true")
    ambush.add_argument("--gloat-retarget", action="store_true")
    ambush.add_argument("--gloat-save", action="store_true")
    ambush.add_argument("--follow-ledge", action="store_true")
    ambush.add_argument("--follow-obstacle", action="store_true", help="check an allied Jedi's blocked navigation retry with an intervening obstacle")
    ambush.add_argument("--follow-down-obstacle", action="store_true", help="check the reverse route down the Pit ledge with the same obstacle")
    ambush.add_argument("--follow-no-acrobatics", action="store_true")
    ambush.add_argument("--follow-rim", action="store_true")
    ambush.add_argument("--follow-turn", action="store_true", help="move the guide sideways after Luke takes off")
    ambush.add_argument("--follow-defaults", action="store_true")
    ambush.add_argument("--follow-enemy", action="store_true")
    ambush.add_argument("--follow-sight", action="store_true")
    ambush.add_argument("--follow-alert", action="store_true")
    ambush.add_argument("--follow-bolt", action="store_true")
    ambush.add_argument("--follow-npc-bolt", action="store_true")
    ambush.add_argument("--follow-impact", action="store_true")
    ambush.add_argument("--follow-charge", choices=("tripmine-sound", "tripmine-sight", "detpack-sound", "detpack-sight"))
    ambush.add_argument("--follow-alert-save", action="store_true")
    ambush.add_argument("--follow-player-hit", action="store_true")
    ambush.add_argument("--follow-player-hurt", action="store_true")
    ambush.add_argument("--follow-player-priority", action="store_true")
    ambush.add_argument("--follow-player-shield", action="store_true")
    ambush.add_argument("--saber-shield", action="store_true")
    ambush.add_argument("--idle-blade", action="store_true")
    ambush.add_argument("--follow-player-outgoing", action="store_true")
    ambush.add_argument("--ally-damage", action="store_true", help="compare splash and direct E-11 damage on Luke")
    ambush.add_argument("--ally-turn", type=int, choices=(0, 1, 2), help="shoot Luke until the retail difficulty threshold")
    ambush.add_argument("--ally-guilt", action="store_true", help="survive retaliation and check the ten-second guilt death")
    parser.add_argument("--ignore-pain", action="store_true", help="test ceiling release with its pain animation suppressed")
    ambush.add_argument("--npc-pull-player", nargs="?", const="blaster", choices=("blaster", "saber"), help="check player knockback or saber resistance to Desann in Pit")
    ambush.add_argument("--outside-lock-push", action="store_true", help="aim a player Push at the Reborn in a Luke-Reborn lock")
    ambush.add_argument("--player-parry-fall", action="store_true", help="verify both player animation channels and recovery after a controlled Pit knockdown")
    ambush.add_argument("--player-crossed-guard", action="store_true", help="observe a strong Reborn striking while the player parries a second Reborn")
    ambush.add_argument("--player-parry-timing", action="store_true", help="measure rank-one player melee parry time against a fast-style Reborn")
    ambush.add_argument("--player-guard-follow", action="store_true", help="cross the released rank-three player guard with a lower-offense medium Reborn cut")
    ambush.add_argument("--player-break-guard", choices=("ordinary", "realistic"),
                        help="attack a rank-one defender with player input and check broken-guard disarm eligibility")
    ambush.add_argument("--player-knockaway", choices=("ordinary", "realistic"),
                        help="attack a rank-three defender with a fast cut and check the player's loose hilt")
    ambush.add_argument("--player-guard-disarm", nargs="?", const="auto", choices=("auto", "unguarded", "unguarded-medium"), help="face a Reborn with rank-one saber defense on the upper Pit floor")
    ambush.add_argument("--player-lock-disarm", nargs="?", const="disarm", choices=("disarm", "hand", "reserve", "fresh-reserve"), help="exercise the low-health player lock finishers or compare the 19/20 Force reserve")
    ambush.add_argument("--player-lock-pressure", action="store_true", help="measure held and tapped player attack against a zero-strength opponent")
    ambush.add_argument("--player-lock-throw", nargs="?", const="charged", choices=("charged", "depleted", "strong-guard"), help="exercise player Pull and Push inputs in a paired saber lock")
    ambush.add_argument("--player-throw", action="store_true", help="drive direct Push and cone Pull against a grounded Jedi")
    parser.add_argument("--lock-rng-offset", type=int, default=0,
                        help="start the controlled player finisher trials this many random draws after the saved lock")
    parser.add_argument("--reload-knockaway", action="store_true", help="reload the loose player saber during its broken-parry recoil")
    args = parser.parse_args()
    if args.reload_knockaway and args.player_knockaway != "realistic":
        parser.error("--reload-knockaway requires --player-knockaway realistic")
    liquid_contents = {"water": 4, "slime": 1 << 27, "lava": 1 << 26}.get(args.submerged_saber, 4)
    if args.lock_rng_offset < 0 or (args.lock_rng_offset and not args.player_lock_disarm):
        parser.error("--lock-rng-offset requires --player-lock-disarm and a nonnegative count")
    if args.ignore_pain and not args.ambush_pain:
        parser.error("--ignore-pain requires --ambush-pain")
    charge, _, sense = (args.follow_charge or "").partition("-")
    victory_case = args.gloat or args.gloat_ally or args.gloat_third_party or args.gloat_retarget or args.gloat_save or args.gloat_script
    root = Path(__file__).resolve().parents[2]
    sys.path.insert(0, str(root / "tools/build"))
    from convert_kejim_campaign import native_run

    profile = root / ".tmp/jkx/test-profiles/charge-light"
    if args.kejim_follow_route or args.kejim_combat_route or args.kejim_follow_clearance:
        return check_kejim_routes(root, args.q4, profile, native_run, args.kejim_combat_route, args.kejim_follow_clearance)
    game = profile / "jkx"
    script = game / "maps/jk2/pit.script"
    label = "duelist-spawn"
    commands = []
    for skill in range(3):
        commands.extend([f"g_skill {skill}", "ai_debugActions *", "devmap jk2/pit", "waitMsec 500",
                         "testMission call spawnDuelists", "waitMsec 200", "testMission call reportHealth",
                         "waitMsec 100"])
    if args.npc_pull_player:
        commands = ["g_skill 1", "developer 1", "devmap jk2/pit", "waitMsec 500", "god", "give all",
                    "testWeaponScope weapon_e11", "remove tavion", "waitMsec 1200", "testMission call setupPlayerPull",
                    "waitMsec 100", "ai_debugActions thrower", "testMission call samplePlayerPull", "waitMsec 12000"]
    if args.npc_pull_player == "saber":
        commands = ["g_skill 1", "developer 1", "d_saberBattleLog 1", "devmap jk2/pit", "waitMsec 500",
                    "god", "give all", "testWeaponScope weapon_saber", "remove tavion", "waitMsec 1200",
                    "testMission call setupPlayerPull", "testMission call faceThrower", "ai_debugActions thrower",
                    "saveGame player_pull_fixture"]
        for draws in (0, 3, 7, 12, 18, 25):
            if draws:
                commands.extend(["loadGame player_pull_fixture", "ai_debugActions thrower"])
            commands.extend([f'script "float i; for (i=0; i<{draws}; i++) {{ sys.random(1); }}"', f"echo PLAYER_PULL_TRIAL_{draws}", "waitMsec 2400"])
    if args.outside_lock_push:
        commands = ["g_skill 0", "developer 1", "d_saberBattleLog 1", "devmap jk2/pit", "waitMsec 600",
                    "god", "notarget", "remove tavion", "waitMsec 800", "testMission call setupOutsideLock",
                    "waitMsec 160", "ai_debugActions lock_target", "testHitMaterials luke saberLock lock_target",
                    "waitMsec 100", "saveGame outside_lock_fixture"]
        for draws in (0, 8, 16):
            if draws:
                commands.extend(["loadGame outside_lock_fixture", "ai_debugActions lock_target"])
            commands.extend([f'script "float i; for (i=0; i<{draws}; i++) {{ sys.random(1); }}"',
                             f"echo OUTSIDE_LOCK_INPUT_{draws}", "openq4_testInput 100 impulse 54 aim lock_target",
                             "waitMsec 300", "testMission call reportLockEnergy", "waitMsec 100"])
    if args.player_parry_fall:
        label = "pit-player-parry-fall"
        commands = ["developer 1", "d_saberBattleLog 1", "devmap jk2/pit", "wait 60", "remove tavion",
                    "setviewpos 800 -1220 72 90", "testWeaponScope weapon_saber", "wait 100",
                    "testHitMaterials player1 saberParryFall", "wait 18", "saveGame player_parry_fall",
                    "wait 220", "echo RELOAD_PLAYER_FALL", "loadGame player_parry_fall", "wait 220",
                    "openq4_testInput 400 attack", "wait 130", "echo CROUCHED_PLAYER_FALL",
                    "openq4_testInput 2600 crouch", "wait 30", "testHitMaterials player1 saberParryFall",
                    "wait 210", "echo JUMP_PLAYER_FALL", "testMission call enableRecoveryJump",
                    "testHitMaterials player1 saberParryFall", "openq4_testInput 2600 jump", "wait 220"]
        for ceiling in (True, False):
            commands += ["echo CLEARANCE_" + ("LOW" if ceiling else "OPEN"),
                         "setviewpos 800 -1220 72 90", "wait 50", "openq4_testInput 3000 crouch", "wait 30"]
            if ceiling:
                commands += ["testMission call placeRecoveryCeiling", "wait 2", "testMission recovery_ceiling"]
            commands += ["testHitMaterials player1 saberParryFall", "wait 3", "openq4_testInput 0", "wait 210"]
            if ceiling:
                commands += ["remove recovery_ceiling", "wait 8"]
    if args.player_break_guard or args.player_knockaway:
        mode = args.player_knockaway or args.player_break_guard
        action = "knockaway" if args.player_knockaway else "break-guard"
        label = f"pit-player-{action}-{mode}"
        commands = [f"g_saberRealisticCombat {int(mode == 'realistic')}", "g_skill 1",
                    "developer 1", "d_saberBattleLog 1", "devmap jk2/pit", "wait 60", "remove tavion",
                    "testWeaponScope weapon_saber", "wait 80", "testMission call setupPlayerGuard",
                    "ai_debugActions guard_attacker", f"saberStyle {1 if args.player_knockaway else 3}", "wait 3", "saveGame player_strike_start"]
        if args.reload_knockaway:
            label += "-restore"
        for trial in range(1 if args.reload_knockaway else 4):
            commands += ["loadGame player_strike_start", f"echo PLAYER_BREAK_TRIAL_{trial}"]
            commands += ["testMission call advanceDisarmRandom1"] * trial
            for pulse in range(3 if args.reload_knockaway else 7):
                if args.reload_knockaway and pulse == 2:
                    commands += ["testMission player1", "saveGame pit_knockaway_recoil", "echo KNOCKAWAY_LIVE"]
                    replay_start = len(commands)
                commands.append("openq4_testInput 800 attack aim guard_attacker joint thoracic")
                if args.reload_knockaway and pulse == 2:
                    commands += ["wait 2", "testMission player1", "wait 8", "testMission player1"]
                    commands += ["wait 10", "testMission player1"] * 4
                else:
                    commands += ["wait 10", "testMission player1"] * 5 if args.player_knockaway else ["wait 50"]
                commands += ["openq4_testInput 0", "wait 10"]
        if args.reload_knockaway:
            replay = commands[replay_start:]
            commands += ["echo KNOCKAWAY_END", "loadGame pit_knockaway_recoil", "echo KNOCKAWAY_RESTORED",
                         *replay, "echo KNOCKAWAY_END"]
        commands += ["g_saberRealisticCombat 0"]
    if args.player_guard_disarm or args.player_guard_follow or args.player_parry_timing or args.player_crossed_guard:
        label = "pit-player-guard-follow" if args.player_guard_follow else f"pit-player-guard-disarm-{args.player_guard_disarm}"
        mode = "unguarded-follow" if args.player_guard_follow else args.player_guard_disarm
        if args.player_crossed_guard:
            label = "pit-player-crossed-guard"
            mode = "auto"
        if args.player_parry_timing:
            label = "pit-player-parry-timing"
            mode = "auto"
        commands = [f"g_saberAutoBlocking {int(mode == 'auto')}", f"echo GUARD_MODE {mode}", "g_skill 1", "developer 1", "d_saberBattleLog 1", "devmap jk2/pit", "wait 60",
                    "remove tavion", "testWeaponScope weapon_saber", "wait 80",
                    "testMission call setupPlayerGuard", "wait 3", "saveGame player_guard_start", "wait 3"]
        for trial in range(6):
            if trial:
                commands += ["loadGame player_guard_start"] + ["testMission call advanceDisarmRandom1"] * trial
            target = "second_attacker" if args.player_crossed_guard else "guard_attacker"
            commands += [f"echo GUARD_TRIAL_{trial}", f"openq4_testInput 12000 aim {target} joint thoracic",
                         "wait 750", "testMission player1", "wait 2"]
    compare_reserves = args.player_lock_disarm in ("reserve", "fresh-reserve")
    if args.player_lock_disarm:
        commands = ["g_skill 1", "developer 1", "d_saberBattleLog 1", "devmap jk2/pit", "waitMsec 500",
                    "give all", "testWeaponScope weapon_saber", "waitMsec 1000",
                    "remove tavion", "wait 4"]
        if args.player_lock_disarm == "reserve":
            commands += ["echo PRE_DISARM_THROW", "testMission call faceAwayForThrow", "wait 3",
                         "openq4_testInput 200 zoom", "wait 240", "echo PRE_DISARM_THROW_END"]
        commands += ["testMission call setupPlayerLock", "waitMsec 300",
                    "testMission call armLockTarget",
                    "wait 8", "testMission call preparePlayerDisarm", "testMission call armLockTarget", "wait 1",
                    "testHitMaterials player1 saberLock lock_target", "wait 3", "echo SAVE_DISARM_CONTEST", "saveGame player_disarm_contest"]
        if compare_reserves:
            replay = ["loadGame player_disarm_contest"] + ["testMission call advanceDisarmRandom1"] * args.lock_rng_offset
            commands += [*replay, "echo RESERVE_PROBE", "wait 620", *replay, "exec configs/disarm_reserve_rewind.cfg",
                         "saveGame disarm_reserve_pair"]
            for offset in range(8):
                for reserve in (19, 20):
                    commands += ["loadGame disarm_reserve_pair", f"echo RESERVE_CASE_{offset}_{reserve}",
                                 f"testMission call setDisarmReserve{reserve}"]
                    commands += ["testMission call advanceDisarmRandom1"] * offset
                    commands += ["testMission call reportDisarmReserve", "wait 90", "testMission call reportDisarmReserve",
                                 "wait 2", "echo END_RESERVE_CASE"]
        else:
            trial_count = 12 if args.player_lock_disarm == "hand" else 4
            for offset in range(args.lock_rng_offset, args.lock_rng_offset + trial_count):
                commands += [f"echo DISARM_OFFSET_{offset}"]
                if offset:
                    commands += ["loadGame player_disarm_contest"] + ["testMission call advanceDisarmRandom1"] * offset
                commands += ["wait 700", "echo PLAYER_DISARM_TRIAL_END"]
            if args.player_lock_disarm == "disarm":
                commands += ["exec configs/player_loose_schedule.cfg"]
    if args.player_lock_throw:
        commands = ["g_skill 0", "developer 1", "d_saberBattleLog 1", "devmap jk2/pit", "waitMsec 500",
                    "god", "give all", "testWeaponScope weapon_saber", "waitMsec 1000",
                    "remove tavion", "wait 4", "testMission call setupPlayerLock", "waitMsec 300", "testMission call armLockTarget", "ai_debugActions lock_target", "wait 1", "testMission call lookDownBeforeLock", "wait 1", "testHitMaterials player1 saberLock lock_target", "testMission call sampleLockPitch",
                    "testMission call prepareSelfPowers", "wait 1",
                    "echo LOCK_SPEED_INPUT", "openq4_testInput 50 impulse 56", "waitMsec 160", "testMission call reportLockEnergy",
                    "waitMsec 64", "echo LOCK_HEAL_INPUT", "openq4_testInput 50 impulse 57", "waitMsec 160", "testMission call reportLockEnergy",
                    "waitMsec 100", "echo LOCK_PULL_INPUT", "openq4_testInput 100 impulse 55", "waitMsec 120",
                    "testMission call reportLockEnergy", "waitMsec 80", "echo LOCK_WEAK_INPUT", "openq4_testInput 100 impulse 54",
                    "waitMsec 120", "testMission call reportLockEnergy", "waitMsec 80", "echo LOCK_STRONG_INPUT",
                    "testMission call enableLockPush", "waitMsec 32",
                    "openq4_testInput 100 impulse 54", "waitMsec 200", "testMission call reportLockEnergy", "wait 4"]
    if args.player_lock_pressure:
        commands = ["g_skill 0", "developer 1", "d_saberBattleLog 1", "devmap jk2/pit", "wait 32",
                    "god", "give all", "testWeaponScope weapon_saber", "wait 63", "remove tavion",
                    "wait 4", "testMission call setupPlayerLock", "wait 3", "testMission call armLockTarget",
                    "testMission call prepareLockPressure", "wait 1", "openq4_testInput 450 attack", "wait 3",
                    "testHitMaterials player1 saberLock lock_target", "echo PRESSURE_ENTRY_HELD", "wait 20",
                    "openq4_testInput 0", "wait 3"]
        for tap in range(12):
            commands.append(f"echo PRESSURE_{tap}")
            if tap == 0:
                commands += ["openq4_testInput 48 attack", "wait 5", "saveGame pit_lock_blend",
                             "echo BLEND_LIVE", "wait 10", "echo BLEND_LIVE_END"]
            else:
                commands += ["openq4_testInput 200 attack", "wait 15"]
            commands += ["openq4_testInput 0", "wait 3"]
        commands.append("wait 90")
        replay = commands[commands.index("echo BLEND_LIVE") + 1:]
        commands += ["echo PRESSURE_END", "loadGame pit_lock_blend", "echo BLEND_RESTORED",
                     *replay, "echo BLEND_RESTORED_END"]
    if args.player_throw:
        commands = ["g_skill 1", "developer 1", "devmap jk2/pit", "waitMsec 500", "god", "notarget",
                    "testMission call setupMindTarget", "waitMsec 400", "ai_debugActions mind_target",
                    "testMission call prepareProtectedThrow", "waitMsec 100", "openq4_testInput 100 impulse 54",
                    "waitMsec 160", "testMission call reportProtectedThrow", "waitMsec 1300",
                    "testMission call prepareThrowTarget", "waitMsec 100", "openq4_testInput 100 impulse 54 aim mind_target",
                    "waitMsec 1400", "testMission call prepareThrowTarget", "waitMsec 100",
                    "openq4_testInput 100 impulse 55 aim mind_target", "waitMsec 1400",
                    "echo PLAYER_THROW_FACING"]
        for _ in range(5):
            commands.extend(["testMission call prepareFacingThrowTarget", "waitMsec 200",
                             "openq4_testInput 100 impulse 54 aim mind_target", "waitMsec 1400"])
    if args.mind_resist:
        commands = ["g_skill 1", "developer 1", "devmap jk2/pit", "waitMsec 500", "god", "notarget",
                    "testMission call setupMindTarget", "waitMsec 400", "ai_debugActions mind_target",
                    "testMission call protectMindTarget", "testMission call prepareMindCast", "waitMsec 100",
                    "openq4_testInput 100 impulse 58 aim mind_target", "waitMsec 160",
                    "testMission call reportMindCast", "waitMsec 1100", "testMission call releaseMindTarget",
                    "testMission call prepareMindCast", "waitMsec 100", "openq4_testInput 100 impulse 58 aim mind_target",
                    "waitMsec 160", "testMission call reportMindCast", "waitMsec 100"]
    if args.patrol_erosion:
        commands = ["g_skill 1", "developer 1", "devmap jk2/pit", "waitMsec 400", "notarget",
                    "testMission call setupPatrol", "waitMsec 300", "ai_debugActions patroller",
                    "testMission call suspendPatrolSearch", "waitMsec 6000", "testMission call reportPatrolErosion",
                    "testMission call lowerPatrolAggression", "waitMsec 200", "testMission call reportPatrolErosion",
                    "testMission call resumePatrolSearch", "waitMsec 200", "testMission call reportPatrolErosion",
                    "testMission call suspendFollowerSearch", "waitMsec 200", "testMission call reportPatrolErosion",
                    "waitMsec 100"]
    if args.ranged_aggression:
        commands = ["g_skill 1", "developer 1", "devmap jk2/pit", "waitMsec 500", "god", "give all",
                    "testWeaponScope weapon_e11", "waitMsec 900", "testMission call setupPatrol",
                    "testMission call placeRangedActors", "waitMsec 400", "ai_debugActions patroller",
                    "testMission call inspectRangedFloor", 'screenshot "screenshots/ranged-pit-floor.tga"',
                    "testMission call startRangedCombat",
                    "waitMsec 300", "notarget", "testMission call spawnRangedOpponent", "waitMsec 150",
                    "testMission call fireRangedOpponent", "waitMsec 320", "testMission call sampleRangedOpponent",
                    "waitMsec 1200", "testMission call sampleRangedOpponent", "waitMsec 350"]
    if args.ambush or args.ambush_pain or args.ambush_assigned:
        release = "testMission call hurtAmbusher" if args.ambush_pain else "notarget"
        if args.ambush_assigned:
            release = "testMission call assignAmbushEnemy"
        commands = ["g_skill 1", "developer 1", "devmap jk2/pit", "waitMsec 500", "notarget",
                    "testMission call spawnAmbush", "waitMsec 50", "ai_debugActions test_ambush", "waitMsec 350", "testMission call reportAmbush",
                    "testMission call moveUnderAmbush", "waitMsec 400", "testMission call reportAmbush", "waitMsec 100",
                    release, "waitMsec 160", "testMission call reportAmbush",
                    "waitMsec 1600", "testMission call reportAmbush", "waitMsec 100"]
    if args.patrol or args.patrol_watch:
        final_step = "waitMsec 24000" if args.patrol_watch else "testMission call approachPatrol"
        commands = ["g_skill 1", "developer 1", "devmap jk2/pit", "waitMsec 400", "god",
                    "testMission call setupPatrol", "waitMsec 800", "testMission call reportPatrol",
                    "waitMsec 5200", "testMission call reportPatrol", "waitMsec 100",
                    final_step, "waitMsec 500", "testMission call reportPatrol", "waitMsec 100"]
    if args.patrol_return:
        commands = ["g_skill 1", "developer 1", "devmap jk2/pit", "waitMsec 400", "god", "notarget",
                    "give all", "testWeaponScope weapon_saber", "testMission call setupPatrol",
                    "waitMsec 300", "testMission call positionPatrolThrow", "ai_debugActions patroller",
                    "waitMsec 800", "openq4_testInput 1100 zoom", "waitMsec 1120", "notarget",
                    "waitMsec 1200", "testMission call reportPatrol", "waitMsec 100"]
    if args.patrol_npc_return:
        commands = ["g_skill 1", "developer 1", "devmap jk2/pit", "waitMsec 400", "god", "ai_debugActions *",
                    "testMission call watchNpcReturn", "waitMsec 3000"]
    if args.enemy_flip:
        commands = ["g_skill 1", "developer 1", "devmap jk2/pit", "waitMsec 400", "notarget",
                    "testMission call setupPatrol", "waitMsec 400", "testMission call setupFlipOpponent",
                    "ai_debugActions *", "waitMsec 300", "testMission call " +
                    {"slash": "presentEnemyFlip", "wall": "presentWallFlip", "backstab": "presentBackstab"}[args.enemy_flip],
                    "testMission call sampleEnemyMove", "waitMsec 1600"]
    if args.narrow_lightning or args.wide_lightning:
        setup = ["testMission call disablePatrolAcrobatics"] if args.narrow_lightning == "declined" else []
        targets = (["testMission call setupWideLightning"] if args.wide_lightning else
                   ["testMission call spawnDisruptorBackstop", "testMission call grantNarrowLightning"])
        commands = ["g_skill 1", "developer 1", "devmap jk2/pit", "waitMsec 400", "notarget", "give all",
                    "testMission call setupPatrol", "waitMsec 500", "testMission call placeRangedActors", "waitMsec 1000",
                    *targets,
                    *setup, "ai_debugActions patroller", "d_saberBattleLog 1", "openq4_testInput 250 aim patroller joint cervical",
                    "waitMsec 270", "testMission call reportDisruptorTarget", "waitMsec 100",
                    "openq4_testInput 430 forcelightning aim patroller joint cervical", "waitMsec 1010",
                    "testMission call reportDisruptorTarget", "waitMsec 100"]
    if args.disruptor_dodge:
        joint = "thoracic" if not args.disruptor_dodge.startswith("leg") else "rtibia"
        aim = f"aim patroller joint {joint}"
        setup = ["testMission call disablePatrolAcrobatics"] if args.disruptor_dodge == "leg-no-acrobatics" else []
        if args.disruptor_dodge == "pass-through":
            setup = ["testMission call spawnDisruptorBackstop"]
        before_shot = ["testMission call launchDisruptorTarget", "waitMsec 100"] if args.disruptor_dodge == "airborne" else []
        held = 1650 if args.disruptor_dodge == "scoped" else 100
        if args.disruptor_dodge == "scoped":
            setup = ["openq4_testInput 80 zoom", "waitMsec 200"]
        commands = ["g_skill 1", "developer 1", "devmap jk2/pit", "waitMsec 400", "notarget", "give all",
                    "testWeaponScope weapon_disruptor", "testMission call setupPatrol", "waitMsec 500",
                    "testMission call placeRangedActors", "waitMsec 1000", "ai_debugActions patroller",
                    *setup, f"openq4_testInput 250 {aim}", "waitMsec 270", "testMission call reportDisruptorTarget", "waitMsec 100",
                    *before_shot, f"openq4_testInput {held} {aim} attack", f"waitMsec {held + 80}",
                    "testMission call reportDisruptorTarget", "waitMsec 900"]
    if args.sentry_depletion:
        commands = ["g_skill 1", "developer 1", "devmap jk2/pit", "waitMsec 400", "notarget",
                    "testMission call setupPatrol", "waitMsec 300", "testMission call placeRangedActors",
                    "waitMsec 300", "ai_debugActions patroller", "testMission call spawnLimitedSentry",
                    "waitMsec 6000", "testMission call inspectLimitedSentry", "waitMsec 1500"]
    if args.sentry_fire:
        commands = ["g_skill 1", "developer 1", "devmap jk2/pit", "waitMsec 400", "god", "notarget",
                    "give all", "testMission call setupPatrol", "waitMsec 300", "testMission call placeRangedActors",
                    "waitMsec 300", "ai_debugActions patroller", "use_sentry", "waitMsec 12000"]
    if args.portable_sentry or args.sentry_untargetable_owner:
        commands = ["g_skill 1", "developer 1", "devmap jk2/pit", "waitMsec 400", "god", "notarget",
                    "give all", "testMission call setupPatrol", "waitMsec 300", "testMission call placeRangedActors",
                    "waitMsec 300", "use_sentry", "waitMsec 1300", "ai_debugActions patroller"]
        if args.portable_sentry:
            commands.append("notarget")
        commands.extend(["testMission call targetPortableSentry", "waitMsec 3000"])
    if args.nonactor_reach or args.unsupported_chase or args.zero_gravity_chase:
        commands = ["g_skill 1", "developer 1", "devmap jk2/pit", "waitMsec 400", "notarget",
                    "testMission call setupPatrol", "waitMsec 450", "ai_debugActions patroller",
                    "testMission call measureObjectReach", "waitMsec 600", "testMission call pursueObject",
                    "waitMsec 3500", "testMission patroller", "testMission call probeChaseRoll", "waitMsec 1000"]
        if args.unsupported_chase:
            index = commands.index("testMission call pursueObject")
            commands[index:index] = ["testMission call raiseChaseObject", "waitMsec 1500", "remove approach_lip"]
        if args.zero_gravity_chase:
            commands = commands[:commands.index("testMission call probeChaseRoll")]
    if args.submerged_saber:
        commands = ["g_skill 1", "devmap jk2/pit", "waitMsec 400", "god", "testMission call setupPatrol",
                    "waitMsec 300", "testMission call placeRangedActors", "testMission call prepareLiquidCombat",
                    "ai_debugActions patroller", "waitMsec 600", "testMission call reportPatrol",
                    "testMission call shallowRoom", "waitMsec 300", "testMission call reportPatrol",
                    "testMission call floodRoom", "waitMsec 1200", "testMission call reportPatrol",
                    "testMission call drainRoom", "waitMsec 600", "testMission call reportPatrol", "waitMsec 100"]
    if args.rear_opponent:
        commands = ["g_skill 1", "d_saberBattleLog 1", "devmap jk2/pit", "waitMsec 400", "god", "testMission call setupRearOpponent",
                    "ai_debugActions tavion", "waitMsec 500"]
        for _ in range(4):
            commands.extend(["testMission call startRearApproach", "waitMsec 1700", "testMission call launchApproach",
                             "openq4_testInput 220 forward 127 run", "waitMsec 240"])
    if args.patrol_targets or args.retarget:
        commands = ["g_skill 1", "developer 1", "devmap jk2/pit", "waitMsec 400", "god",
                    "testMission call setupPatrol", "waitMsec 600", "ai_debugActions patroller", "testMission call setupPatrolAlly",
                    "waitMsec 500", "testMission call reportTargets", "waitMsec 100",
                    "testMission call approachAlly", "waitMsec 300", "testMission call reportTargets", "waitMsec 100"]
        if args.retarget:
            commands.extend(["testMission call retargetPatrol", "waitMsec 200", "testMission call reportTargets",
                             "testMission call observeRecheck", "waitMsec 30000"])
    if args.patrol_gaze:
        commands = ["g_skill 1", "developer 1", "devmap jk2/pit", "waitMsec 400", "god", "noclip",
                    "testMission call setupPatrol", "testMission call moveBeyondWatchRange", "waitMsec 300",
                    "ai_debugActions patroller", "waitMsec 6000", "testMission call reportPatrol", "waitMsec 100"]
    if args.force_crystals:
        label = "pit-force-crystals"
        commands = ["g_skill 1", "devmap jk2/pit", "waitMsec 400", "notarget", "god",
                    "testMission call spawnShadows", "testMission call crystalControl", "waitMsec 400",
                    "testMission call reportCrystals", "testMission call dropCrystals", "waitMsec 900",
                    "testMission call reportCrystals", "testMission call touchCrystal", "waitMsec 200",
                    "testMission call reportCrystals", "testMission call spendForce", "waitMsec 200",
                    "testMission call reportCrystals", "testMission call touchCrystal", "waitMsec 200",
                    "testMission call reportCrystals", "waitMsec 200"]
    if args.shadowtroopers:
        commands = []
        for skill in range(3):
            commands.extend([f"g_skill {skill}", "devmap jk2/pit", "waitMsec 400", "notarget",
                             "testMission call spawnShadows", "waitMsec 200", "testMission call reportShadows",
                             "waitMsec 100"])
    if args.cloak or args.cloak_save:
        commands = ["g_skill 1", "developer 1", "devmap jk2/pit", "waitMsec 400", "notarget",
                    "testMission call spawnShadows", "wait 19", "ai_debugActions shadow_one",
                    "testMission call reportCloak", "testMission call gripShadow", "wait 10",
                    "testMission call reportCloak", "wait 57", "testMission call reportCloak",
                    "testMission call hurtShadow", "wait 10", "testMission call reportCloak",
                    "wait 88", "testMission call reportCloak", "testMission call killShadow",
                    "wait 10", "testMission call reportCloak", "wait 10"]
        if args.cloak_save:
            cut = commands.index("wait 88")
            commands = commands[:cut] + ["wait 2", "saveGame shadow_cloak_fixture", "wait 88",
                "testMission call reportCloak", "wait 2", "echo SHADOW_REWIND", "loadGame shadow_cloak_fixture",
                "ai_debugActions shadow_one", "testMission call reportCloak"] + commands[cut:]
    if args.follow_player_outgoing:
        commands = ["g_skill 1", "devmap jk2/pit", "waitMsec 400", "notarget", "testMission call setupPlayerRelay",
                    "testMission call setupShooter", "waitMsec 300", "testMission call reportOutgoing",
                    "testMission call hitJedi", "waitMsec 100", "testMission call reportOutgoing",
                    "testMission call delayedBolt", "waitMsec 100", "testMission call reportOutgoing",
                    "testMission call hitShooter", "waitMsec 100", "testMission call reportOutgoing", "waitMsec 100"]
    if args.saber_shield:
        commands = ["g_skill 1", "devmap jk2/pit", "waitMsec 400", "notarget", "testMission call setupPlayerRelay",
                    "waitMsec 300", "testMission call probeSaberShield", "waitMsec 100"]
    if args.idle_blade:
        commands = ["d_saberBattleLog 1", "devmap jk2/pit", "waitMsec 400", "notarget", "testMission call setupIdleContact",
                    "give all", "testWeaponScope weapon_saber", "pm_thirdPerson 1", "waitMsec 1200",
                    "testMission call placeIdleReceiver", "waitMsec 1500", "testMission call reportIdleReceiver",
                    "testMission call swapIdleReceiver", "waitMsec 300", "testMission call placeIdleReceiver",
                    "waitMsec 1500", "testMission call reportIdleReceiver", "wait 3"]
    if args.follow_player_shield:
        commands = ["g_skill 1", "devmap jk2/pit", "waitMsec 400", "notarget", "testMission call setupPlayerRelay",
                    "waitMsec 300", "ai_debugActions escort", "testMission call fullShield", "waitMsec 100",
                    "testMission call reportShieldTarget", "testMission call hitShield", "waitMsec 300",
                    "testMission call reportShieldTarget", "testMission call halfShield", "waitMsec 100",
                    "testMission call reportShieldTarget", "testMission call hitShield", "waitMsec 300",
                    "testMission call reportShieldTarget", "waitMsec 100"]
    if args.follow_player_priority:
        commands = ["g_skill 1", "devmap jk2/pit", "waitMsec 400", "notarget", "testMission call setupPlayerRelay",
                    "testMission call setupShooter", "waitMsec 300", "testMission call shotFromTrooper", "waitMsec 100",
                    "testMission call reportPriority", "testMission call shotFromJedi", "waitMsec 100",
                    "testMission call reportPriority", "testMission call shotFromTrooper", "waitMsec 100",
                    "testMission call reportPriority", "waitMsec 100"]
    if args.follow_player_hit or args.follow_player_hurt:
        commands = ["g_skill 1", "devmap jk2/pit", "waitMsec 400", "notarget", "testMission call setupPlayerRelay",
                    "waitMsec 300", "ai_debugActions escort", "testMission call reportPlayerRelay",
                    "testMission call exchangeDamage", "waitMsec 500", "testMission call reportPlayerRelay", "waitMsec 100"]
    if args.ally_damage:
        commands = ["g_skill 1", "developer 1", "devmap jk2/pit", "waitMsec 500", "god", "give all",
                    "testWeaponScope weapon_e11", "waitMsec 1000", "testMission call setupAlliedHit",
                    "waitMsec 300", "ai_debugActions escort", "testMission call reportAlliedHit",
                    "testMission call splashAlly", "waitMsec 300", "testMission call reportAlliedHit",
                    "openq4_testInput 300 aim escort", "waitMsec 350", "openq4_testInput 150 aim escort attack",
                    "waitMsec 350", "testMission call reportAlliedHit", "openq4_testInput 1300 aim escort attack",
                    "waitMsec 1450", "testMission call reportAlliedHit", "waitMsec 3000",
                    "testMission call reportAlliedHit", "waitMsec 100"]
    if args.ally_turn is not None or args.ally_guilt:
        skill = 2 if args.ally_guilt else args.ally_turn
        commands = [f"g_skill {skill}", "developer 1", "devmap jk2/pit", "waitMsec 500",
                    "notarget", "give all", "testWeaponScope weapon_e11", "waitMsec 1000",
                    "testMission call setupAlliedHit", "waitMsec 300", "ai_debugActions escort",
                    "testMission call prepareTurn", "openq4_testInput 300 aim escort", "waitMsec 350",
                    "openq4_testInput 9500 aim escort attack", "waitMsec 9700", "testMission call reportTurn",
                    "waitMsec 3000", "testMission call reportTurn", "waitMsec 100"]
        if args.ally_guilt:
            # Keep --ally-turn as the live E-11 exchange. For the save test
            # apply four confirmed hits outside the 500 ms debounce and
            # before the next 3 s fade. The first count fades immediately.
            first = commands.index("openq4_testInput 9500 aim escort attack")
            commands[first:first + 2] = ["testMission hit escort damage_e11_player", "waitMsec 650"] * 4
            commands.insert(first + 8, "waitMsec 5900")
            commands.insert(commands.index("give all"), "god")
            commands.insert(commands.index("testMission call prepareTurn") + 1, "testMission call prepareGuilt")
            commands.insert(commands.index("testMission call prepareGuilt") + 1, "testMission call probeCampaignExit")
            commands.insert(commands.index("waitMsec 3000"), "testWeaponScope weapon_saber")
            commands.extend(["waitMsec 2000", "testMission call reportTurn", "waitMsec 100"])
            commands.insert(commands.index("testWeaponScope weapon_saber"), "testMission call probeCampaignExit")
            pending = commands.index("testWeaponScope weapon_saber")
            commands[pending:pending] = [
                # testMission posts the probe for the next game tick. Let it
                # finish before saving or the restored thread runs it again.
                "wait 3",
                "saveGame guilt_manual", "saveGame quick", "saveGame checkPoint",
                "testAutoSave guilt_timer", "wait 6", "loadGame guilt_timer", "wait 6",
                "saveGame guilt_restored",
            ]
            commands.extend(["testMission call probeCampaignExit", "waitMsec 100"])
    if args.follow_enemy or args.follow_sight:
        commands = ["g_skill 1", "devmap jk2/pit", "waitMsec 400", "notarget",
                    "testMission call setupEnemyRelay", "waitMsec 300", "ai_debugActions escort",
                    "testMission call reportRelay", "testMission call assignFriendly", "waitMsec 400",
                    "testMission call reportRelay", "testMission call assignHostile", "waitMsec 500",
                    "testMission call reportRelay", "waitMsec 100"]
    if args.ambush_danger:
        commands = ["g_skill 1", "developer 1", "devmap jk2/pit", "waitMsec 500", "god", "give all",
                    "testWeaponScope weapon_saber", "waitMsec 1400", "testMission call setupDangerAmbush",
                    "waitMsec 500", "ai_debugActions test_ambush", "testMission call reportDangerAmbush",
                    "waitMsec 100", "openq4_testInput 2600 zoom", "waitMsec 3000",
                    "testMission call reportDangerAmbush", "waitMsec 100"]
    if args.follow_defaults:
        commands = ["g_skill 1", "devmap jk2/pit", "waitMsec 400", "notarget",
                    "testMission call setupLeaderDefaults", "waitMsec 300",
                    "testMission call reportLeaderDefaults", "waitMsec 100"]
    if args.follow_alert or args.follow_alert_save:
        commands = ["g_skill 1", "devmap jk2/pit", "waitMsec 500", "god", "give all",
                    "testWeaponScope weapon_e11", "waitMsec 1000", "testMission call setupAlertFollower",
                    "waitMsec 300", "ai_debugActions listener", "testMission call reportAlertFollower", "waitMsec 100",
                    "openq4_testInput 100 attack", "waitMsec 500", "testMission call enableFollowerAlerts",
                    "waitMsec 300", "testMission call reportAlertFollower", "waitMsec 100",
                    "openq4_testInput 100 attack", "waitMsec 500", "testMission call reportAlertFollower", "waitMsec 100"]
    if args.follow_alert_save:
        shot = commands.index("openq4_testInput 100 attack")
        commands = commands[:shot] + [
            "openq4_testInput 50 attack", "waitMsec 80", "saveGame jedi_alert_fixture", "waitMsec 450",
            "testMission call enableFollowerAlerts", "waitMsec 100", "testMission call reportAlertFollower",
            "waitMsec 100", "loadGame jedi_alert_fixture", "waitMsec 16", "ai_debugActions listener",
            "testMission call enableFollowerAlerts", "waitMsec 120", "testMission call reportAlertFollower",
            "waitMsec 100", "loadGame jedi_alert_fixture", "waitMsec 400", "testMission call enableFollowerAlerts",
            "waitMsec 150", "testMission call reportAlertFollower", "waitMsec 100"]
    if args.follow_bolt or args.follow_impact or args.follow_npc_bolt or charge:
        fire = ["openq4_testInput 80 attack"]
        if args.follow_npc_bolt:
            fire = ["testMission call fireTrooperBolt"]
        if args.follow_impact:
            fire = ['spawn target_null name floor_aim origin "820 -1220 -40"',
                    "openq4_testInput 200 aim floor_aim", "waitMsec 150", "openq4_testInput 80 aim floor_aim attack"]
        commands = ["g_skill 1", "g_debugWeapon 1", "devmap jk2/pit", "waitMsec 500", "god", "give all",
                    f"testWeaponScope weapon_{charge or 'e11'}", "waitMsec 1000", "testMission call setupBoltFollower",
                    "waitMsec 300", "ai_debugActions listener", "testMission call reportAlertFollower",
                    "waitMsec 100", *fire, "waitMsec 1000" if charge else "waitMsec 500",
                    "testMission call reportAlertFollower", "waitMsec 100"]
    follow_obstacle = args.follow_obstacle or args.follow_down_obstacle
    if args.follow_ledge or args.follow_no_acrobatics or args.follow_rim or args.follow_turn or follow_obstacle:
        commands = ["g_skill 1", "developer 1", "devmap jk2/pit", "waitMsec 400", "notarget",
                    "testMission call setupFollower", "waitMsec 900", "ai_debugActions follower",
                    "testMission call reportFollower", "testMission call startFollowing", "waitMsec 6000",
                    "testMission call reportFollower", "waitMsec 100"]
        if follow_obstacle:
            commands.insert(commands.index("testMission call startFollowing"), "ai_debugMove 1")
            commands.insert(commands.index("testMission call startFollowing"),
                            'spawn func_static name follow_obstacle solid 1 origin "681 -1125 -70" mins "-35 -10 -48" maxs "35 10 120"')
    if victory_case:
        commands = ["g_skill 1", "developer 1", "devmap jk2/pit", "waitMsec 400", "notarget",
                    "testMission call setupVictory", "waitMsec 300", "ai_debugActions victor",
                    "testMission call finishVictim", "waitMsec 200", "testMission call reportVictory",
                    "waitMsec 30000" if args.gloat else "waitMsec 500", "testMission call reportVictory", "waitMsec 100"]
    if args.gloat_save:
        commands = commands[:commands.index("testMission call finishVictim")] + [
            "testMission call prepareVictorySave", "testMission call finishVictim", "waitMsec 1400",
            "testMission call reportVictory", "waitMsec 100", "saveGame jedi_victory_fixture", "waitMsec 400",
            "testMission call markAfterSave", "waitMsec 100", "loadGame jedi_victory_fixture",
            "waitMsec 400", "ai_debugActions victor", "testMission call reportVictory",
            "testMission call reportSaveMarker", "waitMsec 12000", "testMission call reportVictory", "waitMsec 100"]
    if args.gloat_retarget:
        commands[-3:-3] = ["testMission call enterVictoryView", "waitMsec 300", "testMission call reportNewEnemy"]
    if args.gloat_script:
        commands[-3:-3] = ["testMission call interruptVictory", "waitMsec 1500", "testMission call reportVictoryScript"]
    if args.gloat_player:
        commands = ["g_skill 1", "developer 1", "d_saberBattleLog 1", "devmap jk2/pit", "waitMsec 500",
                    "ai_debugActions tavion", "testMission call observePlayerDeath",
                    "openq4_testInput 2200 forward 127 aim tavion", "wait 8000", "testMission player1"]
    (game / "configs" / f"{label}.cfg").write_text("\n".join(commands) + "\n", encoding="ascii")
    (profile / f"{label}-process.log").unlink(missing_ok=True)
    # Keep the ordinary chase above the retail 32-unit short-hop threshold.
    object_offset = "-160 0 64"
    if args.zero_gravity_chase:
        object_offset = "-220 0 24" if args.zero_gravity_chase == "long" else "-160 0 24"
    with script.open("x", encoding="ascii") as output:
        output.write('''scriptEvent float jkxGetArmor();
scriptEvent float jkxSetActor(string field, float value);
scriptEvent void attack(string attackName, string jointName);
void placeOnFloor(entity actor, vector column) {
    vector floorSweepStart = column + '0 0 128';
    vector floorSweepEnd = column - '0 0 256';
    float fraction = sys.trace(floorSweepStart, floorSweepEnd, actor.getMins(), actor.getMaxs(), 273, actor);
    vector restingOrigin = sys.getTraceEndPos();
    vector normal = sys.getTraceNormal();
    vector candidate = restingOrigin + '0 0 1';
    float clear = sys.trace(candidate, candidate + '0 0 2', actor.getMins(), actor.getMaxs(), 273, actor);
    if (fraction <= 0 || fraction >= 1 || normal_z < 0.7 || clear < 1) {
        sys.println("PLACEMENT_FAILED actor=" + actor.getName() + " support=" + fraction + " normal=" + normal + " clearance=" + clear);
        return;
    }
    vector original = actor.getOrigin();
    actor.setOrigin(candidate);
    actor.setLinearVelocity('0 0 0');
    sys.println("RANGED_FLOOR actor=" + actor.getName() + " sweep=" + fraction + " end=" + restingOrigin + " original=" + original);
}
void setupPatrol() {
    $tavion.remove();
    placeOnFloor($player1, '600 -1220 0');
    sys.setSpawnArg("name", "patroller");
    sys.setSpawnArg("origin", "895 -1220 -31");
    sys.setSpawnArg("angle", "180");
    ''' + ('sys.setSpawnArg("gravityDir", "0 0 0");' if args.zero_gravity_chase else "") + '''
    ''' + ('sys.setSpawnArg("leader", "");' if args.patrol_erosion else "") + '''
    ''' + ('''sys.setSpawnArg("no_enemy_chase", "1");
    sys.setSpawnArg("no_acrobatics", "1");
    sys.setSpawnArg("static", "1");''' if args.retarget else "") + '''
    sys.spawn("''' + ('luke' if args.patrol_erosion else 'reborn') + '''");
    placeOnFloor($patroller, $patroller.getOrigin());
}
void reportPatrol() {
    float acquired = ($patroller.getEnemy() == $player1);
    sys.println("JEDI_PATROL enemy=" + acquired + " watch=" + $patroller.getKey("watchTime") + " count=" + $patroller.getKey("investigateCount") + " blade=" + $patroller.getKey("saber_active"));
}
void suspendPatrolSearch() {
    $patroller.jkxSetActor("SET_LOOK_FOR_ENEMIES", 0);
    $patroller.setKey("aggression", "4");
    $patroller.setKey("saber_active", "1");
    $patroller.setKey("roamTime", "0");
}
void lowerPatrolAggression() {
    $patroller.setKey("aggression", "3");
}
void resumePatrolSearch() {
    $patroller.jkxSetActor("SET_LOOK_FOR_ENEMIES", 1);
}
void suspendFollowerSearch() {
    $patroller.setLeader($player1);
    suspendPatrolSearch();
}
void reportPatrolErosion() {
    sys.println("PATROL_EROSION aggression=" + $patroller.getKey("aggression") + " blade=" + $patroller.getKey("saber_active") + " deadline=" + $patroller.getKey("roamTime") + " enemy=" + ($patroller.getEnemy() != $null_entity));
}
void approachPatrol() {
    $player1.setOrigin('785 -1220 -31');
}
void positionPatrolThrow() {
    placeOnFloor($player1, '600 -1220 0');
    placeOnFloor($patroller, '865 -1140 0');
    $player1.setKey("saber_throw", "2");
    $player1.setViewAngles('0 0 0');
}
void spawnLimitedSentry() {
    sys.setSpawnArg("name", "limited_sentry");
    sys.setSpawnArg("origin", $patroller.getOrigin() + '100 0 0');
    sys.setSpawnArg("count", "2");
    sys.spawn("PAS");
}
void inspectLimitedSentry() {
    $patroller.setEnemy($limited_sentry);
    sys.println("PAS_INSPECT target=" + ($patroller.getEnemy() == $limited_sentry));
}
void targetPortableSentry() {
    vector column = $player1.getOrigin() - '30 0 0';
    sys.trace(column + '0 0 40', column - '0 0 10', '0 0 0', '0 0 0', -1, $player1);
    entity sentry = sys.getTraceEntity();
    if (sentry != $null_entity && sentry.getKey("classname") == "PAS") {
        $patroller.setAngles('0 0 0');
        $patroller.setEnemy(sentry);
        sys.println("PAS_DEPLOY count=" + $player1.getKey("sentry_count") + " name=" + sentry.getName());
        vector initial = sentry.getOrigin();
        float deadline = sys.getTime() + 2.9;
        while (sys.getTime() < deadline) {
            vector delta = sentry.getOrigin() - initial;
            vector forward = sys.angToForward(sentry.getAngles());
            sys.println("PAS_POSE t=" + sys.getTime() + " dz=" + delta_z + " x=" + forward_x + " z=" + forward_z);
            if (delta_z >= 12) { break; }
            sys.waitFrame();
        }
    }
}
void measureObjectReach() {
    vector origin = $patroller.getOrigin() + '200 0 70';
    sys.setSpawnArg("name", "object_target");
    sys.setSpawnArg("origin", origin);
    sys.setSpawnArg("mins", "-12 -12 -32");
    sys.setSpawnArg("maxs", "12 12 16");
    sys.setSpawnArg("health", "500");
    sys.setSpawnArg("solid", "1");
    entity objectTarget = sys.spawn("func_static");
    $patroller.setKey("no_enemy_chase", "1");
    $patroller.setKey("roamTime", "0");
    $patroller.setEnemy(objectTarget);
    vector offset = objectTarget.getOrigin() - $patroller.getOrigin();
    vector bottom = objectTarget.getMins();
    vector feet = $patroller.getMins();
    offset_z = offset_z + bottom_z - feet_z;
    sys.println("OBJECT_REACH expected=" + sys.vecLength(offset));
}
void raiseChaseObject() {
    placeOnFloor($patroller, '970 -1092 0');
    $patroller.setAngles('0 180 0');
    $object_target.setOrigin($patroller.getOrigin() + '-160 0 200');
    sys.setSpawnArg("name", "approach_lip");
    sys.setSpawnArg("origin", $patroller.getOrigin() + '-44 0 0');
    sys.setSpawnArg("mins", "-4 -55 0");
    sys.setSpawnArg("maxs", "4 55 72");
    sys.setSpawnArg("solid", "1");
    sys.spawn("func_static");
    $patroller.setKey("jumpChaseDebounce", "0");
    $patroller.setKey("no_enemy_chase", "0");
    $patroller.setKey("enemyCheckDebounceTime", "100000");
    sys.println("OBJECT_UNSUPPORTED");
}
void pursueObject() {
    placeOnFloor($patroller, '970 -1092 0');
    $patroller.setAngles('0 180 0');
    vector origin = $patroller.getOrigin();
    ''' + ('''vector lip = $patroller.getMaxs();
    sys.setSpawnArg("origin", origin + '1 0 0' * (lip_x + 6));
    sys.setSpawnArg("mins", "-2 -60 -64");
    sys.setSpawnArg("maxs", "2 60 128");
    sys.setSpawnArg("solid", "1");
    sys.spawn("func_static");''' if args.zero_gravity_chase == "wall" else "") + '''
    $object_target.setOrigin(origin + ''' + f"'{object_offset}'" + ''');
    sys.setSpawnArg("origin", origin + ''' + ("'-190 0 0'" if args.zero_gravity_chase == "long" else "'-72 0 0'") + ''');
    sys.setSpawnArg("mins", "-4 -55 0");
    sys.setSpawnArg("maxs", "4 55 32");
    sys.setSpawnArg("solid", "1");
    entity barrier = sys.spawn("func_static");
    $patroller.setKey("jumpChaseDebounce", "0");
    $patroller.setKey("no_enemy_chase", "0");
    $patroller.setKey("enemyCheckDebounceTime", "100000");
    $patroller.setKey("saberDuckUntil", "100000");
    sys.println("OBJECT_PURSUIT");
    ''' + ('''float expiry = sys.getTime() * 1000 + 480.5;
    $patroller.setKey("jumpChaseDebounce", "" + expiry);
    sys.wait(0.32);
    $patroller.setKey("nextDuelThink", "" + expiry);
    sys.println("OBJECT_RETRY_EXPIRY value=" + expiry);''' if args.zero_gravity_chase == "retry" else "") + '''
    float deadline = sys.getTime() + 2.5;
    while (sys.getTime() < deadline && $patroller.getKey("duelJumping") != "1") {
        sys.waitFrame();
    }
    sys.println("OBJECT_CHASE_INPUT duck=" + $patroller.getKey("saberDuckUntil") + " forward=" + $patroller.getKey("duel_forwardmove"));
    ''' + ('''vector before = $patroller.getOrigin();
    sys.waitFrame();
    sys.waitFrame();
    sys.println("OBJECT_PUSH_TRAVEL delta=" + ($patroller.getOrigin() - before));''' if args.zero_gravity_chase in ("wall", "long") else "") + '''
    float apex = origin_z;
    deadline = sys.getTime() + 1.2;
    while (sys.getTime() < deadline) {
        vector position = $patroller.getOrigin();
        if (position_z > apex) { apex = position_z; }
        sys.waitFrame();
    }
    sys.println("OBJECT_FLIGHT start=" + origin_z + " apex=" + apex);
}
void probeChaseRoll() {
    placeOnFloor($patroller, '970 -1092 0');
    $patroller.setAngles('0 180 0');
    $patroller.setEnemy($object_target);
    $patroller.setKey("forceJumpChasing", "0");
    $patroller.setKey("jumpChaseDebounce", "0");
    sys.println("OBJECT_ROLL");
    float deadline = sys.getTime() + 0.8;
    while (sys.getTime() < deadline) {
        $patroller.playAnim(2, "BOTH_ROLL_F");
        sys.waitFrame();
    }
}
void watchNpcReturn() {
    $tavion.remove();
    placeOnFloor($player1, '825 -1359 0');
    sys.setSpawnArg("name", "thrower");
    sys.setSpawnArg("origin", "860 -1092 -8");
    sys.setSpawnArg("angle", "180");
    sys.setSpawnArg("no_enemy_chase", "1");
    sys.setSpawnArg("no_acrobatics", "1");
    sys.setSpawnArg("force_lightning_level", "0");
    sys.setSpawnArg("force_grip_level", "0");
    sys.setSpawnArg("force_pull_level", "0");
    entity owner = sys.spawn("desann");
    placeOnFloor(owner, '860 -1092 0');
    owner.setEnemy($player1);
    while (owner.getKey("npc_saber_position") == "") {
        sys.waitFrame();
    }
    placeOnFloor($player1, '735 -1420 0');
    while (owner.getIntKey("npc_saber_return") == 0 ||
           owner.getIntKey("saberReturningUnlit") != 0 ||
           sys.vecLength(owner.getVectorKey("npc_saber_position") - owner.getOrigin()) < 300) {
        sys.waitFrame();
    }
    sys.setSpawnArg("name", "patroller");
    sys.setSpawnArg("spawnflags", "32");
    vector blade = owner.getVectorKey("npc_saber_position");
    vector towardOwner = sys.vecNormalize(owner.getOrigin() - blade);
    vector column = blade + towardOwner * 72;
    sys.setSpawnArg("origin", column);
    entity watcher = sys.spawn("luke");
    watcher.setLeader($null_entity);
    placeOnFloor(watcher, column);
    sys.println("NPC_RETURN_PATROL range=" + sys.vecLength(owner.getOrigin() - watcher.getOrigin()));
    while (watcher.getEnemy() == $null_entity) {
        sys.waitFrame();
    }
    sys.println("NPC_RETURN_TARGET owner=" + (watcher.getEnemy() == owner) + " returning=" + owner.getKey("npc_saber_return"));
}
void placeRangedActors() {
    placeOnFloor($patroller, '820 -1092 0');
    placeOnFloor($player1, '940 -1092 0');
    $player1.setViewAngles('12 180 0');
}
void setupFlipOpponent() {
    sys.setSpawnArg("name", "flip_opponent");
    sys.setSpawnArg("origin", "820 -1092 0");
    entity opponent = sys.spawn("luke");
    placeOnFloor(opponent, '820 -1092 0');
    placeOnFloor($patroller, '890 -1092 0');
    opponent.setLeader($null_entity);
    opponent.setEnemy($patroller);
    $patroller.setEnemy(opponent);
}
void presentEnemyFlip() {
    $flip_opponent.playAnim(2, "BOTH_JUMPFLIPSLASHDOWN1");
}
void sampleEnemyMove() {
    float until = sys.getTime() + 1.5;
    while (sys.getTime() < until) {
        sys.println("REBORN_ORIGIN t=" + sys.getTime() + " pos=" + $patroller.getOrigin());
        sys.waitFrame();
    }
}
void presentWallFlip() {
    $flip_opponent.setLinearVelocity('110 0 180');
    $flip_opponent.playAnim(2, "BOTH_WALL_FLIP_LEFT");
}
void presentBackstab() {
    placeOnFloor($patroller, '970 -1092 0');
    $flip_opponent.setAngles('0 180 0');
    $flip_opponent.playAnim(2, "BOTH_A2_STABBACK1");
}
void grantNarrowLightning() {
    $player1.setKey("force_lightning_level", "2");
    $disruptor_backstop.setHealth(500);
}
void addConeReceiver(string label, vector offset) {
    sys.setSpawnArg("name", label);
    sys.setSpawnArg("spawnclass", "idDamagable");
    sys.setSpawnArg("origin", $player1.getOrigin() + offset);
    sys.setSpawnArg("mins", "-8 -8 -16");
    sys.setSpawnArg("maxs", "8 8 16");
    // The full 430 ms input plus the release tail can hit once per command.
    sys.setSpawnArg("health", "500");
    sys.setSpawnArg("solid", "1");
    sys.spawn("func_static");
}
void setupWideLightning() {
    $player1.setKey("force_lightning_level", "3");
    addConeReceiver("cone_left", '-82 33 36');
    addConeReceiver("cone_right", '-82 -33 36');
    addConeReceiver("cone_rear", '82 0 36');
}
void launchDisruptorTarget() {
    $patroller.setLinearVelocity('0 0 300');
}
void spawnDisruptorBackstop() {
    sys.setSpawnArg("name", "disruptor_backstop");
    sys.setSpawnArg("spawnclass", "idDamagable");
    sys.setSpawnArg("origin", $patroller.getOrigin() + '-54 0 28');
    sys.setSpawnArg("mins", "-8 -64 -128");
    sys.setSpawnArg("maxs", "8 64 128");
    sys.setSpawnArg("health", "100");
    sys.setSpawnArg("solid", "1");
    sys.spawn("func_static");
}
void disablePatrolAcrobatics() {
    $patroller.setKey("no_acrobatics", "1");
}
void reportDisruptorTarget() {
    if ($cone_left != $null_entity) {
        sys.println("CONE_HEALTH " + $cone_left.getHealth() + " " + $cone_right.getHealth() + " " + $cone_rear.getHealth());
    }
    if ($disruptor_backstop != $null_entity) {
        sys.println("DISRUPTOR_BACKSTOP hp=" + $disruptor_backstop.getHealth());
    }
    vector position = $patroller.getOrigin();
    sys.println("DISRUPTOR_HEIGHT " + position_z);
    sys.println("DISRUPTOR_TARGET hp=" + $patroller.getHealth() + " speedUntil=" + $patroller.getKey("force_speed_until"));
}
void prepareLiquidCombat() {
    $patroller.setHealth(2000);
    $patroller.setEnemy($player1);
}
void setupRearOpponent() {
    sys.setSpawnArg("name", "rear_actor");
    sys.setSpawnArg("notarget", "1");
    sys.setSpawnArg("no_enemy_chase", "1");
    sys.setSpawnArg("no_acrobatics", "1");
    sys.setSpawnArg("no_ranged_fire", "1");
    sys.setSpawnArg("origin", "910 -1220 0");
    entity other = sys.spawn("luke");
    other.becomePassive(1);
    other.setHealth(2000);
    $tavion.setKey("no_enemy_chase", "1");
    $tavion.setKey("no_acrobatics", "1");
    $tavion.setKey("locked_enemy", "1");
}
void startRearApproach() {
    placeOnFloor($player1, '570 -1220 0');
    placeOnFloor($tavion, '850 -1220 0');
    placeOnFloor($rear_actor, '910 -1220 0');
    $player1.setViewAngles('0 0 0');
    $tavion.setAngles('0 180 0');
    $tavion.setEnemy($player1);
    $tavion.setKey("enemyCheckDebounceTime", "100000");
}
void launchApproach() {
    placeOnFloor($rear_actor, '910 -1220 0');
    $player1.setLinearVelocity('600 0 160');
    sys.wait(0.12);
    sys.println("REAR_APPROACH rear=" + $rear_actor.getOrigin() + " forward=" + $player1.getOrigin());
}
void shallowRoom() {
    sys.setSpawnArg("name", "shallow_liquid");
    sys.setSpawnArg("origin", "850 -1100 0");
    sys.setSpawnArg("mins", "-500 -500 -40");
    sys.setSpawnArg("maxs", "500 500 -22");
    sys.setSpawnArg("solid", "1");
    entity liquid = sys.spawn("func_static");
    liquid.setContents(''' + str(liquid_contents) + ''');
}
void floodRoom() {
    $shallow_liquid.remove();
    sys.setSpawnArg("name", "test_liquid");
    sys.setSpawnArg("origin", "850 -1100 0");
    sys.setSpawnArg("mins", "-500 -500 -200");
    sys.setSpawnArg("maxs", "500 500 300");
    sys.setSpawnArg("solid", "1");
    entity liquid = sys.spawn("func_static");
    liquid.setContents(''' + str(liquid_contents) + ''');
    sys.println("SUBMERGED_BEGIN");
}
void drainRoom() {
    $test_liquid.remove();
    sys.println("SUBMERGED_END");
}
void inspectRangedFloor() {
    vector p = $patroller.getOrigin();
    float f = sys.trace(p + '0 0 2', p - '0 0 3', $patroller.getMins(), $patroller.getMaxs(), 273, $patroller);
    vector n = sys.getTraceNormal();
    sys.println("RANGED_SUPPORT fraction=" + f + " normalZ=" + n_z + " pos=" + p);
}
void setupPlayerPull() {
    placeOnFloor($player1, '825 -1359 0');
    sys.setSpawnArg("name", "thrower");
    sys.setSpawnArg("angle", "270");
    sys.setSpawnArg("no_enemy_chase", "1");
    sys.setSpawnArg("no_acrobatics", "1");
    sys.setSpawnArg("force_lightning_level", "0");
    sys.setSpawnArg("force_grip_level", "0");
    sys.setSpawnArg("force_saber_throw_level", "0");
    sys.setSpawnArg("force_pull_level", "3");
    sys.setSpawnArg("origin", "860 -1092 -8");
    entity owner = sys.spawn("desann");
    placeOnFloor(owner, '860 -1092 0');
    owner.setEnemy($player1);
}
void faceThrower() {
    $player1.setViewAngles('0 82 0');
    $player1.setKey("force_pull_level", "3");
}
void samplePlayerPull() {
    float deadline = sys.getTime() + 12;
    while (sys.getTime() < deadline) {
        sys.println("PLAYER_SHOVE t=" + sys.getTime() + " p=" + $player1.getOrigin() + " v=" + $player1.getLinearVelocity());
        sys.waitFrame();
    }
}
void setupOutsideLock() {
    placeOnFloor($player1, '752 -1196 0');
    $player1.setKey("force_push_level", "3");
    $player1.setKey("forcePower", "100");
    sys.setSpawnArg("name", "lock_target");
    sys.setSpawnArg("angle", "180");
    sys.setSpawnArg("npc_rank", "civilian");
    sys.setSpawnArg("force_push_level", "1");
    sys.setSpawnArg("origin", "820 -1092 -30");
    entity target = sys.spawn("reborn");
    sys.setSpawnArg("name", "luke");
    sys.setSpawnArg("angle", "0");
    sys.setSpawnArg("npc_rank", "civilian");
    sys.setSpawnArg("origin", "772 -1092 -30");
    entity ally = sys.spawn("luke");
    ally.setEnemy(target);
    target.setEnemy(ally);
}
void lookDownBeforeLock() {
    $player1.setViewAngles('0 0 35');
}
void sampleLockPitch() {
    vector angles = $player1.getViewAngles();
    sys.println("PLAYER_LOCK_PITCH " + angles_x);
}
void placeRecoveryCeiling() {
    sys.setSpawnArg("origin", $player1.getOrigin() + '0 0 48');
    sys.setSpawnArg("name", "recovery_ceiling");
    sys.setSpawnArg("mins", "-64 -64 0");
    sys.setSpawnArg("maxs", "64 64 8");
    sys.setSpawnArg("solid", "1");
    sys.spawn("func_static");
}
void enableRecoveryJump() {
    $player1.setKey("force_jump_level", "2");
}
void setupPlayerGuard() {
    placeOnFloor($player1, '800 -1220 0');
    $player1.setViewAngles('0 90 0');
    $player1.setKey("saber_defense", "''' + ("3" if args.player_guard_follow else "1") + '''");
    $player1.setKey("saber_active", "1");
    sys.setSpawnArg("name", "guard_attacker");
    sys.setSpawnArg("origin", "800 -1162 -10");
    sys.setSpawnArg("angle", "270");
    sys.setSpawnArg("saber_style", "''' + ("1" if args.player_parry_timing or args.player_crossed_guard else "2" if args.player_guard_follow or args.player_guard_disarm == "unguarded-medium" else "3") + '''");
    sys.setSpawnArg("force_saber_throw_level", "0");
    ''' + ('sys.setSpawnArg("map_health", "2000");' if args.player_break_guard or args.player_knockaway else "") + '''
    entity attacker = sys.spawn("reborn");
    placeOnFloor(attacker, '800 -1162 0');
    ''' + (f'attacker.setKey("saber_defense", "{3 if args.player_knockaway else 1}");' + '''
    attacker.setKey("no_enemy_chase", "1");
    attacker.setKey("no_acrobatics", "1");
    $player1.setKey("saber_offense", "3");''' if args.player_break_guard or args.player_knockaway else "") + '''
    ''' + ('attacker.setKey("saber_offense", "1");' if args.player_guard_follow else "") + '''
    attacker.setEnemy($player1);
    ''' + ('''sys.setSpawnArg("name", "second_attacker");
    sys.setSpawnArg("origin", "838 -1182 -10");
    sys.setSpawnArg("angle", "225");
    sys.setSpawnArg("saber_style", "3");
    sys.setSpawnArg("force_saber_throw_level", "0");
    entity second = sys.spawn("reborn");
    placeOnFloor(second, '838 -1182 0');
    second.setEnemy($player1);''' if args.player_crossed_guard else "") + '''
    sys.println("GUARD_SETUP hp=" + $player1.getHealth() + " defense=" + $player1.getIntKey("saber_defense"));
}
void faceAwayForThrow() {
    placeOnFloor($player1, '820 -1092 0');
    $player1.setViewAngles('0 90 0');
    $player1.setKey("saber_active", "1");
    $player1.setKey("saber_throw", "2");
    $player1.setKey("forcePower", "100");
}
void setupPlayerLock() {
    placeOnFloor($player1, '820 -1092 0');
    $player1.setViewAngles('0 0 0');
    $player1.setKey("saber_active", "1");
    $player1.setKey("force_push_level", "2");
    $player1.setKey("force_pull_level", "3");
    $player1.setKey("forcePower", "100");
    sys.setSpawnArg("name", "lock_target");
    sys.setSpawnArg("angle", "180");
    sys.setSpawnArg("origin", "868 -1092 -10");
    sys.setSpawnArg("npc_rank", "civilian");
    sys.setSpawnArg("force_push_level", "0");
    entity target = sys.spawn("reborn");
    placeOnFloor(target, '868 -1092 0');
    target.setEnemy($player1);
}
void armLockTarget() {
    $lock_target.setKey("saber_active", "1");
    $lock_target.setAngles('0 180 0');
}
void advanceDisarmRandom1() { sys.random(1); }
void lockPlayerWeapons() { $player1.setKey("lock_player_weapons", "1"); }
void setHiltOwnerGravity() {
    sys.setSpawnArg("spawnclass", "rvGravityArea_Static");
    sys.setSpawnArg("gravity", "0 0 -400");
    sys.setSpawnArg("origin", $player1.getOrigin() + '0 0 32');
    sys.spawn("info_player_start");
}
void sampleHiltOwnerVelocity() {
    float i;
    $player1.setOrigin($player1.getOrigin() + '0 0 32');
    $player1.setLinearVelocity('0 0 0');
    for (i = 0; i < 12; i++) {
        sys.println("HILT_OWNER_SAMPLE t=" + sys.getTime() + " v=" + $player1.getLinearVelocity());
        sys.waitFrame();
    }
}
void separateDroppedHilt() {
    while (!$player1.getIntKey("saber_inflight")) { sys.waitFrame(); }
    vector dropSite = $player1.getOrigin();
    $player1.setOrigin(dropSite + '0 -128 0');
    $lock_target.remove();
    sys.setSpawnArg("name", "hilt_pull_barrier");
    sys.setSpawnArg("origin", dropSite + '0 -64 32');
    sys.setSpawnArg("mins", "-48 -4 -64");
    sys.setSpawnArg("maxs", "48 4 128");
    sys.setSpawnArg("solid", "1");
    entity barrier = sys.spawn("func_static");
    barrier.setContents(1);
}
void preparePlayerDisarm() {
    // The controlled lock starts after ignition. The Reborn can backstep during warmup.
    placeOnFloor($lock_target, '868 -1092 0');
    $player1.setViewAngles('0 0 0');
    $lock_target.setAngles('0 180 0');
    $player1.setHealth(''' + ("10" if args.player_lock_disarm == "hand" else "20") + ''');
    $lock_target.setKey("saber_offense", "3");
}
void reportDisarmOptics() {
    sys.println("DISARM_OPTICS goggles=" + $player1.getIntKey("goggles_active") +
        " flight=" + $player1.getIntKey("saber_inflight") + " active=" + $player1.getIntKey("saber_active") +
        " force=" + $player1.getIntKey("forcePower"));
}
''' + "".join(f'void setDisarmReserve{n}() {{ $player1.setKey("saber_throw", "3"); $player1.setKey("forcePower", "{n}"); $player1.setKey("force_regen_at", "999999"); }}\n' for n in (19, 20)) + '''
void reportDisarmReserve() {
    sys.println("HILT_RESERVE rank=" + $player1.getIntKey("saber_throw") + " energy=" + $player1.getIntKey("forcePower"));
    sys.println("HILT_STATS forceUses=" + $player1.getIntKey("forceUsed_saber_throw") + " throws=" + $player1.getIntKey("saberThrownCnt"));
}
void enableLockPush() {
    $player1.setKey("force_push_level", "3");
    ''' + ( '$lock_target.setKey("force_push_level", "3");' if args.player_lock_throw == "strong-guard" else "") + '''
    ''' + ( '$player1.setKey("forcePower", "0"); $player1.setKey("force_regen_at", "99999");' if args.player_lock_throw == "depleted" else "") + '''
}
void prepareLockPressure() {
    $player1.setKey("saber_offense", "2");
    $lock_target.setKey("saber_offense", "0");
}
void prepareSelfPowers() {
    $player1.setHealth(75);
    $player1.setKey("force_speed_level", "2");
    $player1.setKey("force_heal_level", "2");
}
void reportLockEnergy() {
    sys.println("LOCK_ENERGY value=" + $player1.getFloatKey("forcePower") + " ready=" + $player1.getFloatKey("force_throw_ready") + " weapon=" + $player1.getFloatKey("force_weapon_until"));
}
void setupMindTarget() {
    $tavion.remove();
    placeOnFloor($player1, '940 -1092 0');
    $player1.setViewAngles('12 180 0');
    sys.setSpawnArg("name", "mind_target");
    sys.setSpawnArg("origin", "820 -1092 4");
    entity duelist = sys.spawn("''' + (args.mind_resist or 'tavion') + '''");
    placeOnFloor(duelist, '820 -1092 0');
}
void prepareThrowTarget() {
    placeOnFloor($mind_target, '820 -1092 0');
    $mind_target.becomePassive(1);
    $mind_target.setAngles('0 180 0');
    $mind_target.setLinearVelocity('0 0 0');
    $player1.setKey("force_push_level", "1");
    $player1.setKey("force_pull_level", "3");
    $player1.setKey("forcePower", "100");
}
void prepareProtectedThrow() {
    prepareThrowTarget();
    $mind_target.jkxSetActor("SET_NO_FORCE", 1);
    $player1.setViewAngles('0 0 0');
}
void reportProtectedThrow() {
    sys.println("SCRIPT_THROW movement=" + $mind_target.getFloatKey("dodgeMoveUntil") + " hand=" + $mind_target.getFloatKey("forcePushUntil") + " velocity=" + $mind_target.getLinearVelocity());
    $mind_target.jkxSetActor("SET_NO_FORCE", 0);
}
void prepareFacingThrowTarget() {
    prepareThrowTarget();
    $mind_target.setAngles('0 0 0');
}
void prepareMindCast() {
    $player1.setKey("force_mindtrick_level", "3");
    $player1.setKey("forcePower", "100");
    // Measure the cast debit without a regeneration tick during the observation window.
    $player1.setKey("force_regen_at", "999999");
    $mind_target.setKey("voice_next", "0");
}
void protectMindTarget() {
    $mind_target.jkxSetActor("SET_NO_MINDTRICK", 1);
}
void releaseMindTarget() {
    $mind_target.jkxSetActor("SET_NO_MINDTRICK", 0);
    sys.println("MIND_RELEASE");
}
void reportMindCast() {
    sys.println("MIND_RESULT energy=" + $player1.getFloatKey("forcePower") + " owner=" + $mind_target.getFloatKey("mind_trick_owner") + " until=" + $mind_target.getFloatKey("mind_trick_until") + " pose=" + $player1.getKey("force_pose"));
}
void startRangedCombat() {
    $patroller.setEnemy($player1);
    $patroller.setKey("roamTime", "0");
}
void spawnRangedOpponent() {
    $player1.setOrigin('600 -1220 -31');
    sys.setSpawnArg("name", "rifleman");
    sys.setSpawnArg("origin", "785 -1220 -31");
    sys.setSpawnArg("action_rangedAttack", "0");
    sys.setSpawnArg("health", "100000");
    sys.setSpawnArg("team", "0");
    sys.setSpawnArg("force_fire", "1");
    sys.setSpawnArg("view_aim_point", "1100 -1150 10");
    entity actor = sys.spawn("stormtrooper");
    placeOnFloor(actor, '930 -1092 0');
    actor.activate($player1);
}
void sampleRangedOpponent() {
    $patroller.setEnemy($rifleman);
    $patroller.setKey("roamTime", "0");
}
void fireRangedOpponent() {
    $rifleman.attack("e11", "rhand");
    sampleRangedOpponent();
}
void moveBeyondWatchRange() {
    $player1.setOrigin('305 -1220 -31');
    $patroller.setKey("no_combat_talk", "1");
    sys.println("PATROL_DETECTION_SHADER " + $patroller.getKey("snd_battle"));
}
void setupPatrolAlly() {
    sys.setSpawnArg("name", "patrol_ally");
    sys.setSpawnArg("origin", "550 -1220 -31");
    sys.setSpawnArg("cinematic", "1");
    sys.spawn("luke");
}
void approachAlly() {
    $patrol_ally.setOrigin('645 -1220 -31');
}
void retargetPatrol() {
    $patrol_ally.setOrigin('550 -1220 -31');
    $player1.setOrigin('690 -1220 -31');
}
void reportTargets() {
    float playerEnemy = ($patroller.getEnemy() == $player1);
    float allyEnemy = ($patroller.getEnemy() == $patrol_ally);
    sys.println("JEDI_TARGET_DEADLINE " + $patroller.getKey("enemyCheckDebounceTime"));
    sys.println("JEDI_TARGETS player=" + playerEnemy + " ally=" + allyEnemy + " self=" + $patroller.getOrigin() + " playerpos=" + $player1.getOrigin() + " allypos=" + $patrol_ally.getOrigin());
}
void observeRecheck() {
    while ($patroller.getEnemy() != $player1) {
        sys.waitFrame();
    }
    reportTargets();
}
void spawnAmbush() {
    sys.setSpawnArg("name", "test_ambush");
    sys.setSpawnArg("origin", "800 -1220 96");
    sys.setSpawnArg("spawnflags", "16");
    sys.spawn("reborn");
}
void setupDangerAmbush() {
    $tavion.remove();
    $player1.setOrigin('610 -1220 -31');
    $player1.setViewAngles('0 0 0');
    $player1.setKey("saber_throw", "3");
    sys.setSpawnArg("name", "test_ambush");
    sys.setSpawnArg("origin", "1000 -1140 0");
    sys.setSpawnArg("angle", "270");
    sys.setSpawnArg("leader", "");
    sys.setSpawnArg("spawnflags", "16");
    sys.spawn("luke");
}
void reportDangerAmbush() {
    sys.println("AMBUSH_DANGER waiting=" + $test_ambush.getKey("ambushMoveType") + " player=" + ($test_ambush.getEnemy() == $player1) + " delay=" + $test_ambush.getKey("attackDelay") + " hp=" + $test_ambush.getHealth());
}
void moveUnderAmbush() {
    $player1.setOrigin('830 -1220 -31');
}
void hurtAmbusher() {
    ''' + ('$test_ambush.setKey("ignore_pain", "1");' if args.ignore_pain else '') + '''
    sys.radiusDamage($test_ambush.getOrigin() + '0 0 20', $player1, $player1, $player1, "damage_saber_1", 0.5);
}
void assignAmbushEnemy() {
    sys.setSpawnArg("name", "assigned_ally");
    sys.setSpawnArg("origin", "550 -1220 -31");
    sys.setSpawnArg("cinematic", "1");
    entity ally = sys.spawn("luke");
    // Suppress the team's acquisition call to isolate the ambusher's personal drop call.
    $world.setKey("voice_team" + $test_ambush.getKey("team") + "_next", "100000");
    $test_ambush.setEnemy(ally);
    sys.println("AMBUSH_ANGER_SHADER " + $test_ambush.getKey("snd_anger"));
    sys.println("AMBUSH_ASSIGNED " + ($test_ambush.getEnemy() == ally));
}
void reportAmbush() {
    sys.println("DUELIST_AMBUSH " + $test_ambush.getOrigin() + " waiting=" + $test_ambush.getKey("ambushMoveType") + " delay=" + $test_ambush.getKey("attackDelay") + " slow=" + $test_ambush.getKey("slowMoFall") + " health=" + $test_ambush.getHealth());
}
void spawnDuelists() {
    sys.setSpawnArg("name", "test_luke");
    sys.setSpawnArg("origin", "800 -1220 -31.75");
    entity test_luke = sys.spawn("luke");
    placeOnFloor(test_luke, test_luke.getOrigin());
    sys.setSpawnArg("name", "test_override");
    sys.setSpawnArg("map_health", "71");
    sys.setSpawnArg("origin", "900 -1220 -31.75");
    entity test_override = sys.spawn("tavion");
    placeOnFloor(test_override, test_override.getOrigin());
    sys.setSpawnArg("name", "test_desann");
    sys.setSpawnArg("origin", "900 -1340 -31.75");
    entity test_desann = sys.spawn("desann");
    placeOnFloor(test_desann, test_desann.getOrigin());
    sys.setSpawnArg("name", "test_reborn");
    sys.setSpawnArg("origin", "800 -1340 -31.75");
    entity test_reborn = sys.spawn("reborn");
    placeOnFloor(test_reborn, test_reborn.getOrigin());
}
void reportHealth() {
    sys.println("DUELIST_HEALTH " + $tavion.getHealth() + " " + $test_luke.getHealth() + " " + $test_override.getHealth() + " " + $test_desann.getHealth() + " " + $test_reborn.getHealth());
}
void spawnShadows() {
    $tavion.remove();
    sys.setSpawnArg("name", "shadow_one");
    sys.setSpawnArg("origin", "800 -1220 -31");
    sys.spawn("shadowtrooper");
    sys.setSpawnArg("name", "shadow_two");
    sys.setSpawnArg("origin", "900 -1220 -31");
    sys.spawn("shadowtrooper2");
}
void reportShadow(entity actor) {
    sys.println("JEDI_SHADOW " + actor.getKey("npc_rank") + " " + actor.getHealth() + " " + actor.getKey("saberAnimLevel") + " " + actor.getKey("force_lightning_level") + " " + actor.getKey("voice_profile") + " " + actor.getKey("snd_profile_death"));
}
void reportShadows() {
    reportShadow($shadow_one);
    reportShadow($shadow_two);
}
void setupPlayerRelay() {
    $tavion.remove();
    $player1.setOrigin('930 -1220 -31');
    sys.setSpawnArg("name", "rear_target");
    sys.setSpawnArg("origin", "580 -1220 -31");
    sys.setSpawnArg("cinematic", "1");
    sys.spawn("tavion");
    sys.setSpawnArg("name", "escort");
    sys.setSpawnArg("origin", "820 -1220 -31");
    sys.setSpawnArg("angle", "0");
    sys.spawn("luke");
}
void setupShooter() {
    sys.setSpawnArg("name", "shooter");
    sys.setSpawnArg("origin", "570 -1300 -31");
    sys.setSpawnArg("cinematic", "1");
    sys.spawn("stormtrooper");
}
void hitJedi() {
    sys.radiusDamage($rear_target.getOrigin() + '0 0 20', $player1, $player1, $player1, "damage_saber_1", 0.15);
}
void setupAlliedHit() {
    $tavion.remove();
    placeOnFloor($player1, '940 -1092 0');
    $player1.setViewAngles('0 180 0');
    sys.setSpawnArg("name", "escort");
    sys.setSpawnArg("origin", "820 -1092 0");
    sys.setSpawnArg("angle", "180");
    entity ally = sys.spawn("luke");
    placeOnFloor(ally, '820 -1092 0');
}
void splashAlly() {
    sys.radiusDamage($escort.getOrigin() + '0 0 20', $player1, $player1, $player1, "damage_e11_player", 1);
}
void prepareTurn() {
    $escort.setHealth(2000);
    $player1.setArmor(0);
}
void guiltChild() {
    sys.println("GUILT_TASK child started");
    sys.wait(6);
    sys.println("GUILT_TASK child resumed");
}
void guiltRunner(entity owner) {
    sys.println("GUILT_TASK runner started");
    thread guiltChild();
    sys.wait(6);
    sys.println("GUILT_TASK runner resumed");
}
void prepareGuilt() {
    $escort.setUndying(1);
    sys.setSpawnArg("function", "guiltRunner");
    sys.setSpawnArg("count", "-1");
    sys.setSpawnArg("name", "guilt_runner");
    entity runner = sys.spawn("script_runner");
    sys.trigger(runner);
}
void probeCampaignExit() {
    if ($player1.getHealth() <= 0) {
        sys.trigger($guilt_runner);
    }
    // An absent destination reaches validation only when travel is permitted.
    sys.println("GUILT_EXIT hp=" + $player1.getHealth());
    sys.setSpawnArg("nextMap", "jk2/guilt_fixture_absent");
    entity exitTarget = sys.spawn("post_exit");
    sys.trigger(exitTarget);
    sys.println("GUILT_EXIT_DONE");
    exitTarget.remove();
}
void reportTurn() {
    sys.println("ALLY_TURN enemy=" + ($escort.getEnemy() == $player1) + " locked=" + $escort.getFloatKey("locked_enemy") + " playerHealth=" + $player1.getHealth());
    sys.println("GUILT_STATE hp=" + $player1.getHealth() + " allyHealth=" + $escort.getHealth() + " blade=" + $player1.getFloatKey("saber_rendered"));
}
void reportAlliedHit() {
    sys.println("ALLY_HIT hp=" + $escort.getHealth() + " enemy=" + ($escort.getEnemy() == $player1) + " count=" + $escort.getFloatKey("ffireCount"));
}
void delayedBolt() {
    sys.radiusDamage($shooter.getOrigin() + '0 0 20', $player1, $player1, $player1, "damage_e11_player", 0.25);
}
void hitShooter() {
    sys.radiusDamage($shooter.getOrigin() + '0 0 20', $player1, $player1, $player1, "damage_saber_2", 0.15);
}
void reportOutgoing() {
    sys.println("OUTGOING weapon=" + $player1.getCurrentWeapon() + " jedi=" + $rear_target.getHealth() + " shooter=" + $shooter.getHealth() + " opponent=" + $player1.getKey("opponentSpawnId"));
}
void fullShield() {
    $player1.setArmor(100);
}
void setupIdleContact() {
    $tavion.remove();
    $player1.setOrigin('800 -1220 -31.75');
    $player1.setViewAngles('0 90 0');
    sys.setSpawnArg("name", "idle_receiver");
    sys.setSpawnArg("origin", "900 -1220 -31");
    sys.setSpawnArg("health", "180");
    sys.setSpawnArg("cinematic", "1");
    sys.spawn("stormtrooper");
}
void placeIdleReceiver() {
    vector base = $player1.getVectorKey("saber_base");
    vector tip = $player1.getVectorKey("saber_tip");
    vector chest = $idle_receiver.getJointPos($idle_receiver.getJointHandle("thoracic"));
    $idle_receiver.setOrigin($idle_receiver.getOrigin() + base + (tip-base)*0.75 - chest);
    $idle_receiver.setHealth(180);
    sys.println("IDLE_CONTACT_BEGIN length=" + sys.vecLength(tip-base));
}
void swapIdleReceiver() {
    $idle_receiver.remove();
    sys.waitFrame();
    sys.setSpawnArg("name", "idle_receiver");
    sys.setSpawnArg("origin", "900 -1220 -31");
    sys.setSpawnArg("cinematic", "1");
    sys.spawn("reborn");
}
void reportIdleReceiver() {
    sys.println("IDLE_CONTACT_END hp=" + $idle_receiver.getHealth());
}
void probeSaberImpact(string damageDef, float armor) {
    $player1.setHealth(100);
    $player1.setArmor(armor);
    sys.radiusDamage($player1.getOrigin() + '0 0 20', $rear_target, $rear_target, $rear_target, damageDef, 0.5);
    sys.println("SABER_ARMOR def=" + damageDef + " initial=" + armor + " hp=" + $player1.getHealth() + " shield=" + $player1.jkxGetArmor());
}
void probeSaberShield() {
    probeSaberImpact("damage_saber_1", 0);
    probeSaberImpact("damage_saber_1", 50);
    probeSaberImpact("damage_saber_1", 100);
    probeSaberImpact("damage_saber_2", 0);
    probeSaberImpact("damage_saber_2", 50);
    probeSaberImpact("damage_saber_2", 100);
    probeSaberImpact("damage_saber_3", 0);
    probeSaberImpact("damage_saber_3", 50);
    probeSaberImpact("damage_saber_3", 100);
    $player1.setArmor(0);
    $player1.setHealth(3);
    sys.radiusDamage($player1.getOrigin() + '0 0 20', $rear_target, $rear_target, $rear_target, "damage_saber_contact", 0.5);
    sys.println("MILD_PLAYER hp=" + $player1.getHealth());
    $rear_target.setHealth(3);
    sys.radiusDamage($rear_target.getOrigin() + '0 0 20', $player1, $player1, $player1, "damage_saber_contact", 0.5);
    sys.println("MILD_JEDI hp=" + $rear_target.getHealth());
}
void halfShield() {
    $player1.setArmor(50);
}
void hitShield() {
    sys.radiusDamage($player1.getOrigin() + '0 0 20', $rear_target, $rear_target, $rear_target, "damage_e11_player", 0.5);
}
void reportShieldTarget() {
    sys.println("SHIELD_TARGET hp=" + $player1.getHealth() + " shield=" + $player1.jkxGetArmor() + " opponent=" + $player1.getKey("opponentSpawnId") + " escort=" + ($escort.getEnemy() == $rear_target));
}
void shotFromTrooper() {
    sys.radiusDamage($player1.getOrigin() + '0 0 20', $shooter, $shooter, $shooter, "damage_saber_1", 0.15);
}
void shotFromJedi() {
    sys.radiusDamage($player1.getOrigin() + '0 0 20', $rear_target, $rear_target, $rear_target, "damage_saber_1", 0.15);
}
void reportPriority() {
    sys.println("PLAYER_PRIORITY hp=" + $player1.getHealth() + " opponent=" + $player1.getKey("opponentSpawnId"));
}
void exchangeDamage() {
    entity source = ''' + ('$rear_target' if args.follow_player_hurt else '$player1') + ''';
    entity target = ''' + ('$player1' if args.follow_player_hurt else '$rear_target') + ''';
    sys.radiusDamage(target.getOrigin() + '0 0 20', source, source, source, "damage_saber_1", 0.25);
}
void reportPlayerRelay() {
    sys.println("PLAYER_RELAY playerHP=" + $player1.getHealth() + " targetHP=" + $rear_target.getHealth() + " empty=" + ($escort.getEnemy() == $null_entity) + " assigned=" + ($escort.getEnemy() == $rear_target));
}
void setupEnemyRelay() {
    $tavion.remove();
    sys.setSpawnArg("name", "rear_target");
    sys.setSpawnArg("origin", "580 -1220 -31");
    sys.setSpawnArg("cinematic", "1");
    sys.spawn("tavion");
    sys.setSpawnArg("name", "guide");
    sys.setSpawnArg("origin", "900 -1220 -31");
    sys.setSpawnArg("cinematic", "1");
    sys.spawn("luke");
    sys.setSpawnArg("name", "escort");
    sys.setSpawnArg("origin", "820 -1220 -31");
    sys.setSpawnArg("angle", "0");
    sys.setSpawnArg("leader", "guide");
    sys.spawn("luke");
}
void setupAlertFollower() {
    $tavion.remove();
    $player1.setOrigin('695 -1220 -31');
    $player1.setViewAngles('0 180 0');
    sys.setSpawnArg("name", "alert_guide");
    sys.setSpawnArg("cinematic", "1");
    sys.setSpawnArg("origin", "930 -1220 -31");
    sys.spawn("reborn");
    sys.setSpawnArg("name", "listener");
    sys.setSpawnArg("leader", "alert_guide");
    sys.setSpawnArg("origin", "820 -1220 -31");
    sys.setSpawnArg("angle", "0");
    sys.setSpawnArg("visRange", "1");
    sys.setSpawnArg("vis_range", "1");
    sys.setSpawnArg("ignore_alerts", "1");
    sys.spawn("reborn");
}
void setupBoltFollower() {
    $tavion.remove();
    $player1.setOrigin(''' + ("'685 -1220 -31'" if charge == "tripmine" else "'610 -1220 -31'" if charge else "'580 -1220 -31'") + ''');
    $player1.setViewAngles('0 0 0');
    sys.setSpawnArg("name", "alert_guide");
    sys.setSpawnArg("cinematic", "1");
    sys.setSpawnArg("origin", "820 ''' + ("-1180" if charge else "-1100") + ''' -31");
    sys.spawn("''' + ("luke" if args.follow_npc_bolt else "reborn") + '''");
    sys.setSpawnArg("name", "listener");
    sys.setSpawnArg("leader", "alert_guide");
    sys.setSpawnArg("origin", "820 -1140 -31");
    sys.setSpawnArg("angle", "270");
    sys.setSpawnArg("earRange", "''' + ("180" if args.follow_impact or sense == "sound" else "1") + '''");
    sys.setSpawnArg("visRange", "''' + ("1" if args.follow_impact or sense == "sound" else "125" if charge else "160") + '''");
    sys.spawn("''' + ("luke" if args.follow_npc_bolt else "reborn") + '''");
    ''' + ('''$player1.setOrigin('600 -1390 -31');
    sys.setSpawnArg("name", "shooter");
    sys.setSpawnArg("origin", "580 -1220 -31");
    sys.setSpawnArg("angle", "0");
    sys.setSpawnArg("cinematic", "1");
    sys.setSpawnArg("action_rangedAttack", "0");
    sys.setSpawnArg("force_fire", "1");
    sys.setSpawnArg("view_aim_point", "1200 -1220 10");
    sys.spawn("stormtrooper");''' if args.follow_npc_bolt else '') + '''
}
void fireTrooperBolt() {
    $shooter.attack("e11", "rhand");
}
void enableFollowerAlerts() {
    $listener.setKey("ignore_alerts", "0");
}
void reportAlertFollower() {
    sys.println("FOLLOW_ALERT acquired=" + ($listener.getEnemy() == ''' + ("$shooter" if args.follow_npc_bolt else "$player1") + ''') + " id=" + $listener.getKey("lastAlertID") + " delay=" + $listener.getKey("attackDelay"));
}
void assignFriendly() {
    $guide.setEnemy($escort);
    sys.println("FOLLOW_FRIENDLY_ASSIGNED " + ($guide.getEnemy() == $escort));
}
void assignHostile() {
    ''' + ('''sys.setSpawnArg("name", "visible_opponent");
    sys.setSpawnArg("origin", "995 -1220 -31");
    sys.setSpawnArg("cinematic", "1");
    sys.spawn("reborn");''' if args.follow_sight else '') + '''
    $guide.setEnemy($rear_target);
}
void reportRelay() {
    sys.println("FOLLOW_RELAY guideSelf=" + ($guide.getEnemy() == $escort) + " guideHostile=" + ($guide.getEnemy() == $rear_target) + " escortEmpty=" + ($escort.getEnemy() == $null_entity) + " escortHostile=" + ($escort.getEnemy() == $rear_target));
}
void setupLeaderDefaults() {
    sys.setSpawnArg("name", "ally");
    sys.setSpawnArg("origin", "712 -1072 -111");
    sys.spawn("luke");
    sys.setSpawnArg("name", "scene_ally");
    sys.setSpawnArg("spawnflags", "32");
    sys.setSpawnArg("origin", "720 -1190 -31");
    sys.spawn("luke");
    sys.setSpawnArg("name", "escort");
    sys.setSpawnArg("leader", "scene_ally");
    sys.setSpawnArg("origin", "820 -1190 -31");
    sys.spawn("luke");
}
void reportLeaderDefaults() {
    sys.println("FOLLOW_DEFAULTS player=" + ($ally.getLeader() == $player1) + " cinematic=" + ($scene_ally.getLeader() == $null_entity) + " escort=" + ($escort.getLeader() == $scene_ally) + " hostile=" + ($tavion.getLeader() == $null_entity));
}
void setupFollower() {
    vector stand = ''' + ("'712 -1072 -111'" if args.follow_down_obstacle else "'668 -1160 -31'" if args.follow_rim else "'648 -1180 -31'") + ''';
    $tavion.remove();
    $player1.setOrigin(stand);
    sys.setSpawnArg("leader", "");
    sys.setSpawnArg("name", "follower");
    sys.setSpawnArg("origin", "''' + ("648 -1180 -31" if args.follow_down_obstacle else "712 -1072 -111") + '''");
    sys.setSpawnArg("angle", "0");
    sys.setSpawnArg("no_acrobatics", "''' + ('1' if args.follow_no_acrobatics else '0') + '''");
    sys.spawn("luke");
}
void startFollowing() {
    $follower.setLeader($player1);
    float turnGuide = ''' + ('1' if args.follow_turn else '0') + ''';
    float until = sys.getTime() + 3;
    while (sys.getTime() < until) {
        if ($follower.getKey("duelJumping") == "1") {
            if (turnGuide) {
                $player1.setOrigin('600 -1152 -31');
                sys.println("FOLLOW_GUIDE_MOVED");
                turnGuide = 0;
            }
            vector flightOrigin = $follower.getOrigin();
            vector velocity = $follower.getLinearVelocity();
            float hit = sys.trace(flightOrigin, flightOrigin + velocity * sys.getFrameTime(), $follower.getMins(), $follower.getMaxs(), 273, $follower);
            if (hit < 1) {
                sys.println("FOLLOW_CONTACT t=" + sys.getTime() + " p=" + flightOrigin + " v=" + velocity + " leader=" + (sys.getTraceEntity() == $player1) + " normal=" + sys.getTraceNormal());
            }
        }
        sys.waitFrame();
    }
}
void reportFollower() {
    sys.println("FOLLOW_SAMPLE actor=" + $follower.getOrigin() + " leader=" + $player1.getOrigin() + " enemy=" + ($follower.getEnemy() != $null_entity));
}
void setupVictory() {
    $tavion.remove();
    sys.setSpawnArg("name", "victor");
    sys.setSpawnArg("origin", "895 -1220 -31");
    sys.spawn("''' + ('luke' if args.gloat_ally else 'tavion') + '''");
    sys.setSpawnArg("name", "victim");
    sys.setSpawnArg("origin", "645 -1220 -31");
    sys.setSpawnArg("cinematic", "1");
    sys.spawn("''' + ('tavion' if args.gloat_ally else 'luke') + '''");
    $victor.setEnemy($victim);
}
void prepareVictorySave() {
    $victor.setKey("aggression", "4");
    $victor.setKey("roamTime", (sys.getTime() * 1000) + 500);
}
void markAfterSave() {
    $victor.setKey("fixtureMarker", "after");
    sys.println("VICTORY_MARK " + $victor.getKey("fixtureMarker"));
}
void reportSaveMarker() {
    sys.println("VICTORY_RESTORED " + ($victor.getKey("fixtureMarker") == ""));
}
void finishVictim() {
    sys.println("VICTORY_ENEMY " + ($victor.getEnemy() == $victim) + " blade=" + $victor.getKey("saber_active"));
    sys.radiusDamage($victim.getOrigin() + '0 0 20', $victor, ''' + ('$world' if args.gloat_third_party else '$victor') + ''', $victor, "damage_saber_1", 100);
}
void enterVictoryView() {
    sys.setSpawnArg("name", "survivor");
    sys.setSpawnArg("origin", "680 -1225 -31");
    sys.setSpawnArg("cinematic", "1");
    sys.spawn("luke");
}
void reportNewEnemy() {
    sys.println("VICTORY_RETARGET " + ($victor.getEnemy() == $survivor));
}
void reportVictory() {
    sys.println("VICTORY_RESULT hp=" + $victim.getHealth() + " target=" + $victor.getKey("gloatEnemy") + " blade=" + $victor.getKey("saber_active") + " until=" + $victor.getKey("gloatTime"));
}
void interruptVictory() {
    $victor.scriptedAnim("BOTH_STAND1", 0, 1, 0);
    sys.println("VICTORY_SCRIPT start");
}
void reportVictoryScript() {
    sys.println("VICTORY_SCRIPT busy=" + !$victor.scriptedDone());
}
void reportCloak() {
    sys.println("SHADOW_STATE " + $shadow_one.getKey("cloaked") + " " + $shadow_one.getHealth() + " " + $shadow_one.getKey("uncloaking"));
}
void observePlayerDeath() {
    while ($player1.getHealth() > 0) {
        sys.waitFrame();
    }
    // Keep the normal SP death from unloading the map during the survivor's gloat.
    sys.setcvar("g_testDeath", "1");
    sys.println("VICTORY_OBSERVATION player dead at " + sys.getTime());
}
void gripShadow() {
    $shadow_one.setKey("force_grip_until", (sys.getTime() * 1000) + 700);
}
void hurtShadow() {
    sys.radiusDamage($shadow_one.getOrigin() + '0 0 20', $world, $world, $world, "damage_saber_1", 0.5);
}
void crystalControl() {
    $player1.setKey("forcePower", "200");
    $player1.setKey("force_regen_at", "9999999");
    sys.setSpawnArg("origin", "720 -1220 -31");
    entity control = sys.spawn("reborn");
    control.kill();
}
void dropCrystals() {
    placeOnFloor($shadow_one, '600 -1220 0');
    placeOnFloor($shadow_two, '600 -1100 0');
    $shadow_one.kill();
    $shadow_two.kill();
}
void reportCrystals() {
    float count = 0;
    float i;
    for (i = 0; i < 4096; i++) {
        entity gem = sys.getEntity("*" + i);
        if (gem != $null_entity && gem.getKey("classname") == "ammo_force" && !gem.isHidden()) {
            count++;
        }
    }
    sys.println("FORCE_CRYSTALS " + count + " " + $player1.getIntKey("forcePower"));
}
void touchCrystal() {
    float i;
    for (i = 0; i < 4096; i++) {
        entity gem = sys.getEntity("*" + i);
        if (gem != $null_entity && gem.getKey("classname") == "ammo_force" && !gem.isHidden()) {
            $player1.setOrigin(gem.getOrigin());
            return;
        }
    }
}
void spendForce() {
    $player1.setKey("forcePower", "45");
}
void killShadow() {
    $shadow_one.kill();
}
''')
    try:
        fixed_tic = args.player_knockaway or args.player_break_guard or args.player_crossed_guard or args.player_parry_timing or args.player_guard_follow or args.player_parry_fall or args.player_guard_disarm or args.cloak or args.cloak_save or args.gloat_player or args.player_lock_throw or args.player_lock_pressure or args.player_lock_disarm or args.outside_lock_push
        with (schedule_loose_hilt(game, label) if args.player_lock_disarm == "disarm" else
              schedule_reserve_checkpoint(game, label) if compare_reserves else nullcontext()):
            log = native_run(root / ".install/jkx.exe", root / ".install", args.q4.resolve(),
                             profile, root / ".tmp/jkx/runtime-cache", label,
                             (["+set", "com_fixedTic", "1"] if fixed_tic else []) +
                             ["+set", "com_skipLoadingContinue", "1", "+set", "com_loadingContinueAutoAdvance", "1",
                              "+set", "r_mode", "-1", "+set", "r_windowWidth", "1920", "+set", "r_windowHeight", "1080",
                              "+set", "d_ai", "2", "+set", "d_animation", "3", "+set", "d_weapon", "3",
                              "+exec", f"configs/{label}.cfg"], 180, visible=True)
    finally:
        script.unlink()
    failed_placement = re.search(r"^PLACEMENT_FAILED .+$", log, re.M)
    if failed_placement:
        raise RuntimeError(failed_placement[0])
    if args.player_parry_fall:
        assert "TEST_SABER_PARRY_FALL started=1" in log
        before, after = log.split("RELOAD_PLAYER_FALL ", 1)
        def transitions(trace):
            poses = re.findall(r"^SABER_POSE t=(\d+) actor=player1 .*?torso=(BOTH_(?:KNOCKDOWN1|GETUP1)) frame=(\d+) start=(-?\d+) .*?legs=\2 ", trace, re.M)
            falls = [(int(frame), int(start)) for _, clip, frame, start in poses if clip == "BOTH_KNOCKDOWN1"]
            rises = [(int(frame), int(start)) for _, clip, frame, start in poses if clip == "BOTH_GETUP1"]
            assert falls and rises and rises[-1][0] > rises[0][0], "Expected advancing full-body fall and get-up"
            return falls, rises
        after, extra = after.split("CROUCHED_PLAYER_FALL ", 1)
        crouched, jumped = extra.split("JUMP_PLAYER_FALL ", 1)
        jumped, clearance = jumped.split("CLEARANCE_LOW ", 1)
        for trace, fall, recovery in ((crouched, "BOTH_KNOCKDOWN4", "BOTH_GETUP_CROUCH_B1"),
                                      (jumped, "BOTH_KNOCKDOWN1", r"BOTH_FORCE_GETUP_B[1-6]")):
            assert "TEST_SABER_PARRY_FALL started=1" in trace
            for pose in (fall, recovery):
                assert re.search(rf"^SABER_POSE .*?actor=player1 .*?torso=({pose}) frame=[1-9]\d* .*?legs=\1 ", trace, re.M), pose
        low, opened = clearance.split("CLEARANCE_OPEN ", 1)
        assert re.search(r"testMission: name=recovery_ceiling .*contents=[1-9]", low)
        for trace, expected in ((low, "BOTH_GETUP_CROUCH_B1"), (opened, "BOTH_GETUP4")):
            assert "TEST_SABER_PARRY_FALL started=1" in trace
            for clip in ("BOTH_KNOCKDOWN4", expected):
                assert re.search(rf"^SABER_POSE .*actor=player1 .*torso={clip} frame=[1-9]\d* .*legs={clip} ", trace, re.M), clip
        print("Crouch released during both falls: the low ceiling selected crouched recovery, open space selected standing recovery")
        falls, rises = transitions(before)
        restored, recovered = transitions(after)
        assert falls[0][1] == restored[0][1] and falls[0][0] < restored[0][0]
        assert rises[0][1] == recovered[0][1], "Reload changed the get-up start"
        assert re.search(r"^SABER_POSE .*actor=player1 .*?torso=BOTH_A[123]_", after, re.M)
        print(f"Full-body fall restored at frame {restored[0][0]}, get-up started at {rises[0][1]} ms on both timelines; attack resumed")
        return
    if args.player_crossed_guard:
        check_crossed_guard(log)
        return
    if args.player_parry_timing:
        check_player_parry_timing(log)
        return
    if args.player_guard_follow:
        check_guard_follow(log)
        return
    if args.player_knockaway:
        trace = (game / "logs" / f"{label}.log").read_text(encoding="utf-8", errors="replace")
        if args.reload_knockaway:
            check_knockaway_restore(trace)
        else:
            check_player_knockaway(trace, args.player_knockaway)
        return
    if args.player_break_guard:
        trace = (game / "logs" / f"{label}.log").read_text(encoding="utf-8", errors="replace")
        check_player_broken_guard(trace, args.player_break_guard)
        return
    if args.player_guard_disarm:
        check_player_guard_disarm(log, args.player_guard_disarm)
        return
    if args.gloat_player:
        hits = re.findall(r"^JKX_DUELIST_HIT tavion player1 (-?\d+) t=(\d+)", log, re.M)
        kills = [int(tick) for health, tick in hits if int(health) <= 0]
        decisions = re.findall(r"^JEDI_GLOAT t=(\d+) actor=tavion victim=player1 aggression=\d+ until=(\d+)", log, re.M)
        calls = re.findall(r"^JEDI_VICTORY t=(\d+) actor=tavion event=[123] sound=([1-9]\d*) ", log, re.M)
        suppressed = re.findall(r"^JEDI_VICTORY_SUPPRESSED t=(\d+) actor=tavion event=[123] "
                                r"voiceNext=(\d+) speaking=0 silent=0$", log, re.M)
        # G_AddVoiceEvent rejects requests while blockedSpeechDebounceTime is still active.
        attempts = [tick for tick, _ in calls] + [tick for tick, due in suppressed if int(tick) < int(due)]
        shutdowns = re.findall(r"^JEDI_BLADE_SOUND t=(\d+) actor=tavion active=0 ", log, re.M)
        if (len(kills) != 1 or not decisions or len(attempts) != 1 or shutdowns != attempts or
                "VICTORY_OBSERVATION player dead at " not in log or "JKX_COMBAT_VOICE tavion " in log):
            raise RuntimeError(f"Player victory sequence incomplete: hits={hits} calls={calls} off={shutdowns}")
        first = int(decisions[0][0])
        last, deadline = map(int, decisions[-1])
        victory = int(attempts[0])
        if not (kills[0] <= first <= victory <= last <= deadline == victory + 10000 and deadline - last <= 116):
            raise RuntimeError(f"Unexpected victory timing: kill={kills[0]} first={first} off={victory} last={last} end={deadline}")
        behavior_ticks = [int(t) for t in re.findall(r"^JEDI_BEHAVIOR t=(\d+) actor=tavion ", log, re.M)]
        expected_ticks = [t for t in behavior_ticks if kills[0] < t <= deadline]
        if [int(t) for t, _ in decisions] != expected_ticks or not any(t > deadline for t in behavior_ticks):
            raise RuntimeError("Gloat decisions did not cover the shared behavior ticks through expiry")
        speech = "played" if calls else f"blocked until {suppressed[0][1]}"
        print(f"Player defeated at {kills[0]}, victory speech {speech}, saber shutdown at {victory}, final gloat tick {last}")
        return
    if args.patrol_erosion:
        rows = re.findall(r"^PATROL_EROSION aggression=(\d+) blade=([01]) deadline=(\d+) enemy=([01])$", log, re.M)
        if (rows[:2] != [("4", "1", "0", "0"), ("3", "1", "0", "0")] or len(rows) != 4 or
                [row[0] for row in rows[2:]] != ["2", "3"] or
                any(row[1] != "0" or int(row[2]) <= 0 or row[3] != "0" for row in rows[2:])):
            raise RuntimeError(f"Unexpected aggression for disabled patrol, enabled patrol and disabled follower: {rows}")
        print("Disabled patrol, enabled patrol and disabled follower:", rows)
        return
    if args.rear_opponent:
        hits = re.findall(r"^DUEL_REAR_TRACE t=(\d+) actor=tavion .*?hit=rear_actor grounded=([01])$", log, re.M)
        for tick, grounded in hits:
            if grounded == "0" and f"DUEL_REAR_TARGET t={tick} actor=tavion" in log:
                raise RuntimeError(f"Tavion selected an airborne secondary opponent at {tick}")
        for tick, move in re.findall(r"^DUEL_REAR_TARGET t=(\d+) actor=tavion enemy=player1 behind=rear_actor range=\d+ request=(\d+)$", log, re.M):
            bind = re.search(rf"^SABER_BIND actor=tavion move={move} clip=(\w+) both=1 .*?start={tick} ", log, re.M)
            if (tick, "1") in hits and bind and re.search(rf"^SABER_POSE t={tick} actor=tavion move={move} torso={bind[1]} .*?legs={bind[1]} ", log, re.M):
                print(f"Tavion targeted the player and began {bind[1]} against the rear actor at {tick} ms")
                return
        raise RuntimeError("No full-body attack against the secondary rear opponent")
    if args.submerged_saber:
        states = re.findall(r"^JEDI_PATROL enemy=1 .*?blade=([01])$", log, re.M)
        wet = log.partition("SUBMERGED_BEGIN")[2].partition("SUBMERGED_END")[0]
        requests = re.findall(r"^DUEL_DECIDE .*?actor=patroller request=(\d+)", wet, re.M)
        if states != ["1", "1", "0", "1"] or not requests or any(int(request) for request in requests):
            raise RuntimeError(f"Wrong dry/submerged/dry blade or submerged requests: {states}, {requests}")
        print(args.submerged_saber, "blade:", states, "submerged decisions:", len(requests))
        return
    if args.enemy_flip:
        clip, step = {"slash": ("BOTH_JUMPFLIPSLASHDOWN1", 0), "wall": ("BOTH_WALL_FLIP_LEFT", 1),
                      "backstab": ("BOTH_A2_STABBACK1", 1)}[args.enemy_flip]
        decisions = re.findall(rf"^JEDI_ENEMY_MOVEMENT t=(\d+) actor=patroller enemy=flip_opponent clip={clip} "
                               rf"step={step} accepted=(\d) start=(.*?) goal=(.*?) until=(\d+) noStrafe=\d+$", log, re.M)
        if not decisions:
            raise RuntimeError(f"No expected Reborn response to the posed {clip}")
        samples = [(round(float(t) * 1000), tuple(map(float, pos.split()))) for t, pos in
                   re.findall(r"^REBORN_ORIGIN t=([\d.]+) pos=(.*)$", log, re.M)]
        for tick, accepted, start, goal, until in decisions:
            if step != int(accepted):
                continue
            start, goal = (tuple(map(float, point.split()))[:2] for point in (start, goal))
            distances = [math.dist(pos[:2], goal) for t, pos in samples if int(tick) < t < int(until)]
            if not distances:
                continue
            progress = math.dist(start, goal) - min(distances)
            if step and progress > 1 or not step and max(distances) < 1:
                print(f"{clip} at {tick} ms: {progress:.2f} units toward goal, maximum separation {max(distances):.2f}")
                return
        raise RuntimeError(f"No measured {clip} movement before next decision: {decisions}, {samples[:8]}")
    if args.wide_lightning:
        hits = re.findall(r"^JEDI_LIGHTNING_HIT t=(\d+) caster=player1 target=(cone_\w+) damage=(\d+)$", log, re.M)
        left = {t for t, who, dmg in hits if who == "cone_left" and int(dmg) > 0}
        right = {t for t, who, dmg in hits if who == "cone_right" and int(dmg) > 0}
        hp = re.findall(r"^CONE_HEALTH (\d+) (\d+) (\d+)$", log, re.M)
        expected = tuple(str(500 - sum(int(dmg) for _, who, dmg in hits if who == name))
                         for name in ("cone_left", "cone_right", "cone_rear"))
        if (not left & right or any(who == "cone_rear" for _, who, _ in hits) or len(hp) != 2
                or hp[0] != ("500", "500", "500") or hp[1] != expected):
            raise RuntimeError(f"Wide Lightning receiver mismatch: {hits}, health {hp}")
        print("Wide Lightning simultaneous hits:", sorted(left & right), "health:", hp)
        return
    if args.narrow_lightning:
        dodge = re.search(r"^JEDI_SHOT_DODGE t=(\d+) actor=patroller ", log, re.M)
        hit = re.findall(r"^JEDI_LIGHTNING_HIT t=(\d+) caster=player1 target=(\w+) damage=(\d+)$", log, re.M)
        skipped = re.findall(r"^JEDI_LIGHTNING_PASS t=(\d+) caster=player1 target=patroller$", log, re.M)
        hp = re.findall(r"^DISRUPTOR_BACKSTOP hp=(\d+)$", log, re.M)
        if args.narrow_lightning == "accepted":
            valid = dodge and any(t == dodge[1] and target == "patroller" for t, target, _ in hit)
        else:
            valid = (any(t in skipped and target == "disruptor_backstop" for t, target, _ in hit)
                     and len(hp) == 2 and int(hp[0]) > int(hp[1]))
        if not valid:
            raise RuntimeError(f"Lightning trace mismatch: dodge={dodge}, receivers={hit}, passed={skipped}, hp={hp}")
        print("Narrow Lightning:", hit, "declined dodge ticks:", skipped, "backstop health:", hp)
        return
    if args.disruptor_dodge:
        states = re.findall(r"^DISRUPTOR_TARGET hp=(\d+) speedUntil=(\d*)$", log, re.M)
        mode = r"1 10" if args.disruptor_dodge == "scoped" else r"0 1"
        shot = re.search(rf"^JKX_DISRUPTOR_SHOT (\d+) {mode} ", log, re.M)
        if args.disruptor_dodge == "pass-through":
            backstop = re.findall(r"^DISRUPTOR_BACKSTOP hp=(\d+)$", log, re.M)
            if backstop != ["100", "86"]:
                raise RuntimeError(f"Expected the full primary shot behind the Jedi: {backstop}")
        if args.disruptor_dodge == "airborne":
            heights = [float(z) for z in re.findall(r"^DISRUPTOR_HEIGHT ([-.\d]+)$", log, re.M)]
            if (not shot or len(states) != 2 or len(heights) != 2 or heights[1] <= heights[0] + 1
                    or "JEDI_SHOT_DODGE" in log or int(states[0][0]) <= int(states[1][0])):
                raise RuntimeError(f"Airborne Jedi dodge check failed: {shot}, {states}, {heights}")
            print("Airborne shot", shot[1], "health:", states, "heights:", heights)
            return
        if args.disruptor_dodge.startswith("leg"):
            heights = [float(z) for z in re.findall(r"^DISRUPTOR_HEIGHT ([-.\d]+)$", log, re.M)]
            leap = re.search(r"^DUEL_JUMP t=(\d+) actor=patroller request=evasion charge=320 safe=1 ", log, re.M)
            dodge = re.search(r"^JEDI_SHOT_DODGE t=(\d+) actor=patroller surface=(?:[rl]_leg|hips)\S* action=jump$", log, re.M)
            if not shot or len(states) != 2 or len(heights) != 2:
                raise RuntimeError(f"Incomplete low-shot observation: {shot}, {states}, {heights}")
            if args.disruptor_dodge == "leg-no-acrobatics":
                if dodge or leap or int(states[0][0]) <= int(states[1][0]):
                    raise RuntimeError(f"Forbidden low dodge absorbed a shot: {dodge}, {states}")
            elif (not dodge or not leap or shot[1] != dodge[1] or shot[1] != leap[1]
                  or states[0][0] != states[1][0] or heights[1] <= heights[0] + 1):
                raise RuntimeError(f"Missing low-shot takeoff: {dodge}, {leap}, {states}, {heights}")
            print(args.disruptor_dodge, "shot time:", shot[1], "health:", states, "heights:", heights)
            return
        dodge = re.search(r"^JEDI_SHOT_DODGE t=(\d+) actor=patroller surface=(torso\S*) action=(BOTH_DODGE_\w+)$", log, re.M)
        if (not shot or not dodge or shot[1] != dodge[1] or len(states) != 2
                or not (log.index("DISRUPTOR_TARGET hp=") < dodge.start() < shot.start() < log.rindex("DISRUPTOR_TARGET hp="))
                or states[0][0] != states[1][0] or int(states[1][1] or 0) <= int(shot[1])):
            raise RuntimeError(f"Grounded torso dodge missing: shot={shot}, dodge={dodge}, target states={states}")
        print(dodge[0], "health and Force Speed deadline:", states)
        return
    if args.sentry_depletion:
        before, marker, after = log.partition("PAS_INSPECT target=1")
        shots = re.findall(r"^PAS_FIRE t=(\d+) target=patroller ammo=(\d+) ", before, re.M)
        empty = re.search(r"^JEDI_SENTRY_EMPTY t=(\d+) actor=patroller next=none$", after, re.M)
        if (not marker or len(shots) != 1 or shots[0][1] != "1" or not empty or "PAS_FIRE " in after
                or "JEDI_SENTRY_PUSH " in log):
            raise RuntimeError(f"Incorrect ammunition exhaustion: shots={shots}, assigned={bool(marker)}, empty={empty}")
        print("Sentry with count 2:", shots, "post-depletion", empty[0])
        return
    if args.sentry_fire:
        shot = re.search(r"^PAS_FIRE t=(\d+) target=patroller ammo=149 ", log, re.M)
        push = re.search(r"^JEDI_SENTRY_PUSH t=(\d+) actor=patroller target=(\w+) ", log, re.M)
        empty = re.search(r"^JEDI_SENTRY_EMPTY t=(\d+) actor=patroller next=none$", log, re.M)
        if not shot or not push or not empty or not int(shot[1]) < int(push[1]) < int(empty[1]):
            raise RuntimeError(f"Missing natural shot, acquisition or knockdown: {shot}, {push}, {empty}")
        states = [(int(t), target, int(hp)) for t, target, hp in re.findall(
            r"^DUEL_STATE t=(\d+) actor=patroller target=(\w+) .* hp=(\d+)$", log, re.M)]
        prior = [hp for t, target, hp in states if t < int(shot[1]) and target == "none"]
        damaged = [(t, hp) for t, target, hp in states if int(shot[1]) < t < int(push[1]) and target == push[2]]
        if not prior or not damaged or min(hp for _, hp in damaged) >= prior[-1]:
            raise RuntimeError(f"Missing damage and acquisition before knockdown: {states}")
        print(shot[0], "health before", prior[-1], "engaged", damaged, push[0], empty[0])
        return
    if args.portable_sentry or args.sentry_untargetable_owner:
        deploy = re.search(r"^PAS_DEPLOY count=4 name=(\w+)$", log, re.M)
        push = re.search(r"^JEDI_SENTRY_PUSH t=(\d+) actor=patroller target=(\w+) ", log, re.M)
        owner = "none" if args.sentry_untargetable_owner else "player1"
        empty = re.search(rf"^JEDI_SENTRY_EMPTY t=(\d+) actor=patroller next={owner}$", log, re.M)
        if not deploy or not push or not empty or deploy[1] != push[2] or int(empty[1]) <= int(push[1]):
            raise RuntimeError(f"Missing deployment, knockdown or owner handoff: {deploy}, {push}, {empty}")
        samples = [tuple(map(float, row)) for row in re.findall(
            r"^PAS_POSE t=([\d.]+) dz=([-\d.]+) x=([-\d.]+) z=([-\d.]+)$", log, re.M)]
        moving = [dt for dt, dz, _, _ in samples if 0 < dz < 12]
        if len(moving) < 3 or not samples or samples[0][1] != 0 or abs(samples[-1][1] - 12) > 0.02:
            raise RuntimeError(f"Incomplete topple trajectory: {samples}")
        for t, dz, x, z in samples:
            fraction = max(0, min(1, (t * 1000 - int(push[1])) / 250))
            pitch = math.radians(100 * dz / 12)
            if abs(dz / 12 - fraction) > 0.07 or abs(x - math.cos(pitch)) > 0.015 or abs(z + math.sin(pitch)) > 0.015:
                raise RuntimeError(f"Incorrect knockdown trajectory at {t}: {(dz, x, z)}, expected fraction {fraction}")
        print(deploy[0], push[0], empty[0], len(moving), "intermediate poses, final", samples[-1])
        return
    if args.zero_gravity_chase:
        pursuit = log.split("\nOBJECT_PURSUIT", 1)[1]
        if args.zero_gravity_chase == "long":
            launch = re.search(r"^DUEL_CHASE_LAUNCH t=(\d+) actor=patroller gravity=(-?[\d.]+) worldGravity=([\d.]+) duration=([\d.]+) delta=(.+) velocity=(.+)$", pursuit, re.M)
            travel = re.search(r"^OBJECT_PUSH_TRAVEL delta=(.+)$", pursuit, re.M)
            if not launch or not travel or float(launch[2]) != 0 or float(launch[3]) <= 0:
                raise RuntimeError(f"Missing mixed-gravity launch: {launch}, {travel}")
            if not re.search(rf"^JEDI_CHASE_ARC t={launch[1]} actor=patroller speed=300 clear=0 reason=impact hit=world normalZ=1\.000 ", pursuit, re.M):
                raise RuntimeError("The initial upward shot did not curve back into the world floor during prediction")
            velocity = list(map(float, launch[6].split()))
            if (any(abs(v * float(launch[4]) - d) > 0.02 for v, d in zip(velocity, map(float, launch[5].split()), strict=True))
                    or not all(abs(d - v * 0.032) < 0.15 for d, v in zip(map(float, travel[1].split()), velocity, strict=True))):
                raise RuntimeError(f"Incorrect zero-gravity launch or two-frame travel: {launch[0]}, {travel[0]}")
            print(launch[0], travel[0])
            return
        probe = re.search(r"^DUEL_ZERO_G_JUMP t=(\d+) actor=patroller fraction=([\d.]+) forward=(.+) prior=(.+)$", pursuit, re.M)
        if not probe:
            raise RuntimeError("No ordinary zero-gravity jump request")
        if args.zero_gravity_chase == "retry":
            expiry = int(float(re.search(r"^OBJECT_RETRY_EXPIRY value=([\d.]+)", pursuit, re.M)[1]))
            decisions = [int(t) for t in re.findall(r"^DUEL_DECIDE t=(\d+) actor=patroller ", pursuit, re.M)]
            if (expiry not in decisions or not re.search(rf"^DUEL_HUNT t={expiry} actor=patroller .* seen=1 ", pursuit, re.M)
                    or int(probe[1]) != next((t for t in decisions if t > expiry), None)):
                raise RuntimeError(f"Expected navigation at {expiry} and a short jump request next decision: {probe[0]}, {decisions}")
            print("Chase held through expiry at", expiry)
        attached = args.zero_gravity_chase == "wall"
        launched = re.search(rf"^DUEL_ZERO_G_RELEASE t={probe[1]} actor=patroller legs=BOTH_FORCEJUMP1 velocity=(.+) sound=(\d+)$", pursuit, re.M)
        command = re.search(rf"^DUEL_SHORT_CHASE t={probe[1]} actor=patroller launched={int(attached)} forward=127 retry=(\d+)", pursuit, re.M)
        if (float(probe[2]) < 1) != attached or bool(launched) != attached or not command or int(command[1]) <= int(probe[1]):
            raise RuntimeError(f"Unexpected rear hull, push or chase retry: {probe}, {launched}, {command}")
        if attached:
            facing = list(map(float, probe[3].split()))
            prior = list(map(float, probe[4].split()))
            velocity = list(map(float, launched[1].split()))
            travel = re.search(r"^OBJECT_PUSH_TRAVEL delta=(.+)$", pursuit, re.M)
            if (any(abs(v - p - 112 * f) > 0.07 for v, p, f in zip(velocity, prior, facing, strict=True))
                    or not int(launched[2]) or not travel or sum(d*f for d, f in zip(map(float, travel[1].split()), facing, strict=True)) <= 0):
                raise RuntimeError(f"Incorrect zero-gravity push, voice or displacement: {launched[0]}, {travel}")
            print(travel[0])
        print(probe[0], launched[0] if launched else "no impulse", command[0])
        return
    if args.nonactor_reach or args.unsupported_chase:
        if args.unsupported_chase:
            approach = log.split("\nOBJECT_UNSUPPORTED", 1)[1].split("\nOBJECT_PURSUIT", 1)[0]
            missed = re.findall(r"^DUEL_CHASE_LANDING t=(\d+) actor=patroller .* fraction=1\.0000 supported=0$", approach, re.M)
            hunts = set(re.findall(r"^DUEL_HUNT t=(\d+) actor=patroller ", approach, re.M))
            # Ten offset probes and the enemy origin must all miss on the same decision.
            if not any(missed.count(tick) == 11 for tick in hunts) or re.search(r"^DUEL_(JUMP|TAKEOFF) ", approach, re.M):
                raise RuntimeError("Unsupported destination did not reject takeoff and return to hunting")
        expected = re.search(r"^OBJECT_REACH expected=([\d.]+)", log, re.M)
        reach_phase = log.split("\nOBJECT_UNSUPPORTED", 1)[0].split("\nOBJECT_PURSUIT", 1)[0]
        observed = re.search(r"^DUEL_IGNITE .*actor=patroller reach=([\d.]+)", reach_phase, re.M)
        if not expected or not observed or abs(float(expected[1]) - float(observed[1])) > 0.051:
            raise RuntimeError(f"Incorrect non-actor combat distance: {expected}, {observed}")
        pursuit = log.split("\nOBJECT_PURSUIT", 1)[1]
        jump = re.search(r"^DUEL_JUMP t=(\d+) actor=patroller request=pursuit charge=\d+ safe=1 ", pursuit, re.M)
        if not jump or not re.search(
                rf"^DUEL_TAKEOFF_POSE t={jump[1]} actor=patroller .* sampled={jump[1]}$", pursuit, re.M):
            raise RuntimeError("Missing pursuit takeoff toward the static object behind the barrier")
        command = re.search(r"^OBJECT_CHASE_INPUT duck=(-?\d+|) forward=(-?\d+)$", pursuit, re.M)
        if not command or int(command[1] or 0) > int(jump[1]) or command[2] != "127":
            raise RuntimeError(f"Chase takeoff left stale duck or forward input: {command}")
        flight = re.search(r"^OBJECT_FLIGHT start=([-\d.]+) apex=([-\d.]+)", pursuit, re.M)
        landings = re.findall(r"^DUEL_STATE t=(\d+) actor=patroller target=object_target .*?grounded=1 "
                              r"z=([-\d.]+) .*?support=object_target ", pursuit, re.M)
        if not flight or not any(int(t) > int(jump[1]) and float(flight[1]) < float(z) < float(flight[2])
                                 for t, z in landings):
            raise RuntimeError("Reborn did not leave the ground and land on the object it was pursuing")
        roll = pursuit.split("\nOBJECT_ROLL", 1)[1]
        rejected = set(re.findall(r"^DUEL_CHASE_POSE t=(\d+) actor=patroller legs=BOTH_ROLL_F remaining=[1-9]\d*",
                                  roll, re.M))
        takeoffs = set(re.findall(r"^DUEL_TAKEOFF t=(\d+) actor=patroller ", roll, re.M))
        if not rejected or rejected & takeoffs:
            raise RuntimeError("Missing chase jump suppression during the active forward roll")
        print(expected[0], observed[0], jump[0])
        return
    if args.patrol_npc_return:
        start = re.search(r"^NPC_RETURN_PATROL range=([\d.]+)", log, re.M)
        result = re.search(r"^JEDI_PATROL_THROW t=(\d+) actor=patroller distance=([\d.]+) heading=([\d.]+)", log, re.M)
        floor = re.search(r"^RANGED_FLOOR actor=patroller sweep=([\d.]+)", log, re.M)
        if (not floor or not 0 < float(floor[1]) < 1
                or not start or float(start[1]) <= 220 or not result or result.start() < start.start()
                or not 0 < float(result[2]) < 200 or float(result[3]) <= 0.5
                or "NPC_RETURN_TARGET owner=1 returning=1" not in log[result.end():]):
            raise RuntimeError(f"Missing NPC return acquisition: {start}, {result}")
        print(start[0], result[0])
        return
    if args.patrol_return:
        result = re.search(r"^JEDI_PATROL_THROW t=(\d+) actor=patroller distance=([\d.]+) heading=([\d.]+)$", log, re.M)
        returned = log.find("JKX_PLAYER_SABER_RETURN")
        if (result is None or returned < 0 or result.start() < returned
                or not 0 < float(result[2]) < 200 or float(result[3]) <= 0.5 or "JEDI_PATROL enemy=1" not in log):
            raise RuntimeError("Patroller did not acquire the player from an approaching lit return")
        print("Patrol acquisition on returning saber:", result[0])
        return
    if args.ally_guilt:
        before, saved, after = log.partition("TEST_AUTOSAVE slot=guilt_timer saved=1")
        denied = "Can't save during pending guilt death."
        if not saved or before.count(denied) != 3 or "loadingSaveGame=1" not in after or after.count(denied) != 1:
            raise RuntimeError("Guilt timer must block manual, quick and checkpoint saves, including after auto restore")
        tasks = re.findall(r"^GUILT_TASK (.+)$", log, re.M)
        if tasks != ["runner started", "child started"]:
            raise RuntimeError(f"Unexpected campaign task execution across friendly retaliation: {tasks}")
        probes = log.split("GUILT_EXIT hp=")[1:]
        exits = [(part.splitlines()[0].strip(), "JKX campaign destination unavailable: jk2/guilt_fixture_absent"
                  in part.partition("GUILT_EXIT_DONE")[0])
                 for part in probes]
        if exits != [("100", True), ("100", False), ("0", False)]:
            raise RuntimeError(f"Unexpected campaign exit before, during or after retaliation: {exits}")
        turn = re.search(r"^JEDI_FRIENDLY_TURN t=(\d+) actor=escort count=3 skill=2$", log, re.M)
        deaths = re.findall(r"^PLAYER_GUILT_DEATH t=(\d+) pose=(\w+) respawn=(\d+)$", log, re.M)
        if (not turn or len(deaths) != 1 or not 10000 < int(deaths[0][0]) - int(turn[1]) <= 10016
                or deaths[0][1] != "BOTH_FORCEHEAL_START" or int(deaths[0][2]) - int(deaths[0][0]) != 2000
                or "playerHealth=0" not in log):
            raise RuntimeError(f"Wrong simulated guilt death, pose or timing: {turn}, {deaths}")
        samples = [tuple(map(int, row)) for row in re.findall(r"^GUILT_STATE hp=(-?\d+) allyHealth=(\d+) blade=([01])$", log, re.M)]
        if (not any(hp > 0 and blade for hp, _, blade in samples)
                or not any(hp == 0 and 5 <= ally <= 40 and not blade for hp, ally, blade in samples)):
            raise RuntimeError(f"Missing blade shutdown or allied vulnerability: {samples}")
        print("Retaliation at", turn[1], "guilt death, pose and respawn deadline:", deaths[0])
        return
    if args.ally_turn is not None:
        turns = re.findall(r"^JEDI_FRIENDLY_TURN t=(\d+) actor=escort count=(\d+) skill=(\d+)$", log, re.M)
        reports = re.findall(r"^ALLY_TURN enemy=([01]) locked=([01]) playerHealth=(-?\d+)$", log, re.M)
        if (len(turns) != 1 or int(turns[0][1]) != 7 - 2 * args.ally_turn or int(turns[0][2]) != args.ally_turn
                or not reports or any(int(hp) > 0 and (enemy, locked) != ("1", "1") for enemy, locked, hp in reports)):
            raise RuntimeError(f"Luke failed to acquire and keep the player at the retail threshold: {turns}")
        if not any(int(t) >= int(turns[0][0]) for t in re.findall(r"^DUEL_REQUEST t=(\d+) actor=escort ", log, re.M)):
            raise RuntimeError("Luke kept the player targeted without requesting a saber move")
        hits = re.findall(r"^JKX_DUELIST_HIT escort player1 (-?\d+) t=(\d+) damage=([1-9]\d*)", log, re.M)
        if not hits or any(int(tick) < int(turns[0][0]) for _, tick, _ in hits):
            raise RuntimeError(f"Expected damaging blade contact only after Luke turned: {hits}")
        if not any(int(turns[0][0]) <= int(tick) <= int(hits[-1][1]) for tick in
                   re.findall(r"^DUEL_STATE t=(\d+) actor=escort target=player1 ", log, re.M)):
            raise RuntimeError("Missing live player target between retaliation and contact")
        print("Luke turned on the player and kept his enemy lock:", turns[0], "first damaging hit:", hits[0])
        return
    if args.ally_damage:
        rows = [tuple(map(int, row)) for row in re.findall(r"^ALLY_HIT hp=(\d+) enemy=([01]) count=(\d+)$", log, re.M)]
        if (len(rows) != 5 or rows[0] != rows[1] or not 0 < rows[3][0] < rows[2][0] < rows[0][0]
                or rows[2][2] != 0 or rows[3][2] < 1 or rows[4] != (rows[3][0], 0, rows[3][2] - 1)
                or any(enemy for _, enemy, _ in rows)):
            raise RuntimeError(f"Unexpected allied health, target or friendly-fire count: {rows}")
        counted = [int(t) for t in re.findall(r"^JEDI_FRIENDLY_HIT t=(\d+) actor=escort ", log, re.M)]
        if len(counted) < 2 or any(b - a <= 500 for a, b in zip(counted, counted[1:])):
            raise RuntimeError(f"Wrong direct-hit debounce: {counted}")
        splash = log.split("ALLY_HIT hp=", 2)[1]
        if not re.search(r"^JEDI_PAIN_POSE .*actor=escort selected=BOTH_PAIN[23] ", splash, re.M):
            raise RuntimeError("Allied splash missed the retail pain callback")
        warnings = [(int(t), int(sound), int(hold)) for t, sound, hold in re.findall(
            r"^JEDI_FRIENDLY_VOICE t=(\d+) actor=escort cue=snd_ffwarn sound=(\d+) hold=(\d+)$", log, re.M)]
        if (not warnings or any(sound or not 2000 <= hold <= 4000 for _, sound, hold in warnings)
                or any(b[0] < a[0] + a[2] for a, b in zip(warnings, warnings[1:]))):
            raise RuntimeError(f"Unexpected Luke friendly-fire warning or speech deadline: {warnings}")
        print(f"Luke health, enemy and friendly-fire count through splash, direct hits and decay: {rows}. Counted at {counted}")
        return
    if charge:
        radius = {"tripmine-sight": 400, "tripmine-sound": 100, "detpack-sight": 256, "detpack-sound": 128}[args.follow_charge]
        alert = re.search(rf"^JEDI_FOLLOW_ALERT actor=listener id=(\d+) sense={sense} radius={radius}\.0 position=(.+)$", log, re.M)
        stuck = re.search(r"^JKX_DEPLOY_STUCK .*origin=\(([^)]+)\)", log, re.M)
        rows = re.findall(r"^FOLLOW_ALERT acquired=([01]) id=(\d*)", log, re.M)
        if (not alert or not stuck or rows != [("0", ""), ("1", alert[1])] or
                math.dist(tuple(map(float, alert[2].split())), tuple(map(float, stuck[1].split()))) > 6):
            raise RuntimeError(f"Unexpected {charge} {sense} alert: {rows}, {stuck}, {alert}")
        print(stuck[0], alert[0])
        return
    if args.npc_pull_player == "saber":
        trials = re.split(r"^PLAYER_PULL_TRIAL_\d+ *$", log, flags=re.M)[1:]
        verified = 0
        for trial in trials:
            for match in re.finditer(r"^PLAYER_THROW_RESIST t=(\d+) caster=thrower pull=1 rank=3 both=0 until=(\d+)$", trial, re.M):
                tick, end = map(int, match.groups())
                after = trial[match.end():]
                if end != tick + 600 or re.search(rf"^JEDI_THROW_VELOCITY t={tick} actor=player1 ", trial, re.M):
                    raise RuntimeError(f"Resistance failed to suppress the impulse or set the retail deadline at {tick}")
                if re.search(rf"^SABER_POSE t=\d+ actor=player1 .*?torso=BOTH_RESISTPUSH frame=[1-9]\d* start=(?:{tick}|{tick+16}) .*?legs=(?!BOTH_RESISTPUSH)\S+", after, re.M) is None:
                    raise RuntimeError(f"Missing independent torso resistance pose for cast at {tick}")
                verified += 1
        if not verified:
            raise RuntimeError("No rank-three player Pull resistance with confirmed torso playback")
        print(f"Verified {verified} player Pull resistance poses with 600 ms recovery")
        return
    if args.npc_pull_player:
        hit = re.search(r"^JEDI_THROW_VELOCITY t=(\d+) actor=player1 pull=1 rank=3 distance=(\S+) strength=(\S+) before=(.+?) impulse=(.+?) after=(.+)$", log, re.M)
        if not hit:
            raise RuntimeError("Desann never pulled the player")
        tick = int(hit[1])
        strength = min(200., float(hit[2]))
        before, impulse, after = (tuple(map(float, hit[i].split())) for i in (4, 5, 6))
        expected = (before[0]+impulse[0], before[1]+impulse[1], max(strength, before[2]+impulse[2]))
        if (abs(strength-float(hit[3])) > .002 or math.dist(expected, after) > .005
                or abs(math.hypot(impulse[0]/4, impulse[1]/4, impulse[2]/7.5) - strength) > .002):
            raise RuntimeError(f"Incorrect rank-three player impulse: {hit[0]}")
        samples = [(round(float(t)*1000), tuple(map(float, p.split()))) for t, p in re.findall(
            r"^PLAYER_SHOVE t=(\S+) p=(.*?) v=", log, re.M)]
        initial = next((p for t,p in samples if t == tick), None)
        following = next((p for t,p in samples if t == tick+32), None)
        if not initial or not following or following[2] <= initial[2] or sum((following[i]-initial[i])*impulse[i] for i in (0,1)) <= 0:
            raise RuntimeError("Player physics failed to carry the impulse into the following two frames")
        print(f"Desann Pull at {tick} ms: velocity {after}, player moved {math.dist(initial, following):.2f} units over 32 ms")
        return
    if args.outside_lock_push:
        observations = re.split(r"^OUTSIDE_LOCK_INPUT_\d+ *$", log, flags=re.M)[1:]
        if len(observations) != 3 or log.count("TEST_SABER_LOCK entered=1") != 1:
            raise RuntimeError("Expected three third-party casts from the confirmed lock")
        held_count = 0
        for observation in observations:
            part = observation.split("LOCK_ENERGY value=", 1)
            held = re.search(r"^JEDI_LOCK_THROW_HELD t=(\d+) actor=lock_target caster=player1 partnerCast=0 pull=0 rank=3$", part[0], re.M)
            shove = re.search(r"^JEDI_THROW_VELOCITY t=(\d+) actor=lock_target pull=0 rank=3 ", part[0], re.M)
            if len(part) != 2 or bool(held) == bool(shove):
                raise RuntimeError("Expected one confirmed defense or failed-resistance impulse")
            tick = int((held or shove)[1])
            if not re.match(rf"85 ready={tick+500} weapon={tick+650}\b", part[1]):
                raise RuntimeError("Third-party Push lost its ordinary cost or weapon recovery")
            if held:
                ticks = [(int(t), int(deadline)) for t, deadline in re.findall(
                    r"^SABER_LOCK_TICK t=(\d+) actor=lock_target peer=luke frame=\d+ end=(\d+)", part[0], re.M)]
                if not ticks or len({deadline for _, deadline in ticks}) != 1 or not {tick+16, tick+160} <= {t for t, _ in ticks}:
                    raise RuntimeError(f"Interrupted lock across third-party Push at {tick}: {ticks}")
                held_count += 1
            print(f"Third-party Push at {tick} ms: {'held lock' if held else 'failed resistance'}")
        if not held_count:
            raise RuntimeError("No third-party resistance observed")
        return
    if args.player_lock_disarm:
        if "TEST_SABER_LOCK entered=1" not in log:
            raise RuntimeError("Player did not enter the controlled lock")
        reactions = re.findall(r"^SABER_LOCK_LOSS_VOICE t=\d+ actor=player1 cue=(pain|pushed) value=(\d+) duration=(\d+)$", log, re.M)
        assert reactions, "No player lock-loss feedback recorded"
        for cue, value, duration in reactions:
            if cue == "pain":
                assert 0 <= int(value) <= 75 and int(duration) > 0, (cue, value, duration)
            else:
                assert 1 <= int(value) <= 3 and int(duration) == 0, (cue, value, duration)
        if compare_reserves:
            assert "NO_WINNING_TAP_OBSERVED" not in log and "Saved 'disarm_reserve_pair'" in log
            caught = None
            if args.player_lock_disarm == "reserve":
                preparation = log.split("PRE_DISARM_THROW ", 1)[1].split("PRE_DISARM_THROW_END", 1)[0]
                axes = re.findall(r"^SABER_FLIGHT_AXIS .*? angles=(.+?) socket=", preparation, re.M)
                assert axes and "JKX_PLAYER_SABER_CATCH" in preparation
                caught = tuple(map(float, axes[-1].split()))
                assert abs((caught[1] - 270 + 180) % 360 - 180) < 0.1, caught
            compared = {}
            sections = re.findall(r"^RESERVE_CASE_(\d+)_(19|20) (.*?)^END_RESERVE_CASE ", log, re.M | re.S)
            assert [(int(i), int(energy)) for i, energy, _ in sections] == [(i, e) for i in range(8) for e in (19, 20)]
            for offset, reserve, section in sections:
                finish = re.findall(r"^SABER_LOCK_FINISH t=(\d+) .*loser=player1 outcome=disarm applied=(\d) hp=20 ", section, re.M)
                applied = int(bool(finish) and reserve == "20")
                stats = re.findall(r"^HILT_STATS forceUses=(\d+) throws=(\d+)$", section, re.M)
                assert len(stats) == 2 and int(stats[1][0]) - int(stats[0][0]) == applied and stats[0][1] == stats[1][1], stats
                if finish:
                    assert len(finish) == 1 and int(finish[0][1]) == applied, finish
                    if applied:
                        drop = re.search(rf"^PLAYER_DISARM_AXIS t={finish[0][0]} angles=(.+)$", section, re.M)
                        assert drop, finish
                        angles = tuple(map(float, drop[1].split()))
                        if caught is None:
                            # Negative bolt X, from Kyle's retail *flash triangle and the Ghoul2 root transform.
                            pitch, yaw = map(math.radians, angles[:2])
                            direction = (-math.cos(pitch) * math.cos(yaw), -math.cos(pitch) * math.sin(yaw), math.sin(pitch))
                            assert math.dist(direction, (0.01395, 0.00889, 0.99986)) < 0.0002, angles
                        else:
                            assert angles == caught, (caught, angles)
                    assert re.findall(r"^HILT_RESERVE rank=(\d+) energy=(\d+)$", section, re.M) == [
                        ("3", reserve), ("1", str(int(reserve) - applied * 20))]
                    compared.setdefault((offset, finish[0][0]), set()).add(reserve)
            assert compared and all(reserves == {"19", "20"} for reserves in compared.values()), compared
            print("Identical disarm decisions at 19/20 Force (offset, time):", list(compared))
            return
        if args.player_lock_disarm == "hand":
            checked = 0
            for trial in log.split("PLAYER_DISARM_TRIAL_END"):
                lethal = re.search(r"^SABER_LOCK_FINISH .*loser=player1 outcome=hand applied=1 hp=(-?\d+) clip=BOTH_RIGHTHANDCHOPPEDOFF", trial, re.M)
                if not lethal:
                    continue
                assert int(lethal[1]) <= 0, lethal[0]
                hand = re.search(r"^SABER_HAND_DETACH actor=player1 .*kyle_gameplay_wrist.md5mesh joints=(\d+) .*poseError=([\d.]+) hilt=1$", trial[:lethal.start()], re.M)
                assert hand and int(hand[1]) > 0 and float(hand[2]) < 0.01, "Missing posed wrist, hand or hilt in the lethal trial"
                checked += 1
                print(hand[0])
                print(lethal[0])
            assert checked, "No lethal hand finisher against the low-health player"
            return
        outcome = re.search(r"^SABER_LOCK_FINISH .*loser=player1 outcome=disarm applied=1 hp=20 ", log, re.M)
        if not outcome:
            raise RuntimeError("No disarm of the low-health player")
        replay = re.search(r"^GOGGLES_DISARM_(\d+) (.*?)^END_GOGGLES_DISARM ", log, re.M | re.S)
        assert replay, "Missing goggles replay of the saved contest"
        blocked = re.findall(r"^SABER_LOCK_FINISH t=(\d+) victor=lock_target loser=player1 outcome=disarm applied=0 hp=20 ", replay[2], re.M)
        assert blocked == [replay[1]], (blocked, replay[1])
        energy = re.findall(r"^DISARM_OPTICS goggles=1 flight=0 active=1 force=(\d+)$", replay[2], re.M)
        assert len(energy) == 2 and energy[0] == energy[1], energy
        print(f"At {replay[1]} ms goggles prevented the same lock disarm and preserved {energy[0]} Force")
        weapon_lock = log.split(f"WEAPON_LOCK_DISARM_{replay[1]} ", 1)[1].split("END_WEAPON_LOCK_DISARM", 1)[0]
        assert re.findall(r"^SABER_LOCK_FINISH t=(\d+) victor=lock_target loser=player1 outcome=disarm applied=0 hp=20 ", weapon_lock, re.M) == [replay[1]]
        assert re.findall(r"^DISARM_OPTICS goggles=0 flight=0 active=1 force=(\d+)$", weapon_lock, re.M) == energy
        print(f"At {replay[1]} ms the scripted weapon lock also prevented disarm with goggles off")
        for reserve in (19, 20):
            trial = log.split(f"DISARM_RESERVE_{reserve} ", 1)[1].split("END_DISARM_RESERVE", 1)[0]
            applied = int(reserve == 20)
            assert re.findall(r"^SABER_LOCK_FINISH t=(\d+) victor=lock_target loser=player1 outcome=disarm applied=(\d) hp=20 ", trial, re.M) == [(replay[1], str(applied))]
            readings = re.findall(r"^HILT_RESERVE rank=(\d+) energy=(\d+)$", trial, re.M)
            assert readings == [("3", str(reserve)), ("1", str(reserve - 20 * applied))], readings
            stats = re.findall(r"^HILT_STATS forceUses=(\d+) throws=(\d+)$", trial, re.M)
            assert len(stats) == 2 and int(stats[1][0]) == int(stats[0][0]) + applied and stats[1][1] == stats[0][1], stats
            print(f"Disarm at {reserve} Force: applied={applied}, final rank and energy={readings[-1]}")
        contest_frames = {}
        for health in (25, 26):
            trial = log.split(f"DISARM_HEALTH_{health} ", 1)[1].split("END_DISARM_HEALTH", 1)[0]
            assert re.search(rf"^testMission: name=player1 .*?health={health}\b", trial, re.M), health
            assert re.search(rf"^SABER_UNLOCK time={replay[1]} .*winner=lock_target ", trial, re.M), health
            ticks = re.findall(r"^SABER_LOCK_TICK t=\d+ actor=player1 peer=lock_target .*?hp=(\d+),", trial, re.M)
            assert ticks and int(ticks[-1]) == health, (health, ticks[-1:])
            contest_frames[health] = re.findall(r"^SABER_LOCK_TICK t=(\d+) actor=player1 peer=lock_target frame=(\d+) ", trial, re.M)
            finishes = re.findall(r"^SABER_LOCK_FINISH t=(\d+) victor=lock_target loser=player1 outcome=(\w+) applied=(\d+) hp=(-?\d+) ", trial, re.M)
            assert finishes == ([(replay[1], "disarm", "1", "25")] if health == 25 else []), (health, finishes)
            print(f"Same Reborn victory at {health} player health: {finishes or 'no finisher'}")
        assert contest_frames[25] and contest_frames[25] == contest_frames[26], "Contest diverged before release"
        contests = log.split("PLAYER_DISARM_TRIAL_END")
        if not any("outcome=disarm applied=1 hp=20" in part and "JKX_PLAYER_SABER_CATCH" in part for part in contests):
            raise RuntimeError("No catch in an immediate pickup trial")
        loose = next(part for part in contests if "PLAYER_HILT_SETTLE" in part and "RESTORE_LOOSE_HILT" in part)
        first, restored = loose.split("RESTORE_LOOSE_HILT", 1)
        restored, airborne_trial = restored.split("AIRBORNE_PULL ", 1)
        obstructed, clear = airborne_trial.split("CLEAR_PULL_PATH ", 1)
        clear = clear.split("AIRBORNE_PULL_END", 1)[0]
        assert "PLAYER_HILT_PULL_BLOCKED" in obstructed and "JKX_PLAYER_SABER_CATCH" not in obstructed
        assert "JKX_PLAYER_SABER_CATCH" in clear and "PLAYER_HILT_SETTLE" not in obstructed + clear
        ground = airborne_trial.split("GROUND_PULL ", 1)[1].split("GROUND_PULL_END", 1)[0]
        assert ground.count("JKX_PLAYER_SABER_CATCH") == 1 and "PLAYER_HILT_TIMEOUT" not in ground
        grounded_catch = re.findall(r"^SABER_HILT_SOUND t=(\d+) owner=player1 sample=sound/jk2/weapons/saber/saber_catch.wav ", ground, re.M)
        assert len(grounded_catch) == 1
        guiding = re.findall(r"^PLAYER_HILT_GUIDE t=(\d+) torso=BOTH_SABERPULL$", ground, re.M)
        assert len(guiding) == 1 and int(guiding[0]) < int(grounded_catch[0]), (guiding, grounded_catch)
        print(f"Attack retrieved the resting hilt at {grounded_catch[0]} ms")
        catch = re.findall(r"^SABER_HILT_SOUND t=(\d+) owner=player1 sample=sound/jk2/weapons/saber/saber_catch.wav ", clear, re.M)
        assert len(catch) == 1
        passive = airborne_trial.split("AIRBORNE_NO_INPUT ", 1)[1].split("AIRBORNE_NO_INPUT_END", 1)[0]
        assert "JKX_PLAYER_SABER_CATCH" not in passive
        print(f"Airborne hilt caught at {catch[0]} ms after clearance and attack")
        settle = re.search(r"^PLAYER_HILT_SETTLE t=(\d+) position=(.+)$", first, re.M)
        assert settle and first.index("SAVE_LOOSE_HILT") < settle.start(), "Save did not capture an airborne hilt"
        assert settle[0] in passive and int(catch[0]) < int(settle[1])
        alt = airborne_trial.split("ALT_ONLY ", 1)[1].split("ALT_ONLY_END", 1)[0]
        assert settle[0] in alt and "JKX_PLAYER_SABER_CATCH" not in alt
        assert "JKX_PLAYER_SABER_THROW" not in alt and "PLAYER_HILT_PULL_BLOCKED" not in alt
        assert settle[0] in restored, "Restored hilt landed at a different time or position"
        axes = re.compile(r"^SABER_FLIGHT_AXIS t=(\d+) hilt=player1_weapon_world angles=(.*?) socket=(.*?) position=(.+)$", re.M)
        def hilt_samples(trace):
            return {int(t): (angles, socket, pos) for t, angles, socket, pos in axes.findall(trace)}
        original_axes = hilt_samples(first.partition("SAVE_LOOSE_HILT")[2])
        restored_axes = hilt_samples(restored)
        landing = int(settle[1])
        airborne = {t: pose for t, pose in original_axes.items() if t < landing}
        replayed = {t: pose for t, pose in restored_axes.items() if t < landing}
        alt_axes = hilt_samples(alt)
        passive_axes = hilt_samples(passive)
        gravity_trial = log.split("OVERRIDE_HILT_GRAVITY ", 1)[1].split("END_OVERRIDE_HILT_GRAVITY", 1)[0]
        override_gravity = hilt_samples(gravity_trial)
        owner_samples = re.findall(r"^HILT_OWNER_SAMPLE t=(\S+) v=\S+ \S+ (\S+)$", gravity_trial, re.M)
        t1, v1 = map(float, owner_samples[2])
        t2, v2 = map(float, owner_samples[8])
        assert math.isclose((v1 - v2) / (t2 - t1), 400, abs_tol=1), owner_samples
        # Use spaced samples to measure acceleration from position, independent of the launch velocity.
        for samples, expected in ((passive_axes, 800), (override_gravity, 1066)):
            ticks = sorted(samples)
            start = ticks[1]
            interval = 64
            z = [float(samples[start + step * interval][2].split()[2]) for step in range(3)]
            acceleration = (2 * z[1] - z[0] - z[2]) / (interval / 1000) ** 2
            assert math.isclose(acceleration, expected, abs_tol=5), (expected, acceleration, z)
            print(f"Dropped hilt at world gravity {expected}: measured {acceleration:.1f} units/s²")
        assert {t: pose for t, pose in alt_axes.items() if t < landing} == {
            t: pose for t, pose in passive_axes.items() if t < landing
        } == airborne
        print(f"Alternate fire preserved the passive trajectory through landing at {landing} ms")
        assert len(airborne) >= 2 and len({pose[2] for pose in airborne.values()}) > 1
        assert len({pose[0] for pose in airborne.values()}) > 1, "Airborne hilt did not rotate"
        assert replayed.keys() == airborne.keys(), ("Missing hilt samples", airborne.keys() ^ replayed.keys())
        for tick, pose in airborne.items():
            assert replayed[tick] == pose, (tick, pose, replayed[tick])
        print(f"Replayed {len(airborne)} airborne hilt positions and orientations through landing at {landing} ms")
        landed = {value for t, value in restored_axes.items() if landing <= t < landing + 1000}
        assert len(landed) == 1 and float(next(iter(landed))[1].split()[2]) == 0, "Resting hilt must stay flat"
        timeout = re.compile(r"^PLAYER_HILT_TIMEOUT t=(\d+) settled=(\d+) position=(.+)$", re.M)
        for section in (first.partition("SAVE_LOOSE_HILT")[2], restored):
            assert "PLAYER_HILT_PULL_BLOCKED" in section and "JKX_PLAYER_SABER_CATCH" not in section
            event = timeout.search(section)
            assert event and event[2] == settle[1] and event[3] == settle[2]
            assert 15000 < int(event[1]) - int(event[2]) <= 15016
        assert timeout.search(first)[0] == timeout.search(restored)[0]
        sound = re.compile(r"^SABER_HILT_SOUND t=(\d+) owner=player1 sample=(sound/jk2/weapons/saber/(?:bounce[123]|saber_catch)\.wav) origin=(.*?) duration=(\d+)$", re.M)
        for section in (first.partition("SAVE_LOOSE_HILT")[2], restored):
            cues = sound.findall(section)
            event = timeout.search(section)
            assert any(t == settle[1] and pos == settle[2] and "bounce" in sample for t, sample, pos, _ in cues)
            assert [(t, pos) for t, sample, pos, _ in cues if "catch" in sample] == [(event[1], event[3])]
            for _, sample, _, duration in cues:
                with wave.open(str(root / ".install/jkx" / sample)) as wav:
                    assert abs(int(duration) - round(1000 * wav.getnframes() / wav.getframerate())) <= 1
        assert sound.findall(first.partition("SAVE_LOOSE_HILT")[2]) == sound.findall(restored)
        print(outcome[0], "with immediate catch, obstructed pull and identical settled recovery across reload")
        return
    if args.player_lock_pressure:
        assert "TEST_SABER_LOCK entered=1" in log
        original = log.split("BLEND_LIVE ", 1)[1].split("PRESSURE_END", 1)[0]
        restored = log.split("BLEND_RESTORED ", 1)[1].split("BLEND_RESTORED_END", 1)[0]
        for event in ("SABER_LOCK_TICK", "SABER_UNLOCK", "SABER_RELEASE", "SABER_POSE"):
            pattern = rf"^{event} .+$"
            rows = re.findall(pattern, original, re.M)
            replayed = re.findall(pattern, restored, re.M)
            assert rows and len(rows) == len(replayed), (event, len(rows), len(replayed))
            for first, second in zip(rows, replayed):
                assert first == second, (first, second)
        endings = re.findall(r"^SABER_RELEASE .*?actor=(\w+) .*?clipEnd=(\d+)", original, re.M)
        assert {actor for actor, _ in endings} == {"player1", "lock_target"}, endings
        for actor, end in endings:
            assert any(int(t) >= int(end) for t in re.findall(rf"^SABER_POSE t=(\d+) actor={actor} ", original, re.M))
        pose_count = len(re.findall(r"^SABER_POSE ", original, re.M))
        print(f"{pose_count} full fighter pose samples matched through both lock releases")
        for actor in ("player1", "lock_target"):
            def blade_samples(section):
                return re.findall(rf"^SABER_POSE t=(\d+) actor={actor} .*? base=(.+)$", section, re.M)
            live = blade_samples(log.split("BLEND_LIVE ", 1)[1].split("BLEND_LIVE_END", 1)[0])
            replay = blade_samples(restored.split("BLEND_LIVE_END", 1)[0])
            assert live == replay and len(live) >= 8, (actor, live, replay)
            assert len(set(pose for _, pose in live)) >= 3, (actor, live)
            print(f"{actor}: {len(live)} matched mid-blend blade samples after reload")
        before_alignment = log.split("SABER_LOCK_ALIGN", 1)[0]
        assert "FOLLOW_EYES actor=player1 animated=1" in before_alignment
        entry = log.split("PRESSURE_ENTRY_HELD ", 1)[1].split("PRESSURE_0 ", 1)[0]
        entry_frames = re.findall(r"^SABER_LOCK_TICK .*actor=player1 .*?frame=(\d+)", entry, re.M)
        assert len(entry_frames) >= 20 and len(set(entry_frames)) == 1, entry_frames
        print(f"Attack held across entry: frame {entry_frames[0]} for {len(entry_frames)} ticks")
        assert not re.search(r"^SABER_LOCK_EXERT .* actor=player1 ", entry, re.M)
        player_cues = re.findall(r"^SABER_LOCK_EXERT t=(\d+) actor=player1 cue=(\S+) variant=(\d+) duration=(\d+)$", log, re.M)
        for tick, cue, variant, duration in player_cues:
            expected = f"sound/jk2/chars/kyle/misc/pushed{variant}.wav" if int(variant) else "sound/jk2/chars/kyle/misc/jump1.wav"
            assert cue == expected and int(duration) > 0, (cue, variant, duration)
            assert re.search(rf"^SABER_LOCK_STRENGTH t={tick} actor=player1 ", log, re.M)
        assert player_cues and any(int(row[2]) for row in player_cues), player_cues
        print("Player exertion samples and durations:", [(row[1], row[3]) for row in player_cues])
        prior = int(entry_frames[-1])
        for tap in range(12):
            section = log.split(f"PRESSURE_{tap} ", 1)[1].split("PRESSURE_", 1)[0]
            frames = [int(f) for f in re.findall(r"^SABER_LOCK_TICK t=\d+ actor=player1 .*?frame=(\d+)", section, re.M)]
            if "SABER_UNLOCK" in section:
                assert re.search(r"SABER_UNLOCK .*winner=player1 strength=2", section)
                voice = re.search(r"SABER_LOCK_VOICE t=(\d+) actor=player1 sample=sound/jk2/chars/kyle/misc/jump1.wav duration=(\d+)", section)
                assert voice and int(voice[2]) > 0 and f"SABER_UNLOCK time={voice[1]}" in section
                print(voice[0])
                assert tap >= 2
                print(f"Player won on press {tap + 1}")
                break
            assert len(frames) >= 10 and abs(frames[-1] - frames[0]) == 2, (tap, frames)
            assert sum(a != b for a, b in zip(frames, frames[1:])) == 1, frames
            assert prior is None or frames[0] == prior, (prior, frames)
            prior = frames[-1]
            print(f"Press {tap + 1}: {frames[0]} -> {frames[-1]} over {len(frames)} ticks")
        else:
            raise AssertionError("Repeated player inputs never won the lock")
        return
    if args.player_lock_throw:
        if "TEST_SABER_LOCK entered=1" not in log:
            raise RuntimeError("Player did not enter the controlled lock")
        angle = re.search(r"^PLAYER_LOCK_PITCH ([-.\d]+)", log, re.M)
        assert angle and abs(float(angle[1]) - 10.0) < 0.5, angle
        print("Player lock entry clamped 35 degrees down to", angle[1])
        for part in ("SPEED", "HEAL", "PULL", "WEAK", "STRONG"):
            section = log.split(f"LOCK_{part}_INPUT", 1)[1].split("LOCK_ENERGY value=", 1)
            energy, ready, weapon = re.match(r"([\d.]+) ready=([\d.]+) weapon=([\d.]+)", section[1]).groups()
            ticks = re.findall(r"^SABER_LOCK_TICK t=(\d+) actor=player1 ", section[0], re.M)
            if part != "STRONG" and (len(ticks) < 2 or float(energy) != 100 or float(ready) != 0):
                raise RuntimeError(f"Input {part} disturbed the lock: {ticks}, {energy}, {ready}")
            if part == "STRONG" and ((float(energy), float(ready) > 0) != ((0, False) if args.player_lock_throw == "depleted" else (85, True)) or not re.search(r"^SABER_LOCK_INTERRUPTED .*actor=lock_target requested=[01] .*linked=0 ", section[0], re.M)):
                raise RuntimeError(f"Rank-three Push failed to exit the lock: {ticks}, {energy}, {ready}")
            if part == "STRONG" and args.player_lock_throw != "depleted":
                defense = re.search(r"^JEDI_LOCK_PUSH_DEFENSE t=(\d+) actor=lock_target caster=player1 hold=500$", section[0], re.M)
                if defense:
                    if args.player_lock_throw != "charged" or int(float(weapon)) != int(defense[1]) + 500:
                        raise RuntimeError("The player's weak lock opponent failed to impose the 500 ms recovery")
                    poses = re.findall(rf"^SABER_POSE .*actor=lock_target .*torso=(BOTH_KNOCKDOWN\d|BOTH_RESISTPUSH) frame=(\d+) start={defense[1]} .*legs=\1 ", section[0], re.M)
                    if not any(int(frame) > 1 for _, frame in poses):
                        raise RuntimeError("Lock defense did not advance on both animation channels")
                elif args.player_lock_throw == "charged" and not re.search(r"^JEDI_THROW_VELOCITY .*actor=lock_target pull=0 rank=3 ", section[0], re.M):
                    raise RuntimeError("Missing both a lock defense and the failed-resistance impulse")
                elif float(weapon) - float(ready) != 150:
                    raise RuntimeError("Rank-three defender incorrectly shortened the normal Push recovery")
            print(f"{part}: {len(ticks)} contest ticks, energy {energy}, cast deadline {ready}")
        return
    if args.player_throw:
        away, marker, facing = log.partition("PLAYER_THROW_FACING")
        protected = re.search(r"^JEDI_THROW_RESIST t=(\d+) actor=mind_target caster=player1 pull=0 both=1 running=0 until=(\d+) sound=\d+ noPenalty=1$", away, re.M)
        sample = re.search(r"^SCRIPT_THROW movement=([\d.]+) hand=([\d.]+) velocity=(.+)$", away, re.M)
        if (not protected or not sample or not re.search(r"^JKX_FACE mind_target .* BOTH_RESISTPUSH BOTH_RESISTPUSH \|", away[protected.end():sample.start()], re.M)
                or int(protected[2]) > int(protected[1]) or float(sample[1]) != 0
                or float(sample[2]) <= int(protected[1]) or any(abs(float(v)) > 0.01 for v in sample[3].strip("'").split())):
            raise RuntimeError(f"Missing penalty-free protected response: {protected}, {sample}")
        throws = re.findall(r"^JEDI_THROW_VELOCITY t=(\d+) actor=mind_target pull=([01]) rank=(\d+) .*? impulse=([^ ]+) ", away, re.M)
        if [(pull, rank) for _, pull, rank, _ in throws] != [("0", "1"), ("1", "3")] or not float(throws[0][3]) < 0 < float(throws[1][3]):
            raise RuntimeError(f"Expected opposed direct Push and cone Pull impulses, got {throws}")
        resist = re.search(r"^JEDI_THROW_RESIST t=(\d+) actor=mind_target caster=player1 pull=0 ", facing, re.M)
        if not resist or int(resist[1]) <= int(throws[-1][0]):
            raise RuntimeError("Facing Tavion did not resist any player cast")
        print("Player casts on Tavion:", throws, "resisted at", resist[1])
        return
    if args.mind_resist:
        protected, marker, released = log.partition("MIND_RELEASE")
        voice = re.search(r"^JEDI_MIND_RESIST t=(\d+) actor=mind_target cue=(\w+) event=([1-3]) sound=(\d+)", released, re.M)
        allowed = {"snd_taunt", "snd_gloat"} if args.mind_resist == "reborn" else {"snd_confuse"}
        if (not voice or voice[2] not in allowed or int(voice[4]) <= 0
                or not marker or "JEDI_MIND_RESIST" in protected
                or any("MIND_RESULT energy=80 owner=0 until=0 pose=BOTH_MINDTRICK1" not in segment
                       for segment in (protected, released))):
            raise RuntimeError(f"Missing Mind Trick resistance: {voice}, {log[log.rfind('MIND_RESULT'):][:100]}")
        print(voice[0], "energy=80 owner=0 until=0")
        return
    if args.ranged_aggression:
        floor = re.findall(r"^RANGED_FLOOR actor=(\w+) sweep=([\d.]+)", log, re.M)
        support = re.search(r"^RANGED_SUPPORT fraction=([\d.]+) normalZ=([\d.]+)", log, re.M)
        if ({actor for actor, fraction in floor if 0 < float(fraction) < 1} != {"patroller", "player1", "rifleman"}
                or not support or not 0 < float(support[1]) < 1 or float(support[2]) < 0.7):
            raise RuntimeError(f"Invalid ranged actor placement: {floor}, {support}")
        rows = re.findall(r"^JEDI_ROAM t=(\d+) actor=patroller opponent=player1 weapon=3 reach=(-?\d+) attackUntil=(\d+) delta=(\d+) aggression=(\d+)", log, re.M)
        if not any(int(reach) < 256 and int(until) < int(tick) and delta == "2"
                   for tick, reach, until, delta, aggression in rows):
            raise RuntimeError(f"Missing close-range aggression against the player's E-11: {rows}")
        npc = re.findall(r"^JEDI_ROAM t=(\d+) actor=patroller opponent=rifleman weapon=3 reach=(-?\d+) attackUntil=(\d+) delta=(\d+)", log, re.M)
        examples = {(int(until) >= int(tick), int(delta)) for tick, reach, until, delta in npc
                    if int(reach) < 256 and int(until) > 0}
        if examples != {(True, 1), (False, 2)}:
            raise RuntimeError(f"Missing NPC aggression before or after the E-11 shot deadline: {npc}")
        print(f"Player {rows}, NPC {npc}")
        return
    if args.ambush_danger:
        rows = re.findall(r"^AMBUSH_DANGER waiting=(\d*) player=([01]) delay=(\d*) hp=(\d+)", log, re.M)
        danger = re.search(r"^JEDI_AMBUSH_DANGER t=(\d+) actor=test_ambush owner=player1 event=(\d+) age=(\d+)", log, re.M)
        drop = re.search(r"^DUEL_REQUEST t=(\d+) actor=test_ambush .*clip=BOTH_CEILING_DROP$", log, re.M)
        if (len(rows) != 2 or not rows[0][0] or rows[0][1] != "0" or rows[1][0] or not rows[1][2]
                or rows[0][3] != rows[1][3] or "JKX_PLAYER_SABER_THROW rank=3" not in log
                or "JKX_DUELIST test_ambush BOTH_CEILING_DROP " not in log or not danger or not drop
                or danger[1] != drop[1] or int(danger[3]) > 200 or not 500 <= int(rows[1][2]) - int(danger[1]) <= 2500):
            raise RuntimeError(f"Ambush danger release failed: {rows}")
        anger = re.findall(r"^JEDI_AMBUSH_ANGER t=(\d+) actor=test_ambush event=[123] sound=\d+ until=(\d+)", log, re.M)
        if anger != [(drop[1], str(int(drop[1]) + 1000))]:
            raise RuntimeError(f"Expected the drop and personal voice request on the same tick: {anger}")
        print(rows, danger[0], drop[0])
        return
    if args.follow_alert_save:
        rows = re.findall(r"^FOLLOW_ALERT acquired=([01]) id=(\d*)", log, re.M)
        shots = re.findall(r"^WEAPON_CUE actor=player1 weapon=weapon_e11", log, re.M)
        if rows != [("0", ""), ("0", ""), ("1", "0"), ("0", "")] or len(shots) != 1:
            raise RuntimeError(f"Unexpected restored muzzle alert: {rows}, {len(shots)} shots")
        print(rows, "one E-11 shot across both reloads")
        return
    if args.follow_bolt or args.follow_npc_bolt:
        rows = re.findall(r"^FOLLOW_ALERT acquired=([01]) id=(\d*)", log, re.M)
        sight = re.search(r"^JEDI_FOLLOW_ALERT actor=listener id=(\d+) sense=sight radius=512.0 position=([-\d.]+) ([-\d.]+) ([-\d.]+)", log, re.M)
        shooter = "shooter" if args.follow_npc_bolt else "player1"
        impact = re.search(rf"^JK2_BOLT_IMPACT t=\d+ owner={shooter} collision=1 ", log, re.M)
        if (not sight or rows != [("0", ""), ("1", sight[1])]
                or (not args.follow_npc_bolt and int(sight[1]) < 2)
                or not impact or sight.start() >= impact.start()
                or not 660 < float(sight[2]) < 980 or abs(float(sight[3]) + 1220) > 40
                or "JKX_DUELIST_BOLT_ALERT listener" in log):
            raise RuntimeError(f"Follower failed to detect passing E-11 bolt: {rows}, {sight}")
        print(rows, sight[0])
        return
    if args.follow_impact:
        rows = re.findall(r"^FOLLOW_ALERT acquired=([01]) id=(\d*)", log, re.M)
        sound = re.search(r"^JEDI_FOLLOW_ALERT actor=listener id=(\d+) sense=sound radius=256.0 position=([-\d.]+) ([-\d.]+) ([-\d.]+)", log, re.M)
        impact = re.search(r"^JK2_BOLT_IMPACT t=\d+ owner=player1 collision=1 position=([-\d.]+) ([-\d.]+) ([-\d.]+)", log, re.M)
        if (not sound or not impact or rows != [("0", ""), ("1", sound[1])] or int(sound[1]) < 2
                or sound.groups()[1:] != impact.groups() or "JKX_DUELIST_BOLT_ALERT listener" in log):
            raise RuntimeError(f"Follower failed to hear E-11 impact: {rows}, {sound}")
        print(rows, sound[0])
        return
    if args.follow_alert:
        rows = re.findall(r"^FOLLOW_ALERT acquired=([01]) id=(\d*) delay=(\d*)", log, re.M)
        decision = re.search(r"^JEDI_FOLLOW_ENEMY t=(\d+) actor=listener opponent=player1 source=alert until=(\d+)", log, re.M)
        if (len(rows) != 3 or any(row[:2] != ("0", "") for row in rows[:2]) or rows[2][0] != "1"
                or not rows[2][1] or not rows[2][2] or not decision
                or not 500 <= int(rows[2][2]) - int(decision[1]) <= 1000
                or not 3000 <= int(decision[2]) - int(decision[1]) <= 10000):
            raise RuntimeError(f"Unexpected muzzle alert acquisition: {rows}, {decision}")
        print(rows, decision[0])
        return
    if args.follow_player_outgoing:
        rows = re.findall(r"^OUTGOING weapon=(\w+) jedi=(\d+) shooter=(\d+) opponent=(\d*)", log, re.M)
        if (len(rows) != 4 or any(row[0] != "weapon_saber" for row in rows) or rows[0][3] or not rows[1][3] or
                int(rows[1][1]) >= int(rows[0][1]) or not int(rows[1][2]) > int(rows[2][2]) > int(rows[3][2]) or
                rows[1][3] != rows[2][3] or not rows[3][3] or rows[2][3] == rows[3][3]):
            raise RuntimeError(f"Wrong outgoing target priority: {rows}")
        print(rows)
        return
    if args.saber_shield:
        rows = re.findall(r"^SABER_ARMOR def=(\w+) initial=(\d+) hp=(\d+) shield=(\d+)", log, re.M)
        for style in range(1, 4):
            hits = [(int(armor), int(hp), int(shield)) for name, armor, hp, shield in rows
                    if name == f"damage_saber_{style}"]
            if len(hits) != 3:
                raise RuntimeError(f"Missing saber shield impacts for style {style}: {hits}")
            damage = 100 - hits[0][1]
            saved = math.ceil(damage * 0.4)
            if damage <= 1 or hits != [(0, 100-damage, 0), (50, 100-damage+saved, 50-saved), (100, 100, 100-damage)]:
                raise RuntimeError(f"Incorrect shield absorption for style {style}: {hits}")
            print(f"style {style}: {hits}")
        for actor in ("PLAYER", "JEDI"):
            if not re.search(rf"^MILD_{actor} hp=1\s*$", log, re.M):
                raise RuntimeError(f"Mild saber damage failed to leave the {actor} alive at one health")
        return
    if args.idle_blade:
        contact = log.partition("IDLE_CONTACT_BEGIN length=")[2]
        hits = re.findall(r"^JKX_DUELIST_HIT player1 idle_receiver (\d+) t=(\d+) damage=(\d+) .*move=(\d+)", contact, re.M)
        finals = re.findall(r"^IDLE_CONTACT_END hp=(\d+)\s*$", contact, re.M)
        reborn = contact.partition("IDLE_CONTACT_END hp=1")[2].partition("IDLE_CONTACT_BEGIN length=")[2]
        if not re.search(r"^SABER_PLAYER_SWEEP .*move=1 .*baseDamage=0.00 .*victims=1 ", reborn, re.M):
            raise RuntimeError("The idle blade never reached the Reborn's posed body")
        if not hits or any(move != "1" for _, _, _, move in hits) or finals != ["1", "180"]:
            raise RuntimeError(f"Idle enemy contacts or one-health floor missing: {hits}")
        print(f"Held idle contacts (remaining health, tick, damage, move): {hits}")
        print(f"Final stormtrooper and Reborn health: {finals}")
        return
    if args.follow_player_shield:
        rows = re.findall(r"^SHIELD_TARGET hp=(\d+) shield=(\d+) opponent=(\d*) escort=([01])", log, re.M)
        if (len(rows) != 4 or rows[0][1:] != ("100", "", "0") or rows[1][0] != rows[0][0] or
                int(rows[1][1]) >= 100 or rows[1][2:] != ("", "0") or rows[2][1:] != ("50", "", "0") or
                int(rows[3][0]) >= int(rows[2][0]) or int(rows[3][1]) >= 50 or not rows[3][2] or rows[3][3] != "1" or
                not re.search(r"JEDI_FOLLOW_ENEMY .*actor=escort opponent=rear_target source=leader", log)):
            raise RuntimeError(f"Incorrect target selection across shield absorption: {rows}")
        print(rows)
        return
    if args.follow_player_priority:
        rows = re.findall(r"^PLAYER_PRIORITY hp=(\d+) opponent=(\d+)", log, re.M)
        if (len(rows) != 3 or not int(rows[0][0]) > int(rows[1][0]) > int(rows[2][0]) or
                rows[0][1] == rows[1][1] or rows[1][1] != rows[2][1]):
            raise RuntimeError(f"Wrong player target priority: {rows}")
        print(rows)
        return
    if args.follow_player_hit or args.follow_player_hurt:
        rows = re.findall(r"^PLAYER_RELAY playerHP=(\d+) targetHP=(\d+) empty=(\d) assigned=(\d)", log, re.M)
        victim = 0 if args.follow_player_hurt else 1
        decision = re.search(r"JEDI_FOLLOW_ENEMY .*actor=escort opponent=rear_target source=leader", log)
        if (len(rows) != 2 or rows[0][2:] != ("1", "0") or rows[1][2:] != ("0", "1") or
                int(rows[0][victim]) <= int(rows[1][victim]) or not decision):
            raise RuntimeError(f"Missing player damage target inheritance: {rows}")
        print(rows, decision[0])
        return
    if args.follow_enemy or args.follow_sight:
        rows = re.findall(r"^FOLLOW_RELAY guideSelf=(\d) guideHostile=(\d) escortEmpty=(\d) escortHostile=(\d)", log, re.M)
        if (len(rows) != 3 or rows[0] != ("0", "0", "1", "0") or
                rows[1][1:] != ("0", "1", "0") or "FOLLOW_FRIENDLY_ASSIGNED 1" not in log):
            raise RuntimeError(f"Friendly assignment setup or rejection failed: {rows}")
        if args.follow_sight:
            visible = re.search(r"JEDI_FOLLOW_ENEMY .*actor=escort opponent=visible_opponent source=sight", log)
            if rows[-1] != ("0", "1", "0", "0") or not visible:
                raise RuntimeError(f"Sight failed to take priority over the leader: {rows}")
            print(rows, visible[0])
            return
        decision = re.search(r"JEDI_FOLLOW_ENEMY t=(\d+) actor=escort opponent=rear_target source=leader until=(\d+)", log)
        if (rows[-1] != ("0", "1", "0", "1") or not decision or
                not 3000 <= int(decision[2]) - int(decision[1]) <= 10000):
            raise RuntimeError(f"Unexpected leader enemy relay: {rows}, {decision}")
        print(rows, decision[0])
        return
    if args.follow_defaults:
        sample = re.search(r"^FOLLOW_DEFAULTS .*", log, re.M)
        if not sample or sample[0].strip() != "FOLLOW_DEFAULTS player=1 cinematic=1 escort=1 hostile=1":
            raise RuntimeError(f"Unexpected initial leaders: {sample[0] if sample else 'missing'}")
        print(sample[0])
        return
    if follow_obstacle:
        routes = dict(re.findall(r"^JEDI_FOLLOW_ROUTE t=(\d+) actor=follower command=\d+ guideGoal=1 blocked=1 "
                                 r"unreachable=0 start=.*? guide=(.*?) waypoint=.*$", log, re.M))
        for tick, dest, jumped in re.findall(r"^JEDI_FOLLOW_BLOCKED t=(\d+) actor=follower dest=(.*?) jumped=([01]) routeEnd=", log, re.M):
            if tick in routes and math.dist(tuple(map(float, dest.split())), tuple(map(float, routes[tick].split()))) > 1:
                print(f"Follower retried route waypoint {dest} at {tick}, guide {routes[tick]}, jump accepted={jumped}")
                return
        failures = re.findall(r"^aiMoveToEntity: name=follower target=player1 route=unreachable fromArea=(\d+) toArea=(\d+)$",
                              log, re.M)
        raise RuntimeError(f"No distinct blocked route waypoint was retried. Unreachable route attempts: {len(failures)}, "
                           f"area pairs: {sorted(set(failures))}")
    if args.follow_ledge or args.follow_no_acrobatics or args.follow_rim or args.follow_turn:
        rows = re.findall(r"^FOLLOW_SAMPLE actor=(.*?) leader=(.*?) enemy=([01])", log, re.M)
        if len(rows) != 2 or any(row[2] != "0" for row in rows):
            raise RuntimeError(f"Invalid follow samples: {rows}")
        start, end = (float(row[0].split()[2]) for row in rows)
        leader_z = float(rows[1][1].split()[2])
        jumped = "JEDI_FOLLOW_JUMP" in log
        if abs(leader_z - start - 80) > 1 or jumped == args.follow_no_acrobatics:
            raise RuntimeError(f"Unexpected follow decision: {rows}, jump={jumped}")
        facing = re.findall(r"^JEDI_FOLLOW_FACING t=\d+ actor=follower ideal=([-\d.]+) goalYaw=([-\d.]+)", log, re.M)
        if bool(facing) != jumped or any(abs(math.remainder(float(ideal) - float(goal), 360)) > 0.1
                                        for ideal, goal in facing):
            raise RuntimeError(f"Unexpected mid-jump facing: {facing}")
        if args.follow_turn:
            after = log.partition("FOLLOW_GUIDE_MOVED")[2]
            samples = re.findall(r"^JEDI_FOLLOW_FACING .*?goalYaw=([-\d.]+) yaw=([-\d.]+)", after, re.M)
            if len(samples) < 2 or not any(abs(math.remainder(float(yaw) - float(samples[0][1]), 360)) > 5
                                          for _, yaw in samples[1:]):
                raise RuntimeError(f"Follower did not turn in flight after the guide moved: {samples}")
            print(f"Moving guide: {samples}")
        grounded = re.findall(r"^DUEL_STATE .*actor=follower .*grounded=1 z=(-?[\d.]+)", log, re.M)
        if args.follow_rim:
            contacts = re.findall(r"^FOLLOW_CONTACT .*", log, re.M)
            if not any("leader=1 normal=0 1 0" in line for line in contacts):
                raise RuntimeError("Follower did not strike the stationary leader at the rim")
            print(contacts[0])
        if not args.follow_no_acrobatics and (abs(end - leader_z) > 1 or
                                 not any(abs(float(z) - leader_z) <= 1 for z in grounded)):
            raise RuntimeError(f"Follower failed to land at leader elevation: {rows}")
        print(rows)
        return
    if victory_case:
        rows = re.findall(r"^VICTORY_RESULT hp=(-?\d+) target=(\d*) blade=(\d+) until=(\d*)", log, re.M)
        decisions = re.findall(r"^JEDI_GLOAT t=(\d+) actor=victor victim=victim aggression=(\d+) until=(\d+) goal=(\S+)", log, re.M)
        if args.gloat_script:
            before, marker, after = log.partition("VICTORY_SCRIPT start")
            if (not marker or len(rows) != 2 or not rows[0][1] or rows[1][1] or
                    not re.search(r"^JEDI_GLOAT .* goal=victim$", before, re.M) or
                    "VICTORY_SCRIPT busy=1" not in after or re.search(r"^JEDI_(GLOAT|VICTORY) ", after, re.M)):
                raise RuntimeError(f"Script failed to interrupt the victory approach: {rows} {decisions[:1]}")
            print(f"Script took over from the corpse approach: {rows}")
            return
        if args.gloat_save:
            if (len(rows) != 3 or not rows[0][1] or int(rows[0][0]) >= 0 or rows[0][2] != "0" or
                    rows[1] != rows[0] or rows[2] != (rows[0][0], "", "0", rows[0][3]) or
                    "VICTORY_MARK after" not in log or "VICTORY_RESTORED 1" not in log or
                    "JEDI_VICTORY " in log.partition("VICTORY_MARK after")[2]):
                raise RuntimeError(f"Victory failed to resume after load: {rows}")
            print(rows)
            return
        if args.gloat_retarget:
            if (len(rows) != 2 or not rows[0][1] or rows[1][1] or "VICTORY_RETARGET 1" not in log or
                    not re.search(r"DUEL_RECHECK .*previous=victim selected=survivor", log)):
                raise RuntimeError(f"Failed to reacquire during victory: {rows}")
            print(rows)
            return
        if not args.gloat:
            if ("VICTORY_ENEMY 1 blade=1" not in log or len(rows) != 2 or
                    any(int(row[0]) > 0 or row[1] for row in rows) or decisions or "JEDI_VICTORY " in log):
                raise RuntimeError(f"Unexpected victory behavior: {rows} {decisions[:1]}")
            print(rows)
            return
        if ("VICTORY_ENEMY 1 blade=1" not in log or len(rows) != 2 or int(rows[0][0]) > 0 or
                not rows[0][1] or rows[-1][1:3] != ("", "0") or
                not any(goal == "victim" for _, _, _, goal in decisions) or
                not any(int(until) - int(time) == 10000 for time, _, until, _ in decisions)):
            raise RuntimeError(f"Victory behavior differed: {rows}, first/last decisions {decisions[:1]} {decisions[-1:]}")
        calls = re.findall(r"^JEDI_VICTORY t=(\d+) actor=victor event=([123]) sound=(\d+) until=(\d+)", log, re.M)
        if len(calls) != 1:
            raise RuntimeError(f"Expected one victory call after shutdown: {calls}")
        tick, variant, duration, until = map(int, calls[0])
        switch = re.findall(r"^JEDI_BLADE_SOUND t=(\d+) actor=victor active=0 cue=sound/jk2/weapons/saber/enemy_saber_off\.wav duration=(\d+)$", log, re.M)
        with wave.open(str(root / ".install/jkx/sound/jk2/weapons/saber/enemy_saber_off.wav")) as sample:
            switch_ms = round(1000 * sample.getnframes() / sample.getframerate())
        if len(switch) != 1 or int(switch[0][0]) != tick or abs(int(switch[0][1]) - switch_ms) > 1:
            raise RuntimeError(f"Expected Tavion's {switch_ms} ms shutdown cue at {tick}, saw {switch}")
        sample = root / f".install/jkx/sound/jk2/chars/tavion/misc/victory{variant}.wav"
        with wave.open(str(sample)) as voice:
            expected = round(1000 * voice.getnframes() / voice.getframerate())
        if abs(duration - expected) > 1 or until != tick + 3000:
            raise RuntimeError(f"Victory sample or speech deadline differed: {calls[0]}, expected {expected} ms")
        print(f"Tavion played {sample.name} at {tick} ms for {duration} ms")
        print(rows, decisions[:1], decisions[-1:])
        return
    if args.cloak_save:
        before, after = re.split(r"(?m)^SHADOW_REWIND\s*$", log)
        states_pattern = r"^SHADOW_STATE ([01]) (-?\d+) (\d+)"
        before_states = re.findall(states_pattern, before, re.M)
        after_states = re.findall(states_pattern, after, re.M)
        if len(before_states) != 5 or len(after_states) != 3 or before_states[-2:] != after_states[:2]:
            raise RuntimeError(f"Cloak state, health or transition deadline differed across reload: {before_states}, {after_states}")
        recloak = r"^JEDI_CLOAK t=(\d+) actor=shadow_one active=1 duration=2000 sound=(\d+)"
        original = re.findall(recloak, before, re.M)
        restored = re.findall(recloak, after, re.M)
        poses = re.findall(r"^JEDI_PAIN_POSE t=(\d+) actor=shadow_one selected=(BOTH_PAIN[23]) until=(\d+)", before, re.M)
        if len(poses) != 1 or not restored:
            raise RuntimeError(f"Missing saber pain selection or restored cloak: {poses}, {restored}")
        tick, clip, deadline = poses[0]
        # Both retail clips have 19 frames at 20 Hz; duration spans 18 frame intervals.
        decisions = re.findall(r"^JEDI_BEHAVIOR t=(\d+) actor=shadow_one ", after, re.M)
        first_eligible = next((t for t in decisions if int(t) > int(deadline)), None)
        if int(deadline) - int(tick) != 900 or restored[0][0] != first_eligible:
            raise RuntimeError(f"{clip} deadline {deadline} or recovery tick {restored[0][0]} differed")
        transitions = re.findall(r"^JEDI_CLOAK t=\d+ actor=shadow_one active=([01]) ", after, re.M)
        if (not original or restored != original[-1:] or transitions != ["1", "0"] or
                [state[0] for state in after_states] != ["0", "1", "0"] or int(after_states[-1][1]) > 0):
            raise RuntimeError(f"Recloak tick or sound replay differed: {original}, {restored}")
        print(f"Restored wounded Shadowtrooper {after_states[0]}, recloaked at {restored[0][0]} ms exactly once.")
        return
    if args.cloak:
        states = re.findall(r"^SHADOW_STATE ([01]) (-?\d+) (\d+)", log, re.M)
        changes = re.findall(r"^JEDI_CLOAK t=(\d+) actor=shadow_one active=([01]) duration=2000 sound=(\d+)", log, re.M)
        if ([row[0] for row in states] != list("101010") or
                [row[1] for row in changes] != list("01010") or
                not all(int(sound) > 0 for _, _, sound in changes) or
                [int(until) - int(time) for (_, _, until), (time, _, _) in zip(states[1:], changes)] != [2000] * 5 or
                not 0 < int(states[3][1]) < int(states[2][1]) or int(states[-1][1]) > 0):
            raise RuntimeError(f"Shadowtrooper cloak lifecycle differs: states={states} transitions={changes}")
        print(states, changes)
        return
    if args.force_crystals:
        observations = re.findall(r"^FORCE_CRYSTALS (\d+) (\d+)$", log, re.M)
        if observations != [("0", "200"), ("2", "200"), ("2", "200"), ("1", "125"), ("0", "150")]:
            raise RuntimeError(f"Unexpected crystal count and player Force in Pit: {observations}")
        print("Pit crystal count and Force:", observations)
        return
    if args.shadowtroopers:
        actors = re.findall(r"^JEDI_SHADOW (\w+) (\d+) ([123]) (\d+) (\w+) jkx/npc/\5/death$", log, re.M)
        if [(rank, hp, lightning, voice) for rank, hp, _, lightning, voice in actors] != [
                ("ltcomm", "200", "1", "shadow1"), ("lt", "200", "1", "shadow2")] * 3:
            raise RuntimeError(f"Shadowtrooper variants differ from the retail definitions: {actors}")
        print(actors)
        return
    if args.patrol_gaze:
        watch = re.search(r"JEDI_INVESTIGATE t=(\d+) actor=patroller count=1 look=player1 focus=1", log)
        if not watch or "JEDI_PATROL enemy=0" not in log:
            raise RuntimeError("Distant patrol did not focus its gaze on the watched player before investigation")
        calls = re.findall(r"^JEDI_DETECTED t=(\d+) actor=patroller event=([123]) sound=(\d+) until=(\d+)$", log, re.M)
        shader = re.search(r"^PATROL_DETECTION_SHADER jkx/npc/(\w+)/battle$", log, re.M)
        if len(calls) != 1 or not shader:
            raise RuntimeError(f"Expected one numbered detection call during patrol: {calls}")
        tick, variant, duration, until = map(int, calls[0])
        sample = root / f".install/jkx/sound/jk2/chars/{shader[1]}/misc/jdetected{variant}.wav"
        with wave.open(str(sample)) as voice:
            expected = round(1000 * voice.getnframes() / voice.getframerate())
        if tick != int(watch[1]) or until != tick + 3000 or abs(duration - expected) > 1:
            raise RuntimeError(f"Wrong detection tick, sample or speaker deadline: {calls[0]}, {expected=}")
        print(f"Patrol played {sample.name} for {duration} ms at {tick} ms")
        print("First investigation with persistent player gaze at", watch[1])
        return
    if args.patrol_targets or args.retarget:
        rows = re.findall(r"^JEDI_TARGETS player=(\d+) ally=(\d+) self=(.+?) playerpos=(.+?) allypos=(.+)$", log, re.M)
        expected = [("0", "0"), ("0", "1")]
        if args.retarget:
            expected.extend([("0", "1"), ("1", "0")])
        if [row[:2] for row in rows] != expected:
            raise RuntimeError(f"Patrol chose the wrong opponent: {rows}")
        for step, (_, _, actor, player, ally) in enumerate(rows[:2]):
            points = [tuple(map(float, point.split())) for point in (actor, player, ally)]
            player_range = math.dist(points[0], points[1])
            ally_range = math.dist(points[0], points[2])
            if min(player_range, ally_range) <= 220 or (player_range < ally_range) != (step == 0):
                raise RuntimeError(f"Patrol target fixture left the intended distance band: {rows}")
        if args.retarget:
            checks = re.findall(r"^DUEL_RECHECK t=(\d+) actor=patroller previous=patrol_ally selected=player1 until=(\d+)$", log, re.M)
            deadlines = re.findall(r"^JEDI_TARGET_DEADLINE (\d*)$", log, re.M)
            if (len(checks) != 1 or len(deadlines) != 4 or not deadlines[1]
                    or deadlines[1] != deadlines[2] or int(checks[0][0]) <= int(deadlines[1])
                    or not 1000 <= int(checks[0][1]) - int(checks[0][0]) <= 3000):
                raise RuntimeError(f"Player was not selected by a timed combat recheck: {checks}")
            print("Target change and next deadline", checks[0])
        print(rows)
        return
    if args.patrol or args.patrol_watch:
        samples = re.findall(r"^JEDI_PATROL enemy=(\d+) watch=(\d*) count=(\d*) blade=(\d*)", log, re.M)
        if len(samples) != 3 or not samples[0][1] or samples[0][0] != "0" or samples[0][2] not in ("", "0"):
            raise RuntimeError(f"Patrolling Reborn skipped the first watch interval: {samples}")
        if samples[1][0] != "0" or samples[1][2:] != ("1", "1") or samples[2][0] != "1":
            raise RuntimeError(f"Missing investigation, blade extension or close acquisition: {samples}")
        if args.patrol_watch and samples[2][2] != "3":
            raise RuntimeError(f"Stationary player acquired outside the third investigation: {samples}")
        print(samples)
        return
    if args.ambush or args.ambush_pain or args.ambush_assigned:
        samples = re.findall(r"^DUELIST_AMBUSH (.*?) waiting=(\d*) delay=(\d*) slow=(\d*) health=(\d+)", log, re.M)
        if len(samples) != 4 or not samples[0][1] or samples[1][:2] != samples[0][:2]:
            raise RuntimeError(f"Ceiling position lost or notarget ignored: {samples}")
        z = [float(sample[0].split()[2]) for sample in samples]
        if samples[2][1] or not z[3] < z[2] < z[1]:
            raise RuntimeError(f"Ambusher did not release and descend: {samples}")
        if args.ambush_pain:
            if "JEDI_AMBUSH_ANGER " in log:
                raise RuntimeError("Pain-only release entered the ambush speech branch")
            if samples[2][2] or samples[2][3] == "1" or int(samples[2][4]) >= int(samples[1][4]):
                raise RuntimeError(f"Damage failed to release the ambusher with ordinary gravity: {samples}")
            # NPC_Jedi_Pain calls NPC_Pain first. Only channels still clinging then receive the drop.
            remaining = int(args.ignore_pain)
            if not re.search(rf"^DUEL_AMBUSH_PAIN actor=test_ambush damage=[1-9]\d* legs={remaining} torso={remaining}$", log, re.M):
                raise RuntimeError("Drop did not check both channels after pain selection")
            flinch = re.search(r"^JEDI_PAIN_BIND .*actor=test_ambush .*parts=both clip=(BOTH_PAIN[23]) style=1 "
                               r"torso=\1:\d+ legs=\1:\d+ prior=BOTH_CEILING_CLING:\d+$", log, re.M)
            if bool(flinch) == args.ignore_pain:
                raise RuntimeError("Unexpected flinch from the ceiling cling")
        elif args.ambush_assigned:
            if "AMBUSH_ASSIGNED 1" not in log or samples[2][2] or samples[2][3] != "1":
                raise RuntimeError(f"Externally assigned opponent did not release the ceiling hold: {samples}")
            voice = re.findall(r"^JEDI_AMBUSH_ANGER t=(\d+) actor=test_ambush event=([123]) sound=(\d+) until=(\d+)", log, re.M)
            shader = re.search(r"^AMBUSH_ANGER_SHADER jkx/npc/(\w+)/anger$", log, re.M)
            if len(voice) != 1 or not shader:
                raise RuntimeError(f"Expected one retail anger cue on ambush release: {voice}")
            tick, variant, duration, until = map(int, voice[0])
            sample = root / f".install/jkx/sound/jk2/chars/{shader[1]}/misc/anger{variant}.wav"
            with wave.open(str(sample)) as wav:
                expected = round(1000 * wav.getnframes() / wav.getframerate())
            if until != tick + 1000 or abs(duration - expected) > 1:
                raise RuntimeError(f"Wrong ambush sound or cooldown: {voice[0]}, {expected=}")
            print(f"Ambush played {sample.name} for {duration} ms at {tick} ms")
        elif not samples[2][2] or samples[2][3] != "1":
            raise RuntimeError(f"Sight release omitted its delay or slow fall: {samples}")
        if "JKX_DUELIST test_ambush BOTH_CEILING_CLING " not in log:
            raise RuntimeError("Missing ceiling cling")
        if ("JKX_DUELIST test_ambush BOTH_CEILING_DROP " in log) != (not args.ambush_pain or args.ignore_pain):
            raise RuntimeError("Wrong ceiling drop animation after release")
        print(samples)
        return
    for name in ("test_luke", "test_override", "test_desann", "test_reborn"):
        if len(re.findall(rf"^RANGED_FLOOR actor={name} ", log, re.M)) != 3:
            raise RuntimeError(f"Missing confirmed floor placement for {name} on one or more difficulties")
    for actor, hilt in (("tavion", "reborn"), ("test_override", "reborn"), ("test_reborn", "reborn"),
                        ("test_luke", "luke"), ("test_desann", "desann")):
        stem = f"saber_hilt_{hilt}"
        receipt = f"JEDI_HILT actor={actor} definition={stem} mesh=models/jk2/{stem}.md5mesh"
        if log.splitlines().count(receipt) != 3:
            raise RuntimeError(f"Wrong saber model for {actor} on one or more difficulties")
    rows = [tuple(map(int, row)) for row in re.findall(r"(?m)^DUELIST_HEALTH (\d+) (\d+) (\d+) (\d+) (\d+)", log)]
    expected = [(300, 200, 71, 500, 40), (375, 250, 71, 625, 40), (450, 300, 71, 750, 40)]
    if rows != expected:
        raise RuntimeError(f"Expected {expected}, observed {rows}")
    print(rows)


if __name__ == "__main__":
    main()
