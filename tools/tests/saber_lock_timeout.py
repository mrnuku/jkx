"""Qualify Jedi lock timeout, pressure, release and the winner's follow-up in Pit."""
import argparse
import math
from pathlib import Path
import re
import sys


def check_winner_followup(part):
    end = re.search(r"^SABER_RELEASE t=\d+ actor=first result=0 initiator=1 clipEnd=(\d+).*", part, re.M)
    assert end
    recovered = int(end[1])
    pos = re.compile(r"^testMission: name=(first|second) health=(-?\d+).*? origin=\(([^)]+)\)")
    cuts = []
    samples = {}
    tick = 0
    for line in part[end.end():].splitlines():
        pose = re.match(r"^SABER_POSE t=(\d+) actor=first .*? torso=(\S+)", line)
        if pose:
            tick = int(pose[1])
            if pose[2].startswith("BOTH_A") and tick >= recovered:
                cuts.append((tick, pose[2]))
        origin = pos.match(line)
        if origin:
            samples.setdefault(tick, {})[origin[1]] = (tuple(map(float, origin[3].split())), int(origin[2]))
    steps = [(int(t), float(reach), int(direction)) for t, reach, direction in re.findall(
        r"^DUEL_FOOTWORK t=(\d+) actor=first reach=([-\d.]+).* direction=(-?\d+)$", part, re.M)
             if int(t) >= recovered]
    assert steps and steps[0][1] <= 0 and steps[0][2] == 0, steps[:2]
    first_tick = steps[0][0]
    assert re.search(rf"^DUEL_DECIDE t={first_tick} actor=first request=1 ", part, re.M)
    assert re.search(rf"^SABER_POSE t={first_tick} actor=first .*?torso=BOTH_S\d_\S+ .*?start={first_tick} ", part, re.M)
    press = re.search(r"^DUEL_DECIDE t=(\d+) actor=first request=3 ", part[end.end():], re.M)
    assert press and cuts and first_tick <= int(press[1]) < cuts[0][0]
    advance = next(t for t, reach, direction in steps if reach > 0 and direction == 1)
    before = max(t for t in samples if t <= advance and len(samples[t]) == 2)
    stop = next((t for t, _, direction in steps if t > advance and direction != 1), advance + 500)
    after = max(t for t in samples if advance < t <= min(stop, advance + 500) and len(samples[t]) == 2)
    start, _ = samples[before]["first"]
    target, health = samples[before]["second"]
    finish, _ = samples[after]["first"]
    dx, dy = target[0] - start[0], target[1] - start[1]
    progress = ((finish[0] - start[0]) * dx + (finish[1] - start[1]) * dy) / math.hypot(dx, dy)
    assert progress > 0 and samples[after]["second"][1] < health, (before, after, progress, samples[after])
    print(f"Fencer held at {first_tick} ms, pressed at {press[1]}, swung {cuts[0][1]} at {cuts[0][0]}, "
          f"advanced {progress:.1f} units toward the opponent from {before} to {after} ms.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", required=True, type=Path)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[2]
    sys.path.insert(0, str(root / "tools/build"))
    from convert_kejim_campaign import native_run

    profile = root / ".tmp/jkx/test-profiles/charge-light"
    label = "pit-lock-timeout"
    cfg = profile / f"jkx/configs/{label}.cfg"
    commands = []
    for offense, ranked in ((1, False), (3, False), (3, True)):
        # Isolate the lock decision stream from random combat voice variants and their cooldowns.
        actor = "rebornfencer" if ranked else "reborn"
        commands.extend(("devmap jk2/pit", "notarget", "remove tavion", "wait 80",
                         f'spawn {actor} name first team 0 no_combat_talk 1 saber_offense {offense} origin "772 -1092 -31.75" angle 0',
                         f'spawn reborn name second team 1 no_combat_talk 1 saber_offense {offense} origin "820 -1092 -31.75" angle 180',
                         "wait 4", "testHitMaterials first saberLock second"))
        if offense == 3 and not ranked:
            commands.extend(('spawn reborn name observer team 0 no_combat_talk 1 origin "876 -1092 -31.75" angle 180',
                             "ai_debugActions observer"))
        if ranked:
            commands.append("ai_debugActions first")
            for _ in range(78):
                commands.extend(("wait 8", "testMission first", "testMission second"))
            commands.append("wait 1")
        else:
            commands.append("wait 625")
    cfg.write_text("\n".join(commands) + "\n", encoding="ascii")
    (profile / f"{label}-process.log").unlink(missing_ok=True)
    runtime = root / ".install"
    native_run(runtime / "openQ4-client_x64.exe", runtime, args.q4.resolve(), profile,
               root / ".tmp/jkx/runtime-cache", label,
               ["+set", "com_fixedTic", "1", "+set", "d_saberBattleLog", "1", "+set", "g_skill", "0",
                "+set", "r_mode", "-1", "+set", "r_windowWidth", "1920", "+set", "r_windowHeight", "1080",
                "+set", "com_skipLoadingContinue", "1", "+exec", "configs/" + cfg.name], 180, visible=True)
    text = (profile / f"jkx/logs/{label}.log").read_text(errors="replace")
    assert text.count("TEST_SABER_LOCK entered=1") == 3
    starts = re.findall(r"^SABER_LOCK time=(\d+) actors=first,second .*?frame=(\d+)", text, re.M)
    releases = re.findall(r"^SABER_UNLOCK time=(\d+) actors=first,second result=(\d) frame=(-?\d+)", text, re.M)
    assert len(starts) == len(releases) == 3, (starts, releases)
    for (start, frame), (end, result, final) in zip(starts[:2], releases[:2]):
        assert 9500 <= int(end) - int(start) < 9516 and result in ("1", "2") and final == frame
        print(f"Timeout at {int(end)-int(start)} ms, result {result}, held frame {frame}")
    assert [release[1] for release in releases[:2]] == ["2", "1"], releases
    assert releases[2][1] == "0", releases
    parts = text.split("TEST_SABER_LOCK entered=1")[1:]
    for part, (tick, result, _) in zip(parts, releases):
        sides = re.findall(rf"^SABER_RELEASE t={tick} actor=(first|second) result={result} initiator=(\d) "
                           r"clipEnd=(\d+) painUntil=(\d+) advantage=(\d+)$", part, re.M)
        assert len(sides) == 2, sides
        if result != "2":
            lead, loser = sorted(sides, key=lambda side: side[1], reverse=True)
            assert lead[1] == "1" and int(lead[4]) > 0 and loser[1] == "0", sides
            assert int(loser[3]) == int(loser[2]) + 500 and int(loser[2]) > int(tick), sides
            print(f"Result {result} at {tick}: {lead[0]} has advantage, {loser[0]} recovery until {loser[3]}")
        else:
            assert all(side[4] == "0" for side in sides), sides
    check_winner_followup(parts[2])
    contest = parts[1].split("SABER_UNLOCK", 1)[0]
    assert re.search(r"DUEL_STATE .*actor=observer target=second ", contest)
    assert re.search(r"^DUEL_FOOTWORK .*actor=observer .* direction=-1$", contest, re.M)
    assert not re.search(r"SABER_BIND actor=observer .*clip=BOTH_[AS][1-5]_", contest)
    print("Third Jedi acquired the locked opponent, requested retreat and started no cut during the lock.")


if __name__ == "__main__":
    main()
