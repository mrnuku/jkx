# Copyright (C) 2026 JKX
"""Exercise Academy saber configuration in the existing Yavin profile."""
from time import time_ns

from jkx_academy_force import PROFILE, ROOT, RUNTIME, Path, argparse, native_run, re
from convert_yavin import sound_samples


def check_outcast(q4):
    name = "outcast-saber-config"
    cfg = PROFILE / "jkx/configs/outcast_sabers.cfg"
    commands = ["developer 1", "d_weapon 3", "com_showFPS 1", "com_showLightCount 1",
                "com_skipLoadingContinue 1", "devmap jk2/pit", "notarget", "give all",
                "testWeaponScope weapon_saber", "waitMsec 2000", "saber dual_1", "saberAttackCycle",
                "waitMsec 900", "quit"]
    if cfg.exists():
        raise FileExistsError(cfg)
    try:
        cfg.write_text("\n".join(commands) + "\n", encoding="ascii")
        (PROFILE / (name + "-process.log")).unlink(missing_ok=True)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", name, ["+exec", "configs/" + cfg.name],
                         180, visible=True)
    finally:
        cfg.unlink(missing_ok=True)
    assert "JKX_SABER_PRESENTATION active=1" in log
    assert "Academy saber [" not in log and "SABER_EXTRA" not in log


def check_style_travel(q4):
    cfg = PROFILE / "jkx/configs/academy_style_travel.cfg"
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                "g_fighting_style 2", "g_saber single_1", "g_saber2 none", "devmap jk3/yavin1b", "waitMsec 9500",
                "god", "notarget", "give all", "testWeaponScope weapon_saber", "waitMsec 1800",
                "saber dual_1", "waitMsec 800", "saber single_2", "waitMsec 800",
                # Simulate learning fast and strong after the hilt has already granted staff.
                """script '$player1.setKey("saberStylesKnown", "10")'""", "wait 6", "saberAttackCycle", "waitMsec 800",
                "echo BEFORE_STYLE_EXIT", "saber", 'spawn post_exit name style_exit nextMap "jk3/yavin1b"',
                "wait 6", "trigger style_exit", "waitMsec 9500", "echo AFTER_STYLE_EXIT", "listSpawnArgs player1",
                "saber", "saberAttackCycle", "waitMsec 450", "saberAttackCycle", "waitMsec 450",
                "echo STYLE_EXIT_DONE", "quit"]
    cfg.parent.mkdir(exist_ok=True, parents=True)
    with cfg.open("x", encoding="ascii") as output:
        output.write("\n".join(commands) + "\n")
    try:
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", "academy-style-travel",
                         ["+exec", "configs/" + cfg.name], 240, visible=True, render_api="vulkan")
    finally:
        cfg.unlink(missing_ok=True)
    before, after = log.split("BEFORE_STYLE_EXIT", 1)[1].split("AFTER_STYLE_EXIT", 1)
    assert "STYLE_EXIT_DONE" in after and "Map: jk3/yavin1b" in before
    states = re.compile(r"Academy saber \[single_2\] \[\] blades=1/0 style=(\d+)")
    assert states.findall(before) == ["3"], states.findall(before)
    assert states.findall(after) == ["3", "7", "1"], states.findall(after)
    assert re.search(r'^"sab_stylesKnown"\s+(?:\^7)?"142"$', after, re.M), "Lost staff or learned single styles"
    print("Academy campaign travel retained strong and cycled through learned staff to fast")


def check_recovery(q4):
    cfg = PROFILE / "jkx/configs/academy_recovery.cfg"
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                "d_saberBattleLog 1", "devmap jk3/yavin1b", "waitMsec 5000", "notarget", "give all",
                "pm_thirdPerson 1", "testWeaponScope weapon_saber", "waitMsec 1800",
                "saber single_2 single_3", "waitMsec 1400"]
    for deadline in (0, 90000, 0):
        commands += [f"""script '$player1.setKey("force_rage_recovery", "{deadline}")'""",
                     "wait 3", "echo RECOVERY_SAMPLE", "openq4_testInput 120 attack",
                     "waitMsec 2200", "openq4_testInput 0"]
    commands += ["quit", ""]
    with cfg.open("x", encoding="ascii") as output:
        output.write("\n".join(commands))
    try:
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", "academy-recovery",
                         ["+exec", "configs/" + cfg.name], 180, visible=True, render_api="vulkan")
    finally:
        cfg.unlink()
    samples = log.split("RECOVERY_SAMPLE ")[1:]
    assert len(samples) == 3
    for sample, expected in zip(samples, ("1.000", "0.750", "1.000")):
        rates = re.findall(r"^SABER_BIND actor=player1 .*?clip=BOTH_([SAR])6_\S+ .*?rate=([\d.]+)", sample, re.M)
        print(rates)
        assert rates == [(phase, expected) for phase in "SAR"], rates


