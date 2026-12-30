"""Exercise saved NPC_Begin reservations, delayed use and AFFECT identity on Pit."""

import argparse
from pathlib import Path
import re
import time

from jkx_installed_gameplay import CLIENT, ROOT, RUNTIME, isolated_saves, native_run


# Install the observation thread only after loading. The save must rely solely on
# game event state for pending retries, with no test script preserving the actors.
DRIVER = """scriptEvent entity jkxAffectReceiver(string target);
scriptEvent entity jkxRouteAffect(string target, string source, entity keeper, string group);
scriptEvent void jkxAffect(string target, string callback, string source);

scriptEvent float jkxSetScriptField(string field, string value);

void sharedSlot(entity receiver) {
    sys.println("IB_USE " + receiver.getKey("source_death_target"));
    sys.wait(0.35);
    sys.println("IB_RETURN " + receiver.getKey("source_death_target"));
}

void replacementSlot(entity receiver) {
    sys.println("IB_INTERRUPT " + receiver.getKey("source_death_target"));
}

void inspectSlots(entity receiver) {
    entity level = sys.getEntity("*4094");
    if (receiver.getKey("source_parm1") != "tests/shared") { return; }
    if (receiver.getKey("source_parm2") != "" || receiver.getKey("source_parm16") != "NULL") { return; }
    if (receiver.getKey("behavior") != "bs_cinematic") { return; }
    if (receiver.getKey("spawn_function") != "bs_cinematic") { return; }
    level.setKey("scriptBinding_scripts/tests/shared.ibi", "sharedSlot");
    level.setKey("scriptBinding_scripts/tests/interrupt.ibi", "replacementSlot");
    receiver.jkxSetScriptField("SET_USESCRIPT", "GET:SET_PARM1");
    receiver.jkxSetScriptField("SET_PAINSCRIPT", "GET:SET_USESCRIPT");
    receiver.activate($player1);
    sys.wait(0.1);
    if (receiver.getKey("actor_use_function") != "sharedSlot") { return; }
    if (receiver.getKey("actor_pain_function") != "sharedSlot") { return; }
    receiver.jkxSetScriptField("SET_USESCRIPT", "GET:SET_PARM8");
    receiver.activate($player1);
    sys.wait(0.1);
    receiver.jkxSetScriptField("SET_USESCRIPT", "GET:SET_PARM16");
    if (receiver.getKey("actor_use_function") != "" || receiver.getKey("scriptName_SET_USESCRIPT") != "") { return; }
    if (receiver.getKey("actor_pain_function") != "sharedSlot") { return; }
    sys.wait(0.4);
    sys.println("IB_SLOTS " + receiver.getKey("source_death_target"));
}

void staleWaveEffect(entity receiver) {
    sys.println("IB_STALE_EFFECT " + receiver.getName());
}

void currentWaveEffect(entity receiver) {
    receiver.setKey("ib_effect", "current");
    sys.println("IB_CURRENT_EFFECT " + receiver.getKey("title"));
}

void inspectWave() {
    entity sibling;
    float deadline;
    float found = 0;
    if ($player1.jkxAffectReceiver("ib_actor")) { return; }
    sys.println("IB_WAITING");
    deadline = sys.getTime() + 4;
    while (found < 2 && sys.getTime() < deadline) {
        sys.waitFrame();
        sibling = $player1.jkxAffectReceiver("ib_actor");
        if (sibling) {
            sys.println("IB_ADMITTED " + sibling.getKey("title") + " " +
                sibling.getKey("source_targetname") + " " +
                sibling.getKey("source_script_targetname") + " " +
                sibling.getKey("source_death_target"));
            // Both ParseAffect implementations route into the original sequencer.
            // Preserve that route on this thread while the receiver disappears.
            if (found == 0) {
                if ($player1.jkxRouteAffect("ib_actor", "ib:101", $player1, "") != sibling) { return; }
            } else {
                $player1.jkxAffect("ib_actor", "staleWaveEffect", "ib:101");
                sys.wait(0.1);
                // A fresh FLUSH would cancel an earlier callback, so leave a
                // scheduling window before checking that the new actor responds.
                if ($player1.jkxRouteAffect("ib_actor", "ib:102", $player1, "") != sibling) { return; }
                $player1.jkxAffect("ib_actor", "currentWaveEffect", "ib:102");
                sys.wait(0.1);
                if (sibling.getKey("ib_effect") != "current") { return; }
            }
            inspectSlots(sibling);
            found = found + 1;
            sibling.remove();
            sys.wait(0.1);
        }
    }
    sys.wait(0.6);
    if (found == 2 && !$player1.jkxAffectReceiver("ib_actor") && !sys.getEntity("ib_wave")) {
        sys.println("IB_FINISHED");
    }
}

void inspectDelay() {
    entity gate = sys.getEntity("ib_delay");
    float reactivatedAt;
    if (!gate) { return; }
    // NPC_Spawn replaces nextthink on reactivation. Measure in simulation
    // seconds from the second use, independent of the host's rendering rate.
    gate.activate($player1);
    sys.wait(0.6);
    if (gate.getFloatKey("spawn_count") != 2) { return; }
    reactivatedAt = sys.getTime();
    gate.activate($player1);
    while (sys.getTime() < reactivatedAt + 2) {
        if (!gate) { return; }
        if (gate.getFloatKey("spawn_count") == 1) {
            sys.println("IB_DELAY " + (sys.getTime() - reactivatedAt));
            return;
        }
        sys.waitFrame();
    }
}
"""


