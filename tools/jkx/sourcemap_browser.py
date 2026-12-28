# Copyright (C) 2026 JKX
"""Build the offline JKX source map from pinned Raven mirrors and dashboard evidence."""
import argparse
from collections import Counter, defaultdict
from difflib import unified_diff
import json
from pathlib import Path
import re
import subprocess

import gameplay_inventory as inv
import sourcemap

OUT = Path(".tmp/sourcemap")
OPENJK = "260c59c2907187af555a676fe0cc798893bf7757"
IMPORT = {"jk2sp": "a09d4827fb0de284b33f1406d351ca9fd6a485e4",
          "jk3sp": "14cea1563762076974bee277afadbd5bf234c494",
          "jk3mp": "14cea1563762076974bee277afadbd5bf234c494"}
JK2 = ("Jedi-Outcast", "85f58467344d3ccbc6e2501a9af573ff4488a898")
JK3 = ("Jedi-Academy", "d71d53e8ecc1edd300c7a9dd22b8fbc39c095423")
JK2MV = "7d601454c3db68492289d4d4e3dc30bff39e4246"
MVSDK = "4c7c463638192aead1ff3de8a88cc5de266bf3a2"
TREES = {"jk2sp": (*JK2, "code"), "jk2mp": (*JK2, "CODE-mp"),
         "jk3sp": (*JK3, "code"), "jk3mp": (*JK3, "codemp")}


def archive(repo, revision, root):
    git = ["git", "-C", str(repo)]
    listing = subprocess.check_output(git + ["ls-tree", "-r", revision, "--", root]).splitlines()
    files = []
    for line in listing:
        meta, name = line.split(b"\t", 1)
        path = name.decode().split("/", 1)[1]
        if ((path in inv.SCORE or path.split("/")[0].lower() in {"game", "cgame", "icarus", "ui", "botlib"})
                and Path(path).suffix.lower() in {".cpp", ".c", ".inl", ".hpp", ".h"}):
            files.append((path, meta.split()[2]))
    if not files:
        raise ValueError(f"No sources at {repo} {revision}:{root}")
    # Read immutable blobs even for sparse checkouts and locally edited references.
    output = subprocess.check_output(git + ["cat-file", "--batch"], input=b"".join(h + b"\n" for _, h in files))
    pos = 0
    for path, digest in files:
        end = output.index(b"\n", pos)
        oid, kind, size = output[pos:end].split()
        if oid != digest or kind != b"blob":
            raise ValueError(path)
        pos = end + 1
        yield path, output[pos:pos + int(size)]
        pos += int(size) + 1


def parse(path, source):
    source = source.replace(b"\r\n", b"\n")
    c = path.lower().endswith(".c")
    tree = (inv.C_PARSER if c else inv.PARSER).parse(source)
    captures = inv.QueryCursor(inv.C_QUERY if c else inv.QUERY).captures(tree.root_node)
    calls = sorted((n.start_byte, inv.symbol(n) or n.text.decode(errors="replace")) for n in captures.get("call", []))
    result = []
    for node in sorted(captures.get("function", []), key=lambda n: n.start_byte):
        decl = node.child_by_field_name("declarator")
        body = node.child_by_field_name("body")
        name = inv.symbol(decl)
        if path in inv.SCORE and name not in inv.SCORE[path]:
            continue
        if not name or name == "if" or not decl:
            continue
        if not body:
            # Keep deleted/defaulted C++ definitions in the dashboard join only.
            result.append(dict(path=path, line=decl.start_point.row + 1, name=name, fp=None,
                               text=node.text.decode(errors="replace"), signature="", calls=[]))
            continue
        fp = inv.fingerprint(body)
        parent = node.parent
        while parent:
            if parent.type.startswith("preproc_if"):
                fp["conditional"] = True
            parent = parent.parent
        result.append(dict(path=path, line=decl.start_point.row + 1, textLine=node.start_point.row + 1, name=name, fp=fp,
                           signature=source[node.start_byte:body.start_byte].decode(errors="replace").strip(),
                           text=node.text.decode(errors="replace"),
                           calls=sorted({n for pos, n in calls if body.start_byte <= pos < body.end_byte})))
    if path.lower() == "game/ai_main.c" and not any(r["name"] == "StandardBotAI" for r in result):
        start, _, name, end = inv.bot_dispatch(source)
        result.append(dict(path=path, line=start, name=name, fp=None, signature="",
                           text=b"\n".join(source.splitlines()[start-1:end]).decode(errors="replace"), calls=[]))
    return result


