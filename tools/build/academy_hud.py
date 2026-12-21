"""Build the Academy SP HUD definition from retail menu coordinates and strings."""
from hashlib import sha256
import json
import re

MENU = "DATAPADTITLE DP_MISSION WEAPONS DP_FORCE RESUME".split()
INGAME = """OBJECTIVES OBJNONE NONE ITEM_BINOCULARS ITEM_BACTA ITEM_LA_GOGGLES ITEM_SECURITY_KEY ITEM_GOODIE_KEY
WEAPON_SABER WEAPON_BRYAR_PISTOL WEAPON_BLASTER WEAPON_DISRUPTOR WEAPON_BOWCASTER WEAPON_REPEATER
WEAPON_DEMP2 WEAPON_FLECHETTE WEAPON_ROCKET_LAUNCHER WEAPON_THERMAL WEAPON_TRIP_MINE WEAPON_DET_PACK WEAPON_STUN_BATON
SABER_DESC BLASTER_PISTOL_DESC BLASTER_RIFLE_DESC DISRUPTOR_RIFLE_DESC BOWCASTER_DESC HEAVYREPEATER_DESC
DEMP2_DESC FLECHETTE_DESC MERR_SONN_DESC THERMAL_DETONATOR_DESC TRIP_MINE_DESC DET_PACK_DESC STUN_BATON_DESC""".split()
for power in "HEAL SPEED PUSH PULL MIND_TRICK GRIP LIGHTNING JUMP SABER_OFFENSE SABER_DEFENSE SABER_THROW".split():
    INGAME.append(power.replace("MIND_TRICK", "MINDTRICK") + "2")
    INGAME.extend(f"FORCE_{power}{suffix}_DESC" for suffix in ("", "_LVL1", "_LVL2", "_LVL3"))


# Append to preserve the existing localization identifiers.
INGAME.extend(("WEAPON_BLASTER_PISTOL", "NEW_BLASTER_PISTOL_DESC", "ITEM_SENTRY_GUN", "PORTABLE_SENTRY_DESC",
               "WEAPON_CONCUSSION_RIFLE", "CONCUSSION_DESC", "WEAPON_MELEE", "ITEM_SEEKER"))


def layout(source):
    text = re.sub(r"//[^\n]*", "", source.decode("latin1").replace("\r", ""))
    def field(block, name):
        return re.search(rf'(?im)^\s*{name}\s+([^\n]+)', block)[1].strip().strip('"')
    rects = {}
    for panel in re.split(r"(?i)\bmenuDef\b", text)[1:]:
        menu, *items = re.split(r"(?i)\bitemDef\b", panel)
        side = field(menu, "name").lower()
        if side not in ("lefthud", "righthud"):
            continue
        x, y, _, _ = map(int, field(menu, "rect").split())
        for item in items:
            key = field(item, "name").lower()
            if key == "frame":
                key = side
            if key in ("lefthud", "righthud") or re.fullmatch(
                    r"(health|armor|ammo|force)(amount|_tic[1-4])|saberstyle_(fast|medium|strong)", key):
                left, top, width, height = map(int, field(item, "rect").split())
                rects[key] = f"{x + left} {y + top} {width} {height}"
    if len(rects) != 25:
        raise ValueError(f"Incomplete Academy HUD menu {sorted(rects)}")
    return rects


def definitions(members, read):
    values = layout(read(members["ui/hud.menu"]))
    labels = MENU + INGAME
    values.update({key: f"#str_{91200000+i}" for i, key in enumerate(labels)})
    outputs = {"def/jk3_classic.def": "entityDef academy_classic\n{\n" +
               "".join(f'"{key}" "{value}"\n' for key, value in values.items()) + "}\n"}
    english = {}
    for lang in ("english", "french", "german", "spanish"):
        lines = ["{"]
        for table, names in (("menus", MENU), ("sp_ingame", INGAME)):
            text = read(members[f"strings/{lang}/{table}.str"]).decode("cp1252")
            for key in names:
                record = re.search(rf"(?ms)^REFERENCE[ \t]+{key}\s+(.+?)(?=^REFERENCE|\Z)", text)
                match = record and re.search(rf'(?m)^LANG_{lang.upper()}\s+"(.*)"', record[1])
                value = match[1].strip().replace(r"\n", "\n").replace(r'\"', '"') if match else ""
                if lang == "english":
                    english[key] = value
                if not value or value == "#same":
                    value = english[key]
                if not value:
                    raise ValueError(f"Missing Academy string {key}")
                lines.append(f'"{values[key]}" {json.dumps(value, ensure_ascii=False)}')
        outputs[f"strings/{lang}_jk3_classic.lang"] = "\n".join(lines + ["}", ""])
    return outputs


def publish(base, members, run, read, profile, runtime, receipt, promote):
    outputs = definitions(members, read)
    installed = runtime / "jkx"
    scratch = profile / "jkx"
    previous = json.loads(receipt.read_text()) if receipt.is_file() else {}
    sounds = {"hud_select": "sound/interface/sub_select.mp3", "hud_change": "sound/weapons/change.wav"}
    outputs["sound/jk3_classic.sndshd"] = "".join(
        f"jk3/{stem}\n{{\nglobal\nsound/jk3/{stem}.wav\n}}\n" for stem in sounds)
    material = "materials/jk3/classic.mtr"
    selector = [f"strings/{language}_jk3_selector.lang" for language in ("english", "french", "german", "spanish")]
    for key in [material, *outputs, *selector]:
        path = installed / key
        if path.is_symlink() or (path.exists() and sha256(path.read_bytes()).hexdigest() != previous.get(key)):
            raise FileExistsError(path)
        if (scratch / key).exists():
            raise FileExistsError(scratch / key)
    command = ["+jkxQ3Convert", "--title", "jk3", "jk3-classic-hud", str(base)]
    audio = []
    for stem, sample in sounds.items():
        key = f"sound/jk3/{stem}.wav"
        if (installed / key).exists():
            if sha256((installed / key).read_bytes()).hexdigest() != previous.get(key):
                raise FileExistsError(key)
        else:
            command.extend(["+jkxQ3Convert", "--title", "jk3", "sound", str(base), sample, stem])
            audio.append(key)
    log = run("academy-hud", command + ["+quit"])
    if "Academy Classic HUD exported" not in log:
        raise RuntimeError("Academy HUD extraction failed")
    paths = re.findall(r"^map (textures/[^\s]+)", (scratch / material).read_text(), re.M)
    media = re.findall(r"^jk3/classic/\w+", (scratch / material).read_text(), re.M)
    if len(media) != len(paths) or len(media) != len(set(media)):
        raise ValueError("Invalid Academy HUD material declarations")
    outputs["def/jk3_classic.def"] += ("entityDef academy_hud_media\n{\n" +
        "".join(f'"mtr_hud{i}" "{name}"\n' for i, name in enumerate(media)) +
        "".join(f'"snd_{stem}" "jk3/{stem}"\n' for stem in sounds) + "}\n")
    if len(paths) < 70:
        raise ValueError("Incomplete HUD dependency list")
    keys = [material, *outputs, *audio, *selector]
    for key in set(paths):
        if (scratch / key).is_file() and not (installed / key).exists():
            if key.startswith("textures/jk3/"):
                keys.append(key)
        elif not (installed / key).is_file():
            raise FileNotFoundError(key)
    for key, text in outputs.items():
        path = scratch / key
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf8", newline="\n")
    promote(scratch, installed, keys, previous, receipt)
    print(f"Academy HUD with {len(paths)} images and {len(MENU + INGAME)} localized entries")
