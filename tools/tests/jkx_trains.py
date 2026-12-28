# Copyright (C) 2026 JKX
"""Verify campaign train departures, delayed legs and terminal positions without modifying Pit."""
import argparse
from pathlib import Path
import re
import sys
import uuid

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run


def run(q4, fighter_binding=None):
    label = f"campaign_trains_{uuid.uuid4().hex[:8]}"
    cfg = PROFILE / "jkx/configs" / (label + ".cfg")
    cfg.parent.mkdir(parents=True, exist_ok=True)
    commands = ["developer 1", "d_world 3", "timescale 1", "com_skipLoadingContinue 1",
                "com_loadingContinueAutoAdvance 1", "com_showFPS 1", "com_showLightCount 1",
                "devmap jk2/pit", "waitMsec 1200", "god", "notarget", "remove tavion", "wait 6"]
    cases = (("jk2", -1220, 0), ("jk3", -1140, 1))
    for title, y, linear in cases:
        # A non-corner sibling receives the departure action without diverting the route.
        commands += [
            f"spawn world_target title {title} name {title}_counter source_classname target_counter "
            f"source_targetname {title}_b count 10",
            f'spawn train_corner title {title} source_targetname {title}_a source_target {title}_b '
            f'origin "800 {y} 80" speed 200',
            f'spawn train_corner title {title} source_targetname {title}_b source_target {title}_c '
            f'origin "840 {y} 80" wait 0.25 source_spawnflags 12',
            f'spawn train_corner title {title} source_targetname {title}_c origin "840 {y + 40} 80"',
            # Cmd_Spawn_f defaults to the viewer's yaw + 180. Establish a
            # +90 degree turn so the expected -18 degree bank is deterministic.
            f'spawn train title {title} name {title}_train angle 0 model models/jk2/items/battery.lwo '
            f'mins "-4 -4 -4" maxs "4 4 4" origin "800 {y} 80" source_targetname {title}_parked '
            f'source_target {title}_a train_linear {linear}',
            f'spawn moving_beam_target title {title} name {title}_beam train_count 3 '
            f'train_corner_0 "800 {y} 80" train_speed_0 200 train_corner_1 "840 {y} 80" '
            f'train_corner_2 "840 {y + 40} 80" train_wait_1 0.25 train_fire_0 {title}_b',
        ]
    commands += ["waitMsec 350", "echo TRAIN_GO", "trigger jk2_train", "trigger jk3_train",
                 "trigger jk2_beam", "trigger jk3_beam", "waitMsec 2600",
                 "testMission jk2_train", "testMission jk3_train",
                 "listSpawnArgs jk2_counter", "listSpawnArgs jk3_counter"]
    if fighter_binding:
        if not re.fullmatch(r"[a-zA-Z0-9_]+_fighter_binding", fighter_binding):
            raise ValueError("Expected a converted fighter binding name")
        # A separate, parked train can be damaged without another departure.
        commands += ["echo TRAIN_FIGHTER",
                     "spawn world_target title jk2 name kill_counter source_classname target_counter "
                     "source_targetname destroyed count 3",
                     "spawn train title jk2 name fighter source_targetname parked source_target jk2_a "
                     'origin "800 -1220 480" model models/jk2/items/battery.lwo health 10 '
                     f"source_spawnflags 2048 source_target3 destroyed def_flight {fighter_binding}",
                     "waitMsec 300", "listSpawnArgs fighter", "damage fighter 20", "wait 5",
                     "listSpawnArgs kill_counter"]
    commands.append("quit")
    with cfg.open("x", encoding="ascii") as output:
        output.write("\n".join(commands) + "\n")
    try:
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label,
                         ["+set", "win_xpos", "7680", "+set", "win_ypos", "80",
                          "+exec", "configs/" + cfg.name], 180, visible=True, render_api="vulkan")
    finally:
        cfg.unlink()
    initial, active = re.split(r"(?m)^TRAIN_GO[ \t]*$", log)
    if "JKX_TRAIN name=" in initial or "JKX_BEAM_LEG name=" in initial:
        raise AssertionError("Named movers departed without activation")
    fighter = ""
    if fighter_binding:
        active, fighter = re.split(r"(?m)^TRAIN_FIGHTER[ \t]*$", active)
    if fighter_binding and (not re.search(r'"fx_break"\s+(?:\^\d)?"effects/[^"]+_break"', fighter)
                            or re.findall(r'"counter_remaining"\s+(?:\^\d)?"(\d+)"', fighter) != ["2"]):
        raise AssertionError("Expected the converted effect and exactly one target3 activation")
    for title, y, linear in cases:
        # Academy and OpenJK Outcast both honor corner flags 4 and 8.
        turn = re.search(rf"testMissionAxis: name={title}_train angles=\(([^)]+)\)", active)
        if not turn or any(abs((a - b + 180) % 360 - 180) > 0.1 for a, b in
                           zip(map(float, turn[1].split()), (0, 90, -18), strict=True)):
            raise AssertionError((title, turn))
        train = re.findall(rf"JKX_TRAIN name={title}_train next=(\d+) from=[^\n]+? duration=(\d+) "
                           rf"delayed=(\d) linear={linear} time=(\d+)", active)
        beam = re.findall(rf"JKX_BEAM_LEG name={title}_beam next=(\d+) duration=(\d+) time=(\d+)", active)
        for rows in (train, beam):
            if [r[:2] for r in rows] != [("1", "200"), ("2", "400")] or int(rows[1][-1]) - int(rows[0][-1]) < 450:
                raise AssertionError((title, rows))
        end = re.search(rf"JKX_TRAIN_STOP name={title}_train at=(.+?) time=(\d+)", active)
        if not end or [row[2] for row in train] != ["0", "1"] or int(end[2]) - int(train[1][-1]) < 400:
            raise AssertionError((title, train, end))
        if tuple(map(float, end[1].split())) != (840, y + 40, 80):
            raise AssertionError(end[1])
    if re.findall(r'"counter_remaining"\s+(?:\^\d)?"(\d+)"', active) != ["8", "8"]:
        raise AssertionError("Both departure targets must fire exactly once per train")
    print("Both campaign train and beam routes reached the delayed terminal corner")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--fighter-binding", help="Staged train-only or flyby fighter entityDef")
    args = parser.parse_args()
    run(args.q4, args.fighter_binding)