def group(items, key):
    groups = defaultdict(list)
    for item in items:
        groups[key(item)].append(item)
    return groups


def matches(left, right, snapshot=False, identical=()):
    """Do not resolve overloads, duplicate statics or conditionals by source order."""
    keys = [lambda f: (f["path"].lower(), f["name"]),
            lambda f: (f["path"].split("/")[0].lower(), f["name"])]
    if snapshot:
        keys.insert(0, lambda f: (f["path"].lower(), f["name"], f.get("text")))
    if identical:
        keys.insert(0, lambda f: (f["path"], f["name"], f["line"]) if f["path"] in identical else id(f))
    for key in keys:
        a, b = group(left, key), group(right, key)
        single = {k for k in a.keys() & b.keys() if len(a[k]) == len(b[k]) == 1}
        for k in sorted(single):
            yield a[k][0], b[k][0], "paired"
        left = [f for f in left if key(f) not in single]
        right = [f for f in right if key(f) not in single]
    for items, other, first in ((left, right, True), (right, left, False)):
        names = {f["name"] for f in other}
        for item in items:
            reason = "ambiguous" if item["name"] in names else "unpaired"
            yield (item, None, reason) if first else (None, item, reason)


def compare(a, b):
    x, y = a["fp"], b["fp"]
    if not x or not y or not x["parsed"] or not y["parsed"]:
        return "parse review"
    if x["conditional"] or y["conditional"]:
        return "conditional"
    if x["tokens"] == y["tokens"]:
        return "same body"
    if x["numericShape"] == y["numericShape"]:
        return "numbers only"
    return "different body"


def dashboard():
    # Keep the existing file-backed JSON export intact during the trial.
    project = sourcemap.dashboard_row if sourcemap.store.workspace(sourcemap.REGISTER) else None
    register = sourcemap.store.load(sourcemap.REGISTER, project=project)
    index, records, _, _, pairs = sourcemap.source_index(json.loads(sourcemap.mp.INDEX.read_text(encoding="utf8")), register)
    register = sourcemap.blocks.prepare(sourcemap, register, index)
    mapped, reviewed, *_ = sourcemap.evaluate(register, index, records)
    for item in register["responsibilities"]:
        for variant, row in item["variants"].items():
            if row.get("owner"):
                path, line, _ = sourcemap.resolve(index, row["owner"])
                row["location"] = f"{path}#L{line}"
    result = {}
    for variant, definitions in records.items():
        local = []
        cache = {}
        for key, (area, _) in definitions.items():
            filename, line, name = key
            path = sourcemap.retail_path(variant, filename)
            if filename not in cache:
                cache[filename] = {(f["line"], f["name"]): f for f in parse(path, Path(filename).read_bytes())}
            f = cache[filename].get((line, name), dict(path=path, name=name, line=line, fp=None))
            local.append(dict(f, area=area, reviewed=key in reviewed[variant],
                              ids=mapped[variant].get(key, []), pairs=sorted(pairs.get((filename, line), []))))
        result[variant] = local
    return register["responsibilities"], result, index, register["_blocks"], register["_candidates"]


