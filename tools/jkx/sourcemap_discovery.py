# Copyright (C) 2026 JKX
"""Account for retail definitions independently of scored gameplay outcomes."""
from collections import Counter, defaultdict
from pathlib import Path
import ownership

DISPOSITIONS = ("mapped", "supporting", "native", "excluded", "new", "unresolved")


def consolidated(sm, register, rows):
    """Keep retired proposal IDs traceable without adding duplicate outcome weight."""
    history = register.get("consolidation", {})
    sm.require(isinstance(history, dict), "Invalid consolidation index")
    parents = {p["id"]: p for p in register["responsibilities"]}
    sources = {(v, row["symbol"]): row for v, items in rows.items() for row in items.values()}
    pending = {row["proposal"] for row in sources.values() if "proposal" in row}
    seen = set()
    for proposal, entry in history.items():
        label = f"Invalid consolidation {proposal}"
        sm.require(isinstance(entry, dict) and set(entry) == {"target", "reference", "definitions"}
                   and proposal.partition(".")[0] in sm.AREAS and proposal.partition(".")[2]
                   and proposal not in pending and entry["target"] in parents
                   and (proposal == entry["target"] or proposal not in parents)
                   and isinstance(entry["reference"], str) and "#" in entry["reference"], label)
        sm.reference(entry["reference"])
        variants = entry["definitions"]
        sm.require(isinstance(variants, dict) and variants and variants.keys() <= rows.keys(), label)
        for variant, names in variants.items():
            sm.require(isinstance(names, list) and names, label)
            for name in names:
                key = variant, name
                row = sources.get(key, {})
                # A retained function can have no live caller in one title.
                # Require the exclusion at both the definition and scope level.
                excluded = (row.get("disposition") == "excluded"
                            and row.get("evidence") == entry["reference"]
                            and "excluded" in parents[entry["target"]]["variants"][variant])
                sm.require(key not in seen and (entry["target"] in row.get("assigned", ())
                           or row.get("parent") == entry["target"] or excluded), f"{label} at {key}")
                seen.add(key)
                row["originalProposal"] = proposal
                # The review establishes the retail scope only. The three
                # reconciliation axes and implementation stay independent.
                if entry["target"] in row["assigned"]:
                    row["disposition"] = "mapped"


def discovery_rules(sm, register):
    """Expand explicit retail anchors only. Never infer scope from a matching filename or symbol."""
    singles = register.get("discovery", {})
    sm.require(isinstance(singles, dict) and singles.keys() <= sm.ROOTS.keys()
               and all(isinstance(items, dict) for items in singles.values()), "Invalid discovery variants")
    rules = {v: singles.get(v, {}).copy() for v in sm.ROOTS}
    groups = register.get("retailDiscovery", [])
    sm.require(isinstance(groups, list), "Invalid retail discovery")
    for group in groups:
        sm.require(isinstance(group, dict) and isinstance(group.get("definitions"), list)
                   and group["definitions"], "Empty retail discovery group")
        rule = {k: v for k, v in group.items() if k != "definitions"}
        for key in group["definitions"]:
            sm.require(isinstance(key, str), "Invalid retail definition")
            variant, _, symbol = key.partition("/")
            sm.require(variant in rules and symbol and symbol not in rules[variant],
                       f"Invalid or duplicate retail definition {key}")
            rules[variant][symbol] = rule
    return rules


