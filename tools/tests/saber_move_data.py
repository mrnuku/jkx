# Copyright (C) 2026 JKX
"""Compare the SDK move table with Outcast SP and resolve its clips on staged duelists."""
import argparse
from pathlib import Path
import re


def uncomment(text):
    return re.sub(r"/\*.*?\*/|//[^\n]*", "", text, flags=re.S)


def rows(text):
    return [[part.strip() for part in row.split(",")]
            for row in re.findall(r'\{\s*("[^"]+"[^{}]+)\}', text)]


def check_lock_entries(root, retail, moves):
    reference = uncomment((retail / "wp_saber.cpp").read_text())
    selection = reference.split("qboolean WP_SabersCheckLock( ", 1)[1].split("\n}", 1)[0]
    setup = reference.split("qboolean WP_SabersCheckLock2( ", 1)[1].split("\n}", 1)[0]
    modes = {mode: (attack, defend, float(fraction)) for mode, attack, defend, fraction in
             re.findall(r"case (LOCK_\w+):\s*attAnim = (\w+);\s*defAnim = (\w+);\s*attStart = ([.\d]+)f;", setup)}
    branches = re.findall(r"if \( (ent[12])->client->ps.torsoAnim == (BOTH_A1_\w+)([^)]*)\)\s*\{\s*(?:\{\s*)?"
                          r"return WP_SabersCheckLock2\( (ent[12]), (ent[12]), (LOCK_\w+) \);", selection)
    assert len(branches) == 14 and len(modes) == 7
    folder = root / "src/game/jkx/weapon"
    controller = uncomment((folder / "SaberMoveController.cpp").read_text())
    lock = uncomment((folder / "SaberLock.h").read_text())
    lead_rule = lock.split("LockLeadCut(", 1)[1].split("\n}", 1)[0]
    priority = re.findall(r"LS_A_\w+", lead_rule.split("priority[] = {", 1)[1].split("}", 1)[0])
    cut_rules = lock.split("inline saberLockPose_t LockForCut(", 1)[1].split("default:", 1)[0]
    keys = re.findall(r"LOCK_\w+", lock.split("enum saberLockPose_t {", 1)[1].split("};", 1)[0])
    clips = re.findall(r'"([^"]*)"', lock.split("inline const char *LockClip(", 1)[1].split("};", 1)[0])
    clip = dict(zip(keys, clips, strict=True))
    pairs = re.findall(r"case (LOCK_\w+):\s*return (LOCK_\w+);", lock.split("LockPair(", 1)[1].split("default:", 1)[0])
    poses = {first: (clip[first], clip[second]) for first, second in pairs}
    dispatch = " ".join(controller.split("void jkxSaberMoveController::ResolveContacts(", 1)[1].split())
    for assignment in ("&first = attackA ? *attacker : *defender;", "&second = attackA ? *defender : *attacker;",
                       "lead = gameLocal.isMultiplayer ? DuelLockLead( firstCut, secondCut ) : LockLeadCut( firstCut, secondCut );",
                       "bool firstLeads = lead == firstCut;",
                       "firstLeads ? BeginSaberLock( first, second, lead ) : BeginSaberLock( second, first, lead )"):
        assert assignment in dispatch, f"Incorrect lock initiator dispatch: {assignment}"
    for actor in ("first", "second"):
        assert f"{actor}Cut = LockCutForPose( {actor}.GetAnimator( )" in dispatch
    start = {move: (*poses[pose], float(fraction or "0.5")) for move, fraction, pose in
             re.findall(r"case (LS_A_\w+):\s*(?:fraction = ([.\d]+)f;\s*)?return (LOCK_\w+);", cut_rules)}
    assert "fraction = 0.5f;" in cut_rules and len(priority) == len(start) == 7
    for index, (actor, first_clip, rest, initiator, peer, mode) in enumerate(branches):
        move = priority[index // 2]
        assert actor == initiator == ("ent2" if index % 2 else "ent1") and initiator != peer
        assert moves[move] == first_clip and start[move] == modes[mode], (move, mode)
        assert re.findall(r"(ent[12])->client->ps.torsoAnim == (BOTH_A\d_\w+)", rest) == [
            (actor, first_clip.replace("A1_", f"A{style}_")) for style in range(2, 6)]
    print("Seven lock entry cuts match retail priority, initiator, poses and starting fraction across five styles")



def academy_rows(root):
    folder = root / "references/OpenJK/code/game"
    header = uncomment((folder / "wp_saber.h").read_text())
    end = header.index("LS_MOVE_MAX")
    names = re.findall(r"\bLS_\w+", header[header.rindex("LS_NONE", 0, end):end])
    source = uncomment((folder / "bg_panimate.cpp").read_text())
    data = rows(source.split("saberMoveData[LS_MOVE_MAX]", 1)[1].split("};", 1)[0])
    assert len(set(names)) == len(data) == 162
    return dict(zip(names, data, strict=True)), source


def audit(root, retail, mod):
    source = uncomment((retail / "bg_panimate.cpp").read_text())
    header = uncomment((retail / "wp_saber.h").read_text())
    data = uncomment((root / "src/game/jkx/weapon/SaberMoveData.cpp").read_text())
    sdk = uncomment((root / "src/game/jkx/weapon/SaberMoveData.h").read_text())
    def identities(text):
        return re.findall(r"\bLS_\w+", text[text.index("LS_NONE"):text.index("LS_MOVE_MAX")])
    names = identities(header)
    extensions = ["LS_JUMPATTACK_CART_LEFT", "LS_JUMPATTACK_ARIAL_RIGHT", "LS_LEAP_ATTACK"]
    academy_data, academy_source = academy_rows(root)
    extensions += [m for m in academy_data if m not in names + extensions]
    assert names + extensions == identities(sdk), "Move identity or order changed"
    expected = rows(source.split("saberMoveData[LS_MOVE_MAX]", 1)[1].split("};", 1)[0])
    actual = rows(data.split("transitionMove", 1)[0])
    for name, converted in zip(extensions, actual[len(names):], strict=True):
        row = academy_data[name].copy()
        row[1] = '"' + row[1] + '"'
        row[2:4] = [value.replace("Q_", "SABER_") for value in row[2:4]]
        assert row == converted, (name, row, converted)
    actual = actual[:len(names)]
    assert len(expected) == len(actual) == len(names)
    for name, row, converted in zip(names, expected, actual):
        row[1] = '"' + row[1] + '"'
        row[2:4] = [value.replace("Q_", "SABER_") for value in row[2:4]]
        assert row == converted, (name, row, converted)
    def transitions(text):
        return re.findall(r"\bLS_\w+", text.split("transitionMove", 1)[1].split("};", 1)[0])
    assert len(transitions(data)) == 64 and transitions(source) == transitions(data)
    academy_data, academy_source = academy_rows(root)
    assert transitions(academy_source) == transitions(source)
    for move, row in zip(names, expected, strict=True):
        reference = academy_data[move].copy()
        reference[1] = '"' + reference[1] + '"'
        reference[2:4] = [value.replace("Q_", "SABER_") for value in reference[2:4]]
        assert reference == row, move
    required = {row[1] for row in academy_data.values()}
    for key, row in academy_data.items():
        i = names.index(key) if key in names else -1
        if names.index("LS_A_TL2BR") <= i <= names.index("LS_A_T2B") or names.index("LS_S_TL2BR") <= i <= names.index("LS_D1_B_"):
            required.update(row[1][:6] + str(s) + row[1][7:] for s in range(1, 6))
        if names.index("LS_A_TL2BR") <= i <= names.index("LS_A_T2B") or i >= names.index("LS_S_TL2BR"):
            required.update(row[1].replace("1", str(s)) for s in (6, 7))
    for own in ("S", "DL", "ST"):
        for peer in ("S", "DL", "ST"):
            if own == peer == "S":
                # WP_SabersCheckLock2 uses the original Outcast pair for two single sabers.
                required.update(("BOTH_BF1LOCK", "BOTH_BF2LOCK", "BOTH_CWCIRCLELOCK", "BOTH_CCWCIRCLELOCK"))
                continue
            for direction in ("S", "T"):
                prefix = f"BOTH_LK_{own}_{peer}_{direction}_"
                required.update(prefix + suffix for suffix in ("L_1", "B_1_W", "B_1_L"))
                if own == peer:
                    required.add(prefix + "L_2")
    if (mod / "def/jk3_academy_reborn.def").exists():
        for actor in ["academy_reborn", *("character_jedi_" + family for family in ("tf", "hm", "hf", "zf", "rm", "kdm"))]:
            bindings = dict(re.findall(r'anim (\w+) "([^"]+)"', (mod / f"def/jk3_{actor}.def").read_text()))
            assert not required - bindings.keys(), (actor, required - bindings.keys())
            assert all((mod / bindings[k]).is_file() for k in required)
        print(f"Academy 162 rows, {len(required)} combat clips on all six Jaden families and Reborn")
    print("Academy shares all 118 named Outcast rows and 64 quadrant transitions")
    print(f"{len(names)} move IDs and complete rows, 64 quadrant transitions match retail")
    check_lock_entries(root, retail, {name: row[1].strip('"') for name, row in zip(names, actual)})
    movement = uncomment((retail / "bg_pmove.cpp").read_text())
    offense = uncomment((root / "src/game/jkx/weapon/SaberOffense.h").read_text())
    for rule, reference, converted in (("PM_SpinningSaberAnim", movement, "SpinningSaberAnim"),
                                       ("PM_InSpecialJump", movement, "InSpecialJump"),
                                       ("PM_SaberInSpecialAttack", source, "SaberInSpecialAttack")):
        body = re.search(rf"qboolean {rule}\([^;{{}}]*\)\s*\{{(.*?)return qfalse;", reference, re.S)[1]
        expected_clips = set(re.findall(r"case (BOTH_\w+):", body))
        converted_body = offense.split("inline bool " + converted + "(", 1)[1].split("return false;", 1)[0]
        actual_clips = set(re.findall(r'"(BOTH_\w+)"', converted_body))
        assert expected_clips and expected_clips == actual_clips, (rule, expected_clips ^ actual_clips)
        print(f"{rule}: all {len(actual_clips)} torso clips match retail")
    acrobatic = offense.split("inline bool SpinFlipOrRollPose(", 1)[1].split("\n}", 1)[0]
    expected_legs = set()
    for rule in ("PM_FlippingAnim", "PM_RollingAnim"):
        body = re.search(rf"qboolean {rule}\( int anim \)\s*\{{(.*?)return qfalse;", movement, re.S)[1]
        expected_legs.update(re.findall(r"case (BOTH_\w+):", body))
    assert set(re.findall(r'"(BOTH_\w+)"', acrobatic)) == expected_legs
    assert "SpinningSaberAnim( name )" in acrobatic
    print(f"All {len(expected_legs)} retail flip and roll poses preserve leg animation during resistance")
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
        for pain in ("BOTH_PAIN2", "BOTH_PAIN3"):
            assert pain in clips and (mod / clips[pain]).is_file(), (path.name, pain)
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
