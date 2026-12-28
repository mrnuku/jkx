# Copyright (C) 2026 JKX
"""Qualify Q3 brush siblings against dmap's world triangles before trimming the residual LWO."""
from collections import defaultdict
from pathlib import Path
import csv
import io
import os
import re
import struct


def _chunks(data):
    if data[:4] != b"FORM" or data[8:12] != b"LWO2" or int.from_bytes(data[4:8], "big") + 8 != len(data):
        raise ValueError("Invalid converter LWO2")
    offset = 12
    while offset < len(data):
        tag, size = struct.unpack_from(">4sI", data, offset)
        offset += 8
        if offset + size > len(data):
            raise ValueError("Truncated LWO chunk")
        yield tag, data[offset:offset + size]
        offset += size + size % 2


def _vx(data, offset):
    size = 4 if data[offset] == 255 else 2
    return int.from_bytes(data[offset:offset + size], "big") & 0xffffff, offset + size


def _encode_vx(value):
    return struct.pack(">H", value) if value < 0xff00 else struct.pack(">I", value | 0xff000000)


def _chunk(tag, data):
    return tag + struct.pack(">I", len(data)) + data + bytes(len(data) % 2)


def _records(data):
    size = 4 * int.from_bytes(data[4:6], "big")
    offset = (data.index(0, 6) + 2) & ~1
    while offset < len(data):
        i, offset = _vx(data, offset)
        yield i, data[offset:offset + size]
        offset += size


class Residual:
    def __init__(self, chunks):
        self.chunks = chunks
        content = dict(chunks)
        self.candidates = list(struct.iter_unpack(">4I", content.get(b"Q3SG", b"")))
        self.materials = [name.decode() for name in content[b"TAGS"].split(b"\0") if name]
        xyz = [(x, y, z) for x, z, y in struct.iter_unpack(">3f", content[b"PNTS"])]
        uv = next(data for tag, data in chunks if tag == b"VMAP" and data.startswith(b"TXUV"))
        normals = next(data for tag, data in chunks if tag == b"VMAP" and data.startswith(b"NORM"))
        st = dict((i, struct.unpack(">2f", value)) for i, value in _records(uv))
        normal = dict((i, struct.unpack(">3f", value)) for i, value in _records(normals))
        self.vertices = [(*p, st[i][0], 1 - st[i][1], normal[i][0], normal[i][2], normal[i][1])
                         for i, p in enumerate(xyz)]
        data = content[b"POLS"]
        self.faces = []
        offset = 4
        while offset < len(data):
            if data[offset:offset + 2] != b"\x00\x03":
                raise ValueError("Expected triangulated converter LWO")
            offset += 2
            tri = []
            for _ in range(3):
                i, offset = _vx(data, offset)
                tri.append(i)
            self.faces.append(tri)
        data = content[b"PTAG"]
        self.tags = {}
        offset = 4
        while offset < len(data):
            i, offset = _vx(data, offset)
            self.tags[i] = int.from_bytes(data[offset:offset + 2], "big")
            offset += 2

    def filtered(self, removed):
        keep = [i for i in range(len(self.faces)) if i not in removed]
        vertices = sorted({v for i in keep for v in self.faces[i]})
        indices = {v: i for i, v in enumerate(vertices)}
        result = bytearray(b"LWO2")
        for tag, data in self.chunks:
            if tag == b"Q3SG":
                continue
            if tag == b"PNTS":
                data = b"".join(data[12*v:12*v+12] for v in vertices)
            elif tag == b"VMAP":
                header = (data.index(0, 6) + 2) & ~1
                data = data[:header] + b"".join(_encode_vx(indices[v]) + val for v, val in _records(data) if v in indices)
            elif tag == b"POLS":
                data = b"FACE" + b"".join(b"\x00\x03" + b"".join(_encode_vx(indices[v]) for v in self.faces[i]) for i in keep)
            elif tag == b"PTAG":
                data = b"SURF" + b"".join(_encode_vx(j) + struct.pack(">H", self.tags[i]) for j, i in enumerate(keep))
            elif tag not in (b"TAGS", b"SURF"):
                raise ValueError(f"Unexpected converter chunk {tag!r}")
            result.extend(_chunk(tag, data))
        return _chunk(b"FORM", result)


