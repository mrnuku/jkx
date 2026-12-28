# Copyright (C) 2026 JKX
"""Verify that installed Academy scenes share exactly the loose Yavin camera cube."""

import hashlib
import json
from zipfile import ZipFile


FACES = ("forward", "back", "left", "right", "up", "down")
CUBE = "textures/jk3/skies/yavin/sky"
PACK = "maps_jk3.pk4"
STEMS = ("yavin1_m24", "yavin1b_m38")


def check_sky(files, owners):
    """Both scene reports and camera materials must resolve to the same six faces."""
    expected = [f"{CUBE}_{face}.tga" for face in FACES]
    with ZipFile(files[PACK]) as archive:
        if any(owners.get(key) != PACK or not archive.getinfo(key).file_size for key in expected):
            raise ValueError("Missing or misplaced Yavin sky face")
        for stem in STEMS:
            material = archive.read(f"materials/jk3/{stem}.mtr")
            report = json.loads(archive.read(f"source/jk3/{stem}.sky.json"))
            if (material.count(f'qer_editorimage "{expected[0]}"'.encode()) != 1
                    or material.count(f'cameraCubeMap "{CUBE}"'.encode()) != 1
                    or [entry["native"] for entry in report["faces"]] != expected
                    or any(f"textures/jk3/{stem}/sky_{face}.tga" in owners for face in FACES)):
                raise ValueError(f"Incorrect shared sky binding for {stem}")


def compare_sky(root, expected, owners, changes, relocated):
    from jkx_setup_recipes import binding_record

    cube = CUBE
    with ZipFile(root / PACK) as bank:
        digests = {}
        for face in FACES:
            path = f"{cube}_{face}.tga"
            with bank.open(path) as stream:
                digests[face] = hashlib.file_digest(stream, "sha256").hexdigest()

    for stem in STEMS:
        old = f"textures/jk3/{stem}/sky"
        for face in FACES:
            path = f"{old}_{face}.tga"
            if path in owners or expected.get(path) != digests[face]:
                raise ValueError(f"Changed or duplicated sky face {path}")
            relocated.add(path)

        # Reverse just the two references in this scene's material. The
        # editor preview names a face, while cameraCubeMap names the root.
        material = f"materials/jk3/{stem}.mtr"
        report = f"source/jk3/{stem}.sky.json"
        if owners.get(material) != PACK or owners.get(report) != PACK:
            raise ValueError(f"Missing scene-owned sky declaration or report for {stem}")
        with ZipFile(root / PACK) as archive:
            data = archive.read(material)
            for binding in (f'qer_editorimage "{cube}_forward.tga"', f'cameraCubeMap "{cube}"'):
                if data.count(binding.encode()) != 1:
                    raise ValueError(f"Incorrect sky binding in {material}")
                data = data.replace(binding.encode(), binding.replace(cube, old).encode())
            if hashlib.sha256(data).hexdigest() != expected[material]:
                raise ValueError(f"Changed sky material beyond cube references in {material}")
            changes[material] = binding_record(material, data)
        # check_binding_changes compares the remaining metadata, including
        # source hashes, edge lengths and fallback flags, to the loose output.
        for face, entry in zip(FACES, changes[report]["sky"]["faces"], strict=True):
            if entry["native"] != f"{cube}_{face}.tga":
                raise ValueError(f"Incorrect {face} sky reference in {report}")
            entry["native"] = f"{old}_{face}.tga"
