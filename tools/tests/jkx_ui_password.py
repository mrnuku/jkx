# Copyright (C) 2026 JKX
"""Verify Classic password rejection and recovery on protected loopback servers."""
import argparse
from contextlib import ExitStack
from pathlib import Path
import time

from jkx_encounter_menu import press
from jkx_ui_team import MAPS, Station, activate, launch_args, loopback


def check_editors(report, field, cancel):
    _, browser, entered = report.partition("joingame.rui focus=password-entry ")
    initial, retry, corrected = entered.partition(f"msgbox.rui focus={field} ")
    passed = "RETAINED_GUI_OPERATION number passed"
    if not browser or not retry or initial.count(passed) != 3 or corrected.count(passed) != (0 if cancel else 3):
        raise RuntimeError("Expected browser password entry followed by the title-specific retry editor")
    if any(" failed" in line for line in report.splitlines() if line.startswith("RETAINED_GUI_OPERATION ")):
        raise RuntimeError("A retained input action failed")


def run(q4, home, cancel):
    arena = MAPS[home]
    action = "cancel" if cancel else "retry"
    label = f"ui7-password-{home}-{action}-{time.time_ns()}"
    print(label, flush=True)
    args = launch_args(q4)
    key = "LocalUI7"
    field = home[:3] + "-retry-field"
    options = dict(net_port=28990, net_serverDedicated=1, si_warmup=1, si_minPlayers=3, si_maxPlayers=4,
                   si_pure=0, bot_minPlayers=0, g_mapRotation=0, g_mapQueue=0, g_mapPick=0,
                   si_mapCycle=arena, g_password=key, si_usePass=1, net_serverClientTimeout=240, developer=1)
    with ExitStack() as stack:
        server = Station(stack, args, label, "server", options, ["+spawnServer", arena])
        server.wait("Server spawned on port 28990", 160)
        root = loopback.OUT / "client1/jkx"
        root.mkdir(parents=True, exist_ok=True)
        favorites = root / "server_favorites.list"
        if favorites.exists():
            stack.callback(favorites.write_bytes, favorites.read_bytes())
        else:
            stack.callback(favorites.unlink, missing_ok=True)
        favorites.write_text("127.0.0.1:28990\n", encoding="ascii")
        cfg = root / (label + ".cfg")
        # The rejection opens a blocking message box before a map is loaded.
        report_gui = "openq4_retainedGui report"
        commands = ["disconnect", "waitMsec 2000", report_gui, *activate(home + "-front-play"),
                    "waitMsec 700", report_gui, *activate("play-join"), "waitMsec 700", report_gui,
                    "openq4_retainedGui event onTabPrevious", "waitMsec 3000", report_gui,
                    f'screenshot "screenshots/{label}-browser.png"', "wait 6",
                    *activate("server-0-classic"), "waitMsec 700",
                    *activate("arena-action0"), "waitMsec 700", report_gui,
                    f'screenshot "screenshots/{label}-password.png"', "wait 6",
                    'openq4_retainedGui number begin "password-entry"', "wait 4",
                    'openq4_retainedGui number replace "password-entry" wrong', "wait 4",
                    'openq4_retainedGui number commit "password-entry"', "waitMsec 700",
                    *activate("arena-join"), "waitMsec 6000", report_gui,
                    f'screenshot "screenshots/{label}.png"', "wait 10"]
        if cancel:
            commands += [*press("back"), "waitMsec 2200", report_gui,
                         *activate(home + "-front-play"), "waitMsec 1000", report_gui]
        else:
            commands += [f'openq4_retainedGui number begin "{field}"', "wait 4",
                         f'openq4_retainedGui number replace "{field}" {key}', "wait 4",
                         f'openq4_retainedGui number commit "{field}"']
        commands.append("echo UI7_RETRY_SENT")
        cfg.write_text("\n".join(commands) + "\n", encoding="ascii")
        stack.callback(cfg.unlink, missing_ok=True)
        # A skipped browser edit would use the valid default and bypass the expected rejection.
        settings = dict(net_port=28991, ui_name="UI7", ui_joined=1, ui_spectate="Play", password=key,
                        cg_hudStyle="classic", si_map=arena, ui_jediHome=home, r_useLightGrid=0,
                        com_showFPS=1, com_showLightCount=1, developer=1, net_clientServerTimeout=240)
        client, log = loopback.launch(args, "client1", settings, ["+exec", cfg.name])
        stack.callback(log.rename, log.with_name(label + ".log"))
        stack.callback(client.wait, timeout=20)
        stack.callback(client.terminate)
        loopback.wait(client, log, "UI7_RETRY_SENT", timeout=60, server=server.proc)
        report = log.read_text(errors="replace")
        check_editors(report, field, cancel)
        server.wait("game denied connection for", 10)
        if cancel:
            after = report.split(f"msgbox.rui focus={field} ", 1)[1]
            if (f"jedi.rui focus={home}-front-play " not in after or "multiplayer.rui focus=play-join " not in after
                    or "client 0 connected." in server.log.read_text(errors="replace")):
                raise RuntimeError([line for line in after.splitlines() if "RETAINED_GUI path=" in line])
            print("Canceled retry and reopened Play on", home, flush=True)
            return
        server.wait("client 0 connected.", 60)
        loopback.wait(client, log, "msec to load " + arena, timeout=90, server=server.proc)
        print("Corrected password accepted on", arena, flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--home", choices=MAPS, action="append")
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--cancel", action="store_true", help="Back out of the rejected password prompt")
    args = parser.parse_args()
    for home in args.home or MAPS:
        run(args.q4.resolve(strict=True), home, args.cancel)
