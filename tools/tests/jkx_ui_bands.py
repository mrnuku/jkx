# Copyright (C) 2026 JKX
"""Verify Academy title bands and appearance-page transitions."""
import json
from pathlib import Path
import unittest


ROOT = Path(__file__).resolve().parents[2] / "content/jkx/guis"


def walk(node):
    yield node
    for child in node.get("children", ()):
        yield from walk(child)


class AcademyBands(unittest.TestCase):
    def test_retained_halves(self):
        for stem in ("hud/classic_controls", "hud/saber_campaign", "menu/jedi", "menu/multiplayer",
                     "menu/singleplayer", "menu/loadgame", "menu/settings", "menu/settings/controls",
                     "menu/touch/controls", "menu/touch/multiplayer", "menu/touch/loadgame"):
            with self.subTest(page=stem):
                source = (ROOT / (stem + ".rui")).read_text(encoding="utf-8")
                page = json.loads(source[source.index("{"):])
                fields = {b["node"]: b["value"] for b in page["bindings"] if b["property"] == "display"}
                for b in page["bindings"]:
                    if b["property"] == "image":
                        self.assertNotIn("menu_boxes_", str(b["value"]))
                ends = []
                if stem == "menu/settings" or stem.endswith("/loadgame"):
                    name = "jk3-setup-rail" if stem == "menu/settings" else "jk3-load-rail"
                    rail = next(n for n in walk(page["root"]) if n["id"] == name)
                    self.assertEqual([path["commands"][0]["points"][0][1] for path in rail["paths"]],
                                     [126 * 1.5, 150 * 1.5])
                    continue
                for item in walk(page["root"]):
                    if not item["id"].endswith("-bands"):
                        continue
                    if stem.startswith("menu/"):
                        self.assertEqual(fields[item["id"]]["args"][1:], ["block", "none"])
                    upper, lower = item["paths"]
                    for rail, top in ((upper, 119), (lower, 162)):
                        self.assertEqual(rail["fill"]["type"], "linear")
                        start, end = [cmd["points"][0] for cmd in rail["commands"][:2]]
                        self.assertEqual(start[1], {"fraction": top / 256})
                        self.assertEqual(end[1], start[1])
                    ends.append((start[0]["fraction"] * 512, end[0]["fraction"] * 512))
                self.assertEqual(set(ends), {(4, 512), (0, 507)})
                self.assertEqual(ends.count((4, 512)), ends.count((0, 507)))

    def test_academy_pages(self):
        for stem, frame in (("jedi", "jk3mp-front-canvas"), ("loadgame", "jk-load-frame"),
                            ("settings/controls", "jk3-bindings-arena-page"), ("settings", "jk3-setup-frame"),
                            ("multiplayer", "play-panel"), ("joingame", "arena-browser"),
                            ("createserver", "host-panel")):
            with self.subTest(page=stem):
                source = (ROOT / ("menu/" + stem + ".rui")).read_text(encoding="utf-8")
                page = json.loads(source[source.index("{"):])
                self.assertNotIn("q4-decl/jk3/controls/main_background", source)
                # The shared arena panels number their two title backdrops.
                sky = {"jedi": "jk3mp-front-sky", "multiplayer": "jk3-play-sky",
                       "joingame": "arena-browser-sky0", "createserver": "host-panel-sky0"}.get(stem, frame + "-sky")
                self.assertTrue(any(n["id"] == sky and n["type"] == "vector" for n in walk(page["root"])))
                timeline = next(t for t in page["timelines"] if t["id"] == frame + "-enter")
                self.assertEqual(len(timeline["tracks"]), 2)
                self.assertIn("motion_reduced", str(page["events"]["onActivate"]))
                self.assertIn(timeline["id"], str(page["events"]["onActivate"]))

    def test_outcast_settings_footer(self):
        source = (ROOT / "menu/settings.rui").read_text(encoding="utf-8")
        nodes = {item["id"]: item["properties"] for item in walk(json.loads(source[source.index("{"):])["root"])}
        for left, right in (("exit", "display"), ("back", "display"), ("display", "native")):
            button = nodes["jk2-setup-" + left]
            self.assertLessEqual(button["left"]["value"] + button["width"]["value"],
                                 nodes["jk2-setup-" + right]["left"]["value"])

    def test_control_key_columns(self):
        for stem in ("settings/controls", "touch/controls"):
            source = (ROOT / ("menu/" + stem + ".rui")).read_text(encoding="utf-8")
            nodes = {item["id"]: item["properties"] for item in walk(json.loads(source[source.index("{"):])["root"])}
            for tag in ("2", "2mp", "3", "3mp"):
                with self.subTest(page=stem, tag=tag):
                    name = "jk-bind-0-" + tag
                    row, keys = nodes[name], nodes[name + "-keys"]
                    self.assertLessEqual(row["left"]["value"] + row["width"]["value"], 960)
                    self.assertLessEqual(keys["left"]["value"] + keys["width"]["value"], row["width"]["value"])
                    # The stock Crouch list can include two keys and both pad buttons.
                    self.assertGreaterEqual(keys["width"]["value"], len("c LEFT CTRL JOY4 JOY20") * 11.5)
                    self.assertEqual(keys["text-overflow"]["value"], "ellipsis")
                    prefix = "jk" + tag[0] + "-bindings-" + ("arena-" if tag.endswith("mp") else "")
                    for group in ("3", "5"):
                        tab = nodes[prefix + group]
                        self.assertLessEqual(tab["left"]["value"] + tab["width"]["value"], row["left"]["value"])
                        for suffix in ("-label", "-selected"):
                            title = nodes[prefix + group + suffix]
                            if tag == "2":
                                self.assertEqual(title["white-space"]["value"], "normal")
                                self.assertLessEqual(2 * title["line-height"]["value"], tab["height"]["value"])
                            if tag.startswith("3"):
                                sample = "Poderes Fuerza 2" if tag == "3mp" else "TECLAS ACCESO RÁPIDO"
                                self.assertGreaterEqual(title["width"]["value"], len(sample) * 16)

    def test_creation_hit_regions(self):
        for stem in ("singleplayer", "multiplayer", "touch/multiplayer"):
            with self.subTest(page=stem):
                source = (ROOT / ("menu/" + stem + ".rui")).read_text(encoding="utf-8")
                page = json.loads(source[source.index("{"):])
                nodes = {n["id"]: n for n in walk(page["root"])}
                targets = [(b["node"], b["property"]) for b in page["bindings"]]
                self.assertEqual(len(targets), len(set(targets)))
                self.assertEqual(nodes["jaden-art3"]["type"], "vector")
                self.assertEqual(nodes["weapon-art0"]["type"], "vector")
                self.assertNotIn("jaden-scroll", nodes)
                if stem != "singleplayer":
                    self.assertEqual(page["events"]["jkRosterShow"][0]["then"],
                                     [{"op": "focus", "control": "roster-custom"}])
                    self.assertNotIn("weapon-hand2", nodes)
                    self.assertIn(("weapon-hand2-blue", "display"), targets)
                    self.assertIn(("weapon-hand2-hilts", "display"), targets)


