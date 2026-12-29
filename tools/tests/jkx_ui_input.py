# Copyright (C) 2026 JKX
"""Probe the staged Jedi home in the native retained runtime without capturing desktop input."""
import argparse
from pathlib import Path
import re
import subprocess
import sys
import tempfile
from zipfile import ZipFile

from filesystem_case_segments import function_body

ROOT = Path(__file__).resolve().parents[2]


def extract(target):
    def read(path):
        return (ROOT / path).read_text(encoding="utf-8")

    ui = read("src/ui/UserInterfaceRetained.cpp")
    key = read("src/framework/KeyInput.cpp")
    header = read("src/framework/KeyInput.h")
    backend = read("src/sys/sdl3/sdl3_backend.cpp")
    host = read("tools/tests/native/RetainedUiBenchmark.cpp")
    # Compile the live implementation, including its normal unfocused rejection.
    # Only the OS focus, console, CVar and draw dependencies are simulated.
    blocks = {
        "host": function_body(host, "struct ScreenHost final") + ";",
        "keys": header[header.index("typedef enum {"):header.index("} keyNum_t;")] + "} keyNum_t;",
        "controller": "\n".join((function_body(backend, "static int SDL3_MapGamepadButton("),
                                 function_body(key, "static bool Key_MenuConfirmSwapped("),
                                 function_body(key, "int idKeyInput::MenuControllerKey("))),
        "gate": function_body(ui, "bool AcceptInput()") + "\n" + function_body(ui, "void ApplyInput()"),
        "mapping": function_body(ui, "switch (idKeyInput::MenuControllerKey(key))"),
    }
    for name, body in blocks.items():
        (target / (name + ".inl")).write_text(body, encoding="utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", default="clang++")
    parser.add_argument("--build", type=Path, default=ROOT / "builddir")
    args = parser.parse_args()
    build = args.build.resolve()
    ninja = (build / "build.ninja").read_text(encoding="utf-8")
    benchmark = re.search(r"^build openq4-retained-ui-benchmark(?:\.exe)?: .*? \| ([^\n]+)", ninja, re.M)
    if not benchmark:
        raise RuntimeError("Configure the retained UI benchmark first")
    libs = [build / item for item in benchmark[1].split() if item.endswith((".a", ".lib"))]
    if sys.platform == "win32":
        libs.append("-luser32")
    sdl = next(folder / "include" for folder in (ROOT / "subprojects").glob("SDL3-*") if folder.name in ninja)
    (ROOT / ".tmp").mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=ROOT / ".tmp") as work:
        folder = Path(work)
        extract(folder)
        with ZipFile(ROOT / ".install/jkx/jkx.pk4") as package:
            (folder / "jedi.rui").write_bytes(package.read("guis/menu/jedi.rui"))
        exe = folder / "test.exe"
        subprocess.run([args.compiler, "-std=c++20", "-DUSE_SDL3", "-DNDEBUG", "-I", ROOT, "-I", sdl,
                        "-I", folder, ROOT / "tools/tests/native/JKXMenuInputTest.cpp", *libs, "-o", exe],
                       check=True, cwd=folder)
        subprocess.run([exe], cwd=folder, check=True, timeout=60)


if __name__ == "__main__":
    main()
