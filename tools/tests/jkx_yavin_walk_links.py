# Copyright (C) 2026 JKX
"""Check the two sloping floors by Yavin1b's first fallen tree in compiled AAS32."""

import argparse
from pathlib import Path


def check(path: Path) -> None:
    # Locate the floors in the tree. Rebuilding the BSP can renumber every area.
    planes = []
    nodes = []
    links = {}
    section = ""
    with path.open(encoding="ascii") as source:
        for line in source:
            if line.startswith(("planes ", "nodes ", "areas ")):
                section = line.split()[0]
            elif line.startswith("}"):
                section = ""
            elif section == "planes":
                planes.append(tuple(map(float, line.split()[2:6])))
            elif section == "nodes":
                nodes.append(tuple(map(int, line.split()[2:5])))
            elif section == "areas":
                if line.rstrip().endswith("{"):
                    area = int(line.split()[0])
                    links[area] = []
                elif line.lstrip().startswith("2 "):  # TFL_WALK
                    target = int(line.split()[1])
                    end = line.split("(")[2].split(")")[0]
                    links[area].append((target, tuple(map(float, end.split()))))

    def area_at(point):
        index = 1
        while index > 0:
            plane, front, back = nodes[index]
            x, y, z, distance = planes[plane]
            index = front if x * point[0] + y * point[1] + z * point[2] >= distance else back
        return -index

    # These floors overlap in plan view. Both terminate against the same rock.
    floors = {area_at((733.922, -3660.25, z)) for z in (329.59, 330.0)}
    if 0 in floors or len(floors) != 2:
        raise AssertionError(f"Expected two walk areas at the crossing, got {floors}")
    for floor in floors:
        if not links[floor]:
            raise AssertionError(f"No walk exits from area {floor}")
        for target, end in links[floor]:
            # A horizontal inset on a slope can land just below its surface.
            # Probe above it too to distinguish that from a solid wall.
            if target in floors and not any(area_at((*end[:2], end[2] + dz)) for dz in (0, 1, 16)):
                raise AssertionError(f"Walk {floor} -> {target} ends inside the rock at {end}")
    print(f"Checked crossing areas {sorted(floors)}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("aas", type=Path, nargs="?", default=Path(".install/jkx/maps/jk3/yavin1b.aas32"))
    check(parser.parse_args().aas)
