# Copyright (C) 2026 JKX
"""Verify native Classic HUD outputs and the installed Academy menu bindings."""
import argparse
import json
from pathlib import Path
import re
import zipfile

ROOT = Path(__file__).resolve().parents[2]


def check_classic_widgets(layout, title, mode, fields):
    """Match retained slider tracks and list strips to the active PC layouts."""
    bindings = {binding["id"]: binding["value"] for binding in layout["bindings"]}
    nodes = {node["id"]: node["properties"] for page in layout["root"]["children"]
             for node in page.get("children", [])}

    def rect(node):
        props = nodes[node]
        return tuple(round(props[k]["value"] * dim / 100) for k, dim in
                     zip(("left", "top", "width", "height"), (640, 480, 640, 480)))

    prefix = title + mode + "-"
    if title == "jk2":
        for panel in (prefix + "box", prefix + "setup-panel", "rules-detail"):
            paths = next(item["children"][0]["paths"] for page in layout["root"]["children"]
                         for item in page.get("children", []) if item["id"] == panel)
            if len(paths) != 4 or any(path["blend"] != "additive" for path in paths):
                raise ValueError(f"{panel} obscures the frame behind the Outcast settings panel")
        if mode == "sp" and bindings["saber.tint"][0]["args"][1:] != [1, .8]:
            raise ValueError("Outcast pause and child menus lost their separate saber intensities")
    elif mode == "sp":
        for i in range(4):
            height, scale = bindings[f"jk3sp-pause-{i}.height"]["args"]
            if height["args"][1:] != [26, 24] or round(scale * 480) != 100:
                raise ValueError(f"Incorrect Academy setup toolbar glow {i}")
    else:
        for strip in ("left-strip", "right-strip"):
            if "display" in nodes[strip] or bindings[strip + ".image"] != {"state": "menu_side_text_b"}:
                raise ValueError("Academy Rules lost the background behind the scrolling text")
    sliders = {"sensitivity": "sensitivity", "joy_threshold": "threshold", "r_gamma": "setupBrightness",
               "r_ext_texture_filter_anisotropic": "setupAnisotropy", "s_volume": "setupEffects",
               "s_musicvolume": "setupMusic", "s_volumevoice": "setupVoice"}
    for key, kind in fields.items():
        if not key.endswith("_type") or kind != "slider":
            continue
        row = key[:-5]
        track = prefix + sliders[fields[row + "_command"].lower()] + "-slider"
        left, top, _, _ = map(int, fields[row + "_rect"].split())
        left += int(fields[row + "_textalignx"]) + 8
        top += 2 if mode == "sp" else 0
        if rect(track) != (left, top, 128 if mode == "sp" else 96, 16):
            raise ValueError(f"{track} differs from its input track")
        for node in (track, track + "thumb"):
            cover = bindings[node + "-cover.pulse"]["args"]
            light = bindings[node + "-light.pulse"]["args"]
            pulse = {"state": "focusPulse"}
            if (cover[1:] != [pulse, 0] or cover[0] != light[0]
                    or light[1:] != [{"op": "*", "args": [pulse, pulse]}, 0]):
                raise ValueError(f"{node} must pulse both colour and coverage")
    if mode == "sp":
        left, top, width, _ = map(int, fields["save2_rect"].split())
        y, height = (7, 16) if title == "jk2" else (3, 18)
        node = prefix + "storage-cursor"
        if rect(node) != (left + 3, top + y, width - 20, height):
            raise ValueError(f"Incorrect selected save strip in {node}")
        if bindings[node + ".top"]["args"][0]["args"][0] != top + y:
            raise ValueError(f"Scrolling changes the retail inset in {node}")


def check_rules(game, layout, title, source):
    body = source.split(f"entityDef {title}/hud/rules", 1)[1].split("}", 1)[0]
    fields = dict(re.findall(r'^"([^"]+)" "([^"]*)"', body, re.M))
    sizes = (4, 7, 15, 13, 6) if title == "jk2" else (5, 6, 15, 13, 9, 6)
    materials = (game / f"materials/{title}/controls.mtr").read_text(encoding="utf8")
    def stages(name):
        return materials.split(f"{title}/controls/{name}\n", 1)[1].split("\n}\n}\n", 1)[0]

    strip = stages("menu_top_mp")
    if ("blend GL_ONE, GL_ONE_MINUS_SRC_COLOR" not in strip
            or re.findall(r"scroll time \* ([-.0-9]+), 0", strip) != ["1", "-1", "1.7", "-1.7"]):
        raise ValueError(f"{title} missing arena strip animation")
    nodes = {node["id"]: node for page in layout["root"]["children"] for node in page.get("children", [])}
    if "image-blend" in nodes["arena-strip"]["properties"]:
        raise ValueError("Arena strip requires its own multi-stage blend")
    if title == "jk2":
        emblem = stages("menu4")
        if ("blend GL_ONE_MINUS_DST_ALPHA, GL_ONE" not in emblem or "menu5.jpg" not in emblem
                or "scale 0.5, 1\nscroll time * -0.15, 0" not in emblem):
            raise ValueError("Outcast emblem reflection missing")
    else:
        emblem = stages("jediacademy")
        if (emblem.count("jediacademy.tga") != 2 or "env_logo.jpg" not in emblem
                or "alpha 0.25\nscroll time * 0.03, time * 0.05" not in emblem):
            raise ValueError("Academy emblem reflection missing")
    for section, count in enumerate(sizes):
        prefix = f"page{section}_"
        if int(fields[prefix + "count"]) != count or not fields[prefix + "header_text"].startswith("#str_"):
            raise ValueError(f"{title} incomplete Rules section {section}")
        for i in range(count):
            key = prefix + str(i) + "_"
            if not fields[key + "text"].startswith("#str_"):
                raise ValueError(f"{title} missing Rules label {key}")
            if not section:
                continue
            if section == 5:
                moves = (11, 6, 6, 6, 9, 9)[i]
                if int(fields[key + "count"]) != moves:
                    raise ValueError(f"Incomplete Academy move group {i}")
                for j in range(moves):
                    for suffix in ("text", "desc"):
                        if not fields[f"{key}{j}_{suffix}"].startswith("#str_"):
                            raise ValueError(f"Missing Academy move {key}{j}")
                continue
            if not fields[key + "desc"].startswith("#str_") or int(fields[key + "height"]) <= 0:
                raise ValueError(f"{title} missing scroll region {key}")
            for icon in ("icon", "icon2"):
                if key + icon in fields and fields[key + icon] not in materials:
                    raise ValueError(f"{title} missing material {key}{icon}")
    if sorted(int(fields[f"page0_{i}_target"]) for i in range(sizes[0])) != list(range(1, len(sizes))):
        raise ValueError(f"Unreachable {title} Rules topic")
    bindings = {binding["id"]: binding["value"] for binding in layout["bindings"]}
    if bindings["rules-scrollbar_thumb.top"]["args"][0] != {"state": "ruleThumb"}:
        raise ValueError("Rules scroll position no longer follows the active description")


def check_driver_popup(layout, title, mode, fields):
    academy = title == "jk3"
    ingame = academy and mode == "sp"
    prefix = title + (mode if academy else "")
    warning = next(node for node in layout["root"]["children"] if node["id"] == prefix + "-warning")
    keys = ("background", "title_rect", "yes_rect", "no_rect")
    for item, key in zip(warning["children"], keys, strict=True):
        props = item["properties"]
        bounds = [round(props[k]["value"] * scale)
                  for k, scale in zip(("left", "top", "width", "height"), (6.4, 4.8, 6.4, 4.8))]
        if bounds != list(map(int, fields["vidwarn_" + key].split())):
            raise ValueError(f"{title}{mode} warning artwork misaligned with {key}")
    for part in ("title", "text1", "text2", "yes", "no"):
        if not fields[f"vidwarn_{part}_text"].startswith("#str_"):
            raise ValueError(f"{title}{mode} warning {part} lacks localization")
    for row in ("_onesc", *range(5)):
        if fields[f"setup{row}_defer"] != ("ingamevideowarningMenu" if ingame else "videowarningMenu"):
            raise ValueError(f"{title}{mode} wrong warning target for {row}")
    for key, expected_flag in {
        "vidwarn_no_reset": ingame, "vidwarn_no_runDeferred": not ingame,
        "vidwarn_onesc_runDeferred": mode == "mp", "setup3_playAfterDefer": ingame,
        "setup27_modified": False, "setup17_modified": True,
        **{f"setup_pause{i}_defer": title == "jk2" and mode == "sp" for i in (0, 1, 2, 4, 5)},
    }.items():
        if (fields.get(key, "0") != "0") != expected_flag:
            raise ValueError(f"{title}{mode} wrong action on {key}")
    if fields["setup50_focus"] != "61" or fields["setup61_focus"] != "50":
        raise ValueError(f"{title}{mode} weapon sway pair lost focus transfer")
    dialog = next(node for node in layout["root"]["children"] if node["id"] == title + "-driver")
    for item, name in zip(dialog["children"], ("driver_background", "driver_done_button"), strict=True):
        props = item["properties"]
        bounds = [round(props[key]["value"] * scale)
                  for key, scale in zip(("left", "top", "width", "height"), (6.4, 4.8, 6.4, 4.8))]
        if bounds != list(map(int, fields[name].split())):
            raise ValueError(f"{title}{mode} driver panel does not match {name}")
    if fields["driver_done_button"] != fields["driver_done_rect"] or not fields["driver_done_text"].startswith("#str_"):
        raise ValueError(f"{title}{mode} driver close target")
    if fields["driver_info_rect"] != ("110 123 430 280" if academy else "111 124 430 280"):
        raise ValueError(f"{title}{mode} GLINFO owner draw")
    if ("setup41_text" in fields) != (mode == "sp") or not fields["driver_open_text"].startswith("#str_"):
        raise ValueError(f"{title}{mode} misplaced driver launcher")
    button = f"sound/{title}/interface/button1"
    academy_sp = academy and mode == "sp"
    expected = {"driver_open_sound": button, "setup0_sound": "jk3/hud_select" if academy_sp else button,
                "driver_onesc": "sound/jk3/interface/esc" if academy_sp else button,
                "driver_onclose": None if academy_sp else button}
    for key, cue in expected.items():
        if fields.get(key) != cue:
            raise ValueError(f"{title}{mode} wrong cue on {key}")


def check_classic_lists():
    screens = {
        "settings": {"jk2-setup-packages-rows", "jk3-setup-packages-rows"},
        "loadgame": {"jk-list"},
        "createserver": {"host-maps"},
        "joingame": {"arena-servers", "info-list", "lookup-list", "lookup-details"},
    }
    for screen, expected in screens.items():
        data = (ROOT / f"content/jkx/guis/menu/{screen}.rui").read_bytes()
        page = json.loads(data[data.index(b"{"):])
        bindings = {binding["id"]: binding["value"] for binding in page["bindings"]}
        stack = [page["root"]]
        nodes = {}
        while stack:
            node = stack.pop()
            nodes[node["id"]] = node
            stack.extend(node.get("children", []))
        found = set()
        for name, node in nodes.items():
            control = node.get("control", {})
            if not control.get("fixedThumb"):
                continue
            viewport = control["viewport"]
            if viewport in found or nodes[viewport]["properties"]["overflow"]["value"] != "auto":
                raise ValueError(f"{name} needs an independent scroll viewport")
            found.add(viewport)
            if not control["lineButtons"] or not control["stepByRow"] or control["minimumThumb"] != 24:
                raise ValueError(f"{name} lost its feeder step or fixed grip")
            active, thumb, _ = bindings[f"{name}-grip.image"]["args"]
            academy, *art = thumb["args"]
            if art != [f"q4-decl/jk{title}/controls/scrollbar_thumb" for title in (3, 2)]:
                raise ValueError(f"Incorrect title art on {name}-grip")
            for part in ("up", "down", "rail"):
                for title, condition in ((3, academy), (2, {"op": "!", "args": [academy]})):
                    key = f"{name}-{part}-jk{title}"
                    paths = ["rail"] if part == "rail" else (["shade", "arrow"] if title == 2 else ["arrow"])
                    if (nodes[key]["type"] != "vector" or [p["id"] for p in nodes[key]["paths"]] != paths
                            or bindings[key + ".visible"]["args"][0] != {"op": "&&", "args": [active, condition]}):
                        raise ValueError(f"Incorrect title vector or visibility on {key}")
        if found != expected:
            raise ValueError(f"Unexpected Classic list bindings on {screen}: {found ^ expected}")


def check_siege_headings(panel, *headings):
    states = {b["id"]: b["value"] for b in panel["bindings"]}
    labels = {node["id"] for node in panel["root"]["children"] if node["type"] == "text"}
    for heading in ("objectives", *headings):
        key = heading + "-caption"
        if key not in labels or states.get(key + ".text") != {"state": heading}:
            raise ValueError(f"Missing retained Siege heading {heading}")


