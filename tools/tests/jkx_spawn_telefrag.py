# Copyright (C) 2026 JKX
"""Verify campaign KillBox at the last available Pit and Yavin1b start."""
import argparse
from pathlib import Path
import re
import sys
import uuid

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import ROOT, RUNTIME, native_run


def occupant(name, x, y, z, undying=False):
    return f'''{{
"classname" "stormtrooper"
"name" "{name}"
"origin" "{x} {y} {z}"
"behavior" "bs_wait"
"ignoreEnemies" "1"
"health" "30"
"weapon_none" "1"
"script_undying" "{int(undying)}"
}}
'''


def check(q4, title):
    profile = ROOT / ".tmp/jkx/test-profiles/campaign-world-mode-fixture"
    cache = ROOT / ".tmp/jkx/runtime-cache"
    game = profile / "jkx"
    if not game.is_dir() or game.resolve() != game:
        raise FileNotFoundError(game)
    if title == "jk2":
        arena, x, y, z = "jk2/pit", 312, -1080, 216
    else:
        arena, x, y, z = "jk3/yavin1b", 296, -4848, 456
    label = f"spawn_overlap_{title}_{uuid.uuid4().hex[:8]}"
    cfg = game / f"configs/{label}.cfg"
    point = game / f"maps/{arena}.entx"
    for root in (profile, cache, RUNTIME):
        for extension in ("ent", "entx"):
            path = root / f"jkx/maps/{arena}.{extension}"
            if path.exists() or path.is_symlink():
                raise FileExistsError(path)
    saves = [game / f"savegames/Checkpoint{index}.{ext}" for index in (0, 1)
             for ext in ("save", "txt", "jpg")] if title == "jk3" else []
    for path in (point, cfg, *saves):
        if not path.resolve().is_relative_to(game) or path.exists() or path.is_symlink():
            raise FileExistsError(path)
    # Both overlapping bodies block the only start without overlapping one
    # another. The nearby control is solid but entirely outside the hull.
    points = (occupant("probe_blocker", x - 20, y, z) +
              occupant("probe_undying", x + 20, y, z, True) +
              occupant("probe_clear", x, y + 80, z))
    commands = [
        "developer 1", "g_debugDamage 1", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
        "com_showFPS 1", "com_showLightCount 1", f"devmap {arena}", "wait 15",
        "testMission probe_blocker", "testMission probe_undying", "testMission probe_clear",
        "testMission player1", "quit",
    ]
    created = []
    try:
        for path, data in ((point, points), (cfg, "\n".join(commands) + "\n")):
            path.parent.mkdir(parents=True, exist_ok=True)
            with path.open("x", encoding="ascii") as output:
                created.append(path)
                output.write(data)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4, profile, cache, label,
                         ["+exec", "configs/" + cfg.name], 240, visible=True)
    finally:
        for path in (*created, *saves):
            path.unlink(missing_ok=True)
    hits = re.findall(r"Damage: \d+ (probe_\w+) takes 100000 from \S+ .*? via damage_spawn_overlap,", log)
    health = {name: int(value) for name, value in
              re.findall(r"testMission: name=(probe_\w+|player1) health=(-?\d+)", log)}
    print(game / f"logs/{label}.log", hits, health)
    if sorted(hits) != ["probe_blocker", "probe_undying"] or health.get("probe_blocker", 1) > 0 or (
        health.get("probe_undying") != 1 or health.get("probe_clear") != 30 or health.get("player1", 0) <= 0
    ):
        raise AssertionError((hits, health))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--title", choices=("jk2", "jk3", "both"), default="both")
    args = parser.parse_args()
    for title in (("jk2", "jk3") if args.title == "both" else (args.title,)):
        check(args.q4, title)
