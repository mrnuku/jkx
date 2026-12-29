# Copyright (C) 2026 JKX
"""Verify the retained Force dial against JKX and available retail references."""
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools/jkx/ui"), str(ROOT / "tools/ui")]

import build_retained_screens as ui
from gauge import ACADEMY_TICS, OUTCAST_HALF, force_gauge
from remastered_hud_base import S, u


def sources():
    ticks = list(OUTCAST_HALF) + [(80 - x, y, -w, h) for x, y, w, h in reversed(OUTCAST_HALF)]
    publisher = (ROOT / "src/game/jkx/jk2/hud/ClassicHudJK2.cpp").read_text(encoding="utf-8")
    for field in ("power", "powerGlow"):
        assert f'SetStateFloat( "{field}",' in publisher
    for path, key in (
        ("references/OpenJK/codeJK2/cgame/cg_main.cpp", "forceTicPos[]"),
        (".tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_main.c", "forceTicPos[]"),
    ):
        source = ROOT / path
        if not source.exists():
            continue
        body = source.read_text(encoding="latin1").split(key, 1)[1].split("};", 1)[0]
        rows = re.findall(r"(\d+),[ \t]*(\d+),[ \t]*(-?\d+),[ \t]*(\d+)", body)
        assert [tuple(map(int, row)) for row in rows] == ticks, path
    converter = (ROOT / "src/tools/q3converter/Q3Convert.cpp").read_text(encoding="utf-8")
    layout = ROOT / ".install/jkx/def/jk3_classic.def"
    for i, (x, y) in enumerate(ACADEMY_TICS, 1):
        assert f'"gfx/hud/force_tic_{i}.tga"' in converter
        if layout.exists():
            definition = layout.read_text(encoding="utf-8")
            assert f'"force_tic{i}" "{640+x} {368+y} 56 56"' in definition
            assert f'"pic_force_tic{i}" "jk3/classic/force_tic_{i}"' in definition


def evaluate(expr, reserve):
    if not isinstance(expr, dict):
        return expr
    if "state" in expr:
        return {"reserve": reserve, "glow": .62, "warning": True}[expr["state"]]
    operations = {"max": max, "min": min, "-": lambda x, y: x-y, "*": lambda x, y: x*y,
                  ">": lambda x, y: x > y, "select": lambda pred, yes, no: yes if pred else no}
    return operations[expr["op"]](*(evaluate(value, reserve) for value in expr["args"]))


def check(variant):
    doc = ui.Document("dial")
    group = force_gauge(doc, "power", variant, S("reserve"), glow=S("glow"), warning=S("warning"))
    outcast = variant.startswith("jk2")
    count = 14 if outcast else 4
    nodes = group["children"]
    assert len(nodes) == (28 if outcast else 4)
    assert len(doc.bindings) == count
    for n, binding in enumerate(doc.bindings):
        node = nodes[2*n + 1 if outcast else n]
        assert node["id"] == binding["node"] == f"power-tic{count-n}"
        props = node["properties"]
        if outcast:
            assert node["type"] == "vector" and nodes[2*n]["type"] == "vector"
            for command in node["paths"][0]["commands"][:-1]:
                x, y = command["points"][0]
                assert 0 <= x <= props["width"]["value"] and 0 <= y <= props["height"]["value"]
        else:
            assert props["image"]["value"] == f"q4-decl/jk3/classic/force_tic_{4-n}"
            assert props["width"]["value"] == props["height"]["value"] == u(56)
        for reserve in (-.1, 0, .125, .5, 1, 1.25):
            part = min(1, max(0, count * reserve - n))
            if outcast:
                light = (.62 if reserve > 1 else .75 * part) if variant == "jk2sp" else part
                assert evaluate(binding["value"], reserve) == light
            else:
                tint = [.62] * 3 if variant == "jk3sp" and reserve > 1 else [1, 0, 0]
                assert [evaluate(value, reserve) for value in binding["value"]] == tint + [part]


def indicators():
    import status_academy
    import status_campaign
    import status_outcast
    import status_vehicle

    def layout(module):
        page = module.document()
        return ({node["id"]: node for node in ui.walk_nodes(page["root"])},
                {binding["id"]: binding["value"] for binding in page["bindings"]})

    sp, campaign = layout(status_campaign)
    arena, academy = layout(status_academy)
    assert sp["charge"]["type"] == arena["battery"]["type"] == "vector"
    assert sp["charge"]["paths"] == arena["battery"]["paths"]
    assert campaign["charge.alpha"] == {"state": "chargeAlpha"}
    assert academy["battery.alpha"] == {"state": "batteryAlpha"}
    outcast, values = layout(status_outcast)
    assert outcast["lamp"]["type"] == outcast["bezel"]["type"] == "vector"
    assert values["lamp.show"]["args"][0] == {"state": "messageLit"}
    assert values["bezel.show"]["args"][0] == {"op": "!", "args": [{"state": "arena"}]}
    vehicle, values = layout(status_vehicle)
    assert vehicle["circle_base"]["type"] == vehicle["circle_base_frame"]["type"] == "vector"
    assert vehicle["atst_dam"]["type"] == "image"
    for key in ("circle_base", "circle_base_frame", "atst_dam"):
        assert values[key + ".show"]["args"][0] == {"op": "==", "args": [{"state": "page"}, "walker"]}


if __name__ == "__main__":
    sources()
    indicators()
    for title_mode in ("jk2sp", "jk2mp", "jk3sp", "jk3mp"):
        check(title_mode)
    print("JKX Force dial geometry, tint, partial fills and status indicators passed")
