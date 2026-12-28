# Copyright (C) 2026 JKX
"""Index gameplay source and validate reviewed definition links.

Run from repository root with tree-sitter 0.27 and tree-sitter-cpp 0.23, tree-sitter-c 0.24.
Use --write for local reports under .tmp/sourcemap/. The detailed JSON is a local audit artifact.
"""

import argparse
from collections import defaultdict
from functools import cache
import json
from pathlib import Path
import re
import subprocess

from tree_sitter import Language, Parser, Query, QueryCursor
import tree_sitter_cpp
import tree_sitter_c
import hashlib

if __package__:
    from . import ownership
    from .sourcemap_sources import SCORE
    from . import sourcemap_store
    from .report_links import expand_symbols, local_links
else:
    import ownership
    from sourcemap_sources import SCORE
    import sourcemap_store
    from report_links import expand_symbols, local_links


DOC = Path("docs/dev")
BASE = "9453fe45bc7a70cfd5b764626bdc2af94a4b816f"
RETAIL = "references/OpenJK/codeJK2"
ACADEMY = "references/OpenJK/code"
LANG = Language(tree_sitter_cpp.language())
PARSER = Parser(LANG)
QUERY_TEXT = """
(function_definition) @function
(field_declaration) @field
(declaration) @variable
(parameter_declaration) @parameter
(enum_specifier) @enum
(enumerator) @constant
(call_expression function: (_) @call)
"""
QUERY = Query(LANG, QUERY_TEXT)
C_LANG = Language(tree_sitter_c.language())
C_PARSER = Parser(C_LANG)
C_QUERY = Query(C_LANG, QUERY_TEXT)
VARIANTS = {"jk2sp": RETAIL, "jk2mp": ".tmp/references/Jedi-Outcast/CODE-mp",
            "jk3sp": ACADEMY, "jk3mp": "references/OpenJK/codemp"}
LINK = re.compile(r"\[([^\]]+)\]\(\.\./\.\./([^()#]+)#L(\d+)\)")
REPORTS = "player combat world presentation systems npc jedi saber weapon force mission network modes bots".split()


def git(*args):
    return subprocess.check_output(["git", *args], text=True, encoding="utf8", errors="replace").splitlines()


def paths():
    for variant, root in VARIANTS.items():
        if not (Path(root) / "game").is_dir():
            raise FileNotFoundError(root)
        for part in ("game", "cgame", "icarus", "ui", "botlib"):
            for path in sorted((Path(root) / part).rglob("*")):
                if path.suffix.lower() in (".h", ".cpp", ".inl", ".c", ".hpp"):
                    yield path.as_posix(), variant
    for source in SCORE:
        yield f"{ACADEMY}/{source}", "jk3sp"
    for path in git("ls-files", "src/game/jkx", "src/tools/q3converter"):
        if path.endswith((".cpp", ".inl", ".h")):
            yield path, "Converter" if "/tools/" in path else "JKX"
    for path in git("diff", "--name-only", "--diff-filter=AM", BASE, "--", "src/game"):
        if "/jkx/" not in path:
            yield path, "SDK delta"


