"""Verify the Academy SP menu bindings published by convert_yavin.py hud."""
import json
from pathlib import Path
import re
import zipfile

ROOT = Path(__file__).resolve().parents[2]


def check_languages(game):
    """Resolve keys without the engine's English fallback and detect collisions."""
    content = Path(__file__).resolve().parents[2] / "content/jkx"
    expected = {"#str_981129", "#str_981130"}
    for stem in ("classic_datapad_text", "jk3_classic", "jk3_moves", "presentation", "jk3_presentation"):
        source = (game / f"def/{stem}.def").read_text(encoding="utf8")
        expected.update(re.findall(r'"(#str_\d+)"', source))
    expected.update(f"#str_981{i}" for i in (*range(193, 199), *range(200, 208)))
    for icon in ("bacta", "zoom", "sentrygun"):
        if not (game / f"textures/jk2/classic/i_icon_{icon}.tga").is_file():
            raise ValueError(f"Missing Outcast holdable {icon}")
    languages = sorted(p.name.removesuffix("_jkx.lang") for p in (content / "strings").glob("*_jkx.lang"))
    if len(languages) != 15:
        raise ValueError(languages)
    with zipfile.ZipFile(game / "jkx.pk4") as package:
        license_file = content.parents[1] / "LICENSES/JKX-Classic-OFL.txt"
        if package.read("fonts/OFL.txt").splitlines() != license_file.read_bytes().splitlines():
            raise ValueError("Missing or stale Classic font notice")
        for language in ("chinese", "japanese", "korean"):
            member = f"fonts/{language}/lowpixel.ttf"
            if package.read(member) != (content / member).read_bytes():
                raise ValueError(f"Stale packaged font {member}")
        for language in languages:
            found = {}
            for path in (content / "strings").glob(f"{language}_*.lang"):
                name = path.relative_to(content).as_posix()
                if package.read(name).splitlines() != path.read_bytes().splitlines():
                    raise ValueError(f"Stale package member {name}")
            tables = {name: package.read(name) for name in package.namelist()
                      if name.startswith(f"strings/{language}_") and name.endswith(".lang")}
            for path in (game / "strings").glob(f"{language}_*.lang"):
                name = path.relative_to(game).as_posix()
                if name in tables:
                    raise ValueError(f"Loose file shadows {name}")
                tables[name] = path.read_bytes()
            for name, raw in tables.items():
                # The original Outcast string packages are Western Windows text.
                legacy = name.endswith(("_datapad.lang", "_jkx_objectives.lang", "_kejim_post_captions.lang",
                                        "_kejim_base_captions.lang"))
                table = raw.decode("cp1252" if legacy else "utf8")
                for key, text in re.findall(r'^\s*"(#str_\d+)"[ \t]+(".*")', table, re.M):
                    if key not in expected:
                        continue
                    if key in found:
                        raise ValueError(f"{key} in both {found[key]} and {name}")
                    value = json.loads(text)
                    if not value.strip() or "#str_" in text:
                        raise ValueError(f"Missing text for {key} in {name}")
                    if key in ("#str_91000115", "#str_91000116"):
                        count = 2 if key == "#str_91000115" else 3
                        if value.count("%") != count or value.count("%d") != count:
                            raise ValueError(f"Invalid prisoner counters for {key} in {name}")
                    if key in ("#str_91200095", "#str_91200097", "#str_91200099"):
                        lines = value.splitlines()
                        count = 2 if key == "#str_91200097" else 5
                        if len(lines) != count or not all(line.strip() for line in lines):
                            raise ValueError(f"Invalid inventory layout for {key} in {name}")
                    found[key] = name
            if expected - found.keys():
                raise ValueError(f"{language} missing {sorted(expected - found.keys())}")
    print(len(languages), "languages x", len(expected), "Classic and objective keys without fallback")


def check(game):
    check_languages(game)
    check_media(game)


def check_moves(game):
    moves = (game / "def/jk3_moves.def").read_text(encoding="utf8")
    keys = re.findall(r'"(#str_\d+)"', moves)
    if keys != [f"#str_{91200400 + i}" for i in range(99)]:
        raise ValueError("Check Academy Moves localization identifiers")
    cues = (game / "sound/jk3_moves.sndshd").read_text(encoding="utf8")
    samples = re.findall(r"^sound/[^\n]+\.wav$", cues, re.M)
    if len(set(samples)) != 10 or not all((game / path).is_file() for path in samples):
        raise ValueError("Check Academy Moves cue dependencies")
    if not (game / "textures/jk3/classic/datapad2.jpg").is_file():
        raise ValueError("Missing Academy Moves background")
    with zipfile.ZipFile(game / "jkx.pk4") as package:
        for path in (ROOT / "content/jkx/strings").glob("*_jkx.lang"):
            language = path.name.removesuffix("_jkx.lang")
            if language in ("english", "french", "german", "spanish"):
                table = (game / f"strings/{language}_jk3_moves.lang").read_text(encoding="utf8")
            else:
                table = package.read(f"strings/{language}_jkx_classic.lang").decode("utf8")
            entries = re.findall(r'^\s*"(#str_912004\d\d)"[ \t]+(".*")', table, re.M)
            if sorted(key for key, _ in entries) != keys or not all(json.loads(value).strip() for _, value in entries):
                raise ValueError(f"{language} Moves")


