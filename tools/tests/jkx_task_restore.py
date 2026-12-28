# Copyright (C) 2026 JKX
"""Exercise campaign joins, nested INSERT, removal and pending actor events across a save."""
import argparse
from pathlib import Path
import re
import sys
import uuid

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run


# Use the actual join helper declared by the Academy map script. The marker
# is deliberately distant so the inner WAIT saves with movement outstanding.
ACADEMY_NAV = """
void restoreNavInner(entity actor) {
    string serial = actor.getKey("navtask_fixture");
    sys.println("RESTORE_NAV join " + serial);
    if (!jkxIcarusJoinNavGoal(actor, actor.getKey("navgoal_task"), 0, serial)) { return; }
    if (actor.getKey("navgoal_serial") != serial) { return; }
    sys.println("RESTORE_NAV arrived " + serial);
}
void restoreNavMiddle(entity actor) {
    actor.jkxInsertAffect("nav_actor", "restoreNavInner", "fixture:nav_inner");
    sys.println("RESTORE_NAV middle " + actor.getKey("navgoal_serial"));
}
void restoreNavOuter(entity actor) {
    if (!actor.jkxSetActor("SET_BEHAVIOR_STATE", 5)) { return; }
    if (actor.jkxStartNavGoal("fixture_goal") != 0) { return; }
    actor.setKey("navtask_fixture", actor.getKey("navgoal_serial"));
    sys.println("RESTORE_NAV start " + actor.getKey("navgoal_serial"));
    actor.jkxInsertAffect("nav_actor", "restoreNavMiddle", "fixture:nav_middle");
    sys.println("RESTORE_NAV outer " + actor.getKey("navgoal_serial"));
}
"""

GROUP_SCRIPT = """
// The binding belongs to the receiver, even when a different callback
// issues DO and its thread is saved partway through the matching WAIT.
float icarus_group_restore_123_do(entity owner) {
    if (owner != sys.getEntity("task_groups")) { return 0; }
    sys.println("RESTORE_GROUP entered");
    sys.waitFrame();
    owner.setKey("group_started", "1");
    return 1;
}
float icarus_group_restore_123_wait(entity owner) {
    if (!owner.getFloatKey("group_started")) { return 0; }
    sys.println("RESTORE_GROUP waiting");
    while (!owner.getFloatKey("group_release")) { sys.waitFrame(); }
    sys.println("RESTORE_GROUP released");
    return 1;
}
float icarus_group_restore_456_do(entity owner) {
    owner.setKey("group_runs", "" + (owner.getFloatKey("group_runs") + 1));
    return 1;
}
float icarus_group_restore_456_wait(entity owner) {
    return owner.getFloatKey("group_runs") == 2;
}
"""

