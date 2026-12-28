# Copyright (C) 2026 JKX
"""Check native storm and sprite conversion against installed retail effects."""
import argparse
from contextlib import ExitStack
from math import isclose
import re
from pathlib import Path
from struct import pack
import sys
import tempfile
import time
from zipfile import ZipFile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run

WINDOW = ["+set", "in_mouse", "0", "+set", "r_screen", "1", "+set", "r_mode", "-1",
          "+set", "r_windowWidth", "1280", "+set", "r_windowHeight", "720",
          "+set", "win_xpos", "3920", "+set", "win_ypos", "80",
          "+set", "com_showFPS", "1", "+set", "com_showLightCount", "1"]
CAMPAIGNS = {"jk2": "jk2/kejim_post", "jk3": "jk3/yavin1b"}


def verify_pulses(log, graphs):
    """Only count root dispatches. A pulse does not prove child timing or audibility."""
    markers = ["start", "repeat", "stopped", "resumed", "end"]
    chunks = re.split(r"^STORM_PROBE_(\w+)\s*$", log, flags=re.MULTILINE)
    if chunks[1::2] != markers:
        raise AssertionError(f"Missing or reordered storm checkpoints: {chunks[1::2]}")
    for graph in graphs:
        counts = []
        for marker, chunk in zip(markers[:-1], chunks[2:-1:2], strict=True):
            entry = re.search(r"(\d+) plays \(\d+ loops\): '" + re.escape(graph) + "'", chunk)
            if not entry:
                raise AssertionError(f"No dispatch counter for {graph} at {marker}")
            counts.append(int(entry[1]))
        if not 0 < counts[0] < counts[1] == counts[2] < counts[3]:
            raise AssertionError(f"Unexpected start/repeat/stop/resume for {graph}: {counts}")
        print("Verified campaign root dispatch", graph, counts)


def play(q4, title, stem, roots):
    """Exercise all four converted graphs together in one hidden, muted SP session."""
    label = f"{stem}_{title}_play"
    commands = ["developer 1", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
                "devmap " + CAMPAIGNS[title], "waitMsec 13500", "notarget", "god"]
    graphs = []
    for i, (source, path) in enumerate(roots.items()):
        graph = f"effects/{title}/{path.stem}"
        graphs.append(graph)
        commands.append(f"spawn fx_runner name storm_probe{i} source_targetname storm_probe{i} "
                        f"fxFile fixture/{source} fx_runner {graph} delay 200")
    for marker in ("start", "repeat", "stopped", "resumed"):
        if marker == "resumed":
            commands.extend(f"trigger storm_probe{i}" for i in range(len(graphs)))
        commands.append("waitMsec 2000")
        # Stop synchronously before taking the baseline. A frame between bseLog
        # and trigger could otherwise allow an already due pulse to execute.
        if marker == "repeat":
            commands.extend(f"trigger storm_probe{i}" for i in range(len(graphs)))
            commands.append("wait 3")
        commands += ["echo STORM_PROBE_" + marker, "bseLog", "wait 3"]
    commands += ["echo STORM_PROBE_end", "quit"]
    cfg = PROFILE / "jkx/configs" / f"{label}.cfg"
    cfg.parent.mkdir(parents=True, exist_ok=True)
    with ExitStack() as cleanup:
        with cfg.open("x", encoding="ascii") as stream:
            cleanup.callback(cfg.unlink)
            stream.write("\n".join(commands) + "\n")
        native_run(RUNTIME / "jkx.exe", RUNTIME, q4, PROFILE, ROOT / ".tmp/jkx/runtime-cache", label,
                   WINDOW + ["+exec", "configs/" + cfg.name], 210, visible=False, render_api="vulkan",
                   script_quits=True)
    # native_run combines two copies of console output. Read only the engine log.
    verify_pulses((PROFILE / "jkx/logs" / f"{label}.log").read_text(errors="replace"), graphs)


