"""Stage JK2 arena metadata and editable bot trails. Optionally compile and bake the map."""
import argparse
import hashlib
import json
from pathlib import Path
import re
from zipfile import ZipFile

from stage_direct_run_game_module import atomic_write_text

ROOT = Path(__file__).resolve().parents[2]
MODES = {"ffa": "DM", "duel": "Duel", "team": "Team DM"}
START = re.compile(r'(?m)^"classname" "(info_player_start|info_player_deathmatch)"\r?\n'
                   r'"name" "q3_start_(\d+)"\r?\n"q3_source_entity" "\2"(?=\r?$)')


WAYPOINT_DEF = """entityDef bot_waypoint {
    "editor_color" "0.1 0.9 0.6"
    "editor_mins" "-6 -6 -6"
    "editor_maxs" "6 6 6"
    "editor_usage" "Outcast MP trail. Place at player origin, 24 units above ground."
    "editor_var target" "Next point on the ordered trail. Leave empty at the end."
    "editor_var target1" "Shortcut to another point. Use target2 etc for additional links."
    "editor_var flags" "65536 goal, 16384 forward only, 32768 backward only, 16 jump, 32 duck."
    "editor_float weight" "Idle goal weight. Set flag 65536 to enable."
}
"""


def import_waypoints(text, data):
    # The map owns edits after the first import, including deleted points.
    if re.search(r'(?im)^\s*"(?:bot_levelFlags|classname"\s+"bot_waypoint)"', text):
        return text
    lines = data.decode("ascii").splitlines()
    flags = 0
    if lines and lines[0].startswith("levelflags "):
        flags = int(lines.pop(0).split(maxsplit=1)[1])
    if not 0 < len(lines) <= 4096:
        raise ValueError("Invalid bot route size")
    number = r"-?\d+(?:\.\d+)?"
    row = re.compile(rf"(\d+) (\d+) ({number}) \(({number} {number} {number})\) \{{(.*?)\}} {number}")
    newline = "\r\n" if "\r\n" in text else "\n"
    world = '"classname" "worldspawn"'
    text = text.replace(world, world + newline + f'"bot_levelFlags" "{flags}"', 1)
    if re.search(r'(?i)"name"\s+"wp_\d+"', text):
        raise ValueError("Waypoint name collision")
    output = [text.rstrip("\r\n")]
    for index, line in enumerate(lines):
        match = row.fullmatch(" ".join(line.split()))
        if not match or int(match[1]) != index:
            raise ValueError(f"Invalid bot route row {index}")
        links = match[5].split()
        if len(links) > 32:
            raise ValueError(f"Too many neighbors at {index}")
        output.extend(["{", '"classname" "bot_waypoint"', f'"name" "wp_{index}"',
                       f'"origin" "{match[4]}"', f'"flags" "{match[2]}"', f'"weight" "{match[3]}"'])
        if index + 1 < len(lines):
            output.append(f'"target" "wp_{index + 1}"')
        for slot, link in enumerate(links, 1):
            edge = re.fullmatch(r"(\d+)(?:-(\d+))?", link)
            if not edge or int(edge[1]) >= len(lines):
                raise ValueError(f"Invalid bot route neighbor {link} at {index}")
            output.append(f'"target{slot}" "wp_{int(edge[1])}"')
            if edge[2]:
                output.append(f'"forceJump{slot}" "{edge[2]}"')
        output.append("}")
    return newline.join(output) + newline


def arena_metadata(base, stem):
    archives = sorted(base.glob("assets*.pk3"), reverse=True)
    route = None
    found = []
    visited = set()
    for path in archives:
        with ZipFile(path) as pk3:
            for name in pk3.namelist():
                key = name.lower()
                if key in visited:
                    continue
                visited.add(key)
                if key == f"botroutes/{stem}.wnt":
                    route = pk3.read(name)
                if key == f"maps/{stem}.bsp":
                    digest = hashlib.sha256(pk3.read(name)).hexdigest()
                if key != "scripts/arenas.txt" and not (key.startswith("scripts/") and key.endswith(".arena")):
                    continue
                text = re.sub(r"//[^\n]*", "", pk3.read(name).decode("latin1"))
                for block in re.findall(r"\{([^{}]*)\}", text):
                    fields = dict(re.findall(r'(?im)^\s*"?(map|longname|type)"?\s+"([^"]+)"', block))
                    if fields.get("map", "").lower() == stem:
                        found.append(fields)
    if len(found) != 1 or f"maps/{stem}.bsp" not in visited:
        raise ValueError(f"Expected one arena and retail BSP for {stem}")
    return found[0], digest, route


def convert(text, entities):
    starts = {}
    for entity in entities:
        props = dict(entity["pairs"])
        kind = props.get("classname", "").lower()
        if kind in ("info_player_start", "info_player_deathmatch"):
            starts[str(entity["id"])] = kind
    if "info_player_deathmatch" not in starts.values():
        raise ValueError("No retail deathmatch spawns")
    seen = set()

    def restore(match):
        current, source = match.groups()
        if source not in starts or source in seen or (current != starts[source] and current != "info_player_start"):
            raise ValueError(f"Unexpected start {source}")
        seen.add(source)
        return match[0].replace(current, starts[source], 1)

    text = START.sub(restore, text)
    if seen != starts.keys():
        raise ValueError(f"Missing start IDs {starts.keys() - seen}")
    world = '"classname" "worldspawn"'
    if text.count(world) != 1:
        raise ValueError("Expected one worldspawn")
    header = text.split(world)[1].split("}", 1)[0].split("{", 1)[0]
    if '"title"' in header:
        if '"title" "jk2"' not in header:
            raise ValueError("Conflicting world title")
    else:
        newline = "\r\n" if "\r\n" in text else "\n"
        text = text.replace(world, world + newline + '"title" "jk2"', 1)
    return text


