# Copyright (C) 2026 JKX
"""Start with dedicated JKX functions. Keep discovery independent of gameplay scoring."""
from collections import Counter, defaultdict
from concurrent.futures import ThreadPoolExecutor
from hashlib import sha256
import re
import subprocess

import sourcemap_commits as commits

PREFIX = "src/game/jkx/"
KINDS = ("decision", "support", "mixed", "unresolved")


def original_reviews(sm, register):
    """Share one account of a decision without losing per-definition provenance."""
    for record in register.get("reverseDiscovery", []):
        if "targets" not in record:
            yield dict(record, kind="decision", proposal=record.get("proposal", False))
            continue
        sm.require(set(record) == {"responsibility", "variants", "kind", "caller", "decision", "targets"}
                   and record["kind"] in KINDS and isinstance(record["targets"], list) and record["targets"],
                   "Invalid reverse discovery group")
        common = {k: v for k, v in record.items() if k != "targets"}
        for target in record["targets"]:
            sm.require(set(target) == {"target", "commit", "digest"}, "Invalid reverse discovery anchor")
            yield dict(common, **target)


def reviews(sm, register):
    """Resolve reviewed proposals without rewriting the original caller or provenance."""
    history = register.get("reverseConsolidation", {})
    sm.require(isinstance(history, dict), "Invalid reverse consolidation")
    parents = {p["id"] for p in register["responsibilities"]}
    records = list(original_reviews(sm, register))
    anchors = defaultdict(set)
    for record in records:
        if record["kind"] == "decision":
            anchors[record["responsibility"]].add(record["target"])
    for key, entry in history.items():
        label = f"Invalid reverse consolidation {key}"
        sm.require(isinstance(entry, dict) and set(entry) == {"target", "reference", "definitions"}
                   and (entry["target"] in parents or entry["target"] == "extension")
                   and (key not in parents or key == entry["target"])
                   and key in anchors and entry["definitions"] == sorted(anchors[key])
                   and isinstance(entry["reference"], str) and "#" in entry["reference"], label)
        sm.reference(entry["reference"])
    for record in records:
        key = record["responsibility"]
        if key in history:
            entry = history[key]
            record.update(original=key, reference=entry["reference"], proposal=False)
            if entry["target"] == "extension":
                record["extension"] = True
            else:
                record["responsibility"] = entry["target"]
        yield record


def blame(path):
    data = subprocess.check_output(["git", "blame", "-w", "--incremental", "HEAD", "--", path])
    lines = {}
    for match in re.finditer(rb"^([0-9a-f]{40}) \d+ (\d+) (\d+)$", data, re.M):
        commit, first, size = match.groups()
        for line in range(int(first), int(first) + int(size)):
            lines[line] = commit.decode()
    return path, lines


def provenance(rows, register):
    paths = sorted({row["file"] for row in rows.values()})
    if not paths:
        return
    if subprocess.check_output(["git", "status", "--porcelain", "--untracked-files=all", "--", PREFIX]):
        raise ValueError("Commit dedicated gameplay edits before collecting HEAD attribution")
    with ThreadPoolExecutor(max_workers=4) as pool:
        history = dict(pool.map(blame, paths))
    for row in rows.values():
        lines = history[row["file"]]
        counts = Counter(lines[i] for i in range(row["line"], row["end"] + 1))
        row["lineCommits"] = dict(sorted(counts.items(), key=lambda item: (-item[1], item[0])))
    add_leads(rows)
    propose_comparisons(rows, register)


def primary_commit(row):
    # JSON publication sorts keys. Keep the same choice on a reloaded inventory.
    return min(row["lineCommits"], key=lambda key: (-row["lineCommits"][key], key))


def add_leads(rows):
    """Provide leads from known callers and shared edits. Never propagate their variants as facts."""
    commits = defaultdict(set)
    sizes = Counter(primary_commit(row) for row in rows.values())
    callees = defaultdict(set)
    for symbol, row in rows.items():
        if row["links"] or row["decisions"]:
            commits[primary_commit(row)].add(symbol)
        for caller in row["callers"]:
            callees[caller].add(symbol)
    for symbol, row in rows.items():
        if row["links"] or row["decisions"]:
            continue
        neighbors = set(row["callers"]) | callees[symbol]
        row["linkedNeighbors"] = sorted(n for n in neighbors if n in rows
                                        and (rows[n]["links"] or rows[n]["decisions"]))
        commit = primary_commit(row)
        # A mass move or formatting pass is poor evidence of a shared decision.
        row["historyPeers"] = sorted(commits[commit]) if sizes[commit] <= 12 else []


