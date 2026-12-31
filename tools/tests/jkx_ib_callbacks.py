# Copyright (C) 2026 JKX
"""Check installed Outcast and Academy ICARUS bindings through their live receivers."""
import argparse
from pathlib import Path
import re
import time

import jkx_ib_cast as cast
import jkx_ib_machinery as machinery
import jkx_ib_outcast_cast as outcast_cast
import jkx_ib_pivots as pivots
import jkx_ib_receivers as receivers
import jkx_ib_ugnaught as ugnaught
from jkx_installed_gameplay import isolated_saves
from jkx_setup_recipes import CLIENT, ROOT, RUNTIME, native_run, staged_catalog


MAPS = ("kejim_base", "kejim_post", "doom_detention", "artus_topside")
OFFICER = "q3_combat_actor_spawner_192_actor"
AMBUSH = {145: 1, 2157: 2, 2158: 4, 2159: 3, 2160: 5, 2161: 6}
SKIP = "scripts/cinematics/cinematic1_skip.ibi"

# Retrieve the actual dropped item from the carrier. Move Kyle to it and
# let normal pickup and panel use prove that the correct key was granted.
BASE = """
void ibKey() {
    entity corpse = sys.getEntity("q3_combat_actor_spawner_192_actor");
    entity item;
    if (!corpse || !corpse.getIntKey("authored_kill") || !corpse.getIntKey("corpseKeyItem")) { return; }
    item = sys.getEntity("*" + (corpse.getIntKey("corpseKeyItem") & 4095));
    if (!item || item.getKey("corpse_key") != item.getKey("dropOwner")) { return; }
    sys.println("IB_DROP " + item.getKey("inv_security_key") + " " + item.getKey("dropped"));
    $player1.setOrigin(item.getOrigin());
}
void ibPanel() {
    entity panel = sys.getEntity("q3_base_security_panel_193");
    if (panel) { sys.println("IB_PANEL " + panel.getFloatKey("security_unlocked")); }
}
"""

# SP_target_speaker starts flag 1 loops itself. Only sound1 is toggled by
# cinematic1_sounds. The opening skip removes both receivers by name.
POST = """
void ibSpeakers() {
    entity first = sys.getEntity("q3_noise_1742");
    entity second = sys.getEntity("q3_noise_1743");
    if (!first || !second) { return; }
    sys.println("IB_LOOPS " + first.getFloatKey("speaker_loop") + " " +
                second.getKey("source_targetname") + " " + second.getFloatKey("speaker_loop"));
}
"""

TOPSIDE = """
void ibWalker() {
    entity walker = sys.getEntity("q3_vehicle_190");
    if (!walker || !walker.jkxTaskBound("go1", "icarus_group_vehicle_spawn_190_269") ||
        !walker.jkxTaskBound("go2", "icarus_group_vehicle_spawn_190_345")) { return; }
    sys.println("IB_WALKER " + walker.getKey("scriptName_SET_SPAWNSCRIPT") + " " +
                walker.getKey("vehicle_spawn_function") + " " + walker.getFloatKey("heavy_weapon_only"));
}
"""


def ambush_script():
    rows = ["void ibSquad() {", "    entity guard;"]
    for source, alias in AMBUSH.items():
        task, binding = ("go_ambush6", "2161_248") if alias == 6 else ("go1", "145_247")
        rows += [f'    guard = sys.getEntity("q3_combat_actor_spawner_{source}_actor");',
                 '    if (!guard) { return; }',
                 f'    if (guard.jkxTaskBound("{task}", "icarus_group_spawn_{binding}")) {{',
                 f'        sys.println("IB_GUARD {source} " + guard.getKey("source_script_targetname"));',
                 '    }']
    return "\n".join(rows + ["}", ""])