def check_arena_frames():
    check_classic_lists()
    data = (ROOT / "content/jkx/guis/menu/createserver.rui").read_bytes()
    page = json.loads(data[data.index(b"{"):])
    values = {binding["id"]: binding["value"] for binding in page["bindings"]}
    stack = [page["root"]]
    props = {}
    controls = {}
    while stack:
        node = stack.pop()
        props[node["id"]] = node.get("properties", {})
        if "control" in node:
            controls[node["id"]] = node["control"]
        if node["id"] == "quick-bots" and node["modal"] != {"initialFocus": "quick-bot1", "back": "quickBotsBack"}:
            raise ValueError("Academy Quick Bots must dismiss on Escape")
        stack.extend(node.get("children", []))
    if page["detail"] != {"state": "quickBots.detail", "none": -1}:
        raise ValueError("Quick Bots must follow the active pointer or keyboard subject")
    for index, target in enumerate(("quick-select", "quick-bot1", "quick-done")):
        source = values[f"quick-hint{index}.text"]
        if index == 0:
            if source["args"][2] != {"state": "create.draft.quickHint1"}:
                raise ValueError("Inline Academy seats must use the Quick Bots description")
            source = source["args"][1]
        if controls[target]["detail"] != index or source != {"state": f"create.draft.quickHint{index}"}:
            raise ValueError(f"Missing Academy description for {target}")
    for selector, verb, count in (("jk-bot-choice", "jkBot", "create.botCount"),
                                  ("host-mode", "jkHostMode", "create.jkModeCount"),
                                  ("solo-mode", "jkHostMode", "create.jkModeCount")):
        control = controls[selector]
        if (control["role"], control["action"], control["optionCount"]) != ("choice", verb, {"state": count}):
            raise ValueError(f"{selector} must use the live arena feeder")
    for slot in range(1, 17):
        target = f"quick-bot{slot}"
        event = f"jkBotPick{slot}"
        if (controls[target]["event"] != event or controls[f"host-slot{slot}"]["event"] != event or
                page["events"][event][0]["else"][0]["values"]["create.botValue"] != {"state": f"create.draft{slot}.index"} or
                controls[target]["detail"] != 1 or
                page["events"]["onRightClick::" + target] != [{"op": "call", "event": f"draft{slot}Prev"}] or
                values[target + ".enabled"] != {"state": f"create.draft{slot}.enabled"} or
                values[target + "-name.text"] != {"state": f"create.draft{slot}"}):
            raise ValueError(f"Academy Quick Bots slot {slot} does not share the live server roster")
        for key, expected, scale in (("left", 20 if slot <= 8 else 220, 440), ("top", 55+(slot-1)%8*20, 380),
                                     ("width", 196, 440), ("height", 20, 380)):
            if abs(props[target][key]["value"] - 100*expected/scale) > .002:
                raise ValueError(f"Incorrect Academy Quick Bots {target} {key}")
        if any(props[target + part]["top"]["value"] != -20 for part in ("-name", "-number")):
            raise ValueError("Quick Bots must offset both the number and the bot name by four units")
        # 10. through 16. were ellipsized to the same prefix at 720p.
        for prefix, suffix, scale in (("host-slot", "-prompt", 1.5), ("quick-bot", "-name", 100/196)):
            number = props[f"{prefix}{slot}-number"]["width"]["value"] / scale
            name = props[f"{prefix}{slot}{suffix}"]
            start = name["left"]["value"] / scale
            if number < 29.99 or start < number - .01 or start + name["width"]["value"] / scale > 196.01:
                raise ValueError(f"{prefix}{slot} must fit a two-digit number and a separate player name")
    if any(key.startswith(("quick-outside-", "advanced-outside-", "outcast-outside-")) for key in controls):
        raise ValueError("Retail host popups suppress outside-click dismissal")
    if page["events"]["quickBotsBack"] != [{"op": "action", "action": "createQuickEscape"},
                                            {"op": "call", "event": "quickBotsHide"}]:
        raise ValueError("Quick Bots Escape must play the escape cue and close once")
    for dimension, expected in (("width", [210, 190]), ("height", [158, 141])):
        if values["arena-preview." + dimension]["args"][1]["args"][1:] != expected:
            raise ValueError(f"Incorrect retail preview {dimension}")
    if values["arena-preview-shot.image"]["args"] != [{"state": "create.draft"}, {"state": "create.shot"}, ""]:
        raise ValueError("Arena levelshot must be confined to the JK preview")
    unit = props["arena-window-ja"]["width"]["value"] / 429
    for node, w, h in (("arena-window-ja", 429, 192), ("arena-window-jo", 200, 370)):
        for dim, expected in (("width", w), ("height", h)):
            if abs(props[node][dim]["value"] - expected*unit) > .002:
                raise ValueError(f"{node} {dim} changed")
    for slot in range(1, 18):
        row = props[f"arena-{slot}"]
        prefix = props[f"arena-{slot}-next"]["left"]["value"]
        if abs(prefix - (10 if slot == 17 else 20)*unit) > .002:
            raise ValueError(f"Incorrect arena ownerdraw offset for row {slot}")
        if slot == 17:
            _, academy, outcast = values["arena-17-next.baseline"]["args"]
            if abs(academy - 2*unit) > .002 or abs(outcast + 4*unit) > .002:
                raise ValueError("Difficulty text placement must follow the selected arena title")
        if slot <= 16:
            if any(controls[f"arena-{slot}-{side}"]["detail"] != 3 for side in ("prev", "next")):
                raise ValueError("Missing inline Academy seat description")
            if values[f"arena-{slot}-prev.number"] != {"state": f"create.draft{slot}.number"}:
                raise ValueError("Slot numbers must stay separate from the dimmed name")
            for channel in values[f"arena-{slot}.ink"][:3]:
                opened, base, dim = channel["args"]
                if opened["args"] != [{"state": "create.maxplayers"}, slot] or dim["args"][1:] != [base * .5, base * .2]:
                    raise ValueError(f"Incorrect closed-slot color for row {slot}")
        for side in ("prev", "next"):
            target = f"arena-{slot}-{side}"
            if page["events"]["onRightClick::" + target] != [{"op": "call", "event": f"draft{slot}Prev"}]:
                raise ValueError(f"Secondary click must reverse {target}")
            wash = target + "-wash"
            frame = props[wash]
            start = props[target]["left"]["value"]
            if (frame["width"] != row["width"] or frame["height"] != row["height"]
                    or frame["image-fit"]["value"] != "fill" or frame["left"]["value"] != -start):
                raise ValueError(f"{wash} does not cover its full row")
            art = values[wash + ".image"]
            if slot == 17:
                _, academy, outcast = values[wash + ".left"]["args"]
                if abs(outcast + start) > .001 or abs(academy + start + row["width"]["value"] / 7) > .002:
                    raise ValueError("Incorrect skill highlight offset")
                if art["args"][2] != "q4-decl/jk2/controls/menu_blendbox3":
                    raise ValueError("Missing mirrored skill backing")
                art = art["args"][1]
            if art != {"state": "create.draft.art"}:
                raise ValueError(f"Incorrect frame shader on {wash}")


