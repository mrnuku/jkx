"""Compare the SDK move table with Outcast SP and resolve its clips on staged duelists."""
import argparse
from pathlib import Path
import re


def uncomment(text):
    return re.sub(r"/\*.*?\*/|//[^\n]*", "", text, flags=re.S)


def rows(text):
    return [[part.strip() for part in row.split(",")]
            for row in re.findall(r'\{\s*("[^"]+"[^{}]+)\}', text)]


def audit(root, retail, mod):
    source = uncomment((retail / "bg_panimate.cpp").read_text())
    header = uncomment((retail / "wp_saber.h").read_text())
    data = uncomment((root / "src/game/jkx/weapon/SaberMoveData.cpp").read_text())
    sdk = uncomment((root / "src/game/jkx/weapon/SaberMoveData.h").read_text())
    def identities(text):
        return re.findall(r"\bLS_\w+", text[text.index("LS_NONE"):text.index("LS_MOVE_MAX")])
    names = identities(header)
    assert names == identities(sdk), "Move identity or order changed"
    expected = rows(source.split("saberMoveData[LS_MOVE_MAX]", 1)[1].split("};", 1)[0])
    actual = rows(data.split("transitionMove", 1)[0])
    assert len(expected) == len(actual) == len(names)
    for name, row, converted in zip(names, expected, actual):
        row[1] = '"' + row[1] + '"'
        row[2:4] = [value.replace("Q_", "SABER_") for value in row[2:4]]
        assert row == converted, (name, row, converted)
    def transitions(text):
        return re.findall(r"\bLS_\w+", text.split("transitionMove", 1)[1].split("};", 1)[0])
    assert len(transitions(data)) == 64 and transitions(source) == transitions(data)
    print(f"{len(names)} move IDs and complete rows, 64 quadrant transitions match retail")
    movement = uncomment((retail / "bg_pmove.cpp").read_text())
    offense = uncomment((root / "src/game/jkx/weapon/SaberOffense.h").read_text())
    for rule, reference, converted in (("PM_SpinningSaberAnim", movement, "SpinningSaberPose"),
                                       ("PM_InSpecialJump", movement, "SaberSweepUsesArc"),
                                       ("PM_SaberInSpecialAttack", source, "SpecialAttackClip")):
        body = re.search(rf"qboolean {rule}\([^;{{}}]*\)\s*\{{(.*?)return qfalse;", reference, re.S)[1]
        expected_clips = set(re.findall(r"case (BOTH_\w+):", body))
        converted_body = offense.split("inline bool " + converted + "(", 1)[1].split("return false;", 1)[0]
        actual_clips = set(re.findall(r'"(BOTH_\w+)"', converted_body))
        assert expected_clips and expected_clips == actual_clips, (rule, expected_clips ^ actual_clips)
        print(f"{rule}: all {len(actual_clips)} torso clips match retail")
    definitions = [mod / "def/kyle_presentation.def"]
    definitions.extend(path for path in sorted((mod / "def").glob("*.def"))
                       if '"spawnclass" "jkxJedi"' in path.read_text(errors="replace"))
    for path in definitions:
        definition = path.read_text()
        mesh = re.search(r"^mesh (.+)$", definition, re.M)[1]
        library = mod / (mod / mesh).with_suffix(".q3anims").read_text().strip().strip('"')
        clips = {name.upper(): asset for name, asset in re.findall(r'^clip "([^"]+)" "([^"]+)"', library.read_text(), re.M)}
        missing = set()
        checked = set()
        for style in range(1, 6):
            for i, row in enumerate(expected):
                clip = row[1].strip('"')
                if names.index("LS_A_TL2BR") <= i <= names.index("LS_A_T2B") or names.index("LS_S_TL2BR") <= i <= names.index("LS_D1_B_"):
                    clip = clip[:6] + str(style) + clip[7:]
                if clip not in clips or not (mod / clips[clip]).is_file():
                    missing.add(clip)
                checked.add(clip)
        assert not missing, (path.name, sorted(missing))
        print(f"{path.stem}: {len(checked)} distinct move clips resolve")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    root = Path(__file__).resolve().parents[2]
    parser.add_argument("--retail", type=Path, default=root / "references/OpenJK/codeJK2/game")
    parser.add_argument("--mod", type=Path, default=root / ".install/jkx")
    args = parser.parse_args()
    audit(root, args.retail, args.mod)
