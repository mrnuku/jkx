# Copyright (C) 2026 JKX
"""Audit JKX maps against retail BSPs without running the engine or changing the stage."""
import argparse
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from contextlib import ExitStack
import csv
import json
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
from zipfile import BadZipFile, ZipFile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools/build"), str(ROOT / "tools/tests")]
from jkx_catalog import MAP_LIST, map_rows
from jkx_map_survey import inventory

CLIENT = ROOT / "builddir" / ("mapvalidator.exe" if sys.platform == "win32" else "mapvalidator")
STAGE = ROOT / ".install/jkx"
SUMMARY = re.compile(r"^mapvalidator surfaces=(\d+) triangles=(\d+) excluded=(\d+) findings=(\d+) "
                     r"unresolved=(\d+) missing=([\d.eE+-]+)$", re.M)
FIELDS = ("surfaces", "triangles", "excluded", "findings", "unresolved", "missing")
HEADER = "surface material brush side triangle area missing radius x y z status priority neighbor distance projected".split()
PRIORITIES = ("inspect", "nearby", "narrow")


def sources(bases):
    """Use the survey's exact PK3 precedence and the converter's map IDs."""
    catalog = list(map_rows(MAP_LIST.read_text(encoding="ascii")))
    jobs = {}
    for title, base in bases.items():
        members = inventory(base, title)
        if title == "jk3":
            arena = inventory(base, title, mp=True)
            if members.keys() & arena.keys():
                raise ValueError("Ambiguous Academy campaign and multiplayer BSP names")
            members.update(arena)
        for row in catalog:
            if row.derived or not row.name.startswith(title + "/"):
                continue
            member = members.pop(Path(row.source).stem, None)
            if member is None or member[1].filename.lower() != row.source:
                raise ValueError(f"No winning retail BSP for {row.name}: {row.source}")
            jobs[row.name] = row.name, member
        if members:
            raise ValueError(f"Uncatalogued {title} BSPs: {sorted(members)}")
    for row in catalog:
        if row.derived and row.source in jobs:
            jobs[row.name] = jobs[row.source]
    return jobs


def staged_extras(jobs, bases):
    """Prediction arenas use Outcast Pit geometry even in the Academy fixture."""
    skipped = {}
    for title in bases:
        for path in sorted((STAGE / "maps" / title).glob("*.map")):
            name = path.relative_to(STAGE / "maps").with_suffix("").as_posix()
            if name in jobs:
                continue
            # See tools/tests/jkx_mp_prediction.py::arena and tools/build/yavin_relief.py::room.
            if name in {"jk2/pit_mp", "jk2/pit_mp_guard", "jk2/pit_mp_movers",
                        "jk3/pit_mp_contact", "jk3/pit_mp_movers", "jk3/pit_mp_selector"}:
                if "jk2/pit" in jobs:
                    jobs[name] = jobs["jk2/pit"]
                else:
                    skipped[name] = "Prediction fixture requires the Outcast Pit BSP (--jk2)"
            elif name == "jk3/yavin_relief":
                skipped[name] = "Hand-authored relief test room without a retail BSP"
            else:
                skipped[name] = "No catalogued retail source"
    return skipped