def check_controls(game):
    score = (game / "sound/jk2_menu_music.sndshd").read_text().split()
    explore = "sound/jk2/music/cairn_bay/impbasee_explore.wav"
    if score != ["jkx/jk2/music/main", "{", "global", "no_occlusion", "soundClass", "3", "looping", explore, "}"]:
        raise ValueError("Unexpected Classic Outcast main menu score")
    with (game / explore).open("rb") as stream:
        header = stream.read(12)
        if header[:4] != b"RIFF" or header[8:] != b"WAVE" or not stream.read(1):
            raise ValueError("Outcast menu music requires the converted Cairn Bay sample")
    check_arena_frames()
    if "jk3/controls/unknownmap_mp" not in (game / "materials/jk3/controls.mtr").read_text():
        raise ValueError("Missing Academy multiplayer connection background")
    document = "guis/hud/classic_controls.rui"
    with zipfile.ZipFile(game / "jkx.pk4") as package:
        for screen in ("connect", "settings", "loadgame", "createserver", "joingame"):
            member = f"guis/menu/{screen}.rui"
            if package.read(member) != (ROOT / "content/jkx" / member).read_bytes():
                raise ValueError(f"Stale Classic menu {member}")
        if package.read(document) != (ROOT / "content/jkx" / document).read_bytes():
            raise ValueError("Stale Classic controls document")
        controls = json.loads(package.read(document)[package.read(document).index(b"{"):])
        panels = {"menu_blendbox", "menu_buttonback", "menu_blendbox2"}
        found = set()
        stack = [controls["root"]]
        props = {}
        while stack:
            node = stack.pop()
            props[node["id"]] = node["properties"]
            stack.extend(node.get("children", []))
        for binding in controls["bindings"]:
            value = binding["value"]
            if binding["id"].endswith(".image") and isinstance(value, dict) and value.get("state") in panels:
                if "image-blend" in props[binding["id"].removesuffix(".image")]:
                    raise ValueError(f"Second blend wrapper on {binding['id']}")
                found.add(value["state"])
        if found != panels:
            raise ValueError("Missing animated Classic control panels")
        for title in ("jk2", "jk3"):
            for panel in panels:
                path = "controls" if panel == "menu_blendbox2" else "hud_text"
                materials = (game / f"materials/{title}/{path}.mtr").read_text(encoding="utf8")
                prefix = "controls" if path == "controls" else "hud/player"
                body = materials.partition(f"{title}/{prefix}/{panel}\n")[2].split("\n}\n}\n", 1)[0]
                if body.count("scroll time *") != 4 or body.count("blend gl_dst_color, gl_one") != 4:
                    raise ValueError(f"Missing static layers on {title}/{panel}")
        name = "guis/hud/force_allocation.rui"
        data = package.read(name)
        if data != (ROOT / "content/jkx" / name).read_bytes():
            raise ValueError("Stale Force allocation page")
        force = json.loads(data[data.index(b"{"):])
        nodes = {node["id"]: node["properties"] for node in force["root"]["children"]}
        states = {b["id"]: b["value"] for b in force["bindings"]}
        if sum(key.startswith("rank_") for key in nodes) != 39:
            raise ValueError("Both multiplayer clients must share one Force rank grid")
        for role in ("title", "side", "points", "fieldValue", "caret", "apply", "cancel",
                     *(f"power{i}" for i in range(13)), *(f"preset{i}" for i in range(6))):
            if states.get(f"campaign-{role}.text") != {"state": f"label.{role}.text"}:
                raise ValueError(f"Missing retained Force allocation label {role}")
        size = 16
        for row, y in enumerate((170, 187, 204, 221, 238, 263, 280, 297, 314, 331, 356, 373, 390)):
            for step in range(3):
                key = f"rank_{row}_{step}"
                props = nodes[key]
                if (round(props["top"]["value"] * 4.8) != y or round(props["height"]["value"] * 4.8) != size
                        or key + ".image" in states
                        or states[key + ".cost"] != {"state": key + "_cost"}
                        or states[key + ".tint"] != {"state": key + "_tint"}
                        or states[key + "-disc.show"]["args"][0] != {"state": key + "_filled"}
                        or states[key + ".show"]["args"][0] != {"state": key}):
                    raise ValueError(f"Incorrect Force rank cell {key}")
        for key in ("fcflist", "fcf-top", "fcf-thumb", "fcf-selected", "templatesavebutton"):
            if key not in nodes or key + ".show" not in states:
                raise ValueError(f"Missing Force template control {key}")
        for edge in ("top", "bottom", "left", "right"):
            if states["fcf-" + edge + ".tint"][0]["args"] != [{"state": "templateHover"}, 1, .5]:
                raise ValueError("Missing Force template hover border")
        if (round(nodes["fcflist"]["height"]["value"] * 4.8) != 110
                or round(nodes["fcf-selected"]["height"]["value"] * 4.8) != 17
                or states["templatesavebutton.image"] != states["applyjoinbutton.image"]):
            raise ValueError("Incorrect Force template row or save highlight")
        def panel(leaf):
            return {"op": "select", "args": [{"state": "academy"}, "q4-decl/jk3/hud/player/" + leaf,
                                              "q4-decl/jk2/hud/player/" + leaf]}

        if (states["applyjoinbutton.image"] != panel("menu_buttonback")
                or states["playerconfigtitle.image"] != panel("menu_blendbox")):
            raise ValueError("Missing animated Force panel material")
        for key in ("academySide", "outcastSide"):
            if states[key + ".image"]["args"] != [{"state": "darkSide"}, panel("menu_blendboxr"), panel("menu_blendbox")]:
                raise ValueError("Force alignment must select the matching animated material")
        for name in ("guis/hud/classic_cursor.rui", "guis/hud/mission_failed.rui"):
            if package.read(name) != (ROOT / "content/jkx" / name).read_bytes():
                raise ValueError(f"Stale retained overlay {name}")
        data = package.read("guis/hud/classic_cursor.rui")
        layers = json.loads(data[data.index(b"{"):])["root"]["children"]
        if [layer["id"] for layer in layers] != ["stage0", "stage1", "stage2"]:
            raise ValueError("Cursor must paint its base before both shader waves")
        for index, layer in enumerate(layers):
            props = layer["properties"]
            if index and props["image-blend"]["value"] != "additive":
                raise ValueError("Cursor glow requires additive blending")
            for title in ("jk2", "jk3") if index < 2 else ("jk2",):
                asset = f"textures/{title}/gfx/menus/cursor{index + 1}." + ("jpg" if index else "tga")
                if asset.encode() not in data:
                    raise ValueError(f"Missing retail cursor layer {asset}")
        name = "guis/hud/arena_network.rui"
        data = package.read(name)
        if data != (ROOT / "content/jkx" / name).read_bytes():
            raise ValueError("Stale Classic network overlay")
        network = json.loads(data[data.index(b"{"):])
        states = {b["id"]: b["value"] for b in network["bindings"]}
        for node, (key, top) in zip(network["root"]["children"], (("lag", 336), ("net", 432)), strict=True):
            props = node["properties"]
            rect = tuple(round(props[k]["value"] * dim / 100) for k, dim in
                         zip(("left", "top", "width", "height"), (640, 480, 640, 480)))
            if (node["id"] != key or rect != (592, top, 48, 48)
                    or states[key + ".show"]["args"][0] != {"state": key}
                    or states[key + ".image"] != {"state": key + "Image"}):
                raise ValueError(f"Incorrect Classic network overlay or shared visibility on {key}")
        name = "guis/hud/arena_popup.rui"
        data = package.read(name)
        if data != (ROOT / "content/jkx" / name).read_bytes():
            raise ValueError("Stale Classic arena popup")
        popup = json.loads(data[data.index(b"{"):])
        states = {b["id"]: b["value"] for b in popup["bindings"]}
        art, labels = popup["root"]["children"][:4], popup["root"]["children"][4:]
        roles = {"voice": ["voiceHeading", "voiceCategory", *(f"voiceCommand{i}" for i in range(6)), "voiceCancel"],
                 "bot": ["nameLabel", "botName", "teamLabel", "botTeam", "skillLabel", "botSkill", "botAccept"]}
        for group, (mode, entries) in zip(labels, roles.items(), strict=True):
            if group["id"] != mode + "-labels" or states[group["id"] + ".show"]["args"][0] != {"state": mode}:
                raise ValueError(f"{mode} popup retained captions can leak into the other page")
            captions = [child["id"] for child in group["children"] if child["id"].endswith("-caption")]
            if captions != [entry + "-caption" for entry in entries] or any(
                    states[key + "-caption.text"] != {"state": key} for key in entries):
                raise ValueError(f"Incomplete {mode} popup labels")
        for node, expected in zip(art, ((106, 41, 240, 128), (126, 135, 200, 30),
                                        (10, 100, 180, 260), (10, 105, 180, 26)), strict=True):
            props = node["properties"]
            key = node["id"]
            rect = tuple(round(props[k]["value"] * dim / 100) for k, dim in
                         zip(("left", "top", "width", "height"), (640, 480, 640, 480)))
            visible = "voice" if key == "voiceTitle" else key
            if rect != expected or states[key + ".show"]["args"][0] != {"state": visible}:
                raise ValueError(f"Incorrect arena popup rectangle or visibility on {key}")
            if key == "voiceTitle" and (props["image"]["value"] != "q4-decl/jk3/hud/player/menu_blendbox"
                                        or states["voiceTitle.height"]["args"][0] != {"state": "voiceGroup"}):
                raise ValueError("Missing voice group title expansion")
            if key == "okButton" and states[key + ".image"] != panel("menu_buttonback"):
                raise ValueError("Add bot lost its OK highlight")
        name = "guis/hud/mission_loadout.rui"
        data = package.read(name)
        if data != (ROOT / "content/jkx" / name).read_bytes():
            raise ValueError("Stale Academy loadout")
        loadout = json.loads(data[data.index(b"{"):])
        states = {b["id"]: b["value"] for b in loadout["bindings"]}
        for suffix in ("", "2"):
            for part in ("upArrow", "scrollTrack", "downArrow", "scrollThumb"):
                key = part + suffix
                if states[key + ".show"]["args"][0] != {"state": key + "_visible"}:
                    raise ValueError("Academy Force scrollbars share visibility")
                if key + "_y" not in str(states[key + ".top"]):
                    raise ValueError("Academy Force scrollbars share positions")
        page = "guis/hud/classic_briefing.rui"
        data = package.read(page)
        if data != (ROOT / "content/jkx" / page).read_bytes():
            raise ValueError("Stale team briefing")
        panel = json.loads(data[data.index(b"{"):])
        check_siege_headings(panel, "briefTitle0", "briefTitle1")
        states = {b["id"]: b["value"] for b in panel["bindings"]}
        for i in range(2):
            for prop, axis, offset in (("left", "X", 15), ("top", "Y", 40)):
                origin = states[f"pin{i}.{prop}"]["args"][0]
                if origin != {"op": "+", "args": [{"state": f"pin{i}{axis}"}, offset]}:
                    raise ValueError("Briefing marker lost the parent menu offset")
            for row in range(5):
                key = f"brief{i}_{row}"
                if states[key + "-caption.text"] != {"state": key}:
                    raise ValueError("Primary and secondary Siege briefing lines must remain independent")
        parts = {node["id"]: node["properties"] for node in panel["root"]["children"]}
        for number in range(1, 8):
            left = parts[f"secondary{number}-border"]["left"]["value"]
            if round(left * 6.4) != 230 + (number - 1) * 29:
                raise ValueError("Siege briefing lost retail objective numbering")
        page = "guis/hud/classic_objectives.rui"
        data = package.read(page)
        if data != (ROOT / "content/jkx" / page).read_bytes():
            raise ValueError("Stale Siege objectives panel")
        panel = json.loads(data[data.index(b"{"):])
        check_siege_headings(panel, "goalTitle")
        parts = {node["id"]: node["properties"] for node in panel["root"]["children"]}
        if "joinateam" in parts or "description-bar" in parts:
            raise ValueError("Class controls leaked into the objectives panel")
        states = {b["id"]: b["value"] for b in panel["bindings"]}
        for i in range(1, 9):
            if states[f"pin{i}.left"]["args"][0] != {"state": f"pin{i}X"}:
                raise ValueError("Siege objective map inherited the briefing origin")
            for team in (1, 2):
                prefix = f"team{team}_obj{i}_"
                if (states[prefix + "cross.show"]["args"][0] != {"state": prefix + "done"}
                        or states[prefix + "label-caption.text"] != {"state": prefix + "label"}):
                    raise ValueError(f"Incorrect Siege objective completion or label for {prefix}")
        for key, expected_rect in (("objectivetitle", (7, 7, 308, 20)), ("mappic", (70, 46, 180, 320)),
                                   ("obj_minidesc", (7, 378, 308, 20))):
            bounds = tuple(round(parts[key][k]["value"] * scale) for k, scale in
                           (("left", 6.4), ("top", 4.8), ("width", 6.4), ("height", 4.8)))
            if bounds != expected_rect:
                raise ValueError(f"Incorrect Siege objective rectangle for {key}")
        siege = "guis/hud/classic_siege.rui"
        data = package.read(siege)
        if data != (ROOT / "content/jkx" / siege).read_bytes():
            raise ValueError("Stale Siege menu")
        doc = json.loads(data[data.index(b"{"):])
        check_siege_headings(doc, "goalTitle", "classTitle", "joinTitle")
        bindings = {item["id"]: item["value"]["args"][0] for item in doc["bindings"]
                    if item["id"] in {"thumb.top", "description-bar.show"}}
        if bindings != {"thumb.top": {"state": "thumb"}, "description-bar.show": {"state": "description"}}:
            raise ValueError("Siege class description lost its scrollbar bindings")
        nodes = {item["id"]: item for item in doc["root"]["children"]}
        values = {item["id"]: item["value"] for item in doc["bindings"]}
        for field, count in (("description", 6), ("rank", 9), ("stat", 3), ("class", 6), ("count", 6)):
            for i in range(count):
                key = field + str(i)
                if values[key + "-caption.text"] != {"state": key}:
                    raise ValueError(f"Incorrect Siege class text binding for {key}")
        for row, (x, y, columns) in enumerate(((329, 249, 4), (482, 249, 4), (323, 302, 9))):
            feed = f"feed{row}"
            if values[feed + ".thumb"]["args"][0] != {"state": feed + "_thumb"}:
                raise ValueError("Siege feeder lost independent horizontal scrolling")
            for part in ("left", "track", "right"):
                key = f"{feed}-{part}"
                if (values[key + ".show"]["args"][0] != {"state": feed + "_bar"}
                        or nodes[key]["children"][0]["type"] != "vector"):
                    raise ValueError(f"Incorrect Siege feeder scrollbar {key}")
            for column in range(columns):
                key = f"{feed}_{column}"
                props = nodes[key]["properties"]
                rect = tuple(round(props[k]["value"] * scale) for k, scale in
                             (("left", 6.4), ("top", 4.8), ("width", 6.4), ("height", 4.8)))
                if (rect != (x + 34 * column, y, 32, 32) or values[key + ".image"] != {"state": key}
                        or values[key + "-border.show"]["args"][0] != {"state": key + "_selected"}):
                    raise ValueError(f"Incorrect Siege feeder cell {key}")
        bar = nodes["description-bar"]
        for item, y in zip(bar["children"], (357, 372, 424, 373), strict=True):
            props = item["properties"]
            if (round(props["left"]["value"] * 6.4), round(props["top"]["value"] * 4.8)) != (610, y):
                raise ValueError("Siege scrollbar no longer fits the JK3 description viewport")
    data = (ROOT / "content/jkx" / document).read_bytes()
    layout = json.loads(data[data.index(b"{"):])
    for lang in (ROOT / "content/jkx/strings").glob("*_jkx.lang"):
        entries = re.findall(r'"#str_989925"\s+"([^"]+)"', lang.read_text(encoding="utf-8"))
        if len(entries) != 1 or sorted(re.findall(r"\{.\}", entries[0])) != ["{c}", "{d}", "{s}"]:
            raise ValueError(f"Missing driver pixel format fields in {lang}")
    actions = "forward back left right speed moveleft moveright strafe moveup movedown".split()
    for title in ("jk2", "jk3"):
        source = (game / f"def/{title}/controls.def").read_text(encoding="utf8")
        check_rules(game, layout, title, source)
        for mode in ("sp", "mp"):
            body = source.split(f"entityDef {title}/hud/controls_{mode}", 1)[1].split("}", 1)[0]
            fields = dict(re.findall(r'^"([^"]+)" "([^"]*)"', body, re.M))
            # Every occupied text slot must have a retained node. Listboxes
            # bind by visible row rather than by their parent itemDef.
            roles = {f"setup{i}Value" for i in range(66) if fields.get(f"setup{i}_type") == "multi"}
            roles.update(f"pause{i}" for i in range(6 if mode == "sp" else 12 if title == "jk3" else 9))
            roles.update(f"quit{i}" for i in range(int(fields["quit_count"])))
            if mode == "mp":
                for prefix in ("about", "join", "vote", "callvote"):
                    roles.update(f"{prefix}{i}" for i in range(int(fields[prefix + "_count"]))
                                 if prefix != "callvote" or i not in (10, 13))
                roles.update(("proposal6", "ruleLine15", "ruleItem14", "tab2", "extension43"))
            missing = sorted(role for role in roles if f"label.{role}.text" not in layout["state"])
            if missing or len(layout["state"]) > 4096:
                raise ValueError(f"{title}{mode} controls state count {len(layout['state'])}, missing {missing}")
            click = f"sound/{title}/interface/button1"
            academy_sp = title == "jk3" and mode == "sp"
            expected = {"controls_onesc": "sound/jk3/interface/esc" if academy_sp else click,
                        "movement_sound": "jk3/hud_select" if academy_sp else click, "row0_sound": click}
            if mode == "sp":
                expected["controls_pause4_sound"] = "sound/jk3/weapons/saber/saberoff" if academy_sp else click
                for button in (0, 1, 3, 4):
                    show = f"{title}sp-pause-shortcut-{button}.show"
                    if not any(b["id"] == show and b["value"]["args"][0] ==
                               {"op": "==", "args": [{"state": "controlToolbar"}, button]}
                               for b in layout["bindings"]):
                        raise ValueError(f"Missing {title} campaign toolbar shortcut {button}")
            for event, shader in expected.items():
                if fields.get(event) != shader:
                    raise ValueError(f"Unexpected {title}{mode} {event} cue")
            controls = {key[:-6]: value for key, value in fields.items()
                        if key.endswith("_strip") and not key.startswith("setup")
                        and not re.fullmatch(r"join\d+_strip", key)}
            if len(controls) != {"jk2sp": 73, "jk2mp": 77, "jk3sp": 62, "jk3mp": 80}[title + mode]:
                raise ValueError(f"{title}{mode} Controls rollover count")
            for name, target in controls.items():
                rect = fields["rollover_" + target].split()
                if len(rect) != 4 or min(map(float, rect[2:])) <= 0 or int(fields[name + "_order"]) < 0:
                    raise ValueError(f"{title}{mode} invalid rollover for {name}")
            if title + mode == "jk3sp" and fields["movement_glow"] != "80 185 170 24":
                raise ValueError("Academy Controls side tab placement")
            check_classic_widgets(layout, title, mode, fields)
            check_driver_popup(layout, title, mode, fields)
            if int(fields["count"]) != len(actions) or not fields["status_text"] or not fields["join_text"]:
                raise ValueError(f"Incomplete {title}{mode} movement layout")
            for key in ("yes", "no", "autoswitch0", "autoswitch1", "autoswitch2", "joy", "other"):
                if not fields[key + "_text"]:
                    raise ValueError(f"Missing {title}{mode} {key} label")
            strips = {key: value for key, value in fields.items() if key.startswith("setup") and key.endswith("_strip")}
            expected_strips = {"jk2sp": 35, "jk2mp": 34, "jk3sp": 27, "jk3mp": 34}
            if (len(strips) != expected_strips[title + mode]
                    or any("setup_" + target not in fields for target in strips.values())
                    or strips["setup44_strip"] != ("highlight2" if title + mode == "jk2mp" else "highlight1")):
                raise ValueError(f"{title}{mode} Setup mouseEnter strip target")
            for key in ("outofboundsclick", "setup_outofboundsclick"):
                if (fields.get(key) == "1") != (mode == "mp"):
                    raise ValueError(f"{title}{mode} {key}")
            if title + mode == "jk3sp" and (fields["setup64_feeder"] != "9" or not fields["setup63_defer"]
                                         or not fields["setup65_text"]):
                raise ValueError("Incomplete Academy in-game Mods page")
            if int(fields["setup_count"]) != (66 if title + mode == "jk3sp" else 63) or "setup30_text2" not in fields:
                raise ValueError(f"Incomplete {title}{mode} Setup confirmation")
            for row, command in ((6, "s_volume"), (7, "s_musicvolume"), (19, "ui_r_mode"),
                                 (23, "ui_r_picmip"), (25, "ui_r_texturemode")):
                if fields[f"setup{row}_command"].lower() != command.lower():
                    raise ValueError(f"Incorrect {title}{mode} Setup option {row}")
            modes = [int(fields[f"setup19_choice{i}_value"]) for i in range(int(fields["setup19_count"]))]
            expected = [3, 4, 5, 6, 7, 8, 9, 10] if title == "jk2" else [3, 4, 6, 7, 8, 9, 10, 12]
            if modes != expected or ("setup8_text" in fields) != (title != "jk2" or mode != "mp"):
                raise ValueError(f"Incorrect {title}{mode} Setup choices")
            if (fields["setup36_command"].lower() != "r_gamma"
                    or fields["setup40_type"] != ("multi" if title == "jk2" else "slider")
                    or fields["setup50_command"].lower() != "ui_disableweaponsway"
                    or fields.get("setup51_feeder") != (("23" if mode == "sp" else "40") if title == "jk3" else None)
                    or ("setup55_text" in fields) != (title == "jk3")
                    or ("setup58_text" in fields) != (mode == "mp")
                    or ("setup47_text" in fields) != (title == "jk2" and mode == "sp")):
                raise ValueError(f"Incorrect {title}{mode} secondary settings")
            if mode == "sp" and [fields[f"setup53_choice{i}_value"] for i in range(2)] != ["0", "2"]:
                raise ValueError(f"Incorrect {title} subtitle choices")
            count = 6 if mode == "sp" else 9 if title == "jk2" else 12
            if int(fields["pause_count"]) != count:
                raise ValueError(f"Incomplete {title}{mode} pause menu")
            for row in range(count):
                key = f"pause{row}"
                x, y, w, h = map(float, fields[key + "_rect"].split())
                bx, by, bw, bh = map(float, fields[key + "_button"].split())
                if (not fields[key + "_text"] or not 0 <= x < x + w <= 640 or not 0 <= y < y + h <= 480
                        or not bx <= x + w / 2 <= bx + bw or not by <= y + h / 2 <= by + bh):
                    raise ValueError(f"Check {title}{mode} pause row {row}")
            quit_count = 9 if mode == "sp" else 12
            if int(fields["quit_count"]) != quit_count:
                raise ValueError(f"Incomplete {title}{mode} exit menu")
            left, top, width, height = map(float, fields["quit_rect"].split())
            for row in range(quit_count):
                key = f"quit{row}"
                x, y, w, h = map(float, fields[key + "_rect"].split())
                if (not fields[key + "_text"] or not left <= x < x + w <= left + width
                        or not top <= y < y + h <= top + height):
                    raise ValueError(f"Check {title}{mode} exit row {row}")
                if mode == "mp" and (x, y, w, h) != (left + 2, top + 5 + 30 * (row % 3), width - 4, 30):
                    raise ValueError(f"Check {title} Leave confirmation {row}")
            if mode == "mp":
                academy = title == "jk3"
                if fields["about_count"] != "11" or fields["vote_count"] != "2":
                    raise ValueError(f"Incomplete {title} About or Vote page")
                if fields["join_rect"] != "55 40 128 128" or fields["join_background"] != fields["join_rect"]:
                    raise ValueError(f"Check {title} Join backdrop")
                team_mask = 960 if academy else 480
                normal = team_mask | (16 if academy else 0)
                rows = [(0, "team free", team_mask, 0), (1, "team red", team_mask, 0), (2, "team blue", team_mask, 0)]
                if academy:
                    rows += [(1, "duelteam single", 16, 0), (2, "duelteam double", 16, 0)]
                rows += [(3, "team s", team_mask, 0), (1, "team free", 0, normal), (2, "team s", 0, normal)]
                join_strips = {key for key in fields if re.fullmatch(r"join\d+_strip", key)}
                if (int(fields["join_count"]) != len(rows) or
                        join_strips != {f"join{i}_strip" for i in range(len(rows))}):
                    raise ValueError(f"Incomplete {title} Join")
                for i, (strip, command, show, hide) in enumerate(rows):
                    item = f"join{i}"
                    rect = f"57 {44+30*strip} 124 30"
                    if (not fields[item+"_text"] or fields[item+"_rect"] != rect or fields[f"join{strip}_button"] != rect
                            or int(fields[item+"_strip"]) != strip or fields[item+"_command"] != command
                            or int(fields[item+"_showcvar"]) != show or int(fields[item+"_hidecvar"]) != hide
                            or fields[item+"_sound"] != f"sound/{title}/interface/button1"):
                        raise ValueError(f"Check {title} Join row {i}")
                if fields["about_background"] != ("11 41 500 240" if academy else "11 41 320 240"):
                    raise ValueError(f"Check {title} About backing")
                types = {int(m[1]) for key in fields if (m := re.fullmatch(r"about_type(\d)_text", key))}
                if types != set(range(10 if academy else 9)) - ({5} if academy else set()):
                    raise ValueError(f"Check {title} game type values")
                masks = ((926, 768, 24) if academy else (448, 448, 8))
                if tuple(int(fields[k]) for k in ("about6_hidecvar", "about7_showcvar", "about8_showcvar")) != masks:
                    raise ValueError(f"Check {title} mode-dependent limits")
                for i in range(11):
                    if not fields[f"about{i}_text"] or not fields[f"about{i}_cvar"]:
                        raise ValueError(f"Check {title} About field {i}")
                for i in range(2):
                    rect = f"433 {45 + i * 30} 76 30"
                    if (not fields[f"vote{i}_text"] or fields[f"vote{i}_button"] != rect
                            or fields[f"vote{i}_rect"] != rect):
                        raise ValueError(f"Check {title} Vote button {i}")
                if (fields["callvote_count"] != "16" or fields["callvote7_ownerdraw"] != "UI_NETGAMETYPE"
                        or fields["callvote9_ownerdraw"] != "UI_ALLMAPS_SELECTION"):
                    raise ValueError(f"Check {title} Call Vote selectors")
                for i in range(16):
                    key = f"callvote{i}"
                    if i in (10, 13):
                        feeder = "FEEDER_ALLMAPS" if i == 10 else "FEEDER_PLAYER_LIST"
                        rect = "392 97 230 108" if academy else "392 85 230 120"
                        if (fields[key + "_feeder"] != feeder or fields[key + "_rect"] != rect
                                or fields[key + "_elementheight"] != "15"):
                            raise ValueError(f"Check {title} {feeder}")
                    elif not fields[key + "_text"]:
                        raise ValueError(f"Check {title} Call Vote caption {i}")
                    if i in (8, 11, 14) and fields[key + "_button"] != (
                            "411 227 80 30" if academy else "541 211 80 30"):
                        raise ValueError(f"Check {title} Call Vote confirmation {i}")
                materials = (game / f"materials/{title}/controls.mtr").read_text()
                if f"{title}/controls/scrollbar_thumb\n" not in materials:
                    raise ValueError(f"Missing {title} scrollbar thumb")
            elif any(key in fields for key in ("about_count", "join_count", "vote_count", "callvote_count")):
                raise ValueError("Arena popups exported in campaign controls")
            if mode == "sp":
                academy = title == "jk3"
                for prefix in ("save", "load"):
                    rows = 9 if academy else 6 if prefix == "save" else 7
                    if int(fields[prefix + "_count"]) != rows:
                        raise ValueError(f"Incomplete {title} {prefix} page")
                    for i in range(rows):
                        if (i == 1 and academy and prefix == "load" or i == 6 and prefix == "save"
                                or i == 7 and prefix == "load"):
                            continue
                        slot = prefix + str(i)
                        if i not in (2, 3) and not fields[slot + "_text"]:
                            raise ValueError(f"Missing {title} {slot} text")
                        if i in (4, 5, 6, 8) and not fields[slot + "_button"]:
                            raise ValueError(f"Missing {title} {slot} focus art")
                    rect = "41 201 360 190" if academy else "146 191 285 230"
                    if (fields[prefix + "2_rect"] != rect or fields[prefix + "2_elementheight"] != "16"
                            or fields[prefix + "2_feeder"] != "FEEDER_SAVEGAMES"
                            or fields[prefix + "2_column0"] != ("2 55 150" if academy else "2 35 150")
                            or fields[prefix + "2_column1"] != ("155 0 200" if academy else "155 25 100")
                            or fields[prefix + "3_ownerdraw"] != "236" or fields["save1_maxchars"] != "60"):
                        raise ValueError(f"Check {title} {prefix} list and preview")
                materials = (game / f"materials/{title}/controls.mtr").read_text()
                if any(f"{title}/controls/{name}" not in materials for name in (
                        "unknownmap", "menu_blendbox2", "levelshots/" + ("yavin1b" if academy else "kejim_post"))):
                    raise ValueError(f"Missing {title} save browser materials")
            elif "save_count" in fields or "load_count" in fields:
                raise ValueError("Campaign storage exported in arena controls")
            joy = ["cl_freelook", "sensitivity", "ui_mousePitch", "m_filter", "in_joystick",
                   "joy_threshold", "joy_xbutton", "joy_ybutton"]
            if mode == "sp" and title == "jk3":
                joy = ["ui_mousePitch", "m_filter", "sensitivity", "in_joystick", "joy_xbutton", "joy_ybutton",
                       "joy_threshold", "use_ff"]
            elif mode == "sp" and int(fields["joy_count"]) == 9:
                joy.insert(4, "use_ff")
            for prefix, rows in (("joy", joy), ("prefs", ["cl_run", "cg_autoswitch"])):
                if int(fields[prefix + "_count"]) != len(rows):
                    raise ValueError(f"Check {title}{mode} {prefix} count")
                for i, command in enumerate(rows):
                    item = f"{prefix}{i}"
                    limits = {"sensitivity": (5, 2, 30), "joy_threshold": (.15, .05, .75)}
                    kind = "slider" if command in limits else "multi" if command == "cg_autoswitch" else "yesno"
                    if fields[item + "_command"] != command or fields[item + "_type"] != kind:
                        raise ValueError(f"Check {title}{mode} {command} option")
                    if kind == "slider" and tuple(float(fields[item + suffix]) for suffix in
                                                  ("_default", "_min", "_max")) != limits[command]:
                        raise ValueError(f"Check {title}{mode} {command} range")
            attacks = ["+attack", "+altattack", "saberAttackCycle"]
            if title != "jk2" or mode != "mp":
                attacks.append("+use")
            if title == "jk3" and mode == "mp":
                attacks.extend(("+button2", "invnext", "invprev"))
            attacks.extend(("+lookup", "+lookdown", "+mlook", "centerview"))
            if title == "jk2":
                attacks.append("cg_thirdperson !")
            weapons = [f"weapon {slot}" for slot in range(1, 11)]
            if title == "jk3":
                weapons.insert(8, "weapon 13")
            weapons.extend(("weapnext", "weapprev"))
            force = ["force_throw", "force_pull", "force_speed"]
            second = []
            inventory = []
            quick = []
            other = []
            if mode == "mp":
                force.append("force_seeing")
                second = ["force_protect", "force_absorb", "force_heal", "force_healother",
                          "force_distract", "+force_grip", "+force_drain", "+force_lightning",
                          "force_rage", "force_forcepowerother"]
                other = ["messagemode", "messagemode2"]
                if title == "jk2":
                    inventory = ["use_field", "use_bacta", "use_seeker", "use_sentry", "+button2", "invnext", "invprev"]
                    other.extend(("+use", "+scores", "engage_duel"))
                else:
                    other.extend(("voicechat", "automap_toggle", "+scores", "engage_duel", "cg_thirdperson !",
                                  "taunt", "bow", "meditate", "flourish", "gloat"))
            else:
                quick = ["datapad", "uimenu ingamesavemenu", "uimenu ingameloadmenu"]
                if title == "jk2":
                    quick.extend(("save quik*", "load quik"))
                    force.extend(("force_heal", "+force_grip", "force_distract", "+force_lightning"))
                    inventory = ["zoom", "use_bacta", "use_seeker", "use_lightamp_goggles",
                                 "use_sentry", "invuse", "invnext", "invprev"]
                else:
                    quick.extend(("save quick", "load quick"))
                    force.extend(("force_sight", "force_absorb", "force_heal", "force_distract", "force_protect",
                                  "+force_drain", "+force_grip", "+force_lightning", "force_rage"))
                    other.append("cg_thirdperson !")
            force.extend(("+useforce", "forcenext", "forceprev"))
            for group, expected in (("attack", attacks), ("weapon", weapons), ("force", force),
                                    ("forceAlt", second), ("inventory", inventory), ("quick", quick), ("other", other)):
                if not expected:
                    if int(fields.get(group + "_count", 0)):
                        raise ValueError(f"Unexpected {title}{mode} {group} bindings")
                    continue
                tab = "weapons" if group == "weapon" else group
                if int(fields[group + "_count"]) != len(expected) or not fields[tab + "_text"]:
                    raise ValueError(f"Incomplete {title}{mode} {group} layout")
                last = 0
                for i, command in enumerate(expected):
                    item = f"{group}{i}"
                    left, top, width, height = map(float, fields[item + "_rect"].split())
                    if (fields[item + "_command"] != command or not fields[item + "_text"]
                            or not (0 <= left < left + width <= 640 and last <= top < top + height <= 480)):
                        raise ValueError(f"Check {title}{mode} {item}")
                    last = top + height
            for i, action in enumerate(actions):
                left, top, width, height = map(float, fields[f"row{i}_rect"].split())
                if (fields[f"row{i}_command"] != "+" + action or not fields[f"row{i}_text"]
                        or not (0 <= left < left + width <= 640 and 0 <= top < top + height <= 480)):
                    raise ValueError(f"Check {title}{mode} movement row {i}")
        keys = set(re.findall(r"#str_[0-9]+", source))
        front = 91210900 if title == "jk3" else 90070900
        keys.update(f"#str_{front+600+i}" for i in range(7))
        keys.update(f"#str_{front+i}" for i in range(15 if title == "jk3" else 8))
        for language in ("english", "french", "german", "spanish"):
            data = (game / f"strings/{language}_{title}_controls.lang").read_text(encoding="utf8")
            if not keys.issubset(re.findall(r"#str_[0-9]+", data)):
                raise ValueError(f"Incomplete {title} controls labels for {language}")
    print("Verified staged controls document, Rules readers, four driver dialogs, four video warnings, deferred actions and Setup cues, 33 pause actions, 42 exit rows, 72 arena popup rows, four campaign storage pages, 228 bindings, mouse, joystick, gameplay options and eight language tables")


