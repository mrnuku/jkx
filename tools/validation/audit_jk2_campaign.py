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

            native = converted / f"jkx_campaign_{name}.map"
            reports[name] = {
                "bspSha256": hashlib.sha256(bsp).hexdigest(),
                "entities": len(rows),
                "exits": exits,
                "classes": dict(sorted(Counter(row.get("classname", "") for row in rows).items())),
                "npcTypes": dict(sorted(Counter(row["npc_type"].lower() for row in rows if "npc_type" in row).items())),
                "explicitAssets": sorted({value for row in rows for key, value in row.items()
                                          if key in ("model", "model2", "music", "noise", "soundset")
                                          and value and not value.startswith("*")}),
                "directScripts": sorted(direct),
                "missingDirectScripts": sorted(direct - members.keys()),
                "compiledScriptInventory": found,
                "jkxCampaign": "unverified" if native.is_file() else "missing",
            }
        return {"version": 1, "maps": reports,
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
