# Copyright (C) 2026 JKX
"""Kejim Post arrival and replacement of a running order, sampled every 32 ms."""
import argparse
from pathlib import Path
import re
import statistics

from jkx_player_gait import PROFILE, ROOT, RUNTIME, native_run


def commands():
    yield from ["developer 1", "com_showFPS 1", "com_showLightCount 1", "g_autoSkipCinematics 1",
                "devmap jk2/kejim_post", "waitMsec 6500", "notarget", "god", "setviewpos 1560 -1850 30 0 310 0",
                'spawn func_static name finish navgoal_name gaitgoal solid 0 origin "1712 -2390 -64"',
                'spawn func_static name startmark solid 0 origin "1712 -1780 -62"',
                'spawn func_static name newgoal navgoal_name reached navgoal_radius 230 solid 0 origin "1712 -2160 -64"',
                "waitMsec 500"]
    for actor, definition in [("q3_jan_347", None), ("strideguard", "stormtrooper"),
                              ("strideacademy", "academy_stormtrooper"), ("striderosh", "rosh_penin_noforce")]:
        if definition:
            yield f'spawn {definition} name {actor} origin "1712 -1780 -62" angle 270 look_for_enemies 0 spawnflags 32 behavior bs_default'
            yield "waitMsec 600"
        for field, value in [("BEHAVIOR_STATE", 1), ("LOOK_FOR_ENEMIES", 0)]:
            yield f"""script '${actor}.jkxSetActor("SET_{field}", {value})'"""
        yield f"script '${actor}.setOrigin($startmark.getOrigin())'"
        yield "waitMsec 400"
        yield f"""script '${actor}.jkxSetActor("SET_CROUCHED", 0)'"""
        yield f"""script '${actor}.jkxSetActor("SET_RUNNING", 1)'"""
        yield f"""script '${actor}.jkxStartNavGoal("gaitgoal")'"""
        for tick in range(145):
            if definition and tick == 55:
                yield f"""script '${actor}.jkxStartNavGoal("reached")'"""
            yield "wait 2"
            yield f"testMission {actor}"
        # Despawn after sampling. Returning Jan to the shuttle exposes her to
        # guards during subsequent trials and her death aborts the mission.
        yield "remove " + actor
    yield "quit"


def check(log, actor, speed):
    rows = re.findall(rf"testMission: name={actor} .*?origin=\(([^)]+)\).*?testMissionAI: name={actor} status=(\d+)"
                      rf".*?testMissionAnim: name={actor} .*?time=(\d+).*?legsClip=(\S+)", log, re.S)
    assert len(rows) == 145, (actor, len(rows))
    y = [float(row[0].split()[1]) for row in rows]
    rate = statistics.median((y[i - 1] - y[i]) * 1000 / (int(rows[i][2]) - int(rows[i - 1][2])) for i in range(20, 50))
    stop = next(i for i, row in enumerate(rows) if i > 50 and row[1] == "0")
    print(actor, round(rate, 1), "units/s, stopped at", stop, y[-1], rows[-1][-1])
    assert abs(rate - speed) < 1 and rows[50][-1] == "run"
    if actor == "q3_jan_347":
        assert abs(y[-1] + 2390) < 25
    else:
        assert 55 <= stop <= 57
    assert max(y[stop:]) - min(y[stop:]) < 2
    assert all(row[-1] not in ("walk", "run") for row in rows[stop + 2:])


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("q4", type=Path)
    args = parser.parse_args()
    cfg = PROFILE / "jkx/configs/npcstride.cfg"
    with cfg.open("x", encoding="ascii") as stream:
        stream.write("\n".join(commands()) + "\n")
    try:
        (PROFILE / "npcstride-process.log").unlink(missing_ok=True)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, args.q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", "npcstride",
                         ["+set", "com_skipLoadingContinue", "1", "+set", "com_loadingContinueAutoAdvance", "1",
                          "+set", "s_noSound", "1", "+set", "com_fixedTic", "1", "+exec", "configs/" + cfg.name],
                         150, visible=True)
    finally:
        cfg.unlink()
    for actor, speed in [("q3_jan_347", 200), ("strideguard", 200), ("strideacademy", 200), ("striderosh", 300)]:
        check(log, actor, speed)