def check_arena_image(game, materials, name, retail):
    """BindCampaignImage can use the installed PK3 image or a standalone export's local copy."""
    stage = materials.split(f"{name}\n", 1)[1].split("}", 1)[0]
    images = re.findall(r"^map (\S+)$", stage, re.M)
    if (len(images) != 1 or images[0] not in {f"textures/{retail}.tga", f"textures/{name}.tga"}
            or not (game / images[0]).stat().st_size):
        raise ValueError(f"Missing or invalid image for {name}")


def check_languages(game):
    """Resolve keys without the engine's English fallback and detect collisions."""
    content = Path(__file__).resolve().parents[2] / "content/jkx"
    expected = {f"#str_981{i}" for i in range(129, 139)}
    expected.update(f"#str_{90067100 + index}" for index in range(26))
    expected.update(f"#str_{91130400 + index}" for index in range(3))
    expected.update(f"#str_{91001012 + index}" for index in range(11))
    expected.update(f"#str_{base + index}" for base, size in ((90068000, 39), (91208000, 59)) for index in range(size))
    for stem in ("classic_datapad_text", "jk3_classic", "jk3_moves", "presentation", "jk3_presentation"):
        source = (game / f"def/{stem}.def").read_text(encoding="utf8")
        expected.update(re.findall(r'"(#str_\d+)"', source))
    expected.update(f"#str_981{i}" for i in (*range(193, 199), *range(200, 208)))
    expected.update(f"#str_{first + i}" for first in (981209, 91200554, 90000565, 91205138) for i in range(5))
    expected.update(("#str_91206811", "#str_91206812"))
    datapad = (game / "def/classic_datapad_text.def").read_text(encoding="ascii")
    for item in ("ITEM_SEEKER", "INQUISITOR_DESC", "ITEM_SENTRY_GUN", "PORTABLE_SENTRY_DESC"):
        if f'"{item}"' not in datapad:
            raise ValueError(f"Missing Outcast inventory label {item}")
    materials = (game / "materials/jk3/hud_text.mtr").read_text(encoding="utf8")
    for icon in ("mp_spec_symbol", "mp_autoteam_symbol"):
        check_arena_image(game, materials, f"jk3/hud/{icon}", f"jk3/gfx/2d/{icon}")
    icons = (game / "materials/jk2/classic_icons.mtr").read_text(encoding="ascii")
    for slot, icon in enumerate(("bacta", "zoom", "sentrygun")):
        stage = re.search(rf"^jk2/classic/holdable{slot}\s+[^}}]*?map (\S+)", icons, re.M)
        if (not stage or stage[1] not in {f"textures/{title}/gfx/hud/i_icon_{icon}.tga" for title in ("jk2", "jkx")}
                or not (game / stage[1]).is_file()):
            raise ValueError(f"Missing Outcast holdable {icon}")
    languages = sorted(p.name.removesuffix("_jkx.lang") for p in (content / "strings").glob("*_jkx.lang"))
    if len(languages) != 15:
        raise ValueError(languages)
    with zipfile.ZipFile(game / "jkx.pk4") as package:
        light_path = "materials/hud_model.mtr"
        if package.read(light_path).splitlines() != (content / light_path).read_bytes().splitlines():
            raise ValueError("Stale Classic HUD model lights")
        license_file = content.parents[1] / "LICENSES/JKX-Classic-OFL.txt"
        if package.read("fonts/OFL.txt").splitlines() != license_file.read_bytes().splitlines():
            raise ValueError("Missing or stale Classic font notice")
        for language in ("chinese", "japanese", "korean"):
            member = f"fonts/{language}/lowpixel.ttf"
            if package.read(member) != (content / member).read_bytes():
                raise ValueError(f"Stale packaged font {member}")
        # ExportForceLabels reads four retail languages from each MP roster.
        academy = {f"#str_{91200200 + i}" for i in range(29)}
        arena = {f"#str_{90066000 + i}" for i in range(26)} | academy
        retail = {"english", "french", "german", "spanish"}
        for language in languages:
            required = expected | (arena if language in retail else academy)
            found = {}
            for path in (content / "strings").glob(f"{language}_*.lang"):
                name = path.relative_to(content).as_posix()
                if package.read(name).splitlines() != path.read_bytes().splitlines():
                    raise ValueError(f"Stale package member {name}")
            tables = {name: package.read(name) for name in package.namelist()
                      if name.startswith(f"strings/{language}_") and name.endswith(".lang")}
            for path in (game / "strings").glob(f"{language}_*.lang"):
                name = path.relative_to(game).as_posix()
                if name in tables:
                    raise ValueError(f"Loose file shadows {name}")
                tables[name] = path.read_bytes()
            for name, raw in tables.items():
                # The original Outcast string packages are Western Windows text.
                # Q3Convert emits one table per Outcast map, including maps
                # outside Kejim. Academy and supplemental captions are UTF-8.
                map_captions = (name.endswith("_captions.lang") and
                                not name.endswith(("_jk3_captions.lang", "_jkx_captions.lang")))
                legacy = language in retail and (map_captions or name.endswith((
                    "_jk2mp_server.lang", "_jk2_force.lang", "_datapad.lang",
                    "_jkx_objectives.lang", "_jk2_results.lang")))
                table = raw.decode("cp1252" if legacy else "utf8")
                for key, text in re.findall(r'^\s*"(#str_\d+)"[ \t]+(".*")', table, re.M):
                    if key not in required:
                        continue
                    if key in found:
                        raise ValueError(f"{key} in both {found[key]} and {name}")
                    value = json.loads(text)
                    if not value.strip() or "#str_" in text:
                        raise ValueError(f"Missing text for {key} in {name}")
                    if key in ("#str_91000115", "#str_91000116"):
                        count = 2 if key == "#str_91000115" else 3
                        if value.count("%") != count or value.count("%d") != count:
                            raise ValueError(f"Invalid prisoner counters for {key} in {name}")
                    if key in ("#str_91200095", "#str_91200097", "#str_91200099"):
                        lines = value.splitlines()
                        count = 2 if key == "#str_91200097" else 5
                        if len(lines) != count or not all(line.strip() for line in lines):
                            raise ValueError(f"Invalid inventory layout for {key} in {name}")
                    found[key] = name
            if required - found.keys():
                raise ValueError(f"{language} missing {sorted(required - found.keys())}")
    print(len(languages), "languages x", len(expected), "Classic and objective keys without fallback")
    print(len(retail), "retail languages x", len(arena), "arena Force labels")


