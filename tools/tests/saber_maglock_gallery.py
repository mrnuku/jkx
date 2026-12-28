# Copyright (C) 2026 JKX
"""Extract Outcast's retail saber-lock doors into one playable two-sided test hall."""

import argparse
from contextlib import ExitStack
import math
from pathlib import Path
import re
import shutil
import struct
import sys
from zipfile import ZipFile

from renderer_shared_domain_qualification import _brush, _room
from saber_maglock_doors import CASES, check_map

ROOT = Path(__file__).resolve().parents[2]
STEM = "maglock_gallery"
WALL = "textures/jk2/gallery/bespin/wall"


def vec(values):
    return " ".join(f"{value:.9g}" for value in values)


def entity(keys, brushes=()):
    pairs = [f'"{key}" "{value}"' for key, value in keys.items()]
    return "{\n" + "\n".join(pairs + ["{\n" + brush + "\n}" for brush in brushes]) + "\n}\n"


def dot(a, b):
    return sum(x * y for x, y in zip(a, b))


class Bsp:
    def __init__(self, data):
        self.data = data
        self.lumps = list(struct.iter_unpack("<II", data[8:8 + 18 * 8]))
        start, size = self.lumps[0]
        text = data[start:start + size].decode("latin1")
        self.entities = [dict(re.findall(r'"([^"]+)"\s*"([^"]*)"', block))
                         for block in re.findall(r"\{([^{}]*)\}", text)]

    def row(self, lump, fmt, index, stride=None):
        layout = struct.Struct("<" + fmt)
        return layout.unpack_from(self.data, self.lumps[lump][0] + index * (stride or layout.size))

    def model(self, number):
        return self.row(7, "6f4i", int(self.entities[number]["model"][1:]))


def texture_matrix(normal, points):
    # Invert the same two in-plane axes as idMapBrushSide::GetTextureVectors.
    yaw = math.atan2(normal[1], normal[0])
    pitch = math.atan2(normal[2], math.hypot(*normal[:2]))
    s = (-math.sin(yaw), math.cos(yaw), 0)
    t = (math.sin(pitch) * math.cos(yaw), math.sin(pitch) * math.sin(yaw), -math.cos(pitch))
    coords = [(dot(p, s), dot(p, t), u, v) for p, u, v in points]
    x, y, u, v = coords[0]
    for i, (x1, y1, u1, v1) in enumerate(coords[1:], 1):
        for x2, y2, u2, v2 in coords[i + 1:]:
            a, b, c, d = x1 - x, y1 - y, x2 - x, y2 - y
            det = a * d - b * c
            if abs(det) < 1e-5:
                continue
            rows = []
            for q, q1, q2 in ((u, u1, u2), (v, v1, v2)):
                h = ((q1 - q) * d - (q2 - q) * b) / det
                k = (a * (q2 - q) - c * (q1 - q)) / det
                rows.append("( " + vec((h, k, q - h * x - k * y)) + " )")
            return "( " + " ".join(rows) + " )"
    raise ValueError("Degenerate retail face")


