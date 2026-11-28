"""Refresh converted glass and grate flags from each staged Kejim map's retail entity inventory."""
import hashlib
import json
from pathlib import Path
import re

from stage_direct_run_game_module import atomic_write_text
from convert_kejim_campaign import ROOT, sha256_file


def refresh(runtime: Path):
    manifest_path = runtime / "campaign.json"
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    hashes = manifest["outputSha256"]
    planned = []
    update_manifest = False
    for scene in manifest["maps"].values():
        path = runtime / "jkx/maps" / (scene + ".map")
        inventory = path.with_suffix(".entities.json")
        if sha256_file(inventory) != hashes[inventory.relative_to(runtime).as_posix()]:
            raise ValueError(f"Staged source inventory changed: {inventory}")
        flags = {}
        for entity in json.loads(inventory.read_bytes())["entities"]:
            fields = dict(entity["pairs"])
            if fields.get("classname") == "func_breakable" and fields.get("material") == "12":
                flags[entity["id"]] = b"breakable_grate"
            if fields.get("classname") == "func_glass":
                flags[entity["id"]] = b"breakable_glass"
        source = path.read_bytes()
        newline = b"\r\n" if b"\r\n" in source else b"\n"
        matched = set()

        def update(match):
            block = match[0]
            key = re.search(rb'^"q3_source_entity" "(\d+)"\r?$', block, re.M)
            if not key or int(key[1]) not in flags:
                return block
            matched.add(int(key[1]))
            field = b'"' + flags[int(key[1])] + b'" "1"'
            if field in block:
                return block
            return block[:key.start()] + field + newline + block[key.start():]

        output = re.sub(rb'(?m)^\{\r?\n"classname" "breakable"\r?\n(?:"[^"\n]+" "[^"\n]*"\r?\n)+\}', update, source)
        if flags.keys() - matched:
            print(scene, "source entities without a staged breakable", sorted(flags.keys() - matched))
        key = path.relative_to(runtime).as_posix()
        current_hash = hashlib.sha256(source).hexdigest()
        if current_hash != hashes[key]:
            # Resume after a map was replaced but its manifest was not published.
            previous = re.sub(rb'^"breakable_(?:glass|grate)" "1"\r?\n(?="q3_source_entity")',
                              b"", source, flags=re.M)
            if output != source or hashlib.sha256(previous).hexdigest() != hashes[key]:
                raise ValueError(f"Unexpected staged map: {path}")
            hashes[key] = current_hash
            update_manifest = True
        if output != source:
            planned.append((path, output))
            hashes[key] = hashlib.sha256(output).hexdigest()
        print(scene, "classified", len(matched), "staged breakables")
    for path, output in planned:
        tmp = path.with_suffix(".map.baton-refresh")
        with tmp.open("wb") as stream:
            stream.write(output)
        tmp.replace(path)
    if planned or update_manifest:
        atomic_write_text(manifest_path, json.dumps(manifest, indent=2) + "\n")


if __name__ == "__main__":
    refresh(ROOT / ".install")
