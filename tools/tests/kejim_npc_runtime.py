# Copyright (C) 2026 JKX
"""Exercise the shared NPC script events on the campaign's Jan in Kejim Post."""

import argparse
from contextlib import ExitStack
import math
from itertools import groupby
import os
from pathlib import Path
import re
import struct
import statistics
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from convert_kejim_campaign import native_run


def officer_movement(combat: str, actor: str, enemy: str) -> str | None:
    actor, enemy = re.escape(actor), re.escape(enemy)
    observed = rf"testMissionAI: name={actor} [^\n]*goal="
    if re.search(observed + rf"{enemy}\b", combat):
        return "pursuit"

    # Commander can call AssignManeuver on a different group member. The member
    # then logs the reservation and order without its own periodic ST_SQUAD.
    assignment = (
        rf"^JKX_COMBAT_POINT actor={actor} point=(q3_combat_point_\d+) source=\d+ route=\d+\n"
        rf"ST_ORDER t=(\d+) member={actor} commander=[1-9]\d* point=[1-9]\d* state=4\n"
        rf"\2 {actor}: move MOVE_TO_POSITION [^\n]* enemy {enemy} "
    )
    snapshot = rf"^ST_SQUAD [^\n]*actor={actor} enemy={enemy} [^\n]*goal=(q3_combat_point_\d+) state=\d+ point=[1-9]\d*"
    for pattern in (assignment, snapshot):
        for order in re.finditer(pattern, combat, re.M):
            if re.search(observed + rf"{order[1]}\b", combat[order.end():]):
                return order[1]
    return None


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
    # Use the same humanoid hull to isolate Outcast team, class and spawn-flag dispatch.
    for name, keys, x, y in (
        ("ordinary", "", 475, -1810),
        ("scene", "spawnflags 32", 475, -1730),
        ("kyle_actor", "npc_class kyle", 535, -1810),
        ("seeker_class", "npc_class seeker", 535, -1730),
        ("assigned", "leader scene behavior bs_wait", 600, -1810),
        ("unassigned", 'leader ""', 600, -1730),
    ):
        commands.append(f'spawn jan name {name} {keys} origin "{x} {y} -62"')
    commands.append("waitMsec 400")
    # Let the opening cinematic skip finish: retail only updates yaw during a skip.
    commands.extend(("ai_debugActions ordinary", "waitMsec 15000"))
    # Q3_SetViewTarget calls Q3_SetDPitch. Exercise both pitch signs and the retail one-degree margins.
    for name, height in (("above", 220), ("below", -220)):
        commands.append(f'spawn func_static name {name} source_targetname {name} origin "495 -1810 {height}"')
        commands.extend(("wait 1", f"testMission {name}"))
        commands.append(f"""script 'sys.println("VIEW_RESULT {name} " + $ordinary.jkxViewTarget("{name}"))'""")
        commands.append(f"""script 'sys.println("VIEW_PITCH {name} " + $ordinary.getFloatKey("view_pitch"))'""")
    for angle in (350, 1, 0):
        commands.append(f"""script '$ordinary.jkxSetActor("SET_DPITCH", {angle})'""")
        commands.append(f"""script 'sys.println("DIRECT_PITCH {angle} " + $ordinary.getFloatKey("view_pitch"))'""")
    commands.extend(["""script '$q3_stormtrooper_349.jkxSetActor("SET_DPITCH", 75)'""",
                     """script 'sys.println("GUARD_PITCH " + $q3_stormtrooper_349.getFloatKey("view_pitch"))'"""])
    for name, leader in (("ordinary", "player1"), ("scene", "null_entity"), ("kyle_actor", "null_entity"),
                         ("seeker_class", "null_entity"), ("assigned", "scene"), ("unassigned", "null_entity")):
        commands.append(f"""script 'sys.println("ALLY_INIT {name} " + (${name}.getLeader() == ${leader}) + " state=" + ${name}.getKey("behavior"))'""")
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
g_debugWeapon 1
echo E11_PRIMARY
testMission player1
openq4_testInput 800 attack
waitMsec 1100
echo E11_ALTERNATE
testMission player1
openq4_testInput 800 zoom
waitMsec 1100
echo E11_END
testMission player1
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
script '$q3_jan_347.jkxSetActor("SET_WEAPON", 0)'
echo JAN_DISARMED
script 'sys.println("PENDING_FIRE " + $q3_jan_347.jkxSetActor("SET_FIRE_WEAPON", 1))'
waitMsec 1100
echo JAN_REARM
script 'sys.println("RESTORE_E11 " + $q3_jan_347.jkxSetActor("SET_WEAPON", 1))'
script '$q3_jan_347.jkxPlayUpperAnim("ranged_attack")'
waitMsec 900
script '$q3_jan_347.jkxSetActor("SET_FIRE_WEAPON", 0)'
echo JAN_RELEASE
waitMsec 900
echo JAN_FINISHED
devmap jk2/kejim_post
waitMsec 1500
god
waitMsec 4000
setviewpos 800 -1796 -40 180
waitMsec 200
script 'sys.println("BASE_CHECK TARGET " + $q3_stormtrooper_349.setNamedEnemy("kyle"))'
waitMsec 400
testMission q3_stormtrooper_349
""".splitlines()


def exterior_lift_commands() -> list[str]:
    # Position Kyle between firing stations; Jan takes all her orders from the mission.
    commands = [
        "developer 1", "g_skill 1", "devmap jk2/kejim_post", "god", "ai_debugActions q3_jan_347",
        "waitMsec 8000",
        "give all", "testWeaponScope weapon_e11", "setviewpos 700 -2820 125 90",
        "openq4_testInput 1450 forward 127", "waitMsec 5250",
    ]
    for station, enemies in (
        ("335 -1796 8 0", (349, 1476, 350)), ("-360 -650 77 0", (783, 784, 348)),
        ("-394 -271 77 0", (790, 857)), ("170 -320 406 90", (801,)),
        ("-360 -650 77 0", (348, 783, 784, 790, 857)),
        ("150 -1796 8 0", (350,)), ("1260 -2180 8 0", (350,)),
    ):
        commands.extend([f"setviewpos {station}", "waitMsec 400"])
        for source in enemies:
            actor = f"q3_stormtrooper_{source}" if source in (349, 1476) else f"q3_combat_actor_spawner_{source}_actor"
            commands.extend([f"openq4_testInput 2300 aimEye {actor} attack",
                             "waitMsec 2450"])
    # Cover Jan while the door squad emerges. The encounter can kill her here.
    commands.extend(["setviewpos -360 -650 77 0", "waitMsec 1000"])
    for source in (787, 788, 341, 787, 788, 341):
        commands.extend([f"openq4_testInput 2150 aimEye q3_combat_actor_spawner_{source}_actor attack",
                         "waitMsec 2300"])
    commands.extend([
        "setviewpos -38 152 539 90", "waitMsec 300", "openq4_testInput 320 use",
        "waitMsec 7000", "setviewpos -497 -368 77 180", "waitMsec 300",
        "openq4_testInput 360 aim q3_emplaced_385 use", "waitMsec 700",
        """script '$player1.setViewAngles(sys.VecToAngles($q3_navgoal_331.getOrigin() - $q3_emplaced_385.getOrigin()))'""",
        "waitMsec 180", "openq4_testInput 7000 attack", "waitMsec 7500", "openq4_testInput 6000 attack",
        "waitMsec 6300", "openq4_testInput 300 jump",
        "waitMsec 700", "testMission q3_breakable_381",
        "waitMsec 17600", "setviewpos 560 -498 83 0", "waitMsec 350", "openq4_testInput 1450 forward 127",
        "waitMsec 20500", "testMission q3_jan_347",
        """script 'sys.println("LANDING_REACHED " + $q3_jan_347.jkxNavGoalStatus("leave_lift"))'""",
    ])
    return commands


def verify_exterior_orders(log: str) -> None:
    orders = re.findall(r"^JAN_ROUTE [\d.]+ state=(\w+) leader=(\d) chase=(\d) hold=(\d) point=(\d+)$",
                        log, re.M)
    if not any(state == "bs_follow_leader" and leader == "1" for state, leader, _, _, _ in orders):
        raise RuntimeError("No authored follow order observed on the shuttle route")
    holds = [int(point) for state, leader, _, hold, point in orders
             if state == "bs_default" and leader == "0" and hold == "1"]
    if not holds or any(holds):
        raise RuntimeError(f"Expected Jan to leave cover unreserved during the door and lift hold: {holds}")
    reserved = sum(int(point) != 0 for _, _, _, _, point in orders)
    print(f"Jan had an assigned combat point at {reserved}/{len(orders)} exterior route samples.")


def verify_generator(log: str, after_alarm: bool) -> None:
    if re.search(r"'player1' telefragged '[^']+'", log):
        raise RuntimeError("A test station placed Kyle inside a live entity")
    if after_alarm:
        encounter = log.partition("\nBEFORE_GENERATOR_TRIGGER")[0]
        raised, marker, console = encounter.partition("\nBASE_ALERT 1")
        if not marker or "goal=set_alarm" not in raised or "testMission: name=q3_stage_speaker_644" not in raised:
            raise RuntimeError("The booth officer did not raise the alarm before the player used the console")
        if "goal=control_booth1" not in console or "testMission: missing=q3_stage_speaker_644" not in console:
            raise RuntimeError("Jan did not shut off the active alarm before the generator encounter")
    before = log.partition("\nBEFORE_GENERATOR_TRIGGER")[2].partition("\nWALK_TO_GENERATOR")[0]
    if not before:
        raise RuntimeError("Missing pre-trigger inventory")
    after = log.partition("\nWALK_TO_GENERATOR")[2]
    for number in (193, 323, 819, 827, 828):
        member = rf"jkxStormtrooper\s+q3_combat_actor_spawner_{number}_actor\b"
        if re.search(member, before) or not re.search(member, after):
            raise RuntimeError(f"Generator squad member {number} did not spawn on crossing")
    mouse = r"jkxMouseDroid\s+jkxMouseDroid_mouse_droid_\d+"
    if not set(re.findall(mouse, after)).difference(re.findall(mouse, before)):
        raise RuntimeError("Crossing the generator trigger did not add the mouse droid")
    officer = "q3_combat_actor_spawner_193_actor"
    before_alarm_squad = log.partition("\nBEFORE_GENERATOR_TRIGGER")[0]
    commanders = {officer}
    booth_officer = "q3_combat_actor_spawner_335_actor"
    if after_alarm and re.search(rf"ST_SQUAD .*actor={booth_officer} enemy=player1 .*commander={booth_officer} rank=5\b", before_alarm_squad):
        commanders.add(booth_officer)
    observed = set(re.findall(rf"ST_SQUAD .*actor={officer} enemy=player1 .*?commander=(\S+) rank=5\b", after))
    if not observed.intersection(commanders):
        raise RuntimeError(f"Generator squad did not fight under an eligible officer: {observed}")
    shots = set(re.findall(r"WEAPON_SHOT actor=q3_combat_actor_spawner_(193|323|819|827|828)_actor ", after))
    if "193" not in shots or len(shots) < 2:
        raise RuntimeError("Missing combat fire from the generator officer or his troopers")
    first_orders = {}
    for member, point in re.findall(r"ST_ORDER .*?member=q3_combat_actor_spawner_(193|323|819|827|828)_actor .*?point=(\d+) state=4\b", after):
        first_orders.setdefault(member, int(point))
    if len(set(first_orders.values()) - {0}) < 2:
        raise RuntimeError("No distinct generator squad combat-point assignments")
    print(f"All six actors spawned on crossing. {len(first_orders)} received orders and {len(shots)} fired.")


def flash_angle(weapon, basis, bolt):
    # LOD 0 *flash tag, negative Y as in CG_Player, rotated +90 about Z by the GLM exporter.
    # Measured from blaster_r/blaster_w, heavy_repeater/heavy_repeater_w, briar_pistol/briar_pistol_w.
    flash_axes = {"e11": (0.999961, -0.002590, -0.008429),
                  "repeater": (0.985172, -0.002004, 0.171560),
                  "bryar": (0.986387, 0.000440, 0.164437)}
    flash = flash_axes[weapon]
    matrix = list(map(float, basis.split()))
    direction = list(map(float, bolt.split()))
    world = [sum(flash[row] * matrix[row * 3 + col] for row in range(3)) for col in range(3)]
    if abs(math.hypot(*world) - 1) > 0.001 or abs(math.hypot(*direction) - 1) > 0.001:
        raise RuntimeError(f"Invalid rendered {weapon} muzzle or bolt direction")
    dot = sum(a * b for a, b in zip(world, direction))
    return math.degrees(math.acos(max(-1, min(1, dot))))


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--weapons", action="store_true", help="exercise player and NPC weapon paths")
    parser.add_argument("--remove-order", action="store_true", help="verify Outcast PVS removal and the authored third target")
    parser.add_argument("--noclip-order", action="store_true", help="move Jan through a solid floor and restore grounded movement")
    parser.add_argument("--sleep-order", action="store_true", help="exercise default sleep with a running footstep and an authored wake callback")
    parser.add_argument("--cinematic-order", action="store_true", help="check scripted movement, facing and fire independently of the camera")
    parser.add_argument("--search-reload", choices=("pause", "travel"), help="restore Jan during a search pause or active travel")
    parser.add_argument("--waypoint-order", choices=("search", "wander"), help="follow retail waypoint links and guard pauses")
    parser.add_argument("--jump-order", nargs="?", const="level", choices=("level", "raised"),
                        help="check scripted jumps on level ground or over a raised platform with midair reload")
    parser.add_argument("--forced-march", action="store_true", help="hold and release a trooper's navigation order with Kyle's aim")
    parser.add_argument("--follow-target", action="store_true", help="test Jan releasing a living opponent marked notarget")
    parser.add_argument("--escort-alert", action="store_true", help="compare default and follower memory of friendly blaster alerts")
    parser.add_argument("--escort", action="store_true", help="test Jan following a distant leader and holding below a nearby elevated leader")
    parser.add_argument("--escort-attack", action="store_true", help="compare follower movement during torso and leg attack clips")
    parser.add_argument("--academy-escort", action="store_true", help="check the Academy healing follower fire gate")
    parser.add_argument("--escort-protection", action="store_true", help="check a follower respecting surrender and forced march")
    parser.add_argument("--academy-orders", action="store_true", help="exercise Academy search, wander and flight on native AAS")
    parser.add_argument("--mixed-escort", action="store_true", help="compare Outcast and Academy spacing in one scene")
    parser.add_argument("--escort-backup", action="store_true", help="check Jan backing away from a stationary nearby leader")
    parser.add_argument("--escort-sight", action="store_true", help="check follow spacing when a friendly blocks the muzzle lane")
    parser.add_argument("--escort-shot", action="store_true", help="check an armed follower's fire with the target's head covered")
    parser.add_argument("--escort-moving-shot", action="store_true", help="measure the rifle direction while Jan follows Kyle and fires")
    parser.add_argument("--escort-contact", action="store_true", help="trace Jan acquiring a freely moving opponent during escort")
    parser.add_argument("--escort-fov", action="store_true", help="check follower visibility when the opponent changes elevation")
    parser.add_argument("--hearing", action="store_true", help="compare a guard's response to walking and running on dry ground")
    parser.add_argument("--lift", action="store_true", help="check Jan reaches the static landing before the lift returns")
    parser.add_argument("--shuttle-escort", action="store_true", help="follow Kyle around the crates to the grey officer")
    parser.add_argument("--shuttle", action="store_true", help="check the guard spots and fires at a visible player")
    parser.add_argument("--cover-fire", action="store_true", help="break sight after the shuttle guard has a firing solution")
    parser.add_argument("--officer", action="store_true", help="trace the first grey officer during the shuttle encounter")
    parser.add_argument("--squad-save", action="store_true", help="reload a shuttle guard's active cover order")
    parser.add_argument("--reservation", nargs="?", const="imperial", choices=("imperial", "allied"),
                        help="test combat-point handoff after a squad member dies")
    parser.add_argument("--no-groups", action="store_true", help="disable and restore a shuttle guard's squad eligibility")
    parser.add_argument("--lost-enemy", nargs="?", const="own", choices=("own", "target"), help="observe a shuttle squad after three minutes without sight")
    parser.add_argument("--pain", action="store_true", help="hit a shuttle guard with the player's Bryar and inspect its posture timers")
    parser.add_argument("--generator", action="store_true", help="walk through the generator squad's trigger")
    parser.add_argument("--alarm-generator", action="store_true", help="ride the lift, use the alarm console, then fight the generator squad")
    parser.add_argument("--disarm", action="store_true", help="disarm the generator officer after he engages")
    parser.add_argument("--recover-weapon", nargs="?", const="e11", choices=("e11", "repeater", "bowcaster", "demp2", "disruptor", "flechette", "rocket", "baton"),
                        help="check a disarmed guard equipping and firing a dropped weapon")
    parser.add_argument("--scout-stop", action="store_true", help="reacquire a rifle target after an obscured approach")
    parser.add_argument("--doorframe", action="store_true", help="walk stormtroopers past both sides of the Kejim Post jamb")
    parser.add_argument("--tower-search", action="store_true", help="isolate waypoint travel through the open tower door")
    parser.add_argument("--turret-target", action="store_true", help="exercise Jan's acquisition of hostile turret bodies")
    parser.add_argument("--ceiling-turret", action="store_true", help="exercise Kejim's authored ceiling guns")
    parser.add_argument("--academy-weapon-reload", action="store_true", help="restore an Academy receiver in transit")
    parser.add_argument("--weapon-reload", action="store_true", help="save and restore an NPC while approaching a dropped rifle")
    parser.add_argument("--seek-weapon", nargs="?", const="nearest", choices=("nearest", "taken", "direct", "jan", "academy", "academy-flee"),
                        help="release an unarmed guard to seek a rifle, optionally letting a squadmate take it first")
    parser.add_argument("--default-fire-lane", nargs="?", const="jan", choices=("jan", "stormtrooper"),
                        help="check friendly obstruction, breakable cover and fire into saber duels")
    parser.add_argument("--advance-fight", action="store_true", help="check stationary capture fire with a friendly in the lane")
    parser.add_argument("--advance-hold-fire", action="store_true", help="check default NPC acquisition while ordered to withhold fire")
    parser.add_argument("--capture-goal", action="store_true", help="set a retail capture target and reload the actor")
    parser.add_argument("--flee-order", action="store_true", help="exercise armed waypoint escape and reverse-course movement")
    parser.add_argument("--flee-waypoints", action="store_true", help="disarm a guard with clear waypoint exits and no combat points")
    parser.add_argument("--trapped", action="store_true", help="observe an unarmed officer when neither escape query has a route")
    parser.add_argument("--academy-surrender", action="store_true", help="check the Academy boss veto before surrender")
    parser.add_argument("--surrender", action="store_true", help="compare an isolated wounded rifleman's response with optional surrender off and on")
    parser.add_argument("--patrol-idle", action="store_true", help="sample calm stationary trooper and officer patrols")
    parser.add_argument("--exterior-alarm-generator", action="store_true", help="start with the shuttle guards and escort Jan through the generator encounter")
    parser.add_argument("--gonk", action="store_true", help="follow the authored Gonk patrol across a reload")
    parser.add_argument("--gonk-death", action="store_true", help="capture the retail medium explosion at the Gonk spawn")
    parser.add_argument("--gonk-callbacks", action="store_true", help="exercise Gonk use and pain script dispatch")
    parser.add_argument("--probe", action="store_true", help="qualify the Kejim Post Imperial probes")
    parser.add_argument("--mouse-base", action="store_true", help="drive and replace the mission mouse using the Base terminal")
    parser.add_argument("--mouse", action="store_true", help="qualify the Kejim Post mouse droid")
    parser.add_argument("--gonk-control", action="store_true", help="drive a Gonk through the retail view-entity script event")
    parser.add_argument("--gonk-contact", action="store_true", help="check skill reserves, dropped weapons and saber contact on Gonk")
    args = parser.parse_args()
    if args.exterior_alarm_generator:
        args.alarm_generator = True
    runtime = ROOT / ".install"
    profile = ROOT / ".tmp/jkx/test-profiles/charge-light"
    label = "kejim-npc-weapons" if args.weapons else "kejim-npc-script"
    config = profile / "jkx/configs" / (label + ".cfg")
    commands = weapon_commands() if args.weapons else actor_commands()
    if args.weapons:
        index = commands.index("testWeaponScope weapon_repeater")
        hits = ["""script '$q3_jan_347.jkxSetActor("SET_INVINCIBLE", 1)'""", "g_debugDamageDetails 1", "setviewpos 335 -1796 8 0", "waitMsec 500"]
        for actor, joint in (("head_target", "cranium"), ("body_target", "thoracic")):
            hits += [f'spawn stormtrooper name {actor} origin "444 -1796 -62" angle 0 behavior bs_wait ignoreEnemies 1',
                     "waitMsec 700", f"testMission {actor}", f"openq4_testInput 300 aimShot {actor} joint {joint}",
                     "waitMsec 350", f"openq4_testInput 65 aimShot {actor} joint {joint} attack",
                     "waitMsec 600", f"testMission {actor}", f'screenshot "screenshots/e11-{actor}.tga"', f"remove {actor}", "waitMsec 200"]
        # Consume the odd reserve with alternate fire. PM_Weapon must leave the
        # last cell intact and choose the highest owned, loaded Outcast rifle.
        hits += ["echo E11_DRAIN", "openq4_testInput 21300 zoom", "waitMsec 22300",
                 "openq4_testInput 0", "testMission player1", "echo E11_DRAIN_END"]
        hits += ["testWeaponScope weapon_bryar", "waitMsec 900", "echo BRYAR_LAST_CELL",
                 "openq4_testInput 1200 zoom", "waitMsec 1800", "testMission player1",
                 "openq4_testInput 120 attack", "waitMsec 950", "testMission player1", "echo BRYAR_LAST_DONE", "give ammo"]
        hits += ["testWeaponScope weapon_bryar", "waitMsec 1000", "echo BRYAR_BEGIN", "testMission player1"]
        for level, held in enumerate((90, 460, 660, 860, 1200), 1):
            hits += [f"echo BRYAR_LEVEL_{level}", f"openq4_testInput {held} zoom", f"waitMsec {held + 650}",
                     "testMission player1"]
        hits += ["echo BRYAR_PRIMARY", "openq4_testInput 900 attack", "waitMsec 1400", "testMission player1",
                 "echo BRYAR_END"]
        for name, joint in (("pistol_head", "cranium"), ("pistol_body", "thoracic")):
            hits += [f'spawn stormtrooper name {name} origin "444 -1796 -62" angle 0 behavior bs_wait ignoreEnemies 1',
                     "waitMsec 700", f"openq4_testInput 300 aimShot {name} joint {joint}", "waitMsec 350",
                     f"openq4_testInput 65 aimShot {name} joint {joint} attack", "waitMsec 600",
                     f"testMission {name}", f"remove {name}", "waitMsec 200"]
        for view in (0, 1):
            hits += [f"pm_thirdPerson {view}", "pm_thirdPersonAngle 95", "ui_showGun 1", "setviewpos 335 -1796 8 0", "waitMsec 400",
                     "openq4_testInput 1500 zoom yaw 45", "waitMsec 800",
                     f'screenshot "screenshots/bryar-charge-turn-{view}.tga"', "waitMsec 1300"]
        hits += ["pm_thirdPerson 0", "pm_thirdPersonAngle 0", "give ammo"]
        commands[index:index] = hits
        for skill in range(3):
            commands += [f"g_skill {skill}", "g_debugWeapon 1", "waitMsec 700",
                         """script '$q3_stormtrooper_349.attack("e11", "rhand")'""", "waitMsec 500"]
        commands.append("g_skill 1")
    if args.shuttle_escort:
        label = "kejim-shuttle-escort"
        config = profile / "jkx/configs" / (label + ".cfg")
        commands = ["devmap jk2/kejim_post", "waitMsec 5500", "god",
                    "damage q3_stormtrooper_349 1000", "damage q3_stormtrooper_1476 1000",
                    "setviewpos 335 -1796 8 0", "waitMsec 600", "openq4_testInput 900 forward 127",
                    "waitMsec 1300", "openq4_testInput 0", "testMission q3_jan_347",
                    "setviewpos 48 -1728 16 90", "openq4_testInput 1500 aimEye q3_combat_actor_spawner_350_actor attack",
                    "waitMsec 16000", "testMission player1", "testMission q3_jan_347"]
    if args.cover_fire:
        label = "kejim-cover-fire"
        config = profile / "jkx/configs" / (label + ".cfg")
        actor = "q3_stormtrooper_349"
        commands = ["developer 1", "devmap jk2/kejim_post", "god", "waitMsec 2000",
                    """script '$q3_jan_347.remove()'""", f"ai_debugActions {actor}",
                    f"""script '${actor}.setNeverDormant(1)'""",
                    """script '$q3_stormtrooper_1476.jkxSetActor("SET_CHASE_ENEMIES", 0)'""",
                    """script '$q3_stormtrooper_1476.jkxSetActor("SET_INVINCIBLE", 1)'""",
                    """script '$q3_stormtrooper_1476.setNeverDormant(1)'""",
                    "setviewpos 335 -1796 8 0", "waitMsec 800",
                    "openq4_testInput 900 forward 127", "waitMsec 1300", "openq4_testInput 0",
                    "waitMsec 1800",
                    f"""script '${actor}.jkxSetActor("SET_CHASE_ENEMIES", 0)'"""]
        for trial in range(3):
            commands.extend(["setviewpos 220 -1796 8 0", "waitMsec 4300",
                             f"""script 'sys.println("LAST_CLEAR " + ${actor}.getKey("clearShotPosition"))'""",
                             f"echo HIDDEN_{trial}", "setviewpos 1170 -335 -565 90"])
            # Supply stationary shooter and maneuvering squadmate roles. Keep the
            # retail chance draw, sight ages, traces, and weapon event live.
            for _ in range(16):
                commands.extend([f"""script '${actor}.setKey("squadState", "1")'""",
                                 """script '$q3_stormtrooper_1476.setKey("squadState", "4")'""", "waitMsec 480"])
            commands.append("echo END_HIDDEN")
    if args.shuttle or args.officer or args.squad_save or args.reservation or args.no_groups or args.lost_enemy or args.pain:
        label = "kejim-shuttle-spotting"
        config = profile / "jkx/configs" / (label + ".cfg")
        commands = [
            "developer 1", "ai_debugActions q3_stormtrooper_349", "devmap jk2/kejim_post",
            "god", "waitMsec 1500", "testMission q3_stormtrooper_349",
            "setviewpos 335 -1796 8 0", "waitMsec 800", "openq4_testInput 900 forward 127",
            "waitMsec 1300", "openq4_testInput 0", "waitMsec 8000", "getviewpos", "testMission q3_stormtrooper_349",
        ]
        if args.shuttle:
            # Exercise the target's usercmd, including a held view after the turn.
            for label_suffix, motion in (("RIGHT", "yaw 180"), ("DOWN", "pitch -90")):
                commands.extend([f"openq4_testInput 500 {motion}", "waitMsec 250",
                                 f"""script 'sys.println("TURN_{label_suffix} " + $player1.getFloatKey("sightTurnRatio"))'""",
                                 "waitMsec 500"])
            commands.append("""script 'sys.println("TURN_STILL " + $player1.getFloatKey("sightTurnRatio"))'""")
        if args.pain:
            label = "kejim-shuttle-pain"
            config = profile / "jkx/configs" / (label + ".cfg")
            actor = "q3_stormtrooper_349"
            commands = commands[:commands.index("setviewpos 335 -1796 8 0")] + [
                """script '$q3_jan_347.remove()'""",
                f"""script '${actor}.jkxSetActor("SET_HEALTH", 300)'""",
                "setviewpos 335 -1796 8 0", "waitMsec 1200", "echo PLAYER_FIRE",
                f"openq4_testInput 1200 aimEye {actor} attack", "waitMsec 1350", f"testMission {actor}",
            ]
        if args.lost_enemy:
            label = "kejim-squad-loss" if args.lost_enemy == "own" else "kejim-squad-loss-target"
            config = profile / "jkx/configs" / (label + ".cfg")
            start = commands.index("setviewpos 335 -1796 8 0")
            # Keep the two witnesses awake outside Kyle's PVS and isolate the
            # timeout from Jan intervening or a guard dying during the wait.
            commands[start:start] = [
                """script '$q3_jan_347.remove()'""",
            ]
            guards = ("q3_stormtrooper_349", "q3_stormtrooper_1476")
            for guard in guards:
                commands[start:start] = [f"""script '${guard}.setNeverDormant(1)'""",
                                         f"""script '${guard}.jkxSetActor("SET_INVINCIBLE", 1)'"""]
            destination = "224 120 68" if args.lost_enemy == "target" else "1255 -229 -561"
            commands = commands[:commands.index("waitMsec 8000")] + [
                "waitMsec 1100", "echo LOSS_START", f"setviewpos {destination} 270",
                "timescale 4", "waitMsec 30000", "ai_debugActions *", "waitMsec 45000",
                *(f"testMission {guard}" for guard in guards),
                *(f"testMission path {guard} player1" for guard in guards),
                *(f"""script 'sys.println("SEARCH_GOAL {guard} " + ${guard}.getKey("searchGoal"))'""" for guard in guards),
                "testMission trace q3_stormtrooper_349",
            ]
            if args.lost_enemy == "target":
                crowd = [f"q3_combat_actor_spawner_{i}_actor" for i in (857, 783, 350, 790)]
                commands += [
                    "echo TOWER_CLOSED", "testMission enemies", "testMission q3_door_549",
                    *(f"""script '${guard}.setNeverDormant(0)'""" for guard in guards),
                    "notarget", "setviewpos 1255 -229 -561 270",
                    "waitMsec 4000", "echo TOWER_OPEN", "trigger q3_door_549", "waitMsec 600",
                    "testMission q3_door_549", "waitMsec 16000", *(f"testMission {actor}" for actor in [*crowd, *guards]),
                ]
            commands += [
                "echo LOSS_END", "timescale 1",
            ]
        if args.no_groups:
            label = "kejim-shuttle-no-groups"
            config = profile / "jkx/configs" / (label + ".cfg")
            actor = "q3_stormtrooper_349"
            start = commands.index("setviewpos 335 -1796 8 0")
            commands.insert(start, f"""script 'sys.println("SOLO_RESULT " + ${actor}.jkxSetActor("SET_NO_GROUPS", 1))'""")
            commands.extend([f"""script 'sys.println("JOIN_RESULT " + ${actor}.jkxSetActor("SET_NO_GROUPS", 0))'""",
                             "waitMsec 5000"])
        if args.officer:
            label = "kejim-shuttle-officer"
            config = profile / "jkx/configs" / (label + ".cfg")
            actor = "q3_combat_actor_spawner_350_actor"
            commands[1] = f"ai_debugActions {actor}"
            commands = commands[:commands.index("waitMsec 8000")]
            for _ in range(10):
                commands.extend(["waitMsec 800", f"testMission {actor}"])
        if args.squad_save:
            label = "kejim-squad-save"
            config = profile / "jkx/configs" / (label + ".cfg")
            commands = commands[:commands.index("waitMsec 8000")] + [
                "waitMsec 1200", "echo SQUAD_SAVE", "testMission q3_stormtrooper_349",
                "saveGame SquadManeuver", "waitMsec 350", "echo SQUAD_LOAD", "loadGame SquadManeuver",
                "testMission q3_stormtrooper_349", "waitMsec 8000", "echo SQUAD_RESUMED",
            ]
        if args.reservation:
            label = "kejim-shuttle-reservation"
            config = profile / "jkx/configs" / (label + ".cfg")
            scene = (runtime / "jkx/maps/jk2/kejim_post.map").read_text(encoding="utf-8")
            markers = re.findall(r'^"name" "(q3_combat_point_\d+)"', scene, re.M)
            point = "q3_combat_point_1481"
            if point not in markers:
                raise RuntimeError("Shuttle combat point missing from staged scene")
            setup = [f"""script '${m}.setKey("combat_point", "0")'""" for m in markers if m != point]
            if args.reservation == "allied":
                label = "kejim-allied-reservation"
                config = profile / "jkx/configs" / (label + ".cfg")
                guards = ("escort1", "escort2")
                commands = ["developer 1", "devmap jk2/kejim_post", "waitMsec 1800", "god", "notarget",
                            "killMonsters", "setviewpos 335 -1990 8 0", "ai_debugActions *", *setup,
                            'spawn stormtrooper name opponent source_targetname opponent origin "476 -2170 -56" behavior bs_wait health 5000']
                for guard, y in zip(guards, (-1796, -1870)):
                    commands.append(f'spawn jan name {guard} origin "476 {y} -56" cinematic 1 passive 1 ignoreEnemies 0 onlyTarget opponent '
                                    'cover_nearest 1 model jan_armed_model def_attach_e11 jan_e11_held '
                                    'action_rangedAttack 1 action_rangedAttack_anim ranged_attack def_attack_e11 projectile_e11_guard')
                for guard in guards:
                    commands.extend([f"""script '${guard}.jkxSetActor("SET_BEHAVIOR_STATE", 1)'""",
                                     f"""script '${guard}.jkxSetActor("SET_LOOK_FOR_ENEMIES", 1)'""",
                                     f"""script '${guard}.jkxSetActor("SET_IGNOREENEMIES", 0)'""",
                                     f"""script '${guard}.setNamedLeader("kyle")'""",
                                     f"""script '${guard}.jkxSetActor("SET_BEHAVIOR_STATE", 9)'""",
                                     f"""script '${guard}.setNamedEnemy("opponent")'"""])
                commands.append("waitMsec 2000")
                for guard in guards:
                    commands.append(f"""script 'sys.println("SEARCH_CONTACT {guard} " + ${guard}.getKey("behavior"))'""")
                commands.append(f"testMission {point}")
            else:
                guards = ("q3_stormtrooper_349", "q3_stormtrooper_1476")
                commands[1] = "ai_debugActions *"
                start = commands.index("setviewpos 335 -1796 8 0")
                commands[start:start] = setup
                commands = commands[:commands.index("waitMsec 8000")] + ["waitMsec 1800"]
            for actor in guards:
                commands.append(f"testMission {actor}")
            commands.append("echo COVER_OWNER_DIES")
            # The ordinary squad scheduler decides which of the two wins the reservation.
            for actor in guards:
                commands.append(f"""script 'if (${actor}.getFloatKey("cp_point") > 0) ${actor}.kill()'""")
            commands.extend(["waitMsec 3200", *(f"testMission {actor}" for actor in guards), "echo COVER_END"])
            if args.reservation == "allied":
                for guard in guards:
                    commands.append(f"""script 'if (${guard}.getFloatKey("cp_point") > 0) ${guard}.jkxSetActor("SET_BEHAVIOR_STATE", 2)'""")
                commands.append("waitMsec 800")
                for guard in guards:
                    commands.append(f"""script 'sys.println("FOLLOW_POINT {guard} " + ${guard}.getFloatKey("cp_point") + " " + (${guard}.getLeader() == $player1))'""")
    if args.generator or args.alarm_generator or args.disarm:
        label = "kejim-generator-disarm" if args.disarm else "kejim-generator-squad"
        config = profile / "jkx/configs" / (label + ".cfg")
        commands = [
            "developer 1", "g_skill 1", "devmap jk2/kejim_post", "god", "waitMsec 8000",
            # setviewpos offsets the eye. Start above the floor slab at z=-832.
            "setviewpos 2710 -836 -760 90", "waitMsec 300", "getviewpos",
            "echo BEFORE_GENERATOR_TRIGGER", "listEntities *spawner*actor", "listEntities *mouse*", "echo WALK_TO_GENERATOR",
            "openq4_testInput 1500 forward 127 run", "waitMsec 1700", "openq4_testInput 0", "getviewpos",
            "waitMsec 600", "listEntities *spawner*actor", "listEntities *mouse*",
            "testMission q3_combat_actor_spawner_193_actor", "ai_debugActions *",
            # Cross the 64-unit dogleg near x=2848, then y=-416. Duck under door 362.
            "openq4_testInput 140 back 127 run", "waitMsec 350", "getviewpos",
            "openq4_testInput 490 right 127 run", "waitMsec 1050", "getviewpos",
            "openq4_testInput 800 forward 127 run", "waitMsec 1450", "getviewpos",
            "openq4_testInput 1010 right 127 run", "waitMsec 1750", "getviewpos",
            "openq4_testInput 1920 crouch right 127", "waitMsec 3250", "getviewpos",
            "openq4_testInput 1500 aimEye q3_combat_actor_spawner_827_actor attack",
            "waitMsec 1600", "openq4_testInput 0", "waitMsec 15000", "getviewpos",
        ]
        if args.disarm:
            actor = "q3_combat_actor_spawner_193_actor"
            commands.extend([
                # Isolate weapon loss from the separately qualified alarm and sight decisions.
                f"""script 'sys.println("DISARM_ENEMY " + ${actor}.setNamedEnemy("kyle"))'""",
                "waitMsec 500",
                "echo DISARM_BEGIN", f"testMission {actor}",
                f"""script 'sys.println("DISARM_RESULT " + ${actor}.jkxSetActor("SET_WEAPON", 0))'""",
                "waitMsec 1200", f"testMission {actor}", "waitMsec 1800", f"testMission {actor}",
                f"""script 'sys.println("FLEE_DEADLINE " + ${actor}.getFloatKey("flee"))'""",
                f"""script 'sys.println("FLEE_STATE " + ${actor}.getFloatKey("squadState"))'""",
                "echo DISARM_END",
            ])
    if args.seek_weapon:
        mesh = "use_aas unavailable_test_mesh" if args.seek_weapon == "direct" else ""
        actor = "stormtrooper"
        opponent = "kyle"
        if args.seek_weapon == "jan":
            actor = ("jan model jan_armed_model def_attach_e11 jan_e11_held action_rangedAttack 1 "
                     "action_rangedAttack_anim ranged_attack action_rangedAttack_rate 0.8 "
                     "def_attack_e11 projectile_e11_guard onlyTarget subject ignoreEnemies 0")
            opponent = "subject"
        if args.seek_weapon.startswith("academy"):
            mesh = "title jk3 rank 2"
        label = "kejim-seek-weapon-" + args.seek_weapon if args.seek_weapon.startswith("academy") else "kejim-seek-weapon"
        config = profile / "jkx/configs" / (label + ".cfg")
        commands = [
            "devmap jk2/kejim_post", "waitMsec 1800", "god", "notarget", "killMonsters",
            "setviewpos 150 -1796 8 0", 'spawn stormtrooper name distant origin "686 -1796 -62" behavior bs_wait',
            "waitMsec 300", """script '$distant.kill()'""", "waitMsec 250",
            "echo DISTANT_DROP", "listEntities *item_e11*", "echo NEAR_DROP",
            'spawn stormtrooper name nearby origin "476 -1796 -62" behavior bs_wait',
            "waitMsec 300", """script '$nearby.kill()'""", "waitMsec 250", "listEntities *item_e11*",
        ]
        if args.seek_weapon == "jan":
            commands.append('spawn stormtrooper name subject source_targetname subject origin "200 -1796 -62" behavior bs_wait health 5000')
        commands.extend([
            f'spawn {actor} name receiver origin "335 -1796 -62" behavior bs_wait {mesh}',
            "waitMsec 300", "ai_debugActions receiver", "notarget", """script '$receiver.jkxSetActor("SET_WEAPON", 0)'""",
            f"""script '$receiver.setNamedEnemy("{opponent}")'""", "waitMsec 4000", "testMission receiver",
            "echo RELEASE_GUARD", """script '$receiver.jkxSetActor("SET_BEHAVIOR_STATE", 1)'""",
        ])
        if args.seek_weapon == "academy-flee":
            commands[-1] = """script '$receiver.jkxSetActor("SET_BEHAVIOR_STATE", 11)'"""
            commands.extend(["waitMsec 3200", "testMission receiver", "echo END_FLIGHT",
                             """script '$receiver.jkxSetActor("SET_BEHAVIOR_STATE", 1)'"""])
        if args.seek_weapon == "taken":
            commands.extend([
                "waitMsec 350", 'spawn stormtrooper name rival origin "480 -1796 -62" behavior bs_wait',
                "waitMsec 100", "ai_debugActions *", """script '$rival.jkxSetActor("SET_WEAPON", 0)'""",
                """script '$rival.setNamedEnemy("kyle")'""",
                "waitMsec 500", "remove rival",
            ])
        commands.extend(["waitMsec 1000; testMission receiver" for _ in range(12)])
    if args.tower_search:
        label = "kejim-tower-search"
        config = profile / "jkx/configs" / (label + ".cfg")
        commands = [
            "devmap jk2/kejim_post", "waitMsec 1600", "notarget", "killMonsters",
            "setviewpos 1255 -229 -561 270", "trigger q3_door_549", "waitMsec 800",
            'spawn stormtrooper name scout origin "184.41 396.17 0.25" angle 0 ignoreEnemies 1',
            """script '$scout.setNeverDormant(1)'""", """script '$scout.jkxSetActor("SET_BEHAVIOR_STATE", 9)'""",
            """script '$scout.setKey("searchHome", "187")'""", """script '$scout.setKey("searchGoal", "187")'""",
            "ai_debugActions scout", "testMission q3_door_549",
        ]
        for _ in range(8):
            commands += ["waitMsec 1200", "testMission scout"]
    if args.escort_alert:
        label = "kejim-escort-alert"
        config = profile / "jkx/configs" / (label + ".cfg")
        commands = ["devmap jk2/kejim_post", "waitMsec 1800", "god", "notarget", "killMonsters",
                    "setviewpos 335 -1796 8 0", "give all", "testWeaponScope weapon_e11", "ai_debugActions *"]
        for name, x, state in (("guard", 160, 1), ("escort", 250, 2)):
            commands += [f'spawn jan name {name} origin "{x} -1796 -62" angle 0 health 5000 ignoreEnemies 0 lastAlertID -99',
                         f"""script '${name}.setNeverDormant(1)'""",
                         f"""script '${name}.jkxSetActor("SET_BEHAVIOR_STATE", {state})'"""]
        commands += ["waitMsec 600", """script '$guard.jkxSetActor("SET_LEADER", 0)'""", """script '$escort.setNamedLeader("kyle")'""",
                     "waitMsec 1200", "openq4_testInput 1600 attack", "waitMsec 1900"]
        for name in ("guard", "escort"):
            commands.append(f"""script 'sys.println("ALERT_MEMORY_{name} " + ${name}.getKey("lastAlertID"))'""")
            commands.append(f"testMission {name}")
    if args.turret_target:
        label = "kejim-turret-target"
        config = profile / "jkx/configs" / (label + ".cfg")
        commands = [
            "devmap jk2/kejim_post", "waitMsec 1800", "god", "notarget", "killMonsters",
            "setviewpos 315 -1760 8 0", "ai_debugActions escort",
            'spawn jan name escort origin "230 -1796 -62" angle 0 ignoreEnemies 0 onlyTarget friendly onlyTarget2 neutral onlyTarget3 hostile onlyTarget4 inherited '
            'notarget 1 model jan_armed_model def_attach_e11 jan_e11_held action_rangedAttack 1 '
            'action_rangedAttack_anim ranged_attack action_rangedAttack_rate 0.8 def_attack_e11 projectile_e11_guard',
            """script '$escort.setNamedLeader("kyle")'""", """script '$escort.jkxSetActor("SET_BEHAVIOR_STATE", 2)'""",
        ]
        # In BS_FOLLOW_LEADER confusion controls the direct scan. The script flag gates alerts.
        commands.append("""script '$escort.jkxSetActor("SET_LOOK_FOR_ENEMIES", 0)'""")
        for name, team in (("friendly", 0), ("neutral", -1), ("hostile", 1)):
            if name == "hostile":
                commands += ["""script '$escort.setLeader($null_entity)'""", """script '$escort.jkxSetActor("SET_BEHAVIOR_STATE", 1)'"""]
            commands += [f'spawn ceiling_turret name {name} origin "475 -1796 10" turret_protected_team {team} health 5000 turret_radius 1']
            if name == "hostile":
                commands += ["waitMsec 1800", """script 'sys.println("DEFAULT_TARGET " + ($escort.getEnemy() == $hostile))'""",
                             """script '$escort.setNamedLeader("kyle")'""", "waitMsec 1800",
                             """script 'sys.println("DEFAULT_LEADER_TARGET " + ($escort.getEnemy() == $hostile))'""",
                             """script '$escort.jkxSetActor("SET_BEHAVIOR_STATE", 2)'"""]
            commands += [
                "waitMsec 2200", f"""script 'sys.println("TARGET_{name} " + ($escort.getEnemy() == ${name}))'""",
                f"testMission {name}",
            ]
            if name != "hostile":
                commands += [f"remove {name}", "waitMsec 100"]
        commands += [
            "waitMsec 3500", "testMission hostile", "remove hostile", "waitMsec 300",
            """script '$escort.setKey("mind_trick_until", "60000")'""",
            'spawn ceiling_turret name inherited origin "475 -1796 10" turret_protected_team 1 health 5000 turret_radius 1',
            "give all", "testWeaponScope weapon_e11", "waitMsec 1500",
            """script 'sys.println("BEFORE_PLAYER_HIT " + ($escort.getEnemy() == $inherited))'""",
            "openq4_testInput 1000 aim inherited attack", "waitMsec 3500", "testMission inherited",
            """script 'sys.println("AFTER_PLAYER_HIT " + ($escort.getEnemy() == $inherited))'""",
        ]
    if args.academy_weapon_reload:
        args.weapon_reload = True
    if args.weapon_reload:
        label = "kejim-academy-weapon-reload" if args.academy_weapon_reload else "kejim-weapon-reload"
        config = profile / "jkx/configs" / (label + ".cfg")
        commands = [
            "devmap jk2/kejim_post", "waitMsec 1800", "god", "notarget", "killMonsters",
            "setviewpos 150 -1796 8 0", "g_AIsurrender 0",
            'spawn item_e11 name dropped_rifle origin "686 -1796 -57" npcDropTime 0',
            "waitMsec 3500", "ai_debugActions receiver", "notarget",
            'spawn stormtrooper name receiver origin "335 -1796 -62" angle 180 weapon_none 1',
            "waitMsec 6450", "echo WEAPON_SAVE", "listSpawnArgs receiver", "testMission receiver",
            "saveGame WeaponPursuitFixture", "waitMsec 500", "loadGame WeaponPursuitFixture", "waitMsec 100",
            "echo WEAPON_LOAD", "listSpawnArgs receiver", "testMission receiver", "ai_debugActions receiver",
            "echo WEAPON_CONTINUE", *["waitMsec 700; testMission receiver" for _ in range(16)],
        ]
        if args.academy_weapon_reload:
            commands = [cmd.replace("name receiver origin", "name receiver title jk3 rank 2 origin") for cmd in commands]
    if args.recover_weapon:
        pickup = (f"item_{args.recover_weapon}" if args.recover_weapon in ("e11", "demp2", "baton")
                  else f"weapon_{args.recover_weapon}_pickup")
        label = "kejim-recover-weapon"
        config = profile / "jkx/configs" / (label + ".cfg")
        commands = [
            "devmap jk2/kejim_post", "waitMsec 1800", "god", "notarget", "killMonsters",
            "setviewpos 150 -1796 8 0", f'spawn stormtrooper name donor origin "476 -1796 -62" behavior bs_wait e11_drop 0 def_dropsWeapon {pickup}',
            "waitMsec 300", """script '$donor.kill()'""", "waitMsec 250", f"listEntities *{pickup}*",
            'spawn stormtrooper name receiver origin "480 -1796 -62" behavior bs_wait',
            "waitMsec 250", "ai_debugActions receiver", "notarget", """script '$receiver.jkxSetActor("SET_WEAPON", 0)'""",
            """script '$receiver.setNamedEnemy("kyle")'""", "waitMsec 500",
            """script 'sys.println("FRESH_DROP " + $receiver.getFloatKey("weapon_none"))'""",
            "waitMsec 4200", "testMission receiver", f"listEntities *{pickup}*",
            """script 'sys.println("AGED_DROP " + $receiver.getFloatKey("weapon_none"))'""",
            """script '$receiver.jkxSetActor("SET_BEHAVIOR_STATE", 1)'""", "waitMsec 5500",
        ]
        if args.recover_weapon == "baton":
            release = commands.index("""script '$receiver.jkxSetActor("SET_BEHAVIOR_STATE", 1)'""")
            commands[release:release] = ["setviewpos 425 -1796 8 0", "god", "testMission player1"]
            commands.append("testMission player1")
        if args.recover_weapon == "repeater":
            before_pickup = commands.index("""script '$receiver.setNamedEnemy("kyle")'""")
            commands.insert(before_pickup, """script 'sys.println("SET_ALT " + $receiver.jkxSetActor("SET_ALT_FIRE", 1))'""")
            commands.extend([
                """script 'sys.println("CLEAR_ALT " + $receiver.jkxSetActor("SET_ALT_FIRE", 0))'""",
                "waitMsec 5500",
            ])
        commands.extend([
            """script '$receiver.kill()'""", "waitMsec 300", "echo SECOND_DROP", f"listEntities *{pickup}*", "echo DROP_DONE",
        ])
    if args.patrol_idle:
        label = "kejim-idle-patrol"
        config = profile / "jkx/configs" / (label + ".cfg")
        commands = [
            "developer 1", "devmap jk2/kejim_post", "god", "notarget", "waitMsec 2000", "killMonsters",
            "setviewpos 150 -1796 8 0", "waitMsec 500", "ai_debugActions *",
            'spawn stormtrooper name patrol_guard origin "476 -1796 -62" angle 180',
            'spawn default_imperial name patrol_officer origin "476 -1880 -62" angle 180',
            "timescale 3", "waitMsec 1500", "echo PATROL_BEGIN",
        ]
        for _ in range(24):
            commands.extend(["waitMsec 950", "testMission patrol_guard", "testMission patrol_officer"])
        commands.extend(["echo PATROL_END", "timescale 1"])
    if args.academy_surrender:
        args.surrender = True
    if args.surrender:
        label = "kejim-academy-surrender" if args.academy_surrender else "kejim-armed-surrender"
        config = profile / "jkx/configs" / (label + ".cfg")
        commands = [
            "developer 1", "devmap jk2/kejim_post", "god", "waitMsec 2000", "killMonsters",
            "setviewpos 150 -1796 8 0", "waitMsec 500", "g_AIsurrender 0",
            'spawn stormtrooper name surrender_guard health 200 origin "476 -1796 -62" angle 180',
            "waitMsec 300", "ai_debugActions surrender_guard",
            """script '$surrender_guard.jkxSetActor("SET_CHASE_ENEMIES", 0)'""",
            """script '$surrender_guard.setNamedEnemy("kyle")'""",
            "openq4_testInput 700 aim surrender_guard attack", "waitMsec 950",
            """script '$surrender_guard.setHealth(20)'""",
            "openq4_testInput 9000 aim surrender_guard", "waitMsec 4000",
            """script 'sys.println("OFF_WEAPON " + $surrender_guard.getFloatKey("weapon_none"))'""",
            "g_AIsurrender 1", "waitMsec 2200", "testMission surrender_guard",
            """script 'sys.println("ON_WEAPON " + $surrender_guard.getFloatKey("weapon_none"))'""",
            "echo YIELD_DROP", "listEntities *item_e11*", """script '$surrender_guard.kill()'""",
            "waitMsec 450", "echo AFTER_DEATH", "listEntities *item_e11*", "echo DROP_END",
            "openq4_testInput 0", "g_AIsurrender 0",
        ]
    if args.academy_surrender:
        commands = [cmd.replace("name surrender_guard health", "name surrender_guard title jk3 boss_character 1 health")
                    for cmd in commands]
        index = commands.index("g_AIsurrender 1") + 1
        commands[index:index] = ["waitMsec 1200",
                                 """script 'sys.println("BOSS_WEAPON " + $surrender_guard.getFloatKey("weapon_none"))'""",
                                 """script '$surrender_guard.setKey("boss_character", "0")'"""]
    if args.default_fire_lane:
        label = "kejim-trooper-fire-lane" if args.default_fire_lane == "stormtrooper" else "kejim-default-fire-lane"
        shooter, defender = ("stormtrooper", "jan") if args.default_fire_lane == "stormtrooper" else ("jan", "stormtrooper")
        gun = "" if args.default_fire_lane == "stormtrooper" else ("model jan_armed_model def_attach_e11 jan_e11_held action_rangedAttack 1 "
                                                 "action_rangedAttack_anim ranged_attack action_rangedAttack_rate 0.8 "
                                                 "def_attack_e11 projectile_e11_guard")
        config = profile / "jkx/configs" / (label + ".cfg")
        commands = [
            "devmap jk2/kejim_post", "waitMsec 1800", "god", "notarget", "killMonsters",
            "setviewpos 315 -1710 8 0", "ai_debugActions shooter",
            f'spawn {shooter} name shooter origin "230 -1796 -62" angle 0 no_enemy_chase 1 onlyTarget defender {gun}',
            f'spawn {shooter} name ally origin "295 -1796 -62" behavior bs_wait health 200 rank 6',
            f'spawn {defender} name defender source_targetname defender origin "476 -1796 -62" behavior bs_wait health 5000',
            """script '$shooter.jkxSetActor("SET_BEHAVIOR_STATE", 1)'""",
            """script 'sys.println("LANE_TARGET " + $shooter.setNamedEnemy("defender"))'""",
            "echo ALLY_LANE", "waitMsec 3000", "testMission ally",
            'spawn breakable name panel origin "295 -1796 -62" mins "-3 -50 0" maxs "3 50 96" health 5000',
            """script '$ally.remove()'""",
            "echo PANEL_LANE", "waitMsec 3000", "testMission panel",
            """script '$panel.setKey("breakable_glass", "1")'""", "echo GLASS_LANE", "waitMsec 3500", "testMission panel",
            """script '$panel.remove()'""", "echo CLEAR_LANE", "waitMsec 3500", "testMission defender",
            f'spawn {shooter} name partner source_targetname partner origin "480 -1710 -62" behavior bs_wait saber_equipped 1 health 5000',
            """script '$defender.setKey("saber_equipped", "1")'""",
            """script 'sys.println("DUEL_PAIR " + $defender.setNamedEnemy("partner"))'""",
            "waitMsec 1000", "echo DUEL_ACTIVE", "waitMsec 3000",
            """script 'sys.println("DUEL_TARGETS " + ($defender.getEnemy() == $partner) + " " + ($shooter.getEnemy() == $defender))'""",
            """script '$partner.setKey("saber_equipped", "0")'""", "echo DUEL_ENDED", "waitMsec 3500",
        ]
    if args.advance_fight or args.advance_hold_fire:
        label = "kejim-advance-hold-fire" if args.advance_hold_fire else "kejim-advance-fight"
        config = profile / "jkx/configs" / (label + ".cfg")
        spawn_class = "spawnclass jkxNPC " if args.advance_hold_fire else ""
        friendly = 'spawn stormtrooper name ally origin "429 -1796 -62" angle 180 behavior bs_wait'
        commands = [
            "developer 1", "devmap jk2/kejim_post", "waitMsec 1800", "god", "notarget", "killMonsters",
            "setviewpos 150 -1796 8 0", "ai_debugActions *",
            f'spawn stormtrooper {spawn_class}name guard origin "476 -1796 -62" angle 180 behavior bs_wait',
            "waitMsec 1000", "call CAPTURE setActorCaptureGoal guard imp_go1",
            """script '$guard.jkxSetActor("SET_BEHAVIOR_STATE", 12)'""",
        ]
        if args.advance_hold_fire:
            commands += [
                """script '$guard.jkxSetActor("SET_DONTFIRE", 1)'""", "notarget", "waitMsec 1100",
                """script 'sys.println("ADVANCE_ENEMY " + ($guard.getEnemy() == $player1))'""",
                friendly, "waitMsec 500", """script '$guard.jkxSetActor("SET_DONTFIRE", 0)'""",
            ]
        else:
            commands += [friendly, "waitMsec 500",
                         "notarget", """script 'sys.println("ADVANCE_ENEMY " + $guard.setNamedEnemy("kyle"))'"""]
        commands += [
            "testMission guard",
            "echo BLOCKED_LANE", "waitMsec 2500", "testMission guard",
            """script 'sys.println("ORDER_PENDING " + $guard.getFloatKey("advanceFightPending"))'""",
            "echo CLEAR_LANE", """script '$ally.remove()'""", "waitMsec 4000", "testMission guard",
        ]
    if args.capture_goal:
        label = "kejim-capture-goal"
        config = profile / "jkx/configs" / (label + ".cfg")
        actor = "q3_jan_347"
        commands = ["devmap jk2/kejim_post", "god", "notarget", "waitMsec 8500",
                    f"call CAPTURE_MARKER setActorCaptureGoal {actor} imp_go1",
                    f"call CAPTURE_ENTITY setActorCaptureGoal {actor} office_back_door",
                    "echo BEFORE_CAPTURE", f"listSpawnArgs {actor}",
                    f"call CAPTURE_MISSING setActorCaptureGoal {actor} missing_capture_fixture",
                    "saveGame CaptureGoalFixture", "waitMsec 400", "loadGame CaptureGoalFixture", "waitMsec 500",
                    "echo AFTER_CAPTURE", f"listSpawnArgs {actor}"]
    if args.flee_order:
        label = "kejim-flee-order"
        config = profile / "jkx/configs" / (label + ".cfg")
        commands = ["developer 1", "devmap jk2/kejim_post", "god", "notarget", "killMonsters", "waitMsec 1500",
                    "setviewpos 1300 -1340 -580 135", "ai_debugActions *"]
        # Waypoint 19 has just one outgoing edge, northeast to 156.
        for name, danger, mesh in (("fleer", "1152 -1440", ""), ("reverse_guard", "1328 -1264", "use_aas unavailable_test_mesh")):
            commands.extend([f'spawn stormtrooper name {name} origin "1240 -1352 -638" angle 45 {mesh}',
                             "waitMsec 1800", f"""script '${name}.setKey("investigateGoal", "{danger} -640")'""",
                             f"""script '${name}.jkxSetActor("SET_BEHAVIOR_STATE", 11)'""",
                             f"testMission {name}", "waitMsec 900", f"testMission {name}",
                             f"""script 'sys.println("ORDER " + ${name}.getKey("behavior"))'""",
                             f"""script '${name}.jkxSetActor("SET_BEHAVIOR_STATE", 3)'""",
                             f"""script 'sys.println("EXIT " + ${name}.getKey("behavior"))'""", f"""script '${name}.remove()'""", "waitMsec 100"])
        # Keep the previous movement goal reachable while the sole edge points into danger.
        commands.extend(['spawn stormtrooper name mirror_guard origin "1240 -1352 -638" angle -45',
                         "waitMsec 1800", """script '$mirror_guard.setKey("investigateGoal", "1328 -1264 -640")'""",
                         """script '$mirror_guard.setKey("fleeGoal", "1328 -1264 -640")'""",
                         """script '$mirror_guard.jkxSetActor("SET_BEHAVIOR_STATE", 11)'""",
                         *["waitMsec 100; testMission mirror_guard" for _ in range(7)]])
    if args.flee_waypoints:
        label = "kejim-waypoint-escape"
        config = profile / "jkx/configs" / (label + ".cfg")
        actor = "escape_guard"
        # Make the no-combat-point branch reproducible in the live map.
        with (runtime / "jkx/maps/jk2/kejim_post.map").open(encoding="utf-8") as source:
            points = re.findall(r'^"name" "(q3_combat_point_\d+)"', source.read(), re.M)
        if not points:
            raise RuntimeError("No staged combat points found")
        commands = ["developer 1", "devmap jk2/kejim_post", "god", "waitMsec 2000",
                    "killMonsters", "setviewpos 150 -1796 8 0", "waitMsec 500"]
        commands.extend(f"""script '${point}.remove()'""" for point in points)
        commands.extend(['spawn stormtrooper name escape_guard origin "476 -1736 -62" angle 180',
                         "waitMsec 400", "ai_debugActions escape_guard",
                         """script '$escape_guard.jkxSetActor("SET_WEAPON", 0)'""",
                         """script '$escape_guard.setNamedEnemy("kyle")'""", "testMission escape_guard",
                         "waitMsec 1300", "testMission escape_guard", "waitMsec 900", "testMission escape_guard"])
    if args.trapped:
        label = "kejim-trapped-officer"
        config = profile / "jkx/configs" / (label + ".cfg")
        actor = "trapped_officer"
        # Remove AAS from this diagnostic actor only. Both escape queries must fail.
        commands = [
            "developer 1", "devmap jk2/kejim_post", "god", "waitMsec 8000",
            """script '$q3_jan_347.remove()'""",
            "spawn default_imperial name trapped_officer use_aas unavailable_test_mesh",
            "waitMsec 2300", f"ai_debugActions {actor}", f"testMission {actor}",
            f"""script '${actor}.jkxSetActor("SET_WEAPON", 0)'""",
            f"""script '${actor}.setNamedEnemy("kyle")'""",
            "echo TRAPPED_BEGIN", "waitMsec 550", f"testMission {actor}",
            f"""script 'sys.println("SURRENDER_UNTIL " + ${actor}.getFloatKey("surrenderTime"))'""",
            "waitMsec 1200", f"testMission {actor}", "echo TRAPPED_END",
        ]
    if args.alarm_generator:
        label = "kejim-alarm-generator"
        config = profile / "jkx/configs" / (label + ".cfg")
        # Start Jan at the boarding marker. All subsequent actor positions, scripts and spawns are campaign-driven.
        start = commands.index("setviewpos 2710 -836 -760 90")
        commands[start:start] = [
            """script '$q3_jan_347.setOrigin($q3_navgoal_331.getOrigin())'""",
            "ai_debugActions *", "waitMsec 700", "setviewpos 560 -498 83 0", "waitMsec 350",
            "openq4_testInput 1450 forward 127", "waitMsec 17000", "setviewpos 950 -469 -443 0",
            "waitMsec 2400", "setviewpos 1170 -335 -565 90", "waitMsec 450",
            "openq4_testInput 650 forward 127 run", "waitMsec 10850", "testMission q3_stage_speaker_644",
            """script 'sys.println("BASE_ALERT " + $player1.jkxTestFloatVar("base_alerted", 17, 1))'""",
            # Approach the console on foot so a surviving booth officer can block Kyle normally.
            # Enter on the console side of the booth, clear of the alarm officer's return lane.
            "setviewpos 1262 -176 -561 0", "waitMsec 1240", "openq4_testInput 335 right 127 run",
            "waitMsec 700", "getviewpos", "script \"$player1.setViewAngles('0 270 0')\"",
            "openq4_testInput 260 forward 127 use",
            "waitMsec 1000", "openq4_testInput 250 use", "waitMsec 23500", "testMission q3_stage_speaker_644",
        ]
    if args.exterior_alarm_generator:
        label = "kejim-exterior-alarm-generator"
        config = profile / "jkx/configs" / (label + ".cfg")
        lower_level = commands.index("setviewpos 950 -469 -443 0")
        commands = exterior_lift_commands() + ["ai_debugActions *"] + commands[lower_level:]
        # Sample after the route's existing waits, without changing mission orders or timing.
        jan = "$q3_jan_347"
        sample = (f"""script 'sys.println("JAN_ROUTE " + sys.getTime() + " state=" + {jan}.getKey("behavior")"""
                  f""" + " leader=" + ({jan}.getLeader() == $player1) + " chase=" + (1 - {jan}.getFloatKey("no_enemy_chase"))"""
                  f""" + " hold=" + {jan}.getFloatKey("hold_disable_enemy_proximity") + " point=" + {jan}.getFloatKey("cp_point"))'""")
        sampled_commands = []
        for command in commands:
            sampled_commands.append(command)
            if command.startswith("waitMsec"):
                sampled_commands.append(sample)
        commands = sampled_commands

    if args.hearing:
        label = "kejim-shuttle-hearing"
        config = profile / "jkx/configs" / (label + ".cfg")
        commands = [
            "developer 1", "devmap jk2/kejim_post", "waitMsec 1500", "god", "notarget", "in_alwaysRun 0",
            """script '$q3_jan_347.remove()'""",
            """script '$q3_stormtrooper_349.jkxSetActor("SET_IGNOREALERTS", 0)'""",
            "ai_debugActions q3_stormtrooper_349",
            "setviewpos 335 -1796 8 0", "waitMsec 500", "echo WALK_BEGIN",
            "openq4_testInput 650 forward 127", "waitMsec 800", "echo WALK_END",
            "setviewpos 335 -1796 8 0", "waitMsec 500", "echo RUN_BEGIN",
            "openq4_testInput 900 forward 127 run", "waitMsec 1200", "getviewpos", "echo RUN_END",
        ]
    if args.lift:
        label = "kejim-booth-lift"
        config = profile / "jkx/configs" / (label + ".cfg")
        commands = [
            "devmap jk2/kejim_post", "waitMsec 5000", "god", "notarget",
            # Isolate the ride. The player steps on the lift; its endpoint fires the authored leave_lift order.
            """script '$q3_jan_347.setOrigin($q3_navgoal_331.getOrigin())'""",
            "waitMsec 700", "developer 1", "ai_debugActions q3_jan_347", "setviewpos 560 -498 83 0",
            "waitMsec 350", "openq4_testInput 1450 forward 127", "waitMsec 20200",
            """script 'sys.println("LANDING_REACHED " + $q3_jan_347.jkxNavGoalStatus("leave_lift"))'""",
        ]
    if args.academy_escort:
        args.escort_protection = True
    if args.follow_target or args.escort_protection:
        label = "kejim-escort-protection" if args.escort_protection else "kejim-follow-target"
        config = profile / "jkx/configs" / (label + ".cfg")
        commands = [
            "developer 1", "devmap jk2/kejim_post", "waitMsec 1800", "god", "notarget", "killMonsters",
            "setviewpos 315 -1760 8 0", "ai_debugActions escort",
            'spawn jan name escort origin "230 -1796 -62" angle 0 ignoreEnemies 0 onlyTarget subject onlyTarget2 second_guard model jan_armed_model '
            'def_attach_e11 jan_e11_held action_rangedAttack 1 action_rangedAttack_anim ranged_attack '
            'action_rangedAttack_rate 0.8 def_attack_e11 projectile_e11_guard',
            'spawn stormtrooper name subject source_targetname subject origin "476 -1796 -62" behavior bs_wait health 5000',
            "waitMsec 500", """script '$escort.setNamedLeader("kyle")'""",
            """script '$escort.jkxSetActor("SET_BEHAVIOR_STATE", 2)'""",
            """script '$escort.setNamedEnemy("subject")'""", "waitMsec 1800",
            """script 'sys.println("TRACKING " + ($escort.getEnemy() == $subject))'""",
            """script '$escort.setKey("enemyCheckDebounceTime", "999999")'""",
            """script '$subject.jkxSetActor("SET_NOTARGET", 1)'""", "waitMsec 300",
            """script 'sys.println("RELEASED " + (!$escort.getEnemy()))'""",
            """script 'sys.println("DEADLINE " + ($escort.getFloatKey("enemyCheckDebounceTime") - sys.getTime()*1000))'""",
            "echo HOLD_FIRE", "waitMsec 1800",
            """script '$subject.jkxSetActor("SET_NOTARGET", 0)'""",
            "echo TARGETABLE", "testMission escort", "testMission subject", "waitMsec 4500", "testMission escort",
            """script 'sys.println("REACQUIRED " + ($escort.getEnemy() == $subject))'""",
            'spawn stormtrooper name second_guard origin "376 -1774 -62" behavior bs_wait health 5000',
            """script '$escort.setKey("enemyCheckDebounceTime", "0")'""", "waitMsec 700",
            """script 'sys.println("KEPT_IN_RANGE " + ($escort.getEnemy() == $subject))'""",
            """script '$escort.jkxSetActor("SET_SHOOTDIST", 80)'""", "waitMsec 700",
            """script 'sys.println("KEPT_WITHOUT_ALTERNATIVE " + ($escort.getEnemy() == $subject))'""",
            """script '$escort.setKey("enemyCheckDebounceTime", "999999")'""",
            """script '$escort.jkxSetActor("SET_SHOOTDIST", 180)'""", "waitMsec 700",
            """script 'sys.println("KEPT_DURING_DEBOUNCE " + ($escort.getEnemy() == $subject))'""",
            """script '$escort.setKey("enemyCheckDebounceTime", "0")'""", "waitMsec 700",
            """script 'sys.println("CLOSER_IN_RANGE " + ($escort.getEnemy() == $second_guard))'""",
            "setviewpos 150 -1796 8 0", "waitMsec 2200",
            """script 'sys.println("ARMED_FACING " + (sys.angToForward($escort.getAngles()) * sys.vecNormalize($second_guard.getOrigin() - $escort.getOrigin())))'""",
            """script '$escort.jkxSetActor("SET_WEAPON", 0)'""", "waitMsec 2200",
            """script 'sys.println("TARGET_SEPARATION " + (sys.vecNormalize($second_guard.getOrigin() - $escort.getOrigin()) * sys.vecNormalize($player1.getOrigin() - $escort.getOrigin())))'""",
            """script 'sys.println("UNARMED_TRACKING " + ($escort.getEnemy() == $second_guard))'""",
            """script 'sys.println("UNARMED_FACING " + (sys.angToForward($escort.getAngles()) * sys.vecNormalize($player1.getOrigin() - $escort.getOrigin())))'""",
        ]
    if args.escort_fov:
        label = "kejim-escort-fov"
        config = profile / "jkx/configs" / (label + ".cfg")
        commands = ["developer 1", "devmap jk2/kejim_post", "waitMsec 1800", "god", "notarget", "killMonsters",
                    "setviewpos 226 -1723 8 0", "ai_debugActions shooter",
                    'spawn jan name shooter origin "230 -1796 -62" angle 0 vfov 24 model jan_armed_model '
                    'def_attach_e11 jan_e11_held alt_fire 0 action_rangedAttack 1 action_rangedAttack_anim ranged_attack '
                    'action_rangedAttack_rate 0.8 def_attack_e11 projectile_e11_guard onlyTarget defender',
                    'spawn stormtrooper name defender source_targetname defender origin "476 -1796 -62" behavior bs_wait health 5000',
                    "waitMsec 600", """script '$shooter.setNamedEnemy("defender")'""", "waitMsec 3000",
                    'spawn func_static name platform origin "476 -1796 55" solid 1 mins "-48 -48 -8" maxs "48 48 0"',
                    "echo RAISE_TARGET", 'script "$defender.setOrigin(\'476 -1796 56\')"',
                    "waitMsec 3000", "testMission defender", "echo LOWER_TARGET", """script '$platform.remove()'""",
                    'script "$defender.setOrigin(\'476 -1796 -62\')"', "waitMsec 3000", "testMission defender"]
    if args.escort_shot or args.escort_moving_shot or args.escort_contact:
        label = "kejim-escort-moving-shot" if args.escort_moving_shot else "kejim-escort-shot"
        if args.escort_contact:
            label = "kejim-escort-contact"
        config = profile / "jkx/configs" / (label + ".cfg")
        leader_pose = "395 -1760 8 0" if args.escort_moving_shot else "226 -1723 8 0"
        if args.escort_contact:
            leader_pose = "166 -1796 8 0"
        # Outcast preserves the infantry attackDelay timer across orders.
        # BS_FOLLOW_LEADER calls WeaponThink, which checks shotTime instead.
        attack_delay = " attackDelay 60000" if args.escort_moving_shot else ""
        commands = ["developer 1", "devmap jk2/kejim_post", "waitMsec 1800", "god", "notarget", "killMonsters",
                    f"setviewpos {leader_pose}", "ai_debugActions shooter",
                    'spawn jan name shooter origin "230 -1796 -62" angle 0 model jan_armed_model def_attach_e11 jan_e11_held '
                    'action_rangedAttack 1 action_rangedAttack_anim ranged_attack action_rangedAttack_rate 0.8 action_rangedAttack_overrideLegs 0 '
                    f'def_attack_e11 projectile_e11_guard onlyTarget defender{attack_delay}']
        defender = 'spawn stormtrooper name defender source_targetname defender origin "476 -1796 -62"'
        if args.escort_contact:
            commands.extend(["waitMsec 1200", "setviewpos 395 -1760 8 0", "waitMsec 200", defender,
                             "waitMsec 5000", "testMission shooter", "testMission defender"])
        else:
            commands.extend([defender + " behavior bs_wait health 5000",
                             "waitMsec 600", """script '$shooter.setNamedEnemy("defender")'"""])
    if args.escort_moving_shot:
        commands.extend(["waitMsec 5000", "testMission shooter"])
    if args.escort_shot:
        commands += ["echo OPEN_LANE", "waitMsec 4000",
                    'spawn func_static name panel origin "430 -1796 -64" solid 1 mins "-4 -70 40" maxs "4 70 100"',
                    "waitMsec 1600", "echo HEAD_COVERED", "waitMsec 4000", "testMission defender",
                    'spawn func_static name lower origin "430 -1796 -64" solid 1 mins "-4 -70 0" maxs "4 70 40"',
                    "waitMsec 1200", "echo FULL_COVER", "waitMsec 3000",
                    """script '$panel.remove()'""", """script '$lower.remove()'""", "echo REOPENED", "waitMsec 4000",
                    "echo TURN_TARGET", 'script "$defender.setOrigin($defender.getOrigin() + \'0 128 0\')"',
                    "waitMsec 2000"]
        for weapon in ("repeater", "bryar"):
            commands.extend([f"echo FOLLOW_WEAPON_{weapon}",
                             f"""script '$shooter.setKey("weapon_attack", "{weapon}")'""",
                             """script '$shooter.setKey("alt_fire", "0")'""", "waitMsec 1300"])
        commands.extend(["echo FOLLOW_WEAPON_sniper", """script '$shooter.setKey("weapon_attack", "disruptor")'""",
                         """script '$shooter.setKey("alt_fire", "1")'"""])
        for offset in (-128, 128) * 3:
            commands.extend([f'''script "$defender.setOrigin($defender.getOrigin() + '0 {offset} 0')"''',
                             "waitMsec 1320"])
        commands.extend(["testMission call fireOnTurn script/test_follow_turn.script", "waitMsec 2200"])
    if args.escort_sight:
        label = "kejim-follow-sight"
        config = profile / "jkx/configs" / (label + ".cfg")
        commands = ["developer 1", "devmap jk2/kejim_post", "waitMsec 1800", "god", "notarget", "killMonsters",
                    "setviewpos 210 -1796 8 0",
                    'spawn jan name escort origin "380 -1796 -62" angle 180 follow_distance 220',
                    "waitMsec 1200", "testMission escort", "waitMsec 500", "testMission escort",
                    'spawn jan name blocker origin "282 -1796 -62" angle 180 behavior bs_wait',
                    "waitMsec 600", "testMission escort", "waitMsec 400", "testMission escort",
                    """script '$blocker.remove()'""", "waitMsec 1500", "testMission escort",
                    """script '$escort.remove()'""", "waitMsec 300",
                    'spawn jan name escort origin "380 -1796 -62" angle 180 follow_distance 220',
                    "waitMsec 800", "testMission escort",
                    'spawn func_static name low_cover solid 1 origin "240 -1796 -64" mins "-4 -40 0" maxs "4 40 38"',
                    "waitMsec 1200", "testMission escort", """script '$low_cover.remove()'""",
                    'spawn jan name other_team team 1 origin "282 -1796 -62" angle 180 behavior bs_wait',
                    "waitMsec 1200", "testMission escort", """script '$other_team.remove()'""",
                    "setviewpos 100 -1796 8 0", "waitMsec 500", "testMission escort"]
    if args.escort_protection:
        commands = commands[:commands.index("waitMsec 500")] + [
            "g_debugWeapon 1", """script '$subject.setKey("surrenderTime", "999999")'""",
            "waitMsec 500", """script '$escort.setNamedLeader("kyle")'""",
            """script '$escort.jkxSetActor("SET_BEHAVIOR_STATE", 2)'""",
            """script '$escort.setNamedEnemy("subject")'""", "echo PROTECTED", "waitMsec 3500",
            """script '$subject.setKey("forced_march", "1")'""",
            """script '$subject.setKey("surrenderTime", "0")'""", "waitMsec 2600",
            """script 'sys.println("PROTECTED_TARGET " + ($escort.getEnemy() == $subject))'""",
            "echo RELEASED", """script '$subject.setKey("forced_march", "0")'""", "waitMsec 5500"]
    if args.academy_escort:
        label = "kejim-academy-escort"
        config = profile / "jkx/configs" / (label + ".cfg")
        commands = [cmd.replace("spawn jan name escort", "spawn jan name escort title jk3 heal_rosh 1")
                    for cmd in commands]
        commands[-3:] = ["testMission escort", """script '$subject.setKey("forced_march", "0")'""",
                         "waitMsec 2500", "echo RELEASED", """script '$escort.setKey("heal_rosh", "0")'""",
                         "waitMsec 5500"]
    if args.academy_orders:
        label = "kejim-academy-orders"
        config = profile / "jkx/configs" / (label + ".cfg")
        commands = ["developer 1", "devmap jk2/kejim_post", "waitMsec 1800", "god", "notarget", "killMonsters",
                    "in_alwaysRun 0", "setviewpos 335 -1796 8 0", "waitMsec 1000", "ai_debugActions scout",
                    'spawn rosh_penin_noforce name scout onlyTarget danger notarget 1 origin "480 -1736 -62" angle 180 behavior bs_sleep awakescript BS_SEARCH',
                    "openq4_testInput 800 forward 127 run", "waitMsec 1800", "echo SEARCH_SAVE", "listSpawnArgs scout", "testMission scout",
                    "saveGame AcademySearchFixture", "waitMsec 800", "loadGame AcademySearchFixture", "waitMsec 150",
                    "echo SEARCH_LOAD", "listSpawnArgs scout", "testMission scout", "echo SEARCH_CONTINUE",
                    *["waitMsec 1000; testMission scout" for _ in range(16)],
                    "setviewpos 150 -1700 8 0", "echo START_WANDER", """script '$scout.jkxSetActor("SET_BEHAVIOR_STATE", 10)'""",
                    *["waitMsec 1000; testMission scout" for _ in range(14)],
                    """script '$scout.jkxSetActor("SET_BEHAVIOR_STATE", 3)'""", "waitMsec 500",
                    'script "$scout.setOrigin(\'230 -1796 -62\')"', "waitMsec 300",
                    "echo START_FLEE", "testMission scout", """script '$scout.jkxSetActor("SET_BEHAVIOR_STATE", 11)'""",
                    'spawn stormtrooper name danger source_targetname danger origin "290 -1796 -62" behavior bs_wait',
                    """script '$scout.setNamedEnemy("danger")'""",
                    *["waitMsec 100; testMission scout" for _ in range(10)],
                    *["waitMsec 500; testMission scout" for _ in range(4)],
                    """script '$scout.jkxSetActor("SET_BEHAVIOR_STATE", 3)'""", "waitMsec 500",
                    """script 'sys.println("ORDER_EXIT " + $scout.getKey("behavior"))'"""]
    if args.mixed_escort:
        label = "kejim-mixed-escort"
        config = profile / "jkx/configs" / (label + ".cfg")
        commands = ["developer 1", "devmap jk2/kejim_post", "waitMsec 1800", "god", "notarget", "killMonsters",
                    "setviewpos 150 -1796 8 0", "waitMsec 600", "ai_debugActions academy",
                    'spawn jan name outcast origin "206 -1796 -62" angle 180',
                    'spawn rosh_penin_noforce name academy origin "94 -1796 -62" angle 0',
                    "waitMsec 200", "testMission player1", "testMission outcast", "testMission academy",
                    "waitMsec 3000", "testMission outcast", "testMission academy"]
    if args.escort_backup:
        label = "kejim-follow-backup"
        config = profile / "jkx/configs" / (label + ".cfg")
        commands = ["developer 1", "devmap jk2/kejim_post", "waitMsec 1800", "god", "notarget", "killMonsters",
                    "setviewpos 150 -1796 8 0", 'spawn jan name escort origin "476 -1796 -62" angle 180',
                    "waitMsec 4000", 'script "$player1.setOrigin($escort.getOrigin() + \'-36 0 0\')"',
                    "testMission player1", "testMission escort"]
        commands.extend(["waitMsec 250; testMission escort"] * 16)
        commands.extend(["""script '$escort.setKey("follow_distance", "320")'""",
                         'script "$player1.setOrigin($escort.getOrigin() + \'-36 0 0\')"',
                         "waitMsec 480", "echo BACK_ATTACK", "testMission escort",
                         """script '$escort.playAnim(2, "BOTH_MELEE1")'""",
                         "testMission escort", "waitMsec 160", "testMission escort",
                         """script '$escort.playAnim(2, "BOTH_WALKBACK1")'""", "waitMsec 160", "testMission escort",
                         "echo BACK_WALL", """script '$escort.remove()'""", "waitMsec 300",
                         "setviewpos 150 -1796 8 0", 'spawn jan name escort origin "476 -1796 -62" angle 180',
                         "waitMsec 4000", 'spawn func_static name wall solid 1 origin "476 -1796 -62" mins "-4 -80 0" maxs "4 80 96"',
                         'script "$wall.setOrigin($escort.getOrigin() + \'26 0 0\')"',
                         'script "$player1.setOrigin($escort.getOrigin() + \'-36 0 0\')"', "testMission escort",
                         "waitMsec 1500", "testMission escort", """script '$wall.remove()'""",
                         "waitMsec 1500", "testMission escort"])
    if args.escort_attack:
        label = "kejim-follow-attack"
        config = profile / "jkx/configs" / (label + ".cfg")
        commands = ["developer 1", "devmap jk2/kejim_post", "waitMsec 1800", "god", "notarget", "killMonsters"]
        # The retail _humanoid table has no BOTH_ATTACK1 entry.
        cases = [(1, "ranged_attack"), (2, "ranged_attack"), (2, "BOTH_ATTACK2"), (2, "BOTH_ATTACK3"),
                 (2, "BOTH_MELEE1"), (2, "BOTH_MELEE2")]
        for channel, clip in cases:
            commands.extend(["setviewpos 150 -1796 8 0", 'spawn jan name escort model jan_armed_model origin "476 -1796 -62" angle 180',
                             "waitMsec 600"])
            commands.extend([f"""script '$escort.playAnim({channel}, "{clip}")'""",
                             "testMission escort", "waitMsec 160", "testMission escort",
                             """script '$escort.playAnim(2, "run")'""", "waitMsec 160", "testMission escort",
                             """script '$escort.remove()'""", "waitMsec 200"])
    if args.escort:
        label = "kejim-follow-leader"
        config = profile / "jkx/configs" / (label + ".cfg")
        commands = [
            "developer 1", "devmap jk2/kejim_post", "waitMsec 1800", "god", "notarget", "killMonsters",
            "setviewpos 150 -1796 8 0", 'spawn jan name escort origin "476 -1796 -62" angle 180',
            "waitMsec 500",
            "testMission escort", "waitMsec 4500", "testMission escort",
            "noclip", 'script "$player1.setOrigin($escort.getOrigin() + \'12 0 160\')"',
            "waitMsec 1500", "testMission escort", "testMission player1", "waitMsec 1600", "testMission escort",
            """script '$escort.jkxSetActor("SET_BEHAVIOR_STATE", 3)'""",
            "setviewpos 500 -1796 8 180", "waitMsec 2500", "testMission escort",
            """script '$escort.jkxSetActor("SET_BEHAVIOR_STATE", 2)'""",
            "waitMsec 4000", "testMission escort",
            """script '$escort.setLeader($null_entity)'""", "waitMsec 500",
            """script 'sys.println("GUARD_ORDER " + $escort.getKey("behavior") + " " + $escort.getFloatKey("temporaryStandGuard"))'""",
            "setviewpos 150 -1796 8 0", "testMission escort", "waitMsec 1600", "testMission escort",
            """script '$escort.setNamedLeader("kyle")'""", "waitMsec 4000", "testMission escort",
            """script 'sys.println("REASSIGNED_GUARD " + $escort.getFloatKey("temporaryStandGuard"))'""",
            """script '$escort.jkxSetActor("SET_BEHAVIOR_STATE", 2)'""", "waitMsec 500",
            """script 'sys.println("FOLLOW_ORDER " + $escort.getKey("behavior") + " " + $escort.getFloatKey("temporaryStandGuard"))'""",
            # Kyle is still in noclip. Leave the platform horizontally, then return
            # on its opposite side so a permanently stalled follower cannot pass.
            "echo ESCORT_ABYSS", "setviewpos 74 -2108 8 60", "waitMsec 200", "testMission player1",
            *(["waitMsec 500", "testMission escort"] * 12),
            "setviewpos 500 -1796 8 180", "waitMsec 4500", "testMission escort",
        ]
    if args.search_reload:
        label = "kejim-search-reload"
        config = profile / "jkx/configs" / (label + ".cfg")
        player = "335 -1796 8 0" if args.search_reload == "pause" else "476 -1796 8 0"
        commands = ["devmap jk2/kejim_post", "waitMsec 1800", "god", "notarget", "killMonsters",
                    "in_alwaysRun 0", f"setviewpos {player}", "waitMsec 1000", "ai_debugActions scout"]
        # The second position starts between waypoints, so the wake order sends Jan toward home first.
        position = "480 -1736 -62" if args.search_reload == "pause" else "570 -1800 -62"
        commands += [
            f'spawn jan name scout onlyTarget unused_search_opponent notarget 1 origin "{position}" behavior bs_sleep awakescript BS_SEARCH',
            "openq4_testInput 800 forward 127 run", "waitMsec 1400" if args.search_reload == "pause" else "waitMsec 850",
            "echo SEARCH_SAVE", "listSpawnArgs scout", "testMission scout", "saveGame SearchOrderFixture",
            "waitMsec 800", "loadGame SearchOrderFixture", "waitMsec 150",
            "echo SEARCH_LOAD", "listSpawnArgs scout", "testMission scout", "echo SEARCH_CONTINUE",
            *["waitMsec 1000; testMission scout" for _ in range(32)],
        ]
    if args.waypoint_order:
        label = "kejim-waypoint-" + args.waypoint_order
        config = profile / "jkx/configs" / (label + ".cfg")
        order = 9 if args.waypoint_order == "search" else 10
        commands = [
            "developer 1", "devmap jk2/kejim_post", "waitMsec 1800", "god", "notarget", "killMonsters",
            "setviewpos 150 -1796 8 0", 'spawn stormtrooper name scout origin "480 -1736 -62" angle 180',
            "waitMsec 500", "ai_debugActions scout",
            f"""script '$scout.jkxSetActor("SET_BEHAVIOR_STATE", {order})'""",
            *["waitMsec 1000; testMission scout" for _ in range(38)],
        ]
        if args.waypoint_order == "search":
            commands.extend([
                "notarget", """script 'sys.println("SEARCH_ENEMY " + $scout.setNamedEnemy("kyle"))'""", "waitMsec 250",
                """script 'sys.println("SEARCH_CONTACT " + $scout.getKey("behavior"))'""", "notarget",
                'spawn stormtrooper name home_guard origin "480 -1736 -62" lostenemyscript BS_WAIT',
                "waitMsec 400", """script '$home_guard.jkxSetActor("SET_BEHAVIOR_STATE", 9)'""", "waitMsec 500",
                """script 'sys.println("SEARCH_HOME_CALLBACK " + $home_guard.getKey("behavior"))'""",
            ])
    if args.jump_order:
        label = "kejim-scripted-jump"
        config = profile / "jkx/configs" / (label + ".cfg")
        commands = [
            "developer 1", "devmap jk2/kejim_post", "waitMsec 1800", "god", "notarget", "killMonsters",
            "setviewpos 150 -1796 8 0", 'spawn stormtrooper name jumper origin "476 -1796 -62" angle 180',
            'spawn func_static name marker navgoal_name ledge solid 0 origin "300 -1796 -64"',
            "waitMsec 500", "testMission jumper",
            """script '$jumper.jkxSetActor("SET_BEHAVIOR_STATE", 8)'""",
            """script '$jumper.jkxStartNavGoal("ledge")'""",
            *["waitMsec 100; testMission jumper" for _ in range(28)],
            """script 'sys.println("JUMP_END " + $jumper.jkxNavGoalStatus("ledge"))'""",
            """script '$jumper.jkxSetActor("SET_BEHAVIOR_STATE", 1)'""",
            'spawn func_static name secondmarker navgoal_name return_mark navgoal_radius 20 solid 0 origin "476 -1796 -64"',
            """script '$jumper.jkxStartNavGoal("return_mark")'""", "waitMsec 100",
            """script '$jumper.jkxSetActor("SET_BEHAVIOR_STATE", 8)'""", "waitMsec 3000",
            """script 'sys.println("JUMP_RETURN " + $jumper.jkxNavGoalStatus("return_mark"))'""",
        ]
        if args.jump_order == "raised":
            marker = commands.index('spawn func_static name marker navgoal_name ledge solid 0 origin "300 -1796 -64"')
            commands[marker:marker + 1] = [
                'spawn breakable name platform origin "300 -1796 -64" mins "-80 -48 0" maxs "65 48 48" health 5000',
                'spawn func_static name marker navgoal_name ledge solid 0 origin "300 -1796 -16"',
            ]
            begin = commands.index("testMission jumper") + 1
            commands[begin:begin + 2] = ["testMission call startRaisedJump script/test_raised_jump.script"]
            sample = commands.index("waitMsec 100; testMission jumper") + 4
            commands[sample:sample] = [
                "echo MID_JUMP", "testMission jumper", "saveGame JumpOrderFixture",
                "waitMsec 2000", "echo FIRST_LANDING", "testMission jumper",
                """script 'sys.println("FIRST_REACHED " + $jumper.jkxNavGoalStatus("ledge"))'""",
                "loadGame JumpOrderFixture", "echo RESTORED_JUMP", "testMission jumper",
            ]
            commands.extend([
                "testMission jumper", "loadGame JumpOrderFixture", "echo INTERRUPT_JUMP",
                """script '$jumper.jkxSetActor("SET_BEHAVIOR_STATE", 3)'""", "waitMsec 1700", "testMission jumper",
                """script 'sys.println("INTERRUPT_STATE " + $jumper.getKey("behavior") + " phase=" + $jumper.getKey("jumpPhase") + " goal=" + $jumper.getKey("jumpGoal") + " completed=" + $jumper.getKey("jumpCompletedGoal"))'""",
            ])
    if args.forced_march:
        label = "kejim-forced-march"
        config = profile / "jkx/configs" / (label + ".cfg")
        commands = [
            "developer 1", "devmap jk2/kejim_post", "waitMsec 1800", "god", "notarget", "killMonsters",
            "setviewpos 150 -1796 8 180", 'spawn stormtrooper name captive origin "476 -1796 -62" angle 180',
            'spawn func_static name marker navgoal_name march_end navgoal_radius 28 solid 0 origin "270 -1796 -64"',
            "waitMsec 500", "ai_scriptedMoveTimeout 1.5",
            """script '$captive.jkxSetActor("SET_FORCED_MARCH", 1)'""",
            """script '$captive.jkxStartNavGoal("march_end")'""", "waitMsec 400", "testMission captive",
            "waitMsec 2300", "testMission captive",
            """script 'sys.println("MARCH_HELD " + $captive.jkxNavGoalStatus("march_end"))'""",
            "openq4_testInput 850 aim captive", "waitMsec 850", "testMission captive", "openq4_testInput 0",
            "setviewpos 150 -1796 8 180", "waitMsec 1600", "testMission captive",
            """script '$captive.jkxSetActor("SET_FORCED_MARCH", 0)'""", "waitMsec 5000", "testMission captive",
            """script 'sys.println("MARCH_END " + $captive.jkxNavGoalStatus("march_end"))'""",
        ]
    if args.cinematic_order:
        label = "kejim-cinematic-order"
        config = profile / "jkx/configs" / (label + ".cfg")
        commands = [
            "developer 1", "devmap jk2/kejim_post", "waitMsec 1800", "god", "notarget", "killMonsters",
            "setviewpos 600 -1796 8 180", 'spawn jan name performer origin "476 -1796 -62" angle 180 model jan_armed_model '
            'action_rangedAttack 1 action_rangedAttack_anim ranged_attack action_rangedAttack_overrideLegs 0 '
            'def_attach_e11 jan_e11_held blaster_attachment jan_e11_held def_attack_e11 projectile_e11_guard',
            'spawn func_static name marker navgoal_name mark navgoal_radius 26 solid 0 origin "300 -1796 -64"',
            "waitMsec 500", """script '$performer.jkxSetActor("SET_BEHAVIOR_STATE", 7)'""",
            """script '$performer.jkxWatchTarget("kyle")'""", "waitMsec 2200", "testMission performer",
            """script '$performer.jkxStartNavGoal("mark")'""", "waitMsec 600", "testMission performer",
            "echo MOVING_FIRE_BEGIN", """script '$performer.jkxSetActor("SET_FIRE_WEAPON", 1)'""",
            # At Jan's command speed the actor reaches the mark before the fire order ends.
            "waitMsec 600", "testMission performer", "waitMsec 1000",
            """script '$performer.jkxSetActor("SET_FIRE_WEAPON", 0)'""",
            "echo MOVING_FIRE_END", "waitMsec 5000", "testMission performer",
            """script 'sys.println("ON_MARK " + $performer.jkxNavGoalStatus("mark"))'""",
            "echo FIRE_BEGIN", """script '$performer.jkxSetActor("SET_FIRE_WEAPON", 1)'""", "waitMsec 3500",
            """script '$performer.jkxSetActor("SET_FIRE_WEAPON", 0)'""", "echo FIRE_END",
            "waitMsec 1500", "testMission performer",
        ]
    if args.sleep_order:
        label = "kejim-sleep-order"
        config = profile / "jkx/configs" / (label + ".cfg")
        commands = [
            "devmap jk2/kejim_post", "waitMsec 1800", "god", "notarget", "killMonsters", "in_alwaysRun 0",
            "setviewpos 335 -1796 8 0", "waitMsec 1000",
            'spawn jan name sleeper awakescript icarus_runner_17_affect_715 origin "430 -1760 -62"',
            'spawn jan name bystander origin "430 -1830 -62"',
            'spawn jan name sentry awakescript BS_WAIT origin "425 -1710 -62"',
            """script '$sleeper.jkxSetActor("SET_BEHAVIOR_STATE", 6)'""",
            """script '$bystander.jkxSetActor("SET_BEHAVIOR_STATE", 6)'""",
            """script '$sentry.jkxSetActor("SET_BEHAVIOR_STATE", 6)'""",
            "waitMsec 800", """script 'sys.println("QUIET " + $sleeper.getKey("behavior"))'""",
            "openq4_testInput 800 forward 127 run", "waitMsec 1400",
            """script 'sys.println("CALLBACK " + $sleeper.getKey("behavior") + " " + $sleeper.getKey("follow_distance"))'""",
            """script 'sys.println("NO_CALLBACK " + $bystander.getKey("behavior"))'""",
            """script 'sys.println("NAMED_ORDER " + $sentry.getKey("behavior"))'""",
        ]
    if args.noclip_order:
        label = "kejim-noclip-order"
        config = profile / "jkx/configs" / (label + ".cfg")
        commands = [
            "devmap jk2/kejim_post", "waitMsec 1800", "god", "notarget", "setviewpos 150 -1796 8 0",
            'spawn jan name traveler origin "476 -1796 -62"',
            'spawn func_static name underground navgoal_name below navgoal_radius 8 solid 0 origin "476 -1796 -230"',
            'spawn func_static name upper navgoal_name above navgoal_radius 8 solid 0 origin "476 -1796 12"',
            "waitMsec 500", """script '$traveler.jkxSetActor("SET_BEHAVIOR_STATE", 5)'""",
            """script '$traveler.jkxStartNavGoal("below")'""", "waitMsec 200", "testMission traveler",
            "waitMsec 1800", "testMission traveler",
            """script 'sys.println("BELOW " + $traveler.jkxNavGoalStatus("below"))'""",
            "waitMsec 500", "testMission traveler", """script '$traveler.jkxStartNavGoal("above")'""",
            "waitMsec 1800", "testMission traveler",
            """script 'sys.println("ABOVE " + $traveler.jkxNavGoalStatus("above"))'""",
            """script '$traveler.jkxSetActor("SET_BEHAVIOR_STATE", 3)'""", "waitMsec 1800", "testMission traveler",
            "waitMsec 450", "testMission traveler",
        ]
    if args.remove_order:
        label = "kejim-remove-order"
        config = profile / "jkx/configs" / (label + ".cfg")
        commands = [
            "developer 1", "devmap jk2/kejim_post", "waitMsec 1800", "god", "notarget",
            "setviewpos 150 -1796 8 180",
            'spawn light name removal_indicator source_targetname removed_callback origin "450 -1796 -20" start_off 1',
            'spawn jan name departing source_target3 removed_callback origin "476 -1796 -62"',
            "waitMsec 600", """script '$departing.jkxSetActor("SET_BEHAVIOR_STATE", 4)'""",
            "waitMsec 500", "testMission departing", "testMission removal_indicator",
            """script '$departing.jkxSetActor("SET_BEHAVIOR_STATE", 3)'""",
            "setviewpos 2710 -836 -760 90", "waitMsec 700", "testMission departing",
            """script '$departing.jkxSetActor("SET_BEHAVIOR_STATE", 4)'""",
            "waitMsec 750", "testMission departing", "testMission removal_indicator",
        ]
    if args.gonk:
        label = "kejim-gonk"
        config = profile / "jkx/configs" / (label + ".cfg")
        spawner = "q3_combat_actor_spawner_200"
        actor = spawner + "_actor"
        commands = ["g_skill 1", "devmap jk2/kejim_post", "god", "waitMsec 15000",
                    "setviewpos 2700 -1190 -556 21 27 0", "trigger " + spawner, "waitMsec 200",
                    "listEntities " + actor, "testMission " + actor,
                    "listSpawnArgs " + actor,
                    "saveGame GonkPatrolFixture",
                    "waitMsec 500", "loadGame GonkPatrolFixture", "waitMsec 150", "testMission " + actor,
                    "listSpawnArgs " + actor,
                    'screenshot "screenshots/gonk-patrol.png"']
        for _ in range(80):
            commands.extend(["waitMsec 1000", "testMission " + actor])
        commands += ["ai_debugActions " + actor, f"""script '${actor}.jkxSetActor("SET_NO_RESPONSE", 1)'"""]
        for charge in (2400, 0, 0):
            commands += [f"""script '$player1.setKey("battery_charge", "{charge}")'""",
                         f"""script '${actor}.activate($player1)'""", "wait 1"]
        commands += ["echo GONK_ENABLE_RESPONSE", f"""script '${actor}.jkxSetActor("SET_NO_RESPONSE", 0)'""",
                     f"""script '${actor}.activate($player1)'""", "wait 1", "echo GONK_END_USE"]
        commands.extend([f"damage {actor} 1", "waitMsec 80", "testMission " + actor,
                         f"damage {actor} 1 demp2_damage", "waitMsec 80", "testMission " + actor,
                         f"damage {actor} 1 demp2_pulse_damage", "waitMsec 80", "testMission " + actor,
                         f"damage {actor} 10000", "waitMsec 5000", "testMission " + actor])
        commands.extend(['spawn gonk name scout origin "2750 -1120 -640"', "waitMsec 500"])
        for order in ("bs_default", "bs_patrol", "bs_stand_guard"):
            for patrol in (1, 0):
                commands.extend([f"""script '$scout.setKey("behavior", "{order}")'""",
                                 f"""script '$scout.jkxSetActor("SET_LOOK_FOR_ENEMIES", {patrol})'""",
                                 "waitMsec 100", f"echo GONK_BEGIN_{order}_{patrol}", "testMission scout",
                                 "waitMsec 500", "testMission scout", "echo GONK_END"])
    if args.scout_stop:
        label = "kejim-scout-stop"
        config = profile / "jkx/configs" / (label + ".cfg")
        commands = ["developer 1", "devmap jk2/kejim_post", "waitMsec 5500", "god", "notarget", "killMonsters",
                    "setviewpos 315 -1690 8 12 -70 0", "ai_debugActions shooter",
                    'spawn stormtrooper name shooter origin "230 -1796 -62" angle 0 no_groups 1 onlyTarget defender',
                    'spawn jan name defender source_targetname defender origin "476 -1796 -62" behavior bs_wait health 9000',
                    'spawn breakable name panel origin "360 -1796 -62" mins "-6 -88 -4" maxs "6 88 140" health 9000',
                    "waitMsec 350", """script '$shooter.jkxSetActor("SET_BEHAVIOR_STATE", 1)'""",
                    """script '$shooter.setNamedEnemy("defender")'""", "waitMsec 250", "testMission shooter",
                    "echo OPEN_FIRING_LANE", "remove panel", "waitMsec 950", "testMission shooter",
                    "waitMsec 2000", "testMission shooter", "testMission defender"]
    if args.doorframe:
        label = "kejim-doorframe"
        config = profile / "jkx/configs" / (label + ".cfg")
        commands = ["developer 1", "devmap jk2/kejim_post", "waitMsec 3000", "god", "notarget", "killMonsters",
                    """script '$q3_door_414.lock(0)'""", """script '$q3_door_414.open()'""",
                    "setviewpos 1151 -555 -579 12 -62 0"]
        lanes = [("1229 -845 -636", "1208 -490 -640"), ("1168 -845 -636", "1168 -490 -640"),
                 ("1232 -548 -636", "1232 -815 -640")]
        for index, (start, end) in enumerate(lanes):
            actor = f"runner{index}"
            commands.extend([f'spawn stormtrooper name {actor} origin "{start}"',
                             f'spawn func_static name marker navgoal_name dest navgoal_radius 16 solid 0 origin "{end}"',
                             "waitMsec 350", f"ai_debugActions {actor}", f"""script '${actor}.jkxStartNavGoal("dest")'"""])
            for second in range(12):
                commands.extend(["waitMsec 1000", f"testMission {actor}"])
                if (second, index) in ((4, 0), (1, 2)):
                    commands.append(f'screenshot "screenshots/doorframe-crossing-{index}.png"')
            commands.extend([f"remove {actor}", "remove marker", "waitMsec 100"])
    if args.ceiling_turret:
        label = "kejim-ceiling-turret"
        config = profile / "jkx/configs" / (label + ".cfg")
        gun = "q3_ceiling_turret_925"
        commands = ["developer 1", "g_skill 1", "devmap jk2/kejim_post", "god", "waitMsec 4000",
                    "listEntities *ceiling_turret*", f"ai_debugActions {gun}", "setviewpos 3400 550 -520 210", "waitMsec 4800",
                    f"openq4_testInput 300 aim {gun}", "waitMsec 400", f"listSpawnArgs {gun}",
                    'screenshot "screenshots/ceiling-turret-firing.png"', f"trigger {gun}", "waitMsec 800",
                    f"listSpawnArgs {gun}", "waitMsec 850", f"listSpawnArgs {gun}", f"trigger {gun}",
                    "waitMsec 3300", f"listSpawnArgs {gun}", f"damage {gun} 1 demp2_damage",
                    f"testMission {gun}", "waitMsec 450", f"listSpawnArgs {gun}",
                    "saveGame CeilingTurretFixture", "waitMsec 200", "loadGame CeilingTurretFixture",
                    "waitMsec 2000", f"listSpawnArgs {gun}", f"testMission {gun}", f"damage {gun} 1 demp2_pulse_damage",
                    "waitMsec 100", f"testMission {gun}", 'screenshot "screenshots/ceiling-turret-destroyed.png"',
                    "waitMsec 1800", 'screenshot "screenshots/ceiling-turret-wreck.png"',
                    "setviewpos 2700 -1190 -556 21 27 0",
                    'spawn ceiling_turret name notice origin "2870 -1120 -625" turret_start_off 1 turret_radius 1 source_targetname on_acquire',
                    'spawn ceiling_turret name death_relay origin "2920 -1120 -625" turret_start_off 1 turret_radius 1 source_targetname on_destroy',
                    'spawn ceiling_turret name floor_mount origin "2750 -1120 -639" rotation "1 0 0 0 -1 0 0 0 -1" '
                    'turret_invert_pitch 0 source_target2 on_acquire source_target on_destroy',
                    "ai_debugActions floor_mount", "waitMsec 6000", "listSpawnArgs floor_mount",
                    "setviewpos 3400 550 -520 210", "waitMsec 3200", "listSpawnArgs floor_mount",
                    'spawn ceiling_turret name near_witness origin "2770 -1120 -625" turret_start_off 1',
                    'spawn ceiling_turret name far_witness origin "2800 -1120 -625" turret_start_off 1',
                    "waitMsec 100", "damage floor_mount 1000", "waitMsec 100", "testMission near_witness",
                    "testMission far_witness", "echo TURRET_RECEIVERS", "listSpawnArgs notice",
                    "listSpawnArgs death_relay", "echo END_RECEIVERS"]
        for source, position in ((275, "292 228 -456"), (924, "604 228 -456"),
                                 (926, "3680 572 -520"), (927, "4364 1428 -520"),
                                 (928, "4068 1364 -520")):
            commands.extend([f"ai_debugActions q3_ceiling_turret_{source}", f"setviewpos {position} 180",
                             "waitMsec 3200", f"listSpawnArgs q3_ceiling_turret_{source}"])
        commands.extend(["g_skill 0", "devmap jk2/kejim_post", "waitMsec 800",
                         "echo TURRET_EASY", "listEntities *ceiling_turret*", "echo END_EASY"])
    if args.probe:
        label = "kejim-imperial-probe"
        config = profile / "jkx/configs" / (label + ".cfg")
        commands = ["developer 1", "g_skill 1", "devmap jk2/kejim_post", "god", "waitMsec 4000",
                    "setviewpos 2700 -1190 -556 21 27 0", "waitMsec 500",
                    'spawn probe name sight_probe origin "2750 -1120 -614" angle 0',
                    "ai_debugActions sight_probe", "waitMsec 700", "testMission sight_probe",
                    "setviewpos 2910 -1120 -570 180", "testMission player1", "waitMsec 12000",
                    "testMission sight_probe", "remove sight_probe",
                    "ai_debugActions *", "setviewpos -56 3008 -494 180", "waitMsec 800",
                    "testMission q3_mover_208", "setviewpos -1024 2624 -661 90", "waitMsec 5400", "testMission q3_mover_208",
                    "waitMsec 6500", "testMission q3_mover_208",
                    "listEntities *spawner*actor*", "testMission q3_combat_actor_spawner_399_actor",
                    "testMission q3_combat_actor_spawner_600_actor", "testMission q3_combat_actor_spawner_601_actor",
                    "setviewpos -908 2404 -630 180", "openq4_testInput 450 forward 127 up 127", "waitMsec 500",
                    "openq4_testInput 240 aimEye q3_combat_actor_spawner_601_actor attack", "waitMsec 1200",
                    "testMission player1", "openq4_testInput 400 aimEye q3_combat_actor_spawner_601_actor",
                    "waitMsec 400", 'screenshot "screenshots/probe-radar.png"']
        commands.extend(["g_skill 0", "waitMsec 3500",
                         "g_skill 2", "waitMsec 3500", "g_skill 1",
                         "notarget", "setviewpos 2700 -1190 -556 21 27 0",
                         'spawn probe name low origin "2750 -1120 -613" look_for_enemies 0',
                         "ai_debugActions low", "openq4_testInput 250 aimEye low", "waitMsec 250",
                         'screenshot "screenshots/probe-hover.png"', "damage low 1 demp2_pulse_damage", "testMission low",
                         "damage low 1 demp2_damage", "waitMsec 300", 'screenshot "screenshots/probe-explosion.png"',
                         "waitMsec 1500", "testMission low",
                         'spawn probe name high origin "2750 -1120 -410" look_for_enemies 0',
                         "ai_debugActions high", "waitMsec 100", "damage high 1 demp2_pulse_damage", "testMission high",
                         "saveGame ProbeImpactFixture", "waitMsec 180", "loadGame ProbeImpactFixture", "waitMsec 50",
                         "ai_debugActions high", "listSpawnArgs high", "testMission high", "waitMsec 4500", "testMission high"])
        patrol = "q3_combat_actor_spawner_1534_actor"
        commands.extend(["setviewpos -400 2600 -236 180", "ai_debugActions *", "trigger q3_combat_actor_spawner_1534",
                         "waitMsec 850", "saveGame ProbePatrolFixture", "waitMsec 100"])
        for gait in ("RUNNING", "WALKING"):
            commands.extend(["loadGame ProbePatrolFixture", "waitMsec 100",
                             f"""script '${patrol}.jkxSetActor("SET_{gait}", 1)'""",
                             f"echo PROBE_GAIT_{gait}", f"testMission {patrol}", "waitMsec 1600",
                             f"testMission {patrol}", "echo END_PROBE_GAIT"])
        commands.extend(["loadGame ProbePatrolFixture", "waitMsec 8100", "setviewpos 16 2100 -216 270", "testMission q3_combat_actor_spawner_1534_actor",
                         "openq4_testInput 250 aimEye q3_combat_actor_spawner_1534_actor", "waitMsec 250",
                         'screenshot "screenshots/probe-patrol.png"', "ai_debugActions q3_combat_actor_spawner_1534_actor",
                         "notarget", "waitMsec 10000", "testMission q3_combat_actor_spawner_1534_actor"])
    if args.mouse_base:
        label = "kejim-base-mouse"
        config = profile / "jkx/configs" / (label + ".cfg")
        sample = """script '$player1.jkxAffect("mouse", "sampleBaseMouse", "mouse fixture")'"""
        commands = ["developer 1", "devmap jk2/kejim_base", "god", "waitMsec 9000",
                    "testMission call loadMouseProbe script/test_base_mouse.script", "listEntities *mouse*",
                    "setviewpos -4180 -1660 -111 180", "waitMsec 300", "testMission player1",
                    sample, "waitMsec 100", "openq4_testInput 180 use", "waitMsec 1000",
                    "openq4_testInput 400 forward 127", "waitMsec 450", sample, "waitMsec 100",
                    "testMission player1", "openq4_testInput 150 up 127", "waitMsec 800",
                    """script '$player1.jkxKill("mouse", "base mouse test")'""", "waitMsec 1800",
                    "listEntities *mouse*", sample, "waitMsec 100",
                    "openq4_testInput 200 use", "waitMsec 1000", "openq4_testInput 300 forward 127",
                    "waitMsec 350", sample, "waitMsec 100", "getviewpos"]
    if args.mouse:
        label = "kejim-mouse"
        config = profile / "jkx/configs" / (label + ".cfg")
        commands = ["developer 1", "g_skill 1", "devmap jk2/kejim_post", "god", "waitMsec 8000",
                    "setviewpos 2710 -836 -760 90", "waitMsec 300", "ai_debugActions *",
                    "openq4_testInput 1500 forward 127 run", "waitMsec 1700", "openq4_testInput 0",
                    "listEntities *mouse*", "saveGame MousePatrolFixture", "waitMsec 300", "loadGame MousePatrolFixture",
                    "waitMsec 100", "ai_debugActions *", "waitMsec 9000", "setviewpos 2700 -1190 -556 21 27 0",
                    'spawn mouse_droid name scout source_targetname scout health 200 origin "2750 -1120 -640" angle 0',
                    "ai_debugActions scout", "waitMsec 300", "testMission scout",
                    "echo STEP_CONTACT", "setviewpos 2750 -1120 -546 0", "waitMsec 500", "testMission scout", "echo END_STEP",
                    "setviewpos 2700 -1190 -556 21 27 0", "damage scout 1", "waitMsec 200", "testMission scout",
                    "damage scout 1 demp2_damage", "waitMsec 100", "echo SHOCK_STARTED", "listSpawnArgs scout", "testMission scout",
                    "saveGame MouseShockFixture", "waitMsec 300", "loadGame MouseShockFixture", "waitMsec 100",
                    "echo SHOCK_RESTORED", "listSpawnArgs scout", "waitMsec 3200", "echo SHOCK_ENDED", "listSpawnArgs scout",
                    "echo END_SHOCK", "damage scout 1 demp2_pulse_damage", "waitMsec 150", "testMission scout",
                    """script 'sys.println("MOUSE_CAMERA " + $player1.jkxSetViewEntity("scout"))'""", "waitMsec 200",
                    "echo REMOTE_STRAFE", "testMission scout", "openq4_testInput 250 right 127", "waitMsec 300",
                    "testMission scout", "echo END_STRAFE", "damage scout 10000", "waitMsec 1000", "testMission player1",
                    "openq4_testInput 250 forward 127", "waitMsec 350", "testMission player1", "waitMsec 1500",
                    "testMission scout", "setviewpos 2700 -1190 -556 21 27 0",
                    "testMission call setupMouseSpawner script/test_mouse_spawner.script",
                    'spawn mouse_spawner name fixture source_targetname nextmouse mouse_alias fixturemouse '
                    'spawn_function spawnedMouse origin "2750 -1120 -640" angle 0',
                    "trigger fixture", "waitMsec 400", "trigger fixture", "waitMsec 300",
                    "openq4_testInput 200 aimEye firstMouse", "waitMsec 250",
                    'screenshot "screenshots/mouse-alive.png"', "damage firstMouse 10000", "waitMsec 2200", "testMission firstMouse",
                    "testMission nextMouse", "remove fixture", "waitMsec 100",
                    "openq4_testInput 150 aimEye nextMouse attack", "waitMsec 480",
                    'screenshot "screenshots/mouse-destruction.png"', "waitMsec 2200", "testMission nextMouse",
                    'spawn mouse_droid name quietMouse health 200 origin "2750 -1120 -640" angle 90',
                    "ai_debugActions quietMouse", "waitMsec 300", "damage quietMouse 1 damage_baton", "waitMsec 180",
                    "testMission quietMouse"]
    if args.gonk_death:
        label = "kejim-gonk-death"
        config = profile / "jkx/configs" / (label + ".cfg")
        actor = "q3_combat_actor_spawner_200_actor"
        commands = ["g_skill 1", "devmap jk2/kejim_post", "god", "waitMsec 15000",
                    "setviewpos 2700 -1190 -556 21 27 0", "trigger q3_combat_actor_spawner_200",
                    "waitMsec 250", f"damage {actor} 10000", "waitMsec 200",
                    'screenshot "screenshots/gonk-destruction.png"', "waitMsec 1800", "testMission " + actor]
    if args.gonk_callbacks:
        label = "kejim-gonk-callbacks"
        config = profile / "jkx/configs" / (label + ".cfg")
        actor = "q3_combat_actor_spawner_200_actor"
        commands = ["g_skill 1", "devmap jk2/kejim_post", "god", "waitMsec 15000",
                    "setviewpos 2700 -1190 -556 21 27 0",
                    """script '$q3_combat_actor_spawner_200.setKey("fleescript", "fleeGonk")'""",
                    "trigger q3_combat_actor_spawner_200",
                    "waitMsec 250", "testMission call installGonkCallbacks script/test_gonk.script",
                    "wait 2", f"""script '${actor}.activate($player1)'""", "waitMsec 100",
                    f"damage {actor} 1", "waitMsec 100", f"testMission {actor}",
                    f"damage {actor} 1 damage_force_lightning", "waitMsec 200",
                    "echo SHOCK_ACTIVE", f"listSpawnArgs {actor}",
                    'screenshot "screenshots/gonk-shocked.png"', "waitMsec 4100",
                    "echo SHOCK_EXPIRED", f"listSpawnArgs {actor}", "echo END_SHOCK",
                    f"openq4_testInput 200 aimEye {actor} attack", "waitMsec 275",
                    f"""script 'sys.println("GONK_HIT_BY_PLAYER " + (${actor}.getEnemy() == $player1))'""",
                    "echo BLASTER_IMPACT", f"listSpawnArgs {actor}", "waitMsec 650",
                    "echo BLASTER_EXPIRED", f"listSpawnArgs {actor}", "echo END_IMPACT",
                    f"ai_debugActions {actor}", "echo AFTER_ATTACK_USE", f"""script '${actor}.setKey("actor_use_function", "")'""",
                    """script '$player1.setKey("battery_charge", "2400")'""",
                    f"""script '${actor}.activate($player1)'""", "waitMsec 200", "echo END_ATTACK_USE",
                    """script '$player1.setKey("force_grip_level", "2")'""",
                    """script '$player1.setKey("force_mindtrick_level", "2")'""",
                    """script '$player1.setKey("force_lightning_level", "3")'""",
                    """script '$player1.setKey("forcePower", "100")'""",
                    f"openq4_testInput 400 forcegrip aimEye {actor}", "waitMsec 100",
                    "echo GRIP_ATTEMPT", f"listSpawnArgs {actor}", "waitMsec 450",
                    f"openq4_testInput 100 impulse 58 aimEye {actor}", "waitMsec 150",
                    "echo TRICK_ATTEMPT", f"listSpawnArgs {actor}",
                    f"openq4_testInput 300 forcelightning aimEye {actor}", "waitMsec 450",
                    "echo LIGHTNING_ATTEMPT", f"listSpawnArgs {actor}", "echo END_FORCE",
                    'spawn light name indicator source_targetname hurt_light origin "2750 -1120 -630" start_off 1',
                    f"""script '${actor}.setKey("paintarget", "hurt_light")'""",
                    f"""script '${actor}.setHealth(30)'""", f"damage {actor} 1",
                    "waitMsec 100", "testMission indicator", f"""script '${actor}.setKey("fleescript", "")'""",
                    f"damage {actor} 1", "waitMsec 100", "testMission indicator"]
    if args.gonk_control:
        label = "kejim-gonk-control"
        config = profile / "jkx/configs" / (label + ".cfg")
        commands = ["devmap jk2/kejim_post", "god", "waitMsec 15000", "setviewpos 2700 -1190 -556 21 27 0",
                    'spawn gonk name scout source_targetname test_droid origin "2750 -1120 -640" angle 0',
                    "waitMsec 300", "testMission call driveGonk script/test_gonk_control.script", "waitMsec 200",
                    "saveGame GonkControlFixture", "waitMsec 500", "loadGame GonkControlFixture", "waitMsec 200",
                    'screenshot "screenshots/gonk-remote-view.png"',
                    "testMission scout", "testMission player1", "openq4_testInput 600 right 127",
                    "waitMsec 650", "testMission scout", "openq4_testInput 600 forward 127",
                    "waitMsec 500", "testMission scout", "waitMsec 150", "openq4_testInput 600 back 127",
                    "waitMsec 500", "testMission scout", "waitMsec 150", "testMission scout", "testMission player1",
                    "openq4_testInput 100 jump", "waitMsec 650",
                    "openq4_testInput 500 forward 127", "waitMsec 550", "testMission player1", "testMission scout",
                    "remove scout", 'spawn mouse_droid name mouseprobe source_script_targetname mousedrive origin "2750 -1120 -640"',
                    "waitMsec 200", """script '$player1.jkxSetViewEntity("mousedrive")'""", "waitMsec 100",
                    "testMission mouseprobe", "openq4_testInput 500 forward 127", "waitMsec 550", "testMission mouseprobe",
                    """script '$player1.jkxSetViewEntity("NULL")'""", "remove mouseprobe",
                    "trigger q3_combat_actor_spawner_200", "waitMsec 300"]
        patroller = "q3_combat_actor_spawner_200_actor"
        commands += [f"""script '${patroller}.setKey("source_targetname", "patrolview")'""",
                     """script '$player1.jkxSetViewEntity("patrolview")'""", "waitMsec 200",
                     "testMission " + patroller, "waitMsec 1000", "testMission " + patroller,
                     """script '$player1.jkxSetViewEntity("NULL")'""", "waitMsec 1000", "testMission " + patroller]
    if args.gonk_contact:
        label = "kejim-gonk-contact"
        config = profile / "jkx/configs" / (label + ".cfg")
        commands = ["devmap jk2/kejim_post", "god", "waitMsec 15000", "setviewpos 2700 -1190 -556 21 27 0"]
        for skill in range(3):
            commands += [f"g_skill {skill}", f'spawn gonk name reserve{skill} origin "2750 -1120 -640"',
                         "waitMsec 100", f"""script 'sys.println("GONK_RESERVE " + $reserve{skill}.getKey("battery_charge"))'""",
                         f"remove reserve{skill}", "waitMsec 100"]
        commands += ["g_skill 1", 'spawn item_e11 name rifle origin "2750 -1120 -635" npcDropTime 0',
                     'spawn gonk name scout origin "2750 -1120 -640" weapon_none 1 health 5000',
                     """script '$scout.setNamedEnemy("kyle")'""", "waitMsec 3500", "testMission rifle",
                     """script 'sys.println("GONK_UNARMED " + $scout.getKey("weapon_none"))'""",
                     "give all", "testWeaponScope weapon_saber", "setviewpos 2716 -1120 -563 28 0 0",
                     "waitMsec 1200", "d_saberBattleLog 1", "openq4_testInput 1400 attack aim scout",
                     "waitMsec 1700", "testMission scout"]
    config.write_text("\n".join(commands + ["waitMsec 100", ""]), encoding="ascii")
    (profile / (label + "-process.log")).unlink(missing_ok=True)
    client = runtime / ("jkx.exe" if os.name == "nt" else "openQ4-client_x64")
    with ExitStack() as cleanup:
        if args.mouse_base:
            overlay = profile / "jkx/script/test_base_mouse.script"
            with overlay.open("x", encoding="ascii") as output:
                cleanup.callback(overlay.unlink)
                output.write("""
void loadMouseProbe() {}
void sampleBaseMouse(entity actor) {
    sys.println("BASE_MOUSE " + actor.getName() + " pos=" + actor.getOrigin() + " walk="
                + actor.getFloatKey("script_walk_speed") + " run=" + actor.getFloatKey("script_run_speed"));
}
""")
        if args.mouse:
            overlay = profile / "jkx/script/test_mouse_spawner.script"
            with overlay.open("x", encoding="ascii") as output:
                cleanup.callback(overlay.unlink)
                output.write("""
float mouseSpawns;
void setupMouseSpawner() { mouseSpawns = 0; }
void spawnedMouse(entity actor) {
    mouseSpawns++;
    if (mouseSpawns == 1) { actor.setName("firstMouse"); }
    else { actor.setName("nextMouse"); }
    sys.println("MOUSE_BORN " + mouseSpawns);
}
""")
        if args.gonk_control:
            overlay = profile / "jkx/script/test_gonk_control.script"
            overlay.parent.mkdir(parents=True, exist_ok=True)
            with overlay.open("x", encoding="ascii") as output:
                cleanup.callback(overlay.unlink)
                output.write('void driveGonk() { $player1.jkxSetViewEntity("test_droid"); }\n')
        if args.gonk_callbacks:
            overlay = profile / "jkx/script/test_gonk.script"
            overlay.parent.mkdir(parents=True, exist_ok=True)
            with overlay.open("x", encoding="ascii") as output:
                cleanup.callback(overlay.unlink)
                output.write("""
void usedGonk(entity actor) { sys.println("GONK_CALLBACK use " + actor.getName()); }
void hurtGonk(entity actor) { sys.println("GONK_CALLBACK pain " + actor.getName()); }
void fleeGonk(entity actor) { sys.println("GONK_CALLBACK flee " + actor.getName()); }
void installGonkCallbacks() {
    entity actor = sys.getEntity("q3_combat_actor_spawner_200_actor");
    actor.setKey("actor_use_function", "usedGonk");
    actor.setKey("actor_pain_function", "hurtGonk");
}
""")
        if args.escort_shot:
            overlay = profile / "jkx/script/test_follow_turn.script"
            overlay.parent.mkdir(parents=True, exist_ok=True)
            with overlay.open("xb") as output:
                cleanup.callback(overlay.unlink)
                output.write(b'''
scriptEvent void attack(string attackName, string jointName);
void fireOnTurn() {
    entity shooter = sys.getEntity("shooter");
    entity target = sys.getEntity("defender");
    shooter.setKey("no_ranged_fire", "1");
    sys.wait(1.4);
    float decision = shooter.getFloatKey("followAimChanged");
    target.setOrigin(target.getOrigin() + '0 -128 0');
    while (decision == shooter.getFloatKey("followAimChanged")) {
        sys.waitFrame();
    }
    shooter.setKey("no_ranged_fire", "0");
    shooter.attack("disruptor", "rhand");
}
''')
        if args.jump_order == "raised":
            script_path = Path("script/test_raised_jump.script")
            overlay = profile / "jkx" / script_path
            overlay.parent.mkdir(parents=True, exist_ok=True)
            with overlay.open("xb") as output:
                cleanup.callback(overlay.unlink)
                output.write(b'''
void startRaisedJump() {
    entity actor = sys.getEntity("jumper");
    actor.jkxSetActor("SET_BEHAVIOR_STATE", 8);
    actor.jkxStartNavGoal("ledge");
}
''')
        log = native_run(client, runtime, args.q4.resolve(), profile,
                         ROOT / ".tmp/jkx/runtime-cache", label,
                         ["+set", "com_showFPS", "1", "+set", "com_showLightCount", "1",
                          "+set", "com_skipLoadingContinue", "1", "+set", "com_loadingContinueAutoAdvance", "1",
                          "+set", "r_mode", "-1", "+set", "r_windowWidth", "1920", "+set", "r_windowHeight", "1080",
                          "+set", "d_ai", "3", "+set", "d_weapon", "2",
                          "+exec", "configs/" + config.name], 340 if args.lost_enemy or args.exterior_alarm_generator else 180,
                         visible=True, render_api=os.environ.get("JKX_TEST_RENDER_API", "vulkan" if args.escort else "gl"))
    if args.escort_protection:
        protected, marker, released = log.partition("\nRELEASED")
        if args.academy_escort and "name=escort mission=jk2 effective=jk3" not in protected:
            raise RuntimeError("Missing Academy follower")
        shots = "WEAPON_SHOT actor=escort "
        print("Escort shots during protection and after release", protected.count(shots), released.count(shots))
        if not marker or "PROTECTED_TARGET 1" not in protected or shots in protected or shots not in released:
            raise RuntimeError("Follower failed protection or resumed-fire check")
        return
    if args.academy_orders:
        search, _, rest = log.partition("\nSTART_WANDER")
        wander, _, flee = rest.partition("\nSTART_FLEE")
        if "testMissionTitle: name=scout mission=jk2 effective=jk3" not in search:
            raise RuntimeError("Missing Academy actor")
        if "NPC_WAYPOINT_BRANCH actor=scout" not in search or "NPC_WAYPOINT_WAIT actor=scout" not in search:
            raise RuntimeError("No search hold or branch")
        saved, _, loaded = re.sub(r"\^[0-9]", "", search).split("\nSEARCH_SAVE", 1)[1].partition("\nSEARCH_LOAD")

        def search_state(section):
            return dict(re.findall(r'^"(behavior|searchHome|searchGoal|searchUntil)"\s+"([^"]+)"', section, re.M))

        state = search_state(saved)
        if ("Game Map Init SaveGame" not in saved or state.get("behavior") != "bs_search" or len(state) != 4
                or int(state["searchUntil"]) <= 0 or state != search_state(loaded.split("\nSEARCH_CONTINUE")[0])):
            raise RuntimeError(f"Academy search reload mismatch {state} {search_state(loaded)}")
        print("Restored", state)
        for name, section in (("search", search), ("wander", wander), ("flee", flee)):
            samples = re.findall(r"testMission: name=scout health=[1-9]\d* .*?origin=\(([^)]+)\)", section)
            print(name, len(set(samples)), "distinct positions")
            if len(set(samples)) < 2:
                raise RuntimeError(f"No {name} movement observed")
        if ("NPC_FLEE actor=scout threat=danger recent=1 evade=1 moving=1" not in flee
                or float(samples[1].split()[0]) > float(samples[0].split()[0])
                or min(float(sample.split()[0]) for sample in samples[:11]) >= 210):
            raise RuntimeError("No retreat away from nearby threat")
        retries = re.findall(r"NPC_ESCAPE actor=scout retry=1 point=(\S+) pass=(\d+) distance=([\d.]+)", flee)
        if not retries or any(point != "none" and (stage != "0" or float(distance) > 512)
                              for point, stage, distance in retries):
            raise RuntimeError(f"Invalid cover re-evaluation {retries}")
        if "ORDER_EXIT bs_wait" not in flee:
            raise RuntimeError("Flee order failed to release")
        return
    if args.mixed_escort:
        def origin(name):
            samples = re.findall(rf"testMission: name={name} .*? origin=\(([^)]+)\)", log)
            if not samples:
                raise RuntimeError(f"No origin for {name}")
            return tuple(map(float, samples[-1].split()))
        for name, title in (("outcast", "jk2"), ("academy", "jk3")):
            if f"testMissionTitle: name={name} mission=jk2 effective={title}" not in log:
                raise RuntimeError(f"Incorrect effective title for {name}")
        jan = math.dist(origin("player1"), origin("outcast"))
        rosh = math.dist(origin("player1"), origin("academy"))
        print(f"Mixed escort spacing from 56 units, Jan {jan:.1f}, Rosh {rosh:.1f}")
        if not (48 <= jan < 65 <= rosh <= 110):
            raise RuntimeError("Followers did not settle in their separate retail ranges")
        return
    if args.shuttle_escort:
        def final_origin(actor):
            matches = re.findall(rf"testMission: name={actor} health=(-?\d+) .*?origin=\(([^)]+)\)", log)
            if not matches or int(matches[-1][0]) <= 0:
                raise RuntimeError(f"Missing live actor {actor} at the officer encounter")
            return tuple(map(float, matches[-1][1].split()))

        if "goal=player1" not in "\n".join(re.findall(r"testMissionAI: name=q3_jan_347 .*", log)):
            raise RuntimeError("Jan never received Kyle as her movement goal")
        distance = math.dist(final_origin("player1"), final_origin("q3_jan_347"))
        if distance > 200:
            raise RuntimeError(f"Jan ended {distance:.1f} units from Kyle, outside her authored follow distance")
        print(f"Jan rounded the shuttle crates and finished {distance:.1f} units from Kyle.")
        return
    if args.scout_stop:
        blocked, opened = log.split("\nOPEN_FIRING_LANE", 1)
        if not re.search(r"testMissionAI: name=shooter .*goal=defender ", blocked) or "ST_SCOUT_STOP actor=" in blocked:
            raise RuntimeError("The obscured target did not produce a continuing scout chase")
        stopped = re.search(r"ST_SCOUT_STOP actor=shooter reason=clear-shot distance=([0-9.]+)", opened)
        if not stopped or float(stopped[1]) <= 100 or opened.count("testMissionAI: name=shooter status=0") < 2:
            raise RuntimeError("The scout failed to hold a clear firing position outside 100 units")
        if not re.search(r"WEAPON_SHOT actor=shooter ", opened):
            raise RuntimeError("The stopped scout never fired")
        print(f"Scout stopped at {stopped[1]} units and fired from the recovered lane.")
        return
    if args.doorframe:
        failures = []
        for index, (_, end) in enumerate(lanes):
            samples = re.findall(rf"testMission: name=runner{index} [^\n]*?origin=\(([^)]+)\)", log)
            positions = [tuple(map(float, sample.split())) for sample in samples]
            target = tuple(map(float, end.split()))
            if not positions or math.dist(positions[-1], target) > 16:
                failures.append(f"lane {index} missed its goal: {samples[-1:]}")
            # One-second samples at each lip and through the opening. Arrival
            # alone missed the pause against the jamb in capture 120.
            for before, after in zip(positions, positions[1:]):
                if -710 <= before[1] <= -586 and abs(after[1] - before[1]) < 1:
                    failures.append(f"lane {index} stalled from {before} to {after}")
                    break
            print(f"Doorframe lane {index} final position: {samples[-1:]}")
        if failures:
            raise RuntimeError("; ".join(failures))
        return
    if args.ceiling_turret:
        for source in (275, 924, 925, 926, 927, 928):
            if not re.search(rf"TURRET_SHOT t=\d+ actor=q3_ceiling_turret_{source}\b", log):
                raise RuntimeError(f"No observed shot from authored ceiling turret {source}")
        shots = [int(n) for n in re.findall(r'"turret_shots"\s+(?:\^\d)?"(\d+)"', log)]
        if len(shots) < 4 or not (0 < shots[0] <= shots[1] == shots[2] < shots[3]):
            raise RuntimeError(f"Turret failed fire, shutdown or restart: {shots}")
        if len(shots) < 6 or shots[4] != shots[3] or shots[5] <= shots[4]:
            raise RuntimeError(f"DEMP shutdown or restored fire failed: {shots}")
        health = re.findall(r"testMission: name=q3_ceiling_turret_925 health=(\d+)", log)
        if health[:3] != ["10", "10", "0"]:
            raise RuntimeError(f"Expected primary DEMP hit, restore and lethal pulse: {health}")
        acquired = re.search(r"TURRET_ACQUIRE t=(\d+) actor=q3_ceiling_turret_925 target=player1 ready=(\d+)", log)
        first = re.search(r"TURRET_SHOT t=(\d+) actor=q3_ceiling_turret_925", log)
        if not acquired or not first or int(acquired[2]) - int(acquired[1]) != 1400 or int(first[1]) <= int(acquired[2]):
            raise RuntimeError("Authored turret failed the acquisition windup")
        directions = re.findall(r"TURRET_SHOT t=\d+ actor=floor_mount direction=[-\d.]+ [-\d.]+ ([-\d.]+)", log)
        if not directions or max(map(float, directions)) <= 0 or "actor=floor_mount target=player1" not in log:
            raise RuntimeError("Floor mount failed to fire upward at the player")
        if not re.search(r"TURRET_LOST t=\d+ actor=floor_mount target=player1", log):
            raise RuntimeError("Floor mount retained the target after it left the room")
        near = re.search(r"testMission: name=near_witness health=(\d+)", log)
        if not near or not 90 <= int(near[1]) < 100 or "name=far_witness health=100" not in log:
            raise RuntimeError("Turret explosion failed the near and far splash controls")
        receivers = log.split("TURRET_RECEIVERS", 1)[1].split("END_RECEIVERS", 1)[0]
        if re.findall(r'"turret_enabled"\s+(?:\^\d)?"(\d+)"', receivers) != ["1", "1"]:
            raise RuntimeError("Authored acquisition and destruction targets failed")
        easy = log.split("TURRET_EASY", 1)[1].split("END_EASY", 1)[0]
        if set(re.findall(r"q3_ceiling_turret_(\d+)", easy)) != {"924", "925", "928"}:
            raise RuntimeError(f"Incorrect easy turret roster: {easy}")
        if re.search(r"WARNING:.*file (?:effects/turret_(?:explosion|pain)|materials/ceiling_turret)", log):
            raise RuntimeError("Turret effect or material failed to parse")
        print(f"Section 1 ceiling turret shot counts across use cycles: {shots[:4]}")
        return
    if args.probe:
        before, after = log.split("testMission: name=sight_probe", 1)
        if "actor=sight_probe target=player1" in before:
            raise RuntimeError("Probe noticed the player behind it")
        sight = re.search(r"ST_NOTICE t=(\d+) actor=sight_probe target=player1 attackDelay=(\d+)", after)
        shot = re.search(r"PROBE_SHOT actor=sight_probe skill=1 target=player1 time=(\d+)", after)
        if not sight or not shot or int(shot[1]) < int(sight[1]) + int(sight[2]):
            raise RuntimeError("Silent approach failed to produce visual acquisition and delayed probe fire")
        for key, value in {"fov": 240, "vfov": 44, "walkSpeed": 50, "runSpeed": 150, "fly_bob_strength": 0}.items():
            if not re.search(rf'"{key}"\s+(?:\^\d)?"{value}"', log):
                raise RuntimeError(f"Staged probe definition has the wrong {key}")
        for source in (399, 600, 601):
            if not re.search(rf"testMission: name=q3_combat_actor_spawner_{source}_actor health=[1-9]", log):
                raise RuntimeError(f"Radar source {source} failed to spawn")
        if "PROBE_STRAFE actor=q3_combat_actor_spawner_" not in log:
            raise RuntimeError("No radar probe attempted a strafe")
        lift = re.findall(r"testMission: name=q3_mover_208 .*?origin=\(([^)]+)\)", log)
        if len(lift) != 3 or lift[0] != lift[2] or lift[0] == lift[1]:
            raise RuntimeError(f"Probe lift failed its up/down sequence: {lift}")
        for skill in range(3):
            if not re.search(rf"PROBE_SHOT actor=q3_combat_actor_spawner_(399|600|601)_actor skill={skill} target=player1", log):
                raise RuntimeError(f"Radar probe did not fire at skill {skill}")
        for expected in ('effects/jk2/probe_explosion.fx', "actor=low health=175 primary=0 pulse=1", "actor=low health=100 primary=1 pulse=0",
                         "actor=high health=175 primary=0 pulse=1 ground=1.000 drop=1", 'shockedUntil',
                         "testMission: missing=low", "testMission: missing=high"):
            if expected not in log:
                raise RuntimeError(f"Missing probe impact or restoration evidence: {expected}")
        for actor in ("low", "high"):
            if log.count("PROBE_DEATH actor=" + actor + "\n") != 1:
                raise RuntimeError(f"Unexpected death count for {actor}")
        travel = {}
        for gait in ("RUNNING", "WALKING"):
            samples = log.split("PROBE_GAIT_" + gait, 1)[1].split("END_PROBE_GAIT", 1)[0]
            positions = re.findall(r"testMission: name=q3_combat_actor_spawner_1534_actor .*?origin=\(([^)]+)\)", samples)
            if len(positions) != 2:
                raise RuntimeError(f"Missing probe {gait} samples: {positions}")
            travel[gait] = math.dist(*(tuple(map(float, point.split())) for point in positions))
        if not 0 < travel["WALKING"] < travel["RUNNING"]:
            raise RuntimeError(f"Probe did not honor patrol gait: {travel}")
        print("Probe displacement over 1.6s from the same saved patrol:", travel)
        if "goal=q3_navgoal_1535" not in log or "NPC_NAV_REACHED actor=q3_combat_actor_spawner_1534_actor goal=probe_patrol2" not in log:
            raise RuntimeError("The authored two-leg probe patrol failed")
        if "missing 'run' animation on 'q3_combat_actor_spawner_1534_actor'" in log:
            raise RuntimeError("The probe patrol is missing its flight cycle")
        print("Radar combat, lift, both patrol legs, low and high DEMP2, and restored death passed")
        return
    if args.mouse_base:
        rows = re.findall(r"^BASE_MOUSE (\S+) pos=(.*?) walk=(\d+) run=(\d+)", log, re.M)
        print("Base mouse samples:", rows)
        if len(rows) != 4:
            raise RuntimeError("Missing authored mouse sample")
        coords = [tuple(map(float, re.findall(r"-?\d+(?:\.\d+)?", row[1]))) for row in rows]
        if (rows[0][0] != rows[1][0] or rows[2][0] != rows[3][0] or rows[0][0] == rows[2][0]
                or any(row[2:] != ("180", "300") for row in rows)
                or min(math.dist(*coords[:2]), math.dist(*coords[2:])) < 5):
            raise RuntimeError("Base mouse did not drive or respawn through its authored scripts")
        return
    if args.mouse:
        for goal in ("mouse_secret1", "mouse_secret2"):
            if not re.search(r"NPC_NAV_REACHED actor=jkxMouseDroid_\w+ goal=" + goal, log):
                raise RuntimeError("Mouse did not reach " + goal)
        health = re.findall(r"testMission: name=scout health=(\d+)", log)
        if health != ["200", "200", "199", "169", "139", "139", "139"] or "testMission: missing=scout" not in log:
            raise RuntimeError(f"Unexpected mouse health or death: {health}")
        if ("DROID_PATROL_SOUND actor=jkxMouseDroid_" not in log or "MOUSE_MOTOR actor=jkxMouseDroid_" not in log
                or "state=backing" not in log
                or log.count("state=spin") < 2 or log.count('"shockedUntil"') < 2
                or "shockedUntil" in log.rsplit("SHOCK_ENDED", 1)[1].split("END_SHOCK", 1)[0]):
            raise RuntimeError("Missing mouse patrol sound, pain reaction or restored shock deadline")
        stepping = log.rsplit("STEP_CONTACT", 1)[1].split("END_STEP", 1)[0]
        if ("MOUSE_PAIN actor=quietMouse source=1 chance=0.00000 event=0" not in log
                or "MOUSE_REACTION actor=quietMouse state=backing path=0.00 desired=95.00" not in log
                or "testMission: name=quietMouse health=180" not in log):
            raise RuntimeError("Civilian melee pain should withhold the voice and still trigger retreat")
        turns = [tuple(map(float, pair)) for pair in re.findall(
            r"MOUSE_REACTION actor=scout state=backing path=([-\d.]+) desired=([-\d.]+)", stepping)]
        positions = [tuple(map(float, xyz.split())) for xyz in re.findall(
            r"testMission: name=scout health=200 .*?origin=\(([^)]+)\)", log)]
        if (not turns or turns[0] != (0.0, 5.0)
                or any(abs(b[1] - a[1] - 5.0) > 0.01 for a, b in zip(turns, turns[1:]))
                or len(positions) != 2 or positions[1][0] >= positions[0][0]
                or "MOUSE_PAIN actor=scout source=0 chance=1.00000 event=1" not in stepping
                or "MOUSE_PAIN actor=scout source=0 chance=0.00000 event=0" not in stepping):
            raise RuntimeError(f"Mouse impact facing, pain event or retreat failed: {turns}, {positions}")
        deadlines = re.findall(r'^"shockedUntil"\s+.*?"(\d+)"', log, re.M)
        remote = log.rsplit("REMOTE_STRAFE", 1)[1].split("END_STRAFE", 1)[0]
        strafe = [tuple(map(float, p.split())) for p in re.findall(r"name=scout .*?origin=\(([^)]+)\)", remote)]
        if ("MOUSE_REACTION actor=scout state=backing" not in stepping or len(deadlines) != 2
                or deadlines[0] != deadlines[1] or len(strafe) != 2 or math.dist(*strafe) > 0.1):
            raise RuntimeError(f"Mouse step, shock deadline, or remote strafe failed: {deadlines}, {strafe}")
        player = [tuple(map(float, p.split())) for p in re.findall(
            r"testMission: name=player1 .*?origin=\(([^)]+)\)", log)]
        if "MOUSE_CAMERA 1" not in log or len(player) < 2 or math.dist(*player[-2:]) < 5:
            raise RuntimeError(f"Control failed to return after the mouse died: {player}")
        if (re.findall(r"^MOUSE_BORN (\d+)", log, re.M) != ["1", "2"] or "testMission: missing=firstMouse" not in log
                or "testMission: missing=nextMouse" not in log
                or not re.search(r"testMission: name=nextMouse health=10 hidden=0", log)):
            raise RuntimeError("The repeatable mouse spawner did not replace exactly one destroyed droid")
        print("Mouse completed both authored goals; damage, shock restoration and death passed:", health)
        return
    if args.gonk_contact:
        reserves = re.findall(r"^GONK_RESERVE (\d+)", log, re.M)
        health = re.search(r"testMission: name=scout health=(\d+)", log)
        if reserves != ["2000", "1875", "1250"] or "GONK_UNARMED 1" not in log or "testMission: name=rifle " not in log:
            raise RuntimeError(f"Gonk reserve or pickup check failed: {reserves}")
        if not health or not 0 < int(health[1]) < 5000:
            raise RuntimeError("The player saber did not damage Gonk")
        print("Gonk reserves:", reserves, "saber health:", health[1])
        return
    if args.gonk_control:
        def samples(entity):
            return [tuple(map(float, p.split())) for p in re.findall(
                rf"testMission: name={entity} health=[1-9]\d* .*?origin=\(([^)]*)\)", log)]
        positions = samples("scout")
        player = samples("player1")
        if len(positions) != 6 or len(player) != 3 or "Game Map Init SaveGame" not in log:
            raise RuntimeError(f"Missing remote control samples: {positions}, {player}")
        start, side, forward, reversing, back, released = positions
        clips = re.findall(r"testMissionAnim: name=scout [^\n]*?legsClip=(\S+)", log)
        if len(clips) != 6 or clips[2:4] != ["walk", "LEGS_WALKBACK1"] or math.dist(reversing, back) < 1:
            raise RuntimeError(f"Unexpected Gonk remote locomotion clips: {clips}")
        if (math.dist(start, side) > 1 or math.dist(side, forward) < 6 or
                math.dist(start, back) > 4 or math.dist(back, released) > 1 or
                math.dist(*player[:2]) > 1 or math.dist(*player[1:]) < 6):
            raise RuntimeError(f"Incorrect remote movement: droid={positions}, player={player}")
        print("Gonk controlled positions:", positions, "Kyle:", player)
        mouse = samples("mouseprobe")
        patrol = samples(patroller)
        goals = re.findall(r"testMissionAI: name=" + patroller + r" .*?goal=(\S+)", log)
        if len(mouse) != 2 or math.dist(*mouse) < 5:
            raise RuntimeError(f"Mouse camera regression: {mouse}")
        if (len(patrol) != 3 or goals != ["q3_navgoal_131"] * 3 or
                math.dist(*patrol[:2]) > 1 or math.dist(*patrol[1:]) < 5):
            raise RuntimeError(f"Authored Gonk patrol failed to resume: {goals}, {patrol}")
        print("Mouse travel:", math.dist(*mouse), "resumed Gonk patrol travel:", math.dist(*patrol[1:]))
        return
    if args.gonk_callbacks:
        if not re.search(r"GONK_HIT_BY_PLAYER 1", log):
            raise RuntimeError("Gonk failed to remember the player after a blaster hit")
        use = log.rsplit("AFTER_ATTACK_USE", 1)[1].split("END_ATTACK_USE", 1)[0]
        if "amount=100 player=2500" not in use or "GONK_USE_RESPONSE actor=" in use:
            raise RuntimeError("Attacked Gonk should transfer charge silently")
        received = re.findall(r"GONK_CALLBACK (use|pain|flee) " + actor + r"\b", log)
        lights = [tuple(map(float, color.split())) for color in re.findall(
            r"testMissionLight: name=indicator .*? color=\(([^)]+)\)", log)]
        if len(lights) != 2 or min(lights[0]) <= 0 or max(lights[1]) != 0:
            raise RuntimeError(f"Unexpected pain target state: {lights}")
        if received[:4] != ["use", "pain", "pain", "pain"] or received[-2:] != ["flee", "pain"] or any(
                event != "pain" for event in received[4:-2]):
            raise RuntimeError(f"Unexpected Gonk callbacks: {received}")
        active, expired = log.rsplit("SHOCK_ACTIVE", 1)[1].split("SHOCK_EXPIRED", 1)
        expired = expired.split("END_SHOCK", 1)[0]
        if "shockedUntil" not in active or "shockedUntil" in expired:
            raise RuntimeError("Gonk shock deadline failed to start or expire")
        active, expired = log.rsplit("BLASTER_IMPACT", 1)[1].split("BLASTER_EXPIRED", 1)
        if "shockedUntil" not in active or "shockedUntil" in expired.split("END_IMPACT", 1)[0]:
            raise RuntimeError("Gonk did not flash briefly after the player's projectile hit")
        grip, attempts = log.rsplit("GRIP_ATTEMPT", 1)[1].split("TRICK_ATTEMPT", 1)
        trick, lightning = attempts.split("LIGHTNING_ATTEMPT", 1)
        if '"force_grip_owner"' in grip or '"mind_trick_owner"' in trick or '"shockedUntil"' not in lightning.split("END_FORCE", 1)[0]:
            raise RuntimeError("Unexpected Gonk response to player Force inputs")
        print("Observed Gonk callbacks:", received)
        return
    if args.gonk_death:
        warnings = [line for line in log.splitlines() if "WARNING" in line and
                    any(word in line.lower() for word in ("med_explode", "medium_explosion", "invalid impact"))]
        if warnings or f"testMission: missing={actor}" not in log:
            raise RuntimeError(f"Destruction failed: {warnings}")
        return
    if args.gonk:
        if "could not restore saved state" in log or "Game Map Init SaveGame" not in log or not re.search(r"gonk\s+jkxGonk\s+" + actor, log):
            raise RuntimeError("Missing Gonk or save restoration")
        goals = re.findall(r"testMissionAI: name=" + actor + r" .*?goal=(\S+)", log)
        if goals[:2] != ["q3_navgoal_131"] * 2:
            raise RuntimeError(f"Reload lost the active Gonk goal: {goals[:2]}")
        timers = re.findall(r'"patrolNoise"\s+(?:\^7)?"(\d+)"', log)
        if len(timers) != 2 or timers[0] != timers[1] or float(timers[0]) <= 0:
            raise RuntimeError(f"Reload lost the patrol sound deadline: {timers}")
        samples = re.findall(r"testMissionAI: name=" + actor + r" .*?goal=(\S+)[^\n]*\n"
                             r"testMissionAnim: [^\n]*?time=(\d+)", log)
        waits = []
        for goal, group in groupby(samples, key=lambda row: row[0]):
            times = [int(row[1]) for row in group]
            if goal == "none":
                waits.append(times[-1] - times[0])
        # One-second samples can miss the start and end of each four-second authored wait.
        if len(waits) < 3 or any(not 2000 <= duration <= 4200 for duration in waits[:3]):
            raise RuntimeError(f"Unexpected patrol waits: {waits}")
        route = [g for i, g in enumerate(goals) if g.startswith("q3_navgoal_") and (i == 0 or goals[i - 1] != g)]
        route = [g for i, g in enumerate(route) if i == 0 or route[i - 1] != g]
        if not re.search(r"testMission: name=" + actor + r" health=99 ", log) or f"testMission: missing={actor}" not in log:
            raise RuntimeError("Missing Gonk damage or death")
        health = [int(value) for value in re.findall(r"testMission: name=" + actor + r" health=(\d+)", log)]
        if health[-3:] != [99, 69, 39]:
            raise RuntimeError(f"Ordinary hit and both DEMP2 hits left unexpected health: {health[-3:]}")
        phases = re.findall(r"^GONK_BEGIN_(bs_\w+)_(0|1)[ \t]*$(.*?)^GONK_END[ \t]*$", log, re.M | re.S)
        if len(phases) != 6:
            raise RuntimeError(f"Expected six goal-free decisions, found {len(phases)}")
        for order, patrol, section in phases:
            points = re.findall(r"testMission: name=scout .*?origin=\(([^)]*)\)", section)
            distance = math.dist(*[list(map(float, point.split())) for point in points])
            print(f"{order} patrol={patrol} travel without a goal={distance:.2f}")
            if (distance > 2) != (patrol == "0"):
                raise RuntimeError("Incorrect goal-free droid movement")
        print("Gonk patrol:", route)
        if route[:4] != ["q3_navgoal_131", "q3_navgoal_1472", "q3_navgoal_865", "q3_navgoal_131"]:
            raise RuntimeError("Incomplete three-stop patrol")
        silent, audible = log.split("GONK_ENABLE_RESPONSE", 1)
        cue = f"GONK_USE_RESPONSE actor={actor}"
        if cue in silent or audible.split("GONK_END_USE")[0].count(cue) != 1:
            raise RuntimeError("Gonk use chatter did not follow the response flag after exhausting its battery")
        transfers = re.findall(r"JKX_GONK_TRANSFER .*?amount=(\d+) player=(\d+) reserve=(\d+)", log)
        if transfers != [("100", "2500", "1775"), ("1775", "1775", "0")]:
            raise RuntimeError(f"Unexpected medium-skill battery transfers: {transfers}")
        return
    if args.default_fire_lane:
        shot = "WEAPON_SHOT actor=shooter "
        parts = re.split(r"^\s*(?:ALLY_LANE|PANEL_LANE|GLASS_LANE|CLEAR_LANE|DUEL_ACTIVE|DUEL_ENDED) *$", log, flags=re.M)
        if len(parts) != 7 or "LANE_TARGET 1" not in parts[0]:
            raise RuntimeError("Missing default-combat firing phases or target")
        counts = [phase.count(shot) for phase in parts[1:]]
        if shooter == "jan":
            squad = r"ST_SQUAD [^\n]*actor=shooter enemy=defender [^\n]*commander="
            if not re.search(squad + r"ally rank=\d+ members=2\b", parts[1]):
                raise RuntimeError("Jan did not join the higher-ranked ally's squad")
            if not re.search(squad + r"shooter rank=\d+ members=1\b", parts[3]):
                raise RuntimeError("Jan did not take command after her ally was removed")
        health = [int(x) for x in re.findall(r"testMission: name=(?:ally|panel|defender) health=(\d+)", log)]
        if counts[:2] != [0, 0] or min(counts[2:4]) == 0 or len(health) != 4 or health[:2] != [200, 5000] or max(health[2:]) >= 5000:
            raise RuntimeError(f"Default infantry shots {counts}, remaining health {health}")
        if "DUEL_PAIR 1" not in parts[4] or "DUEL_TARGETS 1 1" not in parts[5] or counts[4] or not counts[5]:
            raise RuntimeError(f"Infantry fire during and after a saber duel: {counts[4:]}")
        print(f"{shooter} shots {counts}, ally/panel/glass/enemy health {health}")
        return
    if args.advance_fight or args.advance_hold_fire:
        positions = [tuple(map(float, p.split())) for p in re.findall(
            r"testMission: name=guard health=[1-9]\d* .*? origin=\(([^)]+)\)", log)]
        blocked = log.partition("\nBLOCKED_LANE")[2]
        blocked, _, clear = blocked.partition("\nCLEAR_LANE")
        shot = "WEAPON_SHOT actor=guard "
        if ("CAPTURE: 1" not in log or "ADVANCE_ENEMY 1" not in log or "ORDER_PENDING 0" not in blocked or shot in blocked
                or (args.advance_hold_fire and shot in log.partition("\nBLOCKED_LANE")[0])
                or shot not in clear or len(positions) != 3 or math.dist(positions[0], positions[-1]) > 3):
            raise RuntimeError(f"Advance fight: {positions}, blocked shots {blocked.count(shot)}, clear shots {clear.count(shot)}")
        print(f"Advance fight held position, completed its order, withheld fire behind its ally and fired {clear.count(shot)} clear shots.")
        return
    if args.capture_goal:
        if not all(marker in log for marker in ("CAPTURE_MARKER: 1", "CAPTURE_ENTITY: 1", "CAPTURE_MISSING: 0")):
            raise RuntimeError("Capture target lookup failed")
        before, separator, after = re.sub(r"\^[0-9]", "", log).partition("\nAFTER_CAPTURE")
        if not separator or "could not restore saved state" in log:
            raise RuntimeError("Did not restore the capture-goal save")
        for field in ("captureGoal", "goalTime"):
            pattern = rf'^"{field}"\s+"(\d+)"'
            first = re.search(pattern, before.partition("\nBEFORE_CAPTURE")[2], re.M)
            second = re.search(pattern, after, re.M)
            if not first or not second or int(first[1]) <= 0 or first[1] != second[1]:
                raise RuntimeError(f"Capture {field} did not survive a missing target and reload")
            print(f"{field} before and after reload: {first[1]}")
        return
    if args.search_reload:
        pre, _, loaded = re.sub(r"\^[0-9]", "", log).partition("\nSEARCH_LOAD")
        before = pre.partition("\nSEARCH_SAVE")[2]
        after, _, resumed = loaded.partition("\nSEARCH_CONTINUE")

        def key(section, name):
            match = re.search(rf'^"{name}"\s+"([^"]+)"', section, re.M)
            if not match:
                raise RuntimeError(f"Missing search state {name} in {label}")
            return match[1]

        fields = ["behavior", "searchHome", "searchGoal", "searchHomePending"]
        if args.search_reload == "pause":
            fields.append("searchUntil")
        state = {name: key(before, name) for name in fields}
        if ("Game Map Init SaveGame" not in before or state["behavior"].lower() != "bs_search" or int(state.get("searchUntil", "1")) <= 0
                or state != {name: key(after, name) for name in state} or "could not restore saved state" in log):
            raise RuntimeError(f"Lost saved waypoint order: {state}")
        home = int(state["searchHome"])
        branches = [(int(a), int(b)) for a, b in re.findall(r"NPC_WAYPOINT_BRANCH actor=scout from=(\d+) to=(\d+)", resumed)]
        arrivals = [int(n) for n in re.findall(r"NPC_WAYPOINT_WAIT actor=scout node=(\d+)", resumed)]
        origin = r"testMission: name=scout health=[1-9]\d* .*? origin=\(([^)]+)\)"
        saved = re.search(origin, before)
        restored = re.search(origin, after)
        if not saved or not restored:
            raise RuntimeError("Missing live actor position at the save or reload boundary")
        saved_pos = tuple(map(float, saved[1].split()))
        restored_pos = tuple(map(float, restored[1].split()))
        travel = [math.dist(saved_pos, tuple(map(float, pos.split()))) for pos in re.findall(origin, resumed)]
        if math.dist(saved_pos, restored_pos) > (2 if args.search_reload == "pause" else 28) or max(travel, default=0) < 32:
            raise RuntimeError(f"Lost guard position or failed to travel after loading: {saved_pos}, {restored_pos}, {travel}")
        if args.search_reload == "travel":
            goal = int(state["searchGoal"])
            moving = "testMissionAI: name=scout status=1 "
            if (moving not in before or moving not in after or goal != home or not arrivals or arrivals[0] != home
                    or not branches or branches[0][0] != home or branches[0][1] == home or arrivals[1:2] != [branches[0][1]]
                    or math.dist(saved_pos[:2], (570, -1800)) < 5):
                raise RuntimeError(f"Travel goal failed after reload: {saved_pos}, {state}, {branches}, {arrivals}")
            print(f"Restored Jan in motion at {restored_pos}. She reached home waypoint {home} and continued to {branches[0][1]}.")
            return
        if (len(branches) < 2 or branches[0][0] != home or branches[0][1] == home
                or branches[1] != branches[0][::-1] or arrivals[:2] != [branches[0][1], home]):
            raise RuntimeError(f"Search route failed after reload: {branches}, {arrivals}")
        print(f"Restored guard deadline {state['searchUntil']} and observed search route {home}, {branches[0][1]}, {home}.")
        return
    if args.waypoint_order:
        graph = (runtime / "jkx/maps/jk2/kejim_post.waypoints").read_bytes()
        links = []
        offset = 8
        magic, nodes = struct.unpack_from("<4si", graph)
        if magic != b"WPG2":
            raise RuntimeError("Expected a waypoint graph with retail route ranks")
        for _ in range(nodes):
            count, = struct.unpack_from("<i", graph, offset + 20)
            offset += 24
            links.append([struct.unpack_from("<i", graph, offset + i * 9)[0] for i in range(count)])
            offset += count * 9 + 4 * nodes
        waits = [(int(n), int(ms)) for n, ms in re.findall(r"NPC_WAYPOINT_WAIT actor=scout node=(\d+) hold=(\d+)", log)]
        branches = [(int(a), int(b), int(h)) for a, b, h in re.findall(
            r"NPC_WAYPOINT_BRANCH actor=scout from=(\d+) to=(-?\d+) home=(\d+)", log)]
        for hold in re.findall(r"NPC_WAYPOINT_WAIT actor=scout.*?(?=NPC_WAYPOINT_BRANCH actor=scout|\Z)", log, re.S):
            positions = [tuple(map(float, xyz.split())) for xyz in re.findall(
                r"testMission: name=scout health=[1-9]\d* .*? origin=\(([^)]+)\)", hold)]
            if any(math.dist(positions[0], pos) > 2 for pos in positions[1:]):
                raise RuntimeError(f"{args.waypoint_order}: moved during guard pause: {positions}")
        if ((args.waypoint_order == "search" and ("SEARCH_ENEMY 1" not in log or "SEARCH_CONTACT bs_hunt_and_kill" not in log or "SEARCH_HOME_CALLBACK bs_wait" not in log))
                or "testMission: name=scout health=-" in log or "missing 'BOTH_GUARD_" in log
                or len(waits) < 3 or len(branches) < 2 or any(ms < 3000 or ms > 10000 for _, ms in waits)
                or any(b not in links[a] for a, b, h in branches if args.waypoint_order == "wander" or a == h)
                or (args.waypoint_order == "search" and waits[0][0] != waits[2][0])
                or "legsClip=BOTH_GUARD_" not in log):
            raise RuntimeError(f"{args.waypoint_order}: waits={waits}, branches={branches}")
        print(f"{args.waypoint_order}: arrived at {waits}, chose {branches}")
        return
    if args.jump_order:
        if args.jump_order == "raised":
            pose = r"testMission: name=jumper health=[1-9]\d* .*? origin=\(([^)]+)\)"
            def position(section):
                match = re.search(pose, section)
                if not match:
                    raise RuntimeError("Missing live jumper position in staged Kejim jump trace")
                return tuple(map(float, match[1].split()))

            before, mid = log.split("\nMID_JUMP", 1)
            mid, first = mid.split("\nFIRST_LANDING", 1)
            first, restored = first.split("\nRESTORED_JUMP", 1)
            restored, interrupted = restored.split("\nINTERRUPT_JUMP", 1)
            start, saved, landed, resumed = map(position, (before, mid, first, restored))
            samples = [tuple(map(float, p.split())) for p in re.findall(pose, restored)]
            if (len(samples) < 20 or not 45 < landed[2] - start[2] < 51 or saved[2] <= landed[2] or math.dist(saved, resumed) > 10
                    or "BOTH_INAIR1" not in mid or "legsClip=BOTH_INAIR1" not in restored
                    or max(p[2] for p in samples) < landed[2] + 90
                    or math.dist(landed, samples[-2]) > 3 or abs(samples[-1][2] - start[2]) > 3
                    or "FIRST_REACHED 1" not in first or "JUMP_END 1" not in restored or "JUMP_RETURN 1" not in restored
                    or "INTERRUPT_STATE bs_wait phase= goal= completed=" not in interrupted
                    or "legsClip=BOTH_INAIR1" in interrupted):
                raise RuntimeError(f"Raised jump: start={start}, saved={saved}, restored={resumed}, landings={landed, samples[-2:]}")
            print(f"Jump saved at {saved}, restored at {resumed}, landed at {landed} and returned to {samples[-1]}. Midair wait cleared the jump.")
            return
        positions = [tuple(map(float, pos.split())) for pos in re.findall(
            r"testMission: name=jumper health=[1-9]\d* .*? origin=\(([^)]+)\)", log)]
        clips = re.findall(r"testMissionAnim: name=jumper [^\n]*legsClip=(\S+)", log)
        if (len(positions) < 20 or "JUMP_END 1" not in log or "JUMP_RETURN 1" not in log
                or max(p[2] for p in positions) - positions[0][2] < 85
                or abs(positions[-1][0] - 300) > 20 or abs(positions[-1][2] - positions[0][2]) > 4
                or not all(clip in clips for clip in ("BOTH_CROUCH1", "BOTH_INAIR1", "BOTH_LAND1"))):
            raise RuntimeError(f"Jump order failed: {positions}, {clips}")
        print(f"Scripted jump reached Z {max(p[2] for p in positions):.1f} from {positions[0]}, landed at {positions[-1]} and completed.")
        return
    if args.forced_march:
        positions = [tuple(map(float, pos.split())) for pos in re.findall(
            r"testMission: name=captive health=[1-9]\d* .*? origin=\(([^)]+)\)", log)]
        if (len(positions) != 5 or "MARCH_HELD 0" not in log or "MARCH_END 1" not in log
                or math.dist(positions[0], positions[1]) > 2 or positions[1][0] - positions[2][0] < 10
                or math.dist(positions[2], positions[3]) > 6 or positions[3][0] - positions[4][0] < 30
                or not re.search(r"legsClip=walk torsoClip=TORSO_SURRENDER_START", log)
                or "legsClip=TORSO_SURRENDER_START" in log):
            raise RuntimeError(f"Forced march did not follow player aim or lost its script goal: {positions}")
        print(f"Captive held past the navigation timeout, advanced {positions[1][0] - positions[2][0]:.1f} units "
              "under aim, held again, then reached the original goal on release.")
        return
    if args.cinematic_order:
        positions = [tuple(map(float, pos.split())) for pos in re.findall(
            r"testMission: name=performer health=[1-9]\d* .*? origin=\(([^)]+)\)", log)]
        yaws = [float(pos.split()[1]) for pos in re.findall(r"testMissionAxis: name=performer angles=\(([^)]+)\)", log)]
        before, _, firing = log.partition("\nFIRE_BEGIN")
        during, _, after = firing.partition("\nFIRE_END")
        shot = "WEAPON_SHOT actor=performer"
        quiet, _, moving_fire = before.partition("\nMOVING_FIRE_BEGIN")
        advancing, _, released = moving_fire.partition("\nMOVING_FIRE_END")
        if (len(positions) != 5 or len(yaws) != 5 or "ON_MARK 1" not in log
                or positions[1][0] - positions[2][0] < 5 or positions[0][0] - positions[3][0] < 120
                or math.dist(positions[3], positions[4]) > 3
                or any(abs((yaw + 180) % 360 - 180) > 25 for yaw in yaws)
                or "legsClip=BOTH_WALKBACK1" not in advancing
                or shot in quiet or shot not in advancing or shot in released or shot not in during or shot in after):
            raise RuntimeError(f"Cinematic navigation, facing or fire failed: {positions}, {yaws}, shots={during.count(shot)}")
        print(f"Actor moved {positions[0][0] - positions[3][0]:.1f} units toward its mark while watching Kyle. "
              f"Shots on order: {advancing.count(shot)} while moving and {during.count(shot)} at the mark.")
        return
    if args.sleep_order:
        if not all(re.search(rf"^{expected}\b", log, re.MULTILINE) for expected in (
            "QUIET bs_sleep", "CALLBACK bs_follow_leader 200", "NO_CALLBACK bs_sleep", "NAMED_ORDER bs_wait",
        )):
            raise RuntimeError("Expected quiet hold, the authored 200-unit escort order, and a sleeping bystander")
        print("Jan held in quiet, executed the escort callback on alert, and the NPC without a callback stayed asleep.")
        return
    if args.noclip_order:
        heights = [float(pos.split()[2]) for pos in re.findall(
            r"testMission: name=traveler health=[1-9]\d* .*? origin=\(([^)]+)\)", log)]
        if ("BELOW 1" not in log or "ABOVE 1" not in log or len(heights) != 6
                or not -221 < heights[0] < -65 or abs(heights[1] + 230) > 8
                or heights[1] != heights[2] or abs(heights[3] - 12) > 8
                or not -65 <= heights[4] < heights[3] - 2 or heights[4] != heights[5]):
            raise RuntimeError(f"No-clip goal, hold or collision restoration failed: {heights}")
        print(f"Scripted NPC crossed the floor both ways and landed after release: {heights}")
        return
    if args.remove_order:
        present = re.findall(r"testMission: name=departing health=([1-9]\d*)", log)
        colors = [tuple(map(float, value.split())) for value in re.findall(
            r"testMissionLight: name=removal_indicator .*? color=\(([^)]+)\)", log)]
        if len(present) != 2 or "testMission: missing=departing" not in log:
            raise RuntimeError(f"Expected PVS hold, cancellation, then removal: {present}")
        if len(colors) != 2 or max(colors[0]) != 0 or min(colors[1]) <= 0:
            raise RuntimeError(f"The removal target did not switch its light on: {colors}")
        print("Actor stayed while behind Kyle in his PVS, survived cancellation, then activated target3 and disappeared.")
        return
    if args.follow_target:
        held, _, acquired = log.partition("\nHOLD_FIRE")[2].partition("\nTARGETABLE")
        deadline = re.search(r"^DEADLINE ([-.\d]+)", log, re.M)
        shot = "WEAPON_SHOT actor=escort "
        if (not all(marker in log for marker in ("TRACKING 1", "RELEASED 1", "REACQUIRED 1",
                "KEPT_IN_RANGE 1", "KEPT_WITHOUT_ALTERNATIVE 1", "KEPT_DURING_DEBOUNCE 1", "CLOSER_IN_RANGE 1"))
                or not deadline or not 600 <= float(deadline[1]) <= 2000 or shot in held or shot not in acquired):
            raise RuntimeError(f"Follower target loss or reacquisition failed. See {label}.log")
        separation = re.search(r"^TARGET_SEPARATION ([-.\d]+)", log, re.M)
        if not separation or float(separation[1]) >= 0 or "UNARMED_TRACKING 1" not in log:
            raise RuntimeError(f"The unarmed follower needs a retained enemy opposite her leader. See {label}.log")
        for marker in ("ARMED_FACING", "UNARMED_FACING"):
            facing = re.search(rf"^{marker} ([-.\d]+)", log, re.M)
            if not facing or float(facing[1]) < 0.85:
                raise RuntimeError(f"Follower facing or retained target failed at {marker}. See {label}.log")
        print(f"Jan cleared the living target, retained {deadline[1]} ms on her enemy check, and fired after reacquiring it.")
        return
    if args.escort_fov:
        _, _, elevation = log.partition("\nRAISE_TARGET")
        raised, _, lowered = elevation.partition("\nLOWER_TARGET")
        for name, phase in (("raised", raised), ("lowered", lowered)):
            seen = re.findall(r"FOLLOW_AIM .*? inFov=(\d+)", phase)
            position = re.search(r"testMission: name=defender .*? origin=\(([^)]+)\)", phase)
            if not position or not seen or "1" not in seen:
                raise RuntimeError(f"Follower failed to turn into vertical FOV at {name}: {seen}")
            poses = re.findall(r"FOLLOW_EYES actor=shooter animated=1 origin=\(([^)]+)\) direction=\(([^)]+)\) "
                               r"feet=\(([^)]+)\) head=\(([^)]+)\) legs=\(([^)]+)\)", phase)
            sources = re.findall(r"FOLLOW_AIM_SOURCE actor=shooter muzzle=\(([^)]+)\) offset=\(([^)]+)\)", phase)
            desired = re.findall(r"FOLLOW_AIM .*?actor=shooter desired=\(([^)]+)\)", phase)
            if not len(poses) == len(sources) == len(desired) == len(seen):
                raise RuntimeError(f"Missing animated sight sample at {name}")
            def angles(vector):
                x, y, z = vector
                return math.degrees(math.atan2(y, x)), math.degrees(math.atan2(z, math.hypot(x, y)))
            for pose, decision, source, requested in zip(poses, seen, sources, desired):
                eye, forward, *points = [list(map(float, field.split())) for field in pose]
                muzzle, offset = [list(map(float, field.split())) for field in source]
                aim_yaw, elevation = angles([h + o - m for h, o, m in zip(points[1], offset, muzzle)])
                request_pitch, request_yaw, _ = map(float, requested.split())
                for actual, expected in ((request_pitch, -elevation), (request_yaw, aim_yaw)):
                    if abs((actual - expected + 180) % 360 - 180) > 0.01:
                        raise RuntimeError(f"Follower aim missed the animated head and held offset at {name}: {requested}")
                yaw, pitch = angles(forward)
                directions = [angles([v - e for v, e in zip(point, eye)]) for point in points]
                inside = any(abs((y - yaw + 180) % 360 - 180) <= 90 and abs(p - pitch) <= 12 for y, p in directions)
                if inside != (decision == "1"):
                    raise RuntimeError(f"Wrong {name} decision for animated eyes: {pose}")
            if name == "raised" and seen[0] != "0":
                raise RuntimeError("Raising the opponent did not exercise an out-of-view decision")
            height = float(position[1].split()[2])
            if (name == "raised" and height < 54) or (name == "lowered" and height > -60):
                raise RuntimeError(f"Target missed the {name} station: {position[1]}")
            before, _, after = phase.partition(" inFov=1")
            if "FOLLOW_SHOT " in before or "FOLLOW_SHOT " not in after:
                raise RuntimeError(f"Follower did not hold then resume E-11 fire at {name}")
            print(f"{name}: target Z {height:.1f}, {seen.index('1')} decisions until visible, "
                  f"{after.count('FOLLOW_SHOT ')} subsequent shots")
        return
    if args.escort_alert:
        emitted = set(re.findall(r"NPC_ALERT t=\d+ owner=player1 id=(\d+) ", log))
        inspected = re.findall(r"NPC_ALERT_CHECK actor=guard following=0 id=(\d+) owner=player1", log)
        follower = re.search(r"^ALERT_MEMORY_escort (\d+)", log, re.MULTILINE)
        living = re.findall(r"testMission: name=(guard|escort) health=[1-9]\d* ", log)
        if (living != ["guard", "escort"] or not any(inspected.count(i) > 1 for i in emitted) or not follower
                or follower[1] not in emitted or "\nALERT_MEMORY_guard -99" not in log):
            observed = re.findall(r"ALERT_MEMORY_\w+ -?\d+", log)
            raise RuntimeError(f"Friendly alert memory: {observed}")
        print(f"Jan stored friendly alert {follower[1]} only under follow-leader behavior.")
        return
    if args.escort_contact:
        seen = re.search(r"FOLLOW_AIM t=(\d+) actor=shooter .*?inFov=1", log)
        shot = re.search(r"FOLLOW_SHOT t=(\d+) actor=shooter weapon=e11", log)
        if not seen or not shot or shot.start() < seen.start():
            raise RuntimeError("Missing follower sight and release sequence against the active guard")
        before = log[:shot.start()]
        blocked = [int(t) for t, distance in re.findall(
            r"FOLLOW_LANE t=(\d+) actor=shooter target=defender bodyHit=player1 headHit=player1 remaining=([\d.]+)",
            before) if float(distance) >= 32]
        ready = re.search(r"FOLLOW_ACTION t=\d+ actor=shooter busy=0 torso=\S+ burstReady=0", before)
        if not blocked or not ready:
            raise RuntimeError("Expected an idle firing action and both shot traces blocked by Kyle before the first bolt")
        decisions = {int(t) for t in re.findall(r"FOLLOW_AIM t=(\d+) actor=shooter ", before)}
        if len(set(blocked)) != len(blocked) or not decisions.issuperset(blocked):
            raise RuntimeError(f"Repeated friendly-obstruction checks outside the follower decision cadence: {blocked}")
        print(f"First in-FOV decision {seen[1]} ms; Kyle blocked both rays from {blocked[0]} to {blocked[-1]} ms; "
              f"first bolt {shot[1]} ms ({int(shot[1]) - blocked[-1]} ms after last observed obstruction).")
        return
    if args.escort_moving_shot:
        moving = []
        for tick, basis, bolt, speed in re.findall(
                r"FOLLOW_MODEL t=(\d+) actor=shooter weapon=e11 basis=\(([^)]+)\) bolt=\(([^)]+)\) speed=([\d.]+)", log):
            if float(speed) > 1:
                angle = flash_angle("e11", basis, bolt)
                moving.append((int(tick), float(speed), round(angle, 2)))
        if not any(180 <= moving[i + 2][0] - first[0] <= 216 for i, first in enumerate(moving[:-2])):
            raise RuntimeError(f"Expected three consecutive moving E-11 releases in one burst: {moving}")
        print(f"Moving releases (game ms, horizontal units/s, muzzle-to-bolt degrees): {moving}")
        return
    if args.escort_shot:
        _, _, phases = log.partition("\nOPEN_LANE")
        clear, _, phases = phases.partition("\nHEAD_COVERED")
        covered, _, phases = phases.partition("\nFULL_COVER")
        blocked, _, reopened = phases.partition("\nREOPENED")
        reopened, _, turn = reopened.partition("\nTURN_TARGET")
        turn, _, other_weapons = turn.partition("\nFOLLOW_WEAPON_repeater")
        counts = [phase.count("WEAPON_SHOT actor=shooter ") for phase in (clear, covered, blocked, reopened)]
        if not all(counts[i] for i in (0, 1, 3)) or counts[2]:
            raise RuntimeError(f"Follower shots in open, head-covered, fully covered and reopened lanes: {counts}")
        print(f"Follower shots in open, head-covered, fully covered and reopened lanes: {counts}")
        bursts = []
        for tick in map(int, re.findall(r"FOLLOW_SHOT t=(\d+) actor=shooter weapon=e11 ", clear)):
            if not bursts or tick - bursts[-1][-1] > 116:
                bursts.append([])
            bursts[-1].append(tick)
        if not any(len(burst) == 4 and all(abs(t - burst[0] - 100 * i) <= 16 for i, t in enumerate(burst))
                   for burst in bursts):
            raise RuntimeError(f"No four-release E-11 burst at retail decision cadence: {bursts}")
        print(f"Open-lane E-11 releases by burst (game ms): {bursts}")
        recovery = [later[0] - earlier[-1] for earlier, later in zip(bursts, bursts[1:])
                    if len(earlier) == len(later) == 4]
        if not recovery or any(abs(interval - 1000) > 16 for interval in recovery):
            raise RuntimeError(f"Medium follower E-11 burst recovery in the open lane (ms): {recovery}")
        aim = None
        previous = None
        samples = 0
        limited_turn = False
        deviations = []
        for line in turn.splitlines():
            tracked = re.search(r"FOLLOW_AIM .*?actor=shooter desired=\(([^)]+)\) aim=\(([^)]+)\) error=\(([^)]+)\)", line)
            if tracked:
                desired, aim, error = (list(map(float, v.split())) for v in tracked.groups())
                if previous:
                    for axis in (0, 1):
                        delta = (desired[axis] - previous[axis] + 180) % 360 - 180
                        if axis == 1 and abs(delta) > 7:
                            limited_turn = True
                        expected = previous[axis] + max(-7, min(7, delta)) + error[axis]
                        if abs((aim[axis] - expected + 180) % 360 - 180) > 0.025:
                            raise RuntimeError(f"Follower turn differs from retail at {line}")
                    samples += 1
                previous = aim
            bolt = re.search(r"shooter: E-11 alt bolt .*? toward \(([^)]+)\)", line)
            if bolt and aim:
                x, y, z = map(float, bolt[1].split())
                pitch = math.degrees(math.atan2(-z, math.hypot(x, y)))
                yaw = math.degrees(math.atan2(y, x))
                deviations.extend(abs((actual - expected + 180) % 360 - 180)
                                  for actual, expected in zip((pitch, yaw), aim))
        if samples < 5 or not limited_turn or not deviations or max(deviations) > 1.55:
            raise RuntimeError(f"Follower moving-target aim: {samples} decisions, bolt deviations {deviations}")
        print(f"Follower turn matched on {samples} decisions; maximum bolt deviation per axis {max(deviations):.2f} degrees.")
        measured = {}
        for line in other_weapons.splitlines():
            tracked = re.search(r"FOLLOW_AIM .*?actor=shooter .*? aim=\(([^)]+)\)", line)
            if tracked:
                aim = list(map(float, tracked[1].split()))
            shot = re.search(r"FOLLOW_SHOT .*?actor=shooter weapon=(repeater|bryar) currentAim=(-?\d+) direction=\(([^)]+)\)", line)
            if shot:
                x, y, z = map(float, shot[3].split())
                angles = math.degrees(math.atan2(-z, math.hypot(x, y))), math.degrees(math.atan2(y, x))
                error = max(abs((actual - expected + 180) % 360 - 180) for actual, expected in zip(angles, aim))
                limit = 1.4 if shot[1] == "repeater" else max(0, 5 - int(shot[2])) * 0.25
                if error > limit + 0.025:
                    raise RuntimeError(f"{shot[1]} follower bolt deviation {error} exceeds {limit}")
                measured.setdefault(shot[1], []).append(error)
        if set(measured) != {"bryar", "repeater"}:
            raise RuntimeError(f"Missing follower weapon release: {measured}")
        print("Maximum follower bolt deviation per axis: " + ", ".join(
            f"{weapon} {max(values):.2f} degrees ({len(values)} bolts)" for weapon, values in measured.items()))
        before = None
        decision_time = None
        sniper_samples = []
        turn_at_release = 0.0
        for line in other_weapons.splitlines():
            tracked = re.search(r"FOLLOW_AIM t=(\d+) actor=shooter .*? aim=\(([^)]+)\)", line)
            if tracked:
                decision_time = int(tracked[1])
                before, aim = aim, list(map(float, tracked[2].split()))
            shot = re.search(r"FOLLOW_SHOT t=(\d+) actor=shooter weapon=disruptor .*? direction=\(([^)]+)\)", line)
            if shot:
                boundary = int(shot[1]) == decision_time
                expected = before if boundary else aim
                if boundary:
                    turn_at_release = max(turn_at_release, abs((aim[1] - before[1] + 180) % 360 - 180))
                x, y, z = map(float, shot[2].split())
                angles = math.degrees(math.atan2(-z, math.hypot(x, y))), math.degrees(math.atan2(y, x))
                error = max(abs((actual - wanted + 180) % 360 - 180) for actual, wanted in zip(angles, expected))
                if error > 0.025:
                    raise RuntimeError(f"Follower sniper trace at {shot[1]} missed the previous view by {error} degrees")
                sniper_samples.append(boundary)
        if set(sniper_samples) != {True, False} or turn_at_release < 1.0:
            raise RuntimeError(f"Missing scoped disruptor releases on or between decision ticks: {sniper_samples}")
        print(f"Scoped disruptor matched the previous view on {len(sniper_samples)} releases, "
              f"including {sum(sniper_samples)} on a decision tick (yaw change {turn_at_release:.2f} degrees).")
        for weapon in ("e11", "repeater", "bryar"):
            errors = []
            for basis, bolt in re.findall(rf"FOLLOW_MODEL .*?actor=shooter weapon={weapon} basis=\(([^)]+)\) bolt=\(([^)]+)\)", log):
                errors.append(flash_angle(weapon, basis, bolt))
            if not errors:
                raise RuntimeError(f"No rendered {weapon} attachment at follower release")
            print(f"{weapon} rendered flash-to-bolt angle: median {statistics.median(errors):.2f}, "
                  f"range {min(errors):.2f}..{max(errors):.2f} degrees ({len(errors)} releases)")
        return
    if args.escort_sight:
        positions = [tuple(map(float, xyz.split())) for xyz in re.findall(
            r"testMission: name=escort .*? origin=\(([^)]+)\)", log)]
        gaits = re.findall(r"testMissionAnim: name=escort .*? legsClip=(\S+)", log)
        if (len(positions) != 9 or math.dist(*positions[:2]) > 1 or positions[1][0] - positions[3][0] < 20
                or math.dist(*positions[3:5]) > 4 or any(math.dist(positions[5], p) > 1 for p in positions[6:8])
                or len(gaits) != 9 or "run" not in gaits[2:4] or gaits[-1] != "walk"):
            raise RuntimeError(f"Unexpected follow positions {positions} or gaits {gaits}")
        print(f"Jan ran {math.dist(positions[1], positions[3]):.1f} units around the friendly and walked on the clear approach.")
        return
    if args.escort_backup:
        spacing, _, attack = log.partition("\nBACK_ATTACK")
        attack, _, wall = attack.partition("\nBACK_WALL")
        origins = [tuple(map(float, xyz.split())) for xyz in re.findall(
            r"testMission: name=(?:player1|escort) .*? origin=\(([^)]+)\)", spacing)]
        distances = [round(math.dist(origins[0], p), 1) for p in origins[1:]]
        if len(distances) != 17 or not 34 <= distances[0] <= 38 or not 47 <= distances[-1] <= 84:
            raise RuntimeError(f"Leader spacing over four seconds: {distances}")
        print(f"Jan backed away from her leader: {distances}")
        poses = re.findall(r"testMissionAnim: name=escort .*? legsClip=(\S+)", attack)
        positions = [tuple(map(float, xyz.split())) for xyz in re.findall(
            r"testMission: name=escort .*? origin=\(([^)]+)\)", attack)]
        if (poses != ["BOTH_WALKBACK1", "BOTH_MELEE1", "BOTH_MELEE1", "BOTH_WALKBACK1"]
                or math.dist(positions[1], positions[2]) > 1 or math.dist(positions[2], positions[3]) < 4):
            raise RuntimeError(f"Retreating attack poses {poses}, positions {positions}")
        wall_positions = [tuple(map(float, xyz.split())) for xyz in re.findall(
            r"testMission: name=escort .*? origin=\(([^)]+)\)", wall)]
        if (len(wall_positions) != 3 or math.dist(*wall_positions[:2]) > 1
                or math.dist(*wall_positions[1:]) < 10):
            raise RuntimeError(f"Retreat before and after clearing the wall: {wall_positions}")
        return
    if args.escort_attack:
        samples = re.findall(r"testMission: name=escort .*? origin=\(([^)]+)\)", log)
        positions = [tuple(map(float, point.split())) for point in samples]
        poses = re.findall(r"testMissionAnim: name=escort .*? legsClip=(\S+) torsoClip=(\S+)", log)
        if len(positions) != 3 * len(cases) or len(poses) != len(positions):
            raise RuntimeError("Incomplete escort attack trace")
        for case, (channel, clip) in enumerate(cases):
            i = 3 * case
            during = math.dist(positions[i], positions[i + 1])
            after = math.dist(positions[i + 1], positions[i + 2])
            slot = 0 if channel == 2 else 1
            if (any(pose[slot] != clip for pose in poses[i:i + 2]) or poses[i + 2][0] != "run"
                    or (during > 1 if channel == 2 else during < 10) or after < 10):
                raise RuntimeError(f"{clip} channel {channel}: {poses[i:i + 3]}, distances {during}, {after}")
            print(f"{clip} channel {channel}: {during:.1f} units during attack, {after:.1f} after leg release")
        return
    if args.escort:
        log, _, abyss = log.partition("ESCORT_ABYSS")
        origins = [tuple(map(float, xyz.split())) for xyz in re.findall(
            r"testMission: name=escort health=[1-9]\d* .*? origin=\(([^)]+)\)", log)]
        player = re.search(r"testMission: name=player1 .*? origin=\(([^)]+)\)", log)
        if len(origins) != 9 or not player:
            raise RuntimeError(f"Missing actor or leader samples: {origins}")
        above = tuple(map(float, player[1].split()))
        if above[2] - origins[2][2] < 120 or math.dist(above[:2], origins[2][:2]) >= 48:
            raise RuntimeError(f"Leader is outside the elevated fixture: {above}, {origins[2]}")
        if math.dist(origins[0], origins[1]) < 100 or math.dist(origins[2], origins[3]) > 2:
            raise RuntimeError(f"Expected approach followed by a stationary hold below Kyle: {origins}")
        if math.dist(origins[3], origins[4]) > 2 or math.dist(origins[4], origins[5]) < 100:
            raise RuntimeError(f"Expected Jan to wait until a new follow order: {origins[3:]}")
        if ("GUARD_ORDER bs_follow_leader 1" not in log or "FOLLOW_ORDER bs_follow_leader 0" not in log
                or "REASSIGNED_GUARD 1" not in log or math.dist(origins[6], origins[7]) > 2
                or math.dist(origins[7], origins[8]) < 100):
            raise RuntimeError(f"Follower did not guard after leader loss and clear the temporary state on reorder: {origins[6:]}")
        hover = re.search(r"testMission: name=player1 .*? contents=0 origin=\(([^)]+)\)", abyss)
        samples = [tuple(map(float, xyz.split())) for xyz in re.findall(
            r"testMission: name=escort health=[1-9]\d* .*? origin=\(([^)]+)\)", abyss)]
        if not hover or math.dist(tuple(map(float, hover[1].split())), (74, -2108, -59.5)) > 4:
            raise RuntimeError("Kyle did not reach the noclip position over the drop")
        if len(samples) != 13 or min(p[2] for p in samples) < -80 or math.dist(samples[-1], (500, -1796, -64)) > 110:
            raise RuntimeError(f"Jan fell or failed to follow Kyle back on the platform: {samples}")
        print(f"Jan stayed on the platform during noclip and returned to {samples[-1]}.")
        print(f"Jan resumed following for {math.dist(origins[4], origins[5]):.1f} units after the wait order.")
        print(f"Jan approached {math.dist(origins[0], origins[1]):.1f} units and held below Kyle.")
        return
    if args.hearing:
        walk = log.partition("\nWALK_BEGIN")[2].partition("\nWALK_END")[0]
        run = log.partition("\nRUN_BEGIN")[2].partition("\nRUN_END")[0]
        response = r"ST_INVESTIGATE .*actor=q3_stormtrooper_349 owner=player1 type=sound level=0 walk=0 enemy=none"
        if not walk or not run or re.search(response, walk) or not re.search(response, run):
            raise RuntimeError("Expected a minor audible alert only while running, without acquiring Kyle")
        print("The guard heard Kyle run, held position and had no enemy. Walking produced no footstep alert.")
        return
    if args.exterior_alarm_generator:
        if "LANDING_REACHED 1" not in log:
            raise RuntimeError("Jan did not reach the landing on the exterior route")
        verify_exterior_orders(log)
        for goal in ("shoot_bigdoor", "enter_lift_start", "enter_lift", "leave_lift"):
            if not re.search(rf"NPC_NAV_START .*actor=q3_jan_347 goal={goal} ", log):
                raise RuntimeError(f"Jan never received the exterior {goal} order")
    if args.lift:
        if not re.search(r"NPC_NAV_START .*goal=leave_lift .*ground=q3_door_384", log):
            raise RuntimeError("Jan did not receive the landing order on the lift")
        if "LANDING_REACHED 1" not in log or "JKX_NAVGOAL_UNREACHED q3_jan_347: 'leave_lift'" in log:
            raise RuntimeError("Jan did not reach the authored landing")
        print("Jan reached leave_lift and remained there after the platform started its return.")
        return
    if args.pain:
        firing = log.partition("\nPLAYER_FIRE")[2]
        hits = re.findall(rf"ST_PAIN t=(\d+) actor={actor} damage=([1-9]\d*) stand=(\d+)", firing)
        health = re.search(rf"testMission: name={actor} health=(\d+)", firing)
        if "WEAPON_CUE actor=player1 weapon=weapon_bryar" not in firing or not hits or not health or not 0 < int(health[1]) < 300:
            raise RuntimeError("Player Bryar did not wound the living guard")
        if any(int(end) - int(start) != 2000 for start, _, end in hits):
            raise RuntimeError("A pain reaction did not set the two-second stand timer")
        print(f"The guard survived {len(hits)} Bryar hits with {health[1]} health and reset its stand timer on each hit.")
        return
    if args.lost_enemy:
        trial = log.partition("\nLOSS_START")[2].partition("\nLOSS_END")[0]
        observations = re.findall(r"ST_SQUAD t=(\d+) actor=q3_stormtrooper_349 enemy=player1 visible=0 .*?"
                                  r"state=(\d+) .*?lastSeen=(\d+)", trial)
        search = re.search(r"ST_SEARCH t=(\d+) actor=q3_stormtrooper_349 ", trial)
        if not search or not any(state == "6" for _, state, _ in observations):
            raise RuntimeError("Missing transition from last-seen scouting to lost-enemy search")
        if not observations or int(search[1]) - int(observations[-1][2]) <= 180000:
            raise RuntimeError("Squad dissolved prematurely")
        for guard in guards:
            decision = re.search(rf"ST_SEARCH t={search[1]} actor={guard} (.*)", trial)
            nodes = re.fullmatch(r"home=(-?\d+) enemyNode=(-?\d+) ownNode=(-?\d+)", decision[1].strip()) if decision else None
            if not nodes:
                raise RuntimeError(f"Missing waypoint selection for {guard} at dissolution")
            home, target, own = map(int, nodes.groups())
            if args.lost_enemy == "target":
                if home != target or target < 0 or own < 0 or own == target:
                    raise RuntimeError(f"Expected a reachable enemy waypoint as the search home: {nodes[0]}")
                continue
            if own < 0 or target != -1 or home != own:
                raise RuntimeError(f"Expected {guard} to search its own waypoint when Kyle has none: {nodes[0]}")
            if not re.search(rf"NPC_WAYPOINT_WAIT actor={guard} node={home} ", trial):
                raise RuntimeError(f"{guard} did not reach its search home")
        if args.lost_enemy == "target":
            closed, closed_marker, rest = trial.partition("\nTOWER_CLOSED")
            before, open_marker, after = rest.partition("\nTOWER_OPEN")
            door = r"testMission: name=q3_door_549 .*?origin=\(([^)]+)\)"
            initial = re.search(door, before)
            opened = re.search(door, after)
            if not closed_marker or not open_marker or not initial or not opened or initial[1] == opened[1]:
                raise RuntimeError("Tower door activation did not move its collision model")
            for guard in guards:
                arrival = rf"NPC_WAYPOINT_WAIT actor={guard} node={target} "
                if not re.search(arrival, after) or not re.search(
                    rf"testMissionActivity: name={guard} dormant=0 neverDormant=0", after
                ):
                    raise RuntimeError(f"{guard} did not finish its search in the intact tower encounter")
                print(f"{guard} reached waypoint {target} after the door opened with its squad present.")
        print(f"Squad dissolved at {search[1]} ms after last sight at {observations[-1][2]} ms.")
        return
    if args.no_groups:
        solo = log.partition("\nSOLO_RESULT 1")[2]
        solo, joined, grouped = solo.partition("\nJOIN_RESULT 1")
        membership = rf"ST_SQUAD t=\d+ actor={actor} "
        if not joined or re.search(membership, solo) or not re.search(membership, grouped):
            raise RuntimeError("Guard did not leave and rejoin squad decision processing")
        if f"WEAPON_SHOT actor={actor} " not in solo:
            raise RuntimeError("Independent guard did not engage the player")
        print("The independent guard fought alone and joined squad decision processing when reenabled.")
        return
    if args.reservation:
        before, marker, after = log.partition("\nCOVER_OWNER_DIES")
        after = after.partition("\nCOVER_END")[0]
        assignment = rf"JKX_COMBAT_POINT actor=(\S+) point={point} "
        old = set(re.findall(assignment, before))
        new = set(re.findall(assignment, after))
        if not marker or len(old) != 1 or len(new) != 1 or old | new != set(guards):
            raise RuntimeError(f"Missing exclusive handoff at {point}: {old} -> {new}")
        owner = old.pop()
        successor = new.pop()
        if not re.search(rf"testMission: name={owner} health=(?:0|-\d+)\b", after):
            raise RuntimeError("The original owner did not die")
        if not re.search(rf"testMissionAI: name={successor} .*?goal={point}\b", after):
            raise RuntimeError("The surviving guard did not adopt the released movement goal")
        if args.reservation == "allied":
            for guard in guards:
                if f"SEARCH_CONTACT {guard} bs_hunt_and_kill" not in before:
                    raise RuntimeError(f"{guard} did not leave its search on contact")
            pose = rf"testMission: name={successor} health=[1-9]\d* .*?origin=\(([^)]+)\)"
            start = re.search(pose, before)
            finish = re.search(pose, after)
            marker_pose = re.search(rf"testMission: name={point} [^\n]*?origin=\(([^)]+)\)", before)
            if not start or not finish or not marker_pose:
                raise RuntimeError("Missing allied successor or combat-point position")
            positions = [tuple(map(float, sample[1].split())) for sample in (start, finish)]
            destination = tuple(map(float, marker_pose[1].split()))
            gained = math.dist(positions[0], destination) - math.dist(positions[1], destination)
            if gained < 16:
                raise RuntimeError(f"Ally closed only {gained:.1f} units on its reserved point")
            if not re.search(rf"^FOLLOW_POINT {successor} 0 1$", log, re.M):
                raise RuntimeError("The explicit follow order did not release cover and retain Kyle as leader")
            print(f"{successor} closed {gained:.1f} units on the point after reassignment.")
        print(f"{owner} held {point} until death, then {successor} took it.")
        return
    if args.seek_weapon:
        held, _, released = log.partition("\nRELEASE_GUARD")
        first, _, second = held.partition("\nDISTANT_DROP")[2].partition("\nNEAR_DROP")
        item = r"^\s*\d+: item_e11\s+idMoveableItem\s+(\S+)"
        distant = set(re.findall(item, first, re.M))
        near = set(re.findall(item, second, re.M)) - distant
        seeks = re.findall(r"NPC_SEEK_WEAPON actor=receiver item=(\S+) distance=([\d.]+)", released)
        hits = re.findall(r"NPC_RECOVER_WEAPON actor=receiver item=(\S+)", released)
        if args.seek_weapon.startswith("academy") and "name=receiver mission=jk2 effective=jk3" not in log:
            raise RuntimeError("Missing Academy receiver")
        if args.seek_weapon == "academy-flee" and "NPC_RECOVER_WEAPON actor=receiver " not in released.partition("\nEND_FLIGHT")[0]:
            raise RuntimeError("No pickup during flight")
        expected = list(near) + (list(distant) if args.seek_weapon == "taken" else [])
        rival = re.findall(r"NPC_RECOVER_WEAPON actor=rival item=(\S+)", released)
        if (len(distant) != 1 or len(near) != 1 or "NPC_SEEK_WEAPON" in held or not seeks or
                [name for name, _ in seeks] != expected or float(seeks[0][1]) < 90 or hits != expected[-1:] or
                (args.seek_weapon == "direct" and not re.search(r"NPC_SEEK_WEAPON actor=receiver .* direct=1", released)) or
                rival != (list(near) if args.seek_weapon == "taken" else []) or
                "WEAPON_SHOT actor=receiver weapon=weapon_e11 " not in released):
            raise RuntimeError(f"Rifle pursuit failed: distant={distant}, near={near}, seeks={seeks}, pickups={hits}, rival={rival}")
        print(f"Rifle goals after release: {seeks}. Receiver recovered {hits[0]} and fired. Other pickups: {rival}.")
        return
    if args.tower_search:
        if not re.search(r"NPC_WAYPOINT_WAIT actor=scout node=187 ", log):
            raise RuntimeError("Scout did not reach the waypoint inside the open tower")
        print("Scout reached waypoint 187 through the open tower door.")
        return
    if args.turret_target:
        if not re.search(r"^DEFAULT_TARGET 0\b", log, re.M):
            raise RuntimeError("Default Jan acquired an enemy while the script disabled scanning")
        if not re.search(r"^DEFAULT_LEADER_TARGET 1\b", log, re.M):
            raise RuntimeError("Default Jan did not run the follower scan after receiving her leader")
        for name, expected in (("friendly", 0), ("neutral", 0), ("hostile", 1)):
            if not re.search(rf"^TARGET_{name} {expected}\b", log, re.M):
                raise RuntimeError(f"Unexpected turret selection for {name}")
        health = re.findall(r"testMission: name=hostile health=(-?\d+)", log)
        if "WEAPON_SHOT actor=escort weapon=weapon_e11" not in log or not health or int(health[-1]) >= 5000:
            raise RuntimeError(f"Jan selected the hostile turret but failed to damage it: {health}")
        if not re.search(r"^BEFORE_PLAYER_HIT 0\b", log, re.M) or not re.search(r"^AFTER_PLAYER_HIT 1\b", log, re.M):
            raise RuntimeError("Jan failed to inherit the player-hit turret with independent acquisition disabled")
        print(f"Jan ignored friendly and neutral turrets and damaged the hostile turret to {health[-1]} health.")
        return
    if args.weapon_reload:
        saved, _, loaded = re.sub(r"\^[0-9]", "", log).partition("\nWEAPON_LOAD")
        before = saved.partition("\nWEAPON_SAVE")[2]
        after, _, resumed = loaded.partition("\nWEAPON_CONTINUE")
        goal = r'^"weaponPickupGoal"\s+"([1-9]\d*)"'
        if args.academy_weapon_reload and any("name=receiver mission=jk2 effective=jk3" not in part for part in (before, after)):
            raise RuntimeError("The Academy receiver lost its title override")
        original = re.search(goal, before, re.M)
        restored = re.search(goal, after, re.M)
        active = r"testMissionAI: name=receiver .*? goal=dropped_rifle "
        if ("Game Map Init SaveGame" not in before or not original or not restored or original[1] != restored[1]
                or "NPC_SEEK_WEAPON actor=receiver " in loaded
                or not re.search(active, before) or not re.search(active, after)):
            raise RuntimeError("The NPC did not retain its active rifle goal across save/load")
        pickups = re.findall(r"NPC_RECOVER_WEAPON actor=receiver item=(\S+)", resumed)
        if pickups != ["dropped_rifle"] or "WEAPON_SHOT actor=receiver weapon=weapon_e11 " not in resumed:
            raise RuntimeError(f"Expected one recovered rifle and subsequent fire after reload: {pickups}")
        print(f"Restored moving receiver with pickup goal {original[1]}. He reached dropped_rifle and fired.")
        return
    if args.recover_weapon:
        pickups = re.findall(r"NPC_RECOVER_WEAPON actor=receiver item=(\S+) age=(\d+)", log)
        if (len(pickups) != 1 or int(pickups[0][1]) < 3000 or
                not re.search(r"^FRESH_DROP 1\b", log, re.M) or not re.search(r"^AGED_DROP 0\b", log, re.M)):
            raise RuntimeError(f"Failed rifle age, contact or equipment check: {pickups}")
        if args.recover_weapon == "baton":
            section = log.partition("\nAGED_DROP")[2]
            health = re.findall(r"testMission: name=player1 health=(-?\d+)", section)
            if "NPC_BATON_SWING actor=receiver hit=1" not in section or len(health) != 2 or int(health[1]) >= int(health[0]):
                raise RuntimeError("No melee contact with the recovered baton")
        elif f"WEAPON_SHOT actor=receiver weapon=weapon_{args.recover_weapon} " not in log.partition("\nAGED_DROP")[2]:
            raise RuntimeError(f"The guard did not fire his recovered {args.recover_weapon}")
        if args.recover_weapon == "repeater":
            before, cleared, after = log.partition("\nCLEAR_ALT 1")
            shot = "WEAPON_SHOT actor=receiver weapon=weapon_repeater alt="
            if not cleared or "\nSET_ALT 1" not in before or shot + "1" not in before or shot + "0" not in after:
                raise RuntimeError("Expected alternate repeater fire after pickup and primary fire after clearing SET_ALT_FIRE")
        second = log.partition("\nSECOND_DROP")[2].partition("\nDROP_DONE")[0]
        if len(re.findall(rf"^\s*\d+: {pickup}\s+", second, re.M)) != 1:
            raise RuntimeError(f"Expected one {pickup} from the rearmed guard: {second}")
        if args.recover_weapon != "e11" and not re.search(
                rf"NPC_WEAPON_MOUNT actor=receiver attack={args.recover_weapon} model={args.recover_weapon}_world_model joint=rhang_tag_bone\b", log):
            raise RuntimeError("Recovered weapon did not bind to the actor's hand")
        action = "struck Kyle" if args.recover_weapon == "baton" else "fired it"
        print(f"The disarmed guard picked up {pickups[0][0]} at {pickups[0][1]} ms and {action}.")
        return
    if args.surrender:
        if args.academy_surrender and ("BOSS_WEAPON 0" not in log or "name=surrender_guard mission=jk2 effective=jk3" not in log):
            raise RuntimeError("Academy boss surrendered or failed to resolve")
        if not re.search(r"^OFF_WEAPON 0\b", log, re.M) or not re.search(r"^ON_WEAPON 1\b", log, re.M):
            raise RuntimeError("Wounded guard did not keep his weapon with surrender off and yield it with surrender on")
        if not re.search(r"testMissionAnim: name=surrender_guard .*?torso=TORSO_SURRENDER_START", log, re.I):
            raise RuntimeError("Guard did not hold the surrender pose")
        before, _, after = log.partition("\nYIELD_DROP")[2].partition("\nAFTER_DEATH")
        item = r"^\s*\d+: item_e11\s+idMoveableItem\s+(\S+)"
        dropped = re.findall(item, before, re.M)
        if "JKX_DEATH_VOICE surrender_guard " not in before:
            raise RuntimeError("Guard did not enter the death path after surrender")
        if len(dropped) != 1 or re.findall(item, after.partition("\nDROP_END")[0], re.M) != dropped:
            raise RuntimeError("Expected one dropped E-11 to survive the guard's death without duplication")
        print("The wounded guard kept the rifle with optional surrender off, then dropped it and raised his hands.")
        return
    if args.patrol_idle:
        samples = log.partition("\nPATROL_BEGIN")[2].partition("\nPATROL_END")[0]
        if not all(re.search(rf"ST_PATROL_LOOK actor=patrol_guard {axis}=-?[1-9]", samples) for axis in ("yawOffset", "pitch")):
            raise RuntimeError("No independent yaw and pitch decisions from the calm guard")
        if "ST_PATROL_LOOK actor=patrol_officer" in samples or "ST_NOTICE" in samples:
            raise RuntimeError("The officer scanned or an actor left the calm patrol")
        angles = set(re.findall(r"ST_SCAN t=\d+ actor=patrol_guard yaw=([-\d.]+)", samples))
        if len(angles) < 3:
            raise RuntimeError("The guard requested a turn but did not reach three distinct headings")
        poses = re.findall(r"testMissionAnim: name=patrol_officer [^\n]*legsClip=(\S+) torsoClip=(\S+)", samples)
        if not poses or any(clip.lower() != "both_stand4" for pose in poses for clip in pose):
            raise RuntimeError(f"Missing officer patrol pose: {set(poses)}")
        print(f"Guard changed body orientation across {len(angles)} distinct headings; officer held BOTH_STAND4 across {len(poses)} samples.")
        return
    if args.cover_fire and "HIDDEN_0" not in log:
        raise RuntimeError("No covering-fire trial reached loss of sight")
    if args.cover_fire:
        shots = 0
        for point, hidden in re.findall(r"LAST_CLEAR ([^\r\n]*)\s*\nHIDDEN_\d+(.*?)\nEND_HIDDEN", log, re.S):
            expected = tuple(map(float, point.split()))
            for actual, origin, direction in re.findall(
                r"ST_COVER_FIRE .*?actor=q3_stormtrooper_349 point=\(([^)]+)\) muzzle=\(([^)]+)\) direction=\(([^)]+)\) visible=0", hidden
            ):
                measured = tuple(map(float, actual.split()))
                if len(expected) != 3 or any(abs(a - b) > 0.02 for a, b in zip(expected, measured, strict=True)):
                    raise RuntimeError(f"Shot moved off the last clear position {expected}: {measured}")
                muzzle = tuple(map(float, origin.split()))
                aim = tuple(a - b for a, b in zip(expected, muzzle, strict=True))
                cosine = sum(a * b for a, b in zip(aim, map(float, direction.split()), strict=True)) / math.hypot(*aim)
                if cosine < math.cos(math.radians(15)):
                    raise RuntimeError(f"E-11 launch direction missed the remembered firing lane: cosine={cosine}")
                shots += 1
        if not shots:
            raise RuntimeError("No weapon frame emitted a shot toward the last clear position")
        print(f"The guard fired {shots} covering shots toward the recorded position while Kyle was behind cover.")
        return
    if args.flee_order:
        for actor, decision in (("fleer", "node=19 edge=156 moving=1"), ("reverse_guard", "node=19 edge=-1 moving=0")):
            origins = re.findall(rf"testMission: name={actor} health=[1-9]\d* .*?origin=\(([^)]+)\)", log)
            if f"NPC_FLEE actor={actor} {decision}" not in log or len(origins) != 2:
                raise RuntimeError(f"{actor} did not take expected flee branch: {origins}")
            start, end = (tuple(map(float, pos.split())) for pos in origins)
            displacement = math.dist(start[:2], end[:2])
            # The accepted branch runs northeast. With navigation denied the
            # armed fallback moves away from the initial empty goal at world zero.
            expected = (88, 88) if actor == "fleer" else start[:2]
            if displacement < 32 or sum((end[i] - start[i]) * expected[i] for i in range(2)) <= 0:
                raise RuntimeError(f"{actor} moved in the wrong direction: {origins}")
            print(f"{actor}: {decision}, travelled {displacement:.1f} units")
        facing = [tuple(map(float, sample)) for sample in re.findall(
            r"NPC_FLEE_FACING actor=mirror_guard path=([-\d.]+) desired=([-\d.]+) actual=([-\d.]+)", log)]
        settled = [yaw for path, desired, yaw in facing if 25 < path < 120
                   and abs(path + desired) < 5 and abs(path + yaw) < 10]
        origins = re.findall(r"testMission: name=mirror_guard .*?origin=\(([^)]+)\)", log)
        if (len(settled) < 2 or len(origins) < 2 or
                float(origins[-1].split()[1]) > float(origins[0].split()[1]) - 32):
            raise RuntimeError(f"Expected mirrored path yaw and forward travel: {facing}, {origins}")
        print(f"Armed reverse course followed mirrored route yaw at {len(settled)} samples.")
        if log.count("ORDER bs_flee") != 2 or log.count("EXIT bs_wait") != 2:
            raise RuntimeError("Flee or following wait order did not take effect")
        return
    if args.flee_waypoints:
        edges = re.findall(r"NPC_FLEE actor=escape_guard node=(\d+) edge=(\d+) moving=1", log)
        positions = re.findall(r"testMission: name=escape_guard health=[1-9]\d* .*?origin=\(([^)]+)\)", log)
        travel = [tuple(map(float, position.split())) for position in positions]
        if (not edges or len(travel) < 2 or math.dist(travel[0], travel[-1]) < 64
                or "WEAPON_SHOT actor=escape_guard " in log):
            raise RuntimeError("Disarmed guard did not take a waypoint escape without firing")
        print(f"Disarmed guard followed waypoint edges {list(dict.fromkeys(edges))} at {positions}.")
        return
    if args.trapped:
        trial = log.partition("\nTRAPPED_BEGIN")[2].partition("\nTRAPPED_END")[0]
        holds = re.findall(r"testMissionAnim: name=trapped_officer .*?torso=TORSO_SURRENDER_START time=(\d+) start=(\d+)", trial, re.I)
        deadline = re.search(r"SURRENDER_UNTIL (\d+)", trial)
        if len(holds) != 2 or not deadline or not int(holds[0][0]) < int(deadline[1]) < int(holds[1][0]):
            raise RuntimeError("Trapped officer did not sustain surrender across the first timeout")
        if holds[0][1] != holds[1][1]:
            raise RuntimeError("Renewing surrender restarted the torso animation")
        if "WEAPON_SHOT actor=trapped_officer " in trial:
            raise RuntimeError("The disarmed officer fired during surrender")
        print("The grounded officer held the surrender pose and renewed it while escape remained blocked.")
        return
    if args.disarm:
        active = log.partition("\nDISARM_BEGIN")[2].partition("\nDISARM_END")[0]
        if "DISARM_RESULT 1" not in active or not re.search(r"FLEE_DEADLINE [1-9]\d*", active):
            raise RuntimeError("The disarmed officer did not enter timed flight")
        if f"WEAPON_SHOT actor={actor} " in active:
            raise RuntimeError("The disarmed officer fired")
        flight = active.partition("DISARM_RESULT 1")[2]
        if "FLEE_STATE 2" not in flight or not re.search(rf"testMissionAI: name={actor} .*?goal=q3_combat_point_\d+", flight):
            raise RuntimeError("No retreat order to an authored combat point after disarm")
        positions = set(re.findall(rf"testMission: name={actor} health=[1-9]\d* .*?origin=\(([^)]+)\)", active))
        if len(positions) < 2:
            raise RuntimeError("The disarmed officer entered flight but stayed in place")
        print("The disarmed officer entered timed flight, moved and withheld fire.")
        return
    if args.generator or args.alarm_generator:
        verify_generator(log, args.alarm_generator)
        return
    if args.squad_save:
        saved = log.partition("\nSQUAD_SAVE")[2].partition("\nSQUAD_LOAD")[0]
        loaded = log.partition("\nSQUAD_LOAD")[2].partition("\nSQUAD_RESUMED")[0]
        goal = r"testMissionAI: name=q3_stormtrooper_349 .*?goal=(q3_combat_point_\d+)\b"
        before = re.search(goal, saved)
        after = re.search(goal, loaded)
        if not before or not after or before[1] != after[1]:
            raise RuntimeError("The guard's pending movement goal was absent or changed across reload")
        ownership = r"ST_SQUAD [^\n]+?commander=(\S+).*?goal=(\S+) state=(\d+) point=(\d+)"
        previous = re.findall(ownership, log.partition("\nSQUAD_SAVE")[0])
        resumed = re.search(ownership, loaded)
        if not previous or not resumed or previous[-1] != resumed.groups() or resumed[2] != before[1]:
            raise RuntimeError("Squad commander, state or combat-point reservation changed across reload")
        if "WEAPON_SHOT actor=q3_stormtrooper_349 " not in loaded:
            raise RuntimeError("Missing post-load guard fire")
        print(f"The guard resumed its order for {before[1]} and fired after reload.")
        return
    if args.officer:
        notice = re.search(rf"ST_NOTICE t=\d+ actor={actor} target=(\S+)", log)
        if not notice:
            raise RuntimeError("The grey officer did not acquire an opponent")
        if f"ST_HOLSTER actor={actor} " not in log[:notice.start()] or f"ST_DRAW actor={actor} weapon=bryar" not in log[notice.end():]:
            raise RuntimeError("The grey officer did not holster his pistol on patrol and draw it after acquisition")
        patrol = rf"testMissionAI: name={actor} .*?goal=q3_navgoal_\d+"
        movement = officer_movement(log[notice.end():], actor, notice[1])
        if not re.search(patrol, log[:notice.start()]) or movement is None:
            raise RuntimeError("Missing transition from authored patrol to pursuit or an owned squad combat point")
        if f"WEAPON_SHOT actor={actor} weapon=weapon_bryar" not in log:
            raise RuntimeError("The grey officer never fired his sidearm")
        positions = set(re.findall(rf"testMission: name={actor} health=[1-9]\d* .*?origin=\(([^)]+)\)", log))
        if len(positions) < 2:
            raise RuntimeError("No movement observed for the living officer")
        print(f"The officer drew his pistol against {notice[1]}, moved through {len(positions)} positions ({movement}), and fired.")
        return
    if args.shuttle:
        rates = dict(re.findall(r"^TURN_(RIGHT|DOWN|STILL) ([-.\d]+)", log, re.M))
        if rates.keys() != {"RIGHT", "DOWN", "STILL"} or not float(rates["RIGHT"]) > 0 > float(rates["DOWN"]) or float(rates["STILL"]) != 0:
            raise RuntimeError(f"Incorrect signed usercmd sight contribution: {rates}")
        if "Could not load trooper sight grid" in log:
            raise RuntimeError("The staged source visibility grid was unavailable")
        if not re.search(r"ST_NOTICE t=\d+ actor=q3_stormtrooper_349 target=player1", log):
            raise RuntimeError("No natural acquisition by the shuttle guard")
        if "WEAPON_SHOT actor=q3_stormtrooper_349 weapon=weapon_e11" not in log:
            raise RuntimeError("The shuttle guard spotted the player but did not fire")
        print("The shuttle guard acquired the player and fired without a scripted enemy assignment.")
        return
    if args.weapons:
        _, primary, alternate, tail = re.split(r"^E11_(?:PRIMARY|ALTERNATE|END)[ \t]*$", log, maxsplit=3, flags=re.M)
        ammo = [int(re.search(r"testMissionWeapon: .*available=(\d+)", part)[1]) for part in (primary, alternate, tail)]
        for idx, (part, delay, cost) in enumerate(((primary, 350, 1), (alternate, 150, 2))):
            times = list(map(int, re.findall(r"E11_LAUNCH time=(\d+) shooter=player1 speed=2300 damage=20", part)))
            if len(times) < 2 or any(abs(t - times[0] - i * delay) >= 16 for i, t in enumerate(times)):
                raise RuntimeError(f"E-11 refire times {times} for {delay} ms cadence")
            if ammo[idx] - ammo[idx + 1] != cost * len(times):
                raise RuntimeError(f"E-11 ammo {ammo}, shots {times}")
        # The opening camera hides Kyle. Assign him only after control returns, in front of the guard.
        if "BASE_CHECK TARGET 1" not in log:
            raise RuntimeError("Shuttle guard rejected Kyle as the E-11 target")
        for speed, damage in ((1150, 6), (1150, 12), (1610, 16)):
            if f"shooter=q3_stormtrooper_349 speed={speed} damage={damage}" not in log:
                raise RuntimeError(f"Missing guard E-11 launch at {speed} units/s and {damage} damage")
        drained = re.split(r"^E11_DRAIN(?:_END)?[ \t]*$", log, maxsplit=2, flags=re.M)[1]
        if "testMissionAmmo: type=ammo_blaster amount=1" not in drained or "testMissionPlayer:" not in drained:
            raise RuntimeError("Out-of-ammo alternate fire spent the final blaster cell")
        if not re.search(r"testMissionPlayer: .* weapon=8 ", drained):
            raise RuntimeError("Dry E-11 failed to select the loaded rocket launcher")
        for actor, expected in (("head_target", -10), ("body_target", 10)):
            health = list(map(int, re.findall(rf"testMission: name={actor} health=(-?\d+)", log)))
            if health != [30, expected]:
                raise RuntimeError(f"E-11 single shot against {actor}: {health}, expected [30, {expected}]")
        last = log.partition("\nBRYAR_LAST_CELL")[2].partition("\nBRYAR_LAST_DONE")[0]
        if not re.search(r"BRYAR_LAUNCH time=\d+ shooter=player1 speed=1800 damage=14", last) or not re.search(
                r"testMissionPlayer: .* weapon=8 ", last):
            raise RuntimeError("One-cell Bryar charge or empty-weapon selection failed")
        for name, damage in (("pistol_head", 28), ("pistol_body", 14)):
            if not re.search(rf"DBG_DAMAGE .*victim=\d+:{name}:.*attacker=0:player1:idPlayer def=damage_bryar_player base=14 final={damage} ", log):
                raise RuntimeError(f"Bryar hit location failed on {name}")
        bryar = log.partition("\nBRYAR_BEGIN")[2].partition("\nBRYAR_END")[0]
        charges = re.split(r"^BRYAR_(?:LEVEL_[1-5]|PRIMARY)[ \t]*$", bryar, flags=re.M)
        cells = [int(re.search(r"testMissionAmmo: type=ammo_blaster amount=(\d+)", part)[1]) for part in charges]
        for level in range(1, 6):
            damage = re.findall(r"BRYAR_LAUNCH time=\d+ shooter=player1 speed=1800 damage=(\d+)", charges[level])
            if damage != [str(14 * level)] or cells[level - 1] - cells[level] != level:
                raise RuntimeError(f"Bryar level {level}: damage {damage}, reserves {cells}")
        primary_times = list(map(int, re.findall(r"BRYAR_LAUNCH time=(\d+) shooter=player1 speed=1800 damage=14", charges[-1])))
        if len(primary_times) != 3 or cells[-2] - cells[-1] != 3 or any(
                abs(t - primary_times[0] - i * 400) >= 16 for i, t in enumerate(primary_times)):
            raise RuntimeError(f"Bryar primary refire {primary_times}, reserves {cells}")
        if not re.search(r"BRYAR_LAUNCH time=\d+ shooter=q3_combat_actor_spawner_350_actor speed=1800 damage=14", log):
            raise RuntimeError("The Imperial officer did not launch a physical Bryar bolt")
        print(f"Bryar passed: charge levels 1-5, reserves {cells}, primary times {primary_times}.")
        door = log.partition("\nJAN_DOOR_BEGIN")[2].partition("\nJAN_DOOR_END")[0]
        for weapon, mode in (("e11", 0), ("e11", 1), ("repeater", 0)):
            if f"WEAPON_CUE actor=player1 weapon=weapon_{weapon} alt={mode}" not in log:
                raise RuntimeError(f"Missing player {weapon} shot in mode {mode}")
        if door.count("WEAPON_SHOT actor=q3_jan_347 weapon=weapon_e11 alt=1") < 2:
            raise RuntimeError("Jan did not fire an alternate E-11 burst during the scripted firing window")
        unarmed, rearmed = log.split("\nJAN_DISARMED", 1)[1].split("\nJAN_REARM", 1)
        rearmed, released = rearmed.split("\nJAN_RELEASE", 1)
        released = released.split("\nJAN_FINISHED", 1)[0]
        jan_shot = "WEAPON_SHOT actor=q3_jan_347 "
        if ("PENDING_FIRE 1" not in unarmed or jan_shot in unarmed or "RESTORE_E11 1" not in rearmed
                or rearmed.count(jan_shot + "weapon=weapon_e11 alt=1") < 2 or jan_shot in released):
            raise RuntimeError("Jan's scripted fire order failed across disarm, rearm, or release")
        if "WEAPON_SHOT actor=q3_stormtrooper_349 weapon=weapon_e11 alt=0" not in log:
            raise RuntimeError("The guard did not fire its E-11 at the designated enemy")
        print(f"E-11 passed: head 30 -> -10, torso 30 -> 10, reserve {ammo}, all three guard launch speeds/damage, Jan door burst and guard fire.")
        return
    # listEntities prints the registered C++ class of the live instance.
    for name, cls in (("q3_jan_347", "jkxNPC"), ("q3_stormtrooper_349", "jkxStormtrooper"),
                      ("dispatch_default_imperial", "jkxStormtrooper"), ("dispatch_base_security_officer", "jkxStormtrooper")):
        if not re.search(rf"^\s*\d+:\s+\S+\s+{cls}\s+{name}\s*$", log, re.M):
            raise RuntimeError(f"Missing live {cls} instance for {name}")
    for name, state in (("ordinary", "bs_follow_leader"), ("scene", "bs_cinematic"),
                        ("kyle_actor", "bs_cinematic"), ("seeker_class", ""), ("assigned", "bs_wait"),
                        ("unassigned", "")):
        if f"ALLY_INIT {name} 1 state={state}" not in log.splitlines():
            raise RuntimeError(f"Wrong initial leader or behavior for {name}")
    for marker in ("VIEW_PITCH above 44", "VIEW_PITCH below -44", "DIRECT_PITCH 350 10",
                   "DIRECT_PITCH 1 -1", "DIRECT_PITCH 0 0", "GUARD_PITCH -29"):
        if marker not in log.splitlines():
            raise RuntimeError(f"Missing pitch result {marker}; see {profile}/jkx/logs/{label}.log")
    expected = ["jkxNPC", "1", "1", "176", "1", "1"]
    for index, value in enumerate(expected):
        if f"JAN_CHECK_{index} {value}" not in log.splitlines():
            raise RuntimeError(f"Jan check {index} failed. See {profile}/jkx/logs/{label}.log")
    print("Jan spawned, bound her voice, accepted a follow distance, and acquired the player as leader.")


if __name__ == "__main__":
    main()
