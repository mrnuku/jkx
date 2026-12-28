"""The retained Join Game sub-page, Multiplayer's server browser
(docs/dev/ui-visual-design.md sections 3, 6, 7, 8, 9 and 13; FLOW-050).

Built by tools/ui/build_retained_screens.py, which writes and checks it with
the other retained screens. JOIN GAME on the Multiplayer page goes one level
deeper to guis/menu/joingame.rui on the sub-page frame (retained_subpage);
Back climbs out onto JOIN GAME.

Modern streamlined Master-Detail layout:
- Expands smoothly across 4:3, 16:10, 16:9, 21:9 and 32:9 (up to 1400 dp max
  workspace width) while adapting to a vertical stacked deck in portrait/tall
  views (< 1:1) and enlarging targets/tiles for VR headsets (view.variant=="vr").
- Replaces wordy 2005 button stacks with a compact 2-row command & filter bar:
  * Row 1: INTERNET / LAN / FAVORITES segmented tabs, recessed inline Search
    bar (matching server name, map, mode or player/clan), crisp iconic utility
    buttons (Refresh, Get New List, Direct IP) with tooltips, and a 3-way View
    Switcher (Table / List / Graphical Tiles).
  * Row 2: Compact Game Type and Mod steppers, chamfered filter toggle chips
    (Not Full, Not Empty, No Password), compact Sort cycle + direction + reset
    icons, contextual Clear Filters icon, and quiet live server count / scan
    telemetry.
  * Flush 3 dp scan progress rail along the toolbar bottom (visible only while
    scanning).
- Three sleek view modes persisted in ui_browserView (0..2):
  * 0: Compact Table (aligned sortable columns, high-contrast selection rail,
       occupancy-colored player counts, 4-bar network quality + ping).
  * 1: Media List (chamfered strip cards with 45-degree masked map levelshot,
       two-tier telemetry and slim footer occupancy bar; column headers hide).
  * 2: Graphical Tiles (responsive multi-column chamfered card grid — 3 cols on
       16:9+, 2 cols on 4:3/portrait/VR/large text — with hero map banner, dark
       scrim, mode/ping/status overlays, full server name and occupancy bar).
- Docked right-hand Server Inspector (bottom horizontal deck in portrait)
  driven by join.selected (and live hover preview via join.detail while none is
  selected): hero chamfered map levelshot, full server name, IP with one-click
  Copy IP, player occupancy bar, connected player roster, server rules, and a
  clean non-wordy action footer (JOIN, SPECTATE, and a Star Favorite icon).
"""
from __future__ import annotations

import math

from build_retained_screens import (ACCEL, ASPECT_STATE, BOTTOM_TO_PAGE, CANVAS_W, CRUMB_SCALE, CRUMB_SLOT, CRUMB_SPAN,
                                    FULL, LARGER, MARKER, OLIVE, ORANGE, PAGE_TITLE_H, PAGE_TITLE_W, PROGRESS,
                                    RAIL_CARD, RAIL_DARK, SUBPAGE_SLOT, TEXT, TITLE_SLOT, TOP_TO_PAGE, TOP_TO_SUBPAGE,
                                    U, VALUE, VERB_JOIN, Document, absolute, action_plate, by_language, colour,
                                    confirmation, crumb_fits, crumb_transform, device_glyphs, fixed_text, font,
                                    framing_bands, group, keyword, label, length, linear, lit_field, marker_path,
                                    number, objectives_scrollbar, page_prompts, page_title, path, picture, rgb, solid,
                                    stroke, text_source, text_sum, text_times, text_width, track, transform, typeface,
                                    variant_is, vector)
from retained_create_server import text_row
from retained_mp_menus import dedupe_symbols, stack_row
from retained_saves import BACKING_ALPHA, ERROR, HEADING, PLACEHOLDER, backing, table_text
from retained_tooltips import CARD as TOOLTIP_CARD, ENTER as TOOLTIP_ENTER, LEAVE as TOOLTIP_LEAVE, STATE as TOOLTIP_STATE
from retained_tooltips import card as tooltip_card

JOIN_ROWS = 64                             # RETAINED_JOIN_ROWS in the session
DETAIL_PLAYERS = 11                        # RETAINED_JOIN_DETAIL_PLAYERS
DETAIL_SETTINGS = 8                        # RETAINED_JOIN_DETAIL_SETTINGS

REVEAL_MS = 120                            # row.reveal (section 8)
REVEAL_STAGGER_MS = 15
REVEAL_STAGGER_CAP_MS = 90

# The columns (exact order of RETAINED_JOIN_SORTS in Session_menu.cpp):
# (ident, serverSort_t index, heading key or None, legacy tab stop u, col width dp, verb)
COLUMNS = (
    ("fav", 6, None, 5.0, 24.0, "joinSortFavorite"),
    ("lock", 7, None, 26.0, 24.0, "joinSortLocked"),
    ("ded", 8, None, 47.0, 24.0, "joinSortDedicated"),
    ("name", 1, "#str_200036", 68.0, 0.0, "joinSortName"),         # flex-grow: 1
    ("ping", 0, "#str_200037", 279.0, 74.0, "joinSortPing"),
    ("rep", 10, None, 319.0, 24.0, "joinSortRepeater"),
    ("players", 2, "#str_200038", 340.0, 62.0, "joinSortPlayers"),
    ("type", 3, "#str_200039", 400.0, 124.0, "joinSortGameType"),
    ("map", 4, "#str_200040", 490.0, 146.0, "joinSortMap"),
)

SYMBOL = 16.0                              # dp: notice-layer symbol tile (exact upstream size)
CASE_GRAY, CASE_PANEL, POWER_GREEN = "#A5AAB5", "#394D52", "#18BE08"
TV_GRAY, TV_SCREEN, TV_BARS = "#ADAAA5", "#141414", ("#B4B45A", "#31DBA5", "#CE1052", "#08088A")

QUALITY_BARS = 4
QUALITY_COLORS = ("#E46D56", "#E3AD36", "#B5C784")         # status.error, status.warning, status.success
BAR_UNLIT = [1, 1, 1, 0.18]
OCC_EMPTY = [0.55, 0.58, 0.48, 0.72]                       # text.tertiary
OCC_ACTIVE = rgb(VALUE, 0.96)                              # bright amber for live matches
OCC_FULL = rgb("#E46D56", 0.95)                            # status.error for full servers

MOD_SPIN = ((88.0, "joinModPrevious", "previous"), (266.0, "joinModNext", "next"))
FAVORITE_KEYS = ("#str_200292", "#str_200293")             # ADD TO FAVORITES, REMOVE FAVORITE
SPECTATE_KEY = "#str_200195"                               # SPECTATE
TAG_KEYS = (
    ("internet", "#str_200033", "joinSourceInternet", False),
    ("lan", "#str_200034", "joinSourceLan", True),
)
FILTER_TAGS = (
    ("full", "#str_231296", "joinFilterFull", "join.filterFull"),
    ("empty", "#str_231297", "joinFilterEmpty", "join.filterEmpty"),
    ("password", "#str_231298", "joinFilterPassword", "join.filterPassword"),
)
FILTER_ALL_TYPES = "#str_231299"
GAMETYPE_SPIN = ("joinGameTypePrevious", "joinGameTypeNext")

ADDRESS_BYTES = 99
FIND_BYTES = 31
ENTRY_ROW = 24.0
STICK_GLYPH = 18.0

# Localization keys introduced for the streamlined browser
KEY_FAVORITES = "#str_234260"
KEY_SEARCH_HINT = "#str_234261"
KEY_VIEW_TABLE = "#str_234262"
KEY_VIEW_LIST = "#str_234263"
KEY_VIEW_TILES = "#str_234264"
KEY_COPY_IP = "#str_234265"
KEY_SORT_DEFAULT = "#str_234266"
KEY_SELECT_HEAD = "#str_234268"
KEY_SELECT_HINT = "#str_234269"
KEY_NO_PLAYERS = "#str_234270"
KEY_DIRECT_IP = "#str_234271"
KEY_SORT_TIP = "#str_234272"
KEY_SORT_REV_TIP = "#str_234273"
KEY_NO_FAV_HEAD = "#str_234274"
KEY_NO_FAV_BODY = "#str_234275"
KEY_MOD_SHORT = "#str_234277"

# Responsive layout tokens (dp)
ROW_H_TABLE = 30.0
ROW_H_TABLE_VR = 42.0
ROW_H_LIST = 68.0
ROW_H_LIST_VR = 80.0
TILE_H = 186.0
TILE_H_VR = 208.0
TILE_HERO_H = 104.0
TILE_HERO_H_VR = 114.0
MEDIA_THUMB_W = 94.0
MEDIA_THUMB_W_VR = 110.0


def _f(fraction: float, dp: float = 0.0) -> dict:
    return {"fraction": fraction, "dp": dp}


def _s(name: str) -> dict:
    return {"state": name}


def _eq(a, b) -> dict:
    return {"op": "==", "args": [a, b]}


def _ne(a, b) -> dict:
    return {"op": "!=", "args": [a, b]}


def _and(a, b) -> dict:
    return {"op": "&&", "args": [a, b]}


def _or(a, b) -> dict:
    return {"op": "||", "args": [a, b]}


def _not(a) -> dict:
    return {"op": "!", "args": [a]}


def _sel(cond, yes, no) -> dict:
    return {"op": "select", "args": [cond, yes, no]}


def circle_points(cx: float, cy: float, radius: float, start: float, end: float, steps: int) -> list:
    """Points along an arc, from `start` to `end` degrees (0 up, clockwise)."""
    return [(round(cx + radius * math.sin(math.radians(start + (end - start) * step / steps)), 3),
             round(cy - radius * math.cos(math.radians(start + (end - start) * step / steps)), 3)) for step in range(steps + 1)]


def star_points(cx: float, cy: float, outer: float, inner: float) -> list:
    points = []
    for index in range(10):
        radius = outer if index % 2 == 0 else inner
        angle = math.pi / 2 + index * math.pi / 5
        points.append((round(cx + radius * math.cos(angle), 3), round(cy - radius * math.sin(angle), 3)))
    return points


def symbol(ident: str, kind: str, opacity: float = 1) -> dict:
    """A server-list symbol on its tile (section 9: a small dark tile with a
    cut upper-leading corner, part of the symbol), SYMBOL dp square: kept
    byte-identical for retained_notices.py."""
    s = SYMBOL
    paths = [path("tile", [(3, 0), (s, 0), (s, s), (0, s), (0, 3)], fill=solid([0, 0, 0, 0.5]))]
    if kind == "fav":
        points = []
        for index in range(10):
            radius = 6.2 if index % 2 == 0 else 2.5
            angle = math.pi / 2 + index * math.pi / 5
            points.append((round(8 + radius * math.cos(angle), 3), round(8.6 - radius * math.sin(angle), 3)))
        paths.append(path("star", points, fill=solid(rgb(VALUE)), stroke=stroke(solid(rgb("#C8501E", 0.8)), 0.8)))
    elif kind == "lock":
        paths += [path("shackle", [(5.5, 8), (5.5, 5), (6.75, 3.25), (9.25, 3.25), (10.5, 5), (10.5, 8)], closed=False,
                       stroke=stroke(solid(rgb(CASE_GRAY)), 1.5)),
                  path("body", [(3.5, 7.5), (12.5, 7.5), (12.5, 13.5), (3.5, 13.5)], fill=solid(rgb(CASE_GRAY))),
                  path("keyhole", [(7.4, 9.3), (8.6, 9.3), (8.6, 11.9), (7.4, 11.9)], fill=solid([0, 0, 0, 0.85]))]
    elif kind == "ded":
        paths += [path("case", [(4, 1.75), (12, 1.75), (12, 14.25), (4, 14.25)], fill=solid(rgb(CASE_GRAY))),
                  path("drive", [(5.25, 3), (10.75, 3), (10.75, 4.25), (5.25, 4.25)], fill=solid([0, 0, 0, 0.9])),
                  path("button", [(9.5, 5.25), (10.5, 5.25), (10.5, 6.25), (9.5, 6.25)], fill=solid([0, 0, 0, 0.9])),
                  path("panel", [(5.25, 7.5), (10.75, 7.5), (10.75, 13), (5.25, 13)], fill=solid(rgb(CASE_PANEL))),
                  path("power-ring", circle_points(8, 10.6, 1.75, 35, 325, 10), closed=False, stroke=stroke(solid(rgb(POWER_GREEN)), 0.9)),
                  path("power-bar", [(8, 8.4), (8, 10.4)], closed=False, stroke=stroke(solid(rgb(POWER_GREEN)), 0.9))]
    else:
        paths += [path("antennas", [(5, 1.5), (8, 5), (11, 1.5)], closed=False, stroke=stroke(solid(rgb(TV_GRAY)), 0.9)),
                  path("set", [(2, 5), (14, 5), (14, 14), (2, 14)], fill=solid(rgb(TV_GRAY))),
                  path("screen", [(3.25, 6.25), (12.75, 6.25), (12.75, 12.75), (3.25, 12.75)], fill=solid(rgb(TV_SCREEN)))]
        for index, colour_value in enumerate(TV_BARS):
            x0 = round(3.75 + index * 2.25, 3)
            paths.append(path(f"bar{index}", [(x0, 6.75), (x0 + 2.25, 6.75), (x0 + 2.25, 11), (x0, 11)], fill=solid(rgb(colour_value))))
    return vector(ident, {"position": keyword("absolute"), "display": keyword("none"), "width": length(s), "height": length(s),
                          "opacity": number(opacity), "pointer-events": keyword("none")}, paths)


def list_symbol(ident: str, kind: str, opacity: float = 1, size: float = 14.0) -> dict:
    """A scaled flex-participating server-list symbol on its chamfered dark tile
    (favorite star, padlock, dedicated server case, repeater TV)."""
    s = size
    scale = s / 16.0
    p = lambda pts: [(round(x * scale, 3), round(y * scale, 3)) for x, y in pts]  # noqa: E731
    paths = [path("tile", p([(3, 0), (16, 0), (16, 16), (0, 16), (0, 3)]), fill=solid([0, 0, 0, 0.55]))]
    if kind == "fav":
        paths.append(path("star", star_points(8 * scale, 8.6 * scale, 6.0 * scale, 2.4 * scale),
                          fill=solid(rgb(VALUE)), stroke=stroke(solid(rgb("#C8501E", 0.8)), round(0.8 * scale, 3))))
    elif kind == "lock":
        paths += [path("shackle", p([(5.5, 8), (5.5, 5), (6.75, 3.25), (9.25, 3.25), (10.5, 5), (10.5, 8)]), closed=False,
                       stroke=stroke(solid(rgb(CASE_GRAY)), round(1.5 * scale, 3))),
                  path("body", p([(3.5, 7.5), (12.5, 7.5), (12.5, 13.5), (3.5, 13.5)]), fill=solid(rgb(CASE_GRAY))),
                  path("keyhole", p([(7.4, 9.3), (8.6, 9.3), (8.6, 11.9), (7.4, 11.9)]), fill=solid([0, 0, 0, 0.85]))]
    elif kind == "ded":
        paths += [path("case", p([(4, 1.75), (12, 1.75), (12, 14.25), (4, 14.25)]), fill=solid(rgb(CASE_GRAY))),
                  path("drive", p([(5.25, 3), (10.75, 3), (10.75, 4.25), (5.25, 4.25)]), fill=solid([0, 0, 0, 0.9])),
                  path("button", p([(9.5, 5.25), (10.5, 5.25), (10.5, 6.25), (9.5, 6.25)]), fill=solid([0, 0, 0, 0.9])),
                  path("panel", p([(5.25, 7.5), (10.75, 7.5), (10.75, 13), (5.25, 13)]), fill=solid(rgb(CASE_PANEL))),
                  path("power-ring", circle_points(8 * scale, 10.6 * scale, 1.75 * scale, 35, 325, 10), closed=False,
                       stroke=stroke(solid(rgb(POWER_GREEN)), round(0.9 * scale, 3))),
                  path("power-bar", p([(8, 8.4), (8, 10.4)]), closed=False,
                       stroke=stroke(solid(rgb(POWER_GREEN)), round(0.9 * scale, 3)))]
    else:
        paths += [path("antennas", p([(5, 1.5), (8, 5), (11, 1.5)]), closed=False,
                       stroke=stroke(solid(rgb(TV_GRAY)), round(0.9 * scale, 3))),
                  path("set", p([(2, 5), (14, 5), (14, 14), (2, 14)]), fill=solid(rgb(TV_GRAY))),
                  path("screen", p([(3.25, 6.25), (12.75, 6.25), (12.75, 12.75), (3.25, 12.75)]), fill=solid(rgb(TV_SCREEN)))]
        for index, colour_value in enumerate(TV_BARS):
            x0 = 3.75 + index * 2.25
            paths.append(path(f"bar{index}", p([(x0, 6.75), (x0 + 2.25, 6.75), (x0 + 2.25, 11), (x0, 11)]),
                              fill=solid(rgb(colour_value))))
    return vector(ident, {"position": keyword("relative"), "display": keyword("none"), "width": length(s), "height": length(s),
                          "opacity": number(opacity), "flex-shrink": number(0), "pointer-events": keyword("none")}, paths)


def quality_bars_flex(doc: Document, ident: str, state_key: str, *, bar_w: float = 2.5, gap: float = 1.5,
                      low: float = 4.0, step: float = 2.5) -> dict:
    """Four rising signal bars (section 13.13) in a compact flex group."""
    doc.state.setdefault(state_key, {"type": "number", "initial": 0})
    quality = _s(state_key)
    lit = [rgb(color, 0.92) for color in QUALITY_COLORS]
    bars = []
    for bar in range(1, QUALITY_BARS + 1):
        height = low + (bar - 1) * step
        node = f"{ident}-bar-{bar}"

        def component(channel: int, b_idx: int = bar) -> dict:
            worst = _sel({"op": ">=", "args": [quality, 3]}, lit[2][channel],
                         _sel(_eq(quality, 2), lit[1][channel], lit[0][channel]))
            return _sel({"op": ">=", "args": [quality, b_idx]}, worst, BAR_UNLIT[channel])

        bars.append(group(node, {
            "position": keyword("relative"), "display": keyword("block"),
            "width": length(bar_w), "height": length(height),
            "margin-right": length(gap if bar < QUALITY_BARS else 0),
            "background-color": colour(BAR_UNLIT), "flex-shrink": number(0), "pointer-events": keyword("none"),
        }))
        doc.bind(f"{node}.background-color", node, "background-color", [component(ch) for ch in range(4)])
    return group(f"{ident}-qbars", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("flex-end"), "flex-shrink": number(0), "pointer-events": keyword("none"),
    }, bars)


def chamfer_outline(cut_tl: float = 0.0, cut_tr: float = 0.0, cut_br: float = 0.0, cut_bl: float = 0.0,
                    inset: float = 0.0) -> list:
    """Fraction-based 45-degree chamfer polygon that adapts cleanly to any box size."""
    pts = []
    # Top-left
    if cut_tl > 0:
        pts += [(cut_tl + inset, inset)]
    else:
        pts += [(inset, inset)]
    # Top-right
    if cut_tr > 0:
        pts += [(_f(1, -cut_tr - inset), inset), (_f(1, -inset), cut_tr + inset)]
    else:
        pts += [(_f(1, -inset), inset)]
    # Bottom-right
    if cut_br > 0:
        pts += [(_f(1, -inset), _f(1, -cut_br - inset)), (_f(1, -cut_br - inset), _f(1, -inset))]
    else:
        pts += [(_f(1, -inset), _f(1, -inset))]
    # Bottom-left
    if cut_bl > 0:
        pts += [(cut_bl + inset, _f(1, -inset)), (inset, _f(1, -cut_bl - inset))]
    else:
        pts += [(inset, _f(1, -inset))]
    if cut_tl > 0:
        pts += [(inset, cut_tl + inset)]
    return pts


def icon_button(doc: Document, ident: str, label_key: str, *, tooltip_key: str, paths_rest: list,
                paths_active: list | None = None, action: str | None = None, event: str | None = None,
                width: float = 32.0, height: float = 28.0, vr_cond: dict | None = None,
                active: dict | None = None, extra_children: list | None = None, cut: float = 6.0) -> dict:
    """Sleek chamfered icon button (no wordy label): dark translucent body,
    subtle olive edge rail on leading/cut/bottom, lighting warm orange on
    hover/focus or when `active` holds. Carries a localized tooltip."""
    shape = chamfer_outline(cut_tl=cut)
    rail_pts = [(0.6, _f(1, -0.6)), (0.6, cut + 0.3), (cut + 0.3, 0.6), (_f(1, -0.6), 0.6)]
    plate = vector(f"{ident}-plate", {**FULL, "opacity": number(0.55), "pointer-events": keyword("none")}, [
        path("bg", shape, fill=solid([0, 0, 0, 0.68])),
        path("rail", rail_pts, closed=False, stroke=stroke(solid(rgb(OLIVE, 0.72)), 1.1)),
    ])
    hot = vector(f"{ident}-hot", {**FULL, "opacity": number(0), "pointer-events": keyword("none")}, [
        path("bg", shape, fill=solid(rgb(ORANGE, 0.22))),
        path("edge", chamfer_outline(cut_tl=cut, inset=0.6), stroke=stroke(solid(rgb(ORANGE, 0.95)), 1.2)),
    ])
    glyph_rest = vector(f"{ident}-glyph", {**FULL, "opacity": number(0.84), "pointer-events": keyword("none")}, paths_rest)
    children = [plate, hot, glyph_rest]
    if active is not None:
        lit = vector(f"{ident}-lit", {**FULL, "display": keyword("none"), "pointer-events": keyword("none")}, [
            path("bg", shape, fill=solid(rgb(ORANGE, 0.28))),
            path("edge", chamfer_outline(cut_tl=cut, inset=0.6), stroke=stroke(solid(rgb(ORANGE)), 1.3)),
            *(paths_active or paths_rest),
        ])
        doc.bind(f"{ident}-lit.display", f"{ident}-lit", "display", _sel(active, "block", "none"))
        doc.bind(f"{ident}-glyph.display", f"{ident}-glyph", "display", _sel(active, "none", "block"))
        glyph_rest["properties"]["display"] = keyword("block")
        children.append(lit)
    if extra_children:
        children.extend(extra_children)
    ids = doc.states(ident, {
        "default": [(f"{ident}-plate", "opacity", number(0.55)), (f"{ident}-hot", "opacity", number(0)),
                    (f"{ident}-glyph", "opacity", number(0.84))],
        "hover": [(f"{ident}-plate", "opacity", number(0.9)), (f"{ident}-hot", "opacity", number(0.75)),
                  (f"{ident}-glyph", "opacity", number(1))],
        "focus": [(f"{ident}-plate", "opacity", number(1)), (f"{ident}-hot", "opacity", number(1)),
                  (f"{ident}-glyph", "opacity", number(1))],
        "pressed": [(f"{ident}-plate", "opacity", number(1)), (f"{ident}-hot", "opacity", number(1)),
                    (f"{ident}-glyph", "opacity", number(1))],
        "disabled": [(f"{ident}-plate", "opacity", number(0.25)), (f"{ident}-hot", "opacity", number(0)),
                     (f"{ident}-glyph", "opacity", number(0.3))],
    })
    control = {"role": "button", "label": label_key, "tooltip": tooltip_key, "states": ids}
    control["action" if action else "event"] = action or event
    node = group(ident, {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("center"), "justify-content": keyword("center"),
        "width": length(width), "height": length(height), "flex-shrink": number(0),
    }, children, control=control)
    if vr_cond is not None:
        doc.bind(f"vr.{ident}.width", ident, "width", _sel(vr_cond, round(max(width + 10, 44.0), 1), width))
        doc.bind(f"vr.{ident}.height", ident, "height", _sel(vr_cond, round(max(height + 10, 40.0), 1), height))
    return node


