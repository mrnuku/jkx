# Copyright (C) 2026 JKX
"""Directory policy for the JKX ownership campaign."""
from collections import Counter

from clangd_rslvr.sourcemap import ownership

import sourcemap_blocks as blocks

SCOPES = ("common", "sp", "mp", "jk2", "jk2sp", "jk2mp", "jk3", "jk3sp", "jk3mp")
ROOT = "src/game/jkx/"


def physical(path):
    return ownership.physical(path, ROOT, SCOPES)


def inventory(rows):
    return ownership.inventory(rows, ROOT, SCOPES)


def markdown(report):
    return ownership.markdown(report)


def summary(report, sharing_totals):
    """Reconcile by scope name, since the dashboard orders title scopes differently."""
    totals = Counter()
    for row in report["matrix"].values():
        totals.update(row)
    if totals != Counter(sharing_totals) or totals.total() != report["targets"]:
        raise ValueError("Placement matrix disagrees with sharing reviews")
    ranges = [item for file in report["files"] for item in file["ranges"] if item["line"] is not None]
    if (len(ranges) != report["resolvedRanges"] or
            sum(len(item["decisions"]) for item in ranges) + report["unresolved"] != totals.total()):
        raise ValueError("Placement range accounting disagrees with target count")
    repeated = sum(len(item["decisions"]) > 1 for item in ranges)
    counts = report["fileCounts"]
    external = sum(report["matrix"].get("external", {}).values())
    return ["### Physical ownership", "",
            f"{totals.total():,} mapped targets cover {len(ranges):,} resolved ranges "
            f"({repeated:,} repeated) and {report['unresolved']:,} unresolved targets. "
            f"{external:,} targets lie outside the JKX directory.", "",
            "| Mapped files | Aligned | Candidate | Mixed | Irregular | Incomplete | Inactive | External |",
            "|---:|---:|---:|---:|---:|---:|---:|---:|",
            f"| {len(report['files'])} | " + " | ".join(str(counts.get(name, 0)) for name in
                ("aligned", "candidate", "mixed", "irregular", "incomplete", "inactive", "external")) + " |",
            "", "A candidate needs caller and include review before relocation. "
            "[Placement audit](jkx-sourcemap-qualification.md#compare-physical-and-observed-ownership).", ""]


def snapshot():
    ownership.snapshot(blocks.OUT, ROOT, SCOPES)


def write(rows):
    ownership.write(rows, blocks.OUT, ROOT, SCOPES)
