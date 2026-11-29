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


def radius_interval(mesh, joints, start, end, radius):
    # G2_RadiusTracePolys rejects a triangle when all three vertices lie outside one slab.
    count, surfaces = mesh
    assert len(joints) == count and radius > 0
    ray = tuple(y-x for x, y in zip(start, end))
    length2 = dot(ray, ray)
    if not length2:
        return None
    side = cross(ray, (0, 0, 1))
    if dot(side, side) < 0.1:
        side = cross(ray, (-1, 0, 0))  # GLM +Y in converted model space.
    axis = normalize(side)
    other = normalize(cross(ray, side))
    distances = []
    for vertices, weights, triangles in surfaces:
        transformed = []
        for joint, weight, xyz in weights:
            matrix = joints[joint]
            transformed.append(tuple(weight * (dot(matrix[i:i+3], xyz) + matrix[i+3]) for i in (0, 4, 8)))
        codes = []
        positions = []
        for offset, size in vertices:
            terms = transformed[offset:offset+size]
            delta = tuple(sum(w[i] for w in terms) - start[i] for i in range(3))
            positions.append(delta)
            a, b, c = dot(delta, axis), dot(delta, other), dot(delta, ray)
            codes.append((a <= -radius) | ((a >= radius) << 1) | ((b <= -radius) << 2) |
                         ((b >= radius) << 3) | ((c <= 0) << 4) | ((c >= length2) << 5))
        for a, b, c in triangles:
            if codes[a] & codes[b] & codes[c]:
                continue
            v = positions[a]
            normal = cross(tuple(y-x for x, y in zip(v, positions[b])), tuple(y-x for x, y in zip(v, positions[c])))
            denominator = dot(normal, ray)
            distance = math.hypot(*v) if abs(denominator) < 1e-8 else abs(dot(normal, v)/denominator)*math.sqrt(length2)
            distances.append(distance)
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
    lines = iter(enumerate(log_lines))
    totals = Counter()
    intervals = 0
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
        spans = [radius_interval(mesh, joints, start, end, float(pose[2])) for mesh in meshes]
        hits = [s is not None for s in spans]
        live = re.match(r"SABER_RADIUS_INTERVAL enter=(\S+) exit=(\S+)", log_lines[row+1])
        if live:
            values = tuple(map(float, live.groups()))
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
