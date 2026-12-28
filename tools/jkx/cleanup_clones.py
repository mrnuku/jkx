# Copyright (C) 2026 JKX
"""Reproduce the CL clone and single-mention leads without sampled hashes."""
from collections import Counter, defaultdict
from itertools import combinations
import json
from pathlib import Path
import re
import subprocess

from tree_sitter import Language, Parser, Query, QueryCursor
import tree_sitter_cpp

ROOT = Path(__file__).resolve().parents[2]
BASE = "cb3a3c446a"
GAME = "src/game/jkx/"
TOKENS = re.compile(rb"""//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|[a-zA-Z_]\w*|\d[\w.]*|::|->|&&|\|\||==|!=|>=|<=|\+\+|--|<<|>>|[^\s]""", re.S)
KEYWORDS = set(b"if else for return switch case while break true false continue const int float bool void nullptr this NULL default".split())


def sources(revision):
    # Read the pinned objects without checking out another playable tree.
    paths = subprocess.check_output(["git", "ls-tree", "-r", "--name-only", revision, "--", GAME], cwd=ROOT)
    files = paths.decode().splitlines()
    batch = "".join(f"{revision}:{path}\n" for path in files)
    data = subprocess.check_output(["git", "cat-file", "--batch"], cwd=ROOT, input=batch.encode())
    start = 0
    for path in files:
        end = data.index(b"\n", start)
        size = int(data[start:end].split()[2])
        yield path, data[end+1:end+1+size].replace(b"\r\n", b"\n")
        start = end + size + 2


def functions(revision):
    language = Language(tree_sitter_cpp.language())
    parser = Parser(language)
    query = Query(language, "(function_definition) @fn")
    for path, data in sources(revision):
        tree = parser.parse(data)
        for node in QueryCursor(query).captures(tree.root_node).get("fn", []):
            decl = node.child_by_field_name("declarator")
            body = node.child_by_field_name("body")
            while decl and decl.type != "function_declarator" and decl.child_by_field_name("declarator"):
                decl = decl.child_by_field_name("declarator")
            name = decl and decl.child_by_field_name("declarator")
            if not name or not body or not re.fullmatch(rb"[\w:~]+", name.text):
                continue
            tokens = tuple(t for t in TOKENS.findall(body.text) if not t.startswith((b"//", b"/*")))
            if tokens:
                yield f"{path}:{name.text.decode()}@{node.start_point.row+1}", tokens, node.has_error


def normalized(body):
    names = {}
    return tuple(names.setdefault(t, len(names)) if t not in KEYWORDS and re.fullmatch(rb"[A-Za-z_]\w*", t)
                 else t for t in body)


def compare(revision):
    functions_by_id = list(functions(revision))
    exact, renamed, windows = defaultdict(list), defaultdict(list), defaultdict(list)
    runs = {}
    for i, (_, body, _) in enumerate(functions_by_id):
        if len(body) >= 30:
            exact[body].append(i)
        if len(body) >= 40:
            renamed[normalized(body)].append(i)
        for start in range(len(body) - 79):
            # Use every window. A hash hit is only a candidate, even within a single run.
            window = body[start:start+80]
            matches = windows[hash(window)]
            for j, offset in matches:
                other = functions_by_id[j][1]
                if i == j or body == other or window != other[offset:offset+80]:
                    continue
                if start and offset and body[start-1] == other[offset-1]:
                    continue
                length = 80
                while start+length < len(body) and offset+length < len(other) and body[start+length] == other[offset+length]:
                    length += 1
                runs[j, i] = max(length, runs.get((j, i), 0))
            matches.append((i, start))

    def pair(i, j, length):
        return [functions_by_id[i][0], functions_by_id[j][0], length]

    result = dict(definitions=len(functions_by_id),
                  exact=[pair(i, j, len(key)) for key, group in exact.items() for i, j in combinations(group, 2)],
                  fragments=[pair(i, j, length) for (i, j), length in runs.items()],
                  renamed=[pair(i, j, len(key)) for key, group in renamed.items() for i, j in combinations(group, 2)
                           if functions_by_id[i][1] != functions_by_id[j][1]])
    return result, functions_by_id


def spawn_leads():
    hits = Counter()
    writes = defaultdict(list)
    paths = subprocess.check_output(["git", "ls-files", "--", "src/game", "src/tools/q3converter",
                                     "content/jkx", "tools/tests/native"], cwd=ROOT)
    for path in paths.decode().splitlines():
        if Path(path).suffix not in ".h .inl .cpp .c .inc .gui .def .cfg .script .rui .rml .mtr .map .lang".split():
            continue
        data = (ROOT / path).read_bytes()
        hits.update(re.findall(rb"\b[A-Za-z_]\w*\b", data.lower()))
        if path.startswith(GAME):
            for m in re.finditer(rb'\bspawnArgs\.Set\w*\(\s*"([a-zA-Z_]\w*)"', data):
                writes[m[1].lower()].append([m[1].decode(), path, data.count(b"\n", 0, m.start()) + 1])
    return [row for key, sites in writes.items() if hits[key] == len(sites) for row in sites]


def main():
    before, _ = compare(BASE)
    after, current = compare("HEAD")
    counts = Counter()
    paths = subprocess.check_output(["git", "ls-files", "--", "src/game", "src/framework/jkx", "src/ui/jkx",
                                     "src/tools/q3converter", "content/jkx", "tools/tests/native"], cwd=ROOT)
    for name in paths.decode().splitlines():
        if Path(name).suffix in {".h", ".cpp", ".inl", ".inc", ".script", ".def", ".gui", ".rui", ".cfg", ".c"}:
            counts.update(re.findall(rb"[A-Za-z_]\w*", (ROOT / name).read_bytes()))
    after["single"] = [name for name, body, error in current if not error and len(body) >= 10 and
                       counts[name.rsplit(":", 1)[1].split("@")[0].encode()] == 1]
    after["literalWrites"] = spawn_leads()
    report = {"baseline": before, "current": after}
    output = ROOT / ".tmp/sourcemap/cleanup-clones.json"
    output.parent.mkdir(exist_ok=True, parents=True)
    output.write_text(json.dumps(report, indent=2) + "\n", encoding="utf8")
    for label, rows in report.items():
        print(label, {k: len(v) if isinstance(v, list) else v for k, v in rows.items()})


if __name__ == "__main__":
    main()