def sequence(scene, unit):
    rows = ["developer 1", "d_icarus 2", "g_skill 1", "com_skipLoadingContinue 1",
            "com_loadingContinueAutoAdvance 1", "com_showFPS 1", "com_showLightCount 1",
            "devmap jk2/" + scene, "waitMsec 600", "fs_debug 1",
            f"touchFile maps/jk2/{scene}.script", "fs_debug 0"]
    if scene == "kejim_post":
        source = POST
        rows += [f"testMission call ibSpeakers {unit}", "wait 4"]
        rows += ["waitMsec 500", f'testMission skipIf "{SKIP}"'] * 16
        rows += ["testMission q3_noise_1742", "testMission q3_noise_1743"]
    elif scene == "artus_topside":
        source = TOPSIDE
        rows += ["waitMsec 2400", "testMission q3_vehicle_190", f"testMission call ibWalker {unit}"]
    elif scene == "kejim_base":
        source = BASE
        rows += ["waitMsec 1800", "notarget", "god", f"testMission {OFFICER}",
                 "trigger q3_base_security_panel_193", "wait 5", f"testMission call ibPanel {unit}",
                 "wait 4", "trigger q3_runner_152", "waitMsec 1200", f"testMission {OFFICER}",
                 "testMission call ibKey", "waitMsec 900", "trigger q3_base_security_panel_193",
                 "wait 5", "testMission call ibPanel"]
    else:
        source = ambush_script()
        children = [f"testMission q3_combat_actor_spawner_{n}_actor" for n in AMBUSH]
        # Use the actual trigger_once, not the runner or the six spawners.
        rows += ["waitMsec 1800", "notarget", "god", *children, "trigger q3_trigger_147",
                 "waitMsec 900", *children, f"testMission call ibSquad {unit}"]
    return source, rows + ["wait 10", "echo IB_DONE", "quit", ""]


def check_actor(scene, log):
    def require(pattern):
        if not re.search("^" + pattern, log, re.M | re.I):
            raise RuntimeError(f"{scene} missing {pattern}")

    if scene == "kejim_base":
        require(f"testMission: missing={OFFICER}\\b")
        require(f"testMission: name={OFFICER} health=0\\b")
        require(rf"testMissionAnim: name={OFFICER} .*allClip=BOTH_DEAD9\b")
        require(r"IB_DROP key4 1\b")
        if re.findall(r"^IB_PANEL ([01])\b", log, re.M) != ["0", "1"]:
            raise RuntimeError("Panel did not change from denied to accepted on recovery of key4")
    elif scene == "kejim_post":
        require(r"IB_LOOPS 0(?:\.0+)? cin1_sound2 1\b")
        if log.count("testMission: skipped " + SKIP) != 1:
            raise RuntimeError("Opening skip was not consumed once")
        for speaker in (1742, 1743):
            require(rf"testMission: missing=q3_noise_{speaker}\b")
    elif scene == "artus_topside":
        require(r"testMission: name=q3_vehicle_190 health=2000\b")
        require(r"IB_WALKER artus_topside/atst_start icarus_vehicle_spawn_190 1\b")
    else:
        for source, alias in AMBUSH.items():
            name = f"q3_combat_actor_spawner_{source}_actor"
            require(rf"testMission: missing={name}\b")
            require(rf"testMission: name={name} health=[1-9]\d* hidden=0\b")
            require(rf"IB_GUARD {source} ambush_st{alias}\b")


