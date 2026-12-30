# Copyright (C) 2026 JKX
"""Isolated Academy X-wing Use, lift and snapshot recovery on the JKX contact fixture."""

import argparse
from contextlib import ExitStack
from pathlib import Path
import re
import time

import jkx_mp_prediction as net
from mp_round_remote_smoke import write_script

ARENA = "jk3/pit_mp_v10"
REPORT = "openq4_reportMPState\nopenq4_reportMPWorld v10_ship\n"
GATE = "fighter_gate.cfg"
START = "fighter_start.cfg"


def commands(loss, observer, death, tag=None):
    # Both queues are released together. Let the spectator sample after the
    # pilot's packet arrives and before the next handoff can take effect.
    if observer:
        return f"""echo FIGHTER_BEGIN
{REPORT}waitMsec 2700
{REPORT}waitMsec 920
{REPORT}waitMsec {loss or 320}
waitMsec 1950
{REPORT}waitMsec 2200
{REPORT}echo FIGHTER_DONE
"""
    leave = "kill" if death else "set in_movementProbe _use"

    def shot(stage):
        return f'screenshot "screenshots/{tag}-{stage}.png"\n' if tag else ""

    return f"""echo FIGHTER_BEGIN
{REPORT}{shot("before")}viewpos
waitMsec 400
set in_movementProbe _use
waitMsec 192
set in_movementProbe ""
waitMsec 2350
{REPORT}{shot("mounted")}set in_movementProbe _moveUp
waitMsec 240
set in_movementProbe ""
waitMsec 280
{REPORT}set net_forceDrop {100 if loss else 0}
net_forceDrop
waitMsec {loss or 320}
set net_forceDrop 0
net_forceDrop
waitMsec 2900
{REPORT}{shot("landed")}{leave}
waitMsec 128
set in_movementProbe ""
waitMsec 1450
{REPORT}{shot("released")}viewpos
echo FIGHTER_DONE
"""


def overlay(cleanup, roles, panel=False):
    source = net.RUNTIME / "jkx/maps/jk3/pit_mp_contact.map"
    data = source.read_bytes()
    if data.count(b'"title" "jk3"') != 1 or data.count(b'"origin" "312 -1128 216"') != 1:
        raise ValueError("Unexpected contact map")
    data, n = re.subn(rb'\{[^{}]*"name" "duel_start_1"[^{}]*\}', b'', data)
    if n != 1 or data.count(b'"angle" "90"') != 1:
        raise ValueError("Unexpected contact starts")
    # The 460-wide ship's trailing face is 36 units from the spawn.
    # Ground at 192. Hull bottom is origin + 24 - height/2.
    data = data.replace(b'"angle" "90"', b'"angle" "0"') + b"""
{
"classname" "func_static"
"name" "v10_pad"
"solid" "1"
"origin" "578 -1128 176"
"mins" "-230 -230 0"
"maxs" "230 230 16"
}
{
"classname" "jk3_vehicle_x-wing"
"name" "v10_ship"
"origin" "578 -1128 235"
"angle" "0"
"trace_vehicle" "1"
"neverDormant" "1"
}
"""
    for role in ("server", *roles):
        profile = net.OUT / role / "jkx"
        if not profile.is_dir():
            raise RuntimeError(f"Missing isolated profile {profile}")
        for suffix in (".map", ".cm", ".proc"):
            path = (profile / "maps" / ARENA).with_suffix(suffix)
            path.parent.mkdir(parents=True, exist_ok=True)
            with path.open("xb") as stream:
                cleanup.callback(path.unlink, missing_ok=True)
                stream.write(data if suffix == ".map" else source.with_suffix(suffix).read_bytes())
        if role == "server":
            continue
        play = role == "client1"
        actions = ["waitMsec 9000", "set ui_spectate Play" if play else "set ui_spectate Spectate",
                   "waitMsec 3500"]
        if panel:
            actions[:0] = ["cg_hudStyle classic", "cg_draw2D 1", "ui_hudScale 1"]
        if play:
            actions.extend(["_impulse1", "waitMsec 1800"])
        actions.extend(["openq4_reportMPState", "echo FIGHTER_READY", f"exec {GATE}"])
        for name, lines in ((GATE, ["waitMsec 100", f"exec {GATE}"]), (START, actions)):
            cfg = profile / name
            with cfg.open("x", encoding="ascii") as stream:
                cleanup.callback(cfg.unlink, missing_ok=True)
                stream.write("\n".join(lines) + "\n")


