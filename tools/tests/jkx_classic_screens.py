# Copyright (C) 2026 JKX
"""Check Classic screen entry states and publish reviewed UI0–UI7 evidence."""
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
# Scope, document, representative state, route owner, entry, result and check.
FRONT = (
    ("All", "jedi", "jedi.variant", "HomeTitle", "Disconnected home and available title / mode switches", "Live UI1/7 — Single-title checks and four-home desktop and touch-layout cycles at 960×720 HU, 1280×720 JA, 1680×720 KO and 3840×2160 ZH."),
    ("All", "jedi", "jedi.leaving", "HomeTitle", "Exit or Escape → confirm / stay", "Live UI1 — Interrupt exit, stay and check focus."),
    ("JK2SP, JK2MP, JK3MP", "jedi", "jedi.credits", "HomeCredits", "Emblem or projector hotspot → credits", "Live UI7 — Activated three hotspots by pointer, dismissed with Back, click or Accept and restored initial focus. Academy SP projector stayed inactive."),
    ("SP", "singleplayer", "jk.rank", "CampaignRoutes", "New Game → difficulty", "Live UI3 — Select Jedi Master and back out."),
    ("SP", "singleplayer", "jk.modifiers", "CampaignRoutes", "Difficulty → density, variety, equipment and seed", "Live UI3 — Cancel the selection. Check seed changes separately."),
    ("JK3SP", "singleplayer", "jk.stage", "CampaignRoutes", "Creation → character (1) and saber (2)", "Live UI3/7 — Changed head and blade, then Back through both stages including Italian."),
    ("SP", "loadgame", "jk.load", "CampaignSlots", "Load Game → select a manual save and preview", "Live UI3/7 — Restored gameplay from the saved thumbnail. Checked localized return from German Outcast and Ukrainian Academy touch browsers."),
    ("All", "settings", "jk.setup", "Settings", "Setup → Outcast (2) or Academy (3)", "Live UI2 — Open Setup from four homes."),
    ("All", "settings", "jk.video", "Settings", "Video → graphics choices", "Live UI2 — Cancel a graphics dropdown and return to the row."),
    ("All", "settings", "jk.paused", "Settings", "Pause → Setup → return to current session", "Live UI2/UI7 — Returned to Pit and Yavin1b. Both MP Video panels restored pause input and retained team membership."),
    ("All", "settings", "jk.quality", "Graphics", "Graphics → quality and overrides", "Live UI2 — Apply a fresh edit. Launcher and renderer guards have fixture coverage."),
    ("All", "settings", "jk.video2", "Settings", "More Video → advanced options", "Live UI2 — Open and close advanced options."),
    ("All", "settings/system", "jk.setup", "Preferences", "Display → native settings and rollback", "Live UI2/7 — All four homes and both SP pause menus reverted 1024 to 1280. Five tabs on Chinese JK2MP desktop and Korean JK3SP touch. MP pause rollback remains separate."),
    ("All", "settings", "jk.driver", "Settings", "Video driver details", "Live UI2/7 — Opened and dismissed details in Brazilian Portuguese Outcast MP and Italian Academy SP touch."),
    ("All", "settings", "jk.mix", "Settings", "Audio controls", "Live UI2/7 — Checked audio after dismissing driver details. Physical device switching remains unverified."),
    ("All", "settings", "jk.options", "Settings", "Gameplay choices", "Live UI2 — Open gameplay and return."),
    ("All", "settings", "jk.mods", "Settings", "Mods", "Live UI2 — Visit the list. Switching active mods remains unverified."),
    ("All", "settings", "jk.confirm", "Settings", "Confirm changes or discard", "Live UI2 — Reject Apply, discard, then confirm a fresh edit."),
    ("All", "settings/controls", "jk.bindTitle", "CampaignRoutes", "Controls → devices and binding groups", "Live UI7 — All four homes restored Devices focus. Escape and JOY7 canceled capture. F10 reassignment survived reopening and Delete cleared it. Desktop and reduced-motion touch layouts used synthetic input. Japanese JK2SP and JK3MP checks include binding groups."),
    ("JK2MP", "settings", "jk.player", "SettingsArena", "Player name, head and saber", "Live UI4 — Check profile focus. Verify persisted edits after reconnect."),
    ("MP", "multiplayer", "play.page", "SettingsArena", "Play (−1), rules and demos (6)", "Live UI4/7 — Both demo lists started fresh POV recordings. Pause, resume and stop used console commands. Replay restored the recorded gravity and knockback."),
    ("JK3MP", "multiplayer", "jk.stage", "SettingsArena", "Profile (7) → roster, character and saber", "Live UI4 — Change a custom body part and check focus."),
    ("MP", "joingame", "join.classic", "ArenaBrowser", "Join → server browser and filters", "Live UI4/7 — Refresh while selected. Server reorder has fixture coverage. Chinese, Japanese and Korean opened both lists and returned to Join on JK2MP desktop and JK3MP touch layout."),
    ("MP", "joingame", "join.lookup.open", "ArenaJoin", "Server lookup", "Live UI4 — Open lookup and back out."),
    ("MP", "joingame", "join.newFavorite.open", "ArenaJoin", "New favorite", "Live UI4 — Focus the address and return to the browser."),
    ("MP", "joingame", "join.password.open", "ArenaJoin", "Password challenge", "Live UI7 — Both browsers selected a protected favorite and submitted an incorrect password through password-entry."),
    ("MP", "createserver", "create.draft", "ArenaHost", "Host → mode, map and bot slots", "Live UI7 — Begin started FFA Raven and FFA2 with a local player and one selected bot. Disconnect restored Play. Check slots 10–16 in Host and Academy Quick Bots with --localized japanese."),
    ("MP", "createserver", "create.jkModeIndex", "ArenaHost", "Host → mode picker", "Live UI4 — Cancel and retain the original mode."),
    ("MP", "createserver", "advanced.visible", "Host", "Host → Advanced", "Live UI4 — Enter from a campaign and return without changing its mode."),
    ("MP", "createserver", "create.botOpen", "ArenaHost", "Host → bot slot", "Live UI7 — Choose the first bot and restore slot focus on Outcast desktop and Academy touch layouts."),
    ("JK3MP", "createserver", "quickBots.visible", "Host", "Quick Bots", "Live UI7 — Changed Alora to Cultist, returned to the calling slot and then to Quick Bots. Cultist joined as client 1."),
    ("JK3MP", "createserver", "create.solo", "SettingsArena", "Solo", "Live UI4 — Open Solo and exit back to Play."),
    ("MP", "connect", "connect.phase", "Connection", "Connect, transfer and retry", "Live UI4/7 — Canceled an unanswered connection. Transfer cancellation passed the retained gate. Repeat during an HTTP download with curl enabled."),
    ("MP", "msgbox", "jk.retry", "CampaignMessages", "Rejected connection password prompt", "Live UI7 — Correcting the password in each title’s retry field admitted the client and loaded FFA Raven or FFA2. Cancel returned to Play without admission and allowed reopening Join."),
    ("JK2SP", "outcast_loading", "jk.shot", "Loading", "Outcast campaign map load", "Live UI7 — Kejim Post opening and Pit level artwork stayed visible through the final tick."),
    ("JK3SP", "academy_loading", "jk.briefing", "Loading", "Academy campaign map load", "Live UI7 — Hoth 2 retained the authored briefing. Yavin1b left the text area empty."),
    ("MP", "arena_loading", "jk.academy", "Loading", "Arena map load including Siege", "Live UI7 — FFA Raven, FFA2 and Siege Korriban listen hosts showed distinct artwork and match text through completion."),
)

