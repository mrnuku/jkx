# Copyright (C) 2026 JKX
"""Drive the seven Outcast cut directions with player usercmds and reload a held cut."""
import argparse
from contextlib import contextmanager, nullcontext
from pathlib import Path
import re
import sys
import threading


@contextmanager
def wait_for_recoil(cfg, log):
    """Release the command queue on a real NPC bounce, regardless of startup timing."""
    poll = cfg.parent / "wait_for_saber_recoil.cfg"
    replacement = poll.with_suffix(".next")
    with poll.open("x", encoding="ascii") as stream:
        stream.write("wait 1\nexec configs/" + poll.name + "\n")
    done = threading.Event()

    def watch():
        offset = 0
        tail = b""
        while not done.wait(0.01):
            if not log.exists():
                continue
            with log.open("rb") as stream:
                stream.seek(offset)
                data = stream.read()
                offset = stream.tell()
            if not data:
                continue
            *lines, tail = (tail + data).split(b"\n")
            if any(re.match(rb"SABER_BIND actor=(?:luke|tavion) .*?clip=BOTH_B2_", line) for line in lines):
                replacement.write_text("echo RECOIL_OBSERVED\n", encoding="ascii")
                replacement.replace(poll)
                return

    worker = threading.Thread(target=watch)
    worker.start()
    try:
        yield
    finally:
        done.set()
        worker.join()
        poll.unlink(missing_ok=True)
        replacement.unlink(missing_ok=True)


MISSILE_CASES = {
    (1, "demp2_projectile"): False, (1, "flechette_pellet"): False,
    (2, "bowcaster_projectile"): False, (2, "repeater_primary_projectile"): False,
    (0, "demp2_projectile"): True, (0, "flechette_pellet"): True,
    (1, "bowcaster_projectile"): True, (1, "repeater_primary_projectile"): True,
    (2, "bryar_player_projectile"): True, (2, "bryar_player_projectile_alt"): True,
}

