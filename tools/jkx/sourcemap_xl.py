# Copyright (C) 2026 JKX
"""Plan XL from the register's reviewed decisions. No resolution, edits or inferred credit."""
from collections import Counter, defaultdict
from graphlib import TopologicalSorter
from hashlib import sha256
import json
from pathlib import Path

import sourcemap_batches as batches
import sourcemap_ownership as placement
import sourcemap_store as store

POLICY = Path(__file__).with_suffix(".txt")
START = "<!-- JKX XL begin -->"
END = "<!-- JKX XL end -->"
VARIANTS = batches.VARIANTS


def policy(text, known):
    groups, assigned = {}, {}
    for line in text.splitlines():
        if not line.strip() or line.startswith("#"):
            continue
        key, label, deps, *fields = line.split(" | ")
        if not key or key in groups or not fields or not label:
            raise ValueError(f"Invalid XL group {line}")
        groups[key] = dict(key=key, label=label, after=[] if deps == "-" else deps.split(),
                           work=[], held=[], files=[], related={})
        for field in fields:
            area, names = field.split(":")
            for suffix in names.split():
                name = f"{area}.{suffix}"
                if name not in known or name in assigned:
                    raise ValueError(f"Unknown or duplicate assignment {name}")
                assigned[name] = key
    graph = {k: g["after"] for k, g in groups.items()}
    for key, deps in graph.items():
        if set(deps) - graph.keys():
            raise ValueError(f"Unknown prerequisite for {key}")
    # Reject dormant cycles too, even if a variant is currently complete.
    TopologicalSorter(graph).prepare()
    return groups, assigned


def order(groups):
    # A blocked sibling is a review signal, never a veto on independent work.
    active = {k: {i["variant"] for i in g["work"]} for k, g in groups.items()}
    graph = {}
    for k, variants in active.items():
        if variants:
            graph[k] = {d for d in groups[k]["after"] if variants & active[d]}
    closure = {}
    for k in TopologicalSorter(graph).static_order():
        closure[k] = graph[k].union(*(closure[d] for d in graph[k]))
    for k in graph:
        g = groups[k]
        g["requires"] = {d: sorted(active[d] & active[k]) for d in sorted(graph[k])}
        g["downstream"] = sorted(n for n, deps in closure.items() if k in deps)
        g["exposure"] = sum(len(groups[d]["held"]) for d in closure[k] | {k})
    pending = set(graph)
    result = []
    while pending:
        ready = (k for k in pending if not graph[k] & pending)
        def priority(k):
            g = groups[k]
            return (g["exposure"], -len(g["downstream"]), -len(active[k]), -len(g["work"]), k)
        key = min(ready, key=priority)
        pending.remove(key)
        result.append(key)
    return result


