# Copyright (C) 2026 JKX
"""Check Classic screen entry states and regenerate the UI0 route inventory."""
import argparse
import json
from pathlib import Path
import re


ROOT = Path(__file__).resolve().parents[2]
GUIS = ROOT / "content/jkx/guis"
REPORT = ROOT / "docs/dev/jkx-classic-screens.md"
SESSION = "framework/jkx/"
GAME = "game/jkx/"

# The same document can host several entry points. Keep scope explicit
# even when the file name or its inherited openQ4 ID suggests otherwise.
# Scope, document, representative state, route owner, entry or visible state.
FRONT = (
    ("All", "jedi", "jedi.variant", "HomeTitle", "Disconnected home and available title / mode switches"),
    ("All", "jedi", "jedi.leaving", "HomeTitle", "Exit or Escape → confirm / stay"),
    ("JK2SP, JK2MP, JK3MP", "jedi", "jedi.credits", "HomeCredits", "Emblem or projector hotspot → credits"),
    ("SP", "singleplayer", "jk.rank", "CampaignRoutes", "New Game → difficulty"),
    ("SP", "singleplayer", "jk.modifiers", "CampaignRoutes", "Difficulty → density, variety, equipment and seed"),
    ("JK3SP", "singleplayer", "jk.stage", "CampaignRoutes", "Creation → character (1) and saber (2)"),
    ("SP", "loadgame", "jk.load", "CampaignSlots", "Load Game → select a manual save and preview"),
    ("All", "settings", "jk.setup", "Settings", "Setup → Outcast (2) or Academy (3)"),
    ("All", "settings", "jk.video", "Settings", "Video → graphics choices"),
    ("All", "settings", "jk.paused", "Settings", "Pause → Setup → return to current session"),
    ("All", "settings", "jk.quality", "Graphics", "Graphics → quality and overrides"),
    ("All", "settings", "jk.video2", "Settings", "More Video → advanced options"),
    ("All", "settings/system", "jk.setup", "Preferences", "Display → native settings and rollback"),
    ("All", "settings", "jk.driver", "Settings", "Video driver details"),
    ("All", "settings", "jk.mix", "Settings", "Audio controls"),
    ("All", "settings", "jk.options", "Settings", "Gameplay choices"),
    ("All", "settings", "jk.mods", "Settings", "Mods"),
    ("All", "settings", "jk.confirm", "Settings", "Confirm changes or discard"),
    ("All", "settings/controls", "jk.bindTitle", "CampaignRoutes", "Controls → devices and binding groups"),
    ("JK2MP", "settings", "jk.player", "SettingsArena", "Player name, head and saber"),
    ("MP", "multiplayer", "play.page", "SettingsArena", "Play (−1), rules and demos (6)"),
    ("JK3MP", "multiplayer", "jk.stage", "SettingsArena", "Profile (7) → roster, character and saber"),
    ("MP", "joingame", "join.classic", "ArenaBrowser", "Join → server browser and filters"),
    ("MP", "joingame", "join.lookup.open", "ArenaJoin", "Server lookup"),
    ("MP", "createserver", "create.draft", "ArenaHost", "Host → mode, map and bot slots"),
    ("MP", "connect", "connect.phase", "Connection", "Connect, transfer and retry"),
    ("MP", "msgbox", "jk.notice", "CampaignMessages", "Connection notice or password prompt"),
    ("JK2SP", "outcast_loading", "jk.shot", "Loading", "Outcast campaign map load"),
    ("JK3SP", "academy_loading", "jk.briefing", "Loading", "Academy campaign map load"),
    ("MP", "arena_loading", "jk.academy", "Loading", "Arena map load including Siege"),
)