# Activate the actual map owners (Raven's Use_Multi), without substituting
# functions or relying on a particular route through earlier encounters.
PROBES = {
    "ns_starpad": """
void ibProbe() {
    entity gate = sys.getEntity("q3_trigger_357");
    entity door = sys.getEntity("q3_door_224");
    entity cue = sys.getEntity("q3_runner_170");
    if (!gate || !door || !cue || !gate.getFloatKey("require_use") ||
        gate.getFloatKey("trigger_retired") || cue.getFloatKey("count") != 1) { return; }
    vector ibStartOrigin = door.getOrigin();
    gate.activate($player1);
    sys.wait(1.5);
    vector delta = door.getOrigin() - ibStartOrigin;
    sys.println("IB_HANGAR " + delta + " cue " + cue.getFloatKey("count"));
    if (gate.getFloatKey("trigger_retired") && delta_x < -1 && cue.getFloatKey("count") == 0) {
        sys.println("IB_PASS ns_starpad");
    }
}
""",
    "cairn_assembly": """
void ibProbe() {
    entity gate = sys.getEntity("q3_trigger_22");
    entity kyle = sys.getEntity("player1");
    if (!gate || !kyle || gate.getFloatKey("trigger_retired")) { return; }
    float before = kyle.getFloatKey("voiceTaskToken");
    gate.activate(kyle);
    sys.wait(0.5);
    float first = kyle.getFloatKey("script_voice_runner_22_42");
    sys.println("IB_CAREFUL " + first);
    if (!gate.getFloatKey("trigger_retired") || !first || first == before ||
        kyle.getFloatKey("script_voice_runner_22_147")) { return; }
    sys.wait(9);
    float second = kyle.getFloatKey("script_voice_runner_22_147");
    sys.println("IB_BLOCKING " + second);
    if (second && second != first) { sys.println("IB_PASS cairn_assembly"); }
}
""",
    "ns_hideout": """
float ibCart(entity cart, string destination, string variable, float expected) {
    entity tag = sys.getEntity(destination);
    if (!cart || !tag || cart.jkxGetFloatVar(variable) == expected) { return 0; }
    vector ibStartOrigin = cart.getOrigin();
    cart.activate($player1);
    sys.wait(1.5);
    float state = cart.jkxGetFloatVar(variable);
    sys.println("IB_CART " + destination + " " + cart.getOrigin() + " state " + state);
    if (state != expected || cart.getKey("script_move_task") != "" ||
        sys.vecLength(ibStartOrigin - cart.getOrigin()) < 1 ||
        sys.vecLength(tag.getOrigin() - cart.getOrigin()) > 0.1) { return 0; }
    return 1;
}
void ibProbe() {
    entity first = sys.getEntity("q3_door_69");
    entity second = sys.getEntity("q3_door_67");
    if (!ibCart(first, "q3_ref_tag_cart1_open", "cart1_open", 1)) { return; }
    if (!ibCart(second, "q3_ref_tag_cart2_open", "cart2_open", 1)) { return; }
    if (!ibCart(second, "q3_ref_tag_cart2_close", "cart2_open", 0)) { return; }
    if (!ibCart(first, "q3_ref_tag_cart1_close", "cart1_open", 0)) { return; }
    sys.println("IB_PASS ns_hideout");
}
""",
    # Retail fly_area4 supplies parm1=2. Select the fourth branch explicitly.
    # UseFrom records the immediate sender even on an empty program slot.
    # This proves dispatch, not playback of the absent fly_overs4.ibi.
    "yavin_canyon": """scriptEvent entity jkxAffectReceiver(string target);
float ibSquadReady(string triggerName, string spawnName, string aliasName) {
    entity gate = sys.getEntity(triggerName);
    entity pending = sys.getEntity(spawnName);
    if (!gate || !pending || pending.getKey("spawn_actor_alias") != aliasName) { return 0; }
    // The opening AFFECTs run before the squad triggers. A paused spawner
    // cannot receive orders issued to the future walker's script name.
    if ($player1.jkxAffectReceiver(aliasName)) { return 0; }
    return 1;
}
float ibSquad(string spawnName, string aliasName) {
    entity walker = $player1.jkxAffectReceiver(aliasName);
    if (!walker || walker.getKey("source_targetname") != aliasName || walker.getHealth() <= 0) { return 0; }
    if (sys.getEntity(spawnName)) { return 0; }
    sys.println("IB_SQUAD " + aliasName + " " + walker.getName());
    return 1;
}
void ibProbe() {
    entity source = sys.getEntity("q3_runner_305");
    entity receiver = sys.getEntity("q3_runner_377");
    if (!source || !receiver || !receiver.getFloatKey("missing_use_script") ||
        receiver.getKey("function") != "" || receiver.getKey("script_enemy") != "") { return; }
    if (!source.jkxTextVar("fly_area", 3, "4")) { return; }
    if (source.getFloatKey("count") > 0) { source.activate($player1); }
    sys.wait(7);
    sys.println("IB_FLYOVER " + source.jkxGetFloatVar("fly_area") + " sender " + receiver.getKey("script_enemy"));
    if (source.jkxGetFloatVar("fly_area") != 4 || receiver.getKey("script_enemy") == "" ||
        receiver.getKey("function") != "") { return; }
    // SQ1's trooper 148 starts inside trigger 188. Check every dormant
    // alias before the first spawn and fire downstream gates first.
    if (!ibSquadReady("q3_trigger_69", "q3_vehicle_71", "atst1")) { return; }
    if (!ibSquadReady("q3_trigger_188", "q3_vehicle_72", "atst2")) { return; }
    if (!ibSquadReady("q3_trigger_189", "q3_vehicle_73", "atst3")) { return; }
    if (!ibSquadReady("q3_trigger_210", "q3_vehicle_42", "atst4")) { return; }
    entity gate = sys.getEntity("q3_trigger_210");
    gate.activate($player1);
    gate = sys.getEntity("q3_trigger_189");
    gate.activate($player1);
    gate = sys.getEntity("q3_trigger_188");
    gate.activate($player1);
    gate = sys.getEntity("q3_trigger_69");
    gate.activate($player1);
    sys.wait(0.5);
    if (!ibSquad("q3_vehicle_71", "atst1")) { return; }
    if (!ibSquad("q3_vehicle_72", "atst2")) { return; }
    if (!ibSquad("q3_vehicle_73", "atst3")) { return; }
    if (!ibSquad("q3_vehicle_42", "atst4")) { return; }
    sys.println("IB_PASS yavin_canyon");
}
""",
}


