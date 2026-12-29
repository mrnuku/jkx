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
