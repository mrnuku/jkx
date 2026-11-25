"""Exercise a real matched lock in Pit, including rewind and partner removal."""
import argparse
from pathlib import Path
import re
import sys
import threading
from contextlib import contextmanager, nullcontext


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
                                    f"wait {(second-first)//16+3}\necho RESUME_CONTACT\nloadGame saber_contact_fixture\n"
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


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--lock-only", choices=("tavion", "reborn"), help="compare the complete original and restored contest independently of subsequent body contacts")
    parser.add_argument("--rng-offset", type=int, default=0, help="advance the game RNG before the controlled lock")
    parser.add_argument("--expect-finisher", choices=("hand", "disarm"))
    args = parser.parse_args()
    if args.rng_offset < 0 or ((args.rng_offset or args.expect_finisher) and not args.lock_only):
        parser.error("Finisher checks and nonnegative RNG offsets require --lock-only")
    root = Path(__file__).resolve().parents[2]
    sys.path.insert(0, str(root / "tools/build"))
    from convert_kejim_campaign import native_run

    profile = root / ".tmp/jkx/test-profiles/charge-light"
    runtime = root / ".install"
    label = "pit-saber-lock-restore"
    cfg = profile / f"jkx/configs/{label}.cfg"
    commands = (
        "devmap jk2/pit", "notarget", "noclip", "setviewpos 806 -1370 4 0 90 0",
        "remove tavion", "wait 80",
        'spawn tavion name tavion origin "820 -1092 -8" angle 180',
        'spawn luke name luke origin "772 -1092 -8" angle 0',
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
        'spawn tavion name tavion origin "845 -1092 -8" angle 180',
        "wait 420", "echo AFTER_DEATH", "devmap jk2/pit", "notarget",
        "remove tavion", "wait 3",
        'spawn tavion name first origin "820 -1092 -8" angle 180',
        'spawn tavion name second origin "858 -1092 -8" angle 180',
        'spawn luke name luke origin "770 -1092 -8" angle 0',
        "wait 8", "testHitMaterials luke saberPass first second",
    )
    if args.lock_only:
        end = commands.index("echo RESUME_PAIR") + 2
        commands = tuple(line if line == "remove tavion" else line.replace("tavion", args.lock_only)
                         for line in commands[:end]) + ("wait 1000", "echo PAIR_DONE")
        if args.expect_finisher:
            spawn_done = commands.index("wait 15")
            reload_done = commands.index("loadGame saber_pair_fixture") + 1
            commands = (commands[:spawn_done] + ("ai_debugActions *",) + commands[spawn_done:reload_done]
                        + ("ai_debugActions *",) + commands[reload_done:])
        if args.rng_offset:
            start = commands.index("wait 15") + 1
            commands = commands[:start] + ("testMission call advanceLockRandom",) + commands[start:]
    cfg.write_text("\n".join(commands) + "\n", encoding="ascii")
    (profile / f"{label}-process.log").unlink(missing_ok=True)
    log = profile / f"jkx/logs/{label}.log"
    log.unlink(missing_ok=True)
    script = profile / "jkx/maps/jk2/pit.script"
    script.parent.mkdir(parents=True, exist_ok=True)
    with script.open("x", encoding="ascii") as stream:
        stream.write('void holdPartner() { $luke.scriptedAnim("BOTH_STAND1", 0, 1, 0); }\n'
                     'void killPartner() { $tavion.kill(); }\n')
        if args.rng_offset:
            stream.write(f"void advanceLockRandom() {{ float i; for (i = 0; i < {args.rng_offset}; i++) "
                         "{ sys.random(1); } }\n")
    try:
        with nullcontext() if args.lock_only else schedule_contact(cfg, log):
            native_run(runtime / "openQ4-client_x64.exe", runtime, args.q4.resolve(), profile,
                       root / ".tmp/jkx/runtime-cache", label,
                       ["+set", "com_fixedTic", "1", "+set", "developer", "1",
                        "+set", "d_saberBattleLog", "1", "+set", "r_mode", "-1",
                        "+set", "r_windowWidth", "1920", "+set", "r_windowHeight", "1080",
                        "+set", "com_skipLoadingContinue", "1", "+exec", "configs/" + cfg.name], 120, visible=True)
    finally:
        script.unlink()
    text = (profile / f"jkx/logs/{label}.log").read_text(errors="replace")
    assert "TEST_SABER_LOCK entered=1" in text
    before, after = re.split(r"(?m)^RESUME_PAIR\s*$", text)
    interrupted = ""
    if not args.lock_only:
        after, interrupted = re.split(r"(?m)^INTERRUPT_PAIR\s*$", after)
    continued = re.split(r"(?m)^SAVE_PAIR\s*$", before)[1]
    for pattern in (r"^SABER_LOCK_TICK .+$", r"^SABER_UNLOCK .+$"):
        uninterrupted = re.search(pattern, continued, re.M)
        restored = re.search(pattern, after, re.M)
        assert uninterrupted and restored and uninterrupted[0] == restored[0], (uninterrupted, restored)
        print(restored[0])
    if args.lock_only:
        ticks = re.compile(r"^SABER_LOCK_TICK .+$", re.M)
        end = re.compile(r"^SABER_UNLOCK ", re.M)
        assert ticks.findall(end.split(continued, 1)[0]) == ticks.findall(end.split(after, 1)[0])
        if args.expect_finisher:
            finish = re.compile(r"^SABER_LOCK_FINISH .+$", re.M)
            events = finish.findall(continued)
            assert len(events) == 1 and events == finish.findall(after), (events, finish.findall(after))
            assert f"outcome={args.expect_finisher} applied=1 " in events[0], events
            if args.expect_finisher == "hand":
                assert int(re.search(r" hp=(-?\d+)", events[0])[1]) <= 0, events
                assert "clip=BOTH_RIGHTHANDCHOPPEDOFF" in events[0], events
            else:
                loser = re.search(r" loser=(\w+)", events[0])[1]
                tick = re.search(r" t=(\d+)", events[0])[1]
                launch = re.compile(rf"^DUEL_HELD_DISARM t={tick} actor={loser} .*velocity=(.+)$", re.M)
                for trace in (continued, after):
                    velocities = launch.findall(trace)
                    assert len(velocities) == 1 and list(map(float, velocities[0].split())) == [0, 0, 350], velocities
            print(events[0])
        print("Every paired frame and the winning tap matched across restore.")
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
    first_attack = re.search(r"SABER_BIND actor=luke .*clip=BOTH_A", death)
    assert first_attack and "SABER_LOCK_TICK" not in death[first_attack.start():]
    samples = re.findall(r"^SABER_PROBE_TOTAL mode=(\d) victims=(\d+) damage=([\d.]+)", interrupted, re.M)
    assert len(samples) == 3 and [int(row[1]) for row in samples] == [2, 2, 0], samples
    assert float(samples[0][2]) == 0 and float(samples[1][2]) > 0, samples
    print("Two victims, idle contact and near miss:", samples)
    print("Release, resumed attack and surviving partner pose verified.")


if __name__ == "__main__":
    main()