def check_preview(q4):
    """Cycle the independent Academy preview while retaining the equipped pair."""
    label = f"academy-preview-{time_ns()}"
    cfg = PROFILE / "jkx/configs" / (label + ".cfg")
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                "g_char_model jedi_hf", "g_char_skin_head head_a1", "g_char_skin_torso torso_a1",
                "g_char_skin_legs lower_a1", "devmap jk3/yavin1b", "waitMsec 9500", "notarget", "give all",
                "pm_thirdPerson 1", "testWeaponScope weapon_saber", "waitMsec 1500",
                "saber single_2 single_3", "waitMsec 500", "echo PREVIEW_BEGIN", "saber"]
    for category in range(1, 6):
        commands.extend([f"g_showSaberPreview {category}", "waitMsec 650",
                         f'screenshot "screenshots/{label}-{category}.png"', "waitMsec 150"])
    commands += ["g_showSaberPreview 0", "waitMsec 500", "saber", "echo PREVIEW_END", "quit"]
    cfg.parent.mkdir(parents=True, exist_ok=True)
    with cfg.open("x") as stream:
        stream.write("\n".join(commands) + "\n")
    try:
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True), PROFILE,
                         ROOT / ".tmp/jkx/runtime-cache", label,
                         ["+set", "in_mouse", "0", "+set", "in_joystick", "0",
                          "+exec", "configs/" + cfg.name], 240, visible=True, render_api="vulkan")
    finally:
        cfg.unlink()
    active = log.split("PREVIEW_BEGIN")[-1].split("PREVIEW_END")[0]
    print(label)
    for category in range(1, 6):
        shot = PROFILE / "jkx/screenshots" / f"{label}-{category}.png"
        assert shot.stat().st_size > 0, shot
    assert active.count("Academy saber [single_2] [single_3]") == 2, label
    previews = re.findall(r"Saber preview (\w+) \[(\w+)\] \[(\w*)\] blades=(\d+) anim=(\w+)", active)
    print(previews)
    assert [(a, b, int(n)) for _, a, b, n, _ in previews] == [
        ("single_2", "", 1)] * 3 + [("single_2", "single_3", 2), ("dual_1", "", 2)]
    assert len({anim for *_, anim in previews}) == 5


def check_wrists(q4):
    """Use a custom loadout because retail Academy ships no wrist .sab."""
    for stem in ("jedi_hf", "academy_reborn"):
        markers = (RUNTIME / f"jkx/def/jk3_sight_{stem}.def").read_text()
        if not all(f"bolt_{side}_wrist_2_0" in markers for side in "rl"):
            raise RuntimeError("Run saber_cut_markers.py --academy --publish-wrists first")
    definition = PROFILE / "jkx/def/wrist_fixture.def"
    cfg = PROFILE / "jkx/configs/wrist_fixture.cfg"
    commands = ["developer 1", "d_weapon 3", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                "g_char_model jedi_hf", "g_char_skin_head head_a1", "g_char_skin_torso torso_a1",
                "g_char_skin_legs lower_a1", "devmap jk3/yavin1b", "waitMsec 9500", "notarget", "give all",
                "pm_thirdPerson 1", "testWeaponScope weapon_saber", "waitMsec 1500", "g_showPresentationPose 1",
                "echo WRIST_BEGIN", "saber wrist_right wrist_left", "saber", "waitMsec 900",
                "openq4_testInput 1200 attack right 127", "waitMsec 1800", "openq4_testInput 0",
                "echo WRIST_END", "saber single_2", "saber", "waitMsec 1000", "quit"]
    definition.parent.mkdir(parents=True, exist_ok=True)
    with definition.open("x") as stream:
        for side, base in (("right", "single_2"), ("left", "single_3")):
            stream.write(f'entityDef jk3_saber_wrist_{side} {{\n"inherit" "jk3_saber_{base}"\n"boltToWrist" "1"\n}}\n')
    try:
        with cfg.open("x") as stream:
            stream.write("\n".join(commands) + "\n")
        try:
            log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True), PROFILE,
                             ROOT / ".tmp/jkx/runtime-cache", f"academy-wrist-{time_ns()}",
                             ["+set", "in_mouse", "0", "+set", "in_joystick", "0",
                              "+exec", "configs/" + cfg.name], 240, visible=True, render_api="vulkan")
        finally:
            cfg.unlink()
    finally:
        definition.unlink()
    active, after = log.split("WRIST_BEGIN")[-1].split("WRIST_END")
    assert "Academy saber [wrist_right] [wrist_left]" in active and "SABER_EXTRA slot=2 blade=1" in active
    assert "Academy saber [single_2] []" in after
    left = re.findall(r"wristFrame \d+ (-?\d+) ([\d.]+) ([\d.]+) ([\d.]+)", active)
    assert len(left) >= 10 and any(row[0] == "127" for row in left), len(left)
    assert re.search(r"bladeFrame \d+ \d+ 127 ", active)
    error = max(float(value) for row in left for value in row[1:3])
    separation = min(float(row[3]) for row in left)
    print(f"{len(left)} left wrist samples, maximum error {error}, minimum hand separation {separation}")
    assert error < 0.1 and separation > 1.0
    for group in (active, after):
        samples = re.findall(r"bladeFrame \d+ \d+ -?\d+ ([\d.]+) ([\d.]+)", group)
        assert len(samples) >= 10, len(samples)
        worst = max(float(value) for pair in samples for value in pair)
        print(f"{len(samples)} hilt and beam samples, maximum error {worst}")
        assert worst < 0.1


