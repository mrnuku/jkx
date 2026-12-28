# Copyright (C) 2026 JKX
"""Build the JK2MP semantic crosswalk from reviewed rules and the gameplay source index."""
import argparse
import csv
import json
from collections import Counter, defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
BASE = ".tmp/references/Jedi-Outcast/CODE-mp/"
INDEX = ROOT / ".tmp/gameplay-inventory.json"
REPORT = INDEX.parent / "sourcemap/jkx-jk2mp-crosswalk.md"
RULES = Path(__file__).with_suffix(".txt")
STATES = dict(D="Decision", P="Partial", N="Native", M="Missing", U="Open", X="Inactive")
OWNERS = {
    "mgr": "bots/Bot.cpp", "conv": "../tools/q3converter/Q3Convert.cpp",
    "orders": "jkx/mp/ai/BotOrders.inl", "binding": "jkx/mp/ai/BotObjectiveBinding.inl",
    "squad": "jkx/mp/ai/BotSquad.inl", "camp": "jkx/mp/ai/BotCamp.h", "blade": "jkx/mp/ai/BotSaber.h",
    "aim": "jkx/mp/ai/BotAim.inl", "traps": "jkx/mp/ai/BotTraps.inl",
    "ai": "jkx/mp/ai/Bot.cpp", "persona": "jkx/mp/ai/BotPersonality.cpp",
    "route": "jkx/mp/BotRoute.cpp", "combat": "jkx/mp/ai/BotCombat.cpp",
    "tactics": "jkx/mp/ai/BotTactics.h", "input": "jkx/mp/ai/Bot.cpp",
    "drone": "jkx/mp/SeekerDrone.cpp",
    "reticle": "jkx/gamesys/Crosshair.inl",
    "hud": "jkx/mp/hud/ClassicHud.cpp", "playerhud": "jkx/jk2mp/hud/ClassicHud.cpp", "dial": "jkx/jk2/hud/ClassicHudJK2.cpp",
    "p": "physics/Physics_Player.cpp", "q": "Player.cpp",
    "m": "jkx/mp/Player.cpp", "v": "jkx/mp/Player.h",
    "special": "jkx/mp/SaberSpecial.inl", "rear": "jkx/mp/SaberTarget.inl",
    "rng": "jkx/mp/CommandRandom.h",
    "duel": "jkx/mp/PrivateDuel.h",
    "a": "jkx/jk2mp/SaberAttack.h", "t": "jkx/jk2mp/SaberContact.h",
    "force": "jkx/mp/ForcePowers.h", "speed": "jkx/force/Speed.h",
    "drain": "jkx/mp/Drain.inl", "dodge": "jkx/mp/ForceDodge.inl",
    "enhance": "jkx/mp/Enhancement.inl", "defense": "jkx/mp/ForceDefense.inl",
    "jump": "jkx/mp/ChargedJump.inl", "launch": "jkx/mp/ChargedJump.h",
    "ascent": "jkx/mp/Jump.h",
    "h": "jkx/mp/Movement.h", "held": "jkx/mp/HeldForce.h",
    "b": "jkx/weapon/WeaponSaber.cpp", "c": "jkx/weapon/SaberMoveController.cpp",
    "d": "jkx/weapon/SaberMoveData.h", "s": "jkx/weapon/SaberSweep.h",
    "WeaponE11": "jkx/common/weapon/WeaponE11.cpp",
    "WeaponFlechette": "jkx/common/weapon/WeaponFlechette.cpp",
    "WeaponRepeater": "jkx/common/weapon/WeaponRepeater.cpp",
}


def definitions(data, path):
    return [(line, name) for line, kind, name, _ in data[path] if kind == "function"]


def owner(data, key):
    if key == "-":
        return "", 0, ""
    file, symbol = key.split(".")
    path = (ROOT / "src/game" / OWNERS.get(file, f"jkx/weapon/{file}.cpp")).resolve().relative_to(ROOT).as_posix()
    name, _, occurrence = symbol.partition("@")
    matches = [(path, line, full) for line, full in definitions(data, path)
               if full.split("::")[-1] == name]
    if occurrence:
        return matches[int(occurrence) - 1]
    if len(matches) != 1:
        raise ValueError(f"{key} needs a unique definition, found {matches}")
    return matches[0]


def review(data):
    groups = {}
    for raw in RULES.read_text(encoding="utf8").splitlines():
        if raw.startswith("["):
            path = raw.strip("[]")
            if path in groups or BASE + path not in data:
                raise ValueError(path)
            groups[path] = {}
            continue
        name, state, target, reason = raw.split(maxsplit=3)
        if name in groups[path] or state not in STATES or (state in "DPN" and target == "-"):
            raise ValueError(raw)
        groups[path][name] = state, owner(data, target), reason
    return groups


