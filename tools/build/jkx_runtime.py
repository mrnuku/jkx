# Copyright (C) 2026 JKX
"""Loader-facing JKX module names, checked against the Meson target at configure time."""

import sys


from game_layer import GAME_MODULE_STEM

WINDOWS_CLIENT = "jkx.exe"
WINDOWS_SERVER = "jkx-ded.exe"
WINDOWS_ICON = "jkx.ico"


def module_filename(platform: str, arch: str = "x64") -> str:
    suffix = {"win32": ".dll", "linux": ".so", "darwin": ".dylib", "android": ".so"}.get(platform)
    if not suffix:
        raise ValueError(f"Unsupported runtime platform: {platform}")
    prefix = "lib" if platform == "android" else ""
    return f"{prefix}{GAME_MODULE_STEM}_{arch}{suffix}"


if __name__ == "__main__":
    system, arch, target = sys.argv[1:]
    expected = module_filename("win32" if system == "windows" else system, arch)
    if target != expected:
        raise SystemExit(f"Meson stages {target}, JKX tools expect {expected}")
