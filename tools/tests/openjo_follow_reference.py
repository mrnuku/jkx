# Copyright (C) 2026 JKX
"""Sample Outcast follower decisions and rendered projectile releases."""
import argparse
import math
from pathlib import Path
import re
import shutil
import subprocess
import sys


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--openjo", required=True, type=Path)
    parser.add_argument("--module", required=True, type=Path, help="OpenJK2 game module with the followprobe trace patch")
    parser.add_argument("--ledge", action="store_true", help="use the adjacent successful JKX landing as a control")
    parser.add_argument("--shots", action="store_true", help="sample Jan firing at a stormtrooper in Kejim Post")
    parser.add_argument("--moving-shots", action="store_true", help="sample releases as Jan follows Kyle past the firing position")
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[2]
    home = root / ".tmp/jkx/test-profiles/saber-parity/openjk"
    label = "follow-ledge" if args.ledge else "follow-rim"
    cfg = home / "OpenJK" / (label + ".cfg")
    module = cfg.parent / args.module.name
    guide = "648 -1180" if args.ledge else "668 -1160"
    commands = ["wait 90", "notarget", "npc kill all", "setviewpos 648 -1072 -86 0",
                "wait 2", "npc spawn luke follower", f"setviewpos {guide} -6 90", "wait 12",
                "followprobe follower begin"] + ["wait 2", "followprobe follower"] * 180 + ["quit"]
    scene = "pit"
    if args.shots or args.moving_shots:
        scene = "kejim_post"
        label = "follow-moving-shots" if args.moving_shots else "follow-shots"
        cfg = home / "OpenJK" / (label + ".cfg")
        commands = ["wait 90", "exitview", "wait 180", "god", "notarget", "npc kill all", "wait 30",
                    "set g_traceFollowerShots 1", "setviewpos 166 -1796 -34 0", "wait 2",
                    "npc spawn jan shooter", "wait 15", "followprobe shooter begin",
                    "setviewpos 412 -1796 -34 0", "wait 2", "npc spawn stormtrooper defender"]
        if args.moving_shots:
            commands.append("setviewpos 395 -1760 -20 0")
            commands.extend(["wait 1", "followprobe shooter"] * 300)
        else:
            commands.extend(["setviewpos 150 -1770 -20 0", "wait 300"])
        commands.append("quit")
    options = {"fs_homepath": home, "fs_basepath": args.openjo.resolve().parent, "fs_game": "OpenJK",
               "r_fullscreen": 0, "r_mode": -1, "r_customwidth": 1920, "r_customheight": 1080,
               "s_initsound": 0, "s_volume": 0, "s_musicvolume": 0, "s_volumeVoice": 0,
               "in_mouse": 0, "com_maxfps": 60, "com_maxfpsUnfocused": 60, "g_spskill": 1}
    launch = [arg for key, value in options.items() for arg in ("+set", key, str(value))]
    startup = None
    if sys.platform == "win32":
        startup = subprocess.STARTUPINFO()
        startup.dwFlags |= subprocess.STARTF_USESHOWWINDOW
        startup.wShowWindow = 4
    log = home / (label + ".log")
    destination = module.open("xb")
    try:
        with destination:
            with args.module.open("rb") as source:
                shutil.copyfileobj(source, destination)
        cfg.write_text("\n".join(commands) + "\n", encoding="ascii")
        with log.open("wb") as output:
            subprocess.run([str(args.openjo.resolve()), *launch, "+devmap", scene, "+exec", cfg.name],
                           cwd=home, stdout=output, stderr=subprocess.STDOUT, timeout=100,
                           startupinfo=startup, check=True)
    finally:
        module.unlink()
    if args.shots or args.moving_shots:
        angles = []
        bursts = []
        trace = log.read_text(errors="replace")
        speeds = {int(t): math.hypot(float(x), float(y)) for t, x, y in re.findall(
            r"FOLLOW_REFERENCE t=(\d+) actor=shooter feet=[-\d. ]+ velocity=([-\d.]+) ([-\d.]+)", trace)}
        moving = []
        for line in trace.splitlines():
            if "FOLLOW_MISSILE actor=shooter " not in line:
                continue
            fields = dict(re.findall(r"(\w+)=(-?[\d.]+)", line))
            if fields["behavior"] != "3" or fields["temp"] != "0" or fields["weapon"] != "3" or fields["alt"] != "1":
                continue
            tick = int(fields["t"])
            if not bursts or tick - bursts[-1][-1] > 100:
                bursts.append([])
            bursts[-1].append(tick)
            if abs(tick - int(fields["pose"])) > 100:
                continue
            muzzle, bolt = [list(map(float, match.split())) for match in re.findall(r"(?:muzzleDir|dir)=\(([^)]+)\)", line)]
            cosine = sum(a * b for a, b in zip(muzzle, bolt)) / (math.hypot(*muzzle) * math.hypot(*bolt))
            angles.append(math.degrees(math.acos(max(-1, min(1, cosine)))))
            if args.moving_shots and speeds.get(tick, 0) > 1:
                moving.append((tick, round(speeds[tick], 1), round(angles[-1], 2)))
        if not angles:
            raise RuntimeError(f"No follower releases with a current rendered pose in {log}")
        if args.moving_shots:
            if not moving:
                raise RuntimeError(f"No pose and moving follower sampled at the same release tick in {log}")
            print(f"Moving releases (game ms, horizontal units/s, muzzle-to-bolt degrees): {moving}")
        elif not any(len(burst) == 4 and burst[-1] - burst[0] == 300 for burst in bursts):
            raise RuntimeError(f"No complete alternate blaster burst in {bursts}")
        print(f"Jan: {len(angles)} follower releases, rendered muzzle to bolt {min(angles):.2f}..{max(angles):.2f} degrees")
        return
    pattern = (r"\bFOLLOW_REFERENCE t=(\d+) actor=follower feet=([-\d. ]+) velocity=([-\d. ]+) "
               r"ground=(\d+) leaderFeet=([-\d. ]+) enemy=(-?\d+) behavior=(\d+)")
    samples = {}
    for t, feet, velocity, ground, guide_feet, enemy, behavior in re.findall(pattern, log.read_text(errors="replace")):
        if enemy != "-1" or behavior != "3":
            raise RuntimeError(f"Follower had an enemy or left BS_FOLLOW_LEADER at {t}")
        samples[int(t)] = (list(map(float, feet.split())), list(map(float, velocity.split())),
                           int(ground), list(map(float, guide_feet.split())))
    if not samples:
        raise RuntimeError(f"No follower observations in {log}")
    first, last = min(samples), max(samples)
    start = samples[first][0]
    finish, _, support, guide_feet = samples[last]
    if (start[:2] != [712, -1072] or guide_feet[:2] != list(map(float, guide.split())) or
            not 75 <= guide_feet[2] - start[2] <= 82 or support != 1022 or
            abs(finish[2] - guide_feet[2]) > 1 or max(v[1][2] for v in samples.values()) <= 0):
        raise RuntimeError(f"Expected a lower-floor start, takeoff and upper-floor landing: {samples[first]}, {samples[last]}")
    print(f"{len(samples)} game ticks: follower {start} to {finish} on world, guide {guide_feet}")


if __name__ == "__main__":
    main()