def propose_comparisons(rows, register):
    """Look up retail source anchors through adjacent decisions, without assigning the caller."""
    parents = {p["id"]: p for p in register["responsibilities"]}
    keys = {b["id"]: key for key, p in parents.items() for b in p.get("blockMap", [])}
    for row in rows.values():
        if "linkedNeighbors" not in row:
            continue
        leads = defaultdict(lambda: defaultdict(set))
        for peer in row["linkedNeighbors"] + row["historyPeers"]:
            neighbor = rows[peer]
            for variant, labels in neighbor["links"].items():
                for label in labels:
                    leads[variant][keys.get(label, label)].add(peer)
            for review in neighbor["decisions"]:
                if review["kind"] == "unresolved" or review.get("extension"):
                    continue
                for variant in review["variants"]:
                    leads[variant][review["responsibility"]].add(peer)
        row["comparisonLeads"] = {
            v: {k: {"via": sorted(peers), "sources": parents.get(k, {}).get("variants", {}).get(v, {}).get("source", [])}
                for k, peers in comparisons.items()}
            for v, comparisons in leads.items()
        }


def digest(sm, row):
    body = sm.source_lines(row["file"])[row["line"] - 1:row["end"]]
    return sha256("\n".join(body).encode()).hexdigest()


def reviewed_anchors(sm, header, index, changes):
    """Replace only explicitly reviewed anchors. Never infer scope from a body change."""
    from copy import deepcopy

    sm.require(isinstance(changes, dict) and changes, "Expected reviewed reverse targets")
    updated = deepcopy(header["reverseDiscovery"])
    anchors = defaultdict(list)
    for group in updated:
        for item in group.get("targets", [group]):
            anchors[item["target"]].append(item)
    queries = []
    for target, change in changes.items():
        sm.require(target in anchors and target.startswith(PREFIX)
                   and set(change) == {"before", "after", "commit", "evidence"}
                   and "#" in change["evidence"], f"Invalid reverse review {target}")
        sm.reference(change["evidence"])
        sm.require(all(row["digest"] == change["before"] for row in anchors[target])
                   and change["before"] != change["after"], f"Stale reverse review {target}")
        key = sm.resolve(index, target)
        path, line, _ = key
        end = index.ends[key]
        current = digest(sm, dict(file=path, line=line, end=end))
        sm.require(current == change["after"], f"Unreviewed source change {target}")
        revision = subprocess.check_output(
            ["git", "log", "-1", "--format=%H", "-L", f"{line},{end}:{path}"], text=True).splitlines()[0]
        sm.require(revision == change["commit"], f"Wrong source revision {target}")
        queries.append(dict(operation="block-list", file=path, line=line, endLine=end,
                            anchors=[dict(kind=k, line=line) for k in ("Function", "CXXMethod", "CXXConstructor",
                                                                "CXXDestructor", "FunctionTemplate")]))
        for item in anchors[target]:
            item.update(commit=revision, digest=current)
    for target, query, result in zip(changes, queries, sm.blocks.query(queries), strict=True):
        hits = [d for d in result if not d["provisional"] and d["line"] == query["line"]
                and d["endLine"] == query["endLine"]] if isinstance(result, list) else []
        sm.require(len(hits) == 1, f"Unconfirmed clangd range {target}")
        sm.blocks.validate_target(target, {"symbol": target}, hits[0])
    return updated


def review(sm, index, changes, notes):
    from uuid import uuid4

    sm.require(notes and notes.strip(), "Supply --notes explaining this review")
    sm.require(not subprocess.check_output(["git", "status", "--porcelain", "--untracked-files=all", "--", PREFIX]),
               "Commit gameplay changes before reviewing reverse anchors")
    client, revision, _ = sm.store._connect(sm.store.workspace(), edit=True)
    header = sm.store._read(client, revision, "metadata")
    updated = reviewed_anchors(sm, header, index, changes)
    evidence = sorted({item["evidence"] for item in changes.values()})
    return client.edit_metadata("reverseDiscovery", updated, expected=revision, request_id=uuid4().hex,
                                reason=" ".join([notes, *evidence]))


