# Copyright (C) 2026 JKX
"""Generate the four-variant dashboard from the source index and reviewed outcomes."""
import argparse
import sys
from collections import Counter, defaultdict
from fractions import Fraction
from functools import cache
import hashlib
import json
from pathlib import Path
import re

import jk2mp_crosswalk as mp
import ownership
import sourcemap_blocks as blocks
import sourcemap_commits as commits
import sourcemap_sharing as sharing
import sourcemap_store as store
import sourcemap_blockers as blockers
import sourcemap_findings as findings
from sourcemap_sources import SHARED_SP
import sourcemap_discovery as discovery
import sourcemap_reverse as reverse
from report_links import expand_symbols, local_links

ROOT = mp.ROOT
DOC = ROOT / "docs/dev"
REPORT = DOC / "jkx-sourcemap.md"
REGISTER = store.ROOT
ROOTS = {"jk2sp": "references/OpenJK/codeJK2/", "jk2mp": mp.BASE,
         "jk3sp": "references/OpenJK/code/", "jk3mp": "references/OpenJK/codemp/"}
AREAS = "player combat world presentation systems npc jedi saber weapon force mission network modes bots vehicle".split()
CLASSES = {"common", "parameterized", "specialized", "exclusive", "native", "unresolved"}
STATES = {"implemented", "partial", "missing", "blocked", "inactive", "open"}
AXES = {
    "structure": {"direct", "split", "merged", "mixed", "native", "missing"},
    "callTree": {"matched", "adapted", "different", "missing"},
    "behavior": {"matched", "partial", "different", "missing"},
}


def require(condition, message):
    if not condition:
        raise ValueError(message)


def unique(pairs):
    result = dict(pairs)
    require(len(result) == len(pairs), "Duplicate JSON key")
    return result


@cache
def headings(path):
    text = path.read_text(encoding="utf8")
    return {re.sub(r"[^\w -]", "", title.lower()).replace(" ", "-")
            for title in re.findall(r"^#+ (.+)$", text, re.M)}


def reference(target):
    if target == "../../tools/jkx/jk2mp_crosswalk.txt" and mp.RULES.is_file():
        return
    file, _, anchor = target.partition("#")
    path = (DOC / file).resolve()
    require(path.is_relative_to(DOC) and path.is_file() and
            (not anchor or anchor in headings(path)), f"Invalid evidence link {target}")


def report_pairs(data, rows):
    """Keep source relationships independent of the scored outcome register."""
    starts = {(path, line) for path, symbols in data.items()
              for line, kind, name, _ in symbols if kind == "function" and name != "if"}
    pairs = defaultdict(set)
    for area in AREAS:
        report = DOC / f"jkx-{area}-source-inventory.md"
        body = report.read_text(encoding="utf8").partition("<!-- variants -->")[0]
        for line in expand_symbols(body, data).splitlines():
            match = re.match(r'^\| (?:<a id="[^"]+"></a>)?([A-Z]+[0-9]+) \|', line)
            if not match or match[1].startswith(("JV", "V")):
                continue
            anchors = {(path, int(at)) for path, at in re.findall(
                r"\]\(\.\./\.\./([^()#]+)#L(\d+)\)", line)} & starts
            if not any(path.startswith("src/") for path, _ in anchors):
                continue
            for path, at in anchors:
                if path.startswith(ROOTS["jk2sp"]):
                    pairs[path, at].add(f"{area}:{match[1]}")
    for file, line, name, state, target, *_ in rows:
        if state in ("D", "P", "N") and target:
            pairs[mp.BASE + file, line].add(f"jk2mp:{file}:{name}")
    return pairs


class DefinitionIndex(defaultdict):
    def __init__(self):
        super().__init__(list)
        self.ends = {}
        self.native = {}
        self.calls = defaultdict(set)


def retail_root(variant, symbol):
    if variant == "jk2sp" and symbol.partition(":")[0] in SHARED_SP:
        return ROOTS["jk3sp"]
    return ROOTS[variant]


def retail_path(variant, file):
    if variant == "jk2sp" and file.removeprefix(ROOTS["jk3sp"]) in SHARED_SP:
        return file.removeprefix(ROOTS["jk3sp"])
    return file.removeprefix(ROOTS[variant])


def native_targets(data, register):
    """Include reviewed SDK and engine targets outside the gameplay inventory."""
    paths = {endpoint["symbol"].partition(":")[0] for _, link in blocks.mappings(register)
             for endpoint in link["jkx"]}
    for path in sorted(paths - data.keys()):
        file = (ROOT / path).resolve()
        require(file.is_relative_to(ROOT / "src") and path == file.relative_to(ROOT).as_posix()
                and file.suffix in {".cpp", ".h", ".inl"} and file.is_file(), f"Invalid native target {path}")
        from gameplay_inventory import index
        yield path, index(path)


def source_index(data, register=None):
    areas = {}
    cited = Counter()
    coverage = json.loads(mp.INDEX.with_suffix(".coverage.json").read_text(encoding="utf8"))
    for path, (area, count, citations) in coverage.items():
        variant = next((v for v, root in ROOTS.items() if path.startswith(root)), None)
        if variant:
            require(path in data and sum(k == "function" for _, k, _, _ in data[path]) == count,
                    f"Stale inventory for {path}")
            cited[variant, area] += citations
            areas[path] = area
    groups = mp.review(data)
    counts, rows, skipped = mp.collect(data, groups)
    decisions = {(mp.BASE + file, line): state for file, line, _, state, *_ in rows}
    definitions = DefinitionIndex()
    for file, line, name, state, target, at, symbol, reason in rows:
        if state == "N":
            definitions.native[mp.BASE + file, line, name] = dict(
                owner=f"{target}:{symbol}", ownerLine=at, reason=reason, evidence="jk2mp_crosswalk.txt")
    records = {v: {} for v in ROOTS}
    artifacts = Counter()
    if register:
        # Keep the retail denominator and the SDK delta inventory unchanged.
        data = {**data, **dict(native_targets(data, register))}
    for path, symbols in data.items():
        variant = next((v for v, root in ROOTS.items() if path.startswith(root)), None)
        if variant:
            require(path in areas and areas[path] in AREAS, f"Unclassified {path}")
        if variant or path.startswith("src/game/"):
            caller = None
            for line, kind, name, end in sorted(symbols, key=lambda s: (s[0], s[1] != "function")):
                if kind == "function" and name != "if":
                    caller, last = (path, line, name), end
                elif kind == "call" and caller and line <= last:
                    definitions.calls[caller].add(name)
        for line, kind, name, end in symbols:
            if kind != "function":
                continue
            if name == "if":
                artifacts[variant] += 1
                continue
            key = (path, line, name)
            definitions.ends[key] = end
            definitions[path + ":" + name].append(key)
            if variant:
                records[variant][key] = (areas[path], decisions.get((path, line), "U"))
    if register:
        for parent in register["responsibilities"]:
            for name in parent["variants"]["jk2sp"].get("source", []):
                root = retail_root("jk2sp", name)
                if root != ROOTS["jk2sp"]:
                    key = resolve(definitions, root + name)
                    records["jk2sp"][key] = records["jk3sp"][key]
    require(all(records.values()), "Missing retail definitions")
    return definitions, records, artifacts, cited, report_pairs(data, rows)


