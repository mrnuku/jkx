# Copyright (C) 2026 JKX
"""Check MP jump voice decisions under prediction, denial and delayed snapshots."""

import argparse
from pathlib import Path
import re
import shutil

import jkx_mp_prediction as net


ARENAS = ("jk2/ffa_raven", "jk3/ffa2")
ACCEPT = re.compile(r"JKX_JUMP_ACCEPT slot=0 life=(\d+) tick=(\d+) command=(\d+)")
VOICE = re.compile(r"JKX_JUMP_VOICE slot=0 life=(\d+) snapshot=(\d+) starts=(\d+)")
MOVE = re.compile(r"JKX_MOVE client=0 life=(\d+) frame=(\d+) replay=(\d) up=(-?\d+) z=\S+ jump=(\d)")


def actions():
    # An invalid rank request opens the Force menu and consumes input even with auto-join.
    # Leave the muted event in both history slots across the unmute interval.
    commands = ["waitMsec 6000", "openq4_reportMPState", "ui_forceMenu"]
    for label, enabled in (("DENY", 1), ("RETRY", 1), ("DISABLED", 0), ("UNMUTE", 1), ("FRESH", 1)):
        commands.extend([f"echo VOICE_{label}", f"set cg_jumpSounds {enabled}", "cg_jumpSounds"])
        if label != "UNMUTE":
            commands.extend(["set in_movementProbe _moveUp", "in_movementProbe", "waitMsec 400",
                             'set in_movementProbe ""'])
        commands.append("waitMsec 2500")
    return "\n".join(commands + ["echo VOICE_DONE", ""])


def check(arena, authority, local):
    if '"ui_forceMenu" is:"0"' not in local.partition("VOICE_DENY")[0]:
        raise AssertionError("Force allocation menu not confirmed closed before the first press")
    if "JKX_JUMP_ACCEPT" in local or "JKX_JUMP_VOICE" in authority or "JKX_DENY" in local:
        raise AssertionError("Jump decisions crossed the server/client boundary")
    denied = re.findall(r"JKX_DENY slot=0 life=(\d+) frame=\d+ action=jump", authority)
    if len(denied) != 1:
        raise AssertionError(("expected one server rejection", denied))
    life = denied[0]
    net.foundation_retry(authority, "DENY")
    net.foundation_retry(local, "VETO")
    accepted = ACCEPT.findall(authority)
    if len(accepted) != 3 or any(actor != life for actor, _, _ in accepted):
        raise AssertionError(("expected three accepted launches in the same life", life, accepted))
    ticks = [int(row[1]) for row in accepted]
    commands = [int(row[2]) for row in accepted]
    if ticks != sorted(set(ticks)) or commands != sorted(set(commands)):
        raise AssertionError(("duplicate or out-of-order takeoff", accepted))

    before, denied, retry, disabled, unmute, fresh, after = re.split(
        r"(?m)^VOICE_(?:DENY|RETRY|DISABLED|UNMUTE|FRESH|DONE)\s*$", local)
    if VOICE.search(before + denied + unmute + after):
        raise AssertionError("Predicted, rejected or retired jump caused a voice")
    if not re.search(rf"JKX_VETO slot=0 life={life} frame=\d+ jump=1 ", denied):
        raise AssertionError("Missing predicted-jump veto before retry")
    for section, enabled in ((denied, 1), (retry, 1), (disabled, 0), (unmute, 1), (fresh, 1)):
        if f'"cg_jumpSounds" is:"{enabled}"' not in section:
            raise AssertionError(("jump sound setting not applied", enabled, section[:250]))
    replayed = set()
    for section in (denied, retry, disabled, fresh):
        frames = {flag: {frame for actor, frame, replay, up, jumping in MOVE.findall(section)
                         if actor == life and replay == flag and int(up) > 0 and jumping == "1"} for flag in ("0", "1")}
        if not frames["0"]:
            raise AssertionError(("missing local predicted takeoff", section[:250]))
        replayed.update(frames["0"] & frames["1"])
    if not replayed:
        raise AssertionError("No jumping command observed on both first prediction and replay")
    for index, section in enumerate((retry, disabled, fresh)):
        rows = VOICE.findall(section)
        if index == 1 and arena == "jk3/ffa2":
            if rows:
                raise AssertionError(("Academy ignored cg_jumpSounds", rows))
            continue
        # A delayed delivery can trail the authoritative tick, but cannot
        # predate it or consume a different launch from the two-entry history.
        if len(rows) != 1 or rows[0][0] != life or rows[0][2] != "1" or int(rows[0][1]) < ticks[index] or (
                index + 1 < len(ticks) and int(rows[0][1]) >= ticks[index + 1]):
            raise AssertionError(("expected one voice for accepted jump", index, accepted, rows))
    print(arena, "accepted", accepted, "voices", VOICE.findall(local), "replayed frames", len(replayed), flush=True)


