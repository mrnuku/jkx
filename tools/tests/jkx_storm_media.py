"""Check native storm and sprite conversion against installed retail effects."""
import argparse
from math import isclose
import re
from pathlib import Path
from struct import pack
import sys
import tempfile
import time

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run


def storm_scene(outcast=False):
    """Minimal RBSP with a caulk floor, three retail runners and optional Academy rain."""
    lumps = [b""] * 18
    lumps[0] = (b'{ "classname" "worldspawn" "message" "Test" }\n'
                b'{ "classname" "info_player_start" "origin" "0 0 56" }\n'
                b'{ "classname" "fx_runner" "fxFile" "env/small_fire" "origin" "52 0 64" }\n'
                b'{ "classname" "fx_runner" "fxFile" "chunks/dustFall" "origin" "0 0 96" }\n'
                b'{ "classname" "fx_runner" "fxFile" "env/electricity" "origin" "32 0 64" }\n'
                b'{ "classname" "fx_rain" "spawnflags" "64" "origin" "24 24 48" }\n\0')
    if outcast:
        lumps[0] = (lumps[0].split(b'{ "classname" "fx_rain"')[0]
                    .replace(b'env/small_fire', b'black_smoke')
                    .replace(b'chunks/dustFall', b'bespin/dust') + b"\0")
    lumps[1] = pack("<64sii", b"textures/common/caulk", 128, 1)
    planes = [(1, 0, 0, 256), (-1, 0, 0, 256), (0, 1, 0, 256),
              (0, -1, 0, 256), (0, 0, 1, 0), (0, 0, -1, 16)]
    lumps[2] = b"".join(pack("<4f", *plane) for plane in planes)
    lumps[7] = pack("<6f4i", -256, -256, -16, 256, 256, 256, 0, 0, 0, 1)
    lumps[8] = pack("<3i", 0, 6, 0)
    lumps[9] = b"".join(pack("<3i", i, 0, -1) for i in range(6))
    header = b"RBSP" + pack("<i", 1)
    body = b""
    for lump in lumps:
        header += pack("<ii", 8 + 8 * len(lumps) + len(body), len(lump))
        body += lump + b"\0" * (-len(lump) % 4)
    return header + body


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", required=True, type=Path)
    parser.add_argument("--academy-base", required=True, type=Path)
    parser.add_argument("--outcast-base", type=Path)
    args = parser.parse_args()
    stem = f"storm_{time.time_ns()}"
    with tempfile.TemporaryDirectory(dir=ROOT / ".tmp") as directory:
        bsp = Path(directory) / "storm.bsp"
        def convert(title, base):
            bsp.write_bytes(storm_scene(outcast=title == "jk2"))
            command = ["+set", "r_screen", "1", "+set", "win_xpos", "7680", "+set", "win_ypos", "80",
                       "+set", "com_showFPS", "1", "+set", "r_showLightCount", "1",
                       "+jkxQ3Convert", "--title", title, "--namespace", title, "scene", str(bsp),
                       "0", stem, str(base.resolve(strict=True)), "trim-lights", "8", "64",
                       "surface-lights", "group-points"]
            if title == "jk2":
                command.append("jk2-runners")
            command.append("brush-world")
            native_run(RUNTIME / "jkx.exe", RUNTIME, args.q4.resolve(strict=True), PROFILE,
                       ROOT / ".tmp/jkx/runtime-cache", stem + "_" + title, command, 180,
                       visible=True, render_api="vulkan")

            graphs = (PROFILE / f"jkx/effects/{title}").glob(f"{stem}_runner_*.fx")
            bolt, = [fx for fx in map(Path.read_text, graphs) if "electricity {" in fx]
            assert "ravenStep 16 " in bolt and "jitterSize 3,7,7" in bolt, bolt

        convert("jk3", args.academy_base)
        if args.outcast_base:
            convert("jk2", args.outcast_base)
            graphs = [p.read_text() for p in (PROFILE / "jkx/effects/jk2").glob(f"{stem}_runner_*.fx")]
            # BSE emitter counts are particles per second over the 120 ms window.
            smoke, = [g for g in graphs if "fade { box 0.6,0.6 }" in g and "blend add" not in g]
            dust, = [g for g in graphs if "ravenSizeCurve 0 0 0" in g]
            emitter = re.search(r"count ([\d.]+),([\d.]+) duration 0\.12,0\.12", smoke)
            wave = re.search(r"ravenAlphaCurve 8 3\.5 ([\d.]+)", dust)
            if not emitter or not all(isclose(float(rate) * .12, count, rel_tol=1e-5)
                                      for rate, count in zip(emitter.groups(), (4, 5), strict=True)):
                raise AssertionError(smoke)
            if not wave or not isclose(float(wave[1]), 3.8, rel_tol=1e-6):
                raise AssertionError(dust)
    path = PROFILE / "jkx/effects/jk3" / f"{stem}_weather_impact.fx"
    stages = path.read_text().split('spawner "')[1:]
    expected = [("burst", "6,6"), ("steam", "5,5"), ("sparks0", "16,20"), ("sparks1", "6,6")]
    curves = ["ravenSizeCurve 5 10 20", "ravenAlphaCurve 3 50 60",
              "ravenAlphaCurve 2 50 60", "ravenAlphaCurve 18 50 60"]
    for stage, (name, count), curve in zip(stages, expected, curves, strict=True):
        if curve not in stage.splitlines():
            raise AssertionError((curve, stage))
        if not stage.startswith(f'{name}" {{ count {count}\n'):
            raise AssertionError(stage)
        impacts = int(name.startswith("sparks"))
        if stage.count("impact {") != impacts or stage.count("impact { bounce 0.2 }") != impacts:
            raise AssertionError(stage)
    # Check the imported declarations rather than depending on catalog indices.
    rates = set()
    signatures = set()
    for graph in path.parent.glob(f"{stem}_runner_*.fx"):
        text = graph.read_text()
        if "electricity {" in text:
            continue
        lines = text.splitlines()
        for sprite in text.split("sprite {")[1:]:
            header = sprite.split("start {", 1)[0].splitlines()
            signatures.add(tuple(line for line in header if line.startswith(("ravenAlphaCurve ", "ravenSizeCurve "))))
        for i, line in enumerate(lines):
            if line.startswith("ravenRotationDelta "):
                rates.add((line, lines[i+1]))
    for speed in (3, 4):
        if (f"ravenRotationDelta -{speed} {speed} 0", "ravenRotationNear 16") not in rates:
            raise AssertionError((path, rates))
    expected_curves = {
        ("ravenAlphaCurve 3 70 80", "ravenSizeCurve 5 30 50"),
        ("ravenAlphaCurve 3 50 70", "ravenSizeCurve 5 50 60"),
        ("ravenAlphaCurve 3 80 80", "ravenSizeCurve 5 50 50"),
        ("ravenAlphaCurve 3 80 80", "ravenSizeCurve 0 0 0"),
        ("ravenAlphaCurve 8 2 5", "ravenSizeCurve 0 0 0"),
    }
    if signatures != expected_curves:
        raise AssertionError((path, signatures))
    print("Verified dust and fire rotation and curves", rates, signatures)
    print(f"Verified burst, steam and both bouncing spark stages in {path}")


if __name__ == "__main__":
    main()
