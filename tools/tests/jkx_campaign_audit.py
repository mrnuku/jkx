"""Validate the native campaign audit in the existing isolated JKX profile."""
import argparse
from collections import Counter
import csv
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from convert_yavin import PROFILE, RUNTIME, native_run


def audit(q4, base, title):
    report = PROFILE / "jkx/reports" / f"{title}-icarus.tsv"
    (PROFILE / f"{title}-campaign-audit-process.log").unlink(missing_ok=True)
    log = native_run(RUNTIME / "openQ4-client_x64.exe", RUNTIME, q4.resolve(strict=True),
                     PROFILE, ROOT / ".tmp/jkx/runtime-cache", f"{title}-campaign-audit",
                     ["+jkxQ3Convert", "--title", title, "icarus-audit", str(base.resolve(strict=True)), "+quit"], 240)
    totals = Counter()
    seen = set()
    offsets = {}
    with report.open(encoding="utf-8", errors="replace", newline="") as stream:
        for row in csv.DictReader(stream, delimiter="\t", quoting=csv.QUOTE_NONE):
            name = row["program"].lower()
            kind = row["kind"]
            totals[kind] += 1
            if kind == "op":
                offset = int(row["offset"])
                if offset <= offsets.get(name, 0) or name in seen:
                    raise RuntimeError(f"Bad instruction ordering in {name}")
                offsets[name] = offset
            elif name in seen or kind not in {"translated", "blocked", "invalid"}:
                raise RuntimeError(f"Unexpected result {row}")
            else:
                seen.add(name)
    summary = (f"programs={len(seen)} instructions={totals['op']} "
               f"translated={totals['translated']} invalid={totals['invalid']}")
    if not seen or not offsets.keys() <= seen or summary not in log:
        raise RuntimeError(f"Incomplete {title} audit {summary}")
    with report.with_name(f"{title}-exits.tsv").open(encoding="ascii", newline="") as stream:
        exits = list(csv.DictReader(stream, delimiter="\t"))
    if not exits or f"unavailable=0 exits={len(exits)}" not in log:
        raise RuntimeError(f"Incomplete {title} transition inventory")
    if title == "jk3":
        routes = {(e["map"], e["mapname"], e["tier_storyinfo"]) for e in exits}
        if (("maps/yavin1b.bsp", "academy1", "") not in routes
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
