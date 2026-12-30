# Copyright (C) 2026 JKX
"""Compare existing mapvalidator --logic reports. No archives or game files are opened."""
import argparse
from collections import Counter, defaultdict
import csv
import hashlib
import json
from pathlib import Path
import re
import sys

from mapvalidator import LOGIC_HEADER, MAP_LIST, STATUSES, map_rows


PROVEN = {"matched", "builtin"}
FAILURES = {"missing", "unsupported", "external"}
CALLS = {"affect", "use", "rebind"}
CALL_SITE = re.compile(r"((?:skip_runner|anger|use)_\d+)((?:_run_\d+)*:\d+)")
CALLBACK = re.compile(r"((?:jk3::)?icarus_)((?:skip_runner|anger|use)_\d+)((?:_run_\d+)*)")


def responsibility(field):
    if field in CALLS or field in {"unmapped_affect", "reachability"}:
        return "ICARUS dispatch", "Trace receiver identity, activation order and lifetime with d_icarus 2"
    if field in {"npc", "scripted_npc", "spawner", "cast_owner", "cast_profile", "def_spawn_actor",
                 "spawn_on_start", "spawn_actor_alias", "spawn_count", "source_script_targetname", "source_targetname"}:
        return "NPC conversion", "Check the source NPC, exported spawner, child alias and actor declaration"
    if field.endswith("script") or field.startswith(("scriptName_", "parm")) or field in {"runner", "unmapped_program"}:
        return "Campaign bindings", "Compare the BSP field, owner spawnargs and linked script entry"
    return "World entities", "Check trigger flags, mover keys and all target destinations against the BSP"


def read_index(root, mode, catalog):
    summary = json.loads((root / "summary.json").read_text(encoding="utf-8"))
    index = {}
    for row in summary["maps"]:
        name = row["name"]
        if name in index or name not in catalog or "error" in row:
            raise ValueError(f"{root}: duplicate, unexpected or failed map {name}: {row.get('error', '')}")
        if mode and summary["inputs"][name.split("/")[0]]["mode"] != mode:
            raise ValueError(f"{root}: expected {mode} input for {name}")
        if row["report"] != name + ".tsv" or not re.fullmatch("[0-9a-f]{8}", row["crc"]):
            raise ValueError(f"{root}: malformed source identity for {name}")
        index[name] = row
    missing = catalog - index.keys()
    if missing:
        raise ValueError(f"{root}: missing maps {', '.join(sorted(missing))}")
    return index


def records(root, entry):
    path = root / entry["report"]
    counts = Counter()
    rows = Counter()
    with path.open(encoding="utf-8", errors="replace", newline="") as stream:
        data = csv.reader(stream, delimiter="\t", quoting=csv.QUOTE_NONE)
        if next(data, None) != LOGIC_HEADER:
            raise ValueError(f"{path}: invalid header")
        for row in data:
            title, stem, entity, cls, flags, field, expected, owner, binding, status, severity, reason = row
            if (f"{title}/{stem}" != entry["name"] or status not in STATUSES or not field or int(entity) < -1):
                raise ValueError(f"{path}:{data.line_num}: invalid record")
            counts[status] += 1
            # A generated owner can change during conversion. Only calls have a
            # source location in binding. Repeated calls without one still count.
            identity = (int(entity), cls, flags, field, expected, binding if field in CALLS else "")
            rows[identity, status, reason, owner, binding, severity] += 1
    if counts != Counter(entry["status"]):
        raise ValueError(f"{path}: status counts disagree with summary.json")
    return rows


def generated_groups(rows):
    """Match only complete, unambiguous groups of literal calls, never single offsets across unrelated roles."""
    calls = defaultdict(Counter)
    anchors = defaultdict(set)
    for (key, status, _, _, binding, _), count in rows.items():
        entity, cls, flags, field, expected, _ = key
        if field in {"use", "affect"} and entity == -1:
            site = CALL_SITE.fullmatch(binding)
            if site:
                calls[site[1]][field, expected, site[2]] += count
        elif entity >= 0 and field in {"usescript", "angerscript"} and status == "matched":
            callback = CALLBACK.fullmatch(binding)
            if callback and not callback[3] and expected:
                anchors[callback[2]].add((entity, cls, flags, field, expected))
    signatures = defaultdict(list)
    for stem, group in calls.items():
        role = stem.rsplit("_", 1)[0]
        signatures[role, tuple(sorted(group.items()))].append(stem)
    return signatures, anchors, calls


