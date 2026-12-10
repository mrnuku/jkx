"""Install the portable NetRadiant-custom release or launch its JKX game profile."""

import argparse
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import urllib.request
import xml.etree.ElementTree as ET
import zipfile

from launch_play import DEFAULT_Q4, ROOT


TAG = "20260114"
ARCHIVE = f"netradiant-custom-{TAG}-windows-x86_64.zip"
DIGEST = "25c2e14e2b0bd7a9897b2f943c8821458873c8713973f9c3d68d49f26fe79e35"
INSTALL = ROOT / ".install"
EDITOR = INSTALL / "netradiant-custom"


def install():
    archive = ROOT / ".tmp" / ARCHIVE
    archive.parent.mkdir(parents=True, exist_ok=True)
    if not archive.is_file():
        url = f"https://github.com/Garux/netradiant-custom/releases/download/{TAG}/{ARCHIVE}"
        with urllib.request.urlopen(url) as response, archive.open("wb") as target:
            shutil.copyfileobj(response, target)
    with archive.open("rb") as source:
        if hashlib.file_digest(source, "sha256").hexdigest() != DIGEST:
            raise ValueError(f"Unexpected checksum for {archive}")
    from netradiant_assimp import build
    importer = build(ROOT)
    with zipfile.ZipFile(archive) as release:
        release.extractall(EDITOR)
    shutil.copy2(importer, EDITOR / importer.name)
    packs = EDITOR / "gamepacks"
    game = ET.parse(packs / "games/q4.game")
    game.getroot().attrib.update(
        name="JKX (openQ4)", basegame="jkx", basegamename="JKX", prefix=".jkx",
        engine_win32="openQ4-client_x64.exe", enginepath_win32=INSTALL.as_posix() + "/",
    )
    game.write(packs / "games/jkx.game", encoding="utf-8", xml_declaration=True)
    profile = packs / "jkx.game"
    (profile / "jkx").mkdir(parents=True, exist_ok=True)
    shutil.copyfile(packs / "q4.game/default_build_menu.xml", profile / "default_build_menu.xml")
    shutil.copyfile(packs / "q4.game/q4base/default_shaderlist.txt", profile / "jkx/default_shaderlist.txt")
    launcher = INSTALL / "Start-NetRadiant.cmd"
    launcher.write_text('@echo off\npython "%~dp0..\\tools\\jkx\\netradiant.py" %*\nif errorlevel 1 pause\n',
                        encoding="ascii", newline="\r\n")


def command(q4, map_file):
    executable = EDITOR / "radiant.exe"
    resources = (INSTALL / "jkx", INSTALL / "baseoq4", q4.resolve() / "q4base")
    for path in (executable, EDITOR / "gamepacks/games/jkx.game", resources[0] / "mod.json",
                 resources[1] / "pak0.pk4", resources[2] / "pak001.pk4"):
        if not path.is_file():
            raise FileNotFoundError(path)
    engine_path = INSTALL.as_posix() + "/"
    args = [str(executable), "-global-gamefile", "jkx.game", "-global-gamePrompt", "false",
            "-jkx.game-EnginePath", engine_path, "-jkx.game-InstalledDevFilesPath", engine_path,
            "-jkx.game-LoadLastMap", "false"]
    for index, path in enumerate(resources):
        args.extend((f"-jkx.game-ExtraResourcePath{index}", path.as_posix() + "/"))
    if map_file:
        args.append(str(map_file.resolve(strict=True)))
    return args


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--install", action="store_true", help="stage the Windows editor, JKX profile and launcher")
    parser.add_argument("--debug", action="store_true", help="run the editor under GDB and print the stack on a stop")
    parser.add_argument("--q4", type=Path, default=DEFAULT_Q4, help="retail Quake 4 directory")
    parser.add_argument("map", type=Path, nargs="?", help="optional .map to open")
    args = parser.parse_args()
    if os.name != "nt":
        parser.error("this launcher uses the Windows x64 distribution")
    if args.install:
        install()
    elif args.debug:
        debugger_bin = ROOT / ".tmp/netradiant-build/deps/mingw64/bin"
        msys_bin = Path(os.environ.get("MINGW_PREFIX", "C:/msys64/mingw64")) / "bin"
        env = os.environ.copy()
        env["PATH"] = os.pathsep.join((str(debugger_bin), str(msys_bin), env["PATH"]))
        subprocess.run([debugger_bin / "gdb.exe", "-q", "-ex", "set pagination off",
                        "-ex", "set cwd " + EDITOR.as_posix(), "-ex", "set environment PATH " + os.environ["PATH"], "-ex", "run",
                        "-ex", "thread apply all bt", "--args", *command(args.q4, args.map)],
                       cwd=ROOT, env=env, check=True)
    else:
        subprocess.Popen(command(args.q4, args.map), cwd=EDITOR)