@contextmanager
def redirected_bolt_defs(profile):
    """Seed the old redirect count on otherwise identical live E-11 bolts."""
    path = profile / "jkx/def/saber_redirect_fixture.def"
    path.parent.mkdir(exist_ok=True)
    with path.open("x", encoding="ascii") as stream:
        for count in (15, 16):
            stream.write(f'entityDef redirected_{count} {{ "inherit" "e11_bolt_projectile" '
                         f'"saber_reflections" "{count}" }}\n')
    try:
        yield
    finally:
        path.unlink()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--player-only", action="store_true", help="check all player cuts and reload without the NPC recoil encounter")
    parser.add_argument("--missiles-only", action="store_true", help="run only the held missile difficulty matrix")
    parser.add_argument("--guard-volume", action="store_true", help="probe the lateral edge of the wide held guard")
    parser.add_argument("--moving-guard", action="store_true", help="cross a committed cut with a live bolt")
    parser.add_argument("--jedi-guard", action="store_true", help="cross Luke and Tavion's blades during AI-selected moves")
    parser.add_argument("--reflect-aim", action="store_true", help="measure off-axis redirects with and without an enemy")
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[2]
    sys.path.insert(0, str(root / "tools/build"))
    from convert_kejim_campaign import native_run

    profile = root / ".tmp/jkx/test-profiles/charge-light"
    label = "saber-move-restore"
    cfg = profile / "jkx/configs" / (label + ".cfg")
    commands = ["devmap jk2/pit", "waitMsec 1200", "notarget", "pm_thirdPerson 1",
                "saberStyle 2", "waitMsec 500"]
    startup_end = len(commands)
    inputs = ("forward 127 right 127", "right 127", "back 127 right 127", "back 127 left 127",
              "left 127", "forward 127 left 127", "forward 127")
    for i, movement in enumerate(inputs):
        commands.extend([f"echo CUT_INPUT_{i}", f"openq4_testInput 80 attack {movement}", "waitMsec 1600"])
    commands.extend(["openq4_testInput 80 forward 127 attack", "wait 21",
                     "echo SAVE_CUT", "saveGame saber_move_fixture", "waitMsec 1000",
                     "echo RELOAD_CUT", "loadGame saber_move_fixture", "waitMsec 1600", "echo RESTORE_DONE"])
    commands.extend(["echo RETURN_INPUT", "openq4_testInput 80 forward 127 attack", "wait 47",
                     "openq4_testInput 850 right 127 attack", "waitMsec 2200", "echo RETURN_INPUT_END"])
    if not args.player_only:
        commands.append("saveGame before_block_fixture")
    commands.extend(["testMission call positionForBolt", "waitMsec 500", "saveGame block_fixture"])
    for case, automatic, inputs in [
        ("AUTO", 1, []),
        ("IDLE", 0, []),
        ("HELD", 0, ["openq4_testInput 400 block attack zoom", "wait 2"]),
        ("GRACE", 0, ["openq4_testInput 400 block", "wait 2", "openq4_testInput 0"]),
        ("EXPIRED", 0, ["openq4_testInput 32 block", "waitMsec 180"]),
    ]:
        commands.extend(["loadGame block_fixture", "wait 2", f"set g_saberAutoBlocking {automatic}",
                         f"echo BLOCK_{case}", *inputs, "testMission call fireGuardControl", "waitMsec 500",
                         "testMission player1", "listSpawnArgs player1", "echo BLOCK_END"])
    commands.extend(["loadGame block_fixture", "wait 2", "set g_saberAutoBlocking 1",
                     "testMission call rankOneDefense", "wait 2"])
    for shot in range(8):
        commands.extend([f"echo RANK_ONE_BLOCK_{shot}", "testMission call fireTestBolt",
                         "waitMsec 900", "listSpawnArgs player1", "testMission player1",
                         "echo RANK_ONE_DONE"])
    missile_start = len(commands)
    commands.append("testMission call rememberSkill")
    for skill, bolt in MISSILE_CASES:
        commands.extend([f"set g_skill {skill}", f"set test_missile {bolt}",
                         f"echo GUARD_SKILL_{skill}_{bolt}", "testMission call fireSelectedBolt",
                         "wait 60", "testMission player1", "echo GUARD_SKILL_DONE"])
    commands.append("testMission call restoreSkill")
    missile_end = len(commands)
    if not args.player_only:
        commands.extend(["loadGame before_block_fixture", "wait 2"])
    player_end = len(commands)
    # Normalize style only in this fixture. Both NPCs still choose their own cuts.
    commands.extend(['remove tavion', 'wait 2',
                     'spawn tavion name tavion saber_style 2 origin "860 -1092 -8" angle 180',
                     'spawn luke name luke saber_style 2 origin "751 -1092 -10" angle 0',
                     "exec configs/wait_for_saber_recoil.cfg", "echo SAVE_RECOIL", "saveGame saber_recoil_fixture",
                     "waitMsec 480", "echo RELOAD_RECOIL", "loadGame saber_recoil_fixture",
                     "waitMsec 15450", "echo CONTROLLED_DUEL_DONE",
                     "testMission call holdDuelist",
                     "echo SCRIPT_HOLD", "waitMsec 400", "echo SCRIPT_HOLD_DONE", "remove luke", "remove tavion",
                     "testMission call positionForBolt", "testMission call fireTestBolt", "waitMsec 600", "echo REFLECTION_DONE",
                     'spawn tavion name tavion saber_style 2 map_health 2000 origin "860 -1092 -8" angle 180',
                     'spawn luke name luke saber_style 2 map_health 2000 origin "751 -1092 -10" angle 0',
                     "waitMsec 30000", "echo CUT_COVERAGE_DONE"])
    if args.reflect_aim:
        commands = commands[:startup_end] + ["remove tavion", "testMission call positionForBolt",
                                             "set g_saberAutoBlocking 1", "wait 32"]
        for case in ("shooter", "enemy"):
            if case == "enemy":
                commands.extend(['spawn stormtrooper name aim_target origin "751 -1092 -10"',
                                 "wait 3", "testMission call holdAimTarget", "wait 30"])
            commands.extend([f"echo AIM_{case}", f"testMission call aimRank_{case}"])
            if case == "enemy":
                commands.append("testMission aim_target")
            commands.extend(["testMission call diagonalBolt", "wait 60"] * 16)
            if case == "enemy":
                commands.extend(["wait 30", "testMission aim_target"])
            commands.append("echo AIM_END")
    elif args.jedi_guard:
        commands = commands[:startup_end] + ["testMission call positionForBolt", "remove tavion", "wait 3",
                                             "saveGame jedi_volley_start"]
        for actor in ("luke", "tavion"):
            commands.extend(["loadGame jedi_volley_start", "wait 3",
                             'spawn tavion name tavion map_health 15000 origin "860 -1092 -8" angle 180',
                             'spawn luke name luke map_health 15000 origin "751 -1092 -10" angle 0',
                             "wait 10", "testMission call startJediVolley"])
            commands.extend([f"ai_debugActions {actor}", f"echo VOLLEY_{actor}"])
            commands.extend([f"testMission call cross_{actor}", "wait 9"] * 180)
            commands.append("echo VOLLEY_END")
    elif args.moving_guard:
        commands = commands[:startup_end] + ["testMission call positionForBolt", "set g_saberAutoBlocking 0",
                                             "set g_debugWeapon 1", "wait 32"]
        for frame in (16, 18, 20, 22, 24):
            commands.extend(["testMission call positionForBolt", "wait 24", f"echo SWING_BOLT_{frame}",
                             "openq4_testInput 80 attack forward 127", f"wait {frame}",
                             "testMission call crossingBolt", "wait 95", "echo SWING_BOLT_END"])
    elif args.guard_volume:
        commands = commands[:startup_end] + ["testMission call positionForBolt", "set g_saberAutoBlocking 1",
                                             "set g_debugWeapon 1", "wait 32"]
        for offset in (0, 21, 32):
            commands.extend([f"echo LATERAL_{offset}", f"set test_lateral {offset}",
                             "testMission call lateralBolt", "wait 60", "testMission player1", "echo LATERAL_END"])
    elif args.missiles_only:
        commands = commands[:startup_end] + ["testMission call positionForBolt", "testMission call rankOneDefense",
                                   "set g_saberAutoBlocking 1", "wait 32"] + commands[missile_start:missile_end]
        commands.extend(["saveGame explosive_guard_fixture", "waitMsec 500"])
        for missile in ("rocket_projectile", "rocket_guided", "repeater_alt_projectile"):
            commands.extend(["loadGame explosive_guard_fixture", "wait 10", f"set test_missile {missile}",
                             f"echo EXPLOSIVE_{missile}", "listSpawnArgs player1", "testMission player1",
                             "testMission call fireSelectedBolt", "wait 40", "listSpawnArgs player1",
                             "testMission player1", "echo EXPLOSIVE_END"])
        for offset in (21, 32):
            commands.extend(["loadGame explosive_guard_fixture", "wait 10", "set g_debugWeapon 1",
                             f"echo PULSE_{offset}", "listSpawnArgs player1", f"set test_lateral {offset}",
                             "testMission call lateralPulse", "wait 100", "listSpawnArgs player1", "echo PULSE_END"])
        for count in (15, 16):
            commands.extend(["loadGame explosive_guard_fixture", "wait 10", f"set test_missile redirected_{count}",
                             f"echo REDIRECT_{count}", "listSpawnArgs player1", "testMission call fireSelectedBolt",
                             "wait 60", "listSpawnArgs player1", "testMission player1", "echo REDIRECT_END"])
    elif args.player_only:
        commands = commands[:player_end]
    cfg.write_text("\n".join(commands) + "\n", encoding="ascii")
    (profile / f"{label}-process.log").unlink(missing_ok=True)
    (profile / f"jkx/logs/{label}.log").unlink(missing_ok=True)
    script = profile / "jkx/maps/jk2/pit.script"
    script.parent.mkdir(parents=True, exist_ok=True)
    with script.open("x", encoding="ascii") as stream:
        stream.write('''void holdDuelist() {
    $luke.scriptedAnim("BOTH_STAND1", 0, 1, 0);
}
void positionForBolt() {
    $player1.setOrigin('800 -1220 -31.75');
    $player1.setViewAngles('0 90 0');
}
string savedSkill;
void rememberSkill() { savedSkill = sys.getcvar("g_skill"); }
void restoreSkill() { sys.setcvar("g_skill", savedSkill); }
void aimBolt(string projectile, vector offset, vector angles) {
    sys.setSpawnArg("spawnclass", "rvTarget_LaunchProjectile");
    sys.setSpawnArg("def_projectile", projectile);
    entity emitter = sys.spawn("info_player_start");
    emitter.setOrigin($player1.getOrigin() + offset);
    emitter.setAngles(angles);
    emitter.activate($player1);
}
void launchBoltAt(string projectile, vector offset) { aimBolt(projectile, offset, '0 270 0'); }
void lateralPulse() {
    vector offset = '0 64 42';
    offset_x = sys.strToFloat(sys.getcvar("test_lateral"));
    launchBoltAt("demp2_alt_projectile", offset);
}
void crossingBolt() { aimBolt("e11_bolt_projectile", '-80 32 24', '0 0 0'); }
entity volleyEmitter;
void startJediVolley() {
    $luke.setEnemy($tavion);
    $tavion.setEnemy($luke);
    sys.setSpawnArg("spawnclass", "rvTarget_LaunchProjectile");
    sys.setSpawnArg("def_projectile", "e11_bolt_projectile");
    volleyEmitter = sys.spawn("info_player_start");
}
void crossBlade(entity actor) {
    vector angles = actor.getAngles();
    angles_x = 0;
    angles_z = 0;
    vector center = actor.getOrigin() + sys.angToForward(angles) * 25 + '0 0 40';
    angles_y = angles_y + 90;
    volleyEmitter.setOrigin(center - sys.angToForward(angles) * 72);
    volleyEmitter.setAngles(angles);
    volleyEmitter.activate($player1);
}
void cross_luke() { crossBlade($luke); }
void cross_tavion() { crossBlade($tavion); }
void diagonalBolt() { aimBolt("e11_bolt_projectile", '96 64 42', '0 213.69 0'); }
void aimRank_shooter() { $player1.setKey("saber_defense", "1"); }
void aimRank_enemy() { $player1.setKey("saber_defense", "3"); }
void holdAimTarget() { $aim_target.setHealth(1000); $aim_target.becomePassive(1); $aim_target.disableMovement(); }
void lateralBolt() {
    vector offset = '0 64 42';
    offset_x = sys.strToFloat(sys.getcvar("test_lateral"));
    launchBoltAt("e11_bolt_projectile", offset);
}
// Aim at the opposite side of the torso from the idle blade for the manual guard tests.
void fireGuardControl() { launchBoltAt("e11_bolt_projectile", '-8 64 42'); }
void fireTestBolt() { launchBoltAt("e11_bolt_projectile", '0 64 42'); }
void fireSelectedBolt() { launchBoltAt(sys.getcvar("test_missile"), '0 64 42'); }
void rankOneDefense() {
    $player1.setKey("saber_defense", "1");
}
''')
    try:
        short_run = any((args.player_only, args.missiles_only, args.guard_volume, args.moving_guard,
                         args.jedi_guard, args.reflect_aim))
        with (
            nullcontext() if short_run else wait_for_recoil(cfg, profile / f"jkx/logs/{label}.log"),
            redirected_bolt_defs(profile) if args.missiles_only else nullcontext(),
        ):
            native_run(root / ".install/jkx.exe", root / ".install", args.q4.resolve(), profile,
                       root / ".tmp/jkx/runtime-cache", label, ["+set", "com_fixedTic", "1", "+set", "developer", "1", "+set", "d_saberBattleLog", "1",
                       "+set", "r_mode", "-1", "+set", "r_windowWidth", "1920", "+set", "r_windowHeight", "1080",
                       "+set", "com_skipLoadingContinue", "1", "+set", "d_ai", "2", "+set", "d_weapon", "2",
                       "+exec", "configs/"+cfg.name], 150, visible=True)
    finally:
        script.unlink()
    text = (profile / f"jkx/logs/{label}.log").read_text(errors="replace")
    if args.reflect_aim:
        for case in ("shooter", "enemy"):
            section = text.split(f"\nAIM_{case} ", 1)[1].split("\nAIM_END", 1)[0]
            rays = re.findall(r"^PLAYER_BOLT_REFLECT .*? aimed=(\d) search=\d enemy=\S+ target=(\S+) dir=(\S+) (\S+) (\S+)$", section, re.M)
            assert rays, case
            for aimed, target, x, y, z in rays:
                assert abs(float(x)**2 + float(y)**2 + float(z)**2 - 1) < 0.001
                if case == "shooter":
                    assert aimed == "0" and target.startswith("rvTarget_LaunchProjectile") and float(x) > 0.25, rays
                else:
                    assert aimed == "1" and target == "aim_target" and float(x) < -0.1, rays
            if case == "enemy":
                health = list(map(int, re.findall(r"testMission: name=aim_target health=(\d+)", section)))
                assert len(health) == 2 and health[0] > health[1], health
                print("Enemy health before and after reflected bolts:", health)
                impacts = re.findall(r"^SABER_RETURN_HIT actor=player1 victim=aim_target accuracy=(\d)$", section, re.M)
                assert impacts and set(impacts) == {"0"}, impacts
                print(f"{len(impacts)} returned bolts hit the enemy without adding player accuracy credit.")
            print(f"{case}: {len(rays)} redirects, first direction {rays[0][2:]}")
    elif args.jedi_guard:
        verify_jedi_guard(text)
    elif args.moving_guard:
        verified = []
        for frame in (16, 18, 20, 22, 24):
            section = text.split(f"\nSWING_BOLT_{frame} ", 1)[1].split("\nSWING_BOLT_END", 1)[0]
            if frame in (16, 18):
                assert "PLAYER_BOLT_GUARD" not in section and "JK2_BOLT_IMPACT" in section, frame
            for hit in re.finditer(r"^PLAYER_BOLT_GUARD t=(\d+) move=(\d+) volume=1 ", section, re.M):
                t, move = map(int, hit.groups())
                frames = re.findall(rf"^SABER_POSE t=(\d+) actor=player1 move={move} torso=BOTH_A2_\S+ frame=\d+ start=(\d+) end=(\d+)", section, re.M)
                if frames and int(frames[0][1]) <= t < int(frames[0][2]):
                    assert max(int(frame[0]) for frame in frames) >= int(frames[0][2]) - 16, (frame, t, frames)
                    verified.append((frame, t, move))
        assert [sample[0] for sample in verified] == [20, 22, 24], verified
        print("Uninterrupted moving blade contacts (launch frame, time, move):", verified)
    elif args.guard_volume:
        results = []
        for offset in (0, 21, 32):
            section = text.split(f"\nLATERAL_{offset} ", 1)[1].split("\nLATERAL_END", 1)[0]
            assert "testMission: name=player1 health=100 " in section, offset
            assert "PLAYER_BOLT_GUARD" in section or "JK2_BOLT_IMPACT" in section, offset
            if offset == 32:
                impact = re.search(r"JK2_BOLT_IMPACT .* collision=1 position=(\S+) (\S+)", section)
                assert impact and abs(float(impact[1]) - 832) < 2 and float(impact[2]) < -1220, section[-500:]
            results.append("PLAYER_BOLT_GUARD" in section)
        print("Held guard at lateral offsets 0, 21 and 32:", results)
        assert results == [True, True, False], results
    elif args.missiles_only:
        verify_missiles(text)
        for missile in ("rocket_projectile", "rocket_guided", "repeater_alt_projectile"):
            section = text.split(f"\nEXPLOSIVE_{missile} ", 1)[1].split("\nEXPLOSIVE_END", 1)[0]
            counts = re.findall(r'^"saberBlocksCnt"\s+(?:\^7)?"(\d+)"$', section, re.M)
            health = re.findall(r"testMission: name=player1 health=(-?\d+)", section)
            assert len(counts) == 2 and int(counts[1]) == int(counts[0]) + 1, (missile, counts)
            assert len(health) == 2 and int(health[1]) < int(health[0]), (missile, health)
            assert "JKX_SABER_DEFLECT" not in section
            print(f"{missile}: one guard contact, splash reduced health {health[0]} to {health[1]}")
        for offset in (21, 32):
            section = text.split(f"\nPULSE_{offset} ", 1)[1].split("\nPULSE_END", 1)[0]
            counts = re.findall(r'^"saberBlocksCnt"\s+(?:\^7)?"(\d+)"$', section, re.M)
            assert len(counts) == 2 and counts[0] == counts[1], (offset, counts)
            impacts = re.findall(r"^JK2_BOLT_IMPACT .* collision=1 position=([-.\d]+) ([-.\d]+)", section, re.M)
            assert len(impacts) == 1, (offset, impacts)
            x, y = map(float, impacts[0])
            print(f"DEMP2 alternate at lateral offset {offset}: impact ({x}, {y}), blocks {counts}")
            assert abs(x - (800 + offset)) < 2 and ((-1220 < y < -1156) if offset == 21 else y < -1220)
        for count in (15, 16):
            section = text.split(f"\nREDIRECT_{count} ", 1)[1].split("\nREDIRECT_END", 1)[0]
            blocks = re.findall(r'^"saberBlocksCnt"\s+(?:\^7)?"(\d+)"$', section, re.M)
            assert len(blocks) == 2 and int(blocks[1]) == int(blocks[0]) + 1, (count, blocks)
            assert "PLAYER_BOLT_GUARD" in section and "testMission: name=player1 health=100 " in section
            print(f"E-11 seeded with {count} prior redirects: one guarded hit")
    else:
        verify(text, args.player_only)


