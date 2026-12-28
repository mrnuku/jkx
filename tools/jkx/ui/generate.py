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
from retained_jedi import load_browser, new_game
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
        pages = {name: page}
        with_touch_menus(pages)
        page = pages[name]
        ui.safe_frame(page)
    ui.check_text_bindings(page)
    if touch:
        dest = Path("menu/touch") / f"{key}.rui"
    elif name == "connect":
        dest = Path("menu/connect.rui")
    else:
        dest = ui.OUTPUTS[name].relative_to(ui.PAK0 / "guis")
    return dest, ui.render(page)


def outputs():
    import arena
    import hud
    import settings

    for filename, text in hud.outputs().items():
        yield Path("hud") / filename, text
    yield menu_output("singleplayer", campaign())
    yield menu_output("loadgame", browser())
    for module in (settings, arena):
        for name, page in module.documents().items():
            yield menu_output(name, page)
    if "display" in ui.FULL:
        raise ValueError("A local layer mutated shared layout visibility")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="report stale JKX documents without writing")
    args = parser.parse_args()
    base = ROOT / "content/jkx/guis"
    pending = {}
    seen = set()
    for path, text in outputs():
        if path.is_absolute() or ".." in path.parts or path.parts[0] not in ("menu", "hud"):
            raise ValueError(f"Invalid document path {path}")
        key = path.as_posix().casefold()
        if key in seen:
            raise ValueError(f"Duplicate document {path}")
        seen.add(key)
        text = text.replace("\r\n", "\n")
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