def link(path, line, name):
    return f"[`{name}`](../../{path}#L{line})" if path else "—"


def collect(data, groups):
    counts = defaultdict(Counter)
    rows = []
    skipped = []
    for path in sorted(data):
        if not path.startswith(BASE):
            continue
        file = path[len(BASE):]
        for line, name in definitions(data, path):
            if name == "if":
                skipped.append(link(path, line, file))
                continue
            if file in groups:
                state, target, reason = groups[file][name]
            else:
                state, target, reason = "U", ("", 0, ""), "Outside focused review"
            counts[file][state] += 1
            rows.append((file, line, name, state, *target, reason))
    for file, rules in groups.items():
        if len(rules) != counts[file].total():
            raise ValueError(f"Stale or ambiguous rules in {file}")
    # Check every reviewed source anchor, including the selected overload.
    sources = {}
    for file, line, name, _, target, at, symbol, _ in rows:
        if file not in groups:
            continue
        for path, number, value in [(BASE + file, line, name), (target, at, symbol)]:
            if not path:
                continue
            if path not in sources:
                sources[path] = (ROOT / path).read_text(encoding="utf8", errors="replace").splitlines()
            if not 1 <= number <= len(sources[path]) or value.split("::")[-1] not in sources[path][number - 1]:
                raise ValueError(f"Stale {path}:{number} {value}. Refresh gameplay_inventory.py")
    return counts, rows, skipped


def table(label, count):
    cells = " | ".join(str(count[key]) for key in STATES)
    return f"| {label} | {count.total()} | {cells} |"


