#!/usr/bin/env python3
# Copyright (C) 2026 JKX
"""Compare native PK3 shader reads with Python ZIP/SHA-256, without extracting assets."""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import zipfile


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--jk2-base", type=Path, required=True)
    parser.add_argument("--jk3-base", type=Path, required=True)
    parser.add_argument("--reader", type=Path, required=True)
    parser.add_argument("--report", type=Path, required=True)
    args = parser.parse_args()
    bases = [args.jk2_base.resolve(), args.jk3_base.resolve()]
    protected = [base.parent.parent if base.parent.name.casefold() == "gamedata" else base for base in bases]
    if any(args.report.resolve().is_relative_to(path) for path in protected):
        raise ValueError("Report must remain outside retail installations")
    results = []
    libraries = []
    for title, base in zip(("jk2", "jk3"), bases):
        archives = sorted(base.glob("assets*.pk3"), key=lambda path: path.name.casefold())
        if not archives:
            raise ValueError(f"No retail archives in {base}")
        effective_shaders = {}
        identities = [(path.stat().st_size, path.stat().st_mtime_ns) for path in archives]
        for path in archives:
            before = (path.stat().st_size, path.stat().st_mtime_ns)
            record = {"title": title, "archive": path.name}
            child = subprocess.run([str(args.reader.resolve()), str(path), "--shaders"],
                                   capture_output=True, text=True, timeout=60)
            record["exitCode"] = child.returncode
            if child.stderr:
                record["stderr"] = child.stderr
            native = json.loads(child.stdout)
            record["native"] = native
            with zipfile.ZipFile(path) as archive:
                effective = {}
                files = 0
                for entry in archive.infolist():
                    if not entry.is_dir():
                        files += 1
                        effective[entry.filename.replace("\\", "/").casefold()] = entry
                shaders = {name: entry for name, entry in effective.items()
                           if name.startswith("shaders/") and name.endswith(".shader")}
                native_shaders = {entry["name"]: entry for entry in native.get("shaders", [])}
                effective_shaders.update({name: value for name, value in native_shaders.items()
                                          if name.count("/") == 1})
                matched = native.get("entries") == files and native_shaders.keys() == shaders.keys()
                for name, entry in shaders.items():
                    if entry.file_size > 16*1024*1024:
                        raise ValueError("Shader exceeds audit input budget")
                    digest = hashlib.sha256()
                    with archive.open(entry) as source:
                        while block := source.read(65536):
                            digest.update(block)
                    matched = matched and native_shaders.get(name, {}).get("sha256") == digest.hexdigest()
            record["independentIdentityMatch"] = matched
            record["retailMetadataUnchanged"] = (path.stat().st_size, path.stat().st_mtime_ns) == before
            record["passed"] = (child.returncode == 0 and native.get("ok") is True and matched
                                and record["retailMetadataUnchanged"])
            results.append(record)
            print(f"{title} {path.name}: {'passed' if record['passed'] else 'FAILED'}", flush=True)
        child = subprocess.run([str(args.reader.resolve()), "--library", str(512*1024*1024),
                                str(64*1024*1024), "none", "textures/impdetention/lpanel6tuw",
                                *map(str, archives)], capture_output=True, text=True, timeout=60)
        library = {"title": title, "exitCode": child.returncode, "native": json.loads(child.stdout)}
        if child.stderr:
            library["stderr"] = child.stderr
        native = library["native"]
        library["effectiveSourceCountsMatch"] = (
            native.get("files") == len(effective_shaders) and
            native.get("definitions") == sum(value["definitions"] for value in effective_shaders.values()))
        library["retailMetadataUnchanged"] = identities == [
            (path.stat().st_size, path.stat().st_mtime_ns) for path in archives]
        library["passed"] = (child.returncode == 0 and native.get("ok") is True and
                             library["effectiveSourceCountsMatch"] and library["retailMetadataUnchanged"])
        libraries.append(library)
        print(f"{title} effective shader library: {'passed' if library['passed'] else 'FAILED'}", flush=True)
    passed = all(record["passed"] for record in results + libraries)
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps({"schema": 2, "passed": passed, "archives": results, "libraries": libraries,
                                      "scope": "Archive/shader identities, effective libraries and planning coverage; rendered materials unqualified"},
                                     indent=2) + "\n", encoding="utf-8")
    return 0 if passed else 1


if __name__ == "__main__":
    raise SystemExit(main())
