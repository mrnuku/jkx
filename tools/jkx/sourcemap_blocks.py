# Copyright (C) 2026 JKX
"""Versioned JKX source block identities. Candidate indexes are never evidence."""
from __future__ import annotations

from copy import deepcopy
import json
import os
from functools import partial
from pathlib import Path

from clangd_rslvr.sourcemap import reconcile
from clangd_rslvr.sourcemap.reconcile import AXES, OK, invalidated

PINS = {"jk2": "Jedi-Outcast@85f5846", "jk3": "Jedi-Academy@d71d53e",
        "openjk": "OpenJK@260c59c2", "q4": "openQ4@9453fe45b", "jkx": "jkx@HEAD"}


def names(parent):
    subsystem, separator, responsibility = parent["id"].partition(".")
    if not separator or not responsibility or subsystem != parent["area"]:
        raise ValueError(f'Invalid responsibility {parent["id"]}')
    return dict(subsystem=subsystem, responsibility=responsibility)


VARIANTS = ("jk2sp", "jk2mp", "jk3sp", "jk3mp")


def applicable(link):
    return {v for v in VARIANTS if v[:3] in link and v[3:] == link["mode"]
            and v in link.get("variants", VARIANTS)}


def validate_target(identity, target, descriptor):
    # A partial resolver batch may return fewer entries than the full mapping.
    # Reject shifted descriptors before they invalidate unrelated reviews.
    path, _, name = target["symbol"].partition(":")
    leaf = name.partition("@")[0].split("::")[-1]
    if path != descriptor["file"] or leaf != descriptor["function"].split("::")[-1]:
        raise ValueError(f'Mismatched target in {identity}: {target["symbol"]}')


def validate_names(register):
    if register["schema"] != 5:
        raise ValueError("Expected schema 5. Run sourcemap.py --migrate")
    for parent, link in mappings(register):
        if any(link.get(key) != value for key, value in names(parent).items()):
            raise ValueError(f'Incorrect subsystem or responsibility for {link["id"]}')
        for target in link.get("jkx", []):
            if "descriptor" in target:
                validate_target(link["id"], target, target["descriptor"])
            review = target.get("sharing")
            if review == "pending":
                continue
            inactive = isinstance(review, dict) and review.get("inactive") is True
            fields = {"variants", "notes", "evidence"} | ({"inactive"} if inactive else set())
            if (not isinstance(review, dict) or set(review) != fields
                    or not all(isinstance(review[k], str) and review[k].strip() for k in ("notes", "evidence"))
                    or not all(review["evidence"].partition("#"))
                    or not isinstance(review["variants"], list)
                    or not all(v in VARIANTS and "excluded" not in parent["variants"][v] for v in review["variants"])
                    or len(set(review["variants"])) != len(review["variants"])
                    or (bool(review["variants"]) if inactive else not applicable(link).intersection(review["variants"]))):
                raise ValueError(f'Invalid implementation sharing for {link["id"]}')


def migrate(text):
    register = json.loads(text)
    if register["schema"] == 5:
        validate_names(register)
        return text
    if register["schema"] == 2:
        text = migrate_functions(text, register)
        register = json.loads(text)
    version = register["schema"]
    if version not in (3, 4):
        raise ValueError("Expected schema 2, 3, 4 or 5")
    for parent, link in mappings(register):
        if version == 3:
            link.update(names(parent))
        for target in link.get("jkx", []):
            target.setdefault("sharing", "pending")
    register["schema"] = 5
    validate_names(register)
    return render_links(text.replace(f'"schema": {version},', '"schema": 5,', 1), register)


def migrate_functions(text, register):
    text = text.replace('"schema": 2,', '"schema": 3,\n  "repositories": ' + json.dumps(PINS) + ',', 1)
    for row in register["responsibilities"]:
        if "functionMap" not in row:
            continue
        links = row.pop("functionMap")
        for i, link in enumerate(links, 1):
            link["id"] = f'{row["id"]}.{link["mode"]}.{i}'
            if link["id"] == "force.speed.sp.1":
                # Only Academy cancellation is represented by this JKX range.
                link["variants"] = ["jk3sp"]
            for title in ("jk2", "jk3"):
                if title in link:
                    link[title] = [link[title]]
        start = text.index('"functionMap":')
        end = start + len('"functionMap": ')
        _, size = json.JSONDecoder().raw_decode(text[end:])
        data = json.dumps(links, indent=2, ensure_ascii=False).replace("\n", "\n      ")
        text = text[:start] + '"blockMap": ' + data + text[end+size:]
    return text


