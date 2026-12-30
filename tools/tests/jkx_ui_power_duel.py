# Copyright (C) 2026 JKX
"""Verify Academy Classic role changes before filling a Power Duel."""
import argparse
from contextlib import ExitStack
from pathlib import Path
import re
import time

from jkx_ui_team import Station, launch_args, pause_at


def verify_roles(authority, clients):
    requests = re.findall(r"JKX_DUEL_TEAM slot=(\d+) role=(\d+) time=(\d+)", authority)
    if ([(slot, role) for slot, role, _ in requests] != [("0", "1"), ("0", "2")]
            or int(requests[1][2]) - int(requests[0][2]) < 5000):
        raise ValueError(f"Unexpected role assignments {requests}")
    expected = (["double", "single", "double", "double"], ["single"] * 2, ["double"] * 2)
    for slot, log in enumerate(clients):
        roles = re.findall(r"^duelteam (free|single|double)\s*$", log, re.M)
        if roles != expected[slot]:
            raise ValueError(f"Client {slot} reported {roles}")
        if slot == 0 and re.findall(r'"ui_classicControls" is:"(-?\d+)"', log) != ["-1", "0"] * 2:
            raise ValueError("Join did not capture and release input for both changes")
        if "Vulkan: created swapchain 1280x720" not in log or "status_duel.rui" not in log:
            raise ValueError("Missing staged Classic Duel display or Vulkan drawable")
        health = 150 if slot == 1 else 100
        roster = f"JKX_POWER_DUEL slot={slot} lone=1 pair=0,2 spectator=0 health={health} max={health}"
        if roster not in log.split("MP_STATE time=")[-1]:
            raise ValueError(f"Unexpected active roster for slot {slot}")


def run(q4):
    arena = "jk3/duel8"
    label = f"ui7-power-{time.time_ns()}"
    print(label, flush=True)
    args = launch_args(q4)
    options = dict(net_port=28990, net_serverDedicated=1, si_warmup=0, si_minPlayers=3, si_maxPlayers=4,
                   si_gameType="Duel", si_powerDuel=1, si_pure=0, bot_minPlayers=0, g_mapRotation=0, g_mapQueue=0,
                   si_mapCycle=arena, g_duelWeaponDisable=16, g_gameReviewPause=5, duel_fraglimit=10,
                   si_fragLimit=10, si_timeLimit=0, d_predictionLog=1, net_serverClientTimeout=240,
                   g_doWarmup=0, si_useReady=0)
    with ExitStack() as stack:
        server = Station(stack, args, label, "server", options, ["+spawnServer", arena])
        server.wait("Server spawned on port 28990", 160)
        clients = []
        for i in range(3):
            settings = dict(net_port=28991+i, ui_autoJoin=1, cg_hudStyle="classic", ui_jediHome="jk3mp",
                            d_predictionLog=0, ui_name=f"Player{i}", sys_lang="english",
                            com_showFPS=1, com_showLightCount=1, ui_spectate="Play")
            client = Station(stack, args, label, f"client{i+1}", settings,
                             ["+connect", "127.0.0.1:28990"], server.proc)
            clients.append(client)
            client.wait(f"msec to load {arena}", 180)
            client.send("waitMsec 3200", "forceMenu commit", "waitMsec 1000", "duelteam")
            if i == 0:
                # Single and Double are the two visible Join rows. Reopen
                # after the server cooldown to inspect the accepted marker.
                for n in (1, 2):
                    client.send(*pause_at(110), "ui_classicControls")
                    client.shot(f"role{n}")
                    client.send(*(["classicControls down"] * n), "classicControls enter",
                                "waitMsec 1400", "ui_classicControls", "duelteam")
                    client.send("waitMsec 5400")
        server.send("waitMsec 6000", "openq4_reportMPState")
        for client in clients:
            client.send("duelteam", "openq4_reportMPState")
            client.shot("match")
        verify_roles(server.log.read_text(errors="replace"), [c.log.read_text(errors="replace") for c in clients])
        print("Power Duel Join and roster checks passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    run(parser.parse_args().q4.resolve(strict=True))
