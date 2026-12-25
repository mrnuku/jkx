"""Refresh the three JK2MP holdable images in the existing Classic texture output."""
import argparse
import sys
from pathlib import Path
import zipfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from jkx_sources import retail_archives


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("base", type=Path, help="Outcast GameData/base")
    args = parser.parse_args()
    output = ROOT / ".install/jkx/textures/jk2/classic"
    if not output.is_dir():
        parser.error(f"Missing Classic conversion at {output}")
    names = {f"gfx/hud/i_icon_{name}.tga" for name in ("bacta", "zoom", "sentrygun")}
    images = {}
    for archive in retail_archives(args.base, "jk2"):
        with zipfile.ZipFile(archive) as source:
            seen = set()
            for info in source.infolist():
                key = info.filename.casefold()
                if key in names:
                    if key in seen:
                        raise ValueError(f"Ambiguous {key} in {archive}")
                    seen.add(key)
                    images[key] = source.read(info)
    if names - images.keys():
        parser.error(f"Missing images {sorted(names - images.keys())}")
    for key, data in images.items():
        path = output / Path(key).name
        if not path.exists() or path.read_bytes() != data:
            path.write_bytes(data)
        print(path)


if __name__ == "__main__":
    main()