OUT = Path(".tmp/sourcemap")


def mappings(register):
    for parent in register["responsibilities"]:
        for link in parent.get("blockMap", []):
            yield parent, link


def query(items, *, instance=None):
    from clangd_rslvr.service import api_request
    instance = instance or os.environ.get("JKX_SOURCEMAP_INSTANCE", "jkx")
    # A mixed query can include a whole importer alongside branch anchors.
    # PrepareCampaignRunners alone needs over 10,000 symbol lookups.
    whole = {"Function", "CXXMethod", "CXXDestructor"}
    mixed = any(a["kind"] in whole for item in items for a in item.get("anchors", ()))
    response = api_request(Path.cwd(), instance, "POST", "/v1/query",
                           {"operation": "block-batch", "items": items}, timeout=2400 if mixed else 720)
    if not response["clangd"].startswith("clangd version 23.1.7"):
        raise ValueError(f"Check {instance} service clangd version")
    return response["result"]


def seed(sm, register, index):
    tasks = {}
    endpoints = []
    for _, link in mappings(register):
        for target in link["jkx"]:
            if "descriptor" in target:
                continue
            key = sm.resolve(index, target["symbol"])
            path, start, _ = key
            offset, stop = sm.block_range(sm.source_lines(path)[start-1:index.ends[key]], target)
            first, last = start + offset, start + stop - 1
            kind = target.get("kind", "If") if "first" in target else None
            request = (path, first, last, kind)
            if request not in tasks:
                # The resolver computes dependencies per selected node. Seeding
                # a large importer must not also resolve every nested statement.
                kinds = (kind,) if kind else ("Function", "CXXMethod", "CXXConstructor", "CXXDestructor",
                                              "CXXConversion", "FunctionTemplate")
                tasks[request] = dict(operation="block-list", file=path, line=first, endLine=last,
                                      anchors=[dict(kind=k, line=first) for k in kinds])
            endpoints.append((target, request))
    if not tasks:
        return
    results = dict(zip(tasks, query(list(tasks.values())), strict=True))
    for spec, request in endpoints:
        _, first, last, _ = request
        result = results[request]
        if not isinstance(result, list):
            raise ValueError(result)
        hits = [b for b in result if b["line"] == first and b["endLine"] >= last
                and (b["kind"] == spec.get("kind", "If") if "first" in spec else not b["context"])]
        if len(hits) != 1 or hits[0]["provisional"]:
            raise ValueError(f"Unresolved target {spec['symbol']}")
        spec.pop("kind", None)
        spec.pop("first", None)
        spec.pop("last", None)
        spec["descriptor"] = deepcopy(hits[0])


def render_block_value(value, depth=0, field=None):
    """Keep mappings readable and each machine record on its own line."""
    if not value or field == "descriptor" or not isinstance(value, (dict, list)):
        return json.dumps(value, ensure_ascii=False, separators=(",", ":"))
    indent = "  " * depth
    child = indent + "  "
    if isinstance(value, dict):
        start, end = "{", "}"
        lines = (json.dumps(key, ensure_ascii=False) + ": " + render_block_value(item, depth + 1, key)
                 for key, item in value.items())
    else:
        start, end = "[", "]"
        # A review snapshots the previous descriptors and transitive impacts.
        # Keep the entire record so append-only history survives reconciliation.
        if field == "history":
            lines = (json.dumps(item, ensure_ascii=False, separators=(",", ":")) for item in value)
        else:
            lines = (render_block_value(item, depth + 1) for item in value)
    return start + "\n" + child + (",\n" + child).join(lines) + "\n" + indent + end


def render_links(text, register):
    decoder = json.JSONDecoder()
    offset = 0
    pieces = []
    for row in register["responsibilities"]:
        if "blockMap" in row:
            start = text.index('"blockMap": ', offset) + len('"blockMap": ')
            _, end = decoder.raw_decode(text, start)
            value = render_block_value(row["blockMap"], 3)
            pieces.extend((text[offset:start], value))
            offset = end
    text = "".join(pieces) + text[offset:]
    if json.loads(text) != register:
        raise ValueError("Unexpected register mutation")
    return text


