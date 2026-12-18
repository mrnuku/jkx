"""Implementation scope is a decision review, independent of retail correspondence and scoring."""
from collections import Counter, defaultdict

import sourcemap_blocks as blocks


def scope(variants):
    values = frozenset(variants)
    if not values:
        return "inactive"
    if values == frozenset(blocks.VARIANTS):
        return "common"
    if len(values) == 1:
        return next(iter(values))
    for label in ("sp", "mp", "jk2", "jk3"):
        if values == {v for v in blocks.VARIANTS if label in v}:
            return label
    return "other"


def inventory(register):
    """Group live identical ranges for discovery only. Keep each decision's own evidence."""
    locations = defaultdict(list)
    report = register["_blocks"]
    for parent, link in blocks.mappings(register):
        key = link["id"]
        for n, (target, result) in enumerate(zip(link["jkx"], report["results"][key], strict=True), 1):
            d = target["descriptor"]
            identity = (d["file"], d["usr"], d["line"], d["column"], d["endLine"],
                        d["endColumn"], d["kind"], d["fingerprint"])
            if result["status"] not in blocks.OK or d["provisional"]:
                identity = (key, n)
            review = target["sharing"]
            locations[identity].append(dict(subsystem=parent["area"], block=key, target=n,
                                            label=link["label"], symbol=target["symbol"],
                                            mapped=sorted(blocks.applicable(link)), review=review,
                                            scope="pending" if review == "pending" else scope(review["variants"]),
                                            resolution=result["status"]))
    for identity, entries in locations.items():
        valid = len(identity) > 2
        variants = sorted({v for entry in entries for v in entry["mapped"]}) if valid else []
        yield dict(file=identity[0] if valid else None, line=identity[2] if valid else None,
                   candidate=variants, decisions=entries)