def audit(args, name, job):
    parent, (archive, member) = job
    export = args.map_file or STAGE / "maps" / (name + ".map")
    compiled = args.proc_file or args.proc_root / (name + ".proc")
    receipt = args.receipt or STAGE / "reports" / (parent + ".surfaces.tsv")
    group = "retail" if name == parent else "derived"
    report = args.output / group / (name + ".tsv")
    row = dict(name=name, group=group, parent=parent, archive=archive.name, member=member.filename,
               crc=f"{member.CRC:08x}", report=report.relative_to(args.output).as_posix())
    try:
        row["proc_predates_map"] = compiled.stat().st_mtime_ns < export.stat().st_mtime_ns
        if args.receipt and not receipt.is_file():
            raise FileNotFoundError(receipt)
        row["receipt"] = receipt.is_file()
        report.parent.mkdir(exist_ok=True, parents=True)
        with tempfile.TemporaryDirectory(dir=args.output) as directory:
            bsp = Path(directory) / Path(member.filename).name
            with ZipFile(archive) as pk3, pk3.open(member) as source, bsp.open("xb") as target:
                shutil.copyfileobj(source, target)
            command = [args.validator, bsp, export, compiled, report]
            tree = args.tree
            if args.tree_root:
                candidate = args.tree_root / (name + ".nodes")
                if candidate.is_file():
                    tree = candidate
            if tree:
                command[1:1] = ["--tree", tree]
                row["tree"] = str(tree.resolve())
            if row["receipt"]:
                command.append(receipt)
            result = subprocess.run(command, capture_output=True, text=True, errors="replace", timeout=args.timeout)
        summary = SUMMARY.search(result.stdout)
        if result.returncode or not summary:
            raise ValueError(f"validator exit {result.returncode}: {result.stderr or result.stdout}")
        with report.open(encoding="utf-8") as stream:
            reader = csv.DictReader(stream, delimiter="\t")
            if reader.fieldnames != HEADER:
                raise ValueError("Unexpected validator report header")
            row["priority"] = dict.fromkeys(PRIORITIES, 0)
            for hit in reader:
                if hit["priority"] not in PRIORITIES:
                    raise ValueError("Unknown coverage priority")
                row["priority"][hit["priority"]] += 1
        for key, value in zip(FIELDS, summary.groups(), strict=True):
            row[key] = float(value) if key == "missing" else int(value)
    except (OSError, ValueError, BadZipFile, subprocess.TimeoutExpired) as exc:
        row["error"] = str(exc)
    return row


def write_report(output, summary):
    """Rank the widest native samples. Keep one location per brush and candidate owner."""
    lines = ["# JKX map coverage", "",
             "Each finding is a source triangle with missing coverage. Surface IDs count once per map. "
             "The converter and dmap columns suggest where to investigate. Uncertain samples lack a unique owner.",
             "", "Inspect samples without a nearby explanation first. Nearby samples have a matching neighbor "
             "within half a unit or a rendered slope crossing the area probe. Narrow samples have a radius below one unit and can still indicate visible holes. "
             "All three groups remain in the TSV files.",
             "", "An older PROC (†) warrants a freshness check. File timestamps alone cannot establish a geometry change. "
             "See [all results](summary.json) for input identities, missing receipts and failures."]
    for group in ("retail", "derived"):
        for title in ("jk2", "jk3"):
            maps = [r for r in summary["maps"] if r["group"] == group and r["name"].startswith(title + "/")]
            if not maps:
                continue
            counts = Counter()
            best = {}
            surfaces = set()
            errors = []
            for row in maps:
                if "error" in row:
                    errors.append(f"- {row['name']} — {' '.join(row['error'].split())[:240]}")
                    continue
                with (output / row["report"]).open(encoding="utf-8") as stream:
                    for hit in csv.DictReader(stream, delimiter="\t"):
                        status = hit["status"]
                        counts[status] += 1
                        surfaces.add((row["name"], hit["surface"]))
                        key = (row["name"], hit["priority"], hit["brush"] if status != "uncertain"
                               else "surface-" + hit["surface"], status)
                        radius = float(hit["radius"])
                        if key not in best or radius > best[key][0]:
                            best[key] = radius, row, hit
            older = sum(r.get("proc_predates_map", False) for r in maps if "error" not in r)
            lines += ["", f"## {title.upper()} {group}", "",
                      "| Completed | Older PROC | Surfaces affected | Findings | Converter | dmap | Uncertain |",
                      "|---:|---:|---:|---:|---:|---:|---:|",
                      f"| {len(maps)-len(errors)}/{len(maps)} | {older} | {len(surfaces)} | {counts.total()} "
                      f"| {counts['converter']} | {counts['dmap']} | {counts['uncertain']} |"]
            for priority in PRIORITIES:
                total = sum(row["priority"][priority] for row in maps if "error" not in row)
                if not total:
                    continue
                lines += ["", f"### {priority.capitalize()} ({total})", "",
                          "| Map | Candidate | Brush | Side | Surface / triangle | Radius | Neighbor | Location |",
                          "|---|---|---:|---:|---:|---:|---|---|"]
                samples = (item for key, item in best.items() if key[1] == priority)
                for radius, row, hit in sorted(samples, key=lambda item: -item[0])[:10]:
                    location = " ".join(f"{float(hit[axis]):.2f}" for axis in "xyz")
                    mark = "†" if row["proc_predates_map"] else ""
                    lines.append(f"| [{row['name']}]({row['report']}){mark} | {hit['status']} | {hit['brush']} "
                                 f"| {hit['side']} | {hit['surface']} / {hit['triangle']} | {radius:.2f} "
                                 f"| {hit['neighbor']} | `{location}` |")
            if errors:
                lines += ["", "### Failed audits", "", *errors]
    for name, result in summary.get("materials_only", {}).items():
        lines.extend(["", f"## {name} (materials only)", "",
                      "Hand-built room without a retail BSP. Counts verify material presence only.", "",
                      "```", result["details"], "```"])
    if summary["skipped"]:
        lines += ["", "## Outside the audit", ""]
        lines.extend(f"- {name} — {reason}" for name, reason in summary["skipped"].items())
    (output / "report.md").write_text("\n".join(lines) + "\n", encoding="utf-8")


