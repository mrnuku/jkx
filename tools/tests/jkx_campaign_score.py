# Copyright (C) 2026 JKX
"""Verify SP score owners, penalties and per-map save restoration on Pit and Yavin1b."""
import argparse
from pathlib import Path
import re
import sys
import uuid

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import ROOT, RUNTIME, native_run

SCRIPT = """void awardInitial() {
    entity bonus = sys.getEntity("bonus");
    entity unit = sys.getEntity("unit_score");
    entity shooter = sys.getEntity("scorer");
    bonus.activate(shooter);
    unit.activate($player1);
}
void changeScores() {
    entity penalty = sys.getEntity("penalty");
    entity shooter = sys.getEntity("scorer");
    penalty.activate(shooter);
    penalty.activate($player1);
}
void scoreEnemy() {
    entity shooter = sys.getEntity("scorer");
    entity victim = sys.getEntity("opponent");
    shooter.directDamage(victim, "damage_walkway");
    shooter.directDamage(victim, "damage_walkway");
}
void scoreAlly() {
    entity shooter = sys.getEntity("scorer");
    entity ally = sys.getEntity("mate");
    shooter.directDamage(ally, "damage_walkway");
}
"""


def run(q4, title):
    profile = ROOT / ".tmp/jkx/test-profiles/campaign-world-mode-fixture"
    game = profile / "jkx"
    label = f"score_{title}_{uuid.uuid4().hex[:8]}"
    script = game / f"configs/{label}.script"
    cfg = script.with_suffix(".cfg")
    academy = title == "jk3"
    names = (label, "Checkpoint0", "Checkpoint1") if academy else (label,)
    saves = [game / f"savegames/{name}.{ext}" for name in names for ext in ("save", "txt", "jpg")]
    if not game.is_dir() or game.resolve() != game:
        raise FileNotFoundError(game)
    for path in (script, cfg, *saves):
        if not path.resolve().is_relative_to(game) or path.exists() or path.is_symlink():
            raise FileExistsError(path)
    commands = [
        "developer 1", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
        "com_showFPS 1", "com_showLightCount 1",
        *(["devmap jk3/yavin1b", "waitMsec 16000"] if academy else
          ["devmap jk2/pit", "waitMsec 1500", "remove tavion"]),
        "notarget", "spawn target_score name bonus count 4", "spawn target_score name unit_score count 0",
        "spawn target_score name penalty count -2",
    ]
    x, y, z = (224, -4656, 470) if academy else (800, -1220, -8)
    for index, (name, team) in enumerate((("scorer", 0), ("opponent", 1), ("mate", 0), ("hazard", 1))):
        commands.append(
            f'spawn rosh_penin_noforce name {name} source_targetname score_{name} title {title} '
            f'team {team} ignore_enemies 1 health 50 passive 1 neverDormant 1 origin "{x + index % 2 * 60} {y + index // 2 * 96} {z}"'
        )
    sample = ["npc score score_scorer", "npc score player1"]
    commands.extend([
        "wait 10", f"testMission call awardInitial configs/{script.name}", "waitMsec 250", "echo SCORE_START", *sample,
        f"saveGame {label}", "waitMsec 2400", "testMission call changeScores", "waitMsec 250", *sample,
        f"loadGame {label}", "wait 60", *sample, "testMission call scoreEnemy", "waitMsec 250", *sample,
        "testMission call scoreAlly", "waitMsec 250", *sample, "damage hazard 1000", "npc score score_hazard",
        "waitMsec 5500", "kill", "waitMsec 200", "npc score player1", "echo SCORE_END", "quit",
    ])
    script.parent.mkdir(parents=True, exist_ok=True)
    created = []
    try:
        for path, data in ((script, SCRIPT), (cfg, "\n".join(commands) + "\n")):
            with path.open("x", encoding="ascii") as output:
                created.append(path)
                output.write(data)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4, profile, ROOT / ".tmp/jkx/runtime-cache",
                         label, ["+exec", "configs/" + cfg.name], 240, visible=True)
    finally:
        for path in (*created, *saves):
            path.unlink(missing_ok=True)
    data = log.partition("SCORE_START")[2].partition("SCORE_END")[0]
    expected = {"score_scorer": [4, 2, 4, 5, 4], "player1": [1, -1, 1, 1, 1, 0], "score_hazard": [-1]}
    results = {name: [int(value) for value in re.findall(rf"^{name}: (-?\d+)\s*$", data, re.M)]
               for name in expected}
    print(game / f"logs/{label}.log", results)
    if results != expected or log.count(f"Saved '{label}'") != 1:
        raise AssertionError((results, expected))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--title", choices=("jk2", "jk3", "both"), default="both")
    args = parser.parse_args()
    for title in (("jk2", "jk3") if args.title == "both" else (args.title,)):
        run(args.q4, title)
