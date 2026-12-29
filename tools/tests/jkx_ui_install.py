# Copyright (C) 2026 JKX
"""Read-only RU11 stage audit. Use jkx_ui_origins.py for actual engine lookup probes."""
import argparse
from pathlib import Path
import subprocess
import tempfile
from zipfile import ZipFile


ROOT = Path(__file__).resolve().parents[2]


def audit(stage, titles):
    source = ROOT / "content/jkx/guis"
    expected = {"guis/" + file.relative_to(source).as_posix(): file for file in source.rglob("*.rui")}
    game = stage / "jkx"
    packed = {}
    for path in game.glob("*.pk4"):
        with ZipFile(path) as archive:
            for entry in archive.infolist():
                key = entry.filename.lower()
                if key in expected or key.endswith(("/controls.def", "mp_hud_text.def")):
                    if key in packed:
                        raise ValueError(f"Ambiguous {key} in {path} and {packed[key]}")
                    if not entry.file_size or (key in expected and archive.read(entry) != expected[key].read_bytes()):
                        raise ValueError(f"Empty or stale {path}/{key}")
                    packed[key] = path.name
    loose = 0
    for key, file in expected.items():
        if packed.get(key) != "jkx.pk4":
            raise ValueError(f"Missing jkx.pk4/{key}")
        if (game / key).exists():
            if (game / key).read_bytes() != file.read_bytes():
                raise ValueError(f"Loose override hides current package member {key}")
            loose += 1
    with ZipFile(stage / "baseoq4/pak0.pk4") as stock:
        # A stock touch basename wins before any desktop fallback.
        touch = {"guis/menu/touch/" + Path(key).name for key in expected if key.startswith("guis/menu/")}
        collisions = touch.intersection(stock.namelist())
        if collisions - expected.keys():
            raise ValueError(f"Stock touch overrides: {sorted(collisions - expected.keys())}")
    print(f"{len(expected)} packaged documents, {loose} matching loose overrides, {len(collisions)} touch overrides")
    for title in titles:
        for key in (f"def/{title}/controls.def", f"def/{title}mp_hud_text.def"):
            path = game / key
            owner = ("loose" if path.stat().st_size else None) if path.is_file() else packed.get(key)
            if not owner:
                raise ValueError(f"Missing or empty home bank {key}")
            print(key, owner)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--stage", type=Path, default=ROOT / ".install")
    parser.add_argument("--titles", nargs="+", choices=("jk2", "jk3"), default=["jk2", "jk3"])
    parser.add_argument("--compiler", default="clang++")
    args = parser.parse_args()
    audit(args.stage, args.titles)
    (ROOT / ".tmp").mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=ROOT / ".tmp") as work:
        source = ROOT / "tools/tests/native/JKXInstalledHomesTest.cpp"
        binary = Path(work) / "homes.exe"
        subprocess.run([args.compiler, "-std=c++20", "-Wall", "-Wextra", str(source), "-o", str(binary)],
                       cwd=work, check=True)
        subprocess.run([binary], cwd=work, check=True, timeout=30)


if __name__ == "__main__":
    main()
