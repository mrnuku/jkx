# Copyright (C) 2026 JKX
"""Export SP maps through the native encounter planner without running dmap or staging."""
import argparse
from collections import Counter
from concurrent.futures import ThreadPoolExecutor, as_completed
from itertools import accumulate
import json
import math
from pathlib import Path
import re
import shutil
import subprocess
import sys
import time
from zipfile import ZipFile

from jkx_map_survey import inventory, native_run, ROOT, RUNTIME
from benchmark_jkx_bsp import CLIENT
from jkx_catalog import MAP_LIST, map_rows

PRIORITY = ("jk2/kejim_post", "jk3/hoth2", "jk2/artus_detention", "jk3/taspir1", "jk3/yavin1b")
MP_SAMPLE = ("jk2/ffa_raven", "jk3/ffa3")
FIELDS = ("classname", "q3_source_entity", "origin", "source_origin", "spawn_excluded_skills",
          "not_easy", "not_medium", "not_hard", "noFlood", "def_spawn_actor", "name", "solid", "noclipmodel")
SOURCE_REASONS = ("eligible", "cinematic", "carrier", "protected", "repeat", "objective", "script", "unsupported")
SOURCE = re.compile("jkxQ3Convert: encounter sources " + " ".join(key + r" (\d+)" for key in SOURCE_REASONS))
FLOOR = re.compile(r"jkxQ3Convert: encounter floors rejected (\d+), additional slots per tier (\d+) (\d+) (\d+)")


def inventory_map(path):
    """Compare native output only. No retail data or placement decisions are parsed here."""
    records, slots = Counter(), Counter()
    text = path.read_bytes().replace(b"\r\n", b"\n")
    for block in text.split(b'\n{\n"classname" ')[1:]:
        fields = dict(re.findall(rb'^"([^"]+)" "([^"]*)"$', b'"classname" ' + block.split(b"\n}", 1)[0], re.M))
        record = tuple(fields.get(key.encode(), b"").decode("utf-8", "replace") for key in FIELDS)
        records[record] += 1
        keys = {key for key in fields if key.startswith(b"reinforcement_")}
        if not keys:
            continue
        keys.remove(b"reinforcement_count")
        count = int(fields[b"reinforcement_count"])
        if not 1 <= count <= 3:
            raise ValueError(f"Bad slot count on {record}")
        for index in range(1, count + 1):
            prefix = f"reinforcement_{index}_".encode()
            keys.remove(prefix + b"density")
            keys.remove(prefix + b"origin")
            if int(fields[prefix + b"density"]) != index + 1:
                raise ValueError(f"Non-cumulative slot density on {record}")
            origin = tuple(map(float, fields[prefix + b"origin"].split()))
            if len(origin) != 3 or not all(map(math.isfinite, origin)):
                raise ValueError(f"Bad slot origin on {record}")
            slots[index] += 1
        if keys:
            raise ValueError(f"Unpaired reinforcement fields on {record}")
    if not records or sum(records.values()) != text.count(b'\n"classname" '):
        raise ValueError(f"Unexpected entity formatting in {path}")
    if text.count(b'\n"reinforcement_') != slots[1] + 2 * slots.total():
        raise ValueError(f"Orphan or duplicate placement field in {path}")
    return records, [slots[i] for i in range(1, 4)]


def inspect_map(row, profile):
    name = row.name.split("/")[1]
    log = (profile / "jkx/logs" / f"{name}.log").read_text(encoding="utf-8", errors="replace")
    rel = f"jkx/maps/{row.name}.map"
    if not re.search(r"jkxQ3Convert: staged \d+ loose survey outputs for " + re.escape(rel[4:]), log):
        raise ValueError(f"No native export receipt for {row.name}")
    result = compare(row, profile / rel)
    if row.modes != "sp":
        if SOURCE.search(log) or FLOOR.search(log) or any(result["additional"]):
            raise ValueError(f"MP isolation failed on {row.name}")
        return result
    sources, = SOURCE.findall(log)
    placement, = FLOOR.findall(log)
    decisions = dict(zip(SOURCE_REASONS, map(int, sources)))
    rejected, *extras = map(int, placement)
    if result["additional"] != extras:
        raise ValueError(f"{row.name} wrote {result['additional']}, expected {extras}")
    supported = decisions["eligible"] - rejected
    if extras != sorted(extras, reverse=True) or extras[0] > supported:
        raise ValueError(f"Inconsistent tier counts on {row.name}")
    result.update(sources=decisions, rejected_floor=rejected, exhausted=[supported - n for n in extras])
    return result