def check_saber_assets(game):
    # Hilt fields keep the network cue with a .wav suffix. The shader owns
    # the binding to the retail sample, including the silent null cue.
    bank = game / "sound/jk3_sabers.sndshd"
    bindings = re.findall(r"^(sound/jk3/sab_\w+)\n\{\n(sound/jk3/[\w./-]+\.wav)\n\}$", bank.read_text(), re.M)
    shaders = dict(bindings)
    assert len(shaders) == len(bindings) == 32, bank
    assert list(shaders.values()) == list(sound_samples(bank)), bank
    for sample in shaders.values():
        assert not sample.startswith("sound/jk3/sab_") and (game / sample).is_file(), sample
    text = (game / "def/jk3_sabers.def").read_text()
    entries = dict(re.findall(r"entityDef jk3_saber_(\w+) \{([^}]*)\}", text))
    assert len(entries) == 29 and "yoda" not in entries
    for name, body in entries.items():
        fields = dict(re.findall(r'"([^"]+)" "([^"]*)"', body))
        if name == "empty":
            assert "hilt" not in fields and fields["saberLength"] == "0"
            continue
        model = fields["hilt"].removesuffix("_model")
        assert 1 <= int(fields["numBlades"]) <= 8 and fields["saberColor"], name
        assert float(fields["saberRadius"]) >= 0.25 and float(fields["saberLength"]) >= 4, name
        for cue in ("soundOn", "soundLoop", "soundOff"):
            assert fields[cue].endswith(".wav") and fields[cue][:-4] in shaders, (name, cue, fields[cue])
        assert (game / f"models/jk3/{model}.md5mesh").is_file(), model
        for blade in range(1, int(fields.get("numBlades", "1")) + 1):
            assert len(fields[f"blade{blade}_axis"].split()) == 9
            assert len(fields[f"blade{blade}_origin"].split()) == 3


