# Copyright (C) 2026 JKX
"""Check native campaign declarations after convert_yavin.py arsenal."""
import argparse
from pathlib import Path
import re


def check_callbacks(records, title):
    bryar = ("bryar", "BryarProjectileThink")
    bryar_alt = ("bryar_alt", "BryarAltProjectileThink")
    bowcaster = ("bowcaster", "BowcasterProjectileThink")
    repeater_alt = ("repeater_alt", "RepeaterAltProjectileThink")
    emplaced = ("emplaced", "EmplacedProjectileThink")
    walker = ("atstmain", "ATSTMainProjectileThink")
    expected = {
        "bryar_pistol": (bryar, bryar_alt),
        "blaster_pistol": (bryar, bryar_alt),
        "bot_laser": (bryar, None),
        "blaster": (("blaster", "BlasterProjectileThink"), ("blaster_alt", "BlasterAltFireThink")),
        "bowcaster": (bowcaster, bowcaster),
        "repeater": (("repeater", "RepeaterProjectileThink"), repeater_alt),
        "demp2": (("demp2", "DEMP2_ProjectileThink"), ("demp2_alt", "DEMP2_AltProjectileThink")),
        "flechette": (("flechette", "FlechetteProjectileThink"), ("flechette_alt", "FlechetteAltProjectileThink")),
        "rocket_launcher": (("rocket", "RocketProjectileThink"), ("rocket_alt", "RocketAltProjectileThink")),
        "emplaced_gun": (emplaced, emplaced),
        "atst_main": (walker, walker),
        "atst_side": (("atst_side_main", "ATSTSideMainProjectileThink"), ("atst_side_alt", "ATSTSideAltProjectileThink")),
        "tie_fighter": (emplaced, emplaced),
        "rapid_fire_conc": (emplaced, repeater_alt),
        "turret": (("turret", "TurretProjectileThink"), None),
    }
    if title == "jk3":
        tusken = ("tusk_shot", "TuskenShotProjectileThink")
        expected.update({
            "concussion": (("conc", "ConcProjectileThink"), None),
            "jawa": (bryar, bryar_alt),
            "tusken_rifle": (tusken, tusken),
            "noghri_stick": (("noghri_shot", "NoghriShotProjectileThink"), None),
        })
    missing = {"wp_" + weapon for weapon in expected} - records.keys()
    if missing:
        raise ValueError((title, "missing missile weapons", sorted(missing)))
    for key, fields in records.items():
        if not key.startswith("wp_"):
            continue
        for prefix, pair in zip(("", "alt"), expected.get(key[3:], (None, None)), strict=True):
            actual = fields.get(prefix + "missilefuncname"), fields.get(prefix + "missilecallback")
            wanted = (pair[0] + "_func", "FX_" + pair[1]) if pair else (None, None)
            if actual != wanted:
                raise ValueError((title, key, prefix, actual, wanted))


def check_damage(records, title):
    keys = ("damage", "altdamage", "splashdamage", "splashradius", "altsplashdamage", "altsplashradius")
    expected = {
        "none": (0, 0), "saber": (0, 0), "melee": (0, 0), "turret": (0, 0),
        "bryar_pistol": (14, 14), "blaster_pistol": (14, 14), "bot_laser": (14, 14),
        "blaster": (20, 20), "disruptor": (14, 12), "bowcaster": (45, 45),
        "repeater": (8, 60, 0, 0, 60, 128),
        "demp2": (15, 15, 0, 0, 15, 256),
        "flechette": (15, 20, 0, 0, 20, 128),
        "rocket_launcher": (100, 100, 100, 160, 100, 160),
        "thermal": (100, 100, 90, 128, 90, 128),
        "trip_mine": (150, 150, 90, 256, 90, 256),
        "det_pack": (100, 100, 200, 200, 200, 128),
        "stun_baton": (22, 22), "emplaced_gun": (150, 150), "tie_fighter": (150, 150),
        "rapid_fire_conc": (150, 0), "atst_main": (25, 25), "atst_side": (75, 130, 10, 16, 130, 200),
    }
    if title == "jk3":
        expected.update({
            "concussion": (150, 225, 50, 300, 0, 0), "jawa": (14, 14),
            "tusken_rifle": (0, 0), "tusken_staff": (0, 0), "scepter": (0, 0), "noghri_stick": (0, 0),
        })
    for weapon, values in expected.items():
        fields = records.get("wp_" + weapon, {})
        wanted = values + (0,) * (len(keys) - len(values))
        actual = tuple(fields.get(key) for key in keys)
        if actual != tuple(map(str, wanted)):
            raise ValueError((title, weapon, "damage defaults", actual, wanted))
    for name, fields in records.items():
        if not name.startswith("wp_") and any(key in fields for key in keys):
            raise ValueError((title, name, "non-weapon damage fields"))


