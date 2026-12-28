# Copyright (C) 2026 JKX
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
    followup = (game / "maps/jk3/yavin1b.map").read_text()
    for source_id, suffix in ((172, ""), (237, "_scepter")):
        actor = followup.split(f'"q3_source_entity" "{source_id}"', 1)[1].split("}", 1)[0]
        assert f'"def_spawn_actor" "cin_yavin1b_tavion{suffix}"' in actor, source_id
    cast_b = (game / "def/jk3_yavin1b_cast.def").read_text()
    model = cast_b.split("model cin_yavin1b_tavion_model\n", 1)[1].split("entityDef", 1)[0]
    assert 'anim BOTH_CIN_15 "models/jk3/y1b_both_cin_15.md5anim"\n{\nframe 4 event jkxScepterBeam\n' in model
    assert cast_b.count("event jkxScepterBeam") == 1
    assert '"def_attach_scepter" "cin_outro_scepter"' in cast_b
    prop = cast_b.split("entityDef cin_outro_scepter\n", 1)[1].split("}", 1)[0]
    assert '"scepter_duration" "22500"' in prop
    assert '"flash_joint" "ModView internal default"' in prop
    beam = (game / "effects/jk3/scepter/beam.fx").read_text()
    assert beam.count("locked\nline {") == 2 and beam.count("locked\nsprite {") == 3
    assert "length { box -512,0,0,-490,0,0 }" in beam and "length { box -516,0,0,-496,0,0 }" in beam
    for prop in ("cin_scepter", "cin_scepter_only", "cin_comlink", "cin_hilt_single_1", "cin_datapad"):
        assert (game / f"models/jk3/{prop}.md5mesh").is_file()
        assert (game / f"materials/jk3/{prop}_skin_0.mtr").is_file()
    print("Yavin brush UV islands, compiled material families and cast prop dependencies passed")


def check_ground_seam(proc):
    # Brush 11010 has two slopes only 0.079 degrees apart. Intersect the
    # rendered triangles with three scanlines across their shared diagonal.
    # Check continuous coverage independently of dmap's triangulation.
    spans = {y: [] for y in (-1630, -1596, -1562)}
    for surface in re.findall(r'"textures/jk3/yavin1b_m23/material"([^}]+)', proc):
        vertices = [tuple(map(float, v.split()[:3])) for v in re.findall(r'\(([^)]+)\)', surface)]
        indices = list(map(int, surface.rsplit(")", 1)[1].split()))
        for i in range(0, len(indices), 3):
            tri = [vertices[j] for j in indices[i:i+3]]
            if not all(140 < z < 220 for x, y, z in tri):
                continue
            for y, intervals in spans.items():
                hits = [a + (y-b) * (c-a) / (d-b)
                        for (a, b, _), (c, d, _) in zip(tri, tri[1:] + tri[:1])
                        if min(b, d) <= y < max(b, d)]
                if hits:
                    intervals.append((min(hits), max(hits)))
    for y, intervals in spans.items():
        seam = -896 - (y + 1664) * 104 / 136
        covered = seam - 10
        for start, end in sorted(intervals):
            if start <= covered + 1e-6:
                covered = max(covered, end)
        assert covered >= seam + 10, f"Brush 11010 ground gap at ({covered:g}, {y})"


def check_followup():
    game = Path(__file__).resolve().parents[2] / ".install/jkx"
    scene = (game / "maps/jk3/yavin1b.map").read_text()
    proc = (game / "maps/jk3/yavin1b.proc").read_text()
    check_ground_seam(proc)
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
    check_waterfall(game)
    print(f"Yavin1b rock coverage, {len(models)} recovered surfaces, river plants and mist envelope passed")


def check_waterfall(game):
    mist = (game / "effects/jk3/waterfall_mist.fx").read_text()
    assert ('spawner "waterfall_mist_0_0" { ravenBurst start 0,0 duration 0.1,0.1 '
            'ravenAcademyCount ravenWorldOffset count 1,1') in mist
    assert "ravenGravity 2,6" in mist and "acceleration { box 0,0,0,0,0,0 }" in mist
    assert "ravenRotationDelta -8 8 0" in mist and "ravenRotationNear 16" in mist
    # The native wave is evaluated per particle, with the original frequency
    # and end range. The linear envelope supplies interpolation endpoints.
    assert "ravenAlphaCurve 8 1 1" in mist and "fade { box 0.3,0.4 }" in mist
    assert "ravenPairedTint" in mist and "ravenSizeCurve 5 50 50" in mist
    splash = (game / "effects/jk3/waterfall_splash.fx").read_text()
    assert "ravenCampaignCullRange 320 ravenSphere ( 64 128 0 0 ) count 1,2" in splash
    assert splash.count("ravenQuad") == 2 and "count 0,0.54" in splash


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--followup", action="store_true")
    if parser.parse_args().followup:
        check_followup()
    else:
        check()