LOGIC_HEADER = "title map entity class flags field expected owner binding status severity reason".split()
STATUSES = "matched missing unresolved excluded builtin external unsupported".split()


def logic_inputs(args, title, directory, stack):
    """Keep declarations and program names shared across this title's native audits."""
    root = ((args.capture / title) if args.capture else (args.packs or args.stage or STAGE)).resolve()
    base = root / "jkx.pk4"
    if (args.packs or args.capture) and not base.is_file():
        base = STAGE / "jkx.pk4"
    paths = [base] if base.is_file() else []
    if args.packs:
        paths.extend(sorted(p for p in root.glob("*.pk4") if re.fullmatch(
            rf"(?:maps_{title}|assets_(?:{title}|jkx)\d+(?:_\d+)?)\.pk4", p.name)))
    programs = set()
    declarations = {}
    maps = {}
    for path in paths:
        pack = stack.enter_context(ZipFile(path))
        for member in pack.infolist():
            key = member.filename.replace("\\", "/").lower()
            if key.startswith("def/") and key.endswith(".def"):
                declarations[key] = (pack, member)
            elif key.startswith(f"scripts/{title}/") and key.endswith(".script"):
                programs.add(key)
            elif path.name == f"maps_{title}.pk4" and key.endswith((".map", ".script")):
                maps[key] = (pack, member)
    if not args.packs:
        for path in (root / "def").rglob("*.def"):
            declarations[path.relative_to(root).as_posix().lower()] = (None, path)
        programs.update(path.relative_to(root).as_posix() for path in (root / "scripts" / title).rglob("*.script"))
    directory.mkdir()
    (directory / "programs.txt").write_text("".join(p + "\n" for p in sorted(programs)), encoding="utf-8")
    with (directory / "declarations.def").open("wb") as target:
        for key in sorted(declarations):
            pack, member = declarations[key]
            with (pack.open(member) if pack else member.open("rb")) as source:
                shutil.copyfileobj(source, target)
            target.write(b"\n")
    info = dict(root=str(root), mode="packs" if args.packs else "loose", packs=list(map(str, paths)),
                programs=len(programs), declarations=len(declarations))
    return directory, maps, info


def logic_counts(rows):
    totals = dict(status=Counter(), severity=Counter(), fields={}, classes={})
    for row in rows:
        for key in ("status", "severity"):
            totals[key].update(row[key])
        for key in ("fields", "classes"):
            for name, counts in row[key].items():
                totals[key].setdefault(name, Counter()).update(counts)
    return totals


