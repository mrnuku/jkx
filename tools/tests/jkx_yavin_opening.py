"""Run the authored Academy opening through the mission transition in the staged client."""
import argparse
from pathlib import Path
import re

from jkx_yavin_scripts import MOVIES
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--mode", choices=("skip", "dialogue", "full"), default="skip")
    args = parser.parse_args()
    label = "yavin-opening-" + args.mode
    cfg = PROFILE / "jkx/configs" / (label + ".cfg")
    commands = ["developer 1", "com_skipLoadingContinue 1",
                "com_skipModVideos " + ("0" if args.mode == "full" else "1"),
                "devmap jk3/yavin1"]
    for _ in range({"skip": 3, "dialogue": 36, "full": 60}[args.mode]):
        commands += ["waitMsec 5000", "testMission player1"]
    commands += ["testMission q3_combat_actor_spawner_616_actor", "echo OPENING_END", "quit", ""]
    with cfg.open("x", encoding="ascii") as output:
        output.write("\n".join(commands))
    try:
        (PROFILE / f"{label}-process.log").unlink(missing_ok=True)
        log = native_run(RUNTIME / "openQ4-client_x64.exe", RUNTIME, args.q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label, ["+exec", "configs/" + cfg.name],
                         720, cinematics=args.mode != "skip", visible=True)
    finally:
        cfg.unlink(missing_ok=True)
    maps = re.findall(r"^Map: (\S+)", log, re.M)
    movies = re.findall(r"JKX_VIDEO_(?:START|SKIPPED) name=(\w+)", log)
    failed = sorted(set(re.findall(r"JKX actor spawner '([^']+)' cannot spawn", log)))
    print(PROFILE / f"jkx/logs/{label}.log", maps, movies, failed)
    if maps != ["jk3/yavin1", "jk3/yavin1b"] or "OPENING_END" not in log:
        raise RuntimeError("The opening did not complete through the map exit")
    if "testMission: name=q3_combat_actor_spawner_616_actor health=100" not in log:
        raise RuntimeError("Missing playable companion on arrival")
    if args.mode != "skip" and movies != list(MOVIES):
        raise RuntimeError("Movie requests are missing or out of order")
    if args.mode == "full" and re.findall(r"JKX_VIDEO_STOP name=(\w+) reason=complete ", log) != list(MOVIES):
        raise RuntimeError("Incomplete movie playback")
    if "JKX_CINEMATIC_PROP_" in log or "JKX_ACTOR_SET_UNSUPPORTED" in log:
        raise RuntimeError("Cinematic prop or actor request rejected")
    if re.search(r"JKX_SOURCE_(?:AFFECT|REMOVE)_EMPTY[^\n]*'jedi_student\d+'", log):
        raise RuntimeError("Missing student during the opening or cast cleanup")
    if failed or "ERROR:" in log or "JKX exit cannot" in log:
        raise RuntimeError("Review cast and mission diagnostics")


if __name__ == "__main__":
    main()
