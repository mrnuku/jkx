# Copyright (C) 2026 JKX
"""Build the pinned Windows NetRadiant editor and its model-loading modules with DWARF."""

import argparse
import os
from pathlib import Path
import shutil
import subprocess

from netradiant import EDITOR, ROOT, TAG
from netradiant_assimp import build as build_importer


def build(msys, jobs):
    source = ROOT / "references/netradiant-custom"
    if subprocess.check_output(["git", "describe", "--exact-match", "--tags", "HEAD"],
                               cwd=source, text=True).strip() != TAG:
        raise ValueError(f"Expected NetRadiant checkout at {TAG}")
    output = ROOT / ".tmp/netradiant-build"
    packages = output / "packages"
    deps = output / "deps"
    target = output / "out"
    for directory in (packages, deps, target / "modules"):
        directory.mkdir(parents=True, exist_ok=True)
    env = dict(os.environ, MSYSTEM="MINGW64", CHERE_INVOKING="1")
    bash = msys / "usr/bin/bash.exe"

    def run(script, *args):
        subprocess.run([bash, "-lc", script, "netradiant-build", *args], cwd=ROOT, env=env, check=True)

    run('pacman -Sw --needed --noconfirm --cachedir "$1" "${@:2}"', packages.as_posix(),
        *("mingw-w64-x86_64-" + pkg for pkg in ("qt5-base", "qt5-svg", "assimp", "pkgconf", "gdb")))
    run('set -e; for p in "$1"/*.pkg.tar.zst; do bsdtar -xf "$p" -C "$2" --include "mingw64/*"; done',
        packages.as_posix(), deps.as_posix())
    products = ("radiant.exe", "modules/assmodel.dll", "modules/entity.dll")
    run('''set -eu
base=$(cygpath -u "$1"); jobs=$2; shift 2
export PATH="$base/deps/mingw64/bin:$PATH"
export CPATH="$(cygpath -m "$base/deps/mingw64/include")"
export LIBRARY_PATH="$(cygpath -m "$base/deps/mingw64/lib")"
export PKG_CONFIG_LIBDIR="$(cygpath -m "$base/deps/mingw64/lib/pkgconfig");$(cygpath -m /mingw64/lib/pkgconfig)"
cd references/netradiant-custom
make MAKEFILE_CONF=msys2-Makefile.conf BUILD=debug DEPENDENCIES_CHECK=off 'CXXFLAGS=-include cstdint' \
    INSTALLDIR=../../.tmp/netradiant-build/out -j"$jobs" "$@"
''', output.as_posix(), str(jobs), *("../../.tmp/netradiant-build/out/" + p for p in products))
    for product in products:
        sections = subprocess.check_output([msys / "mingw64/bin/objdump.exe", "-h", target / product], text=True)
        if ".debug_line" not in sections or ".debug_info" not in sections:
            raise RuntimeError(f"Missing debug symbols in {product}")
    importer = build_importer(ROOT, msys, jobs)
    shutil.copy2(importer, EDITOR / importer.name)
    for product in products:
        shutil.copy2(target / product, EDITOR / product)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--msys", type=Path, default=Path("C:/msys64"))
    parser.add_argument("--jobs", type=int, default=4)
    args = parser.parse_args()
    build(args.msys, args.jobs)
