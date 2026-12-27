"""Classic campaign selection on the retained Single Player page."""

from build_retained_screens import (FULL, absolute, colour, group, keyword, label, length,
                                    number, picture, typeface)
from retained_join_game import _and, _eq, _not, _s, _sel


def new_game(doc):
    for field in ("open", "both", "academy"):
        doc.state["jk." + field] = {"type": "boolean", "initial": False}
    doc.state["jk.rank"] = {"type": "number", "initial": 1}
    doc.session("campaignNew", "campaignNew")
    for event, changes in (("jkShow", {"jk.open": True}), ("jkHide", {"jk.open": False}),
                           ("jkOutcast", {"jk.academy": False}), ("jkAcademy", {"jk.academy": True})):
        doc.events[event] = [{"op": "setState", "values": changes}]
    doc.events["onDeactivate"].extend(doc.events["jkHide"])
    opened = _s("jk.open")
    academy = _s("jk.academy")

    def rect(x, y, w, h):
        return absolute(left=x * 1.5, top=y * 1.5, width=w * 1.5, height=h * 1.5)

    def image(node, path, props, visible):
        art = picture(node, "", {**props, "pointer-events": keyword("none")}, fit="fill")
        doc.bind(node + ".image", node, "image", _sel(visible, path, ""))
        return art

    panels = []
    for ja in (False, True):
        title = "jk3" if ja else "jk2"
        show = _and(opened, academy if ja else _not(academy))
        ink = [1, .682, 0, 1] if ja else [.65, .65, 1, 1]
        prefix = "q4-decl/" + title + "/controls/"
        # Retail newgame_first.menu uses videologo underneath its side strips.
        layers = [
            ("main_background", 0, 0, 640, 480), ("main_centerblue", 156, 154, 320, 240),
            ("videologo", 200, 144, 256, 256), ("menu_side_text", 0, 0, 160, 480),
            ("menu_side_text_right", 480, 0, 160, 480), ("menu_boxes_left", 0, 50, 320, 160),
            ("menu_boxes_right", 320, 50, 320, 160), ("jediacademy", 107, 8, 428, 112),
            ("menu_blendbox", 100, 164, 440, 16),
        ] if ja else [
            ("menu1", 0, 0, 640, 480), ("menu2", -425, -185, 1000, 1000),
            ("menu2b", -225, 15, 600, 600), ("menu3", 30, 0, 90, 480),
            ("menu4", 143, 12, 470, 93), ("menu_line", 125, 136, 500, 4),
            ("menu_blendbox", 150, 145, 450, 16),
        ]
        nodes = [image(title + "-" + name, "video/jk3/ja01.roq" if name == "videologo" else prefix + name,
                       rect(x, y, w, h), show) for name, x, y, w, h in layers]
        nodes.append(label(title + "-heading", "#str_989942" if ja else "#str_200000",
                           {**rect(*layers[-1][1:]), **typeface("profont", 18, 24, [1, 1, 1, 1]),
                            "text-align": keyword("center")}))

        def button(name, key, box, event, rank=None):
            ident = title + "-" + name
            bg = image(ident + "-bg", prefix + "menu_buttonback", {**FULL, "opacity": number(.55)}, show)
            text = label(ident + "-text", key, {**FULL, **typeface("profont", 20, box[3] * 1.5, ink),
                                               "text-align": keyword("center"), "pointer-events": keyword("none")})
            children = [bg, text]
            if rank is not None:
                marker = image(ident + "-selected", prefix + "menu_buttonback2", FULL,
                               _and(show, _eq(_s("jk.rank"), rank)))
                children.insert(1, marker)
                doc.events[event] = [{"op": "setState", "values": {"jk.rank": rank}}]
            states = doc.states(ident, {
                state: [(bg["id"], "opacity", number(1 if hot else .55)),
                        (text["id"], "color", colour([1, 1, 1, 1] if hot else ink))]
                for state, hot in (("default", False), ("hover", True), ("focus", True), ("pressed", True), ("disabled", False))
            })
            command = {"event": event} if event else {"action": "campaignNew"}
            return group(ident, rect(*box), children,
                         control={"role": "button", "label": key, "states": states, **command})

        for rank, y in enumerate((196, 243, 289, 335) if ja else (200, 240, 280, 320)):
            box = (225, y, 190, 40) if ja else (250, y, 250, 40)
            nodes.append(button("rank" + str(rank), f"#str_{989938 + rank}", box, title + "Rank" + str(rank), rank))
        nodes.append(button("back", "#str_230045", (59, 444, 130, 24), "jkHide"))
        other = button("switch", "#str_989944" if ja else "#str_989945", (224, 444, 192, 24),
                       "jkOutcast" if ja else "jkAcademy")
        other["properties"]["display"] = keyword("none")
        doc.bind(title + ".switch", other["id"], "display", _sel(_s("jk.both"), "block", "none"))
        nodes.append(other)
        nodes.append(button("start", "#str_989943", (455 if ja else 435, 444, 130, 24), None))
        frame = group(title + "-frame", {**absolute(top=0, width=960, height=720), "left": length(50, "%"),
                                         "margin-left": length(-480), "overflow": keyword("hidden")}, nodes)
        panels.append(group(title + "-new", {**FULL, "display": keyword("none"),
                                             "background-color": colour([0, 0, 0, 1])}, [frame],
                            modal={"initialFocus": title + "-rank1", "back": "jkHide"}))
        doc.bind(title + ".visible", title + "-new", "display", _sel(show, "block", "none"))
    doc.bind("jk.opened", "jk-campaign", "display", _sel(opened, "block", "none"))
    return group("jk-campaign", {**FULL, "display": keyword("none")}, panels)
