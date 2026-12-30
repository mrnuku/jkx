# Copyright (C) 2026 JKX
"""Exercise the Classic Korriban clock, radar and result on isolated clients."""
import argparse
from contextlib import ExitStack
import math
from pathlib import Path
import re
import time

from PIL import Image, ImageChops

from jkx_ui_team import Station, launch_args, loopback


def frame(client, name):
    with Image.open(client.root / "screenshots" / f"{client.tag}-{name}.png") as image:
        if image.size != (1280, 720):
            raise ValueError(f"Unexpected drawable {image.size}")
        return image.convert("RGB")


def ink(image, channel, region):
    layers = list(image.crop(region).split())
    primary = layers.pop(channel)
    return ImageChops.subtract(primary, ImageChops.lighter(*layers)).point(lambda v: 255 if v > 70 else 0)


def verify(host, opponent, observer):
    authority = host.log.read_text(errors="replace")
    events = re.findall(r"JKX_SIEGE_(REVEAL|OBJECTIVE) side=1 objective=6", authority)
    if (events != ["REVEAL", "OBJECTIVE"] or '"g_siegeObjectives1" is:"32"' not in authority
            or not re.search(r"MP_STATE time=\d+ gametype=3 phase=5 .* marine=1 strogg=0 ", authority)):
        raise ValueError("Missing final objective, first-team win or game review")
    for client in (host, opponent):
        log = client.log.read_text(errors="replace")
        if ("Vulkan: created swapchain 1280x720" not in log
                or re.findall(r'"ui_voiceMenu" is:"(\d)"', log) != ["1", "0"]
                or any(f"RETAINED_GUI_LOADED guis/hud/{doc}.rui" not in log
                       for doc in ("status_siege", "status_radar", "classic_round"))):
            raise ValueError(f"{client.tag} did not open and dismiss the result")
        # Both views must return to the intermission board after Escape.
        title = frame(client, "closed").crop((500, 48, 780, 110)).convert("L")
        if sum(title.histogram()[200:]) < 200:
            raise ValueError("Missing intermission title")
    body = (360, 240, 920, 460)
    difference = ImageChops.difference(frame(host, "result").crop(body), frame(opponent, "result").crop(body))
    if sum(difference.convert("L").histogram()[160:]) < 500:
        raise ValueError("Expected distinct winner and loser paragraphs")

    timer = (1140, 268, 1230, 305)
    first, later = (ink(frame(host, phase), 0, timer) for phase in ("start", "moved"))
    defend = ink(frame(opponent, "defend"), 1, timer)
    if (min(image.histogram()[255] for image in (first, later, defend)) < 100
            or ImageChops.difference(first, later).histogram()[255] < 30):
        raise ValueError("Missing red timer advance or green defense timer")
    positions = re.findall(r"MP_POSE slot=2 entity=\S+ origin=([-\d.]+) ([-\d.]+)", authority)
    if len(positions) < 2 or math.dist(*[tuple(map(float, xy)) for xy in positions[:2]]) < 100:
        raise ValueError("Insufficient movement for a radar check")
    markers = [ink(frame(observer, name), 1, (1100, 40, 1280, 225)).getbbox()
               for name in ("stationary", "running")]
    if not all(markers) or math.dist(markers[0][:2], markers[1][:2]) < 3:
        raise ValueError(f"Expected a moving teammate arrow, got {markers}")

    def remaining(name):
        r, g, b = frame(host, name).crop((550, 375, 710, 430)).split()
        yellow = ImageChops.subtract(ImageChops.darker(r, g), b).point(lambda v: 255 if v > 70 else 0)
        return max(yellow.crop((0, y, yellow.width, y + 1)).histogram()[255] for y in range(yellow.height))

    widths = [remaining(name) for name in ("hack", "progress", "release")]
    if (not re.search(r"JKX_USE_GATE slot=0 time=\d+ ready=1 holding=1", authority)
            or "RETAINED_GUI_LOADED guis/hud/arena_hacking.rui" not in authority
            or not widths[0] > widths[1] > widths[2] == 0):
        raise ValueError(f"Expected a shrinking then interrupted hacking bar, got {widths}")
    print("Siege result, clocks, radar and hacking passed", markers, widths)


