"""Capture the same controlled Pit approach and cuts in Outcast SP and JKX."""

import argparse
from collections import Counter
from contextlib import contextmanager
from pathlib import Path
import re
import shutil
import subprocess
import sys
import threading


@contextmanager
def battle_clock(enabled, cfg, logfile, commands, death, limit):
    """Observe the live log and let the engine finish through its normal command queue."""
    if not enabled:
        yield
        return
    filename = "duel_clock.cfg"
    clock = cfg.parent / filename
    native = cfg.parent.name == "configs"
    successor = ("configs/" if native else "") + filename
    stop = threading.Event()
    with clock.open("x", encoding="ascii") as file:
        file.write("echo DUEL_CLOCK\n" + commands + "\nexec " + successor + "\n")

    def watch():
        offset = 0
        tail = ""
        started = None
        clock_time = re.compile(r"testMissionPlayer: .*?time=(\d+)" if native else r"DUEL_TICK t=(\d+)")
        while not stop.wait(0.15):
            if not logfile.is_file():
                continue
            with logfile.open("rb") as stream:
                stream.seek(offset)
                new = stream.read()
                offset = stream.tell()
            if not new:
                continue
            lines = (tail + new.decode("ascii", errors="replace")).split("\n")
            tail = lines.pop()
            times = [int(match[1]) for line in lines if (match := clock_time.search(line))]
            if times and started is None:
                started = times[0]
            ended = any(death.search(line) for line in lines)
            if ended or (times and times[-1] - started >= 1000 * limit):
                replacement = clock.with_suffix(".next")
                reason = "death" if ended else "limit"
                shot = (f'screenshot "screenshots/{cfg.stem}-end.png"' if native else
                        f"screenshot_png {cfg.stem}-end")
                replacement.write_text(f"echo DUEL_FINISHED_{reason}\n{shot}\n", encoding="ascii")
                replacement.replace(clock)
                return

    monitor = threading.Thread(target=watch)
    monitor.start()
    try:
        yield
    finally:
        stop.set()
        monitor.join()
        clock.unlink(missing_ok=True)


