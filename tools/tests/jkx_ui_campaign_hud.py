# Copyright (C) 2026 JKX
"""Capture retained campaign indicators, optical devices and Academy powers."""
import argparse
from pathlib import Path
import re
import time

from jkx_ui_home_cycle import PROFILE, ROOT, preserve_profile, run

UNIT = """
void observeHud() {
    sys.println("UI7_HUD b=" + $player1.getKey("binoculars_active")
        + " g=" + $player1.getKey("goggles_active") + " f=" + $player1.getKey("optics_fov")
        + " c=" + $player1.getKey("battery_charge") + " u=" + $player1.getKey("battery_charge_until")
        + " s=" + $player1.getKey("force_sight_until") + " r=" + $player1.getKey("force_rage_until")
        + " a=" + $player1.getKey("ammo_powercell") + " t=" + sys.getTime()
        + " recovery=" + $player1.getKey("force_rage_recovery"));
}
void prepareHudPowers() {
    $player1.setKey("force_sight_level","3");
    $player1.setKey("force_rage_level","3");
    $player1.setKey("forcePower","100");
}
void depleteCells() {
    $player1.setKey("ammo_powercell", "0");
}
void moveResident() {
    sys.println("UI7_ACTOR before " + $resident.getOrigin());
    $resident.setOrigin($resident.getOrigin() + '35 124 0');
}
void checkResident() {
    vector eye = $player1.getOrigin() + '0 0 64';
    float visibility = sys.tracePoint(eye, $resident.getOrigin() + '0 0 48', 1, $player1);
    sys.println("UI7_TRACE " + visibility);
    sys.println("UI7_ACTOR at " + $resident.getOrigin() + " health " + $resident.getHealth());
}
"""


def verify(tag, level, phases, log):
    from PIL import Image

    if ("Vulkan: created swapchain 1280x720" not in log or f"msec to load {level}" not in log
            or "JKX_ARSENAL_PICKUP source=9901 slot=3 ammo_only=0 granted=1 before=0 after=50 " not in log):
        raise ValueError(f"{tag} missing Vulkan map load or weapon grant")
    samples = re.findall(r"^UI7_HUD (.*)", log, re.M)
    states = {name: dict(pair.split("=") for pair in sample.split())
              for name, sample in zip(phases, samples[1:], strict=True)}
    positions = re.findall(r"^\(([-.\d]+) ([-.\d]+) [-.\d]+\) [-.\d]+", log, re.M)
    if len(positions) != 2 or positions[0] == positions[1]:
        raise ValueError(f"{tag} expected movement during zoom, got {positions}")
    for phase, bino, goggles, fov in (("bin", "1", "0", 40), ("zoom", "1", "0", 20),
                                      ("goggles", "0", "1", 40), ("off", "0", "0", 40)):
        row = states[phase]
        if (row["b"], row["g"], float(row["f"])) != (bino, goggles, fov):
            raise ValueError(f"{tag} {phase} {row}")
    if not (int(states["bin"]["c"]) > int(states["zoom"]["c"]) > int(states["goggles"]["c"]) > 0
            and states["charge"]["c"] == "1000" and int(states["charge"]["u"]) > 0
            and states["pickup"]["a"] == "50" and states["empty"]["a"] == "0" and int(states["full"]["a"]) > 0):
        raise ValueError(f"{tag} incorrect battery or ammunition sequence")

    def frame(phase):
        file = f"screenshots/{tag}_{phase}.png"
        if "Wrote " + file not in log:
            raise ValueError(f"Missing capture {file}")
        with Image.open(PROFILE / "jkx" / file) as image:
            if image.size != (1280, 720):
                raise ValueError(f"Unexpected drawable for {file}")
            return image.convert("RGB")

    # The SP battery bars stay fixed in their masks while the view moves.
    for phase, x, y in (("bin", 220, 595), ("zoom", 220, 595), ("goggles", 547, 546)):
        image = frame(phase)
        red, green, blue = image.getpixel((x, y))
        if min(red, green) < blue + 25 or green < image.getpixel((x, y - 7))[1] + 15:
            raise ValueError(f"{tag} missing battery fill in {phase}")

    def gold(phase, box):
        region = frame(phase).crop(box)
        pixels = region.get_flattened_data() if hasattr(region, "get_flattened_data") else region.getdata()
        return sum(r > 115 and g > 75 and r > b + 58 and g > b + 34 for r, g, b in pixels)

    # Compare against the same area after dismissal to exclude scenery.
    for phase, cleared, box in (("charge", "clear", (1220, 438, 1272, 499)),
                                ("pickup", "clear", (1170, 480, 1256, 586)),
                                ("empty", "full", (470, 85, 810, 144))):
        if gold(phase, box) < gold(cleared, box) + 150:
            raise ValueError(f"{tag} missing {phase} notice")

    if level == "jk3/yavin1b":
        verify_powers(states, frame, log)