def check_media(game):
    check_moves(game)
    source = (game / "def/jk3_classic.def").read_text(encoding="utf8")
    rects = re.findall(r'^"(\w+)" "(-?\d+ -?\d+ -?\d+ -?\d+)"$', source, re.M)
    if len(rects) != 25 or dict(rects).get("righthud") != "640 368 -112 112":
        raise ValueError("Check signed Academy frame and gauge coordinates")
    keys = re.findall(r'"(#str_\d+)"', source)
    if len(keys) != 102 or len(set(keys)) != len(keys):
        raise ValueError("Expected distinct Academy menu keys")
    holdables = (game / "def/jk3_holdables.def").read_text(encoding="utf8")
    labels = dict(re.findall(r'^"(ITEM_\w+)" "(#str_\d+)"$', holdables, re.M))
    if (set(labels) != {"ITEM_SHIELD", "ITEM_MEDPAC_BIG", "ITEM_EWEB_HOLDABLE", "ITEM_CLOAK", "ITEM_MEDPAC"}
            or len(set(labels.values())) != 5 or set(keys).intersection(labels.values())):
        raise ValueError("Check Academy holdable localization identifiers")
    for language in ("english", "french", "german", "spanish"):
        table = (game / f"strings/{language}_jk3_classic.lang").read_text(encoding="utf8")
        entries = re.findall(r'^"(#str_\d+)" (".*")$', table, re.M)
        if sorted(key for key, _ in entries) != sorted(keys) or not all(json.loads(value) for _, value in entries):
            raise ValueError(language)
        table = (game / f"strings/{language}_jk3_holdables.lang").read_text(encoding="utf8")
        entries = re.findall(r'^"(#str_\d+)" (".*")$', table, re.M)
        if sorted(key for key, _ in entries) != sorted(labels.values()) or not all(json.loads(value) for _, value in entries):
            raise ValueError(f"{language} holdables")
        table = (game / f"strings/{language}_jk3_selector.lang").read_text(encoding="utf8")
        entries = re.findall(r'^\s*"(#str_\d+)"[ \t]+(".*")$', table, re.M)
        if sorted(key for key, _ in entries) != [f"#str_{91200300 + i}" for i in range(15)] or not all(
                json.loads(value) for _, value in entries):
            raise ValueError(f"{language} Force selector")
    materials = (game / "materials/jk3/classic.mtr").read_text(encoding="utf8")
    media = re.findall(r'^"mtr_hud\d+" "([^"]+)"', source, re.M)
    declared = re.findall(r"^jk3/classic/\w+", materials, re.M)
    paths = re.findall(r"^map (textures/\S+)", materials, re.M)
    icons = {"jk3/classic/i_icon_" + name for name in ("seeker", "shieldwall", "big_bacta", "eweb", "cloak")}
    powers = ("lt_heal", "speed", "push", "pull", "lt_telepathy", "dk_grip", "dk_l1", "dk_rage",
              "lt_protect", "lt_absorb", "lt_healother", "dk_forceother", "dk_drain", "sight")
    icons.update("jk3/classic/f_icon_" + name for name in powers)
    outcast = game / "materials/jk2/force_stars.mtr"
    for title in ("jk2", "jk3"):
        if (game / f"def/{title}mp_roster.def").is_file():
            net = (game / f"materials/{title}/disconnect.mtr").read_text(encoding="ascii")
            images = re.findall(r"^map (\S+)$", net, re.M)
            if not net.startswith(f"{title}/classic/net\n") or len(images) != 1 or not (game / images[0]).is_file():
                raise ValueError(f"Check {title} connection icon")
    if outcast.is_file() and sorted(re.findall(r"^jk2/classic/f_icon_(\w+)", outcast.read_text(encoding="utf8"), re.M)) != sorted(powers):
        raise ValueError("Check Outcast arena Force selector icons")
    if not icons.issubset(declared) or len(set(declared)) != 105 or sorted(media) != sorted(declared) or len(paths) != len(media):
        raise ValueError("Check Academy material registration and preload list")
    for path in paths:
        if not (game / path).is_file():
            raise FileNotFoundError(path)
    print("Academy Classic assets verified", len(rects), "rectangles,", len(keys), "keys per language,",
          len(media), "materials,", sum(p.startswith("textures/jkx/") for p in paths), "shared images")


if __name__ == "__main__":
    check(Path(__file__).resolve().parents[2] / ".install/jkx")
