"""Verify Outcast gait commands in staged SP and MP model declarations."""

import argparse
from pathlib import Path
import re


ROOT = Path(__file__).resolve().parents[2]

# One-based equivalents of Outcast LOWERSOUNDS offsets.
GAITS = {
    "WALK1": [7, 21], "WALK2": [6, 19], "RUN1": [9, 21], "RUN2": [9, 21],
    "WALKBACK1": [4, 11], "WALKBACK2": [4, 11], "RUNBACK1": [4, 9], "RUNBACK2": [4, 9],
}
KYLE = GAITS | {
    "WALK7": [6, 16], "WALL_FLIP_LEFT": [2, 5], "WALL_FLIP_RIGHT": [2, 5],
    "WALL_RUN_LEFT": [5, 9, 13, 17], "WALL_RUN_RIGHT": [5, 9, 13, 17], "WALL_FLIP_BACK1": [2, 3, 6],
}
JEDI = GAITS | {"WALL_RUN_LEFT": [6, 10, 14, 18], "WALL_RUN_RIGHT": [6, 10, 14, 18],
                "WALL_FLIP_BACK1": [2, 4, 8]}
ARMORED = JEDI | {"DEATH13": [13, 18, 50, 51], "DEATH17": [44, 51],
                  "DEATH18": [21, 22, 39], "DEATH19": [21, 22, 39]}


def verify(game: Path) -> None:
    directory = game / "def"

    def commands(stem: str, clip: str, frames: list[int]) -> None:
        text = (directory / f"{stem}.def").read_text()
        if stem == "saber_styles":
            text = text.split("model kyle_mp_model\n", 1)[1]
        text = re.split(r"^(?:entityDef|model) ", text, flags=re.M)[1 if stem != "saber_styles" else 0]
        found = re.findall(rf"^anim {clip} (\S+)(?:\s*\{{([^}}]*)\}})?", text, re.M)
        assert len(found) == 1, (stem, clip, found)
        path, body = found[0]
        assert (game / path.strip('"')).is_file(), path
        actual = list(map(int, re.findall(r"^frame (\d+) footstep$", body, re.M)))
        assert frames == actual, (stem, clip, frames, actual)

    actors = {"kyle_presentation": KYLE, "jan_gameplay_media": GAITS, "base_security": GAITS,
              "stormtrooper_af_model": ARMORED, "shuttle_guards": ARMORED,
              "luke": JEDI, "tavion": JEDI}
    for path in directory.glob("*.def"):
        if path.stem in ("desann", "reborn", "rebornacrobat", "rebornforceuser", "rebornfencer", "rebornboss"):
            actors[path.stem] = JEDI
        elif path.stem in ("shadowtrooper", "shadowtrooper2"):
            actors[path.stem] = ARMORED
    for stem, steps in actors.items():
        for clip, frames in steps.items():
            commands(stem, "BOTH_" + clip, frames)
        if stem != "kyle_presentation":
            gait = "2" if stem in ("shadowtrooper", "shadowtrooper2") or steps is JEDI else "1"
            for alias in ("walk", "run"):
                commands(stem, alias, steps[alias.upper() + gait])
        if stem == "stormtrooper_af_model":
            for number in (13, 17, 18, 19):
                commands(stem, f"death{number}", steps[f"DEATH{number}"])
        print(stem, sum(map(len, steps.values())), "authored step commands")

    # CG_InWalkingAnim and CG_RunLerpFrame have their own thresholds. Short
    # strafing clips cannot cross the second threshold. Flips clear SP cues.
    for clip, frames in {
        "WALK1": [4, 19], "WALK2": [4, 19], "RUN1": [4, 19], "RUN2": [4, 19],
        "WALKBACK1": [4, 19], "WALKBACK2": [4, 10], "RUNBACK1": [4, 10], "RUNBACK2": [4, 10],
        "RUNSTRAFE_LEFT1": [4], "RUNSTRAFE_RIGHT1": [4],
        "WALL_RUN_LEFT": [3, 9, 13, 17], "WALL_RUN_RIGHT": [3, 9, 13, 17],
        "WALL_FLIP_BACK1": [], "WALL_FLIP_LEFT": [], "WALL_FLIP_RIGHT": [],
    }.items():
        commands("saber_styles", "BOTH_" + clip, frames)
    for suffix in ("models", "team_models"):
        path = directory / f"jk2mp_{suffix}.def"
        if path.exists():
            parents = re.findall(r"^inherit (\w+)$", path.read_text(), re.M)
            assert set(parents) == {"kyle_mp_model"}, (suffix, set(parents))
    print("JK2MP independent thresholds and roster bindings verified")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", type=Path, default=ROOT / ".install/jkx")
    verify(parser.parse_args().game)
