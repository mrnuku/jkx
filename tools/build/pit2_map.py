"""Build the Pit2 variant from a converted Pit without rewriting its geometry."""
import argparse
from hashlib import sha256
from pathlib import Path
import re

MAPS = Path(__file__).resolve().parents[2] / ".install/jkx/maps/jk2"
EDITOR_HASH = "d2e7c154373389507114fb511938a357e8ac739211771037ecda5034ec85f186"
POSITIONS = {"7": "376 -1384 416", "8": "968 -1384 416",
             "10": "376 -792 416", "11": "968 -792 416"}
EXTRA = [
    dict(classname="target_give", name="pit2_spawn_shield", origin="312 -1080 216",
         onSpawn="0", item1="shield_large", item2="shield_large"),
    dict(classname="target_bossBattle", name="pit2_boss_meter", target="tavion", origin="328 -1080 216"),
    dict(classname="light", name="pit2_light_1", q3_source_entity="11", q3_light_style="0",
         origin="672 -1088 624", _color="1 1 1", light_radius="603.542 611.542 739.542"),
]
HEADER = re.compile(r'(?m)^\{\n((?:"[^"\n]+" "[^"\n]*"\n)+)')
PAIR = re.compile(r'^"([^"]+)" "([^"]*)"$', re.M)


def entities(text):
    result = {}
    for match in HEADER.finditer(text):
        pairs = PAIR.findall(match[1])
        fields = dict(pairs)
        key = fields.get("name", fields["classname"])
        if key in result or len(fields) != len(pairs):
            raise ValueError(f"Ambiguous Pit entity {key}")
        result[key] = fields
    return result


def header(fields):
    return "{\n" + "".join(f'"{key}" "{value}"\n' for key, value in fields.items())


def generate(text):
    data = entities(text)
    if data["worldspawn"]["player"] != "player_pit" or data["tavion"]["classname"] != "tavion":
        raise ValueError("Unexpected Pit world or opponent")
    data["worldspawn"]["player"] = "player_pit2"
    start = data["q3_start_6"]
    if start["classname"] != "info_player_start" or "target" in start or "target2" in start:
        raise ValueError("Unexpected Pit spawn")
    start.update(target="pit2_spawn_shield", target2="pit2_boss_meter")
    for number in [*POSITIONS, "4", "9"]:
        key = "q3_light_" + number
        fields = data[key]
        if fields["classname"] != "light" or fields["q3_source_entity"] != number:
            raise ValueError(key)
        if number in POSITIONS:
            fields.update(origin=POSITIONS[number], _color="1 1 1", light_radius="307.542 315.542 531.542")
        else:
            block = header(fields) + "}\n"
            if text.count(block) != 1:
                raise ValueError(key)
            text = text.replace(block, "")
            del data[key]

    def replace(match):
        fields = dict(PAIR.findall(match[1]))
        return header(data[fields.get("name", fields["classname"])])

    result = HEADER.sub(replace, text) + "".join(header(e) + "}\n" for e in EXTRA)
    if sum(e["classname"] == "light" for e in entities(result).values()) != 5:
        raise ValueError("Unexpected Pit2 light count")
    return result


def ensure(path, regenerate=False):
    if path.exists() and not regenerate:
        return
    generated = generate(path.with_name("pit.map").read_text(encoding="utf8")).encode()
    if path.exists():
        original = path.read_bytes()
        if original == generated:
            return
        if sha256(original).hexdigest() != EDITOR_HASH or entities(original.decode().replace("\r\n", "\n")) != entities(generated.decode()):
            raise ValueError("Pit2 has additional editor changes. Keeping the current map.")
    pending = path.with_suffix(".map.pending")
    with pending.open("xb") as file:
        file.write(generated)
    pending.replace(path)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--regenerate", action="store_true", help="Replace the verified original editor snapshot")
    ensure(MAPS / "pit2.map", parser.parse_args().regenerate)