def logic_audit(args, name, job, inputs):
    parent, (archive, member) = job
    title, stem = name.split("/", 1)
    directory, maps, info = inputs
    report = args.output / (name + ".tsv")
    row = dict(name=name, parent=parent, archive=archive.name, member=member.filename,
               crc=f"{member.CRC:08x}", report=report.relative_to(args.output).as_posix())
    try:
        work = directory / stem
        work.mkdir()
        bsp = work / "source.bsp"
        with ZipFile(archive) as pk3, pk3.open(member) as source, bsp.open("xb") as target:
            shutil.copyfileobj(source, target)

        def exported(extension):
            key = f"maps/{name}.{extension}"
            if not args.packs:
                return Path(info["root"]) / key
            path = work / f"export.{extension}"
            if key in maps:
                pack, entry = maps[key]
                with pack.open(entry) as source, path.open("xb") as target:
                    shutil.copyfileobj(source, target)
            return path

        export, linked = exported("map"), exported("script")
        if not export.is_file():
            raise ValueError(f"Missing maps/{name}.map in {info['root']}")
        row["linked"] = linked.is_file()
        command = [args.validator, "--logic", title, stem, bsp, export, linked if row["linked"] else "-",
                   directory / "programs.txt", report, directory / "declarations.def"]
        result = subprocess.run(command, capture_output=True, text=True, errors="replace", timeout=args.timeout)
        if result.returncode:
            raise ValueError(f"Exit {result.returncode} {(result.stdout + result.stderr).strip()}")
        counts = logic_counts([])
        with report.open(encoding="utf-8", errors="replace", newline="") as source:
            reader = csv.DictReader(source, delimiter="\t", quoting=csv.QUOTE_NONE)
            if reader.fieldnames != LOGIC_HEADER:
                raise ValueError("Invalid native logic report header")
            for entry in reader:
                status = entry["status"]
                if None in entry or entry["reason"] is None or status not in STATUSES:
                    raise ValueError(f"Malformed native record at line {reader.line_num}")
                counts["status"][status] += 1
                counts["severity"][entry["severity"]] += 1
                counts["fields"].setdefault(entry["field"], Counter())[status] += 1
                counts["classes"].setdefault(entry["class"], Counter())[status] += 1
        row.update(counts)
    except (OSError, ValueError, BadZipFile, csv.Error, subprocess.TimeoutExpired) as exc:
        row["error"] = str(exc)
    finally:
        if work.is_dir():
            shutil.rmtree(work)
    return row


