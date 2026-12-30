# Copyright (C) 2026 JKX
"""Use the staged JKX dedicated server and hidden Vulkan client for Classic join checks."""
import argparse
from pathlib import Path
import time
from types import SimpleNamespace

import jkx_mp_prediction as loopback
from jkx_encounter_menu import activate, press


MAPS = {"jk2mp": "jk2/ffa_raven", "jk3mp": "jk3/ffa2"}


def match(q4, home):
    arena = MAPS[home]
    label = f"ui4-{home}-{time.time_ns()}"
    args = SimpleNamespace(q4=q4, x=0, hud=None, lock=False, deploy=False, packs=False, empty=False,
                           charge_guard=False, kick=False, hud_arena=None)
    options = dict(net_port=28990, net_serverDedicated=1, si_warmup=0, si_minPlayers=1, si_maxPlayers=4,
                   si_pure=0, bot_minPlayers=0, g_mapRotation=0, g_mapQueue=0, g_mapPick=0, si_mapCycle=arena,
                   d_predictionLog=0, net_serverClientTimeout=180)
    server, authority = loopback.launch(args, "server", options, ["+spawnServer", arena])
    try:
        loopback.wait(server, authority, "Server spawned on port 28990", timeout=120)
        config = loopback.OUT / "client1/jkx" / (label + ".cfg")
        commands = ["waitMsec 3200", "openq4_retainedGui report", "ui_autoJoin", "ui_classicControls",
                    f'screenshot "screenshots/{label}.png"', "wait 10", *activate("join-solo-0"),
                    "waitMsec 1600", "openq4_retainedGui report", "disconnect", "waitMsec 3200",
                    "ui_jediHome", "openq4_retainedGui report",
                    "connect 127.0.0.1:28989", "waitMsec 1600", "openq4_retainedGui report",
                    *press("back"), "waitMsec 2600", "openq4_retainedGui report", "quit"]
        with config.open("x", encoding="ascii") as output:
            output.write("\n".join(commands) + "\n")
        client = None
        try:
            settings = dict(net_port=28991, ui_autoJoin=0, ui_retained=1, cg_hudStyle="classic", ui_jediHome=home,
                            d_predictionLog=0, r_renderApi="vulkan", r_hiddenWindow=1, win_viewlog=0,
                            fs_screenshotPath="savepath", r_screenshotCopyClipboard=0,
                            g_autoExecAfterMapLoad=config.name, g_autoExecAfterMapLoadDelayMs=500)
            client, path = loopback.launch(args, "client1", settings, ["+connect", "127.0.0.1:28990"])
            loopback.wait(client, path, "RETAINED_GUI path=guis/menu/jedi.rui focus=", timeout=110, server=server)
            client.wait(timeout=25)
            log = path.read_text(errors="replace")
        finally:
            if client and client.poll() is None:
                client.terminate()
                client.wait(timeout=20)
            config.unlink()
            if client and path.is_file():
                path = path.rename(path.with_name(label + ".log"))
        status = "outcast" if home == "jk2mp" else "academy"
        if (f"msec to load {arena}" not in log or "mp_welcome.rui focus=join-solo-0" not in log
                or f"RETAINED_GUI_LOADED guis/hud/status_{status}.rui" not in log
                or "could not be loaded; the stock screen" in log
                or "RETAINED_GUI path=guis/menu/connect.rui" not in log
                or "RETAINED_GUI_OPERATION focus failed" in log or "RETAINED_GUI_OPERATION menu failed" in log
                or log.count(f"jedi.rui focus={home}-front-play") < 2):
            raise ValueError(f"{path}: check connection, map and disconnect focus")
        print(f"Passed {path}", flush=True)
    finally:
        if server.poll() is None:
            server.terminate()
        server.wait(timeout=20)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--home", choices=MAPS, action="append")
    parser.add_argument("--q4", type=Path, required=True)
    args = parser.parse_args()
    for home in args.home or MAPS:
        match(args.q4.resolve(strict=True), home)
