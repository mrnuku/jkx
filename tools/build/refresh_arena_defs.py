"""Refresh generated arena declarations without changing compiled scenes."""

import argparse
import os
from pathlib import Path
import re
import tempfile
import time

from convert_kejim_campaign import MAX_BSP, ROOT, native_run, retail_member


def verify_upgrade(old: bytes, new: bytes, title: str) -> int:
    """Only permit new metadata on an otherwise unchanged generated declaration."""
    keys = re.search(rb'^"title" "' + title.encode() + rb'"\n"arenaOrder" "([0-9]+)"\n', new, re.M)
    if not keys:
        raise ValueError("Missing or incorrect source identity")
    without_order = new[:keys.start()] + new[keys.end():]
    legacy = re.sub(rb'^"loading_name" "[^"\r\n]*"\n', b'', without_order, count=1, flags=re.M)
    if old not in (new, without_order, legacy):
        raise ValueError("Existing map declaration differs beyond generated metadata")
    return int(keys[1])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--retail", type=Path, required=True)
    parser.add_argument("--title", choices=("jk2", "jk3"), required=True)
    parser.add_argument("maps", nargs="+")
    args = parser.parse_args()
    runtime = ROOT / ".install"
    profile = ROOT / ".tmp/jkx/test-profiles/charge-light"
    scratch = ROOT / ".tmp/jkx/converter-scratch/input"
    retail = args.retail.resolve(strict=True)
    scratch.mkdir(parents=True, exist_ok=True)
    client = runtime / ("jkx.exe" if os.name == "nt" else "openQ4-client_x64")
    title = args.title
    prefix = "maps/mp/" if title == "jk3" else "maps/"
    maps = list(dict.fromkeys(args.maps))
    with tempfile.TemporaryDirectory(dir=scratch) as tmp:
        commands = ["+set", "in_mouse", "0", "+set", "in_joystick", "0"]
        for stem in maps:
            if not re.fullmatch(r"[a-z0-9_]+", stem):
                raise ValueError(stem)
            bsp = Path(tmp) / (stem + ".bsp")
            bsp.write_bytes(retail_member(retail, prefix + bsp.name, MAX_BSP))
            commands.extend(("+jkxQ3Convert", "--title", title, "arena-def",
                             str(bsp), stem, str(retail)))
        log = native_run(client, runtime, args.q4.resolve(strict=True), profile,
                         ROOT / ".tmp/jkx/runtime-cache", f"arena-{title}-{time.time_ns()}",
                         commands, 420, render_api="vulkan")
    for stem in maps:
        name = f"{title}_{stem}.def"
        target = runtime / "jkx/def" / name
        old = target.read_bytes()
        output = profile / "jkx/q3convert" / name
        if f"verified arena declaration q3convert/{name}\n" not in log:
            raise RuntimeError(f"No native declaration receipt for {stem}")
        new = output.read_bytes()
        order = verify_upgrade(old, new, title)
        if old != new:
            with tempfile.NamedTemporaryFile(dir=target.parent, delete=False) as pending:
                pending.write(new)
            path = Path(pending.name)
            try:
                if target.read_bytes() != old:
                    raise RuntimeError(f"{target} changed during conversion")
                path.replace(target)
            finally:
                path.unlink(missing_ok=True)
        print(f"{title}/{stem}: arenaOrder={order}, {'unchanged' if old == new else 'updated'}")


if __name__ == "__main__":
    main()
