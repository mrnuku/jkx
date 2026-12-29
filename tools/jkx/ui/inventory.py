# Copyright (C) 2026 JKX
"""List JKX retained elements and native drawing candidates without reading retail assets."""
from collections import Counter, defaultdict
import argparse
import json
from pathlib import Path
import re


ROOT = Path(__file__).resolve().parents[3]
OUTPUT = ROOT / ".tmp/jkx/ui/inventory.json"
SIMPLE = re.compile(r"(?:^|_)(?:line|border|arrow|tick|bar|scrollbar|blendbox|buttonback)(?:_|$)")
ART = re.compile(r"(?:^|_)(?:portrait|levelshot|logo|icon|datapad\d*|planet)(?:_|$)")


# See the RU10 artwork audit. These names also match SIMPLE, but the
# luminous sprites, recessed buttons and animated layers require their art.
REVIEWED_ART = {
    "q4-decl/jk3/hud/radar/arrow_w",
    *(f"q4-decl/{bank}/scrollbar_thumb" for bank in
      ("jk2/controls", "jk2/player_setup", "jk3/controls", "jk3/saber_menu")),
    *(f"{bank}/dp_arrow_{state}" for bank in ("textures/jk2/gfx/menus", "q4-decl/jk3/classic")
      for state in ("l", "lon", "r", "ron")),
    *(f"q4-decl/{bank}/menu_{name}" for bank in ("jk2/hud/player", "jk3/hud/player", "jk3/saber_menu")
      for name in ("blendbox", "buttonback")),
}


def image_kind(name):
    leaf = Path(name).stem.lower()
    if name.lower().endswith((".roq", ".bik")):
        return "movie"
    if leaf == "_white" or SIMPLE.search(leaf):
        return "simple-candidate"
    if ART.search(leaf):
        return "art-candidate"
    return "review"


def image_sources(expr):
    # A select's condition can include strings that are not material names.
    if isinstance(expr, str):
        if expr:
            yield "literal", expr
    elif isinstance(expr, dict) and "state" in expr:
        yield "state", expr["state"]
    elif isinstance(expr, dict) and expr.get("op") == "select":
        for value in expr["args"][1:]:
            yield from image_sources(value)
    else:
        yield "expression", json.dumps(expr, sort_keys=True)


def nodes(node):
    yield node
    for child in node.get("children", []):
        yield from nodes(child)


def elements(page):
    bindings = defaultdict(list)
    for binding in page.get("bindings", []):
        if binding["property"] in ("text", "image"):
            bindings[binding["node"]].append(binding)
    for node in nodes(page["root"]):
        key, kind = node["id"], node["type"]
        row = dict(id=key, type=kind)
        if "control" in node:
            row["event"] = node["control"].get("event")
        if kind in ("text", "image"):
            row["initial"] = node["properties"][kind]["value"]
            row["bindings"] = [b["id"] for b in bindings[key]]
        if kind == "image":
            sources = set(image_sources(row["initial"]))
            for binding in bindings[key]:
                sources.update(image_sources(binding["value"]))
            row["sources"] = [dict(origin=k, value=v, category=image_kind(v) if k == "literal" else "dynamic")
                              for k, v in sorted(sources)]
        yield row


# Lexical candidates only. Keep SDK handoffs and helpers separate from actual renderer calls.
DECLARATION = re.compile(r"\b(?:void|int|float|bool)\s+(?:\w+::)*$")
CALL = re.compile(
    r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|'
    r'\b(?:(?P<primitive>DrawStretchPic|DrawStretchTri|DrawSmallStringExt|DrawBigStringExt)|'
    r'(?P<helper>ClassicPic|DatapadText|DrawPadPic|DrawSummaryTextJK2|DrawLocalizedMenuText|'
    r'PaintArenaTextMP|MenuLabel|CenterMenuLine|Proportional|FontLine|Text)|'
    r'(?P<handoff>jkx\w*::Draw\w+|DrawMissionSummaryJK2|DrawClassicLoading))\s*\(',
    re.DOTALL)


def native_sites():
    for source in ("game", "framework", "ui"):
        base = ROOT / "src" / source
        for path in sorted(base.rglob("*")):
            if path.suffix not in (".cpp", ".inl", ".h"):
                continue
            owned = path.is_relative_to(base / "jkx") or path.name in ("ClassicLoading.inl", "MissionSummary.inl")
            text = path.read_text(encoding="utf-8", errors="replace")
            if not owned and "jkx" not in text and "ClassicLoading" not in text and "DrawMissionSummaryJK2" not in text:
                continue
            for match in CALL.finditer(text):
                group = match.lastgroup
                if not group or (not owned and group != "handoff"):
                    continue
                start = text.rfind("\n", 0, match.start()) + 1
                if DECLARATION.search(text[start:match.start()]):
                    continue
                line = text.count("\n", 0, match.start()) + 1
                yield dict(file=path.relative_to(ROOT).as_posix(), line=line, kind=group, symbol=match[group])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="Reject native primitives and static white images")
    args = parser.parse_args()
    pages = {}
    routes = {}
    for path in sorted((ROOT / "content/jkx/guis").rglob("*.rui")):
        key = path.relative_to(ROOT).as_posix()
        text = path.read_text(encoding="utf-8-sig")
        page = json.loads("\n".join(line for line in text.splitlines() if not line.lstrip().startswith("//")))
        pages[key] = list(elements(page))
        # Preserve event order and initial state separately from session overrides.
        routes[key] = {field: page.get(field) for field in ("canvas", "state", "events", "actions", "timelines")}
    sites = list(native_sites())
    materials = {s["value"]: s["category"] for rows in pages.values() for row in rows
                 for s in row.get("sources", []) if s["origin"] == "literal"}
    summary = dict(documents=len(pages), nodes=Counter(r["type"] for rows in pages.values() for r in rows),
                   distinctImageLiterals=Counter(materials.values()),
                   dynamicImageNodes=sum(any(s["category"] == "dynamic" for s in r.get("sources", []))
                                         for rows in pages.values() for r in rows),
                   nativeCandidates=Counter(s["kind"] for s in sites))
    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    OUTPUT.write_text(json.dumps(dict(summary=summary, documents=pages, routes=routes, native=sites), indent=2, sort_keys=True)
                      + "\n", encoding="utf-8", newline="\n")
    print(OUTPUT.relative_to(ROOT).as_posix(), json.dumps(summary, sort_keys=True))

    if args.check:
        errors = [f"{s['file']}:{s['line']} {s['symbol']}" for s in sites if s["kind"] == "primitive"]
        errors.extend(f"{path} {row['id']} needs a retained fill" for path, rows in pages.items()
                      for row in rows if row.get("initial") == "_white" and not row.get("bindings"))
        errors.extend(f"{path} {row['id']} review simple image {source['value']}"
                      for path, rows in pages.items() for row in rows
                      for source in row.get("sources", ())
                      if source["origin"] == "literal" and source["category"] == "simple-candidate"
                      and source["value"] != "_white" and source["value"] not in REVIEWED_ART)
        if errors:
            raise SystemExit("\n".join(errors))


if __name__ == "__main__":
    main()
