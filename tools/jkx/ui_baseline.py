# Copyright (C) 2026 JKX
"""Compare U-campaign UI outputs with the reviewed pre-separation Git trees.

Run explicitly in a development checkout with both revisions available.
No generation, staging or engine launch is performed.
"""
import argparse
import re
import subprocess
from pathlib import Path
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[2]
UPSTREAM = "a7de5978281600b10821c805e38d9af1ff769cb9"  # v0.16.0
INTAKE = "127276944d1904c87667e1ea5b35a0badcc1728b"
BASE = Path("content/baseoq4")
MOD = Path("content/jkx")


def git(*args):
    return subprocess.check_output(["git", *args], cwd=ROOT)


def inventory():
    for path in git("diff", "--name-only", UPSTREAM, INTAKE, "--", BASE.as_posix()).decode().splitlines():
        source = Path(path)
        if source.suffix not in (".rui", ".gui"):
            continue
        pack, *parts = source.relative_to(BASE).parts
        name = Path(*parts)
        yield source, pack, name, pack == "pak0"
    for path in git("ls-tree", "-r", "--name-only", INTAKE, "--", "content/jkx/guis").decode().splitlines():
        source = Path(path)
        if source.suffix == ".rui":
            yield source, "jkx", source.relative_to(MOD), False


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--phase", choices=("intake", "overrides", "separated"), required=True)
    parser.add_argument("--stage", type=Path, help="Also compare extracted PK4 entries with the working tree")
    args = parser.parse_args()
    errors = []
    checked = 0

    def check(source, revision, pack, name, absent=False):
        nonlocal checked
        checked += 1
        path = (MOD if pack == "jkx" else BASE / pack) / name
        expected = None if absent else git("show", f"{revision}:{source.as_posix()}")
        # U5 changed only the two hilt selectors. Keep the rest of each
        # reviewed document byte-exact, including the order of its fields.
        if args.phase == "separated" and pack == "jkx" and expected:
            if name == Path("guis/menu/singleplayer.rui"):
                expected = expected.replace(
                    b'"campaignBlade":{"state":"jk.blade"}',
                    b'"preview":"campaign-hilt","previewIndex":{"state":"jk.blade"},"previewCount":5', 1)
            if name == Path("guis/menu/multiplayer.rui"):
                marker = b'"parts":[{"model":{"state":"jk.hiltModel"}}],'
                expected = expected.replace(b',"arenaLoadout":true', b'', 1).replace(
                    marker, marker + b'"preview":"arena-hilt",', 1)
            # U7 removes the second blend from declared scrollbar materials.
            # Match only these image controls, keeping all other bytes exact.
            rails = {
                "createserver.rui": "host-scroll",
                "joingame.rui": "(?:arena|info|lookup-list|lookup-details)-scroll",
                "loadgame.rui": "jk-scroll",
                "settings.rui": "jk[23]-setup-packages-scroll",
            }
            if name.name in rails:
                controls = rails[name.name] + "-(?:grip|rail)"
            elif name.name in ("singleplayer.rui", "multiplayer.rui"):
                controls = "jaden-(?:track|thumb)|weapon-hand[12]-scroll-(?:grip|rail|up|down)"
            else:
                controls = None
            if controls:
                expected = re.sub(
                    rb'("id":"(?:' + controls.encode() + rb')","type":"image","properties":\{[^\]]*?)'
                    rb',"image-blend":\{"type":"keyword","value":"additive"\}',
                    rb'\1', expected)
        current = (ROOT / path).read_bytes() if (ROOT / path).is_file() else None
        if current != expected and (args.phase == "separated" or current is None or expected is None or
                                    current.replace(b"\r\n", b"\n") != expected.replace(b"\r\n", b"\n")):
            errors.append(f"{path} differs from {revision[:9]} {source}" if not absent else f"unexpected {path}")
        if args.stage:
            folder = args.stage / ("jkx" if pack == "jkx" else "baseoq4")
            with ZipFile(folder / f"{pack}.pk4") as archive:
                matches = [p for p in archive.namelist() if p.casefold() == name.as_posix().casefold()]
                if matches != ([] if absent else [name.as_posix()]) or (not absent and archive.read(matches[0]) != current):
                    errors.append(f"{pack}.pk4 {name} has unexpected bytes, spelling or count")

    for source, pack, name, override in inventory():
        restore = args.phase == "separated" and pack != "jkx"
        check(source, UPSTREAM if restore else INTAKE, pack, name, restore and name.name == "connect.rui")
        if pack != "jkx":
            check(source, INTAKE, "jkx", name, not override or args.phase == "intake")
    if errors:
        raise SystemExit("\n".join(errors))
    print(f"{args.phase}: {checked} UI path checks passed" + (" including PK4 entries" if args.stage else ""))


if __name__ == "__main__":
    main()
