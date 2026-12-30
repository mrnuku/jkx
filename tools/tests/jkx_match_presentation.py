# Copyright (C) 2026 JKX
"""Staged H26 arena HUD qualification. No map overlays or generated assets."""
import argparse
from contextlib import ExitStack
from pathlib import Path
import re
import shutil
import struct
import time

from PIL import Image

import jkx_mp_prediction as net
from png_codec import read_png

ROOT = net.ROOT

ARENAS = {"jk2": "jk2/ffa_raven", "jk3": "jk3/ffa2"}
ROLES = ("server", "client1", "client2", "client3")
REPORT = "openq4_reportMPState"
IMPAIRMENT = {"net_forceLatency": 100, "net_forceJitter": 20, "net_forceDrop": 5}
CUSTOM = "010000000000000111"
# Only 48 snapshots are visible. Sample across the impairment interval
# so a lost snapshot is less likely to scroll out between captures.
LAG_CAPTURES = tuple(f"lag{i}" for i in range(1, 7))


def verify_presets(data):
    # forcePreset without arguments reports the pending editor build. Rank six
    # leaves 75 points, drops team powers in FFA and trims each stock file.
    sample = data.partition("H26_PRESETS_BEGIN")[2].partition("H26_PRESETS_END")[0]
    drafts = re.findall(r"forcePreset .*?\(forcepowers ([0-7]-[12]-[0-3]{18})\)", sample)
    expected = [f"6-1-{CUSTOM}", "6-1-230300000330003200", "6-2-012330000000000333", f"6-1-{CUSTOM}"]
    if "H26_PRESETS_END" not in data or drafts != expected:
        raise RuntimeError(f"Unexpected Custom, defender, blademaster, Custom sequence: {drafts}")
    if "light/defender" not in sample or "dark/blademaster" not in sample:
        raise RuntimeError("Missing stock Force configurations")
    print("Force drafts", drafts, flush=True)


def check_dials(captures):
    """Check the red health and blue Force arcs in the two quiet FFA fixtures."""
    for leaf in ("hud", "scale", "follow", "returned", "board", "stock"):
        with Image.open(captures[leaf]) as image:
            frame = image.convert("RGB")
        # A cropped corner includes the full-size meters and most of the scaled arcs.
        left = frame.crop((0, 565, 155, 720)).tobytes()
        right = frame.crop((1125, 565, 1280, 720)).tobytes()
        red = sum(r > 120 and r - max(g, b) > 55 for r, g, b in struct.iter_unpack("BBB", left))
        blue = sum(b > 120 and b - r > 55 and b - g > 20 for r, g, b in struct.iter_unpack("BBB", right))
        visible = leaf not in ("board", "stock")
        if (red >= 400) != visible or (blue >= 900) != visible:
            raise RuntimeError(f"{leaf}: expected Classic meters visible={visible}, {red=} {blue=}")