def _icon_refresh(tint: list) -> list:
    """Crisp circular refresh arrow."""
    arc = circle_points(0, 0, 6.2, 35, 315, 14)
    pts = [(_f(0.5, x), _f(0.5, y)) for x, y in arc]
    return [
        path("arc", pts, closed=False, stroke=stroke(solid(tint), 1.6)),
        path("head", [(_f(0.5, 2.2), _f(0.5, -6.4)), (_f(0.5, 6.8), _f(0.5, -5.8)), (_f(0.5, 5.2), _f(0.5, -1.6))],
             fill=solid(tint)),
    ]


def _icon_newlist(tint: list) -> list:
    """Radar/master-query pulse icon (concentric arcs + center beacon)."""
    a1 = [(_f(0.5, x), _f(0.5, y)) for x, y in circle_points(0, 0, 3.8, -50, 50, 8)]
    a2 = [(_f(0.5, x), _f(0.5, y)) for x, y in circle_points(0, 0, 6.8, -55, 55, 10)]
    b1 = [(_f(0.5, x), _f(0.5, y)) for x, y in circle_points(0, 0, 3.8, 130, 230, 8)]
    b2 = [(_f(0.5, x), _f(0.5, y)) for x, y in circle_points(0, 0, 6.8, 125, 235, 10)]
    return [
        path("dot", [(_f(0.5, -1.4), _f(0.5, -1.4)), (_f(0.5, 1.4), _f(0.5, -1.4)),
                     (_f(0.5, 1.4), _f(0.5, 1.4)), (_f(0.5, -1.4), _f(0.5, 1.4))], fill=solid(tint)),
        path("a1", a1, closed=False, stroke=stroke(solid(tint), 1.3)),
        path("a2", a2, closed=False, stroke=stroke(solid(tint), 1.2)),
        path("b1", b1, closed=False, stroke=stroke(solid(tint), 1.3)),
        path("b2", b2, closed=False, stroke=stroke(solid(tint), 1.2)),
    ]


def _icon_view_table(tint: list) -> list:
    """Three crisp horizontal rows."""
    return [
        path(f"r{i}", [(_f(0.5, -6.5), _f(0.5, -4.5 + i * 4.5)), (_f(0.5, 6.5), _f(0.5, -4.5 + i * 4.5)),
                       (_f(0.5, 6.5), _f(0.5, -2.9 + i * 4.5)), (_f(0.5, -6.5), _f(0.5, -2.9 + i * 4.5))],
             fill=solid(tint))
        for i in range(3)
    ]


def _icon_view_list(tint: list) -> list:
    """Two combo media-list strips (thumbnail + text line)."""
    out = []
    for i in range(2):
        y = -5.5 + i * 6.5
        out += [
            path(f"t{i}", [(_f(0.5, -6.5), _f(0.5, y)), (_f(0.5, -1.5), _f(0.5, y)),
                           (_f(0.5, -1.5), _f(0.5, y + 4.5)), (_f(0.5, -6.5), _f(0.5, y + 4.5))], fill=solid(tint)),
            path(f"l{i}a", [(_f(0.5, 0.5), _f(0.5, y + 0.5)), (_f(0.5, 6.5), _f(0.5, y + 0.5)),
                            (_f(0.5, 6.5), _f(0.5, y + 2.0)), (_f(0.5, 0.5), _f(0.5, y + 2.0))], fill=solid(tint)),
            path(f"l{i}b", [(_f(0.5, 0.5), _f(0.5, y + 3.0)), (_f(0.5, 4.5), _f(0.5, y + 3.0)),
                            (_f(0.5, 4.5), _f(0.5, y + 4.2)), (_f(0.5, 0.5), _f(0.5, y + 4.2))], fill=solid(tint)),
        ]
    return out


def _icon_view_tiles(tint: list) -> list:
    """2x2 graphical tile grid icon."""
    out = []
    for row in range(2):
        for col in range(2):
            x, y = -6.0 + col * 7.0, -5.5 + row * 6.5
            out.append(path(f"g{row}{col}", [(_f(0.5, x), _f(0.5, y)), (_f(0.5, x + 5.0), _f(0.5, y)),
                                             (_f(0.5, x + 5.0), _f(0.5, y + 4.5)), (_f(0.5, x), _f(0.5, y + 4.5))],
                            fill=solid(tint)))
    return out


def _icon_cross(tint: list, r: float = 4.2) -> list:
    return [
        path("a", [(_f(0.5, -r), _f(0.5, -r)), (_f(0.5, r), _f(0.5, r))], closed=False, stroke=stroke(solid(tint), 1.5)),
        path("b", [(_f(0.5, r), _f(0.5, -r)), (_f(0.5, -r), _f(0.5, r))], closed=False, stroke=stroke(solid(tint), 1.5)),
    ]


def _icon_search(tint: list) -> list:
    ring = [(_f(0.5, x - 1.2), _f(0.5, y - 1.2)) for x, y in circle_points(0, 0, 4.3, 0, 360, 14)]
    return [
        path("lens", ring, closed=True, stroke=stroke(solid(tint), 1.4)),
        path("handle", [(_f(0.5, 2.0), _f(0.5, 2.0)), (_f(0.5, 5.8), _f(0.5, 5.8))], closed=False,
             stroke=stroke(solid(tint), 1.7)),
    ]


def _icon_copy(tint: list) -> list:
    return [
        path("back", [(_f(0.5, -5.0), _f(0.5, -5.5)), (_f(0.5, 2.5), _f(0.5, -5.5)),
                      (_f(0.5, 2.5), _f(0.5, 2.5)), (_f(0.5, -5.0), _f(0.5, 2.5))],
             stroke=stroke(solid(tint), 1.2)),
        path("front", [(_f(0.5, -2.0), _f(0.5, -2.5)), (_f(0.5, 5.5), _f(0.5, -2.5)),
                       (_f(0.5, 5.5), _f(0.5, 5.5)), (_f(0.5, -2.0), _f(0.5, 5.5))],
             fill=solid([0, 0, 0, 0.7]), stroke=stroke(solid(tint), 1.2)),
    ]


def _icon_ip(tint: list) -> list:
    """Compact terminal/plug glyph for Direct IP (>_) beside subtle dot."""
    return [
        path("caret", [(_f(0.5, -6.5), _f(0.5, -3.5)), (_f(0.5, -2.0), _f(0.5, 0.0)),
                       (_f(0.5, -6.5), _f(0.5, 3.5))], closed=False, stroke=stroke(solid(tint), 1.6)),
        path("bar", [(_f(0.5, 0.0), _f(0.5, 3.5)), (_f(0.5, 6.5), _f(0.5, 3.5))], closed=False,
             stroke=stroke(solid(tint), 1.6)),
    ]


def _icon_star_outline(tint: list, r_out: float = 6.5) -> list:
    pts = [(_f(0.5, x), _f(0.5, y)) for x, y in star_points(0, 0.4, r_out, r_out * 0.42)]
    return [path("star", pts, stroke=stroke(solid(tint), 1.4))]


def _icon_star_filled(tint: list, r_out: float = 6.5) -> list:
    pts = [(_f(0.5, x), _f(0.5, y)) for x, y in star_points(0, 0.4, r_out, r_out * 0.42)]
    return [path("star", pts, fill=solid(tint), stroke=stroke(solid(rgb(ORANGE)), 0.9))]


def _source_tab(doc: Document, ident: str, key: str, verb: str, source_val: int, vr_cond: dict,
                *, with_star: bool = False) -> dict:
    """A sleek segmented source tab (INTERNET, LAN, FAVORITES)."""
    doc.session(verb, verb)
    chosen = _eq(_s("join.source"), source_val)
    shape = chamfer_outline(cut_tl=6.0)
    bg = vector(f"{ident}-tag", {**FULL, "opacity": number(0.32), "pointer-events": keyword("none")}, [
        path("fill", shape, fill=solid([0, 0, 0, 0.65])),
        path("rail", [(0.6, _f(1, -0.6)), (0.6, 6.3), (6.3, 0.6), (_f(1, -0.6), 0.6)], closed=False,
             stroke=stroke(solid(rgb(OLIVE, 0.7)), 1.0)),
    ])
    lit = vector(f"{ident}-lit", {**FULL, "display": keyword("none"), "pointer-events": keyword("none")}, [
        path("fill", shape, fill=linear((0, 0), (0, _f(1)), [(0, rgb(ORANGE, 0.34)), (1, rgb(ORANGE, 0.14))])),
        path("edge", chamfer_outline(cut_tl=6.0, inset=0.6), stroke=stroke(solid(rgb(ORANGE)), 1.3)),
        path("bar", [(0, _f(1, -1.5)), (_f(1), _f(1, -1.5))], closed=False, stroke=stroke(solid(rgb(ORANGE)), 2.4)),
    ])
    doc.bind(f"{ident}-lit.display", f"{ident}-lit", "display", _sel(chosen, "block", "none"))
    kids = [bg, lit]
    if with_star:
        star_ic = vector(f"{ident}-star", {
            "position": keyword("relative"), "display": keyword("block"), "width": length(13), "height": length(13),
            "margin-right": length(5), "flex-shrink": number(0), "pointer-events": keyword("none"),
        }, _icon_star_filled(rgb(VALUE), 5.6))
        kids.append(star_ic)
    caption = label(f"{ident}-label", key, {
        "position": keyword("relative"), "display": keyword("block"),
        **typeface("marine", 13.5, 20, [1, 1, 1, 0.72]),
        "white-space": keyword("nowrap"), "pointer-events": keyword("none"),
    })
    doc.bind(f"{ident}-label.color", f"{ident}-label", "color",
             [_sel(chosen, 1, 1), _sel(chosen, 1, 1), _sel(chosen, 1, 1), _sel(chosen, 0.98, 0.72)])
    kids.append(caption)
    ids = doc.states(ident, {
        "default": [(f"{ident}-tag", "opacity", number(0.32))],
        "hover": [(f"{ident}-tag", "opacity", number(0.8))],
        "focus": [(f"{ident}-tag", "opacity", number(1))],
        "pressed": [(f"{ident}-tag", "opacity", number(1))],
        "disabled": [(f"{ident}-tag", "opacity", number(0.2))],
    })
    node = group(ident, {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("center"), "justify-content": keyword("center"),
        "height": length(28), "padding-left": length(11), "padding-right": length(11),
        "margin-right": length(4), "flex-shrink": number(0),
    }, kids, control={"role": "button", "label": key, "tooltip": key, "action": verb, "states": ids})
    doc.bind(f"vr.{ident}.height", ident, "height", _sel(vr_cond, 40.0, 28.0))
    return node


def _inline_search_bar(doc: Document, vr_cond: dict) -> dict:
    """Sleek recessed inline Search bar in the top command strip: filters live
    by server name, map, mode or player/clan; shows a clear cross when active."""
    doc.state["join.find"] = {"type": "string", "initial": ""}
    doc.state["join.search"] = {"type": "string", "initial": ""}
    doc.session("joinSearch", "joinSearch")
    doc.session("joinSearchClear", "joinSearchClear")
    doc.events["joinFindEntered"] = [{"op": "action", "action": "joinSearch"}]
    doc.events["findOpen"] = [{"op": "focus", "control": "join-find"}]

    shape = chamfer_outline(cut_tl=6.0)
    bg = vector("join-find-plate", {**FULL, "opacity": number(0.85), "pointer-events": keyword("none")}, [
        path("bg", shape, fill=solid([0.03, 0.045, 0.03, 0.92])),
        path("rail", chamfer_outline(cut_tl=6.0, inset=0.5), stroke=stroke(solid(rgb(OLIVE, 0.5)), 1.0)),
    ])
    focus_rail = vector("join-find-focus", {**FULL, "opacity": number(0), "pointer-events": keyword("none")}, [
        path("rail", chamfer_outline(cut_tl=6.0, inset=0.6), stroke=stroke(solid(rgb(ORANGE)), 1.3)),
    ])
    icon = vector("join-find-icon", {
        "position": keyword("relative"), "display": keyword("block"), "width": length(16), "height": length(16),
        "margin-left": length(8), "margin-right": length(4), "flex-shrink": number(0), "pointer-events": keyword("none"),
    }, _icon_search([1, 1, 1, 0.55]))

    parts = {part: f"join-find-{part}" for part in ("viewport", "text", "selection", "caret", "composition", "validation")}
    whole = [(0, 0), (_f(1), 0), (_f(1), _f(1)), (0, _f(1))]
    ink = lambda name, tint, w, h: vector(name, {**absolute(left=0, top=0, width=w, height=h), "display": keyword("block"),
                                                 "opacity": number(1), "pointer-events": keyword("none")},
                                          [path("ink", whole, fill=solid(tint))])
    text_node = label(parts["text"], PLACEHOLDER, {
        **absolute(left=2, top=0, width=4096, height=26),
        **typeface("lowpixel", 13.5, 26, rgb(VALUE, 0.95)), "white-space": keyword("pre"), "text-align": keyword("left"),
    })
    hint = label("join-find-hint", KEY_SEARCH_HINT, {
        **absolute(left=2, top=0, right=2), "bottom": length(0), "display": keyword("block"),
        **typeface("lowpixel", 12.5, 26, [1, 1, 1, 0.36]), "white-space": keyword("nowrap"),
        "overflow": keyword("hidden"), "text-overflow": keyword("ellipsis"), "pointer-events": keyword("none"),
        "opacity": number(1),
    })
    has_query = _ne(_s("join.find"), "")
    doc.bind("join-find-hint.display", "join-find-hint", "display", _sel(has_query, "none", "block"))
    viewport = group(parts["viewport"], {
        "position": keyword("relative"), "display": keyword("block"), "flex-grow": number(1), "min-width": length(0),
        "height": length(26), "overflow": keyword("hidden"),
    }, [hint, ink(parts["selection"], rgb(ORANGE, 0.4), 0, 26), text_node,
        ink(parts["caret"], [1, 1, 1, 1], 1, 26), ink(parts["composition"], rgb(ORANGE), 0, 1)])
    validation = label(parts["validation"], PLACEHOLDER, {
        **absolute(left=0, top=0, width=0, height=0), "display": keyword("none"),
        **typeface("lowpixel", 11, 14, rgb(ERROR)),
    })
    action = "enter.join-find"
    doc.actions[action] = {"input": "string", "operation": "ui.state.set",
                           "arguments": {"key": "join.find", "value": {"input": "value"}, "event": "joinFindEntered"}}
    ids = doc.states("join-find", {
        "default": [("join-find-plate", "opacity", number(0.85)), ("join-find-focus", "opacity", number(0)),
                    ("join-find-hint", "opacity", number(1))],
        "hover": [("join-find-plate", "opacity", number(1)), ("join-find-focus", "opacity", number(0.6)),
                  ("join-find-hint", "opacity", number(0.85))],
        "focus": [("join-find-plate", "opacity", number(1)), ("join-find-focus", "opacity", number(1)),
                  ("join-find-hint", "opacity", number(0))],
        "pressed": [("join-find-plate", "opacity", number(1)), ("join-find-focus", "opacity", number(1)),
                    ("join-find-hint", "opacity", number(0))],
        "disabled": [("join-find-plate", "opacity", number(0.35)), ("join-find-focus", "opacity", number(0)),
                     ("join-find-hint", "opacity", number(0.35))],
    })
    field = group("join-find", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("center"), "flex-grow": number(1), "min-width": length(0), "height": length(28),
    }, [bg, focus_rail, icon, viewport, validation], control={
        "role": "text", "label": KEY_SEARCH_HINT, "tooltip": KEY_SEARCH_HINT, "action": action,
        "value": _s("join.find"), "maxBytes": FIND_BYTES, "allowEmpty": True, "parts": parts, "states": ids,
    })
    doc.bind("vr.join-find.height", "join-find", "height", _sel(vr_cond, 40.0, 28.0))

    clear_btn = icon_button(doc, "join_search", "#str_231422", tooltip_key="#str_231422",
                            paths_rest=_icon_cross(rgb(VALUE), 4.0), action="joinSearchClear",
                            width=26.0, height=28.0, vr_cond=vr_cond, cut=0.0)
    clear_btn["properties"]["display"] = keyword("none")
    clear_btn["properties"]["margin-left"] = length(2)
    doc.bind("join_search.display", "join_search", "display", _sel(_ne(_s("join.search"), ""), "flex", "none"))

    # Wrapper carries legacy stock ID `join_find` so gate parity holds while
    # exposing the live inline search box with zero modal hop.
    return group("join_find", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("center"), "flex-grow": number(1), "min-width": length(140), "max-width": length(320),
        "margin-left": length(8), "margin-right": length(8),
    }, [field, clear_btn])


def _compact_stepper(doc: Document, ident_prefix: str, prev_verb: str, next_verb: str, value_id: str,
                     value_initial: str, value_expr: dict, label_key: str, *, prefix_key: str | None = None,
                     value_w: float = 112.0, vr_cond: dict) -> dict:
    """Compact inline filter stepper (< Value >) without dead legacy whitespace."""
    doc.session(prev_verb, prev_verb)
    doc.session(next_verb, next_verb)
    kids = []
    if prefix_key is not None:
        kids.append(label(f"{ident_prefix}-lbl", prefix_key, {
            "position": keyword("relative"), "display": keyword("block"),
            **typeface("marine", 11.5, 22, [1, 1, 1, 0.45]),
            "white-space": keyword("nowrap"), "margin-right": length(5), "flex-shrink": number(0),
        }))

    def arrow(side: str, verb: str, forward: bool) -> dict:
        pts = [(_f(0.5, -2.5), _f(0.5, -4.0)), (_f(0.5, 3.0), _f(0.5, 0.0)), (_f(0.5, -2.5), _f(0.5, 4.0))] if forward else \
              [(_f(0.5, 2.5), _f(0.5, -4.0)), (_f(0.5, -3.0), _f(0.5, 0.0)), (_f(0.5, 2.5), _f(0.5, 4.0))]
        return icon_button(doc, f"{ident_prefix}_{side}", label_key, tooltip_key=label_key,
                           paths_rest=[path("arrow", pts, fill=solid(rgb(VALUE)))],
                           action=verb, width=20.0, height=22.0, vr_cond=vr_cond, cut=0.0)

    val = label(value_id, value_initial, {
        "position": keyword("relative"), "display": keyword("block"),
        "width": length(value_w), "height": length(22),
        **typeface("marine", 12.5, 22, rgb(VALUE, 0.9)),
        "white-space": keyword("nowrap"), "overflow": keyword("hidden"), "text-overflow": keyword("ellipsis"),
        "text-align": keyword("center"), "padding-left": length(4), "padding-right": length(4),
        "box-sizing": keyword("border-box"), "flex-shrink": number(0),
    })
    doc.bind(f"{value_id}.text", value_id, "text", value_expr)
    kids += [arrow("previous", prev_verb, False), val, arrow("next", next_verb, True)]
    return group(f"{ident_prefix}-stepper", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("center"), "margin-right": length(10), "flex-shrink": number(0),
    }, kids)


def _filter_chip(doc: Document, ident: str, key: str, verb: str, state: str, vr_cond: dict) -> dict:
    """Compact chamfered filter toggle chip with auto width (fits every language
    cleanly without padding English to the longest translation)."""
    doc.session(verb, verb)
    doc.state[state] = {"type": "boolean", "initial": False}
    active = _s(state)
    shape = chamfer_outline(cut_tl=5.0)
    bg = vector(f"{ident}-tag", {**FULL, "opacity": number(0.32), "pointer-events": keyword("none")}, [
        path("bg", shape, fill=solid(rgb(OLIVE, 0.35))),
        path("rail", [(0.5, _f(1, -0.5)), (0.5, 5.2), (5.2, 0.5), (_f(1, -0.5), 0.5)], closed=False,
             stroke=stroke(solid(rgb(OLIVE, 0.85)), 1.0)),
    ])
    lit = vector(f"{ident}-lit", {**FULL, "display": keyword("none"), "pointer-events": keyword("none")}, [
        path("bg", shape, fill=solid(rgb(ORANGE, 0.28))),
        path("edge", chamfer_outline(cut_tl=5.0, inset=0.5), stroke=stroke(solid(rgb(ORANGE)), 1.1)),
    ])
    cross = vector(f"{ident}-cross", {
        "position": keyword("relative"), "display": keyword("none"), "width": length(10), "height": length(10),
        "margin-left": length(5), "flex-shrink": number(0), "pointer-events": keyword("none"),
    }, _icon_cross(rgb(VALUE), 3.4))
    for node_id in (f"{ident}-lit", f"{ident}-cross"):
        doc.bind(f"{node_id}.display", node_id, "display", _sel(active, "block", "none"))
    caption = label(f"{ident}-label", key, {
        "position": keyword("relative"), "display": keyword("block"),
        **typeface("marine", 12.0, 22, [1, 1, 1, 0.78]),
        "white-space": keyword("nowrap"), "pointer-events": keyword("none"),
    })
    doc.bind(f"{ident}-label.color", f"{ident}-label", "color",
             [1, 1, 1, _sel(active, 0.98, 0.76)])
    ids = doc.states(ident, {
        "default": [(f"{ident}-tag", "opacity", number(0.32))],
        "hover": [(f"{ident}-tag", "opacity", number(0.75))],
        "focus": [(f"{ident}-tag", "opacity", number(1))],
        "pressed": [(f"{ident}-tag", "opacity", number(1))],
        "disabled": [(f"{ident}-tag", "opacity", number(0.2))],
    })
    node = group(ident, {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("center"), "height": length(22),
        "padding-left": length(8), "padding-right": length(8), "margin-right": length(5),
        "flex-shrink": number(0),
    }, [bg, lit, caption, cross], control={"role": "button", "label": key, "tooltip": key, "action": verb, "states": ids})
    doc.bind(f"vr.{ident}.height", ident, "height", _sel(vr_cond, 34.0, 22.0))
    return node


def _view_switcher(doc: Document, vr_cond: dict) -> dict:
    """Three-way segmented view switcher: Table (0) | List (1) | Tile Grid (2)."""
    doc.state["join.view"] = {"type": "number", "initial": 0, "cvar": "ui_browserView"}
    for action, value in (("joinViewTable", 0), ("joinViewList", 1), ("joinViewTiles", 2)):
        doc.actions[action] = {"operation": "settings.player.set", "arguments": {"cvar": "ui_browserView", "value": value}}
    # Controller View button cycles 0 -> 1 -> 2 -> 0
    doc.events["joinViewCycle"] = [
        {"op": "if", "condition": _eq(_s("join.view"), 0),
         "then": [{"op": "action", "action": "joinViewList"}],
         "else": [{"op": "if", "condition": _eq(_s("join.view"), 1),
                   "then": [{"op": "action", "action": "joinViewTiles"}],
                   "else": [{"op": "action", "action": "joinViewTable"}]}]},
    ]
    specs = (
        ("join_view_table", KEY_VIEW_TABLE, "joinViewTable", 0, _icon_view_table),
        ("join_view_list", KEY_VIEW_LIST, "joinViewList", 1, _icon_view_list),
        ("join_view_tiles", KEY_VIEW_TILES, "joinViewTiles", 2, _icon_view_tiles),
    )
    btns = []
    for ident, key, action, val, drawer in specs:
        btn = icon_button(doc, ident, key, tooltip_key=key,
                          paths_rest=drawer([1, 1, 1, 0.72]), paths_active=drawer(rgb(ORANGE)),
                          action=action, width=30.0, height=28.0, vr_cond=vr_cond,
                          active=_eq(_s("join.view"), val), cut=5.0 if val == 0 else 0.0)
        if val > 0:
            btn["properties"]["margin-left"] = length(2)
        btns.append(btn)
    return group("join-view-switch", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("center"), "margin-left": length(6), "flex-shrink": number(0),
    }, btns)


