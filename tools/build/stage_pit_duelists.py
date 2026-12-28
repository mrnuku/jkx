# Copyright (C) 2026 JKX
"""Publish a converted Pit duelist and its animation library into the existing JKX runtime."""

import argparse
from pathlib import Path
import re
import shutil

from stage_jkx_runtime import stage


def limb_assets(source, actor):
    models = Path("models/jk2")
    intact_mesh = (source / models / (actor + ".md5mesh")).read_text()
    names = re.compile(r'^name "([^"]+)"', re.M)
    joints = re.compile(r'^joints \{.*?^\}', re.M | re.S)
    intact = set(names.findall(intact_mesh))
    skeleton = joints.search(intact_mesh)[0]
    trace_path = models / (actor + "_saber_trace.md5mesh")
    trace = (source / trace_path).read_text()
    surfaces = re.compile(r'^name "([^"]+)"\nshader "([^"]+)"', re.M)
    if (joints.search(trace)[0] != skeleton or surfaces.findall(trace) != surfaces.findall(intact_mesh)
            or not re.search(r"^numtris [1-9]\d*$", trace, re.M)):
        raise ValueError(f"Saber trace mesh does not match {actor}'s skin and joint bindings")
    assets = {trace_path}
    shaders = set()
    body_caps = set()
    limb_surfaces = {}
    for root, parent in (("r_hand", "r_arm"), ("l_hand", "l_arm"), ("r_arm", "torso"),
                         ("l_arm", "torso"), ("head", "torso"), ("torso", "hips"),
                         ("r_leg", "hips"), ("l_leg", "hips")):
        suffixes = ("hand", "wrist") if root == "r_hand" else (root, "without_" + root)
        parts = [models / f"{actor}_{part}.md5mesh" for part in suffixes]
        if not any((source / path).exists() for path in parts):
            continue
        caps = (f"{root}_cap_{parent}_off", f"{parent}_cap_{root}_off")
        groups = []
        for path, cap in zip(parts, caps):
            mesh = (source / path).read_text()
            material = re.search(rf'^name "{cap}"\nshader "textures/jk2/(\w+)/material"', mesh, re.M)
            if not material or joints.search(mesh)[0] != skeleton:
                raise ValueError(f"Invalid cut cap or skeleton in {path}")
            shaders.add(material[1])
            groups.append(set(names.findall(mesh)))
        limb, body = groups
        if root not in limb or limb & body or (limb | body) - set(caps) != intact:
            raise ValueError(f"Invalid {root} separation for {actor}")
        assets.update(parts)
        body_caps.add(caps[1])
        limb_surfaces[suffixes[0]] = limb
    if body_caps:
        path = models / f"{actor}_cut_body.md5mesh"
        mesh = (source / path).read_text()
        combined = names.findall(mesh)
        if (set(combined) != intact | body_caps or len(combined) != len(set(combined))
                or joints.search(mesh)[0] != skeleton):
            raise ValueError(f"Incomplete cumulative cut surfaces for {actor}")
        assets.add(path)
        cut_trace = models / f"{actor}_cut_trace.md5mesh"
        trace_mesh = (source / cut_trace).read_text()
        if (surfaces.findall(trace_mesh) != surfaces.findall(mesh) or joints.search(trace_mesh)[0] != skeleton
                or len(combined) > 32):
            raise ValueError(f"Cut trace surfaces cannot reproduce the visible body of {actor}")
        blocks = re.compile(r'^mesh \{\nname "([^"]+)"\n(.*?)^\}', re.M | re.S)
        retained = {name: block for name, block in blocks.findall(trace_mesh) if name in intact}
        if retained != dict(blocks.findall(trace)) or set(retained) != intact:
            raise ValueError(f"Retained cut surfaces differ from the intact saber trace geometry for {actor}")
        assets.add(cut_trace)
        for suffix, limb in limb_surfaces.items():
            nested = {cap for cap in body_caps if cap.partition("_cap_")[0] in limb and cap not in limb}
            if not nested:
                continue
            path = models / f"{actor}_{suffix}_cut.md5mesh"
            mesh = (source / path).read_text()
            combined = names.findall(mesh)
            if (set(combined) != limb | nested or len(combined) != len(set(combined))
                    or joints.search(mesh)[0] != skeleton):
                raise ValueError(f"Incomplete detached {suffix} surfaces for {actor}")
            assets.add(path)
    for shader in shaders:
        assets.add(Path("materials/jk2", shader + ".mtr"))
        textures = source / "textures/jk2" / shader
        assets.update(path.relative_to(source) for path in textures.rglob("*") if path.is_file())
    return assets


