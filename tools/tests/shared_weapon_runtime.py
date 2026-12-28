#!/usr/bin/env python3
# Copyright (C) 2026 JKX
"""Exercise shared player/NPC weapon paths in the native JK2 Pit runtime."""

from __future__ import annotations

import argparse
import json
from pathlib import Path
import sys

WEAPONS = (
    "e11", "bryar", "bowcaster", "repeater", "flechette", "demp2",
    "rocket", "disruptor", "thermal", "tripmine", "detpack", "baton",
)
LABEL = "shared-weapons"

# Diagnostic positions belong to this fixture, never to gameplay/conversion.
SETUP_SCRIPT = '''scriptEvent void attack( string attackName, string jointName );
void setupWeapons() {
    $tavion.remove();
    $player1.setOrigin( '700 -1300 -31.75' );
    $player1.setViewAngles( '0 60 0' );
    sys.setSpawnArg( "name", "weapon_actor" );
    sys.setSpawnArg( "origin", "800 -1150 -31.75" );
    sys.setSpawnArg( "action_rangedAttack", "0" );
    sys.setSpawnArg( "health", "100000" );
    sys.setSpawnArg( "team", "0" );
    sys.setSpawnArg( "force_fire", "1" );
    sys.setSpawnArg( "view_aim_point", "1100 -1150 10" );
    entity actor = sys.spawn( "stormtrooper" );
    actor.setAngles( '0 0 0' );
    actor.activate( $player1 );
}
void automaticRepeater() {
    sys.setSpawnArg( "name", "automatic_actor" );
    sys.setSpawnArg( "origin", "800 -1150 -31.75" );
    sys.setSpawnArg( "health", "100000" );
    sys.setSpawnArg( "team", "0" );
    sys.setSpawnArg( "force_fire", "1" );
    sys.setSpawnArg( "view_aim_point", "1100 -1150 10" );
    sys.setSpawnArg( "action_rangedAttack", "1" );
    sys.setSpawnArg( "weapon_attack", "repeater" );
    entity actor = sys.spawn( "stormtrooper" );
    actor.setAngles( '0 0 0' );
    actor.activate( $player1 );
}
'''


def charge_time( weapon: str, alternate: bool ) -> int:
    if weapon in ("bryar", "demp2") and alternate:
        return 1000
    if weapon == "bowcaster" and not alternate:
        return 800
    if weapon == "disruptor" and alternate:
        return 1350
    return 300 if weapon == "thermal" else 0