def verify_jedi_guard(text):
    for actor in ("luke", "tavion"):
        section = text.split(f"\nVOLLEY_{actor} ", 1)[1].split("\nVOLLEY_END", 1)[0]
        frames = re.findall(rf"^SABER_POSE t=(\d+) actor={actor} move=(\d+) torso=(\S+) frame=\d+ start=(\d+) end=(\d+)", section, re.M)
        cuts = {}
        for tick, move, clip, start, end in frames:
            if re.match(r"BOTH_A[1-5]_", clip):
                cuts.setdefault((move, clip, int(start), int(end)), set()).add(int(tick))
        hits = re.findall(rf"^JEDI_BOLT_(REFLECT|NO_REFLECTION) t=(\d+) actor={actor} ", section, re.M)
        sustained = []
        contacts = re.findall(
            rf"^JEDI_BLADE_IMPACT t=(\d+) actor={actor} move=(\d+) bodyGap=([.\d]+)\n"
            rf"JEDI_BOLT_(REFLECT|NO_REFLECTION) t=\1 actor={actor} ", section, re.M)
        for tick_text, move, gap_text, outcome in contacts:
            tick = int(tick_text)
            gap = float(gap_text)
            for (cut_move, clip, start, end), ticks in cuts.items():
                if cut_move == move and gap > 1 and tick in ticks and start < tick < end - 16 and max(ticks) >= end - 16:
                    sustained.append((clip, tick, end, outcome, gap))
        ready = re.findall(rf"^JEDI_BLADE_IMPACT t=\d+ actor={actor} move=1 bodyGap=([.\d]+)$", section, re.M)
        assert any(float(gap) > 1 for gap in ready), f"No off-body ready contact for {actor}"
        print(f"{actor}: {len(hits)} bolt contacts, {len(sustained)} during cuts that finished. Examples: {sustained[:3]}")
        assert sustained, actor