def _topbar(doc: Document, vr_cond: dict) -> dict:
    """Streamlined two-row top command, search, filter, sort & scan progress bar."""
    for verb in ("joinRefresh", "joinNewList", "joinClearFilters", "joinClearSort", "joinSortNext", "joinSortReverse"):
        doc.session(verb, verb)

    # Row 1: Source Tabs | Inline Search | Utility Icons + 3-Way View Switcher
    r1_bg = vector("join-topbar-r1-bg", {**FULL, "pointer-events": keyword("none")}, [
        path("bar", chamfer_outline(cut_tl=9.0),
             fill=linear((0, 0), (_f(1), 0), [(0, [0.03, 0.04, 0.025, 0.86]), (0.7, [0.03, 0.04, 0.025, 0.72]),
                                              (1, [0.03, 0.04, 0.025, 0.55])])),
        path("accent", [(0.75, _f(1)), (0.75, 9.0), (9.0, 0.75), (210.0, 0.75)], closed=False,
             stroke=stroke(linear((0, 0), (210.0, 0), [(0, rgb(ORANGE)), (0.35, rgb(ORANGE, 0.75)), (1, rgb(ORANGE, 0))]), 1.4)),
    ])
    sources = group("join-sources", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("center"), "flex-shrink": number(0),
    }, [
        _source_tab(doc, "join_internet", "#str_200033", "joinSourceInternet", 0, vr_cond),
        _source_tab(doc, "join_lan", "#str_200034", "joinSourceLan", 1, vr_cond),
        _source_tab(doc, "join_favorites", KEY_FAVORITES, "joinSourceFavorites", 2, vr_cond, with_star=True),
    ])
    search_bar = _inline_search_bar(doc, vr_cond)

    btn_refresh = icon_button(doc, "join_refresh", "#str_200028", tooltip_key="#str_200028",
                              paths_rest=_icon_refresh([1, 1, 1, 0.88]), action="joinRefresh",
                              width=32.0, height=28.0, vr_cond=vr_cond)
    btn_newlist = icon_button(doc, "join_newlist", "#str_200029", tooltip_key="#str_200029",
                              paths_rest=_icon_newlist([1, 1, 1, 0.88]), action="joinNewList",
                              width=32.0, height=28.0, vr_cond=vr_cond)
    btn_newlist["properties"]["margin-left"] = length(4)
    btn_ip = icon_button(doc, "join_ip", "#str_200025", tooltip_key="#str_200025",
                         paths_rest=_icon_ip([1, 1, 1, 0.88]), event="joinIpOpen",
                         width=34.0, height=28.0, vr_cond=vr_cond)
    btn_ip["properties"]["margin-left"] = length(4)

    sep = vector("join-topbar-sep", {
        "position": keyword("relative"), "display": keyword("block"), "width": length(1), "height": length(18),
        "margin-left": length(6), "flex-shrink": number(0), "pointer-events": keyword("none"),
    }, [path("s", [(0.5, 0), (0.5, _f(1))], closed=False, stroke=stroke(solid(rgb(OLIVE, 0.45)), 1.0))])

    utils = group("join-utils", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("center"), "flex-shrink": number(0),
    }, [btn_refresh, btn_newlist, btn_ip, sep, _view_switcher(doc, vr_cond)])

    row1 = group("join-topbar-r1", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("center"), "justify-content": keyword("space-between"),
        "width": length(100, "%"), "min-height": length(38),
        "padding-left": length(10), "padding-right": length(8), "padding-top": length(5), "padding-bottom": length(5),
        "box-sizing": keyword("border-box"),
    }, [r1_bg, sources, search_bar, utils])

    # Row 2: Compact Filters (GameType, Mod, 3 Toggle Chips, Clear Filters) | Sort Pill + Reset + Status
    r2_bg = vector("join-topbar-r2-bg", {**FULL, "pointer-events": keyword("none")}, [
        path("bg", [(0, 0), (_f(1), 0), (_f(1), _f(1)), (0, _f(1))], fill=solid([0.04, 0.055, 0.035, 0.72])),
        path("top", [(0, 0.5), (_f(1), 0.5)], closed=False, stroke=stroke(solid([0, 0, 0, 0.6]), 1.0)),
        path("bot", [(0, _f(1, -0.5)), (_f(1), _f(1, -0.5))], closed=False, stroke=stroke(solid(rgb(OLIVE, 0.55)), 1.0)),
    ])
    doc.state.update({
        "join.mod": {"type": "string", "initial": ""},
        "join.gameType": {"type": "number", "initial": 0},
        "join.gameTypeName": {"type": "string", "initial": ""},
        "join.hasFilters": {"type": "boolean", "initial": False},
        "join.hasSort": {"type": "boolean", "initial": True},
        "join.sortLabel": {"type": "string", "initial": "#str_200037"},
    })
    gt_expr = _sel({"op": ">", "args": [_s("join.gameType"), 0]}, _s("join.gameTypeName"), FILTER_ALL_TYPES)
    gt_stepper = _compact_stepper(doc, "join_gametype", GAMETYPE_SPIN[0], GAMETYPE_SPIN[1], "join-gametype-value",
                                  FILTER_ALL_TYPES, gt_expr, "#str_200039", value_w=142.0, vr_cond=vr_cond)
    mod_stepper = _compact_stepper(doc, "join_mod", MOD_SPIN[0][1], MOD_SPIN[1][1], "join-mod-value",
                                   PLACEHOLDER, _s("join.mod"), "#str_223005", prefix_key=KEY_MOD_SHORT,
                                   value_w=58.0, vr_cond=vr_cond)
    chips = [_filter_chip(doc, f"join_filter_{ident}", key, verb, st, vr_cond)
             for ident, key, verb, st in FILTER_TAGS]
    clear_filters = icon_button(doc, "join_clearfilters", "#str_231422", tooltip_key="#str_231422",
                                paths_rest=_icon_cross(rgb(ORANGE), 4.0), action="joinClearFilters",
                                width=22.0, height=22.0, vr_cond=vr_cond, cut=0.0)
    clear_filters["properties"]["display"] = keyword("none")
    doc.bind("join_clearfilters.display", "join_clearfilters", "display", _sel(_s("join.hasFilters"), "flex", "none"))

    filters_left = group("join-filters-left", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "flex-wrap": keyword("wrap"), "align-items": keyword("center"), "row-gap": length(4),
        "flex-grow": number(1), "min-width": length(0),
    }, [gt_stepper, mod_stepper, *chips, clear_filters])

    # Right cluster: Sort label button + direction button + Clear Sort icon + quiet count/scan status
    sort_lbl = label("join-sort-label", "#str_200037", {
        "position": keyword("relative"), "display": keyword("block"),
        **typeface("marine", 11.5, 22, [1, 1, 1, 0.82]), "white-space": keyword("nowrap"),
        "pointer-events": keyword("none"),
    })
    doc.bind("join-sort-label.text", "join-sort-label", "text", _s("join.sortLabel"))
    sort_bg = vector("join_sort_cycle-bg", {**FULL, "opacity": number(0.45), "pointer-events": keyword("none")}, [
        path("bg", chamfer_outline(cut_tl=4.0), fill=solid([0, 0, 0, 0.6])),
        path("r", [(0.5, _f(1, -0.5)), (0.5, 4.2), (4.2, 0.5), (_f(1, -0.5), 0.5)], closed=False,
             stroke=stroke(solid(rgb(OLIVE, 0.7)), 1.0)),
    ])
    sort_ids = doc.states("join_sort_cycle", {
        "default": [("join_sort_cycle-bg", "opacity", number(0.45))],
        "hover": [("join_sort_cycle-bg", "opacity", number(0.85))],
        "focus": [("join_sort_cycle-bg", "opacity", number(1))],
        "pressed": [("join_sort_cycle-bg", "opacity", number(1))],
        "disabled": [("join_sort_cycle-bg", "opacity", number(0.2))],
    })
    sort_btn = group("join_sort_cycle", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("center"), "height": length(22), "padding-left": length(8), "padding-right": length(8),
        "flex-shrink": number(0),
    }, [sort_bg, sort_lbl], control={"role": "button", "label": KEY_SORT_TIP, "tooltip": KEY_SORT_TIP,
                                     "action": "joinSortNext", "states": sort_ids})
    doc.bind("vr.join_sort_cycle.height", "join_sort_cycle", "height", _sel(vr_cond, 34.0, 22.0))

    chev_up = vector("join_sort_dir-up", {**FULL, "display": keyword("block"), "pointer-events": keyword("none")}, [
        path("u", [(_f(0.5, -4), _f(0.5, 2)), (_f(0.5, 0), _f(0.5, -2.5)), (_f(0.5, 4), _f(0.5, 2))],
             closed=False, stroke=stroke(solid(rgb(VALUE)), 1.5)),
    ])
    chev_dn = vector("join_sort_dir-dn", {**FULL, "display": keyword("none"), "pointer-events": keyword("none")}, [
        path("d", [(_f(0.5, -4), _f(0.5, -2)), (_f(0.5, 0), _f(0.5, 2.5)), (_f(0.5, 4), _f(0.5, -2))],
             closed=False, stroke=stroke(solid(rgb(VALUE)), 1.5)),
    ])
    doc.bind("join_sort_dir-up.display", "join_sort_dir-up", "display", _sel(_s("join.ascending"), "block", "none"))
    doc.bind("join_sort_dir-dn.display", "join_sort_dir-dn", "display", _sel(_s("join.ascending"), "none", "block"))
    sort_dir = icon_button(doc, "join_sort_dir", KEY_SORT_REV_TIP, tooltip_key=KEY_SORT_REV_TIP,
                           paths_rest=[], action="joinSortReverse", width=22.0, height=22.0,
                           vr_cond=vr_cond, extra_children=[chev_up, chev_dn], cut=0.0)
    sort_dir["properties"]["margin-left"] = length(2)
    doc.bind("join_sort_dir.display", "join_sort_dir", "display", _sel(_s("join.hasSort"), "flex", "none"))

    clear_sort = icon_button(doc, "join_clearsort", "#str_200951", tooltip_key="#str_200951",
                             paths_rest=_icon_cross([1, 1, 1, 0.7], 3.5), action="joinClearSort",
                             width=22.0, height=22.0, vr_cond=vr_cond, cut=0.0)
    clear_sort["properties"]["margin-left"] = length(2)
    doc.bind("join_clearsort.display", "join_clearsort", "display", _sel(_s("join.hasSort"), "flex", "none"))

    # Status readout: live scan notice while scanning, quiet count when idle.
    status_lbl = label("join-status", PLACEHOLDER, {
        "position": keyword("relative"), "display": keyword("block"),
        **typeface("lowpixel", 12.5, 20, [0.72, 0.76, 0.62, 0.92]),
        "white-space": keyword("nowrap"), "flex-shrink": number(0),
        "margin-left": length(10), "text-align": keyword("right"),
    })
    doc.bind("join-status.text", "join-status", "text", _s("join.status"))
    doc.bind("join-status.display", "join-status", "display", _sel(_s("join.scanning"), "none", "block"))

    notice_lbl = label("join-load-notice", PLACEHOLDER, {
        "position": keyword("relative"), "display": keyword("none"),
        **typeface("lowpixel", 12.5, 20, rgb(VALUE, 0.95)),
        "white-space": keyword("nowrap"), "overflow": keyword("hidden"), "text-overflow": keyword("ellipsis"),
        "max-width": length(300), "margin-left": length(10), "text-align": keyword("right"),
    })
    doc.bind("join-load-notice.text", "join-load-notice", "text", _s("join.notice"))
    doc.bind("join-load-notice.display", "join-load-notice", "display", _sel(_s("join.scanning"), "block", "none"))

    right_meta = group("join-filters-right", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("center"), "flex-shrink": number(0), "margin-left": length(8),
    }, [sort_btn, sort_dir, clear_sort, status_lbl, notice_lbl])

    row2 = group("join-topbar-r2", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "flex-wrap": keyword("wrap"), "align-items": keyword("center"), "justify-content": keyword("space-between"),
        "row-gap": length(4), "width": length(100, "%"), "min-height": length(30),
        "padding-left": length(10), "padding-right": length(10), "padding-top": length(4), "padding-bottom": length(4),
        "box-sizing": keyword("border-box"),
    }, [r2_bg, filters_left, right_meta])

    # Slim 3 dp scan progress rail along the toolbar foot — hidden when idle!
    load_fill = group("join-load-fill", {
        "position": keyword("relative"), "display": keyword("none"),
        "width": length(0, "%"), "height": length(3),
        "background-color": colour(rgb(PROGRESS, 0.92)),
    })
    doc.bind("join-load-fill.width", "join-load-fill", "width",
             {"op": "*", "args": [{"op": "clamp", "args": [_s("join.progress"), 0, 1]}, 100]})
    doc.bind("join-load-fill.display", "join-load-fill", "display",
             _sel({"op": ">", "args": [_s("join.progress"), 0]}, "block", "none"))
    load_track = group("join-load-track", {
        "position": keyword("relative"), "display": keyword("none"),
        "width": length(100, "%"), "height": length(3),
        "background-color": colour(rgb(PROGRESS, 0.22)), "overflow": keyword("hidden"),
    }, [load_fill])
    doc.bind("join-load-track.display", "join-load-track", "display", _sel(_s("join.scanning"), "block", "none"))

    return group("join-topbar", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("column"),
        "width": length(100, "%"), "flex-shrink": number(0), "margin-bottom": length(8),
    }, [row1, row2, load_track])


def _table_header(doc: Document, wide_cols: dict, vr_cond: dict) -> dict:
    """Sortable column header strip — visible ONLY in Table View (join.view == 0)."""
    bg = vector("join-thead-bg", {**FULL, "pointer-events": keyword("none")}, [
        path("fill", [(0, 0), (_f(1), 0), (_f(1), _f(1)), (0, _f(1))], fill=solid(rgb(OLIVE, 0.18))),
        path("rule", [(0, _f(1, -0.6)), (_f(1), _f(1, -0.6))], closed=False, stroke=stroke(solid(rgb(OLIVE, 0.65)), 1.2)),
    ])
    cells = []
    for column, sort_id, key, _legacy_left, col_w, verb in COLUMNS:
        ident = f"heading-{column}"
        doc.session(verb, verb)
        sorted_by, ascending = _eq(_s("join.sort"), sort_id), _s("join.ascending")
        kids = []
        if key is not None:
            face = label(f"{ident}-label", key, {
                "position": keyword("relative"), "display": keyword("block"),
                **typeface("lowpixel", 11.5, 22, [1, 1, 1, 0.62]),
                "white-space": keyword("nowrap"), "flex-shrink": number(0),
                "pointer-events": keyword("none"),
            })
            kids.append(face)
        else:
            face = list_symbol(f"{ident}-label", column, 0.72, size=13.0)
            face["properties"]["display"] = keyword("block")
            kids.append(face)
        for name, pts, cond in (
            ("up", [(0, 4.5), (3.5, 0.5), (7, 4.5)], ascending),
            ("down", [(0, 0.5), (3.5, 4.5), (7, 0.5)], _not(ascending)),
        ):
            ch_id = f"{ident}-{name}"
            kids.append(vector(ch_id, {
                "position": keyword("relative"), "display": keyword("none"),
                "width": length(7), "height": length(5), "margin-left": length(4),
                "flex-shrink": number(0), "pointer-events": keyword("none"),
            }, [path("c", pts, closed=False, stroke=stroke(solid(rgb(VALUE)), 1.4))]))
            doc.bind(f"{ch_id}.display", ch_id, "display", _sel(_and(sorted_by, cond), "block", "none"))
        focus_rule = vector(f"{ident}-focus", {**FULL, "opacity": number(0), "pointer-events": keyword("none")}, [
            path("r", [(0, _f(1, -1)), (_f(1), _f(1, -1))], closed=False, stroke=stroke(solid(rgb(ORANGE)), 1.6)),
        ])
        kids.append(focus_rule)
        ids = doc.states(ident, {
            "default": [(f"{ident}-focus", "opacity", number(0))],
            "hover": [(f"{ident}-focus", "opacity", number(0.65))],
            "focus": [(f"{ident}-focus", "opacity", number(1))],
            "pressed": [(f"{ident}-focus", "opacity", number(1))],
            "disabled": [(f"{ident}-focus", "opacity", number(0))],
        })
        props = {
            "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
            "align-items": keyword("center"), "height": length(26),
            "box-sizing": keyword("border-box"), "overflow": keyword("hidden"),
        }
        if column == "name":
            props.update({"flex-grow": number(1), "min-width": length(110), "padding-left": length(6), "padding-right": length(6)})
        elif key is None:
            props.update({"width": length(col_w), "justify-content": keyword("center"), "flex-shrink": number(0)})
        else:
            props.update({"width": length(col_w), "padding-left": length(4), "padding-right": length(4), "flex-shrink": number(0)})
        node = group(ident, props, kids, control={"role": "button", "label": key or PLACEHOLDER, "action": verb, "states": ids})
        if column in ("fav", "lock", "ded"):
            doc.bind(f"wide.{ident}.width", ident, "width", _sel(wide_cols, col_w, 20.0))
        elif column == "rep":
            doc.bind(f"wide.{ident}.display", ident, "display", _sel(wide_cols, "flex", "none"))
        elif column == "ping":
            doc.bind(f"wide.{ident}.width", ident, "width", _sel(wide_cols, col_w, 62.0))
        elif column == "players":
            doc.bind(f"wide.{ident}.width", ident, "width", _sel(wide_cols, col_w, 58.0))
        elif column == "type":
            doc.bind(f"wide.{ident}.width", ident, "width", _sel(wide_cols, 148.0, 96.0))
        elif column == "map":
            doc.bind(f"wide.{ident}.width", ident, "width", _sel(wide_cols, 178.0, 110.0))
        doc.bind(f"vr.{ident}.height", ident, "height", _sel(vr_cond, 34.0, 26.0))
        cells.append(node)

    # Trailing spacer matching scrollbar width (14 dp) so columns align flush with rows
    scroll_pad = group("join-thead-pad", {
        "position": keyword("relative"), "display": keyword("block"), "width": length(14), "flex-shrink": number(0),
    })
    header = group("join-table-header", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("center"), "width": length(100, "%"), "flex-shrink": number(0),
        "padding-left": length(6), "box-sizing": keyword("border-box"),
    }, [bg, *cells, scroll_pad])
    doc.bind("join-table-header.display", "join-table-header", "display", _sel(_eq(_s("join.view"), 0), "flex", "none"))
    return header


