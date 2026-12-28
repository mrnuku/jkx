# Copyright (C) 2026 JKX
"""Replay Outcast's radius-trace triangle acceptance on logged, posed MD5 meshes."""

import math
import re
from collections import Counter
from ctypes import c_float


def f32(value):
    return c_float(value).value


def retail_plane_distance(a, b, c, start, end):
    """G2_RadiusTracePolys on already posed vertices, with float intermediates."""
    def sub(x, y):
        return tuple(f32(i - j) for i, j in zip(x, y))

    def det(i, j, k, m):
        return f32(f32(i * j) - f32(k * m))

    def product(x, y):
        return f32(f32(f32(x[0] * y[0]) + f32(x[1] * y[1])) + f32(x[2] * y[2]))

    def length(x):
        return f32(math.sqrt(product(x, x)))

    ab, ac, ray = sub(b, a), sub(c, a), sub(end, start)
    normal = tuple(det(ab[i], ac[j], ab[j], ac[i]) for i, j in ((1, 2), (2, 0), (0, 1)))
    divisor = product(normal, ray)
    if abs(divisor) < 1e-8:
        fraction = f32(length(sub(a, start)) / length(ray))
    else:
        plane = product((a[0], b[0], c[0]), (det(b[1], c[2], c[1], b[2]),
                                              det(c[1], a[2], a[1], c[2]),
                                              det(a[1], b[2], b[1], a[2])))
        fraction = f32(f32(plane - product(normal, start)) / divisor)
    point = tuple(f32(s + f32(fraction * d)) for s, d in zip(start, ray))
    return length(sub(point, start))


def load_mesh(path):
    text = path.read_text()
    joint_count = int(re.search(r"^numJoints (\d+)$", text, re.M)[1])
    surfaces = []
    for block in re.findall(r"^mesh \{(.*?)^\}", text, re.M | re.S):
        vertices = [(int(i), int(n)) for i, n in re.findall(r"^vert \d+ \( [^)]* \) (\d+) (\d+)$", block, re.M)]
        weights = [(int(j), float(w), tuple(map(float, xyz.split()))) for j, w, xyz in
                   re.findall(r"^weight \d+ (\d+) (\S+) \( (.*?) \)$", block, re.M)]
        # idMD5Mesh keeps equal-weight influences in their original order.
        for first, count in vertices:
            weights[first:first+count] = sorted(weights[first:first+count], key=lambda v: f32(v[1]), reverse=True)
        triangles = [tuple(map(int, v.split())) for v in re.findall(r"^tri \d+ ([\d ]+)$", block, re.M)]
        assert vertices and triangles and weights, path
        surfaces.append((vertices, weights, triangles))
    assert surfaces, path
    return joint_count, surfaces


def dot(a, b):
    x, y, z = (f32(i*j) for i, j in zip(a, b))
    return f32(f32(x+y)+z)


def cross(a, b):
    return tuple(f32(f32(a[i]*b[j])-f32(a[j]*b[i])) for i, j in ((1, 2), (2, 0), (0, 1)))


def normalize(v):
    inverse = f32(1 / f32(math.sqrt(dot(v, v))))
    return tuple(f32(x * inverse) for x in v)


def skin_joint_local(vertices, weights, joints):
    transformed = []
    for joint, weight, xyz in weights:
        matrix = joints[joint]
        w = f32(weight)
        base = tuple(f32(f32(x) * w) for x in xyz) + (w,)
        coords = []
        for i in (0, 4, 8):
            a, b, c, d = (f32(x * y) for x, y in zip(matrix[i:i+4], base))
            coords.append(f32(f32(f32(a + b) + c) + d))
        transformed.append(coords)
    positions = []
    for offset, size in vertices:
        position = transformed[offset]
        for term in transformed[offset+1:offset+size]:
            position = tuple(f32(a + b) for a, b in zip(position, term))
        positions.append(position)
    return positions