def check_teams(batch, title, defs):
    """Check original CTF materials and every bound team, portrait and objective."""
    materials = (batch / f"materials/{title}/hud_text.mtr").read_text(encoding="utf8")
    shaders = {name for _, name in re.findall(r'^("?)\b([\w/-]+)\1\n\{', materials, re.M)}
    for _, image in re.findall(r'^map ("?)(textures/[\w./-]+)\1$', materials, re.M):
        if not (batch / image).stat().st_size:
            raise ValueError(f"Empty team image {image}")
    capture = ("mpi_rflag_ys", "mpi_bflag_ys") if title == "jk2" else ()
    for key in ("defer", "colorbar", "mpi_rflag_x", "mpi_bflag_x", *capture):
        if f"{title}/classic/{key}" not in shaders:
            raise ValueError(f"Missing Classic team material {title}/{key}")
        if "colored" not in materials.split(f"{title}/classic/{key}\n", 1)[1].split("}", 1)[0].splitlines():
            raise ValueError(f"{title}/{key} ignores the Classic HUD surface color")
    if title != "jk3":
        return
    if ('"jk3/hud/radar/yt-1300"' not in materials or
            not re.search(r'^map "textures/jk3/(?:hud|gfx/menus)/radar/yt-1300\.tga"$', materials, re.M)):
        raise ValueError("The declaration lexer splits unquoted hyphenated radar paths")
    labels = {f"#str_{91206800 + i}" for i in range(19)} | {f"#str_{91206900 + i}" for i in range(3)}
    labels.update(f"#str_{91206910 + i}" for i in range(8))
    for side in ("left", "right"):
        if f"jk3/player_setup/scrollbar_arrow_{side}" not in shaders:
            raise ValueError(f"Missing Siege list arrow {side}")
    totals = [0, 0, 0]
    for level, count in (("korriban", 6), ("hoth", 6), ("desert", 5)):
        page = defs.split(f"entityDef jk3/hud/siege_{level}\n", 1)[1].split("}", 1)[0]
        entries = dict(re.findall(r'"(\w+)" "([^"]+)"', page))
        labels.update(value for value in entries.values() if value.startswith("#str_"))
        required = ["map"]
        for feed in ("weapon", "inventory", "force"):
            if not entries[feed + "Label"].startswith("#str_"):
                raise ValueError(f"Missing Siege list help for {feed}")
        for side in (1, 2):
            prefix = f"team{side}_"
            required.append(prefix + "icon")
            for slot in range(1, 7):
                key = f"{prefix}class{slot}_"
                required.extend([key + "portrait", key + "icon"])
                for row, feed in enumerate(("weapon", "inventory", "force")):
                    feed_key = key + feed
                    size = int(entries[feed_key + "Count"])
                    totals[row] += size
                    for column in range(size):
                        cell = f"{feed_key}{column}_"
                        image = entries[cell + "icon"]
                        if not image.startswith("jk3/classic/"):
                            raise ValueError(f"Invalid Siege icon {image}")
                        if image not in ("jk3/classic/i_icon_healthdisp", "jk3/classic/i_icon_ammodisp"):
                            if not entries[cell + "desc"].startswith("#str_"):
                                raise ValueError(f"Missing Siege item description {cell}")
                        if feed == "force" and entries[cell + "level"] not in ("1", "2", "3"):
                            raise ValueError(f"Invalid Siege power rank {cell}")
                if not entries[key + "desc"].startswith("#str_") or float(entries[key + "speed"]) <= 0:
                    raise ValueError(f"Invalid class {level}/{key}")
            for n in range(1, count + 1):
                key = f"{prefix}obj{n}_"
                required.extend(key + field for field in ("pic", "icon", "lit", "done"))
                if not entries[key + "desc"].startswith("#str_") or len(entries[key + "rect"].split()) != 4:
                    raise ValueError(f"Invalid objective {level}/{key}")
        for key in required:
            if entries[key] not in shaders:
                raise ValueError(f"Missing Siege graphic {level}/{key}")
    for language in ("english", "french", "german", "spanish"):
        text = (batch / f"strings/{language}_jk3mp_siege.lang").read_text(encoding="utf8")
        if sorted(re.findall(r'"(#str_\d+)"', text)) != sorted(labels):
            raise ValueError(f"Check {language} Siege menu strings")
        if language == "english" and "once it is disabled the door can be accessed." not in text:
            raise ValueError("Truncated multiline Siege objective")
    if totals != [93, 32, 123]:
        raise ValueError(f"Unexpected Siege equipment totals {totals}")
    print(f"Verified 36 Siege class portraits, 34 objective graphics and {len(labels)} labels per retail language")


def check_text(batch, title):
    """Check native atlas data and distinguish Siege bindings from server strings."""
    shots = batch / f"textures/{title}/levelshots"
    if title == "jk3":
        shots = shots / "mp"
    expected = 19 if title == "jk2" else 23
    names = {path.stem for path in shots.glob("*.jpg")}
    if len(names) < expected or any(not re.fullmatch(r"[a-z0-9_-]+", name) for name in names):
        raise ValueError(f"Incomplete or invalid {title} arena levelshots: {sorted(names)}")
    for path in shots.glob("*.jpg"):
        with path.open("rb") as stream:
            if stream.read(3) != b"\xff\xd8\xff":
                raise ValueError(f"Invalid arena JPEG {path}")
    sounds = (batch / f"sound/{title}_arena.sndshd").read_text(encoding="utf8")
    controls = ["button1", "menuroam"]
    if title == "jk3":
        controls.extend(("esc", "choose_head", "choose_torso", "choose_color", "transition"))
    for cue in controls:
        name = f"sound/{title}/interface/{cue}"
        if f"{name}\n{{\nglobal\n{name}.wav\n}}" not in sounds or (batch / f"{name}.wav").stat().st_size <= 44:
            raise ValueError(f"Missing menu cue {name}")
    defs = (batch / f"def/{title}mp_hud_text.def").read_text(encoding="utf8")
    materials = (batch / f"materials/{title}/hud_text.mtr").read_text(encoding="utf8")
    fonts = ["ergoec", "ocr_a", "anewhope"]
    if title == "jk3":
        fonts.append("arialnb")
    for font in fonts:
        stage = materials.split(f"{title}/hud/{font}\n", 1)[1].split("}", 1)[0]
        if "colored" not in stage.splitlines():
            raise ValueError(f"{title}/{font} ignores the HUD text color")
        source = defs.split(f"entityDef {title}/hud/{font}\n", 1)[1].split("}", 1)[0]
        glyphs = dict(re.findall(r'"glyph(\d+)" "([^"]+)"', source))
        namespace = title if font == "arialnb" else "jkx"
        check_arena_image(batch, materials, f"{title}/hud/{font}", f"{namespace}/fonts/{font}")
        for letter in range(32, 127):
            if len(glyphs[str(letter)].split()) != 9:
                raise ValueError(f"Invalid metrics for {font} glyph {letter}")
    check_teams(batch, title, defs)
    check_player_setup(batch, title, defs)
    server = defs.split(f"entityDef {title}/hud/server\n", 1)[1].split("}", 1)[0]
    entries = dict(re.findall(r'"(\w+)" "(#str_\d+)"', server))
    if title == "jk3":
        labels = set(re.findall(r'"label\d+" "(#str_\d+)"', defs))
        if len(labels) != 43 or "#str_91206042" not in labels:
            raise ValueError("Check Academy voice labels")
        commands = dict(re.findall(r'"command(\d+)" "([a-z_]+)"', defs))
        if len(set(commands.values())) != 28 or commands.get("9") != "att_primary" or commands.get("41") != "tac_split":
            raise ValueError("Check Academy voice-chat button bindings")
        for language in ("english", "french", "german", "spanish"):
            data = (batch / f"strings/{language}_jk3mp_voice.lang").read_bytes()
            if sorted(key.decode() for key in re.findall(rb'"(#str_\d+)"', data)) != sorted(labels):
                raise ValueError(f"Check {language} Academy voice menu")
    expected = {key for name, key in entries.items() if not name.startswith(("siege_", "label"))}
    if len(expected) != (192 if title == "jk2" else 234):
        raise ValueError(f"Check {title} server catalog")
    for language in ("english", "french", "german", "spanish"):
        path = batch / f"strings/{language}_{title}mp_server.lang"
        found = re.findall(rb'"(#str_\d+)"', path.read_bytes())
        required = expected.copy()
        # Empty retail strip entries use the English catalog. Keep the exception
        # list exact so dropping a real translation still fails validation.
        if title == "jk2" and language != "english":
            omitted = {"MASTERY2", "MASTERY3"}
            if language == "french":
                omitted.add("LEADER")
            else:
                omitted.update(("SKILL2", "SKILL3"))
            if language == "german":
                required.remove(entries["SVINGAME_VERSUS"])
                omitted.update(("DUELING", "W_L", "READY", "WAITING_FOR_PLAYERS"))
            if language == "spanish":
                omitted.add("SERVER_FILTERS")
            required.difference_update(entries[f"INGAMETEXT_{name}"] for name in omitted)
        if set(item.decode() for item in found) != required or len(found) != len(required):
            raise ValueError(f"Check missing or duplicate references in {path}")
    print(f"Verified {title} font metrics and {len(expected)} server references")


