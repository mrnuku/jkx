# Copyright (C) 2026 JKX
"""Locate nearby worldspawn brush faces along a dmap pointfile without editing either file.

Use the matching native scene export, before editor reordering. Segment 0 starts
on the void side. Distances are to bounded faces in map units, not infinite
planes. Nearby faces are inspection leads, not proof of a leak or solidity.
Summary mode requires more than 1e-6 units of interior clearance. If nothing
crosses, it searches for overlapping projections onto nearly antiparallel
faces within the radius. It does not test whether a gap is unobstructed.
"""
import argparse
import json
import math
from pathlib import Path
import re

EPSILON = 1e-6  # Map units after normalizing brushDef3 planes.


def dot(a, b):
    return a[0]*b[0] + a[1]*b[1] + a[2]*b[2]


def add(a, b, scale=1):
    return tuple(x + scale*y for x, y in zip(a, b))


def vector(text, size):
    values = tuple(map(float, text.split()))
    if len(values) != size or not all(map(math.isfinite, values)):
        raise ValueError(f"Invalid coordinate list {text!r}")
    return values


def brushes(path):
    """Count every primitive (including patches) as dmap's entityPrimitive does."""
    depth = 0
    primitive = -1
    source = None
    world = False
    with path.open(encoding="utf-8-sig", errors="replace") as stream:
        for line, raw in enumerate(stream, 1):
            text = raw.strip()
            if depth == 1 and text.startswith("// source "):
                source = text[3:]
            if text == "{":
                if depth == 1:
                    primitive += 1
                    faces = []
                    brush = False
                depth += 1
            elif text == "}":
                depth -= 1
                if depth == 1:
                    if brush:
                        if len(faces) < 4:
                            raise ValueError(f"Incomplete brush at line {line}")
                        yield primitive, source, faces
                    source = None
                if depth == 0:
                    if not world:
                        raise ValueError("First entity must be worldspawn")
                    return
            elif depth == 1 and re.fullmatch(r'"classname"\s+"worldspawn"', text):
                world = True
            elif depth == 2 and text == "brushDef3":
                brush = True
            elif depth == 3 and brush and text.startswith("("):
                match = re.match(r'\(([^)]+)\).*?"([^"]+)"', text)
                if not match:
                    raise ValueError(f"Invalid face at line {line}")
                x, y, z, offset = vector(match[1], 4)
                length = math.hypot(x, y, z)
                if not length:
                    raise ValueError(f"Zero normal at line {line}")
                faces.append(((x/length, y/length, z/length), offset/length, line, match[2]))
    raise ValueError("Expected complete native worldspawn with one brace per line")


def clip(origin, direction, faces, low, high):
    """Intersect the parametric line with all outward-facing half spaces."""
    for normal, offset, *_ in faces:
        slack = -offset - dot(origin, normal)
        slope = dot(direction, normal)
        if abs(slope) < 1e-10:
            if slack < -1e-6:
                return None
        elif slope > 0:
            high = min(high, slack/slope)
        else:
            low = max(low, slack/slope)
        if low > high:
            return None
    return low, high


def minimum(origin, direction, low, high):
    """Parameter minimizing |origin + t direction| in an interval."""
    norm = dot(direction, direction)
    return max(low, min(high, -dot(origin, direction)/norm)) if norm else low


def closest(a, b, faces):
    delta = add(b, a, -1)
    best = None

    def consider(t, anchor, side):
        nonlocal best
        point = add(a, delta, t)
        candidate = math.dist(point, anchor), side, point, anchor
        if best is None or candidate < best:
            best = candidate

    for side, (normal, offset, *_) in enumerate(faces):
        # Project onto the face. The nearest point might instead lie on an
        # edge or vertex when the perpendicular falls outside the polygon.
        start = add(a, normal, -dot(a, normal)-offset)
        step = add(delta, normal, -dot(delta, normal))
        span = clip(start, step, faces, 0, 1)
        if span:
            t = minimum(add(a, start, -1), add(delta, step, -1), *span)
            consider(t, add(start, step, t), side)
        for other, distance, *_ in faces[side+1:]:
            # Intersect two planes, then clip their common line to the brush.
            across = add(other, normal, -dot(normal, other))
            length2 = dot(across, across)
            if length2 < 1e-18:
                continue
            base = add((0, 0, 0), normal, -offset)
            base = add(base, across, (-distance-dot(base, other))/length2)
            x, y, z = normal
            u, v, w = other
            axis = (y*w-z*v, z*u-x*w, x*v-y*u)
            limits = clip(base, axis, faces, -math.inf, math.inf)
            if not limits or not all(map(math.isfinite, limits)):
                continue
            for limit in limits:
                vertex = add(base, axis, limit)
                consider(minimum(add(a, vertex, -1), delta, 0, 1), vertex, side)
            relative = add(a, base, -1)
            start = add(base, axis, dot(relative, axis)/length2)
            step = add((0, 0, 0), axis, dot(delta, axis)/length2)
            span = clip(start, step, faces, 0, 1)
            if span:
                t = minimum(add(a, start, -1), add(delta, step, -1), *span)
                consider(t, add(start, step, t), side)
    return best