# Use the same callback and waitForThread path as converted AFFECT / DO / WAIT.
# Release both leaves only after replacing one actor's work in the restored world.
SCRIPT = """
void restoreRoutedEffect(entity owner) {
    sys.println("RESTORE_ROUTE effect_" + owner.getName());
}
void captureRestoreRoutes() {
    entity keep = sys.getEntity("route_keep");
    entity first = sys.getEntity("route_first");
    if (!keep || !first) { return; }
    if ($player1.jkxRouteAffect("fixture_keep", "fixture:901", $player1, "") != keep) { return; }
    if ($player1.jkxRouteAffect("fixture_keep", "fixture:902", $player1, "") != keep) { return; }
    if ($player1.jkxRouteAffect("fixture_shadow", "fixture:903", $player1, "") != first) { return; }
    if ($player1.jkxRouteAffect("fixture_shadow", "fixture:904", $player1, "") != first) { return; }
    if ($player1.jkxRouteAffect("fixture_late", "fixture:905", $player1, "")) { return; }
    if ($player1.jkxRouteAffect("fixture_late", "fixture:906", $player1, "")) { return; }
    sys.println("RESTORE_ROUTE captured");
}
void dispatchRestoreRoutes() {
    entity keep = sys.getEntity("route_keep");
    entity first = sys.getEntity("route_first");
    sys.setSpawnArg("name", "route_second");
    sys.setSpawnArg("source_script_targetname", "fixture_shadow");
    entity second = sys.spawn("script_runner");
    sys.setSpawnArg("name", "route_late");
    sys.setSpawnArg("source_script_targetname", "fixture_late");
    entity late = sys.spawn("script_runner");
    if (!keep || !first || !second || !late) { return; }
    // Independent lookups see the new aliases. Neither previously routed
    // command may switch receivers, even when the first actor still exists.
    if ($player1.jkxAffectReceiver("fixture_shadow") != second) { return; }
    if ($player1.jkxAffectReceiver("fixture_late") != late) { return; }
    // Event_LoopSound deletes this key on clear. Seed the observable state
    // without playing extra audio over the simultaneous voice fixture.
    keep.setKey("scriptLoopSound", "keep");
    first.setKey("scriptLoopSound", "first");
    second.setKey("scriptLoopSound", "second");
    late.setKey("scriptLoopSound", "late");
    $player1.jkxAffect("fixture_shadow", "restoreRoutedEffect", "fixture:903");
    if (!$player1.jkxInsertLoopClear("fixture_shadow", "fixture:904")) { return; }
    $player1.jkxAffect("fixture_late", "restoreRoutedEffect", "fixture:905");
    if (!$player1.jkxInsertLoopClear("fixture_late", "fixture:906")) { return; }
    if (first.getKey("scriptLoopSound") != "first") { return; }
    if (second.getKey("scriptLoopSound") != "second") { return; }
    if (late.getKey("scriptLoopSound") != "late") { return; }
    if (!$player1.jkxInsertLoopClear("fixture_keep", "fixture:902")) { return; }
    if (keep.getKey("scriptLoopSound") != "") { return; }
    sys.println("RESTORE_ROUTE continued");
    $player1.jkxAffect("fixture_keep", "restoreRoutedEffect", "fixture:901");
}
void restoreGroups(entity owner) {
    entity peer = sys.getEntity("task_group_peer");
    if (!owner.jkxTaskBound("Gate", "icarus_group_restore_123")) { return; }
    if (owner.jkxTaskBound("gate", "icarus_group_restore_123")) { return; }
    if (peer.jkxCallTask("Gate", 1) != -1) { return; }
    if (owner.jkxCallTask("gate", 0) != 0) { return; }
    peer.jkxBindTask("Gate", "icarus_group_restore_456");
    owner.jkxBindTask("gate", "icarus_group_restore_456");
    if (owner.jkxCallTask("Gate", 0) != 1) { return; }
    if (!owner.getFloatKey("group_started")) { return; }
    sys.println("RESTORE_GROUP returned");
    if (owner.jkxCallTask("Gate", 1) != 1) { return; }
    if (!owner.getFloatKey("group_release")) { return; }
    // Resume the same child thread that inherited the routing table.
    dispatchRestoreRoutes();
    if (!owner.jkxTaskBound("Gate", "icarus_group_restore_123")) { return; }
    if (!owner.jkxTaskBound("gate", "icarus_group_restore_456")) { return; }
    if (!peer.jkxTaskBound("Gate", "icarus_group_restore_456")) { return; }
    owner.jkxBindTask("Gate", "icarus_group_restore_456");
    if (owner.jkxTaskBound("Gate", "icarus_group_restore_123")) { return; }
    if (owner.jkxCallTask("Gate", 0) != 1) { return; }
    if (owner.jkxCallTask("Gate", 1) != 0) { return; }
    if (owner.jkxCallTask("Gate", 0) != 1) { return; }
    if (owner.jkxCallTask("Gate", 1) != 1) { return; }
    if (peer.getFloatKey("group_runs")) { return; }
    owner.jkxBindTask("Gate", "icarus_group_restore_invalid");
    if (!owner.jkxTaskBound("Gate", "icarus_group_restore_456")) { return; }
    owner.jkxBindTask("Gate", "");
    if (owner.jkxCallTask("Gate", 1) != -1) { return; }
    if (owner.jkxCallTask("gate", 1) != 1) { return; }
    sys.println("RESTORE_GROUP replaced");
}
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
void restoreWorker(entity receiver) {
    sys.println("RESTORE_WORKER start");
    sys.wait(1.5);
    receiver.setKey("worker_done", "1");
    sys.println("RESTORE_WORKER complete");
}
void restoreDetached(entity receiver) {
    float worker = thread restoreWorker(receiver);
    sys.jkxWait(2);
    float elapsed = sys.getTime() - receiver.getFloatKey("worker_return");
    if (elapsed < 1.999 || elapsed > 2.15) { return; }
    sys.waitForThread(worker);
    sys.println("RESTORE_WORKER resumed");
}
void restoreWorkerInsert(entity receiver) {
    sys.println("RESTORE_WORKER insert");
    sys.wait(1.8);
    if (!receiver.getFloatKey("worker_done")) { return; }
    receiver.setKey("worker_return", "" + sys.getTime());
    sys.println("RESTORE_WORKER return");
}
void restoreDirectChild(entity receiver) {
    sys.println("RESTORE_DIRECT start_" + receiver.getName());
    sys.wait(4);
    if (receiver == $player1) {
        sys.println("RESTORE_DIRECT activator_child");
    } else {
        sys.println("RESTORE_DIRECT stale_child");
    }
}
void restoreDirect(entity receiver) {
    float child = thread restoreDirectChild(receiver);
    receiver.setKey("direct_thread", "" + child);
    sys.waitForThread(child);
    if (receiver == $player1) {
        sys.println("RESTORE_DIRECT activator_parent");
    } else {
        sys.println("RESTORE_DIRECT stale_parent");
    }
}
void restoreActivatorInsert(entity receiver) {
    if (receiver != $player1 || !receiver.getFloatKey("direct_thread")) { return; }
    sys.println("RESTORE_DIRECT interrupt");
    sys.wait(4.8);
    sys.println("RESTORE_DIRECT return");
}
void restoreRepeat(entity receiver) {
    if (receiver.getFloatKey("second_done")) {
        sys.println("RESTORE_REPEAT third_start");
        sys.jkxWait(0.4);
        receiver.setKey("third_done", "" + sys.getTime());
        sys.println("RESTORE_REPEAT third_done");
    } else if (receiver.getFloatKey("repeated")) {
        sys.println("RESTORE_REPEAT second_start");
        sys.jkxWait(2);
        receiver.setKey("second_done", "1");
        sys.println("RESTORE_REPEAT second_done");
    } else {
        receiver.setKey("repeated", "1");
        sys.println("RESTORE_REPEAT first_start");
        float duration = 0.8 + sys.random(0.2);
        sys.jkxWait(duration);
        float elapsed = sys.getTime() - receiver.getFloatKey("third_done");
        if (elapsed < duration - 0.001 || elapsed > duration + 0.15) { return; }
        sys.println("RESTORE_REPEAT first_done");
    }
}
void restoreParm(entity actor) {
    sys.println("RESTORE_PARM start");
    if (!actor.jkxWaitForParm(16)) { return; }
    float elapsed = sys.getTime() - actor.getFloatKey("parm_recalled");
    if (elapsed < 0.5 || elapsed > 0.65) { return; }
    sys.println("RESTORE_PARM done");
}
void restoreParmInsert(entity actor) {
    sys.println("RESTORE_PARM insert");
    sys.wait(1.5);
    actor.setKey("source_parm16", "2200");
    actor.setKey("parm_recalled", "" + sys.getTime());
    sys.println("RESTORE_PARM return");
}
void restoreParmChange(entity actor) {
    while (!actor.getFloatKey("parm_recalled")) { sys.waitFrame(); }
    sys.wait(0.25);
    actor.setKey("source_parm16", "500");
    sys.println("RESTORE_PARM change");
}
void restoreVariable(entity actor) {
    sys.println("RESTORE_VARIABLE pending");
    if (!actor.jkxWaitForVariable("fixtureLateWait")) { return; }
    float elapsed = sys.getTime() - actor.getFloatKey("value_recalled");
    if (elapsed < 0.499 || elapsed > 0.65) { return; }
    sys.println("RESTORE_VARIABLE done");
}
void restoreVariableInsert(entity actor) {
    sys.println("RESTORE_VARIABLE insert");
    while (!actor.getFloatKey("after_restore")) { sys.waitFrame(); }
    actor.setKey("value_recalled", "" + sys.getTime());
    sys.println("RESTORE_VARIABLE return");
}
void restoreVariableChange(entity actor) {
    while (!actor.getFloatKey("value_recalled")) { sys.waitFrame(); }
    sys.jkxWaitMS(100);
    if (!actor.jkxFloatVar("fixtureLateWait", 0, 0)) { return; }
    if (!actor.jkxFloatVar("fixtureLateWait", 1, 900000)) { return; }
    sys.println("RESTORE_VARIABLE declared");
    sys.jkxWaitMS(150);
    if (!actor.jkxFloatVar("fixtureLateWait", 1, 500)) { return; }
    sys.println("RESTORE_VARIABLE reduced");
}
void restoreClock(entity actor) {
    float duration = 800 + sys.random(200);
    sys.println("RESTORE_CLOCK pending");
    sys.jkxWaitMS(duration);
    float elapsed = (sys.getTime() - actor.getFloatKey("clock_recalled")) * 1000;
    if (elapsed < duration - 1 || elapsed > duration + 150) { return; }
    sys.println("RESTORE_CLOCK recalled");
    float restoreClockStart = sys.getTime();
    sys.jkxWaitMS(-1);
    if (!actor.jkxSetScriptParm(1, "-10")) { return; }
    if (!actor.jkxWaitForParm(1)) { return; }
    if (sys.getTime() != restoreClockStart) { return; }
    sys.jkxWaitMS(0);
    if (sys.getTime() <= restoreClockStart) { return; }
    sys.println("RESTORE_CLOCK done");
}
void restoreClockInsert(entity actor) {
    if (!actor.jkxSetScriptParm(2, "900000")) { return; }
    sys.println("RESTORE_CLOCK insert");
    if (!actor.jkxWaitForParm(2)) { return; }
    if (!actor.getFloatKey("after_restore")) { return; }
    actor.setKey("clock_recalled", "" + sys.getTime());
    sys.println("RESTORE_CLOCK return");
}
void restoreOuter(entity actor) {
    sys.println("RESTORE_TASK outer_wait");
    sys.jkxWait(0.9);
    float elapsed = sys.getTime() - actor.getFloatKey("middle_done");
    if (elapsed < 0.899 || elapsed > 1.05) { return; }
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
    actor.setKey("middle_done", "" + sys.getTime());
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
    entity receiver = sys.getEntity("task_gone");
    if (!receiver) { sys.println("RESTORE_TASK no_receiver"); return; }
    float child = receiver.getFloatKey("leaf_thread");
    if (!child) { sys.println("RESTORE_TASK no_child"); return; }
    sys.println("RESTORE_TASK observer_wait");
    sys.waitForThread(child);
    sys.println("RESTORE_TASK observer_done");
}
void restoreMotion(entity actor) {
    vector base = actor.getOrigin();
    float frame = 0;
    while (frame < 60) {
        actor.setKey("roff_0_" + frame + "_pos", "0 0 " + frame);
        frame++;
    }
    float token = actor.jkxStartRoff(0);
    if (token <= 0) { return; }
    sys.println("RESTORE_MEDIA roff_start");
    while (actor.jkxRoffStatus(token) > 0) { sys.waitFrame(); }
    vector delta = actor.getOrigin() - base;
    if (actor.jkxRoffStatus(token) == 0 && delta_z > 58.99 && delta_z < 59.01) {
        sys.println("RESTORE_MEDIA roff_done");
    }
}
// An INSERT must leave the interrupted receiver available until the
// explicit FLUSH. The skip sequence itself must survive that FLUSH.
void restoreFlushInsert(entity actor) {
    float token = actor.getFloatKey("fixture_voice");
    if (!token || !actor.jkxVoicePlaying(token)) { return; }
    actor.stopSound(1, 0);
    if (actor.jkxVoicePlaying(token)) { return; }
    sys.println("RESTORE_FLUSH stopped");
    actor.jkxFlushActor();
    sys.waitFrame();
    sys.firstPerson();
    sys.println("RESTORE_FLUSH continued");
}
void restoreFlushOuter(entity actor) {
    sys.println("RESTORE_FLUSH waiting");
    while (!actor.getFloatKey("flush_release")) { sys.waitFrame(); }
    float token = actor.jkxVoice("@VOICE@", 2);
    if (!token) { return; }
    actor.setKey("fixture_voice", "" + token);
    sys.wait(0.8);
    sys.println("RESTORE_FLUSH stale");
}
void restoreSkipReceiver(entity actor) {
    actor.jkxInsertAffect("fixture_flush", "restoreFlushInsert", "fixture:flush_insert");
}
void beginRestoreSkip() {
    // Keep the receiver outside the camera scope. Cancelling just that
    // scope must not count as flushing the receiver's suspended callback.
    entity actor = sys.getEntity("task_flush");
    actor.setKey("flush_release", "1");
    while (!actor.getFloatKey("fixture_voice")) { sys.waitFrame(); }
    if (!sys.jkxRegisterCinematicSkip("fixture_skip")) { sys.println("flush registry failed"); return; }
    if (!sys.jkxCameraBegin("", 90)) { sys.println("flush camera failed"); return; }
    sys.println("RESTORE_FLUSH armed");
    sys.wait(0.8);
    sys.println("RESTORE_FLUSH stale_camera");
}
void restoreVoice(entity actor) {
    float duration = actor.startSoundShader("@VOICE@", 1);
    if (duration < 1) { return; }
    float deadline = sys.getTime() + duration;
    sys.println("RESTORE_MEDIA voice_start");
    sys.wait(duration);
    if (sys.getTime() >= deadline && sys.getTime() < deadline + 0.1) {
        sys.println("RESTORE_MEDIA voice_done");
    }
}
float fixtureWorldStart;
void restoreWorld(entity owner) {
    float elapsed = sys.getTime() - fixtureWorldStart;
    if (elapsed < 0.099 || elapsed > 0.2) {
        sys.println("RESTORE_WORLD bad_time " + elapsed);
    }
    sys.println("RESTORE_WORLD " + owner.getName());
    if (!owner.jkxSetActor("SET_ENEMY_TEAM", 2)) { return; }
    if (!owner.jkxWaitForParm(1)) { return; }
    if (!owner.setNamedEnemy("fixture_warden")) { return; }
    if (!owner.jkxSetActor("SET_LOCKED_ENEMY", 1)) { return; }
    if (owner.getKey("script_enemy_team") != "" || owner.getKey("script_enemy") == "") { return; }
    sys.println("RESTORE_WARDEN resumed");
}
void restorePersonal(entity owner) {
    sys.println("RESTORE_RUNNER " + owner.getName());
}
void restoreIdentity(entity owner) {
    if (owner != sys.getEntity("task_identity")) { return; }
    entity user = sys.getEntity("task_user");
    entity personal = sys.getEntity("task_personal");
    if (!user || !personal || owner.getKey("script_enemy") == "") { return; }
    if (owner.getKey("script_enemy") != personal.getKey("script_enemy")) { return; }
    string relayName = "task_relay_b";
    if (owner.getFloatKey("count")) { relayName = "task_relay_a"; }
    entity sender = sys.getEntity(relayName);
    if (!sender || sender.getFloatKey("authored_kill")) { return; }
    if (owner.jkxTestTextVar("SET_ENEMY", 1, sender.getKey("source_targetname")) != 1) { return; }
    owner.jkxKill("enemy", "fixture:kill");
    if (!sender.getFloatKey("authored_kill")) { return; }
    owner.removeNamedTarget("enemy", "fixture:remove");
    sys.wait(0.2);
    if (sys.getEntity(relayName)) { return; }
    if (!user || user.getFloatKey("authored_kill")) { return; }
    if (owner.jkxTestTextVar("SET_ENEMY", 1, "fixture_relay_a") != -1) { return; }
    sys.println("RESTORE_RUNNER " + relayName);
    if (relayName == "task_relay_a") {
        user.useNamedTarget("fixture_relay_b", "fixture:repeat");
    }
}
void beginRestoreTasks() {
    // A native trigger has an activator but no immediate sender. In SP
    // an invalid sender must leave the runner's existing enemy alone.
    entity probe = sys.getEntity("task_probe");
    if (!probe.setNamedEnemy("fixture_relay_a")) { return; }
    string prior = probe.getKey("script_enemy");
    sys.trigger(probe);
    if (prior == "" || prior != probe.getKey("script_enemy")) { return; }
    // Both delayed runners must remember A despite a second use by B
    // while pending. Only the run_on_activator callback belongs to user.
    entity user = sys.getEntity("task_user");
    user.useNamedTarget("fixture_relay_a", "fixture:first");
    user.useNamedTarget("fixture_relay_b", "fixture:pending");
    // Change the pending callback after use but before the save. Only
    // the script linked by the map can become a future entry point.
    entity level = sys.getEntity("*4094"); // ENTITYNUM_WORLD
    entity personal = sys.getEntity("task_personal");
    if (!level || !personal) { return; }
    level.setKey("scriptBinding_scripts/tests/personal.ibi", "restorePersonal");
    personal.jkxSetScriptField("SET_USESCRIPT", "GET:SET_PARM1");
    if (personal.getKey("function") != "restoreIdentity") { return; }
    personal.jkxSetScriptParm(1, "NULL");
    personal.jkxSetScriptField("SET_USESCRIPT", "GET:SET_PARM1");
    if (personal.getKey("function") != "") { return; }
    if (personal.jkxTestTextVar("SET_USESCRIPT", 1, "NULL") != -1) { return; }
    personal.jkxSetScriptParm(1, "Tests/Personal");
    personal.jkxSetScriptField("SET_USESCRIPT", "GET:SET_PARM1");
    if (personal.getKey("function") != "restorePersonal") { return; }
    if (personal.jkxTestTextVar("SET_USESCRIPT", 1, "tests/personal") != 1) { return; }
    personal.jkxSetScriptField("SET_DELAYEDSCRIPT", "GET:SET_USESCRIPT");
    if (personal.getKey("delayed_function") != "restorePersonal") { return; }
    if (personal.jkxTestTextVar("SET_DELAYEDSCRIPT", 1, "Tests/Personal") != 1) { return; }
    // Measure from spawn itself. The console can post a runner before
    // the testMission thread has begun executing on its first tick.
    entity fixtureWorld;
    sys.setSpawnArg("name", "task_world");
    sys.setSpawnArg("world_spawn", "1");
    sys.setSpawnArg("function", "restoreWorld");
    sys.setSpawnArg("count", "3");
    sys.setSpawnArg("run_on_activator", "1");
    fixtureWorldStart = sys.getTime();
    fixtureWorld = sys.spawn("script_runner");
    sys.trigger(fixtureWorld);
    $player1.setKey("task_stamp", "@STAMP@");
    captureRestoreRoutes();
    // AFFECT registers tasks on the last receiver of a case-insensitive
    // alias before starting its callback. The task name itself retains case.
    entity groups = $player1.jkxAffectReceiver("FiXtUrE_GrOuPs");
    entity earlier = sys.getEntity("task_group_peer");
    if (!groups || !earlier || groups != sys.getEntity("task_groups")) { return; }
    if ($player1.jkxAffectReceiver("fixture_groups_missing")) { return; }
    groups.jkxBindTask("Gate", "icarus_group_restore_123");
    if (!groups.jkxTaskBound("Gate", "icarus_group_restore_123")) { return; }
    if (earlier.jkxTaskBound("Gate", "icarus_group_restore_123")) { return; }
    if ($player1.jkxTaskBound("Gate", "icarus_group_restore_123")) { return; }
    sys.println("RESTORE_GROUP bound");
    $player1.jkxAffect("fixture_groups", "restoreGroups", "fixture:groups");
    $player1.jkxAffect("parm", "restoreParm", "fixture:parm");
    $player1.jkxAffect("late_value", "restoreVariable", "fixture:variable");
    $player1.jkxAffect("clock", "restoreClock", "fixture:clock");
    $player1.jkxAffect("keeper", "restoreRoot", "fixture:keep");
    $player1.jkxAffect("worker", "restoreDetached", "fixture:worker");
    $player1.jkxAffect("replaced", "restoreRoot", "fixture:cancel");
    $player1.jkxAffect("stack", "restoreOuter", "fixture:stack");
    $player1.jkxAffect("orphan", "restoreOrphan", "fixture:orphan");
    $player1.jkxAffect("motion", "restoreMotion", "fixture:roff");
    $player1.jkxAffect("voice", "restoreVoice", "fixture:voice");
    $player1.jkxAffect("fixture_flush", "restoreFlushOuter", "fixture:flush");
    sys.waitFrame();
    $player1.jkxAffect("observer", "restoreObserver", "fixture:observer");
    $player1.jkxInsertAffect("stack", "restoreMiddle", "fixture:insert");
    $player1.jkxInsertAffect("parm", "restoreParmInsert", "fixture:parm_insert");
    $player1.jkxInsertAffect("late_value", "restoreVariableInsert", "fixture:variable_insert");
    $player1.jkxInsertAffect("clock", "restoreClockInsert", "fixture:clock_insert");
}
void markAfterSave() {
    $player1.setKey("task_stamp", "changed");
    sys.println("RESTORE_TASK changed");
}
void verifyRestoreTasks() {
    if ($player1.getKey("task_stamp") != "@STAMP@") { return; }
    sys.println("RESTORE_TASK restored");
    entity groups = sys.getEntity("task_groups");
    groups.setKey("group_release", "1");
    entity clockActor = sys.getEntity("task_clock");
    if (clockActor.getKey("source_parm2") != "900000") { return; }
    clockActor.setKey("after_restore", "1");
    if (!clockActor.jkxSetScriptParm(2, "0")) { return; }
    entity lateActor = sys.getEntity("task_late_value");
    lateActor.setKey("after_restore", "1");
    thread restoreVariableChange(lateActor);
    $player1.jkxInsertAffect("worker", "restoreWorkerInsert", "fixture:worker_insert");
    entity motion = sys.getEntity("task_motion");
    vector offset = motion.getOrigin() - motion.getVectorKey("roff_base_origin");
    if (motion.getFloatKey("roff_active") && offset_z > 0 && offset_z < 59) {
        sys.println("RESTORE_MEDIA moving");
    }
    $player1.jkxAffect("replaced", "restoreReplacement", "fixture:replace");
    entity removed = sys.getEntity("task_gone");
    removed.remove();
    entity direct = sys.getEntity("task_direct");
    entity activatorRunner = sys.getEntity("task_activator");
    entity otherRunner = sys.getEntity("task_interrupter");
    if (!direct || !activatorRunner || !otherRunner) { return; }
    float child = direct.getFloatKey("direct_thread");
    if (!child || !$player1.getFloatKey("direct_thread")) { return; }
    float deadline = sys.getTime() + 0.5;
    direct.remove();
    activatorRunner.remove();
    otherRunner.remove();
    sys.waitForThread(child);
    if (sys.getTime() > deadline) { return; }
    if (sys.getEntity("task_direct")) { return; }
    if (sys.getEntity("task_activator")) { return; }
    if (sys.getEntity("task_interrupter")) { return; }
    sys.println("RESTORE_DIRECT released");
    sys.wait(0.1);
    if (sys.getEntity("task_gone")) { sys.println("RESTORE_TASK stale_receiver"); }
    entity kept = sys.getEntity("task_keep");
    entity cancelled = sys.getEntity("task_cancel");
    kept.setKey("resume_leaf", "1");
    cancelled.setKey("resume_leaf", "1");
    // Allocating a different slot leaves parm1 empty, which now reads as zero.
    entity worldRunner = sys.getEntity("task_world");
    worldRunner.setKey("source_parm2", "1");
    thread restoreParmChange(sys.getEntity("task_parm"));
    entity repeated = sys.getEntity("task_repeat");
    while (!repeated.getFloatKey("second_done")) { sys.waitFrame(); }
    sys.wait(0.2);
    sys.trigger(repeated);
}
"""