def implementation_maps(register, index, rows, code):
    """Join by resolved definition, including renamed pairs and many-to-one targets."""
    by_id = {item["id"]: item for item in register}
    explicit = defaultdict(list)

    def endpoint(spec, variant=None):
        symbol = spec["symbol"]
        path, start, name = key = sourcemap.resolve(index, (sourcemap.retail_root(variant, symbol) if variant else "") + symbol)
        location = f"{path}#L{start}"
        if location not in code:
            lines = sourcemap.source_lines(path)[start - 1:index.ends[key]]
            code[location] = dict(start=start, text="\n".join(lines), url="../../" + location,
                                  origin="Working reference" if variant else "JKX")
        body = code[location]
        first, end = sourcemap.block_range(body["text"].splitlines(), spec, start)
        span = dict(symbol=symbol, location=location, first=first, end=end)
        if "sharing" in spec:
            span["sharing"] = spec["sharing"]
        return span

    for item in register:
        for link in item.get("blockMap", []):
            sides = {title: [endpoint(spec, title + link["mode"]) for spec in link[title]]
                     for title in ("jk2", "jk3") if title in link}
            mapped = dict(id=item["id"], subsystem=link["subsystem"], responsibility=link["responsibility"],
                          label=link["label"], relationship=link["relationship"],
                          blockId=link["id"], ranges=sides,
                          block=any("first" in spec or spec.get("descriptor", {}).get("context") for t in [*sides, "jkx"] for spec in link[t]),
                          **{t: spans[0] for t, spans in sides.items()}, jkx=[endpoint(spec) for spec in link["jkx"]])
            for side in (s for spans in sides.values() for s in spans):
                explicit[item["id"], side["location"]].append(mapped)

    for row in rows:
        maps = []
        candidates = {}
        for f in row["sides"]:
            for key in f.get("ids", []):
                mapped = explicit.get((key, f["working"]))
                if mapped:
                    maps.extend(m for m in mapped if m not in maps)
                    continue
                v = f["variant"]
                record = by_id[key]["variants"][v]
                source = f["sourceSymbols"][key]
                entry = candidates.setdefault(key, dict(**sourcemap.blocks.names(by_id[key]), id=key,
                                                        label="Responsibility owner", relationship="candidate",
                                                        jkx=[], block=False, targetSources={}))
                entry[v[:3]] = endpoint({"symbol": source}, v)
                structure = record["reconciliation"]["structure"]
                if isinstance(structure, dict):
                    targets = structure["bindings"][source]
                else:
                    targets = [record["owner"]] if record.get("owner") else []
                entry["targetSources"][v[:3]] = dict(symbols=targets, reviewed=isinstance(structure, dict))
                for target in targets:
                    dest = endpoint({"symbol": target})
                    if dest not in entry["jkx"]:
                        entry["jkx"].append(dest)
        if maps or candidates:
            for entry in candidates.values():
                if all(value["reviewed"] for value in entry["targetSources"].values()):
                    entry.update(label="Reviewed structural bindings", relationship="bound")
            row["maps"] = maps + list(candidates.values())


def delta(a, b):
    return "\n".join(unified_diff(a["text"].splitlines(), b["text"].splitlines(),
                                  a["path"], b["path"], lineterm="", n=3))


def compare_mvsdk(release, sdk):
    """Keep the multi-version comparison independent of Raven and OpenJK scoring."""
    extras = []
    for raw, mv, match in matches(release, sdk, snapshot=True):
        if not mv:
            raw["mvComparison"] = match
            continue
        meta = dict(mvUrl=f"https://github.com/mvdevs/mvsdk/blob/{MVSDK}/code/{mv['path']}#L{mv['line']}",
                    mvVersion=bool(re.search(r"\b(?:jk2gameplay|jk2version|VERSION_1_0[234])\b", mv["text"], re.I)))
        if raw:
            raw.update(meta, mvComparison=compare(raw, mv), mvDiff=delta(raw, mv))
        else:
            extras.append(dict(variant="jk2mp", mvComparison=match, **meta,
                               **{k: mv[k] for k in ("path", "line", "name", "signature", "calls")}))
    return extras


