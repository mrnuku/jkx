# Copyright (C) 2026 JKX
"""Compare authored campaign waves in the staged SP maps using a hidden Vulkan client."""
import argparse
from collections import Counter
from pathlib import Path
import re
from statistics import median

from jkx_classic_runtime import PROFILE, ROOT, RUNTIME, native_run, preserve_profile
from convert_kejim_campaign import compiled_geometry_crc
from jkx_kejim_travel import PLAYER


MAPS = ("jk2/kejim_post", "jk2/artus_detention", "jk3/hoth2", "jk3/yavin1b", "jk3/taspir1")
SEED = 42891
GOALS = {"jk2/kejim_post": "1 1", "jk3/hoth2": "3 0"}
GUARDS = {
    "jk2/kejim_post": ("jan", "base_security_officer"),
    "jk3/yavin1b": ("rosh_penin_noforce", "cin_yavin1b_tavion", "cin_yavin1b_alora"),
    "jk3/taspir1": ("academy_rebornmaster",),
}


def check_stage(scene, *, infantry=True):
    checksums = set()
    for extension in (".map", ".proc", ".cm", ".aas32", ".script"):
        key = "jkx/maps/" + scene + extension
        required = infantry or extension != ".aas32"
        if (PROFILE / key).exists() or (required and not (RUNTIME / key).is_file()):
            raise RuntimeError(f"Missing staged map or test profile override: {key}")
        if extension in (".proc", ".cm", ".aas32") and (RUNTIME / key).is_file():
            checksums.add(compiled_geometry_crc(RUNTIME / key))
    if len(checksums) != 1:
        raise RuntimeError(f"{scene}: stale collision or infantry navigation")


def inventory(scene):
    check_stage(scene)
    text = (RUNTIME / f"jkx/maps/{scene}.map").read_text(encoding="latin1")
    # Converter output stores the actor records as flat point entities.
    candidates, guards, companions = {}, set(), {}
    for block in re.findall(r'(?m)^\{\n("classname" [^{}]+?)^\}$', text):
        args = dict(re.findall(r'^"([^"]+)" "([^"]*)"', block, re.M))
        profile = args.get("def_spawn_actor", args["classname"])
        if profile in GUARDS.get(scene, ()):
            guards.add(profile)
        if profile in ("jan", "rosh_penin_noforce"):
            companions[args["name"] + ("_actor" if "def_spawn_actor" in args else "")] = profile
        count = int(args.get("reinforcement_count", "0"))
        if not count:
            continue
        name = args["name"]
        if (profile in guards or scene == "jk3/yavin1b" or args["classname"] == "cinematic_actor_spawner"
                or any(k in args for k in ("spawn_actor_alias", "source_death_target", "def_security_key",
                                          "spawn_patrol", "source_spawn_script", "message"))
                or any(k.startswith("scriptName_SET_") for k in args)):
            raise RuntimeError(f"{scene}: protected source {name} has optional sites")
        if not 1 <= count <= 3 or name in candidates:
            raise RuntimeError(f"{scene}: invalid formation {name}")
        for i in range(1, count + 1):
            if (int(args[f"reinforcement_{i}_density"]) != i + 1
                    or len(args[f"reinforcement_{i}_origin"].split()) != 3):
                raise RuntimeError(f"{scene}: invalid slot {name}/{i}")
        candidates[name] = args
    if guards != set(GUARDS.get(scene, ())) or (scene != "jk3/yavin1b" and not candidates):
        raise RuntimeError(f"{scene}: check staged encounter metadata and guard roster {guards}")
    return candidates, companions


def activation(candidates):
    # Prefer the largest available authored group on medium. Never create or relocate actors.
    groups = {}
    for name, args in candidates.items():
        if (args["classname"] != "combat_actor_spawner" or "spawn_on_start" in args
                or int(args.get("spawn_excluded_skills", "0")) & 2
                or int(args.get("source_spawnflags", "0")) & (2048 | 4096)):
            continue
        if not re.fullmatch(r"q3_combat_actor_spawner_\d+", name):
            raise ValueError(name)
        groups.setdefault(args.get("source_targetname") or name, []).append(name)
    ranked = sorted(groups.values(), key=lambda group: sum(int(candidates[n]["reinforcement_count"])
                                                          for n in group), reverse=True)
    return [name for group in ranked for name in group][:8]


