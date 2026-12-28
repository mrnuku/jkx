# Copyright (C) 2026 JKX
"""Interrupt the native Yavin standing-student loop while its first WAIT is suspended."""
import argparse
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run


def standing_callback():
    scene = (RUNTIME / "jkx/maps/jk3/yavin1.map").read_text(encoding="utf-8")
    names = set(re.findall(r'"source_spawn_script" "scripts/yavin1/jedi_stud_standing\.ibi"\s+'
                           r'"spawn_function" "(jk3::\w+)"', scene))
    name, = names
    return name


ROLES = ("dead", "gone", "live")
# Use the shipped map program, including its event declarations and actual linked
# callback. The observer has no actor owner and survives removal of the subject.
OBSERVER = """
void interruptStudents() {
    entity victim = sys.getEntity("student_dead_actor");
    entity removed = sys.getEntity("student_gone_actor");
    entity control = sys.getEntity("student_live_actor");
    if (!victim || !removed || !control) { return; }
    if (victim.getHealth() <= 0 || removed.getHealth() <= 0 || control.getHealth() <= 0) { return; }
    if (victim.getFloatKey("anim_hold_until") != -1 || removed.getFloatKey("anim_hold_until") != -1
        || control.getFloatKey("anim_hold_until") != -1) { return; }
    // Keep the corpse observable beyond the longest wait. The cinematic
    // student has no authored removeDelay and normally disappears immediately.
    victim.setKey("removeDelay", "15");
    victim.jkxKill("self", "spawn_loop_fixture");
    removed.remove();
    sys.waitFrame();
    if (!victim || victim.getHealth() > 0 || !victim.getFloatKey("authored_kill")
        || !victim.getFloatKey("deathTime") || !!removed) { return; }
    sys.println("SPAWN_LOOPS_INTERRUPTED");
    // A surviving student must leave the indefinite pose and start TALK1.
    while (!!control && control.getFloatKey("anim_hold_until") <= 0) { sys.waitFrame(); }
    if (!!control && control.getHealth() > 0) { sys.println("SPAWN_LOOPS_CONTROL_RESUMED"); }
}
"""


def commands(script, callback):
    result = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
              "com_skipModVideos 1", "devmap jk3/yavin1", "wait 30"]
    # Combat spawners give these otherwise cinematic actors addressable names.
    # No campaign actors or map aliases are reused.
    for role, x in zip(ROLES, (224, 296, 368), strict=True):
        result += [f'spawn combat_actor_spawner name student_{role} def_spawn_actor cin_student_1 '
                   f'spawn_function "{callback}" origin "{x} -4656 470"', f"trigger student_{role}"]
    result += ["wait 15", "echo STUDENTS_BEFORE", "listThreads",
               f"testMission call interruptStudents configs/{script.name}", "wait 10",
               "echo STUDENTS_DURING", "listThreads", "testMission student_dead_actor",
               "testMission student_gone_actor", "testMission student_live_actor",
               # Authored first WAIT ranges from 2.5 to 6 seconds.
               "waitMsec 8000", "echo STUDENTS_AFTER", "listThreads", "testMission student_dead_actor",
               "testMission student_live_actor", "echo STUDENTS_END", "quit"]
    return result


def verify(log, callback):
    if "ERROR:" in log or "STUDENTS_END" not in log:
        raise RuntimeError("Student loop fixture failed to finish")
    before, during, after = re.split(r"STUDENTS_(?:DURING|AFTER)", log.split("STUDENTS_BEFORE")[-1])
    pattern = (rf"(\d+): jkx-actor:(-?\d+):student_(dead|gone|live):{re.escape(callback)}"
               r"\s+: [^\n]*?yavin1\.script\((\d+)\) state=(\w+)")

    def snapshot(section, expected):
        rows = re.findall(pattern, section)
        if sorted(row[2] for row in rows) != sorted(expected):
            raise RuntimeError(f"Expected {expected} linked student threads, got {rows}")
        return {role: (thread, actor, line, state) for thread, actor, role, line, state in rows}

    first = snapshot(before, ROLES)
    waiting = snapshot(during, ("live", "dead"))
    last = snapshot(after, ("live",))
    if (len({row[2] for row in first.values()}) != 1 or any(row[3] != "waiting" for row in first.values())
            or any(waiting[key] != first[key] for key in waiting) or last["live"][:2] != first["live"][:2]):
        raise RuntimeError(f"Unexpected linked WAIT or owner replacement: {first} {waiting} {last}")
    if ("SPAWN_LOOPS_INTERRUPTED" not in before or "testMission: missing=student_gone_actor" not in during
            or "SPAWN_LOOPS_CONTROL_RESUMED" not in during):
        raise RuntimeError("Missing authenticated death, receiver removal or live student continuation")
    for section in (during, after):
        if not re.search(r"testMission: name=student_dead_actor health=0 ", section):
            raise RuntimeError("The dead student must remain present through expiry of WAIT")
    if re.search(r"JKX_ANIMATION_(?:HOLD_)?UNAVAILABLE on 'student_", log):
        raise RuntimeError("Student loop attempted an unavailable or post-death animation")
    print("Linked student WAIT snapshots", first, waiting, last)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    args = parser.parse_args()
    callback = standing_callback()
    label = "jk3_spawn_loops"
    cfg = PROFILE / "jkx/configs" / (label + ".cfg")
    script = cfg.with_suffix(".script")
    cfg.parent.mkdir(parents=True, exist_ok=True)
    with script.open("x", encoding="ascii") as output:
        output.write(OBSERVER)
    try:
        with cfg.open("x", encoding="ascii") as output:
            output.write("\n".join(commands(script, callback)) + "\n")
        try:
            (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
            log = native_run(RUNTIME / "jkx.exe", RUNTIME, args.q4.resolve(strict=True),
                             PROFILE, ROOT / ".tmp/jkx/runtime-cache", label, ["+exec", "configs/" + cfg.name],
                             240, cinematics=True, visible=True, render_api="vulkan")
        finally:
            cfg.unlink(missing_ok=True)
    finally:
        script.unlink(missing_ok=True)
    print(PROFILE / f"jkx/logs/{label}.log")
    verify(log, callback)


if __name__ == "__main__":
    main()