def publish(root, actor):
    scratch = root / ".tmp/jkx/converter-scratch"
    source = scratch / "jkx"
    runtime = root / ".install/jkx"
    definition = Path("def", actor + ".def")
    models = Path("models/jk2")
    binding = models / (actor + ".q3anims")
    files = {definition, binding, Path("def", f"jk2_sight_{actor}.def"), models / (actor + ".md5mesh")}
    if actor == "galak_mech":
        files.remove(definition)  # The actor definition ships in jkx.pk4.
    else:
        # Only the anatomical humanoid export produces limb caps and a saber trace mesh.
        files.update(limb_assets(source, actor))
    files.update(models / f"{actor}_{clip}.md5anim" for clip in ("idle", "walk", "run", "pain", "death"))
    library = Path((source / binding).read_text().strip().strip('"'))
    if library.parent.parent != models / "anims" or library.name != "clips":
        raise ValueError(f"Unexpected animation library: {library}")
    files.add(library)
    for clip in re.findall(r'^clip "[^"]+" "([^"]+)"', (source / library).read_text(), re.MULTILINE):
        path = Path(clip)
        if path.parent != library.parent:
            raise ValueError(f"Unexpected animation path: {path}")
        if not (runtime / path).exists() or (source / path).exists():
            files.add(path)
    materials = list((source / "materials/jk2").glob(actor + "_skin_*.mtr"))
    if not materials:
        raise ValueError(f"Missing skin materials for {actor}")
    for material in materials:
        files.add(material.relative_to(source))
        textures = source / "textures/jk2" / material.stem
        files.update(path.relative_to(source) for path in textures.rglob("*") if path.is_file())
    entries = [(str((source / path).resolve(strict=True)), path.as_posix()) for path in sorted(files)]
    changed = stage(runtime, scratch / f"{actor}-stage.json", entries)
    print(f"{actor}: {len(changed)} changed runtime files")


def stage_contact_audio(root, title, retail, q4):
    """Refresh loose saber banks and their native sample dependencies in place."""
    import os
    import tempfile
    from convert_kejim_campaign import native_run

    scratch = root / ".tmp/jkx/converter-scratch"
    runtime = root / ".install"
    installed = runtime / "jkx"
    if scratch.resolve() != scratch or installed.resolve() != installed:
        raise ValueError("Redirected saber staging directory")
    scratch.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="saber-audio-", dir=scratch) as directory:
        profile = Path(directory)
        cache = profile / "cache"
        cache.mkdir()
        client = runtime / ("jkx.exe" if os.name == "nt" else "openQ4-client_x64")
        task = "jk2-saber-contacts" if title == "jk2" else "saber-bounce"
        native_run(client, runtime, q4.resolve(strict=True), profile, cache, "contact-audio",
                   ["+set", "jkx_worker", "1", "+jkxQ3Convert", "--title", title, task,
                    str(retail.resolve(strict=True))], 120, render_api="vulkan")
        game = profile / "jkx"
        banks = [f"sound/{title}_saber_bounce.sndshd"]
        if title == "jk2":
            banks.append("sound/saber_contacts.sndshd")
        samples = set()
        for bank in banks:
            source = game / bank
            target = installed / bank
            if target.resolve() != target:
                raise ValueError(target)
            lines = source.read_text(encoding="ascii").splitlines()
            if target.exists():
                # Accept only a path-only change to a previously generated bank.
                old = target.read_text(encoding="ascii").splitlines()
                for before, after in zip(old, lines, strict=True):
                    if before == after:
                        continue
                    previous = installed / before
                    if (not re.fullmatch(r"sound/[\w/-]+\.wav", before)
                            or not re.fullmatch(r"sound/[\w/-]+\.wav", after)
                            or previous.resolve() != previous or previous.read_bytes() != (game / after).read_bytes()):
                        raise FileExistsError(target)
            samples.update(line for line in lines if line.endswith(".wav"))
        if len(samples) != (9 if title == "jk2" else 3):
            raise ValueError("Incomplete native saber bank")
        for key in samples:
            dest = installed / key
            if (not re.fullmatch(rf"sound/{title}/[\w/-]+\.wav", key) or dest.resolve() != dest
                    or (dest.exists() and dest.read_bytes() != (game / key).read_bytes())):
                raise FileExistsError(dest)
        stage(installed, scratch / f"{title}-contacts.json",
              [(str(game / key), key) for key in [*sorted(samples), *banks]])