def classify(sm, register, index, records, mapped, reviewed):
    """Key each definition by variant and source anchor, even for overloaded names."""
    rules = discovery_rules(sm, register)
    parents = {p["id"]: p for p in register["responsibilities"]}
    result = {}
    for variant, definitions in records.items():
        rows = result[variant] = {}
        for key, (area, state) in definitions.items():
            if state == "X":
                continue
            path, line, name = key
            full = path + ":" + name
            matches = index.get(full, [])
            suffix = f"@{matches.index(key) + 1}" if len(matches) > 1 else ""
            ids = sorted(mapped[variant].get(key, []))
            kind = "mapped" if ids and key in reviewed[variant] else "unresolved"
            item = dict(area=area, symbol=sm.retail_path(variant, path) + ":" + name + suffix, assigned=ids,
                        disposition=kind, reviewed=key in reviewed[variant])
            # Existing reviewed native replacements identify an owner in the MP crosswalk.
            if not ids and state == "N":
                item.update(disposition="native", **index.native[key])
            rows[key] = item
        sm.require(isinstance(rules.get(variant, {}), dict), f"Invalid discovery rules for {variant}")
        seen = set()
        for symbol, rule in rules.get(variant, {}).items():
            key = sm.resolve(index, sm.retail_root(variant, symbol) + symbol)
            label = f"{variant}/{symbol}"
            sm.require(key in rows and key not in seen and rows[key]["disposition"] == "unresolved",
                       f"Conflicting discovery rule {label}")
            seen.add(key)
            sm.require(isinstance(rule, dict) and isinstance(rule.get("disposition"), str),
                       f"Invalid discovery rule {label}")
            kind = rule["disposition"]
            extra = {"mapped": {"parent"}, "supporting": {"parent"}, "native": {"owner"}, "new": {"proposal"},
                     "excluded": set(), "unresolved": set()}
            sm.require(kind in extra and rule.keys() == extra[kind] | {"disposition", "reason", "evidence"}
                       and all(isinstance(s, str) and s.strip() for s in rule.values())
                       and "#" in rule["evidence"], f"Invalid discovery rule {label}")
            sm.reference(rule["evidence"])
            if kind == "mapped":
                # This verifies the source role only. Never infer a four-way relationship or gameplay result.
                sm.require(rule["parent"] in rows[key]["assigned"], f"Unassigned retail scope {label}")
            elif kind != "unresolved":
                sm.require(not rows[key]["assigned"], f"Conflicting discovery rule {label}")
            if kind == "supporting":
                parent = parents.get(rule["parent"])
                sm.require(parent and "excluded" not in parent["variants"][variant], f"Invalid parent {label}")
            if kind == "native":
                sm.require(rule["owner"].startswith("src/"), f"Invalid native owner {label}")
                sm.resolve(index, rule["owner"])
            if kind == "new":
                sm.require(rule["proposal"] not in parents and rule["proposal"].partition(".")[0] in sm.AREAS
                           and rule["proposal"].partition(".")[2], f"Invalid proposal {label}")
            rows[key].update(rule)
    consolidated(sm, register, result)
    return result


def counts(rows):
    totals = Counter(r["disposition"] for r in rows)
    totals["total"] = sum(totals.values())
    totals["resolved"] = totals["total"] - totals["new"] - totals["unresolved"]
    return dict(totals)


