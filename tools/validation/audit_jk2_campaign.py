# Copyright (C) 2026 JKX
"""Inventory the retail Outcast campaign without launching either game."""

import argparse
from collections import Counter
from contextlib import ExitStack
import hashlib
import json
from pathlib import Path
import re
import struct
from zipfile import ZipFile


ENTITY_TOKEN = re.compile(rb'"([^"\x00]*)"|([{}])')
SCRIPT_STRING = re.compile(rb"[A-Za-z0-9_-]+(?:/[A-Za-z0-9_.-]+)+(?=\x00)")


def entities(bsp):
    if len(bsp) < 16 or bsp[:4] != b"RBSP":
        raise ValueError("Invalid Raven BSP header")
    offset, length = struct.unpack_from("<ii", bsp, 8)
    if not 0 <= offset <= len(bsp) or not 0 < length <= len(bsp) - offset:
        raise ValueError("Invalid BSP entity lump")
    tokens = iter(ENTITY_TOKEN.findall(bsp[offset:offset + length]))
    for _, delimiter in tokens:
        if delimiter != b"{":
            raise ValueError("Expected entity opening brace")
        entity = {}
        for key, delimiter in tokens:
            if delimiter == b"}":
                break
            value, delimiter = next(tokens)
            if delimiter:
                raise ValueError("Expected entity value")
            entity[key.decode("latin-1").lower()] = value.decode("latin-1")
        else:
            raise ValueError("Unclosed entity")
        yield entity


def script_path(value):
    name = value.replace("\\", "/").lower().removeprefix("scripts/")
    return "scripts/" + name.removesuffix(".ibi").removesuffix(".txt") + ".ibi"


def npc_definitions(data):
    text = re.sub(r"/\*.*?\*/|//[^\r\n]*", "", data.decode("latin-1"), flags=re.S)
    result = {}
    end = 0
    for block in re.finditer(r"([^\s{}]+)\s*\{([^{}]*)\}", text):
        if text[end:block.start()].strip():
            raise ValueError("Unexpected text between NPC definitions")
        end = block.end()
        name, body = block.groups()
        fields = {}
        for line in body.splitlines():
            parts = line.split(maxsplit=1)
            if len(parts) == 2:
                fields.setdefault(parts[0].lower(), []).append(parts[1].strip().strip('"'))
        if name.lower() in result:
            raise ValueError(f"Duplicate NPC definition {name}")
        result[name.lower()] = fields
    if text[end:].strip() or not result:
        raise ValueError("Incomplete NPC definition table")
    return result


# SP_NPC_* in Outcast NPC_spawn.cpp. Alternatives are the possible results of
# an authored random selection. Inventorying the map must not consume RNG.
def spawn_definitions(row):
    kind = row["classname"].lower().removeprefix("npc_")
    flags = int(row.get("spawnflags", "0"))
    explicit = row.get("npc_type", "").lower()
    if kind == "spawner":
        return [explicit] if explicit else []
    variants = {
        "stormtrooper": ((8, "rockettrooper"), (4, "stofficeralt"), (2, "stcommander"), (1, "stofficer")),
        "imperial": ((1, "impofficer"), (2, "impcommander")),
        "reborn": ((1, "rebornforceuser"), (2, "rebornfencer"), (4, "rebornacrobat"), (8, "rebornboss")),
        "jedi": ((1, "jeditrainer"),), "galak": ((1, "galak_mech"),),
        "gran": ((1, "granshooter"), (2, "granboxer")), "rodian": ((1, "rodian2"),),
        "swamptrooper": ((1, "swamptrooper2"),),
    }
    alternatives = {
        "stormtrooper": ["stormtrooper", "stormtrooper2"], "jedi": ["jedi", "jedi2"],
        "impworker": ["impworker", "impworker2", "impworker3"],
        "weequay": ["weequay", "weequay2", "weequay3", "weequay4"],
        **{key: [key, key + "2"] for key in
           ("ugnaught", "prisoner", "rebel", "bespincop", "gran", "shadowtrooper")},
    }
    if explicit and kind in (variants.keys() | alternatives.keys() | {"trandoshan"}) - {"stormtrooper", "galak"}:
        return [explicit]
    for mask, name in variants.get(kind, ()):
        if flags & mask:
            return [name]
    if kind.startswith("droid_"):
        name = kind.removeprefix("droid_")
        if flags & 1 and name in {"protocol", "r2d2", "r5d2"}:
            name += "_imp"
        return [name]
    if kind == "tie_pilot":
        return ["stormpilot"]
    return alternatives.get(kind, [kind])


