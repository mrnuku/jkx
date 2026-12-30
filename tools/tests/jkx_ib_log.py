# Copyright (C) 2026 JKX
"""Review startup script diagnostics in the installed map-load receipts."""
import argparse
from collections import Counter, defaultdict
import json
from pathlib import Path
import re

from jkx_script_load import installed_inventory


WARNING = re.compile(r"WARNING:\s+(.*(?:JKX_|\.script\(\d+\): Thread |[Cc]allback).*)")


def startup(path):
    """Keep warnings between Map and the active marker, excluding shutdown summaries."""
    active = None
    for raw in path.read_text(encoding="utf-8", errors="replace").splitlines():
        line = re.sub(r"\^[0-9]", "", raw).strip()
        if line.startswith("Map: "):
            active = line[5:]
            issues = Counter()
            summary = False
        elif active and re.fullmatch(re.escape(path.stem) + r"_ok_\d+", line):
            yield active, issues
            active = None
        elif active and re.fullmatch(r"-+ Warnings -+", line):
            summary = True
        elif active and summary and re.match(r"\d+ warnings?\b", line):
            summary = False
        elif active and not summary and (warning := WARNING.fullmatch(line)):
            issues[warning[1]] += 1


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--profile", type=Path, required=True)
    args = parser.parse_args()
    logs = args.profile / "jkx/logs"
    receipts = json.loads((logs / "script-load-installed.json").read_text(encoding="utf-8"))
    groups = defaultdict(list)
    counts = Counter()
    missing = []
    for key, arena in installed_inventory(args.profile / "setup/content/jkx"):
        row = receipts.get(key)
        if not row or row.get("error") is not None:
            missing.append(key)
            continue
        groups[row["log"]].append((key, key.split("/")[0] + ("mp" if arena else "sp")))
    findings = 0
    for name, entries in sorted(groups.items()):
        if not re.fullmatch(r"jkxload_\d+\.log", name):
            raise ValueError(f"Unexpected receipt log {name}")
        path = logs / name
        samples = dict(startup(path)) if path.is_file() else {}
        for key, variant in entries:
            if key not in samples:
                missing.append(key)
                continue
            counts[variant] += 1
            for warning, occurrences in samples[key].items():
                print(f"{key}\t{name}\t{occurrences}\t{warning}")
                findings += 1
    # The load harness owns build signatures. This reader can also run while
    # that sweep is in flight, so never claim all receipts are current here.
    print(f"Recorded entries {dict(counts)}, {len(missing)} missing or failed, {findings} diagnostics")
    return int(bool(missing))


if __name__ == "__main__":
    raise SystemExit(main())
