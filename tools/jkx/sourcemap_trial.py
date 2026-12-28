# Copyright (C) 2026 JKX
"""Local schema 6 migration and side-by-side JKX qualification. Does not publish."""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import shutil
import subprocess

from clangd_rslvr.sourcemap.migration import convert
from clangd_rslvr.sourcemap.store import load as legacy
import sourcemap_store as store

LEGACY = Path(__file__).with_name("sourcemap")


def pin():
    if not (LEGACY / ".git").exists() or not (LEGACY / "index.json").is_file():
        raise ValueError("DB10 comparison requires a separate schema 5 checkout at tools/jkx/sourcemap")

    def git(*args):
        return subprocess.check_output(["git", "-C", LEGACY, *args], text=True).strip()
    if git("status", "--porcelain"):
        raise ValueError("Commit or isolate source register edits before conversion")
    return git("rev-parse", "HEAD")


def prepare(target):
    source = LEGACY / "legacy-commits.tsv"
    if not (target / "schema6.json").is_file():
        raise ValueError("Missing trial export")
    if any(target.resolve().is_relative_to(p.resolve()) for p in (LEGACY, store.ROOT)):
        raise ValueError("Never stage under the live register")
    for name in ("legacy-commits.tsv", ".gitattributes"):
        if (target / name).exists():
            raise FileExistsError(name)
    shutil.copyfile(source, target / source.name)
    (target / ".gitattributes").write_bytes(
        b"*.sql text eol=lf\n*.tsv text eol=lf\n*.json text eol=lf\n*.md text eol=lf\n")


def digest(value):
    result = hashlib.sha256()
    for chunk in json.JSONEncoder(ensure_ascii=False, separators=(",", ":")).iterencode(value):
        result.update(chunk.encode())
    return result.hexdigest()


def summary(register):
    from sourcemap_sharing import scope
    import sourcemap_ownership
    status = Counter()
    for row in register["responsibilities"]:
        for variant, data in row["variants"].items():
            status.update(variant + "/" + state for state in data.get("status", {}).values())
    # Compare recorded ownership without inventing fresh compiler results.
    shared = [(b["id"], target["symbol"], target["sharing"])
              for parent in register["responsibilities"] for b in parent.get("blockMap", [])
              for target in b["jkx"]]
    placement = [(sourcemap_ownership.physical(symbol.split(":",1)[0]),
                  "pending" if review == "pending" else scope(review["variants"]))
                 for _, symbol, review in shared]
    return dict(records=len(register["responsibilities"]), fullProjection=digest(register),
                statuses=dict(sorted(status.items())), sharing=digest(shared),
                ownership=digest(placement))


def pinned_reverse(sm, register, data):
    """Revalidate the dashboard's reverse links against their original JKX source."""
    import gameplay_inventory
    import io
    import tarfile
    import types
    from functools import partial

    pin = "e07935edbe38bad75f87bac06b3e7535268bfa81"
    archive = subprocess.check_output(["git", "archive", "--format=tar", pin, "src/game/jkx"])
    blobs = {}
    definitions = sm.DefinitionIndex()
    with tarfile.open(fileobj=io.BytesIO(archive)) as files:
        for member in files:
            path = member.name
            if not member.isfile() or path not in data:
                continue
            raw = files.extractfile(member).read()
            blobs[path] = raw.decode("utf8", errors="replace").splitlines()
            for line, kind, name, end in gameplay_inventory.index(path, source=raw):
                if kind == "function" and name != "if":
                    key = (path, line, name)
                    definitions.ends[key] = end
                    definitions[path + ":" + name].append(key)
    ctx = types.SimpleNamespace(require=sm.require, reference=sm.reference, ROOTS=sm.ROOTS,
                                AREAS=sm.AREAS, source_lines=blobs.__getitem__,
                                resolve=partial(sm.resolve, read_lines=blobs.__getitem__))
    return sm.reverse.inventory(ctx, register, definitions)


def reports(register):
    """Compare storage backends using the same fixed semantic analysis inputs."""
    import sourcemap as sm
    import sourcemap_ownership as owners

    def read(path):
        return json.loads(path.read_text(encoding="utf8"))

    sm.blocks.validate_names(register)
    data = read(sm.mp.INDEX)
    inputs = sm.source_index(data, register)
    sm.blocks.require_bindings(register)
    for row in register["responsibilities"]:
        sm.function_links(row, inputs[0])
    report = read(sm.blocks.OUT / "blocks.json")
    if set(report["results"]) != {b["id"] for _, b in sm.blocks.mappings(register)}:
        raise ValueError("Block analysis snapshot does not match the register")
    view = sm.blocks.effective(register, report)
    view["_candidates"] = read(sm.blocks.OUT / "candidates.json")
    for variant, counts in view["_candidates"]["summary"].items():
        view["_candidates"]["summary"][variant] = Counter(counts)
    rendered = sm.render(view, *inputs, reverse_rows=pinned_reverse(sm, view, data))
    rows = list(sm.sharing.inventory(view))
    return rendered, dict(dashboard=hashlib.sha256(rendered.encode()).hexdigest(),
                          ownershipReport=digest(owners.markdown(owners.inventory(rows))),
                          placements=len(rows), blocks=len(report["results"]))


def compare():
    trial = store.workspace()
    before = pin()
    if (trial / "legacy-commits.tsv").read_bytes() != (LEGACY / "legacy-commits.tsv").read_bytes():
        raise ValueError("Commit aliases differ")
    baseline = legacy(LEGACY, project=store.live_row, split=store.SPLIT)
    legacy_text, legacy_reports = reports(baseline)
    original = dict(**summary(baseline), **legacy_reports)
    del baseline
    snapshot = store.load(project=store.live_row)
    current_text, current_reports = reports(snapshot)
    current = dict(**summary(snapshot), **current_reports)
    if original != current or legacy_text != current_text or before != pin():
        raise ValueError(f"Trial projection drift: {original} vs {current}")
    client, revision, _ = store._connect(trial)
    symbols = {}
    for parent in snapshot["responsibilities"]:
        for link in parent.get("blockMap", []):
            for side in ("jk2", "jk3", "jkx"):
                for i, target in enumerate(link.get(side, [])):
                    if isinstance(target, dict) and target.get("symbol"):
                        symbols.setdefault(target["symbol"], []).append([parent["id"],link["id"],side,i])
    for name, expected in sorted(symbols.items(), key=lambda item: -len(item[1]))[:12]:
        if store._read(client, revision, "lookup", symbol=name) != sorted(expected):
            raise ValueError(f"Reverse lookup mismatch for {name}")
    import sourcemap_blocks
    (sourcemap_blocks.OUT / "db10.md").write_text(current_text, encoding="utf8", newline="\n")
    return dict(before=before, revision=revision, reverseLookups=min(12,len(symbols)), **current)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    action = parser.add_mutually_exclusive_group(required=True)
    action.add_argument("--convert", type=Path)
    action.add_argument("--compare", action="store_true")
    args = parser.parse_args()
    if args.convert:
        if any(args.convert.resolve().is_relative_to(p.resolve()) for p in (LEGACY, store.ROOT)):
            raise ValueError("Choose a new directory outside both registers")
        before = pin()
        report = convert(LEGACY, args.convert, split=store.SPLIT,
                         progress=lambda i,n: print(f"{i}/{n}",flush=True) if i%50 == 0 else None)
        if before != pin():
            raise ValueError("Source register moved")
        prepare(args.convert)
        print(json.dumps(dict(source=before, **report), indent=2))
    else:
        print(json.dumps(compare(), indent=2))


if __name__ == "__main__":
    main()
