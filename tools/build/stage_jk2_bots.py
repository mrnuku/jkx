# Copyright (C) 2026 JKX
"""Publish the native Outcast or Academy MP bot roster into the existing JKX stage."""
import argparse
import shutil
from pathlib import Path
import re

from convert_kejim_campaign import native_run

ROOT = Path(__file__).resolve().parents[2]


LEGACY_CHANNELS = (b"channel torso ( *lower_lumbar *Motion )\n"
                   b"channel legs ( *origin -*lower_lumbar -*Motion )\n")
FACE_CHANNELS = (b"channel torso ( *lower_lumbar *Motion -*face )\n"
                 b"channel legs ( *origin -*lower_lumbar -*Motion -*face )\n"
                 b"channel head ( *face )\n")


def face_refresh(previous: bytes, generated: bytes, count: int) -> bool:
    """Only permit the native JK3MP face-channel migration, preserving every other byte."""
    if count <= 0 or previous.count(LEGACY_CHANNELS) != count or generated.count(FACE_CHANNELS) != count:
        return False
    return previous.split(LEGACY_CHANNELS) == generated.split(FACE_CHANNELS)


def roster_refresh(previous: bytes, generated: bytes, count: int) -> bool:
    """Compare each profile, allowing new metadata and previously omitted defaults."""
    header = rb'(?m)^entityDef "([^"]+)" \{\n'
    old = re.split(header, previous)
    new = re.split(header, generated)
    if count <= 0 or len(new) != 2 * count + 1 or old[0] != new[0] or old[1::2] != new[1::2]:
        return False
    if generated.count(b'"personality" ') != count:
        return False
    for before, after in zip(old[2::2], new[2::2], strict=True):
        fields = after.splitlines(keepends=True)
        for line in before.splitlines(keepends=True):
            if line not in fields:
                return False
            fields.remove(line)
        if any(not re.fullmatch(rb'"(?:gender|personality|funname|color2|WP_\w+)" "[^"\r\n]*"\n', line)
               for line in fields):
            return False
    return True


def numbered_voice_refresh(previous: bytes, generated: bytes) -> bool:
    """Every installed cue and group must survive exactly, including order and fallback."""
    cue = rb'(?:death|choke)[123]'
    voice = rb'jk[23]mp/voice/[\w-]+/' + cue
    binding = rb'(?m)^"snd_' + cue + rb'" "' + voice + rb'"\n'
    sample = (rb'(?m)^"' + voice + rb'"\n\{\nminDistance 80\nmaxDistance 1200\nvolumeDb 0\n'
              rb'sound/jk[23]/mpbot/[\w/.-]+\.wav\n\}\n')
    return bool(previous) and previous in (re.sub(binding, b'', generated), re.sub(sample, b'', generated))


def cap_refresh(previous: bytes, generated: bytes) -> bool:
    """Only add omitted cut surfaces. Preserve every previously staged mesh block."""
    header = re.compile(rb"(?m)^numMeshes (\d+)\r?$")
    old = header.search(previous)
    new = header.search(generated)
    if not old or not new or int(new[1]) <= int(old[1]):
        return False
    # Keep each closing newline on its own block even when a new cap follows
    # what used to be the last surface in the file.
    before = re.split(rb"(?m)^mesh {", previous)
    after = re.split(rb"(?m)^mesh {", generated)
    if len(after) != int(new[1]) + 1 or len(before) != int(old[1]) + 1:
        return False
    if header.sub(b"", before[0]) != header.sub(b"", after[0]):
        return False
    cap = re.compile(rb'\s*name "((?:torso|hips|[lr]_arm)[a-h]?_cap_(?:head|[lr]_(?:arm|hand|leg))_off)"\r?\n')
    names = {m[1] for block in before[1:] if (m := cap.match(block))}
    cursor = 1
    for block in after[1:]:
        if cursor < len(before) and block == before[cursor]:
            cursor += 1
        elif (match := cap.match(block)) and match[1] not in names:
            names.add(match[1])
        else:
            return False
    return cursor == len(before)


