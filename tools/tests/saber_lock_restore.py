# Copyright (C) 2026 JKX
"""Exercise a real matched lock in Pit, including rewind and partner removal."""
import argparse
import math
from pathlib import Path
import re
import sys
import threading
from contextlib import contextmanager, nullcontext


@contextmanager
def unranked_reborn(runtime, profile):
    original = (runtime / "jkx/def/reborn.def").read_text(encoding="ascii")
    actor = re.search(r"(?ms)^entityDef reborn\s*\{.*?^\}", original)
    assert actor, "Staged Reborn declaration missing"
    definition, count = re.subn(r'(?m)^"saber_offense"\s+"\d+"\s*$', "", actor[0])
    assert count == 1
    fixture = profile / "jkx/def/test_unranked_reborn.def"
    fixture.parent.mkdir(parents=True, exist_ok=True)
    with fixture.open("x", encoding="ascii") as stream:
        stream.write(definition.replace("entityDef reborn", "entityDef test_unranked_reborn", 1))
    try:
        yield
    finally:
        fixture.unlink()


@contextmanager
def schedule_contact(cfg, log):
    """Use the uninterrupted fight to select two contacts during the same swing."""
    schedule = cfg.with_name("saber_contact_schedule.cfg")
    temp = schedule.with_suffix(".next")
    done = threading.Event()
    schedule.write_text("wait 1000\necho NO_SUSTAINED_CONTACT\n", encoding="ascii")

    def watch():
        while not done.wait(0.05):
            if not log.exists():
                continue
            text = log.read_text(errors="replace")
            if "\nSAVE_PAIR " not in text:
                continue
            before, after = text.split("\nSAVE_PAIR ", 1)
            frames = re.findall(r"^SABER_LOCK_TICK t=(\d+)", before, re.M)
            hits = re.findall(r"^JKX_DUELIST_HIT (\w+ \w+) -?\d+ t=(\d+).*? move=(\d+)$", after, re.M)
            pairs = [(a, b) for i, a in enumerate(hits) for b in hits[i + 1:] if a[0] == b[0]]
            for a, b in pairs:
                first, second = int(a[1]), int(b[1])
                if frames and a[0] == b[0] and a[2] == b[2] and 32 <= second - first <= 160:
                    wait = (first - int(frames[-1])) // 16 + 1
                    temp.write_text(f"wait {wait}\necho SAVE_CONTACT\nsaveGame saber_contact_fixture\n"
                                    f"wait {(second-first)//16+3}\necho RESUME_CONTACT\nloadGame saber_contact_fixture\nai_debugActions *\n"
                                    f"wait {(second-first)//16+3}\n", encoding="ascii")
                    temp.replace(schedule)
                    return

    thread = threading.Thread(target=watch)
    thread.start()
    try:
        yield
    finally:
        done.set()
        thread.join()
        schedule.unlink(missing_ok=True)
        temp.unlink(missing_ok=True)


def check_sweeps(trace):
    shove = re.search(r"^SABER_SHOVE_PROBE target=first velocity=([-\d.]+) ([-\d.]+) ([-\d.]+)$", trace, re.M)
    assert shove, "Luke's hilt segment did not reach the first enemy hull"
    x, y, z = map(float, shove.groups())
    assert 0 < x <= 200 and abs(y) < 0.01 and z == 0, shove[0]
    samples = re.findall(r"^SABER_PROBE_TOTAL mode=(\d) victims=(\d+) damage=([\d.]+)", trace, re.M)
    assert [int(row[1]) for row in samples] == [2, 2, 0, 2, 2, 0], samples
    assert float(samples[0][2]) == 0 and float(samples[1][2]) > 0, samples
    assert samples[1][2] == samples[3][2] == samples[4][2] and float(samples[5][2]) == 0, samples
    print("Two victims, idle contact, near miss, extending, retracting and one-unit blade:", samples)
    world = re.findall(r"^SABER_WORLD_PROBE height=(\d+) rays=(\d+)", trace, re.M)
    assert world == [("4", "3"), ("17", "3"), ("52", "6")], world
    assert re.search(r"^SABER_WORLD_PROBE height=-4 rays=[1-9]\d* wristBlocked=1 victims=0$", trace, re.M)
    exposed = re.findall(r"^SABER_EXPOSED_PROBE height=(-?\d+) length=([.\d]+) impact=(\d)$", trace, re.M)
    assert ("-4", "0.100", "0") in exposed and ("52", "48.000", "0") in exposed, exposed
    guards = re.findall(r"^SABER_GUARD_PROBE mode=(\d+) fraction=([.\d]+) tipTravel=([.\d]+)", trace, re.M)
    # The guard starts at eight units. A two-unit hull reaches it after six
    # of the extrapolated ray's 32 units. Each later radial step shortens the arc again.
    fraction = 6 / 32
    travel = 16 * fraction
    short_tip = round(travel + 6 * math.sin(math.pi / 2 * fraction), 2)
    long_tip = round(travel + 48 * math.sin(math.pi / 2 * fraction ** 4), 2)
    expected = [(0, fraction, travel), (1, fraction, travel), (2, 1, 16),
                (3, fraction, short_tip), (4, fraction, long_tip)]
    assert [(int(i), float(f), float(t)) for i, f, t in guards] == expected, guards
    print("Base interception, intermediate interception and near miss:", guards)
    distances = re.findall(r"^SABER_GUARD_DISTANCE gap=(\S+) ordinary=(\d) realistic=(\d) crossing=(\d)$", trace, re.M)
    assert distances == [("6.00", "1", "1", "1"), ("6.01", "1", "0", "1"), ("9.00", "1", "0", "1"),
                         ("10.00", "0", "0", "1"), ("35.00", "0", "0", "1"), ("36.00", "0", "0", "0")], distances
    print("Held blade distances (units, ordinary, realistic, swept realistic):", distances)
    lengths = re.findall(r"^SABER_GUARD_LENGTH old=(\d+) current=(\d+) hit=(\d) reverse=(\d)$", trace, re.M)
    assert lengths == [("8", "8", "0", "0"), ("8", "32", "1", "1"), ("32", "8", "0", "0"),
                       ("32", "32", "1", "1")], lengths
    print("Held guard crossing at 24 units, tested in both actor orders:", lengths)
    arcs = re.findall(r"^SABER_ARC_PROBE .*? rays=(\d+)$", trace, re.M)
    assert list(map(int, arcs)) == [6, 18, 18, 18, 18, 6, 18, 6], arcs
    print("Quarter-turn samples by move, pose and time scale:", arcs)
    print("Floor-clipped and clear sweep ray counts:", world)


def check_falling_hilt(falling, tick, end_time):
    original, restored = re.split(r"(?m)^FALLING_RELOAD\s*$", falling)
    original = re.split(r"(?m)^FALLING_ORIGINAL\s*$", original)[1]
    restored = re.split(r"(?m)^END_FALLING_RELOAD\s*$", restored)[0]
    observations = re.compile(
        r"^(?:SABER_FLIGHT_AXIS|DUEL_CATCH_CHECK|DUEL_SABER_CATCH|JKX_DUELIST_HIT) .+$", re.M)
    flight = observations.findall(original)
    replay = observations.findall(restored)
    assert flight == replay, next(((x, y) for x, y in zip(flight, replay) if x != y),
                                  (len(flight), len(replay)))
    poses = re.findall(r"^SABER_FLIGHT_AXIS t=(\d+) .*? position=(.+)$", original, re.M)
    assert poses and int(tick) < int(poses[0][0]) < end_time
    assert len({position for _, position in poses}) > 1
    assert any(row.startswith("DUEL_CATCH_CHECK ") and row.endswith("broken=0") for row in flight)
    assert sum(row.startswith("DUEL_SABER_CATCH ") for row in flight) == 1
    assert any(row.startswith("JKX_DUELIST_HIT ") for row in flight)
    print(f"Mid-flight save reproduced {len(flight)} ordered hilt and damage observations.")


