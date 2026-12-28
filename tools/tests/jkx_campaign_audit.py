# Copyright (C) 2026 JKX
"""Validate the native campaign audit in the existing isolated JKX profile."""
import argparse
from collections import Counter
import csv
import json
import re
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from convert_yavin import PROFILE, RUNTIME, native_run


def audit(q4, base, title):
    report = PROFILE / "jkx/reports" / f"{title}-icarus.tsv"
    (PROFILE / f"{title}-campaign-audit-process.log").unlink(missing_ok=True)
    log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                     PROFILE, ROOT / ".tmp/jkx/runtime-cache", f"{title}-campaign-audit",
                     ["+jkxQ3Convert", "--title", title, "icarus-audit", str(base.resolve(strict=True)), "+quit"], 240)
    totals = Counter()
    seen = set()
    spawn_only = set()
    dispositions = {}
    offsets = {}
    with report.open(encoding="utf-8", errors="replace", newline="") as stream:
        for row in csv.DictReader(stream, delimiter="\t", quoting=csv.QUOTE_NONE):
            name = row["program"].lower()
            kind = row["kind"]
            totals[kind] += 1
            if kind in {"translated", "blocked", "invalid"}:
                dispositions[name] = (kind, row["offset"])
            if kind == "actor-spawn":
                if title != "jk3" or name in spawn_only or name in seen or row["opcode"] != "27":
                    raise RuntimeError(f"Bad actor lifetime result {row}")
                spawn_only.add(name)
                continue
            if kind == "op":
                offset = int(row["offset"])
                if offset <= offsets.get(name, 0) or name in seen:
                    raise RuntimeError(f"Bad instruction ordering in {name}")
                offsets[name] = offset
            elif name in seen or kind not in {"translated", "blocked", "invalid"}:
                raise RuntimeError(f"Unexpected result {row}")
            else:
                seen.add(name)
    if any(dispositions.get(name, ("",))[0] != "blocked" for name in spawn_only):
        raise RuntimeError("Actor-only result must retain its generic blocker")
    if title == "jk3":
        yavin = {name for name in seen if name.startswith("scripts/yavin1/")}
        unresolved = sorted(name for name in yavin if dispositions[name][0] != "translated" and name not in spawn_only)
        print("Actor-spawn candidates", len(spawn_only), "Yavin", len(yavin & spawn_only), "unresolved", unresolved)
    summary = (f"programs={len(seen)} instructions={totals['op']} "
               f"translated={totals['translated']} invalid={totals['invalid']}")
    if not seen or not offsets.keys() <= seen or summary not in log:
        raise RuntimeError(f"Incomplete {title} audit {summary}")
    with report.with_name(f"{title}-exits.tsv").open(encoding="ascii", newline="") as stream:
        exits = list(csv.DictReader(stream, delimiter="\t"))
    if not exits or f"unavailable=0 exits={len(exits)}" not in log:
        raise RuntimeError(f"Incomplete {title} transition inventory")
    if title == "jk3":
        for stem in ("yavin1", "yavin1b", "academy1"):
            directory = RUNTIME / "jkx/maps/jk3"
            manifest = directory / f"{stem}.entities.json"
            if not manifest.is_file():
                print(stem, "no staged entity inventory")
                continue
            from convert_yavin import map_dependencies, scene_entities
            script = (directory / f"{stem}.script").read_text(encoding="utf-8")
            callbacks = Counter(re.findall(r"^void (\w+)\( entity owner \)", script, re.M))
            total = 0
            missing = []
            for row in map_dependencies(stem, directory, scene_entities(stem, directory)):
                source = row["source"]
                if source.get("classname") != "target_scriptrunner":
                    continue
                total += 1
                program = "scripts/" + source["usescript"].lower().removesuffix(".ibi") + ".ibi"
                names = [e["function"].removeprefix("jk3::") for e in row["converted"] if "function" in e]
                if not names or any(callbacks[name] != 1 for name in names):
                    missing.append({"entity": row["index"], "program": program,
                                    "translation": dispositions.get(program, ("absent", None)), "callbacks": names})
            (report.parent / f"{stem}-unbound.json").write_text(json.dumps(missing, indent=2), encoding="utf-8")
            print(stem, "linked", total - len(missing), "/", total, "unbound", [e["entity"] for e in missing])
        routes = {(e["map"], e["mapname"], e["tier_storyinfo"]) for e in exits}
        if (("maps/yavin1b.bsp", "academy1", "") not in routes
                or ("maps/academy1.bsp", "yavin2", "") not in routes
                or ("maps/yavin2.bsp", "+ingameGotoTier", "1") not in routes
                or sum(route[1:] == ("+ingameMissionSelect", "++") for route in routes) != 15):
            raise RuntimeError("Unexpected Academy tier routing")
    print(title, len(exits), "exits")
    print(title, summary, "blocked", totals["blocked"])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--academy", type=Path, required=True)
    parser.add_argument("--outcast", type=Path, required=True)
    args = parser.parse_args()
    audit(args.q4, args.academy, "jk3")
    audit(args.q4, args.outcast, "jk2")
