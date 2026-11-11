#!/usr/bin/env python3
"""Measure static geometric light overlap on native Q4 MAP/PROC receivers."""

import argparse
from array import array
from bisect import bisect_left
from dataclasses import dataclass
import hashlib
import json
import math
from pathlib import Path, PurePosixPath
import re
import statistics
import sys
import zipfile


MAX_INPUT_BYTES = 96 * 1024 * 1024
MAX_TRIANGLES = 1_000_000
MAX_TESTS = 64_000_000
MAX_MAPS = 16
MAP_TOKEN = re.compile(r'//[^\r\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|[{}]|[^\s{}"]+', re.S)
WORLD_MODEL = re.compile(r'(?m)^model\s*\{\s*/\* name = \*/\s*"_area(\d+)"\s*/\* numSurfaces = \*/\s*(\d+)')
TOP_LEVEL = re.compile(r'(?m)^[ \t]*(?:model|shadowModel|interAreaPortals|nodes)\s*\{')
SURFACE = re.compile(
    r'/\* surface \d+ \*/\s*\{\s*"([^"]+)"\s*/\* numVerts = \*/\s*(\d+)'
    r'\s*/\* numIndexes = \*/\s*(\d+)([^{}]*)\}', re.S,
)
VERTEX = re.compile(r'\(([^()]*)\)')
LABEL = re.compile(r"[A-Za-z0-9_/-]+")


def dot(a, b):
    return sum(x * y for x, y in zip(a, b, strict=True))


def sub(a, b):
    return tuple(x - y for x, y in zip(a, b, strict=True))


def scale(v, amount):
    return tuple(x * amount for x in v)


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def finite_values(value, count):
    values = tuple(map(float, value.split()))
    if len(values) != count or not all(math.isfinite(x) and abs(x) <= 1e9 for x in values):
        raise ValueError(f"Expected {count} bounded finite numbers")
    return values


def vector(fields, name, default="0 0 0"):
    return finite_values(fields.get(name, default), 3)


def flag(fields, name):
    return fields.get(name, "0").casefold() not in ("0", "false", "")


def map_entities(text):
    depth = 0
    fields = {}
    key = None
    for match in MAP_TOKEN.finditer(text):
        token = match[0]
        if token.startswith(("//", "/*")):
            continue
        if token == "{":
            if key is not None:
                raise ValueError("MAP spawnarg is missing a value")
            depth += 1
        elif token == "}":
            if depth == 0 or key is not None:
                raise ValueError("Unbalanced MAP entity")
            depth -= 1
            if depth == 0:
                yield fields
                fields = {}
        elif depth == 1 and token.startswith('"'):
            if key is None:
                key = token[1:-1].casefold()
            else:
                if key in fields:
                    raise ValueError(f"Duplicate MAP spawnarg {key!r}")
                fields[key] = token[1:-1]
                key = None
        elif depth == 1:
            raise ValueError("Unquoted MAP spawnarg")
    if depth:
        raise ValueError("Unclosed MAP entity or primitive")


