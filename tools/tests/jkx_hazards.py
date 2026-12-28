# Copyright (C) 2026 JKX
"""Verify campaign hazard transitions and one-shot callbacks in a mixed-title Pit session."""
import argparse
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run


def run(q4):
    label = "campaign_hazards"
    cfg = PROFILE / "jkx/configs" / (label + ".cfg")
    cfg.parent.mkdir(parents=True, exist_ok=True)
    commands = [
        "developer 1", "d_world 2", "d_weapon 2", "timescale 1", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
        "com_showFPS 1", "com_showLightCount 1", "devmap jk2/pit", "waitMsec 1200", "god", "notarget",
        "remove tavion", "wait 6", "setviewpos 700 -1220 80 0",
    ]
    for title, y in (("jk2", -1220), ("jk3", -1120)):
        commands += [
            f"spawn world_target title {title} name {title}_counter source_classname target_counter "
            f"source_targetname {title}_blast count 10",
            f'spawn gas_tank title {title} name {title}_tank origin "900 {y} 0" model models/jk2/items/battery.lwo '
            f"source_targetname {title}_use source_target {title}_blast health 128",
            f'spawn base_tripmine title {title} name {title}_mine origin "800 {y} 25" '
            f'tripmine_angles "90 0 0" source_targetname {title}_mine source_spawnflags 4',
        ]
    commands += [
        "spawn world_target title jk3 name bomb_counter source_classname target_counter source_targetname disarmed count 10",
        'spawn planted_bomb title jk3 name device model models/jk2/items/battery.lwo origin "970 -1220 0" '
        'source_targetname planted source_target disarmed', "wait 6",
        "echo BOMB_HIDDEN", "listSpawnArgs device", "trigger device", "echo BOMB_ON", "listSpawnArgs device",
        "trigger device", "trigger device", "echo BOMB_OFF", "listSpawnArgs device", "echo BOMB_DONE",
        "trigger jk2_mine", "trigger jk3_mine", "trigger jk2_mine", "trigger jk3_mine", "waitMsec 150",
        "trigger jk2_mine", "trigger jk3_mine", "waitMsec 300", "trigger jk2_mine", "trigger jk3_mine",
    ]
    for title in ("jk2", "jk3"):
        commands += [f"damage {title}_tank 1 damage_gas_burst"] * 2
        commands += [f"trigger {title}_tank"] * 2
    commands += ["wait 6", "listSpawnArgs jk2_counter", "listSpawnArgs jk3_counter", "listSpawnArgs bomb_counter", "quit"]
    with cfg.open("x", encoding="ascii") as output:
        output.write("\n".join(commands) + "\n")
    try:
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label,
                         ["+set", "win_xpos", "7680", "+set", "win_ypos", "80",
                          "+exec", "configs/" + cfg.name], 180, visible=True, render_api="vulkan")
    finally:
        cfg.unlink()
    for step, count in (("HIDDEN", 2), ("ON", 1), ("OFF", 0)):
        section = log.partition("BOMB_" + step + "\n")[2].partition("BOMB_")[0]
        if not re.search(rf'"count"\s+(?:\^\d)?"{count}"', section):
            raise AssertionError((step, count))
    for title in ("jk2", "jk3"):
        for event in ("JKX_GAS_BURST", "JKX_GAS_BREAK"):
            if log.count(f"{event} name={title}_tank") != 1:
                raise AssertionError((event, title))
        mine = f"JKX_MAP_MINE name={title}_mine "
        hidden = int(title == "jk3")
        if mine + f"mounted=1 hidden={hidden} damageable={1-hidden}" not in log:
            raise AssertionError((mine, "initial state"))
        changes = re.findall(mine + r"armed=(\d) time=(\d+)", log)
        fired = re.findall(mine + r"firing=1 hidden=0 damageable=1 time=(\d+)", log)
        if ([state for state, _ in changes] != ["1", "0", "1", "0"] or len(fired) != 1
                or int(fired[0]) - int(changes[2][1]) < 100):
            raise AssertionError((mine, changes, fired))
    if re.findall(r'"counter_remaining"\s+(?:\^\d)?"(\d+)"', log) != ["9", "9", "9"]:
        raise AssertionError("Gas destruction and bomb disarming must each fire targets once")
    print("Both campaigns passed map mine rearming and gas bursts, Academy bomb disarmed once")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    run(parser.parse_args().q4)
