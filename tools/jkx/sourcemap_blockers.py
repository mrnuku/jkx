# Copyright (C) 2026 JKX
"""Review held outcomes independently from implementation scores and sharing."""
from collections import defaultdict
import hashlib
import json
import os
from pathlib import Path
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[2]
QUEUE = ROOT / ".tmp/sourcemap/blockers.json"
HELD = {"inactive", "blocked"}


def digest(value):
    return hashlib.sha256(json.dumps(value, sort_keys=True, separators=(",", ":")).encode()).hexdigest()


def held(row):
    return any(HELD.intersection(v.get("status", {}).values()) for v in row["variants"].values())


def inputs(row, variant, outcome):
    v = row["variants"][variant]
    return {"status": v["status"][outcome], "source": v.get("source"), "owner": v.get("owner"),
            "bindings": v.get("reconciliation", {}).get("structure", {}).get("bindings"),
            "blocks": [(b["id"], [(t["symbol"], t["descriptor"].get("fingerprint")) for t in b["jkx"]])
                       for b in row.get("blockMap", []) if variant[:3] in b and variant[3:] == b["mode"]
                       and variant in b.get("variants", [variant])]}


class Inventory:
    def __init__(self, root=ROOT, archives=None):
        self.root = root.resolve()
        local = self.root / ".tmp/sourcemap/retail.json"
        self.archives = archives if archives is not None else (
            json.loads(local.read_text(encoding="utf8")) if local.is_file() else {})
        self.indexes = {}
        self.cache = {}

    def archive(self, title):
        if title not in self.indexes:
            base = os.getenv(title.upper() + "_BASE") or self.archives.get(title)
            if not base or not Path(base).is_dir():
                return None
            files = sorted((p for p in Path(base).iterdir() if p.suffix.lower() == ".pk3"),
                           key=lambda p: p.name.casefold())
            index = {}
            try:
                for pak in files:
                    with zipfile.ZipFile(pak) as archive:
                        for entry in archive.infolist():
                            path = entry.filename.replace("\\", "/").casefold()
                            index[path] = [pak.name, entry.CRC, entry.file_size]
            except (OSError, zipfile.BadZipFile):
                self.indexes[title] = None
                return None
            self.indexes[title] = index if files else None
        return self.indexes[title]

    def fingerprint(self, key):
        if key in self.cache:
            return self.cache[key]
        kind, _, name = key.partition(":")
        if not name:
            raise ValueError(f"Empty dependency {key}")
        if kind in ("jk2", "jk3"):
            index = self.archive(kind)
            result = None if index is None else digest(index.get(name.casefold(), "absent"))
        elif kind in ("source", "capability", "dispatch"):
            file, _, selector = name.partition("#")
            path = (self.root / file).resolve()
            if not path.is_relative_to(self.root):
                raise ValueError(f"External blocker input {file}")
            if not path.is_file():
                result = None
            else:
                data = path.read_bytes().replace(b"\r\n", b"\n")
                if selector:
                    terms = [t.encode() for t in selector.split("|")]
                    data = b"\n".join(line for line in data.splitlines() if any(t in line for t in terms))
                result = hashlib.sha256(data).hexdigest()
        else:
            raise ValueError(f"Unknown dependency {key}")
        self.cache[key] = result
        return result


def review(row, variant, outcome, inventory, *, owner, check, evidence, revision, dependencies):
    """Call only after an explicit consumer check. Previous versions remain in the service journal."""
    current = inputs(row, variant, outcome)
    if current["status"] not in HELD or not all((owner, check, evidence, revision, dependencies)):
        raise ValueError("Incomplete blocker review")
    fingerprints = {key: inventory.fingerprint(key) for key in sorted(set(dependencies))}
    if not all(fingerprints.values()):
        raise ValueError(f"Unavailable dependency in {row['id']} {variant} {outcome}")
    row["variants"][variant].setdefault("dependencyReviews", {})[outcome] = dict(
        owner=owner, check=check, evidence=evidence, revision=revision,
        binding=digest(current), dependencies=fingerprints)


def scan(rows, inventory=None):
    inventory = inventory or Inventory()
    reverse = defaultdict(list)
    pending = defaultdict(list)
    reviewed = {}
    counts = dict(blocked=0, inactive=0)
    for row in rows:
        if not row:
            continue
        for variant, v in row["variants"].items():
            for outcome, state in v.get("status", {}).items():
                if state not in HELD:
                    continue
                counts[state] += 1
                key = f"{row['id']}/{variant}/{outcome}"
                record = v.get("dependencyReviews", {}).get(outcome, {})
                if record.get("binding") != digest(inputs(row, variant, outcome)):
                    pending[key].append("binding")
                if not all(record.get(f) for f in ("owner", "check", "evidence", "revision", "dependencies")):
                    pending[key].append("review")
                for dep, value in record.get("dependencies", {}).items():
                    reverse[dep].append(key)
                    reviewed[dep, key] = value
    for dep, consumers in reverse.items():
        current = inventory.fingerprint(dep)
        for key in consumers:
            if not current or current != reviewed[dep, key]:
                pending[key].append(dep)
    return dict(counts=counts, reverse=dict(reverse), pending=dict(pending))


def publish(result, destination=None):
    destination = destination or QUEUE
    destination.parent.mkdir(exist_ok=True, parents=True)
    with tempfile.NamedTemporaryFile(dir=destination.parent, mode="w", encoding="utf8", delete=False) as out:
        json.dump(result, out, sort_keys=True, indent=2)
    Path(out.name).replace(destination)
    return result


def summary(result):
    counts = result["counts"]
    return (f"Pending blocker review: **{len(result['pending'])}** across {counts['blocked']} blocked and "
            f"{counts['inactive']} inactive outcomes. Run `--check-blockers` for changed dependencies "
            "in `.tmp/sourcemap/blockers.json`.")


def require_current(result):
    if result["pending"]:
        raise ValueError(summary(result))
