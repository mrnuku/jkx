# Copyright (C) 2026 JKX
"""CL intake from registered ranges. Does not resolve fingerprints or assign credit."""
import argparse
from collections import Counter, defaultdict
import json
from pathlib import Path
import subprocess

from ownership_includes import JKX, PARTICIPANTS, ROOT, scope
from sourcemap_blocks import mappings
from sourcemap_sharing import scope as observed
import sourcemap_store as store


def placement(folder, variants):
    if not variants:
        return "inactive"
    allowed = PARTICIPANTS[folder]
    if variants == allowed:
        return "exact"
    return "broad" if variants < allowed else "crossing"


def intake(register, paths):
    groups = defaultdict(list)
    counts = Counter()
    for parent, link in mappings(register):
        for number, item in enumerate(link["jkx"], 1):
            descriptor = item["descriptor"]
            file = descriptor["file"]
            counts["targets"] += 1
            if not file.startswith(JKX):
                counts["external"] += 1
                continue
            if descriptor["provisional"] or item["sharing"] == "pending":
                raise ValueError(f"Review binding {link['id']} target {number} before measuring placement")
            variants = set(item["sharing"]["variants"])
            if not variants <= PARTICIPANTS["common"]:
                raise ValueError(f"Unexpected variant in {link['id']}")
            match = placement(scope(file), variants)
            if match == "crossing":
                counts["crossingTargets"] += 1
            # Reviews can record the same named definition before and after a line shift.
            # Keep original coordinates for targeted checks of identical nested statements.
            location = tuple(descriptor[k] for k in ("line", "column", "endLine", "endColumn"))
            identity = tuple(descriptor[k] for k in ("file", "usr", "kind", "fingerprint"))
            if not descriptor["usr"]:
                identity += location
            groups[identity].append(dict(block=link["id"], target=number, symbol=item["symbol"],
                                         recordedLocation=location, subsystem=parent["area"],
                                         variants=sorted(variants), placement=match))

    ranges = []
    mapped = set()
    crossing = set()
    for (file, usr, kind, digest, *_), decisions in sorted(groups.items()):
        mapped.add(file)
        variants = {v for d in decisions for v in d["variants"]}
        match = placement(scope(file), variants)
        counts[match] += 1
        if match == "crossing":
            crossing.add(file)
        ambiguous = (kind not in ("Function", "CXXMethod", "CXXConstructor") and
                     len({d["recordedLocation"] for d in decisions}) > 1)
        ranges.append(dict(file=file, usr=usr, kind=kind, fingerprint=digest, checkLocation=ambiguous,
                           physical=scope(file), observed=observed(variants), placement=match, decisions=decisions))
    counts.update(files=len(paths), mapped=len(paths & mapped), unmapped=len(paths - mapped),
                  crossingFiles=len(crossing), ranges=len(ranges))
    return dict(counts=dict(counts), missing=sorted(mapped - paths), unmapped=sorted(paths - mapped), ranges=ranges)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check-intake", action="store_true", help="Compare with the CL0 counts only")
    args = parser.parse_args()
    paths = set(subprocess.check_output(["git", "ls-files", "--", JKX], cwd=ROOT, text=True).splitlines())
    report = intake(store.load(project=store.live_row), paths)
    report["revision"] = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()
    report["pin"] = subprocess.check_output(["git", "rev-parse", "HEAD:tools/jkx/sourcemap-db"],
                                           cwd=ROOT, text=True).strip()
    out = ROOT / ".tmp/sourcemap/cleanup.json"
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(report["counts"])
    if report["missing"]:
        raise SystemExit(f"Mapped paths absent from Git: {report['missing']}")
    if args.check_intake and report["counts"] != dict(files=1504, mapped=1149, unmapped=355, targets=13878,
                                                     external=3807, crossingTargets=509, ranges=5812,
                                                     exact=3439, broad=2140, crossing=233, crossingFiles=47):
        raise SystemExit("Placement differs from CL0. Review the delta before continuing.")


if __name__ == "__main__":
    main()
