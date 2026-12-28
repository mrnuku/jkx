# Copyright (C) 2026 JKX
"""Verify fitted Kejim projectors and their installed XY mask bindings."""

from collections import Counter
import hashlib
import re
from zipfile import ZipFile


POST = "maps_jk2.pk4"
SCENE = "maps/jk2/kejim_post.map"
MATERIALS = {"_fitted_surface_lights": (988, 497), "_fixtures": (20, 16)}
RAMP = re.compile(rb"^lightFalloffImage (lights/jk2/\S+)_z\.tga\n\{\nmap (lights/jk2/\S+_xy\.tga)$", re.M)


def _check_masks(archive, scene, installed, expected=None):
    bindings = set(re.findall(rb'"texture" "(lights/jk2/[^"]+)"', scene))
    ramps = set()
    moved = set()
    for suffix, (total, distinct) in MATERIALS.items():
        key = f"materials/jk2/kejim_post{suffix}.mtr"
        material = archive.read(key)
        declarations = Counter(re.findall(rb"^(lights/jk2/\S+)\n\{", material, re.M))
        heads = set()
        digests = {}
        first = {}

        def verify(match):
            light, mask = match.groups()
            name = light.decode("ascii")
            path = mask.decode("ascii")
            original = name + "_xy.tga"
            if light in heads or light not in bindings or declarations[light] != 1:
                raise ValueError(f"Incorrect Kejim projected light binding {name}")
            heads.add(light)
            ramps.update((name + "_z.tga", path))
            if not installed:
                if path != original:
                    raise ValueError(f"Loose projector {name} lost its independent mask")
                return match.group()
            if path not in digests:
                with archive.open(path) as stream:
                    digests[path] = hashlib.file_digest(stream, "sha256").hexdigest()
            digest = digests[path]
            canonical = first.setdefault(digest, original)
            if path != canonical or (expected is not None and digest != expected.get(original)):
                raise ValueError(f"Changed projector mask {original} -> {path}")
            if path != original:
                moved.add(original)
            return match.group()[:-len(mask)] + original.encode("ascii")

        # Reverse only the XY token. Per-light depth, pulse and stage syntax
        # must still reproduce the independent declaration bytes exactly.
        original_material = RAMP.sub(verify, material)
        if (len(heads) != total or (installed and len(digests) != distinct)
                or material.count(b"_xy.tga") != total or material.count(b"_z.tga") != total):
            raise ValueError(f"Incorrect projector or mask count in {key}")
        if expected is not None and hashlib.sha256(original_material).hexdigest() != expected.get(key):
            raise ValueError(f"Changed fitted light declarations in {key}")
    if ramps != {path for path in archive.namelist() if path.startswith("lights/jk2/")}:
        raise ValueError("Missing or orphaned Kejim light ramps")
    return ramps, moved


def check_masks(archive, scene, *, installed=True):
    ramps, _ = _check_masks(archive, scene, installed)
    return ramps


def compare_masks(root, expected, owners, changes, relocated):
    if SCENE not in expected:
        return
    with ZipFile(root / POST) as archive:
        ramps, moved = _check_masks(archive, archive.read(SCENE), True, expected)
    if any(owners.get(path) != POST for path in ramps) or moved.intersection(owners):
        raise ValueError("Incorrect Kejim light mask ownership")
    for suffix in MATERIALS:
        key = f"materials/jk2/kejim_post{suffix}.mtr"
        if key not in changes or owners.get(key) != POST:
            raise ValueError(f"Expected fitted mask references in {key}")
        del changes[key]
    relocated.update(moved)
