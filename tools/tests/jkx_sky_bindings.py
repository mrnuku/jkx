"""Verify that installed Academy scenes share exactly the loose Yavin camera cube."""

import hashlib
from zipfile import ZipFile


def compare_sky(root, expected, owners, changes, relocated):
    from jkx_setup_recipes import binding_record

    faces = ("forward", "back", "left", "right", "up", "down")
    cube = "textures/jk3/skies/yavin/sky"
    with ZipFile(root / "assets_jk33.pk4") as bank:
        digests = {}
        for face in faces:
            path = f"{cube}_{face}.tga"
            with bank.open(path) as stream:
                digests[face] = hashlib.file_digest(stream, "sha256").hexdigest()

    for scene, stem in (("yavin1", "yavin1_m24"), ("yavin1b", "yavin1b_m38")):
        old = f"textures/jk3/{stem}/sky"
        for face in faces:
            path = f"{old}_{face}.tga"
            if path in owners or expected.get(path) != digests[face]:
                raise ValueError(f"Changed or duplicated sky face {path}")
            relocated.add(path)

        # Reverse just the two references in this scene's material. The
        # editor preview names a face, while cameraCubeMap names the root.
        material = f"materials/jk3/{stem}.mtr"
        report = f"source/jk3/{stem}.sky.json"
        pack = f"maps_jk3_{scene}.pk4"
        if owners.get(material) != pack or owners.get(report) != pack:
            raise ValueError(f"Missing scene-owned sky declaration or report for {scene}")
        with ZipFile(root / pack) as archive:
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
        for face, entry in zip(faces, changes[report]["sky"]["faces"], strict=True):
            if entry["native"] != f"{cube}_{face}.tga":
                raise ValueError(f"Incorrect {face} sky reference in {report}")
            entry["native"] = f"{old}_{face}.tga"
