# Copyright (C) 2026 JKX
"""Audit literal JKX includes in all preprocessor branches, independent of build mode."""
from __future__ import annotations

import argparse
import json
from pathlib import Path
import posixpath
import re
import sys

from sourcemap_ownership import ROOT as JKX, SCOPES, physical as scope

ROOT = Path(__file__).resolve().parents[2]
BASELINE = Path(__file__).with_name("ownership_imports.txt")
VARIANTS = frozenset(("jk2sp", "jk2mp", "jk3sp", "jk3mp"))
PARTICIPANTS = {name: frozenset(v for v in VARIANTS if name == "common" or name in v)
                for name in SCOPES}


def relation(source, target):
    """Classify placement only. A narrow import can be a valid runtime dispatch."""
    consumer, provider = PARTICIPANTS[source], PARTICIPANTS[target]
    if consumer <= provider:
        return "compatible"
    if provider < consumer:
        return "narrower"
    return "overlap" if consumer & provider else "disjoint"


def review_edges(report):
    return sorted({f"{edge['relation']} {edge['source'][len(JKX):]} -> {edge['target'][len(JKX):]}"
                   for edge in report["edges"] if edge["relation"] != "compatible"})


def violations(report, baseline):
    rows = set(review_edges(report))
    expected = set(baseline)
    return ([f"Review new dependency: {item}" for item in sorted(rows - expected)] +
            [f"Remove retired dependency: {item}" for item in sorted(expected - rows)] +
            [f"Unresolved include: {item}" for item in report["unresolved"]] +
            [f"File cycle: {item}" for item in report["cycles"]])


SUFFIXES = {".c", ".cc", ".cpp", ".cxx", ".h", ".hpp", ".hxx", ".inc", ".inl"}
# Only the project include roots that can reach src/game/jkx are relevant.
INCLUDE_ROOTS = ("", "src", "src/game")
TOKENS = re.compile(
    r'R"(?P<tag>[^\s()\\]{0,16})\(.*?\)(?P=tag)"|"(?:\\.|[^"\\\n])*"|'
    r"'(?:\\.|[^'\\\n])*'|(?P<comment>//[^\n]*|/\*.*?\*/)", re.DOTALL
)
DIRECTIVE = re.compile(r'^\s*#\s*include\b\s*(?:"([^"]+)"|<([^>]+)>|(.*))')


def directives(text: str):
    """Keep original line numbers while ignoring comments and multiline string data."""
    def clean(match):
        if match["comment"] is not None or match["tag"] is not None:
            return " " + "\n" * match[0].count("\n")
        return match[0]

    line = 1
    for content in re.split(r"(?<!\\)\n", TOKENS.sub(clean, text)):
        spans = content.count("\n") + 1
        content = content.replace("\\\n", "")
        match = DIRECTIVE.match(content)
        if match:
            yield line, match.groups()
        line += spans


def cycles(graph: dict[str, set[str]]) -> list[list[str]]:
    """Return strongly connected components containing a cycle, including self-imports."""
    index = {}
    low = {}
    stack = []
    active = set()
    result = []

    def visit(node):
        index[node] = low[node] = len(index)
        stack.append(node)
        active.add(node)
        for target in sorted(graph[node]):
            if target not in index:
                visit(target)
                low[node] = min(low[node], low[target])
            elif target in active:
                low[node] = min(low[node], index[target])
        if low[node] == index[node]:
            component = []
            while True:
                member = stack.pop()
                active.remove(member)
                component.append(member)
                if member == node:
                    break
            if len(component) > 1 or node in graph[node]:
                result.append(sorted(component))

    for node in graph:
        if node not in index:
            visit(node)
    return sorted(result)


def audit(root: Path = ROOT) -> dict:
    directory = root / JKX
    files = sorted(path.relative_to(root).as_posix() for path in directory.rglob("*")
                   if path.suffix.lower() in SUFFIXES and path.is_file())
    if not files:
        raise ValueError(f"No JKX sources under {directory}")
    graph = {path: set() for path in files}
    scopes = {name: 0 for name in SCOPES}
    dependencies = {name: set() for name in SCOPES}
    edges = []
    unresolved = []
    for source in files:
        owner = scope(source)
        scopes[owner] += 1
        local = (posixpath.dirname(source), *INCLUDE_ROOTS)
        for line, (quoted, angled, macro) in directives((root / source).read_text(encoding="utf-8-sig")):
            name = quoted or angled or macro
            detail = dict(source=source, line=line, include=name)
            if macro is not None:
                unresolved.append(detail)
                continue
            for base in local if quoted else INCLUDE_ROOTS:
                target = posixpath.normpath(posixpath.join(base, name.replace("\\", "/")))
                if target in graph:
                    provider = scope(target)
                    edges.append(dict(detail, target=target, sourceScope=owner, targetScope=provider,
                                      relation=relation(owner, provider)))
                    graph[source].add(target)
                    if owner != provider:
                        dependencies[owner].add(provider)
                    break
                if not target.startswith(JKX) and (root / target).is_file():
                    # The include resolved to SDK or other external code.
                    break
            else:
                if quoted or name.startswith(("jkx/", "game/jkx/", JKX)):
                    unresolved.append(detail)
    return dict(files=len(files), scopes=scopes, edges=edges, unresolved=unresolved,
                cycles=cycles(graph), scopeCycles=cycles(dependencies))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=ROOT)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--check", action="store_true")
    mode.add_argument("--list-review", action="store_true")
    args = parser.parse_args()
    report = audit(args.root)
    if args.check:
        errors = violations(report, BASELINE.read_text(encoding="utf-8").splitlines())
        if errors:
            raise SystemExit("\n".join(errors))
        print(f"{report['files']} files, {len(report['edges'])} imports, {len(review_edges(report))} review pairs")
    elif args.list_review:
        print("\n".join(review_edges(report)))
    else:
        json.dump(report, sys.stdout, indent=2)
        print()