@cache
def source_lines(path):
    return (ROOT / path).read_text(encoding="utf8", errors="replace").splitlines()


def resolve(index, symbol, *, read_lines=None):
    name, _, at = symbol.partition("@")
    matches = index.get(name, [])
    if at:
        require(at.isdigit() and 0 < int(at) <= len(matches), f"Invalid overload {symbol}")
        matches = [matches[int(at) - 1]]
    require(len(matches) == 1, f"Missing or ambiguous definition {symbol}")
    path, line, name = matches[0]
    lines = (read_lines or source_lines)(path)
    require(1 <= line <= len(lines) and name.split("::")[-1] in lines[line - 1],
            f"Stale anchor {symbol} at line {line}. Run python tools/jkx/gameplay_inventory.py --write")
    return matches[0]


def score(parent, row, baseline):
    outcomes = parent["outcomes"]
    status = row["status"]
    plays = row.get("gameplay", {})
    require(row.get("outcomeEvidence", {}).keys() <= plays.keys(), "Evidence without a gameplay result")
    require(outcomes and status.keys() == outcomes.keys() and set(status.values()) <= STATES,
            f"Missing or invalid outcomes in {parent['id']}")
    require(row["classification"] in CLASSES and row["notes"].strip(), parent["id"])
    if {"implemented", "partial"} & set(status.values()):
        require(row.get("owner") and row["classification"] != "unresolved", "Missing reviewed owner")
    if plays:
        require(row.get("evidence") and re.fullmatch("[a-f0-9]{7,40}", row.get("revision", "")),
                "Missing runtime evidence or revision")
    for outcome, result in plays.items():
        require(outcome in status and result in {"recorded", "passed", "failed", "stale"},
                "Invalid gameplay result")
        if result == "passed":
            require(status[outcome] == "implemented" and commits.resolve(row["revision"]) == commits.resolve(baseline),
                    "Passing evidence needs implemented outcome at baseline revision")
    unit = Fraction(parent["weight"], len(outcomes))
    result = Counter(total=unit * len(outcomes))
    for outcome, state in status.items():
        result[state] += unit
        if outcome in plays:
            result[plays[outcome]] += unit
    return result


def weight(x):
    return str(x) if x.denominator == 1 else f"{float(x):.2f}".rstrip("0").rstrip(".")


def ratio(num, den):
    return f"{float(num / den):.1%}" if den else "N/A"


def link(key):
    path, line, name = key
    return f"[`{name}`](../../{path}#L{line})"


def block_range(lines, endpoint, start=1):
    """Resolve inclusive, exact trimmed lines inside one definition, never file offsets."""
    if "descriptor" in endpoint:
        d = endpoint["descriptor"]
        return d["line"] - start, d["endLine"] - start + 1
    if "first" not in endpoint and "last" not in endpoint:
        return 0, len(lines)
    positions = []
    for field in ("first", "last"):
        marker = endpoint.get(field)
        matches = [i for i, line in enumerate(lines) if line.strip() == marker]
        require(marker and len(matches) == 1, f"Missing or ambiguous {field} in {endpoint}")
        positions.append(matches[0])
    require(positions[0] <= positions[1], f"Reversed source block {endpoint}")
    return positions[0], positions[1] + 1


def function_links(parent, index):
    seen = set()
    for link in parent.get("blockMap", []):
        mode, label = link.get("mode"), link.get("label")
        require(mode in ("sp", "mp") and label and (mode, label) not in seen, parent["id"])
        require(link["id"].startswith(parent["id"] + ".") and link["id"] not in seen, "Invalid block ID")
        seen.add(link["id"])
        seen.add((mode, label))
        titles = set(link) & {"jk2", "jk3"}
        required = {"id", "subsystem", "responsibility", "mode", "label", "relationship", "jkx"}
        require(titles and set(link) - {"history", "variants"} == titles | required
                and link["relationship"] in CLASSES and isinstance(link["jkx"], list) and link["jkx"],
                f"Invalid function map {label}")
        require(set(link.get("variants", [t + mode for t in titles])) <= {t + mode for t in titles}
                and link.get("variants", True), f"Invalid variants {label}")
        require(link["relationship"] != "common" or len(titles) == 2, f"Missing common counterpart {label}")
        for side in sorted(titles) + ["jkx"]:
            require(isinstance(link[side], list) and link[side], f"Missing ranges {label}")
            for endpoint in link[side]:
                require(isinstance(endpoint, dict) and "symbol" in endpoint
                        and set(endpoint) <= {"symbol", "first", "last", "descriptor"} | ({"sharing"} if side == "jkx" else set()), f"Invalid endpoint {label}")
                name = endpoint["symbol"]
                if side == "jkx":
                    if endpoint["sharing"] != "pending":
                        reference(endpoint["sharing"]["evidence"])
                    require(name.startswith("src/"), f"Invalid target {name}")
                else:
                    variant = side + mode
                    require(name in parent["variants"][variant].get("source", []), f"Unregistered {name}")
                    name = retail_root(variant, name) + name
                key = resolve(index, name)
                path, start, _ = key
                block_range(source_lines(path)[start - 1:index.ends[key]], endpoint, start)


