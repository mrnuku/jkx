# Copyright (C) 2026 JKX
"""Resolve historical JKX evidence in the parent repository after register extraction."""
import argparse
from functools import cache
from pathlib import Path
import re
import subprocess

import sourcemap_store as store


@cache
def aliases(path):
    """Only JKX commits changed by the extraction appear in this one-step map."""
    result = {}
    if not path.exists():  # Pre-extraction and standalone registers.
        return result
    for number, line in enumerate(path.read_text(encoding="ascii").splitlines(), 1):
        pair = re.fullmatch(r"([0-9a-f]{40})\t([0-9a-f]{40})", line)
        if not pair:
            raise ValueError(f"{path}:{number}: expected two full Git IDs separated by a tab")
        old, new = pair.groups()
        if old in result or old == new:
            raise ValueError(f"{path}:{number}: duplicate or unchanged legacy commit {old}")
        result[old] = new
    if len(set(result.values())) != len(result):
        raise ValueError(f"{path}: duplicate destination commit")
    if result.keys() & set(result.values()):
        raise ValueError(f"{path}: expected a direct mapping to current commits")
    return result


def resolve(revision):
    """Expand either side of a known mapping. Preserve unrelated revisions verbatim."""
    return _resolve(revision, store.ROOT / "legacy-commits.tsv")


@cache
def _resolve(revision, path):
    if not re.fullmatch("[0-9a-f]{7,40}", revision):
        raise ValueError(f"Invalid JKX revision {revision}")
    matches = {new for old, new in aliases(path).items()
               if old.startswith(revision) or new.startswith(revision)}
    if len(matches) > 1:
        raise ValueError(f"Ambiguous JKX revision {revision}")
    return next(iter(matches), revision)


def check():
    """Use a full parent checkout for this audit. Normal scoring also works offline."""
    register = store.load(project=store.live_row)
    revisions = {register["baseline"]}
    revisions.update(item["commit"] for review in register.get("reverseDiscovery", [])
                     for item in review.get("targets", [review]))
    revisions.update(row["revision"] for parent in register["responsibilities"]
                     for row in parent["variants"].values() if row.get("gameplay"))
    history = set(subprocess.check_output(["git", "rev-list", "HEAD"], text=True,
                                          cwd=Path(__file__).resolve().parents[2]).splitlines())
    missing = set(aliases(store.ROOT / "legacy-commits.tsv").values()) - history
    for revision in revisions:
        current = resolve(revision)
        if current not in history and sum(h.startswith(current) for h in history) != 1:
            missing.add(revision)
    if missing:
        raise ValueError("Missing or ambiguous JKX commits in HEAD history: " + ", ".join(sorted(missing)))
    print(f"Verified {len(revisions)} distinct JKX evidence revisions")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="Verify evidence and mapped commits in HEAD history")
    parser.add_argument("revisions", nargs="*")
    args = parser.parse_args()
    if not (args.check or args.revisions):
        parser.error("Provide a JKX revision or --check")
    for revision in args.revisions:
        print(resolve(revision))
    if args.check:
        check()
