"""Check native campaign declarations after convert_yavin.py arsenal."""
from pathlib import Path
import re


def check(path):
    blocks = re.findall(r"^entityDef jk3_data_(\w+) \{\n([^}]*)\}", path.read_text(encoding="utf-8"), re.M)
    records = {key: dict(re.findall(r'"source_(\w+)" "([^"]*)"', body)) for key, body in blocks}
    if len(blocks) != len(records):
        raise ValueError("Duplicate Academy record")
    for group, expected in (("wp_", 29), ("ammo_", 10), ("itm_", 59)):
        total = sum(name.startswith(group) for name in records)
        if total != expected:
            raise ValueError((group, total, expected))
        print(group, total)
    for record, field, expected in (
        ("wp_blaster_pistol", "weaponclass", "weapon_blaster_pistol"),
        ("wp_bryar_pistol", "weaponclass", "weapon_bryar_pistol"),
        ("wp_concussion", "energypershot", "40"),
        ("wp_concussion", "altenergypershot", "50"),
        ("wp_tusken_rifle", "firetime", "600"),
        ("wp_det_pack", "altenergypershot", "0"),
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
    check_views(Path(__file__).resolve().parents[2] / ".install/jkx")
    check(Path(__file__).resolve().parents[2] / ".install/jkx/def/jk3_arsenal_data.def")
