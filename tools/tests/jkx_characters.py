"""Verify installed Academy character declarations and opt-in live family swaps."""
import argparse
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run

FAMILIES = {"tf": (8, 7, 5), "hm": (5, 8, 5), "hf": (3, 7, 5),
            "kdm": (3, 7, 5), "rm": (3, 7, 5), "zf": (3, 7, 5)}


def inventory():
    game = RUNTIME / "jkx"
    joints = None
    for family, counts in FAMILIES.items():
        name = f"jedi_{family}"
        mesh = (game / f"models/jk3/{name}.md5mesh").read_text()
        rig = re.findall(r'^"(\w+)" (-?\d+) \(', mesh, re.M)
        if joints is None:
            joints = rig
        assert rig == joints and len(joints) == 54, name
        definition = (game / f"def/jk3_character_{name}.def").read_text()
        for role in (name, f"cin_{name}"):
            assert f"model {role}_model\n" in definition
        for clip in re.findall(r'anim \S+ "([^"]+)"', definition):
            assert (game / clip).is_file(), clip
        assert '"ik_numLegs" "2"' in definition
        assert ('"voice" "jaden_fmle"' if family.endswith("f") else '"voice" "jaden_male"') in definition
        skins = (game / f"skins/jk3/{name}.skin").read_text()
        parts = re.findall(rf"skin jk3/{name}/(head_\w+)_(torso_\w+)_(lower_\w+)\n", skins)
        assert tuple(len(set(group)) for group in zip(*parts)) == counts, name
        assert len(parts) == len(set(parts)) == counts[0] * counts[1] * counts[2]
        slots = set(re.findall(r'shader "([^"]+)"', mesh))
        assert slots and slots == set(re.findall(r"^(\S+/surface_\d+) ", skins, re.M)), name
        for material in set(re.findall(r"textures/jk3/(\w+)/material", skins)):
            assert (game / f"materials/jk3/{material}.mtr").is_file(), material
        print(name, len(parts), len(slots))
        yield name, parts[-1]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path)
    args = parser.parse_args()
    cases = list(inventory())
    if not args.q4:
        return
    commands = ["com_skipLoadingContinue 1", "developer 1", "devmap jk3/yavin1b", "waitMsec 9500",
                "god", "notarget", "pm_thirdPerson 1", "testMission player1"]
    for model, parts in cases:
        commands += ["playerModel " + " ".join((model, *parts)), "playerTint 100 180 230", "wait 30",
                     "testMission player1", "playerModel", "playerTint"]
    commands += ["playerModel jedi_tf invalid torso_a1 lower_a1", "playerModel",
                 "saveGame character_swap", "wait 30", "set g_char_model jedi_hm",
                 "loadGame character_swap", "wait 60", "echo CHECK_RESTORED",
                 "testMission player1", "playerModel", "playerTint", "echo CHARACTERS_DONE", "quit"]
    (PROFILE / "character-test-process.log").unlink(missing_ok=True)
    cfg = PROFILE / "jkx/configs/check_character.cfg"
    with cfg.open("x", encoding="ascii") as script:
        script.write("\n".join(commands) + "\n")
    try:
        log = native_run(RUNTIME / "openQ4-client_x64.exe", RUNTIME, args.q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", "character-test",
                         ["+exec", "configs/" + cfg.name], 240, visible=True)
    finally:
        cfg.unlink()
    assert "CHARACTERS_DONE" in log and "ERROR:" not in log
    for model, parts in cases:
        assert f"effective=jk3 model={model}_model" in log, model
        assert f"jk3/{model}/" + "_".join(parts) in log
    assert "Invalid Academy character" in log
    restored = log.split("CHECK_RESTORED")[-1]
    assert "model=jedi_zf_model" in restored and "playerTint 100 180 230" in restored
    assert "playerModel jedi_zf " + " ".join(cases[-1][1]) in restored
    assert "unknown NPC voice profile 'jaden" not in log and "unknown general material parameter 'nodraw'" not in log


if __name__ == "__main__":
    main()
