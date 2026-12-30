# Copyright (C) 2026 JKX
"""Classic retained input and geometry contracts. No OS events or game launch."""
from itertools import product
import unittest

from jkx_classic_interaction import document, evaluate, route, walk


def prop(node, key):
    return node["properties"][key]["value"]


def reachable(points, first):
    """Interaction::Toward scores eligible controls by distance along each axis."""
    seen = {first}
    pending = [first]
    while pending:
        start = points[pending.pop()]
        for axis, sign in product((0, 1), (-1, 1)):
            scores = {}
            for name, point in points.items():
                forward = sign * (point[axis] - start[axis])
                if forward > .001:
                    scores[name] = forward**2 + 4 * (point[1-axis] - start[1-axis])**2
            if scores:
                target = min(scores, key=scores.get)
                if target not in seen:
                    seen.add(target)
                    pending.append(target)
    return seen


class ClassicAccess(unittest.TestCase):
    def test_advanced_languages(self):
        setup = {node["id"]: node for node in walk(document("settings")["root"])}
        for path in ("settings/game", "touch/game"):
            nodes = {node["id"]: node for node in walk(document(path)["root"])}
            options = nodes["game_language"]["control"]["options"]
            self.assertEqual(len(options), 15)
            for option in options:
                self.assertEqual(prop(nodes[option["parts"]["label"]], "text"), option["label"])
            for title, mode in product(("jk2", "jk3"), ("", "arena-")):
                classic = setup[f"{title}-setup-{mode}options-51"]["control"]["options"]
                self.assertEqual([(o["value"], o["label"]) for o in options],
                                 [(o["value"], o["label"]) for o in classic])

    def test_home(self):
        page = document("jedi")
        nodes = {n["id"]: n for n in walk(page["root"])}
        visible = {b["node"]: b["value"] for b in page["bindings"] if b["property"] == "display"}
        for variant in ("jk2sp", "jk2mp", "jk3sp", "jk3mp"):
            for switch_title, switch_mode, reduced in product((False, True), repeat=3):
                state = {"jedi.variant": variant, "motion_reduced": reduced, "jedi.title": switch_title,
                         "jedi.mode": switch_mode}
                for event, pane in (("onActivate", "front"), ("jediQuit", "quit"), ("jediStay", "front")):
                    panel = variant + "-" + pane
                    actions = route(page, event, snapshot=state, **state)
                    self.assertEqual(actions.count(panel + "-canvas-enter"), int(not reduced))
                    modal = nodes[panel]["modal"]
                    canvas = nodes[panel + "-canvas"]
                    self.assertEqual([prop(canvas, k) for k in ("width", "height", "left", "margin-left")],
                                     [960, 720, 50, -480])
                    controls = [n for n in walk(canvas) if "control" in n and
                                evaluate(visible.get(n["id"], "block"), state) != "none"]
                    # Check mouse/touch hit centers against every control, including
                    # transparent logos. Keyboard arrows and D-pad share Toward.
                    boxes = {}
                    for n in controls:
                        key = n["id"]
                        self.assertIn(n["control"]["event"], page["events"])
                        states = n["control"]["states"]
                        self.assertNotEqual(states["default"], states["hover"])
                        self.assertNotEqual(states["default"], states["focus"])
                        boxes[key] = tuple(prop(n, k) for k in ("left", "top", "width", "height"))
                        for label in (c for c in walk(n) if c["type"] == "text"):
                            self.assertEqual(prop(label, "text-overflow"), "ellipsis")
                            self.assertEqual(prop(label, "pointer-events"), "none")
                    for width, height in ((960, 720), (1280, 720), (1680, 720), (3840, 2160)):
                        scale = height / 720
                        points = {}
                        for key, (x, y, w, h) in boxes.items():
                            cx, cy = x + w / 2, y + h / 2
                            hits = [k for k, (l, t, a, b) in boxes.items() if l <= cx < l+a and t <= cy < t+b]
                            self.assertEqual(hits, [key])
                            left = width / 2 + (x - 480) * scale
                            self.assertTrue(0 <= left < left + w * scale <= width and 0 <= y < y+h <= 720, key)
                            points[key] = left + w * scale / 2, cy * scale
                        self.assertSetEqual(reachable(points, modal["initialFocus"]), set(points))

    def test_touch_routes(self):
        for name in ("settings/controls", "settings/game", "settings/system", "createserver", "joingame",
                     "loadgame", "mp_welcome", "msgbox", "multiplayer"):
            desktop = document(name)
            touch = document("touch/" + name.split("/")[-1])

            def controls(page):
                return {n["id"]: n["control"] for n in walk(page["root"]) if
                        "control" in n and n["id"].startswith(("jk", "host-", "arena-", "quick-", "solo-"))}

            self.assertEqual(controls(desktop), controls(touch), name)
            for n in walk(touch["root"]):
                if "modal" in n:
                    self.assertIn(n["modal"]["initialFocus"], {c["id"] for c in walk(n) if "control" in c})
                    self.assertIn(n["modal"]["back"], touch["events"])
            # Motion::SetReducedMotion snaps nonessential transforms to
            # their rest pose. No essential track should move a control.
            for timeline in touch.get("timelines", []):
                if timeline.get("essential"):
                    self.assertFalse(any(t["property"] in ("left", "top", "transform")
                                         for t in timeline["tracks"]), timeline["id"])

    def test_choice_clipping_and_scroll(self):
        for name in ("settings", "singleplayer", "multiplayer", "createserver", "joingame",
                     "touch/multiplayer", "touch/createserver", "touch/joingame"):
            nodes = {n["id"]: n for n in walk(document(name)["root"])}
            choices = {k: n["control"] for k, n in nodes.items() if n.get("control", {}).get("role") == "choice"
                       and n["control"].get("action", "").startswith(("jk", "encounters-"))}
            self.assertTrue(choices, name)
            for key, choice in choices.items():
                with self.subTest(page=name, control=key):
                    parts = choice["parts"]
                    value, viewport, popup = (nodes[parts[k]] for k in ("value", "viewport", "popup"))
                    self.assertLessEqual(prop(value, "left") + prop(value, "width"), prop(nodes[key], "width"))
                    self.assertLessEqual(prop(viewport, "width"), prop(popup, "width"))
                    self.assertLessEqual(prop(viewport, "height"), prop(popup, "height"))
                    step = choice["scrollbar"]["lineStep"]
                    self.assertGreaterEqual(prop(viewport, "height"), choice["visibleRows"] * step)
                    self.assertEqual(prop(viewport, "height") % step, 0)
                    labels = [value]
                    if key.startswith("encounters-"):
                        caption = nodes[key + "-caption"]
                        self.assertLess(prop(caption, "left") + prop(caption, "width"), prop(value, "left"))
                        labels.append(caption)
                    for option in choice["options"]:
                        self.assertEqual(prop(nodes[option["node"]], "height"), step)
                        labels.append(nodes[option["parts"]["label"]])
                    for label in labels:
                        self.assertEqual([prop(label, k) for k in ("white-space", "overflow", "text-overflow")],
                                         ["nowrap", "hidden", "ellipsis"], label["id"])


if __name__ == "__main__":
    unittest.main()