def _world_triangles(proc, materials, brush_models=None):
    result = defaultdict(list)
    for model in proc.split('\nmodel { /* name = */ "')[1:]:
        name = model.partition('"')[0]
        world = re.fullmatch(r'_area\d+', name)
        if not world and (brush_models is None or name not in brush_models):
            continue
        for block in re.finditer(r'/\* surface \d+ \*/ \{ "([^"]+)" /\* numVerts = \*/ (\d+) /\* numIndexes = \*/ (\d+)\s*(.*?)\n\}', model, re.S):
            material, nv, ni, body = block.groups()
            if material not in materials:
                continue
            vertices = [tuple(map(float, v.split()[:8])) for v in re.findall(r'\(([^()]*)\)', body)]
            indices = list(map(int, body[body.rfind(")") + 1:].split()))
            if len(vertices) != int(nv) or len(indices) != int(ni) or len(indices) % 3:
                raise ValueError("Incomplete dmap surface")
            for i in range(0, len(indices), 3):
                tri = [vertices[k] for k in indices[i:i+3]]
                result[material if world else (name, material)].append((_bounds(tri), tri))
    return result


def _bounds(tri):
    return tuple((min(v[k] for v in tri), max(v[k] for v in tri)) for k in range(3))


def _cross(a, b, c):
    return (b[0]-a[0])*(c[1]-a[1]) - (b[1]-a[1])*(c[0]-a[0])


def _split(poly, a, b):
    """Partition a convex polygon by an oriented edge."""
    inside, outside = [], []
    p = poly[-1]
    d = _cross(a, b, p)
    for q in poly:
        e = _cross(a, b, q)
        if (e >= 0) != (d >= 0):
            t = d / (d-e)
            cut = (p[0]+t*(q[0]-p[0]), p[1]+t*(q[1]-p[1]))
            inside.append(cut)
            outside.append(cut)
        (inside if e >= 0 else outside).append(q)
        p, d = q, e
    return inside, outside


def _area(poly):
    return abs(sum(_cross(poly[0], poly[i], poly[i+1]) for i in range(1, len(poly)-1))) if len(poly) >= 3 else 0


def _covered(source, targets, repeating):
    # Subtract the union of matching output triangles in source barycentric space.
    # Overlapping output triangles cannot double-count coverage or hide a hole.
    p, q, r = source
    bounds = _bounds(source)
    axis = max(range(3), key=lambda k: abs(p[5+k]))
    x, y = (axis + 1) % 3, (axis + 2) % 3
    def project(v):
        return v[x], v[y]
    a, b, c = map(project, source)
    area = _cross(a, b, c)
    if abs(area) < 1e-10:
        return False
    remains = [[(0, 0), (1, 0), (0, 1)]]
    for box, tri in targets:
        if any(lo > t+0.01 or hi < s-0.01 for (lo, hi), (s, t) in zip(box, bounds)):
            continue
        if any(sum(u[k]*p[k] for k in (5, 6, 7)) < .9999 for u in tri):
            continue
        footprint = []
        errors = []
        for v in tri:
            pos = project(v)
            s, t = _cross(a, pos, c)/area, _cross(a, b, pos)/area
            def interp(k):
                return p[k] + s*(q[k]-p[k]) + t*(r[k]-p[k])
            if abs(interp(axis) - v[axis]) > 0.01:
                break
            footprint.append((s, t))
            errors.append((interp(3)-v[3], interp(4)-v[4]))
        if len(footprint) != 3:
            continue
        shift = tuple(round(f) if repeating else 0 for f in errors[0])
        if any(abs(e[k]-shift[k]) > .001 for e in errors for k in (0, 1)):
            continue
        winding = _cross(*footprint)
        if abs(winding) < 1e-14:
            continue
        if winding < 0:
            footprint.reverse()
        left = []
        for poly in remains:
            for i in range(3):
                poly, outside = _split(poly, footprint[i-1], footprint[i])
                if _area(outside) > 1e-12:
                    left.append(outside)
                if _area(poly) <= 1e-12:
                    break
        remains = left
        if not remains:
            return True
        if len(remains) > 256:
            return False
    return sum(map(_area, remains)) < 1e-9