GAMEPLAY = (
    ("All", "classic_controls", "pause", "hud/Controls.inl", "Escape → pause, controls, quit", "Live UI3/5 — Open pause in both modes. Check quit independently."),
    ("SP", "remastered_objectives", "mission_last", "sp/hud/Datapad.cpp", "Datapad → scroll objectives", "Live UI5 — Open both datapads and check frame alignment."),
    ("MP", "classic_controls", "joinCurrent", "mp/hud/Match.inl", "Join → current local team", "Live UI5 — Open Join in both arenas. Verify team changes separately."),
    ("JK3MP", "classic_controls", "joinCurrent", "mp/hud/Match.inl", "Power Duel → accepted local role", "Live UI7 — Join marked Double then Single. Server accepted Single then Double. All three clients agreed on the active lineup."),
    ("MP", "classic_controls", "vote", "mp/hud/PauseArena.inl", "Pause → active vote", "Live UI7 — Both titles rejected and passed warmup ballots. Both clients saw the server result."),
    ("MP", "classic_controls", "callTab", "mp/hud/CallVoteHud.inl", "Pause → call vote and select target", "Live UI5/UI7 — Called warmup from alternating clients. Verified server setting after No and Yes. Player targets remain separate."),
    ("SP", "classic_controls", "storage", "sp/hud/Storage.inl", "Pause → New Save or Load", "Live UI3 — Open both panels and resume."),
    ("SP", "classic_controls", "storageConfirm", "sp/hud/StorageHud.inl", "Selected save → overwrite or delete confirmation", "Live UI3 — Cancel overwrite. Confirm overwrite and delete only on disposable slots."),
    ("All", "classic_cursor", "stretch", "hud/MenuCursor.inl", "In-game pointer", "Live UI7 — Both MP bot pickers showed a simulated pointer on Team and changed Red to Blue at 16:9. Check SP and physical mouse alignment separately."),
    ("SP", "mission_failed", "reason", "sp/hud/Result.inl", "Mission failure and retry", "Live UI3 — Restart Pit and Yavin1b once. Mid-level checkpoint remains unverified."),
    ("JK3SP", "mission_select", "foreground", "jk3sp/script/Campaign.cpp", "Tier → briefing and mission", "Live UI5 — Reject a missing map and reselect Yavin1b."),
    ("JK3SP", "mission_loadout", "foreground", "jk3sp/script/Campaign.cpp", "Mission → Force and weapons", "Live UI5 — Back through allocation and verify equipment on travel."),
    ("JK3SP", "saber_campaign", "styleOnly", "jk3sp/weapon/SaberMenuHud.inl", "Saber reward or style selection", "Live UI7 — Yavin1b reward changed Fast to Strong, unlocked it once and returned to the summary with the same active style."),
    ("MP", "force_allocation", "templates", "mp/ForceMenu.inl", "Force allocation and presets", "Live UI5 — Cancel and confirm, then verify the acknowledged level after respawn."),
    ("MP", "player_setup", "art.background_pic", "common/hud/PlayerSetup.inl", "In-match player editor", "Live UI7 — Both clients selected a portrait from Pause → Player. Imperial Worker and Alora 2 persisted through respawn."),
    ("JK3MP", "saber_setup", "focusCategory", "jk3mp/SaberMenuHud.inl", "In-match saber editor", "Live UI7 — Cancel retained single_5. Dual and staff previews changed colors during play. The final staff bound both blades on respawn."),
    ("MP", "arena_popup", "panel", "mp/hud/ArenaPopup.inl", "Arena popup, bot and voice actions", "Live UI7 — Both hosts edited a bot and canceled without spawning. Academy opened Attack and canceled voice. Outcast declined the Academy shortcut."),
    ("MP", "arena_network", "lag", "mp/hud/ClassicHud.cpp", "Lag indicator or disconnect icon", "Live UI7 — Both clients showed the interruption warning during packet loss. It cleared on recovery and red history bars aged out."),
    ("JK3MP", "arena_hacking", "fill", "mp/hud/ClassicHud.cpp", "Hacking progress", "Live UI7 — A temporary timed use trigger on Korriban shrank the yellow bar during use. Releasing cleared the icon and bar."),
    ("JK3MP", "classic_siege", "backdrop", "jk3mp/hud/SiegeMenu.inl", "Siege class selection", "Live UI5 — Request invalid_ui5 and compare with accepted class 33."),
    ("JK3MP", "classic_briefing", "mappic", "jk3mp/hud/SiegeMenu.inl", "Siege briefing", "Live UI5 — Open as a team member and confirm spectator denial."),
    ("JK3MP", "classic_objectives", "objectives", "jk3mp/hud/SiegeMenu.inl", "Siege objectives", "Live UI5 — Inspect as spectator and release with Escape."),
    ("JK3MP", "classic_round", "message", "jk3mp/hud/SiegeMenu.inl", "Round result", "Live UI7 — Korriban objective six gave the Jedi and Dark Jedi distinct result messages. Escape restored Match results on both sides."),
)