def verify_authority(server, death):
    if "idBitMsg::WriteBits: value overflow -1 3" in server:
        raise RuntimeError("Unarmed seat wrote a negative weapon index to an unsigned field")
    mounts = re.findall(r"mount (\d+) v10_ship (driver \S+|released force=\d+)", server)
    drives = re.findall(r"drive (\d+) v10_ship speed=\S+ origin=\S+ \S+ ([-.\d]+)", server)
    impacts = re.findall(r"impactMP \d+ v10_ship .*? damage=(\d+) health=(-?\d+)", server)
    print("authority", mounts, "drive", drives, "impacts", impacts, flush=True)
    if len(mounts) != 2 or not mounts[0][1].startswith("driver ") or mounts[1][1] != f"released force={int(death)}":
        raise RuntimeError("Expected one server admission and the requested release")
    if not drives or min(int(t) for t, _ in drives) < int(mounts[0][0]) + 1500:
        raise RuntimeError("Missing pilot movement or early control")
    if max(int(t) for t, _ in drives) > int(mounts[1][0]):
        raise RuntimeError("Pilot input survived seat release")
    if max(float(z) for _, z in drives) < float(drives[0][1]) + 10:
        raise RuntimeError("No authoritative lift")
    return float(drives[-1][1]), int(impacts[-1][1]) if impacts else None


def verify_replica(role, log, loss, settled, hull, death):
    data = log.partition("FIGHTER_BEGIN")[2].partition("FIGHTER_DONE")[0]
    observer = role == "client2"
    local = re.findall(r"MP_LOCAL client=(\d+) .*? spectating=(\d)", data)
    expected = ("1", "1") if observer else ("0", "0")
    if local != [expected] * 5:
        raise RuntimeError(f"{role} changed roles during flight: {local}")
    health = [int(h) for h in re.findall(r"MP_PLAYER slot=0 .*?health=(-?\d+)", data)]
    if len(health) != 5 or min(health[:4]) <= 0 or (health[-1] <= 0) != death:
        raise RuntimeError(f"{role} saw unexpected pilot health {health}")
    if not observer:
        drops = re.findall(r'"net_forceDrop" is:"(\d+)"', data)
        if drops != ["100" if loss else "0", "0"]:
            raise RuntimeError(f"Incorrect loss interval: {drops}")
    worlds = re.findall(
        r'MP_WORLD entity=(\d+) name=v10_ship type=jkxMount engine=(\d+) .*?health=(-?\d+) '
        r'origin="\S+ \S+ ([-.\d]+)"', data)
    hidden = re.findall(r"MP_POSE slot=0 .*? hidden=(\d)", data)
    print(role, "replica", worlds, "hidden", hidden, flush=True)
    if hidden != ["0", "1", "1", "1", "0"]:
        raise RuntimeError(f"{role} lost pilot visibility handoff")
    if len(worlds) != 5 or len({w[0] for w in worlds}) != 1 or min(int(w[2]) for w in worlds) <= 0:
        raise RuntimeError(f"{role} lost live fighter replica")
    z = [float(w[3]) for w in worlds]
    if z[2] <= z[1] + 10 or abs(z[3] - z[1]) > 5 or any(abs(v - settled) > 5 for v in z[3:]):
        raise RuntimeError(f"{role} failed to lift or reconcile after landing")
    expected_health = hull if hull is not None else int(worlds[0][2])
    if any(int(w[2]) != expected_health for w in worlds[3:]):
        raise RuntimeError(f"{role} did not receive landing health {expected_health}")
    return worlds[0][0]


