# Copyright (C) 2026 JKX
"""Rebuild checked-in JKX language faces. Requires fonttools 4.59.2 only for regeneration."""
from hashlib import sha256
from pathlib import Path
import urllib.request

from fontTools import subset
from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont

ROOT = Path(__file__).resolve().parents[3]
CONTENT = ROOT / "content/jkx"
REVISION = "97b86ff6f36da243cc5de16185f9e82eebec2970"
FACES = {
    "chinese": ("SC", "a3041811a78c361b1de50f953c805e0244951c21c5bd412f7232ef0d899af0da"),
    "japanese": ("JP", "c2f3b4d463500a2ddcd3849cded1fceeb9fd6d1c32e6cbecd568453ba50fc68f"),
    "korean": ("KR", "194018e6b2b293a7964f037b25c0249ce1418bc9ab3c971060a03aa57861e252"),
}


def source(region, name, digest):
    cache = ROOT / ".tmp" / (region + Path(name).suffix)
    if not cache.exists():
        cache.parent.mkdir(exist_ok=True)
        url = f"https://raw.githubusercontent.com/google/fonts/{REVISION}/ofl/notosans{region.lower()}/{name}"
        with urllib.request.urlopen(url, timeout=60) as response:
            data = response.read()
        if sha256(data).hexdigest() != digest:
            raise ValueError(url)
        cache.write_bytes(data)
    if sha256(cache.read_bytes()).hexdigest() != digest:
        raise ValueError(cache)
    return cache


def build(language, region, digest):
    license_path = source(region, "OFL.txt", "1c05c68c34f9708415aada51f17e1b0092d2cea709bf4a94cd38114f9e73d7d9")
    lines = license_path.read_text(encoding="utf8").strip().splitlines()
    for notice in (ROOT / "LICENSES/JKX-Classic-OFL.txt", CONTENT / "fonts/OFL.txt"):
        notice.write_text("\n".join(line.rstrip() for line in lines) + "\n", encoding="utf8", newline="\n")
    path = source(region, f"NotoSans{region}%5Bwght%5D.ttf", digest)
    font = TTFont(path, recalcTimestamp=False)
    needed = set(range(32, 127))
    # The language picker lists every language in its own script. Its foreign
    # names may use other bundled faces. Local prose must fit this face alone.
    names = {f'"#str_{key}"' for key in range(989910, 989925)}
    for table in (CONTENT / "strings").glob(f"{language}_*.lang"):
        for line in table.read_text(encoding="utf8").splitlines():
            # Ideographic spaces carry a full-width advance in Japanese text.
            chars = {ord(c) for c in line if c.isprintable() or c == "\u3000"}
            fields = line.split(maxsplit=1)
            if fields and fields[0] in names:
                chars.intersection_update(font.getBestCmap())
            needed.update(chars)
    if missing := needed.difference(font.getBestCmap()):
        raise ValueError((language, sorted(missing)))
    options = subset.Options()
    options.name_IDs += [13, 14]
    options.layout_features = []
    cutter = subset.Subsetter(options)
    cutter.populate(unicodes=needed | set(range(160, 592)) | set(range(0x400, 0x500)) | set(range(0x2000, 0x2070)))
    cutter.subset(font)
    instantiateVariableFont(font, {"wght": 500}, inplace=True)
    family = f"JKX Classic {region}"
    for record in font["name"].names:
        if record.nameID in (1, 3, 4, 6, 16):
            record.string = (family.replace(" ", "") if record.nameID == 6 else family).encode(record.getEncoding())
    target = CONTENT / "fonts" / language / "lowpixel.ttf"
    target.parent.mkdir(parents=True, exist_ok=True)
    font.save(target)
    print(language, len(needed), "required characters,", target.stat().st_size, "bytes")


if __name__ == "__main__":
    for language, args in FACES.items():
        build(language, *args)
    # Check the language picker and all Classic supplements against the
    # combined glyph coverage used by the retained renderer.
    faces = [CONTENT / "fonts" / language / "lowpixel.ttf" for language in FACES]
    faces.append(ROOT / "content/baseoq4/pak0/fonts/lowpixel.ttf")
    available = set()
    for path in faces:
        with TTFont(path) as face:
            available.update(face.getBestCmap())
    for table in (CONTENT / "strings").glob("*_jkx*.lang"):
        missing = {ord(c) for c in table.read_text(encoding="utf8") if c.isprintable()} - available
        if missing:
            raise ValueError((table, sorted(missing)))