def radius_interval(mesh, joints, start, end, radius, posed_surfaces=None, fallback_axis=(-1, 0, 0)):
    # G2_RadiusTracePolys rejects a triangle when all three vertices lie outside one slab.
    count, surfaces = mesh
    assert len(joints) == count and radius > 0
    start, end = (tuple(map(f32, v)) for v in (start, end))
    joints = [tuple(map(f32, m)) for m in joints]
    ray = tuple(f32(y-x) for x, y in zip(start, end))
    length2 = dot(ray, ray)
    if not length2:
        return None
    side = cross(ray, (0, 0, 1))
    if dot(side, side) < 0.1:
        side = cross(ray, fallback_axis)
    scale = f32(0.5 / radius)
    axis = tuple(f32(x*scale) for x in normalize(side))
    other = tuple(f32(x*scale) for x in normalize(cross(ray, side)))
    depth = tuple(f32(x/length2) for x in ray)
    distances = []
    for index, (vertices, weights, triangles) in enumerate(surfaces):
        positions = (posed_surfaces[index] if posed_surfaces is not None else
                     skin_joint_local(vertices, weights, joints))
        codes = []
        for position in positions:
            delta = tuple(f32(a - b) for a, b in zip(position, start))
            a, b, c = f32(dot(delta, axis)+0.5), f32(dot(delta, other)+0.5), dot(delta, depth)
            codes.append((a <= 0) | ((a >= 1) << 1) | ((b <= 0) << 2) |
                         ((b >= 1) << 3) | ((c <= 0) << 4) | ((c >= 1) << 5))
        for a, b, c in triangles:
            if codes[a] & codes[b] & codes[c]:
                continue
            distances.append(retail_plane_distance(positions[a], positions[b], positions[c], start, end))
            if len(distances) == 16:
                break
        if len(distances) == 16:
            break
    if distances:
        return min(distances), max(distances) if len(distances) > 1 and max(distances) else math.sqrt(length2)
    return None


def compare_actor(trace, models, actor, model):
    meshes = [load_mesh(models / (model + suffix)) for suffix in (".md5mesh", "_saber_trace.md5mesh")]
    log_lines = trace.splitlines()
    has_triangles = any(line.startswith("SABER_TRACE_TRI ") for line in log_lines)
    lines = iter(enumerate(log_lines))
    totals = Counter()
    intervals = 0
    triangle_count = 0
    max_plane_error = 0.0
    depth_errors = {}
    discrepancies = []
    for line_index, line in lines:
        ray = re.fullmatch(rf"SABER_PLAYER_RAY t=(\d+) target={re.escape(actor)} .* front=(\d) back=(\d) spans=(\d+)", line)
        if not ray:
            continue
        pose = re.fullmatch(r"SABER_TRACE_POSE joints=(\d+) radius=(\S+) start=\((.*?)\) end=\((.*?)\)", next(lines)[1])
        assert pose, ray[0]
        joints = []
        for i in range(int(pose[1])):
            row, data = next(lines)
            joint = data.split()
            assert joint[:2] == ["SABER_TRACE_JOINT", str(i)] and len(joint) == 14
            joints.append(list(map(float, joint[2:])))
        start, end = (tuple(map(float, pose[k].split())) for k in (3, 4))
        previous = line_index - 1
        distances = []
        while previous >= 0 and log_lines[previous].startswith("SABER_TRACE_TRI "):
            triangle = re.fullmatch(r"SABER_TRACE_TRI a=\((.*?)\) b=\((.*?)\) c=\((.*?)\) distance=(\S+)", log_lines[previous])
            assert triangle, log_lines[previous]
            points = [tuple(f32(float(x)) for x in xyz.split()) for xyz in (*triangle.groups()[:3], pose[3], pose[4])]
            distance = retail_plane_distance(*points)
            distances.append(distance)
            error = abs(distance - float(triangle[4]))
            assert error < 0.02, (ray[0], triangle[0], distance)
            max_plane_error = max(max_plane_error, error)
            triangle_count += 1
            previous -= 1
        spans = [radius_interval(mesh, joints, start, end, float(pose[2])) for mesh in meshes]
        hits = [s is not None for s in spans]
        live = re.match(r"SABER_RADIUS_INTERVAL enter=(\S+) exit=(\S+)", log_lines[row+1])
        if has_triangles:
            assert bool(distances) == bool(live) and len(distances) <= 16, ray[0]
        if live:
            values = tuple(map(float, live.groups()))
            if distances:
                exit_distance = max(distances) if len(distances) > 1 and max(distances) else math.dist(start, end)
                assert all(abs(a-b) < 0.02 for a, b in zip(values, (min(distances), exit_distance))), ray[0]
            assert spans[1], (ray[0], values)
            depth_errors[line_index] = abs((values[1] - values[0]) - (spans[1][1] - spans[1][0]))
            if any(abs(x-y) >= 0.02 for x, y in zip(values, spans[1])):
                discrepancies.append((line_index, ray[0], values, spans[1]))
            intervals += 1
        outcome = (int(ray[4]) > 0, *hits)
        totals[outcome] += 1
        if len(set(outcome)) > 1:
            print(f"{actor} at {ray[1]} ms: native/display/trace {outcome}, ray {start} to {end}")
    assert totals, f"No posed {actor} ray to compare"
    print(f"Compared {intervals} live entry/exit pairs with the authored trace mesh")
    if triangle_count:
        print(f"Checked {triangle_count} live triangle distances against retail plane arithmetic; maximum error {max_plane_error:.8f}")
    for outcome, total in sorted(totals.items()):
        print(f"Native / Ghoul2 display / Ghoul2 trace mesh candidate {outcome}: {total} rays")
    # If every live ray missed, there are no intervals. The replay must still
    # reject any authored hit that the live resolver missed.
    assert not any(live != authored for live, _, authored in totals), totals
    if discrepancies and (actor, model) in {("ally_target", "luke"), ("tavion", "tavion")}:
        audit_armed_damage(log_lines, depth_errors, {row for row, *_ in discrepancies}, actor)
    assert not discrepancies, discrepancies
    return intervals