def trace(path, points, radius, nearest):
    segments = [dict(segment=i, start=a, end=b, hits=[]) for i, (a, b) in enumerate(zip(points, points[1:]))]
    count = 0
    for primitive, source, faces in brushes(path):
        count += 1
        for segment in segments:
            a, b = segment["start"], segment["end"]
            # A separating face rejects the entire segment before edge tests.
            if any(dot(n, a)+d > radius and dot(n, b)+d > radius for n, d, *_ in faces):
                continue
            result = closest(a, b, faces)
            if not result or result[0] > radius:
                continue
            distance, side, point, anchor = result
            normal, offset, line, material = faces[side]
            hits = segment["hits"]
            hits.append(dict(distance=distance, primitive=primitive, source=source, side=side,
                             line=line, plane=(*normal, offset), material=material, point=point, anchor=anchor))
            hits.sort(key=lambda hit: hit["distance"])
            del hits[nearest:]
    if not count:
        raise ValueError("No worldspawn brushDef3 primitives")
    return segments


def face_info(faces, side):
    normal, offset, line, material = faces[side]
    return dict(side=side, line=line, plane=(*normal, offset), material=material)


def interior(a, b, faces):
    """Clip to the true boundary, requiring some clearance from every plane."""
    low, high = 0., 1.
    entry = exit_side = None
    for side, (normal, offset, *_) in enumerate(faces):
        start = dot(a, normal) + offset
        end = dot(b, normal) + offset
        if start >= -EPSILON and end >= -EPSILON:
            return None
        if start >= 0:
            t = start / (start - end)
            if t >= low:
                low, entry = t, side
        elif end >= 0:
            t = start / (start - end)
            if t <= high:
                high, exit_side = t, side
        if low >= high:
            return None
    delta = add(b, a, -1)
    # A corner graze can intersect the original polyhedron without entering
    # its interior to numerical precision. Check the inset only for survivors.
    inset = ((n, d + EPSILON) for n, d, *_ in faces)
    span = clip(a, delta, inset, low, high)
    if not span or span[0] >= span[1]:
        return None
    return low, high, entry, exit_side


def gap_candidates(a, delta, primitive, source, faces, radius):
    """Find path intervals whose perpendicular foot is on the finite face."""
    span = clip(a, delta, ((n, d-radius) for n, d, *_ in faces), 0, 1)
    if not span:
        return
    for side, (normal, offset, *_) in enumerate(faces):
        outside = (tuple(-x for x in normal), EPSILON-offset)
        front = clip(a, delta, [outside], *span)
        if not front:
            continue
        base = add(a, normal, -dot(a, normal)-offset)
        step = add(delta, normal, -dot(delta, normal))
        overlap = clip(base, step, faces, *front)
        if overlap and overlap[0] < overlap[1]:
            yield dict(primitive=primitive, source=source, **face_info(faces, side)), overlap


def narrow_gap(nearby, segments, radius):
    """Find a pair facing each other at the same path position."""
    best = None
    for index, (a, delta) in enumerate(segments):
        candidates = []
        for brush in nearby[index]:
            for face, (lo, hi) in gap_candidates(a, delta, *brush, radius):
                normal = face["plane"][:3]
                for other, (left, right) in candidates:
                    if face["primitive"] == other["primitive"] or dot(normal, other["plane"]) > -0.999999:
                        continue
                    low, high = max(lo, left), min(hi, right)
                    if low >= high:
                        continue
                    point = add(a, delta, (low + high) / 2)
                    pair = []
                    for item in (face, other):
                        plane = item["plane"]
                        distance = dot(plane, point) + plane[3]
                        pair.append(dict(item, anchor=add(point, plane[:3], -distance), distance=distance))
                    width = math.dist(pair[0]["anchor"], pair[1]["anchor"])
                    if min(f["distance"] for f in pair) > 0 and (best is None or width < best["width"]):
                        best = dict(segment=index, point=point, width=width, faces=pair)
                candidates.append((face, (lo, hi)))
    return best


