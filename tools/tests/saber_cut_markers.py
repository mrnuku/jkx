"""Check the native Outcast saber cut markers on the staged humanoid rigs."""

import argparse
import math
from pathlib import Path
import re
import sys


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", required=True, type=Path)
    parser.add_argument("--retail", required=True, type=Path, help="Outcast GameData/base")
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[2]
    sys.path.insert(0, str(root / "tools/build"))
    from convert_kejim_campaign import native_run

    runtime = root / ".install"
    profile = root / ".tmp/jkx/converter-scratch"
    label = "saber-cut-markers"
    actors = {"kyle_gameplay": "kyle", "luke": "luke", "tavion": "tavion", "desann": "desann",
              "reborn": "reborn", "stormtrooper": "stormtrooper", "jan": "jan"}
    tags = ("*hips_cap_r_leg", "*hips_cap_l_leg", "*hips_cap_torso", "*torso_cap_head",
            "*torso_cap_r_arm", "*torso_cap_l_arm", "*r_arm_cap_r_hand", "*l_arm_cap_l_hand")
    commands = []
    for stem, actor in actors.items():
        commands.extend(("+jkxQ3Convert", "skeletal-markers", str(args.retail.resolve(strict=True)),
                         f"models/players/{actor}/model.glm", "models/players/_humanoid/_humanoid.gla", stem))
    for path in (profile / f"{label}-process.log", profile / f"jkx/logs/{label}.log"):
        path.unlink(missing_ok=True)
    log = native_run(runtime / "openQ4-client_x64.exe", runtime, args.q4.resolve(strict=True), profile,
                     root / ".tmp/jkx/runtime-cache", label, commands, 120)
    for stem in actors:
        assert f"exported skeletal markers for {stem}" in log, stem
        markers = (profile / f"jkx/def/jk2_sight_{stem}.def").read_text(encoding="ascii")
        fields = dict(re.findall(r'^"([^"]+)" "([^"]+)"$', markers, re.M))
        mesh = (runtime / f"jkx/models/jk2/{stem}.md5mesh").read_text(encoding="ascii")
        joints = set(re.findall(r'^\s*"([^"]+)"\s+-?\d+\s+\(', mesh, re.M))
        for tag in tags:
            normal = tuple(map(float, fields[tag + "_normal"].split()))
            origin = tuple(map(float, fields[tag + "_origin"].split()))
            assert fields[tag + "_joint"] in joints, (stem, tag)
            assert len(origin) == 3 and all(map(math.isfinite, origin)), (stem, tag, origin)
            assert len(normal) == 3 and abs(math.hypot(*normal) - 1) < 1e-5, (stem, tag, normal)
        print(f"{stem}: {len(tags)} cut origins and unit normals bound to native joints")


if __name__ == "__main__":
    main()