# The native status array is indexed by enum order, not document name.
STATUS = (
    ("JK2", "outcast", "padPage", "Outcast meters and datapad", "Live UI6 — Compare scaled SP and MP dials and open the datapad."),
    ("JK3", "academy", "hud.scale", "Academy meters", "Live UI6 — Compare scaled SP and MP dials and restore Classic after Stock."),
    ("SP", "campaign", "chargeAlpha", "Pickups and campaign warnings", "Live UI7 — Both titles showed the battery bolt and disruptor pickup, cleared both, then removed the empty-ammo warning after refill."),
    ("All", "selector", "jk.inventory", "Weapon, Force or inventory selection", "Live UI6 — Cycle inventory in SP. Verify MP selector expiry separately."),
    ("JK3SP", "pad", "page", "Datapad artwork and Moves", "Live UI6 — Open Moves and inspect saber clearance."),
    ("SP", "vehicle", "page", "Mount and emplacement indicators", "Live UI7 — Pit and Yavin1b walkers showed distinct meters and mounted aim. Stationary gun meters tracked 100 → 30 health. Backward in Outcast and Jump in Academy restored on-foot HUDs."),
    ("All", "lock", "count", "Rocket lock", "Live UI7 — Pit and Yavin1b reached eight wedges, tracked a rising target and cleared on guided release."),
    ("All", "blob", "blob", "Damage overlay", "Live UI7 — First-person lightning tint rose, faded and cleared on Pit and Yavin1b."),
    ("All", "tint", "rage", "Power tint", "Live UI7 — Academy SP first-person Rage reddened the view and faded into recovery. Arena tints retain UI6 fixture coverage."),
    ("All", "optics", "battery", "Zoom or goggles", "Live UI7 — Both SP titles moved during 40° to 20° zoom, drained charge and displayed both optical masks and battery bars. MP remains separate."),
    ("All", "target", "runs", "Reticle and target label", "Live UI7 — Green on Jan and Rosh, white after turning away. Check MP name labels separately."),
    ("JK3SP", "sight", "actors", "Sight health bars", "Live UI7 — Rank-three Sight tracked a Reborn behind solid cover and removed its meter on release."),
    ("SP", "messages", "phase", "Cinematic bars and scripted text", "Live UI6 — Check Kejim notifications and caption expiry. Inspect cinematic bars separately."),
    ("All", "flash", "clash", "Clash and effect flashes", "Live UI7 — Both JK2MP clients redrew shrinking flashes at the latest blade contact. Submission trace only."),
    ("MP", "network", "chart", "Lagometer samples", "Live UI7 — Both clients showed latency and loss columns at 100 ms delay, 20 ms jitter and 5% loss. The loss columns cleared after recovery."),
    ("MP", "powers", "phase", "Active power icons", "Live UI7 — Both clients showed rank-one Seeing and cleared the icon on expiry. Server and client agreed on the ten-second duration."),
    ("MP", "scores", "rank", "Score display", "Live UI7 — Both FFA clients showed tied first, then distinct ranks and local highlights. The graph cleared both rows. "
     "Timed FFA and Team FFA, one-capture CTF and conceded Duel opened results automatically on both clients in each title. Outcast reported wins only."),
    ("JK3MP", "radar", "contacts", "Siege radar and brackets", "Live UI7 — The green teammate arrow moved with the third Korriban player. Fighter brackets remain separate."),
    ("JK3MP", "siege", "frame.x", "Siege clock", "Live UI7 — Korriban showed the red attacker and green defender timers below radar. The attacker clock advanced with elapsed match time."),
    ("MP", "duel", "phase", "Duel opponents and Power Duel roles", "Live UI7 — Academy Power Duel showed 150 health for the lone player and 100 each for the pair. Ordinary Duel opponent display remains fixture-only."),
    ("MP", "team", "top", "Team status", "Live UI7 — Opposing clients showed their own names on red and blue rows in both titles. Mid-match switching remains separate."),
    ("MP", "chat", "rowCount", "Chat lines", "Live UI7 — Six team messages at 125% HUD scale left four configured Outcast rows and five Academy rows above the dials. Both cleared after expiry."),
    ("MP", "center", "rowCount", "Center print", "Live UI7 — On both maps a shorter broadcast replaced a longer one before expiry. The remote view cleared after three seconds."),
    ("JK3MP", "damage", "pilot.recovery", "Vehicle damage indicators", "Live UI7 — X-wing pilot indicator appeared on mount, persisted after landing and cleared on exit. Check enemy and component transitions separately."),
    ("MP", "standings", "clockruns", "Match clock and standings", "Live UI6 — Two score rows per arena. Intermission remains unverified."),
    ("MP", "notices", "readyScale", "Ready and match notices", "Live UI7 — Both clients showed the ready tally change and revert. The countdown cleared on entering play."),
    ("SP", "credits", "lines", "Campaign credits", "Live UI7 — Triggered the closing rolls on Pit and Yavin1b, captured the first card and checked the ending movie policy and New Game focus."),
)


