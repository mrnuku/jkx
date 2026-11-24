"""Drive the seven Outcast cut directions with player usercmds and reload a held cut."""
import argparse
from pathlib import Path
import re
import sys


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[2]
    sys.path.insert(0, str(root / "tools/build"))
    from convert_kejim_campaign import native_run

    profile = root / ".tmp/jkx/test-profiles/charge-light"
    label = "saber-move-restore"
    cfg = profile / "jkx/configs" / (label + ".cfg")
    commands = ["devmap jk2/pit", "waitMsec 1200", "notarget", "pm_thirdPerson 1",
                "saberStyle 2", "waitMsec 500"]
    inputs = ("forward 127 right 127", "right 127", "back 127 right 127", "back 127 left 127",
              "left 127", "forward 127 left 127", "forward 127")
    for i, movement in enumerate(inputs):
        commands.extend([f"echo CUT_INPUT_{i}", f"openq4_testInput 80 attack {movement}", "waitMsec 1600"])
    commands.extend(["openq4_testInput 80 forward 127 attack", "waitMsec 320",
                     "echo SAVE_CUT", "saveGame saber_move_fixture", "waitMsec 1000",
                     "echo RELOAD_CUT", "loadGame saber_move_fixture", "waitMsec 1600", "echo RESTORE_DONE"])
    # Normalize style only in this fixture. Both NPCs still choose their own cuts.
    commands.extend(['remove tavion', 'wait 2',
                     'spawn tavion name tavion saber_style 2 origin "860 -1092 -8" angle 180',
                     'spawn luke name luke saber_style 2 origin "751 -1092 -10" angle 0',
                     "waitMsec 470", "echo SAVE_RECOIL", "saveGame saber_recoil_fixture",
                     "waitMsec 480", "echo RELOAD_RECOIL", "loadGame saber_recoil_fixture",
                     "waitMsec 15450", "echo CONTROLLED_DUEL_DONE",
                     "testMission call holdDuelist",
                     "echo SCRIPT_HOLD", "waitMsec 400", "echo SCRIPT_HOLD_DONE", "remove luke", "remove tavion",
                     "testMission call fireTestBolt", "waitMsec 600", "echo REFLECTION_DONE"])
    cfg.write_text("\n".join(commands)+"\n", encoding="ascii")
    (profile / f"{label}-process.log").unlink(missing_ok=True)
    (profile / f"jkx/logs/{label}.log").unlink(missing_ok=True)
    script = profile / "jkx/maps/jk2/pit.script"
    script.parent.mkdir(parents=True, exist_ok=True)
    with script.open("x", encoding="ascii") as stream:
        stream.write('''void holdDuelist() {
    $luke.scriptedAnim("BOTH_STAND1", 0, 1, 0);
}
void fireTestBolt() {
    $player1.setOrigin('800 -1220 -31.75');
    $player1.setViewAngles('0 90 0');
    sys.setSpawnArg("spawnclass", "rvTarget_LaunchProjectile");
    sys.setSpawnArg("def_projectile", "e11_bolt_projectile");
    entity emitter = sys.spawn("info_player_start");
    emitter.setOrigin($player1.getOrigin() + '0 128 42');
    emitter.setAngles('0 270 0');
    emitter.activate($player1);
}
''')
    try:
        native_run(root / ".install/openQ4-client_x64.exe", root / ".install", args.q4.resolve(), profile,
                   root / ".tmp/jkx/runtime-cache", label, ["+set", "developer", "1", "+set", "d_saberBattleLog", "1",
                   "+set", "r_mode", "-1", "+set", "r_windowWidth", "1920", "+set", "r_windowHeight", "1080",
                   "+set", "com_skipLoadingContinue", "1", "+exec", "configs/"+cfg.name], 120)
    finally:
        script.unlink()
    text = (profile / f"jkx/logs/{label}.log").read_text(errors="replace")
    verify(text)


def verify(text):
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
    original, resumed = replay.split("\nRELOAD_RECOIL ", 1)
    saved, continued = original.split("\nSAVE_RECOIL ", 1)
    recoil_count = 0
    for actor in ("luke", "tavion"):
        actor_pose = re.compile(rf"^SABER_POSE .*?actor={actor} .+$", re.M)
        saved_pose = actor_pose.findall(saved)[-1]
        first_tick = actor_pose.search(continued)[0]
        assert first_tick == actor_pose.search(resumed)[0], (actor, first_tick)
        if "torso=BOTH_B2_" in saved_pose and "torso=BOTH_B2_" in first_tick:
            recoil_count += 1
    assert recoil_count, "Timed fixture missed the recoil window"
    hold = resumed.split("\nSCRIPT_HOLD ", 1)[1].split("\nSCRIPT_HOLD_DONE", 1)[0]
    held = re.findall(r"actor=luke move=(\d+) torso=(\w+)", hold)
    first_hold = next(i for i, (_, clip) in enumerate(held) if clip == "BOTH_STAND1")
    assert len(held[first_hold:]) >= 20
    assert all(sample == ("1", "BOTH_STAND1") for sample in held[first_hold:])
    assert "JKX_DUELIST_HIT luke " not in hold
    print(f"Recoil resumed on {recoil_count} duelist(s). Luke yielded the torso to the scripted hold.")
    fired = resumed.split("testMission: call=fireTestBolt", 1)[1].split("\nREFLECTION_DONE", 1)[0]
    assert re.search(r"JKX_SABER_DEFLECT \S+ player1 ", fired)
    assert re.search(r"actor=player1 move=11[3-7] torso=BOTH_P1_", fired)
    print("The incoming E-11 bolt reflected and the player played its LS_REFLECT pose.")
    actors = {}
    for actor in ("player1", "luke", "tavion"):
        cuts = re.findall(rf"SABER_POSE t=\d+ actor={actor} move=\d+ torso=(BOTH_A2_\w+) frame=(\d+)", text)
        actors[actor] = {clip for clip, frame in cuts if int(frame) > 1}
    common = sorted(set.intersection(*actors.values()))
    assert common, actors
    print("Same medium cuts observed on all three wielders:", ", ".join(common))
    for clip in common:
        durations = set()
        for actor in actors:
            samples = re.findall(rf"actor={actor} move=\d+ torso={clip} frame=\d+ start=(\d+) end=(\d+)"
                                 r" legs=\w+ frame=\d+ base=[^\n]+? tip=([^\r\n]+)", text)
            durations.update(int(end) - int(start) for start, end, _ in samples)
            assert len({tip for _, _, tip in samples}) > 1, (actor, clip, "stationary blade")
        assert len(durations) == 1, (clip, durations)


if __name__ == "__main__":
    main()
