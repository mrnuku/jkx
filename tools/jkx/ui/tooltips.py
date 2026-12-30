# Copyright (C) 2026 JKX
"""Map Classic controls to the stock tooltip card without modifying the stock table."""
from retained_tooltips import (
    CARD, ENTER, LEAVE, SHARED_SUFFIXES, STATE, TOOLTIPS as STOCK, VALUE_ROLES,
    _controls, _modal_controls, card,
)

TOOLTIPS = {
    **STOCK,
    "settings_enhancement_budget": "#str_234255",
    "arena-wins": "#str_41631",
    "arena-warmuptime": "#str_233916",
    "arena-password": "#str_233963",
}


def with_tooltips(result: dict, *, touch: bool = False) -> dict:
    """A built settings page whose rows name their tooltips, with the card
    over the page as the root's last child."""
    in_modal = set(_modal_controls(result["root"]))
    named, missing = set(), []
    for node in _controls(result["root"]):
        ident, control = node["id"], node["control"]
        owner = next((ident[:-len(suffix)] for suffix in SHARED_SUFFIXES if ident.endswith(suffix) and ident[:-len(suffix)] in TOOLTIPS),
                     ident)
        if ident.startswith("jk-limit-"):
            field = ident.removeprefix("jk-limit-")
            owner = "arena-wins" if field == "wins" else "create-" + field
        if ident.startswith(("host-", "solo-")) and control.get("role") in VALUE_ROLES:
            field = ident.split("-", 1)[1]
            if field == "mode":
                field = "gametype"
            owner = ("arena-" if field in ("wins", "warmuptime", "password") else "create-") + field
        # Classic input sliders publish retail descText in the footer.
        if ident.startswith(("jk2-bindings-input-", "jk3-bindings-input-", "jk2-bindings-arena-input-", "jk3-bindings-arena-input-")) and control.get("detail") and result.get("detail"):
            continue
        if owner in TOOLTIPS and ident not in in_modal:
            control["tooltip"] = TOOLTIPS[owner]
            named.add(owner)
        elif ident.startswith("create-") and ident.endswith("_reset") and ident not in in_modal:
            control["tooltip"] = "#str_233996"
        elif control.get("role") in VALUE_ROLES and ident not in in_modal:
            missing.append(ident)
    if missing:
        raise SystemExit(f"{result['id']}: settings rows without a tooltip: {', '.join(missing)}")
    if not named:
        raise SystemExit(f"{result['id']}: no row names a tooltip")
    state = result.setdefault("state", {})
    bindings = result.setdefault("bindings", [])
    node, enter, leave = card(state, bindings, touch=touch)
    result.setdefault("timelines", []).extend((enter, leave))
    result["root"].setdefault("children", []).append(node)
    result["tooltip"] = {"state": STATE, "card": CARD, "enter": ENTER, "leave": LEAVE}
    return result