def owner(path):
    if path.removeprefix(ACADEMY + "/") in SCORE:
        return "mission"
    if path.startswith("src/game/jkx/mp/Player."):
        return "network"
    if path in ("src/game/jkx/mp/Movement.h", "src/game/jkx/jk2mp/KickFlip.h"):
        return "player"
    name = Path(path).stem.lower()
    if ("/mp/ai/Bot" in path or "/botlib/" in path or "/bots/" in path or name in {"botroute", "q3arena"}
            or name in {"ai_wpnav", "ai_util"} or name.startswith(("ai_main", "ai_dmq3", "ai_team", "g_bot"))):
        return "bots"
    if name in {"g_vehicles", "bg_vehicleload", "speedernpc", "walkernpc", "animalnpc", "ai_atst", "q3vehicles"}:
        return "vehicle"
    if name in ("cg_predict", "cg_snapshot", "g_svcmds", "g_cmds", "network"):
        return "network"
    if name in ("g_team", "g_session", "g_tournament", "multiplayergame"):
        return "modes"
    if "/camera/" in path or name == "playerviewcontrol":
        return "mission"
    if name in {"roll", "jump", "physics_player", "ik", "bg_slidemove"}:
        return "player"
    if name in {"crosshair", "cg_scoreboard", "hud", "fxscheduler"}:
        return "presentation"
    if name in {"stationpolicy", "q3entities", "q3map", "q3doorsoundsets", "worldspawn", "g_emplaced"}:
        return "world"
    if name in {"ai", "aas_tactical", "ceilingturret", "physics_monster"}:
        return "npc"
    if name in {"g_inventory", "g_items", "g_itemload"}:
        return "weapon"
    if name.startswith(("ai_", "npc")) and name != "ai_jedi":
        return "npc"
    if name == "g_object":
        return "world"
    if name == "q3academy" or "/icarus/" in path or "/script/" in path or re.search("icarus|q3_interface|q3_register|roff|camera|objective|cinematic|relay|score", name):
        return "mission"
    if "jedi" in name:
        return "jedi"
    if "force" in name and "jump" not in name:
        return "force"
    if "saber" in name:
        return "saber"
    if re.search("combat|damage|severed|shieldimpact|ragdoll", name):
        return "combat"
    if "/ai/" in path or re.search("^(ai_|npc|g_nav|g_turret|b_public)", name):
        return "npc"
    if "/cgame/" in path or re.search("classic|goggles|playerview|effect|sound|presentation", name):
        return "presentation"
    if re.search("weapon|^wp_|missile|projectile|blaster|mine|charge|arsenal", name):
        return "weapon"
    if re.search("player|^bg_|g_active|g_client|jump|anim|^ik$", name):
        return "player"
    if re.search("item|entity|object|mover|station|beam|trail|emplaced|trigger|target|misc|usable|breakable|maglock|g_fx|spawn|vehicle", name):
        return "world"
    return "systems"


def inner_declarator(node):
    # Tree-sitter leaves the nested declarator unnamed for C++ references.
    if node.type in ("reference_declarator", "parenthesized_declarator") and node.named_child_count == 1:
        return node.named_child(0)
    return node.child_by_field_name("declarator")


def symbol(node):
    while node and node.type not in ("identifier", "field_identifier", "qualified_identifier",
                                      "destructor_name", "operator_name", "type_identifier"):
        node = inner_declarator(node) or node.child_by_field_name("name")
    return node.text.decode(errors="replace") if node else ""


def declaration_kind(declarator, kind):
    """Distinguish member data and callbacks from function prototypes."""
    while declarator:
        if declarator.type == "function_declarator":
            inner = declarator.child_by_field_name("declarator")
            if inner and inner.type != "parenthesized_declarator":
                return "prototype"
            break
        declarator = inner_declarator(declarator)
    return kind


BODIES = {}


def fingerprint(node):
    """Compare token streams without folding strings, operator boundaries or conditional branches."""
    tokens = []
    numbers = []
    stack = [node]
    while stack:
        item = stack.pop()
        if item.type == "comment":
            continue
        if item.child_count and item.type not in ("string_literal", "char_literal", "raw_string_literal"):
            stack.extend(reversed(item.children))
            continue
        token = item.text
        tokens.append(token)
        numbers.append(b"<number>" if item.type == "number_literal" else token)
    def digest(parts):
        return hashlib.sha256(b"\0".join(parts)).hexdigest()
    return dict(tokens=digest(tokens), numericShape=digest(numbers), parsed=not node.has_error,
                conditional=any(t.startswith(b"#if") for t in tokens), count=len(tokens))


def charged_jump_source(source):
    # Raven splits both an if header and its braces across preprocessor blocks.
    # Parse the default charged-jump path separately, retaining original lines.
    def charged(match):
        body = match[1]
        return b"\n" + body + b"\n" * (match[0].count(b"\n") - body.count(b"\n") - 1)

    text = re.sub(rb"(?ms)^#ifndef FORCEJUMP_INSTANTMETHOD[^\n]*\n(.*?)(?:^#else\b.*?)?^#endif[^\n]*\n",
                  charged, source)
    return text


def bot_dispatch(source):
    tree = C_PARSER.parse(charged_jump_source(source))
    for node in QueryCursor(C_QUERY).captures(tree.root_node)["function"]:
        decl = node.child_by_field_name("declarator")
        if decl and symbol(decl) == "StandardBotAI":
            return decl.start_point.row + 1, "function", "StandardBotAI", node.end_point.row + 1
    raise ValueError("Missing Raven bot dispatch")


