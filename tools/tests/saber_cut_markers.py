# Copyright (C) 2026 JKX
"""Check native saber cut markers and Academy hand and wrist sockets."""

import argparse
import math
from pathlib import Path
import re
import shutil
import sys


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", required=True, type=Path)
    parser.add_argument("--retail", required=True, type=Path, help="Selected game's GameData/base")
    parser.add_argument("--academy", action="store_true", help="Check both Academy wrist tags")
    parser.add_argument("--publish-wrists", action="store_true",
                        help="Stage checked Academy marker declarations for the wrist playback fixture")
    parser.add_argument("--publish-saber-sounds", action="store_true",
                        help="Stage the native sound declarations after verifying all existing samples")
    parser.add_argument("--caps-only", action="store_true", help="Verify cut effects without exporting the saber catalog")
    parser.add_argument("--publish-caps", action="store_true", help="Stage only additive cap triangles on verified rigs")
    args = parser.parse_args()
    if args.caps_only and args.publish_saber_sounds:
        parser.error("--caps-only does not generate saber sounds")
    if args.publish_saber_sounds and not args.academy:
        parser.error("--publish-saber-sounds requires --academy")
    if args.publish_wrists and not args.academy:
        parser.error("--publish-wrists requires --academy")
    root = Path(__file__).resolve().parents[2]
    sys.path.insert(0, str(root / "tools/build"))
    from convert_kejim_campaign import native_run

    runtime = root / ".install"
    profile = root / ".tmp/jkx/converter-scratch"
    label = "saber-cut-markers"
    actors = {"kyle_gameplay": "kyle", "luke": "luke", "tavion": "tavion", "desann": "desann",
              "reborn": "reborn", "stormtrooper": "stormtrooper", "jan": "jan"}
    title = "jk3" if args.academy else "jk2"
    if args.academy:
        actors = {"academy_reborn": "reborn", "duelist_kyle": "kyle", "jedi_hf": "jedi_hf"}
        actors.update({name: name for name in ("jedi_hm", "jedi_kdm", "jedi_rm", "jedi_tf", "jedi_zf")})
        label = "saber-wrist-markers"
    tags = ("*hips_cap_r_leg", "*hips_cap_l_leg", "*hips_cap_torso", "*torso_cap_head",
            "*torso_cap_r_arm", "*torso_cap_l_arm", "*r_arm_cap_r_hand", "*l_arm_cap_l_hand")
    caps = tuple(tag[1:] for tag in tags) + ("l_wrist", "r_wrist", "head_cap_torso", "torso_cap_hips",
                                               "l_arm_cap_torso", "r_arm_cap_torso", "l_leg_cap_hips", "r_leg_cap_hips")
    commands = []
    for stem, actor in actors.items():
        commands.extend(("+jkxQ3Convert", "--title", title, "skeletal-markers", str(args.retail.resolve(strict=True)),
                         f"models/players/{actor}/model.glm", "models/players/_humanoid/_humanoid.gla", stem))
    if args.academy and not args.caps_only:
        batch = profile / "jkx/q3campaign"
        if batch.exists() and any(batch.iterdir()):
            raise FileExistsError(batch)
        commands.extend(("+jkxQ3Convert", "--title", title, "campaign-assets", str(args.retail.resolve()), "sabers"))
    for path in (profile / f"{label}-process.log", profile / f"jkx/logs/{label}.log"):
        path.unlink(missing_ok=True)
    log = native_run(runtime / "jkx.exe", runtime, args.q4.resolve(strict=True), profile,
                     root / ".tmp/jkx/runtime-cache", label, commands, 120, render_api="vulkan")
    for stem, actor in actors.items():
        assert f"exported skeletal markers for {stem}" in log, stem
        markers = (profile / f"jkx/def/{title}_sight_{stem}.def").read_text(encoding="ascii")
        fields = dict(re.findall(r'^"([^"]+)" "([^"]+)"$', markers, re.M))
        mesh = (runtime / f"jkx/models/{title}/{stem}.md5mesh").read_text(encoding="ascii")
        joints = set(re.findall(r'^\s*"([^"]+)"\s+-?\d+\s+\(', mesh, re.M))
        # Each cut samples the animated triangle on both sides of the break.
        present = [tag for tag in caps if "bolt_" + tag + "_0_0" in fields]
        if actor in ("kyle", "jedi_hm"):
            assert set(present) == set(caps), (stem, set(caps) - set(present))
        for tag in present:
            for vertex in range(3):
                prefix = f"bolt_{tag}_{vertex}_"
                keys = [prefix + str(i) for i in range(4) if prefix + str(i) in fields]
                assert keys and all(fields[key] in joints for key in keys), (stem, tag)
                weights = [float(fields[key + "_weight"]) for key in keys]
                assert min(weights) > 0 and math.isclose(sum(weights), 1, abs_tol=1e-6)
        print(f"{stem}: {len(present)} posed cap triangles")
        # Jaden's modular rig has only two rigid arm cut markers. Its weighted
        # wrist attachments are separate from these dismemberment surfaces.
        cuts = ("*torso_cap_r_arm", "*torso_cap_l_arm") if actor.startswith("jedi_") else tags
        for tag in cuts:
            normal = tuple(map(float, fields[tag + "_normal"].split()))
            origin = tuple(map(float, fields[tag + "_origin"].split()))
            assert fields[tag + "_joint"] in joints, (stem, tag)
            assert len(origin) == 3 and all(map(math.isfinite, origin)), (stem, tag, origin)
            assert len(normal) == 3 and abs(math.hypot(*normal) - 1) < 1e-5, (stem, tag, normal)
        print(f"{stem}: {len(cuts)} cut origins and unit normals bound to native joints")
        if args.academy:
            for side in ("r", "l"):
                # UI_SaberAttachToChar uses the ordinary hand triangle. Its
                # third point must still agree with the gameplay hit marker.
                hand = f"*{side}_hand"
                for vertex in range(3):
                    prefix = f"bolt_{side}_hand_{vertex}_"
                    keys = [prefix + str(i) for i in range(4) if prefix + str(i) in fields]
                    assert keys and keys == [prefix + str(i) for i in range(len(keys))]
                    weights = [float(fields[key + "_weight"]) for key in keys]
                    assert min(weights) > 0 and math.isclose(sum(weights), 1, abs_tol=1e-6)
                    for index, key in enumerate(keys):
                        assert fields[key] in joints, (stem, key)
                        offset = tuple(map(float, fields[key + "_offset"].split()))
                        assert len(offset) == 3 and all(map(math.isfinite, offset))
                        if vertex == 2:
                            assert len(keys) == int(fields[hand])
                            assert fields[key] == fields[f"{hand}_joint{index}"]
                            assert fields[key + "_offset"] == fields[f"{hand}_offset{index}"]
                            assert fields[key + "_weight"] == fields[f"{hand}_weight{index}"]
                points = []
                for vertex in range(3):
                    prefix = f"bolt_{side}_wrist_{vertex}_"
                    count = sum(prefix + str(i) in fields for i in range(4))
                    assert count, (stem, prefix)
                    if actor == "jedi_hf":
                        assert count == (2 if vertex == 0 else 1)
                    weights = []
                    for index in range(count):
                        key = prefix + str(index)
                        assert fields[key] in joints, (stem, key)
                        weights.append(float(fields[key + "_weight"]))
                        point = tuple(map(float, fields[key + "_offset"].split()))
                        assert len(point) == 3 and all(map(math.isfinite, point))
                    assert prefix + str(count) not in fields
                    assert min(weights) > 0 and math.isclose(sum(weights), 1, abs_tol=1e-6)
                    if actor == "jedi_hf" and count == 2:
                        assert fields[prefix + "0"] == side + "radiusX"
                        assert fields[prefix + "1"] == side + "radius"
                        assert math.isclose(weights[1], (48 if side == "l" else 79) / 1023, abs_tol=1e-6)
                    if not actor.startswith("jedi_"):
                        assert count == 1
                        assert fields[key].lower() == side + "radiusx", (stem, key)
                        points.append(point)
                if actor.startswith("jedi_"):
                    print(f"{stem}: {side} wrist weights and joints verified")
                    continue
                a, b, c = points
                edges = sorted((math.dist(a, b), math.dist(b, c), math.dist(c, a)))
                assert edges[0] + edges[1] > edges[2], (stem, side, points)
                print(f"{stem}: {side} wrist triangle bound to {fields[key]}")
    if args.academy and not args.caps_only:
        # Archive this run's native output before inspecting it. The exporter
        # deliberately refuses to overwrite a previous batch.
        archive = root / ".tmp" / (label + "-" + str(batch.stat().st_mtime_ns))
        batch.rename(archive)
        assert "Academy campaign export complete sabers" in log
        catalog = (archive / "def/jk3_sabers.def").read_text(encoding="ascii")
        entries = dict(re.findall(r"entityDef jk3_saber_(\w+) \{([^}]*)\}", catalog))
        assert len(entries) == 29
        shaders = archive / "sound/jk3_sabers.sndshd"
        jobs = (archive / "jobs/sabers.txt").read_text(encoding="ascii")
        assert not re.search(r"^sound ", jobs, re.M)
        declarations = re.findall(r"^sound/jk3/(sab_\w+)\n\{\n(sound/jk3/[\w./-]+\.wav)\n\}$",
                                  shaders.read_text(encoding="ascii"), re.M)
        names = {name for name, _ in declarations}
        assert len(names) == len(declarations) == 32
        for _, wave in declarations:
            assert ".." not in wave and not wave.startswith("sound/jk3/sab_")
            # PublishRetailSound reuses existing loose samples on the game search path.
            sources = (archive / wave, batch.parent / wave, runtime / "jkx" / wave)
            sample = next((path for path in sources if path.is_file()), None)
            assert sample is not None, wave
            with sample.open("rb") as stream:
                header = stream.read(12)
            assert header[:4] == b"RIFF" and header[8:] == b"WAVE", wave
        assert set(re.findall(r'"sound/jk3/(sab_\w+)\.wav"', catalog)) <= set(names)
        if args.publish_saber_sounds:
            if (runtime / "jkx/def/jk3_sabers.def").read_text(encoding="ascii") != catalog:
                raise RuntimeError("The installed hilt catalog differs from the native export")
            for _, wave in declarations:
                if not (runtime / "jkx" / wave).is_file():
                    raise FileNotFoundError(wave)
            shutil.copyfile(shaders, runtime / "jkx/sound" / shaders.name)
        print(f"Verified {len(names)} explicit saber sound declarations")
        for name, body in entries.items():
            settings = dict(re.findall(r'^"([^"]+)" "([^"]*)"$', body, re.M))
            for blade in range(1, int(settings["numBlades"]) + 1):
                prefix = f"menuBlade{blade}_"
                for field in ("length", "radius"):
                    value = float(settings[prefix + field])
                    assert math.isfinite(value) and value >= 0, (name, blade, field)
                assert settings[prefix + "visible"] in ("0", "1")
        legacy = sorted(name for name, body in entries.items() if '"blade1_legacyFlash" "1"' in body)
        assert legacy == ["empty", "sith_sword"], legacy
        print(f"Legacy flash hilts {legacy}")
    if args.publish_wrists or args.publish_caps:
        # Only the native exporter writes declarations. Protect edited rigs
        # and permit the additive head-front marker from newer converters.
        updates = []
        for stem in actors:
            relative = Path(f"jkx/def/{title}_sight_{stem}.def")
            source = profile / relative
            target = runtime / relative
            previous = target.read_bytes().splitlines()
            generated = source.read_bytes().splitlines()
            if previous == generated:
                continue
            additions = ((b'"bolt_l_hand_', b'"bolt_r_hand_'), (b'"bolt_',), (b'"bolt_', b'"breath_'))
            if args.publish_caps:
                prefixes = tuple(f'"bolt_{cap}_'.encode("ascii") for cap in caps)
                old = set(previous)
                if previous != [line for line in generated if line in old or not line.startswith(prefixes)]:
                    raise RuntimeError(f"Unexpected cap change in {target}")
                updates.append((source, target))
                continue
            if not any(previous == [line for line in generated if not line.startswith(keys)] for keys in additions):
                raise RuntimeError(f"Unexpected marker change in {target}")
            updates.append((source, target))
        for source, target in updates:
            shutil.copyfile(source, target)


if __name__ == "__main__":
    main()
