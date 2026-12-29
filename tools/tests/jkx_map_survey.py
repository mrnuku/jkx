# Copyright (C) 2026 JKX
"""Survey retail Outcast or Academy BSPs with native scene export and dmap. Never bake or launch a map."""
import argparse
from concurrent.futures import ThreadPoolExecutor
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
from loose_map import digest

ROOT = Path(__file__).resolve().parents[2]
RUNTIME = ROOT / ".install"
PROFILES = ROOT / ".tmp/jkx/test-profiles"
LEAKS = ROOT / ".tmp/jkx/map-leaks"
SURVEYS = RUNTIME / "map-survey"


def inventory(base, title="jk2", mp=False):
    if mp and title != "jk3":
        raise ValueError("Outcast stores both modes in maps/; --mp selects Academy's maps/mp/ only")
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
                if key.startswith("maps/mp/") != mp and title == "jk3":
                    continue
                if not re.fullmatch(r"maps/mp/[a-z0-9_]+\.bsp" if mp else r"maps/[a-z0-9_]+\.bsp", key):
                    raise ValueError(f"Unrecognized retail BSP path {key}")
                name = Path(key).stem
                if name in maps and maps[name][0] == path:
                    raise ValueError(f"Ambiguous BSP {key} in {path}")
                maps[name] = path, info
    return maps


def preserve_leak(receipt):
    """Keep the editor map, pointfile and compiler log from one isolated survey together."""
    row = json.loads(receipt.read_text(encoding="utf-8"))
    if row["result"] != "leak":
        return False
    title = row.get("title", "jk2")  # Earlier Outcast-only receipts did not record the title.
    name = row["name"]
    stem = row.get("stem", receipt.parent.name + "_" + name)
    log = Path(row["log"]).resolve(strict=True)
    if (title not in ("jk2", "jk3") or not re.fullmatch("[a-z0-9_]+", name) or name != receipt.stem
            or stem not in (name, receipt.parent.name + "_" + name)
            or not log.is_relative_to(PROFILES) or log.parts[-3:] != ("jkx", "logs", stem + ".log")):
        raise ValueError(f"Unmatched survey log in {receipt}")
    base = log.parents[1] / "maps" / title / stem
    sources = [base.with_suffix(ext) for ext in (".map", ".lin")]
    if not base.with_suffix(".map").exists() and stem == name:
        sources = [(LEAKS / title / name).with_suffix(ext) for ext in (".map", ".lin")]
    for source in sources:
        if not source.stat().st_size or source.stat().st_size != row["files"].get(source.suffix):
            raise ValueError(f"Missing or changed leak evidence for {receipt}: {source}")
    target = LEAKS / title
    target.mkdir(parents=True, exist_ok=True)
    for source in [*sources, log]:
        if source.parent != target:
            shutil.copy2(source, target / (name + source.suffix))
    return True


def classify(text, files, stem, failure, title="jk2"):
    """Require positive flood and collision evidence, even for a zero process exit."""
    if failure:
        return "run failed"
    if ("jkxQ3Convert: survey export failed" in text
            or f"jkxQ3Convert: wrote maps/{title}/{stem}.map (" not in text or not files.get(".map")):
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


def publish(profile):
    """Stage native loose editor output unchanged. Never overwrite an installed asset."""
    root = profile / "jkx"
    for folder in ("models", "textures", "materials", "lights", "def", "sound", "effects", "source",
                   "env", "skins", "script", "video", "maps"):
        for source in (root / folder).rglob("*"):
            if not source.is_file():
                continue
            target = RUNTIME / "jkx" / source.relative_to(root)
            if target.exists():
                continue
            target.parent.mkdir(parents=True, exist_ok=True)
            generated = digest(source) if source.suffix == ".map" else None
            try:
                # The editor and the survey can both import a shared asset. Never replace one.
                target.hardlink_to(source)
            except FileExistsError:
                continue
            source.unlink()
            if generated:
                with target.with_suffix(".map.sha256").open("x", encoding="ascii", newline="\n") as receipt:
                    receipt.write(generated + "\n")