def check_setup_art(batch, title, fields):
    """Check original arena layers independently of the visible team and Force groups."""
    academy = title == "jk3"
    values = {k.casefold(): v for k, v in fields.items()}
    player = f"{title}/hud/player/"
    required = {
        "background_pic_rect": "21 26 600 440" if academy else "106 41 430 425",
        "background_pic_background": f"{title}/hud/menu_box_ingame",
        "headlist_elementtype": "LISTBOX_IMAGE", "headlist_feeder": "FEEDER_Q3HEADS",
        "headlist_elementwidth": "64", "headlist_elementheight": "64",
        "headlist_border": "1", "headlist_backcolor": "0 0 0 1",
        "headlist_bordercolor": "1 .682 0 1" if academy else ".5 .5 .5 1",
        "applyjoinbutton_appearance_slot": "3",
    }
    if values.get("headlist_horizontalscroll", "0") != ("0" if academy else "1"):
        raise ValueError(f"{title} player setup scroll orientation")
    for i, action in enumerate(("join", "red", "blue", "spectate")):
        key = f"apply{action}"
        rect = f"{(26 if academy else 111) + 105 * i} {438 if academy else 411} 105 32"
        required[key + "_rect"] = required[key + "button_rect"] = rect
        required[key + "button_background"] = player + "menu_buttonback"
    if academy:
        for item, image, rect in (("custom", "custom_mp_default", "486 186 75 75"),
                                  ("saber", "saberonly", "486 348 75 75"),
                                  ("configforcebutton", "configforce", "296 346 75 75"),
                                  ("nameglow", "menu_buttonback", "46 57 300 24"),
                                  ("playerconfigtitle_glow", "menu_buttonback", "41 29 560 30")):
            required[item + "_background"] = player + image
            required[item + "_rect"] = rect
        for i, rect in enumerate(("21 446 600 20", "38 93 570 230", "38 83 570 20", "38 327 410 100",
                                  "38 326 410 18", "453 327 155 100", "453 326 155 18"), 1):
            key = "background" if i == 1 else f"background_{i}"
            required[key + "_rect"] = rect
            required[key + ("_backcolor" if i % 2 else "_bordercolor")] = ".298 .305 .690 1"
            if not i % 2:
                required[key + "_border"] = "1"
                required[key + "_bordersize"] = "2"
    else:
        for key in ("effectfield", "effectfield2"):
            required[key + "_ownerdraw"] = "UI_EFFECTS"
            required[key + "_rect"] = "126 261 388 40"
        for i, color in enumerate(("red", "orange", "yellow", "green", "blue", "purple")):
            required[f"saber{i}"] = player + "saber_" + color
        required["stunbatonicon_background"] = player + "w_icon_stunbaton"
        required["playerconfigtitle_background"] = player + "menu_blendbox"
        required["configforcebuttonback_background"] = player + "menu_buttonback"
        for suffix in ("", "_2", "_3", "_4"):
            required[f"forcetitlebk{suffix}_background"] = player + ("menu_blendboxr" if suffix == "_2" else "menu_blendbox")
    for key, value in required.items():
        if values.get(key) != value:
            raise ValueError(f"{title} player setup {key}: expected {value}, got {values.get(key)}")
    material = (batch / f"materials/{title}/hud_text.mtr").read_text(encoding="utf8")
    pictures = {v for k, v in values.items() if k.endswith("_background")}
    if not academy:
        pictures.update(values[f"saber{i}"] for i in range(6))
        pictures.add("jk2/player_setup/scrollbar_thumb")
    for name in pictures:
        match = re.search(rf"^{re.escape(name)}\n\{{\n(.*?)(?=^\S+/|\Z)", material, re.M | re.S)
        images = re.findall(r"^map (\S+)$", match[1], re.M) if match else []
        if not images or any(not (batch / path).stat().st_size for path in images):
            raise ValueError(f"Missing player setup picture {name}")
        if name.startswith(player + "saber_"):
            source = "textures/jkx/menu/art/" + Path(name).name
            retail = [source + suffix for suffix in (".tga", "_glow.jpg", "_glow2.jpg")]
            local = [f"textures/{name}_{suffix}" for suffix in ("base.tga", "glow.jpg", "glow2.jpg")]
            if len(images) != 3 or any(image not in (a, b) for image, a, b in zip(images, retail, local)):
                raise ValueError(f"Incorrect saber layers for {name}")


CUSTOM_SPECIES = ("jedi_hf", "jedi_hm", "jedi_kdm", "jedi_rm", "jedi_tf", "jedi_zf")


def check_custom_setup(batch, defs):
    block = defs.split("entityDef jk3/hud/player_custom\n", 1)[1].split("}", 1)[0]
    entries = re.findall(r'^"([^"]+)" "([^"]+)"$', block, re.M)
    fields = {k.casefold(): v for k, v in entries}
    names = [fields[f"item{i}"].casefold() for i in range(22)]
    if len(fields) != len(entries) or fields["count"] != "22" or len(set(names)) != 22:
        raise ValueError("Invalid Academy custom character menu")
    for name in names:
        if fields[name + "_name"].casefold() != name or len(fields[name + "_rect"].split()) != 4:
            raise ValueError(f"Invalid Academy custom control {name}")
    expected = {
        "rect": "105 40 430 425", "character_rect": "376 125 200 225", "character_type": "ITEM_TYPE_MODEL",
        "character_ischaracter": "1", "character_asset_model": "ui_char_model", "character_model_g2anim": "BOTH_WALK1",
        "character_model_rotation": "50", "character_model_angle": "180", "character_model_fovx": "50",
        "character_model_fovy": "50", "character_model_g2mins": "-30 -15 -14", "character_model_g2maxs": "20 15 30",
        "speciesbut_feeder": "19", "speciesbut_cvar": "ui_char_model", "speciesbut_cvarstrlist": "feeder",
        "speciescount": "6", "playerconfigtitle_background": "jk3/hud/player/menu_blendbox",
    }
    for i, species in enumerate(CUSTOM_SPECIES):
        expected[f"species{i}"] = species
        expected[f"species{i}_text"] = f"#str_{91208053 + i}"
    for feeder, (item, group) in enumerate((("headlistbox", "heads"), ("torsolistbox", "torso"),
                                             ("lowerlistbox", "lower"), ("colorbox", "tints")), 20):
        expected[item + "_group"] = group
        expected[item + "_feeder"] = str(feeder)
        expected[item + "_horizontalscroll"] = "1"
        expected[item + "_visible"] = "1" if feeder in (20, 23) else "0"
        expected[item + "_rect"] = "122 146 292 48" if feeder == 23 else "122 248 292 93"
        expected[item + "_elementwidth"] = expected[item + "_elementheight"] = "32" if feeder == 23 else "72"
        if feeder != 23:
            expected[item + "_playercolor"] = "1"
    for item in ("speciesbut", "headbut", "torsobut", "legsbut", "backmenu_button", "applycurrent"):
        glow = {"backmenu_button": "backbutton", "applycurrent": "applyjoinbutton"}.get(item, item + "_glow")
        expected[glow + "_rect"] = fields[item + "_rect"]
        expected[glow + "_background"] = "jk3/hud/player/menu_buttonback"
        expected[glow + "_visible"] = "0"
    for key, value in expected.items():
        if fields.get(key) != value:
            raise ValueError(f"Academy custom {key}: expected {value}, got {fields.get(key)}")
    material = (batch / "materials/jk3/hud_text.mtr").read_text(encoding="utf8")
    pictures = {v for k, v in fields.items() if k.endswith("_background")}
    pictures.update(("jk3/player_setup/scrollbar_arrow_left", "jk3/player_setup/scrollbar_arrow_right"))
    for name in pictures:
        if f"{name}\n{{" not in material:
            raise ValueError(f"Missing Academy custom material {name}")
    return {v for v in fields.values() if v.startswith("#str_")}


def check_player_setup(batch, title, defs):
    academy = title == "jk3"
    block = defs.split(f"entityDef {title}/hud/player_setup\n", 1)[1].split("}", 1)[0]
    entries = re.findall(r'^"([^"]+)" "([^"]+)"$', block, re.M)
    fields = dict(entries)
    count = 45 if academy else 44
    names = [fields[f"item{i}"] for i in range(count)]
    if len(fields) != len(entries) or int(fields["count"]) != count or len(set(names)) != count:
        raise ValueError(f"{title} player setup item identity")
    for name in names:
        if not fields[f"{name}_name"] or len(fields[f"{name}_rect"].split()) != 4:
            raise ValueError(f"{title} player setup missing item {name}")
    rect = tuple(map(float, fields["headlist_rect"].split()))
    if rect != ((42, 117, 404, 194) if academy else (127, 142, 388, 82)):
        raise ValueError(f"{title} player setup headlist offset")
    if fields["forcetitle_group"] != "yesforce" or fields["forcetitle_2_group"] != "noforce":
        raise ValueError(f"{title} conditional Force groups collapsed")
    if (fields["setside_decoration"] != "1" or fields["setcolor_2_decoration"] != "1"
            or fields["setcolor_2_name"] != "setcolor" or fields["applyjoin_group"] != "playerforcejoin"):
        raise ValueError(f"{title} player setup decoration or action identity lost")
    if not academy and (fields["nosaber_2_name"] != "nosaber" or fields["nosaber_2_group"] != "sabernoneconfigme"
                        or fields["nosaber_visible"] != "0" or fields["nosaber_2_visible"] != "0"):
        raise ValueError("Outcast player setup saber captions collapsed")
    teams = str(960 if academy else 480)
    if (fields["setcolor_hidecvar"] != teams or fields["setcolor_2_showcvar"] != teams
            or fields["forcetitle_3_showcvar"] != "2" or fields["forcetitle_4_showcvar"] != "4"):
        raise ValueError(f"{title} player setup game-type filters")
    if int(fields["headcount"]) != (141 if academy else 84):
        raise ValueError(f"{title} player setup skin count")
    for i in range(int(fields["headcount"])):
        model = fields[f"head{i}"]
        if fields[f"head{i}_icon"] != f"{title}/portraits/{model}" or (academy and model.startswith("rebel_pilot/")):
            raise ValueError(f"{title} player setup icon {model}")
    base, size = (91208000, 40) if academy else (90068000, 39)
    ids = {f"#str_{base + i}" for i in range(size)}
    if {v for v in fields.values() if v.startswith("#str_")} != ids:
        raise ValueError(f"{title} player setup labels")
    if academy:
        ids.update(check_custom_setup(batch, defs))
        if ids != {f"#str_{base + i}" for i in range(59)}:
            raise ValueError("Missing Academy custom player labels")
        creation = defs.split("entityDef jk3/hud/character", 1)[1].split("}", 1)[0]
        fields_sp = dict(re.findall(r'"([^"]+)"\s+"([^"]*)"', creation))
        for name in ("headbut", "torsobut", "legsbut"):
            target = "52 84 900 1000" if name == "headbut" else "355 84 300 340"
            if (fields_sp[name + "_transition"] != target or fields_sp[name + "_interval"] != "20"
                    or fields_sp[name + "_steps"] != "25" or fields_sp[name + "_ink_" + name] != "1 1 1 1"):
                raise ValueError(f"Academy character tab action mismatch for {name}")
        order = [fields_sp[f"item{i}"] for i in range(int(fields_sp["count"]))]
        if not order.index("background") < order.index("character") < order.index("background2"):
            raise ValueError("Academy character must render between the creation frame and bottom overlay")
        artwork = (batch / "materials/jk3/hud_text.mtr").read_text(encoding="utf8")
        choices = dict(re.findall(r'^"(swatch_[^"]+)" "([^"]+)"$', defs, re.M))
        if len(choices) != 51 or any(defs.count(f'"{key}" "{name}"') != 2 for key, name in choices.items()):
            raise ValueError("Academy SP and MP must expose all 51 original swatches in the same order")
        for family in CUSTOM_SPECIES:
            twilek = family == "jedi_tf"
            for index in range(6 if twilek else 9):
                name = choices[f"swatch_{family}_{index}"]
                if not twilek and not index:
                    if name != "_white":
                        raise ValueError(f"{family} starts with the white preset")
                    continue
                if not name.startswith(f"jk3/hud/player/gfx/menus/players/{family}/"):
                    raise ValueError(f"Misdirected {family} swatch {name}")
                layers = artwork.split(f"{name}\n{{", 1)[1].split("\n}\n}\n", 1)[0]
                picture = re.findall(r"^map (textures/\S+)$", layers, re.M)
                if len(picture) != 1 or not (batch / picture[0]).is_file():
                    raise ValueError(f"Missing swatch texture {name}")
                if name.endswith("_base"):
                    if not twilek or "map _white" in layers:
                        raise ValueError(f"Unexpected base swatch {name}")
                else:
                    blend = "gl_one_minus_src_alpha, gl_src_color" if twilek else "gl_dst_color, gl_zero"
                    if f"blend {blend}" not in layers or len(re.findall(r"^(red|green|blue) ", layers, re.M)) != 3:
                        raise ValueError(f"Missing swatch modulation {name}")
        for edge in ("menu_side_text", "menu_side_text_right"):
            layers = artwork.split(f"jk3/hud/player/{edge}\n{{", 1)[1].split("\n}\n}\n", 1)[0]
            paths = re.findall(r"^map (\S+)$", layers, re.M)
            if ([Path(path).name for path in paths] != ["menu_side_text_b.jpg", edge + ".tga"]
                    or "scroll 0, time * 0.025" not in layers or layers.count("clamp") != 1):
                raise ValueError(f"Incorrect Academy character edge animation for {edge}")
        if fields_sp.get("count") != "38" or fields_sp.get("campaign") != "1":
            raise ValueError("Academy campaign character menu missing")
        for key, rect in {"character_rect": (355, 84, 300, 340), "next_rect": (455, 444, 130, 24),
                          "speciesbut_rect": (176, 92, 150, 16)}.items():
            if tuple(map(float, fields_sp[key].split())) != rect:
                raise ValueError(f"Academy campaign {key} misplaced")
        ids.update(re.findall(r"#str_\d+", creation))
        if len(ids) != 74:
            raise ValueError("Academy campaign labels missing")
    elif "/hud/player_custom" in defs:
        raise ValueError("Unexpected Academy character customization in Outcast")
    for language in ("english", "french", "german", "spanish"):
        text = (batch / f"strings/{language}_{title}mp_player.lang").read_text(encoding="utf8")
        localized = re.findall(r'^"(#str_\d+)" (".*")$', text, re.M)
        if len(localized) != len(ids) or {k for k, v in localized if json.loads(v) not in ("", "#same")} != ids:
            raise ValueError(f"{language} {title} player setup label coverage")
    check_setup_art(batch, title, fields)


