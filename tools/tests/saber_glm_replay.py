# Copyright (C) 2026 JKX
"""Replay installed Outcast GLM contact geometry using a recorded JKX skeleton pose."""

import argparse
import re
import struct
from pathlib import Path
from zipfile import ZipFile

from saber_pose_replay import audit_armed_damage, f32, load_mesh, radius_interval
from saber_skinning_replay import aggregate, bind_matrices, compose, transform


def asset(base, name):
    for path in sorted(base.glob("assets*.pk3"), reverse=True):
        with ZipFile(path) as archive:
            try:
                return archive.read(name)
            except KeyError:
                continue
    raise FileNotFoundError(name)


def integer(data, offset):
    return struct.unpack_from("<i", data, offset)[0]


def name_at(data, offset):
    return data[offset:offset+64].split(b"\0", 1)[0].decode("ascii")


def source_surfaces(base, glm_name, mesh, model):
    glm = asset(base, glm_name)
    assert glm[:8] == b"2LGM\x06\0\0\0" and integer(glm, 160) == len(glm)
    gla = asset(base, name_at(glm, 72) + ".gla")
    assert gla[:8] == b"2LGA\x06\0\0\0" and integer(gla, 96) == len(gla)
    exported = mesh.read_text()
    joints = re.findall(r'^"([^"]+)" -?\d+ \(', exported, re.M)
    bone_count = integer(gla, 84)
    assert len(joints) == bone_count + 1 and bone_count == integer(glm, 140)
    native = [joints.index(name_at(gla, 100 + integer(gla, 100 + 4*i))) for i in range(bone_count)]
    lod_count, lod, surface_count = struct.unpack_from("<3i", glm, 144)
    assert lod_count > 0
    for _ in range(min(10, lod_count-1)):
        lod += integer(glm, lod)
    by_name = {}
    for i in range(surface_count):
        name = name_at(glm, 164 + integer(glm, 164 + 4*i))
        offset = lod + 4 + integer(glm, lod + 4 + 4*i)
        assert integer(glm, offset+4) == i and name not in by_name
        by_name[name] = offset
    surfaces = []
    names = re.findall(r'^name "([^"]+)"$', exported, re.M)
    assert len(names) == len(model[1])
    for name, (vertices, _, topology) in zip(names, model[1]):
        surface = by_name[name]
        count, vofs, faces, iofs, bones, bofs = struct.unpack_from("<6i", glm, surface+12)
        assert count == len(vertices) and faces == len(topology), name
        indices = struct.iter_unpack("<3i", glm[surface+iofs:surface+iofs+12*faces])
        assert list(indices) == topology, name
        refs = struct.unpack_from(f"<{bones}i", glm, surface+bofs)
        points = []
        for i in range(count):
            x, y, z, packed, *weights = struct.unpack_from("<3fI4B", glm, surface+vofs+32*i+12)
            influences = []
            total = 0.0
            size = (packed >> 30) + 1
            for j in range(size):
                joint = native[refs[(packed >> (5*j)) & 31]]
                bits = weights[j] | ((packed >> (12+2*j)) & 0x300)
                weight = f32(1-total) if j == size-1 else f32(bits*f32(1/1023))
                influences.append((joint, weight))
                total = f32(total+weight)
            points.append(((x, y, z, 1.0), influences))
        surfaces.append(points)
    return surfaces


def source_axes(point):
    x, y, z = point
    return y, -x, z


def replay(log, mesh, actor, base, glm):
    model = load_mesh(mesh)
    _, inverse = bind_matrices(mesh)
    surfaces = source_surfaces(base, glm, mesh, model)
    lines = log.read_text(errors="replace").splitlines()
    poses = {}
    depths = {}
    mismatches = set()
    rays = 0
    hits = 0
    worst = 0.0
    for i, line in enumerate(lines):
        if not line.startswith("SABER_PLAYER_RAY ") or f" target={actor} " not in line:
            continue
        rows = tuple(lines[i+2:i+2+len(inverse)])
        if rows not in poses:
            assert all(row.startswith(f"SABER_TRACE_JOINT {j} ") for j, row in enumerate(rows))
            joints = [tuple(map(f32, map(float, row.split()[2:]))) for row in rows]
            matrices = []
            for pose, inv in zip(joints, inverse):
                m = compose(pose, inv)
                # (x,y,z) in GLM space is (-y,x,z) in the converted bind pose.
                matrices.append(tuple(v for k in (0, 4, 8) for v in (m[k+1], -m[k], m[k+2], m[k+3])))
            posed = []
            for surface in surfaces:
                posed.append([source_axes(aggregate([tuple(f32(w*a) for a in transform(matrices[j], pt))
                                                     for j, w in influences])) for pt, influences in surface])
            poses[rows] = joints, posed
        joints, posed = poses[rows]
        start, end = (tuple(map(float, v.split())) for v in re.findall(r'\(([^)]+)\)', lines[i+1]))
        radius = float(re.search(r" radius=(\S+)", lines[i+1])[1])
        span = radius_interval(model, joints, source_axes(start), source_axes(end), radius, posed, (0, 1, 0))
        live = re.match(r"SABER_RADIUS_INTERVAL enter=(\S+) exit=(\S+)", lines[i+2+len(rows)])
        assert bool(span) == bool(live) == (int(re.search(r" spans=(\d+)$", line)[1]) > 0), (line, span, live)
        rays += 1
        if live:
            hits += 1
            near, far = map(float, live.groups())
            depths[i] = abs((span[1]-span[0]) - (far-near))
            error = max(abs(span[0]-near), abs(span[1]-far))
            worst = max(worst, error)
            if error >= 0.02:
                mismatches.add(i)
    assert rays, f"No logged rays for {actor}"
    print(f"{sum(map(len, surfaces))} GLM vertices on {len(surfaces)} surfaces; {rays} matching rays, "
          f"{hits} hits, {len(mismatches)} intervals outside 0.02 units, largest difference {worst:.6f}")
    if mismatches and actor in {"ally_target", "tavion"}:
        audit_armed_damage(lines, depths, mismatches, actor)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("mesh", type=Path)
    parser.add_argument("actor")
    parser.add_argument("base", type=Path, help="Installed Jedi Outcast GameData/base")
    parser.add_argument("glm", help="Retail model path inside the PK3")
    replay(**vars(parser.parse_args()))