def index(path, *, source=None):
    if source is None:
        source = Path(path).read_bytes()
    c_source = path.endswith(".c")
    tree = (C_PARSER if c_source else PARSER).parse(source)
    entries = []
    for kind, nodes in QueryCursor(C_QUERY if c_source else QUERY).captures(tree.root_node).items():
        for node in nodes:
            if kind == "call":
                names = [node.text.decode(errors="replace").split("->")[-1].split(".")[-1]]
            else:
                decls = node.children_by_field_name("declarator")
                if decls and kind in ("field", "variable"):
                    for decl in decls:
                        name = symbol(decl)
                        if name:
                            entries.append((node.start_point.row + 1, declaration_kind(decl, kind),
                                            name, node.end_point.row + 1))
                    continue
                names = [symbol(d) for d in decls] if decls else [symbol(node)]
            for name in names:
                if name:
                    # Unexpanded END_CLASS macros may be parsed as part of the next return type.
                    start = node.child_by_field_name("declarator") if kind == "function" else node
                    if kind == "function" and node.child_by_field_name("body"):
                        BODIES[path, (start or node).start_point.row + 1, name] = fingerprint(node.child_by_field_name("body"))
                    entries.append(((start or node).start_point.row + 1, kind, name, node.end_point.row + 1))
    if path in {VARIANTS[v] + "/game/ai_main.c" for v in ("jk2mp", "jk3mp")} and not any(
            kind == "function" and name == "StandardBotAI" for _, kind, name, _ in entries):
        entries.append(bot_dispatch(source))
    selected = SCORE.get(path.removeprefix(ACADEMY + "/"))
    if selected:
        functions = [e for e in entries if e[1] == "function" and e[2] in selected]
        if {e[2] for e in functions} != selected:
            raise ValueError(f"Missing score decision in {path}")
        entries = functions + [e for e in entries if e[1] == "call"
                               and any(start <= e[0] <= end for start, _, _, end in functions)]
    return sorted(entries)


@cache
def lines(path):
    return Path(path).read_text(encoding="utf8", errors="replace").splitlines()


def check_links(original, data):
    errors = []
    definitions = defaultdict(list)
    for path, entries in data.items():
        for line, kind, name, end in entries:
            if kind == "function":
                definitions[path, name.split("::")[-1]].append((name, line))

    def resolve(m):
        label, path, number = m.groups()
        line = int(number)
        if line < 1 or not Path(path).is_file():
            errors.append(m[0])
            return m[0]
        name = label.strip(chr(96))
        leaf = name.split("::")[-1]
        candidates = [n for full, n in definitions[path, leaf] if full == name or "::" not in name]
        content = lines(path)
        exact = [n for full, n in definitions[path, leaf] if full == name]
        if label.startswith(chr(96)) and len(exact) == 1 and leaf in content[exact[0] - 1]:
            line = exact[0]
        elif label.startswith(chr(96)) and (line > len(content) or leaf not in content[line - 1]):
            if len(candidates) == 1:
                line = candidates[0]
            elif re.fullmatch(r"\w+", leaf):
                hits = [i for i, s in enumerate(content, 1) if re.search(r"\b" + leaf + r"\b", s)]
                declarations = [i for i in hits if re.search(r"^\s*def " + re.escape(name) + r"\s*\(" if path.endswith(".py") else r"^(?:(?:static )?[\w *&]+ )" + re.escape(name) + r"\s*\(", content[i - 1])]
                if len(declarations) == 1:
                    line = declarations[0]
                elif len(hits) == 1:
                    line = hits[0]
                elif hits and min(abs(x - line) for x in hits) <= 5:
                    line = min(hits, key=lambda x: abs(x - line))
                else:
                    errors.append(m[0])
        if line < 1 or line > len(content):
            errors.append(m[0])
        return f"[{label}](../../{path}#L{line})"

    for target in re.findall(r"\]\((jkx-[\w-]+\.md)(?:#[^)]*)?\)", original):
        if not (DOC / target).is_file():
            errors.append(target)
    updated = LINK.sub(resolve, original)
    updated = re.sub(r"(?m)^\| \d+ (\| \[.+?\]\(\.\./\.\./[^#]+#L(\d+)\))",
                     lambda m: "| " + m[2] + " " + m[1], updated)
    if updated != original:
        errors.append("stale links")
    return errors


