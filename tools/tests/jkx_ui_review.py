# Copyright (C) 2026 JKX
"""Verify automatic time-limit scoreboards on two isolated Classic Vulkan clients."""
import argparse
from contextlib import ExitStack
from pathlib import Path
import re
import time

from PIL import ImageStat

from jkx_ui_siege_match import frame
from jkx_ui_team import MAPS, Station, activate, launch_args, verify_teams


def verify_board(state, clients, team):
    mode = 3 if team else 1
    if not re.search(rf"MP_STATE time=\d+ gametype={mode} phase=5 .* timelimit=1 ", state):
        raise ValueError("Missing one-minute game review")
    if team and " marine=0 strogg=-1 " not in state:
        raise ValueError("Unexpected team result")
    if re.findall(r"MP_PLAYER slot=(\d+) .* score=(-?\d+) ", state) != [("0", "0"), ("1", "-1")]:
        raise ValueError("Missing two ranked players or incorrect scores")
    for slot, client in enumerate(clients):
        log = client.log.read_text(errors="replace")
        if ("Vulkan: created swapchain 1280x720" not in log
                or "RETAINED_GUI_LOADED guis/hud/status_scores.rui" not in log):
            raise ValueError(client.tag)
        image = frame(client, "review")
        # The team board reserves a gap above each group. Check both player
        # names and sample the empty column beside them for the local tint.
        rows = (210, 273) if team else (194, 232)
        boxes = [(500, 56, 780, 88), *((195, y-15, 320, y+15) for y in rows)]
        if any(sum(image.crop(box).convert("L").histogram()[200:]) < 300 for box in boxes):
            raise ValueError(f"{client.tag} missing review title or name")
        y = rows[slot]
        red, green, blue = ImageStat.Stat(image.crop((375, y-6, 405, y+6))).mean
        if team:
            highlighted = green > 100
        elif slot == 0:
            highlighted = blue > red + 65
        else:
            highlighted = red > blue + 65
        if not highlighted:
            raise ValueError(f"{client.tag} missing local highlight")


def review(q4, home, team):
    arena = MAPS[home]
    label = f"ui7-review-{home}-{'team' if team else 'ffa'}-{time.time_ns()}"
    print(label, flush=True)
    args = launch_args(q4)
    settings = dict(net_port=28990, net_serverDedicated=1, si_warmup=0, si_minPlayers=2, si_maxPlayers=4,
                    si_gameType="Team DM" if team else "DM", si_pure=0, bot_minPlayers=0, g_mapRotation=0,
                    g_mapQueue=0, si_mapCycle=arena, si_autoBalance=0, si_timeLimit=1, g_gameReviewPause=25,
                    g_doWarmup=0, si_useReady=0, d_predictionLog=0, net_serverClientTimeout=240)
    with ExitStack() as stack:
        server = Station(stack, args, label, "server", settings, ["+spawnServer", arena])
        server.wait("Server spawned on port 28990", 160)
        clients = []
        for i in range(2):
            options = dict(net_port=28991+i, ui_autoJoin=0, cg_hudStyle="classic", ui_jediHome=home,
                           d_predictionLog=0, ui_name=f"Player{i}", sys_lang="english",
                           com_showFPS=1, com_showLightCount=1, ui_spectate="Play")
            client = Station(stack, args, label, f"client{i+1}", options,
                             ["+connect", "127.0.0.1:28990"], server.proc)
            clients.append(client)
            client.wait(f"msec to load {arena}", 180)
            slot = f"join-slot-{i}" if team else "join-solo-0"
            welcome = client.send("waitMsec 2200", "openq4_retainedGui report", *activate(slot),
                                  "waitMsec 1600", "forceMenu commit", "waitMsec 1500")
            if "mp_welcome.rui" not in welcome or re.search(r"RETAINED_GUI_OPERATION \S+ failed", welcome):
                raise ValueError(welcome[-1200:])
        state = server.send("openq4_reportMPState")
        if not re.search(r"MP_STATE time=\d+ gametype=\d+ phase=3 ", state):
            raise ValueError(state[:1000])
        if team:
            verify_teams(state)
        # Break the tie through a regular player command. Never request the board.
        clients[1].send("kill", "waitMsec 4500")
        for client in clients:
            client.shot("play")
        end = time.monotonic() + 95
        while time.monotonic() < end:
            state = server.send("openq4_reportMPState")
            if re.search(r"MP_STATE time=\d+ gametype=\d+ phase=5 ", state):
                break
            time.sleep(2)
        else:
            raise RuntimeError(state[:1200])
        for client in clients:
            client.shot("review")
        verify_board(state, clients, team)
    print("Passed", label, flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--home", choices=MAPS, action="append")
    parser.add_argument("--mode", choices=("ffa", "team"), action="append")
    parser.add_argument("--q4", type=Path, required=True)
    args = parser.parse_args()
    for home in args.home or MAPS:
        for mode in args.mode or ("ffa", "team"):
            review(args.q4.resolve(strict=True), home, mode == "team")
