# Copyright (C) 2026 JKX
"""Verify Academy NPC scripted fake, cancelled and live Force throws on Yavin."""
import argparse
from pathlib import Path
import re
import uuid

from jkx_campaign_disarm import ROOT, RUNTIME, native_run


SCRIPT = """
void probeThrow(string label, entity caster, entity victim, string field, float cancel) {
    vector initial = victim.getOrigin();
    vector delta;
    float frames = 12;
    caster.setAngles('0 0 0');
    sys.println("THROW_BEGIN " + label);
    if (!caster.jkxSetActor(field, 1)) { return; }
    if (cancel) {
        if (!caster.jkxSetActor(field, 0)) { return; }
    }
    // Fake resistance runs inside the setter. Live throws must wait for Think.
    sys.println("THROW_SET " + label + " glow=" + victim.getIntKey("forcePushTime") +
        " owner=" + victim.getIntKey("forcePuller") + " now=" + (sys.getTime() * 1000));
    while (frames > 0) {
        sys.waitFrame();
        frames -= 1;
    }
    delta = victim.getOrigin() - initial;
    sys.println("THROW_END " + label + " dx=" + delta_x + " dy=" + delta_y +
        " glow=" + victim.getIntKey("forcePushTime") + " owner=" + victim.getIntKey("forcePuller"));
}
void checkFake() {
    probeThrow("fake", sys.getEntity("feint"), sys.getEntity("guard"), "SET_FORCE_PUSH_FAKE", 0);
}
void checkCancel() {
    probeThrow("cancel", sys.getEntity("pusher"), $player1, "SET_FORCE_PUSH", 1);
}
void checkPush() {
    probeThrow("push", sys.getEntity("pusher"), $player1, "SET_FORCE_PUSH", 0);
}
void checkPull() {
    probeThrow("pull", sys.getEntity("puller"), $player1, "SET_FORCE_PULL", 0);
}
"""


def check(log):
    casts = re.findall(r"NPC_SCRIPT_THROW actor=(feint|pusher|puller) pull=(\d) fake=(\d) rank=(\d) hit=(\w+)", log)
    hits = re.findall(r"SCRIPT_THROW_HIT caster=(feint|pusher|puller) receiver=(\w+) pull=(\d) fake=(\d)", log)
    assert casts == [("feint", "0", "1", "1", "guard"), ("pusher", "0", "0", "1", "player1"),
                     ("puller", "1", "0", "1", "player1")], casts
    assert hits == [("feint", "guard", "0", "1"), ("pusher", "player1", "0", "0"),
                    ("puller", "player1", "1", "0")], hits
    owner = 0
    for label in ("fake", "cancel", "push", "pull"):
        _, start, rest = log.partition("THROW_BEGIN " + label)
        immediate, issued, rest = rest.partition("THROW_SET " + label)
        deferred, stop, rest = rest.partition("THROW_END " + label)
        assert start and issued and stop, label
        glow, old, now = map(float, re.match(r" glow=(\d+) owner=(-?\d+) now=([\d.]+)", deferred).groups())
        dx, dy, end_glow, end_owner = map(float, re.match(
            r" dx=([-\d.]+) dy=([-\d.]+) glow=(\d+) owner=(-?\d+)", rest).groups())
        assert immediate.count("SCRIPT_THROW_HIT ") == int(label == "fake"), immediate
        assert deferred.count("SCRIPT_THROW_HIT ") == int(label in ("push", "pull")), deferred
        if label in ("fake", "cancel"):
            assert abs(dx) < 0.1 and abs(dy) < 0.1 and old == end_owner == 0, (label, dx, dy, end_owner)
            assert glow == end_glow
            if label == "fake":
                assert "JEDI_THROW_RESIST " in immediate and "actor=guard caster=feint pull=0 " in immediate
                assert abs(glow - now - 600) < 1, (glow, now)
            else:
                assert glow == 0
        else:
            assert end_owner and end_owner != owner and end_owner != old, (label, owner, old, end_owner)
            assert end_glow > now and end_glow > glow
            assert (dx > 1 if label == "push" else dx < -1), (label, dx)
            owner = end_owner
        print(label, dx, dy, end_glow, end_owner)


def run(q4):
    profile = ROOT / ".tmp/jkx/test-profiles/campaign-world-mode-fixture"
    game = profile / "jkx"
    label = "script_throw_" + uuid.uuid4().hex[:8]
    cfg = game / f"configs/{label}.cfg"
    unit = cfg.with_suffix(".script")
    saves = [game / f"savegames/Checkpoint{i}.{ext}" for i in (0, 1) for ext in ("save", "txt", "jpg")]
    for path in (cfg, unit, *saves):
        if not path.resolve().is_relative_to(game) or path.exists() or path.is_symlink():
            raise FileExistsError(path)
    commands = [
        "developer 1", "d_force 2", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
        "com_showFPS 1", "com_showLightCount 1", "timescale 1",
        "devmap jk3/yavin1b", "waitMsec 16000", "god", "notarget",
        'spawn func_static name floor_probe angle 0 origin "294 -4843 900" '
        'mins "-1200 -1200 -10" maxs "1200 1700 0" solid 1',
        "setviewpos 520 -5043 971 0 0 0", "waitMsec 500",
    ]
    for name, x, y in (("feint", 300, -5443), ("guard", 520, -5443),
                       ("pusher", 300, -5043), ("puller", 300, -4643)):
        guard = name == "guard"
        commands.append(f'spawn academy_jedi name {name} team {int(guard)} origin "{x} {y} 905" '
                        f'angle {180 if guard else 0} behavior bs_wait look_for_enemies 0 ignoreEnemies 1 '
                        'neverDormant 1 force_push_level 1 force_pull_level 1')
    commands += ["waitMsec 1000", "ai_debugActions guard", f"testMission call checkFake configs/{unit.name}",
                 "waitMsec 900", "testMission call checkCancel", "waitMsec 900", "testMission call checkPush",
                 # Let the push knockdown and get-up restore the standing hull before the eye trace.
                 "waitMsec 8000", "setviewpos 520 -4643 971 0 0 0", "waitMsec 1000", "testMission call checkPull",
                 "waitMsec 1000", "quit"]
    cfg.parent.mkdir(parents=True, exist_ok=True)
    print(label, flush=True)
    try:
        with cfg.open("x", encoding="ascii") as output:
            output.write("\n".join(commands) + "\n")
        with unit.open("x", encoding="ascii") as output:
            output.write(SCRIPT)
        native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(), profile, ROOT / ".tmp/jkx/runtime-cache",
                   label, ["+exec", "configs/" + cfg.name], 300, visible=True, render_api="vulkan")
    finally:
        for path in (cfg, unit, *saves):
            path.unlink(missing_ok=True)
    check((game / f"logs/{label}.log").read_text(errors="replace"))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    run(parser.parse_args().q4)