def verify_guard(replay):
    health = {}
    for case in ("AUTO", "IDLE", "HELD", "GRACE", "EXPIRED"):
        section = replay.split(f"\nBLOCK_{case} ", 1)[1].split("\nBLOCK_END", 1)[0]
        reflected = re.search(r"JKX_SABER_DEFLECT \S+ player1 ", section)
        guarded = case in ("AUTO", "HELD", "GRACE")
        roll = re.search(r"^PLAYER_BOLT_GUARD .* reflected=([01])$", section, re.M)
        assert bool(roll) == guarded and bool(reflected) == bool(roll and roll[1] == "1"), case
        blocks = re.findall(r'^"saberBlocksCnt"\s+(?:\^7)?"(\d+)"$', section, re.M)
        assert blocks == (["1"] if guarded else []), (case, blocks)
        hp = re.search(r"testMission: name=player1 health=(-?\d+)", section)
        assert hp, case
        health[case] = int(hp[1])
        if case == "HELD":
            assert not re.search(r"SABER_BIND actor=player1 .*clip=BOTH_[AS][1-5]_", section)
        if case == "GRACE":
            held, released = section.split("testMission: call=fireGuardControl", 1)
            last_held = re.findall(r"^SABER_POSE t=(\d+) actor=player1 ", held, re.M)
            contact = re.search(r"^SABER_BIND actor=player1 .*?start=(\d+) .*?event=bolt_contact", released, re.M)
            assert last_held and contact, case
            elapsed = int(contact[1]) - int(last_held[-1])
            assert 0 < elapsed < 100, elapsed
            print(f"Released guard intercepted the bolt {elapsed} game milliseconds after the last held tick.")
    assert health["AUTO"] == health["HELD"] == health["GRACE"] > health["IDLE"] == health["EXPIRED"], health
    print("E-11 bolt health after automatic, idle, held, grace and expired manual block:", health)
    outcomes = []
    for shot in range(8):
        section = replay.split(f"\nRANK_ONE_BLOCK_{shot} ", 1)[1].split("\nRANK_ONE_DONE", 1)[0]
        roll = re.findall(r"^PLAYER_BOLT_GUARD .* defense=1 reflected=([01])$", section, re.M)
        assert len(roll) == 1 and ('JKX_SABER_DEFLECT ' in section) == (roll == ['1']), shot
        assert re.search(rf'^"saberBlocksCnt"\s+(?:\^7)?"{shot + 1}"$', section, re.M)
        assert "testMission: name=player1 health=100 " in section
        outcomes.extend(roll)
    assert set(outcomes) == {"0", "1"}, outcomes
    print("Rank-one guarded E-11 impacts: " + ", ".join(outcomes))
    verify_missiles(replay)


