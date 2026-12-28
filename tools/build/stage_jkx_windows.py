# Copyright (C) 2026 JKX
"""Publish the JKX Windows entry points from Meson's linked executables."""

import argparse
import filecmp
import os
from pathlib import Path
import shutil
import tempfile

from jkx_runtime import WINDOWS_CLIENT, WINDOWS_ICON, WINDOWS_SERVER, module_filename


def stage(destination: Path, client: Path, server: Path, icon: Path, runtime: tuple[Path, ...] = ()) -> None:
    files = [(client, WINDOWS_CLIENT), (server, WINDOWS_SERVER), (icon, WINDOWS_ICON)]
    # The engine validates pack digests at startup and version-checks the
    # renderer interface. Publish these dependencies before the executables.
    rules = Path(__file__).resolve().parents[2] / "content/jkx/maprules"
    for source in sorted(rules.rglob("*.rules")):
        files.append((source, f"jkx/maprules/{source.relative_to(rules).as_posix()}"))
    for source in runtime:
        if source.name in ("jkx.pk4", "mod.json", module_filename("win32"), module_filename("win32", "arm64")):
            name = f"jkx/{source.name}"
        elif source.suffix.lower() == ".pk4":
            name = f"baseoq4/{source.name}"
        elif source.name.startswith("renderer-") and source.suffix.lower() == ".dll":
            name = source.name
        else:
            raise ValueError(f"Unexpected JKX runtime dependency: {source}")
        files.insert(0, (source, name))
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
            target.parent.mkdir(parents=True, exist_ok=True)
            temporary = Path(work) / target.name
            shutil.copy2(source, temporary)
            temporary.replace(target)
            print(f"Staged {target}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ("destination", "client", "server", "icon"):
        parser.add_argument(key, type=Path)
    parser.add_argument("runtime", type=Path, nargs="*")
    args = parser.parse_args()
    destination = args.destination
    if os.environ.get("MESON_INSTALL_PREFIX") and os.environ.get("DESTDIR"):
        destination = Path(os.environ["DESTDIR"]) / destination.relative_to(destination.anchor)
    stage(destination, args.client, args.server, args.icon, tuple(args.runtime))
