# Copyright (C) 2026 JKX
"""Summarize completed Pit spectator traces on a common one-second clock."""

from collections import Counter
from dataclasses import dataclass, field
from math import dist
from pathlib import Path
import re


@dataclass
class Battle:
    health: dict = field(default_factory=dict)
    positions: dict = field(default_factory=dict)
    goals: dict = field(default_factory=dict)
    samples: dict = field(default_factory=dict)
    clips: Counter = field(default_factory=Counter)
    started: int | None = None
    last_damage: int | None = None
    time: int = 0
    loser: str = ""

    def observe(self, actor, health):
        if self.started is None:
            self.started = self.time
        if actor in self.health and health < self.health[actor]:
            self.last_damage = self.time
        self.health[actor] = health
        if health <= 0:
            self.loser = actor

    def sample(self, distance):
        self.samples[(self.time - self.started) // 1000] = distance


def read_battle(path, native):
    battle = Battle()
    poses = {}
    completed = False
    for line in path.read_text(errors="replace").splitlines():
        if "DUEL_FINISHED_" in line:
            completed = True
        if battle.loser:
            continue
        if native:
            if match := re.search(r"testMissionPlayer: .* time=(\d+)", line):
                battle.time = int(match[1])
            if match := re.search(r"testMission: name=(luke|tavion) health=(-?\d+) .* origin=\(([^)]+)\)", line):
                battle.observe(match[1], int(match[2]))
                battle.positions[match[1]] = tuple(map(float, match[3].split()))
                if match[1] == "tavion" and len(battle.positions) == 2:
                    battle.sample(dist(*battle.positions.values()))
            if match := re.search(r"testMissionAI: name=(luke|tavion) .*? goal=(\S+)", line):
                battle.goals[match[1]] = match[2]
            if match := re.match(r"JKX_DUELIST (\w+) (BOTH_\w+).* time=(\d+)", line):
                battle.clips[match[1], match[2]] += 1
        else:
            if match := re.search(r"DUEL_TICK t=(\d+) actor=(luke|tavion) .* dist=([\d.]+) hp=(-?\d+) legs=(\w+)", line):
                battle.time = int(match[1])
                actor = match[2]
                battle.observe(actor, int(match[4]))
                battle.sample(float(match[3]))
                if poses.get(actor) != match[5]:
                    battle.clips[actor, match[5]] += 1
                    poses[actor] = match[5]
            if match := re.search(r"DUEL_DEATH t=(\d+) actor=(luke|tavion) .* hp=(-?\d+)", line):
                battle.time = int(match[1])
                battle.observe(match[2], int(match[3]))
    return battle, completed


def main():
    profiles = Path(__file__).resolve().parents[2] / ".tmp/jkx/test-profiles"
    print("engine placement trial outcome seconds close_samples/total flip_starts_L/T final_HP_L/T closing/far-stable/opening")
    for engine, directory in (("OpenJK2", "saber-parity/openjk"), ("JKX", "charge-light/jkx/logs")):
        for path in sorted((profiles / directory).glob("pit-saber-battle_*_trial*.log")):
            placement, trial = path.stem.split("_")[-2:]
            battle, complete = read_battle(path, engine == "JKX")
            if (not complete and not battle.loser) or battle.started is None:
                continue
            winner = {"luke": "Tavion", "tavion": "Luke", "": "timeout"}[battle.loser]
            close = sum(distance <= 100 for distance in battle.samples.values())
            movement = Counter()
            for i, distance in sorted(battle.samples.items()):
                if distance > 100 and i - 1 in battle.samples:
                    delta = distance - battle.samples[i - 1]
                    movement["closing" if delta < -1 else "opening" if delta > 1 else "stable"] += 1
            actors = ("luke", "tavion")
            flips = [sum(n for (name, clip), n in battle.clips.items()
                         if name == actor and clip.startswith("BOTH_JUMPFLIP")) for actor in actors]
            print(engine, placement, trial, winner, round((battle.time - battle.started) / 1000, 1),
                  f"{close}/{len(battle.samples)}", *flips, *(battle.health.get(actor) for actor in actors),
                  "/".join(str(movement[k]) for k in ("closing", "stable", "opening")))
            if not battle.loser:
                elevation = (battle.positions["tavion"][2] - battle.positions["luke"][2]
                             if all(actor in battle.positions for actor in actors) else None)
                print("  last observed health loss (ms from start):",
                      None if battle.last_damage is None else battle.last_damage - battle.started,
                      "Tavion minus Luke elevation:", elevation, "last positions:", battle.positions, "goals:", battle.goals)


if __name__ == "__main__":
    main()
