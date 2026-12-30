# Copyright (C) 2026 JKX
"""Verify optional SP reinforcement admission on the Pit platform."""
from pathlib import Path
import re
import sys

from jkx_spawn_admission import PROFILE, ROOT, RUNTIME, native_run
from jkx_classic_runtime import preserve_profile


def run(q4):
    label = "reinforcement_admission"
    cfg = PROFILE / "jkx/configs" / (label + ".cfg")
    cfg.parent.mkdir(parents=True, exist_ok=True)
    commands = ["developer 1", "d_ai 2", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
                "com_showFPS 1", "com_showLightCount 1", "jkx_enemyEquipment 0", "jkx_enemyVariety 0",
                "g_skill 1", "jkx_encounterSeed 0", "jkx_enemyDensity 1", "devmap jk2/pit", "waitMsec 1000",
                "jkx_enemyDensity 2", "restartLevel", "waitMsec 1000"]
    position = ["god", "notarget", "remove tavion", "setviewpos 232 -1080 264 180", "wait 8"]
    commands += position
    active = 1
    expected = []
    # Brush 69 spans x=96..336 and y=-1184..-992. The ledge probe is beyond its east end.
    for name, title, model, level, slot, accepted in [
        ("original", "jk2", "stormtrooper", 1, "312 -1144", None),
        ("occupied", "jk3", "academy_snowtrooper", 2, "232 -1080", 0),
        ("ledge", "jk3", "academy_snowtrooper", 2, "392 -1080", 0),
        ("reserved", "jk3", "academy_snowtrooper", 2, "312 -1144", 0),
        ("wave", "jk3", "academy_snowtrooper", 2, "312 -1144", 1),
        ("direct", "jk2", "stormtrooper", 2, "152 -1080", 1),
    ]:
        keys = (f'name {name} title {title} q3_source_entity 9901 reinforcement_count 1 '
                f'reinforcement_1_origin "{slot} 192" reinforcement_1_density 2')
        if level != active:
            commands += [f"jkx_enemyDensity {level}", "devmap jk2/pit", "waitMsec 1000", *position]
            active = level
        commands.append(f"echo BEGIN_{name}")
        if name == "reserved":
            # Reserve the remaining budget with an untriggered finite wave.
            # The next case uses the very same position after releasing it.
            commands += ['spawn combat_actor_spawner name reserve title jk3 spawn_count 99999 '
                         'def_spawn_actor academy_snowtrooper origin "152 -1080 217"', "wait 4"]
        if name == "direct":
            commands += [f'spawn {model} {keys} origin "312 -1080 193"', "wait 10"]
        else:
            commands += [f'spawn combat_actor_spawner {keys} def_spawn_actor {model} source_spawnflags 0 '
                         'source_origin "312 -1080 217" origin "312 -1080 217" actor_z_offset "-24"',
                         "wait 4", f"trigger {name}", "wait 8", f"trigger {name}", "wait 4"]
        actor = name if name == "direct" else name + "_actor"
        commands += [f"listEntities {actor}", f"echo END_{name}", f"remove {actor}", "wait 6"]
        if name == "reserved":
            commands += ["remove reserve", "wait 6"]
        expected.append((name, actor, accepted))
    # Use the authored boss and the same clear platform as the admitted wave.
    # Masked sources must disappear before trigger dispatch can award a slot.
    commands += ["jkx_enemyDensity 4", "devmap jk2/pit", "waitMsec 1600", "god", "echo BEGIN_protected",
                 "setviewpos 232 -1080 264 180", "wait 8"]
    for title, model in (("jk2", "stormtrooper"), ("jk3", "academy_snowtrooper")):
        commands += [f'spawn combat_actor_spawner name masked_{title} title {title} def_spawn_actor {model} '
                     'spawn_excluded_skills 2 q3_source_entity 9901 reinforcement_count 1 '
                     'reinforcement_1_origin "312 -1144 192" reinforcement_1_density 2 '
                     'source_origin "312 -1080 217" origin "312 -1080 217" actor_z_offset "-24"',
                     "wait 4", f"trigger masked_{title}", "wait 8"]
    commands += ["listEntities", "echo END_protected", "jkx_enemyDensity 1", "d_ai 0", "quit"]
    with cfg.open("x", encoding="ascii") as output:
        output.write("\n".join(commands) + "\n")
    try:
        (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
        with preserve_profile():
            log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                             PROFILE, ROOT / ".tmp/jkx/runtime-cache", label,
                             ["+set", "r_mode", "-1", "+set", "r_windowWidth", "1280", "+set", "r_windowHeight", "720",
                              "+set", "r_screen", "1", "+exec", "configs/" + cfg.name], 360, render_api="vulkan")
    finally:
        cfg.unlink()
    runs = re.findall(r"JKX campaign encounters density=(\d) variety=0 equipment=0 seed=(\d+)", log)
    if ([level for level, seed in runs] != ["1", "1", "2", "4"] or runs[0] != runs[1]
            or runs[0][1] == runs[2][1] or any(seed == "0" for level, seed in runs)):
        raise RuntimeError(f"Restart or new campaign settings diverged: {runs}")
    print("campaign starts", runs)
    protected = log.partition("BEGIN_protected")[2].partition("END_protected")[0]
    if (any(f"spawned entity 'masked_{title}'" not in protected for title in ("jk2", "jk3"))
            or re.findall(r"^\s*\d+:\s+tavion\s+\S+\s+(\S+)", protected, re.M) != ["tavion"]
            or re.search(r"^\s*\d+:.*\smasked_jk[23]", protected, re.M)
            or "JKX reinforcement source=" in log.partition("density=4 variety=0")[2]):
        raise RuntimeError("The boss or difficulty mask changed the protected encounter")
    for name, actor, accepted in expected:
        section = log.partition("BEGIN_" + name)[2].partition("END_" + name)[0]
        counts = re.findall(rf"JKX encounter {name} .* spawned (\d+)", section)
        if name == "reserved" and "rejected capacity" not in section:
            raise RuntimeError(f"No capacity rejection in {label}.log")
        if not re.search(rf"^\s*\d+:.*\s{actor}\s*$", section, re.M) or counts != (
                [] if accepted is None else [str(accepted)]):
            raise RuntimeError(f"{name} expected {accepted}, observed {counts}, see {label}.log")
        print(name, counts)


if __name__ == "__main__":
    run(Path(sys.argv[1]))
