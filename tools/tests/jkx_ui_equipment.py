# Copyright (C) 2026 JKX
"""Verify Classic in-match portrait selection and Academy saber changes through respawn."""
import argparse
from contextlib import ExitStack
from pathlib import Path
import re
import time

from jkx_ui_team import MAPS, Station, activate, launch_args, loopback, pause_at


def verify(home, authority, local, root):
    academy = home == "jk3mp"
    before, marker, after = authority.partition("UI7_BEFORE_KILL")
    lives = re.findall(r"JKX_ARENA_VITALS slot=0 life=(\d+)", before)
    if not marker or not lives:
        raise ValueError("Missing initial spawn or pre-kill marker")
    life = int(lives[-1])
    if (not re.search(rf"JKX_MOVE client=0 life={life} .*? hp=(?:0|-\d+) ", after)
            or f"JKX_ARENA_VITALS slot=0 life={life + 1} " not in after
            or f"JKX_MOVE client=0 life={life + 1} " not in local):
        raise ValueError("Death and next player lifetime were not observed")

    # The second visible portrait depends on the selected family's scroll offset.
    # Check the resolved body rather than assuming a stable retail roster index.
    selected = re.findall(rf"Player setup {home[:3]} head=\d+ model=(\w+)/default", local)
    if len(selected) != 1 or selected[0] == "kyle":
        raise ValueError(f"Expected a single change from Kyle, got {selected}")
    model = selected[0]
    body = ("mp3bot_" if academy else "mpbot_") + model + "_default_model"
    for data in (before, authority, local):
        bodies = re.findall(r"JKX_PLAYER_BODY slot=0 model=(\S+)", data)
        if not bodies or "_kyle_default_model" not in bodies[0] or bodies[-1] != body:
            raise ValueError(f"Expected Kyle followed by {body}, got {bodies}")
    if (re.findall(r'"model" is:"([^"]+)"', local) != [model + "/default"] * 3
            or '"ui_forceMenu" is:"0"' not in local):
        raise ValueError("Portrait did not persist through Apply and respawn")
    if academy:
        loopback.check_saber_menu(before, local, root)
        for data in (after, local):
            if "JKX_HILTS slot=0 primary=dual_2 secondary=none masks=3/0 colors=orange/red" not in data:
                raise ValueError("Pending staff was not bound on respawn")
    print(home, body, "confirmed through respawn", flush=True)


def run(q4, home):
    arena = MAPS[home]
    academy = home == "jk3mp"
    label = f"ui7-equipment-{home}-{time.time_ns()}"
    print(label, flush=True)
    args = launch_args(q4)
    options = dict(net_port=28990, net_serverDedicated=1, si_warmup=0, si_minPlayers=1, si_maxPlayers=4,
                   si_pure=0, bot_minPlayers=0, g_mapRotation=0, g_mapQueue=0, g_mapPick=0, si_mapCycle=arena,
                   d_predictionLog=1, net_serverClientTimeout=180, g_maxForceRank=7, g_forceBasedTeams=0)
    with ExitStack() as stack:
        server = Station(stack, args, label, "server", options, ["+spawnServer", arena])
        server.wait("Server spawned on port 28990", 160)
        settings = dict(net_port=28991, ui_autoJoin=0, cg_hudStyle="classic", ui_jediHome=home,
                        d_predictionLog=1, ui_spectate="Play", model="kyle", ui_selectedModelIndex=0,
                        forcepowers="7-1-032330000000001333", com_showFPS=1, com_showLightCount=1)
        if academy:
            settings.update(saber1="single_5", saber2="none", color1=4, color2=4)
        client = Station(stack, args, label, "client1", settings, ["+connect", "127.0.0.1:28990"], server.proc)
        client.wait(f"msec to load {arena}", 180)
        client.send("set developer 1", "set con_notifyTime 0", "waitMsec 2300", *activate("join-solo-0"),
                    "waitMsec 1800", "forceMenu commit", "waitMsec 1100")
        if academy:
            client.send(*loopback.saber_menu_actions(client.root).splitlines(), "waitMsec 500")
        client.send(*pause_at(180 if academy else 250), "waitMsec 600")
        client.shot("player")
        x, y = (139, 148) if academy else (223, 175)
        client.send("forceMenu move -640 -480", f"forceMenu move {x} {y}", "wait 6", "forceMenu click",
                    "forceMenu release", "waitMsec 900", "model", "ui_selectedModelIndex")
        client.shot("portrait")
        client.send("forceMenu commit", "waitMsec 1400", "model", "ui_forceMenu")
        server.send("echo UI7_BEFORE_KILL", "openq4_reportMPState")
        client.send("kill", "waitMsec 4500", "set in_presentationViewProbeAttack 1", "waitMsec 400",
                    "set in_presentationViewProbeAttack 0", "waitMsec 2300", "model", "openq4_reportMPState")
        server.send("openq4_reportMPState")
        client.shot("respawn")
        verify(home, server.log.read_text(errors="replace"), client.log.read_text(errors="replace"), client.root)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--home", choices=MAPS, action="append")
    parser.add_argument("--q4", type=Path, required=True)
    args = parser.parse_args()
    for home in args.home or MAPS:
        run(args.q4.resolve(strict=True), home)
