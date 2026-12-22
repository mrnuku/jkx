"""Store one ordered schema 5 register across the JKX subsystem files."""
import json
from pathlib import Path
import re
import tempfile

ROOT = Path(__file__).with_name("sourcemap")


def unique(pairs):
    result = dict(pairs)
    if len(result) != len(pairs):
        raise ValueError("Duplicate JSON key")
    return result


def _read(path):
    return json.loads(path.read_bytes(), object_pairs_hook=unique)


def _partition(area, name):
    # Stable boundaries keep unrelated reviews in their original files.
    if area in ("world", "weapon", "player", "force", "saber"):
        initial = name.split(".", 1)[1][:1]
        for last, suffix in (("f", "a-f"), ("m", "g-m"), ("s", "n-s")):
            if initial <= last:
                return area + "-" + suffix
        return area + "-t-z"
    return area


def _group(rows):
    groups = {}
    seen = set()
    for row in rows:
        area = row["area"]
        name = row["id"]
        if not re.fullmatch("[a-z]+", area) or area == "index" or not name.startswith(area + "."):
            raise ValueError(f"Invalid subsystem {area} for {name}")
        if name in seen:
            raise ValueError(f"Duplicate responsibility {name}")
        seen.add(name)
        groups.setdefault(_partition(area, name), []).append(row)
    return groups


def load(path=ROOT):
    if path.is_file():
        return _read(path)  # Legacy input and standalone test registers.
    register = _read(path / "index.json")
    order = register.pop("order")
    if "responsibilities" in register or not isinstance(order, list) or len(set(order)) != len(order):
        raise ValueError("Invalid sourcemap index")
    records = {}
    for file in sorted(path.glob("*.json")):
        if file.name == "index.json":
            continue
        data = _read(file)
        if set(data) != {"responsibilities"} or set(_group(data["responsibilities"])) != {file.stem}:
            raise ValueError(f"Misplaced sourcemap responsibility in {file}")
        for row in data["responsibilities"]:
            if row["id"] in records:
                raise ValueError(f"Duplicate sourcemap responsibility in {file}")
            records[row["id"]] = row
    if records.keys() != set(order):
        raise ValueError(f"Sourcemap index mismatch: {sorted(records.keys() ^ set(order))}")
    register["responsibilities"] = [records[key] for key in order]
    return register


def _publish(path, text):
    data = text.encode("utf8")
    if path.exists() and path.read_bytes() == data:
        return
    with tempfile.NamedTemporaryFile(dir=path.parent, delete=False) as handle:
        temp = Path(handle.name)
        handle.write(data)
    try:
        temp.replace(path)
    finally:
        temp.unlink(missing_ok=True)


def write(path, register):
    from sourcemap_blocks import render_links
    groups = _group(register["responsibilities"])
    index = {k: v for k, v in register.items() if k != "responsibilities"}
    index["order"] = [row["id"] for row in register["responsibilities"]]
    files = {"index.json": json.dumps(index, indent=2, ensure_ascii=False) + "\n"}
    for partition, rows in groups.items():
        part = {"responsibilities": rows}
        files[partition + ".json"] = render_links(json.dumps(part, indent=2, ensure_ascii=False), part) + "\n"
    path.mkdir(exist_ok=True)
    extra = {file.name for file in path.glob("*.json")} - files.keys()
    if extra:
        raise ValueError(f"Unexpected sourcemap files: {sorted(extra)}")
    for name, text in files.items():
        _publish(path / name, text)
    if load(path) != register:
        raise ValueError("Sourcemap round trip failed")
