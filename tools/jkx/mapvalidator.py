# Copyright (C) 2026 JKX
"""Audit loose JKX maps against retail BSPs without running the engine or changing the stage."""
import argparse
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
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


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--jk2", type=Path, help="Outcast GameData/base")
    parser.add_argument("--jk3", type=Path, help="Academy GameData/base")
    parser.add_argument("--validator", type=Path, default=CLIENT)
    parser.add_argument("--output", type=Path, required=True, help="New report directory under .tmp/")
    parser.add_argument("--jobs", type=int, default=2, choices=range(1, 5))
    parser.add_argument("--timeout", type=int, default=300, help="Seconds per native audit")
    parser.add_argument("--map-file", type=Path, help="Replay a single earlier map export")
    proc = parser.add_mutually_exclusive_group()
    proc.add_argument("--proc-file", type=Path, help="Replay an earlier compiler result")
    proc.add_argument("--proc-root", type=Path, default=STAGE / "maps",
                      help="Read all compiled inputs from this maps directory, without staged fallback")
    tree = parser.add_mutually_exclusive_group()
    tree.add_argument("--tree", type=Path, help="Single-area dmap validation tree from the same compile")
    tree.add_argument("--tree-root", type=Path, help="Use matching <title>/<map>.nodes files where present")
    parser.add_argument("--receipt", type=Path, help="Override the staged surface receipt for one replay")
    parser.add_argument("maps", nargs="*", help="Catalog IDs such as jk3/yavin1b, default all selected titles")
    args = parser.parse_args()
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
    skipped = staged_extras(jobs, bases)
    names = sorted(set(args.maps) or jobs.keys())
    if unknown := set(names).difference(jobs):
        parser.error(f"No selected BSP for {sorted(unknown)}")
    args.output.mkdir(parents=True)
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
