# Copyright (C) 2026 JKX
"""Check Classic timed powers and interrupted connections on two loopback arenas."""
import argparse
from contextlib import ExitStack
from itertools import groupby
from pathlib import Path
import re
import time

from PIL import Image, ImageChops

from jkx_match_presentation import graph_columns
from jkx_ui_team import MAPS, Station, activate, launch_args


def verify(home, authority, local, folder, tag):
    academy = home == "jk3mp"
    for data in (authority, local):
        casts = re.findall(r"JKX_SEE slot=0 time=(\d+) until=(\d+) energy=(\d+)", data)
        if len(casts) != 1 or int(casts[0][1]) - int(casts[0][0]) != 10000 or casts[0][2] != "80":
            raise ValueError(f"Expected one rank-one Seeing activation, got {casts}")
    masks = re.findall(r"JKX_MP_POWERS local=0 view=0 time=\d+ active=(\d+)", local)
    if [int(mask) for mask, _ in groupby(masks)] != [0, 1 << 14, 0]:
        raise ValueError(f"Unexpected active power sequence {masks}")
    loss = re.search(r"NET_IMPAIR port=\d+ dir=receive offered=(\d+) dropped=(\d+)", local)
    if not loss or int(loss[1]) < 1 or loss[1] != loss[2]:
        raise ValueError("The client did not drop all incoming packets")
    if not re.search(r"MP_PLAYER slot=0 bot=0 team=0 health=[1-9]\d* spectating=0 wantSpectate=0 ingame=1",
                     local[loss.end():]):
        raise ValueError("Player did not remain in play after packet recovery")

    def path(name):
        return folder / f"{tag}-{name}.png"

    def frame(name):
        with Image.open(path(name)) as image:
            if image.size != (1280, 720):
                raise ValueError(f"Unexpected capture size {image.size}")
            return image.convert("RGB")

    # The icon is anchored to the bottom left on a 480-unit canvas.
    # Compare against both idle frames so a permanent HUD element cannot pass.
    x, y = (240, 498) if academy else (144, 600)
    icon = (x, y, x + 60, y + 60)
    baseline = frame("baseline")
    active = frame("seeing").crop(icon)
    for idle in (baseline, frame("expired")):
        delta = ImageChops.difference(active, idle.crop(icon)).convert("L")
        if sum(delta.histogram()[30:]) < 100:
            raise ValueError("Missing or stuck Seeing icon")

    # The plug blinks. The localized warning remains visible throughout the interruption.
    band = (340, 145, 940, 191)
    for name in ("interrupted", "gap", "recovered"):
        delta = ImageChops.difference(frame(name).crop(band), baseline.crop(band)).convert("L")
        if (sum(delta.histogram()[120:]) > 500) != (name == "interrupted"):
            raise ValueError(f"Incorrect connection warning in {name}")
    if not graph_columns(path("gap"), academy)[1] or graph_columns(path("recovered"), academy)[1]:
        raise ValueError("Loss history was missing or failed to clear")
    print(home, "Seeing expired, dropped", loss[1], "incoming packets and recovered", flush=True)


def run(q4, home):
    arena = MAPS[home]
    label = f"ui7-status-{home}-{time.time_ns()}"
    print(label, flush=True)
    args = launch_args(q4)
    options = dict(net_port=28990, net_serverDedicated=1, si_warmup=0, si_minPlayers=1, si_maxPlayers=4,
                   si_pure=0, bot_minPlayers=0, g_mapRotation=0, g_mapQueue=0, g_mapPick=0, si_mapCycle=arena,
                   d_predictionLog=1, net_serverClientTimeout=180, g_maxForceRank=7, g_forceBasedTeams=0,
                   g_forcePowerDisable=0, g_timeouttospec=0)
    with ExitStack() as stack:
        server = Station(stack, args, label, "server", options, ["+spawnServer", arena])
        server.wait("Server spawned on port 28990", 160)
        settings = dict(net_port=28991, ui_autoJoin=0, cg_hudStyle="classic", ui_jediHome=home,
                        d_predictionLog=1, ui_spectate="Play", sys_lang="english",
                        forcepowers="7-1-032330000000001333", com_showFPS=1, com_showLightCount=1)
        client = Station(stack, args, label, "client1", settings, ["+connect", "127.0.0.1:28990"], server.proc)
        client.wait(f"msec to load {arena}", 180)
        client.send("waitMsec 2300", *activate("join-solo-0"), "waitMsec 1800", "forceMenu commit",
                    "set ui_hudScale 1", "set cg_lagometer 1", "waitMsec 1800")
        client.shot("baseline")
        client.send("force_seeing", "waitMsec 1100")
        client.shot("seeing")
        client.send("waitMsec 9000")
        client.shot("expired")
        def capture(name):
            return f'screenshot "screenshots/{client.tag}-{name}.png"'

        # Keep the impairment and its release in the same client buffer.
        client.send("set net_clientServerTimeout 6", "set net_forceDrop 100", "waitMsec 3650",
                    "netImpairment", capture("interrupted"), "wait 4", "set net_forceDrop 0",
                    "set net_clientServerTimeout 180", "waitMsec 250", capture("gap"), "wait 6",
                    "waitMsec 2100", "openq4_reportMPState")
        client.shot("recovered")
        verify(home, server.log.read_text(errors="replace"), client.log.read_text(errors="replace"),
               client.root / "screenshots", client.tag)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--home", choices=MAPS, action="append")
    parser.add_argument("--q4", type=Path, required=True)
    args = parser.parse_args()
    for home in args.home or MAPS:
        run(args.q4.resolve(strict=True), home)
