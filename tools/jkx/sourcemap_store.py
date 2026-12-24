"""Store the ordered schema 5 register across size-bounded subsystem files."""
from bisect import bisect_right
import json
from pathlib import Path
import re
import tempfile

ROOT = Path(__file__).with_name("sourcemap")
MAX_BYTES = 20 * 1024 * 1024
_PREFIX = b'{\n  "responsibilities": [\n'
_END = b'\n  ]\n}\n'


def unique(pairs):
    result = dict(pairs)
    if len(result) != len(pairs):
        raise ValueError("Duplicate JSON key")
    return result


def _read(path, bounded=False):
    if bounded and path.stat().st_size > MAX_BYTES:
        raise ValueError(f"Oversized sourcemap file: {path}")
    return json.loads(path.read_bytes(), object_pairs_hook=unique)


def _partition(area, name):
    # Keep the original coarse boundaries through migration. Additional
    # lower bounds split only the range which outgrew the file budget.
    if not re.fullmatch("[a-z]+", area) or area == "index" or not re.fullmatch(area + r"\.[a-z0-9_-]+", name):
        raise ValueError(f"Invalid subsystem {area} for {name}")
    if area in ("world", "weapon", "player", "force", "saber"):
        initial = name.split(".", 1)[1][:1]
        for last, suffix in (("f", "a-f"), ("m", "g-m"), ("s", "n-s")):
            if initial <= last:
                return area + "-" + suffix
        return area + "-t-z"
    return area


def _stem(base, lower):
    return base if not lower else base + "--" + lower.split(".", 1)[1]


def _layout(index):
    storage = index.pop("storage", None)
    if storage is None:
        return {}, {}
    if set(storage) != {"ranges", "fragments"}:
        raise ValueError("Invalid sourcemap storage index")
    ranges = storage["ranges"]
    fragments = storage["fragments"]
    for base, bounds in ranges.items():
        if bounds != sorted(set(bounds)) or any(_partition(k.split(".")[0], k) != base for k in bounds):
            raise ValueError(f"Invalid sourcemap range {base}")
    for name, count in fragments.items():
        if name not in index["order"] or type(count) is not int or count < 1:
            raise ValueError(f"Invalid sourcemap fragment index for {name}")
    return ranges, fragments


def _fragment_name(name, part):
    return f"{name}.part-{part:04d}.json"


def _parts(index):
    order = index["order"]
    if "responsibilities" in index or not isinstance(order, list) or len(set(order)) != len(order):
        raise ValueError("Invalid sourcemap index")
    ranges, fragments = _layout(index)
    files = {}
    for key in order:
        area = key.split(".")[0]
        base = _partition(area, key)
        bounds = ranges.get(base, [])
        at = bisect_right(bounds, key)
        stem = _stem(base, bounds[at - 1] if at else "")
        files.setdefault(stem + ".json", set()).add(key)
    return files, fragments


def _fragment_row(source, name, count, original=None):
    # Each entry assigns one complete value at its dictionary/list path.
    # Appending at the next index keeps histories ordered and rejects holes.
    root = {}
    # Write validation already owns the full register. Compare complete
    # values incrementally rather than reconstructing another oversized row.
    expected = _row_entries(original) if original is not None else None
    for part in range(count):
        file = source(_fragment_name(name, part))
        data = _read(file, True)
        if data.get("id") != name or data.get("part") != part or not data.get("entries"):
            raise ValueError(f"Invalid sourcemap fragment {file}")
        for entry in data["entries"]:
            if expected is not None:
                encoded = next(expected, None)
                if encoded is None or json.loads(encoded) != entry:
                    raise ValueError(f"Sourcemap fragment round trip failed: {file}")
                continue
            keys, value, *offset = entry
            parent = root
            for key in keys[:-1]:
                parent = parent[key]
            key = keys[-1]
            if offset and offset != [0]:
                if offset != [len(parent[key])] or not isinstance(value, str):
                    raise ValueError(f"Invalid string fragment in {file}")
                parent[key] += value
                continue
            if isinstance(parent, list) and key == len(parent):
                parent.append(value)
            elif isinstance(parent, dict) and isinstance(key, str) and key not in parent:
                parent[key] = value
            else:
                raise ValueError(f"Invalid sourcemap fragment path in {file}")
    if expected is not None:
        if next(expected, None) is not None:
            raise ValueError(f"Incomplete sourcemap fragments: {name}")
        return original
    return root


