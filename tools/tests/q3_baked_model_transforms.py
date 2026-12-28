# Copyright (C) 2026 JKX
"""Exercise native brush-world model recovery against a Raven-compiled transform room.

First compile data/baked_model_transforms.map with sof2map -bsp. 'scaled' creates
an additional controlled input because this compiler ignores the fixture's scale
keys. Run jkxQ3Convert scene on each BSP, then 'verify' the resulting Q4 map/LWOs.
"""
import argparse
from pathlib import Path
import re
import struct
import sys

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "analysis"))
from q3_baked_models import world_meshes
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from q3_brush_siblings import Residual, _chunks


def make_scaled(source, destination):
    data = bytearray(source.read_bytes())
    lumps = list(struct.iter_unpack("<2I", data[8:152]))
    meshes = world_meshes(source)
    origin = np.array([-320, 0, 32])
    identity = min(meshes.values(), key=lambda s: np.linalg.norm(s.xyz.mean(axis=0) - origin))
    local = identity.xyz[identity.indices.ravel()] - origin
    cases = [([160, 0, 32], [1.0001, 1, 1]), ([320, 0, 32], [2] * 3), ([48, 150, 96], [2, 4, 5]),
             ([280, 150, 128], [2.0001, 4, 5])]
    for pos, scale in cases:
        sid, mesh = min(meshes.items(), key=lambda item: np.linalg.norm(item[1].xyz.mean(axis=0) - pos))
        corners = mesh.indices.ravel()
        axis = np.linalg.lstsq(local, mesh.xyz[corners] - pos, rcond=None)[0]
        if not np.allclose(local @ axis + pos, mesh.xyz[corners], atol=.001):
            raise ValueError("Unexpected compiler ordering or transform")
        positions = (local * scale) @ axis + pos
        start = struct.unpack_from("<i", data, lumps[13][0] + sid * 148 + 12)[0]
        for index, value in zip(corners, positions):
            struct.pack_into("<3f", data, lumps[10][0] + (start + int(index)) * 80, *value)
    destination.write_bytes(data)


def verify(bsp, game, scene, expected_assets=None):
    meshes = world_meshes(bsp)
    expected = [s.xyz[s.indices.ravel()] for s in meshes.values()]
    map_text = (game / "maps" / "jk2" / (scene + ".map")).read_text()
    worst = 0
    assets = set()
    count = 0
    for block in re.findall(r'\{[^{}]*\}', map_text):
        fields = dict(re.findall(r'"([^"]+)"\s+"([^"]*)"', block))
        if not fields.get("name", "").startswith("baked_md3_"):
            continue
        assets.add(fields["model"])
        model = Residual(list(_chunks((game / fields["model"]).read_bytes())))
        points = np.array(model.vertices)[:, :3]
        origin = np.fromstring(fields["origin"], sep=" ")
        axis = np.fromstring(fields["rotation"], sep=" ").reshape(3, 3)
        if not np.allclose(axis @ axis.T, np.eye(3), atol=1e-5) or np.linalg.det(axis) < .99999:
            raise ValueError("Invalid runtime rotation")
        placed = points @ axis + origin
        best = min(range(len(expected)), key=lambda i: np.linalg.norm(placed.mean(axis=0) - expected[i].mean(axis=0)))
        source = expected.pop(best)
        triangles = placed[np.array(model.faces)]
        source = source.reshape(-1, 3, 3)
        if triangles.shape != source.shape:
            raise ValueError("Triangle count changed during export")
        # LWO and BSP use opposite winding. Compare all three corners of every
        # corresponding triangle and allow either cyclic start/winding.
        distances = np.linalg.norm(triangles[:, :, None] - source[:, None, :], axis=3)
        error = max(distances.min(axis=1).max(), distances.min(axis=2).max())
        worst = max(worst, error)
        count += 1
    if expected or count != 8 or worst > 1/32:
        raise ValueError(f"{count} placements, {len(expected)} unmatched, max error {worst}")
    if expected_assets is not None and len(assets) != expected_assets:
        raise ValueError(f"Expected {expected_assets} model files, found {len(assets)}")
    print(f"{scene}: {count} placements, {len(assets)} model files, worst vertex error {worst:.7f} units")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    modes = parser.add_subparsers(dest="mode", required=True)
    scaled = modes.add_parser("scaled")
    scaled.add_argument("input", type=Path)
    scaled.add_argument("output", type=Path)
    check = modes.add_parser("verify")
    check.add_argument("input", type=Path)
    check.add_argument("game", type=Path)
    check.add_argument("scene")
    check.add_argument("--expected-assets", type=int)
    args = parser.parse_args()
    if args.mode == "scaled":
        make_scaled(args.input, args.output)
    else:
        verify(args.input, args.game, args.scene, args.expected_assets)