def inventory(sm, register, index):
    rows = {}
    symbols = {}
    by_name = defaultdict(list)
    for symbol, matches in index.items():
        if not symbol.startswith(PREFIX):
            continue
        for position, key in enumerate(matches, 1):
            path, start, name = key
            if name == "namespace":  # Anonymous namespace after state registration in Howler.cpp.
                continue
            target = symbol if len(matches) == 1 else f"{symbol}@{position}"
            symbols[key] = target
            by_name[name.split("::")[-1]].append(target)
            rows[target] = dict(file=path, line=start, end=index.ends[key], links={}, callers=[], decisions=[])
    for key, names in getattr(index, "calls", {}).items():
        if not key[0].startswith("src/game/"):
            continue
        caller = symbols.get(key, f"{key[0]}:{key[2]}:{key[1]}")
        for name in sorted(names):
            candidates = by_name.get(name.split("::")[-1], ())
            if len(candidates) == 1 and candidates[0] != caller:
                rows[candidates[0]]["callers"].append(caller)

    def link(target, variant, label):
        if target in rows:
            rows[target]["links"].setdefault(variant, []).append(label)

    parents = {p["id"]: p for p in register["responsibilities"]}
    for key, parent in parents.items():
        for variant, scope in parent["variants"].items():
            link(scope.get("owner"), variant, key)
        for block in parent.get("blockMap", []):
            for variant in sm.ROOTS:
                if (variant[:3] in block and variant[3:] == block["mode"]
                        and variant in block.get("variants", sm.ROOTS)):
                    for item in block["jkx"]:
                        link(item["symbol"], variant, block["id"])
    seen = set()
    for review in reviews(sm, register):
        target = review["target"]
        key = review["responsibility"]
        variants = review["variants"]
        label = f"Invalid reverse discovery {target} -> {key}"
        pending = review["kind"] == "unresolved"
        sm.require(target in rows and isinstance(variants, list) and (variants or pending)
                   and all(v in sm.ROOTS for v in variants)
                   and re.fullmatch("[0-9a-f]{9,40}", review["commit"])
                   and review["caller"].strip() and review["decision"].strip()
                   and key.partition(".")[0] in sm.AREAS and key.partition(".")[2], label)
        sm.resolve(index, target)
        proposed = key not in parents and not review.get("extension")
        sm.require(review.get("proposal", proposed) is proposed, label)
        if review["kind"] == "decision":
            review["proposal"] = proposed
        for variant in variants or [None]:
            identity = target, review.get("original", key), variant
            sm.require(identity not in seen and (pending or key not in parents
                       or "excluded" not in parents[key]["variants"][variant]), label)
            seen.add(identity)
        current = digest(sm, rows[target])
        sm.require(review["digest"] == current, f"Recheck changed JKX decision {target}")
        # Keep the original anchor alongside its parent-repository counterpart in the local queue.
        revision = commits.resolve(review["commit"])
        if revision != review["commit"]:
            review["resolvedCommit"] = revision
        rows[target]["decisions"].append(review)
    return rows


def scope_summary(sm, register):
    history = register.get("reverseConsolidation", {})
    independent = [p for p in register["responsibilities"]
                   if p["id"] in history and history[p["id"]]["target"] == p["id"]]
    if not independent:
        return []
    lines = ["Each independent JKX proposal has one retail scope decision per variant. "
             "A source identifies where to compare behavior. Pending scope remains open.", "",
             "| Variant | Source identified | Excluded | Pending scope | Pending comparisons |",
             "|---|---:|---:|---:|---|"]
    for variant in sm.ROOTS:
        scopes = {p["id"]: p["variants"][variant] for p in independent}
        located = sum(bool(v.get("source")) for v in scopes.values())
        excluded = sum("excluded" in v for v in scopes.values())
        pending = [f"[`{key}`]({row['reference']})" for key, row in sorted(scopes.items()) if row.get("scopePending")]
        lines.append(f"| {variant.upper()} | {located} | {excluded} | {len(pending)} | {', '.join(pending) or '—'} |")
    return lines + [""]