def run(args, arena):
    evidence = net.ROOT / ".tmp/jkx/jump-voice" / arena
    evidence.mkdir(parents=True, exist_ok=True)
    for role in ("server", "client1"):
        if not (net.OUT / role / "jkx").is_dir():
            raise FileNotFoundError(net.OUT / role / "jkx")
    script = net.OUT / "client1/jkx/test_jump_voice.cfg"
    with script.open("x", encoding="ascii") as output:
        output.write(actions())
    jobs = []
    try:
        # net.launch omits renderer options for dedicated servers. WinMain
        # also reads r_hiddenWindow to suppress the dedicated console.
        server, authority = net.launch(args, "server", dict(
            net_port=28990, net_serverDedicated=1, net_serverClientTimeout=240, si_pure=0,
            si_warmup=1, si_minPlayers=3, bot_minPlayers=0, si_mapCycle=arena, g_mapRotation=0,
            g_maxForceRank=7, g_forcePowerDisable=0, si_spectators=1, si_maxPlayers=4, developer=1,
            d_rejectFirstInput=1, win_viewlog=0), ["+set", "r_hiddenWindow", "1", "+spawnServer", arena])
        jobs.append((server, authority, "server"))
        net.wait(server, authority, "Server spawned on port 28990", timeout=420)
        client, log = net.launch(args, "client1", dict(
            net_port=28991, ui_name="JumpVoice", forcepowers="7-1-010000000000000111", ui_spectate="Play", ui_ready="Not Ready",
            r_renderApi="vulkan", developer=1, com_showFPS=1, com_showLightCount=1,
            cg_hudStyle="classic", r_useLightGrid=1, win_viewlog=0, net_clientServerTimeout=240,
            net_forceLatency=args.latency, net_forceJitter=args.jitter, net_forceDrop=args.drop, net_forceSeed=40708,
            g_autoExecAfterMapLoad=script.name, g_autoExecAfterMapLoadDelayMs=500), ["+connect", "127.0.0.1:28990"])
        jobs.append((client, log, "client1"))
        net.wait(client, log, re.compile(r"(?m)^VOICE_DONE\s*$|server sent malformed snapshot"), timeout=420, server=server)
        local = log.read_text(errors="replace")
        for marker in (f"Map: {arena}\n", "Renderer API: vulkan", "Vulkan: created swapchain 1280x720", "VOICE_DONE"):
            if marker not in local:
                raise AssertionError((arena, marker, log))
        check(arena, authority.read_text(errors="replace"), local)
    finally:
        for process, path, role in reversed(jobs):
            if process.poll() is None:
                process.kill()
            process.wait()
            if path.exists():
                shutil.copyfile(path, evidence / f"{role}.log")
        script.unlink(missing_ok=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--x", type=int, required=True, help="Secondary display X coordinate")
    parser.add_argument("--arena", choices=ARENAS)
    parser.add_argument("--latency", type=int, default=80)
    parser.add_argument("--jitter", type=int, default=10)
    parser.add_argument("--drop", type=int, default=2)
    parser.set_defaults(lock=False, hud=None, hud_arena=None, deploy=False, packs=False, empty=False,
                        charge_guard=False, kick=False)
    options = parser.parse_args()
    for selected in (options.arena,) if options.arena else ARENAS:
        run(options, selected)
