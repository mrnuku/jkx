# Copyright (C) 2026 JKX
"""Validate the native Academy vehicle batch without loading a campaign map."""
import argparse
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from convert_yavin import PROFILE, RUNTIME
from convert_kejim_campaign import native_run

FIGHTERS = {
    "lambdashuttle": ("lambdashuttle", (1, 2, 3, 4, 9, 10)),
    "tie-bomber": ("tie_bomber", (1, 2, 3)),
    "tie-bomber2": ("tie_bomber", (2, 3, 4)),
    "tie-fighter": ("tie_fighter", (1, 2)),
    "x-wing": ("x_wing", (1, 2, 3, 4, 5, 6)),
    "z-95": ("z_95", (1, 2, 3)),
}

FIGHTER_SURFACES = {
    "lambdashuttle": "body guns_left guns_right landing nose wing_center r_wing1 r_wing2 l_wing1 l_wing2",
    "tie_bomber": "body r_wing1 r_wing2 nose l_wing1 l_wing2",
    "tie_fighter": "body l_wing1 l_wing2 r_wing1 r_wing2",
    "x_wing": "body glass l_gear r_gear r_wing1 r_wing2 l_wing1 l_wing2 nose f_gear cap_nose_body cap_body_nose",
    "z_95": "body glass l_gear r_gear f_gear r_wing1 r_wing2 l_wing1 l_wing2 nose",
}


def checked_declarations(text):
    # A regex that accepts dashes as ordinary letters hides engine token splits.
    def header(match):
        name = match[1]
        if "-" in name and not re.fullmatch(r'"[\w-]+"', name):
            raise ValueError(f"Unquoted vehicle declaration {name}")
        return "entityDef " + name.strip('"') + " {"

    return re.sub(r"^entityDef (\S+) \{", header, text, flags=re.M)


def check(data, report):
    data = checked_declarations(data)
    profiles = {}
    weapons = {}
    for name, body in re.findall(r"entityDef jk3_vehicle_([\w-]+) \{([^}]*)\}", data):
        if name.startswith("weapon_"):
            weapons[name[7:]] = dict(re.findall(r'"([^"]+)"\s+"([^"]*)"', body))
            continue
        key = name.removeprefix("profile_")
        if key in profiles:
            raise ValueError(f"duplicate {key}")
        profiles[key] = dict(re.findall(r'"([^"]+)"\s+"([^"]*)"', body))
    expected = {"atst_vehicle", "swoop", "swoop_cin", "swoop_red", "swoop_mp",
                "swoop_mp2", "tauntaun", "wildtauntaun", "yt-1300", *FIGHTERS}
    if profiles.keys() != expected or len(weapons) != 13:
        raise ValueError((profiles.keys(), weapons))
    for key, fields in profiles.items():
        if key in FIGHTERS or key == "yt-1300":
            if fields.get("veh_type") != "VH_FIGHTER" or fields.get("veh_hideRider") != "1":
                raise ValueError((key, fields))
        for slot in ("veh_weap1", "veh_weap2", "veh_turret1Weap", "veh_turret2Weap"):
            if slot in fields and fields[slot].lower() not in weapons:
                raise ValueError((key, slot))
    shuttle = profiles["lambdashuttle"]
    if (shuttle.get("veh_maxPassengers") != "4" or any(k.startswith("veh_turret") for k in shuttle)
            or any(f"veh_weapMuzzle{n}" in shuttle for n in range(5, 9))):
        raise ValueError("Commented shuttle turrets became active")
    freighter = profiles["yt-1300"]
    if freighter.get("veh_maxPassengers") != "8":
        raise ValueError("Incorrect YT-1300 passenger capacity")
    for turret, ports, view in ((1, ("3", "4"), "*turretview_t"), (2, ("1", "2"), "*turretview_b")):
        prefix = f"veh_turret{turret}"
        if (freighter.get(prefix + "Weap") != "yt_turbolaser"
                or freighter.get(prefix + "PassengerNum") != str(turret)
                or freighter.get(prefix + "GunnerViewTag") != view
                or tuple(freighter.get(prefix + f"Muzzle{n}") for n in (1, 2)) != ports):
            raise ValueError(prefix)
    shots = {name: dict(re.findall(r'"([^"]+)"\s+"([^"]*)"', body))
             for name, body in re.findall(r"entityDef (mount_\w+) \{([^}]*)\}", data)}
    for key, fields in weapons.items():
        for prefix, scale in (("mount_", 1), ("mount_player_", 20)):
            name = prefix + key
            shot = shots[name]
            if key == "atst_rocket":
                if (fields.get("veh_model") != "models/weapons2/merr_sonn/projectile.md3"
                        or shot.get("model") != "models/jk3/weapons2/merr_sonn/projectile.lwo"):
                    raise ValueError(f"Missing Academy walker missile model on {name}")
            elif "model" in shot or "veh_model" in fields:
                raise ValueError(f"Unexpected vehicle projectile model on {name}")
            unavailable = {"ships/bomb", "ships/ion_blastershot", "ships/ion_muzzleflash", "ships/ion_blasterimpact",
                           "ships/bomb_launch", "ships/yt_turbomuzzleflash"}
            for slot in ("muzzle", "impact", "flight"):
                media = fields["veh_shotFX" if slot == "flight" else f"veh_{slot}FX"]
                binding = shot.get(f"fx_vehicle_{slot}")
                if media in unavailable:
                    if binding or f"missing-shot-effect {media}" not in report:
                        raise ValueError((name, slot, media))
                elif binding != f"effects/jk3/{media}":
                    raise ValueError((name, slot, binding))
            damage = int(fields.get("veh_damage", 0))
            splash = int(fields.get("veh_splashDamage", 0))
            if (int(shots[shot["def_damage"]]["damage"]) != damage * scale
                    or float(shot["speed"]) != float(fields["veh_speed"])
                    or float(shot["fuse"]) * 1000 != int(fields.get("veh_lifetime", 10000))
                    or shot["detonate_on_fuse"] != fields.get("veh_explodeOnExpire", "0")
                    or shot["gravity"] != fields.get("veh_hasGravity", "0")
                    or shot.get("health") != fields.get("veh_health")
                    or ("snd_fly" in shot) != ("veh_loopSound" in fields)):
                raise ValueError(name)
            if splash:
                blast = shots[shot["def_splash_damage"]]
                if (int(blast["damage"]) != splash * scale
                        or float(blast["radius"]) != float(fields["veh_splashRadius"]) * scale):
                    raise ValueError(name)
            if float(fields.get("veh_homing", 0)) and (shot.get("spawnclass") != "idGuidedProjectile"
                                                       or shot["veh_lockOnTime"] != fields["veh_lockOnTime"]):
                raise ValueError(name)
            curved = float(fields.get("veh_homing", 0)) > 0 or fields.get("veh_hasGravity") == "1"
            if (shot.get("net_syncPhysics") == "1") != curved:
                raise ValueError(f"{name} physics snapshot")
    if shots["mount_mine"].get("spawnclass") != "jkxVehicleMine" or shots["mount_mine"]["veh_lifetime"] != "180000":
        raise ValueError("Stationary mine arming or lifetime")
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
    if "missing-rig yt-1300 " not in report or report.count("missing-rig ") != 1:
        raise ValueError(report)
    print(f"{len(profiles)} profiles, {len(weapons)} weapons, {report.count('deferred ')} deferred")


