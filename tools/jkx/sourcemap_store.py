# Copyright (C) 2026 JKX
"""JKX register adapter for the schema 6 service and legacy file fixtures."""
import hashlib
import json
import os
from copy import deepcopy
from pathlib import Path
from uuid import uuid4

from clangd_rslvr.sourcemap import store

ROOT = Path(__file__).with_name("sourcemap-db")
SPLIT = ("world", "weapon", "player", "force", "saber")


def _require_checkout(path):
    if not path.is_file() and not (path / "index.json").is_file():
        raise FileNotFoundError(f"Missing sourcemap index in {path}. Run git submodule update --init --recursive "
                                "-- tools/jkx/sourcemap-db for the live register.")


def live_row(row):
    """Keep live evidence only. Never pass this projection to a register writer."""
    for link in row.get("blockMap", []):
        link.pop("history", None)
    return row


def workspace(path=ROOT):
    value = os.getenv("JKX_SOURCEMAP_TRIAL")
    if value is None:
        if path.resolve() != ROOT.resolve():
            return None
        if not (path / "schema6.json").is_file():
            raise FileNotFoundError("Run git submodule update --init -- tools/jkx/sourcemap-db")
        return ROOT.resolve()
    directory = Path(value)
    if not directory.is_absolute() or not (directory / "schema6.json").is_file():
        raise ValueError("JKX_SOURCEMAP_TRIAL must be an absolute directory containing schema6.json")
    if directory.resolve().is_relative_to(ROOT.resolve()):
        raise ValueError("Use a separate trial directory outside the live register")
    return directory.resolve() if path.resolve() in (ROOT.resolve(), directory.resolve()) else None


def _client(instance):
    from clangd_rslvr.sourcemap.client import Client
    return Client(Path(__file__).resolve().parents[2], instance)


def _connect(directory, *, edit=False):
    trial = directory != ROOT.resolve()
    instance = os.environ.get("JKX_SOURCEMAP_INSTANCE", None if trial else "jkx")
    if not instance:
        raise ValueError("Set JKX_SOURCEMAP_INSTANCE to the running trial instance")
    if trial and edit and os.getenv("JKX_SOURCEMAP_EDIT") != "1":
        raise ValueError("Trial edits require JKX_SOURCEMAP_EDIT=1")
    client = _client(instance)
    status = client.request(dict(operation="status"))
    info = status["result"]
    if info.get("stage", "ready") != "ready":
        detail = info.get("error") or f"{info.get('done', 0)}/{info.get('total', '?')} partitions"
        raise ValueError(f"Sourcemap service {instance} is {info['stage']}: {detail}")
    if info["schema"] != 6 or Path(info["path"]).resolve() != directory:
        raise ValueError("Workspace service is serving a different register")
    if not info.get("metadataHistory") and (status["revision"] or edit):
        raise ValueError("Restart with clangd-resolverator 108dae3 or later to read metadata revisions")
    if not trial:
        client = _WatchedClient(client, status["revision"])
    return client, status["revision"], instance


def _read(client, revision, operation, **options):
    reply = client.request(dict(operation=operation, expected=revision, **options))
    if reply["revision"] != revision:
        raise ValueError("Sourcemap revision changed while reading")
    return reply["result"]


def _rows(client, revision, ids, history):
    size = 1 if history else 64
    for offset in range(0, len(ids), size):
        batch = ids[offset:offset + size]
        rows = _read(client, revision, "rows", ids=batch, history=history)
        if [row["id"] for row in rows] != batch:
            raise ValueError("Unexpected responsibility order")
        yield from rows


def refresh_dependencies(client, revision, ids=None):
    """Include held-only groups even if they have no implementation blocks."""
    import sourcemap_blockers as blockers
    if ids is None:
        ids = _read(client, revision, "list")
    rows = (row for row in _rows(client, revision, ids, False) if blockers.held(row))
    return blockers.publish(dict(revision=revision, **blockers.scan(rows)))