def commands(scene, tiers, wave, travel=False):
    lines = ["developer 1", "d_ai 2", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
             "com_showFPS 1", "com_showLightCount 1", "g_skill 1", "jkx_enemyEquipment 2",
             "jkx_enemyVariety 2", f"jkx_encounterSeed {SEED}"]
    for level in tiers:
        lines += [f"echo E8_BEGIN_{level}", f"jkx_enemyDensity {level}", f"devmap {scene}"]
        skip = {"jk2/kejim_post": "cinematics/cinematic1_skip", "jk3/hoth2": "hoth2/intro1_skip"}.get(scene)
        if skip:
            lines += ["waitMsec 500", f'testMission skipIf "scripts/{skip}.ibi"'] * 10
        lines += ["waitMsec 4200", "god", "testMission player1"]
        if skip:
            prefix = scene.split("/")[1].upper()
            lines.append(f"""script 'sys.println("E8_GOALS " + $player1.getFloatKey("obj_{prefix}_OBJ1") + " " + $player1.getFloatKey("obj_{prefix}_OBJ2"))'""")
        lines += ["trigger " + name for name in wave]
        lines += ["waitMsec 700", "d_encounterStats 1", "g_frametime 1", "waitMsec 2400",
                  "g_frametime 0", "d_encounterStats 0", "listEntities", f"echo E8_END_{level}"]
    lines += ["jkx_enemyDensity 1", "jkx_enemyEquipment 0", "jkx_enemyVariety 0", "jkx_encounterSeed 0"]
    if travel:
        # Leave the wave alive. The normal transition must retire its actors and
        # restore the frozen campaign settings despite the changed menu defaults.
        # q3_trigger_279 fires to_kejim_base -> q3_exit_278 (jkx_kejim_travel).
        lines += ["echo E8_EXIT", "setviewpos 5271 576 -550 0", "waitMsec 12000",
                  "testMission player1", "listEntities", "echo E8_ARRIVED"]
    return lines + ["d_ai 0", "quit"]


def live_entities(section):
    return {name: profile for profile, name in re.findall(
        r"^[ \t]*\d+:[ \t]+(\S+)[ \t]+\S+[ \t]+(\S+)[ \t]*$", section, re.M)}


def check_settings(tag, section, level):
    runs = re.findall(r"^JKX campaign encounters (.+)$", section, re.M)
    if runs != [f"density={level} variety=2 equipment=2 seed={SEED}"]:
        raise RuntimeError(f"{tag}: expected frozen {level}x campaign settings, saw {runs}")


def check_travel(log, level, wave):
    post, exit_marker, tail = log.partition("E8_EXIT")
    arrival, arrived, _ = tail.partition("E8_ARRIVED")
    if (not exit_marker or not arrived or "ERROR:" in arrival
            or re.findall(r"^Map: (\S+)", arrival, re.M) != ["jk2/kejim_base"]):
        raise RuntimeError("Expected one clean Kejim Base transition through the Post exit")
    if not PLAYER.search(arrival) or "testMissionTitle: name=player1 mission=jk2 effective=jk2" not in arrival:
        raise RuntimeError("Missing playable Outcast arrival in Kejim Base")
    check_settings("Kejim Base", arrival, level)
    final = post.partition(f"E8_BEGIN_{level}")[2]
    names = {name + "_actor" for name in wave}
    names.update(re.findall(r"JKX reinforcement source=\S+ slot=\d+ actor=(\S+)", final))
    entities = live_entities(arrival)
    if not entities or names.intersection(entities):
        raise RuntimeError(f"Missing Base entity list or Post wave survived: {names.intersection(entities)}")
    print(f"Kejim Base: authored exit retained {level}x seed={SEED}, retired {len(names)} Post actors", flush=True)