def catalog(variant, repo, local, code):
    project, revision, root = TREES[variant]
    release = [f for path, data in archive(repo, revision, root) for f in parse(path, data)]
    for f in release:
        f["variant"] = variant
        f["url"] = f"https://github.com/grayj/{project}/blob/{revision}/{root}/{f['path']}#L{f['line']}"
    # JK2MP has no OpenJK tree. Use the same frozen archive for its working comparison.
    base_dir = Path(sourcemap.ROOTS[variant])
    blobs = dict(archive(repo, revision, root) if variant == "jk2mp" else
                 archive("references/OpenJK", OPENJK, base_dir.name))
    if variant == "jk2sp":
        shared = {item["path"] for item in local} & sourcemap.SHARED_SP
        if shared:
            blobs.update((path, data) for path, data in archive("references/OpenJK", OPENJK, "code")
                         if path in shared)

    def directory(path):
        return Path(sourcemap.retail_root(variant, path))

    identical = {path for path, blob in blobs.items() if (directory(path) / path).is_file()
                 and (directory(path) / path).read_bytes().replace(b"\r\n", b"\n") == blob.replace(b"\r\n", b"\n")}
    clean = release if variant == "jk2mp" else [
        f for path, data in blobs.items() for f in parse(path, data)]
    if variant == "jk2sp" and shared:
        selected = {(f["path"], f["name"]) for f in local}
        clean = [f for f in clean if f["path"] not in shared or (f["path"], f["name"]) in selected]
    extras = []
    for base, current, match in matches(clean, local, snapshot=True, identical=identical):
        if not current:
            base["local"] = "unmatched"
            continue
        link = dict(working=sourcemap.retail_root(variant, current["path"]) + current["path"] + "#L" + str(current["line"]),
                    **{k: current[k] for k in ("area", "ids", "reviewed", "pairs")})
        if base:
            base.update(link)
            if current["ids"]:
                url = base["url"] if variant == "jk2mp" else (
                    f"https://github.com/JACoders/OpenJK/blob/{OPENJK}/{directory(base['path']).name}/{base['path']}#L{base['line']}")
                code[link["working"]] = dict(start=base.get("textLine", base["line"]), text=base["text"], url=url,
                                             origin="Raven" if variant == "jk2mp" else "OpenJK")
            if base["text"] != current.get("text"):
                base["local"] = delta(base, current) if "text" in current else "parse review"
        else:
            extras.append(dict(link, variant=variant, name=current["name"], path=current["path"],
                               line=current["line"], drift=match, local="Working definition without a unique clean match."))
    if variant != "jk2mp":
        initial = [f for path, data in archive("references/OpenJK", IMPORT[variant], base_dir.name)
                   for f in parse(path, data)]
        for raw, first, _ in matches(release, initial, snapshot=True):
            if raw and first:
                raw["initial"] = f"https://github.com/JACoders/OpenJK/blob/{IMPORT[variant]}/{base_dir.name}/{first['path']}#L{first['line']}"
                raw["imported"] = compare(raw, first)
        for raw, base, match in matches(release, clean, snapshot=True):
            if not base:
                raw["drift"] = match
                continue
            url = f"https://github.com/JACoders/OpenJK/blob/{OPENJK}/{directory(base['path']).name}/{base['path']}#L{base['line']}"
            if not raw:
                extras.append(dict(variant=variant, clean=url, drift=match,
                                   **{k: v for k, v in base.items() if k not in ("fp", "text")}))
                continue
            raw.update({k: base[k] for k in ("working", "area", "ids", "reviewed", "pairs", "local") if k in base})
            raw.update(clean=url, drift=compare(raw, base), patch=delta(raw, base),
                       cleanHash=base["fp"]["tokens"] if base["fp"] and base["fp"]["parsed"] else None)
    callers = defaultdict(set)
    for f in release:
        for called in f["calls"]:
            callers[called].add(f["name"])
    for f in release:
        f["callers"] = sorted(callers[f["name"]])
    print(variant, "reference files with local differences",
          sorted({f["path"] for f in release + extras if f.get("local")}))
    return release, extras


def compare_mode(left, right):
    rows = []
    changed = set()
    for a, b, category in matches(left, right):
        if a and b:
            category = compare(a, b)
            signature = a["signature"].split() != b["signature"].split()
            if category != "same body" or signature:
                changed.add(a["name"])
            diff = delta(a, b)
        else:
            signature, diff = False, ""
            changed.add((a or b)["name"])
        trend = ""
        if a and b and a.get("cleanHash") and b.get("cleanHash") and category in (
                "same body", "different body", "numbers only") and all(
                f["drift"] in ("same body", "different body", "numbers only") for f in (a, b)):
            if a["cleanHash"] == b["cleanHash"]:
                if category != "same body":
                    trend = "converged"
                else:
                    trend = "unchanged common body" if a["drift"] == "same body" else "shared edit"
            else:
                trend = "diverged" if category == "same body" else "still different"
        rows.append(dict(kind=category, sides=[f for f in (a, b) if f], signature=signature, diff=diff, trend=trend))
    for row in rows:
        row["inspect"] = sorted({n for f in row["sides"] for n in f["calls"]} & changed)
        for f in row["sides"]:
            del f["text"], f["fp"]
    return rows