def run(q4, title):
    label = "task_restore_" + title
    config = PROFILE / "jkx/configs"
    config.mkdir(parents=True, exist_ok=True)
    script = config / (label + ".script")
    cfg = config / (label + ".cfg")
    if title == "jk3":
        source = "namespace jk3 {\n" + GROUP_SCRIPT + "}\n" + SCRIPT.replace(
            '"icarus_group_restore_', '"jk3::icarus_group_restore_')
    else:
        source = GROUP_SCRIPT + SCRIPT
    source = source.replace("@STAMP@", uuid.uuid4().hex)
    commands = ["developer 1", "timescale 1", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
                "com_showFPS 1", "com_showLightCount 1"]
    map_script = "" if title == "jk2" else (RUNTIME / "jkx/maps/jk3/yavin1b.script").read_text(
        encoding="utf-8", errors="replace")
    for result, event, signature in (
        ("entity", "jkxRouteAffect", "string target, string source, entity keeper, string group"),
        ("float", "jkxInsertLoopClear", "string target, string source"),
        ("entity", "jkxAffectReceiver", "string target"),
        ("void", "jkxFlushActor", ""),
        ("float", "jkxRegisterCinematicSkip", "string sourceScript"),
        ("float", "jkxCameraBegin", "string tag, float angle"),
        ("float", "jkxVoice", "string shader, float mode"),
        ("float", "jkxVoicePlaying", "float token"),
        ("void", "jkxBindTask", "string name, string binding"),
        ("float", "jkxTaskBound", "string name, string binding"),
        ("float", "jkxCallTask", "string name, float join"),
        ("float", "jkxSetScriptField", "string field, string value"),
        ("float", "jkxTestTextVar", "string field, float kind, string literal"),
        ("void", "useNamedTarget", "string target, string source"),
        ("void", "jkxKill", "string target, string source"),
        ("void", "removeNamedTarget", "string target, string source"),
        ("float", "jkxSetActor", "string field, float value"),
        ("float", "setNamedEnemy", "string target"),
        ("float", "jkxWaitForParm", "float slot"),
        ("float", "jkxWaitForVariable", "string name"),
        ("float", "jkxSetScriptParm", "float slot, string value"),
        ("float", "jkxFloatVar", "string name, float operation, float value"),
        ("void", "jkxWait", "float seconds"),
        ("void", "jkxWaitMS", "float milliseconds"),
    ):
        if not re.search(rf"\bscriptEvent\s+{result}\s+{event}\s*\(", map_script):
            source = f"scriptEvent {result} {event}({signature});\n" + source
    if title == "jk2":
        commands += ["devmap jk2/pit", "waitMsec 1000", "remove tavion"]
        source = "scriptEvent float jkxStartRoff(float clip);\nscriptEvent float jkxRoffStatus(float token);\n" + source
        source = "scriptEvent void jkxInsertAffect(string target, string callback, string source);\n" + source
        source = "scriptEvent void jkxAffect(string target, string callback, string source);\n" + source
    else:
        commands += ["devmap jk3/yavin1b", "waitMsec 10000",
                     'spawn rosh_penin_noforce name nav_receiver source_script_targetname nav_actor title jk3 '
                     'ignore_enemies 1 neverDormant 1 origin "304 -4800 475"',
                     'spawn script_runner name nav_destination navgoal_name fixture_goal origin "944 -4800 475"']
        # Older staged maps passed the serial itself. Current exports pass
        # the receiver key so a replacement cannot be cleared by a stale join.
        navigation = ACADEMY_NAV
        if "float status, string groupKey" in map_script:
            navigation = navigation.replace(', 0, serial)', ', 0, "navtask_fixture")')
        source = navigation + source.replace(
            'sys.println("RESTORE_TASK inner_wait");',
            'sys.println("RESTORE_TASK inner_wait");\n'
            '    $player1.jkxAffect("nav_actor", "restoreNavOuter", "fixture:nav_outer");')
    source = source.replace("@VOICE@", "sound/jk2/kejim_post_cue_2" if title == "jk2" else "sound/jk3/yavin1_cue_22")
    commands += [
        "god", "notarget", "spawn script_runner name task_keep source_script_targetname keeper",
        "spawn script_runner name task_cancel source_script_targetname replaced",
        "spawn script_runner name task_group_peer source_script_targetname FIXTURE_GROUPS",
        "spawn script_runner name task_groups source_script_targetname fixture_groups",
        "spawn script_runner name route_keep source_script_targetname fixture_keep",
        "spawn script_runner name route_first source_script_targetname fixture_shadow",
        "spawn script_runner name task_stack source_script_targetname stack",
        "spawn script_runner name task_observer source_script_targetname observer",
        "spawn script_runner name task_voice source_script_targetname voice",
        "spawn script_runner name task_flush source_script_targetname fixture_flush",
        'spawn func_mover name task_motion source_script_targetname motion solid 0 mins "-1 -1 -1" maxs "1 1 1" '
        'roff_mover 1 roff_0_frames 60 roff_0_interval 50',
        "spawn script_runner name task_gone source_script_targetname orphan function restoreDelayed delay 2 count 1",
        "spawn script_runner name task_direct function restoreDirect",
        "spawn script_runner name task_worker source_script_targetname worker",
        "spawn script_runner name task_activator function restoreDirect run_on_activator 1",
        "spawn script_runner name task_interrupter function restoreActivatorInsert run_on_activator 1",
        "spawn script_runner name task_parm source_script_targetname parm source_parm16 900",
        "spawn script_runner name task_late_value source_script_targetname late_value",
        "spawn script_runner name task_clock source_script_targetname clock",
        "spawn script_runner name task_repeat source_targetname fixture_warden function restoreRepeat count 3",
        "spawn script_runner name task_probe",
        "spawn script_runner name task_user health 100",
        "spawn relay name task_relay_a source_targetname fixture_relay_a source_target fixture_runner health 100",
        "spawn relay name task_relay_b source_targetname fixture_relay_b source_target fixture_runner health 100",
        "spawn script_runner name task_identity source_targetname fixture_runner function restoreIdentity delay 2 count 2",
        "spawn script_runner name task_personal source_targetname fixture_runner function restoreIdentity "
        "run_on_activator 1 delay 2 count 2",
        "spawn script_runner name task_delay function restoreDelayed delay 3 count 1", "wait 6",
        f"testMission call beginRestoreTasks configs/{script.name}",
        "trigger task_delay", "trigger task_gone",
        "trigger task_direct", "trigger task_activator", "trigger task_repeat", "wait 4",
        "trigger task_interrupter", "trigger task_repeat",
        "waitMsec 350",
        f"saveGame {label}", "wait 15", "testMission call markAfterSave", "wait 5",
        f"loadGame {label}", "wait 15", "testMission call verifyRestoreTasks", "waitMsec 3400",
        "trigger task_world", "trigger task_delay", "waitMsec 3300",
        "spawn script_runner name task_skip function restoreSkipReceiver source_script fixture_skip",
        "wait 4", "g_autoSkipCinematics 0", "testMission call beginRestoreSkip", "waitMsec 200",
        "testMission skipIf fixture_skip", "waitMsec 1400", "echo TASK_RESTORE_END", "quit",
    ]
    with script.open("x", encoding="ascii") as output:
        output.write(source)
    try:
        with cfg.open("x", encoding="ascii") as output:
            output.write("\n".join(commands) + "\n")
        try:
            (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
            log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                             PROFILE, ROOT / ".tmp/jkx/runtime-cache", label,
                             ["+set", "s_noSound", "0", "+set", "r_screen", "1", "+set", "r_mode", "-1",
                              "+set", "r_windowWidth", "1280", "+set", "r_windowHeight", "720",
                              "+exec", "configs/" + cfg.name], 180, render_api="vulkan")
        finally:
            cfg.unlink()
    finally:
        script.unlink()
    events = re.findall(r"^RESTORE_TASK (\w+)", log, re.M)
    print(title, events)
    before, _, after = log.partition("RESTORE_TASK restored")
    pending = re.findall(r"^RESTORE_FLUSH (\w+)", before, re.M)
    flushed = re.findall(r"^RESTORE_FLUSH (\w+)", after, re.M)
    if (pending != ["waiting"] or flushed != ["armed", "stopped", "continued"] or
            "testMission: skipped fixture_skip" not in after):
        raise RuntimeError(f"{title} incorrect INSERT voice stop or receiver FLUSH: {pending} -> {flushed}")
    captured = re.findall(r"^RESTORE_ROUTE (\w+)", before, re.M)
    dispatched = re.findall(r"^RESTORE_ROUTE (\w+)", after, re.M)
    if captured != ["captured"] or dispatched != ["continued", "effect_route_keep"]:
        raise RuntimeError(f"{title} AFFECT route identity across restore: {captured} -> {dispatched}")
    started = re.findall(r"^RESTORE_GROUP (\w+)", before, re.M)
    resumed = re.findall(r"^RESTORE_GROUP (\w+)", after, re.M)
    if started != ["bound", "entered", "returned", "waiting"] or resumed != ["released", "replaced"]:
        raise RuntimeError(f"{title} incorrect receiver task dispatch across restore: {started} -> {resumed}")
    runners = re.findall(r"^RESTORE_RUNNER (\w+)", after, re.M)
    if re.search(r"^RESTORE_RUNNER ", before, re.M) or runners != [
        "task_user", "task_relay_a", "task_user", "task_relay_b"
    ]:
        raise RuntimeError(f"{title} incorrect runner sender or activator after restore: {runners}")
    if title == "jk3":
        prior = re.findall(r"^RESTORE_NAV (\w+) (\d+)", before, re.M)
        resumed = re.findall(r"^RESTORE_NAV (\w+) (\d+)", after, re.M)
        serial = prior[0][1] if prior else "0"
        if (serial == "0" or prior != [("start", serial), ("join", serial)] or
                resumed != [(step, serial) for step in ("arrived", "middle", "outer")]):
            raise RuntimeError(f"Academy navigation INSERT across restore: {prior} -> {resumed}")
    # Worldspawn owns a separate one-shot runner even if activated manually.
    world = re.findall(r"^RESTORE_WORLD (\w+)", log, re.M)
    if world != ["task_world"] or "RESTORE_WORLD task_world" not in before:
        raise RuntimeError(f"{title} incorrect world spawn timing, owner or replay: {world}")
    if "RESTORE_WARDEN" in before or re.findall(r"^RESTORE_WARDEN (\w+)", after, re.M) != ["resumed"]:
        raise RuntimeError(f"{title} missing parameter wait did not survive restore or resume once")
    # The in-flight GET is saved behind INSERT. Its new duration must be
    # reread even after recall, without resetting the timestamp on every poll.
    parm = re.findall(r"^RESTORE_PARM (\w+)", after, re.M)
    if (re.findall(r"^RESTORE_PARM (\w+)", before, re.M) != ["start", "insert"] or
            parm != ["return", "change", "done"]):
        raise RuntimeError(f"{title} incorrect parameter wait after restore: {parm}")
    # GET retries a missing register, then reads its changed duration against
    # the recall timestamp. RANDOM instead keeps its original draw on recall.
    for marker, expected in (
        ("VARIABLE", ["return", "declared", "reduced", "done"]),
        ("CLOCK", ["return", "recalled", "done"]),
    ):
        pattern = rf"^RESTORE_{marker} (\w+)"
        prior = re.findall(pattern, before, re.M)
        resumed = re.findall(pattern, after, re.M)
        if prior != ["pending", "insert"] or resumed != expected:
            raise RuntimeError(f"{title} incorrect {marker} wait across restore: {prior} -> {resumed}")
    # A runner may interrupt its own sequence or another runner's activator.
    # The second script outlasts the first deadline in both cases. Both player
    # callbacks must survive removal of their runners and resume in LIFO order.
    repeat = re.findall(r"^RESTORE_REPEAT (\w+)", after, re.M)
    if (re.findall(r"^RESTORE_REPEAT (\w+)", before, re.M) != ["first_start", "second_start"] or
            repeat != ["second_done", "third_start", "third_done", "first_done"]):
        raise RuntimeError(f"{title} incorrect repeated runner order after restore: {repeat}")
    # Detached DO completion outlives the save and proceeds while the
    # receiver's timed WAIT is suspended. Explicit blocking joins follow below.
    worker = re.findall(r"^RESTORE_WORKER (\w+)", after, re.M)
    if (re.findall(r"^RESTORE_WORKER (\w+)", before, re.M) != ["start"] or
            worker != ["insert", "complete", "return", "resumed"]):
        raise RuntimeError(f"{title} incorrect detached completion after restore: {worker}")
    direct = re.findall(r"^RESTORE_DIRECT (\w+)", after, re.M)
    if (sorted(re.findall(r"^RESTORE_DIRECT (\w+)", before, re.M)) != ["interrupt", "start_player1", "start_task_direct"] or
            direct != ["released", "return", "activator_child", "activator_parent"]):
        raise RuntimeError(f"{title} incorrect direct callback lifetime after restore: {direct}")
    media = re.findall(r"^RESTORE_MEDIA (\w+)", after, re.M)
    if (sorted(re.findall(r"^RESTORE_MEDIA (\w+)", before, re.M)) != ["roff_start", "voice_start"] or
            media[:1] != ["moving"] or sorted(media[1:]) != ["roff_done", "voice_done"]):
        raise RuntimeError(f"{title} missing or repeated ROFF/voice callback after restore: {media}")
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
