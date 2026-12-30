# Copyright (C) 2026 JKX
"""Check Classic event routing and native widget contracts in the generated RUI files."""
import json
from pathlib import Path
import unittest


MENU = Path(__file__).resolve().parents[2] / "content/jkx/guis/menu"


def document(name):
    source = (MENU / (name + ".rui")).read_text(encoding="utf-8")
    return json.loads(source[source.index("{"):])


def walk(node):
    yield node
    for child in node.get("children", ()):
        yield from walk(child)


def evaluate(expr, state):
    """Only the predicates used by the sampled menu events."""
    if not isinstance(expr, dict):
        return expr
    if "state" in expr:
        return state[expr["state"]]
    args = [evaluate(x, state) for x in expr["args"]]
    match expr["op"]:
        case "==":
            return args[0] == args[1]
        case "!=":
            return args[0] != args[1]
        case "!":
            return not args[0]
        case "&&":
            return all(args)
        case "||":
            return any(args)
        case "select":
            return args[1] if args[0] else args[2]
        case _:
            raise ValueError(expr)


def route(page, event, *, snapshot=None, **values):
    state = {key: spec.get("initial") for key, spec in page["state"].items()}
    state.update(values)

    def steps(commands):
        for command in commands:
            if command["op"] == "if":
                branch = "then" if evaluate(command["condition"], state) else "else"
                yield from steps(command.get(branch, ()))
            elif command["op"] == "setState":
                state.update(command["values"])
            elif command["op"] == "focus":
                yield command["control"]
            elif command["op"] == "playTimeline":
                yield command["timeline"]

    actions = list(steps(page["events"][event]))
    if snapshot is not None:
        snapshot.update(state)
    return actions