def _server_item(doc: Document, index: int, *, wide_cols: dict, three_col_tiles: dict, vr_cond: dict) -> dict:
    """One server control morphing cleanly across all 3 views:
    - View 0 (Table): aligned horizontal row, crisp dark/olive divider, orange leading bar on selection
    - View 1 (Media List): chamfered strip card with 45-degree masked map thumb + 2-tier telemetry + occupancy rail
    - View 2 (Graphical Tiles): chamfered multi-column card with hero map banner, overlays, name + occupancy rail
    """
    ident, key = f"server-{index}", f"join.row{index}"
    for col in ("fav", "lock", "ded", "rep"):
        doc.state[f"{key}.{col}"] = {"type": "boolean", "initial": False}
    for col in ("name", "ping", "players", "type", "map", "shot", "mod"):
        doc.state[f"{key}.{col}"] = {"type": "string", "initial": ""}
    doc.state[f"{key}.quality"] = {"type": "number", "initial": 0}
    doc.state[f"{key}.fill"] = {"type": "number", "initial": 0}
    doc.state[f"{key}.occ"] = {"type": "number", "initial": 0}

    is_table = _eq(_s("join.view"), 0)
    is_list = _eq(_s("join.view"), 1)
    is_tile = _eq(_s("join.view"), 2)
    is_card = _ne(_s("join.view"), 0)
    chosen = {"op": "+", "args": [_s("join.first"), index]}
    selected = _eq(_s("join.selected"), chosen)
    visible = {"op": "<", "args": [chosen, _s("join.count")]}

    # --- Plate Layer A: Compact Table Row (View 0) ---
    row_line = vector(f"{ident}-line", {**FULL, "pointer-events": keyword("none")}, [
        path("rule", [(0, _f(1, -0.5)), (_f(1), _f(1, -0.5))], closed=False, stroke=stroke(solid([1, 1, 1, 0.1]), 0.8)),
    ])
    row_hover = vector(f"{ident}-hover", {**FULL, "opacity": number(0), "pointer-events": keyword("none")}, [
        path("wash", [(0, 0), (_f(1), 0), (_f(1), _f(1)), (0, _f(1))],
             fill=linear((0, 0), (_f(1), 0), [(0, rgb(OLIVE, 0.24)), (1, rgb(OLIVE, 0.06))])),
    ])
    row_sel = vector(f"{ident}-selected", {**FULL, "display": keyword("none"), "pointer-events": keyword("none")}, [
        path("wash", [(0, 0), (_f(1), 0), (_f(1), _f(1)), (0, _f(1))],
             fill=linear((0, 0), (_f(1), 0), [(0, rgb(ORANGE, 0.24)), (0.7, rgb(ORANGE, 0.14)), (1, rgb(ORANGE, 0.04))])),
        path("rail", [(0, 0), (3, 0), (3, _f(1)), (0, _f(1))], fill=solid(rgb(ORANGE))),
    ])
    row_focus = vector(f"{ident}-focus", {**FULL, "opacity": number(0), "pointer-events": keyword("none")}, [
        path("rail", [(0, 0), (3, 0), (3, _f(1)), (0, _f(1))], fill=solid(rgb(ORANGE))),
        path("top", [(0, 0.5), (_f(1), 0.5)], closed=False, stroke=stroke(solid(rgb(ORANGE, 0.6)), 1.0)),
        path("bot", [(0, _f(1, -0.5)), (_f(1), _f(1, -0.5))], closed=False, stroke=stroke(solid(rgb(ORANGE, 0.6)), 1.0)),
    ])
    doc.bind(f"{ident}-selected.display", f"{ident}-selected", "display", _sel(_and(is_table, selected), "block", "none"))
    plate_row = group(f"{ident}-plate-row", {**FULL, "display": keyword("block"), "pointer-events": keyword("none")},
                      [row_line, row_hover, row_sel, row_focus])
    doc.bind(f"{ident}-plate-row.display", f"{ident}-plate-row", "display", _sel(is_table, "block", "none"))

    # --- Plate Layer B: Chamfered Card Plate (Views 1 & 2) ---
    card_shape = chamfer_outline(cut_tl=0.0, cut_tr=6.0, cut_br=0.0, cut_bl=12.0)
    card_rest = vector(f"{ident}-card-bg", {**FULL, "opacity": number(0.88), "pointer-events": keyword("none")}, [
        path("fill", card_shape, fill=linear((0, 0), (0, _f(1)), [(0, [0.04, 0.055, 0.035, 0.94]), (1, [0.03, 0.04, 0.025, 0.86])])),
        path("rail", [(0.75, 0.75), (0.75, _f(1, -12.3)), (12.3, _f(1, -0.75)), (_f(1, -0.75), _f(1, -0.75))],
             closed=False, stroke=stroke(linear((0, 0), (_f(1), 0), [(0, rgb(RAIL_DARK, 0.85)), (0.65, rgb(RAIL_DARK, 0.55)),
                                                                    (1, rgb(RAIL_DARK, 0.18))]), 1.3)),
    ])
    card_hot = vector(f"{ident}-card-hot", {**FULL, "opacity": number(0), "pointer-events": keyword("none")}, [
        path("wash", card_shape, fill=linear((0, 0), (0, _f(1)), [(0, [0.06, 0.05, 0.02, 0.6]), (1, [0.11, 0.075, 0.02, 0.85])])),
        path("edge", chamfer_outline(cut_tr=6.0, cut_bl=12.0, inset=0.75), stroke=stroke(solid(rgb(ORANGE, 0.92)), 1.5)),
    ])
    card_sel = vector(f"{ident}-card-sel", {**FULL, "display": keyword("none"), "pointer-events": keyword("none")}, [
        path("wash", card_shape, fill=linear((0, 0), (0, _f(1)), [(0, [0.055, 0.045, 0.018, 0.92]), (1, [0.12, 0.075, 0.015, 0.96])])),
        path("edge", chamfer_outline(cut_tr=6.0, cut_bl=12.0, inset=0.75), stroke=stroke(solid(rgb(ORANGE)), 1.8)),
        path("rail", [(0, 0), (3.5, 0), (3.5, _f(1, -9.0)), (0, _f(1, -12.0))], fill=solid(rgb(ORANGE))),
        path("mark", [(_f(1, -16), 6), (_f(1, -8), 6), (_f(1, -8), 14)], fill=solid(rgb(ORANGE))),
    ])
    doc.bind(f"{ident}-card-sel.display", f"{ident}-card-sel", "display", _sel(_and(is_card, selected), "block", "none"))
    plate_card = group(f"{ident}-plate-card", {**FULL, "display": keyword("none"), "pointer-events": keyword("none")},
                       [card_rest, card_hot, card_sel])
    doc.bind(f"{ident}-plate-card.display", f"{ident}-plate-card", "display", _sel(is_card, "block", "none"))

    # --- Media Hero / Thumbnail (Views 1 & 2) ---
    shot = picture(f"{ident}-shot", "", {**FULL, "pointer-events": keyword("none")}, fit="fill")
    doc.bind(f"{ident}-shot.image", f"{ident}-shot", "image", _s(f"{key}.shot"))
    scrim = vector(f"{ident}-scrim", {**FULL, "display": keyword("none"), "pointer-events": keyword("none")}, [
        path("top", [(0, 0), (_f(1), 0), (_f(1), 34), (0, 34)],
             fill=linear((0, 0), (0, 34), [(0, [0, 0, 0, 0.72]), (1, [0, 0, 0, 0])])),
        path("bot", [(0, _f(1, -48)), (_f(1), _f(1, -48)), (_f(1), _f(1)), (0, _f(1))],
             fill=linear((0, _f(1, -48)), (0, _f(1)), [(0, [0, 0, 0, 0]), (0.55, [0, 0, 0, 0.62]), (1, [0, 0, 0, 0.94])])),
    ])
    doc.bind(f"{ident}-scrim.display", f"{ident}-scrim", "display", _sel(is_tile, "block", "none"))
    # Subtle cut corner highlight along media border
    media_rail = vector(f"{ident}-media-rail", {**FULL, "pointer-events": keyword("none")}, [
        path("b", [(0.5, _f(1, -0.5)), (_f(1, -0.5), _f(1, -0.5))], closed=False, stroke=stroke(solid(rgb(OLIVE, 0.45)), 1.0)),
    ])
    # Overlay tags on Graphical Tile Hero Banner (View 2 only): mode tag top-left, map name bottom-left
    tile_mode = label(f"{ident}-tmode", PLACEHOLDER, {
        "position": keyword("absolute"), "left": length(7), "top": length(6), "max-width": length(160),
        "padding-left": length(6), "padding-right": length(6), "padding-top": length(2), "padding-bottom": length(2),
        "background-color": colour([0, 0, 0, 0.74]),
        **typeface("marine", 11.0, 14, rgb(VALUE, 0.95)),
        "white-space": keyword("nowrap"), "overflow": keyword("hidden"), "text-overflow": keyword("ellipsis"),
        "display": keyword("none"), "pointer-events": keyword("none"),
    })
    doc.bind(f"{ident}-tmode.text", f"{ident}-tmode", "text", _s(f"{key}.type"))
    doc.bind(f"{ident}-tmode.display", f"{ident}-tmode", "display", _sel(is_tile, "block", "none"))

    tile_map = label(f"{ident}-tmap", PLACEHOLDER, {
        "position": keyword("absolute"), "left": length(8), "right": length(8), "bottom": length(5),
        **typeface("marine", 12.0, 15, [1, 1, 1, 0.92]),
        "white-space": keyword("nowrap"), "overflow": keyword("hidden"), "text-overflow": keyword("ellipsis"),
        "display": keyword("none"), "pointer-events": keyword("none"),
    })
    doc.bind(f"{ident}-tmap.text", f"{ident}-tmap", "text", _s(f"{key}.map"))
    doc.bind(f"{ident}-tmap.display", f"{ident}-tmap", "display", _sel(is_tile, "block", "none"))

    media = group(f"{ident}-media", {
        "position": keyword("relative"), "display": keyword("none"),
        "width": length(100, "%"), "max-width": length(1000), "height": length(TILE_HERO_H),
        "overflow": keyword("hidden"), "flex-shrink": number(0), "pointer-events": keyword("none"),
    }, [shot, scrim, media_rail, tile_mode, tile_map])
    doc.bind(f"{ident}-media.display", f"{ident}-media", "display", _sel(is_card, "block", "none"))
    doc.bind(f"{ident}-media.max-width", f"{ident}-media", "max-width",
             _sel(is_list, _sel(vr_cond, MEDIA_THUMB_W_VR, MEDIA_THUMB_W), 1000.0))
    doc.bind(f"{ident}-media.height", f"{ident}-media", "height",
             _sel(is_list, _sel(vr_cond, ROW_H_LIST_VR, ROW_H_LIST), _sel(vr_cond, TILE_HERO_H_VR, TILE_HERO_H)))

    # --- Icons (fav, lock, ded, rep) ---
    icon_nodes = {}
    for col in ("fav", "lock", "ded", "rep"):
        ic = list_symbol(f"{ident}-{col}", col, 1.0, size=14.0)
        doc.bind(f"{ident}-{col}.display", f"{ident}-{col}", "display", _sel(_s(f"{key}.{col}"), "block", "none"))
        icon_nodes[col] = ic

    def icon_slot(col: str) -> dict:
        slot = group(f"{ident}-{col}-slot", {
            "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
            "align-items": keyword("center"), "justify-content": keyword("center"),
            "width": length(24), "flex-shrink": number(0), "pointer-events": keyword("none"),
        }, [icon_nodes[col]])
        # In List/Tile views collapse empty icon slots so badges pack tightly;
        # hide repeater column in narrow 4:3 Table view so Server Name keeps generous room!
        if col == "rep":
            doc.bind(f"{ident}-{col}-slot.display", f"{ident}-{col}-slot", "display",
                     _sel(is_table, _sel(wide_cols, "flex", "none"), _sel(_s(f"{key}.{col}"), "flex", "none")))
            doc.bind(f"{ident}-{col}-slot.width", f"{ident}-{col}-slot", "width", _sel(is_table, 24.0, 18.0))
        else:
            doc.bind(f"{ident}-{col}-slot.display", f"{ident}-{col}-slot", "display",
                     _sel(is_table, "flex", _sel(_s(f"{key}.{col}"), "flex", "none")))
            doc.bind(f"{ident}-{col}-slot.width", f"{ident}-{col}-slot", "width",
                     _sel(is_table, _sel(wide_cols, 24.0, 20.0), 18.0))
        return slot

    lead_icons = group(f"{ident}-icons-lead", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("center"), "flex-shrink": number(0), "pointer-events": keyword("none"),
    }, [icon_slot("fav"), icon_slot("lock"), icon_slot("ded")])

    rep_slot = icon_slot("rep")

    # --- Core Data Labels ---
    name_lbl = label(f"{ident}-name", PLACEHOLDER, {
        "position": keyword("relative"), "display": keyword("block"),
        "flex-grow": number(1), "min-width": length(0),
        "padding-left": length(6), "padding-right": length(6), "box-sizing": keyword("border-box"),
        **typeface("lowpixel", 14.0, 20, [1, 1, 1, 0.9]),
        "white-space": keyword("nowrap"), "overflow": keyword("hidden"), "text-overflow": keyword("ellipsis"),
        "pointer-events": keyword("none"),
    })
    doc.bind(f"{ident}-name.text", f"{ident}-name", "text", _s(f"{key}.name"))
    doc.bind(f"{ident}-name.font-size", f"{ident}-name", "font-size",
             _sel(is_table, _sel(vr_cond, 16.0, 14.0), _sel(vr_cond, 17.5, 15.5)))

    qbars = quality_bars_flex(doc, ident, f"{key}.quality", bar_w=2.4, gap=1.4, low=3.6, step=2.4)
    ping_lbl = label(f"{ident}-ping", PLACEHOLDER, {
        "position": keyword("relative"), "display": keyword("block"),
        "margin-left": length(5), **typeface("lowpixel", 13.5, 18, [1, 1, 1, 0.85]),
        "white-space": keyword("nowrap"), "pointer-events": keyword("none"),
    })
    doc.bind(f"{ident}-ping.text", f"{ident}-ping", "text", _s(f"{key}.ping"))
    net_box = group(f"{ident}-net", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("center"), "width": length(74), "padding-left": length(4), "padding-right": length(4),
        "box-sizing": keyword("border-box"), "flex-shrink": number(0), "pointer-events": keyword("none"),
    }, [qbars, ping_lbl])
    doc.bind(f"{ident}-net.width", f"{ident}-net", "width", _sel(is_table, _sel(wide_cols, 74.0, 62.0), 66.0))

    occ = _s(f"{key}.occ")
    players_lbl = label(f"{ident}-players", PLACEHOLDER, {
        "position": keyword("relative"), "display": keyword("block"),
        "width": length(62), "padding-left": length(4), "padding-right": length(4), "box-sizing": keyword("border-box"),
        **typeface("lowpixel", 13.5, 18, [1, 1, 1, 0.85]),
        "white-space": keyword("nowrap"), "overflow": keyword("hidden"), "flex-shrink": number(0),
        "pointer-events": keyword("none"),
    })
    doc.bind(f"{ident}-players.text", f"{ident}-players", "text", _s(f"{key}.players"))
    doc.bind(f"{ident}-players.color", f"{ident}-players", "color", [
        _sel(_eq(occ, 2), OCC_FULL[ch], _sel(_eq(occ, 1), OCC_ACTIVE[ch], OCC_EMPTY[ch])) for ch in range(4)
    ])
    doc.bind(f"{ident}-players.width", f"{ident}-players", "width", _sel(is_table, _sel(wide_cols, 62.0, 58.0), 48.0))
    doc.bind(f"{ident}-players.text-align", f"{ident}-players", "text-align", _sel(is_table, "left", "right"))
    players_lbl["properties"]["text-align"] = keyword("left")

    type_lbl = label(f"{ident}-type", PLACEHOLDER, {
        "position": keyword("relative"), "display": keyword("block"),
        "width": length(124), "padding-left": length(4), "padding-right": length(10), "box-sizing": keyword("border-box"),
        **typeface("lowpixel", 13.0, 18, [1, 1, 1, 0.8]),
        "white-space": keyword("nowrap"), "overflow": keyword("hidden"), "text-overflow": keyword("ellipsis"),
        "flex-shrink": number(0), "pointer-events": keyword("none"),
    })
    doc.bind(f"{ident}-type.text", f"{ident}-type", "text", _s(f"{key}.type"))
    doc.bind(f"{ident}-type.width", f"{ident}-type", "width", _sel(is_table, _sel(wide_cols, 148.0, 96.0), 126.0))
    doc.bind(f"{ident}-type.color", f"{ident}-type", "color",
             [_sel(is_list, rgb(VALUE, 0.9)[ch], [1, 1, 1, 0.8][ch]) for ch in range(4)])
    # In Graphical Tiles, mode is shown over the hero map banner so the footer stays crisp & uncluttered!
    doc.bind(f"{ident}-type.display", f"{ident}-type", "display", _sel(is_tile, "none", "block"))

    map_lbl = label(f"{ident}-map", PLACEHOLDER, {
        "position": keyword("relative"), "display": keyword("block"),
        "width": length(146), "flex-grow": number(0), "min-width": length(0),
        "padding-left": length(4), "padding-right": length(4), "box-sizing": keyword("border-box"),
        **typeface("lowpixel", 13.0, 18, [0.76, 0.80, 0.66, 0.9]),
        "white-space": keyword("nowrap"), "overflow": keyword("hidden"), "text-overflow": keyword("ellipsis"),
        "flex-shrink": number(0), "pointer-events": keyword("none"),
    })
    doc.bind(f"{ident}-map.text", f"{ident}-map", "text", _s(f"{key}.map"))
    doc.bind(f"{ident}-map.width", f"{ident}-map", "width", _sel(is_table, _sel(wide_cols, 178.0, 110.0), 0.0))
    doc.bind(f"{ident}-map.flex-grow", f"{ident}-map", "flex-grow", _sel(is_list, 1, 0))
    doc.bind(f"{ident}-map.display", f"{ident}-map", "display", _sel(is_tile, "none", "block"))

    mod_lbl = label(f"{ident}-mod", PLACEHOLDER, {
        "position": keyword("relative"), "display": keyword("none"),
        "padding-left": length(5), "padding-right": length(5), "margin-left": length(6),
        "background-color": colour(rgb(OLIVE, 0.25)),
        **typeface("marine", 10.5, 16, rgb(VALUE, 0.88)),
        "white-space": keyword("nowrap"), "overflow": keyword("hidden"), "max-width": length(92),
        "text-overflow": keyword("ellipsis"), "flex-shrink": number(0), "pointer-events": keyword("none"),
    })
    doc.bind(f"{ident}-mod.text", f"{ident}-mod", "text", _s(f"{key}.mod"))
    doc.bind(f"{ident}-mod.display", f"{ident}-mod", "display", _sel(_and(is_card, _ne(_s(f"{key}.mod"), "")), "block", "none"))

    # --- Occupancy Foot Bar (Views 1 & 2) ---
    occ_fill = group(f"{ident}-occ-fill", {
        "position": keyword("relative"), "display": keyword("block"),
        "width": length(0, "%"), "height": length(100, "%"),
        "background-color": colour(OCC_EMPTY), "pointer-events": keyword("none"),
    })
    doc.bind(f"{ident}-occ-fill.width", f"{ident}-occ-fill", "width",
             {"op": "*", "args": [{"op": "clamp", "args": [_s(f"{key}.fill"), 0, 1]}, 100]})
    doc.bind(f"{ident}-occ-fill.background-color", f"{ident}-occ-fill", "background-color", [
        _sel(_eq(occ, 2), OCC_FULL[ch], _sel(_eq(occ, 1), rgb(ORANGE, 0.88)[ch], OCC_EMPTY[ch])) for ch in range(4)
    ])
    occ_track = group(f"{ident}-occ-track", {
        "position": keyword("relative"), "display": keyword("none"),
        "width": length(100, "%"), "height": length(2.5), "margin-top": length(4),
        "background-color": colour([1, 1, 1, 0.1]), "overflow": keyword("hidden"),
        "flex-shrink": number(0), "pointer-events": keyword("none"),
    }, [occ_fill])
    doc.bind(f"{ident}-occ-track.display", f"{ident}-occ-track", "display", _sel(is_card, "block", "none"))

    # --- Structured Body Flexbox (morphs cleanly across Table, Media List & Graphical Tiles) ---
    primary = group(f"{ident}-primary", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("center"), "flex-grow": number(1), "min-width": length(0),
        "pointer-events": keyword("none"),
    }, [lead_icons, name_lbl])
    doc.bind(f"{ident}-name.padding-left", f"{ident}-name", "padding-left", _sel(is_table, 6.0, 2.0))

    stats = group(f"{ident}-stats", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("center"), "justify-content": keyword("flex-start"),
        "margin-top": length(0), "flex-shrink": number(0), "pointer-events": keyword("none"),
    }, [net_box, rep_slot, players_lbl])
    doc.bind(f"{ident}-stats.justify-content", f"{ident}-stats", "justify-content",
             _sel(is_tile, "space-between", "flex-start"))
    doc.bind(f"{ident}-stats.margin-top", f"{ident}-stats", "margin-top", _sel(is_tile, 4.0, 0.0))

    row_top = group(f"{ident}-rowtop", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("center"), "flex-grow": number(1), "min-width": length(0),
        "pointer-events": keyword("none"),
    }, [primary, stats])
    doc.bind(f"{ident}-rowtop.flex-direction", f"{ident}-rowtop", "flex-direction", _sel(is_tile, "column", "row"))
    doc.bind(f"{ident}-rowtop.align-items", f"{ident}-rowtop", "align-items", _sel(is_tile, "stretch", "center"))
    doc.bind(f"{ident}-rowtop.flex-grow", f"{ident}-rowtop", "flex-grow", _sel(is_list, 0, 1))

    meta = group(f"{ident}-meta", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("center"), "margin-top": length(0), "flex-shrink": number(0),
        "pointer-events": keyword("none"),
    }, [type_lbl, map_lbl, mod_lbl])
    doc.bind(f"{ident}-meta.margin-top", f"{ident}-meta", "margin-top", _sel(is_list, 4.0, 0.0))
    doc.bind(f"{ident}-meta.display", f"{ident}-meta", "display",
             _sel(is_tile, _sel(_ne(_s(f"{key}.mod"), ""), "flex", "none"), "flex"))

    body = group(f"{ident}-body", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("center"), "justify-content": keyword("space-between"),
        "flex-grow": number(1), "min-width": length(0), "box-sizing": keyword("border-box"),
        "padding-left": length(6), "padding-right": length(6), "padding-top": length(0), "padding-bottom": length(0),
        "pointer-events": keyword("none"),
    }, [row_top, meta, occ_track])
    doc.bind(f"{ident}-body.flex-direction", f"{ident}-body", "flex-direction", _sel(is_table, "row", "column"))
    doc.bind(f"{ident}-body.align-items", f"{ident}-body", "align-items", _sel(is_table, "center", "stretch"))
    doc.bind(f"{ident}-body.justify-content", f"{ident}-body", "justify-content",
             _sel(is_table, "space-between", _sel(is_tile, "space-between", "center")))
    doc.bind(f"{ident}-body.padding-left", f"{ident}-body", "padding-left", _sel(is_table, 6.0, 10.0))
    doc.bind(f"{ident}-body.padding-right", f"{ident}-body", "padding-right", _sel(is_table, 6.0, 10.0))
    doc.bind(f"{ident}-body.padding-top", f"{ident}-body", "padding-top", _sel(is_table, 0.0, 6.0))
    doc.bind(f"{ident}-body.padding-bottom", f"{ident}-body", "padding-bottom", _sel(is_table, 0.0, 6.0))

    inner = group(f"{ident}-inner", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("stretch"), "width": length(100, "%"), "height": length(100, "%"),
        "overflow": keyword("hidden"), "pointer-events": keyword("none"),
    }, [plate_row, plate_card, media, body])
    doc.bind(f"{ident}-inner.flex-direction", f"{ident}-inner", "flex-direction", _sel(is_tile, "column", "row"))

    # Interaction events: first Accept selects; second Accept on chosen server moves to JOIN!
    event = f"serverRow{index}"
    doc.events[event] = [{"op": "if", "condition": selected,
                          "then": [{"op": "focus", "control": "join_server"}],
                          "else": [{"op": "setState", "values": {"join.pick": index}}, {"op": "action", "action": "joinPick"}]}]
    # High-contrast states: white text stays bright white on focus/selection (never orange-on-orange!)
    ids = doc.states(ident, {
        "default": [(f"{ident}-hover", "opacity", number(0)), (f"{ident}-focus", "opacity", number(0)),
                    (f"{ident}-card-hot", "opacity", number(0)), (f"{ident}-name", "color", colour([1, 1, 1, 0.9]))],
        "hover": [(f"{ident}-hover", "opacity", number(1)), (f"{ident}-focus", "opacity", number(0)),
                  (f"{ident}-card-hot", "opacity", number(0.7)), (f"{ident}-name", "color", colour([1, 1, 1, 1]))],
        "focus": [(f"{ident}-hover", "opacity", number(1)), (f"{ident}-focus", "opacity", number(1)),
                  (f"{ident}-card-hot", "opacity", number(1)), (f"{ident}-name", "color", colour([1, 1, 1, 1]))],
        "pressed": [(f"{ident}-hover", "opacity", number(1)), (f"{ident}-focus", "opacity", number(1)),
                    (f"{ident}-card-hot", "opacity", number(1)), (f"{ident}-name", "color", colour(rgb(VALUE)))],
        "disabled": [(f"{ident}-hover", "opacity", number(0)), (f"{ident}-focus", "opacity", number(0)),
                     (f"{ident}-card-hot", "opacity", number(0)), (f"{ident}-name", "color", colour([1, 1, 1, 0.4]))],
    })

    slot = group(ident, {
        "position": keyword("relative"), "display": keyword("none"),
        "width": length(100, "%"), "height": length(ROW_H_TABLE),
        "padding-right": length(0), "padding-bottom": length(0),
        "box-sizing": keyword("border-box"), "flex-shrink": number(0), "opacity": number(1),
    }, [inner], control={"role": "button", "label": PLACEHOLDER, "event": event, "states": ids, "detail": index})

    doc.bind(f"{ident}.display", ident, "display", _sel(visible, "block", "none"))
    doc.bind(f"{ident}.width", ident, "width", _sel(is_tile, _sel(three_col_tiles, 33.3333, 50.0), 100.0))
    base_h = _sel(is_tile, _sel(vr_cond, TILE_H_VR, TILE_H),
                  _sel(is_list, _sel(vr_cond, ROW_H_LIST_VR + 6.0, ROW_H_LIST + 6.0),
                       _sel(vr_cond, ROW_H_TABLE_VR, ROW_H_TABLE)))
    # Scale height smoothly above 100 % text while returning exact authored ROW_H_TABLE at 100 %!
    scaled_h = _sel(LARGER, _sel(is_tile, {"op": "+", "args": [base_h, {"op": "*", "args": [42.0, {"op": "-", "args": [TEXT, 1]}]}]},
                                 _sel(is_list, {"op": "+", "args": [base_h, {"op": "*", "args": [28.0, {"op": "-", "args": [TEXT, 1]}]}]},
                                      text_times(base_h))), base_h)
    doc.bind(f"{ident}.height", ident, "height", scaled_h)
    doc.bind(f"{ident}.padding-right", ident, "padding-right", _sel(is_tile, 10.0, 0.0))
    doc.bind(f"{ident}.padding-bottom", ident, "padding-bottom", _sel(is_tile, 10.0, _sel(is_list, 6.0, 0.0)))
    return slot


def _pager_button(doc: Document, ident: str, key: str, verb: str, shown: dict, vr_cond: dict) -> dict:
    """Full-width pager button (PREVIOUS SERVERS / MORE SERVERS)."""
    doc.session(verb, verb)
    bg = vector(f"{ident}-bg", {**FULL, "opacity": number(0.55), "pointer-events": keyword("none")}, [
        path("fill", chamfer_outline(cut_bl=7.0), fill=solid(rgb(OLIVE, 0.25))),
        path("rail", [(0.6, 0.6), (0.6, _f(1, -7.2)), (7.2, _f(1, -0.6)), (_f(1, -0.6), _f(1, -0.6))],
             closed=False, stroke=stroke(solid(rgb(OLIVE, 0.8)), 1.1)),
    ])
    lbl = label(f"{ident}-label", key, {
        "position": keyword("relative"), "display": keyword("block"),
        **typeface("marine", 14.0, 28, [1, 1, 1, 0.85]), "white-space": keyword("nowrap"),
        "pointer-events": keyword("none"),
    })
    ids = doc.states(ident, {
        "default": [(f"{ident}-bg", "opacity", number(0.55)), (f"{ident}-label", "color", colour([1, 1, 1, 0.85]))],
        "hover": [(f"{ident}-bg", "opacity", number(0.95)), (f"{ident}-label", "color", colour(rgb(ORANGE)))],
        "focus": [(f"{ident}-bg", "opacity", number(1)), (f"{ident}-label", "color", colour(rgb(ORANGE)))],
        "pressed": [(f"{ident}-bg", "opacity", number(1)), (f"{ident}-label", "color", colour(rgb(VALUE)))],
        "disabled": [(f"{ident}-bg", "opacity", number(0.25)), (f"{ident}-label", "color", colour([1, 1, 1, 0.35]))],
    })
    btn = group(ident, {
        "position": keyword("relative"), "display": keyword("none"), "flex-direction": keyword("row"),
        "align-items": keyword("center"), "justify-content": keyword("center"),
        "width": length(100, "%"), "height": length(30), "margin-top": length(4), "margin-bottom": length(4),
        "flex-shrink": number(0),
    }, [bg, lbl], control={"role": "button", "label": key, "action": verb, "states": ids})
    doc.bind(f"{ident}.display", ident, "display", _sel(shown, "flex", "none"))
    doc.bind(f"vr.{ident}.height", ident, "height", _sel(vr_cond, 42.0, 30.0))
    return btn