def save_links(path, register, text=None, *, reason="JKX block review"):
    import sourcemap_store as store
    if store.workspace(path):
        if text is not None:
            raise ValueError("File migration is unavailable for schema 6 workspaces")
        store.write(path, register, reason=reason)
        return
    if path.is_dir():
        if text is None:
            original = store.load(path)
            for before, after in zip(original["responsibilities"], register["responsibilities"], strict=True):
                if "blockMap" in after:
                    before["blockMap"] = after["blockMap"]
            if original != register:
                raise ValueError("Unexpected register mutation")
        else:
            render_links(text, register)
        store.write(path, register)
        return
    text = render_links(path.read_text(encoding="utf8") if text is None else text, register)
    temp = path.with_suffix(".json.new")
    temp.write_bytes(text.encode())
    temp.replace(path)


def _groups(register):
    return ((link["id"], link["jkx"]) for _, link in mappings(register))


def inspect_targets(register, index):
    names = os.environ.get("JKX_SOURCEMAP_WORKERS", "").split()
    primary = os.environ.get("JKX_SOURCEMAP_INSTANCE", "jkx")
    if len({primary, *names}) != len(names) + 1:
        raise ValueError("Use distinct extra resolver instances and omit the primary instance")
    if names:
        from clangd_rslvr.service import api_request
        database = Path("builddir/compile_commands.json").resolve()
        for name in [primary, *names]:
            status = api_request(Path.cwd(), name, "GET", "/v1/status", timeout=10)
            actual = status["result"].get("database")
            if not actual or Path(actual).resolve() != database or not status["clangd"].startswith("clangd version 23.1.7"):
                raise ValueError(f"Check {name} service database and clangd version")
    workers = [partial(query, instance=name) for name in names]
    endpoints = ((key, target) for key, targets in _groups(register) for target in targets)
    return reconcile.inspect_targets(endpoints, index, query, additional_workers=workers)


def reverse(register):
    return reconcile.reverse(_groups(register))


def write_local(name, data):
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / name).write_text(json.dumps(data, sort_keys=True, ensure_ascii=True), encoding="utf8")


def impacts(register, results):
    groups = ((link["id"], parent["id"], sorted(applicable(link)), link["jkx"])
              for parent, link in mappings(register))
    return reconcile.impacts(groups, results)


def focused_report(register, index, identities):
    """Refresh named mappings against a saved analysis without publishing a full-scan cache."""
    links = {b["id"]: b for _, b in mappings(register)}
    selected = set(identities)
    if not selected or not selected <= links.keys():
        raise ValueError(f"Unknown or empty mapping selection: {sorted(selected - links.keys())}")
    prior = json.loads((OUT / "blocks.json").read_bytes())
    results = prior["results"]
    if results.keys() != links.keys():
        raise ValueError("Mapping inventory changed. Run a full block check.")
    for key in links.keys() - selected:
        targets = links[key]["jkx"]
        for target, result in zip(targets, results[key], strict=True):
            if "current" in result:
                validate_target(key, target, result["current"])
    # A caller can appear in many mappings. Refresh matching endpoints in the
    # same resolver batch so a line shift cannot create a second physical range.
    # Resolve each descriptor independently and leave prior findings pending.
    def endpoint(target):
        desc = target.get("descriptor", {})
        return (target["symbol"], desc.get("usr"), desc.get("kind"), desc.get("fingerprint"))

    touched = {endpoint(t) for key in selected for t in links[key]["jkx"]}
    positions = {}
    for key, link in links.items():
        picks = [i for i, t in enumerate(link["jkx"])
                 if key in selected or (endpoint(t) in touched and results[key][i]["status"] in OK)]
        if picks:
            positions[key] = picks
    subset = {"responsibilities": [{"blockMap": [
        dict(links[key], jkx=[links[key]["jkx"][i] for i in picks])
        for key, picks in positions.items()]}]}
    live = inspect_targets(subset, index)
    if live.keys() != positions.keys():
        raise ValueError("Incomplete focused block check")
    for key, entries in live.items():
        # A reviewed split or merge can change the number of targets. Replace
        # selected rows in full. Retain unchecked slots only on repeated rows.
        if key in selected:
            results[key] = list(entries)
        for i, entry in zip(positions[key], entries, strict=True):
            target = links[key]["jkx"][i]
            if entry["status"] not in OK:
                raise ValueError(f"Review required for {key}: {entry['status']}")
            validate_target(key, target, entry["current"])
            results[key][i] = entry
    # Full scans follow register order. JSON object keys in the cache are sorted.
    results = {key: results[key] for key in links}
    report = dict(results=results, identities=prior["identities"], affected=impacts(register, results),
                  focused=sorted(selected), repeatedTargets=sum(len(p) for k, p in positions.items() if k not in selected))
    report["reverse"] = reverse(effective(register, report))
    write_local("blocks-focused.json", report)
    return report


