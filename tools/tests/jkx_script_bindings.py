# Copyright (C) 2026 JKX
"""Recheck failed ICARUS links against native survey logs and emitted entry points."""

import argparse
from collections import Counter
import json
from pathlib import Path
import re


ROOT = Path(__file__).resolve().parents[2]
SURVEY = ROOT / ".install/map-survey"
ENTRY = re.compile(r"^void icarus_(\w+)_(\d+)\( entity owner \)", re.M)
UNSUPPORTED = re.compile(r"ICARUS entity (\d+) unsupported (\S+)")
ABSENT = re.compile(r"ICARUS (?:actor \d+ missing source |entity \d+ missing program )"
                    r"|missing retail ICARUS sample |missing source callback 'scripts/")
DEFERRED = re.compile(r"deferred runner entity \d+ callback 'scripts/|unsupported brush owner operation .* in scripts/")


def warnings(log):
    with log.open(encoding="utf-8", errors="replace") as stream:
        for line in stream:
            if "WARNING:" in line:
                yield re.sub(r"\^\d", "", line.partition("WARNING:")[2]).strip()


def compare(baseline, survey, staged):
    records = []
    for path in sorted(baseline.glob("jk[23]/*/compile.log")):
        key = path.parent.relative_to(baseline)
        name = key.as_posix()
        previous = set(warnings(path))
        current = survey / key / "compile.log"
        script = staged / key.with_suffix(".script")
        if not script.exists() and not any(UNSUPPORTED.search(w) or ABSENT.search(w) for w in previous):
            continue
        receipt = current.with_name("receipt.json")
        if (not current.is_file() or not receipt.is_file() or not script.is_file()
                or json.loads(receipt.read_bytes()).get("result") != "sealed"):
            records.append(dict(map=name, result="unverified"))
            continue
        active = set(warnings(current))
        entries = ENTRY.findall(script.read_text(encoding="utf-8", errors="replace"))
        for message in sorted(previous | active):
            match = UNSUPPORTED.search(message)
            if match:
                # The baseline failures are runner entries. A helper with
                # the same instruction offset is not evidence of a link.
                stems = [role for role, entity in entries if entity == match[1] and role == "runner"]
                if message in active:
                    result = "unsupported"
                elif not stems:
                    result = "no-entry"
                else:
                    result = "entry-found"
                records.append(dict(map=name, result=result, entity=int(match[1]), source=match[2], roles=stems))
            elif ABSENT.search(message):
                result = "retained" if message in previous and message in active else (
                    "new" if message in active else "no-longer-reported")
                records.append(dict(map=name, result=result, diagnostic=message))
            elif message in active and DEFERRED.search(message):
                # Expanded discovery can expose another owner outside the original runner set.
                records.append(dict(map=name, result="deferred", diagnostic=message))
    return records


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("survey", type=Path)
    parser.add_argument("--baseline", type=Path, default=SURVEY / "efull")
    parser.add_argument("--staged", type=Path, default=ROOT / ".install/jkx/maps")
    parser.add_argument("--report", type=Path, required=True)
    args = parser.parse_args()
    if not any(args.baseline.glob("jk[23]/*/compile.log")) or not args.survey.is_dir():
        parser.error("Both surveys must exist")
    records = compare(args.baseline, args.survey, args.staged)
    counts = Counter(row["result"] for row in records)
    print(dict(counts))
    args.report.write_text(json.dumps(records, indent=2) + "\n", encoding="utf-8")
    return int(any(counts[key] for key in ("unsupported", "unverified", "no-entry")))


if __name__ == "__main__":
    raise SystemExit(main())
