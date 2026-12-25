"""Check indexed setup scene inputs against the staged Pit and Yavin reference outputs."""

import argparse
from datetime import datetime, timezone
from pathlib import Path
import shutil
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from inventory_jkx_pk3 import CLIENT, RUNTIME, SCRATCH, native_run, resolved_root, sha256_file


def loose_reference(q4, base, logs):
    with tempfile.TemporaryDirectory(prefix="pit-reference-", dir=resolved_root(SCRATCH)) as tmp:
        profile = Path(tmp)
        cache = profile / "cache"
        cache.mkdir()
        pit = profile / "jkx/maps/jk2/pit.map"
        bsp = profile / "jkx/source/jk2/pit.bin"
        command = ["+set", "jkx_worker", "1",
                   "+jkxQ3Convert", "extract", str(base / "assets0.pk3"), "maps/pit.bsp", "pit",
                   "+jkxQ3Convert", "--namespace", "jk2", "scene", str(bsp), "0", "pit", str(base), "brush-world",
                   "+jkxQ3Convert", "test-pit-variant", str(pit)]
        native_run(CLIENT, RUNTIME, q4, profile, cache, "reference", command, 300, render_api="vulkan")
        log = profile / "jkx/logs/reference.log"
        shutil.copyfile(log, logs / log.name)
        variant, = (line for line in log.read_text(encoding="utf-8", errors="replace").splitlines()
                    if line.startswith("jkxQ3Convert: Pit2 variant "))
        return sha256_file(bsp), sha256_file(pit), variant


def run(q4, outcast, academy):
    logs = ROOT / ".tmp/jkx/setup-scenes" / datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S.%fZ")
    logs.mkdir(parents=True)
    print(logs, sha256_file(CLIENT), flush=True)
    bsp_hash, pit_hash, variant = loose_reference(q4, outcast, logs)
    with tempfile.TemporaryDirectory(prefix="scenes-", dir=resolved_root(SCRATCH)) as tmp:
        profile = Path(tmp)
        cache = profile / "cache"
        cache.mkdir()
        pit = profile / "jkx/maps/jk2/pit.map"
        # Use the same arguments as the setup worker after catalog expansion.
        command = ["+set", "jkx_worker", "1",
                   "+jkxQ3Convert", "--namespace", "jk2", "scene", "@jk2/pit", "0", "pit", str(outcast), "brush-world",
                   "+jkxQ3Convert", "test-pit-variant", str(pit),
                   "+jkxQ3Convert", "--namespace", "jk2", "waypoints", "@jk2/pit", "pit", str(outcast),
                   "+jkxQ3Convert", "--title", "jk3", "--namespace", "jk3", "sight-grid", "@jk3/yavin1b",
                   "yavin1b", str(academy)]
        for name in ("jk2/pit2", "jk2/kejim_base", "jk3/yavin1"):
            command.extend(("+jkxQ3Convert", "--namespace", "jk2", "scene", "@" + name, "0",
                            name.split("/")[1], str(outcast), "brush-world"))
        engine = profile / "jkx/logs/scenes.log"
        try:
            native_run(CLIENT, RUNTIME, q4, profile, cache, "scenes", command, 300, render_api="vulkan")
        finally:
            for path in (engine, profile / "scenes-process.log"):
                if path.is_file():
                    shutil.copyfile(path, logs / path.name)
        log = engine.read_text(encoding="utf-8", errors="replace")
        for name in ("jk2/pit2", "jk2/kejim_base", "jk3/yavin1"):
            if f"unavailable or invalid playable scene @{name} for jk2" not in log:
                raise RuntimeError(f"Missing whitelist rejection for {name}")
        if bsp_hash not in log or sha256_file(pit) != pit_hash or variant not in log:
            raise ValueError("Pit or Pit2 differs from a fresh loose BSP conversion")
        print("jk2/pit.map", pit_hash, variant)
        for path in ("jk2/pit.waypoints", "jk3/yavin1b.sightgrid"):
            generated = profile / "jkx/maps" / path
            reference = RUNTIME / "jkx/maps" / path
            print(path, sha256_file(generated))
            if sha256_file(generated) != sha256_file(reference):
                raise ValueError(f"{path} differs from staged reference")
        print("Setup scene checks passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ("q4", "outcast", "academy"):
        parser.add_argument("--" + key, required=True, type=Path)
    args = parser.parse_args()
    run(*(p.resolve(strict=True) for p in (args.q4, args.outcast, args.academy)))