def check(register, index):
    try:
        results = inspect_targets(register, index)
    except (ImportError, RuntimeError, OSError, ValueError, TimeoutError) as error:
        results = {link["id"]: [dict(status="unavailable", error=str(error)) for _ in link["jkx"]]
                   for _, link in mappings(register)}
    identities = {link["id"]: dict(**names(parent), label=link["label"]) for parent, link in mappings(register)}
    report = dict(results=results, affected=impacts(register, results), identities=identities)
    report["reverse"] = reverse(effective(register, report))
    write_local("blocks.json", report)
    return report


def effective(register, report):
    """Build the read-only dashboard view without duplicating historical evidence."""
    # Live reconciliation replaces axis values, sharing and descriptors. Give
    # those slots private owners. Copying all prior call chains here can exceed
    # available RAM before the first dashboard row is rendered.
    copy = dict(register, responsibilities=[])
    for source in register["responsibilities"]:
        parent = dict(source, variants=dict(source["variants"]))
        if "blockMap" in source:
            parent["blockMap"] = [dict(link, jkx=[dict(target) for target in link["jkx"]])
                                  for link in source["blockMap"]]
        copy["responsibilities"].append(parent)
    rows = {r["id"]: r for r in copy["responsibilities"]}
    inactive_reviews = {}
    masked = set()
    for impact in report["affected"]:
        key = impact["id"], impact["variant"]
        variants = rows[key[0]]["variants"]
        row = variants[key[1]]
        if key not in masked:
            row = variants[key[1]] = dict(row, reconciliation=dict(row["reconciliation"]))
            masked.add(key)
        if "inactive" in row.get("status", {}).values():
            # Validate the stored evidence, even when the report masks a stale axis.
            inactive_reviews.setdefault((impact["id"], impact["variant"]), dict(row["reconciliation"]))
        for axis in impact["axes"]:
            row["reconciliation"][axis] = "pending"
    invalidate_sharing(copy, report["results"])
    for _, link in mappings(copy):
        for target, result in zip(link["jkx"], report["results"][link["id"]], strict=True):
            if "current" in result:
                target["descriptor"] = result["current"]
    copy["_blocks"] = report
    copy["_inactiveReviews"] = inactive_reviews
    return copy


DISPATCH_NAMES = {
    "GameVariant", "GetGameTitle", "CampaignTitle", "gameTitle", "isMultiplayer", "IsMultiplayerMode",
    "GAME_JK2", "GAME_JK3", "TITLE_UNSET", "JK2SP", "JK2MP", "JK3SP", "JK3MP",
}


def sharing_impacts(register, results):
    return reconcile.sharing_impacts(_groups(register), results, DISPATCH_NAMES)


def invalidate_sharing(register, results):
    affected = sharing_impacts(register, results)
    previous = []
    for _, link in mappings(register):
        for i, target in enumerate(link["jkx"], 1):
            if (link["id"], i) in affected and target.get("sharing", "pending") != "pending":
                previous.append(dict(block=link["id"], target=i, symbol=target["symbol"], review=target["sharing"]))
                target["sharing"] = "pending"
    return previous


def accept(register, report, identity, notes, evidence):
    if not notes or not notes.strip() or not evidence or "#" not in evidence:
        raise ValueError("Reconciliation requires --notes and --evidence with a heading")
    links = {link["id"]: link for _, link in mappings(register)}
    if identity not in links:
        raise ValueError(f"Unknown mapping {identity}")
    link = links[identity]
    entries = report["results"][identity]
    if any(e["status"] not in OK | {"modified"} for e in entries):
        raise ValueError("Rebind missing, ambiguous or extracted targets before review")
    for target, entry in zip(link["jkx"], entries, strict=True):
        validate_target(identity, target, entry["current"])
    changed = [i for i in report["affected"] if i["chain"][0] == identity]
    link.setdefault("history", []).append(dict(notes=notes, evidence=evidence, impacts=changed,
                                               previous=[t["descriptor"] for t in link["jkx"]]))
    previous = invalidate_sharing(register, {identity: entries})
    if previous:
        link["history"][-1]["previousSharing"] = previous
    for target, entry in zip(link["jkx"], entries, strict=True):
        target["descriptor"] = entry["current"]