def annotate(rows, report, candidates):
    states = {(c["id"], c["variant"]): c for c in candidates["rows"]}
    for row in rows:
        for link in row.get("maps", []):
            key = link.get("blockId")
            if key:
                entries = report["results"][key]
                link["resolution"] = [e["status"] for e in entries]
                link["refs"] = sorted({d["name"] for e in entries
                                       for d in e.get("current", {}).get("dependencies", []) if d["name"]})
                link["callers"] = report["reverse"]["callers"].get(key, [])
                link["stale"] = [a for a in report["affected"] if key == a["chain"][-1]]
                continue
            link["alternatives"] = []
            for side in row["sides"]:
                variant = side.get("variant")
                state = states.get((link["id"], variant))
                if not state or not state["owner"] or link["id"] not in side.get("ids", []):
                    continue
                owner = candidates["locations"][state["owner"]]
                for match in state["matches"]:
                    symbol = side["sourceSymbols"][link["id"]]
                    if match["symbol"] != sourcemap.retail_root(variant, symbol) + symbol:
                        continue
                    src = candidates["locations"][match["symbol"]]["blocks"][match["block"]]
                    for score, idx in match["targets"]:
                        dst = owner["blocks"][idx]
                        link["alternatives"].append([variant[:3], src["line"], src["end"], state["owner"],
                                                     dst["line"], dst["end"], score, src["kind"]])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--outcast", type=Path, default=Path(".tmp/references/Jedi-Outcast"))
    parser.add_argument("--academy", type=Path, default=Path(".tmp/references/academy-archive.git"))
    parser.add_argument("--mvsdk", type=Path, help="Local mvdevs/mvsdk Git repository for JK2MP comparison")
    args = parser.parse_args()
    register, local, index, report, candidates = dashboard()
    code = {}
    source_symbols = {}
    for item in register:
        for variant, record in item["variants"].items():
            for symbol in record.get("source", []):
                path, start, _ = sourcemap.resolve(index, sourcemap.retail_root(variant, symbol) + symbol)
                source_symbols[item["id"], f"{path}#L{start}"] = symbol
    sources, rows = {}, []
    for variant in TREES:
        repo = args.outcast if variant.startswith("jk2") else args.academy
        release, extras = catalog(variant, repo, local[variant], code)
        if variant == "jk2mp" and args.mvsdk:
            sdk = [f for path, data in archive(args.mvsdk, MVSDK, "code") for f in parse(path, data)]
            extra_sdk = compare_mvsdk(release, sdk)
            print("MVSDK", len(sdk), "definitions,", len(extra_sdk), "without a unique Raven pair",
                  Counter(f["mvComparison"] for f in release))
            rows.extend(dict(kind="MVSDK without Raven pair", sides=[f], diff="", inspect=[]) for f in extra_sdk)
        sources[variant] = release
        rows.extend(dict(kind="no release pair", sides=[f], diff="", inspect=[]) for f in extras)
        print(variant, len(release), "release definitions,", len(extras), "additional reference entries")
    for mode in ("sp", "mp"):
        left, right = sources["jk2" + mode], sources["jk3" + mode]
        pairs = compare_mode(left, right)
        print(mode, Counter(r["kind"] for r in pairs),
              "same body with direct dependency to inspect",
              sum(bool(r["inspect"]) for r in pairs if r["kind"] == "same body"))
        rows.extend(pairs)
    counts = Counter(f["variant"] for r in rows for f in r["sides"] if f.get("working"))
    if counts != {k: len(v) for k, v in local.items()}:
        raise ValueError("Incomplete dashboard mapping")
    print("SP history", Counter(r["trend"] for r in rows if r.get("trend")))
    linked = {i for row in rows for f in row["sides"] for i in f.get("ids", [])}
    excluded = [r for r in register if r["id"] not in linked]
    if any("excluded" not in v for r in excluded for v in r["variants"].values()):
        raise ValueError("Applicable dashboard responsibility without a definition")
    for row in rows:
        for f in row["sides"]:
            if f.get("ids"):
                f["sourceSymbols"] = {key: source_symbols[key, f["working"]] for key in f["ids"]}
    implementation_maps(register, index, rows, code)
    annotate(rows, report, candidates)
    data = dict(pins=TREES, openjk=OPENJK, register=register, rows=rows, excluded=excluded, code=code)
    if args.mvsdk:
        data.update(jk2mv=JK2MV, mvsdk=MVSDK)
    OUT.mkdir(exist_ok=True, parents=True)
    payload = json.dumps(data, ensure_ascii=True, separators=(",", ":"))
    (OUT / "sourcemap.json").write_text(payload, encoding="utf8")
    page = Path(__file__).with_suffix(".html").read_text(encoding="utf8")
    (OUT / "sourcemap.html").write_text(page.replace("/*DATA*/", payload.replace("<", "\\u003c")), encoding="utf8")


if __name__ == "__main__":
    main()