# Source-level dispositions only. Preserve narrower branch findings in the crosswalks.
MISSING_AI = {"ai_atst", "ai_grenadier", "ai_howler", "ai_mark1", "ai_mark2",
              "ai_minemonster", "ai_remote", "ai_seeker", "ai_sniper"}
NATIVE = {
    "bg_slidemove": "Q4 player physics",
    "g_mem": "Q4 allocator",
    "g_savegame": "Q4 serialization",
    "cg_predict": "Q4 player prediction",
    "cg_snapshot": "Q4 snapshots",
    "cg_syscalls": "Q4 module interface",
    "fxscheduler": "Q4 effect scheduling",
    "g_navigator": "Q4 AAS routing",
    "g_navnew": "Q4 AAS routing",
}


def disposition(path, group, refs, functions):
    if path == "src/game/ai/AI_events.cpp":
        return "Inherited dispatch, include only"
    stem = Path(path).stem.lower()
    if group == "jk3sp":
        return "Academy reference" if refs else "Unresolved"
    if group == "jk2sp":
        if stem in MISSING_AI:
            return "Missing specialized AI"
        if stem in NATIVE:
            return NATIVE[stem]
        if stem in {"ai_droid", "ai_galakmech"}:
            return "Partial actor coverage"
        if "/icarus/" in path:
            return "Partial via conversion and SDK scripts"
    if group in ("jk2mp", "jk3mp"):
        return "MP reference only"
    if group == "Converter":
        return "Conversion input or binding"
    if not refs and path.endswith((".h", ".hpp")):
        return "Unreviewed inline definitions" if functions else "Declarations and data"
    return "Crosswalk reference" if refs else "Indexed only"


def sdk_changes():
    """Find current SDK lines added or replaced relative to upstream, excluding deletions."""
    changed = defaultdict(set)
    path = None
    for line in git("diff", "--no-color", "--no-ext-diff", "--no-renames", "-U0", BASE,
                    "--", "src/game", ":(exclude)src/game/jkx"):
        if line.startswith("+++ b/"):
            path = line[6:]
        match = re.match(r"^@@ -[0-9,]+ [+]([0-9]+)(?:,([0-9]+))? @@", line)
        if path and match:
            start = int(match[1])
            changed[path].update(range(start, start + int(match[2] or 1)))
    return changed


def compare_variants(files, data, output):
    """Emit candidates, including duplicate statics and inactive definitions. Never infer parity."""
    rows = defaultdict(lambda: defaultdict(list))
    callers = defaultdict(list)
    for path, group in files.items():
        if group not in VARIANTS and group not in ("JKX", "SDK delta"):
            continue
        entries = data[path]
        for i, (start, kind, name, end) in enumerate(entries):
            if kind != "function":
                continue
            body = "\n".join(lines(path)[start - 1:end])
            local = []
            while i and entries[i - 1][0] == start:
                i -= 1
            for line, tag, value, _ in entries[i:]:
                if line > end:
                    break
                if tag in ("parameter", "variable", "call"):
                    local.append((line, tag, value))
                if tag == "call":
                    callers[value].append([group, path, start, name])
            rows[name.split("::")[-1]][group].append(dict(
                path=path, start=start, end=end, name=name, body=BODIES.get((path, start, name)),
                sha256=hashlib.sha256(body.encode()).hexdigest(), sequence=local))
    comparisons = {}
    aliases = defaultdict(list)
    for name, slots in rows.items():
        for group, definitions in slots.items():
            for record in definitions:
                body = record["body"]
                if body and body["parsed"] and body["count"] >= 20:
                    aliases[body["tokens"]].append([group, record["name"], record["path"], record["start"]])
        available = [slots[v] for v in VARIANTS if v in slots]
        if len(available) < 2:
            continue
        if any(len(s) != 1 or not s[0]["body"] or not s[0]["body"]["parsed"] for s in available):
            comparisons[name] = "ambiguous"
        elif len({s[0]["body"]["tokens"] for s in available}) == 1:
            comparisons[name] = "same tokens"
        elif len({s[0]["body"]["numericShape"] for s in available}) == 1:
            comparisons[name] = "numeric literals differ"
        else:
            comparisons[name] = "different tokens"
    renamed = [hits for hits in aliases.values() if len({h[1] for h in hits}) > 1 and len({h[0] for h in hits}) > 1]
    from collections import Counter
    print("Retail body comparisons", Counter(comparisons.values()), "rename candidates", len(renamed))
    output.write_text(json.dumps(dict(functions=rows, callers=callers, comparisons=comparisons,
                                      renameCandidates=renamed), sort_keys=True), encoding="utf8")
    return rows, comparisons