def publish_deployables(title, base, q4, runtime, profile, cache):
    """Stage only native deployable outputs and protect edited retail conversions."""
    from convert_yavin import promote_scene, publish_arena_sound_file

    receipt = ROOT / ".tmp/jkx" / f"{title}-deployables.json"
    installed = runtime / "jkx"
    game = profile / "jkx"
    previous = publish_arena_sound_file(installed, receipt, title, "deployables") if receipt.exists() else {}
    model = f"models/{title}/deployables/testboom.md3"
    flags = [f"models/{title}/deployables/{color}_flag.md3" for color in ("r", "b")]
    if title == "jk2":
        flags.extend(f"models/jk2/deployables/{color}_flag_ysal{suffix}.md3"
                     for color in ("r", "b") for suffix in ("", "_pickup"))
    orbit = [f"models/{title}/deployables/{kind}{power}.md3"
             for kind in ("orbit", "pickup") for power in range(18)]
    gear = ["def/jk3mp_jetpack.def", "models/jk3/deployables/jetpack.md5mesh"] if title == "jk3" else []
    cues = [f"sound/{title}/deployables/{cue}.wav" for cue in ("goodsmall", "badsmall")]
    bubble = f"textures/{title}/deployables/chrome.jpg"
    required = {model, f"textures/{title}/deployables/boonshell.jpg", *flags, *orbit, *gear, *cues, bubble}
    contacts = ["saber/saber_block"]
    if title == "jk3":
        contacts.extend(["saber/saber_cut", "saber/blood_sparks_mp", "saber/blood_sparks_25_mp",
                         "saber/blood_sparks_50_mp"])
        samples = ["sound/jk3/weapons/explosions/cargoexplode.wav"]
    else:
        contacts.extend(["saber/spark", "saber/blood_sparks", "blaster/flesh_impact"])
        samples = [f"sound/jk2/ambience/spark{i}.wav" for i in range(1, 7)]
    # The declaration names are local, but samples retain their retail paths.
    common = ("effects/explode10", "weapons/detpack/stick", "chars/seeker/misc/hiss", "items/use_bacta",
              "movers/doors/forcefield_lp", "movers/doors/forcefield_on", "movers/doors/forcefield_off", "effects/bumpfield")
    academy = ("chars/boba/jeton", "chars/boba/jethover", "chars/shadowtrooper/cloak", "chars/shadowtrooper/decloak")
    samples.extend(f"sound/{title}/{name}.wav" for name in common + (academy if title == "jk3" else ()))
    graphs = [f"effects/{title}/{name}.fx" for name in contacts]
    required.update([*graphs, f"effects/{title}/deployables/limb_smoke.fx"])
    if required <= previous.keys() and all((installed / key).is_file() for key in samples):
        return
    label = f"{title}-deployables"
    for path in (profile / f"{label}-process.log", game / f"logs/{label}.log"):
        path.unlink(missing_ok=True)
    # The converter rejects existing targets across its entire search path.
    # Park only receipt-verified outputs, restoring them if publication fails.
    backup = ROOT / ".tmp/jkx" / f"{label}-backup"
    backup.mkdir()
    parked = {}
    published = False
    try:
        for key in previous:
            dest = installed / key
            if (game / key).exists() or (game / key).resolve() != game / key:
                raise FileExistsError(game / key)
            saved = backup / str(len(parked))
            dest.replace(saved)
            parked[dest] = saved
        log = native_run(runtime / "jkx.exe", runtime, q4, profile, cache, label,
                         ["+set", "s_noSound", "1", "+jkxQ3Convert", "--title", title, label, str(base)],
                         180, visible=False, render_api="vulkan")
        if f"jkxQ3Convert: exported {title} deployables" not in log:
            raise RuntimeError(f"Check {label}.log for deployable conversion errors")
        keys = [f"materials/{title}/deployables.mtr", f"sound/{title}_deployables.sndshd",
                f"effects/{title}/deployables.fx", model, *flags, *orbit, *gear, *graphs]
        # Shared retail sounds may already be supplied by the campaign.
        keys.extend(key for key in samples if (game / key).is_file())
        required.update(key for key in samples if not (installed / key).is_file())
        for folder in ("sound", "textures", "effects"):
            keys.extend(path.relative_to(game).as_posix()
                        for path in (game / folder / title / "deployables").rglob("*") if path.is_file())
        if missing := required - set(keys):
            raise ValueError(f"Missing {title} deployable assets: {sorted(missing)}")
        # Retire only receipt-verified cube faces and the old smoke count
        # wrappers. The effect now schedules its smoke children directly.
        retired = {f"textures/{title}/deployables/sightbubble_{face}.tga"
                   for face in ("px", "nx", "py", "ny", "pz", "nz")}
        retired.update(f"effects/{title}/deployables/{wrapper}.fx" for wrapper in ("single", "double"))
        if not previous.keys() - retired <= set(keys):
            raise ValueError(f"Missing earlier {title} deployable assets")
        for key in keys:
            src, dest = game / key, installed / key
            if src.resolve() != src or dest.resolve() != dest or dest.exists() or not src.stat().st_size:
                raise ValueError(f"Unexpected deployable output {key}")
        promote_scene(game, installed, keys, {}, receipt)
        published = True
    finally:
        for dest, saved in parked.items():
            if published:
                saved.unlink()
            else:
                saved.replace(dest)
        backup.rmdir()
    print(f"Published {len(keys)} {title} deployable assets")


