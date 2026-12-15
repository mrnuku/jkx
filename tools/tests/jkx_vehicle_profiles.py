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


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--academy", type=Path, required=True)
    args = parser.parse_args()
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