def review_files(rows, groups, assigned):
    """Use stored scope and path only. This is placement planning, never binding verification."""
    by_file = defaultdict(list)
    for row in rows:
        for link in row.get("blockMap", []):
            for number, target in enumerate(link["jkx"], 1):
                review = target["sharing"]
                if review == "pending":
                    raise ValueError(f"Reconcile pending sharing at {link['id']} target {number}")
                variants = sorted(review["variants"])
                path = target["descriptor"]["file"]
                if not path or set(variants) - set(VARIANTS):
                    raise ValueError(f"Invalid placement for {link['id']}")
                if placement.physical(path) != "external" and variants:
                    by_file[path].append(dict(id=row["id"], block=link["id"], target=number, variants=variants))
    files = {}
    residual = defaultdict(list)
    counts = Counter()
    scopes = {k: frozenset(v for v in VARIANTS if k == "common" or k in v) for k in placement.SCOPES}
    for path, refs in sorted(by_file.items()):
        owner = placement.physical(path)
        sets = {frozenset(r["variants"]) for r in refs}
        conflicts = [r for r in refs if not set(r["variants"]) <= scopes[owner]]
        # Route each decision independently. A shared file can contain narrower
        # title guards, and three participants still need a common host.
        for ref in conflicts:
            ref["owner"] = ref["id"].partition(".")[0]
            ref["scope"] = min((name for name, members in scopes.items()
                                if set(ref["variants"]) <= members), key=lambda name: len(scopes[name]))
        if len(sets) > 1:
            status = "mixed"
        elif scopes[owner] in sets:
            status = "aligned"
        elif sets.intersection(scopes.values()):
            status = "candidate"
        else:
            status = "irregular"
        counts[status] += 1
        counts["targets"] += len(refs)
        counts["conflicts"] += len(conflicts)
        if status == "aligned":
            continue
        ids = sorted({r["id"] for r in refs})
        files[path] = dict(physical=owner, status=status, conflicts=conflicts, ids=ids)
        # Review each file once with the earliest relevant batch. Keep all consumers visible.
        keys = {assigned[i] for i in ids if i in assigned}
        matches = [k for k in groups if k in keys and groups[k]["work"]]
        if matches:
            groups[matches[0]]["files"].append(path)
            for k in matches[1:]:
                groups[k].setdefault("alsoTouches", {})[path] = matches[0]
        else:
            areas = Counter(r["id"].partition(".")[0] for r in conflicts or refs)
            residual[min(areas, key=lambda a: (-areas[a], a))].append(path)
    return files, residual, dict(counts)


def reviews(files, residual):
    """Keep mixed dispatchers visible without treating every mixed file as a defect."""
    queues = []
    for area, paths in residual.items():
        def rank(path):
            entry = files[path]
            return (-len(entry["conflicts"]), entry["status"] != "candidate", path)
        paths = sorted(paths, key=rank)
        priority = [p for p in paths if files[p]["conflicts"] or files[p]["status"] == "candidate"]
        controls = [p for p in paths if p not in priority]
        queues.append(dict(area=area, conflicts=sum(len(files[p]["conflicts"]) for p in paths),
                           review=priority, controls=controls))
    return sorted(queues, key=lambda q: (-q["conflicts"], -len(q["review"]), q["area"]))


def discover(register, rules):
    # Schema 6 serves the schema 5 responsibility projection at a single revision.
    rows = register["responsibilities"]
    indexed = {r["id"]: batches.project(r) for r in rows}
    if len(indexed) != len(rows):
        raise ValueError("Duplicate responsibility")
    groups, assigned = policy(rules, indexed)
    inactive, unassigned = [], []
    for row in sorted(rows, key=lambda r: r["id"]):
        name = row["id"]
        for v in VARIANTS:
            for outcome, state in sorted(row["variants"][v].get("status", {}).items()):
                if state == "inactive":
                    inactive.append(dict(id=name, variant=v, outcome=outcome))
        entry = indexed[name]
        for field in ("work", "held"):
            for item in entry[field]:
                task = dict(id=name, **item)
                if name in assigned:
                    groups[assigned[name]][field].append(task)
                else:
                    unassigned.append(task)
    sequence = order(groups)
    live = {k: groups[k] for k in sequence}
    files, residual, counts = review_files(rows, live, assigned)
    # Caller overlap is useful for handoffs. It does not impose an execution order.
    users = defaultdict(set)
    for k, g in live.items():
        for item in g["work"]:
            for usr in indexed[item["id"]]["features"].get("functions", ()):
                users[usr].add(k)
    for k, g in live.items():
        calls = {u for item in g["work"] for u in indexed[item["id"]]["features"].get("calls", ())}
        for usr in sorted(calls):
            for other in sorted(users[usr] - {k}):
                g["related"].setdefault(other, []).append(usr)
    return dict(batches=list(live.values()), blockedOnly=[g for g in groups.values() if g["held"] and not g["work"]],
                inactive=inactive, unassigned=unassigned, files=files, residual=reviews(files, residual), counts=counts)


