# Copyright (C) 2026 JKX
"""Verify campaign brush damage tags on the actual JKX projectile declarations."""
from pathlib import Path
import re


ROOT = Path(__file__).resolve().parents[2]


def check() -> None:
    # Include the converter output so the PAS override is checked against
    # its real turret parent. Q4 base declarations have no JKX damage tags.
    paths = [ROOT / "content/jkx/def" / f"{stem}.def" for stem in
             ("emplaced", "map_turret", "mount", "portable_sentry", "script_runner")]
    paths.append(ROOT / ".install/jkx/def/base_ceiling_turret.def")
    definitions = {}
    for path in paths:
        source = re.sub(r"//[^\n]*", "", path.read_text(encoding="utf-8"))
        for name, body in re.findall(r"entityDef\s+(\S+)\s*\{([^{}]*)\}", source):
            assert name not in definitions, name
            definitions[name] = dict(re.findall(r'"([^"]+)"\s*"([^"]*)"', body))

    def field(name: str, key: str) -> str:
        seen = set()
        while name in definitions:
            assert name not in seen, name
            seen.add(name)
            if key in definitions[name]:
                return definitions[name][key]
            name = definitions[name].get("inherit")
        return ""

    def damage(name: str, *, heavy=False, saber=False) -> None:
        assert name in definitions, name
        assert (field(name, "filter_heavy") == "1") == heavy, name
        assert (field(name, "filter_saber") == "1") == saber, name

    # Both G_RadiusDamage implementations start a fresh DAMAGE_RADIUS
    # transaction. An AT-ST rocket inherits heavy only on direct contact.
    for shot in ("main", "main_ai", "side", "rocket", "side_ai0", "side_ai1",
                 "side_ai2", "rocket_ai0", "rocket_ai1", "rocket_ai2"):
        projectile = "legacy_shot_" + shot
        damage(field(projectile, "def_damage"), heavy=True)
        if shot.startswith("rocket"):
            damage(field(projectile, "def_splash_damage"))
    for projectile in ("emplaced_round", "map_turret_projectile", "ceiling_turret_projectile"):
        damage(field(projectile, "def_damage"), heavy=True)
    damage("emplaced_damage_npc", heavy=True)
    damage("damage_saber_brush", saber=True)
    for name in ("panel_turret_hit", "emplaced_splash", "ceiling_turret_splash",
                 "map_turret_splash", "map_turret_turbo_splash"):
        damage(name)
    for projectile in ("map_turret_turbo_projectile", "pas_projectile"):
        damage(field(projectile, "def_damage"))


if __name__ == "__main__":
    check()