def check_grounded_follow(falling):
    section = falling.split("POST_FIGHT_FOLLOW ", 1)[1].split("END_FOLLOW ", 1)[0]
    samples = re.findall(r"^FOLLOW_AFTER_LOCK player=(.+?) floor=([.\d]+) luke=(.+?) leader=1 enemy=0$", section, re.M)
    assert len(samples) == 2, samples
    distances = []
    for guide, support, follower in samples:
        assert float(support) < 1.0, samples
        distances.append(math.dist(list(map(float, guide.split()[:2])),
                                   list(map(float, follower.split()[:2]))))
    assert samples[0][0] == samples[1][0] and distances[0] > 96 >= distances[1], samples
    print(f"After combat Luke approached the grounded player from {distances[0]:.1f} to {distances[1]:.1f} units.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--pose-break", action="store_true", help="interrupt a paired torso pose and check both fighters")
    mode.add_argument("--partner-removal", nargs="?", const="overhead", choices=("overhead", "circular"),
                      help="remove either partner during the selected lock and check the survivor across reload")
    mode.add_argument("--team-entry", action="store_true", help="check lock eligibility against a hostile teammate and an opposing Jedi")
    mode.add_argument("--backstab-entry", action="store_true", help="check lock entry against the actual torso backstab on either participant")
    mode.add_argument("--sweep-only", action="store_true", help="run the posed contact and world-clipping probes independently in Pit")
    mode.add_argument("--definition-restore", action="store_true", help="reload Pit after reversing two actor declaration indices")
    mode.add_argument("--lock-only", choices=("tavion", "reborn", "desann"), help="compare the complete original and restored contest independently of subsequent body contacts")
    parser.add_argument("--rng-offset", type=int, help="advance the game RNG before the controlled lock (clockwise disarm defaults to 3)")
    parser.add_argument("--scan-finishers", action="store_true", help="list grounded lock outcomes at 16 RNG offsets")
    parser.add_argument("--expect-finisher", choices=("hand", "disarm"))
    parser.add_argument("--grounded-follow", action="store_true", help="follow the grounded player after the Reborn loses the lock")
    parser.add_argument("--clockwise-disarm", action="store_true", help="start Luke's diagonal cut and check the losing Reborn's broken-parry recovery")
    parser.add_argument("--hide-limb", action="store_true", help="verify the lethal hand finisher with dismemberment disabled")
    parser.add_argument("--next-enemy", action="store_true", help="give Luke a second opponent immediately after the hand finisher")
    parser.add_argument("--lock-push", action="store_true", help="use two civilian-rank duelists on easy to exercise the late rank-three Push decision")
    parser.add_argument("--class-strength", action="store_true", help="check a Reborn-class variant using Luke's definition")
    parser.add_argument("--unranked", action="store_true", help="omit the Reborn's saber offense key")
    parser.add_argument("--boss-threshold", action="store_true", help="replay a boss-class lock at 50 and 51 health")
    args = parser.parse_args()
    if args.rng_offset is None:
        args.rng_offset = 3 if args.clockwise_disarm and not args.scan_finishers else 0
    if args.scan_finishers and (not (args.clockwise_disarm or args.expect_finisher == "hand") or args.rng_offset):
        parser.error("--scan-finishers requires a hand or clockwise disarm fixture and starts at RNG offset zero")
    if args.unranked and args.lock_only != "reborn":
        parser.error("--unranked requires --lock-only reborn")
    if args.boss_threshold and (args.lock_only != "reborn" or args.expect_finisher or args.lock_push):
        parser.error("--boss-threshold requires --lock-only reborn without a forced finisher")
    if args.grounded_follow and not args.clockwise_disarm:
        parser.error("--grounded-follow requires --clockwise-disarm")
    if args.clockwise_disarm and (args.lock_only != "reborn" or args.expect_finisher != "disarm"):
        parser.error("--clockwise-disarm requires --lock-only reborn --expect-finisher disarm")
    if args.class_strength and (args.lock_only != "tavion" or args.lock_push or args.expect_finisher):
        parser.error("--class-strength requires --lock-only tavion without a forced outcome")
    if args.hide_limb and args.expect_finisher != "hand":
        parser.error("--hide-limb requires --expect-finisher hand")
    if args.next_enemy and (args.lock_only != "reborn" or args.expect_finisher != "hand"):
        parser.error("--next-enemy requires --lock-only reborn --expect-finisher hand")
    if args.lock_push and (args.lock_only != "reborn" or args.expect_finisher):
        parser.error("--lock-push requires --lock-only reborn and a contest without a finisher")
    if args.rng_offset < 0 or ((args.rng_offset or args.expect_finisher) and not args.lock_only):
        parser.error("Finisher checks and nonnegative RNG offsets require --lock-only")
    root = Path(__file__).resolve().parents[2]
    sys.path.insert(0, str(root / "tools/build"))
    from convert_kejim_campaign import native_run

    profile = root / ".tmp/jkx/test-profiles/charge-light"
    runtime = root / ".install"
    if args.definition_restore:
        declarations = profile / "jkx/def/saber_restore_order.def"
        cfg = profile / "jkx/configs/saber_restore_order.cfg"
        declarations.parent.mkdir(parents=True, exist_ok=True)
        names = ("restore_saber_first", "restore_saber_second")
        actors = ("tavion", "first", "second")
        samples = []
        declarations.touch(exist_ok=False)
        try:
            for restore in (False, True):
                order = reversed(names) if restore else names
                declarations.write_text("".join(f'entityDef {name} {{ "inherit" "tavion" }}\n' for name in order))
                commands = ["loadGame saber_definitions"] if restore else [
                    "devmap jk2/pit", "notarget", "wait 5",
                    'spawn restore_saber_first name first origin "772 -1092 -31.75"',
                    'spawn restore_saber_second name second origin "820 -1092 -31.75"', "wait 2",
                    "saveGame saber_definitions"]
                cfg.write_text("\n".join(commands + ["wait 2"] + [f"testMission {actor}" for actor in actors]) + "\n")
                label = "saber-definitions-" + ("restore" if restore else "save")
                native_run(runtime / "jkx.exe", runtime, args.q4.resolve(), profile,
                           root / ".tmp/jkx/runtime-cache", label,
                           ["+set", "com_skipLoadingContinue", "1", "+exec", "configs/" + cfg.name], 120, visible=True)
                log = (profile / f"jkx/logs/{label}.log").read_text(errors="replace")
                definitions = {actor: (name, int(index)) for actor, name, index in
                               re.findall(r"^testMissionDef: name=(\w+) def=(\w+) index=(\d+)$", log, re.M)}
                assert [definitions[a][0] for a in actors] == ["tavion", *names], definitions
                samples.append(definitions)
        finally:
            declarations.unlink()
        before, after = samples
        assert before["first"][1] < before["second"][1] and after["first"][1] > after["second"][1], samples
        print("Pit actor definitions before and after fresh-process reload:", samples)
        return
    label = "pit-saber-sweep" if args.sweep_only else "pit-saber-lock-restore"
    if args.backstab_entry:
        label = "pit-saber-lock-backstab"
    if args.team_entry:
        label = "pit-saber-lock-team"
    if args.pose_break:
        label = "pit-saber-lock-interrupt"
    if args.partner_removal:
        label = "pit-saber-lock-removal"
    cfg = profile / f"jkx/configs/{label}.cfg"
    commands = (
        "devmap jk2/pit", "notarget", "setviewpos 806 -1370 144 0 90 0",
        "remove tavion", "wait 80",
        'spawn tavion name tavion origin "820 -1092 -31.75" angle 180',
        'spawn luke name luke origin "772 -1092 -31.75" angle 0',
        "wait 15", "testHitMaterials luke saberLock tavion", "wait 5",
        "echo SAVE_PAIR", "saveGame saber_pair_fixture", "wait 1000",
        "echo RESUME_PAIR", "loadGame saber_pair_fixture", "exec configs/saber_contact_schedule.cfg",
        "echo INTERRUPT_PAIR", "loadGame saber_pair_fixture", "wait 2", "remove tavion",
        "waitMsec 800", "echo REENGAGE",
        'spawn tavion name tavion origin "845 -1092 -8" angle 180',
        "waitMsec 6500", "echo PAIR_DONE",
        "loadGame saber_pair_fixture", "wait 2", "testMission call holdPartner",
        "echo HELD_SCRIPT", "wait 18", "echo END_SCRIPT",
        "loadGame saber_pair_fixture", "wait 2", "testMission call killPartner",
        "echo KILLED_PARTNER", "wait 8", "remove tavion", "wait 2",
        'spawn tavion name replacement origin "845 -1092 -8" angle 180',
        "wait 420", "echo AFTER_DEATH",
    )
    probes = (
        "devmap jk2/pit", "notarget",
        "remove tavion", "wait 3",
        'spawn tavion name first origin "820 -1092 -8" angle 180',
        'spawn tavion name second origin "858 -1092 -8" angle 180',
        'spawn luke name luke origin "770 -1092 -8" angle 0',
        "wait 8", "testHitMaterials luke saberPass first second",
    )
    commands = probes if args.sweep_only else commands + probes
    if args.sweep_only:
        commands += ("remove first", "remove second", "remove luke", "wait 3", "testMission call positionShoveTarget", "wait 16")
        for npc in ("tavion", "desann"):
            commands += (f'spawn {npc} name opponent origin "748 -1092 -31.75" angle 0 ignoreEnemies 1',
                         "wait 4", f"echo PLAYER_SHOVE_{npc}", "testHitMaterials opponent saberPass player1 opponent",
                         "echo END_PLAYER_SHOVE", "remove opponent", "wait 3")
        commands += ("notarget", 'spawn desann name boss origin "758 -1092 -31.75" angle 0',
                     "wait 2", "testMission call beginBossExchange", "wait 300", "echo END_BOSS_EXCHANGE")

    if not args.lock_only:
        commands = tuple(item for line in commands for item in
                         ((line, "ai_debugActions *") if line == "wait 15" or line.startswith("loadGame ") else (line,)))
    if args.lock_only:
        end = commands.index("echo RESUME_PAIR") + 2
        commands = tuple(line if line == "remove tavion" else line.replace("tavion", args.lock_only)
                         for line in commands[:end]) + ("wait 1000", "echo PAIR_DONE")
        if args.unranked:
            commands = tuple(line.replace("spawn reborn ", "spawn test_unranked_reborn ", 1)
                             if line.startswith("spawn reborn ") else line for line in commands)
        if args.clockwise_disarm:
            commands = tuple(line + " BOTH_A1_TL_BR" if line == "testHitMaterials luke saberLock reborn" else line
                             for line in commands)
            commands += ("echo RECOIL_CONTROL", "loadGame saber_pair_fixture", "ai_debugActions *",
                         "testMission call leaveAfterDisarm", "wait 600", "echo END_RECOIL_CONTROL",
                         "loadGame saber_pair_fixture", "ai_debugActions *", "testMission call surviveAfterDisarm",
                         "wait 1000", "echo END_CONTESTED_RECOVERY",
                         "loadGame saber_pair_fixture", "ai_debugActions *", "testMission call surviveAfterDisarm",
                         "wait $ saber_falling_wait",
                         "saveGame saber_falling_fixture", "echo FALLING_ORIGINAL", "wait 360",
                         "echo FALLING_RELOAD", "loadGame saber_falling_fixture", "ai_debugActions *", "wait 360",
                         "echo END_FALLING_RELOAD")
        if args.grounded_follow:
            commands += ("loadGame saber_pair_fixture", "echo POST_FIGHT_FOLLOW",
                         "testMission call observePostFight", "wait 2500",
                         "wait 2", "echo END_FOLLOW")
        if args.boss_threshold:
            commands = tuple(line + " npc_class tavion" if line.startswith("spawn reborn ") else line
                             for line in commands)
            save = commands.index("echo SAVE_PAIR")
            commands = commands[:save] + ("testMission call setEligibleHealth", "wait 1") + commands[save:]
            commands += ("echo BOSS_CONTROL", "loadGame saber_pair_fixture", "testMission call setProtectedHealth",
                         "wait 450", "echo CONTROL_DONE")
            commands = tuple("wait 450" if line == "wait 1000" else line for line in commands)
        if args.class_strength:
            commands = tuple(line + " npc_class reborn saber_offense 1" if line.startswith("spawn luke ") else line
                             for line in commands)
        if args.lock_push:
            commands = tuple(
                line + " npc_rank civilian force_push_level 3" if line.startswith("spawn reborn ") else
                line + " npc_rank civilian force_push_level 0" if line.startswith("spawn luke ") else line
                for line in commands)
        if args.expect_finisher or args.lock_push:
            spawn_done = commands.index("wait 15")
            reload_done = commands.index("loadGame saber_pair_fixture") + 1
            commands = (commands[:spawn_done] + ("ai_debugActions *",) + commands[spawn_done:reload_done]
                        + ("ai_debugActions *",) + commands[reload_done:])
        if args.rng_offset:
            start = commands.index("wait 15") + 1
            commands = commands[:start] + ("testMission call advanceLockRandom",) + commands[start:]
        if args.next_enemy:
            start = commands.index("saveGame saber_pair_fixture")
            commands = commands[:start] + ("testMission call watchFinisher",) + commands[start:]
            commands = tuple("wait 450" if line == "wait 1000" else line for line in commands)
        if args.expect_finisher == "hand" and not args.hide_limb:
            after_save = commands.index("saveGame saber_pair_fixture") + 1
            commands = (commands[:after_save] + ("set saber_hand_wait 0", "testMission call timeHandSave")
                        + commands[after_save:] + ("echo HAND_CHECKPOINT", "loadGame saber_pair_fixture", "wait $ saber_hand_wait",
                        "saveGame saber_hand_fixture", "wait 8", "saveGame saber_hand_sample",
                        "loadGame saber_hand_fixture", "wait 8", "saveGame saber_hand_sample", "wait 2"))
            if args.next_enemy:
                commands += ("wait 180",)
    if args.backstab_entry:
        attempt = "testHitMaterials luke saberLock tavion"
        commands = commands[:commands.index(attempt)] + (
            "testMission call stabLuke", "wait 1", attempt,
            "testMission call stabTavion", "wait 1", attempt,
            "wait 64", attempt, "wait 1", attempt, "wait 5")
    if args.team_entry:
        commands = ["devmap jk2/pit", "remove tavion", "give all", "testWeaponScope weapon_saber", "wait 100"]
        for name in ("luke", "tavion"):
            commands.extend(["testMission call positionPlayer", "wait 5",
                             f'spawn {name} name opponent origin "800 -1168 -31.75" angle 270 locked_enemy 1',
                             "wait 6", "testMission call targetPlayer", "wait 1",
                             "testHitMaterials player1 saberLock opponent", "remove opponent", "wait 5"])
    if args.pose_break:
        commands = list(commands[:commands.index("echo SAVE_PAIR")]) + ["saveGame saber_pose_fixture"]
        for case in ("Neither", "Luke", "Tavion", "Both"):
            commands.extend(["loadGame saber_pose_fixture", "wait 2", f"testMission call replacePose{case}", "wait 8"])
    if args.partner_removal:
        commands = list(commands[:commands.index("echo SAVE_PAIR")]) + ["saveGame saber_pair_fixture"]
        if args.partner_removal == "circular":
            commands[commands.index("testHitMaterials luke saberLock tavion")] += " BOTH_A1_TL_BR"
        for removed, x, yaw in (("tavion", 845, 180), ("luke", 745, 0)):
            commands += ["loadGame saber_pair_fixture", "wait 2", f"echo REMOVE_{removed}", f"remove {removed}",
                         "wait 8", "saveGame saber_unpaired_fixture", "loadGame saber_unpaired_fixture",
                         "wait 8", f"echo REPLACE_{removed}",
                         f'spawn {removed} name {removed} origin "{x} -1092 -8" angle {yaw}',
                         "wait 2", "testMission call faceReplacement", "wait 420", "echo END_REPLACEMENT"]
    if args.lock_only:
        start = commands.index("echo SAVE_PAIR")
        commands = commands[:start] + ("testMission call checkSpectatorFloor",
                                       'screenshot "screenshots/pit-lock-placement.png"') + commands[start:]
    if args.scan_finishers:
        start = commands.index("wait 15") + 1
        attack = commands[start]
        assert attack.startswith("testHitMaterials luke saberLock")
        commands = list(commands[:start]) + ["saveGame saber_before_contest"]
        for offset in range(16):
            commands.extend(["loadGame saber_before_contest", f"echo OFFSET_{offset}",
                             f"testMission call advanceLockRandom{offset}", attack])
            if args.clockwise_disarm:
                commands.append("testMission call surviveAfterDisarm")
            commands.append("wait 500" if args.clockwise_disarm else "wait 240")
    if args.next_enemy or args.clockwise_disarm:
        if args.scan_finishers:
            attempt = commands.index("saveGame saber_before_contest")
        else:
            attempt = next(i for i, line in enumerate(commands) if line.startswith("testHitMaterials luke saberLock reborn"))
        commands = list(commands)
        commands[attempt:attempt] = ["testMission call faceLockOpponent", "wait 2"]
    cfg.write_text("\n".join(commands) + "\n", encoding="ascii")
    (profile / f"{label}-process.log").unlink(missing_ok=True)
    log = profile / f"jkx/logs/{label}.log"
    log.unlink(missing_ok=True)
    script = profile / "jkx/maps/jk2/pit.script"
    script.parent.mkdir(parents=True, exist_ok=True)
    with script.open("x", encoding="ascii") as stream:
        stream.write('void holdPartner() { $luke.scriptedAnim("BOTH_STAND1", 0, 1, 0); }\n'
                     'void killPartner() { $tavion.kill(); }\n')
        if args.next_enemy or args.clockwise_disarm:
            stream.write("void faceLockOpponent() {\n")
            if args.clockwise_disarm:
                stream.write("""
    $luke.setEnemy($reborn);
    $reborn.setEnemy($luke);
""")
            stream.write("""
    vector origin = $reborn.getOrigin();
    $luke.setOrigin(origin - '48 0 0');
    $luke.setAngles('0 0 0');
    $reborn.setAngles('0 180 0');
""")
            if args.clockwise_disarm:
                stream.write('    $luke.setKey("saber_active", "1");\n    $reborn.setKey("saber_active", "1");\n')
            stream.write("}\n")
        if args.sweep_only:
            stream.write("void beginBossExchange() { $boss.setEnemy($player1); }\n")
            stream.write("void positionShoveTarget() { $player1.setOrigin('800 -1092 -31.75'); }\n")
        if args.lock_only:
            stream.write("""
void checkSpectatorFloor() {
    vector p = $player1.getOrigin();
    float fraction = sys.trace(p + '0 0 4', p - '0 0 4', $player1.getMins(), $player1.getMaxs(), 1, $player1);
    sys.println("SPECTATOR_FLOOR fraction=" + fraction + " origin=" + p);
}
""")
        if args.partner_removal:
            stream.write("void faceReplacement() { $luke.setEnemy($tavion); $tavion.setEnemy($luke); }\n")
        if args.pose_break:
            for case, hurt in (("Neither", ()), ("Luke", ("luke",)), ("Tavion", ("tavion",)), ("Both", ("luke", "tavion"))):
                stream.write(f"void replacePose{case}() {{\n")
                for actor in hurt:
                    ignore = "tavion" if actor == "luke" else "luke"
                    stream.write(f"sys.radiusDamage(${actor}.getOrigin() + '0 0 25', $world, $world, ${ignore}, \"damage_saber_1\", 5);\n")
                if not hurt:
                    stream.write('$luke.playAnim(1, "BOTH_STAND2");\n')
                stream.write("}\n")
        if args.team_entry:
            stream.write("void positionPlayer() { $player1.setOrigin('800 -1220 -31.75'); $player1.setViewAngles('0 90 0'); }\n"
                         "void targetPlayer() { $opponent.setEnemy($player1); "
                         'sys.println("LOCK_TARGET_PLAYER " + ($opponent.getEnemy() == $player1)); }\n')
        if args.backstab_entry:
            stream.write('void stabLuke() { $luke.playAnim(1, "BOTH_A2_STABBACK1"); $luke.stopThinking(); }\n'
                         'void stabTavion() { $luke.playAnim(1, "BOTH_STAND2"); $tavion.playAnim(1, "BOTH_A2_STABBACK1"); $tavion.stopThinking(); }\n')
        if args.boss_threshold:
            stream.write("void setEligibleHealth() { $reborn.setHealth(50); }\n"
                         "void setProtectedHealth() { $reborn.setHealth(51); }\n")
        if args.grounded_follow:
            stream.write("""
void reportFollow() {
    vector p = $player1.getOrigin();
    float supportFraction = sys.trace(p, p - '0 0 2', $player1.getMins(), $player1.getMaxs(), 1, $player1);
    sys.println("FOLLOW_AFTER_LOCK player=" + p + " floor=" + supportFraction + " luke=" + $luke.getOrigin() +
                " leader=" + ($luke.getLeader() == $player1) + " enemy=" + ($luke.getEnemy() != $null_entity));
}
void observePostFight() {
    float deadline = sys.getTime() + 30;
    while ($luke.getEnemy() != $null_entity && sys.getTime() < deadline) { sys.waitFrame(); }
    reportFollow();
    sys.wait(7.2);
    reportFollow();
}
""")
        if args.clockwise_disarm:
            stream.write("""
void waitForDisarm() {
    float deadline = sys.getTime() + 10;
    while (!$reborn.getIntKey("saberReturningUnlit") && sys.getTime() < deadline) { sys.waitFrame(); }
}
void leaveAfterDisarm() {
    waitForDisarm();
    if (!$reborn.getIntKey("saberReturningUnlit")) { return; }
    $luke.remove();
    // Catch the ascending hilt on a shelf above the owner's standing hull.
    vector shelf = $reborn.getVectorKey("npc_saber_position");
    vector feet = $reborn.getOrigin();
    vector hull = $reborn.getMaxs();
    shelf_z = feet_z + hull_z + 20;
    float deadline = sys.getTime() + 1;
    vector hilt = $reborn.getVectorKey("npc_saber_position");
    while (hilt_z < shelf_z + 12 && sys.getTime() < deadline) {
        sys.waitFrame();
        hilt = $reborn.getVectorKey("npc_saber_position");
    }
    if (hilt_z < shelf_z + 12) { return; }
    sys.setSpawnArg("origin", shelf);
    sys.setSpawnArg("mins", "-32 -32 -4");
    sys.setSpawnArg("maxs", "32 32 0");
    sys.setSpawnArg("solid", "1");
    entity ledge = sys.spawn("func_static");
    ledge.setContents(1);
}
void surviveAfterDisarm() {
    float contestStartTime = sys.getTime();
    waitForDisarm();
    if (!$reborn.getIntKey("saberReturningUnlit")) { return; }
    $reborn.setHealth(500);
    sys.setcvar("saber_falling_wait", (sys.getTime() - contestStartTime) / 0.016 + 5);
    // A narrow approach keeps Luke's attack strafe within reach of the unarmed actor.
    vector position = $luke.getOrigin();
    entity firstRail;
    entity secondRail;
    float side;
    for (side = -1; side <= 1; side += 2) {
        sys.setSpawnArg("mins", "-48 -4 0");
        sys.setSpawnArg("maxs", "48 4 80");
        sys.setSpawnArg("origin", position + '0 32 0' * side);
        sys.setSpawnArg("solid", "1");
        entity rail = sys.spawn("func_static");
        rail.setContents(1);
        if (side < 0) { firstRail = rail; } else { secondRail = rail; }
    }
    while ($reborn.getHealth() == 500 && sys.getTime() < contestStartTime + 10) { sys.waitFrame(); }
    firstRail.remove();
    secondRail.remove();
}
""")
        if args.scan_finishers:
            for offset in range(16):
                stream.write(f"void advanceLockRandom{offset}() {{ float i; for (i = 0; i < {offset}; i++) "
                             "{ sys.random(1); } }\n")
        elif args.rng_offset:
            stream.write(f"void advanceLockRandom() {{ float i; for (i = 0; i < {args.rng_offset}; i++) "
                         "{ sys.random(1); } }\n")
        if args.expect_finisher == "hand" and not args.hide_limb:
            # The saved pair fixes both actors and their RNG. On a separate playback
            # save the severed hand just after the observed defeat, while it still exists.
            stream.write(f"""
void timeHandSave() {{
    float handWaitStart = sys.getTime();
    while ($luke.getHealth() > 0 && ${args.lock_only}.getHealth() > 0 && sys.getTime() < handWaitStart + 10) {{ sys.waitFrame(); }}
    sys.setcvar("saber_hand_wait", (sys.getTime() - handWaitStart) / 0.016 + 4);
}}
""")
        if args.next_enemy:
            stream.write("""
void watchFinisher() {
    while ($reborn.getHealth() > 0) { sys.waitFrame(); }
    vector column = $reborn.getOrigin() + '32 0 0';
    float fraction = sys.trace(column + '0 0 48', column - '0 0 96',
                               $reborn.getMins(), $reborn.getMaxs(), 273, $reborn);
    vector landing = sys.getTraceEndPos();
    vector normal = sys.getTraceNormal();
    if (fraction <= 0 || fraction >= 1 || normal_z <= 0.7) { return; }
    sys.setSpawnArg("origin", landing + '0 0 0.25');
    sys.setSpawnArg("name", "second");
    sys.setSpawnArg("cinematic", "1");
    entity replacement = sys.spawn("reborn");
    $luke.setEnemy(replacement);
    sys.println("FINISHER_TARGET t=" + sys.getTime() + " acquired=" + ($luke.getEnemy() == replacement));
}
""")
    try:
        with (unranked_reborn(runtime, profile) if args.unranked else nullcontext(),
              nullcontext() if args.lock_only or args.sweep_only or args.backstab_entry or args.team_entry or args.pose_break or args.partner_removal else schedule_contact(cfg, log)):
            native_run(runtime / "jkx.exe", runtime, args.q4.resolve(), profile,
                       root / ".tmp/jkx/runtime-cache", label,
                       ["+set", "g_dismemberment", "0" if args.hide_limb else "3", "+set", "g_skill", "0" if args.lock_push else "1", "+set", "com_fixedTic", "1", "+set", "developer", "1",
                        "+set", "d_saberBattleLog", "1", "+set", "r_mode", "-1",
                        "+set", "r_windowWidth", "1920", "+set", "r_windowHeight", "1080",
                        "+set", "com_skipLoadingContinue", "1", "+set", "d_ai", "2", "+exec", "configs/" + cfg.name],
                       240 if args.grounded_follow or args.scan_finishers else 120, visible=True)
    finally:
        script.unlink()
    text = (profile / f"jkx/logs/{label}.log").read_text(errors="replace")
    if args.scan_finishers:
        cases = re.split(r"(?m)^OFFSET_(\d+)\s*$", text)[1:]
        assert len(cases) == 32, len(cases)
        for offset, case in zip(cases[::2], cases[1::2]):
            assert "TEST_SABER_LOCK entered=1" in case, offset
            finish = re.search(r"^SABER_LOCK_FINISH .+$", case, re.M)
            catch = re.search(r"^DUEL_SABER_CATCH t=(\d+) actor=reborn$", case, re.M)
            hits = re.findall(r"^JKX_DUELIST_HIT luke reborn .*?t=(\d+)", case, re.M)
            print(offset, finish[0] if finish else "no finisher observed",
                  "catch", catch[1] if catch else "-", "incoming hits", ",".join(hits))
        return
    if args.lock_only:
        support = re.search(r"^SPECTATOR_FLOOR fraction=([.\d]+) origin=(.+)$", text, re.M)
        assert support and 0 < float(support[1]) < 1, "Spectator feet did not settle at the Pit floor"
        print(support[0])
    if args.partner_removal:
        assert "TEST_SABER_LOCK entered=1" in text
        entry = re.search(r"^SABER_LOCK time=\d+ actors=luke,tavion clips=(\w+),(\w+)", text, re.M)
        assert entry, "Missing initial lock poses"
        poses = dict(zip(("luke", "tavion"), entry.groups(), strict=True))
        expected = ("BOTH_CWCIRCLELOCK", "BOTH_CCWCIRCLELOCK") if args.partner_removal == "circular" else (
            "BOTH_BF2LOCK", "BOTH_BF1LOCK")
        assert entry.groups() == expected, entry.groups()
        releases = {"BOTH_BF2LOCK": "BOTH_A3_T__B_", "BOTH_BF1LOCK": "BOTH_K1_S1_T_",
                    "BOTH_CWCIRCLELOCK": "BOTH_CWCIRCLEBREAK", "BOTH_CCWCIRCLELOCK": "BOTH_CCWCIRCLEBREAK"}
        for removed, survivor in (("tavion", "luke"), ("luke", "tavion")):
            before, fight = text.split(f"REMOVE_{removed} ", 1)[1].split(f"REPLACE_{removed} ", 1)
            fight = fight.split("END_REPLACEMENT ", 1)[0]
            ends = re.findall(rf"^SABER_LOCK_INTERRUPTED t=(\d+) actor={survivor} .*?linked=0 ", before, re.M)
            assert len(ends) == 1 and "SABER_UNLOCK " not in before, (removed, ends)
            assert "SABER_LOCK_TICK " not in before.split("SABER_LOCK_INTERRUPTED ", 1)[1]
            release = re.findall(rf"^SABER_LOCK_ORPHAN t=(\d+) actor={survivor} clip=(\w+) move=\d+ end=(\d+)",
                                 before, re.M)
            assert len(release) == 1, (survivor, release)
            start, clip, end = release[0]
            assert start == ends[0] and clip == releases[poses[survivor]] and int(end) > int(start), release
            poses_during_release = [(int(t), torso, legs) for t, torso, legs in re.findall(
                rf"^SABER_POSE t=(\d+) actor={survivor} .*?torso=(\w+) .*?legs=(\w+)", before + fight, re.M)
                                    if int(start) <= int(t) < int(end)]
            assert poses_during_release and all(torso == legs == clip for _, torso, legs in poses_during_release)
            assert [t for t, _, _ in poses_during_release] == list(range(int(start), int(end), 16))
            attacks = re.findall(rf"^SABER_BIND actor={survivor} .*?clip=(BOTH_A\w+) .*?start=(\d+)", fight, re.M)
            assert attacks and int(attacks[0][1]) >= int(end), (survivor, attacks, end)
            print(f"{survivor} left the missing-partner lock at {ends[0]} ms and started {attacks[0]} after reload.")
        return
    if args.pose_break:
        assert "TEST_SABER_LOCK entered=1" in text
        for case, result, winner in (("Neither", 2, "none"), ("Luke", 0, "tavion"), ("Tavion", 0, "luke"), ("Both", 1, "none")):
            section = text.split("testMission: call=replacePose" + case, 1)[1].split("testMission: call=replacePose", 1)[0]
            hurt = re.findall(r"^JEDI_PAIN_BIND .*?actor=(\w+).*?clip=BOTH_PAIN\d+", section, re.M)
            expected = {"Neither": [], "Luke": ["luke"], "Tavion": ["tavion"], "Both": ["luke", "tavion"]}
            assert sorted(hurt) == expected[case], (case, hurt)
            matches = re.findall(r"^SABER_UNLOCK .*?result=(\d+) .*?winner=(\w+) strength=(\d+)$", section, re.M)
            assert matches == [(str(result), winner, "0")], (case, matches)
            print(f"Pose replaced, pain on {case}: result={result} winner={winner}")
        return
    if args.team_entry:
        entries = re.findall(r"^TEST_SABER_LOCK entered=(\d)", text, re.M)
        assert text.count("LOCK_TARGET_PLAYER 1") == 2, entries
        assert entries == ["0", "1"], entries
        print("Hostile Luke and hostile Tavion lock entries against the player:", entries)
        return
    if args.backstab_entry:
        entries = re.findall(r"^TEST_SABER_LOCK entered=(\d)", text, re.M)
        assert entries == ["0", "0", "0", "1"], entries
        blocked = re.findall(r"^SABER_LOCK_BACKSTAB actor=(\w+) remaining=(\d+)", text, re.M)
        assert [actor for actor, _ in blocked] == ["luke", "tavion", "tavion"], blocked
        assert all(int(remaining) > 300 for _, remaining in blocked), blocked
        alignment = re.search(r"^SABER_LOCK_ALIGN t=(\d+) actors=luke,tavion ", text, re.M)
        assert alignment, entries
        tick = int(alignment[1])
        pose = re.search(rf"^SABER_POSE t={tick} actor=tavion .*?torso=BOTH_A2_STABBACK1 .*?end=(\d+)", text, re.M)
        assert pose, f"Missing backstab on the accepted lock tick {tick}"
        remaining = int(pose[1]) - tick
        assert 0 < remaining <= 300 < int(blocked[-1][1]), (blocked, remaining)
        print(f"Backstab blocked lock at {blocked[-1][1]} ms remaining and admitted it at {remaining} ms.")
        return
    if args.sweep_only:
        check_sweeps(text.split("PLAYER_SHOVE_tavion ", 1)[0])
        cases = dict(re.findall(r"^PLAYER_SHOVE_(tavion|desann)\s*$(.*?)^END_PLAYER_SHOVE", text, re.M | re.S))
        for npc in ("tavion", "desann"):
            assert "SABER_PROBE_TOTAL mode=0" in cases[npc], f"Missing {npc} probe"
        guard = re.search(r"^SABER_HILT_PLAYER_GUARD .* owner=opponent target=player1 fraction=([.\d]+)$", cases["tavion"], re.M)
        assert guard and 0 < float(guard[1]) < 1, "Tavion's control must reach the player hull"
        assert "SABER_SHOVE_PROBE" not in cases["tavion"], "Tavion could shove the player"
        push = re.search(r"^SABER_SHOVE_PROBE target=player1 velocity=([-\d.]+) ([-\d.]+) ([-\d.]+)$", cases["desann"], re.M)
        assert push and 0 < float(push[1]) <= 200 and abs(float(push[2])) < 0.1 and float(push[3]) == 0, push
        print("Player hull shove: Tavion rejected, Desann accepted with velocity delta", *push.groups())
        assert "END_BOSS_EXCHANGE" in text
        impulses = re.findall(r"^SABER_HILT_SHOVE t=(\d+) owner=boss target=player1 velocityDelta=(.*)$", text, re.M)
        print("Desann shoves during the live exchange:", impulses)
        return
    assert "TEST_SABER_LOCK entered=1" in text
    before, after = re.split(r"(?m)^RESUME_PAIR\s*$", text)
    if args.clockwise_disarm:
        after, recovery = re.split(r"(?m)^RECOIL_CONTROL\s*$", after)
        recovery, contested = re.split(r"(?m)^END_RECOIL_CONTROL\s*$", recovery)
        contested, falling = re.split(r"(?m)^END_CONTESTED_RECOVERY\s*$", contested)
    hand_replay = ""
    if args.expect_finisher == "hand" and not args.hide_limb:
        after, hand_replay = re.split(r"(?m)^HAND_CHECKPOINT\s*$", after)
    if args.boss_threshold:
        after, control = re.split(r"(?m)^BOSS_CONTROL\s*$", after)
        finishes = re.compile(r"^SABER_LOCK_FINISH .*?victor=luke loser=reborn outcome=(hand|disarm) applied=1 ", re.M)
        releases = re.compile(r"^SABER_UNLOCK time=(\d+) actors=reborn,luke result=0 frame=(-?\d+) winner=luke strength=(\d+)$", re.M)
        expected = releases.search(after)
        assert expected and releases.search(control) and expected.groups() == releases.search(control).groups()
        for segment, health in ((after, 50), (control, 51)):
            assert re.search(rf"^SABER_LOCK_TICK t={expected[1]} actor=reborn peer=luke .* hp={health},", segment, re.M)
        # Before the last five seconds retail skips the Push draw. Replay the
        # recorded idRandom input against both possible AI_Jedi pressure rules.
        requests = re.findall(r"^SABER_LOCK_INPUT t=(\d+) actor=reborn held=(\d) request=(\d) seed=(-?\d+)$",
                              after.split("SABER_UNLOCK", 1)[0], re.M)
        deadline = int(re.search(r"^SABER_LOCK_TICK .*? end=(\d+) hp=", after, re.M)[1])
        distinguish = 0
        for tick, held, request, seed in requests:
            if deadline - int(tick) < 5000:
                continue
            fraction = ((69069 * int(seed) + 1) & 0x7fff) / 32768
            tavion_tap = held == "0" and fraction * 7 >= 4
            civilian_tap = held == "0" and fraction * 5 >= 4
            assert int(request) == int(tavion_tap), (tick, seed, request)
            distinguish += tavion_tap != civilian_tap
        assert distinguish, "No input distinguished Tavion pressure from the civilian rank rule"
        print(f"{distinguish} lock inputs distinguished the authored class from civilian pressure")
        assert finishes.findall(after) == finishes.findall(before) and len(finishes.findall(after)) == 1
        assert "SABER_LOCK_FINISH " not in control.split("CONTROL_DONE")[0]
        print(f"Luke won both at {expected[1]} ms with strength {expected[3]}: "
              f"{finishes.search(after)[1]} at 50 health, no finisher at 51")
    interrupted = ""
    if not args.lock_only:
        after, interrupted = re.split(r"(?m)^INTERRUPT_PAIR\s*$", after)
    if args.lock_only:
        aligned = re.search(rf"^SABER_LOCK_ALIGN t=\d+ actors=luke,{args.lock_only} ideal=([.\d]+) "
                            r"actual=([.\d]+) pitch=([-.\d]+),([-.\d]+)$", before, re.M)
        assert aligned, "Missing controlled lock placement"
        # Retail NPC scale percentages and standing heights on this flat Pit floor.
        scale = {"tavion": 0, "reborn": 0.94, "desann": 1.35}[args.lock_only]
        expected = (48 if args.clockwise_disarm else 32) + (8 * (3**0.5 * scale - 1) if scale else 0)
        pitch = -17.5 if args.lock_only == "desann" else 0
        ideal, actual, first, second = map(float, aligned.groups())
        assert abs(ideal - expected) < 0.002, aligned[0]
        assert abs(first - pitch) < 0.5 and abs(second + first) < 0.01, aligned[0]
        if args.lock_only == "tavion":
            # The hull faces remain axial while the actors can approach diagonally.
            # Measure the separation on the contacted face, using both pre-trace origins.
            _, marker, approach = before[:aligned.start()].rpartition("SABER_LOCK_TRAVEL actor=tavion ")
            assert marker and "obstruction=luke" in approach, approach
            start = re.search(r"SABER_LOCK_HULL actor=tavion start=(.+?) mins=", approach)
            peer = re.search(r"SABER_LOCK_BLOCKER actor=luke origin=(.+?) mins=", approach)
            plane = re.search(r"SABER_LOCK_CONTACT .*? normal=(.+)$", approach, re.M)
            assert start and peer and plane, approach
            delta = [a - b for a, b in zip(map(float, start[1].split()), map(float, peer[1].split()), strict=True)]
            normal = tuple(map(float, plane[1].split()))
            assert normal in ((1, 0, 0), (-1, 0, 0), (0, 1, 0), (0, -1, 0)), plane[0]
            separation = actual * sum(d * n for d, n in zip(delta, normal, strict=True)) / math.hypot(*delta)
            assert abs(separation - 32.125) < 0.002, (separation, aligned[0])
        else:
            assert abs(actual - ideal) < 0.3, aligned[0]
        print(aligned[0])
    continued = re.split(r"(?m)^SAVE_PAIR\s*$", before)[1]
    outcome = "SABER_LOCK_PUSH" if args.lock_push else "SABER_UNLOCK"
    if args.lock_only == "desann":
        resolution = re.search(r"^(SABER_UNLOCK|SABER_LOCK_PUSH) ", continued, re.M)
        assert resolution, "Neither a contest result nor a lock-breaking Push was observed"
        outcome = resolution[1]
    for pattern in (r"^SABER_LOCK_TICK .+$", rf"^{outcome} .+$"):
        uninterrupted = re.search(pattern, continued, re.M)
        restored = re.search(pattern, after, re.M)
        assert uninterrupted and restored and uninterrupted[0] == restored[0], (uninterrupted, restored)
        print(restored[0])
    if args.lock_only:
        if args.class_strength:
            draws = re.compile(r"^SABER_LOCK_STRENGTH t=(\d+) actor=luke class=reborn base=(\d+) strength=(\d+)$", re.M)
            original = draws.findall(continued.split("SABER_UNLOCK", 1)[0])
            assert original and original == draws.findall(after.split("SABER_UNLOCK", 1)[0]), original
            assert all(base == "1" and strength in ("1", "2") for _, base, strength in original), original
            print(f"Reborn-class Luke: {len(original)} strength draws reproduced after reload")
        ticks = re.compile(r"^SABER_LOCK_TICK .+$", re.M)
        end = re.compile(rf"^{outcome} ", re.M)
        assert ticks.findall(end.split(continued, 1)[0]) == ticks.findall(end.split(after, 1)[0])
        inputs = re.compile(r"^SABER_LOCK_INPUT .+$", re.M)
        original_inputs = inputs.findall(end.split(continued, 1)[0])
        assert original_inputs and original_inputs == inputs.findall(end.split(after, 1)[0])
        if args.unranked:
            strength = re.compile(r"^SABER_LOCK_STRENGTH t=(\d+) actor=reborn class=\S+ base=(\d+) strength=(\d+)$", re.M)
            rolls = strength.findall(continued)
            assert rolls and rolls == strength.findall(after), rolls
            assert all(base == "0" and value in ("0", "1") for _, base, value in rolls), rolls
            print(f"Unranked Reborn: {len(rolls)} lock presses at base zero matched after reload.")
        voices = re.compile(r"^SABER_LOCK_(?:EXERT|REACTION) .+$", re.M)
        original_voices = voices.findall(end.split(continued, 1)[0])
        assert original_voices == voices.findall(end.split(after, 1)[0]), original_voices
        if original_voices:
            print("Mid-lock voice decisions matched across restore:", len(original_voices))
        if outcome == "SABER_UNLOCK":
            release = re.search(r"^SABER_RELEASE t=(\d+) actor=(\S+) result=(\d+) initiator=0 ", continued, re.M)
            assert release, "Missing losing-side release"
            if args.lock_only == "tavion" and not args.class_strength:
                endings = re.findall(rf"^SABER_RELEASE t={release[1]} actor=(luke|tavion) .*?clipEnd=(\d+)", continued, re.M)
                assert {actor for actor, _ in endings} == {"luke", "tavion"}
                last = max(int(t) for _, t in endings)
                pattern = re.compile(r"^SABER_POSE t=(\d+) actor=(luke|tavion) (.+)$", re.M)
                poses = [[(int(t), actor, row) for t, actor, row in pattern.findall(trace) if int(t) <= last]
                         for trace in (continued, after)]
                assert poses[0] == poses[1], "Blade or animation diverged during lock or release"
                for actor, clip_end in endings:
                    assert any(who == actor and 0 <= int(clip_end) - t < 16 for t, who, _ in poses[0])
                print(f"{len(poses[0])} complete fighter poses matched through release animations ending at {last} ms")
            loss = re.compile(rf"^SABER_LOCK_LOSS_VOICE t={release[1]} actor={release[2]} .+$", re.M)
            cues = loss.findall(continued)
            assert cues == loss.findall(after), (cues, loss.findall(after))
            if release[3] in ("0", "1"):  # Victory or draw
                assert len(cues) == 1, cues
                print(cues[0])
            else:
                assert not cues, "Stalemate should play both jump voices"
        if args.lock_push:
            pattern = re.compile(r"^SABER_LOCK_PUSH t=(\d+) actor=reborn peer=luke remaining=(\d+) cast=1$", re.M)
            for trace in (continued, after):
                push = pattern.search(trace)
                assert push and 500 < int(push[2]) < 5000, push
                assert "SABER_UNLOCK " not in trace[:push.start()]
                assert re.search(rf"^DUEL_FORCE_START t={push[1]} actor=reborn power=force_push_level ", trace, re.M)
                for actor in ("luke", "reborn"):
                    assert re.search(rf"^SABER_BIND actor={actor} .*clip=BOTH_A", trace[push.end():], re.M), actor
            reaction = re.compile(rf"^JEDI_(?:LOCK_PUSH_DEFENSE|THROW_RESIST|THROW_VELOCITY) t={push[1]} actor=luke .+$", re.M)
            recorded = reaction.findall(continued)
            assert recorded and recorded == reaction.findall(after), (recorded, reaction.findall(after))
            print("Rank-three Push released both actors at the same frame after reload.")
            return
        if args.expect_finisher:
            finish = re.compile(r"^SABER_LOCK_FINISH .+$", re.M)
            events = finish.findall(continued)
            assert len(events) == 1 and events == finish.findall(after), (events, finish.findall(after))
            assert f"outcome={args.expect_finisher} applied=1 " in events[0], events
            if args.expect_finisher == "hand":
                if args.hide_limb:
                    assert "SABER_HAND_DETACH" not in text and "clip=BOTH_RIGHTHANDCHOPPEDOFF" in events[0]
                    print("The hand finisher was lethal with dismemberment disabled and the body stayed intact.")
                    return
                loser = re.escape(re.search(r" loser=(\w+)", events[0])[1])
                parts = re.compile(rf"^SABER_HAND_DETACH actor={loser} .+$", re.M)
                launch = re.compile(rf"^SABER_LIMB_LAUNCH actor={loser} part=_hand speed=200\.00 pitch=([-\d.]+) yaw=([-\d.]+)$", re.M)
                spins = launch.findall(continued)
                assert len(spins) == 1 and spins == launch.findall(after) == launch.findall(hand_replay), spins
                assert abs(float(spins[0][0])) <= 300 and abs(float(spins[0][1])) <= 800, spins
                assert len(parts.findall(continued)) == 1 and parts.findall(continued) == parts.findall(after)
                pose = re.search(r"joints=(\d+) .*poseError=([\d.]+) hilt=(\d+)", parts.search(continued)[0])
                assert pose and int(pose[1]) > 0 and float(pose[2]) < 0.01 and int(pose[3]) == 1, pose
                assert parts.findall(hand_replay) == parts.findall(continued), "Hand checkpoint replay diverged"
                saved = re.search(r"^SABER_HAND_SAVE (wrist=\S+_wrist\.md5mesh origin=.+)$", hand_replay, re.M)
                restored_part = re.search(r"^SABER_HAND_RESTORE (.+)$", hand_replay, re.M)
                assert saved and restored_part and saved[1] == restored_part[1], (saved, restored_part)
                samples = re.findall(r"^SABER_HAND_SAVE (wrist=.+)$", hand_replay, re.M)
                assert len(samples) == 3 and samples[1] != samples[0] and samples[1] == samples[2], samples
                print(saved[0], restored_part[0], "After eight frames: " + samples[2], sep="\n")
                assert int(re.search(r" hp=(-?\d+)", events[0])[1]) <= 0, events
                assert "clip=BOTH_RIGHTHANDCHOPPEDOFF" in events[0], events
                if args.next_enemy:
                    for trace in (continued, after):
                        release = re.search(r"^SABER_RELEASE t=(\d+) actor=luke result=0 initiator=1 clipEnd=(\d+)", trace, re.M)
                        acquired = re.search(r"^FINISHER_TARGET t=([\d.]+) acquired=1$", trace, re.M)
                        assert release and acquired, "Luke must win and acquire the second opponent"
                        end = int(release[2])
                        deadline = end + 500
                        # Retail BOTH_D1_TL___ has one frame at 30 FPS, rounded up to 34 ms.
                        assert end - int(release[1]) == 34, release[0]
                        assert int(release[1]) <= round(float(acquired[1]) * 1000) < deadline
                        busy = re.findall(r"^JEDI_LOCK_RECOVERY t=(\d+) actor=luke enemy=second busy=1 until=(\d+)$", trace, re.M)
                        assert any(end <= int(t) < deadline and int(until) == deadline for t, until in busy), busy
                        attacks = re.findall(r"^SABER_BIND actor=luke .*?clip=BOTH_(?:A|S\d).*? start=(\d+)", trace[acquired.end():], re.M)
                        assert attacks and int(attacks[0]) >= deadline, (deadline, attacks[:1])
                        assert not any(int(t) < deadline for t in re.findall(
                            r"^SABER_BIND actor=luke .*? start=(\d+)", trace[acquired.end():], re.M))
                    resumed = hand_replay[restored_part.end():]
                    resumed_busy = re.search(
                        r"^JEDI_LOCK_RECOVERY t=(\d+) actor=luke enemy=second busy=1 until=(\d+)$", resumed, re.M)
                    assert resumed_busy and end <= int(resumed_busy[1]) < deadline == int(resumed_busy[2]), resumed_busy
                    resumed_attack = re.search(r"^SABER_BIND actor=luke .*? start=(\d+)", resumed, re.M)
                    assert resumed_attack and resumed_attack[1] == attacks[0], (resumed_attack, attacks[0])
                    print(f"Second opponent acquired during recovery. Weapon ready at {deadline}, next attack at {attacks[0]}.")
            else:
                loser = re.search(r" loser=(\w+)", events[0])[1]
                tick = re.search(r" t=(\d+)", events[0])[1]
                launch = re.compile(rf"^DUEL_HELD_DISARM t={tick} actor={loser} .*velocity=(.+)$", re.M)
                for trace in (continued, after):
                    velocities = launch.findall(trace)
                    assert len(velocities) == 1 and list(map(float, velocities[0].split())) == [0, 0, 350], velocities
                if args.clockwise_disarm:
                    assert finish.findall(recovery) == events
                    release = re.compile(rf"^SABER_RELEASE t={tick} actor={loser} .*?clipEnd=(\d+)", re.M)
                    end_time = int(release.search(continued)[1])
                    for trace in (continued, after, recovery):
                        assert int(release.search(trace)[1]) == end_time
                        denied = re.findall(rf"^DUEL_CATCH_CHECK t=(\d+) actor={loser} .*?fraction=1.0000 broken=1$", trace, re.M)
                        assert any(int(tick) <= int(sample) < end_time for sample in denied)
                        catches = re.findall(rf"^DUEL_(?:SABER_CATCH|HILT_RECOVER) t=(\d+) actor={loser}\b", trace, re.M)
                        assert all(int(sample) >= end_time for sample in catches)
                    timeout = re.search(rf"^DUEL_HILT_RECOVER t=(\d+) actor={loser} settled=(\d+)$", recovery, re.M)
                    assert timeout and catches == [timeout[1]], "Expected one automatic recovery without an opponent"
                    assert 5000 < int(timeout[1]) - int(timeout[2]) <= 5016
                    print(f"Reborn lost the lock at {tick}, recoil ended at {end_time}, survivor recovered at {timeout[1]} ms.")
                    assert finish.findall(contested) == events and int(release.search(contested)[1]) == end_time
                    caught = re.search(rf"^DUEL_SABER_CATCH t=(\d+) actor={loser}$", contested, re.M)
                    assert caught and int(caught[1]) >= end_time, "Expected a survived recoil and wrist catch"
                    before_catch = contested[:caught.start()]
                    wrist = re.search(rf"^DUEL_CATCH_CHECK t={caught[1]} actor={loser} distance=([.\d]+) "
                                      r"startSolid=0 fraction=1.0000 broken=0$", before_catch, re.M)
                    assert wrist and float(wrist[1]) <= 16
                    hits = re.findall(rf"^JKX_DUELIST_HIT luke {loser} \d+ t=(\d+) damage=[1-9]", before_catch, re.M)
                    assert any(int(tick) < int(t) < end_time for t in hits), "No incoming hit during disarm recoil"
                    counter = re.search(rf"^JKX_DUELIST_HIT {loser} luke \d+ t=(\d+) damage=[1-9]", contested[caught.end():], re.M)
                    assert counter, "Rearmed NPC never hit its opponent"
                    print(f"Under attack the Reborn caught at {caught[1]} ms, then hit Luke at {counter[1]} ms.")
                    check_falling_hilt(falling, tick, end_time)
                    if args.grounded_follow:
                        check_grounded_follow(falling)
            print(events[0])
        print("Every paired frame, input and release matched across restore.")
        return
    assert "NO_SUSTAINED_CONTACT" not in after, "Uninterrupted fight supplied no same-swing pair for the mid-contact reload"
    pre_contact, replay = re.split(r"(?m)^RESUME_CONTACT\s*$", after)
    before_contact, continued_contact = re.split(r"(?m)^SAVE_CONTACT\s*$", pre_contact)
    hits = re.compile(r"^JKX_DUELIST_HIT .+$", re.M)
    previous = hits.findall(before_contact)
    next_hits = hits.findall(continued_contact)
    assert previous and next_hits and next_hits == hits.findall(replay), (previous[-1:], next_hits, hits.findall(replay))
    first_tick = re.compile(r"^SABER_POSE t=(\d+) actor=player1", re.M)
    boundary = int(first_tick.search(continued_contact)[1])
    last_hit = int(re.search(r" t=(\d+)", previous[-1])[1])
    assert 0 < boundary - last_hit <= 64, (boundary, last_hit)
    print(f"Contact reload after hit at {last_hit} ms reproduced {len(next_hits)} subsequent damage events.")
    assert "PAIR_DONE" in interrupted
    assert re.search(r"SABER_BIND actor=luke .*clip=BOTH_A", interrupted.split("REENGAGE", 1)[1])
    assert re.search(r"SABER_BIND actor=(luke|tavion) .*clip=BOTH_A", after)
    scripted = interrupted.split("\nHELD_SCRIPT ", 1)[1].split("\nEND_SCRIPT ", 1)[0]
    assert re.search(r"SABER_POSE .*actor=luke .*torso=BOTH_STAND1", scripted)
    death = interrupted.split("\nKILLED_PARTNER ", 1)[1].split("\nAFTER_DEATH ", 1)[0]
    # The scripted kill posts the native death event after the current actor tick.
    ended = re.search(r"^SABER_LOCK_INTERRUPTED .*actor=tavion .*health=0 linked=1 ", death, re.M)
    assert ended, "Partner death did not interrupt the original lock"
    surviving = death[ended.end():]
    assert re.search(r"^SABER_BIND actor=luke .*clip=BOTH_A", surviving, re.M)
    assert not re.search(r"^SABER_LOCK_TICK .*?(?:actor|peer)=tavion\b", surviving, re.M)
    check_sweeps(interrupted)
    print("Release, resumed attack and surviving partner pose verified.")


if __name__ == "__main__":
    main()
