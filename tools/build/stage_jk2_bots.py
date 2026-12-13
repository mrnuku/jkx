"""Publish the native Outcast MP bot roster into the existing JKX stage."""
import argparse
import shutil
from pathlib import Path
import re

from convert_kejim_campaign import native_run

ROOT = Path(__file__).resolve().parents[2]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--retail-base", type=Path, required=True)
    parser.add_argument("--x", type=int, required=True)
    args = parser.parse_args()
    runtime = ROOT / ".install"
    profile = ROOT / ".tmp/jkx/test-profiles/charge-light"
    cache = ROOT / ".tmp/jkx/runtime-cache"
    output = Path("jkx/def/jk2mp_roster.def")
    label = "ffa-roster"
    for path in (profile / f"{label}-process.log", profile / f"jkx/logs/{label}.log"):
        path.unlink(missing_ok=True)
    log = native_run(runtime / "openQ4-client_x64.exe", runtime, args.q4.resolve(), profile,
                     cache, label, ["+set", "s_noSound", "1", "+set", "win_xpos", str(args.x),
                                    "+jkxQ3Convert", "jk2-bots", str(args.retail_base.resolve())],
                     600, visible=True)
    if "exported 28 Outcast bot personalities" not in log:
        raise RuntimeError(f"Check {label}.log for bot conversion errors")
    source = profile / output if (profile / output).exists() else runtime / output
    data = source.read_text(encoding="ascii")
    names = re.findall(r'entityDef "jk2mp_bot_([^"]+)"', data)
    if len(set(names)) != 28 or "@STOPHERE" in data or data.count('"forceinfo"') != 28:
        raise ValueError("Incomplete Outcast bot roster")
    def generated(relative):
        for root in (profile, runtime):
            if (root / relative).is_file():
                return root / relative
        raise FileNotFoundError(relative)

    models = Path("jkx/def/jk2mp_models.def")
    bodies = generated(models).read_text(encoding="ascii")
    if set(re.findall(r'entityDef "player_bot_([^"]+)"', bodies)) != set(names):
        raise ValueError("Network player definitions disagree with the roster")
    stems = re.findall(r"^mesh models/jk2/(mpbot_\w+)\.md5mesh$", bodies, re.M)
    if len(set(stems)) != 28:
        raise ValueError("Incomplete multiplayer model set")
    voices = Path("jkx/def/jk2mp_voices.def")
    sounds = Path("jkx/sound/jk2mp_voices.sndshd")
    definitions = generated(voices).read_text(encoding="ascii")
    if set(re.findall(r'entityDef "voice_player_bot_([^"]+)"', definitions)) != set(names):
        raise ValueError("Missing voice profile")
    shaders = generated(sounds).read_text(encoding="ascii")
    waves = set(re.findall(r"^sound/jk2/mpbot/[\w/.-]+\.wav$", shaders, re.M))
    if not waves or any(".." in Path(wave).parts for wave in waves):
        raise ValueError("Invalid voice inventory")
    print(f"Verified {len(waves)} distinct voice samples")
    files = {models, output, voices, sounds, *(Path("jkx") / wave for wave in waves)}
    bank = generated("jkx/models/jk2/kyle_gameplay.q3anims").read_bytes()
    for stem in stems:
        mesh = Path(f"jkx/models/jk2/{stem}.md5mesh")
        binding = mesh.with_suffix(".q3anims")
        if generated(binding).read_bytes() != bank:
            raise ValueError(f"{stem} requires different player animation bindings")
        files.update((mesh, binding, Path(f"jkx/def/jk2_sight_{stem}.def")))
        files.update(path.relative_to(profile) for path in (profile / "jkx/models/jk2").glob(stem + "_*.md5mesh"))
        for shader in re.findall(r'shader "(textures/jk2/mpbot_\w+)/material"', generated(mesh).read_text()):
            material = Path("jkx/materials") / (shader.removeprefix("textures/") + ".mtr")
            files.add(material)
            for image in re.findall(r'"(textures/[^"]+)"', generated(material).read_text()):
                if Path(image).suffix and ".." not in Path(image).parts:
                    files.add(Path("jkx") / image)
    for relative in files:
        src = generated(relative)
        dst = runtime / relative
        if src != dst and dst.exists() and src.read_bytes() != dst.read_bytes():
            raise FileExistsError(dst)
    for relative in sorted(files, key=lambda path: (path in (models, output), str(path))):
        src = generated(relative)
        dst = runtime / relative
        if src != dst:
            dst.parent.mkdir(exist_ok=True, parents=True)
            shutil.copyfile(src, dst)
    print(f"Verified {len(stems)} bot meshes and {len(files)} dependencies")
    print("Verified 28 Outcast bot declarations")


if __name__ == "__main__":
    main()