def _brush_reference(bsp_path, mapped, rows):
    """Collect the retail triangles of each independently compiled nonblocking brush."""
    source = bsp_path.read_bytes()
    if source[:8] != b"RBSP\x01\x00\x00\x00":
        raise ValueError("Expected a Raven RBSP v1 for brush coverage")
    lumps = list(struct.iter_unpack("<II", source[8:152]))

    def record(lump, index, stride, fmt):
        offset, size = lumps[lump]
        if index < 0 or (index + 1) * stride > size or offset + size > len(source):
            raise ValueError("Invalid retail geometry record in coverage input")
        return struct.unpack_from(fmt, source, offset + index * stride)

    # The converter writes a draw ID immediately before each linked visible plane.
    refs = defaultdict(list)
    materials = {}
    for block in re.findall(r'// nonblocking source brush\n(.*?)// end nonblocking source brush', mapped, re.S):
        model = re.search(r'^"name" "(q3_render_brush_\d+)"$', block, re.M)[1]
        for sid, material in re.findall(r'// draw surface (\d+)\n\{\nbrushDef3\n\{\n[^\n]*?"([^"]+)"', block):
            row = rows[int(sid)]
            key = model, material
            materials[model, row["material"]] = material
            refs[key].append(int(sid))
    for sid, row in rows.items():
        model = "q3_render_brush_" + row["brush"]
        material = materials.get((model, row["material"]))
        if row["status"] == "check-compiled-coverage" and material:
            refs[model, material].append(sid)
    geometry = {}
    modes = {}
    for key, ids in refs.items():
        modes[key] = all(rows[sid]["uv"] == "repeat" for sid in ids)
        triangles = []
        for sid in ids:
            _, _, kind, first, nv, start, ni = record(13, sid, 148, "<7i")
            if kind != 1 or ni % 3:
                raise ValueError("Invalid planar reference")
            points = []
            for i in range(nv):
                vertex = record(10, first+i, 80, "<16f")
                points.append(vertex[:5] + vertex[13:16])
            for i in range(0, ni, 3):
                indices = [record(11, start+i+j, 4, "<i")[0] for j in range(3)]
                if any(v < 0 or v >= nv for v in indices):
                    raise ValueError("Invalid triangle in retail brush coverage reference")
                tri = [points[v] for v in indices]
                triangles.append((_bounds(tri), tri))
        geometry[key] = triangles
    return geometry, modes


