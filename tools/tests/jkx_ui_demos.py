# Copyright (C) 2026 JKX
"""Play a fresh local POV recording through the Classic multiplayer browser."""
import argparse
from contextlib import ExitStack
from pathlib import Path
import re
import time

from jkx_ui_team import MAPS, Station, activate, launch_args


def check(q4, home):
    arena = MAPS[home]
    label = f"ui7demo_{home}_{time.time_ns()}"
    print(label, flush=True)
    args = launch_args(q4)
    settings = dict(net_port=28990, net_serverDedicated=1, si_warmup=0, si_minPlayers=1, si_maxPlayers=4,
                    si_gameType="DM", si_pure=0, bot_minPlayers=0, g_mapRotation=0, g_mapQueue=0,
                    si_mapCycle=arena, si_timeLimit=0, d_predictionLog=0, net_serverClientTimeout=240)
    with ExitStack() as stack:
        server = Station(stack, args, label, "server", settings, ["+spawnServer", arena])
        server.wait("Server spawned on port 28990", 160)
        options = dict(net_port=28991, ui_autoJoin=1, cg_hudStyle="classic", ui_jediHome=home,
                       d_predictionLog=0, sys_lang="english", ui_name="Recorder", ui_spectate="Play",
                       com_showFPS=1, com_showLightCount=1, net_clientServerTimeout=240)
        client = Station(stack, args, label, "client1", options, ["+connect", "127.0.0.1:28990"], server.proc)
        client.wait(f"msec to load {arena}", 180)
        demo = client.root / "demos" / (label + ".mvd")
        client.send('g_autoExecAfterMapLoad ""', "waitMsec 3200", "forceMenu commit", "waitMsec 1200")
        server.send("set g_mp_gravity 790", "set g_knockback 875", "waitMsec 500")
        record = client.send("waitMsec 800", "g_mp_gravity", "g_knockback",
                             f"recordNetDemo {label}", "waitMsec 8000", "stopRecord")
        for key, expected in (("g_mp_gravity", "790"), ("g_knockback", "875")):
            if f'"{key}" is:"{expected}"' not in record:
                raise ValueError(f"{key} did not reach recorder: {record[-650:]}")
        if "Stopped MVD recording" not in record or not demo.is_file() or demo.with_suffix(".mvd.part").exists():
            raise ValueError(f"{demo}: recording failed {record[-600:]}")
        report = "openq4_retainedGui report"
        menu = client.send("disconnect", "waitMsec 2300", *activate(home+"-front-play"), "waitMsec 900",
                           *activate("play-demos"), "waitMsec 750", report)
        if "multiplayer.rui focus=play-recording0 " not in menu:
            raise ValueError(menu[-650:])
        client.shot("list")
        result = client.send(*activate("play-recording0"), "waitMsec 700", *activate("play-demo-play"),
                             "waitMsec 1200", "mvdPause 1", "mvdStatus", "g_mp_gravity", "g_knockback")
        for key, expected in (("g_mp_gravity", "790"), ("g_knockback", "875")):
            if f'"{key}" is:"{expected}"' not in result:
                raise ValueError(f"{key} did not survive replay: {result[-650:]}")
        client.shot("paused")
        result += client.send("mvdPause 0", "waitMsec 750", "mvdStatus", "stopNetDemo", "waitMsec 2000", report)
        states = re.findall(r"MVD_STATUS playing=1 paused=(\d) seeking=0 time=(\d+) duration=(\d+)", result)
        if (len(states) != 2 or [s[0] for s in states] != ["1", "0"] or states[0][2] != states[1][2]
                or not 0 < int(states[0][1]) < int(states[1][1]) <= int(states[1][2])
                or not re.search(rf"Playing the recorded view of client 0 '.*{label}\.mvd'", result)
                or "Stopped MVD playback" not in result or "Vulkan: created swapchain 1280x720" not in client.log.read_text(errors="replace")):
            raise ValueError(f"{states} {result[-600:]}")
        print("Passed", home, states, flush=True)
        demo.unlink()
        demo.with_name(label + "_thumb.png").unlink(missing_ok=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--home", choices=MAPS, action="append")
    parser.add_argument("--q4", type=Path, required=True)
    args = parser.parse_args()
    for home in args.home or MAPS:
        check(args.q4.resolve(strict=True), home)