def render(groups, counts, rows, skipped):
    focus = sum((counts[file] for file in groups), Counter())
    total = sum(counts.values(), Counter())
    core = sum((counts[file] for file in groups if Path(file).stem in
                {"bg_pmove", "bg_saber", "w_force", "cg_predict"}), Counter())
    header = ["| Scope | Indexed | Decision | Partial | Native | Missing | Open | Inactive |",
              "|---|---:|---:|---:|---:|---:|---:|---:|"]
    bots = sum((counts[file] for file in ("game/ai_main.c", "game/ai_util.c", "game/ai_wpnav.c", "game/g_bot.c")), Counter())
    mapped = focus["D"] + focus["P"]
    lines = [
        "# Jedi Outcast multiplayer function crosswalk", "",
        f"**{mapped} of {focus.total()} definitions in the focused files have a JKX gameplay counterpart "
        f"({mapped / focus.total():.1%}).** {focus['D']} match the bounded decision described below. "
        f"{focus['P']} have some implementation with open branches or verification. "
        f"Another {focus['N']} delegate work to Q4. Counts are by retail definition, so several rows can share one JKX owner.",
        "", f"Across the entire index, {total['U']} of {total.total()} remain open. "
        "A whole-game completion percentage would depend on unresolved code, including UI, bots, "
        "system calls and gameplay outside the reviewed files. No weighting by lines or matching symbol names.",
        "", *header, table("Four prediction files", core), table("Game-side bot files", bots), table("Gameplay and presentation files", focus)]
    for area in ("game", "cgame", "ui", "botlib"):
        lines.append(table(area, sum((c for f, c in counts.items() if f.startswith(area + "/")), Counter())))
    lines.extend([table("All JK2MP", total), "",
        "The expanded scope includes the prediction files and four game-side bot files. The four are bg_pmove, bg_saber, w_force and cg_predict. "
        "It also includes bg_slidemove, w_saber, g_weapon, cg_draw, cg_newDraw, cg_scoreboard, cg_event and cg_weapons. The directory rows partition the entire index.",
        "", "## Reading the evidence", "",
        "- **Decision** credits the stated input → outcome for supported players. It makes no claim about every caller, effect or game mode.",
        "- **Partial** identifies a specific implementation or dispatch path. A shared weapon profile alone leaves damage, timing and MP balance open.",
        "- **Native** identifies a Q4 replacement for the responsibility. Physics constants and wire encoding can differ.",
        "- **Missing** identifies an absent JK2MP capability. **Open** includes unreviewed code and uncertain reachability. **Inactive** marks disabled code or an empty callback.",
        "", "Source baseline is Jedi-Outcast `85f5846`. The [four-way inventory](jkx-gameplay-inventory.md) "
        f"has {total.total() + len(skipped)} raw function records across {len(counts)} files with definitions. "
        "The parser also captured these conditional statements as functions, excluded here: " + ", ".join(skipped) + ". "
        "Conditional definitions remain indexed. Retail links require the local reference checkout.",
        "", "## Gameplay implications", "",
        "- Local command replay, held and thrown blades, Force actions and ranged fire have working paths. "
        "Seeing, Rage, Protect and Absorb still need full arena execution and counters.",
        "- Review neutral quadrant selection, bottom starts, strong chain limits and broken parries at MP callers. "
        "Helper differences alone cannot establish that a live duel diverges.",
        "- The [MP test record](jkx-mp-sourcemap.md) documents prior runtime results. "
        "The [loopback harness](../../tools/tests/jkx_mp_prediction.py) covers rear and aerial attacks, "
        "locks, guards, charges and power use under impairment. A successful shot leaves hit balance open. "
        "Bryar observer playback and speculative recoil timing remain separate evidence gaps.",
        "", "## What prior live checks establish", "",
        "| Action | Evidence from earlier sessions | Remaining boundary |", "|---|---|---|",
        "| Movement | [Ranked jumps](jkx-mp-sourcemap.md#ranked-saber-flight-and-held-jump) and [flip impact](jkx-mp-sourcemap.md#wall-flip-impact-qualification) | Separate charge and release callers |",
        "| Saber | [Rear selection](jkx-mp-sourcemap.md#rear-attack-selection), [aerial attacks](jkx-mp-sourcemap.md#jk2mp-aerial-attacks) and [replayed recoil](jkx-mp-sourcemap.md#released-cut-eligibility-during-replay) | Strong chain decisions and speculative timing |",
        "| Force | [Heal and Speed](jkx-mp-sourcemap.md#ranked-heal-and-speed-recovery), [Grip escape](jkx-mp-sourcemap.md#grip-and-push-escape), [Lightning fan-out](jkx-mp-sourcemap.md#rank-three-lightning-against-two-live-targets) | Team targets and defensive powers |",
        "| Weapons | [Charged releases](jkx-mp-sourcemap.md#two-client-charged-releases) and [deployment](jkx-mp-sourcemap.md#deployment-reconciliation) | Compare Bowcaster damage per bolt and baton contacts at the edge of reach |",
        "", "## Focus by source", "", *header])
    for file in groups:
        lines.append(table(f"[`{file}`](#{Path(file).stem})", counts[file]))
    for file in groups:
        lines.extend(["", "## " + Path(file).stem, "",
                      "| Retail definition | Status | JKX entry or comparison point | Evidence and limits |",
                      "|---|---|---|---|"])
        for src, line, name, state, path, at, symbol, reason in rows:
            if src == file:
                lines.append(f"| {link(BASE + src, line, name)} | {STATES[state]} | {link(path, at, symbol)} | {reason} |")
    lines.extend(["", "## Remaining files", "",
                  "Every definition in these files is open in this pass. The CSV includes individual rows.", "",
                  "| File | Open |", "|---|---:|"])
    lines.extend(f"| [{file}](../../{BASE}{file}) | {counts[file].total()} |"
                 for file in sorted(counts) if file not in groups)
    lines.extend(["", "## Refresh", "",
                  "Run `python tools/jkx/gameplay_inventory.py` first. Edit the [review rules](../../tools/jkx/jk2mp_crosswalk.txt), "
                  "then run `python tools/jkx/jk2mp_crosswalk.py --write`. Run without the flag to validate the rules. "
                  "Both modes export `.tmp/jk2mp-crosswalk.csv`. Recheck decisions when bodies or callers change. "
                  "The generator validates coverage and links only.", ""])
    return "\n".join(lines).replace("](jkx-mp-sourcemap.md", "](../../docs/dev/jkx-mp-sourcemap.md")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    data = json.loads(INDEX.read_text(encoding="utf8"))
    groups = review(data)
    counts, rows, skipped = collect(data, groups)
    report = render(groups, counts, rows, skipped)
    with INDEX.with_name("jk2mp-crosswalk.csv").open("w", encoding="utf8", newline="") as stream:
        writer = csv.writer(stream)
        writer.writerow(["source", "line", "function", "status", "owner", "owner_line", "symbol", "review"])
        for file, line, name, state, path, at, symbol, reason in rows:
            writer.writerow([file, line, name, STATES[state], path, at or "", symbol, reason])
    if args.write:
        REPORT.parent.mkdir(parents=True, exist_ok=True)
        REPORT.write_text(report, encoding="utf8", newline="\n")
    print(len(rows), "definitions", sum(counts.values(), Counter()))


if __name__ == "__main__":
    main()