def summary(sm, register, rows, calls=None):
    """Keep definition discovery and individual gameplay outcomes on separate denominators."""
    lines = ["## Responsibility discovery", "",
             "Discovery counts eligible retail definitions with a reviewed mapping, a supporting role, "
             "a verified native owner or a justified exclusion. New proposals and unresolved definitions "
             "stay in scope. A consolidated scope review establishes a source assignment only. "
             "Assignments without a scope or source review remain unresolved. Each definition counts once. "
             "Native here counts standalone replacements only. Mapped Q4 and mixed decisions appear under "
             "[decision ownership](#decision-ownership).", "",
             "| Variant | Eligible | Mapped | Supporting | Native | Excluded | New | Unresolved | Discovery |",
             "|---|---:|---:|---:|---:|---:|---:|---:|---:|"]
    for v, items in rows.items():
        c = Counter(counts(items.values()))
        cells = " | ".join(f"{c[k]:,}" for k in ("total", *DISPOSITIONS))
        lines.append(f"| {v.upper()} | {cells} | {sm.ratio(c['resolved'], c['total'])} |")
    inventory = export(sm, register, rows, {}, calls)
    history = register.get("consolidation", {})
    promoted = sum(key == entry["target"] for key, entry in history.items())
    if history:
        lines.extend(["", "### Consolidated proposals", "",
                      f"Of {len(history)} reviewed proposals, {promoted} retained independent responsibility IDs "
                      f"and {len(history) - promoted} joined other responsibilities. "
                      "New decisions enter the register open. Scope review grants no implementation or playback credit.",
                      "", "| Subsystem | Independent | Joined | Original definitions |",
                      "|---|---:|---:|---:|"])
        for area in sm.AREAS:
            items = [(k, e) for k, e in history.items() if k.startswith(area + ".")]
            if items:
                count = sum(k == e["target"] for k, e in items)
                total = sum(len(names) for _, e in items for names in e["definitions"].values())
                name = "NPC" if area == "npc" else area.title()
                lines.append(f"| [{name}]({items[0][1]['reference']}) | {count} | {len(items)-count} | {total} |")
        independent = [p for p in register["responsibilities"] if p["id"] in history]
        lines.extend(["", "Each independent responsibility counts once per variant. Pending scope stays "
                      "in the implementation denominator until a source or exclusion is established.",
                      "", "| Variant | Source identified | Excluded | Pending scope |", "|---|---:|---:|---:|"])
        for variant in sm.ROOTS:
            scopes = [p["variants"][variant] for p in independent]
            located = sum(bool(v.get("source")) for v in scopes)
            excluded = sum("excluded" in v for v in scopes)
            pending = sum(bool(v.get("scopePending")) for v in scopes)
            lines.append(f"| {variant.upper()} | {located} | {excluded} | {pending} |")
        lines.extend(["", "#### Implementation of consolidated proposals", "",
                      "Only source-identified outcomes enter this table. It includes both native-first and "
                      "retail-first proposals. A partial match identifies a working subset. Blocked outcomes "
                      "need additional evidence. Inactive retail branches remain uncredited.",
                      "", "| Variant | Sourced outcomes | Implemented | Partial | Missing | Blocked | Inactive | Open |",
                      "|---|---:|---:|---:|---:|---:|---:|---:|"])
        for variant in sm.ROOTS:
            states = Counter(state for p in independent if p["variants"][variant].get("source")
                             for state in p["variants"][variant]["status"].values())
            lines.append(f"| {variant.upper()} | {states.total()} | {states['implemented']} | {states['partial']} "
                         f"| {states['missing']} | {states['blocked']} | {states['inactive']} | {states['open']} |")
    lines.extend(["", *review_progress(sm, inventory), "", "### Registered progress by subsystem", "",
                  "Cells show **discovery · implementation · runtime verification**. Discovery uses the primary "
                  "source file's subsystem. Implementation counts completed individual outcomes divided by applicable "
                  "registered outcomes. Verification counts baseline passes divided by implemented outcomes. "
                  "N/A means the denominator is zero. These provisional figures do not unlock the weighted milestone.", "",
                  "| Subsystem | JK2SP | JK2MP | JK3SP | JK3MP |", "|---|---:|---:|---:|---:|"])
    outcomes = defaultdict(Counter)
    for parent in register["responsibilities"]:
        for variant, row in parent["variants"].items():
            for key, state in row.get("status", {}).items():
                for area in ("All", parent["area"]):
                    c = outcomes[variant, area]
                    c["total"] += 1
                    c["implemented"] += state == "implemented"
                    c["passed"] += row.get("gameplay", {}).get(key) == "passed"
    for area in [*sm.AREAS, "All"]:
        cells = []
        for v in sm.ROOTS:
            c = counts(r for r in rows[v].values() if area == "All" or r["area"] == area)
            o = outcomes[v, area]
            cells.append(" · ".join((sm.ratio(c["resolved"], c["total"]), sm.ratio(o["implemented"], o["total"]),
                                     sm.ratio(o["passed"], o["implemented"]))))
        lines.append(f"| {area.title()} | " + " | ".join(cells) + " |")
    return lines