class DialogPanels(unittest.TestCase):
    def panels(self, stem):
        text = (ROOT / (stem + ".rui")).read_text(encoding="utf-8")
        page = json.loads(text[text.index("{"):])
        for b in page["bindings"]:
            if b["property"] == "image":
                self.assertNotRegex(str(b["value"]), r"menu_box(?:red|1|_mp)")
        return {node["id"]: node for node in walk(page["root"])}

    def test_warning(self):
        for page, outcast, academy in (
                ("menu/settings", "jk2-setup-video1-warning", "jk3-setup-video1-warning"),
                ("hud/classic_controls", "jk2mp-setup-defaults-box", "jk3mp-setup-defaults-box")):
            nodes = self.panels(page)
            for box, alpha in ((outcast, .5), (academy, 1)):
                paths = nodes[box + "-fill"]["paths"]
                self.assertEqual(len(paths), 4)
                for path in paths:
                    self.assertFalse(path["antialias"])
                    self.assertEqual(path["blend"], "normal")
                    stops = path["fill"]["stops"]
                    self.assertEqual({stop["color"]["value"][3] for stop in stops}, {alpha})
                    self.assertGreater(stops[0]["color"]["value"][0], stops[-1]["color"]["value"][0])

    def test_screen(self):
        for stem in ("menu/createserver", "menu/touch/createserver"):
            nodes = self.panels(stem)
            for panel in ("arena-window-jo", "host-box0", "host-box1", "host-box2"):
                paths = nodes[panel + "-fill"]["paths"]
                self.assertEqual([p["blend"] for p in paths], ["multiply"] * 4 + ["additive"] * 4)
                for a, b in zip(paths[:4], paths[4:]):
                    self.assertEqual(a["commands"], b["commands"])
                    for x, y in zip(a["fill"]["stops"], b["fill"]["stops"]):
                        self.assertEqual(x["at"], y["at"])
                        for c, d in zip(x["color"]["value"][:3], y["color"]["value"][:3]):
                            self.assertAlmostEqual(c + d, 1)


if __name__ == "__main__":
    unittest.main()
