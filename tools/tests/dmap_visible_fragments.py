#!/usr/bin/env python3
# Copyright (C) 2026 JKX
"""Exercise production dmap visible-fragment cleanup and idlib convex hull merging."""
import argparse
import os
from pathlib import Path
import shutil
import tempfile

from dmap_optimizer_zero_area import ROOT, build_and_run, function


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler")
    args = parser.parse_args()
    compiler = args.compiler or os.environ.get("CXX") or shutil.which("clang++") or shutil.which("g++") or shutil.which("cl")
    if not compiler:
        parser.error("A C++ compiler is required")
    source = (ROOT / "src/tools/compilers/dmap/usurface.cpp").read_text(encoding="utf-8")
    winding = (ROOT / "src/idlib/geometry/Winding.cpp").read_text(encoding="utf-8")
    vector = (ROOT / "src/idlib/math/Vector.h").read_text(encoding="utf-8")
    fixture = (ROOT / "tools/tests/native/DmapVisibleFragmentsTest.cpp").read_text(encoding="utf-8")
    unit = fixture.replace("// @PRODUCTION@", "\n".join([
        function(vector, "ID_INLINE float idVec3::Normalize( void )"),
        function(winding, "void idWinding::AddToConvexHull( const idWinding *"),
        function(source, "static bool PrepareVisibleFragment("),
    ]))
    work = ROOT / ".tmp" / "dmap-visible-fragments"
    work.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=work) as directory:
        result = build_and_run(compiler, False, Path(directory), "test", unit)
        if result.returncode:
            raise SystemExit(result.stderr or f"test exited with {result.returncode}")
        print(result.stdout, end="")


if __name__ == "__main__":
    main()
