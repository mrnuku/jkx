# Copyright (C) 2026 JKX
"""Exercise Classic team and ballot menus through two isolated Vulkan clients."""
import argparse
from contextlib import ExitStack
from pathlib import Path
import re
import time
from types import SimpleNamespace

from jkx_ui_arena_match import MAPS, activate, loopback, press


class Station:
    """Synchronize independent command buffers at log markers, without OS input."""
    def __init__(self, stack, args, label, role, settings, launch, server=None):
        self.tag = label + "-" + role
        self.server = server
        self.number = 0
        self.root = loopback.OUT / role / "jkx"
        self.root.mkdir(parents=True, exist_ok=True)
        self.scripts = [self.root / f"{self.tag}-{n}.cfg" for n in range(2)]
        for path in self.scripts:
            path.write_text(self.poll(path), encoding="ascii")
            stack.callback(path.unlink, missing_ok=True)
        self.temp = self.root / (self.tag + ".next")
        stack.callback(self.temp.unlink, missing_ok=True)
        if server:
            settings.update(g_autoExecAfterMapLoad=self.scripts[0].name, g_autoExecAfterMapLoadDelayMs=500)
        else:
            launch = [*launch, "+exec", self.scripts[0].name]
        self.proc, self.log = loopback.launch(args, role, settings, launch)
        stack.callback(self.stop)

    def stop(self):
        if self.proc.poll() is None:
            self.proc.terminate()
        self.proc.wait(timeout=20)
        if self.log.exists():
            self.log.rename(self.log.with_name(self.tag + ".log"))

    def wait(self, token, timeout=60):
        loopback.wait(self.proc, self.log, token, timeout=timeout, server=self.server)

    @staticmethod
    def poll(path):
        return f'waitMsec 300\nexec "{path.name}"\n'

    def send(self, *commands):
        # Hand off to the other script before acknowledging. No input can
        # repeat if the orchestrator stalls while the renderer keeps running.
        current, following = self.scripts
        following.write_text(self.poll(following), encoding="ascii")
        self.number += 1
        marker = f"UI7_{self.number:04d}"
        payload = "\n".join([f"echo BEGIN_{marker}", *commands, f"echo END_{marker}", self.poll(following)])
        self.temp.write_text(payload, encoding="ascii")
        self.temp.replace(current)
        self.wait("END_" + marker)
        self.scripts.reverse()
        return self.log.read_text(errors="replace").partition("BEGIN_" + marker)[2].partition("END_" + marker)[0]

    def shot(self, name):
        image = f"screenshots/{self.tag}-{name}.png"
        response = self.send("waitMsec 500", f'screenshot "{image}"', "wait 5")
        if "Wrote " + image not in response or not (self.root / image).is_file():
            raise RuntimeError(f"Missing {image}")


def pause_at(x):
    return ["classicControls pause", "wait 5", "classicControls move -640 -480",
            f"classicControls move {x} 16", "classicControls click", "wait 5"]


def launch_args(q4):
    return SimpleNamespace(q4=q4, x=0, hud=None, lock=False, deploy=False, packs=False, empty=False,
                           charge_guard=False, kick=False, hud_arena=None, hud_only=True)


def verify_teams(state):
    participants = re.findall(r"MP_PLAYER slot=(\d+) bot=0 team=(\d+) health=\d+ spectating=0 wantSpectate=0 ingame=1", state)
    if participants != [("0", "0"), ("1", "1")]:
        raise ValueError(f"Expected two opposing players, got {participants}")


def verify_votes(authority, clients):
    settings = re.findall(r'"g_doWarmup" is:"([01])"', authority)
    if settings != ["0", "0", "1"]:
        raise ValueError(f"Unexpected warmup sequence {settings}")
    for log in (authority, *clients):
        ballots = re.findall(r"^(g_doWarmup 1|Vote failed|Vote passed)\s*$", log, re.M)
        if ballots != ["g_doWarmup 1", "Vote failed", "g_doWarmup 1", "Vote passed"]:
            raise ValueError(f"Unexpected ballot results {ballots}")
    for log in clients:
        if "Vulkan: created swapchain 1280x720" not in log or "status_team.rui" not in log:
            raise ValueError("Missing staged Classic team status or Vulkan drawable")


