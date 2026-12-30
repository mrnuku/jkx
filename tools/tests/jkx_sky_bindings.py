# Copyright (C) 2026 JKX
"""Verify shared native camera cubes against scene bindings and original PK3 images."""

from contextlib import ExitStack
import hashlib
import json
import re
from zipfile import ZipFile


FACES = ("forward", "back", "left", "right", "up", "down")
SOURCE_FACES = ("rt", "lf", "bk", "ft", "up", "dn")
CUBE = "textures/jk3/skies/yavin/sky"
PACK = "maps_jk3.pk4"
STEMS = ("yavin1_m24", "yavin1b_m38")


def check_sky(files, owners, title):
    """Map packs own declarations and reports. The title owns each native cube once."""
    maps = f"maps_{title}.pk4"
    cube_pack = f"assets_{title}3.pk4"
    originals = (f"assets_{title}0.pk4", "assets_jkx0.pk4")
    yavin = set()
    checked = {}
    with ExitStack() as stack:
        banks = {key: stack.enter_context(ZipFile(files[key])) for key in (maps, cube_pack, *originals)}
        for key in owners:
            if not key.startswith(f"source/{title}/") or not key.endswith(".sky.json"):
                continue
            stem = key.removeprefix("source/").removesuffix(".sky.json")
            declaration = f"materials/{stem}.mtr"
            if owners[key] != maps or owners.get(declaration) != maps:
                raise ValueError(f"Misplaced scene sky declaration or report for {stem}")
            material = banks[maps].read(declaration)
            report = json.loads(banks[maps].read(key))
            faces = report["faces"]
            if report["projection"] != "native-camera-cube" or len(faces) != 6:
                raise ValueError(f"Invalid camera cube metadata in {key}")
            match = re.fullmatch(r"textures/(.+)_rt\.(?:jpg|jpeg|png|tga)", faces[0]["source"])
            if not match:
                raise ValueError(f"Invalid first sky input in {key}")
            sky = match[1]
            cube = f"textures/{title}/{sky}/sky"
            if sky == "skies/yavin":
                yavin.add(stem)
            if (material.count(f'qer_editorimage "{cube}_forward.tga"'.encode()) != 1
                    or material.count(f'cameraCubeMap "{cube}"'.encode()) != 1
                    or any(f"textures/{stem}/sky_{face}.tga" in owners for face in FACES)):
                raise ValueError(f"Incorrect shared sky binding for {stem}")
            if cube in checked:
                if checked[cube] != report:
                    raise ValueError(f"Inconsistent source data for {cube}")
                continue
            checked[cube] = report
            edge = report["edge"]
            for index, (entry, face, suffix) in enumerate(zip(faces, FACES, SOURCE_FACES, strict=True)):
                path = f"{cube}_{face}.tga"
                if entry["native"] != path or owners.get(path) != cube_pack:
                    raise ValueError(f"Missing or misplaced native camera face {path}")
                with banks[cube_pack].open(path) as stream:
                    header = stream.read(18)
                if (header[2] != 2 or header[12:16] != edge.to_bytes(2, "little") * 2
                        or header[16:] != bytes((32, 40))
                        or banks[cube_pack].getinfo(path).file_size != 18 + edge * edge * 4):
                    raise ValueError(f"Invalid native camera face {path}")
                source = entry["source"]
                if entry["fallback"]:
                    # The stock Outcast stars cube reuses its previous face.
                    if not index or sky == "skies/yavin" or source != faces[index - 1]["source"]:
                        raise ValueError(f"Unexpected fallback for {path}")
                elif source.rsplit(".", 1)[0] != f"textures/{sky}_{suffix}":
                    raise ValueError(f"Incorrect source orientation for {path}")
                keys = [source.replace("textures/", f"textures/{ns}/", 1) for ns in (title, "jkx")]
                matches = [(name, bank) for name, bank in zip(keys, originals) if owners.get(name) == bank]
                if len(matches) != 1 or (sky == "skies/yavin" and matches[0][1] != originals[0]):
                    raise ValueError(f"Missing or duplicated sky input {source}")
                name, bank = matches[0]
                if hashlib.sha256(banks[bank].read(name)).hexdigest() != entry["sha256"]:
                    raise ValueError(f"Changed original image for {path}")
    required = ("yavin_final_m29", "ctf_yavin_m20") if title == "jk2" else STEMS
    if not {f"{title}/{stem}" for stem in required} <= yavin:
        raise ValueError(f"Missing shared Yavin sky consumers for {title}")


def compare_sky(root, expected, owners, changes, relocated):
    from jkx_setup_recipes import binding_record

    cube = CUBE
    with ZipFile(root / "assets_jk33.pk4") as bank:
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