def clean_graphs(stem, title):
    """Remove only this run's generated declarations and media. Preserve logs and reports."""
    game = PROFILE / "jkx"
    for folder in ("maps", "materials", "textures", "effects", "sound", "def"):
        directory, prefix = ((game / folder, f"{title}_{stem}") if folder in ("sound", "def")
                             else (game / folder / title, stem))
        for path in directory.glob(prefix + "[._]*"):
            if path.is_file():
                path.unlink()


def runner_fixture(directory, base, title, arena=False):
    """Expose the actual sources read-only alongside an explicitly opted-in fixture."""
    source = directory / title
    source.mkdir()
    for pk3 in base.iterdir():
        if pk3.name.lower() in {"assets0.pk3", "assets1.pk3", "assets2.pk3", "assets3.pk3", "assets5.pk3"}:
            (source / pk3.name).hardlink_to(pk3)
    listed = "large_steam" if title == "jk2" else "env/small_fire_LOD"
    sprite = b"particle {\ncount 2\ndelay 250 500\nlife 750\nshader gfx/fixture/star\n}\n"
    emitter = (b"emitter {\nflags emitFx usePhysics expensivePhysics\nlife 1000\n"
               b"velocity 200 0 0\nbounce 0.6\ndensity 7 11\nvariance -1 2\nemitFx fixture/star\n}\n")
    call = b"fxRunner {\ncount 1 2\ndelay 50 125\nplayFx [\nfixture/star\nfixture/nested\n]\n}\n"
    with ZipFile(source / "runner.pk3", "w") as archive:
        if arena:
            name = "mp/storm" if title == "jk3" else "storm"
            archive.writestr("scripts/storm.arena", f'{{ map "{name}" longname "Storm" type "ffa" }}\n')
            archive.writestr(f"maps/{name}.bsp", storm_scene(title == "jk2", listed, True))
        archive.writestr(f"effects/{listed}.efx", sprite)
        archive.writestr("effects/fixture/star.efx", sprite)
        archive.writestr("effects/fixture/sound.efx",
                         b"sound {\ncount 1\ndelay 250 500\nspawnFlags lessAttenuation\nsounds [\n"
                         b"sound/weapons/saber/saberspin1.wav\nsound/weapons/saber/saberspin2.wav\n]\n}\n")
        archive.writestr("effects/fixture/trail.efx", emitter)
        archive.writestr("effects/fixture/cycle.efx", emitter.replace(b"fixture/star", b"fixture/cycle"))
        archive.writestr("effects/fixture/invalid.efx", sprite + b"unsupported {\n}\n")
        archive.writestr("effects/fixture/call.efx", call)
        archive.writestr("effects/fixture/nested.efx",
                         b"fxRunner {\nplayFx effects/fixture/star.efx\n}\n")
        archive.writestr("effects/fixture/loop.efx", call.replace(b"fixture/nested", b"fixture/loop"))
        archive.writestr("effects/fixture/broken.efx", call.replace(b"fixture/nested", b"fixture/notfound"))
        archive.writestr("gfx/fixture/star.tga", pack("<BBB9xHHBB", 0, 0, 2, 1, 1, 24, 0) + b"\xff" * 3)
    return source, listed


