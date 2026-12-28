# Copyright (C) 2026 JKX
"""Verify global and local trace thresholds against actual campaign beam travel."""
import argparse
from pathlib import Path
import re
import sys
from uuid import uuid4

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run


def run(q4: Path) -> None:
    label = "logging_" + uuid4().hex[:8]
    cfg = PROFILE / "jkx/configs" / (label + ".cfg")
    cfg.parent.mkdir(parents=True, exist_ok=True)
    commands = ["developer 1", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
                "devmap jk2/pit", "waitMsec 1200", "god", "notarget", "remove tavion", "wait 6"]
    # A named target confirms both movers actually departed even in quiet cases.
    cases = [(0, 0), (1, 0), (2, 0), (3, 0), (0, 3), (1, 2), (1, 3), (3, 1)]
    for i, (developer, world) in enumerate(cases):
        y = -1220 + 24 * i
        commands += [
            f"spawn world_target title jk2 name count{i} source_classname target_counter "
            f"source_targetname fire{i} count 10",
            f'spawn train_corner title jk2 source_targetname start{i} source_target fire{i} '
            f'origin "800 {y} 80" speed 200',
            f'spawn train_corner title jk2 source_targetname fire{i} origin "840 {y} 80"',
            f'spawn train title jk2 name rail{i} model models/jk2/items/battery.lwo '
            f'mins "-4 -4 -4" maxs "4 4 4" origin "800 {y} 80" source_targetname parked{i} source_target start{i}',
            f"spawn moving_beam_target title jk2 name beam{i} train_count 2 "
            f'train_corner_0 "800 -1220 80" train_speed_0 200 train_corner_1 "840 -1220 80" train_fire_0 fire{i}',
            "waitMsec 350", f"d_world {world}", "d_weapon 3", f"developer {developer}",
            f"trigger beam{i}", f"trigger rail{i}", "waitMsec 400", "developer 1", f"listSpawnArgs count{i}",
        ]
    with cfg.open("x", encoding="ascii") as output:
        output.write("\n".join(commands + ["quit", ""]))
    try:
        native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                   PROFILE, ROOT / ".tmp/jkx/runtime-cache", label,
                   ["+set", "in_mouse", "0", "+set", "in_joystick", "0", "+set", "s_noSound", "1",
                    "+set", "r_screen", "1", "+set", "r_mode", "-1", "+set", "r_windowWidth", "1280",
                    "+set", "r_windowHeight", "720", "+exec", "configs/" + cfg.name], 180, render_api="vulkan")
    finally:
        cfg.unlink()
    log = (PROFILE / f"jkx/logs/{label}.log").read_text(encoding="utf-8", errors="replace")
    counters = re.findall(r'"counter_remaining"\s+(?:\^\d)?"(\d+)"', log)
    if counters != ["8"] * len(cases):
        raise AssertionError(f"Every train and beam must depart once, got {counters}")
    events = re.findall(r"JKX_TRAIN name=rail(\d+) next=1 ", log)
    expected = [str(i) for i, (developer, world) in enumerate(cases) if max(developer, world) >= 2]
    if events != expected:
        raise AssertionError(f"Expected events for {expected}, got {events} in {label}.log")
    legs = re.findall(r"JKX_BEAM_LEG name=beam(\d+) next=1 duration=200 ", log)
    expected = [str(i) for i, (developer, world) in enumerate(cases) if max(developer, world) == 3]
    if legs != expected:
        raise AssertionError(f"Expected trace for {expected}, got {legs} in {label}.log")
    print(f"Verified {len(cases)} developer and d_world combinations with independent d_weapon trace")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("q4", type=Path)
    run(parser.parse_args().q4)
