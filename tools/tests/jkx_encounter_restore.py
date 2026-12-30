# Copyright (C) 2026 JKX
"""Compare a consumed Outcast wave and a pending Academy wave across a Pit save."""
from pathlib import Path
import re
import sys
import uuid

from jkx_encounter_gear import OBSERVER
from jkx_spawn_admission import PROFILE, ROOT, RUNTIME, native_run


def run(q4):
    game = PROFILE / "jkx"
    label = "encounter_restore_" + uuid.uuid4().hex[:8]
    cfg = game / f"configs/{label}.cfg"
    script = cfg.with_suffix(".script")
    saves = [game / f"savegames/{name}.{ext}" for name in (label, "Autosave_jk2_pit2")
             for ext in ("save", "txt", "jpg")]
    for path in (cfg, script, *saves):
        if not path.resolve().is_relative_to(game) or path.exists() or path.is_symlink():
            raise FileExistsError(path)

    # Seed 10 leaves the first extra a rifleman. It must not consume
    # the nearby specialist allowance before the second wave rolls.
    commands = [
        "developer 1", "d_ai 2", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
        "com_showFPS 1", "com_showLightCount 1", "timescale 1",
        "jkx_enemyDensity 2", "jkx_enemyVariety 0", "jkx_enemyEquipment 2", "jkx_encounterSeed 10",
        "devmap jk2/pit", "waitMsec 1000", "god", "notarget", "remove tavion",
        "setviewpos 128 -1080 264 0", "waitMsec 200",
        'spawn combat_actor_spawner name wave_jk2 title jk2 def_spawn_actor stormtrooper '
        'q3_source_entity 9956 origin "208 -1144 216" source_origin "208 -1144 216" '
        'actor_z_offset "-24" angle 180 reinforcement_count 1 '
        'reinforcement_1_origin "208 -1024 192" reinforcement_1_density 2',
        'spawn combat_actor_spawner name wave_jk3 title jk3 def_spawn_actor academy_snowtrooper '
        'q3_source_entity 9901 origin "232 -1080 216" source_origin "232 -1080 216" '
        'actor_z_offset "-24" angle 180 reinforcement_count 1 '
        'reinforcement_1_origin "312 -1080 192" reinforcement_1_density 2',
        "waitMsec 150", "trigger wave_jk2", "waitMsec 200",
        f"testMission call inspectExtras configs/{script.name}", "waitMsec 200", f"saveGame {label}",
    ]
    # Replay identical commands. A second trigger on either spent source
    # must leave both the live actor set and the admission log unchanged.
    branch = ["trigger wave_jk2", "trigger wave_jk3", "waitMsec 200",
              "testMission call inspectExtras", "waitMsec 200",
              "trigger wave_jk2", "trigger wave_jk3", "waitMsec 200",
              "testMission call inspectExtras", "waitMsec 200"]
    commands += [*branch, "jkx_enemyDensity 1", "jkx_enemyVariety 0", "jkx_enemyEquipment 0",
                 "jkx_encounterSeed 0", f"loadGame {label}", "waitMsec 300", "d_ai 2",
                 "testMission call inspectExtras", "waitMsec 200", *branch,
                 "spawn post_exit name probe_exit nextMap jk2/pit2", "wait 4",
                 "trigger probe_exit", "waitMsec 2500", "d_ai 0", "quit"]
    cfg.parent.mkdir(parents=True, exist_ok=True)
    try:
        for path, body in ((cfg, "\n".join(commands) + "\n"), (script, OBSERVER)):
            with path.open("x", encoding="ascii") as output:
                output.write(body)
        native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                   PROFILE, ROOT / ".tmp/jkx/runtime-cache", label,
                   ["+set", "r_mode", "-1", "+set", "r_windowWidth", "1280", "+set", "r_windowHeight", "720",
                    "+set", "r_screen", "1", "+exec", "configs/" + cfg.name], 240, render_api="vulkan")
    finally:
        for path in (cfg, script, *saves):
            path.unlink(missing_ok=True)

    logfile = game / f"logs/{label}.log"
    before, marker, after = logfile.read_text(errors="replace").partition("Game Map Init SaveGame")
    if not marker:
        raise RuntimeError(f"No save restoration in {logfile}")
    admitted = r"JKX reinforcement source=(wave_jk[23]) slot=1 actor=(\S+) profile=(\S+) weapon=(\S+) armor=(\d+)"
    first, restored = [re.findall(admitted, part) for part in (before, after)]
    if [row[0] for row in first] != ["wave_jk2", "wave_jk3"] or [row[0] for row in restored] != ["wave_jk3"]:
        raise RuntimeError(f"Incorrect one-shot activation in {logfile}: {first}, {restored}")
    if first[0][2:] != ("stormtrooper", "e11", "25") or first[1][2:] != ("academy_snowtrooper", "repeater", "50"):
        raise RuntimeError(f"Unexpected seed 10 equipment in {logfile}: {first}")
    if restored[0][2:] != first[1][2:]:
        raise RuntimeError(f"Pending wave changed after reload in {logfile}: {restored}")
    for part, second in ((before, first[1]), (after, restored[0])):
        actors = re.findall(r"EXTRA (\S+) shield=(\d*) weapon=(\S+)", part)
        a = (first[0][1], first[0][4], first[0][3])
        b = (second[1], second[4], second[3])
        if len(actors) != 5 or actors[0] != a or any(sorted(pair) != sorted([a, b])
                                                      for pair in (actors[1:3], actors[3:])):
            raise RuntimeError(f"Unexpected reinforcement roster in {logfile}: {actors}")
    travel = after.partition("Map: jk2/pit2")[2]
    if "JKX campaign encounters density=2 variety=0 equipment=2 seed=10" not in travel:
        raise RuntimeError(f"Campaign settings did not reach Pit2 in {logfile}")
    print(logfile, first, restored)


if __name__ == "__main__":
    run(Path(sys.argv[1]))