def storm_scene(outcast=False, listed=None, arena=False):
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
    if arena:
        lumps[0] = (lumps[0].split(b'{ "classname" "fx_runner"')[0]
                    .replace(b'info_player_start', b'info_player_deathmatch') + b"\0")
    if listed:
        runners = (listed, "fixture/star", "effects/FIXTURE/star.efx", "fixture/invalid", "fixture/missing")
        runners += ("fixture/trail", "fixture/cycle")
        runners += ("fixture/sound", "fixture/call", "fixture/loop", "fixture/broken")
        lumps[0] = lumps[0][:-1] + b"".join(
            f'{{ "classname" "fx_runner" "fxFile" "{name}" "origin" "{i} 32 64" }}\n'.encode()
            for i, name in enumerate(runners)) + b"\0"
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
    modes = parser.add_mutually_exclusive_group()
    modes.add_argument("--arena", action="store_true", help="Check multiplayer media instead of campaign weather")
    modes.add_argument("--play", action="store_true",
                       help="Check both conversions and exercise campaign runner start, stop and resume")
    args = parser.parse_args()
    if not __debug__:
        parser.error("Conversion checks require Python assertions")
    args.q4 = args.q4.resolve(strict=True)
    if not args.play:
        check_media(args, args.arena)
        return
    with ExitStack() as cleanup:
        for title in CAMPAIGNS:
            if title == "jk2" and not args.outcast_base:
                continue
            for suffix in (".map", ".cm", ".proc"):
                (RUNTIME / "jkx/maps" / (CAMPAIGNS[title] + suffix)).resolve(strict=True)
        stem, roots = check_media(args, False, cleanup)
        check_media(args, True, cleanup)
        for title, graphs in roots.items():
            play(args.q4, title, stem, graphs)