def sample(phase, gate):
    return [f"echo IB_BEGIN_{phase}", "listSpawnArgs ib_fail", "listSpawnArgs ib_done",
            f"listEntities {gate}", f"listSpawnArgs {gate}", f"echo IB_END_{phase}"]


def commands(title, model, label):
    # Both variants use the spot qualified by jkx_spawn_admission. Use an
    # explicit title on the gate and check the title on each admitted actor.
    gate = (f'def_spawn_actor {model} title {title} spawn_count 2 source_spawnflags 32 '
            'spawn_actor_alias ib_actor source_targetname ib_trigger source_spawn_target ib_done '
            'source_target3 ib_fail source_death_target ib_regular source_close_target ib_final '
            'source_origin "312 -1080 217" origin "312 -1080 217" actor_z_offset "-24"')
    return [
        "developer 1", "timescale 1", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
        "com_showFPS 1", "com_showLightCount 1", "jkx_enemyDensity 1", "g_skill 1",
        "devmap jk2/pit", "waitMsec 1000", "god", "notarget", "remove tavion",
        "setviewpos 312 -1080 264 0", "wait 8",
        "spawn relay name ib_fail source_targetname ib_fail counter_remaining 9",
        "spawn relay name ib_done source_targetname ib_done counter_remaining 9",
        f'spawn combat_actor_spawner name ib_negative wait "-1" {gate}', "wait 5",
        "trigger ib_negative", "wait 5", *sample("first", "ib_negative"),
        "trigger ib_negative", "wait 5", *sample("final", "ib_negative"),
        f"spawn combat_actor_spawner name ib_wave wait 0.25 {gate} spawn_function bs_cinematic "
        "source_parm1 tests/shared source_parm8 tests/interrupt source_parm16 NULL", "wait 5",
        "trigger ib_wave", "wait 4", "trigger ib_wave", "waitMsec 600", *sample("pending", "ib_wave"),
        f"saveGame {label}", "wait 40", f"loadGame {label}", "wait 35", *sample("restored", "ib_wave"),
        f"testMission call inspectWave configs/{label}.script", "wait 6",
        "setviewpos 232 -1080 264 180", "waitMsec 5000", *sample("released", "ib_wave"),
        "setviewpos 312 -1080 264 0", "wait 8",
        f'spawn combat_actor_spawner name ib_delay delay 1.5 wait "-1" {gate}', "wait 5",
        "testMission call inspectDelay", "waitMsec 3200", *sample("delayed", "ib_delay"), "quit",
    ]