def check(path, title="jk3"):
    blocks = re.findall(rf"^entityDef {title}_data_(\w+) \{{\n([^}}]*)\}}", path.read_text(encoding="utf-8"), re.M)
    records = {key: dict(re.findall(r'"source_(\w+)" "([^"]*)"', body)) for key, body in blocks}
    if len(blocks) != len(records):
        raise ValueError(f"Duplicate {title} record")
    check_callbacks(records, title)
    check_damage(records, title)
    fields = re.findall(r'"([^"]+)" "([^"]+)"', dict(blocks)["item_index"])
    index = {name.lower(): value for name, value in fields}
    expected_index = {}
    for key, row in records.items():
        if not key.startswith("itm_"):
            continue
        expected_index["class_" + row["classname"].lower()] = key
        tag = (row["type"] + "_" + row["tag"]).lower()
        if tag in expected_index:
            if title != "jk3" or tag != "it_health_itm_medpak_pickup":
                raise ValueError(f"Unexpected duplicate tag {tag}")
            # FindItem returns the class, FindItemFor* takes the first ordinal.
            expected_index[tag] = "itm_bacta_pickup"
        else:
            expected_index[tag] = key
    if len(index) != len(fields) or index != expected_index:
        raise ValueError((title, "item index mismatch", expected_index.items() ^ index.items()))
    print("item lookup keys", len(index))
    counts = (23, 10, 53) if title == "jk2" else (29, 10, 59)
    for group, expected in zip(("wp_", "ammo_", "itm_"), counts, strict=True):
        total = sum(name.startswith(group) for name in records)
        if total != expected:
            raise ValueError((group, total, expected))
        print(group, total)
    for key, fields in records.items():
        if key.startswith("itm_"):
            lower = tuple(map(int, fields["min"].split()))
            upper = tuple(map(int, fields["max"].split()))
            if len(lower) != 3 or len(upper) != 3 or any(a > b for a, b in zip(lower, upper, strict=True)):
                raise ValueError((key, lower, upper))
            if not fields["pickupsound"]:
                raise ValueError(f"{key} lost its pickup sound")
        for field in ("missilelightcolor", "altmissilelightcolor"):
            if field in fields and len(tuple(map(float, fields[field].split()))) != 3:
                raise ValueError((key, field, fields[field]))
    if title == "jk2":
        for key, expected in (("blaster", 300), ("powercell", 300), ("metal_bolts", 400),
                              ("rockets", 10), ("thermal", 10), ("tripmine", 5), ("detpack", 5)):
            if int(records["ammo_" + key]["ammomax"]) != expected:
                raise ValueError(f"Incorrect Outcast reserve for {key}")
        for key, expected in (("bryar_pistol", (1, 1, 400, 400)), ("blaster_pistol", (2, 2, 400, 400)),
                              ("det_pack", (1, 0, 800, 400)), ("blaster", (1, 2, 350, 150))):
            fields = records["wp_" + key]
            actual = tuple(int(fields[k]) for k in ("energypershot", "altenergypershot", "firetime", "altfiretime"))
            if actual != expected:
                raise ValueError((key, actual, expected))
        if records["ammo_none"]["ammotype"] != "AMMO_NONE" or "wp_concussion" in records:
            raise ValueError("Invalid Outcast table identity")
        turret = records["wp_turret"]
        if turret["authored_ammotype"] != "6" or turret["ammotype"] != "0":
            raise ValueError("Outcast's trailing AMMOTYPE did not override the active weapon")
        return
    for record, field, expected in (
        ("wp_turret", "ammotype", "6"),
        ("ammo_none", "ammomax", "0"),
        ("wp_blaster_pistol", "weaponclass", "weapon_blaster_pistol"),
        ("wp_bryar_pistol", "weaponclass", "weapon_bryar_pistol"),
        ("wp_concussion", "energypershot", "40"),
        ("wp_concussion", "altenergypershot", "50"),
        ("wp_tusken_rifle", "firetime", "600"),
        ("wp_det_pack", "altenergypershot", "0"),
        ("wp_bryar_pistol", "range", "8192"),
        ("wp_blaster", "altrange", "8192"),
        ("wp_concussion", "missilelightcolor", "0.75 0.25 1.0"),
        ("itm_saber_pickup", "min", "-16 -16 -8"),
        ("itm_blaster_pistol_pickup", "min", "-10 -10 -2"),
        ("itm_blaster_pistol_pickup", "max", "10 10 12"),
        ("itm_blaster_pistol_pickup", "pickupsound", "sound/weapons/w_pkup.wav"),
        ("ammo_rockets", "ammomax", "10"),
        ("itm_bacta_pickup", "count", "25"),
        ("itm_seeker_pickup", "tag", "INV_SEEKER"),
    ):
        actual = records[record][field]
        if actual != expected:
            raise ValueError((record, field, actual, expected))


def check_views(game):
    for name, sign in (("academy_tusken_staff", -1), ("academy_noghri_stick", 1)):
        definition = (game / "def" / (name + ".def")).read_text()
        axis = [float(v) for v in re.search(r'"contact_axis" "([^"]+)"', definition)[1].split()]
        if len(axis) != 3 or sign * axis[0] < 0.99 or definition.count('"contact_origin"') != 1:
            raise ValueError((name, axis))
        if not (game / "models/jk3" / (name + ".md5mesh")).is_file():
            raise ValueError(name)
        print(name, axis)
    for weapon in ("pistol", "concussion"):
        name = f"jk3_{weapon}_view"
        definition = (game / "def" / (name + ".def")).read_text()
        mesh = (game / "models/jk3" / (name + ".md5mesh")).read_text()
        if '"tag_flash" 1 ' not in mesh or ('"tag_barrel"' in mesh) != (weapon == "concussion"):
            raise ValueError(f"{name} attachment hierarchy")
        for clip, frames in (("idle", 1), ("fire", 6), ("putaway", 5), ("raise", 4), ("altfire", 6)):
            path = re.search(rf"^anim {clip} (.+)$", definition, re.M)[1]
            if f"numFrames {frames}\n" not in (game / path).read_text():
                raise ValueError((name, clip, path))
        print(name, "muzzle and five animation bindings")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--title", choices=("jk2", "jk3"), default="jk3")
    title = parser.parse_args().title
    game = Path(__file__).resolve().parents[2] / ".install/jkx"
    if title == "jk3":
        check_views(game)
    check(game / "def" / f"{title}_arsenal_data.def", title)
