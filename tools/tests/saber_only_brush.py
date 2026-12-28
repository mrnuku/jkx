# Copyright (C) 2026 JKX
"""Run the native converter and saber-only brush damage check in the staged JKX runtime."""
import argparse
from pathlib import Path
import re
import sys

from q3_scene_native import fixture

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from convert_kejim_campaign import native_run


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("q4", type=Path)
    parser.add_argument("--visible", action="store_true")
    args = parser.parse_args()
    runtime = ROOT / ".install"
    profile = ROOT / ".tmp/jkx/test-profiles/charge-light"
    assets = ROOT / ".tmp/jkx-rebuild/bound-scene"
    if not (assets / "assets0.pk3").is_file():
        parser.error("This check uses the synthetic assets0.pk3 produced by q3_scene_native.py")
    source = assets / "saber-only.bsp"
    # Both saber-only panels on ns_hideout also carry NO_EXPLOSION and omit health.
    source.write_bytes(fixture(runner_entities=True, breakable_flags=16 | 2048, visible_breakable=True,
                               breakable_health=None))
    stem = "saber_only_fixture"
    relative = "q3convert/" + stem
    game = runtime / "jkx"
    scratch = profile / "jkx"
    scene = game / "maps" / (relative + ".map")

    def outputs(base):
        for directory in ("maps/q3convert", "materials/jk2", "models/jk2", "sound/jk2", "source/jk2"):
            for output in (base / directory).glob(stem + "*"):
                if output.is_file() and output.resolve().is_relative_to(base) and output.name[len(stem):len(stem)+1] in (".", "_"):
                    yield output
        for index in (0, 1):
            for output in (base / "textures/jk2" / f"{stem}_m{index}").glob("image_*.tga"):
                if output.resolve().is_relative_to(base):
                    yield output

    for base in (scratch, game):
        for output in outputs(base):
            output.unlink()

    def publish():
        for output in outputs(scratch):
            dest = game / output.relative_to(scratch)
            dest.parent.mkdir(parents=True, exist_ok=True)
            output.replace(dest)

    def run(label, commands, visible=False):
        label = "saber-only-" + label
        (profile / (label + "-process.log")).unlink(missing_ok=True)
        return native_run(runtime / "jkx.exe", runtime, args.q4.resolve(), profile,
                          ROOT / ".tmp/jkx/runtime-cache", label, commands, 150, visible=visible)

    run("convert", ["+jkxQ3Convert", "scene", str(source), "0", stem, str(assets), "jk2-runners"])
    publish()
    match = re.search(r'"classname" "breakable"\n"name" "(\w+)"([^}]+)', scene.read_text())
    assert match and all(field in match[2] for field in ('"damage_filter" "saber"', '"source_target" "breakable_done"'))
    name = match[1]
    assert '"health" "10"' in match[2] and '"fx_break"' not in match[2]
    # This synthetic BSP has no campaign player declaration. Use the staged
    # Pit loadout so the held blade binds to the Outcast hand joint.
    world = '"classname" "worldspawn"'
    scene_text = scene.read_text()
    assert scene_text.count(world) == 1
    scene_text = scene_text.replace(world, world + '\n"player" "player_pit"')
    # The synthetic BSP has collision-only walls. Give the enclosure a
    # drawable surface so it can receive light during the visible run.
    scene_text = scene_text.replace(
        f'"textures/jk2/{stem}/collision/opaque/surface_95"',
        '"textures/command_ship/csa_wall4b"',
    )
    for lamp, origin, color in (
        ("target_key", "54 -50 100", "0.62 0.55 0.46"),
        ("room_fill", "-60 50 85", "0.28 0.33 0.40"),
    ):
        scene_text += (f'{{\n"classname" "light"\n"name" "{lamp}"\n"origin" "{origin}"\n'
                       f'"_color" "{color}"\n"light_radius" "300 300 240"\n}}\n')
    scene.write_text(scene_text)
    run("dmap", ["+dmap", "shadowOpt", "1", "maps/" + relative])
    publish()
    assert scene.with_suffix(".proc").is_file() and scene.with_suffix(".cm").is_file()
    trace = run("damage", ["+set", "developer", "1", "+set", "r_windowWidth", "1920", "+set", "r_windowHeight", "1080",
                           "+set", "com_skipLoadingContinue", "1", "+devmap", relative, "+wait", "10", "+testMission", name,
                           "+damage", name, "3", "damage_bryar_player", "+wait", "10", "+testMission", name,
                           "+damage", name, "12", "damage_saber_brush", "+wait", "10", "+testMission", name], args.visible)
    states = re.findall(rf"^testMission: name={name} health=(-?\d+) hidden=(\d+) contents=(\d+)", trace, re.M)
    assert len(states) == 3 and states[0] == states[1] and states[0][:2] == ("10", "0") and int(states[0][2]) != 0, states
    assert states[2] == ("-2", "1", "0"), states
    cfg = scratch / "configs/saber_only_input.cfg"
    cfg.parent.mkdir(parents=True, exist_ok=True)
    cfg.write_text("\n".join([
        "devmap " + relative, "wait 90", "give all", "testWeaponScope weapon_saber",
        "wait 40", "saveGame saber_only_intact_fixture", "setviewpos 96 -65 72 22 -90 0", "waitMsec 800", "testMission " + name,
        "screenshot screenshots/saber_only_target.png", "waitMsec 2000",
        "openq4_testInput 3200 attack", "waitMsec 3500", "testMission " + name,
        "loadGame saber_only_intact_fixture", "wait 60", "echo THROW_AT_BRUSH",
        "setviewpos 96 -8 72 17 -90 0", "waitMsec 800", "testMission " + name,
        "openq4_testInput 1200 zoom", "waitMsec 3000", "testMission " + name,
    ]) + "\n", encoding="ascii")
    swing = run("swing", ["+set", "developer", "1", "+set", "d_saberBattleLog", "1",
                          "+set", "r_mode", "-1", "+set", "r_windowWidth", "1920",
                          "+set", "r_windowHeight", "1080", "+set", "com_skipLoadingContinue", "1",
                          "+set", "d_ai", "2", "+set", "d_weapon", "2", "+exec", "configs/" + cfg.name], args.visible)
    swing, thrown = swing.split("THROW_AT_BRUSH", 1)
    expected = f"owner=player1 target={name} damage=20 health=-10 before=10"
    assert "JKX_PLAYER_SABER_THROW" in thrown and expected in thrown
    assert thrown.count("JKX_HEAVY_BREAKABLE_TARGET") == 1
    throw_states = re.findall(rf"^testMission: name={name} health=(-?\d+) hidden=(\d+) contents=(\d+)", thrown, re.M)
    assert throw_states == [states[0], ("-10", "1", "0")], throw_states
    hits = re.findall(rf"JKX_DUELIST_HIT player1 {name} .*damage=[1-9].*", swing)
    swung = re.findall(rf"^testMission: name={name} health=(-?\d+) hidden=(\d+) contents=(\d+)", swing, re.M)
    assert hits and len(swung) == 2 and swung[0] == states[0] and int(swung[1][0]) <= 0 and swung[1][1:] == ("1", "0"), (hits, swung)
    assert swing.count("JKX_HEAVY_BREAKABLE_TARGET") == 1
    print(*hits, sep="\n")
    print(f"{name} after player swing: {swung}")
    print(f"{name} before damage, after Bryar, after saber (health, hidden, contents): {states}")


if __name__ == "__main__":
    main()