def publish_arena_text(title, base, q4, runtime, profile, cache, *, refresh=False):
    """Install the native Raven font definitions and localized server tables."""
    from convert_kejim_campaign import collect_campaign_batch
    from convert_yavin import promote_scene
    from hashlib import sha256
    import json

    receipt = ROOT / ".tmp/jkx" / f"{title}-arena-text.json"
    installed = runtime / "jkx"
    from convert_kejim_campaign import arena_text_outputs
    required = set(arena_text_outputs(title))
    previous = {}
    if receipt.exists():
        previous = json.loads(receipt.read_text(encoding="utf-8"))
        for key, digest in previous.items():
            path = installed / key
            if (not path.is_relative_to(installed) or path.resolve() != path
                    or sha256(path.read_bytes()).hexdigest() != digest):
                raise ValueError(f"Changed arena HUD file {path}")
        if not refresh and required <= previous.keys():
            return
    game = profile / "jkx"

    def run(label, command):
        for path in (profile / f"{label}-process.log", game / f"logs/{label}.log"):
            path.unlink(missing_ok=True)
        return native_run(runtime / "jkx.exe", runtime, q4, profile, cache, label,
                          ["+set", "s_noSound", "1", *command], 180, render_api="vulkan")

    keys = collect_campaign_batch(game, run, f"{title}-arena-text",
                                  ["+jkxQ3Convert", "--title", title, "arena-text", str(base), "+quit"],
                                  f"jkxQ3Convert: exported {title} arena text", publish_directly=True)
    # A prior command may already own the retail sample. The native
    # exporter checks the profile copy and omits it from this batch.
    reused = set()
    for key in required.difference(keys):
        if not key.endswith(".wav"):
            raise ValueError(f"Missing arena HUD output {key}")
        source = game / key
        dest = installed / key
        if (source.resolve() != source or dest.resolve() != dest
                or not source.is_file() or not dest.is_file() or source.read_bytes() != dest.read_bytes()):
            raise ValueError(f"Unverified arena HUD sample {key}")
    for key in keys:
        dest = installed / key
        if dest.resolve() != dest:
            raise FileExistsError(dest)
        if dest.exists() and key not in previous:
            if not key.endswith(".wav") or (game / "q3campaign" / key).read_bytes() != dest.read_bytes():
                raise FileExistsError(dest)
            reused.add(key)
    for key in reused:
        (game / "q3campaign" / key).unlink()
    keys = [key for key in keys if key not in reused]
    # Retire only verified previews owned by this receipt, and only if
    # the native export supplies the same named image with identical bytes.
    previews = {(Path(key).name, sha256((game / "q3campaign" / key).read_bytes()).hexdigest())
                for key in keys if key.startswith(f"textures/{title}/levelshots/")}
    retired = {key for key, digest in previous.items()
               if key.startswith(f"textures/{title}/hud/levelshots/") and key not in keys
               and (Path(key).name, digest) in previews}
    # Earlier receipts may lack the score digits or the announcer bank.
    # Preserve the old publication if a native output cannot be installed.
    from tempfile import TemporaryDirectory
    with TemporaryDirectory(dir=receipt.parent) as temp:
        for key in previous:
            backup = Path(temp) / key
            backup.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(installed / key, backup)
        try:
            # Roster conversion can already own profile copies of the Force templates.
            for key in retired:
                (installed / key).unlink()
            promote_scene(game / "q3campaign", installed, keys,
                          {key: digest for key, digest in previous.items() if key not in retired}, receipt)
        except BaseException:
            for key in previous:
                shutil.copy2(Path(temp) / key, installed / key)
            raise


