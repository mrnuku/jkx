#!/usr/bin/env python3
# Copyright (C) 2026 JKX
"""Portable Meson entry point for the JKX rebuild (Python 3.11+, no PowerShell)."""

from __future__ import annotations

import importlib.util
import json
import os
from pathlib import Path
import platform
import re
import shutil
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[2]
TOOLS = ROOT / "tools" / "build"
CRT = "static_from_buildtype"


def read_json(path: Path, default):
    return json.loads(path.read_text(encoding="utf-8")) if path.is_file() else default


def build_directory(args: list[str], cwd: Path) -> Path:
    for index, arg in enumerate(args[1:], 1):
        if arg == "-C":
            if index + 1 == len(args):
                raise ValueError("-C requires a build directory")
            return (cwd / args[index + 1]).resolve()
        if arg.startswith("-C") and len(arg) > 2:
            return (cwd / arg[2:]).resolve()
    return ROOT / "builddir"


def is_cross_build(args: list[str], build: Path) -> bool:
    if any(arg == "--cross-file" or arg.startswith("--cross-file=") for arg in args):
        return True
    if args[0] == "setup":
        # Setup may target a different directory from the default existing build.
        candidates = [Path(arg) for arg in args[1:] if not arg.startswith("-")]
        existing = next((path for path in candidates
                         if (path / "meson-info/intro-machines.json").is_file()), None)
        if existing is None:
            return False
        build = existing
    machines = read_json(build / "meson-info" / "intro-machines.json", {})
    host = machines.get("host", {})
    build_machine = machines.get("build", {})
    # MSVC still needs initialization for Windows x86/ARM64 targets on an x64 host.
    return bool(host and build_machine and host.get("system") != build_machine.get("system"))


def architecture(value: str) -> str:
    result = {"amd64": "x64", "x86_64": "x64", "aarch64": "arm64", "i386": "x86",
              "i686": "x86"}.get(value.lower(), value.lower())
    if result not in {"x64", "x86", "arm64"}:
        raise ValueError(f"Unsupported Visual Studio architecture: {value}")
    return result


def find_developer_command(env: dict[str, str], target: str) -> Path:
    if env.get("VSINSTALLDIR"):
        command = Path(env["VSINSTALLDIR"]) / "Common7/Tools/VsDevCmd.bat"
        if command.is_file():
            return command
    vswhere = Path(env.get("ProgramFiles(x86)", "C:/Program Files (x86)")) / (
        "Microsoft Visual Studio/Installer/vswhere.exe")
    if not vswhere.is_file():
        raise ValueError("Visual Studio discovery requires vswhere.exe or VSINSTALLDIR")
    component = ("Microsoft.VisualStudio.Component.VC.Tools.ARM64" if target == "arm64"
                 else "Microsoft.VisualStudio.Component.VC.Tools.x86.x64")
    for version in (["-version", "[18.0,19.0)"], []):
        found = subprocess.run([str(vswhere), "-latest", "-prerelease", *version,
                                "-products", "*", "-requires", component,
                                "-property", "installationPath"], env=env, check=True,
                               capture_output=True, text=True, encoding="utf-8").stdout.strip()
        command = Path(found) / "Common7/Tools/VsDevCmd.bat"
        if found and command.is_file():
            return command
    raise ValueError("No Visual Studio installation with the requested C++ tools was found")


def windows_environment(env: dict[str, str]) -> dict[str, str]:
    target = architecture(env.get("OPENQ4_VS_TARGET_ARCH", platform.machine()))
    host = architecture(env.get("OPENQ4_VS_HOST_ARCH", platform.machine()))
    developer = find_developer_command(env, target)
    # Only the vendor batch file uses cmd. Build arguments never pass through a shell.
    if any(char in str(developer) for char in '"%\r\n'):
        raise ValueError("Unsupported character in Visual Studio installation path")
    env = dict(env)
    env["OPENQ4_VSDEVCMD"] = str(developer)
    processor = str(Path(env.get("ComSpec", "C:/Windows/System32/cmd.exe")))
    command = (f'"{processor}" /d /u /c call "%OPENQ4_VSDEVCMD%" '
               f'-no_logo -arch={target} -host_arch={host} >nul && set')
    result = subprocess.run(command, executable=processor, env=env, capture_output=True,
                            check=True, creationflags=subprocess.CREATE_NO_WINDOW)
    # Windows environment keys are case-insensitive. Avoid conflicting PATH/Path copies.
    updated = {key.upper(): value for key, value in env.items()}
    for line in result.stdout.decode("utf-16-le").splitlines():
        if "=" in line and not line.startswith("="):
            key, value = line.split("=", 1)
            updated[key.upper()] = value
    llvm = developer.parents[2] / "VC" / "Tools" / "Llvm" / host / "bin"
    if not shutil.which("clang-cl", path=updated.get("PATH")) and llvm.is_dir():
        updated["PATH"] += os.pathsep + str(llvm)
    return updated


def prepare_environment(args: list[str], build: Path) -> tuple[dict[str, str], bool]:
    env = dict(os.environ)
    cross = is_cross_build(args, build)
    desktop_windows = sys.platform == "win32" and not cross
    if desktop_windows:
        env = windows_environment(env)
    elif sys.platform == "darwin" and not cross:
        value = env.setdefault("MACOSX_DEPLOYMENT_TARGET", "11.0")
        if not re.fullmatch(r"\d+\.\d+(?:\.\d+)?", value):
            raise ValueError("MACOSX_DEPLOYMENT_TARGET must be a dotted version")
    return env, desktop_windows


