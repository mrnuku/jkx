# Copyright (C) 2026 JKX
"""IB11 live Academy probes for duplicate ICARUS mover aliases."""
import re


# AssociateEntity replaces the earlier script_targetname registration. These
# are source IDs in registration order, followed by MOVE offsets in the IBI.
MOVERS = {
    "t3_stamp": (571, (
        ("crane_1", 7, 574, 481, 570),
        ("crane_2", 6, 266, 1202, 1291),
        ("crane_3", 5, 265, 1923, 2012),
        ("crane_4", 4, 264, 2644, 2733),
    )),
    "taspir2": (318, (("ore_1", 317, 322, 85, 174),)),
}

SAMPLE = """scriptEvent entity jkxAffectReceiver(string target);
void ibMover(entity runner, string aliasName, entity oldMover, entity winner,
             string firstTask, string secondTask) {
    entity cpStart = sys.getEntity("q3_ref_tag_cp1");
    entity cpEnd = sys.getEntity("q3_ref_tag_cp2");
    if (!cpStart || !cpEnd || !oldMover || !winner) { return; }
    vector initial = oldMover.getOrigin();
    vector pos = winner.getOrigin();
    vector low = cpStart.getOrigin();
    vector high = cpEnd.getOrigin();
    sys.println("IB_RECEIVER " + aliasName + " " + winner.getName() + " task " +
                winner.getKey("script_move_task") + " origin " + pos);
    if (runner.jkxAffectReceiver(aliasName) != winner ||
        oldMover.getKey("source_script_targetname") != aliasName ||
        oldMover.getKey("script_move_task") != "" ||
        oldMover.jkxTaskBound("move1", "jk3::icarus_group_" + firstTask) ||
        oldMover.jkxTaskBound("move2", "jk3::icarus_group_" + secondTask) ||
        !winner.jkxTaskBound("move1", "jk3::icarus_group_" + firstTask) ||
        !winner.jkxTaskBound("move2", "jk3::icarus_group_" + secondTask) ||
        winner.getKey("script_move_task") != secondTask) { return; }
    if (pos_y <= low_y || pos_y >= high_y ||
        sys.vecLength(initial - oldMover.getVectorKey("source_origin")) > 0.1) { return; }
    sys.println("IB_Y " + aliasName + " " + pos_y);
}
"""


def script(level):
    source, movers = MOVERS[level]
    rows = [SAMPLE, "void ibSample() {",
            f'    entity runner = sys.getEntity("q3_runner_{source}");',
            '    if (!runner || runner.getKey("count") != "0") { return; }']
    if level == "t3_stamp":
        rows += ['    entity startSpot = sys.getEntity("q3_start_480");',
                 '    if (!startSpot || !startSpot.getFloatKey("spawn_target_fired")) { return; }']
    else:
        rows += ['    entity intro = sys.getEntity("q3_runner_328");',
                 '    if (!intro || intro.getKey("count") != "0") { return; }']
    for alias, old, new, first, second in movers:
        rows.append(f'    ibMover(runner, "{alias}", sys.getEntity("q3_mover_{old}"), '
                    f'sys.getEntity("q3_mover_{new}"), "runner_{source}_{first}", "runner_{source}_{second}");')
    return "\n".join(rows + ["}", ""])


CASES = {level: script(level) for level in MOVERS}


def commands(level, unit):
    yield from ["developer 1", "d_icarus 2", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
                "com_showFPS 1", "com_showLightCount 1", "devmap jk3/" + level, "waitMsec 16000", "notarget", "god",
                "fs_debug 1", f"touchFile maps/jk3/{level}.script", "fs_debug 0"]
    if level == "taspir2":
        # trigger_once -> pre_taunt4 -> run_ore_move, then seven seconds to ore_1.
        yield from ["trigger q3_trigger_335", "waitMsec 23000"]
    else:
        # ClientSpawn fires set_cranes. The fourth crane starts at 28 seconds.
        yield "waitMsec 15000"
    yield from [f"testMission call ibSample {unit}", "waitMsec 800", "testMission call ibSample",
                "wait 10", "echo IB_DONE", "quit"]


def check(level, log):
    for alias, *_ in MOVERS[level][1]:
        ys = re.findall(rf"^IB_Y {alias} (-?\d+(?:\.\d+)?)\s*$", log, re.M)
        if len(ys) != 2 or float(ys[1]) <= float(ys[0]):
            raise RuntimeError(f"{level} expected advancing cp1 to cp2 on last {alias} receiver, got {ys}")