def fixture() -> tuple[str, str]:
    script = SETUP_SCRIPT
    commands = [
        "devmap jk2/pit", "waitMsec 1800", "god", "notarget", "give all",
        "testMission call setupWeapons", "testWeaponScope weapon_bryar", "waitMsec 800",
    ]
    for weapon in WEAPONS:
        for alternate in (False, True):
            mode = int(alternate)
            function = f"fire_{weapon}_{mode}"
            held = charge_time(weapon, alternate)
            script += f'''void {function}() {{
    entity actor = sys.getEntity( "weapon_actor" );
    actor.setHealth( 100000 );
    actor.setKey( "attack_{weapon}_altfire", "{mode}" );
    actor.setKey( "attack_{weapon}_charge_time", "{held}" );
    actor.attack( "{weapon}", "rhand" );
}}
'''
            commands += [f"echo SHARED_CASE_NPC_{weapon}_{mode}", f"testMission call {function}"]
            if held > 500:
                commands += [
                    f"waitMsec {held - 150}",
                    f'screenshot "screenshots/shared-npc-{weapon}-{mode}-charge.tga"',
                    "waitMsec 180",
                ]
            else:
                commands.append(f"waitMsec {held + 32}")
            if weapon in ("e11", "bryar", "repeater", "flechette", "disruptor"):
                commands.append(f'screenshot "screenshots/shared-npc-{weapon}-{mode}.tga"')
            # Keep the second request outside the launcher's refire and the grenade throw pose.
            commands.append("waitMsec 3000" if weapon in ("rocket", "thermal") else "waitMsec 1400")
    commands += ["echo SHARED_NPC_DONE", "remove weapon_actor", "give all", "pm_thirdPerson 0"]
    for weapon in WEAPONS:
        for alternate in (False, True):
            mode = int(alternate)
            # Finish the preceding DEMP2 or disruptor release and the weapon change before pressing fire.
            ready = 2300 if not alternate and weapon in ("rocket", "thermal") else 800
            commands += [
                f"echo SHARED_CASE_PLAYER_{weapon}_{mode}",
                f"testWeaponScope weapon_{weapon}", f"waitMsec {ready}",
            ]
            if weapon == "disruptor":
                commands += (
                    ["openq4_testInput 80 zoom", "waitMsec 200", "openq4_testInput 1450 attack"]
                    if alternate else ["openq4_testInput 100 attack"]
                )
            elif weapon == "bowcaster" and not alternate:
                commands.append("openq4_testInput 850 attack")
            else:
                held = 1100 if alternate and weapon in ("bryar", "demp2") else 350 if weapon == "thermal" else 100
                commands.append(f"openq4_testInput {held} {'zoom' if alternate else 'attack'}")
            commands.append("waitMsec 80")
            if weapon in ("e11", "bryar", "bowcaster", "flechette", "disruptor"):
                commands.append(f'screenshot "screenshots/shared-player-{weapon}-{mode}.tga"')
            commands += ["waitMsec 1500", "give all"]
    commands.extend(bowcaster_commands())
    commands.extend(thermal_commands())
    commands.extend(demp_commands())
    commands += [
        "echo SHARED_LAST_PACK_BEGIN", "testWeaponScope weapon_detpack", "waitMsec 800",
        *(["openq4_testInput 100 attack", "waitMsec 1200"] * 4),
        "openq4_testInput 100 attack", "waitMsec 1200",
        "openq4_testInput 100 zoom", "waitMsec 500", "echo SHARED_LAST_PACK_END",
        "echo SHARED_AUTOMATIC_BEGIN", "testMission call automaticRepeater", "waitMsec 2400",
        'screenshot "screenshots/shared-npc-automatic-repeater.tga"',
        "echo SHARED_AUTOMATIC_END", "remove automatic_actor", "echo SHARED_WEAPONS_DONE",
    ]
    return script, "\n".join(commands) + "\n"


def bowcaster_commands() -> list[str]:
    commands = ["give all", "testWeaponScope weapon_bowcaster", "waitMsec 800",
                "setviewpos 800 -1220 32 0 90 0", "waitMsec 1000", "echo BOW_FAN_BEGIN"]
    for held in (100, 100, 100, 100, 440, 680, 1050):
        commands += [f"openq4_testInput {held} attack", f"waitMsec {held + 1500}"]
    return commands + ["openq4_testInput 100 zoom", "waitMsec 800", "echo BOW_FAN_END",
                       """script '$player1.setKey("ammo_powercell", "12")'""", "echo BOW_LOW_BEGIN",
                       "openq4_testInput 1100 attack", "waitMsec 1600", "echo BOW_LOW_END"]


def verify_bowcaster(text: str) -> None:
    import math
    import re

    section = text.split("BOW_FAN_BEGIN", 1)[1].split("BOW_FAN_END", 1)[0]
    volleys = {}
    for tick, alt, speed, x, y, z in re.findall(
        r"JKX_BOWCASTER_PROJECTILE time=(\d+) alt=(\d) ammo=\d+ speed=([.\d]+) direction=([.\d-]+) ([.\d-]+) ([.\d-]+)", section
    ):
        yaw = math.degrees(math.atan2(float(y), float(x))) - 90
        pitch = math.degrees(math.asin(float(z)))
        volleys.setdefault(tick, []).append((int(alt), float(speed), yaw, pitch))
    if [len(v) for v in volleys.values()] != [1, 1, 1, 1, 1, 3, 5, 1]:
        raise RuntimeError(f"Incorrect Bowcaster charge progression: {volleys}")
    for index, volley in enumerate(volleys.values()):
        alternate = index == 7
        for bolt, (alt, speed, yaw, pitch) in enumerate(volley):
            expected_yaw = 5 * (bolt - (len(volley) - 1) / 2)
            if (bool(alt) != alternate or abs(yaw - expected_yaw) > 0.02
                    or abs(pitch) > (0.02 if alternate else 1.02)
                    or not 909.99 <= speed <= 1690.01 or (alternate and abs(speed - 1300) > 0.01)):
                raise RuntimeError(f"Incorrect Bowcaster projectile in volley {index}: {volley}")

    low = text.split("BOW_LOW_BEGIN", 1)[1].split("BOW_LOW_END", 1)[0]
    if re.findall(r"JKX_BOWCASTER_PROJECTILE time=\d+ alt=0 ammo=(\d+)", low) != ["2"]:
        raise RuntimeError("Fully held Bowcaster with 12 cells must fire one bolt and retain two cells")