def report_attack_playback(trace):
    recoil_end = {}
    pending_attack = {}
    completed_cuts = 0
    interrupted_cuts = 0
    unclassified_cuts = 0
    observed_cut = {}
    pose_samples = 0
    idle_samples = 0
    for line in trace.splitlines():
        damage = re.match(r"JKX_DUELIST_HIT \S+ \S+ (-?\d+) ", line)
        if damage and int(damage[1]) <= 0:
            break
        clash = re.match(r"JKX_SABER_(?:PARRY|GUARD_BREAK) (\S+) (\S+) ", line)
        if clash:
            for actor in clash.groups():
                observed_cut.pop(actor, None)
                if actor in pending_attack:
                    end_time, _ = pending_attack[actor]
                    pending_attack[actor] = (end_time, True)
        pose = re.match(r"JKX_FACE (\S+) \d+ [\d.]+ (\S+) ", line)
        if pose and pose[1] in observed_cut:
            pose_samples += 1
            if pose[2] == "idle":
                idle_samples += 1
        move = re.match(r"JKX_DUELIST (\S+) (\S+) origin .*? end=(-?\d+) time=(\d+)$", line)
        if not move:
            continue
        actor, clip, end, start = move.groups()
        observed_cut.pop(actor, None)
        if actor in pending_attack:
            end_time, contacted = pending_attack.pop(actor)
            if int(start) >= end_time:
                completed_cuts += 1
            elif contacted:
                interrupted_cuts += 1
            else:
                unclassified_cuts += 1
                print(f"{actor} replaced an ordinary cut with {clip} {end_time - int(start)} ms early without a logged clash")
        if int(start) < recoil_end.pop(actor, 0):
            raise RuntimeError(f"{actor} began {clip} before its attack recoil ended")
        if re.fullmatch(r"BOTH_B[1-5]_[A-Z_]+", clip):
            recoil_end[actor] = int(end)
        if re.fullmatch(r"BOTH_A[1-5]_[A-Z_]+", clip):
            pending_attack[actor] = (int(end), False)
            observed_cut[actor] = clip
    print(f"Ordinary cuts followed by another move: {completed_cuts} reached end, "
          f"{interrupted_cuts} replaced early after a clash, {unclassified_cuts} unclassified")
    print(f"Torso samples between cut request and next move or clash: {pose_samples}, idle: {idle_samples}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--openjo", type=Path, required=True)
    parser.add_argument("--q4", type=Path, required=True)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--from-spawn", action="store_true",
                        help="play from the authored Pit spawn and loadout without repositioning Kyle")
    mode.add_argument("--spectator", action="store_true", help="watch Luke fight Tavion with Kyle untargetable")
    placements = {"near": (795, -1092), "bridge": (706, -1092), "flank": (810, -1250), "walkway": (751, -1092)}
    mode.add_argument("--battle", choices=placements, help="run a full Pit duel from the selected Luke placement")
    parser.add_argument("--battle-limit", type=int, default=300, help="game seconds before reporting an unfinished fight")
    parser.add_argument("--trial", type=int, choices=(1, 2, 3), help="retain separate evidence for repeated battles")
    parser.add_argument("--skill", type=int, choices=(0, 1, 2), default=1)
    parser.add_argument("--style", type=int, choices=(1, 2, 3), help="Kyle's stance for the authored Pit start")
    parser.add_argument("--clip-ffmpeg", type=Path, help="encode silent spectator footage at one frame per two 16 ms simulation steps")
    parser.add_argument("--opponent", choices=("tavion", "desann", "reborn"), default="tavion")
    engine = parser.add_mutually_exclusive_group()
    engine.add_argument("--native-only", action="store_true", help="repeat the JKX half of an existing battle")
    engine.add_argument("--reference-only", action="store_true",
                        help="repeat an unfinished OpenJK2 battle and preserve the completed JKX run")
    parser.add_argument("--openjo-trace-module", type=Path,
                        help="instrumented OpenJK2 SP module built with openjo_duel_trace.patch")
    args = parser.parse_args()
    if args.style and not args.from_spawn:
        parser.error("--style requires --from-spawn")
    if args.clip_ffmpeg and not args.spectator:
        parser.error("--clip-ffmpeg requires --spectator")
    if args.opponent != "tavion" and not args.spectator:
        parser.error("--opponent requires --spectator")
    if (args.reference_only or args.native_only) and not args.battle and not (args.native_only and args.clip_ffmpeg):
        parser.error("single-engine runs require --battle or a native spectator clip")
    if args.battle:
        if (not args.openjo_trace_module and not args.native_only) or not 10 <= args.battle_limit <= 600:
            parser.error("--battle requires the OpenJK2 trace module and a limit of 10 to 600 seconds")
        args.spectator = True
    if args.openjo_trace_module and not args.spectator:
        parser.error("--openjo-trace-module requires --spectator")
    root = Path(__file__).resolve().parents[2]
    sys.path.insert(0, str(root / "tools/build"))
    from convert_kejim_campaign import native_run

    profiles = root / ".tmp/jkx/test-profiles"
    home = profiles / "saber-parity/openjk"
    profile = profiles / "charge-light"
    stem = "npc_exchange" if args.spectator else "spawn_exchange" if args.from_spawn else "exchange"
    if args.style:
        stem += f"_style{args.style}_skill{args.skill}"
    if args.opponent != "tavion":
        stem += "_" + args.opponent
    if args.battle:
        stem = "battle_" + args.battle
        if args.trial:
            stem += f"_trial{args.trial}"
    label = f"pit-saber-{stem}"
    reference = ["wait 100", "cg_thirdPerson 1"]
    native = ["devmap jk2/pit", "waitMsec 1600", "pm_thirdPerson 1"]
    if args.spectator:
        native.remove("waitMsec 1600")
        if args.trial and args.trial > 1:
            # SP resets idGameLocal::random to zero at map start. Advance its stream
            # in this diagnostic session before the actors get a simulation frame.
            draws = (args.trial - 1) * 4096
            native.append(f'script "float i; for (i = 0; i < {draws}; i++) {{ sys.random(1); }}"')
            native.append(f"echo DUEL_RNG_OFFSET {draws}")
        x, y = placements[args.battle] if args.battle else (751, -1092)
        reference.extend(["notarget", "noclip", "cg_drawGun 0", "cg_thirdPerson 0", f"setviewpos {x-64} {y} 12 0",
                          "wait 2", "npc spawn luke luke", "setviewpos 806 -1370 4 90"])
        native.extend(["notarget", "noclip", "ui_showGun 0", "pm_thirdPerson 0", "setviewpos 806 -1370 4 0 90 0",
                       f'spawn luke name luke origin "{x} {y} -10" angle 0', "ai_debugActions *"])
        if args.opponent != "tavion":
            reference.extend(["npc kill tavion", "setviewpos 924 -1092 12 180", "wait 2",
                              f"npc spawn {args.opponent} {args.opponent}", "setviewpos 806 -1370 4 90"])
            native.extend(['script "$tavion.remove()"', "wait 2",
                           f'spawn {args.opponent} name {args.opponent} origin "860 -1092 -8" angle 180'])
        if args.openjo_trace_module:
            reference.insert(0, "set d_saberBattleLog 1")
    elif not args.from_spawn:
        reference.extend(["setviewpos 790 -1092 20 0", "give weaponnum 1", "weapon 1"])
        native.append("setviewpos 790 -1092 20 0 0 0")
    if args.style:
        reference.extend(["give weaponnum 1", "wait 5", "weapon 1", "wait 60"])
        # Pit opens in medium. Outcast's attack-cycle order is medium, strong, fast.
        reference.extend(["saberAttackCycle", "wait 10"] * ((args.style - 2) % 3))
        native.append(f"saberStyle {args.style}")
    reference.append("wait 60")
    native.append("waitMsec 1000")
    exchanges = [("forward", False, 25), ("moveleft", True, 28), ("back", False, 20),
                 ("moveright", True, 40), ("forward", True, 30)]
    if args.from_spawn:
        exchanges = [("forward", False, 90), ("forward", True, 35), ("moveleft", True, 28),
                     ("back", False, 30), ("moveright", True, 40)]
    if args.spectator:
        exchanges = [(None, False, 36)] * 12
    if args.clip_ffmpeg:
        reference.append("set fixedtime 16")
        native.append("set com_fixedTic 1")
        exchanges = [(None, False, 2)] * 150
    if args.battle:
        exchanges = [(None, False, 60)] * 6
        native.extend(["testMission player1", "testMission luke", "testMission tavion"])
    capture_indices = {0, 2, 5} if args.battle else set(range(len(exchanges)))
    for i, (movement, attack, frames) in enumerate(exchanges):
        if movement:
            reference.append("+" + movement)
        if attack:
            reference.append("+attack")
        reference.append(f"wait {frames}")
        if movement:
            reference.append("-" + movement)
        if attack:
            reference.append("-attack")
        if i in capture_indices:
            reference.append(f"screenshot_png {stem}_{i}")
        ms = round(frames * 1000 / 60)
        if movement:
            direction = movement.removeprefix("move")
            native.append(f"openq4_testInput {ms} {direction} 127" + (" attack" if attack else ""))
        native.append(f"wait {frames}" if args.clip_ffmpeg else f"waitMsec {ms}")
        if i in capture_indices:
            native.append(f'screenshot "screenshots/{stem}_{i}.png"')
        if args.battle:
            native.extend(["testMission player1", "testMission luke", "testMission tavion"])
    if args.battle:
        reference.append('exec "duel_clock.cfg"')
        native.append('exec "configs/duel_clock.cfg"')
    reference.append("quit")
    native.extend(["echo EXCHANGE_DONE", "waitMsec 100"])
    cfg = home / "OpenJK" / f"{label}.cfg"
    if not args.native_only:
        cfg.write_text("\n".join(reference) + "\n", encoding="ascii")
    game = args.openjo.resolve().parent
    opts = dict(fs_basepath=str(game), fs_homepath=str(home), fs_game="OpenJK", r_fullscreen="0",
                r_mode="-1", r_customwidth="1920", r_customheight="1080", s_initsound="0", s_volume="0",
                s_musicvolume="0", s_volumeVoice="0", in_mouse="0", com_maxfps="60",
                com_maxfpsUnfocused="60", g_spskill=str(args.skill), con_notifytime="0")
    windows = {}
    if sys.platform == "win32":
        startup = subprocess.STARTUPINFO()
        startup.dwFlags |= subprocess.STARTF_USESHOWWINDOW
        startup.wShowWindow = 4
        windows = dict(startupinfo=startup, creationflags=subprocess.CREATE_NO_WINDOW)
    settings = [part for key, value in opts.items() for part in ("+set", key, value)]
    reference_files = [cfg.parent / "screenshots" / f"{stem}_{i}.png" for i in capture_indices]
    native_files = [profile / "jkx/screenshots" / f"{stem}_{i}.png" for i in capture_indices]
    for path in ([] if args.native_only else reference_files) + ([] if args.reference_only else native_files):
        path.unlink(missing_ok=True)
    reference_log = home / f"{label}.log"
    if not args.native_only:
        override = None
        try:
            if args.openjo_trace_module:
                source = args.openjo_trace_module.resolve(strict=True)
                destination = cfg.parent / source.name
                with source.open("rb") as src, destination.open("xb") as dst:
                    override = destination
                    shutil.copyfileobj(src, dst)
            with reference_log.open("wb") as log, battle_clock(
                    args.battle, cfg, reference_log, "wait 60", re.compile(r"DUEL_DEATH .*actor=(?:luke|tavion)\b", re.I),
                    args.battle_limit):
                subprocess.run([str(args.openjo.resolve()), *settings, "+devmap", "pit", "+exec", cfg.name],
                               cwd=home, stdout=log, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL,
                               timeout=120 + (len(exchanges) if args.clip_ffmpeg else 0) + (args.battle_limit * 3 if args.battle else 0), check=True, **windows)
        finally:
            if override:
                override.unlink()
        if args.openjo_trace_module:
            trace = reference_log.read_text(encoding="utf-8", errors="replace")
            for actor in ("luke", "tavion"):
                ticks = re.findall(rf"DUEL_TICK t=(\d+) actor={actor} .*?legs=(\w+)", trace, re.I)
                if not ticks:
                    raise RuntimeError(f"Missing instrumented OpenJK2 combat ticks for {actor}")
                entries = Counter(legs for i, (_, legs) in enumerate(ticks) if not i or ticks[i - 1][1] != legs)
                print(f"OpenJK2 {actor}: {len(ticks)} AI ticks, {int(ticks[-1][0])-int(ticks[0][0])} ms; "
                      f"leg clip entries {dict(entries)}")
            if args.battle:
                deaths = re.findall(r"DUEL_DEATH .*", trace)
                if not deaths and "DUEL_FINISHED_limit" not in trace:
                    raise RuntimeError("OpenJK2 exited before a death or the observation limit")
                print(deaths[0] if deaths else "OpenJK2 observation limit reached with no recorded death")
    if args.reference_only:
        return
    native_cfg = profile / "jkx/configs" / cfg.name
    native_cfg.write_text("\n".join(native) + "\n", encoding="ascii")
    (profile / f"{label}-process.log").unlink(missing_ok=True)
    engine_log = profile / "jkx/logs" / f"{label}.log"
    engine_log.unlink(missing_ok=True)
    with battle_clock(args.battle, native_cfg, engine_log,
                      "waitMsec 1000\ntestMission player1\ntestMission luke\ntestMission tavion",
                      re.compile(r"testMission: name=(?:luke|tavion) health=(?:0\b|-\d+)"), args.battle_limit):
        log = native_run(root / ".install/openQ4-client_x64.exe", root / ".install", args.q4.resolve(),
                     profile, root / ".tmp/jkx/runtime-cache", label,
                     ["+set", "g_skill", str(args.skill), "+set", "developer", "1", "+set", "com_skipLoadingContinue", "1",
                      "+set", "com_loadingContinueAutoAdvance", "1", "+set", "r_mode", "-1",
                      "+set", "r_windowWidth", "1920", "+set", "r_windowHeight", "1080",
                      "+exec", f"configs/{cfg.name}"], 150 + (args.battle_limit * 3 if args.battle else 0))
    if re.search(r"(?m)^(?:FATAL|ERROR):", log):
        raise RuntimeError(f"Engine error in {engine_log}")
    if "EXCHANGE_DONE" not in log or any(not p.is_file() for p in native_files + ([] if args.native_only else reference_files)):
        raise RuntimeError("Incomplete Pit capture sequence")
    if args.spectator and not args.battle and any(f"JKX_DUELIST {actor} BOTH_A" not in log for actor in ("luke", args.opponent)):
        raise RuntimeError("Expected both duelists to attack in the spectator run")
    if args.spectator and args.skill < 2:
        last_guard = {}
        trace = engine_log.read_text(encoding="utf-8", errors="replace")
        for actor, timestamp in re.findall(r"^JKX_DUELIST (\S+) BOTH_P1_\S+ origin .*? time=(\d+)$", trace, re.M):
            now = int(timestamp)
            if actor in last_guard and now - last_guard[actor] < 100:
                raise RuntimeError(f"{actor} restarted guard after {now - last_guard[actor]} ms")
            last_guard[actor] = now
    if args.spectator:
        report_attack_playback(engine_log.read_text(encoding="utf-8", errors="replace"))
    if args.battle:
        if any(f"testMission: name={actor} health=" not in log for actor in ("luke", "tavion")):
            raise RuntimeError("Both duelists must be present for a full battle")
        if "DUEL_FINISHED_" not in log:
            raise RuntimeError("Battle observation stopped before its terminal condition")
        defeat = re.search(r"testMission: name=(luke|tavion) health=(0\b|-\d+)", log)
        print(f"JKX defeated actor: {defeat[1]}" if defeat else "JKX observation limit reached with no recorded death")
    else:
        print(f"Captured {len(exchanges)} matched input intervals. Inspect the contact and facing in both views.")
    if args.clip_ffmpeg:
        encoder_list = subprocess.check_output([str(args.clip_ffmpeg.resolve()), "-hide_banner", "-encoders"],
                                               text=True, stderr=subprocess.STDOUT)
        codec = "libx264" if " libx264 " in encoder_list else "libopenh264" if " libopenh264 " in encoder_list else "mpeg4"
        recordings = [("jkx", native_files)] if args.native_only else [("openjk2", reference_files), ("jkx", native_files)]
        for engine, frames in recordings:
            output = root / ".tmp/jkx" / f"pit-saber-{engine}.mp4"
            subprocess.run([str(args.clip_ffmpeg.resolve()), "-nostdin", "-loglevel", "error", "-y", "-framerate", "125/4",
                            "-i", str(frames[0].parent / f"{stem}_%d.png"), "-frames:v", str(len(frames)), "-vf", "scale=960:540",
                            "-c:v", codec, "-b:v", "4M", "-pix_fmt", "yuv420p", "-movflags", "+faststart", str(output)], check=True)
            for path in frames:
                path.unlink()


if __name__ == "__main__":
    main()
