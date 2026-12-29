# Copyright (C) 2026 JKX
"""Compare native JK2 and JK3 menu inventories with JKX retained document owners.

Run with jk2-menus.tsv and jk3-menus.tsv from jkxQ3Convert. No retail data
is parsed here. The local report links whole documents, never scores parity.
"""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
GUIS = ROOT / "content/jkx/guis"
OUTPUT = ROOT / ".tmp/sourcemap/menu-inventory.json"

# Explicit page families, not substring matching. A single retained document
# can host several pages and also unrelated stock and accessibility controls.
COMMON = {
    "menu/jedi": "main quit credits",
    "menu/settings/controls": "controls",
    "menu/settings": "setup vid_warning videodriver",
    "menu/msgbox": "error",
    "hud/classic_controls": "ingame",
}
CAMPAIGN = {
    "menu/singleplayer": "main newgame newgame_first quit character saber",
    "menu/loadgame": "loadgame",
    "hud/classic_controls": "ingamecontrols ingameload ingamequit ingamesave ingamesetup ingamevid_warning videodriver",
    "hud/mission_failed": "missionfailed",
    "hud/mission_select": ("ingamegototier ingamemissionselect ingamemissionselect1 "
                           "ingamemissionselect2 ingamemissionselect3 ingameforcestatus"),
    "hud/mission_loadout": "ingameforceselect ingameforcehelp ingamewpnselect ingamewpnselecthelp",
    "hud/saber_campaign": "saber saberstyle",
}
ARENA = {
    "menu/multiplayer": "main multiplayer quit demo player player2 saber",
    "menu/connect": "connect",
    "menu/createserver": "createserver advancedcreateserver quickbots quickgame quickgame2",
    "menu/joingame": "joinserver createfavorite findplayer serverinfo password",
    "menu/msgbox": "password_request",
    "hud/arena_popup": "ingame_addbot ingame_voicechat",
    "hud/classic_controls": ("ingame_about ingame_callvote ingame_controls ingame_join ingame_leave "
                             "ingame_setup ingame_vote videodriver vid_warning rules rules_games "
                             "rules_force rules_items rules_weapons rules_moves"),
    "hud/classic_siege": "siege_class",
    "hud/classic_objectives": "ingame_objectives",
    "hud/classic_briefing": "ingame_siegeobjectives",
    "hud/force_allocation": "ingame_playerforce",
    "hud/player_setup": "ingame_player ingame_player2",
    "hud/saber_setup": "ingame_saber",
}
OUTSTANDING = {
    "ingame_orders": "No retail menu activation found. Check team orders separately from voice chat.",
    "siege_msg": "Round notices currently use CenterPrint. Check the Academy siege_popmenu dismissal.",
}
CAMPAIGN_LAYOUT = {
    "jk2sp": {
        "hud/status_outcast": "hud",
        "hud/remastered_objectives": "datapadmission datapadforcepowers datapadinventory datapadweapons",
    },
    "jk3sp": {
        "hud/status_academy": "hud",
        "hud/pad_academy": "datapadmission datapadforcepowers datapadmoves datapadweapons",
        "menu/academy_loading": "loadscreen",
    },
}
FIELDS = {
    "entryPoints": "action onopen onclose onesc onfocus leavefocus mouseenter mouseexit doubleclick".split(),
    "conditions": "visible cvartest showcvar hidecvar enablecvar disablecvar ownerdrawflag".split(),
    "art": "background asset_shader asset_model ownerdraw".split(),
    "rectangles": ["rect"],
    "controls": ["itemdef"],
    "menus": ["menudef"],
}


def inventory(path, title):
    arena = "ui/jk2mp/" if title == "jk2" else "ui/jamp/"
    variants = {title + suffix: {} for suffix in ("sp", "mp")}
    for number, row in enumerate(path.read_bytes().decode("utf-8", "surrogateescape").split("\n"), 1):
        if not row:
            continue
        columns = row.removesuffix("\r").split("\t")
        if len(columns) != 4 or not columns[1].isdigit():
            raise ValueError(f"{path}:{number}: expected path, line, field and value")
        name, line, field, value = columns
        key = name.lower().replace("\\", "/")
        folder, _, filename = key.rpartition("/")
        if folder + "/" not in ("ui/", arena) or not filename.endswith(".menu") or not field:
            raise ValueError(f"{path}:{number}: unexpected {title} menu record {name!r} {field!r}")
        table = variants[title + ("mp" if key.startswith(arena) else "sp")]
        table.setdefault(name, []).append([int(line), field, value])
    return variants