def _loading_overlay(doc: Document) -> dict:
    """Section 13.13 quiet loading rows while scanning with 0 results (no shimmer/spinner)."""
    is_tile = _eq(_s("join.view"), 2)
    rows = []
    for row in range(8):
        box = group(f"join-loading-{row}", {
            "position": keyword("relative"), "display": keyword("block"),
            "width": length(100, "%"), "height": length(28), "margin-bottom": length(4),
            "background-color": colour([1, 1, 1, 0.04]),
            "border-bottom-width": length(1), "border-bottom-color": colour([1, 1, 1, 0.07]),
            "box-sizing": keyword("border-box"), "flex-shrink": number(0),
        })
        doc.bind(f"join-loading-{row}.width", f"join-loading-{row}", "width", _sel(is_tile, 48.0, 100.0))
        doc.bind(f"join-loading-{row}.height", f"join-loading-{row}", "height", _sel(is_tile, 150.0, 28.0))
        rows.append(box)
    holder = group("join-loading", {
        "position": keyword("absolute"), "left": length(0), "top": length(0), "right": length(14), "bottom": length(0),
        "display": keyword("none"), "flex-direction": keyword("column"), "flex-wrap": keyword("nowrap"),
        "column-gap": length(10), "row-gap": length(4), "overflow": keyword("hidden"),
        "pointer-events": keyword("none"),
    }, rows)
    doc.bind("join-loading.flex-direction", "join-loading", "flex-direction", _sel(is_tile, "row", "column"))
    doc.bind("join-loading.flex-wrap", "join-loading", "flex-wrap", _sel(is_tile, "wrap", "nowrap"))
    doc.bind("join-loading.display", "join-loading", "display",
             _sel(_and(_eq(_s("join.count"), 0), _s("join.scanning")), "flex", "none"))
    return holder


def _empty_overlay(doc: Document, vr_cond: dict) -> dict:
    """Context-aware empty state: distinguishes filtered-empty, empty Favorites,
    and empty Internet/LAN scan with one clean non-wordy fix button."""
    shown = _and(_eq(_s("join.count"), 0), _not(_s("join.scanning")))
    filtered = {"op": ">", "args": [_s("join.listed"), 0]}
    is_fav_empty = _and(_eq(_s("join.source"), 2), _not(filtered))

    head = label("join-empty-heading", "#str_231537", {
        "position": keyword("relative"), "display": keyword("block"),
        **typeface("marine", 20.0, 26, HEADING), "margin-bottom": length(6),
    })
    doc.bind("join-empty-heading.text", "join-empty-heading", "text",
             _sel(filtered, "#str_231538", _sel(is_fav_empty, KEY_NO_FAV_HEAD, "#str_231537")))

    body = label("join-empty", "#str_231133", {
        "position": keyword("relative"), "display": keyword("block"), "max-width": length(420),
        **typeface("lowpixel", 15.0, 21, [1, 1, 1, 0.65]), "white-space": keyword("normal"),
        "margin-bottom": length(14),
    })
    doc.bind("join-empty.text", "join-empty", "text",
             _sel(filtered, "#str_231134", _sel(is_fav_empty, KEY_NO_FAV_BODY, "#str_231133")))

    def fix_btn(ident: str, key: str, verb: str, cond: dict) -> dict:
        bg = vector(f"{ident}-bg", {**FULL, "opacity": number(0.6), "pointer-events": keyword("none")}, [
            path("fill", chamfer_outline(cut_bl=10.0), fill=linear((0, 0), (_f(1), 0), [(0, rgb(OLIVE, 0.45)), (1, rgb(OLIVE, 0.12))])),
            path("rail", [(0.75, 0.75), (0.75, _f(1, -10.3)), (10.3, _f(1, -0.75)), (_f(1, -0.75), _f(1, -0.75))],
                 closed=False, stroke=stroke(solid(rgb(RAIL_DARK)), 1.4)),
        ])
        mark = vector(f"{ident}-mark", {
            "position": keyword("relative"), "display": keyword("block"), "width": length(8), "height": length(8),
            "margin-right": length(8), "flex-shrink": number(0), "pointer-events": keyword("none"),
        }, [marker_path("m", 0, 0, 8, rgb(ORANGE))])
        lbl = label(f"{ident}-label", key, {
            "position": keyword("relative"), "display": keyword("block"),
            **typeface("marine", 15.0, 22, [1, 1, 1, 0.9]), "white-space": keyword("nowrap"),
            "pointer-events": keyword("none"),
        })
        ids = doc.states(ident, {
            "default": [(f"{ident}-bg", "opacity", number(0.6)), (f"{ident}-label", "color", colour([1, 1, 1, 0.9]))],
            "hover": [(f"{ident}-bg", "opacity", number(0.95)), (f"{ident}-label", "color", colour(rgb(ORANGE)))],
            "focus": [(f"{ident}-bg", "opacity", number(1)), (f"{ident}-label", "color", colour(rgb(ORANGE)))],
            "pressed": [(f"{ident}-bg", "opacity", number(1)), (f"{ident}-label", "color", colour(rgb(VALUE)))],
            "disabled": [(f"{ident}-bg", "opacity", number(0.25)), (f"{ident}-label", "color", colour([1, 1, 1, 0.35]))],
        })
        btn = group(ident, {
            "position": keyword("relative"), "display": keyword("none"), "flex-direction": keyword("row"),
            "align-items": keyword("center"), "height": length(36),
            "padding-left": length(14), "padding-right": length(20), "flex-shrink": number(0),
        }, [bg, mark, lbl], control={"role": "button", "label": key, "action": verb, "states": ids})
        doc.bind(f"{ident}.display", ident, "display", _sel(_and(shown, cond), "flex", "none"))
        doc.bind(f"vr.{ident}.height", ident, "height", _sel(vr_cond, 46.0, 36.0))
        return btn

    fixes = [
        fix_btn("join_emptyclear", "#str_231422", "joinClearFilters", filtered),
        fix_btn("join_emptyfav", "#str_200033", "joinSourceInternet", is_fav_empty),
        fix_btn("join_emptynew", "#str_200029", "joinNewList", _and(_not(filtered), _not(is_fav_empty))),
    ]
    box = group("join-empty-box", {
        "position": keyword("absolute"), "left": length(16), "top": length(24), "right": length(24),
        "display": keyword("none"), "flex-direction": keyword("column"), "align-items": keyword("flex-start"),
    }, [head, body, *fixes])
    doc.bind("join-empty-box.display", "join-empty-box", "display", _sel(shown, "flex", "none"))
    return box


def _inspector_panel(doc: Document, portrait: dict, wide_cols: dict, vr_cond: dict) -> dict:
    """Docked Server Inspector (right side in landscape, sleek horizontal bottom
    deck in portrait): replaces the occluding hover tooltip, lone floating shot,
    and jagged stacked buttons with one cohesive tactical panel."""
    doc.state.update({
        "join.detail": {"type": "number", "initial": -1},
        "join.detail.row": {"type": "number", "initial": -1},
        "join.detail.valid": {"type": "boolean", "initial": False},
        "join.detail.locked": {"type": "boolean", "initial": False},
        "join.detail.name": {"type": "string", "initial": ""},
        "join.detail.address": {"type": "string", "initial": ""},
        "join.detail.map": {"type": "string", "initial": ""},
        "join.detail.type": {"type": "string", "initial": ""},
        "join.detail.ping": {"type": "string", "initial": ""},
        "join.detail.quality": {"type": "number", "initial": 0},
        "join.detail.players": {"type": "string", "initial": ""},
        "join.detail.fill": {"type": "number", "initial": 0},
        "join.detail.occ": {"type": "number", "initial": 0},
        "join.detail.mod": {"type": "string", "initial": ""},
        "join.detail.fav": {"type": "boolean", "initial": False},
        "join.detail.lock": {"type": "boolean", "initial": False},
        "join.detail.ded": {"type": "boolean", "initial": False},
        "join.detail.rep": {"type": "boolean", "initial": False},
        "join.detail.shot": {"type": "string", "initial": ""},
        "join.detail.playerCount": {"type": "number", "initial": 0},
        "join.detail.settingCount": {"type": "number", "initial": 0},
        "join.shot": {"type": "string", "initial": ""},
        "join.favorite": {"type": "boolean", "initial": False},
    })
    doc.detail = {"state": "join.detail", "none": -1}
    for verb in ("joinServer", "joinSpectate", "joinFavorite", "joinCopyIp"):
        doc.session(verb, verb)

    valid = _s("join.detail.valid")
    has_sel = {"op": ">=", "args": [_s("join.selected"), 0]}

    # Asymmetric chamfered card frame
    frame = vector("join-inspector-frame", {**FULL, "pointer-events": keyword("none")}, [
        path("bg", chamfer_outline(cut_tr=10.0, cut_bl=14.0), fill=solid([0.035, 0.048, 0.03, 0.92])),
        path("rail", chamfer_outline(cut_tr=10.0, cut_bl=14.0, inset=0.6),
             stroke=stroke(solid(rgb(RAIL_CARD, 0.72)), 1.1)),
        path("accent", [(0.75, 18.0), (0.75, 0.75), (48.0, 0.75)], closed=False,
             stroke=stroke(solid(rgb(ORANGE, 0.75)), 1.5)),
    ])

    # Idle placeholder when no server is selected or hovered
    idle_shot = picture("join-idle-shot", "gfx/guis/loadscreens/generic", {
        "position": keyword("relative"), "display": keyword("block"),
        "width": length(100, "%"), "height": length(116), "opacity": number(0.35),
        "margin-bottom": length(12), "pointer-events": keyword("none"),
    }, fit="fill")
    idle_head = label("join-idle-head", KEY_SELECT_HEAD, {
        "position": keyword("relative"), "display": keyword("block"),
        **typeface("marine", 16.0, 22, [1, 1, 1, 0.65]), "margin-bottom": length(6),
    })
    idle_hint = label("join-idle-hint", KEY_SELECT_HINT, {
        "position": keyword("relative"), "display": keyword("block"),
        **typeface("lowpixel", 13.5, 19, [1, 1, 1, 0.45]), "white-space": keyword("normal"),
    })
    idle_box = group("join-inspector-idle", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("column"),
        "flex-grow": number(1), "min-height": length(0), "padding-left": length(12), "padding-right": length(12),
        "padding-top": length(12), "padding-bottom": length(10), "box-sizing": keyword("border-box"),
    }, [idle_shot, idle_head, idle_hint])
    doc.bind("join-inspector-idle.display", "join-inspector-idle", "display", _sel(valid, "none", "flex"))

    # Active Inspector Body
    # 1. Hero Map Preview (join-shot kept for STOCK_BROWSER_PANELS parity!)
    hero_img = picture("join-shot", "", {**FULL, "pointer-events": keyword("none")}, fit="fill")
    doc.bind("join-shot.image", "join-shot", "image",
             _sel(_ne(_s("join.detail.shot"), ""), _s("join.detail.shot"), _s("join.shot")))
    hero_scrim = vector("join-hero-scrim", {**FULL, "pointer-events": keyword("none")}, [
        path("top", [(0, 0), (_f(1), 0), (_f(1), 36), (0, 36)],
             fill=linear((0, 0), (0, 36), [(0, [0, 0, 0, 0.72]), (1, [0, 0, 0, 0])])),
        path("bot", [(0, _f(1, -56)), (_f(1), _f(1, -56)), (_f(1), _f(1)), (0, _f(1))],
             fill=linear((0, _f(1, -56)), (0, _f(1)), [(0, [0, 0, 0, 0]), (0.55, [0, 0, 0, 0.65]), (1, [0, 0, 0, 0.94])])),
        path("frame", chamfer_outline(cut_tr=8.0, inset=0.5), stroke=stroke(solid(rgb(OLIVE, 0.65)), 1.0)),
    ])
    # Top-right floating ping & traits over hero map
    hero_q = quality_bars_flex(doc, "join-hero", "join.detail.quality", bar_w=2.4, gap=1.5, low=3.6, step=2.4)
    hero_ping = label("join-hero-ping", PLACEHOLDER, {
        "position": keyword("relative"), "display": keyword("block"), "margin-left": length(5),
        **typeface("lowpixel", 12.5, 16, [1, 1, 1, 0.95]), "white-space": keyword("nowrap"),
    })
    doc.bind("join-hero-ping.text", "join-hero-ping", "text", _s("join.detail.ping"))
    hero_badges = []
    for col in ("lock", "ded", "rep"):
        ic = list_symbol(f"join-hero-{col}", col, 0.95, size=14.0)
        ic["properties"]["margin-right"] = length(3)
        doc.bind(f"join-hero-{col}.display", f"join-hero-{col}", "display", _sel(_s(f"join.detail.{col}"), "block", "none"))
        hero_badges.append(ic)
    hero_top_right = group("join-hero-tr", {
        "position": keyword("absolute"), "top": length(6), "right": length(8),
        "display": keyword("flex"), "flex-direction": keyword("row"), "align-items": keyword("center"),
        "padding-left": length(6), "padding-right": length(6), "padding-top": length(2), "padding-bottom": length(2),
        "background-color": colour([0, 0, 0, 0.72]), "pointer-events": keyword("none"),
    }, [*hero_badges, hero_q, hero_ping])

    hero_type = label("join-hero-type", PLACEHOLDER, {
        "position": keyword("relative"), "display": keyword("block"),
        **typeface("marine", 11.5, 14, rgb(VALUE, 0.95)),
        "white-space": keyword("nowrap"), "overflow": keyword("hidden"), "text-overflow": keyword("ellipsis"),
    })
    doc.bind("join-hero-type.text", "join-hero-type", "text", _s("join.detail.type"))
    hero_map = label("join-hero-map", PLACEHOLDER, {
        "position": keyword("relative"), "display": keyword("block"),
        **typeface("marine", 14.5, 18, [1, 1, 1, 0.95]),
        "white-space": keyword("nowrap"), "overflow": keyword("hidden"), "text-overflow": keyword("ellipsis"),
    })
    doc.bind("join-hero-map.text", "join-hero-map", "text", _s("join.detail.map"))
    hero_bot = group("join-hero-bot", {
        "position": keyword("absolute"), "left": length(10), "right": length(10), "bottom": length(6),
        "display": keyword("flex"), "flex-direction": keyword("column"), "pointer-events": keyword("none"),
    }, [hero_type, hero_map])

    hero = group("join-inspector-hero", {
        "position": keyword("relative"), "display": keyword("block"),
        "width": length(100, "%"), "max-width": length(1000), "height": length(134), "overflow": keyword("hidden"),
        "flex-shrink": number(0),
    }, [hero_img, hero_scrim, hero_top_right, hero_bot])
    doc.bind("portrait.join-inspector-hero.max-width", "join-inspector-hero", "max-width", _sel(portrait, 236.0, 1000.0))
    doc.bind("portrait.join-inspector-hero.height", "join-inspector-hero", "height",
             _sel(portrait, 168.0, _sel(vr_cond, 108.0, 134.0)))

    # 2. Identity & Address Strip
    d_name = label("join-detail-name", PLACEHOLDER, {
        "position": keyword("relative"), "display": keyword("block"), "width": length(100, "%"),
        **typeface("lowpixel", 15.5, 20, [1, 1, 1, 0.96]),
        "white-space": keyword("normal"), "overflow": keyword("hidden"), "max-height": length(42),
        "margin-bottom": length(4),
    })
    doc.bind("join-detail-name.text", "join-detail-name", "text", _s("join.detail.name"))

    d_addr = label("join-detail-address", PLACEHOLDER, {
        "position": keyword("relative"), "display": keyword("block"), "flex-grow": number(1), "min-width": length(0),
        **typeface("profont", 12.5, 20, [0.72, 0.76, 0.62, 0.9]),
        "white-space": keyword("nowrap"), "overflow": keyword("hidden"), "text-overflow": keyword("ellipsis"),
    })
    doc.bind("join-detail-address.text", "join-detail-address", "text", _s("join.detail.address"))

    copy_btn = icon_button(doc, "join_copyip", KEY_COPY_IP, tooltip_key=KEY_COPY_IP,
                           paths_rest=_icon_copy([1, 1, 1, 0.8]), action="joinCopyIp",
                           width=24.0, height=22.0, vr_cond=vr_cond, cut=0.0)
    copy_btn["properties"]["margin-left"] = length(6)

    addr_row = group("join-detail-addr-row", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("center"), "width": length(100, "%"), "margin-bottom": length(6),
    }, [d_addr, copy_btn])

    # Occupancy meter in Inspector
    d_occ = _s("join.detail.occ")
    d_pl_lbl = label("join-detail-players-hdr", "#str_200038", {
        "position": keyword("relative"), "display": keyword("block"), "flex-grow": number(1),
        **typeface("lowpixel", 11.0, 15, [1, 1, 1, 0.45]),
    })
    d_pl_val = label("join-detail-players-val", PLACEHOLDER, {
        "position": keyword("relative"), "display": keyword("block"),
        **typeface("lowpixel", 12.5, 15, rgb(VALUE, 0.95)), "white-space": keyword("nowrap"),
    })
    doc.bind("join-detail-players-val.text", "join-detail-players-val", "text", _s("join.detail.players"))
    doc.bind("join-detail-players-val.color", "join-detail-players-val", "color", [
        _sel(_eq(d_occ, 2), OCC_FULL[ch], _sel(_eq(d_occ, 1), OCC_ACTIVE[ch], OCC_EMPTY[ch])) for ch in range(4)
    ])
    d_occ_fill = group("join-detail-occ-fill", {
        "position": keyword("relative"), "display": keyword("block"), "width": length(0, "%"), "height": length(100, "%"),
        "background-color": colour(OCC_EMPTY),
    })
    doc.bind("join-detail-occ-fill.width", "join-detail-occ-fill", "width",
             {"op": "*", "args": [{"op": "clamp", "args": [_s("join.detail.fill"), 0, 1]}, 100]})
    doc.bind("join-detail-occ-fill.background-color", "join-detail-occ-fill", "background-color", [
        _sel(_eq(d_occ, 2), OCC_FULL[ch], _sel(_eq(d_occ, 1), rgb(ORANGE, 0.9)[ch], OCC_EMPTY[ch])) for ch in range(4)
    ])
    d_occ_bar = group("join-detail-occ-bar", {
        "position": keyword("relative"), "display": keyword("block"), "width": length(100, "%"), "height": length(3),
        "background-color": colour([1, 1, 1, 0.12]), "margin-top": length(3), "margin-bottom": length(8),
        "overflow": keyword("hidden"),
    }, [d_occ_fill])

    # 3. Scrollable Players & Rules Section
    no_players = label("join-detail-noplayers", KEY_NO_PLAYERS, {
        "position": keyword("relative"), "display": keyword("block"),
        **typeface("profont", 12.0, 16, [1, 1, 1, 0.4]), "margin-bottom": length(6),
    })
    doc.bind("join-detail-noplayers.display", "join-detail-noplayers", "display",
             _sel(_eq(_s("join.detail.playerCount"), 0), "block", "none"))

    player_lines = []
    for idx in range(DETAIL_PLAYERS):
        pid, pkey = f"join-detail-player{idx}", f"join.detail.player{idx}"
        doc.state[pkey] = {"type": "string", "initial": ""}
        ln = label(pid, PLACEHOLDER, {
            "position": keyword("relative"), "display": keyword("none"), "width": length(50, "%"),
            "padding-right": length(6), "box-sizing": keyword("border-box"),
            **typeface("profont", 12.0, 16, [1, 1, 1, 0.85]),
            "white-space": keyword("nowrap"), "overflow": keyword("hidden"), "text-overflow": keyword("ellipsis"),
        })
        doc.bind(f"{pid}.text", pid, "text", _s(pkey))
        doc.bind(f"{pid}.display", pid, "display", _sel(_ne(_s(pkey), ""), "block", "none"))
        player_lines.append(ln)
    players_grid = group("join-detail-players-grid", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "flex-wrap": keyword("wrap"), "width": length(100, "%"), "margin-bottom": length(8),
    }, [no_players, *player_lines])

    rules_hdr = label("join-detail-settings", "#str_200928", {
        "position": keyword("relative"), "display": keyword("block"),
        **typeface("lowpixel", 11.0, 15, [1, 1, 1, 0.45]), "margin-bottom": length(4),
    })
    setting_lines = []
    for idx in range(DETAIL_SETTINGS):
        sid, skey = f"join-detail-setting{idx}", f"join.detail.setting{idx}"
        doc.state[skey] = {"type": "string", "initial": ""}
        ln = label(sid, PLACEHOLDER, {
            "position": keyword("relative"), "display": keyword("none"), "width": length(100, "%"),
            **typeface("profont", 12.0, 16, [0.80, 0.84, 0.72, 0.88]),
            "white-space": keyword("normal"), "margin-bottom": length(1),
        })
        doc.bind(f"{sid}.text", sid, "text", _s(skey))
        doc.bind(f"{sid}.display", sid, "display", _sel(_ne(_s(skey), ""), "block", "none"))
        setting_lines.append(ln)

    details_scroll = group("join-detail-scroll", {
        "position": keyword("relative"), "display": keyword("block"),
        "flex-grow": number(1), "min-width": length(0), "min-height": length(0), "overflow": keyword("auto"),
        "padding-left": length(12), "padding-right": length(12), "padding-top": length(10), "padding-bottom": length(8),
        "box-sizing": keyword("border-box"),
    }, [
        d_name, addr_row,
        group("join-detail-pl-row", {
            "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
            "align-items": keyword("center"), "width": length(100, "%"),
        }, [d_pl_lbl, d_pl_val]),
        d_occ_bar, players_grid, rules_hdr, *setting_lines,
    ])

    active_body = group("join-inspector-active", {
        "position": keyword("relative"), "display": keyword("none"), "flex-direction": keyword("column"),
        "flex-grow": number(1), "min-height": length(0), "width": length(100, "%"), "overflow": keyword("hidden"),
    }, [hero, details_scroll])
    doc.bind("join-inspector-active.display", "join-inspector-active", "display", _sel(valid, "flex", "none"))
    doc.bind("portrait.join-inspector-active.flex-direction", "join-inspector-active", "flex-direction",
             _sel(portrait, "row", "column"))

    # 4. Pinned Non-Wordy Action Footer (JOIN + SPECTATE + Star Favorite Icon)
    # Primary JOIN plate (#str_231033 "JOIN")
    join_shape = chamfer_outline(cut_bl=12.0)
    join_plate = vector("join_server-plate", {**FULL, "opacity": number(0.72), "pointer-events": keyword("none")}, [
        path("fill", join_shape, fill=linear((0, 0), (_f(1), 0), [(0, rgb(OLIVE, 0.72)), (0.6, rgb(OLIVE, 0.45)), (1, rgb(OLIVE, 0.18))])),
        path("rail", [(0.75, 0.75), (0.75, _f(1, -12.3)), (12.3, _f(1, -0.75)), (_f(1, -0.75), _f(1, -0.75))],
             closed=False, stroke=stroke(solid(rgb(RAIL_DARK)), 1.5)),
    ])
    join_hot = vector("join_server-hot", {**FULL, "opacity": number(0), "pointer-events": keyword("none")}, [
        path("fill", join_shape, fill=linear((0, 0), (_f(1), 0), [(0, rgb(ORANGE, 0.42)), (1, rgb(ORANGE, 0.14))])),
        path("edge", chamfer_outline(cut_bl=12.0, inset=0.75), stroke=stroke(solid(rgb(ORANGE)), 1.6)),
    ])
    join_mark = vector("join_server-marker", {
        "position": keyword("relative"), "display": keyword("block"), "width": length(10), "height": length(10),
        "margin-right": length(10), "flex-shrink": number(0), "pointer-events": keyword("none"),
    }, [marker_path("m", 0, 0, 10, rgb(ORANGE))])
    join_lbl = label("join_server-label", VERB_JOIN, {
        "position": keyword("relative"), "display": keyword("block"),
        **typeface("marine", 19.0, 26, [1, 1, 1, 0.94]), "white-space": keyword("nowrap"),
        "pointer-events": keyword("none"),
    })
    join_ids = doc.states("join_server", {
        "default": [("join_server-plate", "opacity", number(0.72)), ("join_server-hot", "opacity", number(0)),
                    ("join_server-label", "color", colour([1, 1, 1, 0.94]))],
        "hover": [("join_server-plate", "opacity", number(0.95)), ("join_server-hot", "opacity", number(0.75)),
                  ("join_server-label", "color", colour([1, 1, 1, 1]))],
        "focus": [("join_server-plate", "opacity", number(1)), ("join_server-hot", "opacity", number(1)),
                  ("join_server-label", "color", colour([1, 1, 1, 1]))],
        "pressed": [("join_server-plate", "opacity", number(1)), ("join_server-hot", "opacity", number(1)),
                    ("join_server-label", "color", colour(rgb(VALUE)))],
        "disabled": [("join_server-plate", "opacity", number(0.22)), ("join_server-hot", "opacity", number(0)),
                     ("join_server-label", "color", colour([1, 1, 1, 0.35]))],
    })
    join_btn = group("join_server", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("center"), "justify-content": keyword("center"),
        "width": length(100, "%"), "height": length(40), "margin-bottom": length(6), "flex-shrink": number(0),
    }, [join_plate, join_hot, join_mark, join_lbl], control={
        "role": "button", "label": "#str_200031", "tooltip": "#str_200031",
        "action": "joinServer", "prompt": VERB_JOIN, "states": join_ids,
    })
    doc.bind("join_server.enabled", "join_server", "enabled", has_sel)
    doc.bind("vr.join_server.height", "join_server", "height", _sel(vr_cond, 48.0, 40.0))

    # SPECTATE plate
    spec_shape = chamfer_outline(cut_bl=9.0)
    spec_plate = vector("join_spectate-plate", {**FULL, "opacity": number(0.5), "pointer-events": keyword("none")}, [
        path("fill", spec_shape, fill=solid([0, 0, 0, 0.72])),
        path("rail", [(0.6, 0.6), (0.6, _f(1, -9.2)), (9.2, _f(1, -0.6)), (_f(1, -0.6), _f(1, -0.6))],
             closed=False, stroke=stroke(solid(rgb(OLIVE, 0.8)), 1.2)),
    ])
    spec_hot = vector("join_spectate-hot", {**FULL, "opacity": number(0), "pointer-events": keyword("none")}, [
        path("fill", spec_shape, fill=solid(rgb(ORANGE, 0.22))),
        path("edge", chamfer_outline(cut_bl=9.0, inset=0.6), stroke=stroke(solid(rgb(ORANGE)), 1.3)),
    ])
    spec_lbl = label("join_spectate-label", SPECTATE_KEY, {
        "position": keyword("relative"), "display": keyword("block"),
        **typeface("marine", 14.0, 22, [1, 1, 1, 0.86]), "white-space": keyword("nowrap"),
        "overflow": keyword("hidden"), "text-overflow": keyword("ellipsis"), "pointer-events": keyword("none"),
    })
    spec_stick = group("join_spectate-stick", {
        "position": keyword("relative"), "display": keyword("block"), "width": length(STICK_GLYPH), "height": length(STICK_GLYPH),
        "margin-left": length(6), "flex-shrink": number(0), "pointer-events": keyword("none"),
    }, device_glyphs(doc, "join_spectate-stick", "left-stick", [1, 1, 1, 0.8], STICK_GLYPH))
    spec_ids = doc.states("join_spectate", {
        "default": [("join_spectate-plate", "opacity", number(0.5)), ("join_spectate-hot", "opacity", number(0)),
                    ("join_spectate-label", "color", colour([1, 1, 1, 0.86]))],
        "hover": [("join_spectate-plate", "opacity", number(0.9)), ("join_spectate-hot", "opacity", number(0.75)),
                  ("join_spectate-label", "color", colour(rgb(ORANGE)))],
        "focus": [("join_spectate-plate", "opacity", number(1)), ("join_spectate-hot", "opacity", number(1)),
                  ("join_spectate-label", "color", colour(rgb(ORANGE)))],
        "pressed": [("join_spectate-plate", "opacity", number(1)), ("join_spectate-hot", "opacity", number(1)),
                    ("join_spectate-label", "color", colour(rgb(VALUE)))],
        "disabled": [("join_spectate-plate", "opacity", number(0.22)), ("join_spectate-hot", "opacity", number(0)),
                     ("join_spectate-label", "color", colour([1, 1, 1, 0.35]))],
    })
    spec_btn = group("join_spectate", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("center"), "justify-content": keyword("center"),
        "flex-grow": number(1), "min-width": length(0), "height": length(34), "padding-left": length(10),
        "padding-right": length(10), "box-sizing": keyword("border-box"),
    }, [spec_plate, spec_hot, spec_lbl, spec_stick], control={
        "role": "button", "label": SPECTATE_KEY, "tooltip": SPECTATE_KEY,
        "action": "joinSpectate", "prompt": SPECTATE_KEY, "states": spec_ids,
    })
    doc.bind("join_spectate.enabled", "join_spectate", "enabled", has_sel)
    doc.bind("vr.join_spectate.height", "join_spectate", "height", _sel(vr_cond, 44.0, 34.0))

    # Favorite STAR ICON BUTTON (replaces giant "ADD TO FAVORITES" / "REMOVE FAVORITE" plate!)
    fav_stick = group("join_favorite-stick", {
        **absolute(right=3, bottom=2, width=14, height=14), "pointer-events": keyword("none"),
    }, device_glyphs(doc, "join_favorite-stick", "right-stick", [1, 1, 1, 0.85], 14.0))
    fav_btn = icon_button(doc, "join_favorite", FAVORITE_KEYS[0], tooltip_key=FAVORITE_KEYS[0],
                          paths_rest=_icon_star_outline([1, 1, 1, 0.85], 7.0),
                          paths_active=_icon_star_filled(rgb(VALUE), 7.2),
                          action="joinFavorite", width=44.0, height=34.0, vr_cond=vr_cond,
                          active=_s("join.favorite"), extra_children=[fav_stick], cut=6.0)
    fav_btn["properties"]["margin-left"] = length(6)
    fav_btn["control"]["tooltip"] = _sel(_s("join.favorite"), FAVORITE_KEYS[1], FAVORITE_KEYS[0])
    doc.bind("join_favorite.enabled", "join_favorite", "enabled", has_sel)

    sec_row = group("join-actions-sec", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("center"), "width": length(100, "%"),
    }, [spec_btn, fav_btn])

    footer = group("join-inspector-footer", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("column"),
        "width": length(100, "%"), "padding-left": length(12), "padding-right": length(12),
        "padding-top": length(8), "padding-bottom": length(12), "box-sizing": keyword("border-box"),
        "border-top-width": length(1), "border-top-color": colour(rgb(OLIVE, 0.3)),
        "flex-shrink": number(0),
    }, [join_btn, sec_row])

    inspector = group("join-inspector", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("column"),
        "width": length(100, "%"), "max-width": length(272), "height": length(100, "%"), "max-height": length(1000),
        "margin-left": length(12), "margin-top": length(0),
        "flex-shrink": number(0), "overflow": keyword("hidden"),
    }, [frame, idle_box, active_body, footer])

    # Landscape fills workspace height (100 %) with scrolling details & pinned footer;
    # Portrait caps at 286 dp tall with hero beside scrolling details above pinned footer!
    doc.bind("layout.join-inspector.max-width", "join-inspector", "max-width",
             _sel(portrait, 1400.0, _sel(vr_cond, 344.0, _sel(wide_cols, 336.0, 272.0))))
    doc.bind("layout.join-inspector.max-height", "join-inspector", "max-height", _sel(portrait, 286.0, 1000.0))
    doc.bind("layout.join-inspector.margin-left", "join-inspector", "margin-left", _sel(portrait, 0.0, 12.0))
    doc.bind("layout.join-inspector.margin-top", "join-inspector", "margin-top", _sel(portrait, 10.0, 0.0))
    return inspector


