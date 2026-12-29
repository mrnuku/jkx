# Copyright (C) 2026 JKX
"""Exercise retained document precedence and cache identity without loading a map."""
import argparse
from pathlib import Path
import re
import subprocess
import sys
from uuid import uuid4
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from jkx_runtime import WINDOWS_SERVER

STAGE = ROOT / ".install"
CONNECT = "guis/menu/connect.rui"
MEMBERS = {
    "guis/loading/initialization.rui": "jkx/jkx.pk4",
    CONNECT: "jkx/jkx.pk4",
    "guis/menu/settings.rui": "jkx/jkx.pk4",
    "guis/hud/subtitles.rui": "jkx/jkx.pk4",
    "guis/menu/title.rui": "baseoq4/pak0.pk4",
}
TRACE = re.compile(r"touchFile source=(.+?) size=(\d+) stamp=(-?\d+) probeSize=(\d+) probeStamp=(-?\d+)")


def probe(server, q4, profile, loose=None):
    log = f"ui-origin-{uuid4().hex}.log"
    cmd = [str(server)]
    options = dict(fs_basepath=q4, fs_savepath=profile, fs_homepath=profile, fs_devpath=profile,
                   fs_game="jkx", fs_cachepath=profile / "cache", logFile=2, logFileName="logs/" + log,
                   net_ip="127.0.0.1", net_port=29289, net_LANServer=1, win_allowMultipleInstances=1,
                   s_noSound=1, si_pure=0, jkx_configured=1)
    for key, value in options.items():
        cmd.extend(["+set", key, str(value)])
    cmd.extend(["+fs_debug", "2"])
    for item in MEMBERS:
        cmd.extend(["+touchFile", item])
    cmd.extend(["+fs_debug", "0", "+quit"])
    print(log, flush=True)
    subprocess.run(cmd, cwd=STAGE, creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0), timeout=120, check=True)
    logfile, = profile.glob("*/logs/" + log)
    data = logfile.read_text(encoding="utf-8", errors="replace")
    matches = TRACE.findall(data)
    for (item, archive), (path, size, stamp, probe_size, probe_stamp) in zip(MEMBERS.items(), matches, strict=True):
        if (size, stamp) != (probe_size, probe_stamp):
            raise ValueError(f"{item}: stream and cache probe disagree")
        if item == CONNECT and loose:
            expected = loose
            metadata = loose.stat()
            length, identity = metadata.st_size, int(metadata.st_mtime)
        else:
            expected = STAGE / archive / item
            with ZipFile(STAGE / archive) as package:
                member = package.getinfo(item)
            # FS_PakMemberContentStamp for the x64 runtime.
            length = member.file_size
            identity = -2 - (((length << 32) | member.CRC) & 0x3fffffffffffffff)
        if (Path(path), int(size), int(stamp)) != (expected, length, identity):
            raise ValueError(f"Unexpected origin or stamp for {item}: {path} {size} {stamp}")
        print(path, size, stamp)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True, help="retail installation containing q4base")
    parser.add_argument("--profile", type=Path, required=True, help="existing profile beneath .tmp/jkx/test-profiles")
    parser.add_argument("--server", type=Path, default=STAGE / WINDOWS_SERVER if sys.platform == "win32" else None)
    args = parser.parse_args()
    profile = args.profile.resolve(strict=True)
    q4 = args.q4.resolve(strict=True)
    profiles = (ROOT / ".tmp/jkx/test-profiles").resolve(strict=True)
    if not profile.is_dir() or profiles not in profile.parents or not (q4 / "q4base/pak001.pk4").is_file():
        parser.error("Expected an isolated test profile and a retail Quake 4 installation")
    if not args.server or args.server.resolve().parent != STAGE.resolve():
        parser.error("Select the dedicated server staged under .install with --server")
    server = args.server.resolve(strict=True)
    probe(server, q4, profile)
    loose = STAGE / "jkx" / CONNECT
    if not loose.resolve().is_relative_to((STAGE / "jkx").resolve()):
        raise ValueError("Loose fixture would escape the staged game directory")
    loose.parent.mkdir(parents=True, exist_ok=True)
    payload = (ROOT / "content/jkx" / CONNECT).read_bytes()
    with loose.open("xb") as stream:
        stream.write(payload)
    try:
        probe(server, q4, profile, loose)
    finally:
        if loose.read_bytes() == payload:
            loose.unlink()


if __name__ == "__main__":
    main()