def retained(path):
    data = path.read_bytes()
    doc = json.loads(data[data.index(b"{"):])
    nodes = {}
    pending = [(None, doc["root"])]
    while pending:
        parent, node = pending.pop()
        name = node["id"]
        if name in nodes:
            raise ValueError(f"{path}: duplicate node {name}")
        # Preserve local units, layout ancestry, control states and model/image
        # sources. Bindings and event programs have their own indexes below.
        entry = {"parent": parent, "type": node["type"], "properties": node.get("properties", {})}
        for field in ("control", "modal", "scene", "symbol", "mask"):
            if field in node:
                entry[field] = node[field]
        nodes[name] = entry
        pending.extend((name, child) for child in reversed(node.get("children", [])))
    return {
        "sha256": hashlib.sha256(data).hexdigest(),
        "id": doc["id"],
        "controls": sum("control" in node for node in nodes.values()),
        "nodes": nodes,
        **{key: doc[key] for key in ("canvas", "state", "actions", "events", "bindings", "detail", "tooltip") if key in doc},
    }


def compare(variant, paths, documents):
    if not paths:
        raise ValueError(f"No {variant} records in converter output")
    counts = Counter(dict.fromkeys((*FIELDS, "paths", "linked", "outstanding", "incomplete"), 0))
    result = {}
    linked = set()
    for name, records in sorted(paths.items()):
        page = name.lower().replace("\\", "/").rsplit("/", 1)[-1].removesuffix(".menu")
        families = (COMMON, ARENA if variant.endswith("mp") else CAMPAIGN, CAMPAIGN_LAYOUT.get(variant, {}))
        owners = [doc + ".rui" for family in families
                  for doc, names in family.items() if page in names.split()]
        for doc in owners:
            if doc not in documents:
                raise ValueError(f"{variant}: missing retained document {doc} for {name}")
        linked.update(owners)
        fields = Counter(row[1] for row in records)
        metadata = {k: sum(fields[field] for field in group) for k, group in FIELDS.items()}
        state = "linked" if owners else "outstanding"
        counts.update(metadata)
        counts["paths"] += 1
        counts[state] += 1
        counts["incomplete"] += int(bool(fields["incomplete"]))
        result[name] = {"status": state, "documents": owners, "counts": metadata,
                        "incomplete": bool(fields["incomplete"]), "records": records}
        if not owners:
            result[name]["reason"] = OUTSTANDING.get(page, "No retained page identified. Review native owners and reachability.")
    counts["distinctDocuments"] = len(linked)
    return {"counts": counts, "paths": result}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("jk2", type=Path)
    parser.add_argument("jk3", type=Path)
    args = parser.parse_args()
    inventories = {**inventory(args.jk2, "jk2"), **inventory(args.jk3, "jk3")}
    documents = {path.relative_to(GUIS).as_posix(): retained(path)
                 for folder in ("hud", "menu", "loading") for path in sorted((GUIS / folder).rglob("*.rui"))}
    variants = {key: compare(key, paths, documents) for key, paths in inventories.items()}
    linked = {doc for variant in variants.values() for page in variant["paths"].values() for doc in page["documents"]}
    report = {
        "scope": "Document ownership candidates only. Neither completeness, gameplay reachability nor behavioral parity is inferred.",
        "format": "Native records are ordered [line, field, value] triples. Rectangles are unprojected. Document paths are relative to content/jkx/guis.",
        "fields": FIELDS,
        "variants": variants,
        "unassignedDocuments": sorted(set(documents) - linked),
        "documents": documents,
    }
    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    OUTPUT.write_text(json.dumps(report, separators=(",", ":")) + "\n", encoding="utf-8")
    for variant, data in variants.items():
        print(variant, json.dumps(data["counts"], sort_keys=True))
    print(OUTPUT)


if __name__ == "__main__":
    main()
