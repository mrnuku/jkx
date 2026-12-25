"""Exercise ordinary Academy Wampa attacks against an NPC and the player on Yavin1b."""
import argparse
from pathlib import Path
import re
import uuid

from jkx_academy_force import PROFILE, ROOT, RUNTIME, native_run


SCRIPT = """
void challengeNPC() {
    entity beast = sys.getEntity("wampa");
    beast.setEnemy(sys.getEntity("rival"));
}
void challengePlayer() {
    entity beast = sys.getEntity("wampa");
    beast.setEnemy($player1);
}
void sampleWampa() {
    entity beast = sys.getEntity("wampa");
    sys.println("WAMPA_POSE [" + beast.getKey("beastPose") + "] joint=[" + beast.getKey("monsterJoint") + "]");
}
"""


def verify(log, target):
    trial = log.partition(f"BEGIN_WAMPA_{target}")[2].partition(f"END_WAMPA_{target}")[0]
    samples = re.findall(rf"testMission: name={target} health=(-?\d+) .*?origin=\(([^)]+)\) bind=(\S+)", trial)
    positions = re.findall(r"testMission: name=wampa health=800 hidden=0 .*?origin=\(([^)]+)\)", trial)
    poses = re.findall(r"WAMPA_POSE \[([^\]]*)\] joint=\[([^\]]*)\]", trial)
    attacks = {pose for pose, _ in poses if pose.startswith(("BOTH_ATTACK", "BOTH_HOLD_"))}
    print(target, "attacks", sorted(attacks), "hunter", positions[:1], positions[-1:],
          "rival", samples[:1], samples[-1:])
    assert f"END_WAMPA_{target}" in log and "def=jk3_campaign_npc_wampa " in trial
    assert len(poses) == len(positions) == len(samples) - 1 == 42 and attacks
    start = tuple(map(float, samples[0][1].split()))
    assert abs(start[0] - 600) < 2 and abs(start[1] + 4643) < 2 and abs(start[2] - 900) < 2, start
    # Close attacks can slash, grab or miss the grab and throw the target away.
    # An attack animation alone is insufficient evidence of contact.
    damage = any(int(health) < int(samples[0][0]) for health, _, _ in samples[1:])
    grabbed = any(joint == "r_hand" for _, joint in poses)
    if grabbed and target == "player1":
        assert any(bind == "wampa" for _, _, bind in samples)
    tossed = "BOTH_HOLD_MISS" in attacks and any(
        abs(float(origin.split()[0]) - start[0]) > 32 for _, origin, _ in samples[1:])
    assert damage or grabbed or tossed, (target, poses, samples)
    print(target, sorted(attacks), "damage", damage, "grab", grabbed, "toss", tossed)


def run(q4):
    label = "academy-beasts-" + uuid.uuid4().hex[:8]
    cfg = PROFILE / "jkx/configs" / (label + ".cfg")
    script = cfg.with_suffix(".script")
    commands = [
        "developer 1", "g_skill 1", "com_skipLoadingContinue 1", "devmap jk3/yavin1b",
        "waitMsec 10000", "com_fixedTic 1", "notarget",
        'spawn func_static name floor_probe origin "294 -4843 900" mins "-1200 -1200 -10" maxs "1200 1700 0" solid 1',
        "setviewpos 294 -4843 978 3 0 0",
        'spawn rosh_penin_noforce name rival team 0 ignore_enemies 1 health 500 origin "600 -4643 905" angle 180 passive 1 neverDormant 1',
    ]
    for target in ("rival", "player1"):
        if target == "player1":
            commands += ["remove wampa", "wait 10", "remove rival", "wait 10", "notarget",
                         # An idle saber damages the beast before its first attack.
                         "give weaponnum 2", "give ammo", "openq4_testInput 50 impulse 2", "waitMsec 1600",
                         "give armor 0", "setviewpos 600 -4643 978 0 180 0"]
        challenge = f'challengeNPC "configs/{script.name}"' if target == "rival" else "challengePlayer"
        commands += ["wait 40", f"echo BEGIN_WAMPA_{target}", f"testMission {target}",
                     'spawn jk3_campaign_npc_wampa name wampa origin "538 -4643 905" angle 0 neverDormant 1',
                     "wait 2", f"testMission call {challenge}"]
        for _ in range(42):
            commands += ["wait 15", "testMission call sampleWampa", "wait 1", "testMission wampa", f"testMission {target}"]
        commands.append(f"echo END_WAMPA_{target}")
    commands.append("quit")
    print("Log", PROFILE / f"jkx/logs/{label}.log", flush=True)
    if script.exists() or cfg.exists():
        raise FileExistsError(label)
    try:
        with script.open("x", encoding="ascii") as output:
            output.write(SCRIPT)
        with cfg.open("x", encoding="ascii") as output:
            output.write("\n".join(commands) + "\n")
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label,
                         ["+set", "in_mouse", "0", "+set", "in_joystick", "0",
                          "+set", "r_screen", "1", "+set", "r_mode", "-1",
                          "+set", "r_windowWidth", "1280", "+set", "r_windowHeight", "720",
                          "+set", "com_showFPS", "1", "+set", "com_showLightCount", "1",
                          "+exec", "configs/" + cfg.name],
                         180, render_api="vulkan", visible=False)
    finally:
        cfg.unlink(missing_ok=True)
        script.unlink(missing_ok=True)
    for target in ("rival", "player1"):
        verify(log, target)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    run(parser.parse_args().q4)