def reconciliation(row, index, label):
    """Review independently from legacy implementation, ownership and playback evidence."""
    review = row.get("reconciliation")
    require(isinstance(review, dict) and review.keys() == AXES.keys(), f"Invalid reconciliation {label}")
    results = {}
    for axis, entry in review.items():
        if entry == "pending":
            results[axis] = entry
            continue
        allowed = {"excluded"} if "excluded" in row else AXES[axis]
        if not row.get("owner") and "blocked" in row.get("status", {}).values() and (
                set(row["status"].values()) <= {"blocked", "missing"}):
            allowed = allowed | {"blocked"}
        if not row.get("owner") and "inactive" in row.get("status", {}).values() and (
                set(row["status"].values()) <= {"inactive", "missing"}):
            allowed = allowed | {"inactive"}
        require(isinstance(entry, dict) and entry.get("result") in allowed, f"Invalid {axis} result {label}")
        fields = {"result", "notes", "evidence"}
        if axis == "structure" and "excluded" not in row:
            fields.add("bindings")
            bindings = entry.get("bindings")
            require(isinstance(bindings, dict) and bindings.keys() == set(row["source"]),
                    f"Incomplete source bindings {label}")
            for targets in bindings.values():
                require(isinstance(targets, list) and all(isinstance(t, str) and t.startswith("src/") for t in targets)
                        and len(set(targets)) == len(targets), f"Invalid targets {label}")
                for target in targets:
                    resolve(index, target)
            targets = [target for group in bindings.values() for target in group]
            split = any(len(group) > 1 for group in bindings.values())
            merged = len(targets) > len(set(targets))
            shape = ("missing" if not targets else "mixed" if (split and merged) or not all(bindings.values())
                     else "split" if split else "merged" if merged else "direct")
            require(entry["result"] == shape or (entry["result"] == "native" and all(bindings.values()))
                    or (entry["result"] in {"blocked", "inactive"} and not targets),
                    f"Binding shape mismatch {label}")
        require(entry.keys() == fields and isinstance(entry["notes"], str) and entry["notes"].strip()
                and isinstance(entry["evidence"], str) and "#" in entry["evidence"], f"Missing {axis} evidence {label}")
        reference(entry["evidence"])
        results[axis] = entry["result"]
    inactive = {key for key, state in row.get("status", {}).items() if state == "inactive"}
    if inactive and row.get("owner"):
        # A live owner can implement one branch while another has no retail caller.
        require({"implemented", "partial"} & set(row["status"].values()) and
                results["callTree"] in {"matched", "adapted", "different"} and
                results["behavior"] in {"matched", "partial", "different"} and
                row.get("inactiveEvidence", {}).keys() == inactive, f"Missing inactive outcome review {label}")
        for item in row["inactiveEvidence"].values():
            require(item.keys() == {"callTree", "behavior", "evidence"} and
                    all(isinstance(value, str) and value.strip() for value in item.values()),
                    f"Invalid inactive outcome review {label}")
            reference(item["evidence"])
    elif inactive:
        require(results["callTree"] == "inactive" and results["behavior"] == "inactive",
                f"Inactive outcomes need retail caller and behavior evidence {label}")
    if not inactive or not row.get("owner"):
        require("inactiveEvidence" not in row, f"Orphan inactive outcome review {label}")
    return results


def evaluate(register, index, records, audit=None, *, discovery_rows=None):
    blocks.validate_names(register)
    decisions = list(ownership.inventory(register))
    require(register["repositories"] == blocks.PINS and set(register["retail"]) == set(ROOTS), "Invalid baseline")
    require(re.fullmatch("[a-f0-9]{7,40}", register["baseline"]), "Invalid revision")
    require(set(register["approvedScope"]) <= ROOTS.keys() and set(register["previous"]) <= ROOTS.keys(),
            "Invalid variant")
    mapped = {v: defaultdict(list) for v in ROOTS}
    reviewed = {v: {k for k, (_, state) in records[v].items() if state != "U"} for v in ROOTS}
    scores = {v: defaultdict(Counter) for v in ROOTS}
    scope = defaultdict(list)
    reviews = defaultdict(dict)
    ids = set()
    details = []
    parents = register["responsibilities"]
    areas = Counter(p["area"] for p in parents)
    last_area = None
    for parent in sorted(parents, key=lambda p: (p["area"], p["id"])):
        key, area = parent["id"], parent["area"]
        require(key not in ids and key.startswith(area + ".") and area in AREAS, f"Invalid ID {key}")
        ids.add(key)
        require(type(parent["weight"]) is int and parent["weight"] in (1, 2, 3), "Invalid budget")
        require(parent["variants"].keys() == ROOTS.keys(), f"Missing variant in {key}")
        function_links(parent, index)
        if area != last_area:
            last_area = area
            details.extend([f"### {area.title()} evidence", "",
                            f"[Back to subsystems](#subsystems) · {areas[area]} registered", ""])
        details.extend([f"#### {key}", "", " · ".join(f"{k} — {v}" for k, v in parent["outcomes"].items()), ""])
        for v in ROOTS:
            row = parent["variants"][v]
            stored = register.get("_inactiveReviews", {}).get((key, v))
            results = reconciliation(dict(row, reconciliation=stored) if stored else row, index, f"{key}/{v}")
            if stored:
                for axis, entry in row["reconciliation"].items():
                    if entry == "pending":
                        results[axis] = "pending"
            reviews[v][key] = results
            reference(row["reference"])
            prefix = f"- [{v.upper()}]({row['reference']}) · " + ", ".join(
                f"{axis} {results[axis]}" for axis in AXES)
            scope[v].append([key, parent["weight"], parent["outcomes"], row.get("excluded"), row.get("source")])
            if "excluded" in row:
                require(row["excluded"].strip() and set(row) == {"excluded", "reference", "reconciliation"},
                        "Invalid exclusion")
                details.append(f"{prefix} · N/A. {row['excluded']}")
                continue
            if "scopePending" in row:
                require(row["scopePending"] is True and v not in register["approvedScope"]
                        and row["source"] == [] and row["classification"] == "unresolved"
                        and set(row) == {"scopePending", "source", "notes", "classification", "reference",
                                         "status", "reconciliation"}
                        and set(row["status"].values()) == {"open"} and set(results.values()) == {"pending"}
                        and "#" in row["reference"], f"Invalid pending scope {key}/{v}")
                scores[v][area].update(score(parent, row, register["baseline"]))
                details.append(f"{prefix} · Pending source identification. {row['notes']}")
                continue
            require(row["source"] and len(set(row["source"])) == len(row["source"]), "Duplicate or absent source")
            sources = [resolve(index, retail_root(v, name) + name) for name in row["source"]]
            for source in sources:
                require(source in records[v] and key not in mapped[v][source], "Duplicate mapping")
                mapped[v][source].append(key)
            for name in row.get("reviewed", []):
                require(name in row["source"] and row["classification"] != "unresolved", "Invalid review")
                reviewed[v].add(resolve(index, retail_root(v, name) + name))
            scores[v][area].update(score(parent, row, register["baseline"]))
            owner = "unassigned"
            if row.get("owner"):
                require(row["owner"].startswith("src/"), "Invalid owner")
                owner = link(resolve(index, row["owner"]))
            status = ", ".join(f"{k} {state}" for k, state in row["status"].items())
            details.append(f"{prefix} · {row['classification']} · {', '.join(map(link, sources))} → {owner}. "
                           f"{status}. {row['notes']}")
            if row.get("fixture"):
                file = (ROOT / row["fixture"]).resolve()
                require(file.is_relative_to(ROOT) and file.is_file(), f"Missing fixture {file}")
                details[-1] += f" [Fixture](../../{row['fixture']})"
            if row.get("gameplay"):
                reference(row["evidence"])
                evidence = defaultdict(list)
                for outcome, result in row["gameplay"].items():
                    target = row.get("outcomeEvidence", {}).get(outcome, row["evidence"])
                    reference(target)
                    evidence[target].append(f"{outcome} {result}")
                for target, labels in evidence.items():
                    details[-1] += f" [{', '.join(labels)} · {row['revision']}]({target})"
        details.append("")
    found = discovery.classify(sys.modules[__name__], register, index, records, mapped, reviewed)
    if discovery_rows is not None:
        discovery_rows.update(found)
    approved = {}
    for v in ROOTS:
        payload = [register["retail"][v], sorted(scope[v]), sorted(records[v]),
                   sorted((k, row["disposition"], row.get("parent"), row.get("owner"))
                          for k, row in found[v].items())]
        digest = hashlib.sha256(json.dumps(payload, sort_keys=True).encode()).hexdigest()
        if audit is not None:
            total = sum(scores[v].values(), Counter())
            audit[v] = {"scope": digest, "implemented": str(total["implemented"]),
                        "reconciliation": reviews[v],
                        "ownership": [item for item in decisions if item["variant"] == v],
                        "budget": str(total["total"]), "definitions": [
                {"file": path, "line": line, "name": name, "area": area, "reviewed": k in reviewed[v],
                 "inactive": state == "X", "assigned": mapped[v].get(k, []),
                 "disposition": found[v][k]["disposition"] if state != "X" else "inactive"}
                for k, (area, state) in records[v].items() for path, line, name in [k]]}
        approved[v] = v in register["approvedScope"]
        if approved[v]:
            require(register["approvedScope"][v] == digest, f"Scope or weight drift for {v}")
            require(all(row["disposition"] not in ("new", "unresolved") for row in found[v].values()),
                    f"Unassigned or unresolved definitions in {v}")
    return mapped, reviewed, scores, approved, details