def routes():
    for scope, name, key, owner, label, result in FRONT:
        yield scope, "menu/" + name, key, SESSION + owner + ".inl", label, result
    for scope, name, key, owner, label, result in GAMEPLAY:
        yield scope, "hud/" + name, key, GAME + owner, label, result
    yield "MP", "menu/mp_welcome", "jk.welcome", "game/MultiplayerGame.cpp", "Classic arena join and team selection", "Live UI4/UI7 — Joined both titles. Welcome focused Join Game and opposite team slots produced playing clients on teams 0 and 1."
    yield "SP", "hud/remastered_objectives", "datapad_page", "ui/jkx/Datapad.h", "Wristcomm → Classic datapad", "Live UI5 — Cycle pages and return to play."
    yield "SP", "hud/subtitles", "tint0", "game/gamesys/Subtitles.inl", "Caption lines", "Live UI6 — Kejim Post only. Compare Academy dialogue and expiry."
    yield "All", "loading/initialization", "step", "ui/RetainedUI.cpp", "Startup before title selection", "Live UI7 — Startup submitted steps 4–6 on both campaign launches. Repeat without title banks at release setup."
    yield "MP", "hud/status_duel", "phase", "game/jkx/mp/hud/Match.inl", "Spectator and follow ownership", (
        "Live UI6/7 — Run --foundations on FFA Raven and FFA2. Follow across restart and reconnect.")
    yield "All", "menu/settings/game", "game.crosshair", "framework/Session_menu.cpp", "Native Game Options", (
        "Live UI7 — Settings → Advanced opened Game Options from all four homes. Back restored Advanced then Settings on desktop and touch. "
        "Repeat --sections for Chinese, Japanese and Korean across five tabs on JK3MP desktop and JK2SP touch layout. Japanese Files & Storage returned focus to its opener. VR Setup requires a headset. Classic Gameplay uses jk.options.")
    yield "SP", "hud/remastered_objectives_strogg", "hud.width", "ui/RetainedHud.cpp", "Strogg wristcomm", (
        "Separate — Open both datapads and check the GUI path. Neither campaign requires a Strogg host.")
    hud = ROOT / "src/game/jkx/hud"
    ids = re.findall(r"\bSTATUS_([A-Z_]+)\s*,", (hud / "ClassicHud.h").read_text(encoding="utf-8"))
    pages = re.findall(r'"guis/hud/(\w+)\.rui"', (hud / "Status.inl").read_text(encoding="utf-8"))
    for (scope, name, key, label, result), enum, page in zip(STATUS, ids, pages, strict=True):
        if enum != name.upper() or page != ("pad_academy" if name == "pad" else "status_" + name):
            raise ValueError(f"Check STATUS_{enum} → {page} against the {name} panel")
        yield scope, "hud/" + page, key, GAME + "hud/Status.inl", label, result