def review_progress(sm, inventory):
    """Keep dependencies visible even when review of a caller removes a lexical lead."""
    counts_by_variant = defaultdict(Counter)
    proposals = set()
    scope = defaultdict(lambda: defaultdict(set))
    for group in inventory["queue"]:
        for key in group["pending"]:
            item = inventory["definitions"][key]
            counts = counts_by_variant[item["variant"]]
            if item.get("proposal"):
                proposals.add(item["proposal"])
                area = item["proposal"].partition(".")[0]
                scope[area][item["variant"]].add(item["proposal"])
                counts["proposal"] += 1
            elif "evidence" in item:
                counts["dependency"] += 1
            elif group.get("nativeLeads"):
                counts["native"] += 1
            else:
                counts["other"] += 1
    lines = ["### Pending source review", "",
             "The first two columns count unexamined definitions. Native and mixed leads come from "
             "related definitions or callers. Documented dependencies and proposals stay pending even "
             f"when a caller changes. The register contains {len(proposals):,} distinct proposal "
             f"{'ID' if len(proposals) == 1 else 'IDs'}. "
             "Several definitions can support one proposal. No pending entry earns gameplay credit.", "",
             "| Variant | Native or mixed leads | Other leads | Proposal definitions | Documented dependencies |",
             "|---|---:|---:|---:|---:|"]
    for variant in sm.ROOTS:
        c = counts_by_variant[variant]
        lines.append(f"| {variant.upper()} | {c['native']:,} | {c['other']:,} | {c['proposal']:,} | {c['dependency']:,} |")
    if scope:
        lines.extend(["", "### Retail-first proposals", "",
                      "Counts use the proposed decision's subsystem. A proposal with definitions in several "
                      "variants counts once in the last column. A blank source path in another variant "
                      "does not establish an exclusion. Run `--discover` for the individual anchors and reasons.", "",
                      "| Subsystem | " + " | ".join(v.upper() for v in sm.ROOTS) + " | Distinct IDs |",
                      "|---|" + "---:|" * (len(sm.ROOTS) + 1)])
        for area in sm.AREAS:
            if area in scope:
                counts = [len(scope[area][v]) for v in sm.ROOTS]
                counts.append(len(set().union(*scope[area].values())))
                lines.append(f"| {area} | " + " | ".join(map(str, counts)) + " |")
    return lines


def native_leads(register, definitions, queue):
    """Rank evidence for inspection. Never propagate an owner across variants or calls."""
    decisions = {}
    for item in ownership.inventory(register):
        labels = sorted(set(item["actual"].values()) & {"Q4", "Q4+JKX"})
        if labels:
            decisions[item["variant"], item["id"]] = labels
    for group in queue:
        leads = []
        peers = set(group["members"])
        callers = {c for m in group["pending"] for c in definitions[m].get("candidateCallers", [])}
        for key in sorted(peers | callers):
            row = definitions[key]
            relation = "definition" if key in peers else "caller"
            if row["disposition"] == "native":
                leads.append(dict(source=key, relation=relation, owner="Q4", basis=row["owner"]))
            for parent in row["assigned"]:
                for label in decisions.get((row["variant"], parent), []):
                    leads.append(dict(source=key, relation=relation, owner=label, basis=parent))
        if leads:
            group["nativeLeads"] = leads


