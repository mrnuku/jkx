"""Verify the Academy RBSP UV seam, compiled materials and cinematic equipment."""
import re
from pathlib import Path


def check():
    game = Path(__file__).resolve().parents[2] / ".install/jkx"
    source = (game / "maps/jk3/yavin1.map").read_text()
    proc = (game / "maps/jk3/yavin1.proc").read_text()
    # RBSP face 238 duplicates the vertex (2624, 544, 64) across two UV islands.
    for index, expected in ((5055, (1.75, 1.0)), (5070, (1.25, 0.5))):
        brush = source.split(f"// source brush {index}\n", 1)[1].split("\n}", 1)[0]
        side = next(line for line in brush.splitlines() if line.startswith("( 1 0 0 -2624 )"))
        assert '"textures/jk3/yavin1_m28/material"' in side, index
        basis = [tuple(map(float, row.split())) for row in re.findall(r"\( ([\d.e+ -]+) \)", side)[1:]]
        y, z = 544, 64
        assert tuple(a*y - b*z + c for a, b, c in basis) == expected, (index, basis)
    for shader in (28, 21, 60, 37):
        assert f'"textures/jk3/yavin1_m{shader}/material"' in proc, shader
    assert re.search(r'"q3_source_entity" "13"\s+"source_class" "weapon_saber"[^}]*"model" "cin_hilt_model"', source)
    assert re.search(r'"source_class" "weapon_saber"[^}]*"origin" "3860 -11 -48"', source)
    # Flag 128 opts the pilot out of NPC_Begin's floor check. The seated pair
    # starts with their feet eight units below the raised cabin platform.
    for index, checked in ((67, False), (107, True), (108, True)):
        actor = source.split(f'"q3_source_entity" "{index}"', 1)[1].split("}", 1)[0]
        assert ('"check_spawn_floor" "1"' in actor) == checked, index
    for index, shader in ((80, 105), (81, 106)):
        door = source.split(f'"name" "q3_door_{index}"', 1)[1].split("\n}\n{\n\"", 1)[0]
        assert door.count("brushDef3") == 9, index
        for key, value in (("cinematic", 1), ("speed", 400), ("movedir", 360), ("wait", 2), ("lip", 8)):
            assert f'"{key}" "{value}"' in door, (index, key)
        assert '"snd_open" "sound/jk3/yavin1_cue_' in door
        assert f'"textures/jk3/yavin1_m{shader}/material"' in door
        assert f'"q3_door_{index}"' in proc
    cast = (game / "def/jk3_intro.def").read_text()
    assert '"def_attach_scepter" "cin_tavion_scepter"' in cast
    for prop in ("cin_scepter", "cin_hilt_single_1", "cin_datapad"):
        assert (game / f"models/jk3/{prop}.md5mesh").is_file()
        assert (game / f"materials/jk3/{prop}_skin_0.mtr").is_file()
    print("Yavin brush UV islands, compiled material families and cast prop dependencies passed")


if __name__ == "__main__":
    check()
