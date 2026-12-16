"""Verify the Academy RBSP UV seam, compiled materials and cinematic equipment."""
import argparse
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


def check_followup():
    game = Path(__file__).resolve().parents[2] / ".install/jkx"
    scene = (game / "maps/jk3/yavin1b.map").read_text()
    proc = (game / "maps/jk3/yavin1b.proc").read_text()
    for data in (scene, proc):
        assert '"textures/jk3/yavin1b_m2/material"' not in data, "rock collision faces rendered twice"
    assert '"model" "models/jk3/map_objects/desert/rock_x1y1z2.lwo"' in scene
    assert "// source brush 3475\n" in scene
    models = re.findall(r'^"model" "(models/jk3/compiled/surface_yavin1b_\d+\.lwo)"', scene, re.M)
    assert models and len(models) == len(set(models))
    for model in models:
        assert (game / model).read_bytes()[:4] == b"FORM", model
    assert "models/jk3/compiled/surface_yavin1b_41.lwo" in models
    for model, origin in (("grass_b", "1032 -3960 128"), ("fern3_b", "1368 -3584 296")):
        assert re.search(rf'"model" "models/jk3/map_objects/yavin/{model}\.lwo"[^}}]*"origin" "{origin}"', scene)
    mist = (game / "effects/jk3/waterfall_mist.fx").read_text()
    assert 'spawner "waterfall_mist_0_0" { start 0,0.1 count 1,1' in mist
    envelope = re.search(r"fade \{ envelope (\w+)", mist)[1]
    material = (game / "materials/jk3/env.mtr").read_text()
    values = re.search(rf"table {envelope} \{{ clamp \{{ ([^}}]+)", material)[1]
    samples = [float(v) for v in values.split(",")]
    assert samples[0] == 0 and max(samples) > 1.99 and samples[-1] < 0.2
    print(f"Yavin1b rock coverage, {len(models)} recovered surfaces, river plants and mist envelope passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--followup", action="store_true")
    if parser.parse_args().followup:
        check_followup()
    else:
        check()
