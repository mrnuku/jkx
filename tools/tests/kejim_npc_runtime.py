"""Exercise the shared NPC script events on the campaign's Jan in Kejim Post."""

import argparse
import os
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from convert_kejim_campaign import native_run


def actor_commands() -> list[str]:
    jan = "$q3_jan_347"
    expressions = [
        f'{jan}.getKey("spawnclass")',
        f'{jan}.getFloatKey("voice_ready")',
        f'{jan}.jkxSetActor("SET_FOLLOWDIST", 176)',
        f'{jan}.getFloatKey("follow_distance")',
        f'{jan}.setNamedLeader("kyle")',
        f'({jan}.getLeader() == $player1)',
    ]
    commands = ["devmap jk2/kejim_post", "waitMsec 1000"]
    for index, expression in enumerate(expressions):
        commands.append(f"""script 'sys.println("JAN_CHECK_{index} " + {expression})'""")
    commands.extend(["listEntities q3_stormtrooper_349", "listEntities q3_jan_347"])
    for definition in ("default_imperial", "base_security_officer"):
        commands.extend([f"spawn {definition} name dispatch_{definition}", f"listEntities dispatch_{definition}"])
    return commands


def weapon_commands() -> list[str]:
    # Exercise the door shot at the authored nav marker, then give the guard a visible enemy.
    return """developer 1
devmap jk2/kejim_post
waitMsec 1500
god
notarget
give all
waitMsec 7000
testWeaponScope weapon_e11
waitMsec 1400
openq4_testInput 800 attack
waitMsec 1100
openq4_testInput 800 zoom
waitMsec 1100
testWeaponScope weapon_repeater
waitMsec 1100
openq4_testInput 600 attack
waitMsec 1400
developer 1
devmap jk2/kejim_post
waitMsec 8000
god
echo JAN_DOOR_BEGIN
setviewpos 180 -560 75 90
ai_debugActions q3_jan_347
script '$q3_jan_347.setOrigin($q3_navgoal_339.getOrigin())'
script '$q3_jan_347.jkxViewTarget("aim_at_door")'
script '$q3_jan_347.jkxSetActor("SET_FIRE_WEAPON", 1)'
script '$q3_jan_347.jkxPlayUpperAnim("ranged_attack")'
waitMsec 750
script '$q3_jan_347.jkxSetActor("SET_FIRE_WEAPON", 0)'
testMission q3_jan_347
echo JAN_DOOR_END
setviewpos 335 -1796 -50 0
script 'sys.println("BASE_CHECK TARGET " + $q3_stormtrooper_349.setNamedEnemy("kyle"))'
waitMsec 4500
testMission q3_stormtrooper_349
""".splitlines()


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--weapons", action="store_true", help="exercise player and NPC weapon paths")
    args = parser.parse_args()
    runtime = ROOT / ".install"
    profile = ROOT / ".tmp/jkx/test-profiles/charge-light"
    label = "kejim-npc-weapons" if args.weapons else "kejim-npc-script"
    config = profile / "jkx/configs" / (label + ".cfg")
    commands = weapon_commands() if args.weapons else actor_commands()
    config.write_text("\n".join(commands + ["waitMsec 100", ""]), encoding="ascii")
    (profile / (label + "-process.log")).unlink(missing_ok=True)
    client = runtime / ("openQ4-client_x64.exe" if os.name == "nt" else "openQ4-client_x64")
    log = native_run(client, runtime, args.q4.resolve(), profile,
                     ROOT / ".tmp/jkx/runtime-cache", label,
                     ["+set", "com_skipLoadingContinue", "1", "+set", "com_loadingContinueAutoAdvance", "1",
                      "+set", "r_mode", "-1", "+set", "r_windowWidth", "1920", "+set", "r_windowHeight", "1080",
                      "+exec", "configs/" + config.name], 180, visible=True)
    if args.weapons:
        door = log.partition("\nJAN_DOOR_BEGIN")[2].partition("\nJAN_DOOR_END")[0]
        for weapon, mode in (("e11", 0), ("e11", 1), ("repeater", 0)):
            if f"WEAPON_CUE actor=player1 weapon=weapon_{weapon} alt={mode}" not in log:
                raise RuntimeError(f"Missing player {weapon} shot in mode {mode}")
        if door.count("WEAPON_SHOT actor=q3_jan_347 weapon=weapon_e11 alt=1") < 2:
            raise RuntimeError("Jan did not fire an alternate E-11 burst during the scripted firing window")
        if "WEAPON_SHOT actor=q3_stormtrooper_349 weapon=weapon_e11 alt=0" not in log:
            raise RuntimeError("The guard did not fire its E-11 at the designated enemy")
        print("Verified player E-11 primary/alternate, repeater fire, Jan's door burst, and guard combat fire.")
        return
    # listEntities prints the registered C++ class of the live instance.
    for name, cls in (("q3_jan_347", "jkxNPC"), ("q3_stormtrooper_349", "jkxStormtrooper"),
                      ("dispatch_default_imperial", "jkxStormtrooper"), ("dispatch_base_security_officer", "jkxStormtrooper")):
        if not re.search(rf"^\s*\d+:\s+\S+\s+{cls}\s+{name}\s*$", log, re.M):
            raise RuntimeError(f"Missing live {cls} instance for {name}")
    expected = ["jkxNPC", "1", "1", "176", "1", "1"]
    for index, value in enumerate(expected):
        if f"JAN_CHECK_{index} {value}" not in log.splitlines():
            raise RuntimeError(f"Jan check {index} failed. See {profile}/jkx/logs/{label}.log")
    print("Jan spawned, bound her voice, accepted a follow distance, and acquired the player as leader.")


if __name__ == "__main__":
    main()
