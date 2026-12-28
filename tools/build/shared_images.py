# Copyright (C) 2026 JKX
"""Check shared image ownership during native campaign publication."""
from hashlib import sha256
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/jkx"))
from shared_assets import manifest

SHARED = re.compile(rb'textures/jkx/[\w./-]+\.(?:jpg|tga)\b', re.I)


def canonical(source):
    return "textures/jkx/" + source.removeprefix("textures/")


def digest(path):
    return sha256(path.read_bytes()).hexdigest()


def dependencies(game, installed, keys):
    """Select new shared images only. A scene must never park another owner's image."""
    required = set()
    for key in keys:
        if not key.endswith(".mtr"):
            continue
        path = game / key
        if not path.is_file():
            path = installed / key
        for match in SHARED.findall(path.read_bytes()):
            image = match.decode()
            if ".." in image.split("/"):
                raise ValueError(image)
            source = game / image
            target = installed / image
            if target.is_file():
                if source.exists() and digest(source) != digest(target):
                    raise FileExistsError(target)
            elif source.is_file():
                required.add(image)
            else:
                raise FileNotFoundError(image)
    return sorted(required)