class ClassicInteraction(unittest.TestCase):
    def test_campaign_rank_entry(self):
        page = document("singleplayer")
        nodes = {n["id"]: n for n in walk(page["root"])}
        for academy in (False, True):
            title = "jk3" if academy else "jk2"
            for reduced in (False, True):
                state = {"jk.open": True, "jk.academy": academy, "jk.home": True,
                         "motion_reduced": reduced}
                actions = route(page, "jk-newGame", **state)
                self.assertEqual(actions.count("jk2-frame-enter"), int(not academy and not reduced))
                self.assertEqual(actions.count("jkFirstGame"), int(academy and not reduced))
            self.assertEqual(nodes[title + "-rank-controls"]["modal"]["initialFocus"], title + "-rank1")
        self.assertEqual(nodes["jk2-art-menu3"]["type"], "vector")
        self.assertEqual(nodes["jk2-art-logo0"]["type"], "model")
        self.assertEqual(nodes["jk2-scenery"]["properties"]["pointer-events"]["value"], "none")

    def test_campaign_loading_frame(self):
        for name in ("academy_loading", "outcast_loading"):
            root = document(name)["root"]
            _, backdrop, frame = root["children"]
            self.assertEqual(backdrop["properties"]["image-fit"]["value"], "cover")
            self.assertEqual(frame["id"], "canvas")
            self.assertEqual(frame["properties"]["width"]["value"], 960)
            self.assertEqual(frame["properties"]["margin-left"]["value"], -480)

    def test_host_focus_and_motion(self):
        controls = {"create_start", "host-mode", "solo-mode"}
        cases = (
            (False, False, False, "Host", "create_start"),
            (True, False, False, "", "create_start"),
            (True, True, False, "Host", "create_start"),
            (True, False, False, "Host", "host-mode"),
            (True, False, True, "Host", "solo-mode"),
        )
        for name in ("createserver", "touch/createserver"):
            page = document(name)
            for academy in (False, True):
                for numeric, extended, solo, label, focus in cases:
                    for reduced in (False, True):
                        with self.subTest(page=name, academy=academy, numeric=numeric, extended=extended,
                                          solo=solo, label=label, reduced=reduced):
                            actions = route(page, "onActivate", **{
                                "create.draft.academy": academy, "create.draft.numeric": numeric,
                                "create.extended": extended, "create.solo": solo,
                                "create.host.label0": label, "motion_reduced": reduced})
                            self.assertEqual([a for a in actions if a in controls], [focus])
                            animate = focus != "create_start" and (academy or solo) and not reduced
                            self.assertEqual(actions.count("host-panel-enter"), int(animate))

    def test_browser_focus_and_motion(self):
        for name in ("joingame", "touch/joingame"):
            page = document(name)
            for classic, extended, label in ((True, False, "LAN"), (True, True, "LAN"),
                                            (True, False, ""), (False, False, "LAN")):
                visible = classic and not extended and bool(label)
                for reduced in (False, True):
                    with self.subTest(page=name, classic=classic, extended=extended, label=label, reduced=reduced):
                        actions = route(page, "onActivate", **{
                            "join.classic": classic, "join.info.academy": True, "join.extended": extended,
                            "join.browser.label0": label, "motion_reduced": reduced})
                        self.assertEqual(actions.count("arena-scan"), int(visible))
                        self.assertEqual(actions.count("join_newlist"), int(not visible))
                        self.assertEqual(actions.count("arena-browser-enter"), int(visible and not reduced))

    def test_home_switches(self):
        page = document("jedi")
        nodes = {n["id"]: n for n in walk(page["root"])}
        display = {b["node"]: b["value"] for b in page["bindings"] if b["property"] == "display"}
        # Session_PublishJediHome checks the sibling title and sibling mode
        # independently. A one-title install can still switch between SP and MP.
        for variant in ("jk2sp", "jk2mp", "jk3sp", "jk3mp"):
            for title in (False, True):
                for mode in (False, True):
                    state = {"jedi.variant": variant, "jedi.title": title, "jedi.mode": mode}
                    for action, enabled in (("title", title), ("mode", mode)):
                        key = f"{variant}-front-{action}"
                        self.assertEqual(evaluate(display[key], state), "block" if enabled else "none")
                        self.assertEqual(nodes[key]["control"]["event"], action)
                        self.assertNotIn(f"{variant}-quit-{action}", nodes)

    def test_home_and_quit(self):
        page = document("jedi")
        modals = {n["id"]: n["modal"] for n in walk(page["root"]) if "modal" in n}
        display = {b["node"]: b["value"] for b in page["bindings"] if b["property"] == "display"}
        # Interrupt an entrance with Back, then return immediately without
        # waiting for animation completion. Only the active pane owns focus.
        for variant in ("jk2sp", "jk2mp", "jk3sp", "jk3mp"):
            first = "play" if variant.endswith("mp") else "newGame"
            for reduced in (False, True):
                state = {"jedi.variant": variant, "motion_reduced": reduced}
                for event in ("onActivate", "jediQuit", "jediStay", "jediQuit", "jediStay"):
                    with self.subTest(variant=variant, event=event, reduced=reduced):
                        actions = route(page, event, snapshot=state, **state)
                        quitting = event == "jediQuit"
                        key = variant + ("-quit" if quitting else "-front")
                        visible = [k for k in modals if evaluate(display[k], state) == "block"]
                        self.assertEqual(visible, [key])
                        self.assertEqual(modals[key]["initialFocus"], key + "-" + ("stay" if quitting else first))
                        self.assertEqual(modals[key]["back"], "stay" if quitting else "escape")
                        entrances = [a for a in actions if a.endswith("-enter")]
                        self.assertEqual(entrances, [] if reduced else [key + "-canvas-enter"])

    def test_outcast_emblems(self):
        page = document("jedi")
        nodes = {n["id"]: n for n in walk(page["root"])}
        for mode, count in (("sp", 1), ("mp", 2)):
            for pane in ("front", "quit", "authors"):
                name = f"jk2{mode}-{pane}"
                self.assertEqual(nodes[name + "-menu3"]["type"], "vector")
                for i in range(count):
                    scene = nodes[f"{name}-logo{i}"]["scene"]
                    self.assertEqual(scene["rotation"], [0, 0, 0])
                    for reduced in (False, True):
                        speed = evaluate(scene["rotationSpeed"], {"motion_reduced": reduced})
                        self.assertEqual(speed, 0 if reduced else 20)

    def test_transition_rest_pose(self):
        # A reduced-motion opening may skip the timeline altogether. Its
        # authored pose must match the endpoint after a normal opening.
        for name in ("jedi", "settings", "settings/controls", "loadgame", "singleplayer", "multiplayer",
                     "createserver", "joingame"):
            page = document(name)
            self.assertEqual(page["state"]["motion_reduced"]["cvar"], "ui_retainedReducedMotion")
            nodes = {n["id"]: n for n in walk(page["root"])}
            for timeline in page["timelines"]:
                if not timeline["id"].endswith("-enter") or timeline["id"] == "create-tab-enter":
                    continue
                for track in timeline["tracks"]:
                    with self.subTest(page=name, track=track["node"], prop=track["property"]):
                        rest = nodes[track["node"]]["properties"][track["property"]]
                        self.assertEqual(track["keys"][-1]["value"], rest)

    def test_dropdown_bindings(self):
        for name in ("settings", "singleplayer"):
            page = document(name)
            nodes = {n["id"]: n for n in walk(page["root"])}
            choices = {n["id"]: n["control"] for n in nodes.values()
                       if n.get("control", {}).get("role") == "choice" and
                       n["control"].get("action", "").startswith(("jk", "encounters-"))}
            expected = ({"jkQuality", "jkShadow", "jkSun", "jkAA", "jkLanguage", "jkFootsteps", "jkVoice"}
                        if name == "settings" else {"encounters-density", "encounters-variety", "encounters-equipment"})
            self.assertLessEqual(expected, {c["action"] for c in choices.values()})
            for key, choice in choices.items():
                with self.subTest(control=key):
                    action = page["actions"][choice["action"]]
                    self.assertEqual(action["input"], "number")
                    self.assertEqual(action["arguments"]["value"], {"input": "value"})
                    if name == "settings":
                        self.assertEqual(action["operation"], "session.menuValue")
                        self.assertEqual(action["arguments"]["command"], choice["action"])
                    else:
                        self.assertEqual(action["operation"], "ui.state.set")
                        self.assertEqual(action["arguments"]["key"], choice["value"]["state"])
                    # The engine measures the owning panel and consumes its
                    # scrollbar directly. Options must not steal control focus.
                    self.assertNotEqual(key, choice["placementBounds"])
                    self.assertIn(key, {n["id"] for n in walk(nodes[choice["placementBounds"]])})
                    popup = nodes[choice["parts"]["popup"]]
                    self.assertFalse(any("control" in n for n in walk(popup)))
                    options = choice["options"]
                    self.assertEqual(len(options), len({o["value"] for o in options}))
                    if choice["action"] == "jkLanguage":
                        self.assertLess(choice["visibleRows"], len(options))
                        self.assertEqual(choice["scrollbar"]["lineStep"],
                                         nodes[options[0]["node"]]["properties"]["height"]["value"])
                    if choice["action"] == "jkSun":
                        selected = evaluate(choice["value"], {"jk.gfx.sun": 1536})
                        self.assertEqual([o["value"] for o in options if not o.get("enabled", True)], [selected])


if __name__ == "__main__":
    unittest.main()
