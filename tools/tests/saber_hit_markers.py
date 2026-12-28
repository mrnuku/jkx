# Copyright (C) 2026 JKX
"""Compare staged JKX hit-marker bindings with the authored Ghoul2 tag origins."""
import argparse
import math
import re
import struct
from pathlib import Path
from zipfile import ZipFile


def u32(data, offset):
    return struct.unpack_from("<I", data, offset)[0]


def name(data, offset):
    return data[offset:offset + 64].split(b"\0", 1)[0].decode("ascii")


def member(base, path):
    for archive in sorted(base.glob("*.pk3"), reverse=True):
        with ZipFile(archive) as pk3:
            for entry in pk3.namelist():
                if entry.lower() == path.lower():
                    return pk3.read(entry)
    raise ValueError(path)


def verify(base, model, declaration):
    mesh = member(base, f"models/players/{model}/model.glm")
    native = declaration.parents[1] / "models/jk2" / (declaration.stem.removeprefix("jk2_sight_") + ".md5mesh")
    bones = {}
    for joint, origin, quat in re.findall(r'^"([^"]+)" -?\d+ \( ([^()]+) \) \( ([^()]+) \)', native.read_text(), re.M):
        x, y, z = map(float, quat.split())
        w = -math.sqrt(max(0.0, 1 - x*x - y*y - z*z))
        px, py, pz = map(float, origin.split())
        bones[joint] = (1-2*(y*y+z*z), 2*(x*y-w*z), 2*(x*z+w*y), px,
                        2*(x*y+w*z), 1-2*(x*x+z*z), 2*(y*z-w*x), py,
                        2*(x*z-w*y), 2*(y*z+w*x), 1-2*(x*x+y*y), pz)
    fields = dict(re.findall(r'"([^"]+)"\s+"([^"]*)"', declaration.read_text()))
    previous = {"*r_hand": "rhand", "*l_hand": "lhand", "*l_leg_foot": "ltalus", "*r_leg_foot": "rtalus",
                "*hips_l_knee": "ltibia", "*hips_r_knee": "rtibia"}
    found = set()
    lod = u32(mesh, 148)
    for index in range(u32(mesh, 152)):
        surface = lod + 4 + u32(mesh, lod + 4 + 4 * index)
        tag_index = u32(mesh, surface + 4)
        tag = name(mesh, 164 + u32(mesh, 164 + tag_index * 4))
        if tag not in previous:
            continue
        vertex = surface + u32(mesh, surface + 16) + 64
        sx, sy, sz = struct.unpack_from("<3f", mesh, vertex + 12)
        target = (-sy, sx, sz)
        xyz = [0.0, 0.0, 0.0]
        total = 0.0
        for part in range(int(fields[tag])):
            matrix = bones[fields[f"{tag}_joint{part}"]]
            offset = list(map(float, fields[f"{tag}_offset{part}"].split())) + [1.0]
            weight = float(fields[f"{tag}_weight{part}"])
            for row in range(3):
                xyz[row] += weight * sum(c * v for c, v in zip(matrix[row*4:row*4+4], offset))
            total += weight
        error = math.dist(target, xyz)
        assert abs(total - 1) < 1e-5 and error < 0.001, (model, tag, total, error)
        old = math.dist(target, bones[previous[tag]][3::4])
        print(f"{model} {tag}: previous joint gap {old:.3f}, marker error {error:.6f}")
        found.add(tag)
    assert found and found == previous.keys() & fields.keys(), (model, found)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("retail", type=Path)
    parser.add_argument("model")
    parser.add_argument("declaration", type=Path)
    args = parser.parse_args()
    verify(args.retail, args.model, args.declaration)
