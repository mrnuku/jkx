#!/usr/bin/env python3
# Copyright (C) 2026 JKX
"""Run the native BSP reader on effective retail maps, one bounded scratch file at a time."""

from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import zipfile


ROOT = Path(__file__).resolve().parents[2]


def inspect_title(title: str, base: Path, reader: Path, scratch: Path, identities: dict, geometry: bool = False,
                  entities: bool = False, lights: bool = False, retained_counts: dict | None = None) -> dict:
    archives = sorted(base.glob("assets*.pk3"), key=lambda path: path.name.casefold())
    if not archives:
        raise ValueError(f"No retail assets*.pk3 archives found in {base}")
    effective = {}
    before = {path: (path.stat().st_size, path.stat().st_mtime_ns) for path in archives}
    for path in archives:
        with zipfile.ZipFile(path) as archive:
            for entry in archive.infolist():
                logical = entry.filename.replace("\\", "/").casefold()
                if logical.startswith("maps/") and logical.endswith(".bsp"):
                    effective[logical] = (path, entry.filename, entry.file_size)
    results = []
    input_file = scratch / "input.bsp"
    for logical, (path, member, size) in sorted(effective.items()):
        record = {"map": logical[5:-4], "archive": path.name, "bytes": size}
        try:
            if size > 512 * 1024 * 1024:
                raise ValueError("BSP exceeds the native reader's file budget")
            digest = hashlib.sha256()
            with zipfile.ZipFile(path) as archive, archive.open(member) as source, input_file.open("wb") as output:
                copied = 0
                while block := source.read(1024 * 1024):
                    copied += len(block)
                    if copied > size:
                        raise ValueError("Archive member exceeds its declared size")
                    output.write(block)
                    digest.update(block)
            if copied != size:
                raise ValueError("Truncated archive member")
            record["sha256"] = digest.hexdigest()
            expected = identities.get((title, record["map"]))
            record["referenceIdentity"] = "not-recorded" if expected is None else (
                "matched" if expected == record["sha256"] else "mismatched")
            if record["referenceIdentity"] == "mismatched":
                raise ValueError("BSP identity differs from the explicit source inventory")
            command = [str(reader)] + (["--geometry"] if geometry else ["--entities"] if entities else
                                      ["--lights"] if lights else []) + [str(input_file)]
            child = subprocess.run(command, capture_output=True,
                                   text=True, timeout=60)
            if child.stdout.strip():
                record["native"] = json.loads(child.stdout)
            record["exitCode"] = child.returncode
            record["passed"] = child.returncode == 0 and record.get("native", {}).get("ok") is True
            if lights:
                expected_count = (retained_counts or {}).get((title, record["map"]))
                count_matches = expected_count is None or record.get("native", {}).get("lights") == expected_count
                record["retainedCountIdentity"] = ("not-recorded" if expected_count is None else
                                                   "matched" if count_matches else "mismatched")
                record["passed"] = record["passed"] and count_matches
            if child.stderr:
                record["stderr"] = child.stderr
        except (OSError, ValueError, zipfile.BadZipFile, subprocess.TimeoutExpired) as error:
            record.update(passed=False, error=str(error))
        results.append(record)
    unchanged = all((path.stat().st_size, path.stat().st_mtime_ns) == before[path] for path in archives)
    missing = sorted(name for game, name in identities if game == title and "maps/" + name + ".bsp" not in effective)
    return {"title": title, "archives": [path.name for path in archives], "missingReferenceMaps": missing,
            "retailArchiveMetadataUnchanged": unchanged, "maps": results}


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--jk2-base", type=Path, required=True)
    parser.add_argument("--jk3-base", type=Path, required=True)
    parser.add_argument("--reader", type=Path, required=True)
    parser.add_argument("--inventory", type=Path, help="Original map identity JSON; no implicit checkout dependency")
    parser.add_argument("--scratch", type=Path, default=ROOT / ".tmp/jkx-rebuild/reader-retail")
    parser.add_argument("--report", type=Path, required=True)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--geometry", action="store_true", help="Also decode every surface and collision brush natively")
    mode.add_argument("--entities", action="store_true", help="Decode ordered source entities and validate player-start poses")
    mode.add_argument("--lights", action="store_true", help="Decode retained source lights and resolve spotlight targets")
    args = parser.parse_args()
    # Retail input trees are never valid scratch/report destinations.
    bases = [args.jk2_base.resolve(), args.jk3_base.resolve()]
    protected = [base.parent.parent if base.parent.name.casefold() == "gamedata" else base for base in bases]
    for output in (args.scratch.resolve(), args.report.resolve()):
        if any(output == base or base in output.parents for base in protected):
            raise ValueError("Audit outputs must be outside retail installations")
    args.scratch.mkdir(parents=True, exist_ok=True)
    identities = {}
    retained_counts = {}
    if args.inventory:
        inventory = json.loads(args.inventory.read_text(encoding="utf-8"))
        identities = {(record["title"], record["map"]): record["bsp_sha256"] for record in inventory["maps"]}
        retained_counts = {(record["title"], record["map"]): record["retained_lights"]
                           for record in inventory["maps"] if "retained_lights" in record}
    results = [inspect_title(title, base, args.reader.resolve(), args.scratch, identities, args.geometry,
                             args.entities, args.lights, retained_counts)
               for title, base in zip(("jk2", "jk3"), bases)]
    passed = all(not result["missingReferenceMaps"] and result["retailArchiveMetadataUnchanged"] and
                 all(record["passed"] for record in result["maps"]) for result in results)
    report = {"schema": 1, "passed": passed, "titles": results,
              "scope": ("RBSP structure and native surface/brush decoding; no scene export or gameplay qualification"
                        if args.geometry else "RBSP entities and player-start field validation; no campaign behavior qualification"
                        if args.entities else "Retained light decoding/initialization; no native illumination or switch behavior qualification"
                        if args.lights else "RBSP structural/retained-payload validation; no conversion or gameplay qualification")}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    for result in results:
        good = sum(record["passed"] for record in result["maps"])
        print(f"{result['title']}: {good}/{len(result['maps'])} native BSP checks passed")
    return 0 if passed else 1


if __name__ == "__main__":
    raise SystemExit(main())
