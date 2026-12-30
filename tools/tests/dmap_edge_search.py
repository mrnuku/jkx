#!/usr/bin/env python3
# Copyright (C) 2026 JKX
"""Compare the ordered edges from dmap's accelerated and exhaustive searches."""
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
    source = (ROOT / "src/tools/compilers/dmap/optimize.cpp").read_text(encoding="utf-8")
    native = ROOT / "tools/tests/native"
    vector = (native / "DmapOptimizerZeroAreaTest.cpp").read_text(encoding="utf-8").split("// @IDVEC3@")[0]
    search = source[source.index("static\tbool TryAddNewEdge("):]
    search = search[:search.index("\n}", search.index("static\tvoid AddInteriorEdges")) + 2]
    exhaustive = function(search, "static\tvoid AddInteriorEdges").replace("AddInteriorEdges", "Exhaustive")
    guard = "if ( c_verts > 64 && CrossesAdjacentEdge("
    if exhaustive.count(guard) != 1:
        raise SystemExit("Cannot identify the adjacent-edge check")
    exhaustive = exhaustive.replace(guard, "if ( false && CrossesAdjacentEdge(")
    test = (native / "DmapEdgeSearchTest.cpp").read_text(encoding="utf-8")
    unit = vector + test.replace("// @PRODUCTION@", "\n".join([
        function(source, "static\tvoid LinkEdge("),
        function(source, "static bool IsTriangleValid( const optVertex_t *v1, const optVertex_t *v2, const optVertex_t *v3 ) {"),
        function(source, "static bool IsTriangleDegenerate( const optVertex_t *v1, const optVertex_t *v2, const optVertex_t *v3 ) {"),
        function(source, "static\tbool PointsStraddleLine("),
        function(source, "static\tbool EdgesCross("),
        search, exhaustive,
    ]))
    work = ROOT / ".tmp" / "dmap-edge-search"
    work.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=work) as directory:
        result = build_and_run(compiler, False, Path(directory), "test", unit)
        if result.returncode:
            raise SystemExit(result.stderr or f"test exited with {result.returncode}")
        print(result.stdout, end="")


if __name__ == "__main__":
    main()
