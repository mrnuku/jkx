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


CHECKPOINT = """
void ibCheckpoint() {
    entity firstCrane = sys.getEntity("q3_mover_574");
    entity lastCrane = sys.getEntity("q3_mover_264");
    if (!firstCrane || !lastCrane) { return; }
    sys.println("IB_CHECKPOINT " + sys.getTime() + " first=[" + firstCrane.getKey("script_move_task") +
                "] fourth=[" + lastCrane.getKey("script_move_task") + "]");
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
    return "\n".join(rows + ["}", CHECKPOINT if level == "t3_stamp" else ""])


CASES = {level: script(level) for level in MOVERS}


def commands(level, unit):
    yield from ["developer 1", "d_icarus 2", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
                "com_showFPS 1", "com_showLightCount 1", "devmap jk3/" + level,
                "waitMsec 9500" if level == "t3_stamp" else "waitMsec 16000", "notarget", "god",
                "fs_debug 1", f"touchFile maps/jk3/{level}.script", "fs_debug 0"]
    if level == "taspir2":
        # trigger_once -> pre_taunt4 -> run_ore_move, then seven seconds to ore_1.
        yield from ["trigger q3_trigger_335", "waitMsec 23000"]
    else:
        # ClientSpawn fires set_cranes. Save after the first AFFECT and
        # before the fourth. Map startup may already have advanced the clock.
        yield from [f"testMission call ibCheckpoint {unit}", "wait 4",
                    "testMission q3_mover_574", "testMission q3_mover_264",
                    "testAutoSave ib_cranes", "waitMsec 1500", "testMission q3_mover_574",
                    "loadGame ib_cranes", "wait 6", "echo IB_RESTORED",
                    "testMission q3_mover_574", "testMission q3_mover_264", "testMission call ibCheckpoint",
                    "waitMsec 21500"]
    sample = "testMission call ibSample"
    yield from [sample if level == "t3_stamp" else f"{sample} {unit}", "waitMsec 800", sample,
                "wait 10", "echo IB_DONE", "quit"]


def check(level, log):
    if level == "t3_stamp":
        before, restored, after = log.partition("IB_RESTORED")
        if not restored or "TEST_AUTOSAVE slot=ib_cranes saved=1" not in before or "Game Map Init SaveGame" not in before:
            raise RuntimeError("Crane route was not restored from the installed save")
        for section in (before, after):
            if not re.search(r"^IB_CHECKPOINT [\d.]+ first=\[runner_571_570\] fourth=\[\]$", section, re.M):
                raise RuntimeError("Expected the first crane moving and the fourth still pending around reload")

        def origins(mover, section):
            return [float(y) for y in re.findall(
                rf"^testMission: name=q3_mover_{mover} .*?origin=\(\s*[-.\d]+\s+([-.\d]+)", section, re.M)]

        prior = origins(574, before)
        resumed = origins(574, after)
        if len(prior) != 2 or len(resumed) != 1 or not prior[0] <= resumed[0] < prior[1]:
            raise RuntimeError(f"Expected first crane to rewind, got {prior} and {resumed}")
        pending = origins(264, before)
        if len(pending) != 1 or pending != origins(264, after):
            raise RuntimeError("Fourth crane moved before the pending AFFECT")
    for alias, *_ in MOVERS[level][1]:
        ys = re.findall(rf"^IB_Y {alias} (-?\d+(?:\.\d+)?)\s*$", log, re.M)
        if len(ys) != 2 or float(ys[1]) <= float(ys[0]):
            raise RuntimeError(f"{level} expected advancing cp1 to cp2 on last {alias} receiver, got {ys}")
