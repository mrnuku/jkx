# Copyright (C) 2026 JKX
"""Compare two native JKX editor exports without modifying either map."""
import argparse
from collections import Counter
import hashlib
import json
import mmap
from pathlib import Path
import re


def geometry(path):
    """Count complete primitive definitions separately from entity key/value edits."""
    text = path.read_text(encoding="utf-8", errors="surrogateescape")
    primitives = Counter()
    shapes = Counter()
    entities = Counter()
    fields = Counter()
    classes = Counter()
    depth = 0
    for line in text.splitlines():
        line = line.strip()
        if not line or line.startswith("//"):
            continue
        if line == "{":
            depth += 1
            if depth == 1:
                keys = []
            elif depth == 2:
                primitive = []
        elif line == "}":
            if depth == 2:
                kind = primitive[0]
                signature = hashlib.sha256("\n".join(primitive).encode("utf-8", "surrogateescape")).digest()
                primitives[kind, signature] += 1
                if kind == "brushDef3":
                    planes = tuple(sorted(line.partition(")")[0] for line in primitive[1:]))
                    shapes[kind, planes] += 1
                elif kind in ("patchDef2", "patchDef3"):
                    # Omit the material and each control point's two texture coordinates.
                    points = tuple(re.findall(r"\(\s*([-.+\deE]+)\s+([-.+\deE]+)\s+([-.+\deE]+)"
                                              r"\s+[-.+\deE]+\s+[-.+\deE]+\s*\)", " ".join(primitive[3:])))
                    if not points:
                        raise ValueError(f"{path}: missing patch points")
                    shapes[kind, primitive[2], points] += 1
                else:
                    raise ValueError(f"{path}: unknown primitive {kind}")
            elif depth == 1:
                values = dict(keys)
                classes[values.get("classname", "")] += 1
                entities[tuple(sorted(keys))] += 1
                fields.update(keys)
            depth -= 1
        elif depth >= 2:
            primitive.append(line)
        elif depth == 1:
            pair = re.fullmatch(r'"([^"]+)"\s+"(.*)"', line)
            if not pair:
                raise ValueError(f"{path}: unexpected entity line {line[:64]}")
            keys.append(pair.groups())
    if depth or classes["worldspawn"] != 1:
        raise ValueError(f"Invalid editor export {path}")
    return primitives, entities, fields, classes, shapes


def compiled(path):
    proc = path.with_suffix(".proc")
    if not proc.is_file():
        return {}
    with proc.open("rb") as stream:
        with mmap.mmap(stream.fileno(), 0, access=mmap.ACCESS_READ) as data:
            counts = re.search(rb"numAreas = \*/ (\d+) /\* numIAP = \*/ (\d+)", data)
            if counts:
                return dict(areas=int(counts[1]), portals=int(counts[2]))
            if not re.search(rb'"_area0"', data):
                raise ValueError(f"No area models in {proc}")
            return dict(areas=1, portals=0)


def details(path):
    files = {}
    for ext in ("map", "cm", "proc"):
        source = path.with_suffix("." + ext)
        if source.exists():
            with source.open("rb") as stream:
                files[ext] = hashlib.file_digest(stream, "sha256").hexdigest()
    return dict(**compiled(path), **files)


def probes(path):
    """Classify authored point origins using the text proc's front/back tree."""
    text = path.read_text(encoding="utf-8", errors="surrogateescape")
    with path.with_suffix(".proc").open("rb") as stream:
        with mmap.mmap(stream.fileno(), 0, access=mmap.ACCESS_READ) as data:
            pos = data.find(b"\nnodes {")
            tree = data[pos:].split(b"}", 1)[0] if pos >= 0 else b""
    nodes = [(tuple(map(float, eq.split())), int(a), int(b))
             for eq, a, b in re.findall(rb"/\* node \d+ \*/ \( ([^()]+) \) (-?\d+) (-?\d+)", tree)]
    if not nodes:
        return {}
    if len(nodes) != int(re.search(rb"numNodes = \*/ (\d+)", tree)[1]):
        raise ValueError(f"Incomplete node list in {path}")
    result = {}
    for block in text.split("\n{\n"):
        c = re.search(r'^"classname" "([^"]+)"', block, re.M)
        origin = re.search(r'^"origin" "([^"]+)"', block, re.M)
        if not c or not origin:
            continue
        x, y, z = map(float, origin[1].split())
        index = 0
        for _ in range(len(nodes)):
            (a, b, d, offset), positive, negative = nodes[index]
            index = positive if a*x + b*y + d*z + offset > 0 else negative
            if index <= 0:
                break
        else:
            raise ValueError(f"Cycle in {path}")
        result[c[1], origin[1]] = -1 - index
    return result


def transitions(old, new):
    # Compare identical locations only. Area IDs may be renumbered.
    before, after = probes(old), probes(new)
    common = before.keys() & after.keys()
    return dict(compared=len(common),
                opened=sorted(k for k in common if before[k] < 0 <= after[k]),
                closed=sorted(k for k in common if after[k] < 0 <= before[k]))

def compare(old, new):
    a, b = geometry(old), geometry(new)
    result = dict(old=details(old), new=details(new))
    for label, src, dst in (("added", a, b), ("removed", b, a)):
        kinds = Counter()
        for (kind, _), n in (dst[0] - src[0]).items():
            kinds[kind] += n
        changes = Counter()
        for (key, _), n in (dst[2] - src[2]).items():
            changes[key] += n
        result[label] = dict(primitives=kinds, shapes=(dst[4] - src[4]).total(),
                             entities=(dst[1] - src[1]).total(),
                             keys=changes, classes=dst[3] - src[3])
    result['origins'] = transitions(old, new)
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("old", type=Path)
    parser.add_argument("new", type=Path)
    args = parser.parse_args()
    print(json.dumps(compare(args.old, args.new), indent=2))
