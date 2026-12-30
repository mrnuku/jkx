# Copyright (C) 2026 JKX
"""Check the retained Classic highlights and their animated counterparts."""
import json
from pathlib import Path
import unittest

GUI = Path(__file__).resolve().parents[2] / "content/jkx/guis"


def walk(node):
    yield node
    for child in node.get("children", []):
        yield from walk(child)


class MenuFocus(unittest.TestCase):
    def test_flat_bank(self):
        for path in (GUI / "menu").rglob("*.rui"):
            self.assertNotRegex(path.read_text(encoding="utf-8"),
                                r'q4-decl/jk[23]/controls/menu_(?:buttonback|blendbox)"', str(path))

    def test_setup_falloff(self):
        text = (GUI / "menu/settings.rui").read_text(encoding="utf-8")
        page = json.loads(text[text.index("{"):])
        nodes = {n["id"]: n for n in walk(page["root"])}
        gates = {b["node"] for b in page["bindings"] if b["property"] == "display"}
        for title in ("jk2", "jk3"):
            for name in ("setup-new-glow-menu_buttonback", "setup-menu_blendbox-menu_blendbox"):
                strip = f"{title}-{name}"
                if title == "jk2":
                    self.assertIn(strip, gates)
                    light = nodes[strip + "-light"]
                else:
                    self.assertIn("jk3-setup-frame", gates)
                    light = nodes[strip.rsplit("-menu_", 1)[0]]
                    self.assertEqual(light["type"], "vector")
                color = light["paths"][0]
                mask = light["mask"]["paths"][0]
                self.assertEqual(color["blend"], "additive")
                self.assertEqual(color["fill"]["type"], "linear")
                self.assertEqual(mask["fill"]["type"], "linear")
                self.assertNotEqual(mask["fill"]["to"], color["fill"]["to"])

    def test_layered_materials(self):
        host = (GUI / "menu/createserver.rui").read_text(encoding="utf-8")
        self.assertIn("q4-decl/jk2/controls/menu_blendbox3", host)
        self.assertIn("-menu_blendbox-light", host)
        for page, bank in (("force_allocation", "hud/player"), ("saber_setup", "saber_menu")):
            self.assertIn(f"/{bank}/menu_buttonback", (GUI / f"hud/{page}.rui").read_text(encoding="utf-8"))


if __name__ == "__main__":
    unittest.main()
