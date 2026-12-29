"""Generate a sealed test map or measure the two independently emitted seam edges.

Run with --write <profile>/baseoq4/maps/seams.map, run dmap seams in the
client, then pass the resulting seams.proc to this script. No retail map needed.
Pass --tip to both commands to check leaf classification at a block boundary.
"""
import argparse
import math
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

SLOPES = (0.005, 0.0099, 0.0101)
OFFSETS = (-4096, 0, 4096, 32768)


def brush(bounds, slope=0, *, top=None):
    x, y, z, end_x, end_y, end_z = bounds
    planes = [(1, 0, 0, -end_x), (-1, 0, 0, x), (0, 1, 0, -end_y),
              (0, -1, 0, y), (0, 0, 1, -end_z), (0, 0, -1, z)]
    if top is not None:
        planes[4] = top
    if slope:
        length = math.hypot(slope, 1)
        planes.append((slope/length, 0, 1/length, -(end_z+slope*(x+80))/length))
    sides = ['( %s ) ( ( 0.015625 0 0 ) ( 0 0.015625 0 ) ) "_default" 0 0 0'
             % ' '.join(map(str, plane)) for plane in planes]
    return '{\nbrushDef3\n{\n' + '\n'.join(sides) + '\n}\n}\n'


def generate():
    data = 'Version 2\n{\n"classname" "worldspawn"\n'
    for x in OFFSETS:
        for bounds in [(-192,-384,-16,192,384,0), (-192,-384,192,192,384,208),
                       (-192,-384,0,-176,384,192), (176,-384,0,192,384,192),
                       (-176,-384,0,176,-368,192), (-176,368,0,176,384,192)]:
            a,b,c,d,e,f = bounds
            data += brush((a+x,b,c,d+x,e,f))
        for i,slope in enumerate(SLOPES):
            y = (i-1)*200
            data += brush((x-80,y-60,0,x+80,y+60,32), slope)
    data += '}\n'
    for i,x in enumerate(OFFSETS):
        data += ('{\n"classname" "info_player_start"\n"name" "start%d"\n'
                 '"origin" "%d 0 4"\n}\n') % (i,x-128)
    return data


def generate_tip():
    """Two disconnected rooms force dmap to serialize the render BSP."""
    data = 'Version 2\n{\n"classname" "worldspawn"\n'
    for x in (128, 1152):
        for bounds in [(x, 128, -144, x+320, 448, -128), (x, 128, 128, x+320, 448, 144),
                       (x, 128, -128, x+16, 448, 128), (x+304, 128, -128, x+320, 448, 128),
                       (x+16, 128, -128, x+304, 144, 128), (x+16, 432, -128, x+304, 448, 128)]:
            data += brush(bounds)
    # The forced Z=0 block split clips a 0.02973-unit tip off the wedge.
    # Its 0.47568 by 48 cross section survives the tiny-winding test. If
    # face partitioning drops it, brush filtering seals the whole upper room.
    slope = 1/16
    length = math.hypot(slope, 1)
    top = (slope/length, 0, 1/length, -(160*slope + 0.02973)/length)
    data += brush((160, 208, -128, 224, 256, 0), top=top)
    data += '}\n'
    for i, x in enumerate((320, 1344)):
        data += ('{\n"classname" "info_player_start"\n"name" "start%d"\n'
                 '"origin" "%d 320 -64"\n}\n') % (i, x)
    return data


def measure_tip(path):
    text = path.read_text()
    nodes = [(tuple(map(float, plane.split())), int(front), int(back))
             for plane, front, back in re.findall(
                 r"/\* node \d+ \*/ \( ([^()]+) \) (-?\d+) (-?\d+)", text)]

    def area(x, y, z):
        index = 0
        for _ in range(len(nodes)):
            (a, b, c, d), front, back = nodes[index]
            index = front if a*x + b*y + c*z + d > 0 else back
            if index <= 0:
                return -1-index
        raise AssertionError("Missing or cyclic BSP nodes")

    room = area(320, 320, -64)
    control = area(1344, 320, -64)
    if room < 0 or control < 0 or room == control:
        raise AssertionError(("Invalid test rooms", room, control))
    # The wedge starts at X=160. Its left end above Z=0 is only 0.02973
    # units tall, too narrow for a flood portal. The plane must still
    # separate the solid tip from air under the extended slope to its left.
    for point in [(320, 320, 64), (320, 320, 1), (160.125, 232, 0.05), (152, 232, 0.25)]:
        if area(*point) != room:
            raise AssertionError(("Air around wedge became solid or disconnected", point))
    if area(160.125, 232, 0.01) != -1:
        raise AssertionError("The wedge tip disappeared")
    print("Thin wedge retained, upper room open")


