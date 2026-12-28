# Copyright (C) 2026 JKX
"""Check the staged NetRadiant importer against the two converted Kejim turret meshes."""

import ctypes as c
import os
from pathlib import Path
import re


class MeshCounts(c.Structure):
    _fields_ = [("primitive_types", c.c_uint), ("vertices", c.c_uint), ("faces", c.c_uint)]


class SceneMeshes(c.Structure):
    _fields_ = [("flags", c.c_uint), ("root", c.c_void_p), ("count", c.c_uint),
                ("meshes", c.POINTER(c.POINTER(MeshCounts)))]


def check():
    install = Path(__file__).resolve().parents[2] / ".install"
    editor = install / "netradiant-custom"
    with os.add_dll_directory(str(editor)):
        api = c.CDLL(str(editor / "libassimp-6.dll"))
        api.aiImportFile.argtypes = [c.c_char_p, c.c_uint]
        api.aiImportFile.restype = c.POINTER(SceneMeshes)
        api.aiReleaseImport.argtypes = [c.POINTER(SceneMeshes)]
        api.aiGetErrorString.restype = c.c_char_p
        for model in ("base_ceiling_turret", "turret_chair"):
            mesh = install / f"jkx/models/jk2/{model}.md5mesh"
            expected = [int(n) for n in re.findall(rb"(?m)^numtris\s+(\d+)", mesh.read_bytes())]
            scene = api.aiImportFile(os.fsencode(mesh), 0)
            if not scene:
                raise RuntimeError(f"{mesh}: {api.aiGetErrorString()!r}")
            try:
                result = scene.contents
                counts = [result.meshes[i].contents.faces for i in range(result.count)]
                if not expected or counts != expected:
                    raise ValueError(f"{model}: expected {expected}, imported {counts}")
                print(f"{model}: {len(counts)} meshes, {sum(counts)} triangles")
            finally:
                api.aiReleaseImport(scene)


if __name__ == "__main__":
    check()
