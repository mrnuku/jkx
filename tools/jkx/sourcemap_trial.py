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


def pin():
    def git(*args):
        return subprocess.check_output(["git", "-C", store.ROOT, *args], text=True).strip()
    if git("status", "--porcelain"):
        raise ValueError("Commit or isolate source register edits before conversion")
    return git("rev-parse", "HEAD")


def prepare(target):
    source = store.ROOT / "legacy-commits.tsv"
    if not (target / "schema6.json").is_file():
        raise ValueError("Missing trial export")
    if target.resolve().is_relative_to(store.ROOT.resolve()):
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


def compare():
    trial = store.trial()
    if not trial:
        raise ValueError("Configure JKX_SOURCEMAP_TRIAL and JKX_SOURCEMAP_INSTANCE")
    if (trial / "legacy-commits.tsv").read_bytes() != (store.ROOT / "legacy-commits.tsv").read_bytes():
        raise ValueError("Commit aliases differ")
    before = pin()
    original = summary(legacy(store.ROOT, project=store.live_row, split=store.SPLIT))
    snapshot = store.load(project=store.live_row)
    current = summary(snapshot)
    if original != current or before != pin():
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
    return dict(before=before, revision=revision, reverseLookups=min(12,len(symbols)), **current)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    action = parser.add_mutually_exclusive_group(required=True)
    action.add_argument("--convert", type=Path)
    action.add_argument("--compare", action="store_true")
    args = parser.parse_args()
    if args.convert:
        before = pin()
        report = convert(store.ROOT, args.convert, split=store.SPLIT,
                         progress=lambda i,n: print(f"{i}/{n}",flush=True) if i%50 == 0 else None)
        if before != pin():
            raise ValueError("Source register moved")
        prepare(args.convert)
        print(json.dumps(dict(source=before, **report), indent=2))
    else:
        print(json.dumps(compare(), indent=2))


if __name__ == "__main__":
    main()
