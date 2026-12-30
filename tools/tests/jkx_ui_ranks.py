# Copyright (C) 2026 JKX
"""Check tied and separated local scoreboard ranks through held Scores on two clients."""
import argparse
from contextlib import ExitStack
from pathlib import Path
import time
import re

from PIL import Image, ImageChops

from jkx_ui_team import MAPS, Station, activate, launch_args


def verify(root, tag, home, slot, log):
    if "Vulkan: created swapchain 1280x720" not in log or "RETAINED_GUI_LOADED guis/hud/status_scores.rui" not in log:
        raise ValueError(f"{tag}: missing Vulkan scoreboard")
    for stage in ("tie", "rank", "released"):
        with Image.open(root / "screenshots" / f"{tag}-{stage}.png") as shot:
            frame = shot.convert("RGB")
        if frame.size != (1280, 720):
            raise ValueError(f"{tag}: unexpected drawable")
        # At unit scale two tied clients both have rank 0, even on the
        # second row. Only the local player's row gets the rank tint.
        for index, y in enumerate((184, 221)):
            red, _, blue = frame.crop((205, y, 1070, y + 23)).split()
            first = sum(ImageChops.subtract(blue, red).histogram()[56:]) > 12000
            second = sum(ImageChops.subtract(red, blue).histogram()[56:]) > 12000
            highlight = index == slot and stage != "released"
            behind = stage == "rank" and slot == 1
            if (first, second) != (highlight and not behind, highlight and behind):
                raise ValueError(f"{tag}: incorrect local rank on {stage}, row {index}")
        # The graph drops below the score rows when the dials disappear.
        top = 467 if stage == "released" and home == "jk3mp" else 504
        red, green, _ = frame.crop((1190, top, 1270, top + 3)).split()
        if sum(ImageChops.subtract(red, green).histogram()[120:]) < 160:
            raise ValueError(f"{tag}: missing graph border on {stage}")


def run(q4, home):
    arena = MAPS[home]
    label = f"ui7-ranks-{home}-{time.time_ns()}"
    print(label, flush=True)
    args = launch_args(q4)
    options = dict(net_port=28990, net_serverDedicated=1, si_warmup=0, si_minPlayers=2, si_maxPlayers=4,
                   si_pure=0, bot_minPlayers=0, g_mapRotation=0, g_mapQueue=0, g_mapPick=0, si_mapCycle=arena,
                   d_predictionLog=0, net_serverClientTimeout=180, g_doWarmup=0, si_useReady=0)
    with ExitStack() as stack:
        server = Station(stack, args, label, "server", options, ["+spawnServer", arena])
        server.wait("Server spawned on port 28990", 160)
        clients = []
        for i in range(2):
            settings = dict(net_port=28991+i, ui_autoJoin=0, cg_hudStyle="classic", ui_jediHome=home,
                            d_predictionLog=0, ui_spectate="Play", sys_lang="english", ui_name=f"Player{i}",
                            com_showFPS=1, com_showLightCount=1)
            peer = Station(stack, args, label, f"client{i+1}", settings, ["+connect", "127.0.0.1:28990"], server.proc)
            clients.append(peer)
            peer.wait(f"msec to load {arena}", 180)
            peer.send("waitMsec 2300", *activate("join-solo-0"), "waitMsec 1600", "forceMenu commit",
                      "ui_hudScale 1", "cg_lagometer 1", "waitMsec 1600")
        for stage in ("tie", "rank"):
            if stage == "rank":
                clients[1].send("kill", "waitMsec 4200", "set in_presentationViewProbeAttack 1", "waitMsec 300",
                                "set in_presentationViewProbeAttack 0", "waitMsec 1800")
            state = server.send("openq4_reportMPState")
            scores = re.findall(r"MP_PLAYER slot=(\d+) .*?spectating=0 .*?ingame=1 score=(-?\d+)", state)
            if scores != [("0", "0"), ("1", "-1" if stage == "rank" else "0")]:
                raise ValueError(f"{stage}: unexpected server scores {scores}")
            for peer in clients:
                peer.send("set in_movementProbe _showScores", "waitMsec 900")
                peer.shot(stage)
                peer.send('set in_movementProbe ""', "waitMsec 600")
        for slot, peer in enumerate(clients):
            peer.shot("released")
            verify(peer.root, peer.tag, home, slot, peer.log.read_text(errors="replace"))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--home", choices=MAPS, action="append")
    parser.add_argument("--q4", type=Path, required=True)
    args = parser.parse_args()
    for home in args.home or MAPS:
        run(args.q4.resolve(strict=True), home)