def _records(path, index, stage=None, originals=None):
    def source(name):
        if stage and (stage / name).is_file():
            return stage / name
        return path / name

    bounded = "storage" in index
    if bounded and source("index.json").stat().st_size > MAX_BYTES:
        raise ValueError("Oversized sourcemap index")
    files, fragments = _parts(index)
    expected = set(files) | {"index.json"}
    present = {file.name for file in path.glob("*.json")}
    if stage:
        present.update(file.name for file in stage.glob("*.json"))
    for key, count in fragments.items():
        if count > len(present):
            raise ValueError(f"Sourcemap fragment count mismatch for {key}")
        expected.update(_fragment_name(key, i) for i in range(count))
    if not stage and present - expected:
        raise ValueError(f"Misplaced sourcemap files: {sorted(present - expected)}")
    if expected - present:
        raise ValueError(f"Sourcemap index mismatch: {sorted(expected - present)}")
    for filename, names in files.items():
        file = source(filename)
        data = _read(file, bounded)
        if set(data) != {"responsibilities"}:
            raise ValueError(f"Invalid sourcemap file {file}")
        for row in data["responsibilities"]:
            name = row["id"]
            if name not in names or row["area"] != name.split(".")[0]:
                raise ValueError(f"Misplaced sourcemap responsibility in {file}")
            names.remove(name)
            if name in fragments:
                if set(row) != {"id", "area"}:
                    raise ValueError(f"Invalid sourcemap placeholder {name}")
                row = _fragment_row(source, name, fragments[name], originals[name] if originals is not None else None)
                if row["id"] != name or row["area"] != name.split(".")[0]:
                    raise ValueError(f"Misplaced sourcemap fragment {name}")
            yield row
        if names:
            raise ValueError(f"Sourcemap index mismatch: {sorted(names)}")
        del data


def load(path=ROOT, *, project=None):
    """Optionally project each decoded row before retaining it for a read-only report."""
    if path.is_file():
        register = _read(path)  # Legacy input and standalone test registers.
        if project:
            register["responsibilities"] = [project(row) for row in register["responsibilities"]]
        return register
    if not (path / "index.json").is_file():
        raise FileNotFoundError(f"Missing sourcemap index in {path}. Run git submodule update --init --recursive "
                                "-- tools/jkx/sourcemap from the repository root.")
    register = _read(path / "index.json")
    records = {row["id"]: project(row) if project else row for row in _records(path, register)}
    register["responsibilities"] = [records[key] for key in register.pop("order")]
    return register


def _compact(value):
    return json.dumps(value, separators=(",", ":"), ensure_ascii=False).encode("utf-8")


def _encode(value, depth, field=None):
    # Match render_block_value for descriptors and history without expanding
    # all of a large record's compact machine evidence into indented JSON.
    if not value or field == "descriptor" or not isinstance(value, (list, dict)):
        yield _compact(value)
        return
    obj = isinstance(value, dict)
    yield b"{" if obj else b"["
    child = b"  " * (depth + 1)
    for i, key in enumerate(value):
        yield (b",\n" if i else b"\n") + child
        if obj:
            yield _compact(key) + b": "
            yield from _encode(value[key], depth + 1, key)
        elif field == "history":
            yield _compact(key)
        else:
            yield from _encode(key, depth + 1)
    yield b"\n" + b"  " * depth + (b"}" if obj else b"]")


def _row_bytes(row):
    buf = bytearray(b"    ")
    for piece in _encode(row, 2):
        if len(buf) + len(piece) + len(_PREFIX) + len(_END) > MAX_BYTES:
            return None
        buf.extend(piece)
    return buf


def _entries(value, keys):
    # Split arrays (usually blockMap[].history) between complete records.
    # Structural markers let readers restore types without reserved user keys.
    if isinstance(value, (dict, list)):
        buf = bytearray()
        pieces = (_compact(value),) if len(keys) >= 2 and keys[-2] == "history" else _encode(value, 0, keys[-1])
        for piece in pieces:
            if len(buf) + len(piece) > MAX_BYTES // 4:
                break
            buf.extend(piece)
        else:
            yield b"[" + _compact(keys) + b"," + buf + b"]"
            return
        del buf
        obj = isinstance(value, dict)
        yield _compact([keys, {} if obj else []])
        for key, child in (value.items() if obj else enumerate(value)):
            yield from _entries(child, keys + [key])
    elif isinstance(value, str) and len(value) * 6 > MAX_BYTES // 2:
        # Even a single note may exceed the cap. Split at character
        # boundaries, budgeting for the longest JSON escape (\\u0000).
        size = MAX_BYTES // 12
        for start in range(0, len(value), size):
            yield _compact([keys, value[start:start + size], start])
    else:
        yield _compact([keys, value])