def summaries(rows):
    print("Definitions", {v: sum(len(r.get(v, [])) for r in rows.values()) for v in VARIANTS})
    print("Four-way name candidates", sum(all(v in r for v in VARIANTS) for r in rows.values()))


SEEDS = dict(player="Pmove PM_CheckJump", combat="G_Damage player_die", saber="PM_WeaponLightsaber PM_SetSaberMove PM_AttackMoveForQuad PM_SaberInBounce PM_SaberInParry PM_SaberMoveQuadrantForMovement",
             force="ForceThrow WP_ForcePowerStart", weapon="FireWeapon", jedi="Jedi_Combat",
             npc="NPC_BehaviorSet_Stormtrooper", mission="ICARUS_RunScript", world="SP_func_door",
             presentation="CG_DrawActiveFrame", systems="G_RunFrame", network="CG_PredictPlayerState CG_ProcessSnapshots",
             modes="ClientSpawn AddScore CheckExitRules Team_CheckItems", bots="BotAIStartFrame BotAI BotLibSetup")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--write", action="store_true")
    parser.add_argument("--output", type=Path, default=Path(".tmp/gameplay-inventory.json"))
    args = parser.parse_args()
    register = sourcemap_store.load(project=sourcemap_store.live_row)
    decisions = list(ownership.inventory(register))
    files = dict(paths())
    for name in REPORTS:
        if not (DOC / f"jkx-{name}-source-inventory.md").is_file():
            raise FileNotFoundError(name)
    data = {path: index(path) for path in files}
    args.output.parent.mkdir(exist_ok=True, parents=True)
    args.output.write_text(json.dumps(data, indent=None), encoding="utf8")
    args.output.with_suffix(".ownership.json").write_text(json.dumps(decisions, indent=2) + "\n", encoding="utf8")
    candidates, comparisons = compare_variants(files, data, args.output.with_suffix(".variants.json"))
    summaries(candidates)
    failures = 0
    reports = args.output.parent / "sourcemap"
    if args.write:
        reports.mkdir(parents=True, exist_ok=True)
    citations = defaultdict(set)
    # Supplement the link index without expanding gameplay or SDK coverage.
    links_data = data.copy()
    for name in REPORTS:
        path = DOC / f"jkx-{name}-source-inventory.md"
        text = expand_symbols(path.read_text(encoding="utf8"), links_data, index_source=index).rstrip()
        errors = check_links(text, links_data)
        if errors:
            print(path.name, len(errors), errors[:4])
            failures += len(errors)
        names = set(SEEDS[name].split())
        if name == "bots":
            for file in ("ai_main.c", "ai_util.c", "ai_wpnav.c", "g_bot.c"):
                names.update(fn for _, kind, fn, _ in data[f"{VARIANTS['jk2mp']}/game/{file}"]
                             if kind == "function")
        for label, src, num in LINK.findall(text):
            if files.get(src) in VARIANTS:
                names.update(fn.split("::")[-1] for n, k, fn, _ in data[src] if k == "function" and n == int(num))
        names.update(fn for fn, choices in candidates.items() if all(v in choices for v in VARIANTS)
                     and owner(choices["jk2sp"][0]["path"]) == name)
        table = ["",
                 "Exact leaf names from citations, entry points and four-way matches. Body compares retail tokens across populated columns only. "
                 "The JKX column includes resident SDK definitions. A dash means no same-name hit. "
                 "Read the ownership findings above for split functions. All candidates remain unresolved "
                 "unless reviewed explicitly. See [mode findings](../../docs/dev/jkx-mp-sourcemap.md).", "",
                 "| Function | JK2SP | JK2MP | JK3SP | JK3MP | JKX / SDK | Body |", "|---|---|---|---|---|---|---|"]
        for fn in sorted(names):
            candidates_for_name = candidates.get(fn, {})
            def links(groups):
                return ", ".join(f"[{Path(r['path']).name} L{r['start']}](../../{r['path']}#L{r['start']})"
                                 for g in groups for r in candidates_for_name.get(g, [])) or "-"
            cells = [links([v]) for v in VARIANTS] + [links(["JKX", "SDK delta"])]
            table.append("| " + " | ".join(["`" + fn.replace("|", "&#124;") + "`", *cells, comparisons.get(fn, "unresolved")]) + " |")
        table[2:2] = ownership.matrix(decisions, name)
        updated = text + "\n" + "\n".join(table) + "\n"
        if args.write:
            (reports / path.name).write_text(local_links(updated), encoding="utf8", newline="\n")
        for _, src, number in LINK.findall(updated):
            citations[src].add(int(number))
    coverage = {}
    changed = sdk_changes()
    rows = ["# JKX gameplay source inventory", "",
            "Compare OpenJK 260c59c2 (both SP games and JK3MP) and Raven JK2MP 85f5846 with JKX. "
            "SDK delta rows include inherited methods in changed files. Inspect the diff against "
            "9453fe45b before attributing a method to JKX.", "",
            " · ".join(f"[{r.title()}](jkx-{r}-source-inventory.md)" for r in REPORTS), "",
            "The [sourcemap dashboard](jkx-sourcemap.md) separates source review, implementation and gameplay evidence.", "",
            *ownership.summary(decisions), "", "## Source files", "",
            "The companion `.tmp/gameplay-inventory.ownership.json` links decisions to source anchors and forecasts.", "",
            "[Yavin dependency inventory](../../docs/dev/jkx-sp-sourcemap.md#academy-mission-dependencies) covers both Academy scenes and ICARUS programs.", "",
            "Run `python tools/jkx/gameplay_inventory.py --write` from the repository root. "
            "The local JSON records start line, kind, name and end line for definitions, fields, prototypes, variables, "
            "parameters, enums, constants and calls. The C++ syntax parser sees inactive branches and macros. "
            "Counts describe source coverage, not verified behavior. The owner is a starting point for mixed files.", "",
            "Cited counts function starts with an exact line reference in the subsystem crosswalks. "
            "SDK touched counts functions intersecting at least one current upstream-diff line. "
            "This includes modifications inside inherited functions and excludes pure deletions. "
            "Uncited headers are split by the presence of parsed function bodies. Fields exclude method prototypes. Missing specialized AI "
            "uses the non-Jedi dispatch audit. A Q4 replacement names the host service, without "
            "claiming that every retail decision in the file is represented.", "",
            "| Source | File | Primary review | Disposition | Functions | Cited | SDK touched | Fields |",
            "|---|---|---|---|---:|---:|---:|---:|"]
    for path, group in files.items():
        functions = [(a, b) for a, kind, _, b in data[path] if kind == "function"]
        fields = sum(kind == "field" for _, kind, _, _ in data[path])
        refs = citations[path]
        cited = sum(a in refs for a, _ in functions)
        touched = "—"
        if group == "SDK delta":
            touched = sum(not changed[path].isdisjoint(range(a, b + 1)) for a, b in functions)
        area = owner(path)
        coverage[path] = [area, len(functions), cited]
        rows.append(f"| {group} | [{path}](../../{path}) | [{area}](jkx-{area}-source-inventory.md) | "
                    f"{disposition(path, group, refs, functions)} | {len(functions)} | {cited} | {touched} | {fields} |")
    rows.extend(["", "## Dedicated functions without a direct citation", "",
                 "These links identify the exact coverage boundary even in files with a crosswalk. "
                 "A function may be covered indirectly through a caller or a broader finding. "
                 "The links here are excluded from the citation totals.", ""])
    for path, group in files.items():
        if group != "JKX":
            continue
        uncited = [f"[`{name}`](../../{path}#L{line})" for line, kind, name, _ in data[path]
                   if kind == "function" and line not in citations[path]]
        if uncited:
            rows.append(f"- `{path.removeprefix('src/game/jkx/')}` " + ", ".join(uncited))
    args.output.with_suffix(".coverage.json").write_text(json.dumps(coverage), encoding="utf8")
    if args.write:
        (reports / "jkx-gameplay-inventory.md").write_text("\n".join(rows) + "\n", encoding="utf8", newline="\n")
    print(len(files), "files,", failures, "issues")
    return bool(failures)


if __name__ == "__main__":
    raise SystemExit(main())