def render(plan):
    queue = plan["batches"]
    work = [i for g in queue for i in g["work"]]
    held = [i for g in queue + plan["blockedOnly"] for i in g["held"]]
    counts = plan["counts"]
    # Detect substitutions even when totals stay constant. Evidence prose is not scheduling input.
    inputs = [(g["key"], g["after"], g["files"],
               [(i["id"], i["variant"], i["outcome"], i["status"]) for i in g["work"] + g["held"]])
              for g in queue + plan["blockedOnly"]]
    digest = sha256(json.dumps([inputs, plan["files"], plan["inactive"]], sort_keys=True).encode()).hexdigest()
    lines = [START, f"<!-- XL schedule {digest} -->", "",
             f"XL0 found {len(work)} actionable outcomes in {len(queue)} batches, {len(held)} blocked and "
             f"{len(plan['inactive'])} inactive. The placement review covers {counts.get('targets', 0):,} active "
             f"JKX targets, including {counts.get('conflicts', 0)} scope conflicts. File reviews include "
             f"{counts.get('candidate', 0)} candidates, {counts.get('mixed', 0)} mixed and "
             f"{counts.get('irregular', 0)} irregular files.", "",
             "| Order | Batch | Shared check | After | JK2SP | JK2MP | JK3SP | JK3MP | Held | Files | Conflicts |",
             "|---|---|---|---|---:|---:|---:|---:|---:|---:|---:|"]
    def reviews(paths):
        return sum(len(plan["files"][p]["conflicts"]) for p in paths)
    for n, g in enumerate(queue, 1):
        nums = Counter(i["variant"] for i in g["work"])
        after = ", ".join(sorted(g["requires"])) or "—"
        cells = [f"XL{n}", g["key"], g["label"], after, *(str(nums[v]) for v in VARIANTS),
                 str(len(g["held"])), str(len(g["files"])), str(reviews(g["files"]))]
        lines.append("| " + " | ".join(cells) + " |")
    lines.extend(["", "Held-only groups " + (", ".join(f"{g['key']} ({len(g['held'])})"
                                                       for g in plan["blockedOnly"]) or "none") + ".",
                  "", "Residual file reviews have no active implementation batch. Start with the most conflicts "
                  "and check shared consumers before any move. Review includes candidates and files with "
                  "conflicts. Controls are other mixed or irregular files.", "",
                  "| Primary area | Review | Controls | Conflicts |", "|---|---:|---:|---:|"])
    for r in plan["residual"]:
        lines.append(f"| {r['area']} | {len(r['review'])} | {len(r['controls'])} | {r['conflicts']} |")
    return "\n".join(lines + ["", END])


def run(action, path, roadmap):
    if not store.workspace(path):
        raise ValueError("XL requires the schema 6 workspace")
    import sourcemap_blockers as blockers
    register = store.load(path, project=store.live_row)
    dependencies = blockers.publish(blockers.scan(register["responsibilities"]))
    print(blockers.summary(dependencies))
    if action == "check":
        blockers.require_current(dependencies)
    plan = discover(register, POLICY.read_text(encoding="utf8"))
    report = render(plan)
    batches.blocks.write_local("xl.json", plan)
    (batches.blocks.OUT / "xl.md").write_text(report + "\n", encoding="utf8")
    print(report.splitlines()[3])
    if plan["unassigned"]:
        raise ValueError(f"Assign new work in {POLICY.name}: {sorted({i['id'] for i in plan['unassigned']})}")
    if action == "discover":
        return
    text = roadmap.read_text(encoding="utf8")
    if text.count(START) != 1 or text.count(END) != 1 or text.index(START) >= text.index(END):
        raise ValueError("Expected one marked XL section")
    updated = text[:text.index(START)] + report + text[text.index(END) + len(END):]
    if action == "write":
        roadmap.write_text(updated, encoding="utf8", newline="\n")
    elif updated != text:
        raise ValueError("Stale XL plan. Run sourcemap.py --write-xl.")
