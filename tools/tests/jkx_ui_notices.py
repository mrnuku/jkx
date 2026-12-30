# Copyright (C) 2026 JKX
"""Exercise ready, countdown and center notices on two isolated Classic clients."""
import argparse
from contextlib import ExitStack
from pathlib import Path
import re
import time

from PIL import Image, ImageChops

from jkx_match_presentation import graph_columns
from jkx_ui_team import MAPS, Station, activate, launch_args, loopback


MESSAGES = ("UI7_INITIAL_LONG_MESSAGE", "UI7_END")


def verify(home, data, folder, tag):
    phases = re.findall(r"^MP_STATE time=\d+ gametype=1 phase=(\d+)", data, re.M)
    toggles = re.findall(r'^"ui_ready" is:"([^"]+)"', data, re.M)
    if phases != ["1", "1", "2", "3", "3"] or toggles != ["Ready", "Not Ready", "Ready"]:
        raise ValueError(f"Unexpected match phases {phases} or readiness changes {toggles}")

    def path(name):
        return folder / f"{tag}-{name}.png"

    def frame(name):
        with Image.open(path(name)) as image:
            if image.size != (1280, 720):
                raise ValueError(f"Unexpected capture size {image.size}")
            return image.convert("L")

    def changed(reference, name, band):
        delta = ImageChops.difference(reference.crop(band), frame(name).crop(band))
        return delta.point(lambda value: 255 if value > 100 else 0)

    # Compare against stationary views on either side of the match restart.
    # Restart can move the observer to an entirely different spawn point.
    waiting = frame("waiting")
    tally = (480, 132, 800, 164)
    if (changed(waiting, "ready", tally).histogram()[255] < 40
            or changed(waiting, "withdrawn", tally).histogram()[255] > 20):
        raise ValueError("Ready tally did not change and return to its initial value")
    if changed(waiting, "countdown", (400, 168, 880, 212)).histogram()[255] < 400:
        raise ValueError("Missing countdown")
    received = re.findall(r"JKX_CENTER_PRINT slot=1 .*?notice=(UI7_\w+)", data)
    if tuple(received) != MESSAGES:
        raise ValueError(f"Unexpected target_print delivery {received}")
    play = frame("play")
    band = (200, 190, 1080, 280)
    initial, short, expired = [changed(play, name, band).getbbox() for name in (*MESSAGES, "expired")]
    if not initial or not short or initial[2] - initial[0] < 2 * (short[2] - short[0]) or expired:
        raise ValueError(f"Incorrect center print extents {initial}, {short}, {expired}")
    if (not re.search(r"NET_IMPAIR_SETTINGS latency=100 jitter=20 drop=5 .*active=1", data)
            or not re.search(r"NET_IMPAIR port=\d+ dir=receive offered=[1-9]\d* dropped=[1-9]\d* "
                             r"duplicated=\d+ released=[1-9]\d*", data)):
        raise ValueError("Missing jitter sample")
    if graph_columns(path("jitter"), home == "jk3mp")[0] < 12:
        raise ValueError("Insufficient visible latency samples")
    if graph_columns(path("restored"), home == "jk3mp")[1]:
        raise ValueError("Loss history remained after recovery")
    print(home, "ready, countdown, center replacement and lagometer passed", flush=True)


def run(q4, home):
    arena = MAPS[home]
    label = f"ui7-notices-{home}-{time.time_ns()}"
    print(label, flush=True)
    args = launch_args(q4)
    options = dict(si_warmup=1, si_useReady=1, si_warmupReadyPercentage=1, si_countDown=6,
                   si_minPlayers=2, si_maxPlayers=4, si_pure=0, bot_minPlayers=0, g_mapRotation=0,
                   g_mapQueue=0, g_mapPick=0, si_mapCycle=arena, g_doWarmup=0, net_serverClientTimeout=240,
                   g_matchProfile="casual", si_teamDamage=0, g_password="none", si_usePass=0, developer=1)
    with ExitStack() as stack:
        # Cmd_Spawn_f requires a local player. Use an actual listen host for
        # target_print and observe the reliable message on its remote peer.
        setup = loopback.OUT / "client1/jkx" / (label + ".cfg")
        setup.parent.mkdir(parents=True, exist_ok=True)
        setup.write_text("".join(f"set {key} {value}\n" for key, value in options.items())
                         + f"spawnServer {arena}\n", encoding="ascii")
        stack.callback(setup.unlink, missing_ok=True)
        settings = dict(cg_hudStyle="classic", ui_jediHome=home, d_predictionLog=1, ui_spectate="Play",
                        ui_ready="Not Ready", sys_lang="english", com_showFPS=1, com_showLightCount=1,
                        cg_centertime=3)
        host_options = dict(settings, net_port=28990, net_serverDedicated=0, ui_autoJoin=1, ui_name="Host")
        host = Station(stack, args, label, "client1", host_options, ["+exec", setup.name])
        host.wait("Server spawned on port 28990", 160)
        host.send("waitMsec 2300", "team free", "waitMsec 1700", "forceMenu commit", "si_useReady",
                  "si_warmupReadyPercentage", "openq4_reportMPState")
        peer_options = dict(settings, net_port=28991, ui_autoJoin=0, ui_name="Peer")
        peer = Station(stack, args, label, "client2", peer_options, ["+connect", "127.0.0.1:28990"], host.proc)
        peer.wait(f"msec to load {arena}", 180)
        peer.send("waitMsec 2300", *activate("join-solo-0"), "waitMsec 1800", "forceMenu commit",
                  "waitMsec 1500", "openq4_reportMPState")
        peer.send("set cg_lagometer 1", "set ui_hudScale 1", "waitMsec 1200", "openq4_reportMPState")
        peer.shot("waiting")
        peer.send("ready", "waitMsec 1300", "ui_ready")
        peer.shot("ready")
        peer.send("notready", "waitMsec 1300", "ui_ready")
        peer.shot("withdrawn")
        peer.send("ready", "waitMsec 1200", "ui_ready")
        host.send("ready", "waitMsec 800", "ui_ready")
        peer.send("openq4_reportMPState")
        peer.shot("countdown")
        peer.send("waitMsec 7500", "openq4_reportMPState")
        peer.shot("play")
        for notice in MESSAGES:
            host.send(f"spawn world_target name {notice} source_classname target_print "
                      f"source_spawnflags 0 message {notice}", f"trigger {notice}")
            peer.shot(notice)
        peer.send("waitMsec 3400")
        peer.shot("expired")
        peer.send("set net_forceSeed 40708", "set net_forceLatency 100", "set net_forceJitter 20",
                  "set net_forceDrop 5", "waitMsec 3600", "netImpairment")
        peer.shot("jitter")
        peer.send("set net_forceLatency 0", "set net_forceJitter 0", "set net_forceDrop 0",
                  "waitMsec 2500", "openq4_reportMPState")
        peer.shot("restored")
        verify(home, peer.log.read_text(errors="replace"), peer.root / "screenshots", peer.tag)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--home", choices=MAPS, action="append")
    parser.add_argument("--q4", type=Path, required=True)
    args = parser.parse_args()
    for home in args.home or MAPS:
        run(args.q4.resolve(strict=True), home)
