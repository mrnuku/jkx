# Copyright (C) 2026 JKX
"""Build the Pit2 variant with the same native map rules as the installer."""
import argparse
from contextlib import contextmanager
from hashlib import sha256
import os
from pathlib import Path
import sys
from tempfile import TemporaryDirectory

from inventory_jkx_pk3 import CLIENT, RUNTIME, SCRATCH, native_run, resolved_root
from loose_map import publish

MAPS = RUNTIME / "jkx/maps/jk2"


@contextmanager
def derive(parent: Path, q4: Path | None = None):
    if q4 is None:
        sys.path.insert(0, str(RUNTIME.parent / "tools/jkx"))
        from launch_play import DEFAULT_Q4
        q4 = Path(os.environ["OPENQ4_BASEPATH"]) if "OPENQ4_BASEPATH" in os.environ else DEFAULT_Q4
    if not q4:
        raise ValueError("Provide --q4 or OPENQ4_BASEPATH for native Pit2 conversion")
    with TemporaryDirectory(prefix="pit2-", dir=resolved_root(SCRATCH)) as directory:
        profile = Path(directory)
        cache = profile / "cache"
        cache.mkdir()
        command = ["+set", "jkx_worker", "1", "+jkxQ3Convert", "derive-scene", "jk2/pit2", str(parent.resolve(strict=True))]
        log = native_run(CLIENT, RUNTIME, q4.resolve(strict=True), profile, cache, "pit2", command, 180,
                         render_api="vulkan")
        result = profile / "jkx/derived/jk2/pit2.map"
        if not result.is_file() or result.resolve() != result:
            details = [line for line in log.splitlines() if ".rules:" in line or "failed to derive" in line]
            raise ValueError(f"Pit2 conversion failed for {parent}\n" + "\n".join(details[-5:]))
        payload = result.read_bytes()
        if f"jkxQ3Convert: derived jk2/pit2 {len(payload)} {sha256(payload).hexdigest()}" not in log:
            raise ValueError("Missing or invalid native Pit2 receipt")
        yield result


def ensure(path, regenerate=False, *, q4=None):
    if path.exists() and not regenerate:
        return
    with derive(path.with_name("pit.map"), q4) as generated:
        if not publish(generated, path):
            raise FileExistsError(f"Pit2 has additional editor changes or no receipt. Keeping {path}.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--regenerate", action="store_true", help="Refresh only an untouched generated map")
    parser.add_argument("--q4", type=Path, help="Quake 4 installation")
    args = parser.parse_args()
    ensure(MAPS / "pit2.map", args.regenerate, q4=args.q4)