def extract(files, game):
    world = _room(-232, -510, 232, 510, 264, WALL)
    actors = []
    locks = []
    textures = set()
    maps = sorted(name for name in files if re.fullmatch(r"maps/[^/]+\.bsp", name))
    for path in maps:
        archive, member = files[path]
        with archive.open(member) as stream:
            header = stream.read(16)
            if header[:4] != b"RBSP":
                continue
            start, size = struct.unpack_from("<II", header, 8)
            stream.read(start - len(header))
            if b"misc_maglock" not in stream.read(size).lower():
                continue
        raw = archive.read(member)
        bsp = Bsp(raw)
        source = Path(path).stem
        cases = check_map(raw)
        if cases != CASES.get(source):
            raise ValueError(f"Review new retail placement: {source} {cases}")
        for number, _, leaves, target in cases:
            index = len(locks)
            side = 1 if index % 2 == 0 else -1
            bay = -330 + 220 * (index // 2)
            lock = bsp.entities[number]
            anchor = tuple(map(float, lock["origin"].split()))
            turn = (0 if side == 1 else 180) - int(lock.get("angle", 0))
            cos = round(math.cos(math.radians(turn)))
            sin = round(math.sin(math.radians(turn)))
            floor = min(bsp.model(d)[2] for d in leaves)

            def rotate(p):
                return (cos * p[0] - sin * p[1], sin * p[0] + cos * p[1], p[2])

            def point(p):
                x, y, z = rotate((p[0] - anchor[0], p[1] - anchor[1], p[2] - floor))
                return x + side * 128, y + bay, z

            lock_name = f"{source}_lock_{number}"
            actors.append(entity(dict(classname="misc_maglock", name=lock_name, origin=vec(point(anchor)),
                                      angle=0 if side == 1 else 180, model="models/jk2/gallery_lock.lwo",
                                      q3_source_entity=number, source_target=target)))
            corners = []
            for leaf in leaves:
                src = bsp.entities[leaf]
                bounds = bsp.model(leaf)
                corners.extend(point((x, y, z)) for x in bounds[0:4:3] for y in bounds[1:5:3] for z in bounds[2:6:3])
                center = point(tuple((bounds[k] + bounds[k + 3]) / 2 for k in range(3)))
                name = f"{source}_door_{leaf}"
                angle = float(src.get("angle", 0))
                keys = dict(classname="func_door", name=name, model=name, origin=vec(center),
                            movedir=angle if angle < 0 else (angle + turn) % 360,
                            speed=src.get("speed", 400), lip=src.get("lip", 8), q3_source_entity=leaf)
                if "team" in src:
                    keys["team"] = src["team"]
                brushes = []
                for j in range(bounds[-2], sum(bounds[-2:])):
                    first, count, _ = bsp.row(8, "3i", j)
                    lines = []
                    for k in range(first, first + count):
                        plane, shader, face = bsp.row(9, "3i", k)
                        nx, ny, nz, dist = bsp.row(2, "4f", plane)
                        n = rotate((nx, ny, nz))
                        offset = dist + dot(n, point((0, 0, 0))) - dot(n, center)
                        material = "textures/common/caulk"
                        matrix = "( ( 1 0 0 ) ( 0 1 0 ) )"
                        if face >= 0:
                            shader, _, kind, first_v, num_v = bsp.row(13, "5i", face, 148)
                            if kind != 1:
                                raise ValueError((source, face, kind))
                            texture = bsp.row(1, "64s", shader, 72)[0].split(b"\0")[0].decode().lower()
                            textures.add(texture)
                            material = "textures/jk2/gallery/" + texture.removeprefix("textures/")
                            vertices = [bsp.row(10, "5f", v, 80) for v in range(first_v, first_v + num_v)]
                            matrix = texture_matrix(n, [(point(v), v[3], v[4]) for v in vertices])
                        lines.append(f'( {vec((*n, -offset))} ) {matrix} "{material}"')
                    brushes.append("brushDef3\n{\n" + "\n".join(lines) + "\n}")
                actors.append(entity(keys, brushes))
            # The maglock links against the door, which may be recessed from its spawn origin.
            approach_x = side * (min(side * p[0] for p in corners) - 28)
            locks.append((lock_name, point(anchor)[2], approach_x))
            # Frame each aperture; leave a walkable pocket behind the leaves.
            lo, hi = min(p[1] for p in corners), max(p[1] for p in corners)
            top = max(p[2] for p in corners)
            x1, x2 = sorted((side * 144, side * 160))
            for y0, y1, z0 in ((bay - 110, lo, 0), (hi, bay + 110, 0), (lo, hi, top)):
                world.append(_brush(x1, y0, z0, x2, y1, 264, default=WALL))
            actors.append(entity(dict(classname="light", name=f"light_{index}", origin=vec((side * 34, bay, 112)),
                                      light_radius="236 216 218", _color="0.50 0.48 0.45")))
            actors.append(entity(dict(classname="light", name=f"door_face_{index}",
                                      origin=vec((side * 84, bay - 40, 88)),
                                      light_radius="155 140 148", _color="0.44 0.40 0.35")))
            actors.append(entity(dict(classname="light", name=f"pocket_light_{index}",
                                      origin=vec((side * 209, bay, 115)),
                                      light_radius="98 145 185", _color="0.64 0.64 0.60")))
    for row in range(4):
        bay = -330 + 220 * row
        world.append(_brush(-42, bay - 8, 260, 42, bay + 8, 264,
                            {"-z": "textures/jk2/gallery/ceiling_panel"}, WALL))
        actors.append(entity(dict(classname="light", name=f"aisle_overhead_{row}",
                                  origin=vec((0, bay, 246)),
                                  light_radius="312 224 360", _color="0.46 0.48 0.52")))
    for end in (-1, 1):
        actors.append(entity(dict(classname="light", name=f"aisle_end_{end + 1}",
                                  origin=vec((0, end * 432, 148)),
                                  light_radius="260 330 248", _color="0.48 0.50 0.54")))
    if len(locks) != sum(map(len, CASES.values())):
        raise ValueError(f"Missing doors: {locks}")
    materials = ["textures/jk2/gallery/ceiling_panel\n{\n { map _white\n rgb 0.85 }\n}\n"]
    for tex in sorted(textures):
        source_image = "textures/common/glass2" if tex == "textures/common/glass_reflective" else tex
        image = next((source_image + ext for ext in (".tga", ".jpg", ".png") if source_image + ext in files), None)
        if not image:
            raise ValueError(f"Missing diffuse image for {tex}")
        archive, member = files[image]
        dest = "textures/jk2/gallery/" + image.removeprefix("textures/")
        (game / dest).parent.mkdir(parents=True, exist_ok=True)
        (game / dest).write_bytes(archive.read(member))
        name = "textures/jk2/gallery/" + tex.removeprefix("textures/")
        if tex == "textures/common/glass_reflective":
            materials.append(f"{name}\n{{\n translucent\n {{ blend gl_zero, gl_one_minus_src_color\n map {dest} }}\n {{ blend add\n map {dest}\n texgen reflect }}\n}}\n")
            continue
        materials.append(f'{name}\n{{\n diffusemap {dest}\n}}\n')
    (game / "materials/jk2/maglock_gallery.mtr").write_text("\n".join(materials), encoding="ascii")
    actors.insert(0, entity(dict(classname="worldspawn", title="jk2", player="player_pit"), world))
    actors.append(entity(dict(classname="info_player_start", origin="0 -438 4", angle="90")))
    (game / "maps/jk2/maglock_gallery.map").write_text("Version 2\n" + "".join(actors), encoding="ascii")
    print(f"{len(maps)} BSP members searched; {len(locks)} lock assemblies: {', '.join(name for name, _, _ in locks)}", flush=True)
    return locks


def check_standing_cuts(trace, pitches):
    for pitch in pitches:
        trial = re.search(rf"^NEUTRAL_PITCH_ *{pitch} *\n(.*?)^END_NEUTRAL_PITCH ", trace, re.M | re.S)
        if not trial:
            raise RuntimeError(f"No completed standing attack trial at pitch {pitch}")
        block = trial[1]
        overhead = abs(pitch) > 30
        expected = (("BOTH_S3_S1_T_", "BOTH_A3_T__B_", "BOTH_R3_B__S1") if overhead else
                    ("BOTH_S3_S1__R", "BOTH_A3__R__L", "BOTH_R3__L_S1"))
        poses = re.findall(r"SABER_BIND actor=player1 move=\d+ clip=(\S+) both=(\d)", block)
        if "enemy=none" not in block or poses != [(clip, "1") for clip in expected]:
            raise RuntimeError(f"Wrong no-target standing swing at pitch {pitch}: {poses}")
        cues = re.findall(r"^SABER_SWING_SOUND actor=player1 move=\d+ style=3 cue=(\d+) duration=(\d+)$", block, re.M)
        if (len(cues) != 2 or int(cues[0][0]) not in range(1, 4) or int(cues[1][0]) not in range(7, 10)
                or any(int(duration) <= 0 for _, duration in cues)):
            raise RuntimeError(f"Wrong strong-style windup or strike sound at pitch {pitch}: {cues}")
        print(f"Standing pitch {pitch:+}: {expected[1]} with full-body start and recovery")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("base", type=Path)
    parser.add_argument("q4", type=Path)
    parser.add_argument("--visible", action="store_true", help="show the timed saber and doorway test on the desktop")
    parser.add_argument("--stationary-cut", action="store_true",
                        help="diagnose the standing swing without advancing during the strike")
    args = parser.parse_args()
    runtime = ROOT / ".install"
    game = runtime / "jkx"
    profile = ROOT / ".tmp/jkx/test-profiles/charge-light"
    scratch = profile / "jkx"
    sys.path.insert(0, str(ROOT / "tools/build"))
    from convert_kejim_campaign import native_run

    def run(label, commands):
        label = STEM + "-" + label
        (profile / (label + "-process.log")).unlink(missing_ok=True)
        return native_run(runtime / "jkx.exe", runtime, args.q4.resolve(), profile,
                          ROOT / ".tmp/jkx/runtime-cache", label, commands, 120, visible=args.visible and label.endswith("-play"))

    with ExitStack() as stack:
        files = {}
        for path in sorted(args.base.glob("*.pk3")):
            archive = stack.enter_context(ZipFile(path))
            files.update((name.lower(), (archive, name)) for name in archive.namelist())
        locks = extract(files, game)
    run("model", ["+jkxQ3Convert", "md3-model", str(args.base.resolve()),
                  "models/map_objects/imp_detention/door_lock.md3", "gallery_lock"])
    model = Path("models/jk2/gallery_lock.lwo")
    if not (scratch / model).is_file() and not (game / model).is_file():
        raise RuntimeError("Lock model conversion failed")
    for folder in ("models/jk2", "materials/jk2", "textures/jk2"):
        for asset in (scratch / folder).glob("gallery_lock*"):
            for file in (asset.rglob("*") if asset.is_dir() else [asset]):
                if file.is_file():
                    dest = game / file.relative_to(scratch)
                    dest.parent.mkdir(parents=True, exist_ok=True)
                    shutil.move(file, dest)
    rel = Path("maps/jk2") / STEM
    for ext in (".cm", ".proc"):
        (scratch / rel.with_suffix(ext)).unlink(missing_ok=True)
    log = run("compile", ["+dmap", "shadowOpt", "1", rel.as_posix()])
    if "leaked" in log.lower():
        raise RuntimeError("Gallery leaked")
    for ext in (".cm", ".proc"):
        product = game / rel.with_suffix(ext)
        if (scratch / rel.with_suffix(ext)).is_file():
            (scratch / rel.with_suffix(ext)).replace(product)
        if product.stat().st_mtime_ns < (game / rel.with_suffix(".map")).stat().st_mtime_ns:
            raise RuntimeError(f"Stale compile product: {product}")
    cfg = scratch / "configs/maglock_gallery.cfg"
    strike = "openq4_testInput 2200 attack" if args.stationary_cut else "openq4_testInput 2200 attack forward 127"
    commands = ["devmap jk2/maglock_gallery", "wait 90", *("testMission " + lock for lock, _, _ in locks),
                "give all", "testWeaponScope weapon_saber", "saberStyle 3", "g_saberAutoAim 1", "wait 30",
                "screenshot screenshots/maglock_gallery.png", "wait 5"]
    # Outcast's neutral cut switches at abs(view pitch) > 30 when there is no enemy.
    # Stay in the aisle so a lock hit cannot interrupt the selection control.
    pitches = (-31, -29, 29, 31)
    for pitch in pitches:
        commands.extend([f"setviewpos 0 -438 72 {pitch} 90 0", "waitMsec 800",
                         f"echo NEUTRAL_PITCH_{pitch}", "openq4_testInput 160 attack",
                         "waitMsec 2800", "echo END_NEUTRAL_PITCH"])
    for index, (lock, height, approach_x) in enumerate(locks):
        side = 1 if index % 2 == 0 else -1
        bay = -330 + 220 * (index // 2)
        yaw = 0 if side == 1 else 180
        # A level standing cut crosses this bay at 40 units above the floor.
        pitch = -math.degrees(math.atan2(height - 40, 28))
        commands.extend([f"setviewpos {approach_x} {bay} 72 {pitch:.2f} {yaw} 0", "waitMsec 800",
                         strike, "waitMsec 2500", "testMission " + lock,
                         "openq4_testInput 1300 forward 127", "waitMsec 1700", "getviewpos"])
    cfg.write_text("\n".join(commands) + "\n", encoding="ascii")
    run("play", ["+set", "developer", "1", "+set", "d_ai", "2", "+set", "d_saberBattleLog", "1",
                 "+set", "r_mode", "-1", "+set", "r_windowWidth", "1920", "+set", "r_windowHeight", "1080",
                 "+set", "com_skipLoadingContinue", "1", "+exec", "configs/" + cfg.name])
    trace = (scratch / "logs/maglock_gallery-play.log").read_text(errors="replace")
    check_standing_cuts(trace, pitches)
    for lock, _, _ in locks:
        if not re.search(rf"testMission: name={lock} health=10 hidden=0 contents=[1-9]", trace):
            raise RuntimeError("Unlinked maglock: " + lock)
    positions = re.findall(r"^\(([-\d.]+) ([-\d.]+) [-\d.]+\) ", trace, re.M)
    if len(positions) != len(locks):
        raise RuntimeError(f"Expected one traversal position per lock, got {positions}")
    failures = []
    for index, ((lock, _, _), (x, y)) in enumerate(zip(locks, positions)):
        cut = bool(re.search(rf"JKX_DUELIST_HIT player1 {lock} -?\d+ .*damage=[1-9]", trace))
        removed = f"testMission: missing={lock}" in trace
        passed = float(x) * (-1 if index % 2 else 1) > 160 and abs(float(y) - (-330 + 220 * (index // 2))) < 32
        print(f"{lock}: strike={cut} removed={removed} crossed={passed} endpoint=({x}, {y})")
        if not (cut and removed and passed):
            failures.append(lock)
    if failures:
        raise RuntimeError("Door qualification failed: " + ", ".join(failures))



if __name__ == "__main__":
    main()
