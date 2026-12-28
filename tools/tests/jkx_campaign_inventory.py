# Copyright (C) 2026 JKX
"""Check campaign key identity, duplicate grants and battery overflow in a mixed-title Pit session."""
import argparse
from pathlib import Path
import re
import sys
import uuid

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run


def run(q4):
    label = f"campaign_inventory_{uuid.uuid4().hex[:8]}"
    cfg = PROFILE / "jkx/configs" / (label + ".cfg")
    cfg.parent.mkdir(parents=True, exist_ok=True)
    commands = [
        "developer 1", "timescale 1", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
        "com_showFPS 1", "com_showLightCount 1", "devmap jk2/pit", "waitMsec 1200", "god", "notarget",
        "remove tavion", "wait 6", "setviewpos 700 -1220 80 0",
    ]
    for title, y in (("jk2", -1220), ("jk3", -1000)):
        for result in ("pass", "fail"):
            commands.append(f"spawn world_target title {title} name {title}_{result} source_classname target_counter "
                            f"source_targetname {title}_on_{result} count 20")
        for i, key in enumerate(("A", "B", "a", "C", "D", "Overflow", "Retry")):
            commands += [
                f'spawn base_security_key title {title} name {title}_key{i} inv_security_key {key} '
                f'nodrop 1 origin "900 {y} 12"',
                f'spawn base_security_panel title {title} name {title}_panel{i} security_key {key.lower()} '
                f'source_target {title}_on_pass source_target2 {title}_on_fail origin "{930 + 24*i} {y} 12"',
            ]
        for i in range(2):
            commands += [
                f'spawn post_goodie_key title {title} name {title}_goodie{i} nodrop 1 origin "920 {y} 0"',
                f'spawn func_door title {title} name {title}_door{i} source_classname func_door '
                f'supply_inventory_name "#str_981114" no_touch 1 origin "{960 + i*60} {y + 60} 12" '
                'mins "-10 -5 -10" maxs "10 5 10"',
                f'spawn cargo_battery title {title} name {title}_battery{i} nodrop 1 origin "900 {y} 15"',
            ]
        commands += ["wait 6", f"trigger {title}_panel1"]
        commands += [f"trigger {title}_key{i}" for i in range(6)]
        commands += [f"trigger {title}_goodie{i}" for i in range(2)]
        # A sixth named grant fails. Consuming one enables another grant, leaving
        # the two differently cased copies of A and the keys around B intact.
        commands += [f"trigger {title}_panel5", f"trigger {title}_panel1", f"trigger {title}_panel1",
                     f"trigger {title}_key6"]
        commands += [f"trigger {title}_panel{i}" for i in (0, 2, 3, 4, 6)]
        commands += [f"trigger {title}_door{i}" for i in (0, 0, 1)]
        commands += [
            """script '$player1.setKey("battery_charge", "2499")'""", "wait 2",
            f"trigger {title}_battery0", f"trigger {title}_battery1", "wait 2",
            """script 'sys.println("CHARGE_FULL " + $player1.getKey("battery_charge"))'""", "wait 2",
            """script '$player1.setKey("battery_charge", "0")'""", "wait 2",
            f"trigger {title}_battery1", "wait 2",
            """script 'sys.println("CHARGE_RETRY " + $player1.getKey("battery_charge"))'""", "wait 2",
            f"echo BEGIN_KEYS_{title}", f"listSpawnArgs {title}_pass", f"listSpawnArgs {title}_fail",
            f"listSpawnArgs {title}_door0", f"listSpawnArgs {title}_door1", f"echo END_KEYS_{title}",
        ]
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
    for title in ("jk2", "jk3"):
        # Console echo may add a space after the last argument.
        section = re.search(rf"^BEGIN_KEYS_{title}[ \t]*$([\s\S]*?)^END_KEYS_{title}[ \t]*$", log, re.M)
        if not section or "entity not found" in section[1]:
            raise RuntimeError(f"{title} missing key fixture or door")
        section = section[1]
        counters = re.findall(r'"counter_remaining"\s+(?:\^\d)?"(\d+)"', section)
        unlocked = re.findall(r'"supply_opened"\s+(?:\^\d)?"1"', section)
        if counters != ["14", "18"] or len(unlocked) != 2:
            raise RuntimeError(f"{title} expected six passes, two failures and two unlocks, got {counters}, {unlocked}")
    if log.count("CHARGE_FULL 2500") != 2 or log.count("CHARGE_RETRY 1000") != 2:
        raise RuntimeError("Battery overflow or pickup rejection failed")
    print("Both campaign key and battery fixtures passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    run(parser.parse_args().q4)
