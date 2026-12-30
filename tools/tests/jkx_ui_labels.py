# Copyright (C) 2026 JKX
"""Verify New and Play against the four main.menu button definitions."""
from pathlib import Path
import re
import sys
import unittest

TOOLS = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(TOOLS / "jkx/ui"), str(TOOLS / "ui")]
import build_retained_screens as ui
from labels import classic_button, classic_label
from panels import artwork


# JK2 assets2 ui/main.menu and assets1 ui/jk2mp/main.menu (newgamebutton).
# JK3 assets1 ui/main.menu (newgamebutton) and ui/jamp/main.menu (playbutton).
# The controls language bank maps MENUS1_NEW, MENUS2_PLAY, MENUS_NEW and
# MENUS_PLAY respectively. The 130x24 hit target is centered at textalignx 65.
KEYS = {"jk2sp": "#str_90070900", "jk2mp": "#str_90071200",
        "jk3sp": "#str_91210900", "jk3mp": "#str_91211200"}


def front_button(doc, variant):
    academy = variant.startswith("jk3")
    title = variant[:3]
    box = (36, 212, 130, 24) if academy else (115, 115, 130, 24)
    layers = [artwork(variant + "-glow", f"q4-decl/{title}/controls/menu_buttonback",
                      (-20, -2, 210, 32) if academy else (0, 0, 130, 24))]
    if academy:
        # jamp retains the NEW undertext behind PLAY at the SP position.
        layers.append(classic_label(variant + "-echo", KEYS["jk3sp"], (0, -18, 130, 24),
                                    14, (.02, 0, .33, 1)))
    return classic_button(doc, variant, KEYS[variant], "activate", box, 22 if academy else 18,
                          (1, .682, 0, 1) if academy else (.65, .65, 1, 1), highlights=layers)


