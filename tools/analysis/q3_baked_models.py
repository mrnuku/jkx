# Copyright (C) 2026 JKX
"""Identify baked world MD3s in a Raven BSP. Read-only inspection; requires NumPy."""
import argparse
from collections import defaultdict
from contextlib import ExitStack
from dataclasses import dataclass
import json
from pathlib import Path
import struct
from zipfile import ZipFile

import numpy as np


@dataclass
class Surface:
    material: str
    xyz: np.ndarray
    uv: np.ndarray
    indices: np.ndarray


def text(data):
    return data.split(b"\0", 1)[0].decode("ascii").replace("\\", "/").lower()


def material(name):
    return name[:-4] if name.endswith((".tga", ".jpg", ".png")) else name


def array(data, offset, count, dtype, width):
    return np.frombuffer(data, dtype=dtype, count=count * width, offset=offset).reshape(count, width)


def md3(data):
    if data[:8] != b"IDP3\x0f\0\0\0" or struct.unpack_from("<i", data, 76)[0] != 1:
        return []
    count = struct.unpack_from("<i", data, 84)[0]
    offset, end = struct.unpack_from("<2i", data, 100)
    if end != len(data) or not 0 < count <= 1024:
        return []
    result = []
    for _ in range(count):
        frames, shaders, nv, nt, tri, shader, st, xyz, size = struct.unpack_from("<9i", data, offset+72)
        if not (data[offset:offset+4] == b"IDP3" and frames == shaders == 1 and
                0 < nv <= 65536 and 0 < nt <= 131072 and 108 <= size <= end-offset):
            return []
        section = memoryview(data)[offset:offset+size]
        if any(a < 108 or a+b > size for a,b in ((tri,nt*12),(shader,68),(st,nv*8),(xyz,nv*8))):
            return []
        name = material(text(bytes(section[shader:shader+64])))
        ids = array(section, tri, nt, "<i4", 3)
        if ids.min() < 0 or ids.max() >= nv:
            return []
        result.append(Surface(name, array(section, xyz, nv, "<i2", 4)[:,:3] / 64,
                              array(section, st, nv, "<f4", 2), ids))
        offset += size
    return result if offset == end else []


def world_meshes(path):
    data = path.read_bytes()
    if data[:8] != b"RBSP\x01\0\0\0":
        raise ValueError("Expected Raven RBSP v1")
    lumps = list(struct.iter_unpack("<2I", data[8:152]))
    def lump(i):
        start, size = lumps[i]
        if start+size > len(data):
            raise ValueError("Truncated BSP lump")
        return memoryview(data)[start:start+size]
    verts = np.frombuffer(lump(10), dtype="<f4").reshape(-1,20)
    indices = np.frombuffer(lump(11), dtype="<i4")
    first, count = struct.unpack_from("<2i", lump(7), 24)
    result = {}
    for sid in range(first, first+count):
        sh, _, kind, v, nv, ix, ni = struct.unpack_from("<7i", lump(13), sid*148)
        if kind != 3 or ni == 0:
            continue
        name = material(text(bytes(lump(1)[sh*72:sh*72+64])))
        ids = indices[ix:ix+ni].reshape(-1,3)
        if len(ids)*3 != ni or min(v,ix) < 0 or v+nv > len(verts) or ids.min() < 0 or ids.max() >= nv:
            raise ValueError(f"Invalid world mesh {sid}")
        result[sid] = Surface(name, verts[v:v+nv,:3], verts[v:v+nv,3:5], ids)
    return result


def signature(s):
    extent = np.ptp(s.xyz, axis=0)
    return dict(material=s.material, vertices=len(s.xyz), indices=s.indices.size,
                local_extents=extent.tolist(), local_box_volume=float(np.prod(extent)))


def fit(src, dst):
    # Index order is a fast correspondence when the compiler preserved MD3 triangles.
    # At seams compare UVs on every triangle corner independent of vertex numbering.
    if len(src.indices) != len(dst.indices):
        return None
    a, b = src.indices.ravel(), dst.indices.ravel()
    if not np.allclose(src.uv[a], dst.uv[b], atol=1e-5, rtol=0):
        return None
    p, q = src.xyz[a], dst.xyz[b].astype(float)
    transform, _, rank, _ = np.linalg.lstsq(np.column_stack((p,np.ones(len(p)))), q, rcond=None)
    if rank < 4:
        return None  # A planar panel can verify its parent but cannot establish 3D scale.
    basis = transform[:3]
    scale = np.linalg.norm(basis, axis=1)
    if np.any(scale <= 0) or np.any(scale > 1024):
        return None
    axes = basis / scale[:,None]
    if np.linalg.det(axes) <= 0 or np.max(np.abs(axes @ axes.T - np.eye(3))) > 1e-4:
        return None
    return transform


def error(src, dst, transform):
    if src.material != dst.material or len(src.indices) != len(dst.indices):
        return float("inf")
    a, b = src.indices.ravel(), dst.indices.ravel()
    if not np.allclose(src.uv[a], dst.uv[b], atol=1e-5, rtol=0):
        return float("inf")
    return float(np.max(np.linalg.norm(src.xyz[a] @ transform[:3] + transform[3] - dst.xyz[b], axis=1)))


