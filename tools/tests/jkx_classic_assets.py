"""Verify the Academy SP menu bindings published by convert_yavin.py hud."""
import json
from pathlib import Path
import re


def check(game):
    source = (game / "def/jk3_classic.def").read_text(encoding="utf8")
    rects = re.findall(r'^"(\w+)" "(-?\d+ -?\d+ -?\d+ -?\d+)"$', source, re.M)
    if len(rects) != 25 or dict(rects).get("righthud") != "640 368 -112 112":
        raise ValueError("Check signed Academy frame and gauge coordinates")
    keys = re.findall(r'"(#str_\d+)"', source)
    if len(keys) != 94 or len(set(keys)) != len(keys):
        raise ValueError("Expected distinct Academy menu keys")
    for language in ("english", "french", "german", "spanish"):
        table = (game / f"strings/{language}_jk3_classic.lang").read_text(encoding="utf8")
        entries = re.findall(r'^"(#str_\d+)" (".*")$', table, re.M)
        if sorted(key for key, _ in entries) != sorted(keys) or not all(json.loads(value) for _, value in entries):
            raise ValueError(language)
    materials = (game / "materials/jk3/classic.mtr").read_text(encoding="utf8")
    media = re.findall(r'^"mtr_hud\d+" "([^"]+)"', source, re.M)
    declared = re.findall(r"^jk3/classic/\w+", materials, re.M)
    paths = re.findall(r"^map (textures/\S+)", materials, re.M)
    if len(set(declared)) != 85 or sorted(media) != sorted(declared) or len(paths) != len(media):
        raise ValueError("Check Academy material registration and preload list")
    for path in paths:
        if not (game / path).is_file():
            raise FileNotFoundError(path)
    print("Academy Classic assets verified", len(rects), "rectangles,", len(keys), "keys per language,",
          len(media), "materials,", sum(p.startswith("textures/jkx/") for p in paths), "shared images")


if __name__ == "__main__":
    check(Path(__file__).resolve().parents[2] / ".install/jkx")
