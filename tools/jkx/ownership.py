# Copyright (C) 2026 JKX
"""Decision ownership is independent of retail similarity and parity scores."""

from collections import Counter, defaultdict

VARIANTS = ("jk2sp", "jk2mp", "jk3sp", "jk3mp")
OWNERS = ("Q4", "Q4+JKX", "JKX")
ACTUAL = (*OWNERS, "Missing", "Unresolved")
CONFIDENCE = ("Confirmed", "Expected", "Undecided")


def classify(row):
    """Return one observed label per outcome. Never consult the plan here."""
    active = {k for k, state in row["status"].items() if state in ("implemented", "partial")}
    owner = row.get("decisionOwner", {})
    assigned = owner if isinstance(owner, dict) else dict.fromkeys(active, owner)
    if "decisionOwner" in row and (not assigned or not row.get("owner") or
                                   not assigned.keys() <= active or
                                   any(label not in OWNERS for label in assigned.values())):
        raise ValueError("Decision ownership requires an implemented or partial source path")
    mixed = row.get("boundary")
    if "Q4+JKX" in assigned.values():
        if (not isinstance(mixed, dict) or set(mixed) != {"intent", "reason"} or
                mixed["intent"] not in ("intentional", "extract") or
                not isinstance(mixed["reason"], str) or not mixed["reason"].strip()):
            raise ValueError("Mixed ownership requires intent and a boundary reason")
    elif "boundary" in row:
        raise ValueError("Only mixed decisions have a boundary")
    return {key: assigned.get(key, "Missing" if state == "missing" else "Unresolved")
            for key, state in row["status"].items()}


def forecast(variant, row, actual):
    plan = row.get("ownershipPlan")
    if variant not in ("jk3sp", "jk3mp"):
        if "ownershipPlan" in row:
            raise ValueError("Plans are Academy-only")
        return None
    if "ownershipPlan" not in row:
        return {"owner": None, "confidence": "Undecided"}
    if (not isinstance(plan, dict) or set(plan) != {"owner", "confidence", "basis"} or
            plan["owner"] not in OWNERS or plan["confidence"] not in CONFIDENCE[:2] or
            not isinstance(plan["basis"], str) or not plan["basis"].strip() or not row.get("source")):
        raise ValueError("Expected or confirmed Academy plans need a retail basis")
    if plan["confidence"] == "Confirmed" and plan["owner"] not in actual.values():
        raise ValueError("Confirmed plans require matching observed ownership")
    return plan


def inventory(register):
    for parent in register["responsibilities"]:
        for variant, row in parent["variants"].items():
            if "excluded" in row:
                if {"decisionOwner", "boundary", "ownershipPlan"} & row.keys():
                    raise ValueError("Excluded variants cannot own decisions")
                continue
            try:
                actual = classify(row)
                plan = forecast(variant, row, actual)
            except ValueError as exc:
                raise ValueError(f"{parent['id']} {variant}: {exc}") from exc
            yield {"id": parent["id"], "area": parent["area"], "variant": variant,
                   "actual": actual, "boundary": row.get("boundary"), "forecast": plan,
                   "anchor": row.get("owner"), "source": row["source"], "reference": row["reference"]}


