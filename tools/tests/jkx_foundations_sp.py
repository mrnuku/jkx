# Copyright (C) 2026 JKX
"""Foundations SP smoke using only the staged runtime and existing test profiles."""
import argparse
import os
from pathlib import Path
import re
import sys
import uuid
from contextlib import ExitStack
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import ROOT, RUNTIME, native_run

PROFILE = ROOT / ".tmp/jkx/test-profiles/campaign-world-mode-fixture"

UNIT = """
void sampleR5() {
    entity captive = sys.getEntity("r5captive");
    sys.println("R5_STATS " + $player1.getIntKey("missionStatsWeaponUsed3") + " " +
        $player1.getIntKey("weaponTimeResidual") + " " + $player1.getIntKey("forceUsed_grip") + " " +
        $player1.getIntKey("force_grip_target") + " " + captive.getIntKey("force_grip_owner") + " " +
        captive.getHealth() + " " + sys.floor(sys.getTime() * 1000));
}
void impactR5() {
    entity captive = sys.getEntity("r5captive");
    // Loading the first bolt's materials can exhaust a console wait
    // while the projectile has advanced only a few simulation frames.
    float deadline = sys.getTime() + 0.6;
    while (captive.getHealth() == 200 && sys.getTime() < deadline) {
        sys.waitFrame();
    }
    sampleR5();
}
void channelR5() {
    entity captive = sys.getEntity("r5captive");
    sys.println("R5_CHANNEL " + $player1.getIntKey("forceUsed_grip") + " " +
        $player1.getIntKey("force_grip_target") + " " + captive.getIntKey("force_grip_owner") + " " +
        captive.getHealth() + " " + $player1.getIntKey("forcePower") + " " +
        $player1.getIntKey("force_grip_tick") + " " + sys.floor(sys.getTime() * 1000 + 0.5) + " " +
        $player1.getIntKey("missionStatsWeaponUsed3") + " " + $player1.getIntKey("weaponTimeResidual"));
}
void watchR5() {
    float first = $player1.getIntKey("force_grip_tick");
    float tick = first;
    channelR5();
    // Both branches inherit the first deadline. Stop before the shortest
    // possible random second interval (250 ms), independent of render time.
    while ($player1.getIntKey("force_grip_target") != 0 && sys.getTime() * 1000 + 0.5 < first + 100) {
        sys.waitFrame();
        if ($player1.getIntKey("force_grip_tick") != tick) {
            tick = $player1.getIntKey("force_grip_tick");
            channelR5();
        }
    }
    $player1.jkxSetActor("SET_FORCE_GRIP_LEVEL", 0);
    channelR5();
}
void stationR5() {
    entity unit = sys.getEntity("r5station");
    entity captive = sys.getEntity("r5captive");
    sys.println("R5_INPUT " + sys.getcvar("g_noFootSlide") + " " + sys.getcvar("r_screen") + " " +
        sys.getcvar("in_mouse") + " " + sys.getcvar("in_joystick") + " " + sys.getcvar("win_noActivate"));
    captive.setHealth(200);
    // Test a fresh Grip ray. A trooper selected by the saber during
    // map startup can otherwise take priority over the staged target.
    $player1.setKey("lookEnemy", "0");
    $player1.setArmor(0);
    unit.activate($player1);
    sys.wait(0.30);
    unit.activate($player1);
    sys.wait(0.30);
    sys.println("R5_STATION " + unit.getIntKey("station_remaining") + " " + unit.getIntKey("station_running"));
    sys.wait(0.35);
    sys.println("R5_STATION " + unit.getIntKey("station_remaining") + " " + unit.getIntKey("station_running"));
    $player1.setKey("force_grip_level", "2");
    $player1.setKey("forcePower", "100");
    sampleR5();
}
"""


# Pit does not declare the campaign-only actor events used by UNIT.
RESET = """
void resetR5() {
    sys.println("R5_RESET " + $player1.getIntKey("forceUsed_grip") + " " +
        $player1.getIntKey("force_grip_target"));
}
"""

