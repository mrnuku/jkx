# Copyright (C) 2026 JKX
"""Travel from Pit2 to a named start appended to Pit in the isolated SP profile."""
import argparse
import filecmp
from pathlib import Path
import re
import sys
import uuid

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run


# Q4 appends .entx point entities after loading collision. Never publish a .map
# or replacement .ent. The stock start is at x=312 on the same platform.
START = """{
"classname" "info_player_start"
"name" "probe_pit_start"
"source_targetname" "pit_return"
"origin" "344 -1080 216"
}
"""


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    args = parser.parse_args()
    q4 = args.q4.resolve(strict=True)
    cache = ROOT / ".tmp/jkx/runtime-cache"
    game = PROFILE / "jkx"
    label = "named-arrival-" + uuid.uuid4().hex[:12]
    cfg = game / "configs" / (label + ".cfg")
    point = game / "maps/jk2/pit.entx"
    for root in (PROFILE, cache, RUNTIME):
        for arena in ("pit", "pit2"):
            for extension in ("ent", "entx", "map", "proc"):
                path = root / f"jkx/maps/jk2/{arena}.{extension}"
                if root == RUNTIME and extension in ("map", "proc"):
                    if not path.is_file():
                        raise FileNotFoundError(path)
                elif extension == "proc" and path.is_file() and not path.is_symlink():
                    if not filecmp.cmp(path, RUNTIME / f"jkx/maps/jk2/{arena}.proc", shallow=False):
                        raise RuntimeError(f"Stale geometry in the test profile: {path}")
                elif path.exists() or path.is_symlink():
                    raise FileExistsError(path)
    # A real session "map" command writes the arrival autosave even from devmap.
    autosaves = [game / f"savegames/Autosave_jk2_pit.{ext}" for ext in ("save", "txt")]
    for path in (point, cfg, *autosaves):
        if not path.resolve().is_relative_to(game.resolve()) or path.exists() or path.is_symlink():
            raise FileExistsError(path)
    commands = [
        "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1", "developer 1",
        "devmap jk2/pit2", "wait 90", "testMission player1",
        'spawn post_exit name probe_pit_exit nextMap "jk2/pit" spawntarget PIT_RETURN',
        "wait 4", "trigger probe_pit_exit", "wait 120",
        "testMission probe_pit_start", "testMission player1", "quit",
    ]
    created = []
    try:
        for path, data in ((point, START), (cfg, "\n".join(commands) + "\n")):
            path.parent.mkdir(parents=True, exist_ok=True)
            with path.open("x", encoding="ascii") as output:
                created.append(path)
                output.write(data)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4, PROFILE, cache, label,
                         ["+exec", "configs/" + cfg.name], 240, visible=True)
    finally:
        for path in (*created, *autosaves):
            path.unlink(missing_ok=True)
    print(game / f"logs/{label}.log")
    if re.findall(r"Mission title (\w+) map (\S+)", log) != [("jk2", "maps/jk2/pit2"), ("jk2", "maps/jk2/pit")]:
        raise RuntimeError("Expected a single Pit2 to Pit campaign transition")
    arrival = log.split("Mission title jk2 map maps/jk2/pit2", 1)[1].split("Mission title jk2 map maps/jk2/pit", 1)[1]
    if "Entity string: appended 1 entities from maps/jk2/pit.entx" not in arrival:
        raise RuntimeError("Missing append-only campaign start")
    for actor in ("probe_pit_start", "player1"):
        match = re.search(rf"testMission: name={actor} .*?origin=\(([^)]+)\)", arrival)
        if not match:
            raise RuntimeError(f"No arrival position for {actor}")
        x, y, z = map(float, match[1].split())
        if abs(x - 344) > 0.5 or abs(y + 1080) > 0.5 or not 190 <= z <= 217:
            raise RuntimeError(f"Incorrect arrival for {actor}: {match[1]}")
    print("Pit2 exit selected the named Pit start instead of the unnamed default")


if __name__ == "__main__":
    main()