def require_bindings(register):
    for parent in register["responsibilities"]:
        for variant, row in parent["variants"].items():
            positive = [axis for axis, value in row["reconciliation"].items()
                        if isinstance(value, dict) and value["result"] not in {"excluded", "missing", "blocked", "inactive"}]
            if not positive:
                continue
            links = [link for link in parent.get("blockMap", [])
                     if variant[:3] in link and link["mode"] == variant[3:]
                     and variant in link.get("variants", [variant])]
            mapped = {s["symbol"] for link in links for s in link[variant[:3]]}
            if not set(row["source"]) <= mapped:
                raise ValueError(f"Positive review lacks source blocks for {parent['id']}/{variant}")


def prepare(sm, register, index):
    from sourcemap_candidates import generate
    require_bindings(register)
    report = check(register, index)
    current = effective(register, report)
    current["_candidates"] = generate(sm, current, index)
    return current


def unmapped_review(row):
    if row.get("owner"):
        return "pending"
    review = row["reconciliation"]
    if "pending" in review.values() or not set(row["status"].values()) <= {"missing", "blocked", "inactive"}:
        return "pending"
    if "blocked" in row["status"].values():
        return "blocked"
    if set(row["status"].values()) == {"inactive"}:
        return "inactive"
    return "missing"


def summary(register):
    if "_candidates" not in register:
        return []
    from collections import Counter
    report, candidates = register["_blocks"], register["_candidates"]
    endpoints = [entry for group in report["results"].values() for entry in group]
    counts = Counter(entry["status"] for entry in endpoints)
    controls = Counter()
    for _, link in mappings(register):
        controls["whole function" if all(not e["descriptor"]["context"] for e in link["jkx"])
                 else "partial function"] += 1
        controls[link["relationship"]] += 1
    locations = candidates["locations"]
    axes = {(i["variant"], i["id"], a) for i in report["affected"] for a in i["axes"]}
    lines = ["## Semantic blocks", "",
             f'{len(report["results"])} explicit mappings · {controls["whole function"]} whole function · '
             f'{controls["partial function"]} partial function · {controls["common"]} common · '
             f'{controls["specialized"]} specialized.', "",
             f'{len(locations):,} indexed symbols · {sum(len(x["blocks"]) for x in locations.values()):,} '
             'syntactic selections including function bodies. These are unreviewed working-reference and JKX candidates.',
             "", " | ".join(f"{counts[s]} {s}" for s in ("unchanged", "relocated", "modified", "extracted",
                                                          "ambiguous", "missing", "unavailable")),
             "", f"{len(axes)} invalidated review axes across "
             f'{len({key for _, key, _ in axes})} responsibilities. Prior evidence stays in the register.', "",
             "| Variant | Explicit | Owner candidate | Ambiguous | Unmapped | Excluded |",
             "|---|---:|---:|---:|---:|---:|"]
    for variant, stats in sorted(candidates["summary"].items()):
        lines.append("| " + variant + " | " + " | ".join(str(stats[k]) for k in
                     ("explicit", "candidate", "ambiguous", "unmapped", "excluded")) + " |")
    lines += ["", "Each row counts responsibilities once. An explicit range can cover only part of one decision. "
              "Candidates include owner-only suggestions. No candidate changes implementation or review scores.", ""]
    lines += ["### Unmapped review", "",
              "The four columns partition the unmapped total above. Pending means at least one axis still needs "
              "review. Reviewed rows with any blocked outcome count once under blocked. Mixed missing and inactive rows count under missing. "
              "No unmapped row earns implementation credit.", "",
              "| Variant | Reviewed missing | Reviewed blocked | Retail inactive | Pending |", "|---|---:|---:|---:|---:|"]
    for variant in sorted(candidates["summary"]):
        counts = Counter(row["review"] for row in candidates["rows"]
                         if row["variant"] == variant and row["state"] == "unmapped")
        lines.append(f'| {variant} | {counts["missing"]} | {counts["blocked"]} | {counts["inactive"]} | {counts["pending"]} |')
    lines.append("")
    lines.extend(pending_lines(report['affected'], focused=bool(report.get("focused"))))
    return lines + [""]


def pending_lines(affected, *, focused=False):
    """Keep transitive paths in the local report while identifying each root here."""
    lines = []
    indirect = sum(len(item["chain"]) > 1 for item in affected)
    if indirect:
        path = "blocks-focused.json" if focused else "blocks.json"
        lines.extend([f"{indirect:,} dependent paths are listed in `.tmp/sourcemap/{path}`. "
                      "The direct findings follow.", ""])
    for item in affected:
        if len(item["chain"]) > 1:
            continue
        lines.append(f'- {item["variant"]} {item["id"]} · pending {", ".join(item["axes"])} '
                     f'via {" → ".join(item["chain"])} · runtime requalification required')
    return lines
