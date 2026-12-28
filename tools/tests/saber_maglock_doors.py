# Copyright (C) 2026 JKX
"""Check authored Outcast maglock placement against solid BSP door brushes."""

import argparse
import math
from pathlib import Path
import re
import struct
from zipfile import ZipFile


# Each expected row identifies the lock, face distance from its authored
# origin, co-located door leaves, and the lock's independent destruction target.
CASES = {
    "bespin_streets": [(147, 0, [322], ""), (171, 0, [316, 317], "")],
    "bespin_undercity": [(78, 0, [76, 77], "")],
    "ns_hideout": [(217, 12, [1072], "m2"), (1104, 14, [1066], "m1")],
    "ns_starpad": [(6, 10, [368], "ml")],
    "ns_streets": [(131, 6, [201], "ml")],
    "yavin_trial": [(31, 0, [1413], "")],
}


def brush_entry(origin, forward, boundaries):
    # maglock_link traces from four units behind the origin to 128 ahead.
    near, far = -4.0, 128.0
    for nx, ny, nz, distance in boundaries:
        normal = (nx, ny, nz)
        offset = sum(a * b for a, b in zip(normal, origin)) - distance
        slope = sum(a * b for a, b in zip(normal, forward))
        if abs(slope) < 1e-8:
            if offset > 1e-6:
                return None
        elif slope < 0:
            near = max(near, -offset / slope)
        else:
            far = min(far, -offset / slope)
        if far < near:
            return None
    return near


def check_map(raw):
    def lump(index):
        start, length = struct.unpack_from("<II", raw, 8 + index * 8)
        return memoryview(raw)[start:start + length]

    def rows(index, fmt):
        return list(struct.iter_unpack("<" + fmt, lump(index)))

    entities = [dict(re.findall(r'"([^"]+)"\s*"([^"]*)"', block))
                for block in re.findall(r"\{([^{}]*)\}", bytes(lump(0)).decode("latin1"))]
    shaders, planes = rows(1, "64sII"), rows(2, "4f")
    models, brushes, sides = rows(7, "6f4i"), rows(8, "3i"), rows(9, "3i")
    results = []
    for number, lock in enumerate(entities):
        if lock.get("classname") != "misc_maglock":
            continue
        origin = tuple(map(float, lock["origin"].split()))
        yaw = math.radians(float(lock.get("angle", 0)))
        forward = (math.cos(yaw), math.sin(yaw), 0)
        hits = {}
        for index, door in enumerate(entities):
            if door.get("classname") != "func_door":
                continue
            translation = map(float, door.get("origin", "0 0 0").split())
            start = tuple(a - b for a, b in zip(origin, translation))
            first, count = models[int(door["model"][1:])][-2:]
            for side, size, shader in brushes[first:first + count]:
                if not shaders[shader][-1] & 1:
                    continue
                distance = brush_entry(start, forward, (planes[p] for p, _, _ in sides[side:side + size]))
                if distance is not None:
                    hits[index] = min(hits.get(index, math.inf), distance)
        assert hits, (number, origin)
        nearest = min(hits.values())
        leaves = sorted(index for index, distance in hits.items() if math.isclose(distance, nearest, abs_tol=1e-5))
        if len(leaves) > 1:
            teams = {entities[index].get("team") for index in leaves}
            assert len(teams) == 1 and None not in teams, (number, leaves, teams)
        results.append((number, round(nearest, 5), leaves, lock.get("target", "")))
    return results


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("base", type=Path, help="installed Outcast GameData/base directory")
    args = parser.parse_args()
    pending = set(CASES)
    for path in sorted(args.base.glob("*.pk3"), reverse=True):
        with ZipFile(path) as archive:
            for name in sorted(pending):
                entry = f"maps/{name}.bsp"
                if entry not in archive.NameToInfo:
                    continue
                result = check_map(archive.read(entry))
                assert result == CASES[name], (name, result)
                print(name, result)
                pending.remove(name)
    assert not pending, f"Missing retail maps: {sorted(pending)}"


if __name__ == "__main__":
    main()
