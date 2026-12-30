# Copyright (C) 2026 JKX
"""Verify automatic end-of-match scoreboards on two isolated Classic Vulkan clients."""
import argparse
from contextlib import ExitStack
from pathlib import Path
import re
import time

from PIL import ImageStat

from jkx_ui_siege_match import frame
from jkx_ui_team import MAPS, Station, activate, launch_args, loopback, verify_teams

MODES = {"ffa": ("DM", 1), "team": ("Team DM", 3), "duel": ("Duel", 9), "ctf": ("CTF", 4)}
COURTS = {"jk2mp": "jk2/duel_pit", "jk3mp": "jk3/duel8"}
FLAGS = {"jk2mp": "jk2/ctf_bespin", "jk3mp": "jk3/ctf1"}


def verify_board(state, clients, mode):
    team = mode in ("team", "ctf")
    if not re.search(rf"MP_STATE time=\d+ gametype={MODES[mode][1]} phase=5 .* timelimit=1 ", state):
        raise ValueError("Missing game review")
    if mode == "ctf" and " marine=1 strogg=0 " not in state:
        raise ValueError("Missing capture")
    if mode == "team" and " marine=0 strogg=-1 " not in state:
        raise ValueError("Unexpected team result")
    if mode == "duel" and re.findall(r"MP_PLAYER slot=(\d+) .* score=(-?\d+) ", state) != [("0", "0"), ("1", "0")]:
        raise ValueError("Expected tied frag scores after concession")
    if mode in ("team", "ffa") and re.findall(r"MP_PLAYER slot=(\d+) .* score=(-?\d+) ", state) != [("0", "0"), ("1", "-1")]:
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
        # Outcast prints 1/- here because the loss count is unavailable.
        if mode == "duel" and any(sum(image.crop((680, y-15, 750, y+15)).convert("L").histogram()[200:]) < 200 for y in rows):
            raise ValueError(f"{client.tag} missing duel record")
        if any(sum(image.crop(box).convert("L").histogram()[200:]) < 300 for box in boxes):
            raise ValueError(f"{client.tag} missing review title or name")
        y = rows[slot]
        red, green, blue = ImageStat.Stat(image.crop((375, y-6, 405, y+6))).mean
        if team:
            highlighted = green > 100
        elif slot == 0 or mode == "duel":
            # A concession changes W/L, but both players still rank first on frags.
            highlighted = blue > red + 65
        else:
            highlighted = red > blue + 65
        if not highlighted:
            raise ValueError(f"{client.tag} missing local highlight")


def review(q4, home, mode):
    team = mode in ("team", "ctf")
    arena = {"duel": COURTS, "ctf": FLAGS}.get(mode, MAPS)[home]
    label = f"ui7-review-{home}-{mode}-{time.time_ns()}"
    print(label, flush=True)
    args = launch_args(q4)
    settings = dict(net_port=28990, net_serverDedicated=1, si_warmup=0, si_minPlayers=2, si_maxPlayers=4,
                    si_gameType=MODES[mode][0], si_pure=0, bot_minPlayers=0, g_mapRotation=0,
                    g_mapQueue=0, si_mapCycle=arena, si_autoBalance=0, si_timeLimit=1, g_gameReviewPause=25,
                    g_doWarmup=0, si_useReady=0, d_predictionLog=0, net_serverClientTimeout=240)
    if mode == "duel":
        settings.update(si_powerDuel=0, g_duelWeaponDisable=16, duel_fraglimit=10, si_fragLimit=10,
                        si_warmup=int(home == "jk2mp"))
    if mode == "ctf":
        settings.update(si_captureLimit=1, developer=1)
    with ExitStack() as stack:
        server = Station(stack, args, label, "server", settings, ["+spawnServer", arena])
        server.wait("Server spawned on port 28990", 160)
        clients = []
        for i in range(2):
            options = dict(net_port=28991+i, ui_autoJoin=int(mode == "duel"), cg_hudStyle="classic", ui_jediHome=home,
                           d_predictionLog=0, ui_name=f"Player{i}", sys_lang="english",
                           com_showFPS=1, com_showLightCount=1, ui_spectate="Play")
            client = Station(stack, args, label, f"client{i+1}", options,
                             ["+connect", "127.0.0.1:28990"], server.proc)
            clients.append(client)
            client.wait(f"msec to load {arena}", 180)
            if mode == "duel":
                client.send("waitMsec 3200", "forceMenu commit", "waitMsec 1200")
                continue
            slot = f"join-slot-{i}" if team else "join-solo-0"
            welcome = client.send("waitMsec 2200", "openq4_retainedGui report", *activate(slot),
                                  "waitMsec 1600", "forceMenu commit", "waitMsec 1500")
            if "mp_welcome.rui" not in welcome or re.search(r"RETAINED_GUI_OPERATION \S+ failed", welcome):
                raise ValueError(welcome[-1200:])
        state = server.send("waitMsec 5500", "openq4_reportMPState")
        if mode == "duel":
            for _ in range(20):
                if " phase=3 " in state:
                    break
                state = server.send("waitMsec 1500", "openq4_reportMPState")
            if state.count(" spectating=0 ") != 2:
                raise ValueError("Missing seated contestants")
        if not re.search(r"MP_STATE time=\d+ gametype=\d+ phase=3 ", state):
            raise ValueError(state[:1000])
        if team:
            verify_teams(state)
        if mode in ("ffa", "team"):
            clients[1].send("kill", "waitMsec 4500")
        for client in clients:
            client.shot("play")
        if mode == "duel":
            clients[1].send("forfeit")
            server.wait("Match forfeited", 12)
        elif mode == "ctf":
            # Move only the runner. Native flag touches must award the capture.
            source = (loopback.RUNTIME / f"jkx/maps/{arena}.map").read_text(errors="replace")
            for side in ("strogg", "marine"):
                flag = re.search(rf'"classname" "mp_ctf_{side}_flag"[^{{}}]*?"name" "(\w+)"', source)[1]
                touched = server.send(f"teleport 0 {flag}", "waitMsec 1600", "openq4_reportMPState")
                if side == "strogg" and "MP_FLAG team=1 state=2 " not in touched:
                    raise ValueError(touched[:1000])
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
        verify_board(state, clients, mode)
    print("Passed", label, flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--home", choices=MAPS, action="append")
    parser.add_argument("--mode", choices=MODES, action="append")
    parser.add_argument("--q4", type=Path, required=True)
    args = parser.parse_args()
    for home in args.home or MAPS:
        for mode in args.mode or MODES:
            review(args.q4.resolve(strict=True), home, mode)