def summary(items):
    lines = ["## Decision ownership", "",
             "Count each registered outcome once, including partial work. Q4 owns inherited decisions, "
             "JKX owns mod decisions even when calling native services, and Q4+JKX means both supply rules. "
             "Retain and extract subdivide the mixed column. SDK share counts Q4 and mixed among attributed "
             "outcomes only. Missing and unresolved stay visible. Exclusions are omitted. "
             "These unweighted counts measure neither code volume nor parity.", "",
             "| Variant | Q4 | Q4+JKX | JKX | Missing | Unresolved | Retain | Extract | SDK share |",
             "|---|---:|---:|---:|---:|---:|---:|---:|---:|"]
    counts = defaultdict(Counter)
    mixed = defaultdict(Counter)
    plans = defaultdict(Counter)
    for item in items:
        variant = item["variant"]
        counts[variant].update(item["actual"].values())
        counts[variant, item["area"]].update(item["actual"].values())
        if item["boundary"]:
            mixed[variant][item["boundary"]["intent"]] += list(item["actual"].values()).count("Q4+JKX")
        if plan := item["forecast"]:
            plans[variant][plan["confidence"], plan["owner"]] += 1
    for v in VARIANTS:
        c = counts[v]
        total = sum(c[k] for k in OWNERS)
        share = f"{(c['Q4'] + c['Q4+JKX']) / total:.1%}" if total else "—"
        values = [c[k] for k in ACTUAL] + [mixed[v]["intentional"], mixed[v]["extract"], share]
        lines.append(f"| {v.upper()} | " + " | ".join(map(str, values)) + " |")
    lines.extend(["", "Generate the local reports for per-responsibility decisions. Cells give Q4 / Q4+JKX / JKX counts. "
                  "A dash means no attributed outcomes.", "",
                  "| Subsystem | JK2SP | JK2MP | JK3SP | JK3MP |", "|---|---|---|---|---|"])
    for area in sorted({item["area"] for item in items}):
        cells = [f"[{area.title()}](jkx-{area}-source-inventory.md)"]
        for v in VARIANTS:
            values = [counts[v, area][k] for k in OWNERS]
            cells.append(" / ".join(map(str, values)) if any(values) else "—")
        lines.append("| " + " | ".join(cells) + " |")
    lines.extend(["", "### Academy ownership planning", "",
                  "One plan per applicable responsibility. Confirmed requires a matching observed path. "
                  "Expected records a proposed owner supported by retail evidence. Undecided leaves the choice open. "
                  "Plans contribute zero coverage or verification credit.", "",
                  "| Variant | Confirmed Q4 | Confirmed mixed | Confirmed JKX | Expected Q4 | Expected mixed | Expected JKX | Undecided |",
                  "|---|---:|---:|---:|---:|---:|---:|---:|"])
    for v in ("jk3sp", "jk3mp"):
        values = [plans[v][level, label] for level in CONFIDENCE[:2] for label in OWNERS]
        values.append(plans[v]["Undecided", None])
        lines.append(f"| {v.upper()} | " + " | ".join(map(str, values)) + " |")
    return lines


def matrix(items, area):
    rows = defaultdict(dict)
    boundaries, plans = [], []
    for item in items:
        if item["area"] != area:
            continue
        key, v = item["id"], item["variant"]
        actual = item["actual"]
        rows[key][v] = (next(iter(actual.values())) if len(set(actual.values())) == 1 else
                        ", ".join(f"{k} {label}" for k, label in actual.items()))
        prefix = f"- `{key}` {v.upper()}"
        if boundary := item["boundary"]:
            boundaries.append(f"{prefix} · {boundary['intent']} — {boundary['reason']}")
        if (plan := item["forecast"]) and plan["owner"]:
            plans.append(f"{prefix} · {plan['confidence']} {plan['owner']} — {plan['basis']}")
    lines = ["## Decision ownership", "",
             "See [ownership rules and totals](jkx-sourcemap.md#decision-ownership). "
             "Follow each responsibility to its source and evidence. A dash indicates exclusion.", "",
             "| Responsibility | JK2SP | JK2MP | JK3SP | JK3MP |", "|---|---|---|---|---|"]
    for key, row in sorted(rows.items()):
        cells = [f"[{key}](jkx-sourcemap.md#{key.replace('.', '')})"] + [row.get(v, "—") for v in VARIANTS]
        lines.append("| " + " | ".join(cells) + " |")
    if boundaries:
        lines.extend(["", "### Mixed decisions", "", *boundaries])
    lines.extend(["", "### Academy ownership planning", "",
                  "Unlisted applicable plans remain undecided. Forecasts add no coverage.", "", *plans])
    if plans:
        lines.append("")
    return lines