def run(q4):
    check_saber_assets(RUNTIME / "jkx")
    name = "academy-saber-config"
    cfg = PROFILE / "jkx/configs/academy_sabers.cfg"
    unit = cfg.with_suffix(".script")
    setup = """
void pairTargets() {
    entity leftSide = sys.getEntity("leftSide");
    entity rightSide = sys.getEntity("rightSide");
    $player1.setViewAngles('0 0 0');
    leftSide.setOrigin($player1.getOrigin() + '0 72 8');
    rightSide.setOrigin($player1.getOrigin() - '0 72 -8');
}
void jumpRank() {
    $player1.setKey("force_jump_level","3");
}
void faceCounter() {
    entity other = sys.getEntity("counter");
    $player1.setOrigin(other.getOrigin() - '52 0 -16');
    $player1.setViewAngles('0 0 0');
}
void provokeCounter() {
    entity other = sys.getEntity("counter");
    other.setEnemy($player1);
    other.setKey("saber_active","1");
}
"""
    commands = ["developer 1", "d_weapon 3", "com_showFPS 1", "com_showLightCount 1",
                "com_skipLoadingContinue 1", "d_saberBattleLog 1", "devmap jk3/yavin1b", "waitMsec 10000", "notarget",
                "give all", "pm_thirdPerson 1", "testWeaponScope weapon_saber", "waitMsec 1800",
                "saber single_2 single_3", "saberColor 1 green", "saberColor 2 purple", "waitMsec 1400",
                "testMission call jumpRank configs/" + unit.name, "screenshot sabpair", "openq4_testInput 1280 attack", "waitMsec 2200", "openq4_testInput 0",
                'spawn academy_reborn name leftSide title jk3 team 1 health 500 origin "304 -4770 475" neverDormant 1',
                'spawn academy_reborn name rightSide title jk3 team 1 health 500 origin "304 -4910 475" neverDormant 1',
                "testMission call pairTargets", "waitMsec 160", "openq4_testInput 120 attack left 127",
                "waitMsec 1800", "openq4_testInput 0", "remove leftSide", "remove rightSide", "waitMsec 500",
                "openq4_testInput 250 attack zoom", "waitMsec 4500", "openq4_testInput 0",
                "openq4_testInput 150 jump attack forward 127", "waitMsec 3200", "openq4_testInput 0", "saberAttackCycle", "waitMsec 400", "saber dual_1",
                "saberColor 1 blue orange", "waitMsec 1200", "screenshot sabstaff", "openq4_testInput 1280 attack", "waitMsec 2200", "openq4_testInput 0",
                "openq4_testInput 250 attack zoom", "waitMsec 4500", "openq4_testInput 0",
                "openq4_testInput 150 jump attack forward 127", "waitMsec 3200", "openq4_testInput 0",
                "saberBlade 1 2 0", "waitMsec 400", "saberAttackCycle", "saber yoda",
                "saber", "saber single_2 yoda", "saber", "saber remove", "waitMsec 140",
                "saber dual_1 single_2", "saberColor 1 bad_color orange", "saber", "waitMsec 500", "saveGame sab_config_probe",
                "waitMsec 1200", "saber single_1", "waitMsec 400", "loadGame sab_config_probe",
                "waitMsec 2200", "saber", "waitMsec 400", "ai_debugActions counter",
                'spawn academy_reborn name counter title jk3 team 1 health 500 origin "350 -4843 470" angle 180 neverDormant 1',
                "waitMsec 1400", "testMission call faceCounter",
                "waitMsec 950", "notarget", "testMission call provokeCounter",
                "waitMsec 80", "testHitMaterials player1 saberLock counter", "waitMsec 260",
                "saveGame sab_lock_probe", "waitMsec 800", "loadGame sab_lock_probe",
                "waitMsec 600", "openq4_testInput 120 attack", "waitMsec 10500",
                "openq4_testInput 1000 attack", "waitMsec 1400", "quit"]
    if cfg.exists() or unit.exists():
        raise FileExistsError(cfg)
    try:
        unit.write_text(setup, encoding="ascii")
        cfg.write_text("\n".join(commands) + "\n", encoding="ascii")
        (PROFILE / (name + "-process.log")).unlink(missing_ok=True)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", name, ["+exec", "configs/" + cfg.name],
                         180, visible=True)
    finally:
        cfg.unlink(missing_ok=True)
        unit.unlink(missing_ok=True)
    rows = [line for line in log.splitlines() if "Academy saber [" in line]
    print("\n".join(rows))
    assert "clips=BOTH_LK_ST_S_T_L_1,BOTH_LK_S_ST_T_L_1" in log
    ticks = re.findall(r"SABER_LOCK_TICK t=(\d+) actor=player1 peer=counter frame=(\d+) end=(\d+)", log)
    assert ticks and len(set(ticks)) < len(ticks), "missing restored frame and deadline"
    assert "SABER_UNLOCK " in log and "SABER_LOCK_INTERRUPTED" not in log
    for actor, pair in [("player1", "ST_S"), ("counter", "S_ST")]:
        assert re.search(rf"SABER_POSE .*actor={actor} .*torso=BOTH_LK_{pair}_T_B_1_[WL]", log), actor
    assert re.search(r"SABER_BIND actor=player1 .*clip=BOTH_A6_LR both=1", log)
    for clip in ("BOTH_A6_SABERPROTECT", "BOTH_A7_SOULCAL"):
        costs = re.findall(rf"SABER_KATA clip={clip} power=(\d+) remaining=(\d+)", log)
        assert len(costs) == 1 and int(costs[0][0]) - int(costs[0][1]) == 50, (clip, costs)
    # AnimName() drops numeric suffixes. Check move identity and powered contact too.
    header = (ROOT / "src/game/jkx/weapon/SaberMoveData.h").read_text()
    moves = re.findall(r"^\s*(LS_\w+),", header.split("enum saberMoveName_t {")[1].split("};")[0], re.M)
    hulls = re.findall(r"SABER_JUMP_HULL actor=player1 time=(\d+) min=(\d+) max=(\d+)", log)
    assert hulls and hulls[0][1:] == ("24", "64") and hulls[-1][1] == "0", hulls
    assert all(int(minimum) == (0 if i % 2 else 24) for i, (_, minimum, _) in enumerate(hulls)), hulls
    for jump, expected in [("BOTH_JUMPATTACK", ("LS_JUMPATTACK_DUAL",)),
                           ("BOTH_BUTTERFLY_F[LR]", ("LS_JUMPATTACK_STAFF_LEFT", "LS_JUMPATTACK_STAFF_RIGHT")),
                           ("BOTH_A7_SOULCAL", ("LS_STAFF_SOULCAL",))]:
        match = re.search(rf"SABER_BIND actor=player1 move=(\d+) clip={jump} both=1 ", log)
        assert match and moves[int(match[1])] in expected, jump
        launches = re.findall(rf"SABER_JUMP_WINDOW move={match[1]} elapsed=(\d+) remaining=(\d+) vz=250", log)
        assert launches, jump
        for elapsed, remaining in launches:
            elapsed, remaining = int(elapsed), int(remaining)
            if jump == "BOTH_JUMPATTACK":
                assert (elapsed >= 400 and remaining >= 1600) or (elapsed >= 950 and remaining >= 900)
            elif jump == "BOTH_A7_SOULCAL":
                assert 2650 <= remaining < 2850
            else:
                assert 1700 <= remaining < 1800
        assert re.search(rf"SABER_BLADE_PASS .*actor=player1 .*move={match[1]} power=3 damage=7\.50", log), jump
    for style in (6, 7):
        assert re.search(rf"SABER_BIND actor=player1 .*clip=BOTH_A{style}_", log, re.I), style
    for style, blade in [(6, 0), (6, 8), (7, 0), (7, 1)]:
        assert re.search(rf"SABER_BLADE_PASS .*actor=player1 index={blade} style={style} .*power=2 damage=5.00", log), (style, blade)
    assert "JEDI_HILT actor=counter definition=jk3_saber_reborn" in log
    assert "SABER_EXTRA slot=2 blade=1 length=40.0 radius=3.0" in log
    assert log.count("SABER_EXTRA slot=1 blade=2 length=32.0 radius=3.0") >= 3
    assert "blades=1/1 style=6 colors=green/" in rows[2] and rows[2].endswith("/purple")
    assert "blades=1/0 style=1" in rows[3]
    assert "blades=1/0 style=2" in rows[6]
    assert "Saber selection rejected [yoda]" in log and "Saber selection rejected [dual_1]" not in log
    removed = next(i for i, row in enumerate(rows) if "Academy saber [] [] blades=0/0" in row)
    assert "Saber selection rejected [single_2] [yoda]" in log
    assert removed >= 2 and rows[removed - 2] == rows[removed - 1]
    assert "Academy saber [dual_1] [] blades=3/0" in rows[-5]
    assert "blades=3/0 style=7 colors=blue/orange" in rows[-1] and rows[-1] == rows[-3]


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--preview", action="store_true", help="Check isolated Academy saber preview rendering")
    parser.add_argument("--wrists", action="store_true", help="Check weighted wrist playback and hand restoration")
    parser.add_argument("--recovery", action="store_true", help="Compare dual playback before, during and after Rage fatigue")
    parser.add_argument("--style-travel", action="store_true", help="Carry learned and selected styles across a Yavin exit")
    options = parser.parse_args()
    if options.preview:
        check_preview(options.q4)
    elif options.wrists:
        check_wrists(options.q4)
    elif options.style_travel:
        check_style_travel(options.q4)
    elif options.recovery:
        check_recovery(options.q4)
    else:
        run(options.q4)
        check_outcast(options.q4)
