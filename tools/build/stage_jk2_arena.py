"""Apply JK2 arena metadata to an exported scene without touching its baked geometry."""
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


def arena_metadata(base, stem):
    archives = sorted(base.glob("assets*.pk3"), reverse=True)
    found = []
    visited = set()
    for path in archives:
        with ZipFile(path) as pk3:
            for name in pk3.namelist():
                key = name.lower()
                if key in visited:
                    continue
                visited.add(key)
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
    return found[0], digest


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


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--retail-base", type=Path, required=True)
    parser.add_argument("stem")
    args = parser.parse_args()
    stem = args.stem
    if not re.fullmatch(r"[a-z0-9_]+", stem):
        parser.error("Expected a JK2 map stem")
    game = ROOT / ".install/jkx"
    source = game / f"maps/jk2/{stem}.map"
    metadata = json.loads(source.with_suffix(".entities.json").read_bytes())
    arena, digest = arena_metadata(args.retail_base, stem)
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
    converted = convert(original, metadata["entities"])
    if converted != original:
        atomic_write_text(source, converted)
    if not definition.exists():
        definition.parent.mkdir(exist_ok=True)
        atomic_write_text(definition, decl)
    print(stem, modes, converted.count('"classname" "info_player_deathmatch"'), "deathmatch spawns")


if __name__ == "__main__":
    main()