def pairing_coverage(records, pairs, mapped, reviewed):
    """Count definitions once per report even when several rows share a callback."""
    groups = defaultdict(set)
    for v in ("jk2sp", "jk2mp"):
        for key in records[v]:
            for label in pairs.get(key[:2], ()):
                groups[v, label.partition(":")[0]].add(key)
    result = []
    for (v, area), keys in sorted(groups.items()):
        file = "../../tools/jkx/jk2mp_crosswalk.txt" if area == "jk2mp" else f"jkx-{area}-source-inventory.md"
        name = "MP crosswalk" if area == "jk2mp" else area.title()
        assigned = sum(bool(mapped[v].get(k)) for k in keys)
        checked = len(keys & reviewed[v])
        result.append(f"| [{name}]({file}) | {len(keys)} | {assigned} | {len(keys) - assigned} | {checked} |")
    return result


def render(register, index, records, artifacts, cited, pairs, *, detailed=False, reverse_rows=None):
    found = {}
    mapped, reviewed, scores, approved, details = evaluate(register, index, records, discovery_rows=found)
    lines = ["# JKX gameplay sourcemap", "",
             f"Review baseline `{register['baseline']}`. " +
             " · ".join(f"{v.upper()} `{rev}`" for v, rev in register["retail"].items()), "",
             "[60% review criteria](roadmap/jkx.md#phase-3--60-architecture-review) · "
             "[Refresh and local reports](#reproduction) · "
             "[Campaign evidence](jkx-sp-sourcemap.md) · [Multiplayer evidence](jkx-mp-sourcemap.md)", "",
             *(["[DB10 storage comparison](jkx-sourcemap-qualification.md#schema-6-qualification) uses saved "
                "analysis and reverse evidence at `e07935edb`.", ""]
               if reverse_rows is not None else []),
             *([f"Focused refresh of {len(register['_blocks']['focused'])} mappings and "
                f"{register['_blocks'].get('repeatedTargets', 0)} repeated targets. Other block results use "
                "the previous analysis. [Review evidence](jkx-sourcemap-qualification.md#focused-reconciliation).", ""]
               if register.get("_blocks", {}).get("focused") else []),
             *([blockers.summary(register["_dependencies"]), ""] if "_dependencies" in register else []),
             *([findings.summary(register["_findings"]), ""] if "_findings" in register else []),
             "## Milestone", "",
             "Pending means the responsibility register is incomplete. Only approved scope unlocks milestone "
             "percentages. Each variant must reach 60% independently and pass the roadmap's gameplay and system gates.", "",
             "| Variant | Cited | Cross-linked¹ | Reviewed / eligible | Assigned | Unassigned | Implementation | Verified / implemented | Verified / scope | Change | 60% score |",
             "|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|"]
    for v in ROOTS:
        total = sum(scores[v].values(), Counter())
        done, verified, budget = total["implemented"], total["passed"], total["total"]
        unassigned = sum(k not in mapped[v] and state != "X" for k, (_, state) in records[v].items())
        inactive = sum(state == "X" for _, state in records[v].values())
        count = len(records[v]) - inactive
        checked = sum(records[v][k][1] != "X" for k in reviewed[v])
        values = ["Pending", "Pending", "Pending", "—", "Pending"]
        if approved[v] and not budget:
            values = ["N/A"] * 5
        elif approved[v]:
            delta = "—"
            prior = register["previous"].get(v)
            if prior:
                delta = (f"{100 * float((done - Fraction(prior['implemented'])) / budget):+.1f} pp"
                         if prior["scope"] == register["approvedScope"][v] else "Scope changed")
            values = [ratio(done, budget), ratio(verified, done), ratio(verified, budget), delta,
                      "Reached" if done * 5 >= budget * 3 else "Below"]
        paired = sum(k[:2] in pairs for k in records[v]) if v.startswith("jk2") else "—"
        lines.append(f"| {v.upper()} | {sum(cited[v, area] for area in AREAS):,} | {paired} | {checked:,} / {count:,} | {len(mapped[v]):,} | {unassigned:,} | "
                     + " | ".join(values) + " |")
    lines.extend(["", "¹ Cross-linked counts distinct Outcast definitions listed with JKX functions in numbered SP rows "
                  "or MP decision, partial and native mappings. This includes adjacent responsibilities and partial ports. "
                  "Each definition counts once even when several reports cite it. Academy lacks this structured pairing import. "
                  "Cited includes name candidates. Assigned counts distinct source definitions attached to registered responsibilities, "
                  "including unresolved candidates. Reviewed counts semantic dispositions imported from the JK2MP "
                  "crosswalk plus explicit definition reviews, counted once. Other prose findings await indexing. "
                  "An unassigned definition may already have working code.", "",
                  "Excluded parser captures named `if` in column order: " +
                  ", ".join(str(artifacts[v]) for v in ROOTS) + ". Inactive definitions: " +
                  ", ".join(str(sum(state == 'X' for _, state in records[v].values())) for v in ROOTS) + ".", "",
                  *discovery.summary(sys.modules[__name__], register, found, getattr(index, "calls", None)), "",
                  *reverse.summary(sys.modules[__name__], reverse_rows if reverse_rows is not None else
                                   reverse.inventory(sys.modules[__name__], register, index),
                                   detailed=detailed, register=register),
                  "## Subsystems", "",
                  "Each cell shows raw citations · reviewed / eligible definitions by primary source file · implemented / "
                  "registered outcome weight by responsibility. A dash means no budget registered. "
                  "Partial, missing, blocked, inactive and open outcomes earn no implementation credit. "
                  "A narrow pilot can cover its entire budget while most of a subsystem remains unreviewed.", "",
                  "| Subsystem | Responsibilities | JK2SP | JK2MP | JK3SP | JK3MP |", "|---|---:|---:|---:|---:|---:|"])
    areas = Counter(p["area"] for p in register["responsibilities"])
    source = {v: Counter(area for area, state in records[v].values() if state != "X") for v in ROOTS}
    reviewed_by_area = {v: Counter(records[v][k][0] for k in reviewed[v] if records[v][k][1] != "X")
                        for v in ROOTS}
    for area in AREAS:
        report = f"jkx-{area}-source-inventory.md"
        reference(report)
        cells = []
        for v in ROOTS:
            row = scores[v][area]
            budget = f"{weight(row['implemented'])}/{weight(row['total'])}" if row["total"] else "—"
            coverage = f"{reviewed_by_area[v][area]}/{source[v][area]}" if source[v][area] else "N/A"
            cells.append(f"{cited[v, area]} · {coverage} · {budget}")
        jump = f"[{areas[area]}](#{area}-evidence)" if detailed and areas[area] else str(areas[area])
        lines.append(f"| [{area.title()}]({report}) | {jump} | " + " | ".join(cells) + " |")
    lines.extend(["", "Vehicles, customization and loadouts require explicit scope review before approval.", "",
                  "## Outcast crosswalk coverage", "",
                  "Each row counts distinct retail definitions paired with JKX in that report. A function can "
                  "appear in several reports. The milestone counts it once. Assignment links a function to a "
                  "responsibility. Review also includes partial and native findings. Neither establishes gameplay "
                  "verification. Unnumbered findings and name candidates remain outside this table.", "",
                  "| Report | Paired | Assigned | Unassigned | Reviewed |", "|---|---:|---:|---:|---:|",
                  *pairing_coverage(records, pairs, mapped, reviewed), "",
                  "## Registered outcome weight", "",
                  "Recorded evidence comes from earlier reports. Only a passing run for the review baseline "
                  "counts as verified. Inactive identifies a source branch with no operative caller or no effect in "
                  "the pinned variant. It stays in the denominator without credit. Use blocked when reachability "
                  "is uncertain. An absent JKX prerequisite alone does not make retail behavior inactive.", "",
                  "| Variant | Budget | Implemented | Partial | Missing | Blocked | Inactive | Open | Recorded | Verified | Failed | Stale |",
                  "|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|"])
    for v in ROOTS:
        totals = sum(scores[v].values(), Counter())
        keys = "total implemented partial missing blocked inactive open recorded passed failed stale".split()
        lines.append(f"| {v.upper()} | " + " | ".join(weight(totals[k]) for k in keys) + " |")
    for v in ROOTS:
        game = "Outcast" if v.startswith("jk2") else "Academy"
        lines.extend(["", f"## {game} {v[3:].upper()} outcome audit", "",
                      f"These are unweighted counts of individual {v.upper()} outcomes. Open means the comparison is "
                      "unresolved. Recorded and verified are evidence counts within the implemented column. "
                      "Neither adds implementation credit. Exclusions and multiplayer forecasts are omitted.", "",
                      "| Subsystem | Implemented | Partial | Missing | Blocked | Inactive | Open | Recorded | Verified |",
                      "|---|---:|---:|---:|---:|---:|---:|---:|---:|"])
        audit_counts = defaultdict(Counter)
        for parent in register["responsibilities"]:
            entry = parent["variants"][v]
            for outcome, state in entry.get("status", {}).items():
                counts = audit_counts[parent["area"]]
                counts[state] += 1
                result = entry.get("gameplay", {}).get(outcome)
                if state == "implemented" and result in ("recorded", "passed"):
                    counts[result] += 1
        for area in [a for a in AREAS if a in audit_counts] + ["total"]:
            counts = sum(audit_counts.values(), Counter()) if area == "total" else audit_counts[area]
            columns = ("implemented", "partial", "missing", "blocked", "inactive", "open", "recorded", "passed")
            lines.append(f"| {area.title()} | " + " | ".join(str(counts[k]) for k in columns) + " |")
    lines.extend(["", *ownership.summary(list(ownership.inventory(register)))])
    if "_blocks" in register:
        import sourcemap_ownership
        reviews = list(sharing.inventory(register))
        lines.extend(["", *sharing.summary(reviews, AREAS, placement=sourcemap_ownership.inventory(reviews))])
    lines.extend(["", *blocks.summary(register), "## Source reconciliation", "",
                  "The schema 6 register tracks three independent reviews per variant. Counts below are pending records, "
                  "including exclusions. Existing implementation scores and historical gameplay observations "
                  "remain separate. A pending review neither grants nor removes credit.", "",
                  "| Variant | Structure | Call tree | Behavior | Any pending | Of which excluded |",
                  "|---|---:|---:|---:|---:|---:|"])
    for v in ROOTS:
        rows = [p["variants"][v] for p in register["responsibilities"]]
        pending = [row for row in rows if "pending" in row["reconciliation"].values()]
        counts = [sum(row["reconciliation"][axis] == "pending" for row in rows) for axis in AXES]
        counts.extend([len(pending), sum("excluded" in row for row in pending)])
        lines.append(f"| {v.upper()} | " + " | ".join(map(str, counts)) + " |")
    lines.extend(["", "Use `python tools/jkx/sourcemap.py --audit` for the queue keyed by variant and responsibility. "
                  "Each axis starts as `pending`. Replace only reviewed axes with an object containing "
                  "`result`, `notes` and an `evidence` report heading (file.md#anchor). "
                  "For excluded rows confirm the exclusion with result `excluded`. Reopen a review by resetting "
                  "that axis to `pending`. For an ownerless blocked outcome, use `blocked` only on axes with "
                  "an evidenced dependency preventing comparison. Identify the dependency and the unavailable "
                  "decision in the notes. Leave uninvestigated axes pending.", "",
                  "- **Structure** adds `bindings` mapping every source symbol to an array of resolved JKX or SDK "
                  "symbols. Explicit native endpoints outside the SDK delta are indexed directly from the "
                  "referenced source files. Use direct, split, merged, mixed, native or missing. Empty arrays on a blocked structure "
                  "record unavailable bindings without asserting absence.",
                  "- **Call tree** records matched, adapted, different or missing. Compare ordered calls, title dispatch, "
                  "early returns and state changes against the release and clean OpenJK.",
                  "- **Behavior** records matched, partial, different or missing. Account for each outcome and distinguish "
                  "source conclusions from live evidence. Update the existing outcome fields separately.", "",
                  "## Responsibility evidence", "",
                  "Follow [batched qualification](jkx-sourcemap-qualification.md) for implementation agent assignments, "
                  "pending checks and separate compilation, fixture and gameplay evidence.", "",
                  f"{sum(areas.values())} responsibilities across {len(areas)} subsystems. "
                  "Recorded revisions identify the report containing the observation. "
                  "Open entries require comparison even if the variants share a function name.", "",
                  *(details if detailed else []), "## Function source map", "",
                  "Use the [source map generator](../../tools/jkx/sourcemap_browser.py) after the inventory refresh below. "
                  "It writes an offline browser and JSON index to `.tmp/sourcemap/sourcemap.html` and "
                  "`.tmp/sourcemap/sourcemap.json`. Search by responsibility, file, function or JKX owner. "
                  "Filter SP and MP separately. The comparison never changes scores.", "",
                  "The implementation view follows a function or a block from its reference to JKX. Shared "
                  "decisions default to JK2 and JKX with JK3 expandable. Specialized pairs show all three columns. "
                  "An owner candidate is a starting point for review. Equal tokens or a shared owner never collapse "
                  "a pair automatically. The source panes use clean OpenJK or Raven JK2MP where available, "
                  "and label unmatched local definitions as working references.", "",
                  "Add a `blockMap` array to a responsibility. For `saber.chain-link`, set `subsystem` to "
                  "`saber` and `responsibility` to `chain-link`. These must match the parent area and ID. "
                  "Keep the block ID stable across renames and moves. Give each decision a unique `label` within its "
                  "`mode` (sp or mp), a `relationship`, stable `id` and arrays of `jk2` and/or `jk3` and `jkx` "
                  "endpoints. Use both titles for common logic. Each endpoint names a registered `symbol`. "
                  "For reference spans use unique trimmed `first` and `last` lines inside the function, inclusive. "
                  "Omit both for the entire definition. Multiple entries may cover distinct decisions in one function. "
                  "See `saber.bounce`, `force.speed` and `mission.signal`. Mapping locations alone leaves the "
                  "three reconciliation reviews pending.", "",
                  "### Block maintenance", "",
                  "Start the named `jkx` service with LLVM 23.1.7 and the active compilation database. "
                  "Use clangd-resolverator `1d0454d` or a compatible revision. Run from the workspace root.", "",
                  "- Seed new JKX targets with `symbol` and optional first/last lines and clangd `kind` "
                  "(default If, or Statements for a contiguous selection). Run `--migrate` once. "
                  "This also upgrades schemas 2, 3 and 4. Existing descriptors stay pinned. Use `variants` to narrow "
                  "affected reviews when a block shows both source contexts but only one variant executes it.",
                  "- Run `--generate-candidates` to regenerate .tmp/sourcemap/candidates.json. "
                  "The syntax cache keys include source bytes, indexed lines and parser code. "
                  "Tree-sitter ranks matching syntax kinds by tokens, numeric shape and identifier overlap. "
                  "The browser lists up to three suggestions. Working references may differ from the pinned "
                  "releases. Check the original and OpenJK comparisons before accepting a correspondence.",
                  "- Run `--check-blocks` before and after refactoring. Inspect `--affected` or "
                  "`--affected --location src/game/jkx/common/script/AffectEvents.inl:32` for reverse lookup. "
                  "The local blocks.json contains direct callers, current ranges and causal paths. "
                  "Only resolved USRs between registered targets propagate automatically. Inspect indirect calls, "
                  "macro changes, unresolved locals and inactive branches separately.",
                  "- For each JKX endpoint, start with `sharing` set to `pending`. Trace actual callers and "
                  "runtime gates, then run `--review-sharing BLOCK_ID --target 1 --variants jk2sp jk3sp "
                  '--notes "dispatch and consumer" --evidence report.md#heading` with the exact participating variants. '
                  "Target numbers start at one. Split divergent decisions before review. "
                  "A behavior change still propagates through callers. Sharing is reviewed separately per target. "
                  "Recheck unresolved identities, structural edits, guards, title or mode dispatch and changed "
                  "dependency edges, including directly affected destinations. A behavior-only fingerprint or "
                  "transitive caller impact alone preserves sharing. Trace indirect gates manually and update "
                  "their participating variants when reachability changes. Prior reviews remain in block history.",
                  "- Checks reject stale or unavailable targets. Generation displays affected axes as pending "
                  "and preserves the prior evidence. After reviewing every listed impact and updating evidence, "
                  "run `--reconcile BLOCK_ID --notes \"review findings\" --evidence report.md#heading`. "
                  "This records the prior descriptor and impacts. It does not award review credit. "
                  "Rebind deleted, ambiguous and extracted selections manually after checking callers.", "",
                  "The generator reads pinned Git objects from the grayj mirrors of the Raven releases "
                  "(Jedi-Outcast 85f5846 and Jedi-Academy d71d53e), independently of working edits. "
                  "These mirrors have no independent publisher checksum here. Compare the first OpenJK imports "
                  "(a09d4827 for Outcast, 14cea156 for Academy) with clean 260c59c2 before attributing a change. "
                  "JK2MP has no OpenJK counterpart. Local edits have a separate diff.", "",
                  "For JK2MP, JK2MV `7d60145` pins MVSDK `4c7c463` "
                  "for game, cgame and UI. Use this as a supplementary basejk reference. The map compares complete "
                  "multi-version functions. Trace the 1.04 path through MV_SetGamePlay, including weaponData and "
                  "forcePowerNeeded. A direct version marker cannot detect all indirect differences. "
                  "Raven remains the scored source and botlib has no corresponding MVSDK tree.", "",
                  "Shared edit means identical SP bodies changed to another identical pair. Diverged and converged "
                  "describe changes in token equality. For example, INV_SecurityKeyCheck changed the loop bound "
                  "from <= 4 to < MAX_SECURITY_KEYS (5) in both titles. WP_ForcePowerDrain lost an Academy "
                  "cheat check between the mirror and first import. Neither observation establishes a later bug fix. "
                  "Check signatures, callers, macro values, build conditions and changed callees before sharing policy. "
                  "Unmatched names can indicate renames or splits. No name match establishes equivalence.", "",
                  "## Reproduction", "",
                  "Follow [register checkout and publication](jkx-sourcemap-qualification.md#register-checkout-and-publication) "
                  "to initialize the register submodule and publish its changes. Historical evidence retains its original "
                  "JKX commit IDs. Run `python tools/jkx/sourcemap_commits.py REVISION` to translate one, or "
                  "`python tools/jkx/sourcemap_commits.py --check` to verify the evidence against full JKX history.", "",
                  "The detailed function indexes, source links, ownership tables and per-outcome evidence are local "
                  "reports in `.tmp/sourcemap/`. The two campaign and multiplayer logs preserve historical observations. "
                  "Record new evidence by responsibility in the register and the affected subsystem.", "",
                  "Run `--discover` to refresh `.tmp/sourcemap/discovery.json` and the linked review queue "
                  "in `.tmp/sourcemap/discovery.md` independently of the live block check. "
                  "Start with `.tmp/sourcemap/native.md` for direct Q4 and mixed ownership leads, then caller leads. "
                  "The local file lists every eligible definition by variant, path, symbol and overload. "
                  "Its queue groups pending definitions by file stem and function name. Candidate callers use "
                  "unambiguous lexical names within one variant. Review the actual dispatch before assigning credit.", "",
                  "Start the jkx service with `--sourcemap tools/jkx/sourcemap-db`. Use the API for edits and "
                  "`python tools/jkx/sourcemap.py --checkpoint` for explicit export. From the repository root with the local "
                  "reference trees and inventory parser dependencies installed, run", "",
                  "```text", "python tools/jkx/gameplay_inventory.py --write", "python tools/jkx/jk2mp_crosswalk.py --write",
                  "python tools/jkx/sourcemap.py --discover", "python tools/jkx/sourcemap.py --check-blocks",
                  "python tools/jkx/sourcemap.py --write", "python tools/jkx/sourcemap.py --check", "```", "",
                  "For the optional source map, use full local Git histories. If the Academy mirror is absent, "
                  "run `git clone --bare https://github.com/grayj/Jedi-Academy.git .tmp/references/academy-archive.git` "
                  "once. Run `python tools/jkx/sourcemap_browser.py` from the repository root. The existing Outcast "
                  "mirror can stay sparse. The generator accepts `--academy` and `--outcast` mirror paths.", "",
                  "To include JK2MV, run `git clone --bare https://github.com/mvdevs/mvsdk.git .tmp/references/mvsdk.git` "
                  "once and generate with `python tools/jkx/sourcemap_browser.py --mvsdk .tmp/references/mvsdk.git`.", "",
                  "Use `--audit` to export per-definition assignments and scope hashes to "
                  "`.tmp/jkx-sourcemap-audit.json`. Approve only a reviewed, complete allocation. "
                  "See the [scoring rules](roadmap/jkx.md#scoring-rules).", ""])
    text = "\n".join(lines)
    anchors = {name.lower().replace(" ", "-") for name in re.findall(r"^#+ (.+)$", text, re.M)}
    for target in re.findall(r"\]\(([^)]+)\)", text):
        if target.startswith("#"):
            require(target[1:] in anchors, f"Missing dashboard heading {target}")
        elif not target.startswith("../../"):
            reference(target)
    return text