def renumbered(old, new):
    # Skip indices are allocated after the map's other receivers. Actor
    # callbacks are named for the first entity sharing the source program.
    before, owners, old_calls = generated_groups(old)
    after, current, new_calls = generated_groups(new)
    names = {}
    for signature, sources in before.items():
        targets = after.get(signature, ())
        if len(sources) != 1 or len(targets) != 1:
            continue
        source, target = sources[0], targets[0]
        if source == target:
            continue
        if signature[0] != "skip_runner" and (not owners[source] or not owners[source] <= current[target]):
            continue
        names[source] = target
    # A new receiver can shift several consecutive skip indices at once.
    # Reuse an occupied number only if its other group also moves uniquely.
    while names:
        destinations = set(names.values())
        conflicts = [source for source, target in names.items()
                     if (source in new_calls and source not in destinations)
                     or (target in old_calls and target not in names)]
        if not conflicts:
            break
        for source in conflicts:
            del names[source]
    return names


def projections(rows, names=None):
    by_id = defaultdict(Counter)
    for (key, status, *_), count in rows.items():
        if names and key[0] == -1:
            if key[3] in {"use", "affect"}:
                site = CALL_SITE.fullmatch(key[5])
                if site and site[1] in names:
                    key = (*key[:5], names[site[1]] + site[2])
            elif key[3] == "rebind":
                callback = CALLBACK.fullmatch(key[4])
                if callback and callback[2] in names:
                    key = (*key[:4], callback[1] + names[callback[2]] + callback[3], key[5])
        by_id[key][status] += count
    return by_id


def changes(old, new):
    """Cancel exact matches first. A new success elsewhere cannot conceal a lost one."""
    represented = {k[0] for k, s in new.items() if k[3] == "scripted_npc" and s["matched"]}
    for key in sorted(old.keys() | new.keys()):
        before, after = old.get(key, Counter()), new.get(key, Counter())
        gone, added = before - after, after - before
        # Successful unmapped_program rows are conditional inventory probes.
        # They cease to exist when the actual NPC is represented.
        if key[3] == "unmapped_program" and key[0] in represented:
            gone.pop("matched", None)
        # A downgrade to a hard failure is counted once, under new-failure.
        replacements = sum(added[k] for k in PROVEN | FAILURES)
        for status in sorted(gone):
            if status in PROVEN:
                # Built-in implementations may replace translated callbacks.
                replaced = min(gone[status], replacements)
                replacements -= replaced
                loss = gone[status] - replaced
                if loss:
                    yield "lost-proof", key, status, loss
        for status in sorted(added.keys() & FAILURES):
            yield "new-failure", key, status, added[status]


def load_exceptions(path):
    if not path:
        return {}
    result = {}
    for entry in json.loads(path.read_text(encoding="utf-8")):
        digest = entry["id"]
        if digest in result or not all(isinstance(entry[k], str) and entry[k].strip()
                                       for k in ("reason", "owner", "check")):
            raise ValueError(f"Duplicate or incomplete exception {digest}")
        result[digest] = entry
    return result