@dataclass(frozen=True)
class Volume:
    origin: tuple
    axes: tuple
    radii: tuple | None
    planes: tuple

    @classmethod
    def from_fields(cls, fields):
        origin = vector(fields, "light_origin", fields.get("origin", "0 0 0"))
        rotation = fields.get("light_rotation", fields.get("rotation"))
        if rotation is not None:
            values = finite_values(rotation, 9)
            axes = tuple(values[i:i + 3] for i in (0, 3, 6))
            for index, axis in enumerate(axes):
                if abs(dot(axis, axis) - 1) > 0.005 or any(abs(dot(axis, other)) > 0.005 for other in axes[:index]):
                    raise ValueError("Non-orthonormal light rotation")
        else:
            yaw = math.radians(finite_values(fields.get("angle", "0"), 1)[0])
            sine, cosine = math.sin(yaw), math.cos(yaw)
            axes = ((cosine, sine, 0), (-sine, cosine, 0), (0, 0, 1))

        projection_keys = ("light_target", "light_right", "light_up")
        projection_count = sum(key in fields for key in projection_keys)
        if projection_count == 0:
            scalar = fields.get("light", "320")
            radii = vector(fields, "light_radius", " ".join([scalar] * 3))
            if min(radii) <= 0:
                raise ValueError("Nonpositive point radius")
            return cls(origin, axes, radii, ())
        if projection_count != 3:
            raise ValueError("Incomplete projector target/right/up")

        # Mirror the six classic R_SetLightFrustum planes, including an oblique far cap.
        target, right, up = (vector(fields, key) for key in projection_keys)
        axis = cross(up, right)
        axis_length = math.sqrt(dot(axis, axis))
        if axis_length < 1e-12:
            raise ValueError("Degenerate projector basis")
        axis = scale(axis, 1 / axis_length)
        target_distance = dot(target, axis)
        if target_distance < 0:
            axis = scale(axis, -1)
            target_distance = -target_distance
        if target_distance < 1e-12:
            raise ValueError("Degenerate projector target")
        s_plane = scale(right, 0.5 * target_distance / dot(right, right))
        t_plane = scale(up, -0.5 * target_distance / dot(up, up))
        s_plane = sub(s_plane, scale(axis, dot(target, s_plane) / target_distance - 0.5))
        t_plane = sub(t_plane, scale(axis, dot(target, t_plane) / target_distance - 0.5))
        start = vector(fields, "light_start")
        extent = sub(vector(fields, "light_end", fields["light_target"]), start)
        squared = dot(extent, extent)
        if squared < 1e-12:
            raise ValueError("Degenerate projector falloff")
        falloff = scale(extent, 1 / squared)
        near_offset = -dot(start, falloff)
        planes = (
            (s_plane, 0), (t_plane, 0), (sub(axis, s_plane), 0), (sub(axis, t_plane), 0),
            (falloff, near_offset), (scale(falloff, -1), 1 - near_offset),
        )
        return cls(origin, axes, None, planes)

    def contains(self, point):
        delta = sub(point, self.origin)
        local = tuple(dot(delta, axis) for axis in self.axes)
        if self.radii is not None:
            return all(abs(distance) <= radius for distance, radius in zip(local, self.radii, strict=True))
        return all(dot(local, plane) + offset >= 0 for plane, offset in self.planes)


def receiver_material(material):
    name = material.casefold()
    parts = name.split("/")
    return not (set(parts) & {"collision", "sky", "skies", "nodraw", "caulk", "visportal", "clip"} or
                "/jkx/common/" in name or "sky" in parts[-1] or "nodraw" in parts[-1])


def receiver_points(proc, count):
    areas = set()
    triangles = array("d")
    cumulative = array("d")
    total = 0.0
    for header in WORLD_MODEL.finditer(proc):
        area, expected_surfaces = map(int, header.groups())
        if area in areas:
            raise ValueError(f"Duplicate PROC area model {area}")
        areas.add(area)
        following = TOP_LEVEL.search(proc, header.end())
        end = following.start() if following else len(proc)
        found = 0
        tail = header.end()
        for surface in SURFACE.finditer(proc, header.end(), end):
            found += 1
            tail = surface.end()
            material, vertex_count, index_count = surface.group(1, 2, 3)
            if not receiver_material(material):
                continue
            vertex_count, index_count = int(vertex_count), int(index_count)
            if vertex_count > MAX_TRIANGLES * 3 or index_count > MAX_TRIANGLES * 3 or index_count % 3:
                raise ValueError("PROC receiver surface exceeds topology bounds")
            vertices = []
            index_start = surface.start(4)
            for vertex in VERTEX.finditer(proc, index_start, surface.end(4)):
                if len(vertices) >= vertex_count:
                    raise ValueError("PROC receiver has excess vertices")
                vertices.append(finite_values(" ".join(vertex[1].split(maxsplit=3)[:3]), 3))
                index_start = vertex.end()
            indices = proc[index_start:surface.end(4)].split()
            if len(vertices) != vertex_count or len(indices) != index_count:
                raise ValueError("PROC receiver surface count mismatch")
            for index in range(0, index_count, 3):
                corners = tuple(map(int, indices[index:index + 3]))
                if min(corners) < 0 or max(corners) >= vertex_count:
                    raise ValueError("PROC receiver index out of range")
                a, b, c = (vertices[vertex] for vertex in corners)
                normal = cross(sub(b, a), sub(c, a))
                area_weight = math.sqrt(dot(normal, normal)) * 0.5
                if area_weight <= 1e-8:
                    continue
                if len(cumulative) == MAX_TRIANGLES:
                    raise ValueError("PROC receiver exceeds triangle budget")
                total += area_weight
                cumulative.append(total)
                triangles.extend((*a, *b, *c))
        if found != expected_surfaces or not proc[tail:end].rstrip().endswith("}"):
            raise ValueError(f"PROC area {area} surface count mismatch")
    if not cumulative:
        raise ValueError("No nondegenerate world receiver triangles")

    points = []
    for index in range(count):
        triangle = 9 * bisect_left(cumulative, total * (index + 0.5) / count)
        u = math.sqrt((0.5 + index * 0.618033988749895) % 1)
        v = (0.5 + index * 0.754877666246693) % 1
        points.append(tuple(
            triangles[triangle + axis] * (1 - u) + triangles[triangle + 3 + axis] * u * (1 - v) +
            triangles[triangle + 6 + axis] * u * v for axis in range(3)
        ))
    return points, len(areas), len(cumulative)