def converted_source_entities(path):
    owners = {}
    if not path.is_file():
        return owners
    depth = 0
    with path.open(encoding="utf-8") as stream:
        for line in stream:
            token = line.strip()
            if token == "{":
                depth += 1
                if depth == 1:
                    fields = {}
            elif token == "}":
                if depth == 1 and "q3_source_entity" in fields:
                    owners.setdefault(int(fields["q3_source_entity"]), []).append(fields)
                depth -= 1
            elif depth == 1 and token.startswith('"'):
                pair = re.fullmatch(r'"(\w+)"\s+"([^"]*)"', token)
                if pair and pair[1] in {"q3_source_entity", "classname", "name", "def_spawn_actor", "spawn_function"}:
                    fields[pair[1]] = pair[2]
    return owners


def inspect(retail, converted):
    with ExitStack() as stack:
        members = {}
        for path in sorted(retail.glob("*.pk3")):
            archive = stack.enter_context(ZipFile(path))
            members.update((entry.filename.lower(), (archive, entry)) for entry in archive.infolist() if not entry.is_dir())

        def read(member):
            archive, entry = members[member]
            if entry.file_size > 64 * 1024 * 1024:
                raise ValueError(f"Unexpectedly large campaign member {member}")
            return archive.read(entry)

        reports = {}
        pending = ["kejim_post"]
        while pending:
            name = pending.pop()
            if name in reports:
                continue
            member = f"maps/{name}.bsp"
            bsp = read(member)
            rows = list(entities(bsp))
            exits = sorted({row["mapname"].lower() for row in rows
                            if row.get("classname") == "target_level_change" and "mapname" in row})
            pending.extend(reversed(exits))
            direct = {script_path(value) for row in rows for key, value in row.items()
                      if value and (key.endswith("script") or key in ("spawnscript", "usescript", "behaviorscript"))}
            associated = {path for path in members if path.startswith(f"scripts/{name}/") and path.endswith(".ibi")}
            found = {}
            queue = sorted(direct | associated, reverse=True)
            while queue:
                path = queue.pop()
                if path in found or path not in members:
                    continue
                data = read(path)
                refs = {script_path(token.decode("ascii")) for token in SCRIPT_STRING.findall(data)}
                refs.intersection_update(members)
                refs.discard(path)
                found[path] = {"sha256": hashlib.sha256(data).hexdigest(), "references": sorted(refs)}
                queue.extend(sorted(refs - found.keys(), reverse=True))

            native = converted / f"{name}.map"
            owners = converted_source_entities(native)
            spawns = [
                {"sourceEntity": index, "classname": row["classname"],
                 "npcType": row.get("npc_type"), "spawnflags": row.get("spawnflags", "0"),
                 "targetname": row.get("targetname"), "npcTargetname": row.get("npc_targetname"),
                 "scripts": {key: value for key, value in row.items() if key.endswith("script")},
                 "retailDefinitions": spawn_definitions(row), "convertedEntities": owners.get(index, [])}
                for index, row in enumerate(rows)
                if row.get("classname", "").lower().startswith("npc_")
            ]
            reports[name] = {
                "bspSha256": hashlib.sha256(bsp).hexdigest(),
                "entities": len(rows),
                "exits": exits,
                "classes": dict(sorted(Counter(row.get("classname", "") for row in rows).items())),
                "npcTypes": dict(sorted(Counter(row["npc_type"].lower() for row in rows if "npc_type" in row).items())),
                "npcSpawners": spawns,
                "explicitAssets": sorted({value for row in rows for key, value in row.items()
                                          if key in ("model", "model2", "music", "noise", "soundset")
                                          and value and not value.startswith("*")}),
                "directScripts": sorted(direct),
                "missingDirectScripts": sorted(direct - members.keys()),
                "compiledScriptInventory": found,
                "jkxCampaign": "unverified" if native.is_file() else "missing",
            }
        definitions = read("ext_data/npcs.cfg")
        return {"version": 2, "maps": reports, "npcDefinitions": npc_definitions(definitions),
                "npcDefinitionSha256": hashlib.sha256(definitions).hexdigest(),
                "scriptScope": "Entity references, mission directories and matching embedded paths. Dynamic ICARUS dispatch is unverified."}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--retail", type=Path, required=True)
    parser.add_argument("--converted-maps", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    report = inspect(args.retail, args.converted_maps)
    args.output.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    for name, result in report["maps"].items():
        print(name, result["entities"], len(result["compiledScriptInventory"]), ",".join(result["exits"]),
              result["jkxCampaign"])


if __name__ == "__main__":
    main()