def publish(path, text, write):
    if write:
        path.write_text(text, encoding="utf8", newline="\n")
    else:
        require(path.is_file() and path.read_text(encoding="utf8") == text, f"Stale {path}. Run with --write.")


dashboard_row = store.live_row


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--write-check", action="store_true",
                      help="Publish and check the dashboard against one full live resolver pass")
    mode.add_argument("--checkpoint", action="store_true", help="Checkpoint the active schema 6 workspace")
    mode.add_argument("--check-blockers", action="store_true", help="Check held dependencies without a full resolver run")
    mode.add_argument("--check-findings", action="store_true", help="Validate XC outcome coverage and publish the decision queue")
    mode.add_argument("--discover-blockers", action="store_true", help="Refresh held dependency queue")
    mode.add_argument("--check-links", action="store_true",
                      help="Validate registered function links and ranges without running live block reconciliation")
    for name in ("write", "check", "audit", "discover", "discover-jkx", "migrate", "check-blocks", "generate-candidates"):
        mode.add_argument("--" + name, action="store_true")
    mode.add_argument("--affected", action="store_true")
    mode.add_argument("--ownership", action="store_true",
                      help="Compare physical JKX folders with live implementation sharing reviews")
    mode.add_argument("--ownership-snapshot", action="store_true",
                      help="Inspect the last local sharing.json without rechecking the source tree")
    for action in ("discover", "write", "check"):
        mode.add_argument(f"--{action}-xl", dest="xl", action="store_const", const=action,
                          help=f"{action.capitalize()} the XL implementation and ownership queue")
        mode.add_argument(f"--{action}-batches", dest="batches", action="store_const", const=action,
                          help=f"{action.capitalize()} the X0–X12 completion batches from registered outcomes")
    mode.add_argument("--reconcile", metavar="BLOCK_ID")
    mode.add_argument("--review-reverse", type=Path, help="Journal explicitly reviewed reverse anchors from JSON")
    mode.add_argument("--review-sharing", metavar="BLOCK_ID")
    parser.add_argument("--target", type=int, help="One-based JKX target within the mapping")
    reach = parser.add_mutually_exclusive_group()
    reach.add_argument("--inactive", action="store_true", help="Reviewed unreachable implementation target")
    reach.add_argument("--variants", nargs="+", choices=blocks.VARIANTS)
    parser.add_argument("--location", help="Reverse lookup path:line with --affected")
    parser.add_argument("--notes")
    parser.add_argument("--refresh-blocks", nargs="+", metavar="ID",
                        help="With --write, check selected mappings live and retain prior analysis elsewhere")
    parser.add_argument("--evidence")
    args = parser.parse_args()
    if args.refresh_blocks and not args.write:
        parser.error("--refresh-blocks requires --write and cannot qualify a full scan")
    if args.write_check:
        args.write = args.check = True
    if args.checkpoint:
        print(json.dumps(store.checkpoint()))
        return
    if args.check_blockers or args.discover_blockers:
        client, revision, _ = store._connect(store.workspace())
        dependencies = (store.refresh_dependencies(client, revision) if args.check_blockers
                        or not hasattr(client, "dependencies") else client.dependencies)
        if args.check_blockers:
            blockers.require_current(dependencies)
        print(blockers.summary(dependencies))
        return
    if args.ownership_snapshot:
        import sourcemap_ownership
        sourcemap_ownership.snapshot()
        return
    if args.check_findings:
        rows = store.load(REGISTER, project=dashboard_row)["responsibilities"]
        print(findings.summary(findings.publish(rows)))
        return
    if args.xl:
        import sourcemap_xl
        sourcemap_xl.run(args.xl, REGISTER, DOC / "roadmap/jkx.md")
        return
    if args.batches:
        import sourcemap_batches
        sourcemap_batches.run(args.batches, REGISTER, DOC / "roadmap/jkx.md")
        return
    if args.migrate and store.workspace(REGISTER):
        raise ValueError("File migration is unavailable for schema 6 workspaces")
    review = bool(args.review_sharing or args.reconcile)
    # Schema 5 reviews retain all history. The service supplies prior reviews
    # for changed responsibilities when the review is saved.
    register = store.load(REGISTER, project=None if review or args.migrate else dashboard_row, review=review)
    if args.write or args.check:
        register["_findings"] = findings.publish(register["responsibilities"])
        register["_dependencies"] = blockers.publish(blockers.scan(register["responsibilities"]))
        if args.check:
            blockers.require_current(register["_dependencies"])
    if args.migrate:
        text = blocks.migrate(json.dumps(register, ensure_ascii=False, indent=2))
        register = json.loads(text, object_pairs_hook=unique)
    blocks.validate_names(register)
    index, records, artifacts, cited, pairs = source_index(json.loads(mp.INDEX.read_text(encoding="utf8")), register)
    if args.review_reverse:
        changes = json.loads(args.review_reverse.read_text(encoding="utf8"), object_pairs_hook=unique)
        print(reverse.review(sys.modules[__name__], index, changes, args.notes))
        return
    if args.migrate:
        blocks.seed(sys.modules[__name__], register, index)
        evaluate(register, index, records)
        blocks.save_links(REGISTER, register, text)
        return
    if args.generate_candidates:
        from sourcemap_candidates import generate
        candidates = generate(sys.modules[__name__], register, index)
        print(candidates["summary"], candidates["pairs"])
        return
    blocks.require_bindings(register)
    if args.discover_jkx:
        rows = reverse.inventory(sys.modules[__name__], register, index)
        reverse.provenance(rows, register)
        blocks.write_local("jkx.json", rows)
        publish(blocks.OUT / "jkx.md", reverse.queue(rows), True)
        print(*reverse.summary(sys.modules[__name__], rows, register=register), sep="\n")
        return
    if args.discover:
        found = {}
        evaluate(register, index, records, discovery_rows=found)
        inventory = discovery.export(sys.modules[__name__], register, found, pairs, index.calls)
        blocks.write_local("discovery.json", inventory)
        publish(blocks.OUT / "discovery.md", discovery.review_queue(sys.modules[__name__], inventory), True)
        publish(blocks.OUT / "native.md", discovery.review_queue(sys.modules[__name__], inventory, native_only=True), True)
        print(json.dumps(inventory["summary"], indent=2))
        return
    if args.check_links or args.check or args.write or args.audit:
        # Reject stale source locations before querying thousands of live blocks.
        # Keep repair commands available when the old mappings no longer resolve.
        for parent in register["responsibilities"]:
            function_links(parent, index)
        if args.check_links:
            print(len(register["responsibilities"]), "responsibilities,",
                  sum(1 for _ in blocks.mappings(register)), "block mappings checked")
            return
    report = (blocks.focused_report(register, index, args.refresh_blocks) if args.refresh_blocks
              else blocks.check(register, index))
    if args.review_sharing:
        sharing.review(register, report, args.review_sharing, args.target, args.variants, args.notes, args.evidence,
                       inactive=args.inactive)
        evaluate(register, index, records)
        blocks.save_links(REGISTER, register, reason=f"Sharing {args.review_sharing}: {args.notes} {args.evidence}")
        return
    if args.reconcile:
        blocks.accept(register, report, args.reconcile, args.notes, args.evidence)
        reference(args.evidence)
        evaluate(register, index, records)
        blocks.save_links(REGISTER, register, reason=f"Reconcile {args.reconcile}: {args.notes} {args.evidence}")
        return
    register = blocks.effective(register, report)
    sharing_rows = list(sharing.inventory(register))
    if args.ownership or args.write:
        import sourcemap_ownership
        sourcemap_ownership.write(sharing_rows)
        if args.ownership:
            return
    blocks.write_local("sharing.json", sharing_rows)
    del sharing_rows
    if args.affected and args.location:
        path, _, line = args.location.rpartition(":")
        references = report["reverse"]["files"].get(Path(path).as_posix(), [])
        print(json.dumps([key for start, end, key in references if start <= int(line) <= end]))
        return
    if args.affected or args.check_blocks:
        for key, entries in report["results"].items():
            print(key, [r["status"] for r in entries])
        print(json.dumps(report["affected"], indent=2))
        if args.check_blocks and report["affected"]:
            raise ValueError("Reconciliation required. See .tmp/sourcemap/blocks.json")
        return
    from sourcemap_candidates import generate
    register["_candidates"] = generate(sys.modules[__name__], register, index)
    if args.audit:
        audit = {}
        evaluate({**register, "approvedScope": {}}, index, records, audit)
        for variant in audit.values():
            for item in variant["definitions"]:
                item["pairings"] = sorted(pairs.get((item["file"], item["line"]), []))
        output = mp.INDEX.with_name("jkx-sourcemap-audit.json")
        publish(output, json.dumps(audit, indent=2) + "\n", True)
    else:
        output = REPORT
        inputs = register, index, records, artifacts, cited, pairs
        full = render(*inputs, detailed=True)
        if args.write:
            folder = mp.INDEX.parent / "sourcemap"
            folder.mkdir(parents=True, exist_ok=True)
            publish(folder / REPORT.name, local_links(full), True)
        publish(output, render(*inputs), args.write)
        if args.write_check:
            # Render again from this scan so neither check can pick up a
            # different set of clangd results halfway through publication.
            publish(output, render(*inputs), False)
            publish(folder / REPORT.name, local_links(full), False)
    if report["affected"] and args.check:
        raise ValueError("Reconciliation required. See .tmp/sourcemap/blocks.json")
    print(output.name, sum(map(len, records.values())), "definitions,", len(register["responsibilities"]), "responsibilities")


if __name__ == "__main__":
    try:
        main()
    except (ValueError, KeyError, OSError, IndexError) as error:
        raise SystemExit(f"sourcemap: {error}") from error
