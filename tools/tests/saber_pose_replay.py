"""Replay Outcast's radius-trace triangle acceptance on logged, posed MD5 meshes."""

import math
import re
from collections import Counter


def load_mesh(path):
    text = path.read_text()
    joint_count = int(re.search(r"^numJoints (\d+)$", text, re.M)[1])
    surfaces = []
    for block in re.findall(r"^mesh \{(.*?)^\}", text, re.M | re.S):
        vertices = [(int(i), int(n)) for i, n in re.findall(r"^vert \d+ \( [^)]* \) (\d+) (\d+)$", block, re.M)]
        weights = [(int(j), float(w), tuple(map(float, xyz.split()))) for j, w, xyz in
                   re.findall(r"^weight \d+ (\d+) (\S+) \( (.*?) \)$", block, re.M)]
        triangles = [tuple(map(int, v.split())) for v in re.findall(r"^tri \d+ ([\d ]+)$", block, re.M)]
        assert vertices and triangles and weights, path
        surfaces.append((vertices, weights, triangles))
    assert surfaces, path
    return joint_count, surfaces


def dot(a, b):
    return sum(x*y for x, y in zip(a, b))


def cross(a, b):
    return (a[1]*b[2] - a[2]*b[1], a[2]*b[0] - a[0]*b[2], a[0]*b[1] - a[1]*b[0])


def normalize(v):
    return tuple(x / math.hypot(*v) for x in v)


def radius_hit(mesh, joints, start, end, radius):
    # G2_RadiusTracePolys rejects a triangle when all three vertices lie outside one slab.
    count, surfaces = mesh
    assert len(joints) == count and radius > 0
    ray = tuple(y-x for x, y in zip(start, end))
    length2 = dot(ray, ray)
    if not length2:
        return False
    side = cross(ray, (0, 0, 1))
    if dot(side, side) < 0.1:
        side = cross(ray, (-1, 0, 0))  # GLM +Y in converted model space.
    axis = normalize(side)
    other = normalize(cross(ray, side))
    for vertices, weights, triangles in surfaces:
        transformed = []
        for joint, weight, xyz in weights:
            matrix = joints[joint]
            transformed.append(tuple(weight * (dot(matrix[i:i+3], xyz) + matrix[i+3]) for i in (0, 4, 8)))
        codes = []
        for offset, size in vertices:
            terms = transformed[offset:offset+size]
            delta = tuple(sum(w[i] for w in terms) - start[i] for i in range(3))
            a, b, c = dot(delta, axis), dot(delta, other), dot(delta, ray)
            codes.append((a <= -radius) | ((a >= radius) << 1) | ((b <= -radius) << 2) |
                         ((b >= radius) << 3) | ((c <= 0) << 4) | ((c >= length2) << 5))
        if any(not (codes[a] & codes[b] & codes[c]) for a, b, c in triangles):
            return True
    return False


def compare_tavion(trace, models):
    meshes = [load_mesh(models / name) for name in ("tavion.md5mesh", "tavion_saber_trace.md5mesh")]
    lines = iter(trace.splitlines())
    totals = Counter()
    for line in lines:
        ray = re.fullmatch(r"SABER_PLAYER_RAY t=(\d+) target=tavion .* front=(\d) back=(\d) spans=(\d+)", line)
        if not ray:
            continue
        pose = re.fullmatch(r"SABER_TRACE_POSE joints=(\d+) radius=(\S+) start=\((.*?)\) end=\((.*?)\)", next(lines))
        assert pose, ray[0]
        joints = []
        for i in range(int(pose[1])):
            joint = next(lines).split()
            assert joint[:2] == ["SABER_TRACE_JOINT", str(i)] and len(joint) == 14
            joints.append(list(map(float, joint[2:])))
        start, end = (tuple(map(float, pose[k].split())) for k in (3, 4))
        hits = [radius_hit(mesh, joints, start, end, float(pose[2])) for mesh in meshes]
        outcome = (int(ray[4]) > 0, *hits)
        totals[outcome] += 1
        if len(set(outcome)) > 1:
            print(f"Tavion at {ray[1]} ms: native/display/trace {outcome}, ray {start} to {end}")
    assert totals, "No posed Tavion ray to compare"
    for outcome, total in sorted(totals.items()):
        print(f"Native / Ghoul2 display / Ghoul2 trace mesh candidate {outcome}: {total} rays")
