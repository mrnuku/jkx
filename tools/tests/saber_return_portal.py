# Copyright (C) 2026 JKX
"""Measure the Outcast returning-hilt bounce budget across a native visportal."""

import argparse
from pathlib import Path
import re
import sys

from renderer_shared_domain_qualification import _brush, _room
from saber_maglock_gallery import entity


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", required=True, type=Path)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[2]
    sys.path.insert(0, str(root / "tools/build"))
    from convert_kejim_campaign import native_run

    runtime = root / ".install"
    profile = root / ".tmp/jkx/test-profiles/charge-light"
    name = "saber_return_portal"
    path = Path("maps/jk2") / name
    game = runtime / "jkx"
    scratch = profile / "jkx"
    wall = "textures/rock/concrete_to_rock"
    brushes = _room(-320, -128, 420, 128, 168, wall)
    brushes.append(_brush(-2, -128, 0, 0, 128, 168, {"+x": "textures/editor/visportal"}, "textures/common/nodraw"))
    entities = [entity(dict(classname="worldspawn", title="jk2", player="player_pit"), brushes),
                entity(dict(classname="func_portal", name="gate", origin="0 0 80")),
                entity(dict(classname="info_player_start", origin="-160 0 4", angle="0"))]
    for i, x in enumerate((-244, -64, 108, 318)):
        for side in (-1, 1):
            entities.append(entity(dict(classname="light", name=f"lamp_{i}_{'left' if side > 0 else 'right'}",
                                        origin=f"{x} {side * 68} 114", light_radius="275 250 300",
                                        _color="0.52 0.49 0.44" if side > 0 else "0.42 0.47 0.52")))
    for name_suffix, x in (("approach", -100), ("return", 100)):
        entities.append(entity(dict(classname="light", name="gate_" + name_suffix,
                                    origin=f"{x} 0 82", light_radius="230 190 190",
                                    _color="0.52 0.48 0.42")))
    (game / path.with_suffix(".map")).write_text("Version 2\n" + "".join(entities), encoding="ascii")

    def run(suffix, commands, visible=False):
        label = name + "-" + suffix
        (profile / (label + "-process.log")).unlink(missing_ok=True)
        native_run(runtime / "jkx.exe", runtime, args.q4.resolve(), profile,
                   root / ".tmp/jkx/runtime-cache", label, commands, 120, visible=visible)
        return (scratch / "logs" / (label + ".log")).read_text(errors="replace")

    for ext in (".cm", ".proc"):
        (scratch / path.with_suffix(ext)).unlink(missing_ok=True)
    run("compile", ["+dmap", "shadowOpt", "1", path.as_posix()])
    for ext in (".cm", ".proc"):
        dest = game / path.with_suffix(ext)
        product = scratch / path.with_suffix(ext)
        if product.exists():
            product.replace(dest)
        if dest.stat().st_mtime_ns < (game / path.with_suffix(".map")).stat().st_mtime_ns:
            raise RuntimeError(f"Stale compile output {dest}")
    proc = (game / path.with_suffix(".proc")).read_text()
    if not re.search(r'interAreaPortals\s*\{\s*(?:/\*.*?\*/\s*)?2\s+(?:/\*.*?\*/\s*)?1\b', proc, re.S):
        raise RuntimeError("Expected two areas joined by one portal")

    (game / path.with_suffix(".script")).write_text(
        'void setThrowRank() { $player1.setKey("saber_throw", "3"); }\n', encoding="ascii")
    commands = []
    for state in ("OPEN", "CLOSED"):
        commands += [f"devmap jk2/{name}", "wait 80", "give all", "testWeaponScope weapon_saber",
                     "testMission call setThrowRank", "wait 80", f"echo CASE_{state}", "openq4_testInput 1000 zoom",
                     "wait 45", 'spawn func_static name panel angle 0 origin "26 0 80" mins "-4 -128 -80" maxs "4 128 80" solid 1']
        if state == "CLOSED":
            commands.append("trigger gate")
        commands += ["wait 450", f"echo END_{state}"]
        if state == "OPEN":
            commands += ["screenshot screenshots/saber_return_room.png", "wait 5"]
    cfg = scratch / "configs" / (name + ".cfg")
    cfg.write_text("\n".join(commands) + "\n", encoding="ascii")
    trace = run("play", ["+set", "developer", "1", "+set", "d_weapon", "2", "+set", "com_fixedTic", "1", "+set", "d_saberBattleLog", "1",
                         "+set", "r_mode", "-1", "+set", "r_windowWidth", "1920", "+set", "r_windowHeight", "1080",
                         "+set", "com_skipLoadingContinue", "1", "+exec", "configs/" + cfg.name], True)
    first_impacts = []
    launches = []
    for state, visible, cost in (("OPEN", 1, 1), ("CLOSED", 0, 26)):
        section = trace.split(f"CASE_{state} ", 1)[1].split(f"END_{state} ", 1)[0]
        launch = re.findall(r"^JKX_PLAYER_SABER_THROW rank=3 origin=(.+) energy=100 remaining=90$", section, re.M)
        assert len(launch) == 1, (state, launch)
        launches.append(launch[0])
        first_impacts.append(re.search(r"^DUEL_HILT_BOUNCE t=(\d+) actor=player1 ", section, re.M)[1])
        hits = re.findall(r"^DUEL_HILT_BOUNCE .*actor=player1 visible=(\d) remaining=(-?\d+) solid=panel$", section, re.M)
        assert len(hits) >= 2 and all((int(v), int(b)) == (visible, 300 - cost * i)
                                     for i, (v, b) in enumerate(hits, 1)), (state, hits)
        print(f"{state}: {len(hits)} panel impacts, first two balances {hits[0][1]}, {hits[1][1]}")
        if state == "CLOSED":
            assert len(hits) == 12 and re.search(r"^DUEL_HILT_EXHAUST .*actor=player1 solid=panel$", section, re.M)
            assert "PLAYER_HILT_SETTLE " in section.split("DUEL_HILT_EXHAUST ", 1)[1]
        else:
            assert len(hits) > 13 and "DUEL_HILT_EXHAUST " not in section
    assert launches[0] == launches[1] and first_impacts[0] == first_impacts[1]


if __name__ == "__main__":
    main()