def stage_force_crystal(root, retail, q4):
    import os
    import tempfile
    from convert_kejim_campaign import native_run

    scratch = root / ".tmp/jkx/converter-scratch"
    runtime = root / ".install"
    installed = runtime / "jkx"
    manifest = "models/jk2/forcegem.files"
    required = {"models/jk2/items/forcegem.lwo", "textures/jk2/gfx/hud/forcegem_icon2.tga",
                "sound/jk2/player/enlightenment.wav"}
    material = re.compile(r"(?:materials/jk2/md3_[0-9a-f]{8}_md3_\d+\.mtr|"
                          r"source/jk2/md3_[0-9a-f]{8}_md3_\d+\.(?:shader|image)|"
                          r"textures/jkx/models/items/forcegem\.(?:jpg|tga|png)|"
                          r"textures/jk2/md3_[0-9a-f]{8}_md3_\d+/[a-z0-9_]+\.(?:tga|png|jpg))")
    if scratch.resolve() != scratch or installed.resolve() != installed:
        raise ValueError("Redirected Force crystal staging directory")

    def publish(source):
        receipt = source / manifest
        if receipt.resolve() != receipt:
            raise ValueError("Redirected Force crystal receipt")
        if not receipt.is_file():
            return False
        files = receipt.read_text(encoding="utf-8").splitlines()
        if not required.issubset(files) or not any(name.endswith(".mtr") for name in files) or not any(
                name.startswith(("textures/jk2/md3_", "textures/jkx/")) for name in files):
            return False
        if len(set(files)) != len(files) or any(
                name not in required and not material.fullmatch(name) for name in files):
            raise ValueError("Invalid Force crystal asset manifest")
        entries = []
        for name in files:
            asset = source / name
            destination = installed / name
            if asset.resolve() != asset or destination.resolve() != destination:
                raise ValueError(f"Redirected Force crystal asset: {name}")
            if not asset.is_file():
                if name in required and destination.is_file() and destination.stat().st_size:
                    continue
                return False
            if not asset.stat().st_size:
                return False
            if source != installed:
                if destination.is_file() and asset.read_bytes() != destination.read_bytes():
                    raise ValueError(f"Conflicting Force crystal asset: {name}")
                entries.append((str(asset), name))
        if source != installed:
            entries.append((str(receipt), manifest))
            stage(installed, scratch / "force-crystal-stage.json", entries)
        return True

    if publish(installed) or publish(scratch / "jkx"):
        return
    if not retail or not q4:
        raise ValueError("Force crystal conversion requires --retail and --q4")
    # Keep old receipts intact until a fresh native export validates in isolation.
    scratch.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="force-crystal-", dir=scratch) as directory:
        profile = Path(directory)
        cache = profile / "cache"
        cache.mkdir()
        client = runtime / ("jkx.exe" if os.name == "nt" else "openQ4-client_x64")
        native_run(client, runtime, q4.resolve(strict=True), profile, cache, "force-crystal",
                   ["+set", "jkx_worker", "1", "+jkxQ3Convert", "--title", "jk2", "jk2-force-crystal",
                    str(retail.resolve(strict=True))], 120, render_api="vulkan")
        if not publish(profile / "jkx"):
            raise ValueError("Incomplete Force crystal asset manifest")