class _WatchedClient:
    """Refresh at adapter startup and after direct API edits, including journal-only edits."""
    def __init__(self, client, revision):
        import sourcemap_blockers as blockers
        self.client = client
        self.cache = blockers.QUEUE.with_name("held-index.json")
        try:
            previous = json.loads(self.cache.read_text(encoding="utf8"))
        except (OSError, ValueError):
            previous = {}
        self.ids = None
        if previous.get("identity") == self.identity(revision):
            self.ids = previous.get("ids")
        self.refresh(revision)

    def identity(self, revision):
        return [revision, hashlib.sha256((ROOT / "schema6.json").read_bytes()).hexdigest()]

    def refresh(self, revision):
        import sourcemap_blockers as blockers
        self.dependencies = refresh_dependencies(self.client, revision, self.ids)
        keys = set(self.dependencies["pending"])
        for group in self.dependencies["reverse"].values():
            keys.update(group)
        self.ids = sorted({key.split("/")[0] for key in keys})
        blockers.publish(dict(identity=self.identity(revision), ids=self.ids), self.cache)

    def edit_metadata(self, key, value, *, expected, request_id, reason):
        result = self.client.edit_metadata(key, value, expected=expected, request_id=request_id, reason=reason)
        self.refresh(result["revision"])
        return result

    def request(self, body):
        if body["operation"] == "edit":
            import sourcemap_findings as findings
            edits = {item["id"]: item["row"] for item in body["changes"] if "row" in item}
            for old in _rows(self.client, body["expected"], list(edits), False):
                findings.preserve(old, edits[old["id"]])
        result = self.client.request(body)
        if body["operation"] in ("edit", "edit-metadata", "checkpoint"):
            self.ids = sorted(set(self.ids).union(change["id"] for change in body.get("changes", [])))
            self.refresh(result["revision"])
        return result


def _digest(value):
    return hashlib.sha256(json.dumps(value, ensure_ascii=False, separators=(",", ":")).encode()).digest()


class _Projection(dict):
    """Keep projected reads out of both writers even if the environment changes."""


class _Snapshot(_Projection):
    """Keep the original revision and row identities outside the schema 5 projection."""


def load(path=ROOT, *, project=None, review=False):
    directory = workspace(path)
    if directory:
        client, revision, instance = _connect(directory)
        header = _read(client, revision, "metadata")
        ids = _read(client, revision, "list")
        if header["schema"] != 5 or len(set(ids)) != len(ids):
            raise ValueError("Invalid schema 5 projection")
        rows = _rows(client, revision, ids, history=project is None and not review)
        if project is not None:
            return _Projection(header, responsibilities=[project(row) for row in rows])
        snapshot = _Snapshot(header, responsibilities=list(rows))
        snapshot.directory, snapshot.revision, snapshot.instance = directory, revision, instance
        snapshot.review, snapshot.header = review, _digest(header)
        snapshot.original = {r["id"]: _digest(r) for r in snapshot["responsibilities"]}
        return snapshot
    _require_checkout(path)
    return store.load(path, project=project, split=SPLIT)


def _protect_history(before, after, review):
    blocks = {b["id"]: b for b in after.get("blockMap", [])}
    if len(blocks) != len(after.get("blockMap", [])):
        raise ValueError("Duplicate block identity")
    for old in before.get("blockMap", []):
        if old["id"] not in blocks:
            raise ValueError("Cannot remove a reviewed block")
        new = blocks[old["id"]]
        previous = old.get("history", [])
        if review and previous:
            # A review starts with live rows. Its history entries are additions only.
            new["history"] = previous + new.get("history", [])
        elif new.get("history", [])[:len(previous)] != previous:
            raise ValueError("Cannot overwrite review history")


def _edit(directory, register, reason):
    if not isinstance(register, _Snapshot) or register.directory != directory:
        raise ValueError("Schema 6 writes require an unprojected service snapshot")
    client, revision, instance = _connect(directory, edit=True)
    if revision != register.revision or instance != register.instance:
        raise ValueError("Stale sourcemap revision or different service instance")
    rows = register["responsibilities"]
    header = {k: v for k, v in register.items() if k != "responsibilities"}
    if _digest(header) != register.header or [r["id"] for r in rows] != list(register.original):
        raise ValueError("Cannot change register metadata or responsibility order")
    changes = []
    for row in rows:
        name = row["id"]
        if _digest(row) == register.original[name]:
            continue
        before, = _rows(client, revision, [name], history=True)
        if register.review and ("blockMap" not in row or dict(before, blockMap=row["blockMap"]) != row):
            raise ValueError("Unexpected register mutation outside blockMap")
        after = deepcopy(row)
        _protect_history(before, after, register.review)
        changes.append(dict(id=name, row=after))
    if changes:
        client.request(dict(operation="edit", expected=revision, requestId=uuid4().hex,
                            reason=reason, changes=changes))


def checkpoint():
    directory = workspace()
    if not directory:
        raise ValueError("Checkpoint requires a schema 6 workspace")
    client, revision, _ = _connect(directory, edit=True)
    return client.request(dict(operation="checkpoint", expected=revision))


def write(path, register, *, reason="JKX responsibility update"):
    directory = workspace(path)
    if directory or isinstance(register, _Projection):
        return _edit(directory, register, reason)
    if (path / "schema6.json").exists():
        raise ValueError("Configure the schema 6 workspace before editing")
    if path.resolve() == ROOT.resolve():
        raise ValueError("The live register requires the workspace API")
    store.write(path, register, split=SPLIT)