def thermal_commands() -> list[str]:
    commands = ["give all", "testWeaponScope weapon_thermal", "waitMsec 800",
                "setviewpos 800 -1220 32 0 90 0", "waitMsec 1000", "g_debugWeapon 1", "echo THERMAL_RANGE_BEGIN"]
    for button in ("attack", "zoom"):
        for held in (80, 460, 1100):
            commands += [f"openq4_testInput {held} {button}", f"waitMsec {held + 1500}"]
    return commands + ["waitMsec 5000", "echo THERMAL_RANGE_END", "g_debugWeapon 0"]


def verify_thermal(text: str) -> None:
    import math
    import re

    section = text.split("THERMAL_RANGE_BEGIN", 1)[1].split("THERMAL_RANGE_END", 1)[0]
    shots = re.findall(r"JKX_THERMAL_SHOT \d+ (\d) (\d+) \d+ ([.\d]+) ([.\d-]+)", section)
    if [int(s[0]) for s in shots] != [0, 0, 0, 1, 1, 1]:
        raise RuntimeError(f"Missing thermal throws: {shots}")
    for mode, held, speed, vertical in shots:
        forward = max(135, min(900, int(held)))
        # Remove the upward impulse before comparing speed along the actual aim ray.
        launch_speed = math.sqrt(float(speed) ** 2 - 240 * float(vertical) + 120 ** 2)
        if abs(launch_speed - forward) > 0.1 or abs(float(vertical) - 120) > forward * math.sin(math.radians(1)):
            raise RuntimeError(f"Incorrect thermal velocity: {mode=} {held=} {speed=} {vertical=}")

    events = {}
    for time, projectile, event, mode in re.findall(r"THERMAL_EVENT (\d+) (\d+) (launch|warning|impact|fuse)(?: ([01]))?", section):
        events.setdefault(projectile, {})[event] = (int(time), mode)
    timed = [e for e in events.values() if "launch" in e and "warning" in e and "fuse" in e]
    if not timed or not any(4050 <= e["warning"][0] - e["launch"][0] <= 4366 for e in timed):
        raise RuntimeError(f"No full four-second thermal fuse: {events}")
    if any(not 800 <= e["fuse"][0] - e["warning"][0] <= 832 for e in timed):
        raise RuntimeError(f"Incorrect thermal warning duration: {events}")
    if not any(e.get("launch", (0, ""))[1] == "1" and "impact" in e and "warning" not in e for e in events.values()):
        raise RuntimeError(f"No direct-impact alternate thermal: {events}")


def demp_commands() -> list[str]:
    commands = ["give all", "testWeaponScope weapon_demp2", "waitMsec 800",
                "setviewpos 800 -1220 32 80 90 0", "waitMsec 1000", "g_debugWeapon 1", "echo DEMP_RANGE_BEGIN"]
    for held in (600, 1100, 1600):
        commands += [f"openq4_testInput {held} zoom", f"waitMsec {held + 2300}"]
    return commands + ["echo DEMP_RANGE_END", "g_debugWeapon 0"]


def verify_demp(text: str) -> None:
    import re
    section = text.split("DEMP_RANGE_BEGIN", 1)[1].split("DEMP_RANGE_END", 1)[0]
    shots = re.findall(r"JKX_DEMP2_SHOT \d+ (\d) (\d+) ([.\d]+)", section)
    if [(int(tier), int(ammo), float(speed)) for tier, ammo, speed in shots] != [
        (1, 290, 4096), (2, 270, 4096), (3, 240, 4096)
    ]:
        raise RuntimeError(f"Incorrect DEMP2 charge, ammo or flight speed: {shots}")
    sections = section.split("JKX_DEMP2_SHOT")[1:]
    for shot in sections:
        if len(re.findall(r"DEMP2_PULSE_HIT target=player1 ", shot)) != 1:
            raise RuntimeError("The floor-directed pulse should reach the stationary shooter once")