def check_media(args, arena, cleanup=None):
    stem = f"storm_{time.time_ns()}"
    roots = {}
    with tempfile.TemporaryDirectory(dir=ROOT / ".tmp") as directory:
        bsp = Path(directory) / "storm.bsp"
        def convert(title, base):
            base, listed = runner_fixture(Path(directory), base.resolve(strict=True), title, arena)
            bsp.write_bytes(storm_scene(outcast=title == "jk2", listed=listed, arena=arena))
            if cleanup is not None:
                cleanup.callback(clean_graphs, stem, title)
            command = WINDOW + ["+jkxQ3Convert", "--title", title, "--mod", "runner.pk3",
                                "--namespace", title, "scene", str(bsp),
                                "0", stem, str(base.resolve(strict=True)), "trim-lights", "8", "64",
                                "surface-lights", "group-points"]
            if title == "jk2" and not arena:
                command.append("jk2-runners")
            command.append("brush-world")
            native_run(RUNTIME / "jkx.exe", RUNTIME, args.q4, PROFILE,
                       ROOT / ".tmp/jkx/runtime-cache", stem + "_" + title, command, 180,
                       visible=False, render_api="vulkan")

            graphs = list((PROFILE / f"jkx/effects/{title}").glob(f"{stem}_runner_*.fx"))
            dynamic, = [fx for fx in graphs if "_runner_efx" in fx.stem and "_trail0" not in fx.stem
                        and "_call" not in fx.stem
                        and "sprite {" in fx.read_text()]
            reference, = [fx for fx in graphs if "_runner_efx" not in fx.stem
                          and "start 0.25,0.25 count 2,2" in fx.read_text()]
            assert dynamic.read_text().replace(dynamic.stem, reference.stem) == reference.read_text()
            scene = (PROFILE / f"jkx/maps/{title}/{stem}.map").read_text()
            assert scene.count(f'"effects/{title}/{dynamic.stem}"') == 2, dynamic
            pulse, = [fx for fx in graphs if "_runner_efx" in fx.stem and "soundShader" in fx.read_text()]
            shader = f"sound/{title}/{pulse.stem}_s0_0"
            assert scene.count(f'"effects/{title}/{pulse.stem}"') == 1
            assert pulse.read_text().count("effect effects/") == 1
            assert f'count 1,1 start 0.25,0.5 soundShader "{shader}"' in pulse.read_text()
            bank = (PROFILE / f"jkx/sound/{title}_{pulse.stem}.sndshd").read_text().splitlines()
            full = (80 if title == "jk2" else 256) if arena else (2048 if title == "jk2" else 1280)
            assert bank == [shader, "{", f"minDistance {full}", f"maxDistance {full + 1250}",
                            f"sound/{title}/weapons/saber/saberspin1.wav",
                            f"sound/{title}/weapons/saber/saberspin2.wav", "}"], bank
            parent, = [fx for fx in graphs if "ravenPointEmitter" in fx.read_text()]
            child, = [fx for fx in graphs if fx.stem == parent.stem + "_trail0"]
            assert f'ravenPointEmitter 7,11 -1,2 "effects/{title}/{child.stem}"' in parent.read_text()
            assert "impact { bounce 0.6,0.6 }" in parent.read_text()
            assert child.read_text().replace(child.stem, reference.stem) == reference.read_text()
            assert scene.count(f'"effects/{title}/{parent.stem}"') == 1
            assert f'"effects/{title}/{child.stem}"' not in scene
            # The direct and nested call share one compiled leaf. Neither
            # rejected parent may publish even its otherwise valid first child.
            call, = [fx for fx in graphs if 'effect "call"' in fx.read_text() and "_call" not in fx.stem]
            leaf, nested = sorted((fx for fx in graphs if "_call" in fx.stem), key=lambda fx: fx.stem)
            assert leaf.stem == call.stem + "_call0_0" and nested.stem == call.stem + "_call0_1"
            assert leaf.read_text().replace(leaf.stem, reference.stem) == reference.read_text()
            assert f'count 1,2 start 0.05,0.125 effect "effects/{title}/{leaf.stem}" ' \
                   f'effect "effects/{title}/{nested.stem}"' in call.read_text()
            assert f'count 1,1 start 0,0 effect "effects/{title}/{leaf.stem}"' in nested.read_text()
            assert scene.count(f'"effects/{title}/{call.stem}"') == 1
            assert all(f'"effects/{title}/{fx.stem}"' not in scene for fx in (leaf, nested))
            for ext, folder in (("mtr", "materials"), ("tga", "textures")):
                suffix = "_s0_0" if folder == "textures" else ""
                path = PROFILE / f"jkx/{folder}/{title}/{dynamic.stem}{suffix}.{ext}"
                old = path.with_name(path.name.replace(dynamic.stem, reference.stem))
                assert path.read_bytes().replace(dynamic.stem.encode(), reference.stem.encode()) == old.read_bytes()

            if arena:
                print("Verified arena runner media", title)
                return
            roots[title] = dict(star=dynamic, sound=pulse, trail=parent, call=call)
            bolt, = [fx for fx in map(Path.read_text, graphs) if "electricity {" in fx]
            assert "ravenStep 16 " in bolt and "jitterSize 3,7,7" in bolt, bolt

        convert("jk3", args.academy_base)
        if args.outcast_base:
            convert("jk2", args.outcast_base)
        if arena:
            return
        if args.outcast_base:
            graphs = [p.read_text() for p in (PROFILE / "jkx/effects/jk2").glob(f"{stem}_runner_*.fx")]
            # Raven bursts distribute the authored count over the delay window.
            smoke, = [g for g in graphs if "fade { box 0.6,0.6 }" in g and "blend add" not in g]
            dust, = [g for g in graphs if "ravenSizeCurve 0 0 0" in g]
            emitter = "ravenBurst start 0,0 count 4,5 duration 0.12,0.12" in smoke
            wave = re.search(r"ravenAlphaCurve 8 3\.5 ([\d.]+)", dust)
            if not emitter:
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
        flags = "ravenBurst start 0,0 " if name.startswith("sparks") else ""
        if not stage.startswith(f'{name}" {{ {flags}count {count}' + (" ravenAcademyCount " if flags else "\n")):
            raise AssertionError(stage)
        impacts = int(name.startswith("sparks"))
        if stage.count("impact {") != impacts or stage.count("impact { bounce 0.2,0.2 }") != impacts:
            raise AssertionError(stage)
    # Check the imported declarations rather than depending on catalog indices.
    rates = set()
    signatures = set()
    for graph in path.parent.glob(f"{stem}_runner_*.fx"):
        text = graph.read_text()
        if "electricity {" in text or "start 0.25,0.25 count 2,2" in text:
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
    return stem, roots


if __name__ == "__main__":
    main()
