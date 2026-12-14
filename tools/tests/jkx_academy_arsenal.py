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


if __name__ == "__main__":
    check(Path(__file__).resolve().parents[2] / ".install/jkx/def/jk3_arsenal_data.def")
