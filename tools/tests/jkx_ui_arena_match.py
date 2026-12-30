# Copyright (C) 2026 JKX
"""Use the staged JKX dedicated server and hidden Vulkan client for Classic join checks."""
import argparse
import re
from pathlib import Path
import time
from types import SimpleNamespace

import jkx_mp_prediction as loopback
from jkx_encounter_menu import activate, press


MAPS = {"jk2mp": "jk2/ffa_raven", "jk3mp": "jk3/ffa2"}


def panels(label):
    def shot(name):
        return ["waitMsec 420", f'screenshot "screenshots/{label}-{name}.png"', "wait 5"]

    def pause(x):
        return ["classicControls pause", "wait 5", "classicControls move -640 -480",
                f"classicControls move {x} 16", "classicControls click", "wait 4"]

    return ["forceMenu commit", "waitMsec 1000", *pause(110), "classicControls down",
            *shot("join"), "classicControls close", "classicControls close", "wait 5",
            *pause(530), "classicControls move 640 480", "classicControls down",
            *shot("vote"), "classicControls close", "classicControls close", "wait 5",
            "echo UI5_DRAFT", "forceMenu open", "forcepowers", "forcePreset load defender",
            "forcePreset", *shot("force"), "forceMenu cancel", "forcepowers",
            "forceMenu open", "forcePreset load defender", "forceMenu commit", "waitMsec 1500",
            "forcepowers", "echo UI5_REJOIN", "kill", "waitMsec 4500",
            "set in_presentationViewProbeAttack 1", "waitMsec 400",
            "set in_presentationViewProbeAttack 0", "waitMsec 2300", "forceMenu commit", "waitMsec 600", "echo UI5_END"]


def verify_panels(log, path):
    before, _, draft = log.partition("UI5_DRAFT")
    draft, _, after = draft.partition("UI5_REJOIN")
    requests = re.findall(r'"forcepowers" is:"([0-7]-[12]-[0-3]{18})"', draft)
    levels = r"JKX_LOADOUT_ACK slot=0 side=(\d) powers=(\d{18})"
    active = re.findall(levels, before)
    restored = re.findall(levels, after)
    if (len(requests) != 3 or requests[0] != requests[1] or requests[1] == requests[2]
            or "UI5_END" not in after or not active or not restored or re.search(levels, draft)
            or tuple(requests[2].split("-")[1:]) != restored[-1]):
        raise ValueError(f"{path}: Force requests {requests}, active {active}, respawn {restored}")


def match(q4, home, check_panels=False):
    arena = MAPS[home]
    label = f"ui4-{home}-{time.time_ns()}"
    args = SimpleNamespace(q4=q4, x=0, hud=None, lock=False, deploy=False, packs=False, empty=False,
                           charge_guard=False, kick=False, hud_arena=None)
    options = dict(net_port=28990, net_serverDedicated=1, si_warmup=0, si_minPlayers=1, si_maxPlayers=4,
                   si_pure=0, bot_minPlayers=0, g_mapRotation=0, g_mapQueue=0, g_mapPick=0, si_mapCycle=arena,
                   d_predictionLog=0, net_serverClientTimeout=180)
    if check_panels:
        options.update(d_predictionLog=1, g_maxForceRank=6, g_forceBasedTeams=0, g_weaponDisable=0, g_forcePowerDisable=0)
    server, authority = loopback.launch(args, "server", options, ["+spawnServer", arena])
    try:
        loopback.wait(server, authority, "Server spawned on port 28990", timeout=120)
        config = loopback.OUT / "client1/jkx" / (label + ".cfg")
        commands = ["waitMsec 3200", "openq4_retainedGui report", "ui_autoJoin", "ui_classicControls",
                    f'screenshot "screenshots/{label}.png"', "wait 10", *activate("join-solo-0"),
                    "waitMsec 1600", "openq4_retainedGui report", *(panels(label) if check_panels else []), "disconnect", "waitMsec 3200",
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
            if check_panels:
                settings.update(ui_spectate="Play", forcepowers="6-1-010000000000000111", d_predictionLog=1)
            client, path = loopback.launch(args, "client1", settings, ["+connect", "127.0.0.1:28990"])
            loopback.wait(client, path, "RETAINED_GUI path=guis/menu/jedi.rui focus=", timeout=240, server=server)
            client.wait(timeout=80)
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
        if check_panels:
            verify_panels(log, path)
        print(f"Passed {path}", flush=True)
    finally:
        if server.poll() is None:
            server.terminate()
        server.wait(timeout=20)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--panels", action="store_true")
    parser.add_argument("--home", choices=MAPS, action="append")
    parser.add_argument("--q4", type=Path, required=True)
    args = parser.parse_args()
    for home in args.home or MAPS:
        match(args.q4.resolve(strict=True), home, args.panels)