def entry_dialog_size(keys: tuple) -> tuple:
    longest = max(text_width("marine", text, 20) for key in keys for text in table_text(key).values())
    action_w = round(max(180.0, longest + 50), 1)
    return round(max(480.0, 2 * action_w + 30 + 33 + 12), 1), action_w


def join_ip_modal(doc: Document) -> dict:
    """Direct IP Connection dialog (JOIN IP ADDRESS)."""
    doc.state.update({"join.address": {"type": "string", "initial": ""}, "join.addressError": {"type": "string", "initial": ""},
                      "join.clientip": {"type": "string", "initial": ""}})
    doc.session("joinConnect", "joinConnect")
    width_dp, action_w = entry_dialog_size(("#str_200171", "#str_200168"))
    row_w = width_dp - U * 50
    doc.events["joinAddressEntered"] = [{"op": "action", "action": "joinConnect"}]
    field = text_row(doc, "join-address", "#str_200025", row_w, 29, "join.address", "joinAddressEntered", ADDRESS_BYTES, U * ENTRY_ROW,
                     caption=False)
    column = group("join-ip-rows", {**absolute(left=U * 25, top=U * 25, width=row_w, height=U * ENTRY_ROW), "display": keyword("flex"),
                                    "flex-direction": keyword("column")}, [field])
    text_source(doc)
    stack_row(doc, field, row_w, 29, U * ENTRY_ROW)
    doc.bind("text.join-ip-rows.height", "join-ip-rows", "height", text_times(U * ENTRY_ROW))
    line = U * 16
    grown = lambda height: {"op": "*", "args": [height, {"op": "-", "args": [TEXT, 1]}]}  # noqa: E731
    error = label("join-address-error", PLACEHOLDER, {**absolute(left=U * 25 + 21, top=U * 51, width=row_w - 21, height=U * 16),
                                                      **typeface("lowpixel", 13, U * 16, rgb(ERROR)), "white-space": keyword("nowrap"),
                                                      "overflow": keyword("hidden"), "display": keyword("none")})
    doc.bind("join-address-error.text", "join-address-error", "text", _s("join.addressError"))
    doc.bind("join-address-error.display", "join-address-error", "display",
             _sel(_ne(_s("join.addressError"), ""), "block", "none"))
    yours = label("join-yourip", "#str_200180", {**absolute(left=U * 25 + 21, top=U * 70, width=U * 130, height=U * 16),
                                                  **typeface("marine", 15, U * 16, [1, 1, 1, 0.4]), "white-space": keyword("nowrap"),
                                                  "overflow": keyword("hidden")})
    address = label("join-yourip-value", PLACEHOLDER, {**absolute(left=U * 25 + 21 + U * 134, top=U * 70, width=row_w - 21 - U * 134,
                                                                 height=U * 16), **typeface("marine", 15, U * 16, rgb(VALUE, 0.8)),
                                                       "white-space": keyword("nowrap"), "overflow": keyword("hidden")})
    doc.bind("join-yourip-value.text", "join-yourip-value", "text", _s("join.clientip"))
    for node, below in ((error, grown(U * ENTRY_ROW)), (yours, text_sum(grown(U * ENTRY_ROW), grown(line))),
                        (address, text_sum(grown(U * ENTRY_ROW), grown(line)))):
        top = node["properties"]["top"]["value"]
        doc.bind(f"text.{node['id']}.top", node["id"], "top", _sel(LARGER, text_sum(top, below), top))
        doc.bind(f"text.{node['id']}.height", node["id"], "height", text_times(line))
    doc.bind("text.join-yourip.font-size", "join-yourip", "font-size", {"op": "/", "args": [yours["properties"]["font-size"]["value"], TEXT]})
    doc.events["joinIpConnect"] = [{"op": "if", "condition": _ne(_s("join.address"), ""),
                                    "then": [{"op": "action", "action": "joinConnect"}]}]
    doc.events["joinIpOpen"] = [{"op": "setState", "values": {"join.addressError": ""}}, {"op": "call", "event": "joinIpModalShow"}]
    modal = confirmation(doc, "joinIpModal", "#str_200025", PLACEHOLDER, None, yes_event="joinIpConnect", wide_title=True,
                         contents=[column, error, yours, address], yes_key="#str_200171", no_key="#str_200168", initial="join-address",
                         width_dp=width_dp, action_w=action_w, contents_grow=text_sum(grown(U * ENTRY_ROW), grown(line), grown(line)))
    doc.bind("joinIpModal_yes.enabled", "joinIpModal_yes", "enabled", _ne(_s("join.address"), ""))
    return modal


def classic_scrollbar(doc, name, viewport, label_key, active, academy, bounds, step=24):
    """Item_ListBox_Paint in retained coordinates. Keep capture, repeat and focus on one native control."""
    def image(part, leaf, props, additive=False):
        ident = name + "-" + part
        if additive:
            props["image-blend"] = keyword("additive")
        node = picture(ident, "", {**props, "pointer-events": keyword("none")}, fit="fill")
        source = _sel(academy, "q4-decl/jk3/controls/" + leaf, "q4-decl/jk2/controls/" + leaf)
        doc.bind(ident + ".image", ident, "image", _sel(active, source, ""))
        return node

    thumb = group(name + "-thumb", {**absolute(0, 0, 24, 24), "opacity": number(1)},
                  [image("grip", "scrollbar_thumb", dict(FULL), True)])
    track_node = group(name + "-track", absolute(left=0, top=24, bottom=24, width=24),
                       [image("rail", "scrollbar", dict(FULL), True), thumb])
    states = doc.states(name, {state: [(thumb["id"], "opacity", number(.5 if state == "disabled" else 1))]
                                for state in ("default", "hover", "focus", "pressed", "disabled")})
    return group(name, bounds, [
        image("up", "scrollbar_arrow_up_a", absolute(0, 0, 24, 24)), track_node,
        image("down", "scrollbar_arrow_dwn_a", absolute(left=0, bottom=0, width=24, height=24))],
        control={"role": "scrollbar", "label": label_key, "viewport": viewport, "lineStep": step,
                 "lineButtons": True, "minimumThumb": 24, "fixedThumb": True, "stepByRow": True,
                 "parts": {"track": track_node["id"], "thumb": thumb["id"]}, "states": states})


def _classic_browser(doc: Document, visible: dict) -> dict:
    """Retail joinserver.menu coordinates in the 640 by 480 menu space."""
    academy = _s("join.info.academy")
    doc.session("joinDataRate", "joinDataRate")
    doc.state["join.browser.rate"] = {"type": "string", "initial": ""}
    for i in range(38):
        doc.state[f"join.browser.label{i}"] = {"type": "string", "initial": ""}

    def caption(i):
        return _s(f"join.browser.label{i}")

    def rect(x, y, w, h):
        return absolute(left=x*1.5, top=y*1.5, width=w*1.5, height=h*1.5)

    def geometry(ident, outcast, jedi):
        for prop, jo, ja in zip(("left", "top", "width", "height"), outcast, jedi):
            if jo != ja:
                doc.bind(ident + "." + prop, ident, prop, _sel(academy, ja*1.5, jo*1.5))
        return rect(*outcast)

    def image(ident, jo, ja, props):
        node = picture(ident, "", {**props, "pointer-events": keyword("none")}, fit="fill")
        jo = "q4-decl/jk2/controls/" + jo if jo else ""
        ja = "q4-decl/jk3/controls/" + ja if ja else ""
        doc.bind(ident + ".image", ident, "image", _sel(visible, _sel(academy, ja, jo), ""))
        return node

    def text(ident, value, props, size=17, tint=(1, 1, 1, 1), align="center"):
        node = label(ident, PLACEHOLDER, {**props, **typeface("profont", size, size+5, list(tint)),
                     "display": keyword("block"), "text-align": keyword(align), "pointer-events": keyword("none"),
                     "white-space": keyword("nowrap"), "overflow": keyword("hidden"), "text-overflow": keyword("ellipsis")})
        doc.bind(ident + ".text", ident, "text", value)
        return node

    nodes = [
        image("arena-center", "", "main_centerblue", rect(156, 154, 320, 240)),
        image("arena-left", "", "menu_side_text", rect(0, 0, 160, 480)),
        image("arena-right", "", "menu_side_text_right", rect(480, 0, 160, 480)),
        image("arena-frame", "menu1", "main_background", FULL),
        image("arena-band", "menu_blendbox", "menu_blendbox", rect(50, 4, 540, 16)),
        text("arena-heading", caption(0), rect(50, 4, 540, 16), 19),
    ]
    for name, pos in (("filter", (240, 24, 384, 60)), ("actions", (5, 398, 630, 22))):
        ident = "arena-base-" + name
        nodes.append(group(ident, {**rect(*pos), "display": keyword("none"),
                     "background-color": colour([0, 0, .35, .9])}, []))
        doc.bind(ident + ".show", ident, "display", _sel(academy, "block", "none"))

    def button(ident, value, action, jo, ja, hint=None, *, event=False, suffix=None, enabled=None, sort=None):
        small = jo[3] <= 26
        art = image(ident + "-art", "menu_blendbox3" if small else "menu_buttonback", "menu_buttonback",
                    {**FULL, "opacity": number(0)})
        controls = [art]
        for game, tint in (("jo", [.65, .65, 1, 1]), ("ja", [1, .682, 0, 1])):
            lid = ident + "-" + game
            props = {**absolute(left=0, top=0, bottom=0), "width": length(53 if suffix else 100, "%"),
                     "top": length(3 if small else 6)}
            controls.append(text(lid, value, props, 15 if small else 18, tint))
            doc.bind(lid + ".show", lid, "display", _sel(academy if game == "ja" else _not(academy), "block", "none"))
        if suffix:
            controls.append(text(ident + "-value", suffix, {"position": keyword("absolute"), "left": length(53, "%"),
                                 "width": length(47, "%"), "top": length(3), "bottom": length(0)}, 15))
        states = doc.states(ident, {
            state: [(art["id"], "opacity", number(1 if hot else 0))] + [
                (node["id"], "color", colour([1, 1, 1, 1]) if hot else node["properties"]["color"]) for node in controls[1:]]
            for state, hot in (("default", False), ("hover", True), ("focus", True), ("pressed", True), ("disabled", False))
        })
        control = {"role": "button", "label": PLACEHOLDER, "states": states, "event" if event else "action": action}
        if hint is not None:
            control["detail"] = JOIN_ROWS + 100 + hint
        props = {**geometry(ident, jo, ja), "opacity": number(1)}
        if enabled:
            doc.bind(ident + ".enabled", ident, "enabled", enabled)
            doc.bind(ident + ".dim", ident, "opacity", _sel(enabled, 1, .45))
        if sort is not None:
            props["background-color"] = colour([.25, .25, .8, 0])
            doc.bind(ident + ".sort", ident, "background-color", [.25, .25, .8, _sel(_eq(_s("join.sort"), sort), .6, .2)])
        nodes.append(group(ident, props, controls, control=control))

    button("arena-scan", caption(1), "joinNewList", (16, 25, 180, 30), (15, 26, 180, 26), 18)
    button("arena-refresh", _s("join.info.label1"), "joinRefresh", (16, 60, 180, 30), (15, 54, 180, 26), 2)
    source = _sel(_eq(_s("join.source"), 0), "#str_200033", _sel(_eq(_s("join.source"), 1), "#str_200034", KEY_FAVORITES))
    button("arena-source", source, "onTabNext", (250, 22, 200, 24), (250, 26, 180, 18), 19, event=True)
    button("arena-mod", _sel(_ne(_s("join.mod"), ""), _s("join.mod"), "#str_223005"), "joinModNext",
           (250, 47, 200, 24), (250, 44, 180, 18), 20)
    doc.state["join.arenaMode"] = {"type": "number", "initial": 0}
    doc.state["join.arenaAcademy"] = {"type": "boolean", "initial": False}
    doc.events["onRightClick::arena-mode"] = [{"op": "action", "action": "joinGameTypePrevious"}]
    button("arena-mode", caption(2), "joinGameTypeNext", (250, 72, 200, 24), (250, 62, 180, 18), 21,
           suffix=_sel(_eq(_s("join.gameType"), 0), FILTER_ALL_TYPES, _s("join.gameTypeName")))
    for i, key in enumerate(("Empty", "Full", "Rate")):
        # Q4 stores an exclusion mask. Both retail checkboxes mean include.
        suffix = _s("join.browser.rate") if i == 2 else _sel(_s("join.filter" + key), caption(17), caption(16))
        button("arena-" + key.lower(), caption(3+i), "joinDataRate" if i == 2 else "joinFilter" + key,
               (460, 22+i*25, 150, 24), (430, 26+i*18, 180, 18), 22+i, suffix=suffix)
    columns = (("name", 10, 265, 1), ("map", 275, 125, 4), ("players", 400, 60, 2),
               ("type", 460, 100, 3), ("ping", 560, 52, 0))
    for i, (key, x, width, sort) in enumerate(columns):
        action = ("joinSortName", "joinSortMap", "joinSortPlayers", "joinSortGameType", "joinSortPing")[i]
        button("arena-sort-" + key, caption(9+i), action, (x, 103, width, 26), (x, 88, width, 26), 25+i, sort=sort)

    rows = []
    for i in range(JOIN_ROWS):
        ident = f"server-{i}-classic"
        pos = {"op": "+", "args": [_s("join.first"), i]}
        chosen = _eq(_s("join.selected"), pos)
        event = f"arenaSelect{i}"
        doc.events[event] = [{"op": "if", "condition": chosen, "then": [{"op": "action", "action": "joinServer"}],
                              "else": [{"op": "setState", "values": {"join.pick": i}}, {"op": "action", "action": "joinPick"}]}]
        cells = [text(ident + "-" + key, _s(f"join.row{i}.{key}"), rect(x-9, 3, width-3, 18), 15,
                      align="left" if col < 2 else "center") for col, (key, x, width, _) in enumerate(columns)]
        line = group(ident + "-focus", {**FULL, "pointer-events": keyword("none"), "opacity": number(0),
                     "background-color": colour([.35, .5, 1, .32])}, [])
        states = doc.states(ident, {state: [(line["id"], "opacity", number(1 if hot else 0))]
                             for state, hot in (("default", False), ("hover", True), ("focus", True),
                                                ("pressed", True), ("disabled", False))})
        rows.append(group(ident, {"position": keyword("relative"), "display": keyword("none"), "height": length(30),
                     "box-sizing": keyword("border-box"), "border-width": length(.5), "border-color": colour([.2, .2, .5, .5]),
                     "background-color": colour([0, 1, 0, 0])}, [line, *cells],
                     control={"role": "button", "label": "#str_200036", "states": states, "event": event}))
        doc.bind(ident + ".display", ident, "display", _sel({"op": "<", "args": [pos, _s("join.count")]}, "block", "none"))
        doc.bind(ident + ".pitch", ident, "height", _sel(academy, 39, 30))
        doc.bind(ident + ".mark", ident, "background-color", [_sel(academy, 1, 0), 1, _sel(academy, 1, 0), _sel(chosen, .25, 0)])
    nodes.append(group("arena-servers", {**geometry("arena-servers", (10, 128, 604, 225), (10, 112, 604, 264)),
                 "overflow": keyword("auto"), "background-color": colour([.25, .25, .8, .25])}, rows))
    nodes.append(classic_scrollbar(doc, "arena-scroll", "arena-servers", "#str_200187", visible, academy,
                                  geometry("arena-scroll", (614, 129, 16, 223), (614, 113, 16, 262)), 30))
    nodes.append(text("arena-status", _sel(_ne(_s("join.notice"), ""), _s("join.notice"), _s("join.status")),
                      geometry("arena-status", (10, 360, 285, 25), (10, 376, 285, 20)), 15, align="left"))
    button("arena-prev", "#str_231131", "serversNewer", (300, 360, 90, 22), (300, 376, 90, 20),
           enabled={"op": ">", "args": [_s("join.first"), 0]})
    button("arena-next", "#str_231132", "serversOlder", (395, 360, 90, 22), (395, 376, 90, 20),
           enabled={"op": "<", "args": [{"op": "+", "args": [_s("join.first"), JOIN_ROWS]}, _s("join.count")]})
    button("arena-view", "#str_234133", "arenaExtended", (510, 360, 120, 22), (510, 376, 120, 20), event=True)
    for i, (slot, action, hint) in enumerate(((5, "joinPasswordOpen", 30), (10, "joinNewFavorite", 31),
                                              (14, "joinFavorite", 32), (16, "joinInfo", 34), (17, "joinLookupOpen", 35))):
        value = _s(f"join.info.label{slot}")
        if slot == 14:
            value = _sel(_s("join.favorite"), _s("join.info.label15"), value)
        button(f"arena-action{i}", value, action, (10+i*125, 390, 120, 32), (10+i*125, 402, 120, 20),
               hint, enabled=_s("join.info.available") if slot in (5, 14, 16) else None)
    button("arena-back", caption(14), "back", (10, 430, 200, 32), (59, 444, 130, 24), 36)
    doc.session("joinExit", "joinExit")
    doc.state["join.exit"] = {"type": "string", "initial": ""}
    button("arena-exit", _s("join.exit"), "joinExit", (255,444,130,24), (255,444,130,24))
    nodes[-1]["properties"]["display"] = keyword("none")
    doc.bind("arena-exit.show", "arena-exit", "display", _sel(_and(academy, _ne(_s("join.exit"), "")), "block", "none"))
    button("arena-join", caption(15), "joinServer", (430, 430, 200, 32), (455, 444, 175, 32), 37,
           enabled=_ne(_s("join.selected"), -1))
    for slot in (2, *range(18, 38)):
        if slot == 33:
            continue
        ident = f"arena-help{slot}"
        value = _s("join.info.label2") if slot == 2 else caption(slot)
        if slot == 32:
            value = _sel(_s("join.favorite"), caption(33), value)
        nodes.append(text(ident, value, geometry(ident, (15, 462, 610, 18), (15, 423, 610, 18)), 15, [.45, .85, 1, 1]))
        doc.bind(ident + ".show", ident, "display", _sel(_eq(_s("join.detail"), JOIN_ROWS + 100 + slot), "block", "none"))
    panel = group("arena-browser", {**absolute(top=0, width=960, height=720), "left": length(50, "%"),
                  "margin-left": length(-480), "background-color": colour([0, 0, 0, 1])}, nodes)
    return group("arena-screen", {**FULL, "display": keyword("none"), "background-color": colour([0, 0, 0, 1])}, [panel])