def qualify(map_path: Path, compile_probe, bsp_path: Path):
    """Compile without inline models. Publish only after proving each whole source fragment."""
    mapped = map_path.read_text(encoding="utf-8")
    if '"q3_brush_world" "1"' not in mapped:
        return
    if '"name" "q3_source_world"' in mapped:
        raise ValueError("Brush-world map still depends on the residual model")
    game = next(p.parent for p in map_path.parents if p.name == "maps")
    base = game / "reports" / map_path.relative_to(game / "maps")
    lwo = base.with_suffix(".residual.lwo")
    table = base.with_suffix(".surfaces.tsv")
    with table.open(encoding="utf-8", newline="") as stream:
        rows = list(csv.DictReader(stream, delimiter="\t"))
    by_source = {int(row["surface"]): row for row in rows}
    if len(by_source) != len(rows):
        raise ValueError("Duplicate BSP surface in ownership report")
    residual = Residual(list(_chunks(lwo.read_bytes()))) if lwo.exists() else None
    targets = {}
    brush_models = set(re.findall(r'^"name" "(q3_render_brush_\d+)"$', mapped, re.M))
    probe = map_path.with_stem(map_path.stem + "_siblings")
    if any(probe.parent.glob(probe.stem + ".*")):
        raise FileExistsError(f"Prior sibling proof output exists at {probe}")
    references, modes = _brush_reference(bsp_path, mapped, by_source)
    if references or (residual and residual.candidates):
        # Exclude inline model triangles from the world coverage proof.
        text = re.sub(r'(?im)^"(inline|inlineAllStatics)" "[^"\n]*"$', r'"\1" "0"', mapped)
        with probe.open("x", encoding="utf-8") as output:
            output.write(text)
        try:
            compile_probe(probe)
            proc = probe.with_suffix(".proc").read_text(encoding="utf-8")
            targets = _world_triangles(proc, {k[1] for k in references} | (set(residual.materials) if residual else set()), brush_models)
        finally:
            for suffix in (".map", ".proc", ".lin", ".reg", ".prt"):
                probe.with_suffix(suffix).unlink(missing_ok=True)
    # A compiled translucent cap must also avoid painting outside the retail union.
    excess = {}
    for key, original in references.items():
        failures = sum(not _covered(tri, original, modes.get(key, False)) for _, tri in targets[key])
        if failures:
            excess[key] = failures
    reverse = "model\tmaterial\ttriangles_outside_or_uv_mismatch\n"
    reverse += "".join(f"{model}\t{mat}\t{n}\n" for (model, mat), n in sorted(excess.items()))
    _publish(base.with_suffix(".reverse.tsv"), reverse.encode("utf-8"))
    removed = set()
    accepted = 0
    for source, first, count, repeating in (residual.candidates if residual else ()):
        if not count or first + count > len(residual.faces):
            raise ValueError(f"Invalid candidate polygon range for BSP surface {source}")
        faces = range(first, first+count)
        row = by_source[source]
        brush = "q3_render_brush_" + row["brush"]
        material = residual.materials[residual.tags[first]]
        candidates = targets[(brush, material) if brush in brush_models else material]
        if (brush, material) in excess:
            row["status"] = "reverse-coverage-unproven"
            continue
        if all(_covered([residual.vertices[v] for v in residual.faces[i]], candidates, repeating) for i in faces):
            row["status"] = "verified-brush"
            removed.update(faces)
            accepted += 1
        else:
            row["status"] = "incomplete-compiled-coverage"
    output = io.StringIO(newline="")
    writer = csv.DictWriter(output, fieldnames=("surface", "type", "material", "triangles", "brush", "side", "wave", "uv", "status"),
                            delimiter="\t", lineterminator="\n")
    writer.writeheader()
    for row in rows:
        if row["status"] == "check-compiled-coverage":
            row["status"] = "unsupported-material-proof"
        writer.writerow(row)
    unhandled = base.with_suffix(".unhandled.lwo")
    if residual and len(removed) < len(residual.faces):
        _publish(unhandled, residual.filtered(removed))
    else:
        unhandled.unlink(missing_ok=True)
    _publish(base.with_suffix(".coverage.tsv"), output.getvalue().encode("utf-8"))
    print(f"{map_path.stem}: {accepted} verified siblings, {len(removed)} triangles removed from the diagnostic mesh", flush=True)


def _publish(path, data):
    pending = path.with_suffix(path.suffix + ".siblings.pending")
    with pending.open("xb") as output:
        try:
            output.write(data)
        except BaseException:
            output.close()
            pending.unlink()
            raise
    try:
        os.replace(pending, path)
    finally:
        pending.unlink(missing_ok=True)