def _row_entries(row):
    for key, value in row.items():
        yield from _entries(value, [key])


def _fragments(row, emit):
    name = row["id"]
    part = 0
    buf = bytearray()
    end = b"\n]}\n"
    for entry in _row_entries(row):
        if buf and len(buf) + len(entry) + len(end) + 2 > MAX_BYTES:
            emit(_fragment_name(name, part), buf + end)
            part += 1
            buf.clear()
        if not buf:
            buf.extend(b'{"id":' + _compact(name) + b',"part":' + _compact(part) + b',"entries":[\n')
        else:
            buf.extend(b",\n")
        buf.extend(entry)
    emit(_fragment_name(name, part), buf + end)
    return part + 1


def _write_group(base, rows, bounds, fragments, emit):
    cuts = []
    lower = ""
    buf = bytearray(_PREFIX)
    for name in sorted(rows):
        row = rows[name]
        data = _row_bytes(row)
        if data is None:
            fragments[name] = _fragments(row, emit)
            data = _row_bytes({"id": name, "area": row["area"]})
            if data is None:
                raise ValueError(f"Oversized responsibility identifier: {name}")
        # Never move an existing cut to rebalance later ranges. A new
        # range starts only when its predecessor would exceed the cap.
        if len(buf) > len(_PREFIX):
            if name in bounds or len(buf) + len(data) + len(_END) + 2 > MAX_BYTES:
                emit(_stem(base, lower) + ".json", buf + _END)
                lower = name
                cuts.append(name)
                buf = bytearray(_PREFIX)
            else:
                buf.extend(b",\n")
        buf.extend(data)
    emit(_stem(base, lower) + ".json", buf + _END)
    return cuts


def write(path, register):
    if path == ROOT and not (path / "index.json").is_file():
        raise FileNotFoundError("Run git submodule update --init --recursive -- tools/jkx/sourcemap first")
    if "storage" in register or "order" in register:
        raise ValueError("Reserved sourcemap index field")
    rows = {}
    groups = {}
    for row in register["responsibilities"]:
        name = row["id"]
        base = _partition(row["area"], name)
        if name in rows:
            raise ValueError(f"Duplicate responsibility {name}")
        rows[name] = row
        groups.setdefault(base, {})[name] = row
    path.mkdir(exist_ok=True)
    old = set()
    ranges = {}
    present = {file.name for file in path.glob("*.json")}
    if (path / "index.json").exists():
        original = _read(path / "index.json")
        ranges = original.get("storage", {}).get("ranges", {})
        files, parts = _parts(original)
        old.update(files)
        old.add("index.json")
        for key, count in parts.items():
            if count > len(present):
                raise ValueError(f"Sourcemap fragment count mismatch for {key}")
            old.update(_fragment_name(key, i) for i in range(count))
    if present != old:
        raise ValueError(f"Unexpected sourcemap files: {sorted(present ^ old)}")

    # Stage only changed files on the same filesystem. A bad row or
    # encoding error must not publish half a migration or orphan old files.
    with tempfile.TemporaryDirectory(dir=path) as work:
        stage = Path(work)
        written = set()

        def emit(filename, data):
            if len(data) > MAX_BYTES:
                raise ValueError(f"Oversized sourcemap file: {filename}")
            if filename in written:
                raise ValueError(f"Duplicate sourcemap file: {filename}")
            written.add(filename)
            if filename not in old or (path / filename).read_bytes() != data:
                (stage / filename).write_bytes(data)

        cuts = {}
        fragments = {}
        for base, group in groups.items():
            lower = _write_group(base, group, ranges.get(base, []), fragments, emit)
            if lower:
                cuts[base] = lower
        index = {k: v for k, v in register.items() if k != "responsibilities"}
        index["order"] = list(rows)
        index["storage"] = {"ranges": cuts, "fragments": fragments}
        emit("index.json", (json.dumps(index, indent=2, ensure_ascii=False) + "\n").encode())
        check = _read((stage if (stage / "index.json").exists() else path) / "index.json")
        if check != index:
            raise ValueError("Sourcemap index round trip failed")
        for row in _records(path, check, stage, rows):
            if row != rows[row["id"]]:
                raise ValueError(f'Sourcemap round trip failed: {row["id"]}')
        for file in sorted(stage.glob("*.json"), key=lambda f: f.name == "index.json"):
            file.replace(path / file.name)
        for filename in old - written:
            (path / filename).unlink()