def graph_columns(path, academy=False):
    """At unit scale Academy's taller dial lifts the snapshot band by 25 units."""
    width, height, _, pixels = read_png(path.read_bytes())
    bottom = 359 if academy else 384
    latency = loss = 0
    for column in range(592, 640):
        x = int((column + 0.5) * width / 640)
        red = green = 0
        for y in range((bottom - 24) * height // 480, bottom * height // 480):
            start = 4 * (y * width + x)
            r, g, b = pixels[start:start + 3]
            red += r > 200 and max(g, b) < 60
            green += g > 200 and max(r, b) < 60
        # A dropped snapshot fills the full 24-unit lower band. Allow for edge filtering.
        loss += red >= 22 * height // 480
        latency += green >= 3 * height // 480
    print(path.name, "latency columns", latency, "loss columns", loss, flush=True)
    return latency, loss


def verify_impairment(sample, captures, academy=False):
    if not re.search(r"NET_IMPAIR_SETTINGS latency=100 jitter=20 drop=5 .*?active=1\b", sample):
        raise RuntimeError("Missing active latency, jitter and packet loss report")
    # idAsyncClient opens PORT_ANY independently of the server's net_port.
    receive = re.search(r"NET_IMPAIR port=\d+ dir=receive offered=[1-9]\d* dropped=[1-9]\d* "
                        r"duplicated=\d+ released=[1-9]\d*", sample)
    if not receive:
        raise RuntimeError("No impaired receive traffic with actual packet loss on client3")
    print(receive[0], flush=True)
    graphs = [graph_columns(captures[key], academy) for key in ("hud", *LAG_CAPTURES, "follow", "returned")]
    if max(latency for latency, _ in graphs) < 12 or not any(loss for _, loss in graphs):
        raise RuntimeError("Expected visible latency bars and at least one full-height red gap")


def verify(name, data, host, arena, folder, captures, *, unbaked=False):
    if "Vulkan: created swapchain 1280x720" not in data:
        raise RuntimeError("Missing Vulkan 720p swapchain")
    # First draw and reconnect must use the declarations registered at
    # level load. A disk image cache hit can still hide a late declaration.
    late = re.findall(r"Loading non pre-cached material decl "
                      r"(jk2/crosshairs/crosshair\w+|jk2/classic/(?:digit\d|(?:ammo|force)_tick\d)|"
                      r"jk[23]/classic/(?:force(?:star|circle)\d|menu_buttonback)|"
                      r"jk3/classic/(?:small_shield|t_(?:zero|one|two|three|four|five|six|seven|eight|nine)))\b", data)
    if late:
        raise RuntimeError(f"Late Classic HUD registration {sorted(set(late))}")
    if data.count(f"Map: {arena}\n") < 2:
        raise RuntimeError("Expected initial and reconnect map loads")
    packed = f"LightGrid setup for maps/{arena} used packed data" in data
    if unbaked:
        if packed or data.count('"r_useLightGrid" is:"0"') < 2:
            raise RuntimeError("Expected unbaked UI captures on both loads")
    elif not packed:
        raise RuntimeError("Expected packed lighting")
    if host.count("client 2 connected.") != 2 or "client 2 disconnected." not in host:
        raise RuntimeError("Server did not observe a disconnect and a second admission")
    records = re.findall(r"MP_LOCAL client=(\d+) .*? spectator=(\d+) fake=0 spectating=(\d+)", data)
    phases = re.findall(r"MP_STATE time=\d+ gametype=\d+ phase=(\d+)", data)
    print("states", records, "phases", phases, flush=True)
    if records != [("2", "2", "0"), ("2", "0", "1"), ("2", "2", "0"), ("2", "2", "0")] or phases != ["3"] * 4:
        raise RuntimeError("Expected play, watch slot 0, return to play and reconnect during active DM")
    sample = data.partition("H26_BEGIN")[2].partition("H26_SPECTATE")[0]
    if re.search(r"(?im)^(?:\^\d)?WARNING:.*#str_(900660|912002)", data):
        raise RuntimeError("Force labels missing")
    following = data.partition("H26_SPECTATE")[2].partition("MP_LOCAL client=2")[0]
    if "JKX_MP_HUD local=2 view=0 " not in following:
        raise RuntimeError("Missing HUD of followed player")
    returned = data.partition("H26_RETURN")[2].partition(f"Wrote screenshots/{captures['returned'].name}")[0]
    views = re.findall(r"JKX_MP_HUD local=2 view=(\d+) ", returned)
    if not views or set(views) != {"2"}:
        raise RuntimeError(f"Expected only the local HUD after returning to play before reconnect, got {views}")
    net.check_hud(sample, 2, 3, name)
    stock = sample.partition("H26_STOCK_BEGIN")[2].partition("H26_STOCK_END")[0]
    if not stock or "JKX_MP_HUD local=" in stock or "JKX_MP_BOARD rows=" in stock:
        raise RuntimeError("Classic HUD active during Stock capture")
    for leaf, path in captures.items():
        if f"Wrote screenshots/{path.name}" not in data:
            raise RuntimeError(f"No screenshot confirmation for {leaf}")
        frame = path.read_bytes()
        if frame[:8] != b"\x89PNG\r\n\x1a\n" or struct.unpack(">II", frame[16:24]) != (1280, 720):
            raise RuntimeError(f"Bad capture {path}")
    if captures["stock"].read_bytes() == captures["hud"].read_bytes():
        raise RuntimeError("Identical Classic and Stock screenshots")
    check_dials(captures)
    if "lag1" in captures:
        # Impairment remains active through follow and return. A quiet
        # arena can receive fewer than 50 packets before the scoreboard.
        verify_impairment(data.partition("H26_BEGIN")[2].partition("H26_NET_END")[0], captures,
                          arena == ARENAS["jk3"])
    if "defender" in captures:
        verify_presets(data)
    if "setup" in captures:
        edit = data.partition("X6_SETUP_BEGIN")[2].partition("X6_SETUP_END")[0]
        title = arena.split("/")[0]
        opened = re.findall(rf"Player setup {title} open controls=([1-9]\d*) focus=(\S+)", edit)
        if len(opened) != 1 or edit.count(f"Player setup {title} close") != 1:
            raise RuntimeError(f"Expected exactly one player setup round trip for {title}: {opened}")
        if captures["setup"].read_bytes() == captures["menu"].read_bytes():
            raise RuntimeError("Force and player setup captures match")
        scroll = edit.partition(f"Player setup {title} open controls=")[2]
        if not re.search(rf"Player setup {title} first=\d+ selected=\d+", scroll) or f"Player setup {title} head=" in edit:
            raise RuntimeError("Scrolling must move the viewport without selecting a portrait")
        if '"ui_name" is:"H26_2Q"' not in data.partition("X6_SETUP_END")[2]:
            raise RuntimeError("Edited name was not published after leaving the setup page")
        print("Player setup controls and focus", opened, flush=True)
    print("PASS", arena, folder, flush=True)


def verify_ballot(arena, role, data):
    member = role != "client1"
    for token in ("Vote now! (leader 2)", "X7_PRIVATE", "Vote passed (leader 2)"):
        if (token in data) != member:
            raise RuntimeError(f"Incorrect delivery of {token} to {role}")
    # Academy counts the ballot but deliberately omits the leadership change.
    if ("Voter2^0: is the new team leader." in data) != (member and arena == ARENAS["jk2"]):
        raise RuntimeError(f"Unexpected leader result on {arena} for {role}")


def run_ballot(args, arena, tag, folder, profiles, jobs, logs, cfg, launch, wait):
    """Two red voters, one blue observer. Release the peers only during a live ballot."""
    gates = {}
    shots = {}
    try:
        host = cfg("server", "ballot", [
            "reset g_timeouttospec", "set g_inactivity 0", "set si_minPlayers 2", "set si_maxPlayers 4",
            "set si_warmup 0", "set g_doWarmup 0", "set si_jkRules 0", "set si_powerDuel 0",
            "set si_pure 0", "set si_spectators 1", "set si_timeLimit 0", "set si_fragLimit 99",
            "set bot_minPlayers 0", "set bot_enable 0", "set si_allowVoting 1", "set g_allowVote 1",
            "set g_teamForceBalance 0", "set g_mapRotation 0", f"spawnServer {arena}"])
        launch("server", dict(net_port=28990, net_serverDedicated=1, si_gameType="Team DM"), ["+exec", host])
        net.position_server_console(jobs["server"], args.x)
        wait("server", " entities spawned, ")
        for slot, role in enumerate(ROLES[1:]):
            side = "blue" if slot == 0 else "red"
            shots[role] = profiles[role] / "screenshots" / f"{tag}-{role}.png"
            commands = ["waitMsec 1600", "forceMenu commit", f"team {side}", "waitMsec 5000",
                        "forceMenu commit", "waitMsec 900", REPORT, "echo X7_READY"]
            capture = [f'screenshot "screenshots/{shots[role].name}"', "wait 6", "echo X7_CAPTURE"]
            if slot < 2:
                gate = cfg(role, "gate", ["waitMsec 400", f"exec {tag}_gate.cfg"])
                release = cfg(role, "release", capture + (["waitMsec 1400", "teamvote yes",
                                                           "waitMsec 1700", "echo X7_VOTED"] if slot else []))
                gates[role] = (profiles[role] / release, profiles[role] / gate)
                commands.append(f"exec {gate}")
            else:
                commands += ["callteamvote leader", "say_team X7_PRIVATE", "waitMsec 1800", *capture]
            startup = cfg(role, "start", commands)
            settings = dict(net_port=28991 + slot, ui_name=f"Voter{slot}", ui_retained=1,
                            ui_spectate="Play", ui_ready="Ready", cg_hudStyle="classic", cg_draw2D=1,
                            ui_team="Strogg" if not slot else "Marine", ui_hudScale=1, con_notifyTime=0,
                            sys_lang="english", win_xpos=args.x + 120 * slot, win_ypos=60 + 65 * slot,
                            g_autoExecAfterMapLoad=startup, g_autoExecAfterMapLoadDelayMs=500)
            launch(role, settings, ["+connect", "127.0.0.1:28990"])
            wait(role, "X7_READY")
            if not re.search(rf"MP_LOCAL client={slot} .*? spectating=0", logs[role].read_text(errors="replace")):
                raise RuntimeError(f"{role} failed to enter play")
        wait("client3", "X7_CAPTURE")
        for release, gate in gates.values():
            release.replace(gate)
        wait("client1", "X7_CAPTURE")
        wait("client2", "X7_VOTED")
        for role, shot in shots.items():
            shutil.copyfile(shot, folder / f"{role}.png")
        for role in shots:
            verify_ballot(arena, role, logs[role].read_text(errors="replace"))
        print("Review ballot captures for nominee, counts and opponent exclusion", flush=True)
    finally:
        for proc in reversed(list(jobs.values())):
            if proc.poll() is None:
                proc.kill()
            proc.wait()
        for role, log in logs.items():
            if log.is_file():
                shutil.copyfile(log, folder / f"{role}.log")


def run(args, title, stamp):
    arena = ARENAS[title]
    tag = f"h26_{title}_{'impaired_' if args.impaired else ''}{stamp}"
    folder = ROOT / ".tmp/h26mp" / tag
    folder.mkdir(parents=True)
    print("Evidence:", folder, flush=True)
    for suffix in (".map", ".proc", ".cm" if args.unbaked else ".lightgridpack"):
        if not (net.RUNTIME / "jkx/maps" / arena).with_suffix(suffix).is_file():
            raise FileNotFoundError(f"{arena}{suffix}")
    profiles = {role: net.OUT / role / "jkx" for role in ROLES}
    for profile in profiles.values():
        if not profile.is_dir() or list((profile / "maps" / title).glob(Path(arena).name + ".*")):
            raise RuntimeError(f"Missing profile or map override in {profile}")
    jobs = {}
    logs = {}
    captures = {}
    with ExitStack() as cleanup:
        def cfg(role, label, commands):
            path = profiles[role] / f"{tag}_{label}.cfg"
            with path.open("x", encoding="ascii") as stream:
                cleanup.callback(path.unlink, missing_ok=True)
                stream.write("\n".join(commands) + "\n")
            shutil.copyfile(path, folder / f"{role}-{label}.cfg")
            return path.name

        def shot(leaf):
            prefix = f"mp-{tag}" if leaf in ("hud", "stock", "scale", "board") else tag
            path = profiles["client3"] / "screenshots" / f"{prefix}-{leaf}.png"
            captures[leaf] = path
            return f'screenshot "screenshots/{path.name}"'

        def launch(role, settings, command):
            logname = f"logs/{tag}.log"
            settings.update(logFileName=logname, r_renderApi="vulkan", developer=1, d_assets=2, com_showFPS=0,
                            net_forceLatency=0, net_forceJitter=0, net_forceDrop=0,
                            net_serverClientTimeout=240, net_clientServerTimeout=240)
            logs[role] = profiles[role] / logname
            jobs[role], _ = net.launch(args, role, settings, command)

        def wait(role, token):
            net.wait(jobs[role], logs[role], token, timeout=420, server=jobs["server"])

        if args.team_ballot:
            run_ballot(args, arena, tag, folder, profiles, jobs, logs, cfg, launch, wait)
            return

        # The stale-command fixture uses the same isolated server profile
        # and can leave a two-second timeout archived. Use the arena default
        # while clients load the HUD and warm up their first Vulkan frames.
        server = cfg("server", "host", [
            "reset g_timeouttospec", "g_timeouttospec", "set g_inactivity 0",
            "set si_minPlayers 2", "set si_maxPlayers 4", "set si_warmup 1", "set si_useReady 0",
            "set si_countDown 4", "set g_doWarmup 0", "set si_jkRules 0", "set si_powerDuel 0",
            "set si_pure 0", "set si_spectators 1", "set si_timeLimit 0", "set si_fragLimit 20",
            "set bot_minPlayers 0", "set bot_enable 0", "set g_mapRotation 0", "set g_mapPick 0",
            "set g_mapQueue 0", f"set si_mapCycle {arena}", f"spawnServer {arena}"])
        rejoined = cfg("client3", "rejoined", [
            "r_useLightGrid",
            "waitMsec 1500", "forceMenu commit", "team free", "waitMsec 5000", "forceMenu commit", "waitMsec 900", REPORT, shot("rejoined"), "wait 6", "echo H26_DONE"])
        # The board dismissal is asynchronous. Resume the capture sequence only
        # once the local HUD has actually drawn again.
        gate = cfg("client3", "gate", ["waitMsec 150", f"exec {tag}_gate.cfg"])
        # Seed the port before connecting but impair only the observer's gameplay.
        # Avoid losing the initial handshake or the explicit disconnect on reconnect.
        enable = []
        measure = []
        disable = []
        if args.impaired:
            enable = [f"set {key} {value}" for key, value in IMPAIRMENT.items()]
            enable.append("set cg_lagometer 1")
            for key in LAG_CAPTURES:
                measure.extend(["waitMsec 800", shot(key)])
            measure.append("netImpairment")
            disable = ["netImpairment", "echo H26_NET_END", *(f"set {key} 0" for key in IMPAIRMENT)]
            disable.extend(["set cg_lagometer 0", "waitMsec 1000"])
        presets = []
        if args.force_presets:
            presets = ["echo H26_PRESETS_BEGIN", "forcePreset", "forcePreset load defender",
                       "waitMsec 350", "forcePreset", shot("defender"), "wait 6",
                       "forcePreset load blademaster", "waitMsec 350", "forcePreset", shot("blademaster"),
                       "wait 6", "forcePreset custom", "forcePreset", "echo H26_PRESETS_END"]
        setup = []
        if args.player_setup:
            # Hit Apply, then the title's Configure Force button. Reset to the
            # virtual origin before each move so previous hover cannot leak in.
            # Apply is centered. Preserve the setup scrollbar destination
            # when moving from the Force page's new button position.
            setup = ["echo X6_SETUP_BEGIN", "forceMenu move -640 -480", "forceMenu move 320 424",
                     "forceMenu click", "waitMsec 850", shot("setup"), "wait 6",
                     # Scroll by one arrow without selecting a new model, then edit
                     # at both ends of the draft and publish through the Force page.
                     "forceMenu move 185 -210" if title == "jk2" else "forceMenu move 116 -123",
                     "forceMenu click", "forceMenu release", "forceMenu move -640 -480",
                     "forceMenu move 220 90" if title == "jk2" else "forceMenu move 80 66",
                     "forceMenu click", "forceMenu release",
                     *(["forceMenu insert"] if title == "jk2" else []),  # Outcast starts in overstrike.
                     "forceMenu char 88", "forceMenu char 8",
                     "forceMenu end", "forceMenu char 81", "forceMenu enter", "waitMsec 500",
                     shot("edited"), "wait 6", "forceMenu move -640 -480",
                     f"forceMenu move {410 if title == 'jk2' else 330} 364", "forceMenu click",
                     "waitMsec 600", "echo X6_SETUP_END"]
        observer = cfg("client3", "sample", [
            "r_useLightGrid",
            "waitMsec 1500", "team free", "waitMsec 5500", "forceMenu open", "waitMsec 1600", shot("menu"),
            "wait 6", *setup, *presets, "forceMenu commit", *(["ui_name"] if setup else []), *enable, "waitMsec 3800", "echo H26_BEGIN", REPORT, "say H26",
            "waitMsec 2200", shot("hud"), *measure,
            "wait 4", "testScoreboard 4200", "waitMsec 1800", shot("board"), "wait 5", "testScoreboard 1",
            "waitMsec 1500", "echo H26_CLOSE", f"exec {gate}"])
        remaining = cfg("client3", "postboard", [
            "set ui_hudScale 1.25", "waitMsec 650", shot("scale"), "wait 4",
            "set ui_hudScale 1", "set cg_hudStyle stock", "waitMsec 800", "echo H26_STOCK_BEGIN",
            shot("stock"), "waitMsec 1200", "echo H26_STOCK_END", "set cg_hudStyle classic",
            "waitMsec 4000", "echo H26_SPECTATE", "set ui_spectate Spectate", "waitMsec 9500",
            "follow 0", "waitMsec 1700", "forceMenu commit", "waitMsec 700", REPORT, shot("follow"), "wait 6",
            *(["follow free", "waitMsec 1500"] if args.follow_free else []),
            "team free", "waitMsec 6500", REPORT, "echo H26_RETURN", "waitMsec 2300", shot("returned"),
            "wait 6", *disable, f"set g_autoExecAfterMapLoad {rejoined}", "reconnect"])
        try:
            host = dict(net_port=28990, net_serverDedicated=1)
            if args.force_presets:
                host.update(g_maxForceRank=6, g_forceBasedTeams=0, g_weaponDisable=0, g_forcePowerDisable=0,
                            g_jediVmerc=0)
            launch("server", host, ["+exec", server])
            net.position_server_console(jobs["server"], args.x)
            wait("server", "Server spawned on port 28990")
            wait("server", " entities spawned, ")
            if f"Map: {arena}\n" not in logs["server"].read_text(errors="replace"):
                raise RuntimeError("Server did not load the requested arena")
            for slot, role in enumerate(ROLES[1:]):
                startup = observer if slot == 2 else cfg(role, "idle", [
                    "waitMsec 1500", "team free", "waitMsec 4200", "forceMenu commit", REPORT, "echo H26_PEER_READY"])
                settings = dict(net_port=28991 + slot, ui_name=f"H26_{slot}", ui_retained=1,
                                ui_spectate="Play", ui_ready="Ready", cg_hudStyle="classic", cg_draw2D=1,
                                ui_hudScale=1, con_notifyTime=0, r_useLightGrid=int(not args.unbaked), sys_lang="english",
                                win_xpos=args.x + 120 * slot, win_ypos=60 + 65 * slot,
                                g_autoExecAfterMapLoad=startup, g_autoExecAfterMapLoadDelayMs=500)
                if args.force_presets:
                    settings["forcepowers"] = f"7-1-{CUSTOM}"
                if args.impaired and slot == 2:
                    settings["net_forceSeed"] = 40708
                launch(role, settings, ["+connect", "127.0.0.1:28990"])
                if slot == 2:
                    wait(role, "H26_CLOSE")
                    net.wait(jobs[role], logs[role], re.compile(r"H26_CLOSE(?s:.*?)JKX_MP_HUD local=2 view=2 "), timeout=25, server=jobs["server"])
                    dest = profiles[role] / gate
                    (profiles[role] / remaining).replace(dest)
                    print("HUD resumed after board", flush=True)
                wait(role, "H26_DONE" if slot == 2 else "H26_PEER_READY")
                data = logs[role].read_text(errors="replace")
                if f"Map: {arena}\n" not in data or not re.search(rf"MP_LOCAL client={slot} .*? spectating=0", data):
                    raise RuntimeError(f"Expected {role} in play on {arena}")
            verify(tag, data, logs["server"].read_text(errors="replace"), arena, folder, captures, unbaked=args.unbaked)
        finally:
            for process in reversed(list(jobs.values())):
                if process.poll() is None:
                    process.kill()
                process.wait()
            for role, log in logs.items():
                if log.is_file():
                    shutil.copyfile(log, folder / f"{role}.log")
            for leaf, path in captures.items():
                if path.is_file():
                    shutil.copyfile(path, folder / f"{leaf}.png")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--x", type=int, default=3840)
    parser.add_argument("--title", choices=(*ARENAS, "both"), default="both")
    parser.add_argument("--unbaked", action="store_true", help="Qualify UI with light grids disabled on development maps")
    parser.add_argument("--team-ballot", action="store_true", help="Capture a private Team DM ballot and chat")
    parser.add_argument("--player-setup", action="store_true", help="Exercise Apply and return to Force via the player page")
    parser.add_argument("--impaired", action="store_true",
                        help="Check the Classic lagometer with 100 ms delay, 20 ms jitter and 5%% loss on client3")
    parser.add_argument("--follow-free", action="store_true",
                        help="Leave follow explicitly before team free instead of returning directly from follow")
    parser.add_argument("--force-presets", action="store_true",
                        help="Check rank-six legalization and restoration of a custom Force draft")
    parser.set_defaults(lock=None, hud=None, hud_arena=False, trick=None, deploy=False, packs=False, empty=False,
                        charge_guard=False, kick=False)
    options = parser.parse_args()
    options.q4 = options.q4.resolve(strict=True)
    stamp = str(time.time_ns())
    for game in (ARENAS if options.title == "both" else (options.title,)):
        run(options, game, stamp)