def run(q4):
    arena = "jk3/siege_korriban"
    label = f"ui7-siege-{time.time_ns()}"
    print(label, flush=True)
    options = dict(si_warmup=0, si_useReady=0, si_minPlayers=2, si_countDown=3, si_maxPlayers=4,
                   si_pure=0, bot_minPlayers=0, bot_enable=0, g_mapRotation=0, g_mapQueue=0, g_mapPick=0,
                   g_doWarmup=0, g_matchProfile="casual", g_password="none", si_usePass=0,
                   si_autoBalance=0, g_siegeRespawn=2, g_gameReviewPause=25, si_timeLimit=0, si_gameType="Team DM")
    with ExitStack() as stack:
        setup = loopback.OUT / "client1/jkx" / (label + ".cfg")
        setup.parent.mkdir(parents=True, exist_ok=True)
        setup.write_text("".join(f'set {key} "{value}"\n' for key, value in options.items())
                         + f"spawnServer {arena}\n", encoding="ascii")
        stack.callback(setup.unlink, missing_ok=True)
        clients = []
        for i, team in enumerate(("Marine", "Strogg", "Marine")):
            settings = dict(cg_hudStyle="classic", ui_jediHome="jk3mp", ui_spectate="Play", sys_lang="english",
                            net_port=28990+i, net_serverDedicated=0, ui_autoJoin=1, ui_name=f"Player{i}",
                            si_gameType="Team DM", ui_team=team, cg_drawRadar=1, ui_ready="Ready", siegeclass="none",
                            com_showFPS=1, com_showLightCount=1, developer=1, d_predictionLog=0,
                            net_serverClientTimeout=240, net_clientServerTimeout=240)
            commands = ["+connect", "127.0.0.1:28990"] if i else ["+exec", setup.name]
            client = Station(stack, launch_args(q4), label, f"client{i+1}", settings, commands,
                             clients[0].proc if i else None)
            clients.append(client)
            client.wait(f"msec to load {arena}" if i else "Server spawned on port 28990", 180)
            client.send("waitMsec 2200", "ui_hudScale 1", "cg_drawRadar 1", "cg_drawTimer 1", "cg_drawTeamOverlay 0",
                        "com_showFPS 0", "com_showLightCount 0", "voiceMenuInput key 27 0", "wait 6")
            print("joined", i, flush=True)
        host, opponent, mate = clients
        report = host.send("waitMsec 4200", "openq4_reportMPState")
        teams = re.findall(r"MP_PLAYER slot=\d bot=0 team=(\d) health=[1-9]\d* spectating=0", report)
        if len(teams) != 3 or teams[:2] != ["0", "1"]:
            raise ValueError(report[-2000:])
        observer = clients[int(teams[2])]
        print(teams, flush=True)
        host.shot("start")
        observer.shot("stationary")
        mate.send("set in_movementProbe _forward", "waitMsec 1700", 'set in_movementProbe ""', "waitMsec 600")
        host.send("openq4_reportMPState")
        observer.shot("running")
        host.shot("moved")
        opponent.shot("defend")
        # A temporary timed console exercises the real contact and use path.
        # Korriban has no authored use timer like the ones on Hoth and Desert.
        host.send("d_predictionLog 1", "cg_drawCrosshair 1",
                  'spawn trigger_multiple name ui7hack mins "-128 -128 -96" maxs "128 128 96" '
                  'brush_trigger 1 source_classname trigger_multiple source_spawnflags 4 require_use 1 usetime 5500 wait -1',
                  "wait 20", "set in_movementProbe _use", "waitMsec 900")
        host.shot("hack")
        host.send("waitMsec 1100")
        host.shot("progress")
        host.send('set in_movementProbe ""', "waitMsec 750")
        host.shot("release")
        # The first use reveals the hidden final objective. The second completes it.
        host.send("trigger q3_siege_587", "wait 5", "trigger q3_siege_587", "waitMsec 450",
                  "g_siegeObjectives1", "openq4_reportMPState")
        for client in (host, opponent):
            client.shot("result")
        for client in (host, opponent):
            client.send("ui_voiceMenu", "voiceMenuInput key 27 0", "wait 10", "ui_voiceMenu")
            client.shot("closed")
        verify(host, opponent, observer)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    run(parser.parse_args().q4.resolve(strict=True))
