# Copyright (C) 2026 JKX
"""Verify campaign placement reuse against independent, scene-owned converter output."""

import hashlib
import re
import struct
from zipfile import ZipFile


# Source entity numbers matter: cargo_sm and the rock also have unrelated
# placements already using the title model in the independent scene.
KEJIM = {
    "imp_mine/tank": ("1f4d5cb4", (143, 1448, 1449)),
    "kejim/crate_02": ("aceccd1d", (1017, 1635, 1636, 1637, 1638)),
    "cinematics/raven_cockpit": ("fea381f4", (1392,)),
    "kejim/cargo_small": ("08f58a6e", (1667, 1668)),
    "kejim/crate_04": ("36dadef1", (198,)),
    "cairn/light": ("50ed7d81", (261, 1027)),
    "imp_mine/crate": ("ff315b3b", (386, 683, 684, 1069, 1070)),
    "cairn/barrels": ("2a7e406c", (387,)),
    "cairn/cargo_sm": ("3ab3140a", (388, 1646)),
    "kejim/crate_01": ("af92acb1", (390,)),
    "kejim/weaponsrung": ("349b99e1", (92,)),
}
ROCK = "models/jk3/map_objects/desert/rock"
# Both representations occur in the same independent Yavin1b manifest.
ROCK_MD3 = "9df8fa8a16f48222f0bd9c306d5ae14f6f809e32fd728f53e9bfb12f8fdd04a4"
ROCK_LWO = "6b6b287150aeae11d5d16afa384ed95fdf57fa55cd9ed71d39f4e0fca6bdc7b8"


def _chunks(data):
    if data[:4] != b"FORM" or data[8:12] != b"LWO2" or int.from_bytes(data[4:8], "big") != len(data) - 8:
        raise ValueError("Invalid LWO2 envelope")
    offset = 12
    while offset < len(data):
        if len(data) - offset < 8:
            raise ValueError("Truncated LWO chunk")
        kind, size = struct.unpack_from(">4sI", data, offset)
        offset += 8
        end = offset + size
        if end + size % 2 > len(data) or (size % 2 and data[end]):
            raise ValueError(f"Invalid LWO chunk {kind}")
        yield kind, data[offset:end]
        offset = end + size % 2


def _strings(data):
    while data:
        end = data.index(0)
        size = end + 1 + (end + 1) % 2
        if not end or size > len(data) or any(data[end:size]):
            raise ValueError("Invalid padded LWO tag")
        data, name = data[size:], data[:end].decode("ascii")
        yield name, data


def loose_lwo_signature(data: bytes, bindings: dict[str, str]) -> bytes:
    """Undo only the named TAGS and SURF strings, retaining all geometry and indices."""
    tags, surfaces, geometry = [], [], set()
    result = bytearray(b"FORM\0\0\0\0LWO2")
    for kind, body in _chunks(data):
        if kind in (b"PNTS", b"POLS", b"PTAG"):
            if not body or kind in geometry or (kind == b"PTAG" and not body.startswith(b"SURF")):
                raise ValueError(f"Invalid LWO geometry chunk {kind}")
            geometry.add(kind)
        if kind in (b"TAGS", b"SURF"):
            if kind == b"TAGS" and (tags or not body):
                raise ValueError("Repeated or empty LWO TAGS")
            renamed = bytearray()
            for name, tail in _strings(body):
                if name not in bindings:
                    raise ValueError(f"Unexpected LWO material {name}")
                encoded = bindings[name].encode("ascii") + b"\0"
                renamed.extend(encoded + b"\0" * (len(encoded) % 2))
                if kind == b"SURF":
                    surfaces.append(name)
                    renamed.extend(tail)
                    break
                tags.append(name)
            body = renamed
        result.extend(struct.pack(">4sI", kind, len(body)))
        result.extend(body)
        result.extend(b"\0" * (len(body) % 2))
    if (len(geometry) != 3 or not tags or set(tags) != bindings.keys() or len(tags) != len(bindings)
            or surfaces != tags or len(set(bindings.values())) != len(tags)):
        raise ValueError("LWO material table differs from surface bindings")
    struct.pack_into(">I", result, 4, len(result) - 8)
    return bytes(result)


def _placements(title):
    if title == "jk2":
        for path, (key, ids) in KEJIM.items():
            yield ids, f"models/jk2/kejim_post_prop_{ids[0]}.lwo", f"models/map_objects/{path}.lwo", key
    else:
        yield (562,), ROCK + ".md3", ROCK + ".lwo", None


def loose_scene_signature(data: bytes, title, scene) -> bytes:
    """Reverse only the model key of each known relocated entity for whole-map hashing."""
    if (title, scene) not in (("jk2", "kejim_post"), ("jk3", "yavin1b")):
        return data
    pending = {i: (old, new) for ids, old, new, _ in _placements(title) for i in ids}

    def restore(match):
        block = match.group()
        source = re.search(rb'^"q3_source_entity" "(\d+)"$', block, re.M)
        if not source or int(source[1]) not in pending:
            return block
        old, new = pending.pop(int(source[1]))
        key = f'"model" "{new}"'.encode()
        if block.count(key) != 1 or (title == "jk3" and b'"model_frames" "1"\n' not in block):
            raise ValueError(f"Incorrect {scene} placement for {source[1]!r}: {new}")
        return block.replace(key, f'"model" "{old}"'.encode())

    restored = re.sub(rb"\{[^{}]*\}", restore, data)
    if pending:
        raise ValueError(f"Missing relocated placements in {scene}: {sorted(pending)}")
    return restored