GAMEPLAY = (
    ("All", "classic_controls", "pause", "hud/Controls.inl", "Escape → pause, controls, quit"),
    ("SP", "remastered_objectives", "mission_last", "sp/hud/Datapad.cpp", "Datapad → scroll objectives"),
    ("MP", "classic_controls", "joinCurrent", "mp/hud/Match.inl", "Join → current local team"),
    ("JK3MP", "classic_controls", "joinCurrent", "mp/hud/Match.inl", "Power Duel → accepted local role"),
    ("MP", "classic_controls", "vote", "mp/hud/PauseArena.inl", "Pause → active vote"),
    ("MP", "classic_controls", "callTab", "mp/hud/CallVoteHud.inl", "Pause → call vote and select target"),
    ("SP", "classic_controls", "storage", "sp/hud/Storage.inl", "Pause → New Save or Load"),
    ("SP", "classic_controls", "storageConfirm", "sp/hud/StorageHud.inl", "Selected save → overwrite or delete confirmation"),
    ("All", "classic_cursor", "stretch", "hud/MenuCursor.inl", "In-game pointer"),
    ("SP", "mission_failed", "reason", "sp/hud/Result.inl", "Mission failure and retry"),
    ("JK3SP", "mission_select", "foreground", "jk3sp/script/Campaign.cpp", "Tier → briefing and mission"),
    ("JK3SP", "mission_loadout", "foreground", "jk3sp/script/Campaign.cpp", "Mission → Force and weapons"),
    ("JK3SP", "saber_campaign", "styleOnly", "jk3sp/weapon/SaberMenuHud.inl", "Saber reward or style selection"),
    ("MP", "force_allocation", "templates", "mp/ForceMenu.inl", "Force allocation and presets"),
    ("MP", "player_setup", "art.background_pic", "common/hud/PlayerSetup.inl", "In-match player editor"),
    ("JK3MP", "saber_setup", "focusCategory", "jk3mp/SaberMenuHud.inl", "In-match saber editor"),
    ("MP", "arena_popup", "panel", "mp/hud/ArenaPopup.inl", "Arena popup, bot and voice actions"),
    ("MP", "arena_network", "lag", "mp/hud/ClassicHud.cpp", "Lag indicator or disconnect icon"),
    ("JK3MP", "arena_hacking", "fill", "mp/hud/ClassicHud.cpp", "Hacking progress"),
    ("JK3MP", "classic_siege", "backdrop", "jk3mp/hud/SiegeMenu.inl", "Siege class selection"),
    ("JK3MP", "classic_briefing", "mappic", "jk3mp/hud/SiegeMenu.inl", "Siege briefing"),
    ("JK3MP", "classic_objectives", "objectives", "jk3mp/hud/SiegeMenu.inl", "Siege objectives"),
    ("JK3MP", "classic_round", "message", "jk3mp/hud/SiegeMenu.inl", "Round result"),
)

# The native status array is indexed by enum order, not document name.
STATUS = (
    ("JK2", "outcast", "padPage", "Outcast meters and datapad"),
    ("JK3", "academy", "hud.scale", "Academy meters"),
    ("SP", "campaign", "chargeAlpha", "Pickups and campaign warnings"),
    ("All", "selector", "jk.inventory", "Weapon, Force or inventory selection"),
    ("JK3SP", "pad", "page", "Datapad artwork and Moves"),
    ("SP", "vehicle", "page", "Mount and emplacement indicators"),
    ("All", "lock", "count", "Rocket lock"),
    ("All", "blob", "blob", "Damage overlay"),
    ("All", "tint", "rage", "Power tint"),
    ("All", "optics", "battery", "Zoom or goggles"),
    ("All", "target", "runs", "Reticle and target label"),
    ("JK3SP", "sight", "actors", "Sight health bars"),
    ("SP", "messages", "phase", "Cinematic bars and scripted text"),
    ("All", "flash", "clash", "Clash and effect flashes"),
    ("MP", "network", "chart", "Lagometer samples"),
    ("MP", "powers", "phase", "Active power icons"),
    ("MP", "scores", "rank", "Score display"),
    ("JK3MP", "radar", "contacts", "Siege radar and brackets"),
    ("JK3MP", "siege", "frame.x", "Siege clock"),
    ("MP", "duel", "phase", "Duel opponents and Power Duel roles"),
    ("MP", "team", "top", "Team status"),
    ("MP", "chat", "rowCount", "Chat lines"),
    ("MP", "center", "rowCount", "Center print"),
    ("JK3MP", "damage", "pilot.recovery", "Vehicle damage indicators"),
    ("MP", "standings", "clockruns", "Match clock and standings"),
    ("MP", "notices", "readyScale", "Ready and match notices"),
    ("SP", "credits", "lines", "Campaign credits"),
)