def compare(row, path):
    original, _ = inventory_map(RUNTIME / "jkx/maps" / (row.name + ".map"))
    current, extras = inventory_map(path)
    return dict(additional=extras, cumulative=list(accumulate(extras)), original=original.total(),
                removed=list((original - current).elements()), added=list((current - original).elements()))


def check_originals(report):
    # Compiled face selection can add or remove a non-solid render model.
    # Keep it in the diff. It has no actor, skill mask or flood seed.
    static = ("func_static", "", "0 0 0", "", "", "", "", "", "1", "", "q3_compiled_faces", "0", "1")
    for key, result in report["maps"].items():
        if any(tuple(entry) != static for entry in result["removed"] + result["added"]):
            report["failures"][key] = "Review changed entity identities, origins, skill masks or flood flags"


def summarize(results):
    """Count retail SP only; Pit2 references the source profile rather than doubling it."""
    totals = {}
    for title in ("jk2", "jk3"):
        samples = [r for key, r in results.items() if key.startswith(title + "/") and "sources" in r]
        decisions = {label: sum(r["sources"][label] for r in samples) for label in SOURCE_REASONS}
        totals[title] = dict(retail_maps=len(samples), sources=decisions,
                             maps_with_slots=sum(bool(r["additional"][0]) for r in samples),
                             rejected_floor=sum(r["rejected_floor"] for r in samples))
        for field in ("additional", "cumulative", "exhausted"):
            totals[title][field] = [sum(r[field][tier] for r in samples) for tier in range(3)]
    return totals


def markdown(report):
    """Keep live NPC counts and campaign outcomes out of the placement survey."""
    lines = ["# SP encounter export survey", "",
             "The 2×, 3× and 4× columns count cumulative extra sites before live checks. "
             "Floor counts eligible sources rejected by the initial support and clearance test. "
             "No space counts supported sources missing a site at each successive tier. "
             "Exclusions give the first native reason per source.", ""]
    for title, total in report["totals"].items():
        lines += [f"## {title.upper()} SP", "",
                  "| Map | Eligible | Floor | 2× | 3× | 4× | No space 2/3/4 | Exclusions |",
                  "|---|---:|---:|---:|---:|---:|---:|---|"]
        rows = [(key.split("/")[1], row) for key, row in sorted(report["maps"].items())
                if key.startswith(title + "/") and "sources" in row]
        for label, row in [*rows, ("**Total**", total)]:
            reasons = row["sources"]
            excluded = ", ".join(f"{key} {reasons[key]}" for key in SOURCE_REASONS[1:] if reasons[key])
            sites = " | ".join(map(str, row["cumulative"]))
            missed = "/".join(map(str, row["exhausted"]))
            lines.append(f"| {label} | {reasons['eligible']} | {row['rejected_floor']} | "
                         f"{sites} | {missed} | {excluded or '—'} |")
        lines.append("")
    for key, row in report["maps"].items():
        if "derived_from" in row:
            lines += [f"`{key}` inherits the sites of `{row['derived_from']}` and is excluded from totals.", ""]
    verified = [key for key in MP_SAMPLE if key in report["maps"]]
    lines += [f"Checked {len(report['installed_mp'])} installed MP maps and {len(verified)} fresh MP exports "
              "for unexpected encounter fields.", ""]
    for label in ("incomplete", "failures"):
        if report.get(label):
            lines += [f"## {label.capitalize()}", ""]
            lines += [f"- `{key}`" for key in sorted(report[label])]
            lines.append("")
    return "\n".join(lines)


def check_mp(rows, report):
    maps = RUNTIME / "jkx/maps"
    expected = {key for key, row in rows.items() if row.modes != "sp"}
    expected.update(p.relative_to(maps).with_suffix("").as_posix() for p in maps.glob("jk*/pit_mp*.map"))
    for key in sorted(expected):
        scene = maps / (key + ".map")
        if not scene.is_file() or b'"reinforcement_' in scene.read_bytes():
            report["failures"]["installed:" + key] = "Missing MP map or unexpected slot"
        else:
            report["installed_mp"].append(key)


def run_converter(profile, q4, name, args):
    multi = "win_allowMultipleInstances" if sys.platform == "win32" else "sys_allowMultipleInstances"
    config = profile / "jkx/configs/encounter.cfg"
    config.parent.mkdir(parents=True)
    config.write_text("set logFile 1\nset com_timestampPrints 2\n", encoding="ascii")
    command = ["+set", multi, "1", "+set", "in_mouse", "0", "+set", "s_noSound", "1",
               "+set", "r_screen", "1", "+set", "r_mode", "-1", "+set", "r_windowWidth", "1280",
               "+set", "r_windowHeight", "720", "+exec", "configs/encounter.cfg",
               *args]
    cache = profile / "cache"
    cache.mkdir()
    return native_run(CLIENT, RUNTIME, q4, profile, cache, name, command, 600, render_api="vulkan")


