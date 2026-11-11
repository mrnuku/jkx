#!/usr/bin/env python3
"""Write isolated saber fixture assets around a converted retail hilt."""
from __future__ import annotations

import argparse
import math
from pathlib import Path
import re


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mod_root", type=Path, help="isolated writable jkx directory")
    parser.add_argument("--attach", required=True, help="fixture player hand joint")
    parser.add_argument("--flash-origin", nargs=3, type=float, required=True)
    parser.add_argument("--flash-axis", nargs=9, type=float, required=True)
    args = parser.parse_args()
    if not re.fullmatch(r"[A-Za-z0-9_]+", args.attach):
        parser.error("invalid player hand joint")
    if not all(math.isfinite(value) for value in (*args.flash_origin, *args.flash_axis)):
        parser.error("non-finite tag transform")
    axes = [args.flash_axis[offset:offset + 3] for offset in (0, 3, 6)]
    for i, first in enumerate(axes):
        for j, second in enumerate(axes):
            if not math.isclose(sum(a * b for a, b in zip(first, second)), float(i == j), abs_tol=1e-4):
                parser.error("tag axes must be orthonormal")
    mod_root = args.mod_root.resolve()
    profiles = Path(__file__).resolve().parents[2] / ".tmp/jkx/test-profiles"
    if mod_root.name != "jkx" or not mod_root.is_relative_to(profiles.resolve()):
        parser.error("output must be an isolated jkx profile directory")
    model_dir = mod_root / "models/q3convert"
    hilt = model_dir / "jkx_saber_hilt.md5mesh"
    if not hilt.is_file():
        parser.error(f"convert the retail hilt into the fixture profile first: {hilt}")
    joints = ('"jkx_origin" -1', '"ModView internal default" 0')
    mesh_text = hilt.read_text(encoding="ascii")
    if "numJoints 2\n" not in mesh_text or not all(joint in mesh_text for joint in joints):
        parser.error("hilt has unexpected joint names or hierarchy")

    animation = model_dir / "jkx_saber_fixture_attack.md5anim"
    declaration = mod_root / "def/jkx_saber_fixture.def"
    if not all(output.resolve().is_relative_to(mod_root) for output in (animation, declaration)):
        parser.error("fixture outputs must stay inside the profile")
    if animation.exists() or declaration.exists():
        parser.error("fixture outputs already exist")
    count = 19
    frames = []
    for frame in range(count):
        phase = math.pi * frame / (count - 1)
        pitch = 70 * math.sin(phase) - 35 * math.sin(2 * phase)
        frames.append(f"frame {frame} {{ {-math.sin(math.radians(pitch) / 2):.9f} }}\n")
    anim_text = (
        'MD5Version 10\ncommandline "JKX authored fixture"\n'
        f"numFrames {count}\nnumJoints 2\nframeRate 30\nnumAnimatedComponents 1\n"
        f"hierarchy {{\n{joints[0]} 0 0\n{joints[1]} 16 0\n}}\n"
        "bounds {\n" + "( -64 -64 -64 ) ( 64 64 64 )\n" * count
        + "}\nbaseframe {\n" + "( 0 0 0 ) ( 0 0 0 )\n" * 2 + "}\n" + "".join(frames)
    )
    origin = " ".join(f"{value:.9g}" for value in args.flash_origin)
    axes_text = " ".join(f"{value:.9g}" for value in args.flash_axis)
    decl_text = f"""model jkx_saber_fixture_hilt {{
	mesh models/q3convert/jkx_saber_hilt.md5mesh
	anim attack models/q3convert/jkx_saber_fixture_attack.md5anim
}}

entityDef jkx_saber_fixture_damage {{
	"damage" "40"
}}

entityDef jkx_saber_fixture_view {{
	"viewoffset" "0 0 0"
}}

entityDef weapon_jkx_saber_fixture {{
	"weaponclass" "rvWeaponJKXSaber"
	"model_view" "jkx_saber_fixture_hilt"
	"model_world" "jkx_saber_fixture_hilt"
	"joint_attach" "{args.attach}"
	"def_viewStyle" "jkx_saber_fixture_view"
	"ammoRequired" "0"
	"clipSize" "0"
	"saber_flash_joint" "ModView internal default"
	"saber_flash_origin" "{origin}"
	"saber_flash_axis" "{axes_text}"
	"def_damage" "jkx_saber_fixture_damage"
}}
"""
    declaration.parent.mkdir(exist_ok=True)
    with animation.open("x", encoding="ascii") as stream:
        stream.write(anim_text)
    try:
        with declaration.open("x", encoding="ascii") as stream:
            stream.write(decl_text)
    except OSError:
        animation.unlink()
        raise


if __name__ == "__main__":
    main()
