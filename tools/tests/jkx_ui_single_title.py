# Copyright (C) 2026 JKX
"""Temporarily isolate each loose pair of JKX home banks and probe disconnected menus."""
import argparse
from contextlib import contextmanager
import csv
import hashlib
import os
from pathlib import Path
import re
import subprocess
import time
from zipfile import ZipFile

from jkx_classic_runtime import PROFILE, ROOT, RUNTIME, native_run, preserve_profile


def idle():
    if os.name != "nt":
        raise RuntimeError("Physical bank isolation requires the Windows JKX process guard")
    result = subprocess.run(["tasklist", "/FO", "CSV", "/NH"], capture_output=True, check=True,
                            creationflags=subprocess.CREATE_NO_WINDOW, timeout=15)
    if any(row and row[0].lower().startswith("jkx") for row in csv.reader(result.stdout.decode("mbcs").splitlines())):
        raise RuntimeError("Close every JKX process before isolating the installed banks")


def banks(title):
    return (f"def/{title}/controls.def", f"def/{title}mp_hud_text.def")


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


@contextmanager
def isolated(title):
    idle()
    stage = (ROOT / ".install/jkx").resolve(strict=True)
    if stage != RUNTIME / "jkx" or PROFILE.resolve(strict=True) != ROOT / ".tmp/jkx/test-profiles/charge-light":
        raise RuntimeError("Expected the development runtime and isolated charge-light profile")
    keys = banks("jk2") + banks("jk3")
    for location in (stage, PROFILE / "jkx"):
        for pack in location.glob("*.pk4"):
            with ZipFile(pack) as archive:
                if set(map(str.lower, archive.namelist())).intersection(keys):
                    raise RuntimeError(f"Alternate bank in {pack}")
    original = {}
    for key in keys:
        path = stage / key
        if path.resolve(strict=True) != path or not path.stat().st_size or (PROFILE / "jkx" / key).exists():
            raise RuntimeError(f"Unsafe or shadowed bank {path}")
        original[path] = digest(path)
    backup = ROOT / ".tmp/ru11-isolated-banks"
    if backup.resolve() != backup:
        raise RuntimeError("Unexpected backup destination")
    backup.mkdir(mode=0o700)
    pairs = [(stage / key, backup / Path(key).name) for key in banks(title)]
    print(f"Temporarily moving {title} banks to {backup}", flush=True)
    try:
        for path, saved in pairs:
            path.rename(saved)
            if digest(saved) != original[path]:
                raise RuntimeError(f"Bank changed during isolation: {saved}")
        yield
    finally:
        failures = []
        for path, saved in reversed(pairs):
            try:
                if saved.exists():
                    # Windows rename refuses to overwrite a replacement.
                    saved.rename(path)
            except OSError as error:
                failures.append(str(error))
        for path, expected in original.items():
            if not path.is_file() or digest(path) != expected:
                failures.append(str(path))
        if failures:
            raise RuntimeError(f"Check bank recovery in {backup}: {failures}")
        backup.rmdir()
        print("All four bank hashes restored", flush=True)


def probe(q4, title, absent):
    label = f"ru11-only-{title}-{time.time_ns()}"
    log = PROFILE / "jkx/logs" / (label + ".log")
    print(log, flush=True)
    settings = dict(r_screen=0, r_mode=-1, r_windowWidth=1280, r_windowHeight=720, r_customWidth=1280,
                    r_customHeight=720, r_fullscreenDesktop=0, r_borderless=1, r_borderlessDefaultMigrated=1,
                    r_multiSamples=0, in_mouse=0, in_joystick=0, s_noSound=1, ui_retained=1,
                    cg_hudStyle="classic", sys_lang="english", ui_jediHome=absent + "mp",
                    fs_screenshotPath="savepath", r_screenshotCopyClipboard=0)
    args = [v for k, value in settings.items() for v in ("+set", k, str(value))]
    commands = ["disconnect", "waitMsec 3200"]
    for mode in ("sp", "mp"):
        front = title + mode + "-front-"
        commands += ["ui_jediHome", "openq4_retainedGui report",
                     f"openq4_retainedGui inspect {front}title", f"openq4_retainedGui inspect {front}mode",
                     f"openq4_retainedGui focus {front}mode", "wait 6", "openq4_retainedGui report",
                     f"screenshot screenshots/{label}-{mode}.png", "wait 6",
                     "openq4_retainedGui menu accept 1", "wait 3", "openq4_retainedGui menu accept 0", "waitMsec 1100"]
    commands += ["ui_jediHome", "echo RU11_HOME_END"]
    cfg = PROFILE / "jkx/configs" / (label + ".cfg")
    with cfg.open("x", encoding="ascii") as stream:
        for command in commands:
            verb, *params = command.split()
            print(verb, *(f'"{p}"' for p in params), file=stream)
    try:
        with preserve_profile(), isolated(absent):
            native_run(RUNTIME / "jkx.exe", RUNTIME, q4, PROFILE, ROOT / ".tmp/jkx/runtime-cache", label,
                       args + ["+exec", "configs/" + cfg.name], 120, visible=False, render_api="vulkan")
    finally:
        cfg.unlink()
    text = log.read_text(encoding="utf-8", errors="replace")
    homes = re.findall(r'"ui_jediHome" is:"(jk[23][sm]p)"', text)
    if homes != [title+"sp", title+"mp", title+"sp"] or "RU11_HOME_END" not in text:
        raise RuntimeError(f"Unexpected home sequence {homes} in {log}")
    for mode in ("sp", "mp"):
        front = title + mode + "-front-"
        for role, display in (("title", "none"), ("mode", "block")):
            if not re.search(rf"RETAINED_GUI_NODE id={front}{role} .*display={display} ", text):
                raise RuntimeError(f"Expected {front}{role} display={display} in {log}")
        if f"focus={front}mode " not in text or f"Wrote screenshots/{label}-{mode}.png" not in text:
            raise RuntimeError(f"Missing focused {front}mode capture in {log}")
    print(homes)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    root = parser.parse_args().q4.resolve(strict=True)
    if not (root / "q4base/pak001.pk4").is_file():
        parser.error("Expected retail Quake 4")
    for selected, unavailable in (("jk2", "jk3"), ("jk3", "jk2")):
        probe(root, selected, unavailable)