def verify(log, title):
    text = re.sub(r"\^[0-9]", "", log.read_text(encoding="utf-8", errors="replace"))
    if "Game Map Init SaveGame" not in text:
        raise RuntimeError(f"No save restoration in {log}")
    for phase, gate, counters, live in (
        ("first", "ib_negative", ["8", "9"], True),
        ("final", "ib_negative", ["7", "8"], False),
        ("pending", "ib_wave", ["7", "7"], True),
        ("restored", "ib_wave", ["7", "7"], True),
        ("released", "ib_wave", ["7", "7"], False),
        ("delayed", "ib_delay", ["6", "7"], True),
    ):
        section = text.partition(f"IB_BEGIN_{phase}")[2].partition(f"IB_END_{phase}")
        observed = re.findall(r'"counter_remaining"\s+"(\d+)"', section[0])
        present = bool(re.search(rf"^\s*\d+:.*\s{gate}\s*$", section[0], re.M))
        if not section[1] or observed != counters or present != live:
            raise RuntimeError(f"{phase}: failure/final counters {observed}, live gate {present}, see {log}")
        if phase in ("first", "delayed") and not re.search(r'"spawn_count"\s+"1"', section[0]):
            raise RuntimeError(f"Failed admission did not consume exactly one use in {log}")
        if phase in ("pending", "restored") and re.search(
                r'"(?:source_targetname|spawn_actor_alias)"\s+"ib_(?:actor|trigger)"', section[0]):
            raise RuntimeError(f"Retired gate retained an alias during {phase} in {log}")
    actors = re.findall(r"IB_ADMITTED ([^\r\n]+)", text)
    expected = [f"{title} ib_actor ib_actor ib_final", f"{title} ib_actor ib_actor ib_regular"]
    if sorted(actors) != expected or "IB_WAITING" not in text or "IB_FINISHED" not in text:
        raise RuntimeError(f"Unexpected restored admissions {actors} in {log}")
    if "IB_STALE_EFFECT" in text or re.findall(r"IB_CURRENT_EFFECT (\w+)", text) != [title]:
        raise RuntimeError(f"Stale AFFECT was delivered or fresh AFFECT failed in {log}")
    for sibling in ("ib_regular", "ib_final"):
        events = re.findall(rf"IB_(USE|INTERRUPT|RETURN|SLOTS) {sibling}\b", text)
        if events != ["USE", "INTERRUPT", "RETURN", "SLOTS"]:
            raise RuntimeError(f"Incorrect callback sequence for {sibling}: {events} in {log}")
    # Outcast g_spawn reads F_INT. Academy SP_NPC_spawner reads the float.
    delay = re.findall(r"IB_DELAY ([0-9.]+)", text)
    expected_delay = 1.0 if title == "jk2" else 1.5
    if len(delay) != 1 or abs(float(delay[0]) - expected_delay) > 0.2:
        raise RuntimeError(f"Expected {expected_delay}s from reactivation, got {delay} in {log}")
    print(f"{title} passed failure, final use, saved retries, AFFECT replacement and {delay[0]}s delay: {log}")


