# Copyright (C) 2026 JKX
"""Launch Classic listen matches through Begin on the staged Vulkan client."""
import argparse
from pathlib import Path
import re
import time

from jkx_classic_runtime import PROFILE, ROOT, RUNTIME, native_run, preserve_profile
from jkx_encounter_menu import activate, press
from jkx_ui_arena_match import MAPS


def listen(q4, home, touch):
    arena = MAPS[home]
    label = f"listen-{home}-{time.time_ns()}"
    game = PROFILE / "jkx"
    cfg = game / "configs" / (label + ".cfg")
    cfg.parent.mkdir(exist_ok=True, parents=True)
    options = dict(r_screen=1, r_mode=-1, r_windowWidth=1280, r_windowHeight=720,
                   r_customWidth=1280, r_customHeight=720, r_borderless=0, r_borderlessDefaultMigrated=1,
                   r_fullscreenDesktop=0, r_multiSamples=0, in_mouse=0, in_joystick=0, s_noSound=1,
                   ui_retained=1, cg_hudStyle="classic", ui_jediHome=home, ui_retainedReducedMotion=int(touch),
                   ui_interfaceVariant="touch" if touch else "desktop", net_port=28996)
    args = [token for key, value in options.items() for token in ("+set", key, str(value))]
    # Keep launch arguments below Common.cpp's 64-command startup limit.
    commands = ["disconnect", "waitMsec 2000", "ui_interfaceVariantActive",
                "net_menulanserver 1", "net_serverMenuDedicated 0", "ui_blueteam1 1", "ui_redteam1 1",
                "si_maxPlayers 2", f"si_map {arena}", "si_warmup 0", "bot_enable 1",
                "com_skipLoadingContinue 1", "com_showFPS 1", "com_showLightCount 1"]

    expected = []

    def observe(key, page="createserver"):
        commands.extend(["waitMsec 650", "openq4_retainedGui report"])
        expected.append((page + ".rui", key))

    commands.extend(activate(home + "-front-play"))
    observe("play-join", "multiplayer")
    commands.extend(activate("play-create"))
    observe("host-mode")
    commands.extend(activate("host-slot1"))
    observe("jk-bot-choice")
    for action in ("accept", "down", "accept"):
        commands.extend(press(action))
    observe("host-slot1")
    commands.append("ui_blueteam1")
    if home == "jk3mp":
        commands.extend(activate("host-quick"))
        observe("quick-bot1")
        commands.extend(activate("quick-bot1"))
        observe("quick-picker-choice")
        for action in ("accept", "down", "accept"):
            commands.extend(press(action))
        observe("quick-bot1")
        commands.extend(press("back"))
        observe("host-quick")
        commands.append("ui_blueteam1")
    commands.extend(["si_map", "si_gameType", "net_ip", *activate("host-begin")])
    # Begin appends SpawnServer, which in turn appends ui_quickBots.
    # Use one vstr per queue handoff so quit cannot overtake either.
    commands.extend(['set ui7AfterLaunch "vstr ui7Probe"',
                     'set ui7Probe "waitMsec 4500; net_LANServer; net_serverDedicated; si_map; getviewpos; '
                     'serverInfo; status; botlist; disconnect; waitMsec 1600; ui_jediHome; openq4_retainedGui report; quit"',
                     "vstr ui7AfterLaunch"])
    expected.append(("jedi.rui", home + "-front-play"))
    with cfg.open("x", encoding="ascii") as stream:
        stream.write("\n".join(commands) + "\n")
    try:
        native_run(RUNTIME / "jkx.exe", RUNTIME, q4, PROFILE, ROOT / ".tmp/jkx/runtime-cache",
                   label, args + ["+exec", "configs/" + cfg.name], 240, arena_mode="DM",
                   visible=False, render_api="vulkan", script_quits=True)
    finally:
        cfg.unlink()
    path = game / "logs" / (label + ".log")
    verify(path, home, options["ui_interfaceVariant"], expected)


def verify(path, home, interface, expected):
    log = path.read_text(encoding="utf-8", errors="replace")
    arena = MAPS[home]
    bot = "Cultist" if home == "jk3mp" else "Desann"
    focus = re.findall(r"RETAINED_GUI path=guis/menu/(?:touch/)?(\S+) focus=(\S+)", log)
    slots = re.findall(r'"ui_blueteam1" is:"(\d+)"', log)
    if focus != expected or slots != (["2", "3"] if home == "jk3mp" else ["2"]):
        raise ValueError(f"{path}: unexpected host flow {focus}, slots {slots}")
    receipts = ['Vulkan: created swapchain 1280x720', f'"ui_interfaceVariantActive" is:"{interface}"',
                '"net_ip" is:"127.0.0.1"', f"msec to load {arena}", "client 0 connected.",
                '"net_LANServer" is:"1"', '"net_serverDedicated" is:"0"', f"si_map = {arena}",
                f"addbot: '{bot}' joined as client 1", "1 bot,", "navmesh ready",
                "si_gametype = DM", "Game Map Shutdown", f'"ui_jediHome" is:"{home}"']
    players = re.findall(r"^ *([01]) +\d+ +playing +\S+ +(local|bot)\b", log, re.M)
    if players != [("0", "local"), ("1", "bot")]:
        raise ValueError(f"{path}: unexpected active players {players}")
    missing = [line for line in receipts if line not in log]
    if missing or re.search(r"RETAINED_GUI_OPERATION \S+ failed", log):
        raise ValueError(f"{path}: listen launch failed, missing {missing}")
    print(f"Passed {path} slots {slots}", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--home", choices=MAPS, action="append")
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--touch", action="store_true")
    args = parser.parse_args()
    if not PROFILE.resolve(strict=True).is_relative_to((ROOT / ".tmp").resolve()):
        parser.error("Use an isolated test profile")
    for variant in args.home or MAPS:
        with preserve_profile():
            listen(args.q4.resolve(strict=True), variant, args.touch)
