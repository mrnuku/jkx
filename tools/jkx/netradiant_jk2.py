# Copyright (C) 2026 JKX
"""Install and launch an isolated NetRadiant-custom editor for retail Jedi Outcast SP."""

import argparse
import hashlib
from pathlib import Path
import shutil
import subprocess
import zipfile

from netradiant import ARCHIVE, DIGEST, INSTALL, ROOT


EDITOR = INSTALL / "netradiant-jk2"
PROJECT = EDITOR / "GameData"
DEFAULT_RETAIL = Path("D:/games/steam/steamapps/common/Jedi Outcast/GameData")
RAVEN_DIGEST = "15c522b2e813ef137599030512721e518f11db6451459f3cc7b5903df30341ca"


def verify(path, expected):
    with path.open("rb") as stream:
        if hashlib.file_digest(stream, "sha256").hexdigest() != expected:
            raise ValueError(f"Unexpected archive checksum: {path}")


def install(archive, raven):
    verify(archive, DIGEST)
    verify(raven, RAVEN_DIGEST)
    with zipfile.ZipFile(archive) as distribution:
        distribution.extractall(EDITOR)
    (EDITOR / "settings").mkdir(exist_ok=True)
    with zipfile.ZipFile(raven) as tools:
        for member in tools.infolist():
            if not member.filename.startswith("base/") or member.is_dir():
                continue
            destination = PROJECT / member.filename
            if destination.exists():
                continue
            destination.parent.mkdir(parents=True, exist_ok=True)
            with tools.open(member) as source, destination.open("xb") as target:
                shutil.copyfileobj(source, target)
    (INSTALL / "Start-NetRadiant-JK2.cmd").write_text(
        '@echo off\npython "%~dp0..\\tools\\jkx\\netradiant_jk2.py" %*\nif errorlevel 1 pause\n',
        encoding="ascii", newline="\r\n")


def launch(retail, map_file):
    retail_base = retail.resolve() / "base"
    if not (retail_base / "assets0.pk3").is_file():
        raise FileNotFoundError(retail_base / "assets0.pk3")
    project = PROJECT.as_posix() + "/"
    args = [str(EDITOR / "radiant.exe"), "-global-gamefile", "jk2.game", "-global-gamePrompt", "false",
            "-jk2.game-GameMode", "sp", "-jk2.game-EnginePath", project,
            "-jk2.game-InstalledDevFilesPath", project, "-jk2.game-LoadLastMap", "false",
            "-jk2.game-ExtraResourcePath0", retail_base.as_posix() + "/"]
    if map_file:
        args.append(str(map_file.resolve(strict=True)))
    subprocess.Popen(args, cwd=EDITOR)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--install", action="store_true")
    parser.add_argument("--archive", type=Path, default=ROOT / ".tmp" / ARCHIVE)
    parser.add_argument("--raven-tools", type=Path, default=ROOT / ".tmp/jkx/raven-tools/JK2EditingTools.exe")
    parser.add_argument("--retail", type=Path, default=DEFAULT_RETAIL)
    parser.add_argument("map", type=Path, nargs="?")
    args = parser.parse_args()
    if args.install:
        install(args.archive, args.raven_tools)
    else:
        launch(args.retail, args.map)
