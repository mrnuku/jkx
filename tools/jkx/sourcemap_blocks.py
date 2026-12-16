"""Versioned JKX source block identities. Candidate indexes are never evidence."""
from __future__ import annotations

import json
from pathlib import Path
import re

PINS = {"jk2": "Jedi-Outcast@85f5846", "jk3": "Jedi-Academy@d71d53e",
        "openjk": "OpenJK@260c59c2", "q4": "openQ4@9453fe45b", "jkx": "jkx@HEAD"}


def migrate(text):
    register = json.loads(text)
    if register["schema"] == 3:
        return text
    if register["schema"] != 2:
        raise ValueError("Expected schema 2")
    text = text.replace('"schema": 2,', '"schema": 3,\n  "repositories": ' + json.dumps(PINS) + ',', 1)
    for row in register["responsibilities"]:
        if "functionMap" not in row:
            continue
        links = row.pop("functionMap")
        for i, link in enumerate(links, 1):
            link["id"] = f'{row["id"]}.{link["mode"]}.{i}'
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


def query(items):
    from clangd_rslvr.service import api_request
    response = api_request(Path.cwd(), "jkx", "POST", "/v1/query",
                           {"operation": "block-batch", "items": items}, timeout=180)
    if not response["clangd"].startswith("clangd version 23.1.7"):
        raise ValueError("Check jkx service clangd version")
    return response["result"]


def seed(sm, register, index):
    tasks = []
    endpoints = []
    for _, link in mappings(register):
        for target in link["jkx"]:
            if "descriptor" in target:
                continue
            key = sm.resolve(index, target["symbol"])
            path, start, _ = key
            offset, stop = sm.block_range(sm.source_lines(path)[start-1:index.ends[key]], target)
            tasks.append(dict(operation="block-list", file=path, line=start + offset))
            endpoints.append((target, start + offset, start + stop - 1))
    for (spec, first, last), result in zip(endpoints, query(tasks), strict=True):
        if not isinstance(result, list):
            raise ValueError(result)
        hits = [b for b in result if b["line"] == first and b["endLine"] >= last
                and (b["kind"] == "If" if "first" in spec else not b["context"])]
        if len(hits) != 1 or hits[0]["provisional"]:
            raise ValueError(f"Unresolved target {spec['symbol']}")
        spec.pop("first", None)
        spec.pop("last", None)
        spec["descriptor"] = hits[0]


def save_links(path, register):
    text = path.read_text(encoding="utf8")
    decoder = json.JSONDecoder()
    offset = 0
    for row in register["responsibilities"]:
        if "blockMap" in row:
            start = text.index('"blockMap": ', offset) + len('"blockMap": ')
            _, size = decoder.raw_decode(text[start:])
            value = json.dumps(row["blockMap"], indent=2, ensure_ascii=False).replace("\n", "\n      ")
            text = text[:start] + value + text[start + size:]
            offset = start + len(value)
    if json.loads(text) != register:
        raise ValueError("Unexpected register mutation")
    path.write_bytes(text.encode())


def inspect_targets(register, index):
    from clangd_rslvr.blocks import resolve
    endpoints = [(link["id"], target) for _, link in mappings(register) for target in link["jkx"]]
    tasks = {}
    for _, target in endpoints:
        old = target["descriptor"]
        matches = index.get(target["symbol"].split("@")[0], [])
        if len(matches) == 1:
            file, line, _ = matches[0]
        else:
            file, line = old["file"], None
        tasks[target["symbol"]] = dict(operation="block-list", file=file, line=line)
    results = dict(zip(tasks, query(list(tasks.values())), strict=True))
    report = {}
    for identity, target in endpoints:
        choices = results[target["symbol"]]
        result = resolve(target["descriptor"], choices) if isinstance(choices, list) else choices
        report.setdefault(identity, []).append(result)
    return report


def reverse(register):
    by_file, by_usr, callers = {}, {}, {}
    for _, link in mappings(register):
        for endpoint in link["jkx"]:
            d = endpoint["descriptor"]
            by_file.setdefault(d["file"], []).append([d["line"], d["endLine"], link["id"]])
            by_usr.setdefault(d["usr"], set()).add(link["id"])
    for _, link in mappings(register):
        for endpoint in link["jkx"]:
            for dep in endpoint["descriptor"]["dependencies"]:
                for source in by_usr.get(dep["usr"], ()):
                    if source != link["id"]:
                        callers.setdefault(source, set()).add(link["id"])
    return dict(files=by_file, callers={k: sorted(v) for k, v in sorted(callers.items())})


def write_local(name, data):
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / name).write_text(json.dumps(data, sort_keys=True, ensure_ascii=True), encoding="utf8")
