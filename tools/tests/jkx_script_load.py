# Copyright (C) 2026 JKX
"""Probe staged JKX map scripts through hidden native map loads, without exporting or baking.

python tools/tests/jkx_script_load.py --q4 "D:/games/steam/steamapps/common/Quake 4" --resume
Use positional map names (e.g. jk2/kejim_post jk3/hoth2) to restrict a pass.
"""

import argparse
import hashlib
import json
import re
import subprocess
import sys
import time
from pathlib import Path
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from jkx_runtime import WINDOWS_CLIENT, module_filename

INSTALL = ROOT / ".install"
MAPS = INSTALL / "jkx/maps"
PROFILES = ROOT / ".tmp/jkx/test-profiles"
EXE = INSTALL / (WINDOWS_CLIENT if sys.platform == "win32" else "jkx")
ERROR = re.compile(r"^(?:FATAL(?: ERROR)?|ERROR|Sys_Error)\s*:|Compile failed in file|Can't find map ", re.I)


def inventory():
    for path in sorted(MAPS.glob("jk[23]/**/*.script")):
        key = path.relative_to(MAPS).with_suffix("").as_posix()
        if not re.fullmatch(r"jk[23]/[\w/-]+", key, re.ASCII):
            raise ValueError(f"Unexpected staged map name {key!r}")
        source = path.with_suffix(".map")
        # Inspect worldspawn's authored arena binding, not a filename convention.
        with source.open("rb") as stream:
            world = stream.read(65536).split(b"brushDef", 1)[0]
        arena = bool(re.search(rb'"arena_script"\s+"1"', world))
        yield key, arena


def signature(key, build):
    digest = build.copy()
    for ext in (".map", ".proc", ".cm", ".script"):
        path = (MAPS / key).with_suffix(ext)
        if not path.is_file() or not path.stat().st_size:
            raise ValueError(f"Missing staged input {path}")
        digest.update(path.name.encode())
        with path.open("rb") as stream:
            hashlib.file_digest(stream, lambda: digest)
    return digest.hexdigest()


def command(args, arena, log, cfg):
    p = args.profile
    settings = dict(fs_basepath=args.q4, fs_game="jkx", fs_homepath=p, fs_savepath=p, fs_devpath=p,
                    fs_cachepath=p / "cache", logFile=2, logFileName=f"logs/{log.name}",
                    jkx_configured=0, jkx_setup=0, jkx_enhanceModel="original", r_pbrMaterials=0,
                    r_hiddenWindow=1, win_noActivate=1, win_viewlog=0, r_renderApi="vulkan",
                    r_fullscreen=0, r_borderless=0, r_screen=1, r_mode=-1, r_customWidth=1280,
                    r_customHeight=720, r_windowWidth=1280, r_windowHeight=720,
                    in_mouse=0, in_joystick=0, s_noSound=1, s_volume=0, s_musicVolume=0,
                    com_skipLoadingContinue=1, com_skipModVideos=1, com_skipLogoVideos=1,
                    developer=1, g_autoExecAfterMapLoadDelayMs=150, com_gameMode="MP" if arena else "SP",
                    si_gameType="Team DM" if arena else "singleplayer", ui_autoJoin=int(arena))
    if arena:
        settings.update(net_ip="127.0.0.1", net_enableIPv6=0, net_LANServer=1, net_port=args.port,
                        net_serverDedicated=0, si_pure=0, bot_enable=0, bot_minPlayers=0,
                        g_mapRotation=0, g_mapQueue=0, g_mapPick=0)
    cmd = [EXE]
    for name, value in settings.items():
        cmd += ["+set", name, str(value)]
    return cmd + ["+exec", cfg.name]


def check(lines, key):
    """Require the current map, the successful compiler file list and a completed load in order."""
    expected = [f"map: {key}", "files loaded:", f"maps/{key}.script", f"msec to load {key}"]
    for line in lines:
        clean = line.lower().replace("\\", "/")
        if clean == expected[0] or (len(expected) == 1 and re.fullmatch(r"\d+ " + re.escape(expected[0]), clean)):
            expected.pop(0)
            if not expected:
                return None
    return "Missing " + expected[0]


