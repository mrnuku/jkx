# Copyright (C) 2026 JKX
"""Check native Yavin1b AAS area references after a full dmap."""
import argparse
from collections import deque
from pathlib import Path
import re


def check(path):
    graph = {}
    clusters = {}
    face_areas = set()
    section = None
    with path.open(encoding="ascii") as stream:
        for line in stream:
            header = re.fullmatch(r"(\w+) (\d+) \{", line.strip())
            if header:
                section = header[1]
                if section == "areas":
                    count = int(header[2])
                continue
            if line.startswith("}"):
                section = None
            if section == "faces" and line.startswith("\t"):
                fields = line.split()
                face_areas.update(map(int, fields[4:6]))
            if section == "areas" and line.startswith("\t") and line.rstrip().endswith("{"):
                fields = line.split()
                area = int(fields[0])
                clusters[area] = int(fields[6])
                graph[area] = []
                for _ in range(int(fields[-2])):
                    reach = next(stream).split()
                    graph[area].append(int(reach[1]))
                    if reach[-1] == "{":
                        while next(stream).strip() != "}":
                            pass
    if len(graph) != count or set(graph) != set(range(count)) or face_areas - graph.keys():
        raise ValueError("Invalid area inventory or face references")
    for area, edges in graph.items():
        if any(dest <= 0 or dest >= count for dest in edges):
            raise ValueError(f"Bad reachability from {area}")
    # The six other nonzero clusters in this map are isolated singletons.
    # Check actual paths across the signed boundary in the connected cluster.
    for area in (32767, 32768, count - 1):
        if area not in face_areas or not graph.get(area):
            raise ValueError(f"Missing face or reachability for {area}")
        seen = {area}
        queue = deque([area])
        while queue:
            node = queue.popleft()
            if (node > 32767) != (area > 32767):
                break
            for dest in graph[node]:
                if dest not in seen:
                    seen.add(dest)
                    queue.append(dest)
        else:
            raise ValueError(f"No path across the 16-bit boundary from {area}")
        print(f"{area} cluster {clusters[area]} reaches {node} cluster {clusters[node]}")
    print(count, "areas,", sum(map(len, graph.values())), "reachabilities")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("aas", type=Path)
    check(parser.parse_args().aas)