def cast_check(profile, q4):
    """Keep the live Kyle and three independently addressable doubles on different banks."""
    label = f"ib5_cast_{time.time_ns()}"
    cfg = profile / "jkx/configs" / f"{label}.cfg"
    driver = cfg.with_suffix(".script")
    commands = [
        "developer 1", "d_animation 2", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
        "com_showFPS 1", "com_showLightCount 1", "g_char_model jedi_hf", "g_char_skin_head head_a1",
        "g_char_skin_torso torso_a1", "g_char_skin_legs lower_a1", "devmap jk2/pit", "waitMsec 1000",
        "god", "notarget", "remove tavion", "wait 5",
    ]
    actors = (("jk2", "cinematic2_kyle", 96, ""), ("jk3", "cin_academy1_jaden", 96, ""),
              ("jk3", "academy_player_double", 64, "cin_hoth2_"))
    script = ["scriptEvent entity jkxAffectReceiver(string target);", "void inspectCast(){", "entity a;",
              'sys.println("IB_PLAY " + $player1.getKey("model"));']
    for i, (title, role, flags, prefix) in enumerate(actors):
        gate = "cinematic" if flags & 32 else "combat"
        origin = f"{312 + i * 64} -1080 217"
        commands.append(
            f'spawn {gate}_actor_spawner name ib5_gate{i} title {title} def_spawn_actor {role} spawn_on_start 1 '
            f'spawn_actor_alias ib5_double{i} source_spawnflags {flags} source_origin "{origin}" origin "{origin}" '
            'actor_z_offset "-24"' + (f" cinematic_model_prefix {prefix}" if prefix else ""))
        script.extend([f'a=$player1.jkxAffectReceiver("ib5_double{i}");', 'if(!a) {return;}',
                       f'if(a!=$player1) {{sys.println("IB_CAST{i} "+a.getKey("model")+" "+a.getKey("skin")+" "'
                       '+a.getKey("behavior")+" "+a.getKey("npc_type"));}'])
    commands.extend(["waitMsec 1500", f"testMission call inspectCast configs/{driver.name}", "wait 10", "quit"])
    try:
        driver.write_text("\n".join(script + ["}", ""]), encoding="ascii")
        cfg.write_text("\n".join(commands) + "\n", encoding="ascii")
        native_run(CLIENT, RUNTIME, q4, profile, ROOT / ".tmp/jkx/runtime-cache", label,
                   ["+set", "sys_allowMultipleInstances", "1", "+set", "win_allowMultipleInstances", "1",
                    "+set", "in_mouse", "0", "+set", "in_joystick", "0", "+set", "r_mode", "-1",
                    "+set", "r_windowWidth", "1280", "+set", "r_windowHeight", "720", "+set", "r_screen", "1",
                    "+exec", "configs/" + cfg.name], 240, render_api="vulkan", script_quits=True)
    finally:
        driver.unlink(missing_ok=True)
        cfg.unlink(missing_ok=True)
    log = profile / "jkx/logs" / f"{label}.log"
    text = log.read_text(encoding="utf-8", errors="replace")
    skin = "jk3/jedi_hf/head_a1_torso_a1_lower_a1"
    for expected in ("IB_PLAY kyle_saber_style_model", "IB_CAST0 cinematic2_kyle_model  bs_cinematic kyle",
                     f"IB_CAST1 cin_academy1_jedi_hf_model {skin} bs_cinematic player",
                     f"IB_CAST2 cin_hoth2_jedi_hf_model {skin}  player"):
        if expected not in text.splitlines():
            raise RuntimeError(f"Missing {expected} in {log}")
    print(f"Distinct player and cast identities verified in {log}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--profile", type=Path, required=True)
    parser.add_argument("--cast", action="store_true", help="Exercise IB5 cast identity on Pit only")
    args = parser.parse_args()
    profile = args.profile.resolve(strict=True)
    if not profile.is_relative_to((ROOT / ".tmp").resolve()) or not (profile / "jkx").is_dir():
        parser.error("--profile must identify an existing isolated JKX profile under .tmp")
    configs = profile / "jkx/configs"
    configs.mkdir(exist_ok=True)
    with isolated_saves(profile):
        if args.cast:
            return cast_check(profile, args.q4.resolve(strict=True))
        for title, model in (("jk2", "stormtrooper"), ("jk3", "academy_stormtrooper")):
            label = f"ib3_{title}_{time.time_ns()}"
            cfg = configs / f"{label}.cfg"
            driver = configs / f"{label}.script"
            with cfg.open("x", encoding="ascii") as output:
                output.write("\n".join(commands(title, model, label)) + "\n")
            try:
                with driver.open("x", encoding="ascii") as output:
                    output.write(DRIVER)
                try:
                    native_run(CLIENT, RUNTIME, args.q4.resolve(strict=True), profile,
                               ROOT / ".tmp/jkx/runtime-cache", label,
                               ["+set", "sys_allowMultipleInstances", "1", "+set", "win_allowMultipleInstances", "1",
                                "+set", "in_mouse", "0", "+set", "in_joystick", "0",
                                "+set", "r_mode", "-1", "+set", "r_windowWidth", "1280",
                                "+set", "r_windowHeight", "720", "+set", "r_screen", "1",
                                "+exec", "configs/" + cfg.name], 240, render_api="vulkan", script_quits=True)
                finally:
                    driver.unlink()
            finally:
                cfg.unlink()
            verify(profile / "jkx/logs" / f"{label}.log", title)


if __name__ == "__main__":
    main()