def verify_missiles(replay):
    for (skill, bolt), eligible in MISSILE_CASES.items():
        section = replay.split(f"\nGUARD_SKILL_{skill}_{bolt} ", 1)[1].split("\nGUARD_SKILL_DONE", 1)[0]
        roll = re.findall(r"^PLAYER_BOLT_GUARD .* eligible=([01]) defense=1 reflected=([01])$", section, re.M)
        assert len(roll) == 1 and int(roll[0][0]) == eligible, (skill, bolt, roll)
        assert eligible or roll[0][1] == "0", (skill, bolt, roll)
        assert "testMission: name=player1 health=100 " in section, (skill, bolt)
    print(f"Verified {len(MISSILE_CASES)} difficulty and projectile combinations against held guard.")



def verify(text, player_only=False):
    pattern = r"SABER_POSE t=(\d+) actor=player1 move=(\d+) torso=(\w+) frame=(\d+) start=(\d+) end=(-?\d+)"
    segments = re.split(r"(?m)^CUT_INPUT_\d+\s*$", text)
    expected = ["TL_BR", "_L__R", "BL_TR", "BR_TL", "_R__L", "TR_BL", "T__B_"]
    assert len(segments) == 8
    for segment, direction in zip(segments[1:], expected):
        clip = "BOTH_A2_" + direction
        poses = [m for m in re.findall(pattern, segment) if m[2] == clip]
        assert len({m[3] for m in poses}) > 1, f"No advancing frames for {clip}"
    original, replay = re.split(r"(?m)^RELOAD_CUT[ \t]*$", text, maxsplit=1)
    before, _ = re.split(r"(?m)^SAVE_CUT[ \t]*$", original, maxsplit=1)
    saved = re.findall(pattern, before)[-1]
    restored = re.findall(pattern, replay)[0]
    assert saved[2].startswith("BOTH_A2_") and restored[1:3] == saved[1:3], (saved, restored)
    assert restored[4:] == saved[4:] and int(restored[3]) >= int(saved[3]), (saved, restored)
    # The first resumed tick must reproduce both animator channels and both
    # world-space blade endpoints from the uninterrupted timeline.
    pose = re.compile(r"^SABER_POSE t=" + restored[0] + r" actor=player1 .+$", re.M)
    uninterrupted_pose = pose.search(original)
    restored_pose = pose.search(replay)
    assert uninterrupted_pose and restored_pose
    assert uninterrupted_pose[0] == restored_pose[0], (uninterrupted_pose[0], restored_pose[0])
    print(f"Seven directional cuts advanced through torso frames. Restored {saved[2]} "
          f"from frame {saved[3]} at frame {restored[3]}, start/end {saved[4:]}.")
    assert "\nRESTORE_DONE" in replay
    verify_guard(replay)
    section = replay.split("\nRETURN_INPUT ", 1)[1].split("\nRETURN_INPUT_END", 1)[0]
    bindings = re.findall(r"^SABER_BIND actor=player1 .*?clip=(\w+) .*?start=(\d+) end=(\d+)", section, re.M)
    i = next(i for i, bind in enumerate(bindings) if bind[0] == "BOTH_R2_B__S1")
    chain = bindings[i:i + 3]
    assert [b[0] for b in chain] == ["BOTH_R2_B__S1", "BOTH_T2__R__L", "BOTH_A2__L__R"], chain
    for prior, following in zip(chain, chain[1:]):
        assert 0 <= int(following[1]) - int(prior[2]) < 16, chain
    print("Directional attack after the completed return:", chain)
    if player_only:
        return
    original, resumed = replay.split("\nRELOAD_RECOIL ", 1)
    saved, continued = original.split("\nSAVE_RECOIL ", 1)
    recoil_count = 0
    for actor in ("luke", "tavion"):
        actor_pose = re.compile(rf"^SABER_POSE .*?actor={actor} .+$", re.M)
        last_bind = re.findall(rf"^SABER_BIND actor={actor} .*?clip=(\w+) .*? start=(\d+) end=(\d+)", saved, re.M)[-1]
        first_tick = actor_pose.search(continued)[0]
        restored_tick = actor_pose.search(resumed)[0]
        assert first_tick == restored_tick, (actor, first_tick, restored_tick)
        clip, start, end = last_bind
        if clip.startswith("BOTH_B2_") and f"torso={clip} " in first_tick and f"start={start} end={end} " in first_tick:
            recoil_count += 1
    assert recoil_count, "Saved after the observed recoil ended"
    hold = resumed.split("\nSCRIPT_HOLD ", 1)[1].split("\nSCRIPT_HOLD_DONE", 1)[0]
    held = re.findall(r"actor=luke move=(\d+) torso=(\w+)", hold)
    first_hold = next(i for i, (_, clip) in enumerate(held) if clip == "BOTH_STAND1")
    assert len(held[first_hold:]) >= 20
    assert all(sample == ("1", "BOTH_STAND1") for sample in held[first_hold:])
    assert "JKX_DUELIST_HIT luke " not in hold
    print(f"Recoil resumed on {recoil_count} duelist(s). Luke yielded the torso to the scripted hold.")
    fired = resumed.split("testMission: call=fireTestBolt", 1)[1].split("\nREFLECTION_DONE", 1)[0]
    assert re.search(r"^PLAYER_BOLT_GUARD .* reflected=[01]$", fired, re.M)
    assert re.search(r"actor=player1 move=11[3-7] torso=BOTH_P1_", fired)
    print("The incoming E-11 bolt reached the guard and the player played its LS_REFLECT pose.")
    actors = {}
    for actor in ("player1", "luke", "tavion"):
        cuts = re.findall(rf"SABER_POSE t=\d+ actor={actor} move=\d+ torso=(BOTH_A2_\w+) frame=(\d+)", text)
        actors[actor] = {clip for clip, frame in cuts if int(frame) > 1}
    common = sorted(set.intersection(*actors.values()))
    assert set(common) == {"BOTH_A2_" + direction for direction in expected}, actors
    print("Same medium cuts observed on all three wielders:", ", ".join(common))
    bindings = re.findall(r"^SABER_BIND actor=(\w+) move=\d+ clip=(\w+) both=[01] blend=(\d+) "
                          r"rate=([.\d]+) start=(\d+) end=(\d+) event=advance$", text, re.M)
    for clip in common:
        moves = [(actor, blend, rate, int(end) - int(start))
                 for actor, name, blend, rate, start, end in bindings if name == clip]
        assert {actor for actor, *_ in moves} == set(actors), clip
        assert len({(blend, rate, duration) for _, blend, rate, duration in moves}) == 1, (clip, moves)
        durations = set()
        for actor in actors:
            samples = re.findall(rf"actor={actor} move=\d+ torso={clip} frame=\d+ start=(\d+) end=(\d+)"
                                 r" legs=\w+ frame=\d+ base=[^\n]+? tip=([^\r\n]+)", text)
            durations.update(int(end) - int(start) for start, end, _ in samples)
            assert len({tip for _, _, tip in samples}) > 1, (actor, clip, "stationary blade")
        assert len(durations) == 1, (clip, durations)


if __name__ == "__main__":
    main()
