"""Refresh only editor images from a current jkxQ3Convert scene .mtr export."""

import argparse
from pathlib import Path
import re


COLLISION = re.compile(
    rb"(?m)^textures/(?:jk2|jk3)/[^/ \r\n]+/collision/(opaque|solid_translucent|filtered_\d+)"
    rb"(?:/surface_\d+)?[ \t]*\r?\n\{(\r?\n)([^{}]*)\}"
)
IMAGE = re.compile(rb"(?im)^[ \t]*qer_editorimage[ \t]+(\S+)[ \t]*\r?\n")


def refresh(reference, materials):
    # Each scene emits the complete set for every surface profile. Preserve
    # map-specific flags and names, including independently edited maps.
    images = {}
    for match in COLLISION.finditer(reference.read_bytes()):
        image = IMAGE.search(match[3])
        if not image or images.setdefault(match[1], image[1]) != image[1]:
            raise ValueError(f"Inconsistent editor images in {reference}")
    if len(images) != 18:
        raise ValueError(f"Expected a complete native collision material set in {reference}")

    def update(match):
        if IMAGE.search(match[3]):
            return match[0]
        header = match[0][:match.start(3) - match.start()]
        return header + b"qer_editorimage " + images[match[1]] + match[2] + match[3] + b"}"

    for path in materials.glob("*.mtr"):
        source = path.read_bytes()
        result = COLLISION.sub(update, source)
        if source != result:
            if IMAGE.sub(b"", result) != IMAGE.sub(b"", source):
                raise ValueError(f"Unexpected material change in {path}")
            path.write_bytes(result)
            print(path.name, result.count(b"qer_editorimage") - source.count(b"qer_editorimage"))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path)
    parser.add_argument("materials", type=Path)
    args = parser.parse_args()
    refresh(args.reference, args.materials)