def verify_panel(tag, log):
    from PIL import Image, ImageChops

    if "Vulkan: created swapchain 1280x720" not in log or "RETAINED_GUI_LOADED guis/hud/status_damage.rui" not in log:
        raise ValueError(f"{tag}: missing Vulkan damage panel")
    for stage in ("before", "mounted", "landed", "released"):
        path = net.OUT / "client1/jkx/screenshots" / f"{tag}-{stage}.png"
        with Image.open(path) as shot:
            if shot.size != (1280, 720):
                raise ValueError(f"{tag}: unexpected drawable")
            # Pilot indicator at (5,378) on the 640x480 HUD. The normal
            # dial has a few green digits but no green fighter silhouette.
            red, green, _ = shot.convert("RGB").crop((10, 567, 210, 717)).split()
            pixels = sum(ImageChops.subtract(green, red).histogram()[80:])
            if (pixels > 1500) != (stage in ("mounted", "landed")):
                raise ValueError(f"{tag}: unexpected pilot indicator at {stage} ({pixels})")


def run(args):
    tag = f"ui7-fighter-{time.time_ns()}" if args.panel else None
    if tag:
        print(tag, flush=True)
    common = dict(r_renderApi="vulkan", developer=1, com_showFPS=1, com_showLightCount=1,
                  net_forceDrop=0, net_clientServerTimeout=240, net_serverClientTimeout=240)
    roles = ("client1", "client2") if args.observer else ("client1",)
    with ExitStack() as cleanup:
        overlay(cleanup, roles, args.panel)
        jobs = []
        try:
            settings = dict(common, net_port=28990, net_serverDedicated=1, si_pure=0, si_maxPlayers=4,
                            si_warmup=0, si_minPlayers=2, si_spectators=1, si_timeLimit=0, bot_minPlayers=0,
                            g_mapRotation=0, g_mapQueue=0, g_mapPick=0, si_mapCycle=ARENA)
            server, log = net.launch(args, "server", settings, ["+spawnServer", ARENA])
            jobs.append(server)
            net.wait(server, log, "Server spawned on port 28990", timeout=420)
            # The socket opens before SpawnMapEntities can report a bad profile.
            net.wait(server, log, " entities spawned, ", timeout=420)
            clients = {}
            for slot, role in enumerate(roles):
                settings = dict(common, net_port=28991 + slot, ui_name=role,
                                ui_autoJoin=0 if slot else 1,
                                ui_spectate="Spectate" if slot else "Play", net_forceLatency=args.latency,
                                g_autoExecAfterMapLoad=START, g_autoExecAfterMapLoadDelayMs=500)
                client, path = net.launch(args, role, settings, ["+connect", "127.0.0.1:28990"])
                jobs.append(client)
                clients[role] = client, path
                net.wait(client, path, "FIGHTER_READY", timeout=420, server=server)
                if not re.search(rf"MP_LOCAL client={slot} .*? spectating={slot}", path.read_text(errors="replace")):
                    raise RuntimeError(f"{role} failed to acquire the expected slot and role")
            # Atomically replace each gate once. A client reading the previous
            # file polls again, while the actual flight script never loops.
            for role in roles:
                script = commands(args.loss_ms, role == "client2", args.death, tag)
                write_script(net.OUT / role / "jkx" / GATE, script.splitlines())
            for client, path in clients.values():
                net.wait(client, path, "FIGHTER_DONE", timeout=420, server=server)
            settled, hull = verify_authority(log.read_text(errors="replace"), args.death)
            entities = {verify_replica(role, path.read_text(errors="replace"), args.loss_ms, settled, hull, args.death)
                        for role, (_, path) in clients.items()}
            if len(entities) != 1:
                raise RuntimeError(f"Pilot and spectator saw different fighters: {entities}")
            if tag:
                verify_panel(tag, clients["client1"][1].read_text(errors="replace"))
        finally:
            for job in reversed(jobs):
                if job.poll() is None:
                    job.kill()
                job.wait()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--x", type=int, default=3840)
    parser.add_argument("--loss-ms", type=int, default=320, help="0 disables the mid-flight blackout")
    parser.add_argument("--latency", type=int, default=100)
    parser.add_argument("--death", action="store_true", help="kill the pilot instead of dismounting")
    parser.add_argument("--observer", action="store_true", help="check remote handoff from a second client")
    parser.add_argument("--panel", action="store_true", help="capture Classic pilot damage indicators")
    parser.set_defaults(lock=None, hud=None, hud_arena=False, deploy=False, packs=False, empty=False,
                        charge_guard=False, kick=False, hud_only=True)
    run(parser.parse_args())