def summary(path, points, radius):
    """Collect all traversals, merging consecutive segments inside one brush."""
    segments = [(a, add(b, a, -1)) for a, b in zip(points, points[1:])]
    nearby = [[] for _ in segments]
    crossings = []
    count = 0
    for primitive, source, faces in brushes(path):
        count += 1
        active = None
        for i, (a, delta) in enumerate(segments):
            if not any(delta):
                continue
            b = points[i+1]
            result = interior(a, b, faces)
            if not result:
                active = None
                if not crossings and not any(dot(n, a)+d > radius and dot(n, b)+d > radius
                                             for n, d, *_ in faces):
                    nearby[i].append((primitive, source, faces))
                continue
            low, high, entry, exit_side = result
            if active is None or entry is not None:
                active = dict(primitive=primitive, source=source, length=0.,
                              entry=dict(segment=i, point=add(a, delta, low),
                                         face=face_info(faces, entry) if entry is not None else None))
                crossings.append(active)
            active["length"] += math.hypot(*delta) * (high-low)
            active["exit"] = dict(segment=i, point=add(a, delta, high),
                                  face=face_info(faces, exit_side) if exit_side is not None else None)
            if exit_side is not None:
                active = None
    if not count:
        raise ValueError("No worldspawn brushDef3 primitives")
    crossings.sort(key=lambda hit: (hit["entry"]["segment"],
                                    math.dist(points[hit["entry"]["segment"]], hit["entry"]["point"])))
    return dict(brushes=count, crossed=len({hit["primitive"] for hit in crossings}),
                crossings=crossings, gap=None if crossings else narrow_gap(nearby, segments, radius))


def fmt(coords):
    return " ".join(f"{value:.5f}" for value in coords)


def describe(face):
    if not face:
        return "pointfile endpoint inside"
    return f"side {face['side']} line {face['line']} plane ({fmt(face['plane'])}) {face['material']}"


def print_summary(report):
    print(f"{report['crossed']} of {report['brushes']} brush interiors crossed. Geometry only, cause unknown.")
    for hit in report["crossings"]:
        print(f"primitive {hit['primitive']} {hit['source'] or ''} length {hit['length']:.5f}")
        for key in ("entry", "exit"):
            event = hit[key]
            print(f"  {key} segment {event['segment']} ({fmt(event['point'])}) {describe(event['face'])}")
    gap = report["gap"]
    if gap:
        print(f"Opposing faces {gap['width']:.5f} apart at segment {gap['segment']} ({fmt(gap['point'])})")
        for face in gap["faces"]:
            print(f"  primitive {face['primitive']} {face['source'] or ''} ({fmt(face['anchor'])}) {describe(face)}")
    elif not report["crossings"]:
        print("No opposing bounded faces found within radius.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("map", type=Path)
    parser.add_argument("lin", nargs="?", type=Path, help="Defaults to the adjacent .lin")
    parser.add_argument("--radius", type=float, default=16, help="Maximum distance in map units")
    parser.add_argument("--nearest", type=int, default=3, help="Maximum distinct brushes per segment")
    parser.add_argument("--json", action="store_true")
    parser.add_argument("--summary", action="store_true",
                        help="All interior crossings, or a nearby opposing face pair if none cross")
    args = parser.parse_args()
    if not math.isfinite(args.radius) or args.radius < 0 or args.nearest < 1:
        parser.error("Expected finite nonnegative radius and positive nearest count")
    lin = args.lin or args.map.with_suffix(".lin")
    try:
        points = [vector(line, 3) for line in lin.read_text().splitlines() if line.strip()]
        if len(points) < 2:
            raise ValueError("Expected at least two pointfile coordinates")
        if args.summary:
            result = summary(args.map, points, args.radius)
        else:
            result = trace(args.map, points, args.radius, args.nearest)
    except (ValueError, OSError) as exc:
        parser.error(str(exc))
    if args.json:
        print(json.dumps(result, indent=2))
        return
    print("Void toward seed. World entity 0, primitive and side zero-based, file line one-based.")
    if args.summary:
        print_summary(result)
        return
    for segment in result:
        print(f"{segment['segment']}  ({fmt(segment['start'])}) -> ({fmt(segment['end'])})")
        for hit in segment["hits"]:
            print(f"  {hit['distance']:.5f}  primitive {hit['primitive']} side {hit['side']} "
                  f"line {hit['line']}  {hit['source'] or ''}  {hit['material']}\n"
                  f"    path ({fmt(hit['point'])}) face ({fmt(hit['anchor'])}) plane ({fmt(hit['plane'])})")


if __name__ == "__main__":
    main()
