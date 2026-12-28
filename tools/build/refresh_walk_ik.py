# Copyright (C) 2026 JKX
"""Refresh the gameplay walk-IK declarations from staged assets using the native converter."""
import argparse
import os
import re
from pathlib import Path

from convert_kejim_campaign import ROOT, native_run
from stage_direct_run_game_module import atomic_copy_if_changed


def install_bank(retail: Path, q4: Path, victory: bool) -> None:
    """Supply a missing Outcast sound bank without rebuilding maps."""
    stage = ROOT / ".install"
    profile = ROOT / ".tmp/jkx/test-profiles/charge-light"
    game = profile / "jkx"
    runtime = stage / "jkx"
    if victory:
        bank = Path("sound/jk2_victory.sndshd")
        samples = [Path("sound/jk2/chars/kyle/misc/taunt1.wav")]
        expected, command, label = "jk2/anim/0/chars/kyle/misc/taunt1_0_0", "jk2-victory", "victory-refresh"
    else:
        bank = Path("sound/jk2_mp_splash.sndshd")
        samples = [Path(f"sound/jk2/player/footsteps/splash{i}.wav") for i in range(1, 5)]
        expected, command, label = "footstep_splash", "jk2-mp-splashes", "mp-splash-refresh"
    paths = [path for path in samples if not (runtime / path).exists()] + [bank]
    ready = (runtime / bank).exists()
    if not ready:
        for path in paths:
            if (game / path).exists() or (runtime / path).exists():
                raise FileExistsError(path)
        exe = "jkx.exe" if os.name == "nt" else "openQ4-client_x64"
        (profile / f"{label}-process.log").unlink(missing_ok=True)
        native_run(stage / exe, stage, q4, profile, ROOT / ".tmp/jkx/runtime-cache", label,
                   ["+jkxQ3Convert", command, str(retail)], 240)
    source = runtime if ready else game
    shader = (source / bank).read_text().splitlines()
    if not shader or shader[0] != expected:
        raise ValueError(bank)
    for path in samples:
        wave = (source if path in paths else runtime) / path
        if shader.count(path.as_posix()) != 1 or wave.resolve() != wave or wave.stat().st_size <= 44:
            raise ValueError(path)
    if not ready:
        for path in paths:
            atomic_copy_if_changed(game / path, runtime / path)
        for path in paths:
            (game / path).unlink()
    print(f"Verified {bank} and {len(samples)} samples.")