def identify(world, references):
    # Partition a merged draw surface only into whole index runs. Every corner
    # must subsequently agree with the source model at one shared placement.
    claims = defaultdict(list)
    for path, parts in references.items():
        candidates = []
        for part in parts:
            options = []
            for sid, surface in world.items():
                n = len(part.indices)
                if part.material != surface.material or len(surface.indices) % n:
                    continue
                for start in range(0, len(surface.indices), n):
                    options.append(((sid,start,n), Surface(surface.material,surface.xyz,surface.uv,
                                                          surface.indices[start:start+n])))
            candidates.append(options)
        if not all(candidates):
            continue
        for part, options in zip(parts,candidates):
            for _, surface in options:
                transform = fit(part,surface)
                if transform is None:
                    continue
                runs, errors = [], []
                for src, blocks in zip(parts,candidates):
                    accepted = [(key,dist) for key,dst in blocks if (dist := error(src,dst,transform)) <= 1/32]
                    if len(accepted) != 1:
                        break
                    key, dist = accepted[0]
                    runs.append(key)
                    errors.append(dist)
                else:
                    if len(set(runs)) != len(parts):
                        continue
                    key = tuple(sorted(runs))
                    if any(c['model'] == path for c in claims[key]):
                        continue
                    scale = np.linalg.norm(transform[:3],axis=1)
                    claims[key].append(dict(model=path, runs=runs, origin=transform[3].tolist(), scale=scale.tolist(),
                                            axis_rows=(transform[:3]/scale[:,None]).tolist(), max_error=max(errors)))
    result, ambiguous = [], []
    for key, matches in claims.items():
        overlap = any(other != key and any(a==b and i<j+m and j<i+n for a,i,n in key for b,j,m in other)
                      for other in claims)
        (ambiguous if overlap or len(matches)>1 else result).extend(matches)
    return result, ambiguous


def map_entities(placements, references, world):
    """Serialize rigid placements, validating the exact numbers written to the map."""
    blocks = []
    for placement in placements:
        path = placement["model"]
        if not np.allclose(placement["scale"], 1, rtol=0, atol=1e-5):
            raise ValueError(f"{path} requires a scale-baked model")
        origin = np.array(placement["origin"])
        origin = np.where(abs(origin - np.rint(origin)) < 0.0001, np.rint(origin), origin)
        u, _, vt = np.linalg.svd(placement["axis_rows"])
        axis = u @ vt
        axis[abs(axis) < 1e-6] = 0
        def numbers(values):
            return " ".join(f"{value:.9g}" for value in values)
        position = numbers(origin)
        rotation = numbers(axis.ravel())
        transform = np.vstack((np.fromstring(rotation, sep=" ").reshape(3,3),
                               np.fromstring(position, sep=" ")))
        errors = []
        for src, (sid, start, count) in zip(references[path], placement["runs"], strict=True):
            surface = world[sid]
            target = Surface(surface.material, surface.xyz, surface.uv, surface.indices[start:start+count])
            errors.append(error(src, target, transform))
        if max(errors) > 1/32:
            raise ValueError(f"Serialized placement exceeds the fitting tolerance: {path}")
        stem = Path(path).stem
        sid, start, _ = placement["runs"][0]
        placement["map_max_error"] = max(errors)
        blocks.append("\n".join(["{", '"classname" "func_static"', f'"name" "baked_model_{sid}_{start}"',
                                 f'"source_model" "{path}"', f'"model" "models/jk2/{stem}.lwo"',
                                 f'"origin" "{position}"', f'"rotation" "{rotation}"',
                                 '"solid" "0"', '"noclipmodel" "1"', "}"]))
    return "\n".join(blocks) + "\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("retail", type=Path, help="directory containing the retail PK3s")
    parser.add_argument("maps", nargs="+", type=Path)
    parser.add_argument("--report", type=Path, required=True)
    parser.add_argument("--entity-dir", type=Path, help="write Q4 .map entity fragments for unit-scale JK2 placements")
    args = parser.parse_args()
    worlds = [(p,world_meshes(p)) for p in args.maps]
    wanted = {s.material for _,w in worlds for s in w.values()}
    catalog, references, omitted = {}, {}, []
    with ExitStack() as stack:
        files = {}
        for archive in sorted(args.retail.glob("*.pk3"),key=lambda p:p.name.lower()):
            z = stack.enter_context(ZipFile(archive))
            for item in z.infolist():
                path = item.filename.replace("\\","/").lower()
                if path.endswith(".md3"):
                    files[path] = z,item
        if not files:
            raise ValueError("No retail MD3 assets found")
        for path,(z,item) in sorted(files.items()):
            parts = md3(z.read(item)) if item.file_size <= 64*1024*1024 else []
            if not parts:
                omitted.append(path)
                continue
            catalog[path] = [signature(s) for s in parts]
            if all(s.material in wanted for s in parts):
                references[path] = parts
    by_material = defaultdict(list)
    for path,parts in catalog.items():
        for name in sorted({s['material'] for s in parts}):
            by_material[name].append(path)
    results = []
    stems = {}
    for path,world in worlds:
        placed, ambiguous = identify(world,references)
        if args.entity_dir:
            for entry in placed:
                source = entry["model"]
                stem = Path(source).stem.casefold()
                if stems.setdefault(stem, source) != source:
                    raise ValueError(f"Converted model stem collision: {source} and {stems[stem]}")
            blocks = map_entities(placed, references, world)
            args.entity_dir.mkdir(parents=True, exist_ok=True)
            (args.entity_dir / (path.stem + ".entities.map")).write_text(blocks, encoding="utf-8")
        total = sum(len(s.indices) for s in world.values())
        matched = sum(n for entry in placed for _,_,n in entry['runs'])
        results.append(dict(map=path.stem, placements=placed, ambiguous=ambiguous,
                            source_triangles=total, unmatched_triangles=total-matched))
        print(f"{path.stem}: {len(placed)} placements, {matched}/{total} triangles verified")
    args.report.write_text(json.dumps(dict(models=catalog, by_material=by_material, skipped=omitted,
                                           maps=results),indent=2)+"\n",encoding="utf-8")


if __name__ == "__main__":
    main()
