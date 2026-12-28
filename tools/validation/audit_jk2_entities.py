# Copyright (C) 2026 JKX
"""Inventory installed JK2 BSP entities and cross-reference current JKX export evidence."""
import argparse
import csv
from collections import Counter, defaultdict
from contextlib import ExitStack
import hashlib
import json
from pathlib import Path
import re
from zipfile import ZipFile

from audit_jk2_campaign import entities


ROOT = Path(__file__).resolve().parents[2]
LITERAL = re.compile(r'"([A-Za-z_][A-Za-z0-9_]*)"')
PAIR = re.compile(rb'^"([^"]+)"\s+"([^"]*)"\s*$')


def references(directory, classes):
    hits = defaultdict(set)
    for path in sorted(directory.rglob("*")):
        if path.suffix not in (".h", ".cpp", ".inl"):
            continue
        for number, line in enumerate(path.read_text(encoding="utf-8", errors="replace").splitlines(), 1):
            for value in LITERAL.findall(line):
                key = value.lower()
                if key in classes and len(hits[key]) < 5:
                    hits[key].add(f"{path.relative_to(ROOT).as_posix()}:{number}")
    return hits


def emitted(path):
    result = defaultdict(set)
    with path.open("rb") as source:
        depth = 0
        fields = {}
        for line in source:
            line = line.strip()
            if line == b"{":
                depth += 1
                if depth == 1:
                    fields = {}
            elif line == b"}":
                if depth == 1 and b"q3_source_entity" in fields:
                    result[int(fields[b"q3_source_entity"])].add(fields[b"classname"].decode("latin-1"))
                depth -= 1
            elif depth == 1:
                match = PAIR.fullmatch(line)
                if match:
                    fields[match[1]] = match[2]
        if depth:
            raise ValueError(f"Unbalanced native map {path}")
    return result


def audit(retail, converted, output):
    output.mkdir(parents=True, exist_ok=True)
    counts = defaultdict(Counter)
    campaign = set()
    exits = {}
    staged = Counter()
    native = defaultdict(Counter)
    with ExitStack() as stack:
        maps = {}
        for path in sorted(retail.glob("*.pk3"), key=lambda p: p.name.lower()):
            archive = stack.enter_context(ZipFile(path))
            for entry in archive.infolist():
                key = entry.filename.replace("\\", "/").lower()
                if key.startswith("maps/") and key.endswith(".bsp"):
                    maps[key[5:-4]] = (archive, entry)
        if not maps:
            raise ValueError("No retail maps found")
        with (output / "entities.csv").open("w", newline="", encoding="utf-8") as file:
            writer = csv.writer(file)
            writer.writerow(("map", "package", "source_id", "classname", "targetname", "target", "spawnflags", "native_classes", "source_fields_json"))
            for name, (archive, entry) in sorted(maps.items()):
                bsp = archive.read(entry)
                rows = list(entities(bsp))
                exits[name] = {row["mapname"].lower() for row in rows if row.get("classname", "").lower() == "target_level_change" and row.get("mapname")}
                path = converted / (name + ".map")
                tagged = {}
                if path.is_file():
                    provenance = json.loads(path.with_suffix(".entities.json").read_bytes())
                    if provenance["sourceBspSha256"] != hashlib.sha256(bsp).hexdigest() or len(rows) != len(provenance["entities"]):
                        raise ValueError(f"Stale provenance for {name}")
                    tagged = emitted(path)
                for index, row in enumerate(rows):
                    key = row.get("classname", "").lower()
                    counts[key][name] += 1
                    if path.is_file():
                        staged[key] += 1
                    classes = sorted(tagged.get(index, ()))
                    if classes:
                        native[key]["tagged instances"] += 1
                        native[key].update(classes)
                    writer.writerow((name, Path(archive.filename).name, index, row.get("classname"), row.get("targetname"), row.get("target"), row.get("spawnflags"), " ".join(classes), json.dumps(row, ensure_ascii=True)))
    pending = ["kejim_post"]
    while pending:
        name = pending.pop()
        if name in campaign:
            continue
        campaign.add(name)
        pending.extend(exits[name] - campaign)
    converter = references(ROOT / "src/tools/q3converter", counts)
    game = references(ROOT / "src/game", counts)
    with (output / "classes.csv").open("w", newline="", encoding="utf-8") as file:
        writer = csv.writer(file)
        writer.writerow(("class", "instances", "maps", "campaign_instances", "pit_instances", "other_map_instances", "instances_on_staged_maps", "instances_with_native_source_id", "evidence", "native_classes", "converter_literal_examples", "game_literal_examples", "instances_by_map"))
        status = Counter()
        for key, by_map in sorted(counts.items()):
            tagged = native[key].pop("tagged instances", 0)
            evidence = "native output observed" if tagged else "converter literal only" if converter[key] else "no explicit converter match"
            status[evidence] += 1
            writer.writerow((key, sum(by_map.values()), len(by_map), sum(by_map[name] for name in campaign), by_map["pit"], sum(v for k, v in by_map.items() if k not in campaign and k != "pit"), staged[key], tagged, evidence, " ".join(sorted(native[key])), " ".join(sorted(converter[key])), " ".join(sorted(game[key])), json.dumps(by_map, sort_keys=True)))
    print(len(maps), "maps,", sum(c.total() for c in counts.values()), "entities,", len(counts), "classes", dict(status))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for option in ("retail", "converted", "output"):
        parser.add_argument("--" + option, required=True, type=Path)
    args = parser.parse_args()
    audit(args.retail, args.converted, args.output)
