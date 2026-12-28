# Copyright (C) 2026 JKX
"""Check joint continuity across SP gait loops at a fixed 16 ms tick."""
import argparse
import math
import re
import statistics
from pathlib import Path

from jkx_player_gait import PROFILE, ROOT, RUNTIME, native_run


def check(segment, gait, period, ticks, step):
    rows = re.findall(
        r"testMission: name=player1 .*?origin=\(([^)]+)\).*?"
        r"testMissionAnim: name=player1 .*?time=(\d+) .*?legsClip=(\S+) torsoClip=(\S+).*?"
        r"side=1 gait=\S+ .*?foot=\(([^)]+)\).*?side=2 gait=\S+ .*?foot=\(([^)]+)\)",
        segment, re.S)
    assert len(rows) == ticks + 25, (gait, len(rows), ticks)
    # Input expires at the tick boundary. Both channels must settle without an
    # intermediate walking clip, including the independent Bryar ready torso.
    idle = rows[-1][2:4]
    assert idle[0].startswith(("BOTH_STAND", "BOTH_SABER")), idle
    assert idle[1] == ("TORSO_WEAPONIDLE2" if gait == "BOTH_RUN1" else idle[0]), idle
    assert all(row[2:4] == idle for row in rows[ticks:]), (gait, rows[ticks][2:4], idle)
    samples = []
    for origin, time, legs, torso, left, right in rows:
        if legs != gait:
            continue
        root = list(map(float, origin.split()))
        feet = [tuple(x - y for x, y in zip(map(float, foot.split()), root)) for foot in (left, right)]
        samples.append((int(time), root, feet))
    assert samples, gait
    assert all(b[0] - a[0] == step for a, b in zip(samples, samples[1:])), gait
    samples = samples[16:]  # exclude acceleration and initial blend
    assert len(samples) * step > period * 2, gait
    assert max(s[1][2] for s in samples) - min(s[1][2] for s in samples) < 0.1, gait

    def error(lag):
        return statistics.mean(math.dist(a[2][i], b[2][i]) for a, b in zip(samples, samples[lag:]) for i in (0, 1))

    ticks = round(period / step)
    observed = min(range(ticks - 5, ticks + 6), key=error) * step
    peak = max(math.dist(a[2][i], b[2][i]) for a, b in zip(samples, samples[1:]) for i in (0, 1))
    print(gait, observed, "ms, peak joint step", round(peak, 2), flush=True)
    assert abs(observed - period) <= 8, (gait, observed, period)


def run(q4, academy, x=0):
    name = "academycycles" if academy else "kejimcycles"
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "g_autoSkipCinematics 1",
                "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1"]
    if academy:
        commands += ["set g_char_model jedi_tf", "set g_char_skin_head head_a1",
                     "set g_char_skin_torso torso_a1", "set g_char_skin_legs lower_a1",
                     "devmap jk3/yavin1b", "waitMsec 10800", "notarget",
                     'spawn func_static name floor_probe angle 0 origin "294 -4843 900" '
                     'mins "-1200 -1200 -10" maxs "1200 1700 0" solid 1']
        position = "294 -4843 990 0 90 0"
        cases = [("saber single_1", "run forward", "BOTH_RUN2", 650),
                 ("", "forward", "BOTH_WALK2", 1200),
                 ("saber single_1 single_2", "run forward", "BOTH_RUN_DUAL", 650),
                 ("saber dual_1", "run forward", "BOTH_RUN_STAFF", 700),
                 ("", "run back", "BOTH_RUNBACK2", 500)]
    else:
        commands += ["devmap jk2/kejim_post", "waitMsec 6500", "notarget"]
        position = "1712 -1780 32 0 270 0"
        cases = [("", "run forward", "BOTH_RUN2", 650), ("", "forward", "BOTH_WALK1", 1300),
                 ("", "run back", "BOTH_RUNBACK1", 500), ("testWeaponScope weapon_bryar", "run forward", "BOTH_RUN1", 650)]
    commands += ["god", "give all", "testWeaponScope weapon_saber", "pm_thirdPerson 1", "waitMsec 800"]
    # Rank two halves the simulation time needed for the same walking stride.
    # Set only the power state so both campaigns exercise their ordinary gait.
    speed = ('spawn target_setkeyval name gait_rank target player1 keyval "force_speed_level;2"\n'
             'spawn target_setkeyval name gait_speed target player1 keyval "force_speed_until;1000000"\n'
             'wait 2\ntrigger gait_rank\ntrigger gait_speed\nwait 2')
    cases.append((("saber single_1" if academy else "testWeaponScope weapon_saber") + "\n" + speed,
                  "forward", "BOTH_WALK2" if academy else "BOTH_WALK1", 600 if academy else 650))
    files = []

    def write(label, lines):
        cfg = PROFILE / "jkx/configs" / (label + ".cfg")
        with cfg.open("x", encoding="ascii") as stream:
            files.append(cfg)
            stream.write("\n".join(lines) + "\n")
        return cfg.name

    timings = []
    try:
        for index, (setup, keys, gait, period) in enumerate(cases):
            start = position.replace("270", "90") if "back" in keys else position
            # Test input expires on the game clock. Speed advances it by
            # eight milliseconds per fixed tick instead of sixteen.
            step = 8 if index == len(cases) - 1 else 16
            ticks = (period * 3 + 400) // step
            timings.append((gait, period, ticks, step))
            lines = ["openq4_testInput 0", setup, "setviewpos " + start, "waitMsec 1250",
                     "echo CYCLE_START " + gait, f"openq4_testInput {ticks * step} {keys} 127"]
            for tick in range(ticks + 25):
                lines.append("wait 1")
                if academy and index == 0 and tick == ticks // 2:
                    # Swap mid-stride so the sampled joints span both models.
                    lines.append("playerModel jedi_hm head_a1 torso_a1 lower_a1")
                lines += ["testMission player1", "testMission feet player1"]
            commands.append("exec configs/" + write(name + str(index), lines))
        main = write(name, commands + ["quit"])
        (PROFILE / (name + "-process.log")).unlink(missing_ok=True)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", name,
                         ["+set", "s_noSound", "1", "+set", "com_fixedTic", "1", "+set", "r_shadows", "0",
                          "+set", "in_mouse", "0", "+set", "win_xpos", str(x), "+set", "cg_speedTrail", "1",
                          "+exec", "configs/" + main],
                         420, visible=True, render_api="vulkan")
    finally:
        for cfg in files:
            cfg.unlink()
    segments = log.split("CYCLE_START ")[1:]
    assert len(segments) == len(cases), len(segments)
    if academy:
        assert "effective=jk3 model=jedi_tf_model" in segments[0]
        assert "effective=jk3 model=jedi_hm_model" in segments[0]
        assert "testMissionAnim: name=player1 anim=idle " not in log
    for segment, timing in zip(segments, timings, strict=True):
        check(segment, *timing)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("q4", type=Path)
    parser.add_argument("--title", choices=["jk2", "jk3"])
    parser.add_argument("--x", type=int, default=0)
    args = parser.parse_args()
    for title in ("jk2", "jk3"):
        if args.title in (None, title):
            run(args.q4, title == "jk3", args.x)