def inventory():
    paths = {file.relative_to(GUIS).with_suffix("").as_posix() for file in GUIS.rglob("*.rui")}
    touch = {p.rsplit("/", 1)[-1]: p for p in paths if p.startswith("menu/touch/")}
    states = {}
    rows = []
    for scope, name, key, owner, label, result in routes():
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
        rows.append(f"| {scope} | {label} | `{name}`{' †' if mobile else ''} | `{key}` | {link} | {result} |")
    if paths - states.keys():
        raise ValueError(f"Classify new documents before publishing: {sorted(paths - states.keys())}")
    return paths, touch, states, rows


def render():
    paths, touch, _, rows = inventory()
    counts = dict.fromkeys(("Live", "Fixture", "Unverified", "Separate"), 0)
    for *_, result in routes():
        counts[result.split()[0]] += 1
    lines = [
        "# JKX Classic screen inventory", "",
        "Generated by `python tools/tests/jkx_classic_screens.py --write` for "
        "[UI0–UI7](roadmap/jkx.md#classic-ui-rework-campaign). Run without arguments to check.", "",
        f"{len(rows)} entries cover {len(paths)} retained documents including {len(touch)} touch variants. "
        "Paths are relative to `content/jkx/guis/` without the `.rui` suffix. "
        "† includes the corresponding `menu/touch/` document for structural checks only.", "",
        "SP and MP each cover both titles. JK2 and JK3 each cover both modes. "
        "Scope identifies the source route. Each key is checked against the document declaration. "
        "Status links identify the shared HUD dispatcher.", "",
        "**Baseline** — [RU11 evidence and limits](roadmap/jkx.md#ru11-integrated-qualification), "
        "[prior route audit](jkx-presentation-source-inventory.md#ru11-menu-ownership-audit) and "
        "[campaign modifiers](roadmap/jkx.md#e7-campaign-modifiers). "
        "The generator checks document keys and owner paths. Results below record earlier qualification "
        "and are not rerun by regeneration.", "",
        "**Live** covers only the stated staged Vulkan observation. **Fixture** covers isolated behavior "
        "or geometry. **Unverified** has a structural route and a pending check. **Separate** has no "
        "confirmed independent Classic entry. No desktop result certifies a physical touch device or gamepad.", "",
        " · ".join(f"**{status}** {count}" for status, count in counts.items()), "",
        "Reproduce with the roadmap runs for [homes](roadmap/jkx.md#ui1-outcast-homes-and-navigation), "
        "[settings](roadmap/jkx.md#ui2-shared-settings), [campaign](roadmap/jkx.md#ui3-campaign-screens), "
        "[arena](roadmap/jkx.md#ui4-multiplayer-hubs), [in-game menus](roadmap/jkx.md#ui5-in-game-menus) "
        "[overlays](roadmap/jkx.md#ui6-gameplay-overlays) and [qualification](roadmap/jkx.md#ui7-evidence-and-limits). "
        "See [layout fixtures](../../tools/tests/jkx_ui_ticks.py) for the isolated HUD and loading checks.", "",
        "| Scope | Entry or state | Document | State key | Native owner | Evidence and reproduction check |",
        "|---|---|---|---|---|---|", *rows, "",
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
