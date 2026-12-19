"""Exercise campaign joins, nested INSERT, removal and pending actor events across a save."""
import argparse
from pathlib import Path
import re
import sys
import uuid

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run


# Use the same callback and waitForThread path as converted AFFECT / DO / WAIT.
# Release both leaves only after replacing one actor's work in the restored world.
SCRIPT = """
void restoreLeaf(entity actor) {
    sys.println("RESTORE_TASK leaf_wait_" + actor.getKey("name"));
    while (!actor.getFloatKey("resume_leaf")) { sys.waitFrame(); }
    sys.println("RESTORE_TASK leaf_done_" + actor.getKey("name"));
}
void restoreBranch(entity actor) {
    float child = thread restoreLeaf(actor);
    sys.waitForThread(child);
    sys.println("RESTORE_TASK branch_done_" + actor.getKey("name"));
}
void restoreRoot(entity actor) {
    float child = thread restoreBranch(actor);
    sys.waitForThread(child);
    sys.println("RESTORE_TASK root_done_" + actor.getKey("name"));
}
void restoreReplacement(entity actor) {
    sys.println("RESTORE_TASK replaced_" + actor.getKey("name"));
}
void restoreDelayed(entity actor) {
    sys.println("RESTORE_TASK delayed_" + actor.getKey("name"));
}
void restoreOuter(entity actor) {
    float deadline = sys.getTime() + 2.4;
    sys.println("RESTORE_TASK outer_wait");
    sys.wait(2.4);
    if (sys.getTime() < deadline) { sys.println("RESTORE_TASK early_outer"); }
    sys.println("RESTORE_TASK outer_done");
}
void restoreInner(entity actor) {
    sys.println("RESTORE_TASK inner_wait");
    sys.wait(1.5);
    sys.println("RESTORE_TASK inner_done");
}
void restoreMiddle(entity actor) {
    sys.println("RESTORE_TASK middle_insert");
    actor.jkxInsertAffect("stack", "restoreInner", "fixture:self");
    sys.println("RESTORE_TASK middle_done");
}
void restoreOrphanLeaf(entity actor) {
    sys.println("RESTORE_TASK orphan_wait");
    sys.wait(4);
    sys.println("RESTORE_TASK stale_leaf");
}
void restoreOrphan(entity actor) {
    float child = thread restoreOrphanLeaf(actor);
    actor.setKey("leaf_thread", "" + child);
    sys.waitForThread(child);
    sys.println("RESTORE_TASK stale_root");
}
void restoreObserver(entity actor) {
    float child = $task_gone.getFloatKey("leaf_thread");
    if (!child) { sys.println("RESTORE_TASK no_child"); return; }
    sys.println("RESTORE_TASK observer_wait");
    sys.waitForThread(child);
    sys.println("RESTORE_TASK observer_done");
}
void beginRestoreTasks() {
    $player1.setKey("task_stamp", "@STAMP@");
    $player1.jkxAffect("keeper", "restoreRoot", "fixture:keep");
    $player1.jkxAffect("replaced", "restoreRoot", "fixture:cancel");
    $player1.jkxAffect("stack", "restoreOuter", "fixture:stack");
    $player1.jkxAffect("orphan", "restoreOrphan", "fixture:orphan");
    sys.waitFrame();
    $player1.jkxAffect("observer", "restoreObserver", "fixture:observer");
    $player1.jkxInsertAffect("stack", "restoreMiddle", "fixture:insert");
}
void markAfterSave() {
    $player1.setKey("task_stamp", "changed");
    sys.println("RESTORE_TASK changed");
}
void verifyRestoreTasks() {
    if ($player1.getKey("task_stamp") != "@STAMP@") { return; }
    sys.println("RESTORE_TASK restored");
    $player1.jkxAffect("replaced", "restoreReplacement", "fixture:replace");
    $task_gone.remove();
    sys.wait(0.1);
    $task_keep.setKey("resume_leaf", "1");
    $task_cancel.setKey("resume_leaf", "1");
}
"""


def run(q4, title):
    label = "task_restore_" + title
    config = PROFILE / "jkx/configs"
    config.mkdir(parents=True, exist_ok=True)
    script = config / (label + ".script")
    cfg = config / (label + ".cfg")
    source = SCRIPT.replace("@STAMP@", uuid.uuid4().hex)
    commands = ["developer 1", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
                "com_showFPS 1", "com_showLightCount 1"]
    if title == "jk2":
        commands += ["devmap jk2/pit", "waitMsec 1000", "remove tavion"]
        source = "scriptEvent void jkxInsertAffect(string target, string callback, string source);\n" + source
        source = "scriptEvent void jkxAffect(string target, string callback, string source);\n" + source
    else:
        commands += ["devmap jk3/yavin1b", "waitMsec 10000"]
    commands += [
        "god", "notarget", "spawn script_runner name task_keep source_script_targetname keeper",
        "spawn script_runner name task_cancel source_script_targetname replaced",
        "spawn script_runner name task_stack source_script_targetname stack",
        "spawn script_runner name task_observer source_script_targetname observer",
        "spawn script_runner name task_gone source_script_targetname orphan function restoreDelayed delay 2 count 1",
        "spawn script_runner name task_delay function restoreDelayed delay 3 count 1", "wait 6",
        f"testMission call beginRestoreTasks configs/{script.name}", "trigger task_delay", "trigger task_gone",
        "waitMsec 350",
        f"saveGame {label}", "wait 15", "testMission call markAfterSave", "wait 5",
        f"loadGame {label}", "wait 15", "testMission call verifyRestoreTasks", "waitMsec 3400",
        "trigger task_delay", "waitMsec 3300", "echo TASK_RESTORE_END", "quit",
    ]
    with script.open("x", encoding="ascii") as output:
        output.write(source)
    try:
        with cfg.open("x", encoding="ascii") as output:
            output.write("\n".join(commands) + "\n")
        try:
            (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
            log = native_run(RUNTIME / "openQ4-client_x64.exe", RUNTIME, q4.resolve(strict=True),
                             PROFILE, ROOT / ".tmp/jkx/runtime-cache", label,
                             ["+exec", "configs/" + cfg.name], 180, visible=True)
        finally:
            cfg.unlink()
    finally:
        script.unlink()
    events = re.findall(r"^RESTORE_TASK (\w+)", log, re.M)
    print(title, events)
    # Independent receivers may run in either order. The waiter must be released on removal,
    # before the inserted callback completes and well before the vanished leaf's old deadline.
    waiting = ["leaf_wait_task_cancel", "leaf_wait_task_keep", "outer_wait", "middle_insert",
               "inner_wait", "orphan_wait", "observer_wait"]
    if (sorted(events[:len(waiting)]) != sorted(waiting) or
            events[len(waiting):len(waiting) + 2] != ["changed", "restored"] or
            sorted(events[len(waiting) + 2:len(waiting) + 4]) != ["observer_done", "replaced_task_cancel"] or
            events[len(waiting) + 4:] != ["leaf_done_task_keep", "branch_done_task_keep", "root_done_task_keep",
                                         "inner_done", "middle_done", "outer_done", "delayed_task_delay"] or
            "TASK_RESTORE_END" not in log):
        raise RuntimeError(f"{title} task restore failed, see {PROFILE}/jkx/logs/{label}.log")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--title", choices=("jk2", "jk3"))
    args = parser.parse_args()
    for campaign in (args.title,) if args.title else ("jk2", "jk3"):
        run(args.q4, campaign)
