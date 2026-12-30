"""Exercise saved NPC_Begin reservations and final-use targets on Pit's level floor."""

import argparse
from pathlib import Path
import re
import time

from jkx_installed_gameplay import CLIENT, ROOT, RUNTIME, isolated_saves, native_run


# Install the observation thread only after loading. The save must rely solely on
# game event state for pending retries, with no test script preserving the actors.
DRIVER = """scriptEvent entity jkxAffectReceiver(string target);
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
        f"spawn combat_actor_spawner name ib_wave wait 0.25 {gate}", "wait 5",
        "trigger ib_wave", "wait 4", "trigger ib_wave", "waitMsec 600", *sample("pending", "ib_wave"),
        f"saveGame {label}", "wait 40", f"loadGame {label}", "wait 35", *sample("restored", "ib_wave"),
        f"testMission call inspectWave configs/{label}.script", "wait 6",
        "setviewpos 232 -1080 264 180", "waitMsec 5000", *sample("released", "ib_wave"), "quit",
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
    ):
        section = text.partition(f"IB_BEGIN_{phase}")[2].partition(f"IB_END_{phase}")
        observed = re.findall(r'"counter_remaining"\s+"(\d+)"', section[0])
        present = bool(re.search(rf"^\s*\d+:.*\s{gate}\s*$", section[0], re.M))
        if not section[1] or observed != counters or present != live:
            raise RuntimeError(f"{phase}: failure/final counters {observed}, live gate {present}, see {log}")
        if phase == "first" and not re.search(r'"spawn_count"\s+"1"', section[0]):
            raise RuntimeError(f"Failed admission did not consume exactly one use in {log}")
        if phase in ("pending", "restored") and re.search(
                r'"(?:source_targetname|spawn_actor_alias)"\s+"ib_(?:actor|trigger)"', section[0]):
            raise RuntimeError(f"Retired gate retained an alias during {phase} in {log}")
    actors = re.findall(r"IB_ADMITTED ([^\r\n]+)", text)
    expected = [f"{title} ib_actor ib_actor ib_final", f"{title} ib_actor ib_actor ib_regular"]
    if sorted(actors) != expected or "IB_WAITING" not in text or "IB_FINISHED" not in text:
        raise RuntimeError(f"Unexpected restored admissions {actors} in {log}")
    print(f"{title} passed blocked failure, final use, saved retries and sibling aliases: {log}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--profile", type=Path, required=True)
    args = parser.parse_args()
    profile = args.profile.resolve(strict=True)
    if not profile.is_relative_to((ROOT / ".tmp").resolve()) or not (profile / "jkx").is_dir():
        parser.error("--profile must identify an existing isolated JKX profile under .tmp")
    configs = profile / "jkx/configs"
    configs.mkdir(exist_ok=True)
    with isolated_saves(profile):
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