def check_menu(game, title=None):
    """Check stock menu imports independently of the rest of the staged runtime."""
    for variant, name, filename in (("jk2", "outcast_classic", "jk2_hud_menu.def"),
                                    ("jk3", "academy_classic", "jk3_classic.def")):
        if title and title != variant:
            continue
        if variant == "jk3":
            border = (game / "materials/jk3/view_border.mtr").read_text()
            shots = re.findall(r"^jk3/loading/([^\s]+)", border, re.M)
            if len(set(shots)) != len(shots) or not {"load_back", "unknownmap", "yavin1b"} <= set(shots):
                raise ValueError("Missing or repeated campaign loading art")
            for image in re.findall(r"^map (textures/\S+)", border, re.M):
                if not (game / image).stat().st_size:
                    raise ValueError(f"Empty loading image {image}")
        decl = (game / "def" / filename).read_text(encoding="utf8")
        block = re.search(rf"entityDef {name}\s*{{([^}}]+)}}", decl)
        if not block:
            raise ValueError(f"Missing HUD layout {name}")
        entries = re.findall(r'^"(\w+)" "([^"]+)"$', block[1], re.M)
        values = dict(entries)
        if len(values) != len(entries):
            raise ValueError(f"Duplicate {name} field")
        for page, count in enumerate((4, 6, 6, 6)):
            prefix = f"pad{page}_"
            controls = {values[prefix + f"item{i}"] for i in range(count)}
            if len(controls) != count or int(values[prefix + "count"]) != count:
                raise ValueError(f"{name} duplicate or missing actions on page {page}")
            for item in controls:
                rect = tuple(map(float, values[prefix + "rect" + item].split()))
                if len(rect) != 4 or min(rect[2:]) <= 0:
                    raise ValueError(f"{name} invalid control rectangle on page {page}")
        if variant == "jk3" and (values["pad2_rect8"] != "26 131 253 250" or values["pad2_glow7"] != "0 73 320 24"):
            raise ValueError("Academy Moves list border or hover rectangle")
        if variant == "jk3" and any(values[f"pad2_color{i}"] != "0.615 0.615 0.956 1" for i in (7, 8)):
            raise ValueError("Academy Moves feeder or category tint")
        if variant == "jk2" and values["pad0_color1"] != "0.509 0.609 0.847 1":
            raise ValueError("Outcast Weapons tab tint")
        if variant == "jk2":
            expected = {"lefthud": (0, 400, 80, 80), "righthud": (560, 400, 80, 80),
                        "iconbackground": (30, 410, 0, 0)}
        else:
            expected = {
                "lefthud": (0, 368, 112, 112), "righthud": (640, 368, -112, 112),
                "health_tic1": (20, 392, 28, 28), "armor_tic1": (9, 362, 56, 56),
                "ammo_tic1": (592, 393, 28, 28), "force_tic4": (521, 416, 56, 56),
                "ammoinfinite": (565, 455, 6, 12), "color_ammoinfinite": (1, .658, .062, 1),
                "saberstyle_fast": (555, 437, 24, 24), "score_x": (490,), "score_y": (460,),
                "color_ammoamount": (1, .658, .062, 1), "color_healthamount": (.835, .015, .015, 1),
                "color_forceamount": (.359, .524, .722, 1), "color_armoramount": (0, .613, .097, 1),
                "mp_timer_frame": (560, 175, 80, 40), "mp_timer_deathtimer": (575, 182, 64, 32),
                "mp_timer_timer": (575, 182, 64, 32), "swoopvehiclehud_rightframe": (436, 430, -16, 64),
                "swoopvehiclehud_turborecharge": (207, 470, 3, -14), "tauntaunhud_speed_tic1": (286, 455, 14, 16),
                "swoopvehiclehud_shield_tic12": (401, 432, 31, 16), "swoopvehiclehud_ammolower_tic5": (406, 467, 14, 10),
            }
            for key, image in (("righthud", "classic/hudleft"), ("saberstyle_medium", "classic/saber_med"),
                               ("mp_timer_frame", "hud/count"), ("swoopvehiclehud_shield_tic12", "classic/vehicle_health_tick")):
                if values.get(f"pic_{key}") != f"jk3/{image}":
                    raise ValueError(f"{name} missing HUD picture {key}")
            ids = [f"#str_{91200000 + i}" for i in range(102)] + [f"#str_{i}" for i in range(91200107, 91200117)]
            if [value for _, value in entries if value.startswith("#str_")] != ids:
                raise ValueError("Check Academy HUD label identity")
            powers = ("ABSORB2", "PROTECT2", "SEEING2", "DRAIN2", "DARK_RAGE2", "FORCE_SENSE_DESC",
                      "FORCE_SENSE_LVL1_DESC", "FORCE_SENSE_LVL2_DESC", "FORCE_SENSE_LVL3_DESC")
            for label, key in enumerate(powers, 91200108):
                if values.get(key) != f"#str_{label}":
                    raise ValueError(f"Academy datapad missing Force label {key}")
            for language in ("english", "french", "german", "spanish"):
                table = (game / f"strings/{language}_jk3_classic.lang").read_text(encoding="utf8")
                labels = re.findall(r'^"(#str_\d+)" (".*")$', table, re.M)
                if [key for key, _ in labels] != ids:
                    raise ValueError(f"Check {language} HUD label order")
                strings = [json.loads(value) for _, value in labels]
                if not all(strings) or not any("\n" in text for text in strings) or any(
                        "\\n" in text or text == "#same" for text in strings):
                    raise ValueError(f"Check {language} HUD line breaks and fallback")
            media = re.findall(r'^"mtr_hud\d+" "([^"]+)"', decl, re.M)
            material = (game / "materials/jk3/classic.mtr").read_text(encoding="utf8")
            if len(media) != 120 or media != re.findall(r"^jk3/classic/\w+", material, re.M):
                raise ValueError("Check Academy Classic HUD preload bindings")
            for icon in ("lt_absorb", "lt_protect", "sight", "dk_drain", "dk_rage"):
                if f"jk3/classic/f_icon_{icon}" not in media:
                    raise ValueError(f"Academy datapad missing Force icon {icon}")
            sound = (game / "sound/jk3_classic.sndshd").read_text(encoding="utf8")
            for cue, member in (("hud_select", "interface/sub_select"), ("hud_change", "weapons/change"),
                                ("noforce", "weapons/force/noforce")):
                sample = f"sound/jk3/{member}.wav"
                if f'"snd_{cue}" "jk3/{cue}"' not in decl or f"jk3/{cue}\n{{\nglobal\n{sample}\n}}" not in sound:
                    raise ValueError(f"Missing {cue} shader")
                if (game / sample).stat().st_size <= 44:
                    raise ValueError(f"Empty {cue} sample")
        expected.update({f"{key}selecthud": (30, 410, 0, 0) for key in ("inventory", "weapon", "force")})
        for key, numbers in expected.items():
            if tuple(map(float, values.get(key, "").split())) != numbers:
                raise ValueError(f"{name} {key} expected {numbers}, got {values.get(key)}")
        print(f"Verified {variant} Classic HUD layout")
        if (game / "q3campaign").is_dir():
            check_text(game / "q3campaign", variant)


def check_outcast_datapad(game):
    hud = game / "textures/jk2/gfx/hud"
    for power in ("heal", "speed", "push", "pull", "telepathy", "grip", "l1", "levitation",
                  "saber_attack", "saber_defend", "saber_throw"):
        if not (hud / f"f_icon_{power}.tga").is_file():
            raise ValueError(f"Missing Outcast Force icon {power}")
    if not (hud / "prong_off.tga").is_file():
        raise ValueError("Missing closed Outcast selector")
    strips = (game / "materials/jk2/datapad.mtr").read_text(encoding="ascii")
    for tab, background, noise in (("weapons", "background", "static_gold"),
                                   ("inventory", "background_i", "static_green"),
                                   ("force", "background_f", "static4")):
        strip = strips.split(f"jk2/datapad/{tab}\n", 1)[1].split("jk2/datapad/", 1)[0]
        images = re.findall(r"^map (\S+)$", strip, re.M)
        if ([Path(p).stem for p in images] != [background, *([noise] * 4)]
                or not all((game / p).is_file() for p in images)
                or re.findall(r"^scroll time \* (\S+), 0$", strip, re.M) != ["0.3", "-0.3", "1", "-1"]
                or re.findall(r"^rgb datapadStaticPulse\[(.+)\]$", strip, re.M) != ["time * 3 + 0.5", "time * 3"]):
            raise ValueError(f"Check Outcast datapad strip {tab}")
    items = (game / "materials/jk2/items.mtr").read_text(encoding="ascii")
    for icon in ("zoom", "bacta", "seeker", "goggles", "sentrygun", "goodie_key", "security_key"):
        stage = re.search(rf"^jk2/items/i_icon_{icon}\s+[^}}]*?map (\S+)", items, re.M)
        if not stage or Path(stage[1]).stem != f"i_icon_{icon}" or not (game / stage[1]).is_file():
            raise ValueError(f"Check Outcast inventory icon {icon}")
    with zipfile.ZipFile(game / "jkx.pk4") as package:
        for suffix in ("", "_strogg"):
            ui = package.read(f"guis/hud/remastered_objectives{suffix}.rui").decode("utf8")
            images = set(re.findall(r'textures/jk2/gfx/(?:menus|hud)/\w+', ui))
            pointer = "textures/jk2/gfx/menus/cursor1"
            cursor = package.read("guis/hud/classic_cursor.rui")
            if pointer in images or (pointer + ".tga").encode() not in cursor:
                raise ValueError("The shared cursor overlays the datapad exactly once")
            images.add(pointer)
            if len(images) != 9 or not all((game / (p + ".tga")).is_file() for p in images):
                raise ValueError(f"Check Outcast datapad images {suffix}")


def check(game):
    check_menu(game)
    check_outcast_datapad(game)
    for title in ("jk2", "jk3"):
        check_text(game, title)
    check_languages(game)
    check_media(game)


def check_moves(game):
    moves = (game / "def/jk3_moves.def").read_text(encoding="utf8")
    keys = re.findall(r'"(#str_\d+)"', moves)
    if keys != [f"#str_{91200400 + i}" for i in range(99)]:
        raise ValueError("Check Academy Moves localization identifiers")
    cues = (game / "sound/jk3_moves.sndshd").read_text(encoding="utf8")
    samples = re.findall(r"^sound/[^\n]+\.wav$", cues, re.M)
    if len(set(samples)) != 10 or not all((game / path).is_file() for path in samples):
        raise ValueError("Check Academy Moves cue dependencies")
    moves_art = (game / "materials/jk3/moves.mtr").read_text(encoding="utf8")
    binding = re.search(r"^jk3/classic/datapad2\s+[^}]*?map (textures/jk[3x]/gfx/menus/datapad2\.jpg)$", moves_art, re.M)
    if not binding or not (game / binding[1]).is_file():
        raise ValueError("Missing Academy Moves background")
    with zipfile.ZipFile(game / "jkx.pk4") as package:
        for path in (ROOT / "content/jkx/strings").glob("*_jkx.lang"):
            language = path.name.removesuffix("_jkx.lang")
            if language in ("english", "french", "german", "spanish"):
                table = (game / f"strings/{language}_jk3_moves.lang").read_text(encoding="utf8")
            else:
                table = package.read(f"strings/{language}_jkx_classic.lang").decode("utf8")
            entries = re.findall(r'^\s*"(#str_912004\d\d)"[ \t]+(".*")', table, re.M)
            if sorted(key for key, _ in entries) != keys or not all(json.loads(value).strip() for _, value in entries):
                raise ValueError(f"{language} Moves")