def audit_armed_damage(lines, depth_errors, discrepancies, actor):
    """Bound the effect of replayed depths alone on hits against a saber wielder."""
    name = re.escape(actor)
    held_ticks = {m[1] for line in lines if
                  (m := re.match(rf"SABER_POSE t=(\d+) actor={name} ", line))}
    errors = []
    affected = False
    fraction = 0.0
    quarters = 0
    sweep = None
    for i, line in enumerate(lines):
        if i in depth_errors:
            errors.append(depth_errors[i])
            affected |= i in discrepancies
        sample = re.match(rf"SABER_HIT_LOCATION t=\d+ victim={name} .*?fraction=(\S+) quarters=(\d+)", line)
        if sample and float(sample[1]) > fraction:
            fraction, quarters = float(sample[1]), int(sample[2])
        end = re.match(r"SABER_PLAYER_SWEEP t=(\d+) .*?baseDamage=(\S+)", line)
        if end:
            # The moving ray multiplier is at most one; the stationary ray uses four.
            # ceil(x) can move by at most ceil(abs(delta)). Include all rays in the pass.
            rate = float(end[2])
            margin = sum(math.ceil(error * 4 * rate) for error in errors)
            sweep = (end[1], margin, fraction, quarters, rate) if affected else None
            errors, affected, fraction, quarters = [], False, 0.0, 0
        hit = re.match(rf"JKX_DUELIST_HIT player1 {name} -?\d+ t=(\d+) damage=(\d+) .*?total=(\S+)", line)
        if hit and sweep and hit[1] == sweep[0]:
            if actor == "tavion" and hit[1] not in held_ticks:
                print(f"{actor} at {hit[1]} ms: held blade unconfirmed; armed cap unverified")
                continue
            _, margin, fraction, quarters, rate = sweep
            total = float(hit[3])
            cap = 50 * fraction * rate
            lower = max(0.0, total - margin) * quarters / 4
            # Allow for the single-precision location constants when testing saturation.
            result = "stays capped" if lower > cap + 0.01 else "requires exact damage replay"
            print(f"{actor} at {hit[1]} ms: raw {total:g} +/- {margin}, weighted minimum {lower:g}, "
                  f"location cap {cap:g}, health loss {hit[2]}: {result}")
