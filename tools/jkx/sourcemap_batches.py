# Copyright (C) 2026 JKX
"""Plan completion work from stored reviews. Never update status or infer equivalence."""
from collections import Counter, defaultdict
from itertools import combinations
from pathlib import Path

import sourcemap_blocks as blocks
import sourcemap_store as store

POLICY = Path(__file__).with_suffix(".txt")
START = "<!-- JKX completion batches begin -->"
END = "<!-- JKX completion batches end -->"
ACTIVE = {"partial", "missing", "open"}
VARIANTS = blocks.VARIANTS


def project(row):
    # Drop historical caller paths before loading the next partition.
    blocks.validate_names({"schema": 5, "responsibilities": [row]})
    key = row["id"]
    work, held, features = [], [], defaultdict(set)
    if set(row["variants"]) != set(VARIANTS):
        raise ValueError(f"Missing variant in {key}")
    for variant in VARIANTS:
        record = row["variants"][variant]
        if "excluded" in record:
            continue
        states = record["status"]
        if not states or states.keys() != row["outcomes"].keys():
            raise ValueError(f"Invalid outcome scope in {key}")
        for outcome, state in sorted(states.items()):
            if state in ("implemented", "inactive"):
                continue
            if state not in ACTIVE | {"blocked"}:
                raise ValueError(f"Unknown status in {key}")
            item = dict(variant=variant, outcome=outcome, status=state, reference=record.get("reference"),
                        owner=record.get("owner"), notes=record.get("notes"))
            (held if state == "blocked" else work).append(item)
        if set(states.values()) & ACTIVE:
            features["variants"].add(variant)
            for name in record.get("source", []):
                features["retail"].add(variant + ":" + name)
            if record.get("owner"):
                features["owners"].add(record["owner"])
    for link in row.get("blockMap", []):
        scope = blocks.applicable(link) & features["variants"]
        for target in link["jkx"]:
            review = target["sharing"]
            if review == "pending" or not scope.intersection(review["variants"]):
                continue
            desc = target["descriptor"]
            features["files"].add(desc["file"])
            features["sharing"].add("+".join(sorted(review["variants"])))
            if desc["usr"]:
                features["functions"].add(desc["usr"])
                features["ranges"].add((desc["usr"], desc["line"], desc["endLine"]))
            for dep in desc["dependencies"]:
                if dep.get("usr"):
                    features["calls"].add(dep["usr"])
    return dict(id=key, work=work, held=held, features=features)


def policy(text, known):
    titles, scenarios, seen = [], [], set()
    for line in text.splitlines():
        if not line or line.startswith("#"):
            continue
        if line.startswith("X") and "|" not in line:
            number, title = line.split(" ", 1)
            if number != f"X{len(titles)}":
                raise ValueError(f"Out of order campaign {number}")
            titles.append(title)
            continue
        label, *areas = line.split(" | ")
        ids = []
        for field in areas:
            area, names = field.split(":")
            for name in names.split():
                key = area + "." + name
                if key not in known or key in seen:
                    raise ValueError(f"Unknown or duplicate assignment {key}")
                seen.add(key)
                ids.append(key)
        if not titles or not ids:
            raise ValueError(f"Invalid scenario {line}")
        scenarios.append((number, label, ids))
    if len(titles) != 13:
        raise ValueError("Expected X0 through X12")
    return titles, scenarios


def relation(a, b):
    # Rank concrete overlap above broad scope or shared source files.
    reasons = {}
    score = 0
    for field, weight in (("ranges", 32), ("functions", 16), ("retail", 12), ("owners", 6),
                          ("dependencies", 9), ("files", 4), ("sharing", 2), ("variants", 1)):
        overlap = a.get(field, set()) & b.get(field, set())
        if overlap:
            reasons[field] = sorted(overlap)
            score += weight
    for direction, caller, callee in (("calls", a, b), ("calledBy", b, a)):
        direct = caller.get("calls", set()) & callee.get("functions", set())
        if direct:
            reasons[direction] = sorted(direct)
            score += 14
    return score, reasons


def cluster(ids, rows):
    """Keep authored scenario boundaries, then grow related groups from the first prerequisite."""
    pending = list(ids)
    while pending:
        remaining = sum(len(rows[k]["work"]) for k in pending)
        limit = 15
        if len(pending) >= 12 and (len(pending) > 15 or remaining > 40):
            limit = min(limit, len(pending) - 6)
        group = [pending.pop(0)]
        count = len(rows[group[0]]["work"])
        edges = []
        while pending and len(group) < limit:
            # Stable policy order breaks equal scores. Keep the actual supporting edge.
            candidates = ((member, key, relation(rows[member]["features"], rows[key]["features"]))
                          for key in pending for member in group)
            parent, key, (score, reasons) = max(candidates, key=lambda edge: edge[2][0])
            size = len(rows[key]["work"])
            if len(group) >= 6 and count + size > 40 and len(pending) >= 6:
                break
            edges.append(dict(left=parent, right=key, score=score, evidence=reasons))
            group.append(key)
            pending.remove(key)
            count += size
        yield group, edges