def deploy_save_fixture() -> tuple[str, str]:
    commands = ["devmap jk2/pit", "waitMsec 1800", "god", "notarget", "give all", "testMission call setupWeapons",
                "testMission call plantNpcPack", "waitMsec 500", "openq4_testInput 64 impulse 11", "waitMsec 800",
                "setviewpos 700 -1350 32 75 270 0", "waitMsec 500"]
    commands += ["openq4_testInput 100 attack", "waitMsec 1100"] * 5
    commands += ["openq4_testInput 64 impulse 1", "waitMsec 800", "saveGame deploy_parity", "waitMsec 700",
                 "loadGame deploy_parity", "waitMsec 500", "echo DEPLOY_RESTORE", "testMission player1",
                 "openq4_testInput 64 impulse 11", "waitMsec 800", "testMission player1",
                 "openq4_testInput 100 zoom", "waitMsec 500", "listEntities *detpack_projectile*",
                 "echo DEPLOY_OWNERS_END", "remove weapon_actor", "give all", "testWeaponScope weapon_tripmine",
                 "waitMsec 800", "echo MINE_LIMIT_BEGIN"]
    for index in range(11):
        commands += ["give all", f"setviewpos {730 + 12 * index} -1220 32 75 90 0", "waitMsec 200",
                     "openq4_testInput 64 attack", "waitMsec 900"]
    commands += ["listEntities *tripmine_projectile*", "echo MINE_LIMIT_END", "quit"]
    script = SETUP_SCRIPT + """
void plantNpcPack() {
    entity actor = sys.getEntity( "weapon_actor" );
    actor.setKey( "attack_detpack_altfire", "0" );
    actor.attack( "detpack", "rhand" );
}
"""
    return script, "\n".join(commands) + "\n"


def verify_deploy_save(text: str) -> dict:
    import re
    restored = text.split("DEPLOY_RESTORE", 1)[1].split("DEPLOY_OWNERS_END", 1)[0]
    if "JKX_DETPACK_REMOTE count=5 ammo=0" not in restored:
        raise RuntimeError("Reselected remote did not detonate all five player packs after loading")
    survivors = re.findall(r"^\s*\d+:\s+detpack_projectile\s+jkxDeployedCharge\s+(\S+)", restored, re.M)
    if len(survivors) != 1:
        raise RuntimeError(f"Expected the other planter's pack to survive: {survivors}")
    mines = text.split("MINE_LIMIT_BEGIN", 1)[1].split("MINE_LIMIT_END", 1)[0]
    placements = re.findall(r"JKX_DEPLOY_SHOT name=(\S+) role=1", mines)
    active = set(re.findall(r"^\s*\d+:\s+tripmine_projectile\s+jkxDeployedCharge\s+(\S+)", mines, re.M))
    if len(placements) != 11 or active != set(placements[1:]):
        raise RuntimeError(f"Expected the ten newest mines: {placements=} {active=}")
    return {"last_detpack": True, "both_owners": True, "oldest_mine_retired": True, "cases": []}


def pulse_save_fixture() -> tuple[str, str]:
    commands = ["devmap jk2/pit", "waitMsec 1800", "god", "notarget", "give all", "testWeaponScope weapon_demp2",
                "waitMsec 800", "setviewpos 800 -1220 32 80 90 0", "waitMsec 1000", "g_debugWeapon 1",
                "testMission tavion", "openq4_testInput 600 zoom", "waitMsec 950", "echo PULSE_SAVE",
                "saveGame pulse_parity", "waitMsec 1300", "echo PULSE_NORMAL", "testMission tavion",
                """script 'sys.println("PULSE_SHOCK " + $tavion.getFloatKey("shockedUntil"))'""",
                "loadGame pulse_parity", "waitMsec 1300", "echo PULSE_LOADED", "testMission tavion",
                """script 'sys.println("PULSE_SHOCK " + $tavion.getFloatKey("shockedUntil"))'""", "quit"]
    return "", "\n".join(commands) + "\n"


