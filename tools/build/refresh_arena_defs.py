# Copyright (C) 2026 JKX
"""Refresh generated arena declarations without changing compiled scenes."""

import argparse
from hashlib import sha256
import json
import os
from pathlib import Path
import re
import tempfile
import time

from convert_kejim_campaign import MAX_BSP, ROOT, native_run, retail_member


def metadata_generations(new: bytes, title: str) -> tuple[int, bytes, bytes]:
    """Derive both earlier metadata layouts from the verified native output."""
    keys = re.search(rb'^"title" "' + title.encode() + rb'"\n"arenaOrder" "([0-9]+)"\n', new, re.M)
    if not keys:
        raise ValueError("Missing or incorrect source identity")
    without_order = new[:keys.start()] + new[keys.end():]
    legacy = re.sub(rb'^"loading_name" "[^"\r\n]*"\n', b'', without_order, count=1, flags=re.M)
    return int(keys[1]), without_order, legacy


def verify_upgrade(old: bytes, new: bytes, title: str) -> int:
    """Only permit new metadata on an otherwise unchanged generated declaration."""
    order, without_order, legacy = metadata_generations(new, title)
    generations = (new, without_order, legacy)
    if title == "jk3" and b'"Siege" "1"\n' in new:
        # Older converters emitted the class multiplier only in menu data.
        # Accept the exact pre-speed layout, never a changed existing speed.
        speed = (rb'^("(siege[12]_class(?:[1-9]|1[0-6])_)playerClass" "[0-5]"\n)'
                 rb'"\2speed" "-?\d+(?:\.\d+)?(?:e[+-]?\d+)?"\n')
        generations += tuple(re.sub(speed, rb'\1', body, flags=re.M) for body in generations)
        appearance = rb'^"(siege[12]_class(?:[1-9]|1[0-6])_)model" "[\w-]*"\n"\1skin" "[\w-]*"\n'
        generations += tuple(re.sub(appearance, b"", body, flags=re.M) for body in generations)
    if old not in generations:
        raise ValueError("Existing map declaration differs beyond generated metadata")
    return order


def replace_checked(target: Path, old: bytes, new: bytes):
    with tempfile.NamedTemporaryFile(dir=target.parent, delete=False) as pending:
        pending.write(new)
    path = Path(pending.name)
    try:
        if target.read_bytes() != old:
            raise RuntimeError(f"{target} changed during conversion")
        path.replace(target)
    finally:
        path.unlink(missing_ok=True)


def publish_declaration(target: Path, old: bytes, new: bytes, receipt: Path, title: str) -> str:
    previous = receipt.read_bytes() if receipt.is_file() else None
    owners = json.loads(previous) if previous is not None else {}
    key = "def/" + target.name
    if old == new:
        # An earlier metadata-only refresh could publish the new declaration
        # without advancing the scene receipt. Never adopt an edited file or
        # a receipt for any generation other than those exact older layouts.
        if key not in owners or owners[key] == sha256(new).hexdigest():
            return "unchanged"
        _, without_order, legacy = metadata_generations(new, title)
        if owners[key] not in (sha256(without_order).hexdigest(), sha256(legacy).hexdigest()):
            raise ValueError(f"{key} differs from its arena publication receipt")
        if target.read_bytes() != new:
            raise RuntimeError(f"{target} changed during conversion")
        owners[key] = sha256(new).hexdigest()
        replace_checked(receipt, previous, (json.dumps(owners, indent=2, sort_keys=True) + "\n").encode())
        return "receipt repaired"
    if key in owners and owners[key] != sha256(old).hexdigest():
        raise ValueError(f"{key} differs from its arena publication receipt")
    replace_checked(target, old, new)
    if key in owners:
        owners[key] = sha256(new).hexdigest()
        try:
            replace_checked(receipt, previous, (json.dumps(owners, indent=2, sort_keys=True) + "\n").encode())
        except Exception:
            replace_checked(target, new, old)
            raise
    return "updated"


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
            bsp.write_bytes(retail_member(retail, prefix + bsp.name, MAX_BSP, title=title))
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
        status = publish_declaration(target, old, new, ROOT / ".tmp/jkx" / f"{stem}-published.json", title)
        print(f"{title}/{stem}: arenaOrder={order}, {status}")


if __name__ == "__main__":
    main()