def _subpage_frame(doc: Document, stage: dict, back_bar: dict, overlays: list) -> dict:
    """Full-bleed widescreen-aware sub-page shell keeping exact Multiplayer ->
    Join Game -> Multiplayer band, crumb and title transition choreography."""
    doc.state["join.extended"] = {"type": "boolean", "initial": False}
    visible = _and(_s("join.classic"), _and(_not(_s("join.extended")), _ne(_s("join.browser.label0"), "")))
    browser = _classic_browser(doc, visible)
    doc.events["arenaExtended"] = [{"op": "setState", "values": {"join.extended": True}},
                                   {"op": "focus", "control": "join_newlist"}]
    doc.events["arenaClassic"] = [{"op": "setState", "values": {"join.extended": False}},
                                  {"op": "focus", "control": "arena-scan"}]
    doc.events["onBack"] = [{"op": "if", "condition": _and(_s("join.extended"), _s("join.classic")),
                             "then": [{"op": "call", "event": "arenaClassic"}], "else": [{"op": "action", "action": "back"}]}]
    doc.bind("arena-screen.visible", "arena-screen", "display", _sel(visible, "block", "none"))
    doc.bind("join-stage-wrap.visible", "join-stage-wrap", "display", _sel(visible, "none", "flex"))
    for row in range(JOIN_ROWS):
        doc.events[f"joinFocus{row}"] = [{"op": "if", "condition": visible,
            "then": [{"op": "focus", "control": f"server-{row}-classic"}],
            "else": [{"op": "focus", "control": f"server-{row}"}]}]
    panel = group("join-panel", {**absolute(left=0, top=0, right=0, bottom=0), "opacity": number(1)}, [stage, back_bar, browser])
    content = group("content", {**absolute(left=0, top=0, right=0, bottom=0), "transform": transform(), "opacity": number(1)}, [panel])

    canvas_titles = {**absolute(top=0, width=CANVAS_W, height=720), "left": length(50, "%"), "margin-left": length(-CANVAS_W / 2)}
    titles = group("titles", {**canvas_titles, "pointer-events": keyword("none")}, [
        group("crumb-clip", {**absolute(left=U * CRUMB_SLOT[0], top=0, width=U * CRUMB_SPAN, height=U * 40), "overflow": keyword("hidden")}, [
            label("crumb", "#str_200002", {**absolute(left=0, top=U * TITLE_SLOT[1], width=U * PAGE_TITLE_W, height=U * PAGE_TITLE_H),
                                           **typeface("marine", 18, U * PAGE_TITLE_H, [1, 1, 1, 0.4]), "white-space": keyword("nowrap"),
                                           "transform": crumb_transform()})]),
        page_title("title", "#str_200187", *SUBPAGE_SLOT),
    ])
    fixed_text(doc, titles)
    bands = framing_bands("band")
    page_top, sub_top = transform(*TOP_TO_PAGE), transform(*TOP_TO_SUBPAGE)
    bands[0]["properties"]["transform"] = sub_top
    bands[1]["properties"]["transform"] = transform(*BOTTOM_TO_PAGE)
    # Anchor bottom framing band geometry to the actual bottom edge so 5:4 and portrait stay flush!
    for drawn in bands[1].get("paths", []):
        for command in drawn["commands"]:
            for pt in command.get("points", []):
                if isinstance(pt[1], (int, float)):
                    pt[1] = {"fraction": 1, "dp": round(pt[1] - 720, 4)}

    # Full-width subtle darkening backing behind the entire workspace
    backing_node = backing("join-backing")
    backing_node["properties"] = {**FULL, "opacity": number(1), "pointer-events": keyword("none")}
    backing_node["paths"] = [path("shade", [(0, 0), (_f(1), 0), (_f(1), _f(1)), (0, _f(1))],
                                  fill=solid([0, 0, 0, BACKING_ALPHA]))]

    identity, swept_left = transform(), transform(-640 * U, 0)
    white = lambda alpha: colour([1, 1, 1, alpha])  # noqa: E731
    fits = crumb_fits("#str_200002")
    variants = [("", CRUMB_SCALE)] + [(f"-{language}", fit) for language, fit in fits.items()]
    doc.timelines.add("arrive", 150, [
        track("content", "opacity", [(0, number(1)), (1, number(1)), (150, number(1))]),
        track("content", "transform", [(0, identity), (1, identity), (150, identity)]),
        track("join-panel", "opacity", [(0, number(0)), (1, number(0)), (150, number(1))]),
        track("join-backing", "opacity", [(0, number(0)), (1, number(0)), (150, number(1))]),
        track("title", "color", [(0, white(0.5)), (1, white(0.5)), (150, white(0.5))]),
    ])
    doc.timelines.add("rest", 1, [
        track("band-top", "transform", [(0, sub_top), (1, sub_top)]),
        track("content", "transform", [(0, identity), (1, identity)]),
        track("content", "opacity", [(0, number(1)), (1, number(1))]),
        track("join-panel", "opacity", [(0, number(0)), (1, number(0))]),
        track("join-backing", "opacity", [(0, number(0)), (1, number(0))]),
        track("title", "color", [(0, white(0.5)), (1, white(0.5))]),
        track("crumb", "color", [(0, white(0.4)), (1, white(0.4))]),
        track("crumb-clip", "width", [(0, length(U * CRUMB_SPAN)), (1, length(U * CRUMB_SPAN))]),
    ])
    doc.timelines.add("subpageLeave", 300, [
        track("title", "color", [(0, white(0)), (1, white(0)), (300, white(0))]),
        track("content", "transform", [(0, identity), (300, swept_left)]),
        track("join-panel", "opacity", [(0, number(1)), (250, number(0)), (300, number(0))]),
        track("join-backing", "opacity", [(0, number(1)), (250, number(0)), (300, number(0))]),
        track("band-top", "transform", [(0, sub_top, ACCEL), (300, page_top)]),
        track("crumb-clip", "width", [(0, length(U * CRUMB_SPAN)), (150, length(U * CRUMB_SPAN)), (151, length(U * PAGE_TITLE_W)),
                                      (300, length(U * PAGE_TITLE_W))]),
        track("crumb", "color", [(0, white(0.4)), (150, white(0.4)), (300, white(0.5))]),
    ])
    for suffix, scale in variants:
        fitted = crumb_transform(scale)
        doc.timelines.add(f"crumbRest{suffix}", 1, [track("crumb", "transform", [(0, fitted), (1, fitted)])])
        doc.timelines.add(f"crumbReturn{suffix}", 300, [track("crumb", "transform", [(0, fitted), (150, fitted), (300, identity)])])
    doc.events["onActivate"] = [*by_language(doc, "crumbRest", fits), {"op": "playTimeline", "timeline": "arrive"},
                                {"op": "if", "condition": visible, "then": [{"op": "focus", "control": "arena-scan"}],
                                 "else": [{"op": "focus", "control": "join_newlist"}]}]
    doc.events["onDeactivate"] = [{"op": "playTimeline", "timeline": "rest"}, *by_language(doc, "crumbRest", fits)]
    doc.events["subpageLeave"] = [{"op": "playTimeline", "timeline": "subpageLeave"}, *by_language(doc, "crumbReturn", fits)]

    doc.events["onDeactivate"].append({"op": "setState", "values": {"join.extended": False}})
    furniture = group("join-furniture", {**FULL, "display": keyword("block"), "pointer-events": keyword("none")}, [*bands, titles])
    doc.bind("join-furniture.visible", "join-furniture", "display", _sel(visible, "none", "block"))
    result = doc.build(group("screen", {**FULL, "background-color": colour([0, 0, 0, 1])}, [
        *lit_field("field", 0.7), backing_node, content, furniture, *overlays,
    ]))
    result["canvas"]["minWidth"] = 960
    return result


def _server_dialogs(doc: Document) -> tuple[dict, dict, dict, dict]:
    """Both serverinfo_popmenu layouts use a 360-unit frame and a 16-unit row pitch."""
    academy = _s("join.info.academy")
    # The browser already publishes row focus through join.detail. Keep
    # dialog help subjects outside the selectable server range.
    for i in range(24):
        doc.state[f"join.info.label{i}"] = {"type": "string", "initial": ""}
    for action in ("joinInfoDone", "joinInfoEscape"):
        doc.session(action, action)
    doc.events["joinInfoBack"] = [{"op": "action", "action": "joinInfoEscape"}]
    doc.events["joinInfoHide"] = [{"op": "setState", "values": {"join.info.open": False}}]
    doc.events["joinInfoShow"] = [{"op": "setState", "values": {"join.info.open": True}}]

    def artwork(ident, name, props, *, outcast=False):
        node = picture(ident, "", {**props, "pointer-events": keyword("none")}, fit="fill")
        image = _sel(academy, "" if outcast else "q4-decl/jk3/controls/" + name, "q4-decl/jk2/controls/" + name)
        opened = "join.lookup.open" if ident.startswith("lookup-") else "join.newFavorite.open" if ident.startswith("favorite-") else (
            "join.password.open" if ident.startswith("password-") else "join.info.open")
        doc.bind(ident + ".image", ident, "image", _sel(_s(opened), image, ""))
        return node

    def button(ident, key, props, close=False, entry=False, lookup=None):
        # Academy moves the shared button_glow across the frame. The wider
        # highlight never changes the two adjacent 170-unit input rectangles.
        bg = artwork(ident + "-bg", "menu_buttonback", {
            **absolute(left=0, top=0, width=255, height=45), "opacity": number(0)})
        glow = (("left", 0, -15), ("width", 300, 360), ("top", 0, 4.5), ("height", 45, 39)) if entry else (
            ("left", 0, -15), ("width", 255, 300), ("height", 45, 42))
        if lookup:
            # setitemrect on Search differs from Done and Join.
            lead, span = (0, 225) if ident == "lookup-search" else (-30, 240)
            glow = (("left", 0, lead), ("width", 180, span), ("top", 0, 3), ("height", 45, 39))
        for prop, jo, ja in glow:
            doc.bind(ident + ".glow." + prop, bg["id"], prop, _sel(academy, ja, jo))
        labels = []
        for game, tint in (("jk2", [.65, .65, 1, 1]), ("jk3", [1, .682, 0, 1])):
            lid = ident + "-" + game
            labels.append(label(lid, key, {**FULL, "display": keyword("block"), **typeface("profont", 18, 45, tint),
                                           "text-align": keyword("center"), "pointer-events": keyword("none")}))
            doc.bind(lid + ".text", lid, "text", _s(f"join.info.label{lookup}" if lookup else "join.info.label8" if entry else "join.info.label3" if close else "join.info.label1"))
            doc.bind(lid + ".display", lid, "display", _sel(academy if game == "jk3" else _not(academy), "block", "none"))
        states = doc.states(ident, {
            state: [(bg["id"], "opacity", number(1 if hot else 0))] + [
                (node["id"], "color", colour([1, 1, 1, 1]) if hot else node["properties"]["color"]) for node in labels]
            for state, hot in (("default", False), ("hover", True), ("focus", True), ("pressed", True), ("disabled", False))
        })
        return group(ident, props, [bg, *labels], control={"role": "button", "label": key, "states": states,
                     "detail": JOIN_ROWS + (9 if entry else 4 if close else 2), "action": "joinPasswordDone" if entry else "joinInfoDone" if close else "joinInfo"})

    def hint(slot):
        ident = f"info-desc{slot}"
        node = label(ident, PLACEHOLDER, {
            **absolute(left=0, top=495, width=360 if 4 < slot < 19 or slot == 39 else 540, height=30),
            **typeface("profont", 15, 30, [.235, .882, .847, 1]),
            "text-align": keyword("center"), "display": keyword("none"),
            "pointer-events": keyword("none"), "overflow": keyword("hidden")})
        doc.bind(ident + ".text", ident, "text", _s(f"join.info.label{9 if slot == 39 else 4 if slot == 24 else slot}"))
        doc.bind(ident + ".show", ident, "display", _sel(_eq(_s("join.detail"), JOIN_ROWS + slot), "block", "none"))
        doc.bind(ident + ".color", ident, "color",
                 [_sel(academy, 1, .235), _sel(academy, .682, .882), _sel(academy, 0, .847), _sel(academy, .8, 1)])
        doc.bind(ident + ".top", ident, "top", _sel(academy, 510, 507) if 19 <= slot <= 24 else _sel(academy, 246 if slot > 9 else 243, 225) if slot > 4 else _sel(academy, 495, 492))
        return node

    frame = artwork("info-frame", "menu_box_ingame", FULL, outcast=True)
    blue = group("info-blue", {**FULL, "display": keyword("none"), "box-sizing": keyword("border-box"), "border-width": length(1.5),
                                "border-color": colour([0, 0, .8, 1]), "background-color": colour([0, 0, .35, .9])})
    doc.bind("info-blue.display", "info-blue", "display", _sel(academy, "block", "none"))
    band = absolute(left=15, top=7.5, width=510, height=30)
    heading = label("info-title", "#str_200260", {**band, **typeface("profont", 19, 30, [1, 1, 1, 1]),
                                                  "text-align": keyword("center")})
    doc.bind("info-title.text", "info-title", "text", _s("join.info.label0"))
    doc.bind("info-title.color", "info-title", "color", [_sel(academy, .549, 1), _sel(academy, .854, 1), 1, 1])
    rows = []

    def row(ident, items, when=None):
        cells = []
        for col, value in items:
            cid = f"{ident}-{col}"
            x = [2, 40, 90, 135, 320]
            # findplayer retains Outcast columns in both titles.
            xa = x if ident.startswith("lookup-") else [2, 50, 100, 150, 320]
            end = 4 if len(items) == 1 else 3 if col == 0 and len(items) == 2 else col + 1
            cell = label(cid, value if isinstance(value, str) else PLACEHOLDER, {
                **absolute(left=x[col]*1.5, top=0, width=(x[end]-x[col])*1.5, height=24),
                **typeface("profont", 15, 24, [1, 1, 1, 1]), "overflow": keyword("hidden"),
                "white-space": keyword("nowrap"), "text-overflow": keyword("ellipsis")})
            for prop, jo, ja in (("left", x[col], xa[col]), ("width", x[end]-x[col], xa[end]-xa[col])):
                if jo != ja:
                    doc.bind(cid + "." + prop, cid, prop, _sel(academy, ja*1.5, jo*1.5))
            if not isinstance(value, str):
                doc.bind(cid + ".text", cid, "text", value)
            cells.append(cell)
        line = group(ident, {"position": keyword("relative"), "display": keyword("block"), "height": length(24)}, cells)
        if when:
            doc.bind(ident + ".display", ident, "display", _sel(when, "block", "none"))
        rows.append(line)

    for name, key in (("name", "#str_200036"), ("address", "#str_231030"), ("type", "#str_42014"), ("map", "#str_200040")):
        row("info-" + name, [(0, key), (3, _s("join.detail." + name))])
    # The inspector already publishes the map as its first setting.
    for i in range(1, DETAIL_SETTINGS):
        field = _s(f"join.detail.setting{i}")
        row(f"info-rule{i}", [(0, field)], _ne(field, ""))
    count = _s("join.detail.playerCount")
    row("info-columns", [(1, "#str_200198"), (2, "#str_200037"), (3, "#str_200242")], _ne(count, 0))
    for i in range(32):
        doc.state[f"join.info.number{i}"] = {"type": "string", "initial": ""}
        values = [(0, _s(f"join.info.number{i}"))]
        for col, key in enumerate(("score", "ping", "name"), 1):
            name = f"join.info.{key}{i}"
            doc.state[name] = {"type": "string", "initial": ""}
            values.append((col, _s(name)))
        row(f"info-player{i}", values, {"op": ">", "args": [count, i]})
    box = group("info-list", {**absolute(left=15, top=40.5, width=510, height=420),
                "box-sizing": keyword("border-box"), "border-width": length(1.5), "border-color": colour([.5, .5, .5, 1]),
                "background-color": colour([0, 0, 0, .5]), "overflow": keyword("auto")}, rows)
    info_scroll = classic_scrollbar(doc, "info-scroll", "info-list", "#str_200036", _s("join.info.open"),
                                    academy, absolute(499.5, 42, 24, 417))
    panel = group("info-panel", {**absolute(top=90, width=540, height=540), "left": length(50, "%"),
                  "margin-left": length(-270)}, [frame, blue, artwork("info-band", "menu_blendbox", band), heading, box, info_scroll,
                  button("info-refresh", "#str_200028", absolute(left=15, top=465, width=255, height=45)),
                  button("info-done", "#str_232772", absolute(left=270, top=465, width=255, height=45), True),
                  hint(2), hint(4)])
    modal = group("join-info", {**FULL, "display": keyword("none")}, [panel],
                  modal={"initialFocus": "info-done", "back": "joinInfoBack"})
    doc.bind("join-info.display", "join-info", "display", _sel(_s("join.info.open"), "block", "none"))
    password = "join.password"
    doc.state[password] = {"type": "string", "initial": ""}
    doc.state["join.password.open"] = {"type": "boolean", "initial": False}
    for verb in ("joinPasswordDone", "joinPasswordCancel"):
        doc.session(verb, verb)
    for name, verb in (("Back", "Cancel"), ("Entered", "Done")):
        doc.events["joinPassword" + name] = [{"op": "action", "action": "joinPassword" + verb}]
    for name, values in (("Show", {"join.password.open": True}), ("Hide", {"join.password.open": False}),
                         ("Clear", {"join.password.open": False, password: ""})):
        doc.events["joinPassword" + name] = [{"op": "setState", "values": values}]

    def entry_dialog(favorite):
        prefix = "favorite" if favorite else "password"
        shown = _s("join.newFavorite.open" if favorite else "join.password.open")
        field_id = prefix + "-entry"
        field_states = doc.states(field_id, {
            state: [(field_id, "background-color", colour([.25, .25, .25, .75 if hot else .5]))]
            for state, hot in (("default", False), ("hover", True), ("focus", True), ("pressed", True), ("disabled", False))
        })
        x, y, w, h = (15, 88.5, 330, 30) if favorite else (30, 75, 300, 45)
        key = "#str_200025" if favorite else "#str_233850"
        # OpenJK extends the original 21-character favorite field to fit IPv6.
        field = text_row(doc, field_id, key, w, 24, "join.newFavorite.address" if favorite else password,
                         "joinFavoriteEntered" if favorite else "joinPasswordEntered", 48 if favorite else 15, h,
                         allow_empty=True, masked=not favorite, caption=False, feedback=field_states)
        field["control"]["detail"] = JOIN_ROWS + (13 if favorite else 7)
        field["properties"].update({**absolute(left=x, top=y, width=w, height=h),
                                    "background-color": colour([.25, .25, .25, .5])})
        # Keep the retained editor's caret, mask and IME. Both games draw a flat entry box.
        parts = field["control"]["parts"]
        field["children"] = [node for node in field["children"] if node["id"] in (parts["viewport"], parts["validation"])]
        viewport = next(node for node in field["children"] if node["id"] == parts["viewport"])
        viewport["children"] = [node for node in viewport["children"] if node["id"] != field_id + "-field"]
        border = group(prefix + "-border", {"display": keyword("none"), **absolute(left=x, top=y, width=w, height=h),
                       "pointer-events": keyword("none"), "box-sizing": keyword("border-box"),
                       "border-width": length(1.5), "border-color": colour([.79, .64, .22, 1])})
        doc.bind(prefix + "-border.visible", border["id"], "display", _sel(academy, "block", "none"))
        band = absolute(left=15, top=7.5, width=330, height=30)
        title_color = [_sel(academy, .549, 1), _sel(academy, .854, 1), 1, 1]
        heading = label(prefix + "-title", key, {**band, **typeface("profont", 19, 30, [1, 1, 1, 1]),
                                                 "text-align": keyword("center")})
        doc.bind(prefix + "-title.text", heading["id"], "text", _s("join.info.label11" if favorite else "join.info.label6"))
        doc.bind(prefix + "-title.color", heading["id"], "color", title_color)
        background = group(prefix + "-blue", dict(blue["properties"]))
        doc.bind(prefix + "-blue.display", background["id"], "display", _sel(academy, "block", "none"))
        strip = artwork(prefix + "-band", "menu_blendbox", band, outcast=favorite)
        extras = []
        if favorite:
            glow = picture("favorite-title-glow", "", absolute(left=0, top=6, width=405, height=33), fit="fill")
            doc.bind("favorite.glow", glow["id"], "image", _sel(_and(academy, shown), "q4-decl/jk3/controls/menu_buttonback", ""))
            doc.bind("favorite.title.x", heading["id"], "left", _sel(academy, 7.5, 15))
            caption = label("favorite-caption", key, {**absolute(left=15, top=52.5, width=330, height=30),
                            **typeface("profont", 18, 30, [1, 1, 1, 1]), "text-align": keyword("center")})
            doc.bind("favorite.caption", caption["id"], "text", _s("join.info.label12"))
            doc.bind("favorite.color", caption["id"], "color", title_color)
            error = label("favorite-error", PLACEHOLDER, {**absolute(left=15, top=121, width=330, height=42),
                          **typeface("profont", 14, 20, [1, .7, .35, 1]), "text-align": keyword("center")})
            doc.bind("favorite.error", error["id"], "text", _s("join.newFavorite.error"))
            extras = [glow, caption, error]
        done = button(prefix + "-done", "#str_42926", absolute(left=30, top=165, width=300, height=45), True, True)
        if favorite:
            done["control"].update(action="joinSaveFavorite", detail=JOIN_ROWS + 39)
        box = group(prefix + "-panel", {**absolute(top=225, width=360, height=270), "left": length(50, "%"),
                    "margin-left": length(-180)}, [
            artwork(prefix + "-frame", "menu_box_ingame", FULL, outcast=True), background, strip, *extras,
            heading, field, border, done, hint(13 if favorite else 7), hint(39 if favorite else 9)])
        prompt = group("join-" + prefix, {**FULL, "display": keyword("none")}, [box],
                       modal={"initialFocus": field_id, "back": "joinFavoriteBack" if favorite else "joinPasswordBack"})
        doc.bind("join-" + prefix + ".display", prompt["id"], "display", _sel(shown, "block", "none"))
        return prompt

    for verb in ("joinNewFavorite", "joinSaveFavorite", "joinCancelFavorite", "joinPasswordOpen", "joinInfo"):
        doc.session(verb, verb)
    for name in ("address", "error"):
        doc.state["join.newFavorite." + name] = {"type": "string", "initial": ""}
    doc.state["join.newFavorite.open"] = {"type": "boolean", "initial": False}
    doc.events["joinFavoriteEntered"] = [{"op": "action", "action": "joinSaveFavorite"}]
    doc.events["joinFavoriteBack"] = [{"op": "action", "action": "joinCancelFavorite"}]
    for event, active in (("joinFavoriteShow", True), ("joinFavoriteDismiss", False)):
        doc.events[event] = [{"op": "setState", "values": {"join.newFavorite.open": active,
                              "join.newFavorite.error": "", "join.newFavorite.address": ""}}]
        # findplayer_popmenu uses its own feeder, separate from the live browser filter.
    for suffix in ("Open", "Search", "Done", "Join", "Pick", "Escape"):
        doc.session("joinLookup" + suffix, "joinLookup" + suffix)
    doc.state["join.lookup.open"] = {"type": "boolean", "initial": False}
    for key in ("query", "term", "map", "address", "summary"):
        doc.state["join.lookup." + key] = {"type": "string", "initial": ""}
    for key in ("count", "selected", "players", "pick"):
        doc.state["join.lookup." + key] = {"type": "number", "initial": -1 if key in ("selected", "pick") else 0}
    for event, value in (("Show", True), ("Hide", False)):
        doc.events["joinLookup" + event] = [{"op": "setState", "values": {"join.lookup.open": value}}]
    for event, action in (("Back", "Escape"), ("Entered", "Search")):
        doc.events["joinLookup" + event] = [{"op": "action", "action": "joinLookup" + action}]

    field = text_row(doc, "lookup-entry", "#str_200242", 375, 24, "join.lookup.query", "joinLookupEntered",
                     15, 37.5, allow_empty=True, caption=False, feedback=doc.states("lookup-entry", {
                         state: [("lookup-entry", "background-color", colour([.25, .25, .25, alpha]))]
                         for state, alpha in (("default", .5), ("hover", .75), ("focus", .75), ("pressed", .75), ("disabled", .5))}))
    field["control"]["detail"] = JOIN_ROWS + 19
    field["properties"].update({**absolute(left=150, top=45, width=375, height=37.5),
                                "background-color": colour([.25, .25, .25, .5]), "border-width": length(1.5),
                                "box-sizing": keyword("border-box"), "border-color": colour([.79, .64, .22, 1])})
    doc.bind("lookup-entry.border", "lookup-entry", "border-width", _sel(academy, 1.5, 0))
    parts = field["control"]["parts"]
    field["children"] = [node for node in field["children"] if node["id"] in (parts["viewport"], parts["validation"])]
    viewport = next(node for node in field["children"] if node["id"] == parts["viewport"])
    viewport["children"] = [node for node in viewport["children"] if node["id"] != "lookup-entry-field"]
    children = [artwork("lookup-frame", "menu_box_ingame", FULL, outcast=True),
                group("lookup-blue", {**blue["properties"], **absolute(left=-22.5, top=0, width=585, height=570)}, []),
                artwork("lookup-band", "menu_blendbox", band), field]
    doc.bind("lookup-blue.display", "lookup-blue", "display", _sel(academy, "block", "none"))
    for ident, slot, top, width in (("lookup-title", 17, 7.5, 510), ("lookup-caption", 18, 45, 135)):
        children.append(label(ident, PLACEHOLDER, {**absolute(left=15, top=top, width=width, height=30),
                        **typeface("profont", 18, 30, [1, 1, 1, 1]), "text-align": keyword("center")}))
        doc.bind(ident + ".text", ident, "text", _s(f"join.info.label{slot}"))
        doc.bind(ident + ".tint", ident, "color", [_sel(academy, .549, 1), _sel(academy, .854, 1), 1, 1])
    selected = _s("join.lookup.selected")
    valid = _ne(selected, -1)
    results = []
    for i in range(14):
        ident = f"lookup-result{i}"
        for key in ("addr", "name"):
            doc.state[f"join.lookup.{key}{i}"] = {"type": "string", "initial": ""}
        event = f"lookupChoose{i}"
        doc.events[event] = [{"op": "setState", "values": {"join.lookup.pick": i}},
                             {"op": "action", "action": "joinLookupPick"}]
        text = label(ident + "-text", PLACEHOLDER, {**FULL, **typeface("profont", 15, 24, [1, 1, 1, 1]),
                     "pointer-events": keyword("none"), "overflow": keyword("hidden")})
        doc.bind(ident + ".text", text["id"], "text", _s(f"join.lookup.name{i}"))
        states = doc.states(ident, {state: [(text["id"], "color", colour(tint))]
                           for state, tint in (("default", [1, 1, 1, 1]), ("hover", [1, .8, 0, 1]),
                                               ("focus", [1, .8, 0, 1]), ("pressed", [1, 1, 1, 1]), ("disabled", [.5]*4))})
        results.append(group(ident, {"position": keyword("relative"), "display": keyword("none"), "height": length(24),
                             "background-color": colour([0, .35, .7, 0])}, [text],
                             control={"role": "button", "label": KEY_SEARCH_HINT, "states": states, "event": event}))
        doc.bind(ident + ".display", ident, "display", _sel({"op": ">", "args": [_s("join.lookup.count"), i]}, "block", "none"))
        doc.bind(ident + ".mark", ident, "background-color", [0, .35, .7, _sel(_eq(selected, i), .7, 0)])
    # Outcast puts the result summary in the feeder. Academy reserves a
    # separate strip below the focus help, even when there are no matches.
    summary = label("lookup-total", PLACEHOLDER, {
        "position": keyword("relative"), "display": keyword("block"), "height": length(24),
        **typeface("profont", 15, 24, [.55, .85, 1, 1]), "text-align": keyword("center")})
    total = _s("join.lookup.summary")
    doc.bind("lookup-total.text", "lookup-total", "text", total)
    doc.bind("lookup-total.show", "lookup-total", "display",
             _sel(_and(_not(academy), _ne(total, "")), "block", "none"))
    results.append(summary)
    # Academy reserves serversFoundMsg below the list rather than adding
    # a selectable row. Its 390-unit blue frame starts 15 units left of the grid.
    strip = {**absolute(left=-15, top=540, width=585, height=45), "display": keyword("none")}
    children.extend([
        artwork("lookup-summary-band", "menu_blendbox", strip),
        label("lookup-summary", PLACEHOLDER, {**strip, **typeface("profont", 16, 30, [.549, .854, 1, 1]),
              "text-align": keyword("left"), "overflow": keyword("hidden"), "pointer-events": keyword("none")})])
    doc.bind("lookup-summary.text", "lookup-summary", "text", total)
    for ident in ("lookup-summary-band", "lookup-summary"):
        doc.bind(ident + ".show", ident, "display", _sel(_and(academy, _ne(total, "")), "block", "none"))
    rows = []
    for key, title in (("address", "#str_231030"), ("map", "#str_200040")):
        row("lookup-" + key, [(0, title), (3, _s("join.lookup." + key))], valid)
    row("lookup-heading", [(1, "#str_200198"), (2, "#str_200037"), (3, "#str_200242")], valid)
    for i in range(32):
        values = []
        for col, key in enumerate(("score", "ping", "player"), 1):
            name = f"join.lookup.{key}{i}"
            doc.state[name] = {"type": "string", "initial": ""}
            values.append((col, _s(name)))
        row(f"lookup-roster{i}", values, _and(valid, {"op": ">", "args": [_s("join.lookup.players"), i]}))
    for ident, entries, y, height in (("lookup-list", results, 90, 135), ("lookup-details", rows, 240, 225)):
        props = {**box["properties"], **absolute(left=15, top=y, width=510, height=height)}
        if ident == "lookup-details":
            props["background-color"] = colour([0, 0, 0, 1])
        children.append(group(ident, props, entries))
        children.append(classic_scrollbar(doc, ident + "-scroll", ident, KEY_SEARCH_HINT, _s("join.lookup.open"),
                                          academy, absolute(499.5, y + 1.5, 24, height - 3)))
    for i, (action, slot, help_slot) in enumerate((("Search", 20, 21), ("Done", 3, 24), ("Join", 22, 23))):
        ident = "lookup-" + action.lower()
        node = button(ident, KEY_SEARCH_HINT, absolute(left=i*180, top=465, width=180, height=45), lookup=slot)
        node["control"].update(action="joinLookup" + action, detail=JOIN_ROWS + help_slot)
        children.append(node)
    doc.bind("lookup-join.enabled", "lookup-join", "enabled", valid)
    for slot in (19, 21, 23, 24):
        children.append(hint(slot))
    lookup = group("join-lookup", {**FULL, "display": keyword("none")},
                   [group("lookup-panel", {**absolute(top=90, width=540, height=540),
                          "left": length(50, "%"), "margin-left": length(-270)}, children)],
                   modal={"initialFocus": "lookup-entry", "back": "joinLookupBack"})
    doc.bind("join-lookup.display", "join-lookup", "display", _sel(_s("join.lookup.open"), "block", "none"))
    return modal, entry_dialog(False), entry_dialog(True), lookup


