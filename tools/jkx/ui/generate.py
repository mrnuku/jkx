# Copyright (C) 2026 JKX
"""Generate only JKX retained documents from fresh upstream builders and JKX layers."""
import argparse
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(1, str(ROOT / "tools/ui"))

import build_retained_screens as ui
import retained_saves
from retained_notices import with_notices
from retained_touch import with_touch_menus
from composition import extend
from academy import vector_layers
from retained_jedi import load_browser, new_game
from focus import menu_focus
from menu_panels import menu_panels
from scrollbar import menu_geometry
from tooltips import with_tooltips


def campaign():
    page = ui.campaign_document(False)
    doc = extend(page)
    page["root"]["children"].append(new_game(doc))
    return page


def browser():
    page = retained_saves.load_game_document()
    doc = extend(page)
    selected = {"op": ">=", "args": [{"state": "load.selected"}, 0]}
    root = page["root"]
    start = len(doc.bindings)
    layer = load_browser(doc, retained_saves.ROWS, selected, root)
    # The stock builder has already fitted the base page. Fit only the new
    # canvas and keep its display bindings before the portrait overrides.
    viewport = ui.group("load-list", ui.absolute(top=retained_saves.U * retained_saves.LIST_TOP,
                                                height=retained_saves.U * retained_saves.LIST_H), [])
    ui.fit_narrow(doc.build({"children": [viewport, layer]}), pages=True, stretch=("load-list",))
    split = next(i for i, binding in enumerate(doc.bindings) if binding["id"].startswith("tall."))
    doc.bindings[split:] = doc.bindings[start:] + doc.bindings[split:start]
    aspect = doc.state.pop("view.aspect")
    doc.state["view.aspect"] = aspect
    root["children"].insert(-1, layer)
    page["detail"] = doc.detail
    return page


def _touch_layers(name, page):
    # The upstream builder puts its touch column under the first modal it
    # finds. A Jedi sibling contains its own modals, so exclude the entire
    # sibling until the stock column has been placed on the parent.
    overlay = {"singleplayer": "jk-campaign", "multiplayer": "play-screen"}.get(name)
    if not overlay:
        return
    children = page["root"]["children"]
    panel = next(node for node in children if node["id"] == overlay)
    children.remove(panel)
    with_touch_menus({name: page})
    children.insert(next((i for i, n in enumerate(children) if n["id"].startswith("notice-")), len(children)), panel)
    bindings = {binding["id"]: binding["value"] for binding in page["bindings"]}
    showing = bindings["jk.opened" if name == "singleplayer" else "play-screen.show"]["args"][0]
    touch = bindings["touch.display"]["args"]
    touch[0] = {"op": "&&", "args": [touch[0], {"op": "!", "args": [showing]}]}


def menu_output(name, page):
    # Use the same table order and optional fields as Document.build.
    for key in ("symbols", "events", "actions", "bindings", "state"):
        if key in page and not page[key]:
            del page[key]
    keys = ("format", "version", "id", "canvas", "state", "actions", "events", "bindings",
            "detail", "symbols", "timelines", "root")
    if name == "controls":
        keys = tuple(key for key in keys if key != "detail") + ("detail",)
    if name in ("createserver", "joingame", "mp_welcome"):
        keys = tuple(key for key in keys if key != "symbols") + ("tooltip", "symbols")
    page = {**{key: page[key] for key in keys if key in page}, **page}
    touch = name.startswith("touch_")
    key = name.removeprefix("touch_")
    if key in ("game", "system", "controls", "createserver"):
        with_tooltips(page, touch=touch)
    # The shipped JKX setup hub has its own full-screen layout and no notices.
    if name != "settings":
        if name in ui.NOTICE_DOCUMENTS:
            with_notices(page)
        _touch_layers(name, page)
        ui.safe_frame(page)
    menu_geometry(page)
    menu_focus(page)
    menu_panels(page)
    vector_layers(page)
    ui.check_text_bindings(page)
    if touch:
        dest = Path("menu/touch") / f"{key}.rui"
    elif name == "connect":
        dest = Path("menu/connect.rui")
    else:
        dest = ui.OUTPUTS[name].relative_to(ui.PAK0 / "guis")
    return dest, ui.render(page)


def menu_variants(name, page):
    path, text = menu_output(name, page)
    yield path, text
    # UI_RetainedVariantPath flattens settings/ and checks touch/ ahead of
    # the logical path, even if the only variant belongs to another pack.
    # These Classic panels share one canvas and state contract across inputs.
    if name in ("loadgame", "controls", "createserver", "joingame", "msgbox", "multiplayer"):
        yield Path("menu/touch") / path.name, text


def outputs():
    import arena
    import hud
    import home
    import initialization
    import academy_loading
    import arena_loading
    import outcast_loading
    import settings

    for filename, text in hud.outputs().items():
        yield Path("hud") / filename, text
    startup = initialization.document()
    ui.check_text_bindings(startup)
    yield Path("loading/initialization.rui"), ui.render(startup).replace("\r\n", "\n").removeprefix(ui.HEADER)
    front = home.document()
    with_notices(front)
    ui.safe_frame(front)
    menu_panels(front)
    vector_layers(front)
    ui.check_text_bindings(front)
    yield Path("menu/jedi.rui"), ui.render(front).removeprefix(ui.HEADER)
    for module in (outcast_loading, academy_loading, arena_loading):
        loading = module.document()
        ui.safe_frame(loading)
        ui.check_text_bindings(loading)
        yield Path(f"menu/{module.__name__}.rui"), ui.render(loading).replace("\r\n", "\n").removeprefix(ui.HEADER)
    yield menu_output("singleplayer", campaign())
    yield from menu_variants("loadgame", browser())
    for module in (settings, arena):
        for name, page in module.documents().items():
            yield from menu_variants(name, page)
    if "display" in ui.FULL:
        raise ValueError("A local layer mutated shared layout visibility")


def jkx_header(text):
    # Keep upstream attribution when replacing the stock regeneration instructions.
    header = ["// Copyright (C) 2026 JKX"]
    while text.startswith("//"):
        line, _, text = text.partition("\n")
        if not line.startswith(("// Generated by ", "// regenerate instead of editing.")):
            header.append(line)
    header.append("// Generated by tools/jkx/ui/generate.py. Regenerate instead of editing.")
    return "\n".join(header) + "\n" + text


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="report stale JKX documents without writing")
    args = parser.parse_args()
    base = ROOT / "content/jkx/guis"
    pending = {}
    seen = set()
    for path, text in outputs():
        if path.is_absolute() or ".." in path.parts or (
                path.parts[0] not in ("menu", "hud") and path != Path("loading/initialization.rui")):
            raise ValueError(f"Invalid document path {path}")
        key = path.as_posix().casefold()
        if key in seen:
            raise ValueError(f"Duplicate document {path}")
        seen.add(key)
        text = jkx_header(text.replace("\r\n", "\n"))
        if len(text.encode("utf-8")) > 16 * 1024 * 1024:
            raise ValueError(f"Document exceeds the retained source limit {path}")
        target = base / path
        if not target.is_file() or target.read_text(encoding="utf-8") != text:
            pending[target] = text
    for target, text in pending.items():
        print(("stale " if args.check else "writing ") + str(target.relative_to(ROOT)))
        if not args.check:
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_text(text, encoding="utf-8", newline="\n")
    print(f"Checked {len(seen)} JKX documents")
    return int(args.check and bool(pending))


if __name__ == "__main__":
    raise SystemExit(main())
