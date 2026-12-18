"""Start with dedicated JKX functions. Keep discovery independent of gameplay scoring."""
from collections import Counter, defaultdict
from concurrent.futures import ThreadPoolExecutor
from hashlib import sha256
import re
import subprocess

PREFIX = "src/game/jkx/"


def blame(path):
    data = subprocess.check_output(["git", "blame", "-w", "--incremental", "HEAD", "--", path])
    lines = {}
    for match in re.finditer(rb"^([0-9a-f]{40}) \d+ (\d+) (\d+)$", data, re.M):
        commit, first, size = match.groups()
        for line in range(int(first), int(first) + int(size)):
            lines[line] = commit.decode()
    return path, lines


def provenance(rows):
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


def add_leads(rows):
    """Provide leads from known callers and shared edits. Never propagate their variants as facts."""
    commits = defaultdict(set)
    callees = defaultdict(set)
    for symbol, row in rows.items():
        if row["links"] or row["decisions"]:
            commits[next(iter(row["lineCommits"]))].add(symbol)
        for caller in row["callers"]:
            callees[caller].add(symbol)
    for symbol, row in rows.items():
        if row["links"] or row["decisions"]:
            continue
        neighbors = set(row["callers"]) | callees[symbol]
        row["linkedNeighbors"] = sorted(n for n in neighbors if n in rows
                                        and (rows[n]["links"] or rows[n]["decisions"]))
        peers = commits[next(iter(row["lineCommits"]))]
        # A mass move or formatting pass is poor evidence of a shared decision.
        row["historyPeers"] = sorted(peers) if len(peers) <= 12 else []


def digest(sm, row):
    body = sm.source_lines(row["file"])[row["line"] - 1:row["end"]]
    return sha256("\n".join(body).encode()).hexdigest()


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
    for review in register.get("reverseDiscovery", []):
        target = review["target"]
        key = review["responsibility"]
        variants = review["variants"]
        label = f"Invalid reverse discovery {target} -> {key}"
        sm.require(target in rows and isinstance(variants, list) and variants
                   and all(v in sm.ROOTS for v in variants)
                   and re.fullmatch("[0-9a-f]{9,40}", review["commit"])
                   and review["caller"].strip() and review["decision"].strip()
                   and key.partition(".")[0] in sm.AREAS and key.partition(".")[2], label)
        sm.resolve(index, target)
        proposed = review.get("proposal", False)
        sm.require(isinstance(proposed, bool) and proposed == (key not in parents), label)
        for variant in variants:
            identity = target, key, variant
            sm.require(identity not in seen and (proposed or "excluded" not in parents[key]["variants"][variant]), label)
            seen.add(identity)
        current = digest(sm, rows[target])
        sm.require(review["digest"] == current, f"Recheck changed JKX decision {target}")
        rows[target]["decisions"].append(review)
    return rows


def summary(sm, rows, detailed=False):
    if not rows:
        return []
    linked = sum(bool(r["links"]) for r in rows.values())
    reviewed = sum(bool(r["decisions"]) for r in rows.values())
    both = sum(bool(r["decisions"] and r["links"]) for r in rows.values())
    lines = ["## JKX reverse discovery", "",
             f"Of {len(rows):,} indexed functions under `src/game/jkx/`, {linked:,} have an owner or block link. "
             f"Reverse review covers {reviewed:,} functions, including {reviewed - both:,} without those links. "
             f"{len(rows) - linked - reviewed + both:,} have neither. A function can contain several decisions. "
             "These figures describe traceability only.", "",
             "| Variant | Linked functions | Reverse reviewed functions | Registered decisions | Proposed decisions |",
             "|---|---:|---:|---:|---:|"]
    for variant in sm.ROOTS:
        linked = sum(variant in r["links"] for r in rows.values())
        reviews = [d for r in rows.values() for d in r["decisions"] if variant in d["variants"]]
        functions = {d["target"] for d in reviews}
        keys = {d["responsibility"] for d in reviews}
        proposals = {d["responsibility"] for d in reviews if d.get("proposal")}
        lines.append(f"| {variant.upper()} | {linked} | {len(functions)} | {len(keys - proposals)} | {len(proposals)} |")
    lines.extend(["", "Run `--discover-jkx` for the local function inventory, Git line attribution and caller leads. "
                    "Only explicit review records identify JKX policy. Links, file locations and lexical calls do not "
                    "establish ownership or behavior. Unlisted variants remain unassessed by this pass.", ""])
    reviews = [d for row in rows.values() for d in row["decisions"]]
    proposed = sorted({d["responsibility"] for d in reviews if d.get("proposal")})
    if proposed:
        lines.extend(["Pending JKX-first proposals outside the scored register include "
                      + ", ".join(f"`{key}`" for key in proposed) + ".", ""])
    if detailed:
        for item in sorted(reviews, key=lambda d: (d["responsibility"], d["target"])):
            row = rows[item["target"]]
            lines.extend([f"- **{item['responsibility']}** ({', '.join(item['variants'])}) · "
                          f"[`{item['target'].partition(':')[2]}`](../../{row['file']}#L{row['line']}) · "
                          f"`{item['commit']}` · {item['caller']}. {item['decision']}"])
        lines.append("")
    return lines


def queue(rows):
    lines = ["# JKX reverse discovery", "",
             "Check the live caller and dispatch before assigning responsibility. Line attribution is historical "
             "context. Caller hints use unique short names among dedicated functions only.", ""]
    for target, row in sorted(rows.items()):
        if row["links"] or row["decisions"]:
            continue
        commit = next(iter(row["lineCommits"]))
        hints = row["linkedNeighbors"] or row["historyPeers"] or sorted(set(row["callers"]))
        reason = "linked call" if row["linkedNeighbors"] else "history" if row["historyPeers"] else "caller"
        lead = f"{reason} · {', '.join(hints[:4])}" if hints else "check registrations and virtual callers"
        lines.append(f"- `{target}` L{row['line']}–{row['end']} · {commit[:12]} · {lead}")
    return "\n".join(lines) + "\n"
