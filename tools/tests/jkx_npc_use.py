# Copyright (C) 2026 JKX
"""Trace use-key replies, speech deadlines and script activation on the Pit floor."""
import argparse
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run
from jkx_actor_session import actor_session

UNIT = """
void npcUsed(entity actor) {
    sys.println("NPC_USE_CALLBACK " + actor.getName());
}
void bindUse() {
    entity actor = sys.getEntity("speaker");
    actor.setKey("actor_use_function", "npcUsed");
    actor.setKey("actor_player_usable", "0");
    actor.setKey("no_response", "1");
}
void allowReply() {
    entity actor = sys.getEntity("speaker");
    actor.setKey("no_response", "0");
    actor.setKey("no_combat_talk", "1");
}
void allowUse() {
    entity actor = sys.getEntity("speaker");
    actor.setKey("actor_player_usable", "1");
    actor.setKey("no_response", "1");
}
void sampleReply() {
    entity actor = sys.getEntity("speaker");
    sys.println("NPC_USE_SAMPLE " + actor.getFloatKey("voice_count") + " " +
                actor.getFloatKey("blockedSpeechDebounceTime"));
}
"""


def run(q4):
    name = "npc_use"
    config = PROFILE / "jkx/configs"
    config.mkdir(parents=True, exist_ok=True)
    unit = config / (name + ".script")
    cfg = config / (name + ".cfg")
    commands = ["developer 1", "timescale 1", "com_showFPS 1", "com_showLightCount 1",
                "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
                "devmap jk2/pit", "waitMsec 1000", "god", "notarget", "remove tavion", "wait 6"]
    press = ["openq4_testInput 150 use", "waitMsec 420", "testMission call sampleReply", "wait 3"]
    for title, actor in (("jk2", "jan"), ("jk3", "academy_kyle")):
        setup = "testMission call bindUse" + (" configs/" + unit.name if title == "jk2" else "")
        commands += [f"echo BEGIN_{title}", "setviewpos 312 -1080 256 0", "wait 8",
                     f'spawn {actor} title {title} name speaker origin "360 -1080 198" '
                     'angle 180 behavior bs_wait ignoreEnemies 1 neverDormant 1',
                     "waitMsec 500", setup, "wait 4", *press,
                     "testMission call allowReply", "wait 4", *press, *press,
                     "testMission call allowUse", "wait 4", *press, "waitMsec 3250",
                     f"echo RETRY_{title}", *press, "remove speaker", "wait 6", f"echo END_{title}"]
    commands.append("quit")
    with unit.open("x", encoding="ascii") as output:
        output.write(UNIT)
    try:
        with cfg.open("x", encoding="ascii") as output:
            output.write("\n".join(commands) + "\n")
        try:
            (PROFILE / (name + "-process.log")).unlink(missing_ok=True)
            log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                             PROFILE, ROOT / ".tmp/jkx/runtime-cache", name,
                             actor_session(cfg), 180, visible=False, render_api="vulkan")
        finally:
            cfg.unlink()
    finally:
        unit.unlink()
    # Console echo may add a trailing space before the line ending.
    log = "\n".join(line.rstrip() for line in log.splitlines()) + "\n"
    for title in ("jk2", "jk3"):
        section = log.partition("BEGIN_" + title + "\n")[2].partition("END_" + title + "\n")[0]
        before, _, after = section.partition("RETRY_" + title + "\n")
        marker = "NPC_USE_CALLBACK speaker"
        if not section or not after or marker in before or after.count(marker) != 1:
            raise RuntimeError(f"{title} fired the NPC use script outside its permitted window")
        samples = [(int(float(n)), float(t)) for n, t in re.findall(r"NPC_USE_SAMPLE ([.\d]+) ([.\d]+)", section)]
        if (len(samples) != 5 or samples[0] != (0, 0) or samples[1][0] != 1 or samples[1][1] <= 0
                or samples[1:] != [samples[1]] * 4):
            raise RuntimeError(f"{title} expected one reply and one speech deadline, got {samples}")
        print(title, "one voice reply, no duplicate, one scripted use after cooldown", samples)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    run(parser.parse_args().q4)