def verify_setup(home, setup, back):
    if (f"settings.rui focus={home[:3]}-setup-video " not in setup
            or re.search(r"RETAINED_GUI_OPERATION \S+ failed", setup + back)
            or re.findall(r'"ui_classicControls" is:"(-?\d+)"', back) != ["-1", "0"]):
        raise ValueError("Setup did not restore the pause menu and release input")
    verify_teams(back)


def run(q4, home):
    arena = MAPS[home]
    label = f"ui7-team-{home}-{time.time_ns()}"
    print(label, flush=True)
    args = launch_args(q4)
    options = dict(net_port=28990, net_serverDedicated=1, si_warmup=0, si_minPlayers=2, si_maxPlayers=4,
                   si_gameType="Team DM", si_pure=0, bot_minPlayers=0, g_mapRotation=0, g_mapQueue=0,
                   si_mapCycle=arena, si_autoBalance=0, d_predictionLog=0, net_serverClientTimeout=240,
                   si_allowVoting=1, si_voteFlags=0, g_allowVote=-1, g_doWarmup=0, si_useReady=0)
    with ExitStack() as stack:
        server = Station(stack, args, label, "server", options, ["+spawnServer", arena])
        server.wait("Server spawned on port 28990", 160)
        server.send("g_doWarmup")
        clients = []
        for i in range(2):
            settings = dict(net_port=28991+i, ui_autoJoin=0, cg_hudStyle="classic", ui_jediHome=home,
                            d_predictionLog=0, ui_name=f"Player{i}", sys_lang="english",
                            com_showFPS=1, com_showLightCount=1, ui_spectate="Play")
            client = Station(stack, args, label, f"client{i+1}", settings,
                             ["+connect", "127.0.0.1:28990"], server.proc)
            clients.append(client)
            client.wait(f"msec to load {arena}", 180)
            welcome = client.send("waitMsec 2300", "openq4_retainedGui report",
                                  *activate(f"join-slot-{i}"), "waitMsec 2000", "forceMenu commit", "waitMsec 1200")
            if "mp_welcome.rui focus=join-slot-2" not in welcome or re.search(r"RETAINED_GUI_OPERATION \S+ failed", welcome):
                raise ValueError(welcome[-1200:])
            print("joined", i, flush=True)
        verify_teams(server.send("openq4_reportMPState"))
        for client in clients:
            client.send("com_showFPS 0", "com_showLightCount 0", "cg_drawTeamOverlay 1", "waitMsec 800")
            client.shot("team")
        # Reverse callers for the second ballot to respect the call cooldown.
        for index, (caller, voter) in enumerate((clients, clients[::-1])):
            proposal = caller.send(*pause_at(530), "classicControls previous", "classicControls enter",
                                   "waitMsec 1200", "ui_classicControls")
            voter.send(*pause_at(460), "classicControls down" if index else "classicControls up")
            voter.shot("yes" if index else "no")
            answer = voter.send("classicControls enter", "waitMsec 4500", "ui_classicControls")
            if any('"ui_classicControls" is:"0"' not in text for text in (proposal, answer)):
                raise ValueError("Vote did not release input")
            server.send("g_doWarmup")
        verify_votes(server.log.read_text(errors="replace"), [c.log.read_text(errors="replace") for c in clients])
        print("Team and ballot checks passed", flush=True)
        setup = clients[0].send("classicControls setup", "waitMsec 1400", *activate(home[:3] + "-setup-video"),
                                "waitMsec 450", "openq4_retainedGui report")
        clients[0].shot("setup")
        back = clients[0].send(*press("back"), "waitMsec 1400", "ui_classicControls", "classicControls close",
                               "waitMsec 300", "ui_classicControls", "openq4_reportMPState")
        verify_setup(home, setup, back)
        verify_teams(server.send("openq4_reportMPState"))
        print("Setup return passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--home", choices=MAPS, action="append")
    parser.add_argument("--q4", type=Path, required=True)
    args = parser.parse_args()
    for home in args.home or MAPS:
        run(args.q4.resolve(strict=True), home)