def _classic_join_actions(doc: Document) -> dict:
    academy = _s("join.info.academy")
    classic = _s("join.classic")
    children = []
    for ident, key, slot, verb in (
        ("server-password", "#str_233850", 5, "joinPasswordOpen"),
        ("server-create", KEY_FAVORITES, 10, "joinNewFavorite"),
        ("server-star", FAVORITE_KEYS[0], 14, "joinFavorite"),
        ("server-info", "#str_200190", 16, "joinInfo"),
        ("server-find", KEY_SEARCH_HINT, 17, "joinLookupOpen"),
    ):
        glow = picture(ident + "-glow", "", {**FULL, "opacity": number(0), "pointer-events": keyword("none")}, fit="fill")
        doc.bind(ident + ".art", glow["id"], "image", _sel(classic, _sel(academy,
                 "q4-decl/jk3/controls/menu_buttonback", "q4-decl/jk2/controls/menu_buttonback"), ""))
        labels = []
        for game, tint in (("jk2", [.65, .65, 1, 1]), ("jk3", [1, .682, 0, 1])):
            lid = ident + "-" + game
            labels.append(label(lid, key, {**FULL, **typeface("profont", 16, 36, tint),
                           "display": keyword("block"), "text-align": keyword("center"),
                           "pointer-events": keyword("none"), "overflow": keyword("hidden")}))
            value = _s(f"join.info.label{slot}")
            if slot == 14:
                value = _sel(_s("join.favorite"), _s("join.info.label15"), value)
            doc.bind(lid + ".text", lid, "text", value)
            doc.bind(lid + ".visible", lid, "display", _sel(academy if game == "jk3" else _not(academy), "block", "none"))
        states = doc.states(ident, {
            state: [(glow["id"], "opacity", number(1 if hot else 0))] + [
                (node["id"], "color", colour([1, 1, 1, 1]) if hot else node["properties"]["color"]) for node in labels]
            for state, hot in (("default", False), ("hover", True), ("focus", True), ("pressed", True), ("disabled", False))
        })
        control = {"role": "button", "label": key, "states": states, "action": verb}
        children.append(group(ident, {"position": keyword("relative"), "width": length(19, "%"),
                        "height": length(36), "opacity": number(1)}, [glow, *labels], control=control))
        if slot in (5, 14, 16):
            doc.bind(ident + ".enabled", ident, "enabled", _s("join.info.available"))
            doc.bind(ident + ".opacity", ident, "opacity", _sel(_s("join.info.available"), 1, .35))
    bar = group("join-classic-strip", {"position": keyword("relative"), "display": keyword("none"),
                "flex-direction": keyword("row"), "justify-content": keyword("space-around"),
                "height": length(36), "flex-shrink": number(0), "background-color": colour([0, 0, .35, .9])}, children)
    doc.bind("classic-strip.show", bar["id"], "display", _sel(classic, "flex", "none"))
    doc.bind("classic-strip.tint", bar["id"], "background-color", [0, 0, _sel(academy, .35, 0), _sel(academy, .9, .5)])
    return bar


def join_game_document() -> dict:
    """Build the modernized Join Game server browser document."""
    doc = Document("openq4.joingame")
    doc.session("back", "joinBack")
    doc.session("joinPick", "joinPick")
    doc.events["onBack"] = [{"op": "action", "action": "back"}]

    doc.state.update({
        ASPECT_STATE: {"type": "number", "initial": round(4 / 3, 4), "view": "aspect"},
        "join.count": {"type": "number", "initial": 0},
        "join.listed": {"type": "number", "initial": 0},
        "join.first": {"type": "number", "initial": 0},
        "join.selected": {"type": "number", "initial": -1},
        "join.pick": {"type": "number", "initial": -1},
        "join.sort": {"type": "number", "initial": 0},
        "join.ascending": {"type": "boolean", "initial": True},
        "join.lan": {"type": "boolean", "initial": False},
        "join.source": {"type": "number", "initial": 0},
        "join.scanning": {"type": "boolean", "initial": False},
        "join.status": {"type": "string", "initial": ""},
        "join.progress": {"type": "number", "initial": 0},
        "join.notice": {"type": "string", "initial": ""},
    })
    text_source(doc)
    vr_cond = variant_is(doc, "vr")
    portrait = {"op": "<", "args": [_s(ASPECT_STATE), 1.0]}
    wide_cols = {"op": ">=", "args": [_s(ASPECT_STATE), 1.52]}
    three_col_tiles = _and(wide_cols, _and(_not(vr_cond), {"op": "<=", "args": [TEXT, 1.25]}))

    # Gamepad & Keyboard shortcuts (section 13.5):
    # Q/E or LB/RB cycle sources (Internet / LAN / Favorites), West refreshes,
    # North cycles sort, View cycles layout (Table / List / Tiles), L3 spectates, R3 favorites!
    for field in ("available", "academy", "open"):
        doc.state["join.info." + field] = {"type": "boolean", "initial": False}
    doc.state["join.classic"] = {"type": "boolean", "initial": False}
    quiet = _and(_and(_not(_s("joinIpModal.visible")), _not(_s("join.info.open"))),
                 _and(_not(_s("join.password.open")), _and(_not(_s("join.newFavorite.open")), _not(_s("join.lookup.open")))))
    doc.events["onSecondary"] = [{"op": "if", "condition": quiet, "then": [{"op": "action", "action": "joinRefresh"}]}]
    doc.events["onTertiary"] = [{"op": "if", "condition": quiet, "then": [{"op": "action", "action": "joinSortNext"}]}]
    doc.events["onViewButton"] = [{"op": "if", "condition": quiet, "then": [{"op": "call", "event": "joinViewCycle"}]}]
    doc.events["onTabNext"] = [{"op": "if", "condition": quiet, "then": [
        {"op": "if", "condition": _eq(_s("join.source"), 0), "then": [{"op": "action", "action": "joinSourceLan"}],
         "else": [{"op": "if", "condition": _eq(_s("join.source"), 1), "then": [{"op": "action", "action": "joinSourceFavorites"}],
                   "else": [{"op": "action", "action": "joinSourceInternet"}]}]},
    ]}]
    doc.events["onTabPrevious"] = [{"op": "if", "condition": quiet, "then": [
        {"op": "if", "condition": _eq(_s("join.source"), 0), "then": [{"op": "action", "action": "joinSourceFavorites"}],
         "else": [{"op": "if", "condition": _eq(_s("join.source"), 2), "then": [{"op": "action", "action": "joinSourceLan"}],
                   "else": [{"op": "action", "action": "joinSourceInternet"}]}]},
    ]}]
    chosen_quiet = _and(quiet, {"op": ">=", "args": [_s("join.selected"), 0]})
    doc.events["onLeftStick"] = [{"op": "if", "condition": chosen_quiet, "then": [{"op": "action", "action": "joinSpectate"}]}]
    doc.events["onRightStick"] = [{"op": "if", "condition": chosen_quiet, "then": [{"op": "action", "action": "joinFavorite"}]}]

    topbar = _topbar(doc, vr_cond)
    thead = _table_header(doc, wide_cols, vr_cond)

    newer = _pager_button(doc, "servers-newer", "#str_231131", "joinNewer",
                          {"op": ">", "args": [_s("join.first"), 0]}, vr_cond)
    older = _pager_button(doc, "servers-older", "#str_231132", "joinOlder",
                          {"op": "<", "args": [{"op": "+", "args": [_s("join.first"), JOIN_ROWS]}, _s("join.count")]}, vr_cond)
    # Match expected action names `serversNewer` / `serversOlder` for existing contracts
    doc.actions["serversNewer"] = doc.actions.pop("joinNewer")
    doc.actions["serversOlder"] = doc.actions.pop("joinOlder")
    newer["control"]["action"] = "serversNewer"
    older["control"]["action"] = "serversOlder"

    is_tile = _eq(_s("join.view"), 2)
    items = [_server_item(doc, idx, wide_cols=wide_cols, three_col_tiles=three_col_tiles, vr_cond=vr_cond)
             for idx in range(JOIN_ROWS)]
    servers_col = group("servers-column", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("column"),
        "flex-wrap": keyword("nowrap"), "align-items": keyword("stretch"), "width": length(100, "%"),
        "box-sizing": keyword("border-box"),
    }, [newer, *items, older])
    doc.bind("servers-column.flex-direction", "servers-column", "flex-direction", _sel(is_tile, "row", "column"))
    doc.bind("servers-column.flex-wrap", "servers-column", "flex-wrap", _sel(is_tile, "wrap", "nowrap"))
    doc.bind("servers-column.align-items", "servers-column", "align-items", _sel(is_tile, "flex-start", "stretch"))

    servers_viewport = group("servers-list", {
        "position": keyword("relative"), "display": keyword("block"),
        "flex-grow": number(1), "min-width": length(0), "height": length(100, "%"),
        "overflow": keyword("auto"),
    }, [servers_col])

    # Flex-anchored scrollbar beside servers-list (tracks any viewport height!)
    sb = objectives_scrollbar(doc, "servers_scroll", "servers-list", OLIVE, ORANGE, 0, 0, 100,
                              line_step=ROW_H_TABLE, key="#str_200187")
    sb["properties"] = {
        "position": keyword("relative"), "display": keyword("block"),
        "width": length(12), "height": length(100, "%"), "margin-left": length(2), "flex-shrink": number(0),
    }

    list_shell = group("join-list-shell", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "flex-grow": number(1), "min-height": length(0), "width": length(100, "%"),
    }, [servers_viewport, sb, _loading_overlay(doc), _empty_overlay(doc, vr_cond)])

    # Row reveal timeline when first servers replace loading skeleton
    visible_reveal = 10
    delays = [min(REVEAL_STAGGER_MS * row, REVEAL_STAGGER_CAP_MS) for row in range(visible_reveal)]
    doc.timelines.add("rowReveal", max(delays) + REVEAL_MS, [
        track(f"server-{row}", "opacity", [(0, number(0)), (1, number(0)),
                                           *([(delay, number(0))] if delay > 1 else []),
                                           (delay + REVEAL_MS, number(1))])
        for row, delay in enumerate(delays)])
    doc.events["joinRowsReveal"] = [{"op": "playTimeline", "timeline": "rowReveal"}]

    browser_col = group("join-browser", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("column"),
        "flex-grow": number(1), "min-width": length(0), "min-height": length(0),
        "background-color": colour([0.02, 0.028, 0.018, 0.55]),
    }, [thead, list_shell])

    inspector = _inspector_panel(doc, portrait, wide_cols, vr_cond)

    workspace = group("join-workspace", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "flex-grow": number(1), "min-height": length(0), "width": length(100, "%"), "overflow": keyword("hidden"),
    }, [browser_col, inspector])
    doc.bind("portrait.join-workspace.flex-direction", "join-workspace", "flex-direction", _sel(portrait, "column", "row"))

    stage = group("join-stage", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("column"),
        "width": length(100, "%"), "max-width": length(1400), "height": length(100, "%"),
    }, [topbar, workspace, _classic_join_actions(doc)])

    stage_wrap = group("join-stage-wrap", {
        **absolute(left=0, top=64, right=0, bottom=66),
        "display": keyword("flex"), "flex-direction": keyword("row"), "justify-content": keyword("center"),
        "padding-left": length(20), "padding-right": length(20), "box-sizing": keyword("border-box"),
    }, [stage])

    # Prompt bar anchored to the bottom band (exact 441*1.5 dp at 720 dp height,
    # and stays pinned to the bottom edge in portrait / 5:4 viewports!)
    back = page_prompts(doc, "join_back", action="back", in_canvas=False, verbs=(VERB_JOIN, SPECTATE_KEY))
    back["properties"].pop("top", None)
    back["properties"]["bottom"] = length(13.5)

    # Keep furniture text fixed at 100 % while content (rows, tiles, inspector, status, empty text) scales cleanly!
    fixed_text(doc, topbar)
    fixed_text(doc, thead)
    # Re-allow status/notice text in topbar? Keeping topbar compact as furniture avoids toolbar overflow at 200%!
    for fixed_id in ("join-detail-players-hdr", "join-detail-settings", "join_server-label", "join_spectate-label",
                     "join-idle-head", "join-empty-heading"):
        node_ref = next(n for n in _walk(stage) if n.get("id") == fixed_id)
        fixed_text(doc, node_ref)

    modal_ip = join_ip_modal(doc)
    result = _subpage_frame(doc, stage_wrap, back, [modal_ip, *_server_dialogs(doc)])
    for dismiss in ("joinPasswordClear", "joinFavoriteDismiss", "joinLookupHide"):
        result["events"]["onDeactivate"].append({"op": "call", "event": dismiss})

    # Attach tooltip card for all iconic buttons!
    tip_node, tip_enter, tip_leave = tooltip_card(result.setdefault("state", {}), result.setdefault("bindings", []))
    result.setdefault("timelines", []).extend((tip_enter, tip_leave))
    result["root"].setdefault("children", []).append(tip_node)
    result["tooltip"] = {"state": TOOLTIP_STATE, "card": TOOLTIP_CARD, "enter": TOOLTIP_ENTER, "leave": TOOLTIP_LEAVE}

    return dedupe_symbols(result)


def _walk(node: dict):
    yield node
    for child in node.get("children", ()):
        yield from _walk(child)