def summary(values):
    if not values:
        return None
    ordered = sorted(values)
    return {
        "mean": round(statistics.fmean(ordered), 3), "median": ordered[(len(ordered) - 1) // 2],
        "p95": ordered[math.ceil(0.95 * len(ordered)) - 1], "max": ordered[-1],
    }


def light_role(fields):
    leaf = fields.get("texture", "").casefold().rsplit("/", 1)[-1]
    if flag(fields, "jkx_bake_only") or leaf == "jkx_bake_point":
        return "bake_only"
    if leaf == "jkx_live_direct":
        return "direct_only"
    if fields.get("jkx_light_group") == "sub" or leaf == "jkx_sublight_fit":
        return "subgroup"
    if flag(fields, "jkx_surface_light") or leaf.startswith("jkx_surface_light_"):
        return "surface"
    return "untagged"


def audit(label, map_data, proc_data, samples):
    points, area_count, triangles = receiver_points(proc_data.decode("latin1"), samples)
    light_fields = [fields for fields in map_entities(map_data.decode("latin1")) if fields.get("classname", "").casefold() == "light"]
    if len(light_fields) * samples > MAX_TESTS:
        raise ValueError(f"{label} exceeds the receiver/light test budget")
    all_authored = [0] * samples
    live = [0] * samples
    shadows = [0] * samples
    role_counts = dict.fromkeys(("bake_only", "direct_only", "subgroup", "surface", "untagged"), 0)
    point_radii = []
    anisotropic = 0
    projected = 0
    parallel = 0
    no_shadows = 0
    no_dynamic_shadows = 0
    errors = []
    coverage = []
    for ordinal, fields in enumerate(light_fields):
        name = fields.get("name") or f"<unnamed {ordinal}>"
        try:
            if flag(fields, "start_off") or not any(channel > 0 for channel in vector(fields, "_color", "1 1 1")):
                continue
            volume = Volume.from_fields(fields)
        except ValueError as error:
            errors.append({"name": name, "error": str(error)})
            continue

        role = light_role(fields)
        role_counts[role] += 1
        is_live = role not in ("bake_only", "subgroup")
        no_shadow = flag(fields, "noshadows")
        parallel += flag(fields, "parallel")
        no_shadows += no_shadow
        no_dynamic_shadows += flag(fields, "nodynamicshadows")
        if volume.radii is None:
            projected += 1
        else:
            point_radii.append(max(volume.radii))
            anisotropic += max(volume.radii) - min(volume.radii) > 1

        hits = 0
        for index, point in enumerate(points):
            if volume.contains(point):
                hits += 1
                all_authored[index] += 1
                live[index] += is_live
                shadows[index] += is_live and not no_shadow
        coverage.append({"name": name, "role": role, "receiver_percent": round(100 * hits / samples, 2)})

    return {
        "map": label, "sha256": {"map": hashlib.sha256(map_data).hexdigest(), "proc": hashlib.sha256(proc_data).hexdigest()},
        "render_areas": area_count, "receiver_triangles": triangles, "receiver_samples": samples,
        "static_light_entities": len(light_fields), "sampled_light_volumes": len(coverage), "roles": role_counts,
        "point_lights": len(point_radii), "projected_lights": projected, "parallel_lights": parallel,
        "no_shadows": no_shadows, "no_dynamic_shadows": no_dynamic_shadows,
        "point_max_axis_radius": summary(point_radii),
        "anisotropic_point_fraction": round(anisotropic / max(1, len(point_radii)), 3),
        "all_authored_overlap": summary(all_authored), "default_live_overlap": summary(live),
        "default_live_shadow_overlap": summary(shadows),
        "uncovered_live_receiver_percent": round(100 * live.count(0) / samples, 2),
        "broadest_lights": sorted(coverage, key=lambda light: (-light["receiver_percent"], light["name"]))[:8],
        "unresolved_lights": errors,
    }


def bounded_read(stream):
    data = stream.read(MAX_INPUT_BYTES + 1)
    if not data or len(data) > MAX_INPUT_BYTES:
        raise ValueError("Input is empty or exceeds the per-file byte budget")
    return data


def read_loose(path):
    with Path(path).open("rb") as stream:
        return bounded_read(stream)


def read_pk4_pair(directory, stem):
    if not LABEL.fullmatch(stem) or not PurePosixPath(stem).is_relative_to("maps"):
        raise ValueError("PK4 stem must be a portable maps/... path without extension")
    wanted = (stem.casefold() + ".map", stem.casefold() + ".proc")
    found = {}
    for path in sorted(Path(directory).glob("*.pk4"), key=lambda item: item.name.casefold()):
        with zipfile.ZipFile(path) as pack:
            for entry in pack.infolist():
                if entry.filename.casefold() in wanted:
                    found[entry.filename.casefold()] = (path, entry)
    if not all(member in found for member in wanted):
        raise ValueError(f"Missing MAP or PROC for {stem} in {directory}")

    pair = []
    paths = []
    for member in wanted:
        archive, entry = found[member]
        if entry.file_size > MAX_INPUT_BYTES:
            raise ValueError(f"PK4 member exceeds budget: {archive.name}/{entry.filename}")
        with zipfile.ZipFile(archive) as pack, pack.open(entry) as stream:
            pair.append(bounded_read(stream))
        paths.append({"archive": archive.name, "member": entry.filename})
    return pair, paths


LIMITATIONS = [
    "Static spawnarg and geometric volume proxy. It excludes runtime light changes, portal visibility, occlusion, attenuation, normal incidence, and GPU costs.",
    "Receivers come from native _area models only. Inline/static entities are absent unless merged into those models.",
    "Sky and helper receiver exclusions use material names. Material flags, custom entity definitions, and hidden or no-draw stages are not interpreted.",
    "Default live overlap excludes JKX bake-only and subgroup lights. Shadow overlap respects the noshadows spawnarg only.",
]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--loose", action="append", nargs=3, metavar=("LABEL", "MAP", "PROC"), default=[])
    parser.add_argument("--pk4", action="append", nargs=3, metavar=("LABEL", "MAP_STEM", "DIRECTORY"), default=[])
    parser.add_argument("--samples", type=int, default=2048)
    parser.add_argument("--output", type=Path, required=True, help="new JSON report path in an existing directory")
    args = parser.parse_args()
    labels = [entry[0] for entry in args.loose + args.pk4]
    if (not 1 <= len(labels) <= MAX_MAPS or len(labels) != len(set(labels)) or
            any(not LABEL.fullmatch(label) for label in labels) or not 1 <= args.samples <= 8192):
        parser.error("provide 1 to 16 uniquely labeled maps and 1 to 8192 samples")
    if args.output.exists() or args.output.is_symlink():
        parser.error("output already exists")

    results = []
    for label, map_path, proc_path in args.loose:
        results.append(audit(label, read_loose(map_path), read_loose(proc_path), args.samples))
    for label, stem, directory in args.pk4:
        pair, paths = read_pk4_pair(directory, stem)
        result = audit(label, *pair, args.samples)
        result["archive_entries"] = paths
        results.append(result)

    report = {"schema": 1, "method": "Deterministic area-weighted world triangle samples in native light volumes",
              "limitations": LIMITATIONS, "maps": results}
    with args.output.open("x", encoding="utf-8", newline="\n") as stream:
        json.dump(report, stream, indent=2)
        stream.write("\n")
    return int(any(result["unresolved_lights"] for result in results))


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError, zipfile.BadZipFile) as error:
        sys.exit(str(error))