def verify_pulse_save(text: str) -> dict:
    import re
    def outcome(marker):
        section = text.split(marker, 1)[1]
        return (int(re.search(r"testMission: name=tavion health=(-?\d+)", section)[1]),
                float(re.search(r"^PULSE_SHOCK ([.\d]+)", section, re.M)[1]))
    normal = outcome("PULSE_NORMAL")
    loaded = outcome("PULSE_LOADED")
    crossings = re.findall(r"DEMP2_PULSE_HIT target=tavion elapsed=(\d+)", text)
    if len(crossings) != 2 or crossings[0] != crossings[1] or loaded != normal or normal[1] <= 0:
        raise RuntimeError(f"DEMP2 mid-shell restore differed: {crossings=} {normal=} {loaded=}")
    return {"crossings": crossings, "health": loaded[0], "shocked_until": loaded[1], "cases": []}


def npc_bow_fixture() -> tuple[str, str]:
    script = SETUP_SCRIPT
    commands = ["devmap jk2/pit", "waitMsec 1800", "god", "notarget", "testMission call setupWeapons",
                "waitMsec 800", "g_debugWeapon 1"]
    for aim in (-10, 0, 5):
        for alt in (0, 1):
            name = f"bowAim{aim + 10}Mode{alt}"
            script += f"""void {name}() {{
    entity actor = sys.getEntity( "weapon_actor" );
    actor.setKey( "currentAim", "{aim}" );
    actor.setKey( "attack_accuracy", "7" );
    actor.setKey( "attack_bowcaster_cone", "0" );
    actor.setKey( "attack_bowcaster_altfire", "{alt}" );
    actor.setKey( "attack_bowcaster_charge_time", "0" );
    actor.attack( "bowcaster", "rhand" );
}}
"""
            commands.extend([f"testMission call {name}", "waitMsec 850"] * (12 if not alt else 2))
    return script, "\n".join(commands + ["quit", ""])


def verify_npc_bow(text: str) -> dict:
    import math
    import re
    def angles(vector):
        x, y, z = vector
        return math.degrees(math.atan2(y, x)), math.degrees(math.atan2(z, math.hypot(x, y)))
    samples = {}
    pattern = r"NPC_BOW aim=(-?\d+) alt=(\d) bolt=0 count=1 origin=\(([^)]+)\) sight=\(([^)]+)\) velocity=\(([^)]+)\)"
    for aim, alt, origin, sight, velocity in re.findall(pattern, text):
        yaw, pitch = angles(map(float, sight.split()))
        target_yaw, target_pitch = angles(t - float(o) for t, o in zip((1100, -1150, 10), origin.split()))
        if abs((yaw - target_yaw + 180) % 360 - 180) > 0.01 or abs(pitch - target_pitch) > 0.01:
            raise RuntimeError(f"Extra dispersion before the NPC weapon calculation: {sight=} {origin=}")
        shot_yaw, shot_pitch = angles(map(float, velocity.split()))
        delta = abs((shot_yaw - yaw + 180) % 360 - 180), abs(shot_pitch - pitch)
        samples.setdefault((int(aim), int(alt)), []).append(delta)
    report = {}
    for aim in (-10, 0, 5):
        for alt in (0, 1):
            hits = samples.get((aim, alt), [])
            spread = 0 if alt else 0.5 + (6 - aim) * 0.25
            if len(hits) != (2 if alt else 12):
                raise RuntimeError(f"Missing NPC Bowcaster shots for {aim=}, {alt=}: {len(hits)}")
            yaw, pitch = map(max, zip(*hits))
            if yaw > spread + 0.01 or pitch > spread + (0 if alt else 1) + 0.01:
                raise RuntimeError(f"Bowcaster exceeded the retail bounds: {aim=} {alt=} {yaw=} {pitch=}")
            if not alt and yaw < spread * 0.25:
                raise RuntimeError(f"Expected measurable horizontal NPC dispersion at {aim=}")
            report[f"{aim}/{alt}"] = [round(yaw, 3), round(pitch, 3)]
    return report