def bake_arena(game, stem, q4, x):
    from convert_kejim_campaign import GRID_SUFFIXES, MAP_DIR, bake_scene_grid, native_run

    profile = ROOT / ".tmp/jkx/test-profiles/charge-light"
    cache = ROOT / ".tmp/jkx/runtime-cache"
    runtime = game.parent
    output = profile / MAP_DIR
    maps = runtime / MAP_DIR
    suffixes = (".proc", ".cm", *GRID_SUFFIXES)
    if not profile.is_dir() or not (profile / "jkx/configs").is_dir():
        raise FileNotFoundError(profile)
    output.mkdir(parents=True, exist_ok=True)
    for suffix in suffixes:
        if (output / (stem + suffix)).exists():
            raise FileExistsError(output / (stem + suffix))

    def run(label, command):
        label += "-arena"
        (profile / f"{label}-process.log").unlink(missing_ok=True)
        (profile / "jkx/logs" / f"{label}.log").unlink(missing_ok=True)
        return native_run(runtime / "openQ4-client_x64.exe", runtime, q4.resolve(), profile,
                          cache, label, ["+set", "s_noSound", "1", "+set", "win_xpos", str(x),
                                         "+set", "r_surfaceLights", "3", *command], 1200, visible=True)

    log = run(stem + "-compile", ["+dmap", "savePath", "shadowOpt", "1", "noAAS", "maps/jk2/" + stem])
    if "inside leafs" not in log or "leaked" in log.lower():
        raise RuntimeError(f"Check {stem} compile log for leaks")
    parked = []
    published = []
    try:
        for suffix in suffixes:
            path = maps / (stem + suffix)
            backup = profile / (stem + suffix + ".previous")
            if backup.exists():
                raise FileExistsError(backup)
            if path.exists():
                path.rename(backup)
                parked.append((path, backup))
        print(bake_scene_grid(run, profile, stem, bounces=1))
        for suffix in suffixes:
            path = maps / (stem + suffix)
            (output / (stem + suffix)).replace(path)
            published.append(path)
    except BaseException:
        for path in published:
            path.replace(output / path.name)
        for path, backup in parked:
            backup.replace(path)
        raise
    for _, backup in parked:
        backup.unlink()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--retail-base", type=Path, required=True)
    parser.add_argument("--x", type=int, help="Secondary display X for baking")
    parser.add_argument("--bake", type=Path, metavar="Q4", help="Compile and bake one bounce using this Q4 installation")
    parser.add_argument("stem")
    args = parser.parse_args()
    if args.bake and args.x is None:
        parser.error("--bake requires --x")
    stem = args.stem
    if not re.fullmatch(r"[a-z0-9_]+", stem):
        parser.error("Expected a JK2 map stem")
    game = ROOT / ".install/jkx"
    source = game / f"maps/jk2/{stem}.map"
    metadata = json.loads(source.with_suffix(".entities.json").read_bytes())
    arena, digest, route = arena_metadata(args.retail_base, stem)
    if digest != metadata["sourceBspSha256"]:
        raise ValueError("Retail BSP differs from the exported scene")
    modes = [value for key, value in MODES.items() if key in arena["type"].lower().split()]
    if not modes:
        raise ValueError("No supported deathmatch modes")
    definition = game / f"def/jk2_{stem}.def"
    body = [f"mapDef jk2/{stem} {{", f'"name" "{arena["longname"]}"']
    body.extend(f'"{mode}" "1"' for mode in modes)
    decl = "\n".join(body + ["}", ""])
    if definition.exists() and definition.read_text(encoding="utf8") != decl:
        raise ValueError(f"Unexpected existing declaration {definition}")
    original = source.read_bytes().decode("utf8")
    # Radiant can reorder spawn keys. Never reimport an editor-owned trail.
    if re.search(r'(?im)^\s*"bot_levelFlags"\s+', original):
        converted = original
    else:
        converted = convert(original, metadata["entities"])
    if route is not None:
        converted = import_waypoints(converted, route)
        waypoint = game / "def/jk2_bot_waypoint.def"
        if waypoint.exists() and waypoint.read_text(encoding="utf8") != WAYPOINT_DEF:
            raise ValueError(f"Unexpected existing declaration {waypoint}")
        if not waypoint.exists():
            atomic_write_text(waypoint, WAYPOINT_DEF)
        print(converted.count('"bot_waypoint"'), "editable waypoints")
    if converted != original:
        atomic_write_text(source, converted)
    if not definition.exists():
        definition.parent.mkdir(exist_ok=True)
        atomic_write_text(definition, decl)
    print(stem, modes, converted.count('"classname" "info_player_deathmatch"'), "deathmatch spawns")

    if args.bake:
        bake_arena(game, stem, args.bake, args.x)


if __name__ == "__main__":
    main()