def stage_jedi_voices(root, retail, q4, refresh=False, bundle="jedi"):
    from stage_direct_run_game_module import atomic_copy_if_changed
    from convert_kejim_campaign import native_run

    if bundle not in {"jedi", "npc"}:
        raise ValueError(f"Unknown voice bundle: {bundle}")
    stem = f"{bundle}_voices"
    scratch = root / ".tmp/jkx/converter-scratch"
    source = scratch / "jkx"
    runtime = root / ".install"
    definition = Path(f"def/{stem}.def")
    sounds = Path(f"sound/{stem}.sndshd")
    export = source / "voice-refresh" / stem if refresh else source
    if export.resolve() != export:
        raise ValueError(f"Unexpected voice export path: {export}")
    if refresh or not (source / definition).is_file():
        if not retail or not q4:
            raise ValueError("Generating Jedi voices requires --retail and --q4")
        if refresh and export.exists():
            shutil.rmtree(export)
        label = f"{bundle}-voices"
        (scratch / f"{label}-process.log").unlink(missing_ok=True)
        native_run(runtime / "jkx.exe", runtime, q4.resolve(strict=True), scratch,
                   root / ".tmp/jkx/runtime-cache", label,
                   ["+jkxQ3Convert", f"jk2-{bundle}-voices", str(retail.resolve(strict=True)), *(["refresh"] if refresh else [])], 120)
    samples = re.findall(r"^sound/jk2/chars/[\w]+/misc/[\w]+\.wav$", (export / sounds).read_text(), re.M)
    profiles = set(re.findall(r"^entityDef voice_(\w+)$", (export / definition).read_text(), re.M))
    expected = ({"desann", "reborn1", "reborn2", "reborn3", "jk2_jedi1", "jk2_jedi2"} if bundle == "jedi" else
                {"stormtrooper", "stofficer", "stcommander", "imperial", "jan", "tavion", "luke"})
    if profiles != expected or not samples:
        raise RuntimeError(f"Incomplete Jedi voice bundle: {sorted(profiles)}")
    files = {definition, sounds, *map(Path, samples)}
    if refresh:
        for path in files:
            atomic_copy_if_changed(export / path, source / path)
    changed = stage(runtime / "jkx", scratch / f"{bundle}-voices-stage.json",
                    [(str((source / path).resolve(strict=True)), path.as_posix()) for path in sorted(files)])
    if refresh:
        shutil.rmtree(export)
    print(f"Jedi voices: {len(profiles)} profiles, {len(files) - 2} samples, {len(changed)} changed files")


def build_pit_navigation(root, q4):
    from convert_kejim_campaign import native_run

    runtime = root / ".install"
    scratch = root / ".tmp/jkx/converter-scratch"
    label = "pit-duelist-navigation"
    local_map = scratch / "jkx/maps/jk2/pit.map"
    if local_map.exists() and local_map.read_bytes() != (runtime / "jkx/maps/jk2/pit.map").read_bytes():
        raise RuntimeError("Pit compiler input differs from the playable map")
    (scratch / f"{label}-process.log").unlink(missing_ok=True)
    (scratch / "jkx/logs" / f"{label}.log").unlink(missing_ok=True)
    receipt = native_run(runtime / "jkx.exe", runtime, q4.resolve(strict=True), scratch,
                         root / ".tmp/jkx/runtime-cache", label,
                         ["+runAAS", "-type", "aas48", "-playerFlood", "jk2/pit"], 180)
    relative = "maps/jk2/pit.aas48"
    output = runtime / "jkx" / relative
    if f"writing {output}".casefold() not in receipt.casefold():
        raise RuntimeError("Compiler did not publish the requested Pit navigation file")
    check_pit_navigation(runtime)


def check_pit_navigation(runtime):
    maps = runtime / "jkx/maps/jk2"
    mesh = maps / "pit.aas48"
    def crc(path):
        with path.open(encoding="ascii") as source:
            return source.readline(), source.readline(), source.readline()
    if (not mesh.is_file() or crc(mesh) != crc(maps / "pit.aas32")
            or not re.search(r"^areas [1-9]\d* \{", mesh.read_text(encoding="ascii"), re.M)):
        raise RuntimeError("Pit needs its populated aas48 mesh. Run stage_pit_duelists.py --build-navigation --q4 <installation>.")