def npc_lob_fixture() -> tuple[str, str]:
    script = SETUP_SCRIPT + """
void throwAtEnemy() {
    entity actor = sys.getEntity( "weapon_actor" );
    actor.setOrigin( '700 -1300 -31' );
    actor.setAngles( '0 0 0' );
    $player1.setOrigin( '900 -1300 -31' );
    actor.setEnemy( $player1 );
    actor.setKey( "view_aim_point", "900 -1300 0" );
    actor.attack( "thermal", "rhand" );
}
"""
    wall = 'name lob_wall origin "805 -1300 -40" mins "-5 -160 -80" maxs "5 160 500" solid 1'
    commands = ["devmap jk2/pit", "waitMsec 1600", "god", "testMission call setupWeapons", "waitMsec 600",
                "g_debugWeapon 1"]
    for mode in ("open", "solid", "breakable"):
        if mode != "open":
            entity = "func_static" if mode == "solid" else "func_static spawnclass idDamagable breakable 1 health 5000"
            commands += [f"spawn {entity} {wall}", "waitMsec 120"]
        commands += [f"echo LOB_{mode}_BEGIN", "testMission call throwAtEnemy", "waitMsec 1200",
                     f"echo LOB_{mode}_END"]
        if mode != "open":
            commands += ["remove lob_wall", "waitMsec 100"]
    return script, "\n".join(commands + ["quit", ""])


def verify_npc_lob(text: str) -> dict:
    import re
    report = {}
    for mode in ("open", "solid", "breakable"):
        section = text.split(f"LOB_{mode}_BEGIN", 1)[1].split(f"LOB_{mode}_END", 1)[0]
        rows = re.findall(r"THERMAL_ARC speed=(\d+) blocked=(\d) miss2=([.\d]+) hit=(\S+) velocity=\(([^)]+)\)", section)
        result = re.search(r"THERMAL_LOB solid=0 velocity=\(([^)]+)\)", section)
        if not result:
            raise RuntimeError(f"No valid NPC thermal launch in {mode}: {section[-1600:]}")
        if mode == "open":
            if rows and rows[-1][1] == "1" and len(rows) == 7:
                raise RuntimeError(f"Open thermal route never found a usable arc: {rows}")
        else:
            if [r[0] for r in rows] != ["300", "200", "400", "500", "600", "700", "800"] or any(
                blocked != "1" or hit != "lob_wall" for _, blocked, _, hit, _ in rows
            ):
                raise RuntimeError(f"Expected seven blocked thermal arcs at the {mode} wall: {rows}")
            best = min(rows, key=lambda row: float(row[2])) if mode == "solid" else rows[-1]
            if result[1] != best[4]:
                raise RuntimeError(f"Wrong fallback for {mode}: {result[1]} vs {best}")
        launch_id = re.search(r"THERMAL_EVENT \d+ (\d+) launch", section)[1]
        touches = re.findall(rf"THERMAL_TOUCH id={launch_id} hit=(\S+)", section)
        expected = "player1" if mode == "open" else "lob_wall"
        if expected not in touches:
            raise RuntimeError(f"Native projectile missed {expected} in {mode}: {touches}")
        report[mode] = {"attempts_hitting_geometry": len(rows), "velocity": result[1]}
    return report