def check_feedback(game):
    actors = checked_declarations((game / "def/jk3_vehicle_actors.def").read_text())
    engines = set(re.findall(r'"fx_veh(?:Exhaust|Turbo)" "effects/jk3/ships/(\w+)"', actors))
    # CG_VehicleEffects only requests relative pulses on fighters. Speeder
    # turbo is a world-space effect and must not follow the exhaust port.
    expected = {
        "shuttle_exhaust": (2, 0), "tiebomber_exhaust": (3, 0), "tiebomber_exhaust_turbo": (3, 1),
        "tiefighter_exhaust": (2, 2), "tiefighter_exhaust_turbo": (3, 3),
        "xwing_exhaust": (2, 2), "xwing_exhaust_turbo": (2, 2),
    }
    if engines != set(expected) | {"jet"}:
        raise ValueError(sorted(engines))
    for engine, (total, even) in expected.items():
        graph = (game / f"effects/jk3/ships/{engine}.fx").read_text()
        if (graph.count("ravenAcademyCount ravenBolt locked ") != total
                or graph.count("ravenEvenBurst ") != even or graph.count("ravenBurst ") != total - even):
            raise ValueError(f"Incorrect exhaust attachment or delay distribution for {engine}")
        if engine.startswith("tiefighter_") and graph.count("sprite { duration 0.05,0.05 ") != total - 1:
            raise ValueError(f"Missing default TIE particle lifetime for {engine}")
        if engine.startswith("xwing_"):
            count = 45 if engine.endswith("_turbo") else 30
            if f"duration 0.5,0.5 ravenAcademyCount ravenBolt locked count {count},{count}" not in graph:
                raise ValueError(f"Incorrect X-wing thrust interval or count for {engine}")
    if "ravenBolt" in (game / "effects/jk3/ships/jet.fx").read_text():
        raise ValueError("Speeder jet should detach")
    shots = checked_declarations((game / "def/jk3_vehicle_data.def").read_text())
    missile = "models/jk3/weapons2/merr_sonn/projectile.lwo"
    if shots.count(f'"model" "{missile}"') != 2 or not (game / missile).is_file():
        raise ValueError("Both walker missile scales require the Academy arsenal projectile")
    effects = set(re.findall(r'"fx_vehicle_(?:muzzle|impact)" "([^"]+)"', shots))
    if len(effects) != 17:
        raise ValueError(sorted(effects))
    flight = set(re.findall(r'"fx_vehicle_flight" "([^"]+)"', shots))
    if len(flight) != 8:
        raise ValueError(sorted(flight))
    effects.update(flight)
    bank = (game / "sound/jk3_mount_shots.sndshd").read_text()
    materials = (game / "materials/jk3/vehicle_explosion.mtr").read_text()
    for name in sorted(effects):
        graph = (game / f"{name}.fx").read_text()
        if not graph.startswith(f"effect {name}\n") or "spawner " not in graph:
            raise ValueError(name)
        for shader in re.findall(r'soundShader "([^"]+)"', graph):
            if f"{shader}\n{{" not in bank:
                raise ValueError((name, shader))
        if name in flight and "ravenAcademyCount" not in graph:
            raise ValueError(f"Missing detached Academy shot burst in {name}")
        if name.endswith("/swoop_blastershot") and (
                "line { duration 0.05,0.05" not in graph or "size { box 1.4,1.6 }" not in graph):
            raise ValueError("Swoop flight must retain authored width and the default 50 ms lifetime")
        if name.endswith("/side_alt_shot") and (
                graph.count("ravenMaterial ") != 2 or "position { box -20,0,0,-20,0,0 }" not in graph):
            raise ValueError("Missing AT-ST missile flame variants or light offset")
        for material in re.findall(r'(?:material|ravenMaterial) "(jk3/ships/[^"]+)"', graph):
            if f"{material}\n{{" not in materials:
                raise ValueError((name, material))
    socket = re.search(r"entityDef jk3_vehicle_x-wing \{([^}]*)\}", actors)
    for vertex in ("", "Vertex0", "Vertex1"):
        if not socket or f'"droidunit{vertex}Bone0"' not in socket[1]:
            raise ValueError(f"Missing X-wing droid socket {vertex}")
    print(f"{len(effects)} vehicle shot graphs and X-wing droid socket")


