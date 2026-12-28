# Copyright (C) 2026 JKX
"""Select original Kejim corridor render triangles and collision without reprojecting UVs."""
import re
import struct

LOW = (2920, -1024, -1080)
HIGH = (3952, 640, -464)
NUMBER = r"[-+.\deE]+"


def overlaps(lo, hi):
    return all(a <= d and c <= b for a, b, c, d in zip(lo, hi, LOW, HIGH))


def point_bounds(points):
    axes = list(zip(*points))
    return [min(a) for a in axes], [max(a) for a in axes]


def collision_inside(block):
    if block.startswith("brushDef"):
        lo, hi = [-float("inf")] * 3, [float("inf")] * 3
        for line in block.splitlines():
            if not line.startswith("( "):
                continue
            x, y, z, d = map(float, line[2:line.index(" )")].split())
            for i, value in enumerate((x, y, z)):
                if value == 1 and x*x + y*y + z*z == 1:
                    hi[i] = min(hi[i], -d)
                if value == -1 and x*x + y*y + z*z == 1:
                    lo[i] = max(lo[i], d)
        return overlaps(lo, hi)
    points = re.findall(rf"\( ({NUMBER}) ({NUMBER}) ({NUMBER}) {NUMBER} {NUMBER} \)", block)
    return bool(points) and overlaps(*point_bounds([tuple(map(float, v)) for v in points]))


def chunks(data):
    i = 12
    while i < len(data):
        tag, size = struct.unpack_from(">4sI", data, i)
        yield tag, data[i+8:i+8+size]
        i += 8 + size + size % 2


def chunk(tag, data):
    return struct.pack(">4sI", tag, len(data)) + data + bytes(len(data) % 2)


def index(data, offset):
    if data[offset] == 255:
        return int.from_bytes(data[offset+1:offset+4], "big"), offset + 4
    return struct.unpack_from(">H", data, offset)[0], offset + 2


def world_points(pnts):
    return [(x, y, z) for x, z, y in struct.iter_unpack(">fff", pnts)]


def crop_mesh(source, destination):
    blocks = list(chunks(source.read_bytes()))
    whole = dict(blocks)
    points = world_points(whole[b"PNTS"])
    polys = whole[b"POLS"]
    selected = {}
    used = {}
    faces = bytearray(b"FACE")
    i, face = 4, 0
    while i < len(polys):
        n = struct.unpack_from(">H", polys, i)[0]
        i += 2
        ids = []
        for _ in range(n):
            vertex, i = index(polys, i)
            ids.append(vertex)
        if overlaps(*point_bounds([points[v] for v in ids])):
            selected[face] = len(selected)
            faces.extend(struct.pack(">H", n))
            for v in ids:
                faces.extend(struct.pack(">H", used.setdefault(v, len(used))))
        face += 1
    if not used or max(len(selected), len(used)) >= 0xff00:
        raise ValueError("Unexpected corridor mesh size")
    out = []
    for tag, data in blocks:
        if tag == b"PNTS":
            data = b"".join(data[v*12:v*12+12] for v in used)
        elif tag == b"POLS":
            data = faces
        elif tag == b"VMAP":
            stride = 4 * struct.unpack_from(">H", data, 4)[0]
            i = data.index(0, 6) + 1
            i += i % 2
            values = bytearray(data[:i])
            while i < len(data):
                v, i = index(data, i)
                if v in used:
                    values.extend(struct.pack(">H", used[v]) + data[i:i+stride])
                i += stride
            data = values
        elif tag == b"PTAG":
            values = bytearray(data[:4])
            i = 4
            while i < len(data):
                face, i = index(data, i)
                if face in selected:
                    values.extend(struct.pack(">H", selected[face]) + data[i:i+2])
                i += 2
            data = values
        elif tag not in (b"TAGS", b"SURF"):
            raise ValueError(f"Unhandled world mesh chunk {tag!r}")
        out.append(chunk(tag, data))
    destination.write_bytes(chunk(b"FORM", b"LWO2" + b"".join(out)))
    return len(selected)