def check_saber_setup(game):
    """Match the installed MP popup to the two hilt layouts and PK3-derived material paths."""
    with zipfile.ZipFile(game / "jkx.pk4") as package:
        for stem in ("player_setup", "saber_campaign"):
            path = f"guis/hud/{stem}.rui"
            data = package.read(path)
            if data != (ROOT / "content/jkx" / path).read_bytes():
                raise ValueError(f"Stale {stem} document")
            screen = json.loads(data[data.index(b"{"):])
            fields = screen["state"]
            if stem == "player_setup":
                roles = ("item44", "fieldLabel", "fieldValue", "caret", "help")
                required = {"heads2_count", "heads3_selected", "art.background_pic", "art.effectfield",
                            "art.background2", "partTint0", "tint_white8", "foreground", "profile"}
                if required.difference(fields) or any(key.startswith("layer") for key in fields):
                    raise ValueError("Expected named player setup controls and model passes")
            else:
                roles = ("styleLine7", "primaryValue", "secondaryValue", "continue", "hint")
            for role in roles:
                if f"label.{role}.text" not in fields:
                    raise ValueError(f"Missing {stem} retained label {role}")
    name = "guis/hud/saber_setup.rui"
    with zipfile.ZipFile(game / "jkx.pk4") as package:
        data = package.read(name)
    if data != (ROOT / "content/jkx" / name).read_bytes():
        raise ValueError("Stale Academy saber popup")
    doc = json.loads(data[data.index(b"{"):])
    bindings = {b["id"]: b["value"] for b in doc["bindings"]}
    body, footer = doc["root"]["children"]
    if (body["id"] != "saber-body" or footer["id"] != "saber-footer"
            or bindings["saber-body.show"]["args"][0] != {"op": "!", "args": [{"state": "footer"}]}
            or bindings["saber-footer.show"]["args"][0] != {"state": "footer"}
            or [node["id"] for node in footer["children"]] != ["campaign-apply", "campaign-description"]):
        raise ValueError("Saber preview feedback must not repaint the translucent menu")
    groups = {node["id"]: node for node in body["children"]}
    for hand, rows in ((0, 7), (1, 3)):
        for row in range(rows):
            role = f"hilt{hand}_{row}"
            key = "campaign-" + role
            if (bindings[key + ".text"] != {"state": f"label.{role}.text"}
                    or list(groups).index(key) >= list(groups).index(f"selection{hand}")):
                raise ValueError(f"Saber feeder {role} must paint below its selection")
    for group, top in (("single", 98), ("primary", 92), ("secondary", 162)):
        parts = {node["id"]: node["properties"] for node in groups[group]["children"]}
        edge = parts[group + "-top"]
        if (round(edge["left"]["value"] * 6.4), round(edge["top"]["value"] * 4.8)) != (307, top):
            raise ValueError(f"{group} hilt list and mouse bounds disagree")
        if bindings[group + ".thumb"]["args"][0] != {"state": group + "_thumb"}:
            raise ValueError(f"{group} hilt list lost its own scrollbar")
    if bindings["secondary.show"] != bindings["second-colors.show"]:
        raise ValueError("Off-hand swatches outlive the second list")
    chips = {**groups, **{n["id"]: n for n in groups["second-colors"]["children"]}}
    for slot in range(12):
        chip = f"swatch{slot}-chip"
        art = chips[chip]["properties"]
        color = ("blue", "green", "orange", "purple", "yellow", "red")[slot % 6]
        if (art["image"]["value"] != "q4-decl/jk3/saber_menu/saber_icon_" + color
                or round(art["left"]["value"] * 6.4) != 123 + 255 * (slot // 6) + 25 * (slot % 6)
                or bindings[chip + ".tint"][:3] != [{"state": f"swatch{slot}Tint"}] * 3):
            raise ValueError(f"Incorrect saber chip {slot}")
    for i in range(3):
        if bindings[f"category-{i}.show"]["args"][0] != {"op": "==", "args": [{"state": "focusCategory"}, i]}:
            raise ValueError(f"Incorrect saber type focus {i}")
    menu = (game / "materials/jk3/saber_menu.mtr").read_text(encoding="utf8")
    images = ["menu_box_dark.tga", "scrollbar_thumb.jpg", "menu_buttonback.jpg", "menu_blendbox.jpg"]
    images.extend(f"saber_icon_{color}.jpg" for color in ("blue", "green", "orange", "purple", "yellow", "red"))
    name = "guis/hud/saber_campaign.rui"
    with zipfile.ZipFile(game / "jkx.pk4") as package:
        data = package.read(name)
    if data != (ROOT / "content/jkx" / name).read_bytes():
        raise ValueError("Stale Academy campaign saber screen")
    campaign = json.loads(data[data.index(b"{"):])
    states = {b["id"]: b["value"] for b in campaign["bindings"]}
    for control, row in (("style-focus", 5), ("continue-focus", 6), ("back-focus", 7)):
        visible = states[control + ".show"]["args"][0]
        if row == 7:
            if visible["args"][0] != {"state": "creating"}:
                raise ValueError("Back must be restricted to character creation")
            visible = visible["args"][1]
        if visible != {"op": "==", "args": [{"state": "focusRow"}, row]}:
            raise ValueError(f"{control} must follow the actual campaign focus row")
    if (states["second-colors.show"]["args"][0] != {"state": "dual"}
            or states["styles.show"]["args"][0] != {"state": "styleOnly"}
            or states["creation.show"]["args"][0] != {"op": "!", "args": [{"state": "styleOnly"}]}):
        raise ValueError("Campaign creation and style reward visibility disagree")
    art = {v["state"] for key, v in states.items() if key.endswith(".image")}
    expected = {"menu_blendbox", "menu_buttonback"} | {
        "saber_icon_" + color for color in ("blue", "green", "orange", "purple", "yellow")}
    expected.update(("sabermenu_back", "sabermenu_box", "sabermenu_box_top", "sabermenu_box_middle",
                     "sabermenu_box_bottom", "sabermenu_stylebox_left", "sabermenu_stylebox_right"))
    if art != expected:
        raise ValueError("Missing Academy saber menu artwork")
    for slot in range(10):
        if states[f"swatch{slot}.tint"][:3] != [{"state": f"swatch{slot}Tint"}] * 3:
            raise ValueError("Unbound Academy saber color icon")
    art -= expected
    images.extend(key + (".jpg" if key == "sabermenu_back" else ".tga") for key in sorted(art))
    for image in images:
        material = f"jk3/saber_menu/{Path(image).stem}\n"
        _, found, tail = menu.partition(material)
        block = tail.split("\n}\n", 1)[0]
        paths = re.findall(r"^map (textures/jk[3x]/gfx/menus/\S+)$", block, re.M)
        if not found or len(paths) != 1 or Path(paths[0]).name != image or not (game / paths[0]).stat().st_size:
            raise ValueError(f"Missing Classic saber binding {image}")


def check_media(game):
    check_saber_setup(game)
    check_moves(game)
    source = (game / "def/jk3_classic.def").read_text(encoding="utf8")
    geometry = re.findall(r'^"(?!color_)(\w+)" "(-?\d+ -?\d+ -?\d+ -?\d+)"$', source, re.M)
    # Each datapad page hides its own tab. Only the Moves title has a glow outside the tab strip.
    pad = {f"pad_moves_{item}" for item in ("move_titles_box", "move_titles_outline", "moveslist_title_box",
                                          "character_box", "character")}
    for page in range(4):
        for tab in set(range(5)) - {page}:
            pad.update((f"pad{page}_rect{tab}", f"pad{page}_glow{tab}"))
        if page:
            pad.update(f"pad{page}_rect{item}" for item in ((7, 8) if page == 2 else (5, 6)))
    pad.add("pad2_glow7")
    if sorted(key for key, _ in geometry if key.startswith("pad")) != sorted(pad):
        raise ValueError("Check Academy datapad control, glow and Moves panel rectangles")
    rects = [(key, rect) for key, rect in geometry if key not in pad]
    # Original dials, selectors, tauntaun, AT-ST, swoop and Siege timer.
    walker = {k: v for k, v in rects if k.startswith("atsthud_")}
    if walker != {"atsthud_background": "5 378 100 100", "atsthud_outer_frame": "5 378 100 100",
                  "atsthud_left_pic": "10 388 90 80"}:
        raise ValueError("Check Academy AT-ST frame coordinates")
    if len(rects) != 26 + 3 + 6 + 3 + 47 + 3 or dict(rects).get("righthud") != "640 368 -112 112":
        raise ValueError("Check signed Academy frame and gauge coordinates")
    keys = re.findall(r'"(#str_\d+)"', source)
    if len(keys) != 112 or len(set(keys)) != len(keys):
        raise ValueError("Expected distinct Academy menu keys")
    with zipfile.ZipFile(game / "jkx.pk4") as package:
        for path in (ROOT / "content/jkx/strings").glob("*_jkx_classic.lang"):
            table = package.read(f"strings/{path.name}").decode("utf8").replace("\r\n", "\n")
            for label in range(91200108, 91200117):
                matches = re.findall(rf'^\s*"#str_{label}"[ \t]+(".*")$', table, re.M)
                if len(matches) != 1 or not json.loads(matches[0]).strip():
                    raise ValueError(f"{path.name} Academy datapad label {label}")
    holdables = (game / "def/jk3_holdables.def").read_text(encoding="utf8")
    labels = dict(re.findall(r'^"(ITEM_\w+)" "(#str_\d+)"$', holdables, re.M))
    if (set(labels) != {"ITEM_SHIELD", "ITEM_MEDPAC_BIG", "ITEM_EWEB_HOLDABLE", "ITEM_CLOAK", "ITEM_MEDPAC"}
            or len(set(labels.values())) != 5 or set(keys).intersection(labels.values())):
        raise ValueError("Check Academy holdable localization identifiers")
    for language in ("english", "french", "german", "spanish"):
        table = (game / f"strings/{language}_jk3_classic.lang").read_text(encoding="utf8")
        entries = re.findall(r'^"(#str_\d+)" (".*")$', table, re.M)
        if sorted(key for key, _ in entries) != sorted(keys) or not all(json.loads(value) for _, value in entries):
            raise ValueError(language)
        table = (game / f"strings/{language}_jk3_holdables.lang").read_text(encoding="utf8")
        entries = re.findall(r'^"(#str_\d+)" (".*")$', table, re.M)
        if sorted(key for key, _ in entries) != sorted(labels.values()) or not all(json.loads(value) for _, value in entries):
            raise ValueError(f"{language} holdables")
        table = (game / f"strings/{language}_jk3_selector.lang").read_text(encoding="utf8")
        entries = re.findall(r'^\s*"(#str_\d+)"[ \t]+(".*")$', table, re.M)
        if sorted(key for key, _ in entries) != [f"#str_{91200300 + i}" for i in range(15)] or not all(
                json.loads(value) for _, value in entries):
            raise ValueError(f"{language} Force selector")
    materials = (game / "materials/jk3/classic.mtr").read_text(encoding="utf8")
    media = re.findall(r'^"mtr_hud\d+" "([^"]+)"', source, re.M)
    declared = re.findall(r"^jk3/classic/\w+", materials, re.M)
    paths = re.findall(r"^map (textures/\S+)", materials, re.M)
    icons = {"jk3/classic/i_icon_" + name for name in ("seeker", "shieldwall", "big_bacta", "eweb", "cloak")}
    powers = ("lt_heal", "speed", "push", "pull", "lt_telepathy", "dk_grip", "dk_l1", "dk_rage",
              "lt_protect", "lt_absorb", "lt_healother", "dk_forceother", "dk_drain", "sight")
    icons.update(("jk3/classic/w_icon_duallightsaber", "jk3/classic/w_icon_saberstaff"))
    icons.update("jk3/classic/f_icon_" + name for name in powers)
    for title in ("jk2", "jk3"):
        roll = (game / f"def/{title}_credits.def").read_text(encoding="utf-8")
        credit_keys = re.findall(r'^"([^"]+)" ', roll, re.M)
        if len(set(credit_keys)) != len(credit_keys):
            raise ValueError(f"Duplicate {title} credit key")
        for counter in ("cards", "rows"):
            size = re.search(rf'^"{counter}" "(\d+)"', roll, re.M)
            if not size or int(size[1]) <= 0 or (counter == "cards" and '"card0"' not in roll):
                raise ValueError(f"Check {title} credit {counter}")
            if counter == "cards" and int(size[1]) != len(re.findall(r'^"card\d+" ', roll, re.M)):
                raise ValueError(f"Check {title} card count")
        if "(#CARD)" in roll or "George Lucas" not in roll or '"right' not in roll:
            raise ValueError(f"Check {title} credit roll")
        items = (game / f"materials/{title}/items.mtr").read_text()
        names = re.findall(rf"^{title}/items/(\w+)$", items, re.M)
        if not {"yellow_glow", "solidWhite_cull"}.issubset(names) or len(set(names)) != len(names):
            raise ValueError(f"Check {title} campaign pickup definitions")
        for path in re.findall(r"^map (textures/\S+)$", items, re.M):
            if not (game / path).is_file():
                raise FileNotFoundError(path)
        if title == "jk3":
            music = (game / "sound/jk3_credits.sndshd").read_text()
            for side, member in (("light", "endcredits"), ("dark", "vjun3/vjun3_explore")):
                sample = f"sound/jk3/music/{member}.wav"
                if f"sound/jk3/credits_{side}\n{{\n{sample}\n}}" not in music or (game / sample).stat().st_size <= 44:
                    raise ValueError("Check Academy ending music")
        targets = (game / f"materials/{title}/targeting.mtr").read_text()
        names = re.findall(rf"^{title}/classic/(\w+)$", targets, re.M)
        required = {"lock", "wedge", "binmask", "zoomwindow", "force_swirl", "c_zero", "c_nine"}
        required.add("lag")
        if title == "jk3":
            classic = (game / "materials/jk3/classic.mtr").read_text()
            if "menu_buttonback" in names or classic.count("jk3/classic/menu_buttonback\n") != 1:
                raise ValueError("Academy must have one Classic menu button background")
            required.update(("pduel_icon_double", "pduel_icon_lone"))
        else:
            required.add("menu_buttonback")
        portraits = (game / f"def/{title}mp_portraits.def").read_text()
        sheet = (game / f"materials/{title}/portraits.mtr").read_text()
        portrait_names = re.findall(rf"^({title}/portraits/\S+)$", sheet, re.M)
        bindings = re.findall(rf'"({title}/portraits/\S+)"', portraits)
        if not portrait_names or len(set(portrait_names)) != len(portrait_names) or sorted(portrait_names) != sorted(bindings):
            raise ValueError(f"Check {title} scoreboard portraits")
        if title == "jk3":
            for model in CUSTOM_SPECIES:
                body = (game / f"def/jk3_character_{model}.def").read_text()
                appearance = body.split(f"entityDef appearance_{model}\n", 1)[1].split("}", 1)[0]
                for group in ("head", "torso", "lower"):
                    parts = re.findall(rf'^"{group}_\d+" "(\w+)"$', appearance, re.M)
                    if not parts or any(f"jk3/portraits/{model}/{part}" not in bindings for part in parts):
                        raise ValueError(f"Check Academy custom portraits for {model}/{group}")
        for image in re.findall(r"^map (textures/\S+)", sheet, re.M):
            if not (game / image).is_file():
                raise FileNotFoundError(image)
        text = (game / f"materials/{title}/hud_text.mtr").read_text(encoding="utf8")
        for digit, number in enumerate("zero one two three four five six seven eight nine minus".split()):
            check_arena_image(game, text, f"{title}/hud/plum{digit}", f"jkx/gfx/2d/numbers/{number}")
        if not required.issubset(names) or len(names) != len(set(names)) or re.search(r"^map\s*$", targets, re.M):
            raise ValueError(f"Check {title} targeting shaders")
        sounds = (game / f"sound/{title}_targeting.sndshd").read_text()
        cues = re.findall(rf"^sound/{title}/\S+\.wav$", sounds, re.M)
        folders = ["weapons/rocket"]
        if title == "jk3":
            folders.append("vehicles/weapons/common")
        if sorted(cues) != sorted(f"sound/{title}/{folder}/{cue}.wav" for folder in folders
                                 for cue in ("tick", "lock")):
            raise ValueError(f"Check {title} lock cues")
        for path in [*cues, *re.findall(r"^map (\S+)$", targets, re.M)]:
            if not (game / path).is_file():
                raise FileNotFoundError(path)
    outcast = game / "materials/jk2/force_stars.mtr"
    for title in ("jk2", "jk3"):
        if (game / f"def/{title}mp_roster.def").is_file():
            net = (game / f"materials/{title}/disconnect.mtr").read_text(encoding="ascii")
            images = re.findall(r"^map (\S+)$", net, re.M)
            if not net.startswith(f"{title}/classic/net\n") or len(images) != 1 or not (game / images[0]).is_file():
                raise ValueError(f"Check {title} connection icon")
            disabled = (game / f"materials/{title}/enlightenment.mtr").read_text(encoding="ascii")
            for side in ("light", "dark"):
                name = f"mp_{side}_enlight_disable"
                if f"{title}/classic/{name}\n" not in disabled or not any(
                        Path(image).stem == name and (game / image).is_file()
                        for image in re.findall(r"^map (\S+)$", disabled, re.M)):
                    raise ValueError(f"Check {title} disabled {side} enlightenment")
    if outcast.is_file() and sorted(re.findall(r"^jk2/classic/f_icon_(\w+)", outcast.read_text(encoding="utf8"), re.M)) != sorted(powers):
        raise ValueError("Check Outcast arena Force selector icons")
    if not icons.issubset(declared) or len(set(declared)) != 120 or sorted(media) != sorted(declared) or len(paths) != len(media):
        raise ValueError("Check Academy material registration and preload list")
    for path in paths:
        if not (game / path).is_file():
            raise FileNotFoundError(path)
    print("Academy Classic assets verified", len(rects), "rectangles,", len(keys), "keys per language,",
          len(media), "materials,", sum(p.startswith("textures/jkx/") for p in paths), "shared images")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--menu-root", type=Path, help="check only menu exports in this jkx game directory")
    parser.add_argument("--title", choices=("jk2", "jk3"), help="limit isolated menu checks to one title")
    parser.add_argument("--saber-setup", action="store_true", help="check the staged Academy saber popup only")
    parser.add_argument("--controls", action="store_true", help="check the four staged controls layouts")
    args = parser.parse_args()
    if args.controls:
        check_controls(ROOT / ".install/jkx")
    elif args.saber_setup:
        check_saber_setup(ROOT / ".install/jkx")
    elif args.menu_root:
        check_menu(args.menu_root, args.title)
    elif args.title:
        parser.error("--title requires --menu-root")
    else:
        check(ROOT / ".install/jkx")