def verify_log( text: str ) -> dict:
    if "ERROR:" in text or "FATAL:" in text or "SHARED_WEAPONS_DONE" not in text:
        raise RuntimeError("Native weapon fixture failed; inspect shared-weapons.log")
    verify_bowcaster(text)
    verify_thermal(text)
    verify_demp(text)
    cases = []
    for role, actor in (("NPC", "weapon_actor"), ("PLAYER", "player1")):
        for weapon in WEAPONS:
            for mode in (0, 1):
                marker = f"SHARED_CASE_{role}_{weapon}_{mode}"
                section = text.split(marker, 1)[1].split("SHARED_CASE_", 1)[0].split("SHARED_AUTOMATIC_BEGIN", 1)[0]
                effective_mode = 0 if weapon == "baton" else mode
                cue = f"WEAPON_CUE actor={actor} weapon=weapon_{weapon} alt={effective_mode} "
                if cue not in section:
                    raise RuntimeError(f"Missing expected native fire cue: {marker}")
                cases.append({"role": role, "weapon": weapon, "alternate": bool(mode), "cue_verified": True})
    automatic = text.split("SHARED_AUTOMATIC_BEGIN", 1)[1].split("SHARED_AUTOMATIC_END", 1)[0]
    if "weapon=weapon_repeater" not in automatic or "weapon=weapon_e11" in automatic:
        raise RuntimeError("Animation callbacks did not retain the equipped Repeater")
    for weapon in ("bryar", "bowcaster", "demp2"):
        if f"WEAPON_CHARGE actor=weapon_actor weapon=weapon_{weapon} " not in text:
            raise RuntimeError(f"Missing NPC charge presentation: {weapon}")
    last_pack = text.split("SHARED_LAST_PACK_BEGIN", 1)[1].split("SHARED_LAST_PACK_END", 1)[0]
    if "role=2 proximity=0 ammo=0" not in last_pack or "JKX_DETPACK_REMOTE count=5 ammo=0" not in last_pack:
        raise RuntimeError("The last DetPack was not deployed and detonated with an empty reserve")
    return {"cases": cases, "automatic_repeater": True, "last_detpack": True}


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[2])
    parser.add_argument("--q4", type=Path, required=True)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--npc-lob", action="store_true", help="check blocked and clear NPC thermal throws")
    mode.add_argument("--npc-bow", action="store_true", help="measure NPC Bowcaster dispersion across aim ratings")
    mode.add_argument("--pulse-save", action="store_true", help="compare a DEMP2 target before and after restoring an active shell")
    mode.add_argument("--deploy-save", action="store_true", help="check remote reselection, ownership and the ten-mine limit")
    args = parser.parse_args()
    root = args.root.resolve()
    profile = root / ".tmp/jkx/test-profiles/charge-light"
    game = profile / "jkx"
    sys.path.insert(0, str(root / "tools/build"))
    from convert_kejim_campaign import native_run

    if args.npc_lob:
        label, scenario, verify = "npc-lob", npc_lob_fixture, verify_npc_lob
    elif args.npc_bow:
        label, scenario, verify = "npc-bow", npc_bow_fixture, verify_npc_bow
    elif args.deploy_save:
        label, scenario, verify = "deploy-save", deploy_save_fixture, verify_deploy_save
    elif args.pulse_save:
        label, scenario, verify = "pulse-save", pulse_save_fixture, verify_pulse_save
    else:
        label, scenario, verify = LABEL, fixture, verify_log
    script, config = scenario()
    (game / "configs").mkdir(parents=True, exist_ok=True)
    (game / "configs" / f"{label}.cfg").write_text(config, encoding="ascii")
    (profile / f"{label}-process.log").unlink(missing_ok=True)
    override = game / "maps/jk2/pit.script"
    if override.exists():
        raise RuntimeError(f"Refusing to overwrite an existing script override: {override}")
    override.parent.mkdir(parents=True, exist_ok=True)
    settings = {
        "r_mode": "-1", "r_windowWidth": "1920", "r_windowHeight": "1080",
        "r_borderless": "0", "r_borderlessDefaultMigrated": "1", "r_screen": "0",
        "r_hiddenWindow": "0", "r_screenFraction": "100", "developer": "1", "d_weapon": "2",
        "com_showFPS": "1", "com_showLightCount": "1",
        "com_skipLoadingContinue": "1", "com_loadingContinueAutoAdvance": "1",
    }
    arguments = [part for key, value in settings.items() for part in ("+set", key, value)]
    try:
        if script:
            override.write_text(script, encoding="ascii")
        native_run(
            root / ".install/jkx.exe", root / ".install", args.q4.resolve(),
            profile, root / ".tmp/jkx/runtime-cache", label,
            arguments + ["+exec", f"configs/{label}.cfg"], 230,
        )
    finally:
        if script:
            override.unlink(missing_ok=True)
    text = (game / "logs" / f"{label}.log").read_text(encoding="utf-8", errors="replace")
    report = verify(text)
    (root / f".tmp/jkx/{label}-report.json").write_text(
        json.dumps(report, indent=2) + "\n", encoding="utf-8",
    )
    if args.npc_lob:
        print("NPC thermal trajectories", report)
        return
    if args.npc_bow:
        print("NPC Bowcaster peak yaw/pitch deviations in degrees", report)
        return
    if args.pulse_save:
        print("Verified mid-pulse restore", report)
        return
    if args.deploy_save:
        print("Verified remote reselection after save/load, two planters and the oldest-mine limit.")
        return
    print(f"Verified {len(report['cases'])} player/NPC mode cases, charging, last-pack detonation and animation callbacks.")


if __name__ == "__main__":
    main()