if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    actors = ("kyle_gameplay", "luke", "tavion", "reborn", "desann", "rebornacrobat", "rebornboss", "rebornfencer", "rebornforceuser", "shadowtrooper", "shadowtrooper2", "jedi", "jedi2", "jeditrainer")
    parser.add_argument("actors", nargs="*", metavar="ACTOR")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--refresh-meshes", action="store_true", help="rebuild actor meshes with their existing skin materials")
    mode.add_argument("--refresh-definitions", action="store_true", help="re-read retail actor settings using existing converted skeletons")
    mode.add_argument("--voices-only", action="store_true", help="publish the Desann, Reborn and Jedi voice bundle only")
    mode.add_argument("--refresh-voices", action="store_true", help="reconvert the Desann, Reborn and Jedi voice bundle in place")
    mode.add_argument("--blade-audio-only", action="store_true", help="stage the retail player, item and Jedi blade sounds")
    mode.add_argument("--contact-audio", choices=("jk2", "jk3"), help="refresh native saber contact sounds only")
    mode.add_argument("--crystal-only", action="store_true", help="stage the Shadowtrooper death pickup")
    mode.add_argument("--hilts-only", action="store_true", help="export and stage the three retail NPC saber hilts")
    mode.add_argument("--export", action="store_true", help="generate missing actor bundles from the retail PK3s")
    parser.add_argument("--retail", type=Path, help="Retail GameData/base for the selected title")
    parser.add_argument("--q4", type=Path, help="Quake 4 installation")
    parser.add_argument("--build-navigation", action="store_true", help="build Pit navigation for the larger Desann hull")
    args = parser.parse_args()
    if args.contact_audio:
        if not args.retail or not args.q4 or args.actors or args.build_navigation:
            parser.error("--contact-audio requires --retail and --q4 without actors or navigation")
        stage_contact_audio(Path(__file__).resolve().parents[2], args.contact_audio, args.retail, args.q4)
        raise SystemExit(0)
    for actor in args.actors:
        if actor not in actors:
            parser.error(f"unknown Pit duelist {actor}")
    if not args.actors and not args.build_navigation and not args.hilts_only and not args.crystal_only and not args.blade_audio_only:
        parser.error("select an actor, --crystal-only, --hilts-only, --blade-audio-only, or --build-navigation")
    if args.build_navigation and not args.q4:
        parser.error("navigation compilation requires --q4")
    if "kyle_gameplay" in args.actors and not args.refresh_meshes:
        parser.error("Use --refresh-meshes for the player rig")
    root = Path(__file__).resolve().parents[2]
    if args.refresh_voices and any(actor in ("luke", "tavion") for actor in args.actors):
        stage_jedi_voices(root, args.retail, args.q4, True, "npc")
    if args.crystal_only or any(actor in ("shadowtrooper", "shadowtrooper2") for actor in args.actors):
        stage_force_crystal(root, args.retail, args.q4)
        if args.crystal_only:
            raise SystemExit(0)
    if args.export or args.blade_audio_only or args.hilts_only:
        from convert_kejim_campaign import export_force_puff, export_jedi_sounds, native_run
        scratch = root / ".tmp/jkx/converter-scratch"
        runtime = root / ".install"
        def run(label, commands):
            if not args.q4:
                parser.error("Converting Jedi saber assets requires --q4")
            (scratch / f"{label}-process.log").unlink(missing_ok=True)
            native_run(runtime / "jkx.exe", runtime, args.q4.resolve(strict=True), scratch,
                       root / ".tmp/jkx/runtime-cache", label, commands, 120)
        if args.export or args.hilts_only:
            game = scratch / "jkx"
            manifest = Path("models/jk2/jedi_hilts.files")
            installed = runtime / "jkx"
            if not (game / manifest).exists() and (installed / manifest).is_file():
                game = installed
            if not (game / manifest).exists():
                if not args.retail:
                    parser.error("Exporting missing hilts requires --retail")
                run("jedi-hilts", ["+jkxQ3Convert", "jk2-jedi-hilts", str(args.retail.resolve(strict=True))])
            files = set((game / manifest).read_text(encoding="utf-8").splitlines())
            required = {f"models/jk2/saber_hilt_{actor}.md5mesh" for actor in ("desann", "luke", "reborn")}
            if not required.union({"def/jedi_hilts.def"}) <= files:
                raise ValueError("Incomplete Jedi hilt bundle")
            files.add(manifest.as_posix())
            if game == installed:
                for path in files:
                    target = (installed / path).resolve()
                    if not target.is_relative_to(installed) or not target.is_file():
                        raise ValueError(f"Invalid installed Jedi hilt dependency: {path}")
            else:
                stage(installed, scratch / "jedi-hilts-stage.json", [(str(game / path), path) for path in sorted(files)])
            if args.hilts_only:
                raise SystemExit(0)
        samples = export_jedi_sounds(run, scratch / "jkx", args.retail)
        samples.append(export_force_puff(run, scratch / "jkx", args.retail))
        stage(runtime / "jkx", scratch / "jedi-blade-sounds-stage.json",
              [(str(scratch / "jkx" / sample), sample.as_posix()) for sample in samples])
        if args.blade_audio_only:
            raise SystemExit(0)
    needs_jedi_voices = any(actor == "desann" or actor.startswith(("reborn", "jedi")) for actor in args.actors)
    if (args.voices_only or args.refresh_voices) and ((not needs_jedi_voices and not (args.refresh_voices and any(actor in ("luke", "tavion") for actor in args.actors))) or args.build_navigation):
        parser.error("--voices-only requires a Desann, Reborn or Jedi actor and excludes navigation")
    if needs_jedi_voices and not args.refresh_meshes:
        stage_jedi_voices(root, args.retail, args.q4, args.refresh_voices)
    if args.voices_only or args.refresh_voices:
        raise SystemExit(0)
    if args.refresh_definitions or args.refresh_meshes or args.export:
        if not args.q4 or not args.retail:
            parser.error("definition refresh requires --retail and --q4")
        from convert_kejim_campaign import native_run

        runtime = root / ".install"
        scratch = root / ".tmp/jkx/converter-scratch"
        label = "duelist-definitions"
        (scratch / f"{label}-process.log").unlink(missing_ok=True)
        (scratch / "jkx/logs" / f"{label}.log").unlink(missing_ok=True)
        commands = []
        shadows = any(actor in ("shadowtrooper", "shadowtrooper2") for actor in args.actors)
        if shadows and not args.refresh_meshes and not (scratch / "jkx/def/shadow_voices.def").is_file():
            commands.extend(("+jkxQ3Convert", "jk2-shadow-voices", str(args.retail.resolve(strict=True))))
        if shadows and not args.refresh_meshes:
            for cue in ("cloak", "decloak"):
                if not (scratch / f"jkx/sound/jk2/shadow_{cue}.wav").is_file():
                    commands.extend(("+jkxQ3Convert", "sound", str(args.retail.resolve(strict=True)),
                                     f"sound/chars/shadowtrooper/{cue}.wav", f"shadow_{cue}"))
        for actor in args.actors:
            operation = "jk2-kyle-presentation" if actor == "kyle_gameplay" else "jk2-" + actor
            commands.extend(("+jkxQ3Convert", operation, str(args.retail.resolve(strict=True))))
            if args.refresh_definitions:
                commands.append("--definition-only")
            elif args.refresh_meshes:
                commands.append("--mesh-only")
        receipt = native_run(runtime / "jkx.exe", runtime, args.q4.resolve(strict=True), scratch,
                             root / ".tmp/jkx/runtime-cache", label, commands, 120)
        for actor in args.actors:
            expected = f"refreshed {actor} mesh" if args.refresh_meshes else f"exported {actor} "
            if f"jkxQ3Convert: {expected}" not in receipt:
                raise RuntimeError(f"Definition refresh failed for {actor}; see {label}.log")
    if not args.refresh_meshes and any(actor in ("shadowtrooper", "shadowtrooper2") for actor in args.actors):
        source = root / ".tmp/jkx/converter-scratch/jkx"
        sounds = Path("sound/shadow_voices.sndshd")
        files = {sounds, Path("def/shadow_voices.def"), Path("sound/jk2/shadow_cloak.wav"),
                 Path("sound/jk2/shadow_decloak.wav")}
        samples = re.findall(r"^sound/jk2/chars/shadow[12]/misc/[\w]+\.wav$", (source / sounds).read_text(), re.M)
        if not samples:
            raise RuntimeError("Missing Shadowtrooper voice samples")
        files.update(map(Path, samples))
        stage(root / ".install/jkx", source.parent / "shadow-voices-stage.json",
              [(str((source / path).resolve(strict=True)), path.as_posix()) for path in sorted(files)])
    for actor in args.actors:
        if args.refresh_meshes:
            from stage_direct_run_game_module import atomic_copy_if_changed

            mesh = Path("jkx/models/jk2", actor + ".md5mesh")
            atomic_copy_if_changed(scratch / mesh, runtime / mesh)
            for path in sorted(limb_assets(scratch / "jkx", actor)):
                atomic_copy_if_changed(scratch / "jkx" / path, runtime / "jkx" / path)
            sight = Path("jkx/def", f"jk2_sight_{actor}.def")
            atomic_copy_if_changed(scratch / sight, runtime / sight)
        elif args.refresh_definitions:
            from stage_direct_run_game_module import atomic_copy_if_changed

            declaration = Path("jkx/def", actor + ".def")
            atomic_copy_if_changed(scratch / declaration, runtime / declaration)
        else:
            publish(root, actor)
    if args.build_navigation:
        build_pit_navigation(root, args.q4)