def _prop_bindings(archive, path, key, stem):
    data = archive.read(path)
    tags = next((body for kind, body in _chunks(data) if kind == b"TAGS"), b"")
    bindings = {}
    for name, _ in _strings(tags):
        if not re.fullmatch(rf"textures/jk2/md3_{key}_md3_\d+/material", name):
            raise ValueError(f"Unexpected {path} binding {name}")
        bindings[name] = name.replace(f"md3_{key}", stem)
    return loose_lwo_signature(data, bindings), bindings


def _sidecars(bindings, names):
    for current, original in bindings.items():
        src, dst = (name.removeprefix("textures/").removesuffix("/material") for name in (original, current))
        yield f"materials/{src}.mtr", f"materials/{dst}.mtr"
        extensions = [ext for ext in ("image", "shader") if f"source/{dst}.{ext}" in names]
        if len(extensions) != 1:
            raise ValueError(f"Invalid source records for {current}")
        yield f"source/{src}.{extensions[0]}", f"source/{dst}.{extensions[0]}"


def check_scene_bindings(files, owners, title):
    scene = "kejim_post" if title == "jk2" else "yavin1b"
    pack = f"assets_{title}1.pk4"
    maps = f"maps_{title}.pk4"
    with ZipFile(files[maps]) as archive:
        loose_scene_signature(archive.read(f"maps/{title}/{scene}.map"), title, scene)
        if title == "jk3":
            # Scale-like suffixes also occur in original models and cast
            # derivatives. Check only the shapes placed by the two maps.
            shapes = set()
            for stem, count in (("yavin1", 42), ("yavin1b", 59)):
                data = archive.read(f"maps/jk3/{stem}.map")
                placed = set(re.findall(rb'"model" "(models/jk3/map_objects/[^"]+\.lwo)"', data))
                derived = {path.decode("ascii") for path in placed
                           if re.search(rb"_(?:x[.\d]+y[.\d]+z[.\d]+|[.\d]+x|yavin1b?_\d+)\.lwo$", path)}
                if len(derived) != count or any(owners.get(key) != maps for key in derived):
                    raise ValueError(f"Incorrect scene model ownership in {stem}")
                shapes.update(derived)
            if len(shapes) != 64:
                raise ValueError("Expected 37 shared Yavin scene models")
    with ZipFile(files[pack]) as archive:
        for ids, old, new, key in _placements(title):
            if old in owners or owners.get(new) != pack:
                raise ValueError(f"Unexpected scene model ownership {old} -> {new}")
            if title == "jk3":
                if hashlib.sha256(archive.read(new)).hexdigest() != ROCK_LWO:
                    raise ValueError("Incorrect single-frame desert rock")
                continue
            _, bindings = _prop_bindings(archive, new, key, f"kejim_post_prop_{ids[0]}")
            for src, dst in _sidecars(bindings, owners):
                if src in owners or owners.get(dst) != pack or not archive.read(dst):
                    raise ValueError(f"Unexpected prop dependency {src} -> {dst}")


def compare_scene_bindings(root, expected, owners, changes, relocated):
    """Validate loose geometry, declaration syntax, source records and the displaced MD3."""
    from jkx_setup_recipes import binding_record

    for title, scene in (("jk2", "kejim_post"), ("jk3", "yavin1b")):
        if f"maps/{title}/{scene}.map" not in expected:
            continue
        pack = f"assets_{title}1.pk4"
        with ZipFile(root / pack) as archive:
            for ids, old, new, key in _placements(title):
                if old in owners or old not in expected:
                    raise ValueError(f"Unexpected scene model {old}")
                if title == "jk3":
                    if (expected[old] != ROCK_MD3 or expected.get(new) != ROCK_LWO
                            or hashlib.sha256(archive.read(new)).hexdigest() != ROCK_LWO):
                        raise ValueError("Unexpected Yavin1b rock representations")
                else:
                    stem = f"kejim_post_prop_{ids[0]}"
                    data, bindings = _prop_bindings(archive, new, key, stem)
                    if hashlib.sha256(data).hexdigest() != expected[old]:
                        raise ValueError(f"Changed LWO geometry or material tags for {old}")
                    for src, dst in _sidecars(bindings, archive.NameToInfo):
                        if src in owners or src not in expected:
                            raise ValueError(f"Unexpected prop sidecar {src}")
                        data = archive.read(dst)
                        if src.endswith(".mtr"):
                            data = data.replace(f"textures/jk2/md3_{key}_".encode(), f"textures/jk2/{stem}_".encode())
                            changes[src] = binding_record(src, data)
                        elif hashlib.sha256(data).hexdigest() != expected[src]:
                            raise ValueError(f"Changed prop source for {src}")
                        owners[src] = pack
                        relocated.add(src)
                owners[old] = pack
                relocated.add(old)