# g_trigger.cpp Use_Multi enters the same multi_trigger path as player touch.
# Use the brush, never the child spawner or its generated use function.
HOTH = """scriptEvent entity jkxAffectReceiver(string target);
void ibReady() {
    entity gate = sys.getEntity("q3_vehicle_436");
    if (!gate) { return; }
    if ($player1.jkxAffectReceiver("atst")) { return; }
    if (gate.getKey("count") == "1") { sys.println("IB_READY"); }
}
void ibGuard() {
    entity walker = $player1.jkxAffectReceiver("atst");
    if (!walker) { return; }
    if (sys.getEntity("q3_vehicle_436")) { return; }
    sys.println("IB_GUARD " + walker.getHealth() + " chase=" + walker.getKey("chaseEnemies"));
    if (walker.getHealth() != 2000 || walker.getKey("chaseEnemies") != "0") { return; }
    if (walker.getKey("walkerGoalName") == "") { sys.println("IB_SPAWN"); }
}
void ibBoard() {
    $player1.enterVehicle(sys.getEntity("q3_emplaced_525"));
}
void ibAttack() {
    entity walker = $player1.jkxAffectReceiver("atst");
    entity gun = sys.getEntity("q3_emplaced_525");
    if (!walker || !gun) { return; }
    sys.println("IB_ORDER " + walker.getKey("behavior") + " " + walker.getKey("walkerGoalName"));
    if (gun.getFloatKey("emplaced_delay") > 0 && walker.getKey("behavior") == "bs_cinematic"
        && walker.getKey("walkerGoalName") == "AT_ST_Ewebattack") { sys.println("IB_ATTACK"); }
}
"""

# g_target.cpp spends a runner use before starting the program. The missing
# retail IBI must not cost us the receiver, or a usable with the same alias.
SOUR = """
void ibSample() {
    entity runner = sys.getEntity("q3_runner_23");
    if (!runner || runner.getKey("missing_use_script") != "1") { return; }
    sys.println("IB_SOUR " + runner.getKey("count") + " " + runner.getKey("scriptName_SET_USESCRIPT"));
}
"""

FIELDS = ((112, 113, 116), (117, 118, 121), (125, 126, 127))
ROGUE = """
void ibField(string key, entity counter, entity runner, entity field) {
    if (!counter || !runner || !field || runner.getKey("missing_use_script") != "1") { return; }
    if (runner.getKey("scriptName_SET_USESCRIPT") != "t3_rogue/field_off") { return; }
    sys.println("IB_FIELD " + key + " " + counter.getKey("counter_remaining") + " "
                + runner.getKey("count") + " " + field.isHidden());
}
void ibSample() {
""" + "".join(
    f'    ibField("{counter}", sys.getEntity("q3_relay_{counter}"), sys.getEntity("q3_runner_{runner}"), '
    f'sys.getEntity("q3_usable_{field}"));\n' for counter, runner, field in FIELDS
) + "}\n"

# Four trigger_multiple brushes have neither a callback nor a destination.
# Check the empty slots and exercise their neighbours through Use_Multi.
# Read the actual worldspawn selection (ENTITYNUM_WORLD), even when muted.
VJUN = """
void ibAmbient() {
    entity ibWorld = sys.getEntity("*4094");
    if (ibWorld) { sys.println("IB_AMBIENT " + ibWorld.getKey("ambient_current")); }
}
"""
AMBIENTS = {
    "vjun2": ((233, "windmix1"), (235, "powercore")),
    "vjun3": ((253, "quietroom"), (255, "doom_tiebay")),
}
EMPTY = {"vjun2": (234, 1355, 1357), "vjun3": (254,)}
T544 = tuple(f"q3_combat_actor_spawner_{i}_actor" for i in (834, 835, 837, 838, 840))
CASES = {"hoth2": HOTH, "t1_sour": SOUR, "t2_rogue": ROGUE, "vjun2": VJUN, "vjun3": VJUN}


