#!/usr/bin/env python3
"""Check the actual JKX native module and query its SDK exports in a child process."""

from __future__ import annotations

import argparse
import ctypes
import hashlib
import json
from pathlib import Path
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[2]


def digest(path: Path) -> str:
    value = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            value.update(block)
    return value.hexdigest()


def probe(path: Path) -> dict:
    # A mismatched import version deliberately queries exports without installing
    # fake engine services or calling Init. The production getter checks this
    # first integer before accessing any other import fields.
    class Exports(ctypes.Structure):
        _fields_ = [("version", ctypes.c_int), ("game", ctypes.c_void_p),
                    ("gameEdit", ctypes.c_void_p), ("gameLog", ctypes.c_void_p)]

    library = ctypes.CDLL(str(path.resolve()))
    getter = library.GetGameAPI
    getter.argtypes = [ctypes.POINTER(ctypes.c_int)]
    getter.restype = ctypes.POINTER(Exports)
    imported_version = ctypes.c_int(-1)
    result = getter(ctypes.byref(imported_version))
    if not result or not result.contents.game or not result.contents.gameEdit:
        raise RuntimeError("The real SDK game and editing interfaces were not exported")
    return {"apiVersion": result.contents.version, "gameInterface": True,
            "editingInterface": True, "initializedGameplay": False}


def validate(build: Path) -> dict:
    build = build.resolve()
    suffix = {"win32": ".dll", "linux": ".so", "darwin": ".dylib"}.get(sys.platform)
    if suffix is None:
        raise RuntimeError(f"No native module probe for {sys.platform}")
    modules = sorted((build / "jkx").glob("game-sp_*" + suffix))
    if len(modules) != 1:
        raise RuntimeError(f"Expected one current JKX module, found {len(modules)}: {modules}")
    module = modules[0]
    native = build / "content/jkx" / ("jkx-" + module.name)
    manifest = build / "jkx/mod.json"
    if not native.is_file() or not manifest.is_file():
        raise RuntimeError("Build the jkx-mod target including its native link and manifest first")
    if module.is_symlink() or native.is_symlink():
        raise RuntimeError("JKX module outputs must be real files, not links to another game's module")
    expected = digest(native)
    if digest(module) != expected:
        raise RuntimeError("The direct-run JKX module does not match the current native link output")
    metadata = json.loads(manifest.read_text(encoding="utf-8"))
    if metadata.get("name") != "JKX":
        raise RuntimeError("JKX mod manifest is missing its identity")
    for field in ("name", "version", "releaseDate", "website", "author", "requiredopenQ4Version"):
        if not isinstance(metadata.get(field), str) or not metadata[field].strip():
            raise RuntimeError(f"JKX mod manifest requires a nonempty string field: {field}")
    child = subprocess.run([sys.executable, str(Path(__file__).resolve()), "--probe", str(module)],
                           capture_output=True, text=True, timeout=30)
    if child.returncode:
        raise RuntimeError(f"Native SDK export probe failed ({child.returncode}): "
                           + child.stdout + child.stderr)
    result = json.loads(child.stdout)
    # Read the actual branch API declaration rather than hard-coding today's ABI.
    import re
    source = (ROOT / "src/game/Game.h").read_text(encoding="utf-8")
    expected_api = int(re.search(r"GAME_API_VERSION\s*=\s*(\d+)", source).group(1))
    if result["apiVersion"] != expected_api:
        raise RuntimeError("The JKX module was built for a different native game API")
    return {"module": str(module), "sha256": expected, "manifest": str(manifest),
            "sdk": result, "engineMapLoad": "unperformed", "campaign": "unqualified"}


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, default=ROOT / "builddir")
    parser.add_argument("--probe", type=Path, help=argparse.SUPPRESS)
    args = parser.parse_args()
    print(json.dumps(probe(args.probe) if args.probe else validate(args.build_dir), indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
