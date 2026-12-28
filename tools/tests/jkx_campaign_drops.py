# Copyright (C) 2026 JKX
"""Check campaign weapon drops, including NPC thermal windup and player charge."""
import argparse
import math
from pathlib import Path
import re
import sys
import uuid

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import ROOT, RUNTIME, native_run


def run(q4, title, cause):
    profile = ROOT / ".tmp/jkx/test-profiles/campaign-world-mode-fixture"
    game = profile / "jkx"
    label = f"drops_{title}_{uuid.uuid4().hex[:8]}"
    cfg = game / f"configs/{label}.cfg"
    script = cfg.with_suffix(".script")
    academy = title == "jk3"
    names = ("Checkpoint0", "Checkpoint1") if academy else ()
    saves = [game / f"savegames/{name}.{ext}" for name in names for ext in ("save", "txt", "jpg")]
    if not game.is_dir() or game.resolve() != game:
        raise FileNotFoundError(game)
    for path in (cfg, script, *saves):
        if not path.resolve().is_relative_to(game) or path.exists() or path.is_symlink():
            raise FileExistsError(path)
    commands = [
        "developer 1", "d_weapon 2", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
        "com_showFPS 1", "com_showLightCount 1",
        *(["devmap jk3/yavin1b", "waitMsec 16000"] if academy else
          ["devmap jk2/pit", "waitMsec 1500", "remove tavion"]),
        "notarget", "give all", "testWeaponScope weapon_thermal", "waitMsec 1600", "echo DROP_START",
    ]
    x, y, z = (224, -4656, 470) if academy else (800, -1220, -8)
    for index, (name, actor, weapon) in enumerate((
        ("rifle", "stormtrooper", "e11"), ("cells", "stormtrooper", "demp2"),
        ("belt", "stormtrooper", "thermal"), ("imperial", "default_imperial", "bryar"),
        ("thrower", "stormtrooper", "thermal"),
    )):
        commands.append(
            f'spawn {actor} name {name} title {title} weapon_attack {weapon} team 1 ignore_enemies 1 '
            f'health 30 passive 1 neverDormant 1 angle {90 * (index + 1) % 360} origin "{x + index * 64} {y} {z}"'
        )
    commands.extend([
        "wait 10", "damage rifle 100 damage_force_lightning",
        f"testMission call killTwice configs/{script.name}", "waitMsec 250",
        "damage belt 100 damage_force_lightning", "damage imperial 100 damage_force_lightning", "wait 12",
        # Cmd_Kill_f rejects direct suicide in the first five seconds.
        "waitMsec 3200", "openq4_testInput 1000 zoom", "waitMsec 400",
        "kill" if cause == "command" else "damage player1 500 damage_force_lightning",
        "waitMsec 800", "echo DROP_END", "quit",
    ])
    cfg.parent.mkdir(parents=True, exist_ok=True)
    with cfg.open("x", encoding="ascii") as output:
        output.write("\n".join(commands) + "\n")
    try:
        with script.open("x", encoding="ascii") as output:
            output.write('''scriptEvent void attack( string attackName, string jointName );
#ifndef JKX_NATIVE_KILL_EVENT
#define JKX_NATIVE_KILL_EVENT
scriptEvent void jkxKill( string target, string source );
#endif
void killTwice() {
    entity victim = sys.getEntity("cells");
    entity thrower = sys.getEntity("thrower");
    victim.jkxKill("self", "direct_drop");
    victim.jkxKill("self", "duplicate_drop");
    thrower.attack("thermal", "rhand");
    thrower.jkxKill("self", "windup_drop");
    thrower.jkxKill("self", "duplicate_drop");
}
''')
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4, profile, ROOT / ".tmp/jkx/runtime-cache",
                         label, ["+exec", "configs/" + cfg.name], 240, visible=True, render_api="vulkan")
    finally:
        for path in (cfg, script, *saves):
            path.unlink(missing_ok=True)
    data = log.partition("DROP_START")[2].partition("DROP_END")[0]
    items = re.findall(r"JKX_SP_DROP actor=(rifle|cells|belt|imperial|player1|thrower) item=(\S+) count=(\d+)", data)
    # Player charge uses BOTH_THERMAL_READY. Only the NPC's BOTH_ATTACK10
    # releases a live grenade, even if the player is charging alternate fire.
    belt = "weapon_thermal_pickup" if academy else "ammo_thermal"
    expected = [("rifle", "item_e11", "15"), ("cells", "item_demp2", "10"),
                ("belt", belt, "4"), ("player1", belt, "0")]
    releases = re.findall(r"JKX_SP_DROP actor=(\S+) item=thermal_projectile speed=(\S+)", data)
    print(game / f"logs/{label}.log", items, releases)
    if items != expected or releases != [("thrower", "135.0")] or "JKX_THERMAL_SHOT" in data:
        raise AssertionError((items, expected, releases))
    launches = re.findall(r"JKX_SP_DROP actor=(rifle|cells|belt) item=\S+ count=\d+ yaw=(\S+) "
                          r"velocity=(\S+ \S+ \S+) side=([01]) owner=(-?\d+)", data)
    if [actor for actor, *_ in launches] != ["rifle", "cells", "belt"] or len({row[-1] for row in launches}) != 3:
        raise AssertionError(launches)
    for (actor, yaw, velocity, side, owner), facing in zip(launches, (90, 180, 270)):
        angle = math.radians(float(yaw))
        vx, vy, vz = map(float, velocity.split())
        # Printed yaw is rounded to a tenth of a degree. Failed trajectory
        # bindings produce zero velocity even when inventory grants succeed.
        if (abs(math.remainder(float(yaw) - facing, 360)) > 0.1
                or abs(vx - 150 * math.cos(angle)) > 0.15 or abs(vy - 150 * math.sin(angle)) > 0.15
                or not 150 <= vz <= 250 or int(side) != (actor != "belt") or not int(owner)):
            raise AssertionError((actor, yaw, velocity, side, owner))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--title", choices=("jk2", "jk3", "both"), default="both")
    parser.add_argument("--cause", choices=("command", "damage"), default="command")
    args = parser.parse_args()
    for title in (("jk2", "jk3") if args.title == "both" else (args.title,)):
        run(args.q4, title, args.cause)
