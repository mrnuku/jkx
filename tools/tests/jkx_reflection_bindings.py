# Copyright (C) 2026 JKX
"""Verify installed cube maps and compare them to independent per-material exports."""

from contextlib import ExitStack
import hashlib
import re
from zipfile import ZipFile


FACES = ("px", "nx", "py", "ny", "pz", "nz")
FACE = re.compile(r"(textures/(jk[23])/.+/reflection)_[pn][xyz]\.tga")
# Keep the extension in the style component. A literal .tga inside an image
# name is stripped by the renderer before it resolves the face suffixes.
ROOT = re.compile(r"textures/(jk[23])/reflections/(?:[^./\\\s]+/)+(?:jpe?g|png|tga)_[a-z0-9_]+/reflection")
CUBE = re.compile(rb'^\s*cubeMap\s+"([^"]+)"\s*$', re.M | re.I)


def _cube(material, data):
    # cameraCubeMap uses a separate sky face convention.
    matches = CUBE.findall(data)
    if len(matches) != 1 or len(re.findall(rb"\bcubeMap\b", data, re.I)) != 1:
        raise ValueError(f"Expected one reflection in {material}")
    path = matches[0].decode("ascii")
    match = ROOT.fullmatch(path)
    if not match or not material.startswith(f"materials/{match[1]}/"):
        raise ValueError(f"Unexpected reflection root in {material}: {path}")
    return path


def _title_pack(pack, title):
    return pack.startswith(f"assets_{title}") or pack == f"maps_{title}.pk4"


def check_reflections(files, owners, titles):
    """Require one complete, title-owned cube for every installed reflection binding."""
    roots = {}
    actual = set()
    for pack, file in files.items():
        if not pack.endswith(".pk4"):
            continue
        with ZipFile(file) as archive:
            for entry in archive.infolist():
                key = entry.filename
                if key.endswith(".mtr"):
                    data = archive.read(entry)
                    if re.search(rb"\bcubeMap\b", data, re.I):
                        path = _cube(key, data)
                        if not _title_pack(pack, path.split("/")[1]):
                            raise ValueError(f"Wrong material owner {pack}/{key}")
                        roots.setdefault(path, set()).add(pack)
                elif FACE.fullmatch(key) or key.startswith(("textures/jk2/reflections/", "textures/jk3/reflections/")):
                    actual.add(key)
                    # ExportReflectionCube emits six 256-square, top-down RGBA faces.
                    if (entry.file_size != 18 + 256 * 256 * 4
                            or archive.read(entry)[:18] != bytes.fromhex("000002000000000000000000000100012028")):
                        raise ValueError(f"Invalid cube face {pack}/{key}")
    if {path.split("/")[1] for path in roots} != set(titles):
        raise ValueError(f"Missing or unexpected installed reflection titles for {titles}")
    required = set()
    for path, consumers in roots.items():
        faces = {f"{path}_{face}.tga" for face in FACES}
        packs = {owners.get(key, "") for key in faces}
        if len(packs) != 1 or not _title_pack(next(iter(packs)), path.split("/")[1]):
            raise ValueError(f"Missing, split or cross-title reflection faces for {path}")
        # A cube used only by scene materials belongs to the title map pack,
        # including a cube shared between Yavin1b and Yavin1.
        maps = {f"maps_{path.split('/')[1]}.pk4"}
        if (consumers == maps) != (packs == maps):
            raise ValueError(f"Incorrect scene reflection ownership for {path}")
        required.update(faces)
    if required != actual:
        raise ValueError(f"Unexpected or missing reflection faces: {sorted(required ^ actual)[:8]}")


def compare_reflections(root, expected, owners, changes, relocated):
    """Reverse only the cube name, retaining the stage syntax and every original face digest."""
    from jkx_setup_recipes import binding_record

    loose = {match[1] for name in expected if (match := FACE.fullmatch(name))}
    if not loose:
        return
    with ExitStack() as stack:
        archives = {}
        installed = {}
        for file in root.glob("*.pk4"):
            archive = archives[file.name] = stack.enter_context(ZipFile(file))
            for key in archive.namelist():
                if FACE.fullmatch(key):
                    if key in installed:
                        raise ValueError(f"Duplicate reflection face {key}")
                    installed[key] = file.name
        digests = {}
        for original in sorted(loose):
            material = "materials/" + original.removeprefix("textures/").removesuffix("/reflection") + ".mtr"
            if material not in changes or material not in owners:
                raise ValueError(f"Missing relocated cube binding for {original}")
            data = archives[owners[material]].read(material)
            path = _cube(material, data)
            for face in FACES:
                old = f"{original}_{face}.tga"
                new = f"{path}_{face}.tga"
                if old in installed or old not in expected or new not in installed:
                    raise ValueError(f"Unexpected reflection ownership {old} -> {new}")
                if new not in digests:
                    with archives[installed[new]].open(new) as stream:
                        digests[new] = hashlib.file_digest(stream, "sha256").hexdigest()
                if digests[new] != expected[old]:
                    raise ValueError(f"Changed reflection pixels {old} -> {new}")
                relocated.add(old)
            restored = CUBE.sub(lambda match: match[0].replace(match[1], original.encode("ascii")), data)
            # The ordinary image comparison still validates the remaining
            # retail stage changes against the loose binding sidecar.
            changes[material] = binding_record(material, restored)
