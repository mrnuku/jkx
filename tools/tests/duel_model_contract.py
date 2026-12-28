# Copyright (C) 2026 JKX
"""Verify live JKX animation lookup and named body surfaces in a Pit duel trace."""

import argparse
from pathlib import Path
import re


def check(trace: str) -> None:
    actors = ("luke", "tavion")
    for actor in actors:
        clips = re.findall(rf"^SABER_BIND actor={actor} .*?clip=(BOTH_\w+) ", trace, re.M)
        if not clips:
            raise ValueError(f"{actor} did not bind any Outcast move")
        print(f"{actor}: {len(clips)} bindings, {len(set(clips))} clips")

    contacts = {}
    for tick, victim, location, before, after in re.findall(
        r"^SABER_BODY_DAMAGE t=(\d+) victim=(luke|tavion) incoming=\d+ location=(\d+) "
        r"quarters=\d+ health=(-?\d+)->(-?\d+)", trace, re.M
    ):
        if int(location) > 0 and int(before) > int(after):
            contacts[tick, victim, after] = location

    hits = [(tick, actor, victim, contacts[tick, victim, hp]) for actor, victim, hp, tick in re.findall(
        r"^JKX_DUELIST_HIT (luke|tavion) (luke|tavion) (-?\d+) t=(\d+) damage=[1-9]\d* ", trace, re.M
    ) if actor != victim and (tick, victim, hp) in contacts]
    if not hits:
        raise ValueError("No named-location health loss paired with a saber hit on the same actor and tick")
    print(f"{len(hits)} matched body hits. First tick, attacker, victim, location: {hits[0]}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("logs", nargs="+", type=Path)
    for path in parser.parse_args().logs:
        check(path.read_text(encoding="utf8", errors="replace"))
