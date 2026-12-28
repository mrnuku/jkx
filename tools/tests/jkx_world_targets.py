# Copyright (C) 2026 JKX
"""Exercise authored target routing through ordinary server-side use events on Pit."""
import argparse
from pathlib import Path
import re
import sys
import time

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run


def run(q4):
    label = "world_targets"
    config = PROFILE / "jkx/configs"
    config.mkdir(parents=True, exist_ok=True)
    cfg = config / (label + ".cfg")
    commands = ["developer 1", "d_weapon 2", "timescale 1", "com_skipLoadingContinue 1",
                "com_loadingContinueAutoAdvance 1", "com_showFPS 1", "com_showLightCount 1",
                "devmap jk2/pit", "waitMsec 1000", "god", "notarget", "remove tavion", "wait 6"]
    samples = []

    for title in ("jk2", "jk3"):
        def spawn(name, kind, args):
            commands.append(f"spawn world_target title {title} name {title}_{name} source_classname {kind} {args}")

        def sample(names, expected):
            tag = f"WORLD_TARGET_{len(samples)}"
            commands.append(f"echo BEGIN_{tag}")
            commands.extend(f"listSpawnArgs {title}_{name}" for name in names)
            commands.append(f"echo END_{tag}")
            samples.append((tag, title, names, expected))

        for name in ("once", "clock", "delay", "first", "final", "pick_a", "pick_b"):
            group = "pick" if name.startswith("pick_") else name
            spawn(name, "target_counter", f"source_targetname {title}_on_{group} count 10")
        spawn("literal", "target_counter", "source_targetname self count 10")
        spawn("sender", "target_relay", "source_target self")
        spawn("always", "trigger_always", f"source_target {title}_on_once")
        spawn("timer", "func_timer", f"source_target {title}_on_clock wait 4 random 0")
        spawn("pause", "target_delay", f"source_target {title}_on_delay wait 6 delay 0.125 random 0")
        spawn("counter", "target_counter",
              f"source_target {title}_on_final counter_target2 {title}_on_first count 2 bounceCount 1")
        spawn("random", "target_random", f"source_target {title}_on_pick source_spawnflags 1")
        spawn("relay", "target_relay", f"source_target {title}_on_pick source_spawnflags 4 wait -1")
        commands += ["wait 4", f"trigger {title}_timer", f"trigger {title}_timer",
                     f"trigger {title}_pause", f"trigger {title}_pause", "waitMsec 500"]
        sample(("once", "clock", "delay"), [9, 9, 9])
        commands.append(f"trigger {title}_sender")
        sample(("literal",), [9 if title == "jk2" else 10])
        commands.extend([f"trigger {title}_counter"] * 5)
        sample(("first", "final"), [8, 8])
        for kind, total in (("random", 19), ("relay", 18)):
            commands.extend([f"trigger {title}_{kind}"] * 2)
            sample(("pick_a", "pick_b"), total)
        spawn("credit", "target_score", "count 0")
        spawn("penalty", "target_score", "count -3")
        spawn("give", "target_give", f"source_target {title}_supply")
        spawn("untouched", "target_counter", f"source_targetname {title}_supply count 10")
        # Both SP versions run Q3_SetParm at spawn as well as on activation.
        # +3 is already a positive literal at use, but -2 still decrements twice.
        spawn("seed", "target_change_parm", "source_parm1 11 source_parm2 99 source_parm4 retained")
        spawn("change", "target_change_parm",
              f'source_target {title}_supply source_parm1 "-2" source_parm2 "+3" '
              f'source_parm3 "+0" source_parm16 {"x" * 70}')
        commands += [f"trigger {title}_seed", f"trigger {title}_change", f"trigger {title}_change",
                     f"echo BEGIN_PARAMS_{title}", "listSpawnArgs player1", f"echo END_PARAMS_{title}"]
        commands.append(f'spawn target_setkeyval name {title}_empty target player1 keyval "ammo_thermal;0"')
        # Leave room for two pickups. The third must survive a failed grant
        # and become the only eligible item once the player's ammo is reset.
        commands.append(f'spawn target_setkeyval name {title}_prime target player1 keyval "ammo_thermal;8"')
        for item in (1, 2, 3):
            commands.append(f"spawn source_ammo_thermal name {title}_grant{item} source_targetname {title}_supply "
                            f"q3_source_entity 990{item} start_off 1 count 1")
        commands.append(f"spawn source_ammo_thermal name {title}_npc_grant source_targetname {title}_supply "
                        f"title {title} q3_source_entity 9904 start_off 1 spawnflags 4 count 1")
        commands += ["wait 3", f"trigger {title}_prime", f"echo BEGIN_ACTION_{title}", "npc score player1",
                     f"trigger {title}_credit", "npc score player1", f"trigger {title}_penalty", "npc score player1",
                     f"trigger {title}_give", f"trigger {title}_empty", f"trigger {title}_give",
                     "wait 2", f"trigger {title}_give", f"echo END_ACTION_{title}"]
        sample(("untouched",), [10])
    # Let the original events expire first. A failed load would otherwise
    # leave the original queue running and could look like a successful restore.
    slot = f"w9delay_{time.time_ns()}"
    saves = [PROFILE / "jkx/savegames" / f"{slot}.{ext}" for ext in ("save", "txt", "jpg")]
    for path in saves:
        if path.exists() or path.is_symlink():
            raise FileExistsError(path)
    for title in ("jk2", "jk3"):
        commands.append(f"spawn world_target title {title} name {title}_pending source_classname target_delay "
                        f"source_target {title}_on_delay delay 2 random 0")
    commands += ["wait 4", "trigger jk2_pending", "trigger jk3_pending", "wait 6", f"saveGame {slot}"]
    for phase in ("original", "restored", "resumed", "settled"):
        if phase == "restored":
            commands += [f"loadGame {slot}", "wait 8"]
        else:
            commands.append("waitMsec 2500")
        commands += [f"echo BEGIN_QUEUE_{phase}", "listSpawnArgs jk2_delay", "listSpawnArgs jk3_delay",
                     "listSpawnArgs jk2_pending", "listSpawnArgs jk3_pending", f"echo END_QUEUE_{phase}"]
    # Exercise the renderer loaded by this client, including the portal exit plane.
    commands.extend(("rendererClassicSubviewDomainSelfTest", "quit"))
    with cfg.open("x", encoding="ascii") as output:
        output.write("\n".join(commands) + "\n")
    try:
        (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label,
                         ["+set", "win_xpos", "7680", "+set", "win_ypos", "80",
                          "+exec", "configs/" + cfg.name], 180, visible=True, render_api="vulkan")
    finally:
        cfg.unlink()
        for path in saves:
            path.unlink(missing_ok=True)
    if "RendererClassicSubviewDomain self-test passed" not in log:
        raise RuntimeError(f"Remote portal subview contract failed, see {label}.log")
    # Console echo may append whitespace after the last argument.
    log = re.sub(r"(?m)^(\b(?:BEGIN|END)_\w+)[ \t]+$", r"\1", log)
    for phase, count in (("original", 8), ("restored", 9), ("resumed", 8), ("settled", 8)):
        segment = log.partition(f"BEGIN_QUEUE_{phase}\n")[2].partition(f"END_QUEUE_{phase}\n")[0]
        counts = re.findall(r'"counter_remaining"\s+(?:\^\d)?"(\d+)"', segment)
        deadlines = re.findall(r'"nextthink"\s+(?:\^\d)?"(\d+)"', segment)
        if counts != [str(count)] * 2 or [int(d) > 0 for d in deadlines] != [phase == "restored"] * 2:
            raise RuntimeError(f"{phase} delayed activations had counts {counts}, deadlines {deadlines}")
    for tag, title, names, expected in samples:
        section = log.partition("BEGIN_" + tag + "\n")[2].partition("END_" + tag + "\n")[0]
        counts = [int(value) for value in re.findall(r'"counter_remaining"\s+(?:\^\d)?"(\d+)"', section)]
        result = sum(counts) if isinstance(expected, int) else counts
        if len(counts) != len(names) or result != expected:
            raise RuntimeError(f"{title} {names} expected {expected}, got {counts}, see {label}.log")
    for title in ("jk2", "jk3"):
        params = log.partition(f"BEGIN_PARAMS_{title}\n")[2].partition(f"END_PARAMS_{title}\n")[0]
        fields = dict(re.findall(r'"source_parm(\d+)"\s+(?:\^\d)?"([^"]*)"', params))
        expected = {"1": "7.000000", "2": "3.000000", "3": "+0", "4": "retained", "16": "x" * 63}
        if any(fields.get(slot) != value for slot, value in expected.items()):
            raise RuntimeError(f"{title} activator parameter copy failed: {fields}")
        section = log.partition(f"BEGIN_ACTION_{title}\n")[2].partition(f"END_ACTION_{title}\n")[0]
        scores = [int(value) for value in re.findall(r"^player1: (-?\d+)\s*$", section, re.M)]
        if len(scores) != 3 or scores[1:] != [scores[0] + 1, scores[0] - 2]:
            raise RuntimeError(f"{title} missing default or signed score, got {scores}")
        grants = re.findall(r"JKX_ARSENAL_PICKUP source=(990[1234]) slot=9 ammo_only=1 granted=\d before=(\d+) after=(\d+)",
                            section)
        if grants != [("9901", "8", "9"), ("9902", "9", "10"), ("9903", "0", "1")]:
            raise RuntimeError(f"{title} hidden pickups must grant once in order and retry only rejected grants, got {grants}")
    print("Both SP target variants passed delay, automatic, timer, counter, random, score, give and parameter checks on Pit")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    run(parser.parse_args().q4)
