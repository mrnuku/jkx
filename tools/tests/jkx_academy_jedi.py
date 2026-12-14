"""Verify the native Academy combat roster in the shared staged runtime."""
from pathlib import Path
import re


def roster():
    game = Path(__file__).resolve().parents[2] / ".install/jkx"
    defs = game / "def"
    profiles = (defs / "jk3_academy_reborn.def").read_text() + (defs / "jk3_duelists.def").read_text()
    sabers = set(re.findall(r"entityDef jk3_saber_(\w+)", (defs / "jk3_sabers.def").read_text()))
    actors = {}
    models = set()
    for name, body in re.findall(r"entityDef academy_(\w+)\s*\{([^}]*)\}", profiles):
        fields = dict(re.findall(r'"([^"]+)" "([^"]*)"', body))
        assert name not in actors and fields["npc_type"] == name
        assert fields["inherit"] == "humanoid_death" and fields["title"] == "jk3"
        assert fields["spawnclass"] == "jkxJedi"
        for key in ("saber", "saber2"):
            if key in fields:
                assert fields[key] in sabers
        if "saber" in fields:
            assert int(fields["saberStylesKnown"]) & (1 << int(fields["saber_style"]))
        model = fields["model"].removesuffix("_model")
        decl = (defs / f"jk3_{model}.def").read_text()
        assert "anim ik_pose " in decl and "anim BOTH_FORCE_RAGE " in decl
        assert (game / f"models/jk3/{model}.md5mesh").is_file()
        models.add(model)
        actors[name] = fields
    assert len(actors) == 40 and len(models) == 18
    assert actors["alora"]["npc_class"] == "reborn" and actors["alora_dual"]["npc_class"] == "alora"
    assert actors["reborn_dual"]["saber2"] == "reborn"
    assert actors["reborn_staff"]["saber_style"] == "7"
    assert actors["cultist_saber_all"]["saberStylesKnown"] == "14"
    assert actors["cultist_destroyer"]["npc_weapon"] == "wp_melee"
    print(len(actors), "Academy Jedi profiles,", len(models), "model and skin bindings")


if __name__ == "__main__":
    roster()