def force_menu_tables(title, generated):
    """Keep the native Force labels with the roster that exports its stars."""
    first = {"jk2": 90066000, "jk3": 91200200}[title]
    for language in ("english", "french", "german", "spanish"):
        relative = Path(f"jkx/strings/{language}_{title}_force.lang")
        table = generated(relative).read_bytes()
        keys = re.findall(rb'^\s*"#str_(\d+)"\s+"[^"\r\n]+', table, re.M)
        if sorted(map(int, keys)) != list(range(first, first + (29 if title == "jk3" else 26))):
            raise ValueError(f"Incomplete Force menu labels in {relative}")
        yield relative


def force_label_upgrade(previous: bytes, generated: bytes) -> bool:
    """Only extend the exact older native Academy table with the three role labels."""
    lines = generated.splitlines(keepends=True)
    return (len(lines) == 31 and previous == b"".join(lines[:27] + lines[-1:])
            and all(lines[i + 27].startswith(f'"#str_{91200226 + i}" '.encode("ascii")) for i in range(3)))


def stage_force_labels(args, runtime, profile, cache):
    label = f"{args.title}-force-labels-stage"
    game_name = "Academy" if args.title == "jk3" else "Outcast"
    log = native_run(runtime / "jkx.exe", runtime, args.q4.resolve(), profile, cache, label,
                     ["+set", "s_noSound", "1", "+set", "win_xpos", str(args.x),
                      "+jkxQ3Convert", "--title", args.title, label, str(args.retail_base.resolve())],
                     180, visible=True, render_api="vulkan")
    if f"jkxQ3Convert: exported {game_name} Force labels" not in log:
        raise RuntimeError(f"Check {label}.log for Force label conversion errors")

    def candidate(relative):
        return profile / "jkx/bot-stage" / relative.relative_to("jkx")

    tables = list(force_menu_tables(args.title, candidate))
    for relative in tables:
        dest = runtime / relative
        if dest.resolve() != dest:
            raise ValueError(dest)
        if dest.exists():
            old = dest.read_bytes()
            new = candidate(relative).read_bytes()
            if old != new and not (args.title == "jk3" and force_label_upgrade(old, new)):
                raise FileExistsError(dest)
    for relative in tables:
        (runtime / relative).parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(candidate(relative), runtime / relative)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--retail-base", type=Path, required=True)
    parser.add_argument("--x", type=int, required=True)
    parser.add_argument("--title", choices=("jk2", "jk3"), default="jk2")
    selection = parser.add_mutually_exclusive_group()
    selection.add_argument("--deployables-only", action="store_true")
    selection.add_argument("--text-only", action="store_true")
    selection.add_argument("--force-labels-only", action="store_true")
    selection.add_argument("--roster-only", action="store_true",
                           help="Stage native bot profiles and their dependencies without refreshing arena text or deployables")
    args = parser.parse_args()
    title = args.title
    academy = title == "jk3"
    count, meshes, game_name = (43, 41, "Academy") if academy else (28, 28, "Outcast")
    prefix = "jk3_" if academy else ""
    stem_prefix = "mp3bot_" if academy else "mpbot_"
    player = "jaden" if academy else "kyle_gameplay"
    runtime = ROOT / ".install"
    profile = ROOT / ".tmp/jkx/test-profiles/charge-light"
    cache = ROOT / ".tmp/jkx/runtime-cache"
    if args.force_labels_only:
        stage_force_labels(args, runtime, profile, cache)
        return
    if not args.deployables_only and not args.roster_only:
        publish_arena_text(title, args.retail_base.resolve(), args.q4.resolve(), runtime, profile, cache)
    if args.text_only:
        return
    if not args.roster_only:
        publish_deployables(title, args.retail_base.resolve(), args.q4.resolve(), runtime, profile, cache)
    if args.deployables_only:
        return
    output = Path(f"jkx/def/{title}mp_roster.def")
    label = "academy-roster" if academy else "ffa-roster"
    for path in (profile / f"{label}-process.log", profile / f"jkx/logs/{label}.log"):
        path.unlink(missing_ok=True)
    log = native_run(runtime / "jkx.exe", runtime, args.q4.resolve(), profile,
                     cache, label, ["+set", "s_noSound", "1", "+set", "win_xpos", str(args.x),
                                    "+jkxQ3Convert", "--title", title, f"{title}-bots-stage", str(args.retail_base.resolve())],
                     600, visible=True, render_api="vulkan")
    if f"exported {count} {game_name} bot personalities" not in log:
        raise RuntimeError(f"Check {label}.log for bot conversion errors")
    def candidate(relative):
        return profile / "jkx/bot-stage" / Path(relative).relative_to("jkx")

    source = candidate(output)
    data = source.read_text(encoding="ascii")
    names = re.findall(rf'entityDef "{title}mp_bot_([^"]+)"', data)
    if len(names) != count or len(set(names)) != count or "@STOPHERE" in data or data.count('"forceinfo"') != count:
        raise ValueError(f"Incomplete {game_name} bot roster")
    if academy:
        for key in ("saber1", "saber2", "color1", "color2"):
            if data.count(f'"{key}"') != count:
                raise ValueError(f"Incomplete Academy {key} declarations")
    def generated(relative):
        if Path(relative).name.endswith(f"_{title}_force.lang"):
            return candidate(relative)
        if Path(relative).suffix == ".sndshd" or (Path(relative).suffix == ".def"
                and Path(relative).name.startswith(f"{title}mp_")):
            return candidate(relative)
        for root in (profile, runtime):
            if (root / relative).is_file():
                return root / relative
        raise FileNotFoundError(relative)

    models = Path(f"jkx/def/{title}mp_models.def")
    bodies = generated(models).read_text(encoding="ascii")
    if set(re.findall(rf'entityDef "player_bot_{prefix}([^"]+)"', bodies)) != set(names):
        raise ValueError("Network player definitions disagree with the roster")
    stems = re.findall(rf"^mesh models/{title}/({stem_prefix}\w+)\.md5mesh$", bodies, re.M)
    if len(stems) != meshes or len(set(stems)) != meshes:
        raise ValueError("Incomplete multiplayer model set")
    voices = Path(f"jkx/def/{title}mp_voices.def")
    sounds = Path(f"jkx/sound/{title}mp_voices.sndshd")
    definitions = generated(voices).read_text(encoding="ascii")
    if set(re.findall(rf'entityDef "voice_player_bot_{prefix}([^"]+)"', definitions)) != set(names):
        raise ValueError("Missing voice profile")
    shaders = generated(sounds).read_text(encoding="ascii")
    files = {models, output, voices, sounds}
    pickups = Path(f"jkx/sound/{title}mp_pickups.sndshd")
    cues = generated(pickups).read_text(encoding="ascii")
    samples = re.findall(rf'^"{title}mp/pickup/(\w+/\w+)"\n\{{\n(sound/{title}/mpitem/\1\.wav)\n\}}$', cues, re.M)
    if len(set(samples)) != (8 if academy else 7) or len(samples) != len(set(samples)):
        raise ValueError(f"Invalid {game_name} pickup sounds")
    files.add(pickups)
    files.update(Path("jkx") / wave for _, wave in samples)
    disconnect = Path(f"jkx/materials/{title}/disconnect.mtr")
    material = generated(disconnect).read_text(encoding="ascii")
    images = re.findall(r"^map (\S+)$", material, re.M)
    if not material.startswith(f"{title}/classic/net\n") or images not in (
            ["textures/jkx/gfx/2d/net.jpg"], [f"textures/{title}/classic/net.jpg"]):
        raise ValueError(f"Invalid {game_name} connection icon")
    files.update((disconnect, Path("jkx") / images[0]))
    if not academy:
        selectors = disconnect.with_name("force_stars.mtr")
        material = generated(selectors).read_text(encoding="ascii")
        images = re.findall(r"^map (textures/\S+)$", material, re.M)
        if (len(images) != 14 or len(set(re.findall(r"^jk2/classic/f_icon_(\w+)$", material, re.M))) != 14
                or any(".." in Path(image).parts for image in images)):
            raise ValueError(f"Incomplete {game_name} Force selector art")
        files.add(selectors)
        files.update(Path("jkx") / image for image in images)
    files.update(force_menu_tables(title, generated))
    enlightenment = disconnect.with_name("enlightenment.mtr")
    material = generated(enlightenment).read_text(encoding="ascii")
    images = re.findall(r"^map (\S+)$", material, re.M)
    if len(images) != 2:
        raise ValueError(f"Incomplete {game_name} enlightenment art")
    for side, image in zip(("light", "dark"), images):
        leaf = f"mp_{side}_enlight_disable"
        if (f"{title}/classic/{leaf}\n" not in material or image not in
                (f"textures/jkx/gfx/misc/{leaf}.jpg", f"textures/{title}/classic/{leaf}.jpg")):
            raise ValueError(f"Invalid {game_name} {side} enlightenment art")
        files.add(Path("jkx") / image)
    files.add(enlightenment)
    extra = []
    if academy:
        players = Path("jkx/def/jk3mp_players.def")
        player_sounds = Path("jkx/sound/jk3mp_players.sndshd")
        declarations = generated(players).read_text(encoding="ascii")
        ordinary, marker, classes = declarations.partition("entityDef jk3mp_siege_appearances {\n")
        bindings = re.findall(r'^"(\w+)/(\w+)" "(\w+)_model"$', ordinary, re.M)
        expected = {(family, skin) for family in ("alora2", "lando", "tavion")
                    for skin in ("default", "red", "blue")}
        expected.update({("cultist", "brown"), ("imperial", "commander"), ("imperial", "officer"),
                         ("jedi", "j2"), ("reborn", "boss"), ("stormtrooper", "officer")})
        parts = {"jedi_hf": 105, "jedi_hm": 200, "jedi_kdm": 105, "jedi_rm": 105, "jedi_tf": 280, "jedi_zf": 105}
        expected.update((family, "parts") for family in parts)
        if len(bindings) != len(expected) or {(family, skin) for family, skin, _ in bindings} != expected:
            raise ValueError(f"Incomplete Academy player appearance inventory: {bindings}")
        for family, skin, stem in bindings:
            if f'entityDef "voice_player_bot_jk3_human_{family}"' not in declarations:
                raise ValueError(f"Missing Academy player voice for {family}")
            if skin == "parts":
                model = runtime / f"jkx/def/jk3_character_{family}.def"
                skins = runtime / f"jkx/skins/jk3/{family}.skin"
                if (stem != family or f"model {stem}_model\n" not in model.read_text() or
                        not (runtime / f"jkx/models/jk3/{stem}.md5mesh").is_file() or
                        skins.read_text().count(f"skin jk3/{family}/") != parts[family] + 1):
                    raise ValueError(f"Stage the converted Academy character library for {family} first")
            elif stem != f"mp3bot_{family}_{skin}" or f"mesh models/jk3/{stem}.md5mesh\n" not in declarations:
                raise ValueError(f"Incomplete Academy player mesh for {family}/{skin}")
            else:
                extra.append(stem)
        class_bindings = re.findall(r'^"(\w+)/(\w+)" "(\w+)_model"$', classes, re.M)
        class_skins = {(family, "siege") for family in parts}
        class_skins.update({("jan", "siege"), ("boba_fett", "no_jetpack")})
        if (not marker or len(class_bindings) != len(class_skins) or
                {(family, skin) for family, skin, _ in class_bindings} != class_skins):
            raise ValueError(f"Incomplete Academy Siege appearance inventory: {class_bindings}")
        for family, skin, stem in class_bindings:
            if stem != f"mp3bot_{family}_{skin}" or f"mesh models/jk3/{stem}.md5mesh\n" not in classes:
                raise ValueError(f"Incomplete Academy Siege mesh for {family}/{skin}")
            extra.append(stem)
        duel_sounds = Path("jkx/sound/jk3mp_duel.sndshd")
        duel = generated(duel_sounds).read_text(encoding="ascii")
        numbered = re.findall(r'^"(jk3mp/voice/\w+)/((?:anger|taunt|deflect|gloat|victory)[123])"\n'
                              r'\{\n[^{}]+?\n(sound/jk3/mpbot/chars/\w+/misc/\w+\.wav)\n\}', duel, re.M)
        voices_with_taunt = set(re.findall(r'"snd_taunt" "(jk3mp/voice/\w+)/taunt"', definitions + declarations))
        slots = {(speaker, cue) for speaker, cue, _ in numbered}
        if len(slots) != len(numbered) or len(slots) != duel.count('"jk3mp/voice/'):
            raise ValueError("Invalid or duplicate Academy Duel voice")
        for speaker, cue, sample in numbered:
            if speaker not in voices_with_taunt or Path(sample).stem != cue or generated(Path("jkx") / sample).stat().st_size <= 44:
                raise ValueError(f"Unbound Academy Duel voice {speaker}/{cue}")
        for bank_name in ("anger", "taunt", "deflect", "gloat", "victory"):
            for index in range(1, 4):
                if ("jk3mp/voice/Kyle_Katarn", f"{bank_name}{index}") not in slots:
                    raise ValueError(f"Missing Kyle Duel voice {bank_name}{index}")
        print(f"Verified {len(slots)} numbered Duel cues across {len({s for s, _ in slots})} voices")
        team_sounds = Path("jkx/sound/jk3mp_team.sndshd")
        team = generated(team_sounds).read_text(encoding="ascii")
        calls = re.findall(r'^"(jk3mp/voice/\w+)/(\w+)"\n\{\n[^{}]+?\n(sound/jk3/mpbot/[\w/.-]+\.wav)\n\}', team, re.M)
        profiles = set(re.findall(r'"snd_death" "(jk3mp/voice/\w+)/death"', definitions + declarations))
        tokens = {cue for _, cue, _ in calls}
        if (len(profiles) != count + len({family for family, _, _ in bindings}) or len(tokens) != 29 or
                len(calls) != team.count('"jk3mp/voice/') or len(calls) != 29 * len(profiles) or
                {(speaker, cue) for speaker, cue, _ in calls} != {(s, t) for s in profiles for t in tokens}):
            raise ValueError("Incomplete or duplicate Academy team voice bank")
        for speaker, cue, sample in calls:
            if ".." in Path(sample).parts or Path(sample).stem != cue or generated(Path("jkx") / sample).stat().st_size <= 44:
                raise ValueError(f"Unbound Academy team voice {speaker}/{cue}")
        print(f"Verified {len(calls)} team cues across {len(profiles)} voices")
        files.add(team_sounds)
        shaders += team
        shaders += duel
        files.add(duel_sounds)
        shaders += generated(player_sounds).read_text(encoding="ascii")
        files.update((players, player_sounds))
        print(f"Verified {len(extra)} additional skins and {sum(parts.values())} Jedi combinations")
    waves = set(re.findall(rf"^sound/{title}/mpbot/[\w/.-]+\.wav$", shaders, re.M))
    if not waves or any(".." in Path(wave).parts for wave in waves):
        raise ValueError("Invalid voice inventory")
    print(f"Verified {len(waves)} distinct voice samples")
    files.update(Path("jkx") / wave for wave in waves)
    team_models = Path(f"jkx/def/{title}mp_team_models.def")
    teams = generated(team_models).read_text(encoding="ascii")
    expected = {stem.removesuffix("_default_mp").removesuffix("_default") + "_" + side
                for stem in stems for side in ("red", "blue")}
    parent = "jaden_model" if academy else "kyle_mp_model"
    variants = re.findall(rf"^model ({stem_prefix}\w+)_model\n\{{\ninherit {parent}\nmesh models/{title}/\1\.md5mesh$",
                          teams, re.M)
    if len(variants) != 2 * meshes or set(variants) != expected:
        raise ValueError(f"Incomplete {game_name} team bindings: {expected.symmetric_difference(variants)}")
    stems.extend(variants)
    stems.extend(extra)
    files.add(team_models)
    bank = generated(f"jkx/models/{title}/{player}.q3anims").read_bytes()
    def joints(path):
        return re.findall(r'^"([^"]+)" (-?\d+) \(', path.read_text(), re.M)

    reference = joints(generated(f"jkx/models/{title}/{player}.md5mesh"))
    required = {"model_root", "cranium", "upper_lumbar", "lower_lumbar", "Motion", "rhang_tag_bone",
                "lhang_tag_bone" if academy else "lhand"}
    if not required.issubset({name for name, _ in reference}):
        raise ValueError(f"{title} player lacks required humanoid joints")
    if academy:
        for family in parts:
            if joints(runtime / f"jkx/models/jk3/{family}.md5mesh") != reference:
                raise ValueError(f"Incompatible modular player rig for {family}")
    for stem in stems:
        mesh = Path(f"jkx/models/{title}/{stem}.md5mesh")
        if joints(generated(mesh)) != reference:
            raise ValueError(f"Incompatible player rig for {stem}")
        binding = mesh.with_suffix(".q3anims")
        if generated(binding).read_bytes() != bank:
            raise ValueError(f"{stem} requires different player animation bindings")
        files.update((mesh, binding, Path(f"jkx/def/{title}_sight_{stem}.def")))
        pieces = {path.relative_to(root) for root in (profile, runtime)
                  for path in (root / mesh.parent).glob(stem + "_*.md5mesh")}
        for suffix in ("head", "without_head", "torso", "without_torso", "hand", "wrist", "l_hand", "without_l_hand",
                       "r_leg", "without_r_leg", "l_leg", "without_l_leg", "r_arm", "without_r_arm", "l_arm", "without_l_arm"):
            if mesh.with_name(f"{stem}_{suffix}.md5mesh") not in pieces:
                raise ValueError(f"Missing {suffix} separation for {stem}")
        files.update(pieces)
        shaders_used = {shader for piece in pieces | {mesh}
                        for shader in re.findall(rf'shader "(textures/{title}/{stem_prefix}\w+)/material"',
                                                 generated(piece).read_text())}
        for shader in shaders_used:
            material = Path("jkx/materials") / (shader.removeprefix("textures/") + ".mtr")
            files.add(material)
            declaration = generated(material).read_text()
            for cube in re.findall(r'(?im)^\s*cubeMap\s+"(textures/[^"]+)"', declaration):
                if ".." in Path(cube).parts:
                    raise ValueError(f"Invalid bot reflection {cube}")
                for axis in ("px", "nx", "py", "ny", "pz", "nz"):
                    files.add(Path("jkx") / f"{cube}_{axis}.tga")
            for image in re.findall(r'"(textures/[^"]+)"', declaration):
                if Path(image).suffix and ".." not in Path(image).parts:
                    files.add(Path("jkx") / image)
    face_models = {models: meshes, team_models: 2 * meshes, players: len(extra)} if academy else {}
    for relative in files:
        src = generated(relative)
        dst = runtime / relative
        if relative in face_models and src.read_bytes().count(FACE_CHANNELS) != face_models[relative]:
            raise ValueError(f"Missing Academy head channels in {src}")
        if src != dst and dst.exists() and src.read_bytes() != dst.read_bytes():
            if academy and relative.name.endswith("_jk3_force.lang") and force_label_upgrade(
                    dst.read_bytes(), src.read_bytes()):
                continue
            if academy and relative == players and dst.read_bytes() == ordinary.encode("ascii"):
                # Only the appended class inventory may differ on a Siege upgrade.
                continue
            if relative in (voices, sounds, Path("jkx/def/jk3mp_players.def"),
                            Path("jkx/sound/jk3mp_players.sndshd")) and numbered_voice_refresh(
                                dst.read_bytes(), src.read_bytes()):
                continue
            if relative == output and roster_refresh(dst.read_bytes(), src.read_bytes(), count):
                continue
            if (relative.parent == Path(f"jkx/models/{title}") and
                    relative.name.endswith(("_cut_body.md5mesh", "_cut_trace.md5mesh", "_torso_cut.md5mesh"))
                    and cap_refresh(dst.read_bytes(), src.read_bytes())):
                continue
            if relative not in face_models or not face_refresh(dst.read_bytes(), src.read_bytes(), face_models[relative]):
                raise FileExistsError(dst)
    for relative in sorted(files, key=lambda path: (path in (models, output), str(path))):
        src = generated(relative)
        dst = runtime / relative
        if src != dst:
            dst.parent.mkdir(exist_ok=True, parents=True)
            shutil.copyfile(src, dst)
    print(f"Verified {len(stems)} bot meshes and {len(files)} dependencies")
    print(f"Verified {count} {game_name} bot declarations")


if __name__ == "__main__":
    main()
