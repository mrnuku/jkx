# Copyright (C) 2026 JKX
"""Check retained JKX settings in desktop and touch documents without a renderer."""
import json
from pathlib import Path
import re
import unittest


ROOT = Path(__file__).resolve().parents[2] / "content"


def read(path):
    source = path.read_text(encoding="utf-8")
    return json.loads(source[source.index("{"):])


def walk(node):
    yield node
    for child in node.get("children", ()):
        yield from walk(child)


class SecondaryMenus(unittest.TestCase):
    def test_no_campaign_title_switch(self):
        page = read(ROOT / "jkx/guis/menu/singleplayer.rui")
        self.assertNotIn("jk.both", page["state"])
        self.assertTrue({"jkAcademy", "jkOutcast"}.isdisjoint(page["events"]))
        for item in walk(page["root"]):
            self.assertFalse(item.get("id", "").endswith("-switch"))

    def test_siege_round(self):
        page = read(ROOT / "jkx/guis/hud/classic_round.rui")
        nodes = {item["id"]: item for item in walk(page["root"])}
        bindings = {(b["node"], b["property"]): b["value"] for b in page["bindings"]}
        for key in ("title", "message", "okay"):
            self.assertEqual(page["state"][key]["type"], "string")
            self.assertEqual(bindings[key + "-text", "text"], {"state": key})
            if key != "okay":
                self.assertEqual(bindings[key + "-shadow", "text"], {"state": key})
        # ui/jamp/siege_msg.menu allocates 200 of 640 units to the message.
        # Keep the translated paragraph above the button even at full height.
        body = nodes["message-text"]["properties"]
        self.assertEqual(body["white-space"]["value"], "pre-wrap")
        self.assertEqual(body["text-align"]["value"], "center")
        self.assertEqual(body["width"]["unit"], "%")
        self.assertAlmostEqual(body["width"]["value"], 200 * 100 / 640)
        button = nodes["button-glow"]["properties"]
        self.assertAlmostEqual(body["top"]["value"] + body["height"]["value"],
                               button["top"]["value"], delta=.002)
        self.assertEqual(page["state"]["focus"], {"type": "boolean", "initial": False})
        self.assertEqual(bindings["button-glow", "display"],
                         {"op": "select", "args": [{"state": "focus"}, "block", "none"]})
        ink = bindings["okay-text", "color"]
        self.assertEqual([channel["args"] for channel in ink],
                         [[{"state": "focus"}, 1, c] for c in (.79, .64, .22, 1)])
        # Match the localized values to their specific publisher. The same
        # acceptance token appears independently on the class selector.
        source = (ROOT.parent / "src/game/jkx/jk3mp/hud/SiegeMenu.inl").read_text(encoding="utf-8")
        localized = re.findall(r'siegeDocument->SetStateString\(\s*"(\w+)"\s*,\s*'
                               r'common->GetLocalizedString\(\s*"(#str_\d+)"\s*\)\s*\)', source)
        self.assertIn(("title", "#str_91130335"), localized)
        self.assertIn(("okay", "#str_91206810"), localized)
        fields = re.findall(r'siegeDocument->SetState(String|Bool)\(\s*"(\w+)"\s*,', source)
        self.assertIn(("String", "message"), fields)
        self.assertIn(("Bool", "focus"), fields)

    def test_slider_parts(self):
        for key, count in (("menu/settings", 10), ("menu/settings/controls", 8), ("menu/touch/controls", 8)):
            page = read(ROOT / f"jkx/guis/{key}.rui")
            nodes = {item["id"]: item for item in walk(page["root"])}
            knobs = [name[:-5] for name in nodes if name.endswith("-knob") and name.startswith("jk")]
            self.assertEqual(len(knobs), count)
            for name in knobs:
                rail = nodes[name + "-rail"]["paths"]
                self.assertEqual(rail[0]["fillRule"], "evenodd")
                self.assertEqual(len(rail), 19)
                self.assertEqual([p["id"] for p in nodes[name + "-knob"]["paths"]], ["bar5", "bar7", "bar9"])

    def test_charge_window(self):
        page = read(ROOT / "jkx/guis/hud/status_optics.rui")
        nodes = {item["id"]: item for item in walk(page["root"])}
        clip = nodes["charge-clip"]
        self.assertEqual(clip["properties"]["overflow"]["value"], "hidden")
        self.assertEqual(clip["children"][0]["id"], "charge-glow")
        arc = nodes["charge-glow"]["paths"][0]
        self.assertEqual(arc["fill"]["type"], "linear")
        opacity = [stop["color"]["value"][3] for stop in arc["fill"]["stops"]]
        self.assertEqual(opacity, sorted(opacity))
        self.assertEqual(opacity[-1], 1)

    def test_classic_scrollbar(self):
        page = read(ROOT / "jkx/guis/menu/loadgame.rui")
        nodes = {item["id"]: item for item in walk(page["root"])}
        control = nodes["jk-scroll"]["control"]
        self.assertEqual(control["role"], "scrollbar")
        self.assertEqual(control["parts"]["thumb"], "jk-scroll-thumb")
        self.assertEqual(nodes["jk-scroll-grip"]["type"], "image")
        for title in ("jk2", "jk3"):
            rail = nodes["jk-scroll-rail-" + title]["paths"][0]
            self.assertEqual(rail["fill"]["type"], "linear")
            self.assertEqual(rail["blend"], "additive")
            for direction in ("up", "down"):
                node = nodes["jk-scroll-" + direction + "-" + title]
                arrow = node["paths"][-1]
                self.assertEqual(node["type"], "vector")
                self.assertEqual(sum(cmd["op"] == "move" for cmd in arrow["commands"]),
                                 2 if title == "jk2" else 1)
                self.assertEqual(node["properties"]["pointer-events"]["value"], "none")
        line = nodes["jk2-load-menu_line-jk2"]["paths"][-1]
        self.assertEqual(line["commands"][2]["points"][0][1], {"fraction": .5})

    def test_dynamic_lists(self):
        for stem, sample in (
            ("classic_controls", ("header-jk2", "rules-scrollbar-jk2", "jk3sp-storage-up-jk3")),
            ("classic_siege", ("feed0-left-jk3", "feed1-track-jk3", "scrollbar_arrow_up_a-jk3")),
            ("saber_setup", ("single-up-jk3", "primary-track-jk3", "secondary-down-jk3")),
            ("mission_loadout", ("upArrow", "scrollTrack2", "downArrow2")),
            ("mission_select", ("upArrow", "scrollTrack", "downArrow")),
            ("force_allocation", ("fcf-up-jk2", "fcf-up-jk3")),
        ):
            with self.subTest(page=stem):
                page = read(ROOT / f"jkx/guis/hud/{stem}.rui")
                nodes = {item["id"]: item for item in walk(page["root"])}
                for key in sample:
                    self.assertEqual(nodes[key]["type"], "vector")
                for binding in page["bindings"]:
                    if binding["property"] == "image":
                        self.assertNotIn(binding["value"].get("state") if isinstance(binding["value"], dict) else None,
                                         ("scrollbar", "menu_line", "scrollbar_arrow_up_a", "scrollbar_arrow_dwn_a",
                                          "scrollbar_arrow_left", "scrollbar_arrow_right"))
                if stem == "force_allocation":
                    bindings = {b["id"]: b["value"] for b in page["bindings"]}
                    self.assertEqual(bindings["fcf-up-jk3.visible"]["args"][0], {"state": "academy"})
                    self.assertEqual(bindings["fcf-up-jk2.visible"]["args"][0]["op"], "!")

    def test_player_lists(self):
        page = read(ROOT / "jkx/guis/hud/player_setup.rui")
        nodes = {item["id"]: item for item in walk(page["root"])}
        bindings = {b["id"]: b["value"] for b in page["bindings"]}
        for profile in ("outcast", "academy", "custom", "campaign"):
            for front in (False, True) if profile in ("custom", "campaign") else (False,):
                group = profile + ("-front" if front else "-back")
                condition = bindings[group + ".show"]["args"][0]
                self.assertEqual(condition["op"], "&&")
                self.assertEqual(condition["args"], [
                    {"op": "==", "args": [{"state": "profile"}, profile]},
                    {"op": "==", "args": [{"state": "foreground"}, front]},
                ])
        for role, count in (("heads2", 6), ("heads3", 18), ("head", 4), ("torso", 4), ("lower", 4), ("tint", 9)):
            for i in range(count):
                self.assertIn(f"{role}-cell{i}-selection", nodes)
                self.assertIn(f"{role}_icon{i}", page["state"])
            self.assertNotIn(f"{role}-cell{count}-selection", nodes)
        for role in ("heads2", "heads3", "head", "torso", "lower", "tint"):
            self.assertEqual(bindings[role + ".show"]["args"][0], {"state": role + "_visible"})
            start, track, end, thumb = nodes[role]["children"]
            self.assertEqual([start["type"], track["type"], end["type"], thumb["type"]],
                             ["vector", "vector", "vector", "image"])
            prop = ".top" if role == "heads3" else ".left"
            self.assertIn({"state": role + "_thumb"}, bindings[thumb["id"] + prop]["args"][0]["args"])

    def test_credit_window(self):
        page = read(ROOT / "jkx/guis/hud/status_credits.rui")
        bindings = {b["id"]: b["value"] for b in page["bindings"]}
        self.assertEqual(bindings["roll.alpha"], {"state": "alpha"})
        for i in range(96):
            key = f"line{i}"
            self.assertEqual(bindings[key + ".text"], {"state": key})
            self.assertEqual(bindings[key + ".show"]["args"],
                             [{"op": ">", "args": [{"state": "lines"}, i]}, "block", "none"])
            self.assertIn({"state": f"top{i}"}, bindings[key + ".top"]["args"])
            self.assertEqual(bindings[key + ".align"]["args"][1], "left")
            self.assertEqual(bindings[key + ".align"]["args"][2]["args"][1:], ["right", "center"])

    def test_variant_precedence(self):
        # UI_RetainedVariantPath resolves touch/<basename>.rui first, even
        # when only a lower-priority pack supplied that variant.
        menus = ROOT / "jkx/guis/menu"
        upstream = ROOT / "baseoq4/pak0/guis/menu/touch"
        for document in menus.rglob("*.rui"):
            if document.parent.name == "touch" or not (upstream / document.name).is_file():
                continue
            with self.subTest(page=document.name):
                touch = menus / "touch" / document.name
                self.assertTrue(touch.is_file(), f"stock touch file hides {document}")
                desktop, mobile = read(document), read(touch)
                self.assertEqual(desktop["id"], mobile["id"])
                for key, spec in desktop["state"].items():
                    if key.startswith(("jk.", "join.classic", "play.classic", "create.draft", "mp.crosshair_count")):
                        self.assertEqual(mobile["state"][key]["type"], spec["type"])

    def test_touch_hub_is_a_sibling(self):
        for page, stage, condition in (("singleplayer", "jk-campaign", "jk.opened"),
                                       ("touch/multiplayer", "play-screen", "play-screen.show")):
            with self.subTest(page=page):
                document = read(ROOT / "jkx/guis/menu" / (page + ".rui"))
                children = document["root"]["children"]
                self.assertIn("touch", [child["id"] for child in children])
                self.assertIn(stage, [child["id"] for child in children])
                values = {b["id"]: b["value"] for b in document["bindings"]}
                self.assertIn({"op": "!", "args": [values[condition]["args"][0]]},
                              values["touch.display"]["args"][0]["args"])

    def test_touch_video_warning(self):
        page = read(ROOT / "jkx/guis/menu/touch/system.rui")
        nodes = {item["id"]: item for item in walk(page["root"])}
        for title in (2, 3):
            name = f"jk{title}-warning"
            self.assertEqual(nodes[name]["properties"]["overflow"]["value"], "auto")
            self.assertLessEqual(nodes[name + "-frame"]["properties"]["width"]["value"], 336)
            for action in ("applyExit", "discard"):
                button = nodes[name + "-" + action]
                self.assertGreaterEqual(button["properties"]["height"]["value"], 48)
                self.assertEqual(button["control"]["event"], action)
                self.assertIn(action, page["events"])

    def test_touch_welcome(self):
        page = read(ROOT / "jkx/guis/menu/touch/mp_welcome.rui")
        self.assertNotIn("canvas", page)
        row = next(item for item in walk(page["root"]) if item["id"] == "settings-crosshair")
        self.assertEqual(row["control"]["maximumValue"], {"state": "mp.crosshair_count"})

    def settings(self, page, row):
        for folder in ("settings", "touch"):
            path = Path("guis/menu") / folder / (page + ".rui")
            with self.subTest(path=path):
                document = read(ROOT / "jkx" / path)
                stock = read(ROOT / "baseoq4/pak0" / path)
                nodes = {item["id"]: item for item in walk(document["root"])}
                if folder == "touch":
                    self.assertNotIn("canvas", document)
                    props = nodes[row]["properties"]
                    self.assertGreaterEqual(props["height"]["value"], 48)
                    width = sum(props[key]["value"] for key in ("margin-left", "width", "margin-right"))
                    self.assertLessEqual(width, 360 - 24)
                yield document, nodes, stock

    def test_crosshair_count(self):
        row = "game_crosshair"
        count = "game.crosshairCount"
        for page, nodes, stock in self.settings("game", row):
            self.assertNotIn(count, stock["state"])
            self.assertEqual(page["state"][count]["type"], "number")
            self.assertEqual(nodes[row]["control"]["maximumValue"], {"state": count})

    def test_enhancement_budget(self):
        row = "settings_enhancement_budget"
        for page, nodes, stock in self.settings("system", row):
            self.assertNotIn("cvar.jkx_enhancementBudget", stock["state"])
            control = nodes[row]["control"]
            self.assertEqual(control["value"], {"state": "cvar.jkx_enhancementBudget"})
            self.assertEqual(page["actions"][control["action"]]["arguments"]["cvar"], "jkx_enhancementBudget")
            self.assertEqual([o["value"] for o in control["options"]], [0, 1, 2])
            self.assertTrue(all(o["label"].startswith("#str_") for o in control["options"]))
            display = next(b for b in page["bindings"] if b["node"] == row and b["property"] == "display")
            self.assertEqual(display["value"]["args"], [
                {"op": "&&", "args": [{"state": "cvar.jkx_enhancementAvailable"},
                                      {"op": "==", "args": [{"state": "cvar.fs_game"}, "jkx"]}]},
                "block", "none"])


if __name__ == "__main__":
    unittest.main()