def verify_powers(states, frame, log):
    from PIL import ImageStat

    def bar(phase):
        # The projected 50-unit meter stretches to 100 pixels. Look for its
        # black top edge with a translucent red fill immediately below.
        image = frame(phase)
        pixels = image.load()
        for y in range(70, 570):
            for x in range(300, 930, 10):
                if pixels[x, y] != (0, 0, 0) or pixels[x + 80, y] != (0, 0, 0):
                    continue
                if all(pixels[k, y] == (0, 0, 0) and pixels[k, y + 4][0] > pixels[k, y + 4][1] + 60
                       for k in range(x, x + 81, 5)):
                    return x, y
        return None

    traces = [float(value) for value in re.findall(r"^UI7_TRACE ([\d.]+)", log, re.M)]
    if len(traces) != 2 or traces[0] != 1 or not 0 < traces[1] < 1:
        raise ValueError(f"Expected a clear ray followed by a blocked ray, got {traces}")
    clear, covered = bar("sight"), bar("covered")
    if ("status_sight.rui" not in log or not states["sight"]["s"]
            or states["covered"]["s"] != states["sight"]["s"] or states["released"]["s"]
            or bar("normal") or not clear or not covered or clear == covered or bar("released")):
        raise ValueError("Expected the Reborn meter only during rank-three Sight")

    def tint(phase):
        red, green, _ = ImageStat.Stat(frame(phase)).mean
        return red - green

    if (not states["rage"]["r"] or states["recovery"]["r"]
            or int(states["recovery"]["recovery"] or 0) <= float(states["recovery"]["t"]) * 1000
            or tint("rage") < tint("released") + 5 or tint("rage") < tint("recovery") + 5):
        raise ValueError("Expected Rage to tint the view and expire into recovery")


def check(q4, title):
    level = {"jk2": "jk2/pit", "jk3": "jk3/yavin1b"}[title]
    tag = f"ui7hud{title}{time.time_ns()}"
    print(tag, flush=True)
    unit = PROFILE / "jkx/configs" / (tag + ".script")
    commands = ["disconnect", "waitMsec 1500", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
                f"devmap {level}", "waitMsec 10000" if title == "jk3" else "waitMsec 2300",
                "god", "notarget", "give inventory", "cg_debugHealthBars 0", "cg_drawAmmoWarning 1",
                "g_showHud 1", "cg_draw2D 1", "ui_hudScale 1", "pm_thirdPerson 0", "d_weapon 2",
                f"testMission call observeHud configs/{unit.name}", "wait 6"]
    phases = []

    def capture(name, *steps):
        phases.append(name)
        commands.extend([*steps, "testMission call observeHud", f'screenshot "screenshots/{tag}_{name}.png"', "wait 6"])

    capture("bin", "use_electrobinoculars", "waitMsec 600", "getviewpos")
    capture("zoom", "opticsZoomIn", "openq4_testInput 600 forward 127", "waitMsec 360", "getviewpos")
    capture("goggles", "waitMsec 400", "use_electrobinoculars", "wait 8", "use_lightamp_goggles", "waitMsec 600")
    capture("off", "use_lightamp_goggles", "waitMsec 650")
    capture("charge", "give batteries 0", f"spawn cargo_battery title {title} name ui_batt nodrop 1",
            "wait 6", "trigger ui_batt", "waitMsec 420")
    capture("pickup", "testMission call depleteCells",
            f"spawn world_target title {title} name ui_grant source_classname target_give source_target ui_gun",
            f"spawn source_weapon_disruptor title {title} name ui_item source_targetname ui_gun "
            "q3_source_entity 9901 start_off 1", "wait 6", "trigger ui_grant", "waitMsec 420")
    capture("clear", "waitMsec 3200")
    capture("empty", "give weapons", "give ammo", "testWeaponScope weapon_disruptor", "waitMsec 1800",
            "testMission call depleteCells", "wait 10")
    capture("full", "give ammo", "waitMsec 900")
    if title == "jk3":
        capture("normal", "setviewpos 294 -4843 510 23 68 0", "waitMsec 1200",
                'spawn academy_reborn name resident passive 1 ignore_enemies 1 origin "368 -4656 470" angle 180',
                "testMission call prepareHudPowers", "waitMsec 750")
        capture("sight", "force_sight", "waitMsec 600", "testMission call checkResident")
        capture("covered", "testMission call moveResident", "wait 6",
                'spawn func_static name sight_wall origin "337 -4715 421" angle 0 solid 1 '
                'mins "-64 -42 -100" maxs "64 42 100" model models/jk3/map_objects/yavin/rock_b_x0.5y0.25z1.lwo',
                "waitMsec 1050", "testMission call checkResident")
        capture("released", "waitMsec 1100", "force_sight", "waitMsec 1200")
        capture("rage", "testMission call prepareHudPowers", "wait 5", "force_rage", "waitMsec 2600")
        capture("recovery", "timescale 2", "waitMsec 3900", "timescale 1", "waitMsec 700")
    with preserve_profile():
        unit.parent.mkdir(parents=True, exist_ok=True)
        unit.write_text(UNIT, encoding="ascii")
        try:
            path, log = run(q4, 1280, "english", tag, commands, title + "sp", False)
        finally:
            unit.unlink()
    verify(tag, level, phases, log)
    print(f"Passed {len(phases)} captures in {path}", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--title", choices=("jk2", "jk3"), action="append")
    args = parser.parse_args()
    if not PROFILE.resolve(strict=True).is_relative_to((ROOT / ".tmp").resolve()):
        parser.error("Use an isolated test profile")
    for title in args.title or ("jk2", "jk3"):
        check(args.q4.resolve(strict=True), title)
