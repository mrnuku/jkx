# Copyright (C) 2026 JKX
"""Validate and project campaign decisions. Finding closure does not change outcome scores."""
from collections import Counter, defaultdict
import re

import sourcemap_blockers as blockers
from sourcemap_blocks import applicable

ACTIVE = {"partial", "missing", "open"}
FIELDS = ("owner", "source", "gap", "dependency", "test", "live", "milestone")


def preserve(before, after):
    """Keep earlier decisions addressable even when an outcome changes status."""
    for variant, record in before["variants"].items():
        for outcome, old in record.get("findings", {}).items():
            saved = after["variants"][variant].get("findings", {}).get(outcome, [])
            if not {f["slug"] for f in old} <= {f["slug"] for f in saved}:
                raise ValueError(f"Cannot remove a finding from {before['id']}/{variant}/{outcome}")


def collect(rows):
    entries = {}
    counts = Counter()
    prerequisites = defaultdict(list)
    for row in rows:
        links = {b["id"]: b for b in row.get("blockMap", [])}
        for variant, record in row["variants"].items():
            status = record.get("status", {})
            findings = record.get("findings", {})
            prefix = f"{row['id']}/{variant}"
            if not isinstance(findings, dict) or findings.keys() - status.keys():
                raise ValueError(f"Unknown finding outcome under {prefix}")
            for outcome, state in status.items():
                key = f"{prefix}/{outcome}"
                pending = 0
                for item in findings.get(outcome, []):
                    slug = item.get("slug", "")
                    identity = f"{key}/{slug}"
                    if not re.fullmatch("[a-z0-9]+(-[a-z0-9]+)*", slug) or identity in entries:
                        raise ValueError(f"Invalid or duplicate finding {identity}")
                    if any(not isinstance(item.get(f), str) or not item[f].strip() for f in FIELDS):
                        raise ValueError(f"Incomplete decision evidence {identity}")
                    if not re.fullmatch(r"XC[2-9]|RU(?:[0-9]|1[01])", item["milestone"]):
                        raise ValueError(f"Invalid implementation milestone {identity}")
                    if item["source"] not in record["source"]:
                        raise ValueError(f"Unregistered source {identity}")
                    target = item["target"]
                    if target is None:
                        if state != "missing" or not item.get("entryPoint"):
                            raise ValueError(f"Missing target or entry point {identity}")
                    else:
                        link = links.get(target)
                        if (not link or variant not in applicable(link) or
                                item["source"] not in {s["symbol"] for s in link[variant[:3]]}):
                            raise ValueError(f"Unrelated source or variant binding {identity}: {target}")
                    if "resolution" in item:
                        resolution = item["resolution"]
                        if not all(isinstance(resolution.get(k), str) and resolution[k].strip()
                                   for k in ("revision", "evidence", "result")):
                            raise ValueError(f"Missing closure evidence {identity}")
                    else:
                        pending += 1
                        counts[item["milestone"]] += 1
                        if "prerequisite" in item:
                            prerequisites[item["prerequisite"]].append(identity)
                    entries[identity] = dict(item, status=state)
                if (state in ACTIVE) != bool(pending):
                    raise ValueError(f"Outcome and outstanding decisions disagree for {key}")
    return dict(open=sum(counts.values()), milestones=dict(sorted(counts.items())),
                prerequisites={key: sorted(ids) for key, ids in prerequisites.items()}, findings=entries)


def publish(rows):
    return blockers.publish(collect(rows), blockers.QUEUE.with_name("findings.json"))


def summary(result):
    active = {k.rsplit("/", 1)[0] for k, item in result["findings"].items() if "resolution" not in item}
    count = result["open"]
    scope = ", ".join(sorted(result["milestones"])) or "Register"
    return (f"{scope} — **{count} open decision{'s' if count != 1 else ''}** "
            f"across {len(active)} outcome{'s' if len(active) != 1 else ''}. "
            "Run `--check-findings` to refresh `.tmp/sourcemap/findings.json`. "
            "[Closure rules](jkx-sourcemap-qualification.md#xc1-decision-register).")