def check_fighters():
    game = RUNTIME / "jkx"
    actors = checked_declarations((game / "def/jk3_vehicle_actors.def").read_text())
    models = (game / "def/jk3_vehicle_models.def").read_text()
    shots = checked_declarations((game / "def/jk3_vehicle_data.def").read_text())
    loops = (game / "sound/jk3_mount_shots.sndshd").read_text()
    sounds = (game / "sound/jk3_mounts.sndshd").read_text()
    for token in sounds.splitlines():
        if "-" in token and not re.fullmatch(r'"[\w./-]+"', token):
            raise ValueError(f"Unquoted vehicle sound token {token}")
    cues = set(re.findall(r'"snd_fly" "([^"]+)"', shots))
    if len(cues) != 4:
        raise ValueError(cues)
    for cue in cues:
        sound = re.search(rf"^{re.escape(cue)}\n\{{\nlooping\n([^\n]+)\n\}}", loops, re.M)
        if not sound or not (game / sound[1]).is_file():
            raise ValueError(cue)
    if "entityDef jk3_vehicle_yt-1300 " in actors:
        raise ValueError("Missing YT-1300 rig should not yield an actor")
    check_feedback(game)
    check_destruction(game, actors, shots)
    for key, (rig, ports) in FIGHTERS.items():
        body = re.search(rf"entityDef jk3_vehicle_{key} \{{([^}}]*)\}}", actors)
        if not body:
            raise ValueError(key)
        fields = dict(re.findall(r'"([^"]+)"\s+"([^"]*)"', body[1]))
        mesh = f"vehicle_{rig}_default"
        if (fields.get("def_position") != "mount_fighter_position" or fields.get("model") != mesh
                or fields.get("inherit") != f"jk3_vehicle_profile_{key}"):
            raise ValueError(key)
        if (f"model {mesh} {{\nmesh models/jk3/{mesh}.md5mesh" not in models
                or not (game / f"models/jk3/{mesh}.md5mesh").is_file()):
            raise ValueError(mesh)
        clips = dict(re.findall(r'anim (\w+) "([^"]+)"', models.split(f"model {mesh} {{", 1)[1].split("\n}", 1)[0]))
        for clip, present in (("ROOT", True), ("BOTH_VS_IDLE", rig in ("x_wing", "z_95")),
                              ("BOTH_WINGS_OPEN", rig in ("x_wing", "lambdashuttle")),
                              ("BOTH_WINGS_CLOSE", rig in ("x_wing", "lambdashuttle")),
                              ("BOTH_GEARS_OPEN", rig in ("x_wing", "z_95", "lambdashuttle")),
                              ("BOTH_GEARS_CLOSE", rig in ("x_wing", "z_95", "lambdashuttle"))):
            if (clip in clips) != present or (present and not (game / clips[clip]).is_file()):
                raise ValueError((key, clip))
        departure = "hyperstartimp" if rig.startswith("tie_") else "hyperstartreb"
        for field, stem in (("snd_soundHyper", departure), ("snd_hyperEnd", "hyperend")):
            cue = f"jk3/mounts/vehicles/common/{stem}_once"
            sample = f"sound/jk3/mounts/vehicles/common/{stem}.wav"
            if (fields.get(field) != cue or f"{cue}\n{{\n{sample}\n}}" not in sounds or not (game / sample).is_file()):
                raise ValueError((key, field))
        surfaces = FIGHTER_SURFACES[rig].split()
        if ([fields.get(f"veh_surface{n}") for n in range(len(surfaces))] != surfaces
                or f"veh_surface{len(surfaces)}" in fields
                or f"numMeshes {len(surfaces)}" not in (game / f"models/jk3/{mesh}.md5mesh").read_text().splitlines()):
            raise ValueError((key, "fighter surface mask"))
        tags = [*(f"muzzle{n}" for n in ports), "exhaust1", "exhaust2", "nosedamage", "l_wingdamage", "r_wingdamage"]
        if rig in ("lambdashuttle", "x_wing", "z_95"):
            tags.extend(("l_geardamage", "r_geardamage"))
        if rig in ("x_wing", "z_95"):
            tags.append("f_geardamage")
        for tag in tags:
            for suffix in ("", "Vertex0", "Vertex1"):
                if not fields.get(f"{tag}{suffix}Bone0"):
                    raise ValueError((key, tag, suffix))
    print(f"{len(FIGHTERS)} fighter actors with hidden seats, muzzle, exhaust and damage tags")


