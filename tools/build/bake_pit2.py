"""Compile the edited Pit2 map and publish its two-bounce light grid.

To recreate the saved editor map when pit2.map is absent, copy the converted
.install/jkx/maps/jk2/pit.map to pit2.map in the same directory. From the
repository root apply the editor delta before running Bake-Pit2.cmd:

git -c core.autocrlf=false apply --no-index --directory=.install/jkx/maps/jk2 tools/jkx/pit2.patch
"""

from contextlib import ExitStack
from pathlib import Path
import re
import tempfile

from convert_kejim_campaign import (
    GRID_SUFFIXES, MAP_DIR, ROOT, bake_scene_grid, compiled_geometry_crc, native_run, sha256_file,
)
from stage_direct_run_game_module import atomic_copy_if_changed


def bake(q4: Path, client_name: str) -> None:
    runtime = ROOT / ".install"
    profile = ROOT / ".tmp/jkx/test-profiles/charge-light"
    maps = runtime / MAP_DIR
    source = maps / "pit2.map"
    original_hash = sha256_file(source)
    scratch = profile / MAP_DIR
    scratch.mkdir(parents=True, exist_ok=True)
    if (scratch / source.name).exists():
        raise ValueError(f"A profile copy could shadow the edited map: {scratch / source.name}")

    def run(label, commands):
        label = label if label.startswith("pit2-") else "pit2-" + label
        log = profile / "jkx/logs" / (label + ".log")
        print(f"{label}: {log}", flush=True)
        (profile / (label + "-process.log")).unlink(missing_ok=True)
        log.unlink(missing_ok=True)
        return native_run(runtime / client_name, runtime, q4.resolve(), profile,
                          ROOT / ".tmp/jkx/runtime-cache", label, commands, 3600)

    lock = profile / "pit2-bake.lock"
    lock.touch(exist_ok=False)
    try:
        for pattern in ("pit2.proc", "pit2.cm", "pit2.aas*", *(f"pit2{s}" for s in GRID_SUFFIXES)):
            for path in scratch.glob(pattern):
                path.unlink()
        log = run("compile", ["+dmap", "savePath", "shadowOpt", "1", "maps/jk2/pit2"])
        if ("seconds to create AAS" not in log or
                re.search(r"\*{3,}\s+leaked|AAS navigation for .* was not fully rebuilt", log, re.I)):
            raise RuntimeError(f"Pit2 compile failed. See {profile / 'jkx/logs/pit2-compile.log'}")
        compiled = [scratch / "pit2.proc", scratch / "pit2.cm", *sorted(scratch.glob("pit2.aas*"))]
        if scratch / "pit2.aas32" not in compiled or len({compiled_geometry_crc(path) for path in compiled}) != 1:
            raise RuntimeError("The Pit2 geometry, collision and navigation outputs do not match")

        # A previous grid in the package can take precedence over a fresh profile bake.
        # Keep the last complete bake recoverable until both new grid files validate.
        with tempfile.TemporaryDirectory(dir=profile, prefix="pit2-previous-") as backup, ExitStack() as rollback:
            grids = [scratch / ("pit2" + suffix) for suffix in GRID_SUFFIXES]
            for path in compiled + grids:
                dest = maps / path.name
                if dest.exists():
                    saved = Path(backup) / dest.name
                    dest.replace(saved)
                    rollback.callback(saved.replace, dest)
                else:
                    rollback.callback(dest.unlink, missing_ok=True)
            for path in compiled:
                atomic_copy_if_changed(path, maps / path.name)
            result = bake_scene_grid(run, profile, "pit2", compiled_proc=maps / "pit2.proc", bounces=2)
            if sha256_file(source) != original_hash:
                raise RuntimeError("Pit2 changed during the bake. Save the map and rerun.")
            for path in grids:
                atomic_copy_if_changed(path, maps / path.name)
            rollback.pop_all()
        print(f"Pit2 ready: {result['validProbes']}/{result['probes']} valid probes. Load with: devmap jk2/pit2")
    finally:
        lock.unlink()
