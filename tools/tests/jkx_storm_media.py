"""Check native storm import against the installed Academy retail effects."""
import argparse
from pathlib import Path
from struct import pack
import sys
import tempfile
import time

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run


def storm_scene():
    """Minimal RBSP fixture with one caulk floor and a lightning-enabled rain volume."""
    lumps = [b""] * 18
    lumps[0] = (b'{ "classname" "worldspawn" "message" "Test" }\n'
                b'{ "classname" "info_player_start" "origin" "0 0 56" }\n'
                b'{ "classname" "fx_runner" "fxFile" "env/small_fire" "origin" "52 0 64" }\n'
                b'{ "classname" "fx_runner" "fxFile" "chunks/dustFall" "origin" "0 0 96" }\n'
                b'{ "classname" "fx_rain" "spawnflags" "64" "origin" "24 24 48" }\n\0')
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
    args = parser.parse_args()
    stem = f"storm_{time.time_ns()}"
    with tempfile.TemporaryDirectory(dir=ROOT / ".tmp") as directory:
        bsp = Path(directory) / "storm.bsp"
        bsp.write_bytes(storm_scene())
        command = ["+set", "r_screen", "1", "+set", "win_xpos", "7680", "+set", "win_ypos", "80",
                   "+set", "com_showFPS", "1", "+set", "r_showLightCount", "1",
                   "+jkxQ3Convert", "--title", "jk3", "--namespace", "jk3", "scene", str(bsp),
                   "0", stem, str(args.academy_base.resolve(strict=True)), "trim-lights", "8", "64",
                   "surface-lights", "group-points", "brush-world"]
        native_run(RUNTIME / "jkx.exe", RUNTIME, args.q4.resolve(strict=True), PROFILE,
                   ROOT / ".tmp/jkx/runtime-cache", stem, command, 180, visible=True, render_api="vulkan")
    path = PROFILE / "jkx/effects/jk3" / f"{stem}_weather_impact.fx"
    stages = path.read_text().split('spawner "')[1:]
    expected = [("burst", "6,6"), ("steam", "5,5"), ("sparks0", "16,20"), ("sparks1", "6,6")]
    for stage, (name, count) in zip(stages, expected, strict=True):
        if not stage.startswith(f'{name}" {{ count {count}\n'):
            raise AssertionError(stage)
        impacts = int(name.startswith("sparks"))
        if stage.count("impact {") != impacts or stage.count("impact { bounce 0.2 }") != impacts:
            raise AssertionError(stage)
    # Check the imported declarations rather than depending on catalog indices.
    rates = set()
    for graph in path.parent.glob(f"{stem}_runner_*.fx"):
        lines = graph.read_text().splitlines()
        for i, line in enumerate(lines):
            if line.startswith("ravenRotationDelta "):
                rates.add((line, lines[i+1]))
    for speed in (3, 4):
        if (f"ravenRotationDelta -{speed} {speed} 0", "ravenRotationNear 16") not in rates:
            raise AssertionError((path, rates))
    print("Verified dust and fire rotation", rates)
    print(f"Verified burst, steam and both bouncing spark stages in {path}")


if __name__ == "__main__":
    main()