def measure(path):
    vertices = []
    for row in re.findall(r'\(\s*([-+eE.\d\s]+)\)', path.read_text()):
        v = tuple(map(float,row.split()))
        if len(v)==8 and v[7]>0.99:
            vertices.append(v)
    for x in OFFSETS:
        for i,slope in enumerate(SLOPES):
            gaps, errors = [], []
            for y in ((i-1)*200-60, (i-1)*200+60):
                near = [v for v in vertices if abs(v[0]-x)<16 and abs(v[1]-y)<1 and abs(v[2]-32)<1]
                endpoints = []
                for nx in (0,slope):
                    matches = [v[:3] for v in near if abs(v[5]-nx)<0.0001]
                    if not matches:
                        raise AssertionError((x,y,nx,"missing emitted endpoint",near))
                    endpoints.append(min(matches,key=lambda p: abs(p[0]-x)))
                gaps.append(math.dist(*endpoints))
                errors.extend(math.dist(p,(x,y,32)) for p in endpoints)
            print(x,slope,"max seam gap",max(gaps),"max ideal displacement",max(errors))
            if max(gaps)>0.001:
                raise AssertionError((x,slope,gaps))


def self_test():
    """Clip both top faces with the production code, then measure the emitted floats."""
    root = Path(__file__).resolve().parents[2]
    source = (root / "src/tools/compilers/dmap/preciseWinding.h").read_text(encoding="utf-8")
    start = source.index("struct brushPoint_t {")
    clipping = source[start:source.index("static idWinding *FinishClippedFace(", start)]
    fixture = r"""
#include <cmath>
#include <cstdio>
#include <iostream>
#include <vector>
constexpr int MAX_WORLD_SIZE = 256 * 1024, PLANETYPE_TRUEAXIAL = 6;
namespace idMath { inline float Fabs(float x) { return std::fabs(x); } }
struct idPlane {
    float p[4];
    float operator[](int i) const { return p[i]; }
    float Dist() const { return -p[3]; }
    int Type() const {
        for (int i = 0; i < 3; ++i)
            if (std::fabs(p[i]) == 1.f) return p[i] > 0 ? i : i + 3;
        return PLANETYPE_TRUEAXIAL;
    }
};
template<class T> struct idList : std::vector<T> {
    void SetNum(int n, bool) { this->resize(n); }
    void Append(const T &t) { this->push_back(t); }
    void Swap(idList &other) { this->swap(other); }
    int Num() const { return int(this->size()); }
};
""" + clipping + r"""
int main() {
    idPlane planes[7];
    for (auto &plane : planes)
        for (float &component : plane.p)
            if (!(std::cin >> component)) return 1;
    for (int face : {4, 6}) {
        idList<brushPoint_t> points, scratch;
        BaseBrushFace(planes[face], points);
        for (int i = 0; i < 7; ++i)
            if (i != face) ClipBrushFace(planes[i], points, scratch);
        for (const auto &v : points)
            std::printf("( %.9f %.9f %.9f 0 0 %.9f 0 %.9f )\n",
                float(v.xyz[0]), float(v.xyz[1]), float(v.xyz[2]), planes[face][0], planes[face][2]);
    }
}
"""
    (root / ".tmp").mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=root / ".tmp") as tmp:
        cpp = Path(tmp) / "clip.cpp"
        exe = cpp.with_suffix(".exe")
        cpp.write_text(fixture, encoding="utf-8")
        subprocess.run([shutil.which("clang++") or "c++", "-std=c++17", str(cpp), "-o", str(exe)], check=True)
        proc = cpp.with_suffix(".proc")
        with proc.open("wb") as output:
            for brush_text in re.findall(r"brushDef3\n\{([^}]+)\}", generate()):
                planes = re.findall(r"^\( ([^)]+) \)", brush_text, re.M)
                if len(planes) == 7:
                    subprocess.run([str(exe)], input=" ".join(planes).encode("ascii"), stdout=output, check=True)
        measure(proc)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--write", action="store_true")
    mode.add_argument("--self-test", action="store_true")
    parser.add_argument("--tip", action="store_true", help="Check overhanging brush fragments")
    parser.add_argument("path", type=Path, nargs="?")
    args = parser.parse_args()
    if args.self_test:
        if args.path or args.tip:
            parser.error("--self-test takes no path or --tip")
        self_test()
    elif args.path is None:
        parser.error("expected a .map or .proc path")
    elif args.write:
        if args.path.suffix != ".map":
            parser.error("expected a .map output")
        args.path.write_text(generate_tip() if args.tip else generate())
    elif args.tip:
        measure_tip(args.path)
    else:
        measure(args.path)
