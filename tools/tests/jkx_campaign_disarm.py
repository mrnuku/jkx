# Copyright (C) 2026 JKX
"""Use ordinary Force Pull input against a living rifle carrier in both campaigns."""
import argparse
from pathlib import Path
import re
import sys
import uuid

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import ROOT, RUNTIME, native_run


def run(q4, title):
    profile = ROOT / ".tmp/jkx/test-profiles/campaign-world-mode-fixture"
    game = profile / "jkx"
    label = f"disarm_{title}_{uuid.uuid4().hex[:8]}"
    cfg = game / f"configs/{label}.cfg"
    academy = title == "jk3"
    names = ("Checkpoint0", "Checkpoint1") if academy else ()
    saves = [game / f"savegames/{name}.{ext}" for name in names for ext in ("save", "txt", "jpg")]
    script = cfg.with_suffix(".script")
    for path in (cfg, script, *saves):
        if not path.resolve().is_relative_to(game) or path.exists() or path.is_symlink():
            raise FileExistsError(path)
    commands = [
        "developer 1", "d_force 2", "d_weapon 2", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
        "com_showFPS 1", "com_showLightCount 1",
        "devmap jk3/yavin1b" if academy else "devmap jk2/kejim_post",
        "waitMsec 16000" if academy else "waitMsec 7000", "god", "notarget",
    ]
    if academy:
        commands.append('spawn func_static name floor_probe angle 0 origin "294 -4843 900" '
                        'mins "-1200 -1200 -10" maxs "1200 1700 0" solid 1')
    eye, origin = ("300 -4643 971", "464 -4643 905") if academy else ("280 -1796 8", "444 -1796 -62")
    cases = [("weak", 1, 180, 0), ("rear", 2, 0, 0)]
    if academy:
        cases.append(("guard", 2, 180, 1))
    cases.append(("front", 2, 180, 0))
    for name, rank, yaw, no_flee in cases:
        commands += [
            f"setviewpos {eye} 0 0 0", "waitMsec 500",
            f'spawn stormtrooper name {name} title {title} origin "{origin}" angle {yaw} '
            f'behavior bs_wait ignoreEnemies 1 weapon_attack e11 no_flee {no_flee} team 1 neverDormant 1',
            f"testMission call ready{rank}" + (f" configs/{script.name}" if name == "weak" else ""),
            "waitMsec 650", f"testMission {name}", "testMission player1",
            f"openq4_testInput 150 aim {name}", "waitMsec 200",
            f"openq4_testInput 100 impulse 55 aim {name}", "waitMsec 250",
            f"""script 'sys.println("PULL_STATE {name} " + ${name}.getKey("weapon_none") + " energy=" + $player1.getKey("forcePower") + " rank=" + $player1.getKey("force_pull_level") + " ready=" + $player1.getKey("force_throw_ready"))'""",
            f"testMission {name}", f"remove {name}", "waitMsec 1500",
        ]
    commands.append("quit")
    cfg.parent.mkdir(parents=True, exist_ok=True)
    with cfg.open("x", encoding="ascii") as output:
        output.write("\n".join(commands) + "\n")
    try:
        with script.open("x", encoding="ascii") as output:
            # Isolate the cast debit. Passive recovery can otherwise refund
            # two points during the 250 ms displacement observation window.
            for i in (1, 2):
                output.write(f'void ready{i}() {{ $player1.setKey("force_jump_level","3"); '
                             '$player1.setKey("force_regen_at","999999"); '
                             f'$player1.setKey("force_pull_level","{i}"); $player1.setKey("forcePower","100"); }}\n')
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(), profile, ROOT / ".tmp/jkx/runtime-cache",
                         label, ["+exec", "configs/" + cfg.name], 240, visible=True, render_api="vulkan")
    finally:
        for path in (cfg, script, *saves):
            path.unlink(missing_ok=True)
    check(log, cases, game / f"logs/{label}.log")


def check(log, cases, path):
    states = re.findall(r"^PULL_STATE (\w+) (\d*) energy=(\d+) rank=(\d+) ready=(\d+)", log, re.M)
    drops = re.findall(r"JKX_SP_DROP actor=(weak|rear|guard|front) item=(\S+) count=(\d+)", log)
    print(path.stem, states, drops)
    velocity = re.findall(r"JKX_PULL_DISARM actor=front weapon=e11 rank=2 dropped=1 velocity=([^\r\n]+)", log)
    if ([(name, value == "1", int(energy), int(rank)) for name, value, energy, rank, _ in states]
            != [(name, name == "front", 85, rank) for name, rank, _, _ in cases]
            or drops != [("front", "item_e11", "15")]
            or len(velocity) != 1 or tuple(map(float, velocity[0].split())) != (-492, 0, 150)):
        raise AssertionError(path)
    for name, *_ in cases:
        health = re.findall(rf"testMission: name={name} health=(-?\d+)", log)
        if len(health) != 2 or min(map(int, health)) <= 0:
            raise AssertionError((name, health, path))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--title", choices=("jk2", "jk3", "both"), default="both")
    args = parser.parse_args()
    for title in (("jk2", "jk3") if args.title == "both" else (args.title,)):
        run(args.q4, title)
