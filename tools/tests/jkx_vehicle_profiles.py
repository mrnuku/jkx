"""Validate the native Academy vehicle batch without loading a campaign map."""
import argparse
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from convert_yavin import PROFILE, RUNTIME
from convert_kejim_campaign import native_run


def check(data, report):
    profiles = {}
    weapons = set()
    for name, body in re.findall(r"entityDef jk3_vehicle_(\w+) \{([^}]*)\}", data):
        if name.startswith("weapon_"):
            weapons.add(name[7:])
            continue
        key = name.removeprefix("profile_")
        if key in profiles:
            raise ValueError(f"duplicate {key}")
        profiles[key] = dict(re.findall(r'"([^"]+)"\s+"([^"]*)"', body))
    expected = {"atst_vehicle", "swoop", "swoop_cin", "swoop_red", "swoop_mp",
                "swoop_mp2", "tauntaun", "wildtauntaun"}
    if profiles.keys() != expected or len(weapons) != 13:
        raise ValueError((profiles.keys(), weapons))
    for key, fields in profiles.items():
        for slot in ("veh_weap1", "veh_weap2"):
            if slot in fields and fields[slot].lower() not in weapons:
                raise ValueError((key, slot))
    for name, damage in (("swoop_laser", 10), ("player_swoop_laser", 200),
                         ("atst_laser", 75), ("atst_rocket", 150)):
        hit = re.search(rf"entityDef mount_{name}_hit \{{([^}}]*)\}}", data)
        if not hit or f'"damage" "{damage}"' not in hit[1]:
            raise ValueError(f"Incorrect Academy direct damage for {name}")
    swoop = profiles["swoop"]
    if (swoop["veh_speedMin"] != "-150" or swoop["veh_turboDuration"] != "2000"
            or len(swoop["veh_skin"].split("|")) != 7 or profiles["swoop_red"]["sourceBlock"] != "swoop"
            or "shadowed swoop " not in report):
        raise ValueError(swoop)
    print(f"{len(profiles)} profiles, {len(weapons)} weapons, {report.count('deferred ')} deferred")


def check_frame_cues():
    """Check staged declarations without invoking the converter or loading a map."""
    game = RUNTIME / "jkx"
    for title, leaf in (("jk2", "walker"), ("jk3", "vehicle_models")):
        data = (game / f"def/{title}_{leaf}.def").read_text()
        models = dict(re.findall(r"^model (\w+) \{\n((?:[^{}]|\{[^{}]*\})*)^\}", data, re.M))
        atst = "legacy_atst_default" if title == "jk2" else "vehicle_atst_default"
        for model in [atst] + (["vehicle_tauntaun_default", "vehicle_tauntaun_wild"] if title == "jk3" else []):
            rig = "atst" if model == atst else "tauntaun"
            bank = (game / f"sound/{title}_{rig}_frames.sndshd").read_text()
            prefix = f"{title}/anim/chars/{rig}/"
            cues = {}
            for clip, block in re.findall(r'^anim (\w+) "[^"]+"\n\{\n([^}]+)\}', models[model], re.M):
                assert clip not in cues
                cues[clip] = sorted((int(frame), sound) for frame, sound in
                                    re.findall(rf"^frame (\d+) sound_lower {prefix}(\w+)$", block, re.M))
            if rig == "atst":
                step = "fs_atst_0"
                expected = {"BOTH_RUN1START": [(2, step), (9, step), (15, step)],
                            "BOTH_TURN_LEFT1": [(2, step)], "BOTH_TURN_RIGHT1": [(2, step)],
                            "BOTH_DEATH1": [(3, "atst_fall"), (45, "atst_crash2"), (50, "atst_crash1")]}
                for gait in ("RUN", "WALK"):
                    expected[f"BOTH_{gait}1"] = [(4, step), (23, step)]
                    expected[f"BOTH_{gait}BACK1"] = [(16, step), (35, step)]
            else:
                step = "taun_step"
                expected = {"BOTH_VT_TURBO": [(4, step)], "BOTH_RUNBACK1": [(9, step), (19, step)]}
                for gait, left, right in (("RUN", 4, 14), ("WALK", 1, 17)):
                    pose = "BOTH_VT_" + gait + "_FWD"
                    expected[pose] = expected[f"BOTH_{gait}1"] = [(left, step), (right, step)]
                    expected[pose + "_L"] = [(left, step)]
                    expected[pose + "_R"] = [(right, step)]
                expected["BOTH_VT_WALK_REV"] = expected["BOTH_WALKBACK1"] = [(1, step), (17, step)]
            assert cues == expected, (model, cues)
            for shader in {name for events in cues.values() for _, name in events}:
                group = re.findall(rf"^{prefix}{shader}\n\{{([^}}]+)\}}", bank, re.M)
                assert len(group) == 1, (model, shader)
                samples = group[0].strip().splitlines()
                assert len(set(samples)) == len(samples) == {"fs_atst_0": 4, "taun_step": 8}.get(shader, 1)
                for sample in samples:
                    with (game / sample).open("rb") as source:
                        wave = source.read(44)
                    assert wave[:4] == b"RIFF" and wave[34:36] == b"\x10\x00", sample
            print(model, sum(map(len, cues.values())), "vehicle frame sounds")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path)
    parser.add_argument("--academy", type=Path)
    parser.add_argument("--frame-cues", action="store_true", help="Check both installed SP vehicle sound banks")
    args = parser.parse_args()
    if args.frame_cues:
        check_frame_cues()
        return
    if not args.q4 or not args.academy:
        parser.error("--q4 and --academy are required for native profile conversion")
    batch = PROFILE / "jkx/q3campaign"
    data = batch / "def/jk3_vehicle_data.def"
    report = batch / "jobs/vehicles.txt"
    label = "academy-vehicles"
    for path in (data, report, PROFILE / (label + "-process.log"), PROFILE / "jkx/logs" / (label + ".log")):
        if path.resolve() != path:
            raise ValueError(path)
        path.unlink(missing_ok=True)
    command = ["+jkxQ3Convert", "--title", "jk3", "campaign-assets",
               str(args.academy.resolve(strict=True)), "vehicles", "+quit"]
    log = native_run(RUNTIME / "openQ4-client_x64.exe", RUNTIME, args.q4.resolve(strict=True),
                     PROFILE, ROOT / ".tmp/jkx/runtime-cache", label, command, 180, visible=True)
    if "jkxQ3Convert: Academy campaign export complete vehicles" not in log:
        raise RuntimeError(log[-1200:])
    check(data.read_text(), report.read_text())
    for path in (data, report):
        destination = ROOT / ".tmp/jkx/vehicle-check" / path.name
        destination.parent.mkdir(exist_ok=True)
        path.replace(destination)


if __name__ == "__main__":
    main()
