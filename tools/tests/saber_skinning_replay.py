# Copyright (C) 2026 JKX
"""Compare recorded saber contact vertices to both native MD5 skinning paths."""

import argparse
import math
import re
from pathlib import Path

from saber_pose_replay import audit_armed_damage, f32, load_mesh, radius_interval, retail_plane_distance


def dot(a, b):
    result = 0.0
    for x, y in zip(a, b):
        result = f32(result + f32(x * y))
    return result


def transform(matrix, point):
    return tuple(dot(matrix[i:i+4], point) for i in (0, 4, 8))


def bind_matrices(path):
    joints = re.findall(r'^"[^"]+" -?\d+ \( ([^)]+?) \) \( ([^)]+?) \)$', path.read_text(), re.M)
    bind, inverse = [], []
    for translation, rotation in joints:
        t = tuple(map(f32, map(float, translation.split())))
        x, y, z = map(f32, map(float, rotation.split()))
        w = f32(math.sqrt(abs(f32(1 - dot((x, y, z), (x, y, z))))))
        xx, xy, xz, yy, yz, zz, wx, wy, wz = (f32(2*a*b) for a, b in
            ((x,x), (x,y), (x,z), (y,y), (y,z), (z,z), (w,x), (w,y), (w,z)))
        rot = (f32(1-f32(yy+zz)), f32(xy+wz), f32(xz-wy),
               f32(xy-wz), f32(1-f32(xx+zz)), f32(yz+wx),
               f32(xz+wy), f32(yz-wx), f32(1-f32(xx+yy)))
        bind.append(tuple(value for i in range(3) for value in (*rot[3*i:3*i+3], t[i])))
        inverse.append(tuple(value for i in range(3) for value in (*rot[i::3], -dot(t, rot[i::3]))))
    return bind, inverse


def aggregate(terms):
    return tuple(dot(axis, (1.0,) * len(axis)) for axis in zip(*terms))


def compose(pose, inverse):
    return tuple(f32(dot(pose[i:i+3], inverse[j::4]) + (pose[i+3] if j == 3 else 0))
                 for i in (0, 4, 8) for j in range(4))


def vertices(path):
    count, meshes = load_mesh(path)
    bind, inverse = bind_matrices(path)
    assert count == len(bind)
    result = []
    triangles = []
    for verts, weights, indices in meshes:
        offset = len(result)
        triangles.extend(tuple(offset+i for i in face) for face in indices)
        for start, size in verts:
            influences = []
            for joint, weight, xyz in weights[start:start+size]:
                w = f32(weight)
                influences.append((joint, w, tuple(f32(f32(x)*w) for x in xyz) + (w,)))
            base = aggregate([transform(bind[j], v) for j, _, v in influences])
            result.append((influences, base + (1.0,)))
    return inverse, result, triangles, (count, meshes)


def compare(log, mesh, actor):
    inverse, verts, triangles, model = vertices(mesh)
    depth_errors = {}
    mismatches = set()
    ray_count = 0
    intervals = 0
    lines = log.read_text(errors="replace").splitlines()
    errors = [[], [], []]
    plane_errors = [[], [], []]
    samples = set()
    cache = {}
    for i, line in enumerate(lines):
        if not line.startswith("SABER_PLAYER_RAY ") or f" target={actor} " not in line:
            continue
        pts = []
        prev = i-1
        while prev >= 0 and lines[prev].startswith("SABER_TRACE_TRI "):
            pts.append(tuple(tuple(map(f32, map(float, v.split()))) for v in re.findall(r'\(([^)]+)\)', lines[prev])))
            prev -= 1
        rows = tuple(lines[i+2:i+2+len(inverse)])
        if rows not in cache:
            assert all(row.startswith("SABER_TRACE_JOINT ") for row in rows), line
            pose = [tuple(map(f32, map(float, row.split()[2:]))) for row in rows]
            palette = [compose(p, inv) for p, inv in zip(pose, inverse)]
            positions = []
            for influences, base in verts:
                direct = aggregate([transform(pose[j], v) for j, _, v in influences])
                blend = aggregate([tuple(f32(m*w) for m in palette[j]) for j, w, _ in influences])
                # Ghoul2 transforms the original bind vertex by each bone,
                # then adds the weighted positions. This comparison still
                # starts from the converted MD5 bind vertex and weights.
                per_bone = aggregate([tuple(f32(x*w) for x in transform(palette[j], base))
                                      for j, w, _ in influences])
                positions.append((direct, transform(blend, base), per_bone))
            posed_surfaces = []
            offset = 0
            for surface_verts, _, _ in model[1]:
                end_vertex = offset + len(surface_verts)
                posed_surfaces.append([p[1] for p in positions[offset:end_vertex]])
                offset = end_vertex
            cache[rows] = positions, pose, posed_surfaces
        start, end = (tuple(map(f32, map(float, v.split()))) for v in re.findall(r'\(([^)]+)\)', lines[i+1]))
        positions, pose, posed_surfaces = cache[rows]
        radius = float(re.search(r" radius=(\S+)", lines[i+1])[1])
        span = radius_interval(model, pose, start, end, radius, posed_surfaces)
        reported = re.match(r"SABER_RADIUS_INTERVAL enter=(\S+) exit=(\S+)", lines[i+2+len(rows)])
        assert bool(reported) == bool(span) == bool(pts), line
        if reported:
            assert all(abs(a-float(b)) < 0.02 for a, b in zip(span, reported.groups())), (line, span)
            intervals += 1
        ray_count += 1
        per_bone_distances = []
        for points in pts:
            face = min(triangles, key=lambda face: sum(math.dist(pt, positions[v][0])
                                                       for pt, v in zip(points, face)))
            for k in range(3):
                expected = retail_plane_distance(*(positions[v][k] for v in face), start, end)
                if k == 2:
                    per_bone_distances.append(expected)
                plane_errors[k].append(abs(expected-retail_plane_distance(*points, start, end)))
            for pt, v in zip(points, face):
                if (rows, pt) in samples:
                    continue
                samples.add((rows, pt))
                pair = positions[v]
                for k in range(3):
                    errors[k].append(math.dist(pt, pair[k]))
        if reported:
            entry, exit_distance = map(float, reported.groups())
            near = min(per_bone_distances)
            far = max(per_bone_distances) if len(pts) > 1 and max(per_bone_distances) else math.dist(start, end)
            depth_errors[i] = abs((far - near) - (exit_distance - entry))
            if max(abs(near - entry), abs(far - exit_distance)) >= 0.02:
                mismatches.add(i)
    if mismatches and actor in {"ally_target", "tavion"}:
        print("Damage impact of per-bone arithmetic on the recorded triangles:")
        audit_armed_damage(lines, depth_errors, mismatches, actor)
    print(f"Reconstructed {ray_count} ray outcomes including {intervals} entry/exit pairs")
    assert samples, "No posed triangle samples for actor"
    for name, err, planes in zip(("weighted joint-local", "blended inverse-bind", "Ghoul2 order on MD5"), errors, plane_errors):
        print(f"{name}: {sum(e == 0 for e in err)}/{len(err)} exact vertices, max error {max(err):.9g} units; "
              f"{sum(e < 0.02 for e in planes)}/{len(planes)} plane distances within 0.02, max error {max(planes):.9g}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("mesh", type=Path)
    parser.add_argument("actor")
    args = parser.parse_args()
    compare(args.log, args.mesh, args.actor)