def export(sm, register, rows, pairs, calls=None):
    """Suggest cross-variant leads without deciding that similar names are equivalent."""
    groups = defaultdict(list)
    definitions = {}
    anchors = {}
    by_name = defaultdict(list)
    for variant, items in rows.items():
        for (path, line, name), item in sorted(items.items()):
            identity = variant + "/" + item["symbol"]
            sm.require(identity not in definitions, f"Duplicate discovery identity {identity}")
            definitions[identity] = dict(item, file=path, line=line, variant=variant,
                                         pairings=sorted(pairs.get((path, line), [])))
            groups[Path(path).stem.lower(), name].append(identity)
            anchors[variant, (path, line, name)] = identity
            by_name[variant, name].append(identity)
    # Lexical calls provide review leads only. Leave ambiguous overloads unconnected.
    for (variant, key), caller in anchors.items():
        for name in sorted((calls or {}).get(key, ())):
            targets = by_name[variant, name]
            if len(targets) != 1 or targets[0] == caller:
                continue
            target = definitions[targets[0]]
            if definitions[caller]["assigned"] and target["disposition"] in ("new", "unresolved"):
                target.setdefault("candidateCallers", []).append(caller)
    queue = []
    for (unit, name), members in sorted(groups.items()):
        pending = [m for m in members if definitions[m]["disposition"] in ("new", "unresolved")]
        if not pending:
            continue
        variants = {definitions[m]["variant"] for m in members}
        leads = members + [c for m in pending for c in definitions[m].get("candidateCallers", [])]
        queue.append(dict(unit=unit, name=name, members=members, pending=pending, variants=len(variants),
                          investigated=all("evidence" in definitions[m] for m in pending),
                          proposed=any(definitions[m]["disposition"] == "new" for m in pending),
                          related=sorted({key for m in leads for key in definitions[m]["assigned"]})))
    native_leads(register, definitions, queue)
    def priority(group):
        rank = min((int(lead["relation"] == "caller") * 2 + int(lead["owner"] != "Q4")
                    for lead in group.get("nativeLeads", ())), default=4)
        return rank, group["investigated"] and not group["proposed"], not group["proposed"], -group["variants"], not group["related"]
    queue.sort(key=priority)
    return dict(retail=register["retail"], summary={v: counts(items.values()) for v, items in rows.items()},
                definitions=definitions, queue=queue)


def review_queue(sm, inventory, *, native_only=False):
    """Render source links only for the pending members in each file's primary subsystem."""
    definitions = inventory["definitions"]
    sections = defaultdict(list)
    for group in inventory["queue"]:
        if native_only and not group.get("nativeLeads"):
            continue
        cells = defaultdict(lambda: defaultdict(list))
        proposals = set()
        for key in group["pending"]:
            row = definitions[key]
            label = row["symbol"].split(":", 1)[1].replace("|", "&#124;")
            cells[row["area"]][row["variant"]].append(f'[`{label}`](../../{row["file"]}#L{row["line"]})')
            if "proposal" in row:
                proposals.add(row["proposal"])
        leads = [f"Proposed `{p}`" for p in sorted(proposals)] + [f"`{p}`" for p in group["related"]]
        if native_only:
            leads = [f'{l["owner"]} {l["relation"]} [`{l["source"]}`](../../{definitions[l["source"]]["file"]}'
                     f'#L{definitions[l["source"]]["line"]}) → `{l["basis"]}`' for l in group["nativeLeads"]]
        for area, variants in cells.items():
            links = [", ".join(variants[v]) or "—" for v in sm.ROOTS]
            notes = [f'{definitions[m]["variant"]} [{definitions[m]["disposition"]}](../../docs/dev/{definitions[m]["evidence"]})'
                     for m in group["pending"] if definitions[m]["area"] == area and "evidence" in definitions[m]]
            sections[area].append("| " + " | ".join([group["unit"], *links, ", ".join(notes + leads) or "—"]) + " |")
    lines = ["# Native Q4 discovery leads" if native_only else "# Pending responsibility discovery", "",
             "Q4 and mixed ownership on related definitions or callers only prioritizes review. "
             "A related outcome can cover a different branch. Check the inherited SDK implementation and JKX overrides.", "",
             "Only pending definitions appear here. A dash may mean already reviewed or absent. "
             "Compare callers before sharing decisions. See discovery.json for candidate callers and all dispositions.",
             "", " · ".join(f"[{a.title()}](#{a})" for a in sm.AREAS if a in sections)]
    for area in sm.AREAS:
        if area in sections:
            lines.extend(["", f"## {area.title()}", "",
                          "| File stem | JK2SP | JK2MP | JK3SP | JK3MP | Review leads |",
                          "|---|---|---|---|---|---|", *sections[area]])
    return "\n".join(lines) + "\n"