TURRET = """
void sampleTurret() {
    entity turret = sys.getEntity("g4turret");
    sys.println("G4_TURRET " + $player1.getCurrentWeapon() + " " + turret.getHealth() + " " +
        $player1.getIntKey("missionStatsWeaponUsed7") + " " + sys.floor(sys.getTime() * 1000));
}
void watchTurret() {
    entity turret = sys.getEntity("g4turret");
    float deadline = sys.getTime() + 5;
    while ($player1.getCurrentWeapon() != "weapon_e11" && sys.getTime() < deadline) {
        sys.waitFrame();
    }
    sampleTurret();
    while (turret.getHealth() > 0 && sys.getTime() < deadline) {
        sys.waitFrame();
    }
    sampleTurret();
}
"""


def launch(q4, profile, label, commands, *, timeout=270):
    if not profile.is_dir():
        raise FileNotFoundError(profile)
    for path in (profile / "jkx/logs" / (label + ".log"), profile / (label + "-process.log")):
        if path.exists() or path.is_symlink() or not path.resolve().is_relative_to(profile):
            raise FileExistsError(path)
    flags = []
    for key, value in (("in_mouse", 0), ("in_joystick", 0), ("com_showFPS", 1),
                       ("r_borderless", 0), ("r_borderlessDefaultMigrated", 1),
                       ("r_customWidth", 1280), ("r_customHeight", 720),
                       ("com_showLightCount", 1), ("s_noSound", 1), ("win_noActivate", 1)):
        flags.extend(["+set", key, str(value)])
    print(profile / "jkx/logs" / (label + ".log"), flush=True)
    with patch.dict(os.environ, JKX_TEST_WINDOW_SIZE="1280x720", JKX_TEST_SCREEN="1"):
        native_run(RUNTIME / "jkx.exe", RUNTIME, q4, profile, ROOT / ".tmp/jkx/runtime-cache",
                   label, flags + commands, timeout, visible=True, render_api="vulkan")
    log = (profile / "jkx/logs" / (label + ".log")).read_text(errors="replace")
    for marker in ("Renderer API: vulkan", "Vulkan: created swapchain 1280x720",
                   "game window will not activate"):
        if marker not in log:
            raise RuntimeError((label, marker))
    return log


def check_channel(text, hit):
    rows = [tuple(map(int, row.split())) for row in re.findall(r"^R5_CHANNEL ([-0-9 ]+)", text, re.M)]
    print("Grip start, pulse, release", rows, flush=True)
    if len(rows) != 3:
        raise AssertionError(rows)
    start, pulse, release = rows
    assert start[0] == hit[2] + 1 and start[1] and start[2] and start[3:5] == (hit[5], 80)
    assert start[6] < start[5] and 0 < pulse[6] - start[5] <= 20
    assert pulse[:3] == start[:3] and pulse[3:5] == (start[3] - 6, 77)
    assert 250 <= pulse[5] - pulse[6] <= 1000
    assert release[:3] == (start[0], 0, 0) and release[3:6] == pulse[3:6]
    assert 100 <= release[6] - start[5] < 120
    assert all(0 <= row[8] < 1000 for row in rows)
    return start[:6], pulse[6:], release[6:]


def exclusive_text(stack, path, text):
    with path.open("x", encoding="ascii") as output:
        stack.callback(path.unlink, missing_ok=True)
        output.write(text)


