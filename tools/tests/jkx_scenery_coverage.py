# Copyright (C) 2026 JKX
"""Check deferred model reachability in the installed campaign outputs."""

import json
import re
from zipfile import ZipFile

from jkx_conversion_plan import deferred_scenery


MAPS = {"jk2": ("pit", "pit2", "kejim_post"), "jk3": ("yavin1", "yavin1b")}
GLOW_SOURCE = "models/map_objects/yavin/glowlight.md3"
GLOW_MODEL = "models/jk3/map_objects/yavin/glowlight.lwo"
GLOW_IDS = (39, 40, 41, 46, 47, 48, 49, 51, 52, 53, 54, 55, 56)


def _check_glowlight(data, source):
    """The Academy version of this deferred Outcast path has a supported shader."""
    imported = []
    for block in re.findall(rb'\{[^{}]*\}', data):
        if b"yavin/glowlight" not in block:
            continue
        fields = re.findall(rb'^"([^"]+)" "([^"]*)"$', block, re.M)
        if (fields.count((b"source_model", GLOW_SOURCE.encode())) != 1
                or [v for k, v in fields if k == b"model"] != [GLOW_MODEL.encode()]):
            raise ValueError("Yavin1 glow light does not bind the installed Academy model")
        imported.append(int(dict(fields)[b"q3_source_entity"]))
    authored = [entity["id"] for entity in json.loads(source)["entities"]
                if ["model", GLOW_SOURCE] in entity["pairs"]]
    if tuple(sorted(imported)) != GLOW_IDS or tuple(sorted(authored)) != GLOW_IDS:
        raise ValueError("Yavin1 glow light placements differ from the Academy source")


def check(files, owners, titles):
    """Reject deferred scenery in installed map data and generated definitions."""
    maps = {f"maps/{title}/{stem}.map": f"maps_{title}.pk4" for title in titles for stem in MAPS[title]}
    if {key: pack for key, pack in owners.items() if key.endswith(".map")} != maps:
        raise ValueError("Unexpected installed campaign map membership or ownership")
    for key, pack in maps.items():
        # Pit2 is derived from Pit and has no separate retail BSP entity lump.
        if key != "maps/jk2/pit2.map" and owners.get(key.removesuffix(".map") + ".entities.json") != pack:
            raise ValueError(f"Missing source entities for {key}")
    for title in titles:
        if not any(key.endswith(".def") and pack == f"assets_{title}3.pk4" for key, pack in owners.items()):
            raise ValueError(f"Missing generated definitions for {title}")
    # Check both inventories even in a single-title install. A shared retail
    # path may have different surface bindings in the other game's archives.
    deferred = deferred_scenery("jk2") | deferred_scenery("jk3")
    stems = sorted(path.removeprefix("models/map_objects/").removesuffix(".md3")
                   for path in deferred | {GLOW_SOURCE})
    pattern = re.compile(rb"(?<![\w/])(?:models/(?:jk[23]/)?map_objects/)?(?:"
                         + b"|".join(re.escape(stem.encode()) for stem in stems)
                         + rb")(?:_[\w.-]+)?(?:\.md3|\.lwo)?(?![\w./])", re.I)
    if "jk3" in titles:
        if owners.get(GLOW_MODEL) != "assets_jk31.pk4":
            raise ValueError("Yavin1 glow light must use the Academy model bank")
        with ZipFile(files["maps_jk3.pk4"]) as archive:
            _check_glowlight(archive.read("maps/jk3/yavin1.map"), archive.read("maps/jk3/yavin1.entities.json"))

    definitions = 0
    for pack in {owner for key, owner in owners.items() if key.endswith((".map", ".def", ".entities.json"))}:
        with ZipFile(files[pack]) as archive:
            for key in archive.namelist():
                if not key.endswith((".map", ".def", ".entities.json")):
                    continue
                definitions += key.endswith(".def")
                hits = pattern.findall(archive.read(key).replace(b"\\", b"/"))
                if key in ("maps/jk3/yavin1.map", "maps/jk3/yavin1.entities.json"):
                    expected = [GLOW_SOURCE.encode()] * len(GLOW_IDS)
                    if key.endswith(".map"):
                        expected += [GLOW_MODEL.encode()] * len(GLOW_IDS)
                    if sorted(hits) != sorted(expected):
                        raise ValueError(f"Unexpected deferred model references in {key}")
                elif hits:
                    raise ValueError(f"Deferred scenery in {pack}/{key}: {hits[0]!r}")
    return dict(maps=len(maps), definitions=definitions, deferred=sum(len(deferred_scenery(t)) for t in titles),
                academy_glow_lights=len(GLOW_IDS) if "jk3" in titles else 0)
