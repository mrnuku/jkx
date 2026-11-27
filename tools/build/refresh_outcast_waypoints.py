"""Refresh the authored NPC waypoint graphs for selected staged Outcast maps."""
import argparse
from pathlib import Path
import json
import os
import re
import struct
import tempfile
from zipfile import ZipFile

from convert_kejim_campaign import MAX_BSP, ROOT, native_run, sha256_file


def retail_member(retail: Path, member: str, limit: int) -> bytes:
    for path in sorted(retail.glob("*.pk3"), key=lambda p: p.name.casefold(), reverse=True):
        with ZipFile(path) as archive:
            matches = [entry for entry in archive.infolist() if entry.filename.casefold() == member]
            if matches:
                if len(matches) != 1 or not 0 < matches[0].file_size <= limit:
                    raise ValueError(f"Invalid retail member {path.name}/{member}")
                return archive.read(matches[0])
    raise FileNotFoundError(member)


def verify_graph(raw: bytes, compact: bytes) -> tuple[int, int]:
    magic, _, nodes = struct.unpack_from("<4sIi", raw)
    if magic != b"5VNJ" or nodes < 0 or compact[:8] != struct.pack("<4si", b"WPG2", nodes):
        raise ValueError("Waypoint header differs from retail")
    source, output, total = 12, 8, 0
    for index in range(nodes):
        tag, x, y, z, flags, number, radius, edges = struct.unpack_from("<4s3f4i", raw, source)
        source += 32
        if (tag != b"EDON" or number != index or edges < 0
                or compact[output:output + 24] != struct.pack("<3f3i", x, y, z, flags, radius, edges)):
            raise ValueError(f"Waypoint {index} differs from retail")
        output += 24
        for _ in range(edges):
            if raw[source:source + 9] != compact[output:output + 9]:
                raise ValueError(f"Waypoint {index} has a different outgoing edge")
            source += 12
            output += 9
        ranks, = struct.unpack_from("<i", raw, source)
        if ranks != nodes:
            raise ValueError(f"Waypoint {index} has invalid route ranks")
        source += 4
        if raw[source:source + ranks * 4] != compact[output:output + ranks * 4]:
            raise ValueError(f"Waypoint {index} has different route ranks")
        source += ranks * 4
        output += ranks * 4
        total += edges
    if source + 512 != len(raw) or output != len(compact):
        raise ValueError("Wrong waypoint graph length")
    return nodes, total


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--retail", type=Path, required=True, help="Outcast GameData/base directory")
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("maps", nargs="+")
    args = parser.parse_args()
    runtime = ROOT / ".install"
    profile = ROOT / ".tmp/jkx/test-profiles/charge-light"
    label = "retail-waypoints"
    client = runtime / ("openQ4-client_x64.exe" if os.name == "nt" else "openQ4-client_x64")
    scratch = ROOT / ".tmp/jkx/converter-scratch/input"
    scratch.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=scratch) as inputs:
        commands = []
        for name in args.maps:
            if not re.fullmatch(r"[a-z0-9_]+", name):
                raise ValueError(f"Invalid map name {name}")
            source = Path(inputs) / (name + ".bsp")
            source.write_bytes(retail_member(args.retail, f"maps/{name}.bsp", MAX_BSP))
            identity = runtime / "jkx/maps/jk2" / (name + ".entities.json")
            if sha256_file(source) != json.loads(identity.read_text(encoding="utf-8"))["sourceBspSha256"]:
                raise ValueError(f"Staged {name} does not match the retail BSP")
            commands.extend(("+jkxQ3Convert", "--namespace", "jk2", "waypoints",
                             str(source), name, str(args.retail.resolve())))
        (profile / (label + "-process.log")).unlink(missing_ok=True)
        log = native_run(client, runtime, args.q4.resolve(), profile, ROOT / ".tmp/jkx/runtime-cache",
                         label, commands, 180)
        for name in args.maps:
            if f"wrote retail waypoint graph for {name}\n" not in log:
                raise RuntimeError(f"Missing native waypoint export for {name}")
            relative = Path("jkx/maps/jk2") / (name + ".waypoints")
            compact = (profile / relative).read_bytes()
            nodes, edges = verify_graph(retail_member(args.retail, f"maps/{name}.nav", 64 << 20), compact)
            destination = runtime / relative
            if not destination.exists() or destination.read_bytes() != compact:
                with tempfile.NamedTemporaryFile(dir=destination.parent, delete=False) as pending:
                    pending.write(compact)
                try:
                    Path(pending.name).replace(destination)
                finally:
                    Path(pending.name).unlink(missing_ok=True)
            (profile / relative).unlink()
            print(f"{name}: verified {nodes} nodes and {edges} ordered edges ({len(compact)} bytes)")


if __name__ == "__main__":
    main()