def discover(register, rules):
    if register["schema"] != 5:
        raise ValueError("Expected schema 5")
    rows = {r["id"]: dict(r, features=dict(r["features"])) for r in register["responsibilities"]}
    if len(rows) != len(register["responsibilities"]):
        raise ValueError("Duplicate responsibility")
    titles, scenarios = policy(rules, rows)
    scope = {k for k, row in rows.items() if row["work"] or row["held"]}
    unassigned = sorted(scope.difference(k for _, _, ids in scenarios for k in ids))
    # Specific state, animation or asset references help. Ubiquitous SDK accesses do not.
    frequency = Counter(usr for k in scope for usr in rows[k]["features"].get("calls", ()))
    for k in scope:
        features = rows[k]["features"]
        features["dependencies"] = {usr for usr in features.get("calls", ()) if 2 <= frequency[usr] <= 12}
    if unassigned:
        scenarios.append(("X12", "Unclassified, review before scheduling", unassigned))
    batches, blocked, owners = [], [], {}
    for campaign, label, ids in scenarios:
        active = [k for k in ids if rows[k]["work"]]
        for k in ids:
            blocked.extend(dict(id=k, campaign=campaign, **item) for item in rows[k]["held"])
        for group, edges in cluster(active, rows):
            number = 1 + sum(b["campaign"] == campaign for b in batches)
            name = f"{campaign}.{number}"
            work = {k: rows[k]["work"] for k in group}
            counts = Counter(item["variant"] for items in work.values() for item in items)
            batches.append(dict(batch=name, campaign=campaign, scenario=label, work=work, links=edges,
                                counts={v: counts[v] for v in VARIANTS}))
            owners.update(dict.fromkeys(group, name))
    # Look beyond the authored scenarios, including newly discovered X12 work.
    # Report all direct references and the strongest neighbors independently.
    calls = []
    neighbors = defaultdict(list)
    for left, right in combinations(sorted(owners), 2):
        if owners[left] == owners[right]:
            continue
        score, evidence = relation(rows[left]["features"], rows[right]["features"])
        if not evidence.keys() - {"variants", "sharing", "files"}:
            continue
        for field, caller, callee in (("calls", left, right), ("calledBy", right, left)):
            calls.extend(dict(caller=caller, callee=callee, usr=usr) for usr in evidence.get(field, []))
        for key, other in ((left, right), (right, left)):
            neighbors[key].append((-score, other))
    related = {}
    for key, candidates in neighbors.items():
        related[key] = [dict(id=other, batch=owners[other], score=-negative,
                             evidence=relation(rows[key]["features"], rows[other]["features"])[1])
                        for negative, other in sorted(candidates)[:3]]
    return dict(campaigns=titles, batches=batches, blocked=blocked, unclassified=unassigned, calls=calls, related=related,
                responsibilities=len(scope), actionable=len(owners))


def render(plan):
    batches = plan["batches"]
    held = plan["blocked"]
    count = sum(sum(b["counts"].values()) for b in batches)
    lines = [START, "", f"{plan['actionable']} responsibilities have {count} partial, missing or open variant outcomes "
             f"in {len(batches)} batches. Another {len(held)} outcomes are dependency-blocked. "
             "A responsibility can have both kinds of outcome. Counts are unweighted.", "",
             "| Campaign | Batches | Responsibilities | JK2SP | JK2MP | JK3SP | JK3MP | Blocked |",
             "|---|---:|---:|---:|---:|---:|---:|---:|"]
    for i, title in enumerate(plan["campaigns"]):
        key = f"X{i}"
        group = [b for b in batches if b["campaign"] == key]
        values = [len(group), sum(len(b["work"]) for b in group)]
        values.extend(sum(b["counts"][v] for b in group) for v in VARIANTS)
        values.append(sum(item["campaign"] == key for item in held))
        lines.append(f"| {key} {title} | " + " | ".join(map(str, values)) + " |")
    lines += ["", "| Batch | Qualification scenario | Outcomes | Responsibility IDs grouped by subsystem |",
              "|---|---|---:|---|"]
    for batch in batches:
        areas = defaultdict(list)
        for key in batch["work"]:
            area, name = key.split(".", 1)
            areas[area].append(name)
        labels = " · ".join(f"**{area}** " + ", ".join(names) for area, names in areas.items())
        lines.append(f"| {batch['batch']} | {batch['scenario']} | {sum(batch['counts'].values())} | {labels} |")
    if held:
        lines += ["", "**Blocked outcomes**", ""]
        for item in held:
            lines.append(f"- {item['campaign']} {item['variant']} `{item['id']}` / `{item['outcome']}`")
    return "\n".join(lines + ["", END])


def run(action, path, roadmap):
    register = store.load(path, project=project)
    plan = discover(register, POLICY.read_text(encoding="utf8"))
    report = render(plan)
    blocks.write_local("batches.json", plan)
    (blocks.OUT / "batches.md").write_text(report + "\n", encoding="utf8")
    print(report.splitlines()[2])
    if action == "discover":
        return
    if plan["unclassified"]:
        raise ValueError(f"Classify new outcomes in {POLICY.name}: {plan['unclassified']}")
    text = roadmap.read_text(encoding="utf8")
    if "<!-- JKX XL begin -->" in text:
        raise ValueError("The X intake is historical. Use --write-xl or --check-xl.")
    if text.count(START) != 1 or text.count(END) != 1 or text.index(START) >= text.index(END):
        raise ValueError("Expected one marked completion plan")
    updated = text[:text.index(START)] + report + text[text.index(END) + len(END):]
    if action == "write":
        roadmap.write_text(updated, encoding="utf8", newline="\n")
    elif updated != text:
        raise ValueError("Stale completion plan. Run sourcemap.py --write-batches.")
