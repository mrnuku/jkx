# Copyright (C) 2026 JKX
"""IB11 installed Outcast script-addressed func_static travel and rotation."""
import re


COMMON = """
float ibPivotAt(entity brush, string aliasName, string tagName) {
    entity goalTag = sys.jkxFindTag(tagName);
    if (!brush || !goalTag || brush.getKey("source_script_targetname") != aliasName ||
        !brush.getFloatKey("scripted_mover")) { return 0; }
    return sys.vecLength(brush.getOrigin() - goalTag.getOrigin()) < 0.1;
}
"""

# Runner 1163 starts both traffic loops and runner 2516 retracts the
# bridge at map startup. Observe those moves before the camera probe.
STREETS = """
void ibPod(entity pod, string aliasName, string destination) {
    if (!pod || pod.getKey("model2") == "") { sys.println("IB_MISSING " + aliasName); return; }
    // Pod 2 can already be leaving pc12 after the intro skip. Observe
    // its entire authored cycle (5 + 14 + 6 + 11 seconds).
    float deadline = sys.getTime() + 37;
    while (sys.getTime() < deadline && !ibPivotAt(pod, aliasName, destination)) { sys.waitFrame(); }
    sys.println("IB_SAMPLE " + aliasName + " " + sys.getTime() + " " + pod.getOrigin());
    if (ibPivotAt(pod, aliasName, destination)) { sys.println("IB_PIVOT " + aliasName + " " + destination); }
}
void ibBridge() {
    entity bridge = sys.getEntity("q3_mover_68");
    entity arm = sys.getEntity("q3_mover_189");
    if (!bridge || !arm) { sys.println("IB_MISSING bridge or arm"); return; }
    float deadline = sys.getTime() + 12;
    while (sys.getTime() < deadline && !ibPivotAt(bridge, "bridge", "b_in")) { sys.waitFrame(); }
    sys.println("IB_SAMPLE bridge " + sys.getTime() + " " + bridge.getOrigin());
    if (!ibPivotAt(bridge, "bridge", "b_in")) { return; }
    vector initialArm = arm.getAngles();
    bridge.activate($player1);
    arm.activate($player1);
    sys.wait(1.3);
    vector finalArm = arm.getAngles();
    sys.println("IB_SAMPLE activated " + bridge.getOrigin() + " " + initialArm + " " + finalArm);
    if (!ibPivotAt(bridge, "bridge", "b_out") || sys.vecLength(bridge.getAngles()) > 0.1) { return; }
    sys.println("IB_PIVOT bridge b_in b_out");
    if (arm.getKey("source_script_targetname") != "arm2" || sys.vecLength(finalArm - initialArm) < 1 ||
        finalArm_y < 44.9 || finalArm_y > 45.1 || arm.getKey("script_move_task") != "" ||
        !arm.jkxTaskBound("over_second", "icarus_group_runner_189_42")) { return; }
    sys.println("IB_PIVOT arm2 over_second");
}
void ibPivots() {
    sys.println("IB_SAMPLE start " + sys.getTime());
    thread ibPod(sys.getEntity("q3_mover_2495"), "dual_pod1", "pc10");
    thread ibPod(sys.getEntity("q3_mover_2496"), "dual_pod2", "pc12");
    thread ibBridge();
    entity car = sys.getEntity("q3_mover_23");
    if (!car || car.getKey("model2") == "") { sys.println("IB_MISSING pod_car2"); return; }
    float deadline = sys.getTime() + 15;
    while (sys.getTime() < deadline && !ibPivotAt(car, "pod_car2", "pc8")) { sys.waitFrame(); }
    vector low = car.getOrigin();
    sys.println("IB_SAMPLE pod_car2 " + sys.getTime() + " " + low);
    if (sys.getTime() >= deadline) { return; }
    while (sys.getTime() < deadline && car.getKey("script_move_task") != "runner_1163_1735") { sys.waitFrame(); }
    sys.wait(0.5);
    entity highTag = sys.jkxFindTag("pc7");
    if (!highTag || car.getKey("script_move_task") != "runner_1163_1735" ||
        sys.vecLength(highTag.getOrigin() - car.getOrigin()) >= sys.vecLength(highTag.getOrigin() - low)) { return; }
    sys.println("IB_PIVOT pod_car2 pc8 pc7");
}
"""

# The script removes the crate 100 ms before the last move would finish.
# Check the fall in flight, then require the scripted removal.
HIDEOUT = """
void ibPivots() {
    entity crate = sys.getEntity("q3_mover_84");
    entity bottom = sys.jkxFindTag("crate_pull6");
    if (!crate || !bottom || crate.getKey("source_script_targetname") != "crate1") { return; }
    vector initialCrate = crate.getOrigin();
    crate.activate($player1);
    sys.wait(1.5);
    if (!crate || !crate.getFloatKey("script_travel") ||
        sys.vecLength(bottom.getOrigin() - crate.getOrigin()) >= sys.vecLength(bottom.getOrigin() - initialCrate)) { return; }
    sys.wait(2);
    if (!sys.getEntity("q3_mover_84")) { sys.println("IB_PIVOT crate1 crate_pull6 removed"); }
}
"""

BAY = """
void ibPivots() {
    entity cargo = sys.getEntity("q3_mover_145");
    if (!cargo || cargo.getKey("model2") == "" || ibPivotAt(cargo, "slidecontainer", "slidecontainerspot")) { return; }
    cargo.activate($player1);
    sys.wait(2);
    if (ibPivotAt(cargo, "slidecontainer", "slidecontainerspot") &&
        cargo.getKey("mover_use_function") == "" && !cargo.getFloatKey("script_travel")) {
        sys.println("IB_PIVOT slidecontainer slidecontainerspot");
    }
}
"""

CASES = {"ns_streets": COMMON + STREETS, "ns_hideout": HIDEOUT, "cairn_bay": COMMON + BAY}
EXPECTED = {"ns_streets": ["dual_pod1 pc10", "dual_pod2 pc12", "bridge b_in b_out",
                           "arm2 over_second", "pod_car2 pc8 pc7"],
            "ns_hideout": ["crate1 crate_pull6 removed"], "cairn_bay": ["slidecontainer slidecontainerspot"]}


def extend(level, unit, source, rows):
    rows = list(rows)
    if level == "ns_streets":
        marker = rows.index(f"testMission call ibMarker {unit}")
        rows[marker] = "testMission call ibMarker"
        index = rows.index("devmap jk2/ns_streets") + 1
        rows[index] = "waitMsec 40000"
        rows[index:index] = ["waitMsec 200", f"testMission call ibPivots {unit}"]
    elif level == "ns_hideout":
        index = rows.index("echo IB_DONE")
        rows[index:index] = ["testMission call ibPivots", "waitMsec 5000"]
    else:
        raise ValueError(level)
    return source + CASES[level], rows


def commands(level, unit):
    if level != "cairn_bay":
        raise ValueError(level)
    yield from ["developer 1", "d_icarus 2", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
                "com_showFPS 1", "com_showLightCount 1", "g_skill 0", "devmap jk2/cairn_bay", "waitMsec 16000",
                "notarget", "god", "fs_debug 1", "touchFile maps/jk2/cairn_bay.script", "fs_debug 0",
                f"testMission call ibPivots {unit}", "waitMsec 3500", "echo IB_DONE", "quit"]


def check(level, log):
    found = re.findall(r"^IB_PIVOT (.+)$", log, re.M)
    if sorted(found) != sorted(EXPECTED[level]):
        raise RuntimeError(f"{level} scripted brush movement failed: {found}")