def summary(sm, rows, detailed=False, register=None):
    if not rows:
        return []
    linked = sum(bool(r["links"]) for r in rows.values())
    reviewed = sum(bool(r["decisions"]) for r in rows.values())
    both = sum(bool(r["decisions"] and r["links"]) for r in rows.values())
    lines = ["## JKX reverse discovery", "",
             f"Of {len(rows):,} indexed functions under `src/game/jkx/`, {linked:,} have an owner or block link. "
             f"Reverse triage covers {reviewed:,} functions, including {reviewed - both:,} without those links. "
             f"{len(rows) - linked - reviewed + both:,} have neither. A function can contain several decisions. "
             "These figures describe traceability only.", "",
             "| Variant | Linked | JKX decisions | Supporting | Mixed | Pending | Registered IDs | Proposed IDs |",
             "|---|---:|---:|---:|---:|---:|---:|---:|"]
    for variant in sm.ROOTS:
        linked = sum(variant in r["links"] for r in rows.values())
        reviews = [d for r in rows.values() for d in r["decisions"] if variant in d["variants"]]
        counts = [len({d["target"] for d in reviews if d["kind"] == kind}) for kind in KINDS]
        keys = {d["responsibility"] for d in reviews if d["kind"] == "decision" and not d.get("extension")}
        proposals = {d["responsibility"] for d in reviews if d.get("proposal")}
        cells = " | ".join(map(str, counts))
        lines.append(f"| {variant.upper()} | {linked} | {cells} | {len(keys - proposals)} | {len(proposals)} |")
    lines.extend(["", "Run `--discover-jkx` for the local function inventory, Git line attribution and caller leads. "
                    "Only explicit review records identify JKX policy. Links, file locations and lexical calls do not "
                    "establish ownership or behavior. Unlisted variants remain unassessed by this pass.", ""])
    reviews = [d for row in rows.values() for d in row["decisions"]]
    if reviews:
        proposed = {d["responsibility"] for d in reviews if d.get("proposal")}
        registered = {d["responsibility"] for d in reviews if d["kind"] == "decision" and not d.get("extension")} - proposed
        resolved = {d["original"]: d for d in reviews if "original" in d and d["kind"] == "decision"}
        if resolved:
            independent = sum(key == d["responsibility"] and not d.get("extension") for key, d in resolved.items())
            extensions = sum(bool(d.get("extension")) for d in resolved.values())
            lines.extend([f"Of {len(resolved)} consolidated JKX proposals, {independent} have independent scope, "
                          f"{len(resolved) - independent - extensions} join another responsibility and "
                          f"{extensions} are unscored JKX extensions. Scope review grants no implementation credit.", ""])
            if register is not None:
                lines.extend(scope_summary(sm, register))
        counts = [len({d["target"] for d in reviews if d["kind"] == kind}) for kind in KINDS]
        lines.extend([f"Across titles, {counts[0]:,} functions supply JKX decisions, {counts[1]:,} support them, "
                      f"{counts[2]:,} involve mixed policy and {counts[3]:,} need further investigation. "
                      "Pending entries without a known variant contribute only to the overall count. "
                      "Linked functions can also have reverse findings.", "",
                      f"JKX decisions touch {len(registered)} registered responsibilities and "
                      f"{len(proposed)} proposals outside the scored register. Each row counts distinct JKX decision functions. "
                      "Proposal names use the subsystem prefix in the first column.", "",
                      "| Subsystem | JK2SP | JK2MP | JK3SP | JK3MP | Pending proposals |",
                      "|---|---:|---:|---:|---:|---|"])
        for area in sm.AREAS:
            selected = [d for d in reviews if d["kind"] == "decision" and d["responsibility"].startswith(area + ".")]
            if selected:
                counts = [len({d["target"] for d in selected if v in d["variants"]}) for v in sm.ROOTS]
                names = sorted({d["responsibility"].partition(".")[2] for d in selected if d.get("proposal")})
                labels = ", ".join(f"`{name}`" for name in names) or "—"
                lines.append(f"| {area} | " + " | ".join(map(str, counts)) + f" | {labels} |")
        lines.append("")
        pending = defaultdict(list)
        for item in reviews:
            if item["kind"] == "unresolved":
                path, _, symbol = item["target"].partition(":")
                pending[path.removeprefix(PREFIX), item["decision"]].append(symbol)
        if pending:
            lines.extend(["### Unresolved JKX callers", ""])
            for (path, reason), symbols in sorted(pending.items()):
                names = ", ".join(f"`{name}`" for name in sorted(symbols))
                lines.append(f"- `{path}` · {names} — {reason}")
            lines.append("")
    if detailed:
        for item in sorted(reviews, key=lambda d: (d["responsibility"], d["target"])):
            row = rows[item["target"]]
            origin = f" · [{item['original']}]({item['reference']})" if "original" in item else ""
            lines.extend([f"- **{item['responsibility']}**{origin} ({item['kind']}, {', '.join(item['variants']) or 'scope pending'}) · "
                          f"[`{item['target'].partition(':')[2]}`](../../{row['file']}#L{row['line']}) · "
                          f"`{item['commit']}` · {item['caller']}. {item['decision']}"])
        lines.append("")
    return lines


def queue(rows):
    lines = ["# JKX reverse discovery", "",
             "Check the live caller and dispatch before assigning responsibility. Line attribution is historical "
             "context. Caller hints use unique short names among dedicated functions only. Variant names identify "
             "neighboring comparisons to inspect, never proof that this target runs in those variants. "
             "See comparisonLeads in jkx.json for their retail sources and provenance.", ""]
    for target, row in sorted(rows.items()):
        pending = [d for d in row["decisions"] if d["kind"] == "unresolved"]
        if pending:
            for item in pending:
                lines.append(f"- `{target}` · {item['caller']} · {item['decision']}")
            continue
        if row["links"] or row["decisions"]:
            continue
        commit = primary_commit(row)
        hints = row["linkedNeighbors"] or row["historyPeers"] or sorted(set(row["callers"]))
        reason = "linked call" if row["linkedNeighbors"] else "history" if row["historyPeers"] else "caller"
        lead = f"{reason} · {', '.join(hints[:4])}" if hints else "check registrations and virtual callers"
        variants = ", ".join(sorted(row["comparisonLeads"])) or "dispatch unknown"
        lines.append(f"- `{target}` L{row['line']}–{row['end']} · {commit[:12]} · {variants} · {lead}")
    return "\n".join(lines) + "\n"