class Labels(unittest.TestCase):
    def test_cjk_classic_choices(self):
        # These engine labels are also used by Classic. The saber chooser
        # indexes the palette by color ID and skips cyan in Outcast.
        root = TOOLS.parent / "content/jkx/strings"
        for language in ("chinese", "japanese", "korean"):
            source = (root / f"{language}_jkx_classic.lang").read_text(encoding="utf-8")
            labels = dict(re.findall(r'"#str_(\d+)"\s+"([^"\n]+)"', source))
            self.assertEqual(re.findall(r"%[sd]", labels["234224"]), ["%d", "%s"])
            self.assertEqual(re.findall(r"%[sd]", labels["234226"]), ["%s"])
            for key, count in (("41213", 8), ("232540", 3), ("229977", 9), ("234211", 3), ("234214", 3)):
                with self.subTest(language=language, key=key):
                    options = labels[key].split(";")
                    self.assertEqual(len(options), count)
                    self.assertTrue(all(item.strip() for item in options))

    def test_front(self):
        for variant, key in KEYS.items():
            with self.subTest(variant=variant):
                doc = ui.Document("test")
                button = front_button(doc, variant)
                academy = variant.startswith("jk3")
                self.assertEqual(button["properties"], ui.absolute(54, 318, 195, 36) if academy
                                 else ui.absolute(172.5, 172.5, 195, 36))
                control = button["control"]
                self.assertEqual((control["event"], control["label"]), ("activate", key))
                glow, *echo, caption = button["children"]
                props = caption["properties"]
                self.assertEqual(props["text"], ui.text(key))
                self.assertEqual(props["font-size"], ui.length(22 if academy else 18))
                self.assertEqual(props["color"], ui.colour([1, .682, 0, 1] if academy else [.65, .65, 1, 1]))
                self.assertEqual(props["text-align"], ui.keyword("center"))
                self.assertEqual(props["text-overflow"], ui.keyword("ellipsis"))
                self.assertEqual(props["line-height"], ui.length(36))
                self.assertEqual(glow["properties"]["left"], ui.length(-30 if academy else 0))
                self.assertEqual(glow["properties"]["width"], ui.length(315 if academy else 195))
                if academy:
                    self.assertEqual(echo[0]["properties"]["text"], ui.text("#str_91210900"))
                tracks = {t["id"]: t["tracks"] for t in doc.timelines.items}
                for state in ("default", "focus", "hover", "pressed", "disabled"):
                    hot = state in ("focus", "hover", "pressed")
                    values = {t["node"]: t["keys"][-1]["value"] for t in tracks[control["states"][state]]}
                    self.assertEqual(values[caption["id"]], ui.colour([1, 1, 1, 1]) if hot else props["color"])
                    for node in [glow, *echo]:
                        self.assertEqual(values[node["id"]], ui.number(int(hot)))

    def test_localization(self):
        with self.assertRaises(ValueError):
            classic_label("raw", "PLAY", (0, 0, 130, 24), 22, (1, 1, 1, 1))

    def test_academy_menus(self):
        root = TOOLS.parent / "content/jkx"
        required = set()
        for menu in (root / "guis/menu").rglob("*.rui"):
            required.update(re.findall(r"#str_912[0-9]+", menu.read_text(encoding="utf-8")))
        self.assertIn(KEYS["jk3sp"], required)
        # Many menu pages resolve a bank plus an index in the session or game.
        # Compare those keys and their argument lists without requiring retail files.
        languages = {p.name.removesuffix("_jkx.lang") for p in (root / "strings").glob("*_jkx.lang")}
        banks = {}
        for language in sorted(languages - {"english", "french", "german", "spanish"}):
            source = (root / f"strings/{language}_jkx_classic.lang").read_text(encoding="utf-8")
            entries = re.findall(r'^\s*"(#str_(?:912|9114)\d+)"\s+"([^"\n]+)"\s*$', source, re.M)
            table = dict(entries)
            with self.subTest(language=language):
                self.assertEqual(len(entries), len(table))
                self.assertFalse(required - table.keys())
                self.assertFalse([k for k, v in entries if not v.strip() or "\ufffd" in v])
                banks[language] = {k: re.findall(r"%[dis]|\\+[nt]", v) for k, v in entries
                                   if int(k[5:]) >= 91205000 or k.startswith("#str_9114")}
        # A clean checkout has no converted retail files. Still require the
        # complete shared inventory, including numbered argument slots.
        inventory = set().union(*banks.values())
        formats = {"#str_91210989": ["%d", "%s", "%s"], "#str_91211502": ["%s"],
                   "#str_91211503": ["%i"], "#str_91211504": ["%i"], "#str_91211506": ["%s"]}
        for language, bank in banks.items():
            with self.subTest(language=language):
                self.assertFalse(inventory - bank.keys())
                for key, arguments in formats.items():
                    self.assertEqual(bank[key], arguments)
        converted = TOOLS.parent / ".install/jkx/strings"
        for table in converted.glob("english_jk3*.lang"):
            for key, value in re.findall(r'"(#str_\d+)"\s+"([^"\n]*)"', table.read_text(encoding="utf-8-sig")):
                if key in inventory:
                    expected = re.findall(r"%[dis]|\\+[nt]", value)
                    for language, bank in banks.items():
                        self.assertEqual(bank[key], expected, f"{language} {key}")

    def test_supplemental_home_languages(self):
        root = TOOLS.parent / "content/jkx"
        home = (root / "guis/menu/jedi.rui").read_text(encoding="utf-8")
        # Retail supplies English, French, German and Spanish. The other
        # languages need JK control IDs even for the disconnected menus.
        required = set(re.findall(r"#str_(?:900|912)\d+", home))
        self.assertTrue(required.issuperset(KEYS.values()))
        languages = {p.name.removesuffix("_jkx.lang") for p in (root / "strings").glob("*_jkx.lang")}
        for language in sorted(languages - {"english", "french", "german", "spanish"}):
            with self.subTest(language=language):
                source = (root / f"strings/{language}_jkx_classic.lang").read_text(encoding="utf-8")
                keys = re.findall(r'^\s*"(#str_\d+)"\s+"[^"\n]*\S[^"\n]*"\s*$', source, re.M)
                self.assertEqual({key: keys.count(key) for key in required if keys.count(key) != 1}, {})


if __name__ == "__main__":
    unittest.main()
