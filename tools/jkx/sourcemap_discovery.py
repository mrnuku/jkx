"""Account for retail definitions independently of scored gameplay outcomes."""
from collections import Counter, defaultdict
from pathlib import Path

DISPOSITIONS = ("mapped", "supporting", "native", "excluded", "new", "unresolved")


def classify(sm, register, index, records, mapped, reviewed):
    """Key each definition by variant and source anchor, even for overloaded names."""
    rules = register.get("discovery", {})
    sm.require(isinstance(rules, dict) and rules.keys() <= records.keys(), "Invalid discovery variants")
    parents = {p["id"]: p for p in register["responsibilities"]}
    result = {}
    for variant, definitions in records.items():
        root = sm.ROOTS[variant]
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
            item = dict(area=area, symbol=full.removeprefix(root) + suffix, assigned=ids,
                        disposition=kind, reviewed=key in reviewed[variant])
            # Existing reviewed native replacements identify an owner in the MP crosswalk.
            if not ids and state == "N":
                item.update(disposition="native", **index.native[key])
            rows[key] = item
        seen = set()
        for symbol, rule in rules.get(variant, {}).items():
            key = sm.resolve(index, root + symbol)
            label = f"{variant}/{symbol}"
            sm.require(key in rows and key not in seen and not rows[key]["assigned"]
                       and rows[key]["disposition"] == "unresolved", f"Conflicting discovery rule {label}")
            seen.add(key)
            kind = rule["disposition"]
            extra = {"supporting": {"parent"}, "native": {"owner"}, "new": {"proposal"}, "excluded": set()}
            sm.require(kind in extra and rule.keys() == extra[kind] | {"disposition", "reason", "evidence"}
                       and all(isinstance(s, str) and s.strip() for s in rule.values())
                       and "#" in rule["evidence"], f"Invalid discovery rule {label}")
            sm.reference(rule["evidence"])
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
    return result


def counts(rows):
    totals = Counter(r["disposition"] for r in rows)
    totals["total"] = sum(totals.values())
    totals["resolved"] = totals["total"] - totals["new"] - totals["unresolved"]
    return dict(totals)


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
                          proposed=any(definitions[m]["disposition"] == "new" for m in pending),
                          related=sorted({key for m in leads for key in definitions[m]["assigned"]})))
    queue.sort(key=lambda g: (not g["proposed"], -g["variants"], not g["related"]))
    return dict(retail=register["retail"], summary={v: counts(items.values()) for v, items in rows.items()},
                definitions=definitions, queue=queue)
