# Copyright (C) 2026 JKX
"""Verify SP handicap, live cap changes and save restoration on both campaigns."""
import argparse
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run


def run(q4, title):
    academy = title == "jk3"
    label = "campaign_handicap_" + title
    config = PROFILE / "jkx/configs"
    cfg = config / (label + ".cfg")
    commands = ["com_showFPS 1", "com_showLightCount 1", "developer 1", "com_skipLoadingContinue 1",
                "set handicap 17", "devmap jk3/yavin1b" if academy else "devmap jk2/pit",
                "waitMsec 9500" if academy else "waitMsec 1500", "god", "notarget"]
    expected = {}

    def sample(name, health, armor=17 if academy else 0):
        expected[name] = (health, armor)
        commands.extend([f"echo HEALTH_{name}", "testMission player1", f"echo END_{name}"])

    sample("start", 17)
    commands += ["set handicap 63", "wait 10"]
    sample("cap_only", 17)
    if academy:
        commands += ["playerModel jedi_hm head_a1 torso_a1 lower_a1", "wait 10"]
        sample("model", 17)
    commands += ["give health 41", "wait 10", f"saveGame {label}", "wait 25",
                 "set handicap 0", "wait 10", "give health", "wait 10"]
    sample("invalid_low", 100)
    commands += [f"loadGame {label}", "wait 60"]
    sample("restore", 41)
    commands += ["give health", "wait 10"]
    sample("saved_cap", 63)
    commands += ["set handicap 101", "wait 10", "give health", "wait 10"]
    sample("invalid_high", 100)
    if academy:
        # Reuse the process and change the cap before each new world. A
        # previous campaign's current health and shields must not travel.
        commands += ["set handicap 38", "devmap jk2/pit", "waitMsec 1500", "god", "notarget"]
        sample("outcast", 38, 0)
        commands += ["set handicap 72", "devmap jk3/yavin1b", "waitMsec 9500", "god", "notarget"]
        sample("academy", 72, 72)
    commands += ["quit"]
    config.mkdir(parents=True, exist_ok=True)
    with cfg.open("x", encoding="ascii") as output:
        output.write("\n".join(commands) + "\n")
    try:
        (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True), PROFILE,
                         ROOT / ".tmp/jkx/runtime-cache", label, ["+exec", "configs/" + cfg.name],
                         240, visible=True)
    finally:
        cfg.unlink()
    for name, pair in expected.items():
        section = log.partition("HEALTH_" + name)[2].partition("END_" + name)[0]
        health = re.search(r"testMission: name=player1 health=(\d+)", section)
        armor = re.search(r"testMissionPlayer: name=player1 armor=(\d+)", section)
        if not health or not armor or (int(health[1]), int(armor[1])) != pair:
            raise AssertionError((title, name, pair, section[:1200]))
        print(title, name, pair)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--title", choices=("jk2", "jk3"))
    args = parser.parse_args()
    for title in ([args.title] if args.title else ("jk2", "jk3")):
        run(args.q4, title)