def check(scene, level, section, candidates, companions, wave):
    tag = f"{scene} {level}x"
    check_settings(tag, section, level)
    goals = re.findall(r"^E8_GOALS (.+)$", section, re.M)
    if scene in GOALS and (goals != [GOALS[scene]] or not PLAYER.search(section)):
        raise RuntimeError(f"{tag}: expected playable arrival and goals {GOALS[scene]}, got {goals}")
    entities = live_entities(section)
    for name, expected in companions.items():
        if entities.get(name) != expected or list(entities.values()).count(expected) != 1:
            raise RuntimeError(f"{tag}: missing or duplicate companion {name}")
    masked = {name for name, args in candidates.items() if int(args.get("spawn_excluded_skills", "0")) & 2}
    if any(name in entities or name + "_actor" in entities for name in masked):
        raise RuntimeError(f"{tag}: a medium-excluded source survived")
    ordered = [actor.removesuffix("_actor") for actor in entities
               if actor.endswith("_actor") and actor.removesuffix("_actor") in wave]
    if ordered != wave:
        raise RuntimeError(f"{tag}: expected original wave {wave} in order, got {ordered}")
    originals = set(ordered)
    accepted, reported = set(), set()
    for name, slot, actor, profile in re.findall(
            r"JKX reinforcement source=(\S+) slot=(\d+) actor=(\S+) profile=(\S+)", section):
        if (name not in candidates or (name, slot) in accepted or entities.get(actor) != profile
                or not 1 <= int(slot) <= min(level - 1, int(candidates[name]["reinforcement_count"]))):
            raise RuntimeError(f"{tag}: invalid reinforcement {name}/{slot} {actor} {profile}")
        accepted.add((name, slot))
    for name, density, slots, count in re.findall(
            r"JKX encounter (\S+) profile \S+ density (\d+) slots (\d+) spawned (\d+)", section):
        if (name in reported or name in masked or level == 1 or int(density) != level or name not in candidates
                or slots != candidates[name]["reinforcement_count"]
                or int(count) != sum(source == name for source, _ in accepted)):
            raise RuntimeError(f"{tag}: inconsistent or repeated decision for {name}")
        reported.add(name)
    if (any(name not in reported for name, _ in accepted)
            or (level > 1 and wave and (not originals <= reported or not accepted))):
        raise RuntimeError(f"{tag}: missing wave decisions or no accepted reinforcements")
    samples = [dict(re.findall(r"(\w+)=([0-9.]+)", line))
               for line in section.splitlines() if "JKX encounter frame=" in line]
    times = [float(t) for t in re.findall(r"game \d+: all:([0-9.]+)", section)]
    if not times or len(samples) < 2 or int(samples[-1]["time"]) <= int(samples[0]["time"]):
        raise RuntimeError(f"{tag}: missing frame timings or simulation did not advance")
    peak = {key: max(int(s[key]) for s in samples)
            for key in ("entities", "npcs", "extras", "groups", "largest", "blocked", "stalled")}
    if peak["extras"] != len(accepted):
        raise RuntimeError(f"{tag}: living extra count {peak['extras']} differs from accepted {len(accepted)}")
    reasons = Counter(re.findall(r"JKX encounter site .*? rejected (.*?) from ", section))
    npc_ms = median(float(s["npc_ms"]) for s in samples)
    living = max(int(s["npcs"]) - int(s["extras"]) for s in samples)
    if living < len(originals) + len(companions):
        raise RuntimeError(f"{tag}: too few living originals ({living}) for the wave and companions")
    print(tag, "wave", len(originals), "living originals", living, "companions", list(companions),
          "goals", goals, "rejected", dict(reasons), "frames", len(samples), "peak", peak,
          f"median game={median(times):.2f}ms NPC={npc_ms:.2f}ms", flush=True)
    return originals, living


def run(q4, scene, tiers, travel=False):
    candidates, companions = inventory(scene)
    if travel:
        check_stage("jk2/kejim_base", infantry=False)
        if '"nextMap" "jk2/kejim_base"' not in (RUNTIME / "jkx/maps/jk2/kejim_post.map").read_text(encoding="latin1"):
            raise RuntimeError("Stage the linked campaign export before checking the Post exit")
    wave = activation(candidates)
    if candidates and not wave:
        raise RuntimeError(f"{scene}: no eligible triggered wave")
    label = "encounters_" + scene.replace("/", "_") + ("_travel" if travel else "")
    cfg = PROFILE / "jkx/configs" / (label + ".cfg")
    cfg.parent.mkdir(parents=True, exist_ok=True)
    print(scene, "eligible", len(candidates), "wave", wave, "log", PROFILE / f"jkx/logs/{label}.log", flush=True)
    with cfg.open("x", encoding="ascii") as output:
        output.write("\n".join(commands(scene, tiers, wave, travel)) + "\n")
    try:
        (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
        with preserve_profile(("Autosave_jk2_kejim_base",) if travel else ()):
            native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                       PROFILE, ROOT / ".tmp/jkx/runtime-cache", label,
                       ["+set", "r_mode", "-1", "+set", "r_windowWidth", "1280", "+set", "r_windowHeight", "720",
                        "+set", "r_screen", "1", "+set", "s_noSound", "1", "+set", "in_mouse", "0",
                        "+exec", "configs/" + cfg.name], 780 if travel else 480, render_api="vulkan", script_quits=True)
            log = (PROFILE / f"jkx/logs/{label}.log").read_text(errors="replace")
    finally:
        cfg.unlink()
    baseline = None
    for level in tiers:
        section, end, _ = log.partition(f"E8_BEGIN_{level}")[2].partition(f"E8_END_{level}")
        if not end:
            raise RuntimeError(f"{scene}: missing end marker for {level}x")
        originals, living = check(scene, level, section, candidates, companions, wave)
        if baseline is None:
            baseline = originals, living
        elif (originals, living) != baseline:
            raise RuntimeError(f"{scene}: changed original wave {originals ^ baseline[0]} at {level}x, "
                               f"living originals {living} vs baseline {baseline[1]}")
    if travel:
        check_travel(log, tiers[-1], originals)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", required=True, type=Path)
    parser.add_argument("--maps", choices=MAPS, nargs="+", default=MAPS)
    parser.add_argument("--tiers", choices=range(1, 5), type=int, nargs="+", default=range(1, 5))
    parser.add_argument("--travel", action="store_true", help="Cross the Post exit at the final selected density")
    args = parser.parse_args()
    if args.travel and ("jk2/kejim_post" not in args.maps or max(args.tiers) == 1):
        parser.error("--travel requires jk2/kejim_post and a tier above 1")
    for scene in args.maps:
        run(args.q4, scene, sorted(set(args.tiers) | {1}), args.travel and scene == "jk2/kejim_post")