def summary(rows, areas):
    counts = defaultdict(Counter)
    participation = defaultdict(Counter)
    candidates = Counter()
    remaining = Counter()
    reviewed = Counter()
    modes = {"sp": Counter(), "mp": Counter()}
    for row in rows:
        if row["candidate"]:
            category = scope(row["candidate"])
            candidates[category] += 1
            if any(d["scope"] == "pending" for d in row["decisions"]):
                remaining[category] += 1
            elif category == "common":
                scopes = {d["scope"] for d in row["decisions"]}
                reviewed["all" if scopes == {"common"} else "mixed" if "common" in scopes else "none"] += 1
            elif category in modes:
                # Both titles must execute the same decision. Wider reviews also qualify.
                required = set(row["candidate"])
                shared = [required.issubset(d["review"]["variants"]) for d in row["decisions"]]
                modes[category]["all" if all(shared) else "mixed" if any(shared) else "none"] += 1
        for decision in row["decisions"]:
            counts[decision["subsystem"]][decision["scope"]] += 1
            if decision["scope"] == "pending":
                continue
            variants = decision["review"]["variants"]
            for variant in variants:
                # Three-variant reviews can include a same-mode pair and a third participant.
                paired = any(v != variant and v[-2:] == variant[-2:] for v in variants)
                participation[variant]["paired" if paired else "other" if len(variants) > 1 else "single"] += 1
    columns = ["common", "sp", "mp", "jk2", "jk3", *blocks.VARIANTS, "other", "inactive", "pending"]
    lines = ["## Implementation sharing", "",
             "Each JKX target has an independent review of which variants execute its decision. "
             "A repeated range can serve different decisions. Counts describe mapped targets, not unique "
             "functions, implementation credit or runtime verification.", "",
             "Common covers all four variants. SP and MP cover both titles in one mode. "
             "JK2 and JK3 cover both modes of one title. Other covers the remaining combinations. "
             "Inactive means the mapped path cannot execute that decision in its indicated variants. "
             "It does not exclude the retail responsibility. Use `--inactive` instead of `--variants` only with evidence of the gate.", "",
             "| Subsystem | Common | SP | MP | JK2 | JK3 | JK2SP | JK2MP | JK3SP | JK3MP | Other | Inactive | Pending |",
             "|---|" + "---:|" * len(columns)]
    total = sum(counts.values(), Counter())
    for name in [*areas, "total"]:
        values = total if name == "total" else counts[name]
        lines.append(f"| {name.title()} | " + " | ".join(str(values[k]) for k in columns) + " |")
    lines.extend(["", "### Sharing by variant", "",
                  "Each active target counts once per participating variant. The same-mode column counts "
                  "decisions also executed by the other title in that mode, including four-way decisions. "
                  "Other sharing requires a different mode without that counterpart. Inactive and pending "
                  "reviews contribute to neither the rows nor their totals.", "",
                  "| Variant | Active targets | Same mode across titles | Other sharing | This variant only |",
                  "|---|---:|---:|---:|---:|"])
    for variant in blocks.VARIANTS:
        values = participation[variant]
        lines.append(f"| {variant.upper()} | {values.total():,} | {values['paired']:,} | "
                     f"{values['other']:,} | {values['single']:,} |")
    lines.extend(["", "### Candidate overlap", "",
                  "The local `.tmp/sourcemap/sharing.json` queue groups exact clangd ranges and lists each mapping, "
                  "target number and applicable variants. A common address alone cannot establish shared behavior. "
                  "Only resolved, non-provisional ranges enter the counts below.", "",
                  f"Of {sum(reviewed.values()):,} fully reviewed [four-variant ranges](jkx-implementation-sharing.md), "
                  f"{reviewed['all']:,} share every mapped decision, {reviewed['mixed']:,} mix common and narrower "
                  f"decisions, and {reviewed['none']:,} have no confirmed four-way decision.", ""])
    for mode, anchor, other in (("sp", "campaign-scripting", "multiplayer"),
                                ("mp", "multiplayer-simulation", "single-player")):
        totals = modes[mode]
        tail = (f" and no confirmed decision in {totals['none']:,}" if totals["none"] else "")
        lines.extend([f"Of {sum(totals.values()):,} fully reviewed [{mode.upper()} ranges]"
                      f"(jkx-implementation-sharing.md#{anchor}), both titles share every mapped decision "
                      f"in {totals['all']:,}{',' if tail else ' and'} some decisions in {totals['mixed']:,}{tail}. "
                      f"These figures include decisions also used in {other}.", ""])
    lines.extend(["| Mapped variants per distinct range | Ranges | With pending reviews |", "|---|---:|---:|"])
    for label in columns[:-2]:
        lines.append(f"| {label.upper() if label not in ('common', 'other') else label.title()} | {candidates[label]} | {remaining[label]} |")
    return lines + [""]


def review(register, report, identity, number, variants, notes, evidence, *, inactive=False):
    links = {link["id"]: link for _, link in blocks.mappings(register)}
    link = links.get(identity)
    if not link or not number or not 1 <= number <= len(link["jkx"]):
        raise ValueError("Select a block ID and a one-based --target from sharing.json")
    if report["affected"]:
        raise ValueError("Reconcile stale mappings before reviewing implementation sharing")
    target = link["jkx"][number - 1]
    result = report["results"][identity][number - 1]
    if result["status"] not in blocks.OK or target["descriptor"]["provisional"]:
        raise ValueError("Sharing requires a resolved target")
    if inactive and variants is not None:
        raise ValueError("An inactive path cannot have participating variants")
    prior = target["sharing"]
    target["sharing"] = dict(variants=variants, notes=notes, evidence=evidence)
    if inactive:
        target["sharing"].update(inactive=True, variants=[])
    try:
        blocks.validate_names(register)
    except ValueError:
        target["sharing"] = prior
        raise
    if prior != "pending" and prior != target["sharing"]:
        link.setdefault("history", []).append(dict(notes=notes, evidence=evidence, previousSharing=[
            dict(block=identity, target=number, symbol=target["symbol"], review=prior)]))