def run_logic(args, jobs, names):
    titles = sorted({name.split("/", 1)[0] for name in names})
    rows = []
    with tempfile.TemporaryDirectory(dir=args.output) as tmp, ExitStack() as stack:
        inputs = {title: logic_inputs(args, title, Path(tmp) / title, stack) for title in titles}
        for title in titles:
            (args.output / title).mkdir()
        with ThreadPoolExecutor(max_workers=args.jobs) as pool:
            for row in pool.map(lambda n: logic_audit(args, n, jobs[n], inputs[n.split("/", 1)[0]]), names):
                rows.append(row)
                print(row["name"], row.get("error") or dict(row["status"]), flush=True)
    lines = ["# JKX map logic audit", "", "Counts refer to native TSV rows. NPC and scripted NPC rows overlap."]
    totals = {}
    for title in titles + ["all"]:
        subset = [r for r in rows if title == "all" or r["name"].startswith(title + "/")]
        valid = [r for r in subset if "error" not in r]
        counts = logic_counts(valid)
        totals[title] = dict(completed=len(valid), failed=len(subset) - len(valid), **counts)
        lines += ["", f"## {title} ({len(valid)}/{len(subset)} maps)", ""]
        if title in inputs:
            info = inputs[title][2]
            lines += [f"{info['mode']} input at `{info['root']}` with {info['programs']} programs and "
                      f"{info['declarations']} declaration files.", ""]
            lines.extend(f"- `{p}`" for p in info["packs"])
        lines += ["", "| Field | " + " | ".join(STATUSES) + " |", "|---|" + "---:|" * len(STATUSES)]
        for key, values in sorted(counts["fields"].items()):
            lines.append(f"| {key} | " + " | ".join(str(values[s]) for s in STATUSES) + " |")
        print(title, counts["severity"], counts["status"])
    lines += ["", "## Map reports", ""]
    for row in rows:
        lines.append(f"- {row['name']} — {row['error']}" if "error" in row else
                     f"- [{row['name']}]({row['report']}) — {dict(row['severity'])}")
    summary = dict(inputs={t: inputs[t][2] for t in titles}, totals=totals, maps=rows)
    (args.output / "summary.json").write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8")
    (args.output / "report.md").write_text("\n".join(lines) + "\n", encoding="utf-8")
    return int(bool(totals["all"]["failed"]))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--jk2", type=Path, help="Outcast GameData/base")
    parser.add_argument("--jk3", type=Path, help="Academy GameData/base")
    parser.add_argument("--validator", type=Path, default=CLIENT)
    parser.add_argument("--output", type=Path, required=True, help="New report directory under .tmp/")
    parser.add_argument("--jobs", type=int, default=2, choices=range(1, 5))
    parser.add_argument("--timeout", type=int, default=300, help="Seconds per native audit")
    parser.add_argument("--logic", action="store_true", help="Audit entity and script bindings instead of surfaces")
    inputs = parser.add_mutually_exclusive_group()
    inputs.add_argument("--capture", type=Path, help="Title directories emitted by pack-install --logic-copy")
    inputs.add_argument("--stage", type=Path, help="Loose JKX directory for --logic (default .install/jkx)")
    inputs.add_argument("--packs", type=Path, help="Generated PK4 directory for --logic")
    parser.add_argument("--map-file", type=Path, help="Replay a single earlier map export")
    proc = parser.add_mutually_exclusive_group()
    proc.add_argument("--proc-file", type=Path, help="Replay an earlier compiler result")
    proc.add_argument("--proc-root", type=Path,
                      help="Read all compiled inputs from this maps directory, without staged fallback")
    tree = parser.add_mutually_exclusive_group()
    tree.add_argument("--tree", type=Path, help="Single-area dmap validation tree from the same compile")
    tree.add_argument("--tree-root", type=Path, help="Use matching <title>/<map>.nodes files where present")
    parser.add_argument("--receipt", type=Path, help="Override the staged surface receipt for one replay")
    parser.add_argument("maps", nargs="*", help="Catalog IDs such as jk3/yavin1b, default all selected titles")
    args = parser.parse_args()
    if args.logic and any((args.map_file, args.proc_file, args.proc_root, args.tree, args.tree_root, args.receipt)):
        parser.error("--logic cannot use surface replay options")
    if (args.stage or args.packs or args.capture) and not args.logic:
        parser.error("--stage, --capture and --packs require --logic")
    if args.logic and not (args.packs or args.capture or args.stage or STAGE).is_dir():
        parser.error("Provide an existing --stage, --capture or --packs directory")
    args.proc_root = args.proc_root or STAGE / "maps"
    if args.tree_root and not args.tree_root.is_dir():
        parser.error("--tree-root requires an existing directory")
    bases = {title: base for title, base in (("jk2", args.jk2), ("jk3", args.jk3)) if base}
    if not bases or args.timeout <= 0 or not args.validator.is_file():
        parser.error("Provide --jk2 and/or --jk3, a positive timeout and a built mapvalidator")
    if (args.map_file or args.proc_file or args.receipt or args.tree) and len(args.maps) != 1:
        parser.error("Replay overrides require one map ID")
    args.output = args.output.resolve()
    if args.output.exists() or not args.output.is_relative_to(ROOT / ".tmp"):
        parser.error("Choose a new directory under .tmp/")
    jobs = sources(bases)
    skipped = {} if args.logic else staged_extras(jobs, bases)
    names = sorted(set(args.maps) or jobs.keys())
    if unknown := set(names).difference(jobs):
        parser.error(f"No selected BSP for {sorted(unknown)}")
    args.output.mkdir(parents=True)
    if args.logic:
        return run_logic(args, jobs, names)
    rows = []
    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        for row in pool.map(lambda name: audit(args, name, jobs[name]), names):
            rows.append(row)
            message = row.get("error") or " ".join(f"{key}={row[key]}" for key in FIELDS)
            print(row["group"], row["name"], message, flush=True)
    totals = {}
    for group in ("retail", "derived"):
        subset = [row for row in rows if row["group"] == group and "error" not in row]
        totals[group] = dict(completed=len(subset), **{key: sum(r[key] for r in subset) for key in FIELDS})
        print(group, totals[group])
    materials_only = {}
    if not args.maps and "jk3/yavin_relief" in skipped:
        name = "jk3/yavin_relief"
        room = STAGE / "maps" / name
        result = subprocess.run([args.validator, "--materials", room.with_suffix(".map"), args.proc_root / (name + ".proc")],
                                capture_output=True, text=True, errors="replace", timeout=args.timeout)
        materials_only[name] = dict(details=(result.stdout + result.stderr).strip(), status=result.returncode)
        del skipped[name]
    summary = dict(totals=totals, maps=rows, skipped=skipped if not args.maps else {}, materials_only=materials_only,
                   compiled=str((args.proc_file or args.proc_root).resolve()))
    (args.output / "summary.json").write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8")
    write_report(args.output, summary)
    return int(any("error" in row for row in rows) or any(r["status"] for r in materials_only.values()))


if __name__ == "__main__":
    sys.exit(main())
