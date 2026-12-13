"""Refresh the three JK2MP holdable images in the existing Classic texture output."""
import argparse
from pathlib import Path
import zipfile

ROOT = Path(__file__).resolve().parents[2]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("base", type=Path, help="Outcast GameData/base")
    args = parser.parse_args()
    output = ROOT / ".install/jkx/textures/jk2/classic"
    if not output.is_dir():
        parser.error(f"Missing Classic conversion at {output}")
    names = {f"gfx/hud/i_icon_{name}.tga" for name in ("bacta", "zoom", "sentrygun")}
    images = {}
    for archive in sorted(args.base.glob("assets*.pk3")):
        with zipfile.ZipFile(archive) as source:
            for info in source.infolist():
                key = info.filename.lower()
                if key in names:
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