def export(row, path, info, base, q4, work):
    title, name = row.name.split("/")
    profile = work / row.name
    profile.mkdir(parents=True)
    bsp = profile / Path(info.filename).name
    with ZipFile(path) as archive, archive.open(info) as source, bsp.open("xb") as target:
        shutil.copyfileobj(source, target)
    options = [] if row.lighting == "retail" else ["trim-lights", "8", "64", "surface-lights", "group-points"]
    # Match the staged campaign's linkage when comparing with an installed pair.
    # The converter validates the destination BSP identity and compiled geometry.
    world = ["brush-world"]
    if row.name == "jk2/kejim_post" and b'"nextMap" "jk2/kejim_base"' in (
            RUNTIME / "jkx/maps/jk2/kejim_post.map").read_bytes():
        world = ["jk2-runners", "brush-world", "jk2-next-base", "kejim_base"]
    run_converter(profile, q4, name, ["+jkxQ3Convert", "--title", title, "survey",
                                     str(bsp), "0", name, str(base), *options, *world])
    return profile


def audit(args):
    work = args.output.resolve()
    if ROOT / ".tmp" not in work.parents:
        raise ValueError("Choose a fresh transient directory under .tmp")
    work.mkdir(parents=True)
    rows = {r.name: r for r in map_rows(MAP_LIST.read_text(encoding="ascii"))}
    bases = {t: getattr(args, t).resolve(strict=True) for t in ("jk2", "jk3")}
    archives = {title: inventory(base, title) for title, base in bases.items()}
    academy_mp = inventory(bases["jk3"], "jk3", mp=True)
    q4 = args.q4.resolve(strict=True)
    start = time.monotonic()
    report = dict(fields=FIELDS, maps={}, failures={}, installed_mp=[])

    def run(row):
        begun = time.monotonic()
        title, name = row.name.split("/")
        entries = academy_mp if row.source.startswith("maps/mp/") else archives[title]
        archive, member = entries[name]
        if member.filename.lower() != row.source:
            raise ValueError(f"{row.name} source mismatch")
        profile = export(row, archive, member, bases[title], q4, work)
        result = inspect_map(row, profile)
        result["seconds"] = round(time.monotonic() - begun, 2)
        return result

    def save():
        report["seconds"] = round(time.monotonic() - start, 2)
        report["totals"] = summarize(report["maps"])
        (work / "survey.json").write_text(json.dumps(report, indent=2, sort_keys=True) + "\n", encoding="utf-8")

    retail = [r.name for r in rows.values() if r.modes == "sp" and not r.derived]
    samples = dict.fromkeys((*PRIORITY, *MP_SAMPLE, *retail))
    with ThreadPoolExecutor(args.jobs) as pool:
        pending = {pool.submit(run, rows[key]): key for key in samples}
        check_mp(rows, report)
        for future in as_completed(pending):
            key = pending[future]
            try:
                result = report["maps"][key] = future.result()
                print(key, result["cumulative"], "removed", len(result["removed"]), "added", len(result["added"]),
                      flush=True)
            except (OSError, KeyError, ValueError, RuntimeError, subprocess.SubprocessError) as error:
                report["failures"][key] = str(error)
                print(key, error, file=sys.stderr, flush=True)
            save()
    for key, row in rows.items():
        if row.modes == "sp" and row.derived:
            try:
                source = work / row.source / "jkx/maps" / (row.source + ".map")
                profile = work / key
                log = run_converter(profile, q4, key.split("/")[1],
                                    ["+set", "jkx_worker", "1", "+jkxQ3Convert", "derive-scene", key,
                                     str(source.resolve(strict=True))])
                if f"jkxQ3Convert: derived {key} " not in log:
                    raise ValueError("Missing native derivation receipt")
                result = compare(row, profile / "jkx/derived" / (key + ".map"))
                result["derived_from"] = row.source
                if result["additional"] != report["maps"][row.source]["additional"]:
                    raise ValueError("Derived map changed formation slots")
                report["maps"][key] = result
            except (OSError, KeyError, ValueError, RuntimeError, subprocess.SubprocessError) as error:
                report["failures"][key] = str(error)
    check_originals(report)
    save()
    (work / "survey.md").write_text(markdown(report), encoding="utf-8")
    return int(bool(report["failures"]))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for title in ("jk2", "jk3"):
        parser.add_argument("--" + title, type=Path, required=True, help=f"{title} retail GameData/base")
    parser.add_argument("--q4", type=Path, required=True, help="Quake 4 basepath")
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--jobs", type=int, default=2, choices=range(1, 5))
    sys.exit(audit(parser.parse_args()))