def run(args, keys, arena, record):
    game = args.profile / "jkx"
    token = f"jkxload_{time.time_ns()}"
    log = game / "logs" / f"{token}.log"
    configs = [game / f"{token}_{i}.cfg" for i in range(len(keys) + 1)]
    markers = [f"{token}_ok_{i}" for i in range(len(keys))]
    for i, cfg in enumerate(configs):
        body = [f"echo {markers[i-1]}"] if i else []
        if i < len(keys):
            body += [f"set g_autoExecAfterMapLoad {configs[i+1].name}",
                     ("spawnServer " if arena else "devmap ") + keys[i]]
        else:
            body += ["quit"]
        cfg.write_text("\n".join(body) + "\n", encoding="ascii")

    print(f"Starting {', '.join(keys)} -> {log}", flush=True)
    index = offset = 0
    partial = b""
    lines = []
    vulkan = False
    start = time.monotonic()
    process = None
    try:
        with log.with_suffix(".stdout").open("wb") as stream:
            process = subprocess.Popen(command(args, arena, log, configs[0]), cwd=INSTALL, stdout=stream,
                                       stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL,
                                       creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
        while True:
            code = process.poll()
            error = None
            if log.exists():
                finished = False
                with log.open("rb") as stream:
                    stream.seek(offset)
                    chunk = stream.read()
                    offset = stream.tell()
                *complete, partial = (partial + chunk).split(b"\n")
                for raw in complete:
                    line = re.sub(r"\^[0-9]", "", raw.decode("utf-8", "replace")).strip()
                    if "Loading renderer module: api=" in line:
                        vulkan = "api='vulkan'" in line
                    if ERROR.search(line):
                        error = line
                        break
                    if line != markers[index]:
                        lines.append(line)
                        continue
                    error = check(lines, keys[index]) if vulkan else "Vulkan renderer unconfirmed"
                    finished = not error and index == len(keys) - 1
                    if error or finished:
                        break
                    record(keys[index], log, start, None)
                    index += 1
                    start = time.monotonic()
                    lines.clear()
                if finished:
                    try:
                        code = process.wait(timeout=20)
                        error = f"Exit {code} after last map" if code else None
                    except subprocess.TimeoutExpired:
                        error = "Shutdown timeout"
                    record(keys[index], log, start, error)
                    return index + 1
            if code is not None:
                error = error or f"Exit {code} before active-map marker"
            if time.monotonic() - start > args.timeout:
                error = error or "Map timeout"
            if error:
                record(keys[index], log, start, error)
                return index + 1
            time.sleep(0.15)
    finally:
        if process and process.poll() is None:
            process.kill()
            process.wait()
        for cfg in configs:
            cfg.unlink(missing_ok=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True, help="Quake 4 root containing q4base")
    parser.add_argument("--profile", type=Path, default=PROFILES / "kejim-area-sweep")
    parser.add_argument("--timeout", type=int, default=420, help="Seconds per map including cold image uploads")
    parser.add_argument("--batch", type=int, default=5, help="Maximum SP maps per process")
    parser.add_argument("--port", type=int, default=28996, help="Loopback arena port")
    parser.add_argument("--resume", action="store_true", help="Reuse successful checks for unchanged inputs")
    parser.add_argument("--list", action="store_true", help="Print selected maps without starting the game")
    parser.add_argument("maps", nargs="*")
    args = parser.parse_args()
    args.profile = args.profile.resolve()
    args.q4 = args.q4.resolve()
    if not (args.q4 / "q4base").is_dir() or args.timeout < 1 or args.batch < 1:
        parser.error("Expected a valid Q4 root, positive timeout and positive batch size")
    if not args.profile.is_dir() or PROFILES.resolve() not in args.profile.parents:
        parser.error(f"Choose an existing isolated profile under {PROFILES}")
    available = dict(inventory())
    keys = list(dict.fromkeys(args.maps or available))
    if not keys or set(keys) - available.keys():
        parser.error(f"No staged map scripts for selection {sorted(set(keys) - available.keys())}")
    if args.list:
        for key in keys:
            print("MP" if available[key] else "SP", key)
        return 0
    game = args.profile / "jkx"
    (game / "logs").mkdir(parents=True, exist_ok=True)
    report = game / "logs/script-load.json"
    results = json.loads(report.read_text()) if report.exists() else {}
    build = hashlib.sha256(Path(__file__).read_bytes())
    for path in [EXE, INSTALL / "jkx" / module_filename(sys.platform), *INSTALL.glob("renderer-vk*")]:
        with path.open("rb") as stream:
            hashlib.file_digest(stream, lambda: build)
    # Unrelated UI changes in jkx.pk4 do not affect script compilation.
    with ZipFile(INSTALL / "jkx/jkx.pk4") as pack:
        for member in ("scripts/common/icarus.script", "scripts/common/icarus_events.script"):
            build.update(hashlib.sha256(pack.read(member)).digest())
    # SET can name a callback outside the map sidecar. Invalidate only
    # the affected title and read each loose import once per invocation.
    libraries = {}
    for title in sorted({key.split("/", 1)[0] for key in keys}):
        digest = build.copy()
        folder = INSTALL / "jkx/scripts" / title
        for path in sorted(folder.rglob("*.script")):
            digest.update(path.relative_to(folder).as_posix().encode() + b"\0")
            with path.open("rb") as stream:
                digest.update(hashlib.file_digest(stream, "sha256").digest())
        libraries[title] = digest
    signatures = {key: signature(key, libraries[key.split("/", 1)[0]]) for key in keys}

    def record(key, log, start, error):
        seconds = round(time.monotonic() - start, 2)
        results[key] = dict(signature=signatures[key], seconds=seconds, log=log.name, error=error)
        temp = report.with_suffix(".pending")
        temp.write_text(json.dumps(results, indent=2, sort_keys=True) + "\n")
        temp.replace(report)
        print(f"{key} {seconds}s {error or 'OK'}", flush=True)

    pending = []
    for key in keys:
        prior = results.get(key, {})
        if (args.resume and prior.get("signature") == signatures[key] and prior.get("error", True) is None
                and (report.parent / prior["log"]).is_file()):
            print(f"{key} already verified")
        else:
            pending.append(key)
    while pending:
        arena = available[pending[0]]
        batch = [key for key in pending if available[key] == arena][:1 if arena else args.batch]
        done = run(args, batch, arena, record)
        for key in batch[:done]:
            pending.remove(key)
    failed = [key for key in keys if results[key]["error"]]
    print(f"{len(keys) - len(failed)}/{len(keys)} passed. Report {report}")
    return int(bool(failed))


if __name__ == "__main__":
    raise SystemExit(main())
