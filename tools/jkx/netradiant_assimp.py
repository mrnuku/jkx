# Copyright (C) 2026 JKX
"""Build the NetRadiant model import library with the MD5 section-reader correction."""

import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys


REVISION = "fb375dd8c0a032106a2122815fb18dffe0283721"  # Assimp 6.0.2, as shipped by NetRadiant.
LIBRARY = "libassimp-6.dll"


def build(root, msys=Path("C:/msys64"), jobs=4):
    base = root / ".tmp/netradiant-build"
    source = base / "assimp-source"
    output = base / "assimp-build"
    patch = Path(__file__).with_name("netradiant-assimp-md5.patch").resolve()
    base.mkdir(parents=True, exist_ok=True)
    if not source.exists():
        subprocess.run(["git", "clone", "--quiet", "--filter=blob:none", "--depth", "1",
                        "--branch", "v6.0.2", "--sparse", "https://github.com/assimp/assimp.git",
                        source], check=True)
    if subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=source, text=True).strip() != REVISION:
        raise ValueError(f"Unexpected Assimp revision in {source}")
    subprocess.run(["git", "sparse-checkout", "set", "code", "include", "cmake-modules", "contrib",
                    "packaging"], cwd=source, check=True)
    if subprocess.run(["git", "apply", "--reverse", "--check", patch], cwd=source,
                      stderr=subprocess.DEVNULL).returncode:
        subprocess.run(["git", "apply", patch], cwd=source, check=True)
    tools = base / "build-tools"
    cmake = tools / "cmake/data/bin/cmake.exe"
    ninja = tools / "bin/ninja.exe"
    if not (cmake.is_file() and ninja.is_file()):
        subprocess.run([sys.executable, "-m", "pip", "install", "--target", tools,
                        "cmake==4.5.1", "ninja==1.13.2"], check=True)
    compiler = msys / "mingw64/bin"
    if not (compiler / "g++.exe").is_file():
        raise FileNotFoundError(compiler / "g++.exe")
    env = dict(os.environ, PATH=str(compiler) + os.pathsep + os.environ["PATH"])
    subprocess.run([cmake, "-S", source, "-B", output, "-G", "Ninja", f"-DCMAKE_MAKE_PROGRAM={ninja}",
                    "-DCMAKE_C_COMPILER=gcc", "-DCMAKE_CXX_COMPILER=g++", "-DCMAKE_BUILD_TYPE=Release",
                    "-DCMAKE_CXX_FLAGS_RELEASE=-O1 -DNDEBUG", "-DASSIMP_BUILD_TESTS=OFF",
                    "-DASSIMP_BUILD_ASSIMP_TOOLS=OFF", "-DASSIMP_WARNINGS_AS_ERRORS=OFF",
                    "-DASSIMP_INJECT_DEBUG_POSTFIX=OFF", "-DASSIMP_BUILD_ZLIB=ON"], env=env, check=True)
    subprocess.run([cmake, "--build", output, "--target", "assimp", "-j", str(jobs)], env=env, check=True)
    return output / "bin" / LIBRARY


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--jobs", type=int, default=4)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[2]
    shutil.copy2(build(root, jobs=args.jobs), root / ".install/netradiant-custom" / LIBRARY)