def survey(args, work, name, path, info):
    profile = args.profile.resolve(strict=True)
    compare = getattr(args, "compare", False)
    if args.stage or compare:
        profile = profile / work.name / name
        profile.mkdir(parents=True)
    installed = RUNTIME / "jkx/maps" / args.title
    protected = any(installed.glob(name + ".*"))
    stem = name if compare or (args.stage and not protected) else work.name + "_" + name
    out = profile / "jkx/maps" / args.title
    log = profile / "jkx/logs" / (stem + ".log")
    if (log.exists() or (profile / (stem + "-process.log")).exists() or any(out.glob(stem + ".*"))
            or (not compare and any(installed.glob(stem + ".*")))):
        raise FileExistsError(f"Choose a fresh run identifier for {stem}")
    retained = args.retained or name == "pit"
    if compare:
        import jkx_catalog
        import jkx_map_compare
        rows = {r.name: r for r in jkx_catalog.map_rows(jkx_catalog.MAP_LIST.read_text(encoding="ascii"))}
        row = rows[args.title + "/" + name]
        if not (installed / (name + ".map")).is_file() or row.source != info.filename.lower():
            raise ValueError(f"No matching installed retail map for {name}")
        retained = row.lighting == "retail"
    # Stage only the unchanged member. Retain the source basename for native arena lookup.
    bsp = work / (name + ".bsp")
    with ZipFile(path) as archive, archive.open(info) as source, bsp.open("xb") as target:
        shutil.copyfileobj(source, target)
    options = [] if retained else ["trim-lights", "8", "64", "surface-lights", "group-points"]
    multi = "win_allowMultipleInstances" if sys.platform == "win32" else "sys_allowMultipleInstances"
    scene = ["surveyCompile"] if compare else ["survey"] if args.stage else ["--namespace", args.title, "scene"]
    command = ["+set", multi, "1", "+set", "logFile", "1", "+set", "in_mouse", "0", "+set", "s_noSound", "1",
               "+set", "r_screen", "1", "+set", "r_mode", "-1", "+set", "r_windowWidth", "1280",
               "+set", "r_windowHeight", "720",
               "+jkxQ3Convert", "--title", args.title, *scene, str(bsp), "0", stem,
               str(args.base.resolve()), *options, "brush-world"]
    if not compare:
        command.extend(["+dmap", "savePath", "shadowOpt", "1", "noAAS", f"maps/{args.title}/{stem}"])
    started = time.monotonic()
    failure = None
    try:
        native_run(args.client, RUNTIME, args.q4.resolve(strict=True), profile, work / "cache" / profile.name,
                   stem, command, args.timeout, render_api="vulkan")
    except (RuntimeError, subprocess.SubprocessError) as exc:
        failure = str(exc)
    text = log.read_text(errors="replace") if log.exists() else ""
    files = {f.name[len(stem):]: f.stat().st_size for f in out.glob(stem + ".*")}
    result = classify(text, files, stem, failure, args.title)
    warnings = [s for s in text.splitlines()
                if re.search(r"WARNING: .*jkxQ3Convert|leaked|FATAL:|ERROR:|Entity (name was|origin is):", s, re.I)]
    row = dict(title=args.title, name=name, stem=stem, lighting="grouped" if options else "retail", archive=path.name, crc=f"{info.CRC:08x}",
               result=result, files=files, log=str(log), failure=failure, warnings=warnings[-8:],
               seconds=round(time.monotonic() - started, 1))
    if compare and f"compiled survey input maps/{args.title}/{stem}.map from fs_savepath" not in text:
        if result in ("sealed", "leak"):
            result = row["result"] = "unverified compiler input"
    if compare and result == "sealed":
        row["comparison"] = jkx_map_compare.compare(installed / (name + ".map"), out / (name + ".map"))
    receipt = work / (name + ".json")
    receipt.write_text(json.dumps(row, indent=2), encoding="utf-8")
    if result == "leak" and not compare:
        preserve_leak(receipt)
    if args.stage or compare:
        report = SURVEYS / work.name
        report.mkdir(parents=True, exist_ok=True)
        shutil.copy2(receipt, report / receipt.name)
        if log.is_file():
            shutil.copy2(log, report / log.name)
        if args.stage and result in ("sealed", "leak") and not protected:
            publish(profile)
    print(name, result, row["seconds"], warnings[-1:] if result != "sealed" else "", flush=True)
    if failure:
        raise RuntimeError(f"Survey interrupted for {name}: {failure}")
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--title", choices=("jk2", "jk3"), default="jk2", help="All JK2 maps or JK3 campaign maps")
    parser.add_argument("--mp", action="store_true", help="Select only Academy maps/mp/ BSPs with --title jk3")
    parser.add_argument("--preserve-only", action="store_true", help="Import leak evidence from an existing --run without launching JKX")
    parser.add_argument("--base", type=Path)
    parser.add_argument("--q4", type=Path)
    parser.add_argument("--profile", type=Path)
    parser.add_argument("--run", required=True)
    parser.add_argument("--timeout", type=int, default=3600, help="Maximum seconds per BSP including dmap")
    parser.add_argument("--retained", action="store_true", help="Run a separate retained-light survey")
    parser.add_argument("--stage", action="store_true", help="Publish new loose maps and pointfiles under .install")
    parser.add_argument("--compare", action="store_true", help="Compare native exports to installed maps without publishing")
    parser.add_argument("--jobs", type=int, default=1, choices=range(1, 5),
                        help="Concurrent isolated comparisons (default 1)")
    parser.add_argument("maps", nargs="*")
    args = parser.parse_args()
    if args.jobs != 1 and not args.compare:
        parser.error("Only --compare supports concurrent workers")
    if args.compare and (args.stage or args.retained or args.preserve_only):
        parser.error("--compare uses catalog lighting and isolated output")
    if args.timeout <= 0:
        parser.error("Choose a positive map timeout")
    if not re.fullmatch("[a-z][a-z0-9]{1,9}", args.run):
        parser.error("Use a short run identifier")
    work = ROOT / ".tmp/jkx" / args.run
    if args.preserve_only:
        receipts = sorted(work.glob("*.json"))
        if not receipts or args.maps:
            parser.error("Choose an existing --run with survey receipts and no map filter")
        print(f"Preserved {sum(preserve_leak(path) for path in receipts)} leak sets under {LEAKS}")
        sys.exit(0)
    if not args.base or not args.q4 or not args.profile or args.profile.resolve().parent != PROFILES:
        parser.error("Supply --base, --q4 and an isolated JKX --profile")
    if args.mp and args.title != "jk3":
        parser.error("--mp requires --title jk3")
    args.client = (RUNTIME / ("jkx.exe" if sys.platform == "win32" else "jkx")).resolve(strict=True)
    maps = inventory(args.base, args.title, args.mp)
    if not maps or len(set(args.maps)) != len(args.maps) or not set(args.maps).issubset(maps):
        parser.error("Expected unique retail BSP stems")
    (work / "cache").mkdir(parents=True)
    names = args.maps or sorted(maps)
    if args.compare:
        with ThreadPoolExecutor(max_workers=args.jobs) as pool:
            tasks = {name: pool.submit(survey, args, work, name, *maps[name]) for name in names}
            failures = {}
            for name, task in tasks.items():
                try:
                    result = task.result()
                except (OSError, RuntimeError, ValueError) as exc:
                    result = str(exc)
                if result != "sealed":
                    failures[name] = result
        print(f"Sealed {len(names) - len(failures)}/{len(names)} fresh exports")
        for name, reason in failures.items():
            print(f"{name}: {reason}", file=sys.stderr)
        sys.exit(int(bool(failures)))
    for name in names:
        survey(args, work, name, *maps[name])
