# Copyright (C) 2026 JKX
"""Verify Classic listen-server popups and timed team chat without OS input."""
import argparse
from contextlib import ExitStack
from pathlib import Path
import re
import time

from PIL import Image, ImageChops

from jkx_ui_team import MAPS, Station, launch_args, loopback


def verify(host, home):
    log = host.log.read_text(errors="replace")
    academy = home == "jk3mp"
    expected = "1010" if academy else "100"
    if re.findall(r'"ui_voiceMenu" is:"([01])"', log) != list(expected):
        raise ValueError("Unexpected input ownership after opening and canceling bot and voice panels")
    if ("Vulkan: created swapchain 1280x720" not in log
            or any(f"RETAINED_GUI_LOADED guis/hud/{doc}.rui" not in log
                   for doc in ("arena_popup", "classic_cursor", "status_chat"))
            or re.findall(r"^MP_PLAYER slot=(\d+) bot=(\d+) team=(\d+)", log, re.M) != [("0", "0", "0")] * 2):
        raise ValueError("Expected the same lone red host and all three Classic documents")

    def frame(name):
        with Image.open(host.root / "screenshots" / f"{host.tag}-{name}.png") as image:
            return image.convert("RGB")

    # Compare only the part to the right of the popup. A spawn facing
    # ceiling lights can have more white pixels than the waiting text.
    delta = ImageChops.difference(frame("bot").convert("L"), frame("play").convert("L"))

    def changes(y):
        return sum(delta.crop((700, y - 4, 840, y + 34)).histogram()[80:])

    normal = 90 if academy else 36
    if changes(282) < 300 or changes(normal) < 300:
        raise ValueError("Waiting message did not clear the picker and return on cancel")

    # Isolate the colored message body, excluding the moving blade and the dials.
    # Underscores can produce a detached last scanline in each row.
    def rows(name):
        r, g, b = frame(name).crop((160, 300, 360, 510)).split()
        ink = ImageChops.subtract(ImageChops.darker(r, b), g).point(lambda v: 255 if v > 120 else 0)
        lines = [y for y in range(ink.height) if ink.crop((0, y, ink.width, y + 1)).histogram()[255] > 8]
        return sum(y - prev > 4 for prev, y in zip([-10] + lines, lines))

    if (re.findall(r"UI7_LINE_(\d)", log) != list("012345")
            or [rows(name) for name in ("play", "chat", "expired")] != [0, 5 if academy else 4, 0]):
        raise ValueError("Team chat delivery, row capacity or expiration failed")
    print(home, "popup, warmup and chat checks passed", flush=True)


def run(q4, home):
    arena = MAPS[home]
    label = f"ui7-popup-{home}-{time.time_ns()}"
    print(label, flush=True)
    options = dict(si_warmup=0, si_useReady=0, si_minPlayers=2, si_maxPlayers=4, si_pure=0,
                   bot_minPlayers=0, g_mapRotation=0, g_mapQueue=0, g_mapPick=0, si_mapCycle=arena,
                   g_doWarmup=0, g_matchProfile="casual", g_password="none", si_usePass=0,
                   si_gameType="Team DM", si_autoBalance=0)
    with ExitStack() as stack:
        setup = loopback.OUT / "client1/jkx" / (label + ".cfg")
        setup.parent.mkdir(parents=True, exist_ok=True)
        setup.write_text("".join(f'set {key} "{value}"\n' for key, value in options.items())
                         + f"spawnServer {arena}\n", encoding="ascii")
        stack.callback(setup.unlink, missing_ok=True)
        settings = dict(cg_hudStyle="classic", ui_jediHome=home, ui_spectate="Play", sys_lang="english",
                        net_port=28990, net_serverDedicated=0, ui_autoJoin=1, ui_name="Host", bot_enable=1,
                        com_showFPS=1, com_showLightCount=1, d_predictionLog=0)
        host = Station(stack, launch_args(q4), label, "client1", settings, ["+exec", setup.name])
        host.wait("Server spawned on port 28990", 160)
        host.send("waitMsec 2300", "team red", "waitMsec 1700", "forceMenu commit", "waitMsec 1800",
                  "ui_hudScale 1", "openq4_reportMPState")
        host.send("ui_addbot 0", "wait 10", "ui_voiceMenu")
        host.shot("bot")
        # Right changes the roster entry. Click Team one row below Name.
        host.send("voiceMenuInput key 136 0", "voiceMenuInput move 0 30", "voiceMenuInput key 187 0")
        host.shot("team")
        host.send("voiceMenuInput key 27 0", "wait 6", "ui_voiceMenu", "voicechat", "wait 10", "ui_voiceMenu")
        if home == "jk3mp":
            host.shot("voice")
            host.send("voiceMenuInput key 13 0", "wait 8")
            host.shot("group")
            host.send("voiceMenuInput key 27 0", "wait 6", "ui_voiceMenu")
        host.send("openq4_reportMPState")
        host.shot("play")
        host.send("ui_hudScale 1.25", "cg_lagometer 1", "cg_teamChatHeight 4", "cg_teamChatTime 4500",
                  "cg_chatBox 4500", "waitMsec 700")
        for i in range(6):
            host.send(f"say_team UI7_LINE_{i}")
        host.shot("chat")
        host.send("waitMsec 4700")
        host.shot("expired")
        verify(host, home)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--home", choices=MAPS, action="append")
    parser.add_argument("--q4", type=Path, required=True)
    args = parser.parse_args()
    for home in args.home or MAPS:
        run(args.q4.resolve(strict=True), home)