def check_destruction(game, actors, data):
    defs = {name: dict(re.findall(r'"([^"]+)"\s+"([^"]*)"', body))
            for name, body in re.findall(r"entityDef ([\w-]+) \{([^}]*)\}", actors + "\n" + data)}
    fire = "jk3/mounts/vehicles/common/fire_lp_loop"
    sample = "sound/jk3/mounts/vehicles/common/fire_lp.wav"
    if (f"{fire}\n{{\nlooping\n{sample}\n}}" not in (game / "sound/jk3_mounts.sndshd").read_text()
            or not (game / sample).is_file()):
        raise ValueError("Missing native fire loop")
    bursts = {"damage_fighter_surface": ("100", "500")}
    for name, profile in defs.items():
        if not name.startswith("jk3_vehicle_profile_") or name.endswith("yt-1300"):
            continue
        key = name.removeprefix("jk3_vehicle_profile_")
        actor = defs[f"jk3_vehicle_{key}"]
        if key in FIGHTERS:
            shields = {"lambdashuttle": 1500, "x-wing": 700, "z-95": 500}.get(key, 0)
            if (int(profile.get("veh_shields", 0)) != shields
                    or int(profile.get("veh_shieldRechargeMS", 0)) != (400 if key == "x-wing" else 0)):
                raise ValueError((key, "shields"))
            parts = [int(profile.get(f"veh_health_{side}", 0)) for side in ("front", "back", "right", "left")]
            if ((profile.get("veh_surfDestruction") == "1") != (key != "lambdashuttle")
                    or (min(parts) > 0) != (key != "lambdashuttle")):
                raise ValueError((key, parts))
        burning = profile.get("veh_flammable") == "1" or bool(profile.get("veh_armorGoneFX"))
        if actor.get("snd_vehicleFire") != (fire if burning else None):
            raise ValueError((key, "fire"))
        if "veh_explosionDamage" in profile:
            bursts[actor["def_vehicleExplosion"]] = (profile["veh_explosionDamage"], profile["veh_explosionRadius"])
        elif "def_vehicleExplosion" in actor:
            raise ValueError((key, "unexpected explosion"))
    for name, values in bursts.items():
        burst = defs[name]
        if tuple(burst[k] for k in ("damage", "radius", "arenaSplash", "fixedBurst")) != (*values, "1", "1"):
            raise ValueError(name)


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
    parser.add_argument("--fighters", action="store_true", help="Check installed Academy fighter rigs and seats")
    args = parser.parse_args()
    if args.fighters:
        check_fighters()
        return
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
    log = native_run(RUNTIME / "jkx.exe", RUNTIME, args.q4.resolve(strict=True),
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