def refresh(retail: Path, q4: Path, *, duelists_only: bool = False) -> None:
    stage = ROOT / ".install"
    profile = ROOT / ".tmp/jkx/test-profiles/charge-light"
    game = profile / "jkx"
    runtime = stage / "jkx"
    names = ["jan_gameplay_media", "stormtrooper_af_model", "shuttle_guards", "base_security", "default_imperial",
             "kyle_presentation", "saber_directions", "saber_styles"]
    duelists = [path.stem for path in sorted((runtime / "def").glob("*.def"))
                 if not path.stem.startswith("jk3_") and
                 '"spawnclass" "jkxJedi"' in path.read_text(encoding="utf-8", errors="replace")]
    names.extend(duelists)
    faces = dict.fromkeys(["jan_gameplay_media", "base_security", "default_imperial", *duelists], 1)
    casts = {"cinematic_actors": 2, "cinematic2_actors": 3, "cinematic3_actors": 3}
    faces.update(casts)
    names.extend(stem for stem in ("jk2mp_models", "jk2mp_team_models", *casts)
                 if (runtime / f"def/{stem}.def").is_file())
    if duelists_only:
        if not duelists:
            raise RuntimeError("No staged Outcast duelists")
        names = duelists
    commands = [arg for name in names for arg in ("+jkxQ3Convert", "refresh-walk-ik", name, str(retail))]
    bank = Path("sound/jk2_animation.sndshd")
    need_bank = not duelists_only and not (runtime / bank).is_file()
    if need_bank:
        if (game / bank).exists():
            raise FileExistsError("Pending Outcast animation sound export")
        existing = set((game / "sound/jk2").rglob("*.wav"))
        commands[:0] = ["+jkxQ3Convert", "jk2-anim-sounds", str(retail)]
    label = "foot-placement-refresh"
    (profile / f"{label}-process.log").unlink(missing_ok=True)
    exe = "jkx.exe" if os.name == "nt" else "openQ4-client_x64"
    native_run(stage / exe, stage, q4, profile, ROOT / ".tmp/jkx/runtime-cache", label, commands, 240,
               render_api="vulkan" if duelists_only else None)
    outputs = set()
    if need_bank:
        samples = set(re.findall(r"^sound/\S+\.wav$", (game / bank).read_text(), re.M))
        if not samples:
            raise RuntimeError("Missing native Outcast animation sounds")
        for sample in samples:
            if not re.fullmatch(r"sound/jk2/[\w./-]+\.wav", sample) or ".." in sample:
                raise ValueError(sample)
            source, dest = game / sample, runtime / sample
            if source.resolve() != source or dest.resolve() != dest:
                raise ValueError(sample)
            if dest.exists():
                if dest.stat().st_size <= 44 or (source.exists() and source.read_bytes() != dest.read_bytes()):
                    raise FileExistsError(dest)
            elif source in existing or source.stat().st_size <= 44:
                raise ValueError(source)
            else:
                outputs.add(source)
        outputs.add(game / bank)
    for name in names:
        relative = Path("def") / f"{name}.def"
        source = game / relative
        text = (source if source.is_file() else runtime / relative).read_text()
        expected = "models/jk2/anims/" if name in ("saber_directions", "saber_styles") else "anim ik_pose "
        if name.startswith("jk2mp_"):
            expected = "inherit kyle_mp_model"
        elif name == "saber_styles":
            expected = "model kyle_mp_model"
        elif name == "shuttle_guards":
            expected = "anim BOTH_WALKBACK2 "
        elif name in casts:
            expected = "channel head ( *face )"
            if name == "cinematic2_actors" and (text.count("frame 7 footstep") != 4 or text.count("frame 21 footstep") != 4):
                raise RuntimeError(f"Missing Outcast cinematic step commands in {relative}")
        if name.startswith("jk2mp_") or name == "saber_styles":
            channels = ("channel torso ( *upper_lumbar *Motion -*face )\n"
                        "channel legs ( *origin -*upper_lumbar -*Motion -*face )\n"
                        "channel head ( *face )\n")
            count = 1 if name == "saber_styles" else text.count("inherit kyle_mp_model\n")
            if not count or text.count(channels) != count:
                raise RuntimeError(f"Missing Outcast MP upper lumbar bindings in {relative}")
        if name in faces:
            tokens = ["channel head ( *face )", *(f"anim FACE_{pose} " for pose in
                      ("TALK1", "TALK2", "TALK3", "TALK4", "DEAD", "ALERT", "FROWN", "SMILE"))]
            if any(text.count(token) != faces[name] for token in tokens):
                raise RuntimeError(f"Missing Outcast facial bindings in {relative}")
        if name not in (*casts, "saber_directions", "saber_styles", "default_imperial") and not name.startswith("jk2mp_"):
            if "anim BOTH_WALKBACK2 " not in text or "footstep" not in text or "sound_lower jk2/anim/" not in text:
                raise RuntimeError(f"Missing Outcast footstep bindings in {relative}")
        if expected not in text:
            raise RuntimeError(f"Missing {expected} in {relative}")
        if source.is_file():
            outputs.add(source)
    if duelists_only:
        publish(outputs, names, runtime, game)
        return
    outputs.update(path for sub in ("def", "models", "materials", "source", "textures")
                   for path in (game / sub).rglob("*kyle_gameplay*") if path.is_file())
    for directory in (game / "textures/jk2").glob("kyle_gameplay_skin_*"):
        outputs.update(path for path in directory.iterdir() if path.is_file())
    # A first-time anatomical player export may generate a new compatible clip library.
    binding = Path("models/jk2/kyle_gameplay.q3anims")
    binding_file = game / binding if (game / binding).exists() else runtime / binding
    index = Path(binding_file.read_text().strip().strip('"'))
    libraries = Path("models/jk2/anims")
    if not index.is_relative_to(libraries) or ".." in index.parts or index.name != "clips":
        raise RuntimeError(f"Unexpected player animation library {index}")
    if (game / index).is_file():
        outputs.add(game / index)
    index_file = game / index if (game / index).is_file() else runtime / index
    for record in index_file.read_text().splitlines():
        if record.startswith("clip "):
            relative = Path(record.split('"')[3])
            if relative.parent != index.parent or relative.suffix != ".md5anim":
                raise RuntimeError(f"Unexpected library clip {relative}")
            if (game / relative).is_file():
                outputs.add(game / relative)
            elif not (runtime / relative).is_file():
                raise RuntimeError(f"Missing player animation {relative}")
    publish(outputs, names, runtime, game)


def publish(outputs, names, runtime, game):
    for source in outputs:
        atomic_copy_if_changed(source, runtime / source.relative_to(game))
    for source in outputs:
        source.unlink()
    print(f"Verified {len(names)} declarations and staged {len(outputs)} outputs.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--retail", type=Path, required=True)
    parser.add_argument("--q4", type=Path, required=True)
    bank = parser.add_mutually_exclusive_group()
    bank.add_argument("--duelists-only", action="store_true", help="Refresh only staged Outcast Jedi definitions")
    bank.add_argument("--mp-splashes", action="store_true", help="Install only the missing Outcast MP splash bank")
    bank.add_argument("--victory", action="store_true", help="Install only Kyle's Outcast victory voice")
    args = parser.parse_args()
    if args.mp_splashes or args.victory:
        install_bank(args.retail.resolve(), args.q4.resolve(), args.victory)
    else:
        refresh(args.retail.resolve(), args.q4.resolve(), duelists_only=args.duelists_only)