def smoke(q4, title, map_change, turret=False):
    academy = title == "jk3"
    scene = "jk3/yavin1b" if academy else "jk2/kejim_post"
    game = PROFILE / "jkx"
    destination = "jk2/pit" if academy else "jk3/yavin1b"
    scenes = [scene, destination] if map_change else [scene]
    if not PROFILE.is_dir() or any((game / f"maps/{name}.{ext}").exists()
                                   for name in scenes for ext in ("map", "proc", "cm", "script")):
        raise RuntimeError("Need isolated profile without a campaign override")
    label = f"r5_{title}_{uuid.uuid4().hex[:8]}"
    cfg = game / f"configs/{label}.cfg"
    unit = cfg.with_suffix(".script")
    reset = cfg.with_suffix(".reset.script")
    names = [label] + (["Checkpoint0", "Checkpoint1"] if academy or map_change else [])
    saves = [game / f"savegames/{name}.{ext}" for name in names for ext in ("save", "txt", "jpg")]
    for path in (cfg, unit, reset, *saves):
        if path.exists() or path.is_symlink() or not path.resolve().is_relative_to(game):
            raise FileExistsError(path)
    eye, origin, station = (("300 -4643 971", "464 -4643 905", "300 -4500 905") if academy else
                            ("280 -1796 8", "444 -1796 -62", "280 -1696 -62"))
    commands = ["developer 1", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
                "timescale 1", "set handicap 100", "g_useDynamicProtection 0", "devmap " + scene,
                "waitMsec 16000" if academy else "waitMsec 7000", "notarget"]
    if academy:
        commands.append('spawn func_static name r5floor angle 0 origin "294 -4843 900" '
                        'mins "-1200 -1200 -10" maxs "1200 1700 0" solid 1')
    if turret:
        # Slow one test shot so the real weapon change finishes before impact.
        center = "464 -4643 975" if academy else "444 -1796 12"
        commands += [
            f"setviewpos {eye} 0 0 0", "waitMsec 500", "god", "give weaponnum 3", "give weaponnum 7",
            "give ammo", "wait 10", "openq4_testInput 50 impulse 6", "waitMsec 1500",
            f'spawn ceiling_turret name g4turret title {title} origin "{center}" health 41',
            f"testMission call sampleTurret configs/{unit.name}", "waitMsec 250",
            "openq4_launchTestProjectile demp2_projectile g4bolt g4turret speed 80",
            "openq4_testInput 50 impulse 1", "testMission call watchTurret", "waitMsec 6500",
            "openq4_launchTestProjectile demp2_projectile g4wreck g4turret", "waitMsec 1000",
            "testMission call sampleTurret", "waitMsec 300", "quit",
        ]
        with ExitStack() as stack:
            exclusive_text(stack, cfg, "\n".join(commands) + "\n")
            exclusive_text(stack, unit, TURRET)
            for path in saves:
                stack.callback(path.unlink, missing_ok=True)
            log = launch(q4, PROFILE, label, ["+exec", "configs/" + cfg.name])
        rows = re.findall(r"^G4_TURRET (\w+) (-?\d+) (\d+) (\d+)", log, re.M)
        print(title, rows, flush=True)
        assert len(rows) == 4 and rows[0][:2] == ("weapon_demp2", "41")
        assert all(f"launched {shot} at g4turret" in log for shot in ("g4bolt", "g4wreck"))
        # Holding DEMP can earn time points. Count damage from the switch onward.
        credit = int(rows[1][2])
        assert [(w, int(h), int(p)) for w, h, p, _ in rows[1:]] == [
            ("weapon_e11", 41, credit), ("weapon_e11", 0, credit + 5), ("weapon_e11", 0, credit + 5)]
        assert int(rows[1][3]) < int(rows[2][3]) < int(rows[3][3])
        return
    sample = ["testMission call sampleR5", "wait 8"]
    release = ["testMission call watchR5", "waitMsec 1900", "forceStop", "wait 8"]
    commands += [
        f"setviewpos {eye} 0 0 0", "waitMsec 500", "give health 100", "give armor 10",
        "give health 41 trailing", "give armor 73 trailing",
        "damage player1 10 damage_force_lightning", "wait 4", "testMission player1", "god",
        "give weaponnum 3", "give ammo", "wait 10", "openq4_testInput 50 impulse 1", "waitMsec 1600",
        f'spawn floor_station name r5station source_class misc_shield_floor_unit station_count 20 origin "{station}"',
        f'spawn stormtrooper name r5captive title {title} origin "{origin}" angle 180 '
        'behavior bs_wait ignoreEnemies 1 weapon_attack e11 team 1 neverDormant 1',
        f"testMission call stationR5 configs/{unit.name}", "waitMsec 2200", *sample, "testMission player1",
        # This checks hit accounting. Aim at the torso from the weapon,
        # keeping the sight on the target through the actual firing frame.
        "openq4_testInput 180 aimShot r5captive", "waitMsec 240",
        "openq4_testInput 75 aimShot r5captive attack reportAim",
        "testMission call impactR5", "waitMsec 600", "wait 8",
        "openq4_testInput 180 aimEye r5captive", "waitMsec 240", "force grip", "waitMsec 160",
        f"saveGame {label}", *release, f"loadGame {label}", "waitMsec 100", *release,
    ]
    if map_change:
        cap = 38 if academy else 72
        commands += ["echo R5_CHANGE", f"set handicap {cap}", "devmap " + destination,
                     "waitMsec 1800" if academy else "waitMsec 16000", "god", "notarget", "testMission player1",
                     # The callback runs on the next simulation tick. Eight
                     # uncapped render frames can elapse before that tick.
                     f"testMission call resetR5 configs/{reset.name}", "waitMsec 500"]
    commands.append("quit")
    cfg.parent.mkdir(parents=True, exist_ok=True)
    with ExitStack() as stack:
        exclusive_text(stack, cfg, "\n".join(commands) + "\n")
        exclusive_text(stack, unit, UNIT)
        if map_change:
            exclusive_text(stack, reset, RESET)
        for path in saves:
            stack.callback(path.unlink, missing_ok=True)
        log = launch(q4, PROFILE, label, ["+exec", "configs/" + cfg.name])

    before, marker, after = log.partition("Game Map Init SaveGame")
    first = [tuple(map(int, row.split())) for row in re.findall(r"^R5_STATS ([-0-9 ]+)", before, re.M)]
    print(title, first, flush=True)
    assert marker and len(first) == 3, label
    assert "R5_INPUT 1 1 0 0 1" in before
    assert re.findall(r"^R5_STATION (\d+ \d+)", before, re.M) == ["12 1", "12 0"]
    assert re.search(r"testMission: name=player1 health=94\b", before)
    for key in ("health", "armor"):
        assert f"JKX: invalid value for give {key}" in before
    assert re.findall(r"testMissionPlayer: name=player1 armor=(\d+)", before) == ["6", "8"]
    idle, aimed, hit = first
    assert all(0 <= row[1] < 1000 for row in first)
    assert aimed[0] > idle[0] and aimed[5] == idle[5] == 200
    # Subtract elapsed whole seconds to isolate the hit credit even if a
    # weapon-time boundary falls in the same frame as the shot.
    lost = aimed[5] - hit[5]
    assert hit[2:5] == (0, 0, 0), ("Grip started before weapon sample", hit)
    elapsed = round((hit[6] - aimed[6] + aimed[1] - hit[1]) / 1000)
    assert lost > 0 and hit[0] - aimed[0] - elapsed == (lost + 9) // 10
    # Only the first deadline was scheduled when saving. The next one uses
    # a fresh draw from the shared simulation RNG, verified per branch.
    assert check_channel(before, hit) == check_channel(after, hit)
    if map_change:
        changed = after.partition("R5_CHANGE")[2]
        shield = 0 if academy else cap
        assert re.search(rf"testMission: name=player1 health={cap}\b", changed)
        assert re.search(rf"testMissionPlayer: name=player1 armor={shield}\b", changed)
        assert "R5_RESET 0 0" in changed
        print("Fresh map", destination, "health", cap, "armor", shield)
    print(title, "R5 passed", label, flush=True)


def seats(q4, title):
    import jkx_vehicle_course as course

    def isolated(base, label, commands):
        label += "_" + uuid.uuid4().hex[:8]
        cfg = course.PROFILE / "jkx/configs" / (label + ".cfg")
        if not cfg.resolve().is_relative_to(course.PROFILE):
            raise FileExistsError(cfg)
        with ExitStack() as stack:
            exclusive_text(stack, cfg, "\n".join(commands) + "\n")
            return launch(base, course.PROFILE, label, ["+exec", "configs/" + cfg.name])

    with patch.object(course, "run_course", isolated):
        course.run(q4, "legacy" if title == "jk2" else "speeder", False, False, False, False)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--title", choices=("jk2", "jk3"))
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--turret", action="store_true", help="Check delayed DEMP credit after switching to E-11")
    mode.add_argument("--seats", action="store_true", help="Run the separate charge-light vehicle courses")
    mode.add_argument("--map-change", action="store_true", help="Change campaigns after loading and check fresh state")
    args = parser.parse_args()
    base = args.q4.resolve(strict=True)
    for title in ([args.title] if args.title else ("jk2", "jk3")):
        if args.seats:
            seats(base, title)
        else:
            smoke(base, title, args.map_change, args.turret)