def compare(baseline, packs, loose, output, exceptions=None, *, catalog=None):
    if catalog is None:
        catalog = {row.name for row in map_rows(MAP_LIST.read_text(encoding="ascii"))}
    roots = {"baseline": baseline, "packs": packs, "loose": loose}
    if output.resolve() in {root.resolve() for root in roots.values()}:
        raise ValueError("Comparison output must not overwrite an input report")
    indices = {k: read_index(root, None if k == "baseline" else k, catalog) for k, root in roots.items()}
    approvals = load_exceptions(exceptions)
    problems, differences, groups, renames = [], [], Counter(), []
    changes_by_field = Counter()
    output.mkdir(parents=True, exist_ok=True)
    with (output / "findings.tsv").open("w", encoding="utf-8", newline="") as stream:
        findings = csv.writer(stream, delimiter="\t", lineterminator="\n")
        findings.writerow(["export", "map", "entity", "class", "flags", "field", "expected", "owner", "binding",
                           "status", "reason", "count", "review_owner", "check"])
        for name in sorted(catalog):
            entries = {k: index[name] for k, index in indices.items()}
            if len({(e["parent"], e["member"], e["crc"]) for e in entries.values()}) != 1:
                raise ValueError(f"{name}: source BSP changed, establish a comparable baseline")
            rows = {k: records(root, entries[k]) for k, root in roots.items()}
            for mode, other in (("packs", "loose"), ("loose", "packs")):
                if entries["baseline"]["linked"] and not entries[mode]["linked"]:
                    raise ValueError(f"{name}: {mode} lost its linked map script")
                if entries[mode]["linked"] != entries[other]["linked"]:
                    raise ValueError(f"{name}: packed and loose script presence differs")
                for (key, status, reason, owner, binding, severity), count in sorted(rows[mode].items()):
                    if status in PROVEN or status == "excluded":
                        continue
                    groups[mode, key[3], status, reason] += count
                    findings.writerow([mode, name, *key[:5], owner, binding, status, reason, count,
                                       *responsibility(key[3])])
                for record, count in sorted((rows[mode] - rows[other]).items()):
                    differences.append(dict(map=name, export=mode, record=record, count=count))
                names = renumbered(rows["baseline"], rows[mode])
                if names:
                    renames.append(dict(map=name, export=mode, stems=names))
                old = projections(rows["baseline"], names)
                new = projections(rows[mode])
                for key in sorted(old.keys() | new.keys()):
                    before, after = old.get(key, Counter()), new.get(key, Counter())
                    for status in before.keys() | after.keys():
                        changes_by_field[mode, key[3], status] += after[status] - before[status]
                for kind, key, status, count in changes(old, new):
                    change = dict(map=name, export=mode, crc=entries[mode]["crc"], kind=kind, identity=key,
                                  before=old.get(key, {}), after=new.get(key, {}), status=status, count=count)
                    digest = hashlib.sha256(json.dumps(change, sort_keys=True).encode()).hexdigest()
                    change.update(id=digest, exception=approvals.pop(digest, None))
                    problems.append(change)
    if approvals:
        raise ValueError(f"Unused exceptions: {', '.join(sorted(approvals))}")
    failures = sum(row["count"] for row in problems if not row["exception"])
    mismatches = sum(row["count"] for row in differences)
    result = dict(maps=len(catalog), unexplained=failures, disagreements=mismatches, regressions=problems,
                  differences=differences, renumbered=renames)
    (output / "summary.json").write_text(json.dumps(result, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    lines = ["# ICARUS export comparison", "",
             f"{len(catalog)} maps. {failures} unexplained regression rows across both exports. "
             f"{mismatches} unmatched packed or loose rows.", "",
             f"{sum(len(x['stems']) for x in renames)} generated callback renumberings across both exports. "
             "Matching retains the exact call offsets, nested RUN paths, targets and occurrence counts.", "",
             "See [remaining findings](findings.tsv) and [exact differences](summary.json). "
             "A static match does not establish runtime behavior.", "",
             "| Export | Field | Status | Change from baseline |", "|---|---|---|---:|"]
    for (mode, field, status), delta in sorted(changes_by_field.items()):
        if delta:
            lines.append(f"| {mode} | {field} | {status} | {delta:+d} |")
    lines += ["", "| Export | Field | Status | Reason | Rows | Owner | Check |", "|---|---|---|---|---:|---|---|"]
    for (mode, field, status, reason), count in sorted(groups.items()):
        owner, check = responsibility(field)
        lines.append(f"| {mode} | {field} | {status} | {reason} | {count} | {owner} | {check} |")
    (output / "report.md").write_text("\n".join(lines) + "\n", encoding="utf-8")
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ("baseline", "packs", "loose", "output"):
        parser.add_argument("--" + key, type=Path, required=True, help="Logic report directory")
    parser.add_argument("--exceptions", type=Path,
                        help="JSON list with exact regression id from summary.json and owner, reason, check")
    args = parser.parse_args()
    try:
        result = compare(**vars(args))
    except (OSError, ValueError, KeyError, TypeError, csv.Error) as exc:
        parser.error(str(exc))
    print(f"{result['maps']} maps, {result['unexplained']} unexplained, "
          f"{result['disagreements']} packed/loose differences. See {args.output / 'report.md'}")
    return int(bool(result["unexplained"] or result["disagreements"]))


if __name__ == "__main__":
    sys.exit(main())