def routes():
    for scope, name, key, owner, label in FRONT:
        yield scope, "menu/" + name, key, SESSION + owner + ".inl", label
    for scope, name, key, owner, label in GAMEPLAY:
        yield scope, "hud/" + name, key, GAME + owner, label
    yield "MP", "menu/mp_welcome", "jk.welcome", "game/MultiplayerGame.cpp", "Classic arena join and team selection"
    yield "SP", "hud/remastered_objectives", "datapad_page", "ui/jkx/Datapad.h", "Wristcomm → Classic datapad"
    yield "SP", "hud/subtitles", "tint0", "game/gamesys/Subtitles.inl", "Caption lines"
    yield "All", "loading/initialization", "step", "ui/RetainedUI.cpp", "Startup before title selection"
    hud = ROOT / "src/game/jkx/hud"
    ids = re.findall(r"\bSTATUS_([A-Z_]+)\s*,", (hud / "ClassicHud.h").read_text(encoding="utf-8"))
    pages = re.findall(r'"guis/hud/(\w+)\.rui"', (hud / "Status.inl").read_text(encoding="utf-8"))
    for (scope, name, key, label), enum, page in zip(STATUS, ids, pages, strict=True):
        if enum != name.upper() or page != ("pad_academy" if name == "pad" else "status_" + name):
            raise ValueError(f"Check STATUS_{enum} → {page} against the {name} panel")
        yield scope, "hud/" + page, key, GAME + "hud/Status.inl", label


def inventory():
    paths = {file.relative_to(GUIS).with_suffix("").as_posix() for file in GUIS.rglob("*.rui")}
    touch = {p.rsplit("/", 1)[-1]: p for p in paths if p.startswith("menu/touch/")}
    states = {}
    rows = []
    for scope, name, key, owner, label in routes():
        mobile = touch.get(name.split("/")[-1]) if name.startswith("menu/") else None
        for doc in (name, mobile) if mobile else (name,):
            if doc not in states:
                data = (GUIS / (doc + ".rui")).read_text(encoding="utf-8")
                states[doc] = json.loads(data[data.index("{"):])["state"].keys()
            if key not in states[doc]:
                raise ValueError(f"{doc} no longer declares {key}")
        if not (ROOT / "src" / owner).is_file():
            raise ValueError(f"Unknown route owner {owner}")
        link = f"[{Path(owner).stem}](../../src/{owner})"
        rows.append(f"| {scope} | {label} | `{name}`{' †' if mobile else ''} | `{key}` | {link} |")
    return paths, touch, states, rows


def render():
    paths, touch, states, rows = inventory()
    lines = [
        "# JKX Classic screen inventory", "",
        "Generated by `python tools/tests/jkx_classic_screens.py --write` for "
        "[UI0](roadmap/jkx.md#classic-ui-rework-campaign). Run without arguments to check.", "",
        f"{len(paths)} retained documents include {len(touch)} touch variants. "
        "Paths are relative to `content/jkx/guis/` without the `.rui` suffix. "
        "† includes the corresponding `menu/touch/` document.", "",
        "SP and MP each cover both titles. JK2 and JK3 each cover both modes. "
        "Scope identifies the source route. Each key is checked against the document declaration. "
        "Status links identify the shared HUD dispatcher.", "",
        "**Baseline** — [RU11 evidence and limits](roadmap/jkx.md#ru11-integrated-qualification), "
        "[prior route audit](jkx-presentation-source-inventory.md#ru11-menu-ownership-audit) and "
        "[campaign modifiers](roadmap/jkx.md#e7-campaign-modifiers). "
        "This inventory checks structure only. Fresh visual, input and hardware results belong in the roadmap. "
        "Conditional panels still require the appropriate game state and content.", "",
        "| Scope | Entry or state | Document | State key | Native owner |",
        "|---|---|---|---|---|", *rows, "",
        "## Separate routes", "",
        "These documents are present without a confirmed independent Classic screen in this inventory. "
        "Keep their reachability unverified until a session trace identifies the caller.", "",
        *(f"- `{item}`" for item in sorted(paths - states.keys())), "",
    ]
    return "\n".join(lines)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--write", action="store_true", help="Regenerate the route inventory")
    args = parser.parse_args()
    report = render()
    if args.write:
        REPORT.write_text(report, encoding="utf-8", newline="\n")
    elif not REPORT.is_file() or REPORT.read_text(encoding="utf-8") != report:
        parser.error("Stale Classic screen inventory. Inspect route changes before running --write.")
    print(REPORT.relative_to(ROOT))
