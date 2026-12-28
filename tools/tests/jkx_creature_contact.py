# Copyright (C) 2026 JKX
"""Compare Outcast and Academy Mine Monster pain and bite clocks in one SP world."""
import argparse
from contextlib import ExitStack
from pathlib import Path
import re
import uuid

from jkx_academy_force import PROFILE, ROOT, RUNTIME, native_run
from jkx_actor_session import actor_session


ACTORS = (("jk2", "minemonster"), ("jk3", "jk3_campaign_npc_minemonster"))


def commands(label):
    yield from ("developer 1", "g_skill 1", "com_skipLoadingContinue 1", "devmap jk3/yavin1b",
                "waitMsec 10000", "com_fixedTic 1", "notarget", "god",
                'spawn func_static name floor_probe origin "294 -4843 900" mins "-1200 -1200 -10" maxs "1200 1700 0" solid 1',
                "setviewpos 294 -4843 978 3 0 0")
    for title, model in ACTORS:
        yield from (f"echo BEGIN_MINE_{title}",
                    f'spawn {model} name hunter origin "555 -4643 905" angle 0 neverDormant 1',
                    "wait 15", "testMission hunter", "damage hunter 9", "wait 2",
                    "testMission hunter", f'testMission call observeMine "configs/{label}.script"' if title == "jk2"
                    else "testMission call observeMine", "wait 2",
                    # Patrol clears the waiting state. Apply the threshold
                    # hit with an enemy assigned so combat owns recovery.
                    'spawn rosh_penin_noforce name prey team 0 ignore_enemies 1 health 500 origin "600 -4643 905" angle 180 passive 1 neverDormant 1',
                    "testMission call setPrey", "wait 2", "damage hunter 10", "wait 2",
                    "testMission hunter", "testMission call observeMine")
        for _ in range(32):
            yield from ("wait 12", "testMission call observeMine", "wait 1", "testMission prey")
        yield from (f"echo END_MINE_{title}", "remove hunter", "remove prey", "wait 12")
    yield "quit"


SCRIPT = """
void observeMine() {
    entity actor = sys.getEntity("hunter");
    sys.println("MINE_SAMPLE " + actor.getKey("title") + " [" + actor.getKey("takingPain") +
        "] [" + actor.getKey("mineWaiting") + "] [" + actor.getKey("attacking") + "]");
}
void setPrey() {
    entity actor = sys.getEntity("hunter");
    actor.setEnemy(sys.getEntity("prey"));
}
"""


def verify(log):
    for title, _ in ACTORS:
        trace = log.partition("BEGIN_MINE_" + title)[2].partition("END_MINE_" + title)[0]
        health = re.findall(r"testMission: name=hunter health=(\d+)", trace)
        prey = [int(h) for h in re.findall(r"testMission: name=prey health=(\d+)", trace)]
        samples = re.findall(rf"MINE_SAMPLE {title} \[(\d*)\] \[(\d*)\] \[(\d*)\]", trace)
        print(title, health, samples[:2], len(samples), "prey", prey[:1], prey[-1:])
        assert health == ["40", "31", "21"] and len(samples) == 34
        assert not any(samples[0][:2]) and samples[1][0] and samples[1][1] == "1"
        assert len(prey) == 32 and prey[0] == 500 and prey[-1] < prey[0]
        assert all(not attack for _, waiting, attack in samples[1:] if waiting)
        assert any(not pain and not waiting and attack for pain, waiting, attack in samples[2:])


def run(q4):
    label = "creature-contact-" + uuid.uuid4().hex[:8]
    cfg = PROFILE / "jkx/configs" / (label + ".cfg")
    with ExitStack() as cleanup:
        for path, data in ((cfg, "\n".join(commands(label)) + "\n"), (cfg.with_suffix(".script"), SCRIPT)):
            with path.open("x", encoding="ascii") as output:
                cleanup.callback(path.unlink, missing_ok=True)
                output.write(data)
        print(PROFILE / "jkx/logs" / (label + ".log"), flush=True)
        return native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                          PROFILE, ROOT / ".tmp/jkx/runtime-cache", label, actor_session(cfg),
                          210, render_api="vulkan", visible=False)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    source = parser.add_mutually_exclusive_group(required=True)
    source.add_argument("--q4", type=Path)
    source.add_argument("--log", type=Path)
    args = parser.parse_args()
    verify(args.log.read_text(errors="replace") if args.log else run(args.q4))
