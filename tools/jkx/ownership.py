"""Decision ownership is independent of retail similarity and parity scores."""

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
                   "actual": actual, "boundary": row.get("boundary"), "forecast": plan}