def meson_command(env: dict[str, str]) -> list[str]:
    if env.get("OPENQ4_MESON"):
        command = shutil.which(env["OPENQ4_MESON"], path=env.get("PATH"))
        if not command:
            raise ValueError("OPENQ4_MESON does not identify an executable")
        return [command]
    if importlib.util.find_spec("mesonbuild"):
        return [sys.executable, "-m", "mesonbuild.mesonmain"]
    command = shutil.which("meson", path=env.get("PATH"))
    if not command:
        raise ValueError("Install Meson into this Python environment or put it on PATH")
    return [command]


def setup_policy(args: list[str], windows: bool) -> list[str]:
    if not windows:
        return list(args)
    # Handle both Meson -D spellings; do not leave a conflicting earlier setting.
    result = []
    index = 0
    while index < len(args):
        if args[index] == "-D" and index + 1 < len(args) and args[index + 1].startswith("b_vscrt="):
            index += 2
        elif args[index].startswith("-Db_vscrt="):
            index += 1
        else:
            result.append(args[index])
            index += 1
    return result + [f"-Db_vscrt={CRT}"]


def run(args: list[str], env: dict[str, str], cwd: Path, *, quiet: bool = False) -> None:
    subprocess.run(args, env=env, cwd=cwd, check=True,
                   stdout=subprocess.DEVNULL if quiet else None)


def main(args: list[str] | None = None) -> int:
    args = list(sys.argv[1:] if args is None else args)
    if not args:
        raise ValueError("Usage: python tools/build/meson_setup.py <Meson command> [arguments]")
    if args == ["--help"]:
        print(__doc__)
        print("Usage: python tools/build/meson_setup.py <Meson command> [arguments]")
        print("Run setup explicitly before compile/install/test. Arguments pass directly to Meson.")
        return 0
    cwd = Path.cwd()
    build = build_directory(args, cwd)
    env, windows = prepare_environment(args, build)
    meson = meson_command(env)
    command = args[0]
    if windows and command == "install" and env.get("DESTDIR"):
        raise ValueError("Windows runtime staging with DESTDIR is not supported by this entry point")
    if command == "setup":
        args = setup_policy(args, windows)
    elif command in {"compile", "install", "test"}:
        if not (build / "meson-private/coredata.dat").is_file():
            raise ValueError(f"Build directory is not configured: {build}. Run setup explicitly first.")
        options = {option["name"]: option["value"] for option in
                   read_json(build / "meson-info/intro-buildoptions.json", [])}
        if "build_libbse" in options:
            raise ValueError("Obsolete build_libbse cache: run an explicit setup --wipe with current options")
        refresh = windows and options.get("b_vscrt") != CRT
        if command in {"compile", "install"} and options.get("build_games", True):
            check = subprocess.run([sys.executable, str(TOOLS / "game_source_inventory.py"), str(ROOT),
                                    "--check", str(build / "openq4_game_sources.json")],
                                   env=env, cwd=cwd, stdout=subprocess.DEVNULL)
            if check.returncode not in {0, 3}:
                return check.returncode
            refresh = refresh or check.returncode == 3
        if refresh:
            run(meson + setup_policy(["setup", "--reconfigure", str(build), str(ROOT)], windows), env, cwd)
        if not any(arg == "-C" or arg.startswith("-C") for arg in args[1:]):
            args[1:1] = ["-C", str(build)]
        if command == "install" and not any(arg.startswith("--skip-subprojects") for arg in args):
            args.append("--skip-subprojects")
    if command in {"setup", "compile", "install"} and env.get("OPENQ4_SKIP_ICON_SYNC") != "1":
        run([sys.executable, str(TOOLS / "sync_icons.py"), "--source-root", str(ROOT)], env, cwd)
    if command == "install":
        options = {option["name"]: option["value"] for option in
                   read_json(build / "meson-info/intro-buildoptions.json", [])}
        if Path(options["prefix"]).resolve() == (ROOT / ".install").resolve() and not env.get("DESTDIR"):
            run([sys.executable, str(TOOLS / "check_staged_content_edits.py"), "--source-root", str(ROOT)], env, cwd)
    run(meson + args, env, cwd)
    if windows and command in {"compile", "install"}:
        stage = [sys.executable, str(TOOLS / "stage_windows_runtime.py"),
                 "--source-root", str(ROOT), "--build-dir", str(build)]
        if command == "install":
            # Read the actual prefix after Meson runs, rather than assuming .install.
            options = {option["name"]: option["value"] for option in
                       read_json(build / "meson-info/intro-buildoptions.json", [])}
            prefix = Path(options["prefix"])
            stage += ["--install-dir", str(prefix)]
        run(stage, env, cwd)
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except subprocess.CalledProcessError as error:
        print(f"error: command failed with exit code {error.returncode}: {error.cmd}", file=sys.stderr)
        raise SystemExit(error.returncode)
    except (OSError, ValueError) as error:
        print(f"error: {error}", file=sys.stderr)
        raise SystemExit(1)
