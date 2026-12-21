"""Publish the JKX Windows entry points from Meson's linked executables."""

import argparse
import filecmp
import os
from pathlib import Path
import shutil
import tempfile

from jkx_runtime import WINDOWS_CLIENT, WINDOWS_ICON, WINDOWS_SERVER


def stage(destination: Path, client: Path, server: Path, icon: Path) -> None:
    files = [(client, WINDOWS_CLIENT), (server, WINDOWS_SERVER), (icon, WINDOWS_ICON)]
    backend = client.with_name("jkx-inference.dll")
    if client.is_file() and b"jkx-inference.dll" in client.read_bytes().lower():
        files.insert(0, (backend, backend.name))
    for source, _ in files:
        if not source.is_file():
            raise FileNotFoundError(source)
    destination.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=destination, prefix=".jkx-stage-") as work:
        for source, name in files:
            target = destination / name
            if target.is_file() and filecmp.cmp(source, target, shallow=False):
                continue
            temporary = Path(work) / name
            shutil.copy2(source, temporary)
            temporary.replace(target)
            print(f"Staged {target}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ("destination", "client", "server", "icon"):
        parser.add_argument(key, type=Path)
    args = parser.parse_args()
    destination = args.destination
    if os.environ.get("MESON_INSTALL_PREFIX") and os.environ.get("DESTDIR"):
        destination = Path(os.environ["DESTDIR"]) / destination.relative_to(destination.anchor)
    stage(destination, args.client, args.server, args.icon)