def commands(level, unit):
    yield from ["developer 1", "d_icarus 2", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
                "com_showFPS 1", "com_showLightCount 1", "devmap jk3/" + level, "waitMsec 16000", "notarget", "god",
                "fs_debug 1", f"touchFile maps/jk3/{level}.script", "fs_debug 0"]
    if level in AMBIENTS:
        for source in EMPTY[level]:
            yield f"testMission q3_trigger_{source}"
        for source, _ in AMBIENTS[level]:
            yield from [f"trigger q3_trigger_{source}", "wait 4", f"testMission call ibAmbient {unit}", "wait 4"]
            unit = ""
        if level == "vjun2":
            # Only the middle brush (1356) activates the t544 squad here.
            children = [f"testMission {actor}" for actor in T544]
            yield from [*children, "trigger q3_trigger_1356", "waitMsec 1200", *children]
    elif level == "hoth2":
        # g_emplaced.cpp EMPLACED_PLAYERUSE checks the actual driver. Approach
        # from behind facing the authored yaw before entering the native seat.
        yield from [f"testMission call ibReady {unit}", "wait 6", "trigger q3_trigger_312", "waitMsec 800",
                    "testMission call ibGuard", "wait 6", "setviewpos 3196 -1262 1090 0 135 0", "waitMsec 400",
                    "testMission call ibBoard", "waitMsec 500", "testMission call ibAttack"]
    else:
        yield from [f"testMission call ibSample {unit}", "wait 6"]
        gates = ["q3_trigger_24"] if level == "t1_sour" else [f"q3_relay_{c}" for c, _, _ in FIELDS]
        for gate in gates:
            yield from ["trigger " + gate, "waitMsec 400", "testMission call ibSample", "wait 6"]
    yield from ["wait 10", "echo IB_DONE", "quit"]


def check_academy(level, log):
    if level in AMBIENTS:
        for source in EMPTY[level]:
            if not re.search(rf"^testMission: missing=q3_trigger_{source}\b", log, re.M):
                raise RuntimeError(f"Unexpected receiver for empty {level} trigger {source}")
        rows = re.findall(r"^IB_AMBIENT (\w+)$", log, re.M)
        if rows != [sound for _, sound in AMBIENTS[level]]:
            raise RuntimeError(f"{level} ambient transitions: {rows}")
        if level == "vjun2":
            for actor in T544:
                before = re.search(rf"^testMission: missing={actor}\b", log, re.M)
                after = re.search(rf"^testMission: name={actor} health=[1-9]\d* hidden=0\b", log, re.M)
                if not before or not after or before.start() >= after.start():
                    raise RuntimeError(f"Trigger 1356 did not spawn {actor}")
    elif level == "hoth2":
        rows = re.findall(r"^IB_(READY|SPAWN|ATTACK)$", log, re.M)
        if rows != ["READY", "SPAWN", "ATTACK"]:
            raise RuntimeError(f"Walker or E-Web handoff failed: {rows}")
    elif level == "t1_sour":
        rows = re.findall(r"^IB_SOUR (\d+) falcon_obj$", log, re.M)
        if rows != ["1", "0"]:
            raise RuntimeError(f"Trigger 24 did not reach missing-program receiver 23: {rows}")
    else:
        for index, (counter, runner, field) in enumerate(FIELDS):
            rows = re.findall(rf"^IB_FIELD {counter} (\d+) (\d+) ([01])(?:\.0+)?$", log, re.M)
            if rows != [("1", "1", "0")] * (index + 1) + [("0", "0", "1")] * (len(FIELDS) - index):
                raise RuntimeError(f"Counter {counter}, runner {runner}, usable {field} states: {rows}")


GROUPS = {level: group for group in (machinery, receivers, cast, outcast_cast, ugnaught) for level in group.CASES}
GROUPS["cairn_bay"] = pivots


def probe(level, unit):
    if level in GROUPS:
        group = GROUPS[level]
        return group.CASES[level], list(group.commands(level, unit))
    if level in MAPS:
        return sequence(level, unit)
    if level in CASES:
        return CASES[level], list(commands(level, unit))
    return PROBES[level], [
        "developer 1", "d_icarus 2", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
        "com_showFPS 1", "com_showLightCount 1", "g_skill 0", "devmap jk2/" + level, "waitMsec 16000",
        "notarget", "god", "timescale 1", "fs_debug 1", f"touchFile maps/jk2/{level}.script", "fs_debug 0",
        f"testMission call ibProbe {unit}", "waitMsec 11000", "echo IB_DONE", "quit",
    ]


