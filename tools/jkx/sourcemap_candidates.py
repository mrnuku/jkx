# Copyright (C) 2026 JKX
"""Discover syntax candidates across all registered variants, without review credit."""
from collections import Counter, defaultdict
import hashlib
import json
from pathlib import Path
import re

import gameplay_inventory as inv
import sourcemap_blocks as blocks

KINDS = {"if_statement", "case_statement", "switch_statement", "while_statement",
         "for_statement", "do_statement", "conditional_expression", "else_clause"}
WORDS = re.compile(rb"[A-Za-z_]\w*")
STOP = set("if else int float const return break case continue void bool double true false NULL this for while".split())


def scan(path, wanted):
    data = Path(path).read_bytes()
    digest = hashlib.sha256(data + repr(sorted(wanted)).encode() + Path(__file__).read_bytes() + Path(inv.__file__).read_bytes()).hexdigest()
    dest = blocks.OUT / "syntax" / (digest + ".json")
    if dest.exists():
        return json.loads(dest.read_text(encoding="utf8"))
    parser, query = (inv.C_PARSER, inv.C_QUERY) if path.lower().endswith(".c") else (inv.PARSER, inv.QUERY)
    if path.lower().endswith("/ai_main.c"):
        data = inv.charged_jump_source(data)
    tree = parser.parse(data)
    captures = inv.QueryCursor(query).captures(tree.root_node)
    result = {}
    for fn in captures.get("function", []):
        decl = fn.child_by_field_name("declarator")
        body = fn.child_by_field_name("body")
        if not decl or not body:
            continue
        line = decl.start_point.row + 1
        if line not in wanted:
            continue
        selected = []
        todo = [body]
        while todo:
            node = todo.pop()
            todo.extend(reversed(node.named_children))
            if node != body and node.type not in KINDS:
                continue
            fp = inv.fingerprint(node)
            selected.append(dict(kind="function" if node == body else node.type,
                                 line=node.start_point.row + 1, end=node.end_point.row + 1,
                                 tokens=fp["tokens"], shape=fp["numericShape"],
                                 terms=sorted({w.decode() for w in WORDS.findall(node.text) if len(w) > 2} - STOP),
                                 parsed=fp["parsed"]))
        result[str(line)] = selected
    dest.parent.mkdir(parents=True, exist_ok=True)
    dest.write_text(json.dumps(result), encoding="utf8")
    return result


def rank(source, targets):
    terms = set(source["terms"])
    def score(block):
        if block["kind"] != source["kind"]:
            return 0
        if source["tokens"] == block["tokens"]:
            return 3
        if source["shape"] == block["shape"]:
            return 2
        common = terms.intersection(block["terms"])
        return len(common) / len(terms.union(block["terms"])) if len(common) >= 2 else 0
    return sorted(((s, i) for i, t in enumerate(targets) if (s := score(t)) >= 0.18), reverse=True)[:3]


def generate(sm, register, index):
    locations = {}
    wanted = defaultdict(set)
    rows = []
    reviews = {}
    for parent in register["responsibilities"]:
        for v, record in parent["variants"].items():
            sources = [sm.retail_root(v, name) + name for name in record.get("source", [])]
            owner = record.get("owner")
            reviews[parent["id"], v] = record
            explicit = [m["id"] for m in parent.get("blockMap", []) if v[:3] in m and v.endswith(m["mode"])
                        and v in m.get("variants", [v])]
            for symbol in sources + ([owner] if owner else []):
                path, line, _ = sm.resolve(index, symbol)
                locations[symbol] = dict(file=path, line=line)
                wanted[path].add(line)
            # Locations are shared across decisions. Only the candidate row has a semantic parent.
            rows.append(dict(**blocks.names(parent), id=parent["id"], variant=v, sources=sources, owner=owner, explicit=explicit,
                             excluded="excluded" in record))
    syntax = {path: scan(path, lines) for path, lines in sorted(wanted.items())}
    for location in locations.values():
        location["blocks"] = syntax[location["file"]].get(str(location["line"]), [])
    summary = defaultdict(Counter)
    pairs = Counter()
    for row in rows:
        owner = locations.get(row["owner"], {})
        targets = owner.get("blocks", [])
        suggestions = []
        for name in row["sources"]:
            for i, source in enumerate(locations[name]["blocks"]):
                matches = rank(source, targets)
                if matches:
                    suggestions.append(dict(symbol=name, block=i, targets=matches))
        row["matches"] = suggestions
        tied = any(len(s["targets"]) > 1 and s["targets"][0][0] == s["targets"][1][0] for s in suggestions)
        status = ("excluded" if row["excluded"] else "explicit" if row["explicit"] else
                  "unmapped" if not targets else "ambiguous" if tied else "candidate")
        row["state"] = status
        if status == "unmapped":
            row["review"] = blocks.unmapped_review(reviews[row["id"], row["variant"]])
        summary[row["variant"]][status] += 1
    lookup = {(r["id"], r["variant"]): r for r in rows}
    for row in rows:
        if not row["variant"].startswith("jk2"):
            continue
        peer = lookup[row["id"], "jk3" + row["variant"][3:]]
        by_name = defaultdict(list)
        for key in peer["sources"]:
            by_name[key.split(":")[-1]].append(key)
        row["comparisons"] = []
        for key in row["sources"]:
            other = by_name[key.split(":")[-1]]
            if len(other) != 1:
                continue
            for i, source in enumerate(locations[key]["blocks"]):
                ranked = rank(source, locations[other[0]]["blocks"])
                if ranked:
                    score = ranked[0][0]
                    kind = ("ambiguous" if len(ranked) > 1 and ranked[1][0] == score else
                            "same tokens" if score == 3 else "numeric" if score == 2 else "different")
                    row["comparisons"].append([key, i, other[0], ranked, kind])
                    pairs[kind] += 1
    for loc in locations.values():
        for block in loc["blocks"]:
            del block["terms"]
    result = dict(rows=rows, locations=locations, summary=summary, pairs=pairs)
    blocks.write_local("candidates.json", result)
    return result
