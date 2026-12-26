"""Survey retail Outcast or Academy SP BSPs with native scene export and dmap. Never bake or launch a map."""
import argparse
import json
from pathlib import Path
import re
import shutil
import subprocess
import sys
import time
from zipfile import ZipFile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_kejim_campaign import native_run
from jkx_sources import retail_archives, retail_names

ROOT = Path(__file__).resolve().parents[2]
RUNTIME = ROOT / ".install"


def inventory(base, title="jk2"):
    maps = {}
    archives = retail_archives(base, title)
    if len(archives) != len(retail_names(title)):
        raise ValueError(f"Incomplete retail {title} archive set in {base}")
    for path in archives:
        with ZipFile(path) as archive:
            for info in archive.infolist():
                key = info.filename.lower()
                if not key.startswith("maps/") or not key.endswith(".bsp"):
                    continue
                if title == "jk3" and key.startswith("maps/mp/"):
                    continue
                if not re.fullmatch(r"maps/[a-z0-9_]+\.bsp", key):
                    raise ValueError(f"Unrecognized retail BSP path {key}")
                name = Path(key).stem
                if name in maps and maps[name][0] == path:
                    raise ValueError(f"Ambiguous BSP {key} in {path}")
                maps[name] = path, info
    return maps


def classify(text, files, stem, failure, title="jk2"):
    """Require positive flood and collision evidence, even for a zero process exit."""
    if failure:
        return "run failed"
    if f"jkxQ3Convert: wrote maps/{title}/{stem}.map (" not in text or not files.get(".map"):
        return "conversion failed"
    if "no entities in open" in text:
        return "no flood seed"
    if re.search(r"\*{3,}\s+leaked\b", text, re.I) or files.get(".lin"):
        return "leak"
    if (files.get(".proc") and files.get(".cm") and "seconds for dmap" in text
            and "seconds to create collision map" in text and "shadowOpt = 1" in text
            and re.search(r"\b[1-9]\d* flooded leafs", text) and "no filling" not in text
            and "noFlood = true" not in text and "noAAS = true" in text):
        return "sealed"
    return "compile failed"


def survey(args, work, name, path, info):
    profile = args.profile.resolve(strict=True)
    stem = work.name + "_" + name
    out = profile / "jkx/maps" / args.title
    log = profile / "jkx/logs" / (stem + ".log")
    if (log.exists() or (profile / (stem + "-process.log")).exists() or any(out.glob(stem + ".*"))
            or any((RUNTIME / "jkx/maps" / args.title).glob(stem + ".*"))):
        raise FileExistsError(f"Choose a fresh run identifier for {stem}")
    # Stage only the unchanged member. Retain the source basename for native arena lookup.
    bsp = work / (name + ".bsp")
    with ZipFile(path) as archive, archive.open(info) as source, bsp.open("xb") as target:
        shutil.copyfileobj(source, target)
    options = [] if name == "pit" or args.retained else ["trim-lights", "8", "64", "surface-lights", "group-points"]
    multi = "win_allowMultipleInstances" if sys.platform == "win32" else "sys_allowMultipleInstances"
    command = ["+set", multi, "1", "+set", "in_mouse", "0", "+set", "s_noSound", "1",
               "+set", "r_screen", "1", "+set", "r_mode", "-1", "+set", "r_windowWidth", "1280",
               "+set", "r_windowHeight", "720",
               "+jkxQ3Convert", "--title", args.title, "--namespace", args.title, "scene", str(bsp), "0", stem,
               str(args.base.resolve()), *options, "brush-world",
               "+dmap", "savePath", "shadowOpt", "1", "noAAS", f"maps/{args.title}/{stem}"]
    started = time.monotonic()
    failure = None
    try:
        native_run(args.client, RUNTIME, args.q4.resolve(strict=True), profile, work / "cache" / profile.name,
                   stem, command, 1200, render_api="vulkan")
    except (RuntimeError, subprocess.SubprocessError) as exc:
        failure = str(exc)
    text = log.read_text(errors="replace") if log.exists() else ""
    files = {f.name[len(stem):]: f.stat().st_size for f in out.glob(stem + ".*")}
    result = classify(text, files, stem, failure, args.title)
    warnings = [s for s in text.splitlines()
                if re.search(r"WARNING: .*jkxQ3Convert|leaked|FATAL:|ERROR:|Entity (name was|origin is):", s, re.I)]
    row = dict(title=args.title, name=name, lighting="grouped" if options else "retail", archive=path.name, crc=f"{info.CRC:08x}",
               result=result, files=files, log=str(log), failure=failure, warnings=warnings[-8:],
               seconds=round(time.monotonic() - started, 1))
    (work / (name + ".json")).write_text(json.dumps(row, indent=2))
    print(name, result, row["seconds"], warnings[-1:] if result != "sealed" else "", flush=True)
    if failure:
        raise RuntimeError(f"Survey interrupted for {name}: {failure}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--title", choices=("jk2", "jk3"), default="jk2", help="All JK2 maps or JK3 campaign maps")
    parser.add_argument("--base", type=Path, required=True)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--profile", type=Path, required=True)
    parser.add_argument("--run", required=True)
    parser.add_argument("--retained", action="store_true", help="Run a separate retained-light survey")
    parser.add_argument("maps", nargs="*")
    args = parser.parse_args()
    args.client = (RUNTIME / ("jkx.exe" if sys.platform == "win32" else "jkx")).resolve(strict=True)
    if (not re.fullmatch("[a-z][a-z0-9]{1,9}", args.run)
            or args.profile.resolve().parent != ROOT / ".tmp/jkx/test-profiles"):
        parser.error("Use a short run identifier and an isolated JKX test profile")
    work = ROOT / ".tmp/jkx" / args.run
    maps = inventory(args.base, args.title)
    if not maps or len(set(args.maps)) != len(args.maps) or not set(args.maps).issubset(maps):
        parser.error("Expected unique retail BSP stems")
    (work / "cache").mkdir(parents=True)
    for name in args.maps or sorted(maps):
        survey(args, work, name, *maps[name])