def run(q4, profile, level):
    title = "jk3" if level in CASES or level in receivers.CASES or level in ("kor2", "t2_trip") else "jk2"
    cache = profile / "setup/content"
    bank = cache / f"jkx/maps_{title}.pk4"
    if not bank.is_file():
        raise FileNotFoundError(bank)
    label = f"ib11_{level}_{time.time_ns()}"
    unit = profile / "jkx/configs" / (label + ".script")
    unit.parent.mkdir(parents=True, exist_ok=True)
    cfg = unit.with_suffix(".cfg")
    script_path = f'"configs/{unit.name}"'
    source, rows = probe(level, script_path)
    if level in pivots.CASES and GROUPS.get(level) is not pivots:
        source, rows = pivots.extend(level, script_path, source, rows)
    print(profile / "jkx/logs" / (label + ".log"), flush=True)
    # Cairn needs logical voice channels. The shared launcher mutes both volumes.
    launch = ["+set", "jkx_configured", "1", "+set", "jkx_enhanceModel", "original",
              "+set", "sys_allowMultipleInstances", "1", "+set", "win_allowMultipleInstances", "1",
              "+set", "r_vkHiddenWindowPresent", "0", "+set", "in_nograb", "1",
              "+set", "s_noSound", "0" if level in ("cairn_assembly", "doom_comm", "yavin_final", "t3_stamp") else "1",
              "+set", "logFile", "1", "+set", "in_mouse", "0", "+set", "in_joystick", "0",
              "+set", "r_screen", "1", "+set", "r_mode", "-1", "+set", "r_windowWidth", "1280",
              "+set", "r_windowHeight", "720", "+exec", "configs/" + cfg.name]
    created = []
    try:
        for path, body in ((unit, source), (cfg, "\n".join(rows) + "\n")):
            with path.open("x", encoding="ascii") as output:
                created.append(path)
                output.write(body)
        log = native_run(CLIENT, RUNTIME, q4, profile, cache, label, launch, 900,
                         visible=False, render_api="vulkan", script_quits=True,
                         cinematics=level in ("kejim_post", "valley", "doom_comm", "yavin_final", "t3_stamp", "t2_trip"))
    finally:
        for path in created:
            path.unlink(missing_ok=True)
    paths = re.findall(rf"idFileSystem::OpenFileRead: maps/{title}/{level}\.script \(found in '([^']+)'\)", log)
    if not paths or any(Path(path).resolve() != bank for path in paths):
        raise RuntimeError(f"Unexpected {level} script origin: {paths}")
    print("\n".join(line for line in log.splitlines() if line.startswith("IB_")), flush=True)
    if not re.search(r"^IB_DONE\b", log, re.M) or re.search(r"^(?:FATAL|ERROR):", log, re.M):
        raise RuntimeError(f"{level} did not finish cleanly")
    if level in GROUPS:
        GROUPS[level].check(level, log)
    elif level in MAPS:
        check_actor(level, log)
    elif level in CASES:
        check_academy(level, log)
    elif f"IB_PASS {level}" not in log:
        raise RuntimeError(f"Installed trigger sequence failed for {level}")
    if level in pivots.CASES and GROUPS.get(level) is not pivots:
        pivots.check(level, log)
    print(level, "passed", flush=True)


def main():
    levels = (*MAPS, *PROBES, *CASES, *GROUPS)
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--profile", type=Path, required=True)
    parser.add_argument("--maps", nargs="+", choices=levels, default=levels)
    args = parser.parse_args()
    profile = args.profile.resolve(strict=True)
    if not profile.is_relative_to((ROOT / ".tmp").resolve()) or not (profile / "setup/setup.cfg").is_file():
        parser.error("Use an existing isolated .tmp test profile with a managed installation")
    failed = []
    with staged_catalog(), isolated_saves(profile):
        for level in args.maps:
            try:
                run(args.q4.resolve(strict=True), profile, level)
            except RuntimeError as error:
                print(level, error, flush=True)
                failed.append(level)
    if failed:
        raise SystemExit("Failed: " + ", ".join(failed))


if __name__ == "__main__":
    main()
