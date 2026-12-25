"""Build the Pit2 variant from a converted Pit without rewriting its geometry."""
import argparse
from hashlib import sha256
from pathlib import Path
import re

MAPS = Path(__file__).resolve().parents[2] / ".install/jkx/maps/jk2"
EDITOR_HASH = "d2e7c154373389507114fb511938a357e8ac739211771037ecda5034ec85f186"
DELTA = Path(__file__).resolve().parents[2] / "src/tools/q3converter/Q3PitVariant.inc"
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
    start = data["q3_start_6"]
    if start["classname"] != "info_player_start" or "target" in start or "target2" in start:
        raise ValueError("Unexpected Pit spawn")
    # The native converter embeds this same map-scoped entity delta.
    literal = DELTA.read_text(encoding="utf-8").strip()
    if not literal.startswith('R"jk2_pit2(') or not literal.endswith(')jk2_pit2"'):
        raise ValueError("Invalid Pit2 recipe")
    extra = []
    seen = set()
    for match in HEADER.finditer(literal.removeprefix('R"jk2_pit2(').removesuffix(')jk2_pit2"')):
        pairs = PAIR.findall(match[1])
        edit = dict(pairs)
        key = edit["name"]
        if key in seen or len(edit) != len(pairs):
            raise ValueError(f"Ambiguous Pit2 edit {key}")
        seen.add(key)
        if "classname" in edit:
            extra.append(edit)
            continue
        del edit["name"]
        fields = data[key]
        if key.startswith("q3_light_"):
            if fields["classname"] != "light" or fields["q3_source_entity"] != key.removeprefix("q3_light_"):
                raise ValueError(key)
        if edit:
            fields.update(edit)
        else:
            block = header(fields) + "}\n"
            if text.count(block) != 1:
                raise ValueError(key)
            text = text.replace(block, "")
            del data[key]

    def replace(match):
        fields = dict(PAIR.findall(match[1]))
        return header(data[fields.get("name", fields["classname"])])

    result = HEADER.sub(replace, text) + "".join(header(e) + "}\n" for e in extra)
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
