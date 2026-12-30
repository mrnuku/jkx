# Copyright (C) 2026 JKX
"""Exercise Academy campaign exits and menu input on the staged Yavin1b."""
import argparse
import json
from pathlib import Path
import re
import textwrap
import zipfile

from jkx_classic_runtime import preserve_profile
from jkx_title_runtime import PROFILE, ROOT, RUNTIME, native_run


def check_briefings():
    """Check staged declarations and line budgets without entering a map."""
    content = RUNTIME / "jkx"
    decl = (content / "def/jk3_presentation.def").read_text(encoding="utf-8-sig")
    if '"SP_INGAME_YOU_TOOK_SECURITY_KEY" "#str_91130206"' not in decl:
        raise ValueError("Missing Academy ICARUS security key prompt")
    keys = dict(re.findall(r'"briefing_(\w+)"\s+"(#str_\d+)"', decl))
    tiers = "T1_SOUR T1_SURPRISE T1_FATAL T1_DANGER T1_RAIL T2_RANCOR T2_TRIP T2_WEDGE T2_ROGUE T2_DPRED T3_RIFT T3_STAMP T3_HEVIL T3_BYSS T3_BOUNTY"
    mandatory = {"HOTH2", "VJUN1", "TASPIR1"}
    if set(keys) != set(tiers.split()) | mandatory | {"ACADEMY2", "ACADEMY4", "ACADEMY6"}:
        raise ValueError("Unexpected briefing roster")
    if len(set(keys.values())) != len(keys):
        raise ValueError("Duplicate briefing identifiers")
    tables = {}
    for language in ("english", "french", "german", "spanish"):
        path = content / f"strings/{language}_jk3_objectives.lang"
        tables[language] = path.read_text(encoding="utf-8-sig")
    with zipfile.ZipFile(content / "jkx.pk4") as package:
        for path in (ROOT / "content/jkx/strings").glob("*_jkx_classic.lang"):
            language = path.name.removesuffix("_jkx_classic.lang")
            tables[language] = package.read(f"strings/{path.name}").decode("utf-8-sig")
    for language, table in tables.items():
        values = dict(re.findall(r'^\s*"(#str_\d+)"\s+"(.*)"\r?$', table, re.M))
        if not values.get("#str_91130206"):
            raise ValueError((language, "Missing Academy ICARUS security key prompt"))
        for name, key in keys.items():
            lines = textwrap.wrap(values[key], 60, break_on_hyphens=False)
            limit = 6 if name in mandatory else 14
            if not lines or len(lines) > limit:
                raise ValueError((language, name, len(lines)))
        print(language, len(keys), "briefings")


def check_summary_columns(fields):
    """Check the repeated Grip and border names and retained column alignment."""
    src = ROOT / "content/jkx/guis/hud/mission_select.rui"
    text = src.read_text(encoding="utf-8")
    document = json.loads(text[text.index("{"):])
    def walk(node):
        yield node
        for child in node.get("children", ()):
            yield from walk(child)
    base = next(n for n in walk(document["root"]) if n["id"] == "mission-base")
    nodes = {n["id"]: n["properties"] for n in walk(base)}
    for key in ("saberRule", "forceRule"):
        if "background-color" not in nodes[key]:
            raise ValueError(f"Missing summary rule {key}")
    for slot, alignment in (("primary", "right"), ("primaryLeft", "left")):
        if nodes[slot]["text-align"]["value"] != alignment:
            raise ValueError(f"Incorrect tier action alignment for {slot}")
    for index in range(1, 22):
        for slot, alignment in (("stat", "right"), ("count", "left")):
            if nodes[f"{slot}{index}"]["text-align"]["value"] != alignment:
                raise ValueError(f"Incorrect alignment for {slot}{index}")
    for group in ("summary", "goto"):
        for key, rect in (("border", "70 80 500 2"), ("border_second", "70 165 500 2"),
                          ("grip", "430 195 150 32"), ("grip_second", "430 215 150 32"),
                          ("saber_thrown", "20 115 200 32"), ("absorb", "-20 195 150 32")):
            if fields[f"{group}_{key}"] != rect:
                raise ValueError(f"Incorrect {group} anchor {key}")


def check_mission_frames(fields, paths):
    """Require the authored layers even when an import silently omits both key and material."""
    check_summary_columns(fields)
    for group in ("summary", "tier1", "tier2", "tier3"):
        layers = {"background": ("0 0 640 480", "mission_back"),
                  "eyecandy1": ("17 309 357 153", "mission_bottomleft_grid"),
                  "botlf": ("0 300 80 180", "mission_bottom_left")}
        if group == "summary":
            layers["static"] = ("396 314 175 120", "static")
        else:
            layers.update(starfield=("20 20 600 256", "star_field"),
                          stars_close=("20 20 600 256", "star_field_zoom"),
                          galaxy=("64 20 512 256", "mission_galaxy"))
            # The item border shifts the fill one unit inside the text rectangle.
            for item, rect in (("briefing_background", "43 315 320 114"), ("briefing_text", "42 314 320 114"),
                               ("nextscreen_button", "530 440 172 24")):
                if fields[f"{group}_{item}"] != rect:
                    raise ValueError(f"Incorrect {group} {item} frame")
            for row in range(1, 6):
                item = "accept_text" if group == "tier3" else f"accept{row}text"
                if fields[f"{group}_{item}"] != ("52 316 288 124" if group == "tier3" else "30 316 320 130"):
                    raise ValueError(f"Incorrect {group} {item} acknowledgment frame")
                for state in ("off", "on"):
                    key = f"pic_{group}_loc_but{row:02}_{state}"
                    if fields[key] != f"jk3/selection/gfx/menus/mission_loc_but_{state}":
                        raise ValueError(f"Incorrect marker binding {key}")
        for item, (rect, image) in layers.items():
            key = f"{group}_{item}"
            if fields[key] != rect or fields[f"pic_{key}"] != f"jk3/selection/gfx/menus/{image}":
                raise ValueError(f"Incorrect mission frame {key}")
    # These two scrolling layers are drawn by the game without a pic_ field.
    for layer in (1, 2):
        image = f"jk3/selection/gfx/menus/mission_bottomleft_galax{layer}"
        if image not in paths:
            raise ValueError(f"Missing galaxy layer {image}")


def check_loadout_frames(fields, paths):
    """Check Academy's two authored loadout pages, including dynamically selected rank images."""
    def picture(item, image, dimensions):
        if (fields[f"pic_{item}"] != f"jk3/selection/gfx/{image}"
                or tuple(map(int, fields[item].split()[2:])) != dimensions):
            raise ValueError(f"Incorrect loadout image or size for {item}")

    picture("power_background", "menus/forcemenu_back", (640, 480))
    picture("weapon_background", "menus/weaponmenu_back", (640, 480))
    required = {"jk3/selection/panel"}
    for level in range(1, 4):
        for suffix in ("", "_gold"):
            required.add(f"jk3/selection/gfx/menus/hex_pattern_{level}{suffix}")
    if required - paths:
        raise ValueError(f"Missing loadout materials {sorted(required - paths)}")
    powers = {"absorb": "lt_absorb", "heal": "lt_heal", "mindtrick": "lt_mind_trick", "protect": "lt_protect",
              "jump": "jump", "pull": "pull", "push": "push", "sense": "sight", "speed": "speed",
              "sabdef": "saber_defend", "saboff": "saber_attack", "sabthrow": "saber_throw",
              "drain": "dk_drain", "grip": "dk_grip", "lightning": "dk_l1", "rage": "dk_rage"}
    for item, image in powers.items():
        picture(f"power_{item}_hexpic", "menus/hex_pattern_0", (70, 49))
        picture(f"power_{item}_iconpic", f"mp/new_f_icon_{image}", (64, 64))
        for level in range(1, 4):
            rect = "157 384 460 40" if (item, level) == ("rage", 3) else "157 364 460 60"
            if fields[f"power_{item}_level{level}desc"] != rect:
                raise ValueError(f"Incorrect Force description for {item} level {level}")

    weapons = {"saber": "lightsaber", "bpistol": "blaster_pistol", "brifle": "blaster", "disruptor": "disruptor",
               "bowcaster": "bowcaster", "demp": "demp2", "repeater": "repeater", "flechette": "flechette",
               "concussion": "c_rifle", "rocket": "merrsonn", "thermal": "thermal", "detpack": "detpack",
               "tripmine": "tripmine"}
    for item, image in weapons.items():
        width = 60 if item in ("thermal", "detpack", "tripmine") else 88
        picture(f"weapon_{item}_hex_background", "menus/hex_pattern_gray", (width, 120))
        icon = f"weapon_{item}_icon"
        picture(icon, f"hud/w_icon_{image}_na", (80, 80))
        picture(icon + "_lit", f"hud/w_icon_{image}", (80, 80))
        if fields[icon] != fields[icon + "_lit"]:
            raise ValueError(f"Highlight moves weapon icon {item}")
    for slot in ("saber", "blaster", "weapon1", "weapon2", "throwweapon"):
        picture(f"weapon_chosen{slot}_hex_background", "menus/hex_pattern_gray", (70, 107))
        key = f"weapon_chosen_{slot}icon" if slot in ("saber", "blaster") else f"weapon_chosen{slot}_icon"
        image = "lightsaber" if slot == "saber" else "blaster_pistol"
        picture(key, f"hud/w_icon_{image}_na", (60, 60))
    for key, rect in (("power_force_icon", "30 265 128 128"), ("power_force_desc", "157 264 460 100"),
                      ("weapon_weapon_icon", "20 200 128 128"), ("weapon_weapon_desc", "130 187 490 175"),
                      ("forcehelp_window", "146 76 350 375"), ("weaponhelp_window", "146 76 350 375")):
        if fields[key] != rect:
            raise ValueError(f"Incorrect preview or tutorial frame {key}")


def check_retained_mission(log):
    log = re.sub(r"\^[0-9]", "", log)
    for document in ("mission_select", "mission_loadout"):
        if not re.search(rf"retained GUI guis/hud/{document}\.rui loaded in \d+ ms", log):
            raise ValueError(f"Academy did not load the retained {document} GUI")
    # Developer mode also warns when a valid material was not pre-cached.
    for line in log.splitlines():
        if not re.search(r"mission_(?:select|loadout)\.rui|jk3/(?:selection/|gfx/(?:menus/|hud/w_icon_|mp/new_f_icon_)|"
                         r"classic/menu_buttonback)", line, re.I):
            continue
        if re.search(r"failed|could not|couldn't|unable to|not found|missing|invalid|cannot|defaulted|"
                     r"(?:warning|error): .*mission_(?:select|loadout)\.rui:", line, re.I):
            raise ValueError(f"Retained mission resource error: {line}")


def check_selection(game=RUNTIME / "jkx", *, portrait_root=None, sound_root=None):
    # The PK3 asset pass owns sounds referenced by the separate selection export.
    sound_root = sound_root or game
    data = (game / "def/jk3_selection.def").read_text(encoding="ascii")
    entries = re.findall(r'^"([^"]+)" "([^"]+)"$', data, re.M)
    fields = {key.casefold(): value for key, value in entries}
    if len(fields) != len(entries):
        raise ValueError("Duplicate menu field")
    for tier in range(1, 4):
        if (fields[f"tier{tier}_map_title"] != "40 14 600 18"
                or fields[f"tier{tier}_missions_title"] != "10 305 400 20"):
            raise ValueError(f"Incorrect tier {tier} heading rectangles")
        for mission in range(1, 6):
            row = f"tier{tier}_miss{mission}"
            planet = fields[f"zoom_item_{row}"].casefold()
            if fields[planet] != "320 148 0 0" or fields[f"zoom_to_{row}"] != "192 20 256 256":
                raise ValueError(f"Incorrect planet transition on {row}")
            for marker in range(1, 6):
                end = fields[f"collapse_{row}_loc_but{marker:02}_off"].split()
                if len(end) != 4 or end[2:] != ["0", "0"]:
                    raise ValueError(f"Incorrect marker {marker} collapse on {row}")
    if fields["collapse_tier3_miss1_loc_but03_off"] != "181 163 0 0":
        raise ValueError("Tier three marker lost its authored destination")
    for menu in ("forcehelp", "weaponhelp"):
        if fields[f"glow_{menu}_inst_done_button"] != "230 384 170 30":
            raise ValueError(f"{menu} glow is not in screen coordinates")
    for power in ("absorb", "heal", "mindtrick", "protect", "drain", "grip", "lightning", "rage"):
        key = f"power_{power}_fbutton"
        if fields[f"undo_{key}"] != fields[key]:
            raise ValueError(f"Incorrect deallocation target for {power}")
    if fields["story_map_3"] != "t1_inter":
        raise ValueError("Wrong story interlude")
    for slot, amount in enumerate((300, 300, 300, 400, 300, 400, 400, 10, 10, 5, 5)):
        if int(fields[f"ammo_select{slot}"]) != amount:
            raise ValueError(f"Incorrect weapon selection ammunition {slot}")
        path = fields[f"snd_select{slot}"]
        cue = sound_root / path
        if (not re.fullmatch(r"sound/jk3/weapons/[\w/-]+\.wav", path)
                or not cue.is_file() or cue.read_bytes()[:4] != b"RIFF"):
            raise ValueError(f"Missing selection cue {slot}")
    if "snd_nomenu" in fields and (fields["snd_nomenu"] != "sound/jk3/misc/nomenu.wav"
                                  or (sound_root / fields["snd_nomenu"]).stat().st_size <= 44):
        raise ValueError("Invalid disabled menu sound")
    for key, path in fields.items():
        if key.startswith("voice_") and not re.fullmatch(r"sound/jk3/chars/[\w/-]+\.wav", path):
            raise ValueError(f"Invalid selection voice {key}: {path}")
    if fields["snd_select9"] != fields["snd_select10"] or len({fields[f"snd_select{i}"] for i in range(11)}) != 10:
        raise ValueError("Weapon selection sound aliases disagree with the authored menu")
    for slot, destination in enumerate(("tier_mapname", "hoth2", "vjun1", "taspir1")):
        if fields[f"launch_{slot}"] != destination:
            raise ValueError(f"Incorrect weapon_menu launch {slot}")
    maps = ("t1_sour t1_surprise t1_fatal t1_danger t1_rail t2_rancor t2_trip t2_wedge t2_rogue t2_dpred "
            "t3_rift t3_stamp t3_hevil t3_byss t3_bounty").split()
    for i, destination in enumerate(maps):
        tier, row = i // 5 + 1, i % 5 + 1
        if (fields[f"glow_tier{tier}_miss{row}"] != f"20 {328 + 23 * (row - 1)} 380 22"
                or fields[f"glow_tier{tier}_backbut"] != "15 430 200 20"
                or fields[f"glow_tier{tier}_accbut{row}"] != "200 430 200 20"):
            raise ValueError(f"Incorrect button glow {destination}")
        if fields[f"map_tier{tier}_accbut{row}"] != destination:
            raise ValueError(f"Wrong mission action {destination}")
        if fields[f"complete_tier{tier}_miss{row}"].casefold() != destination:
            raise ValueError(f"Incorrect completion token for {destination}")
        for endpoint in ("from", "to"):
            if not fields[f"planet_{endpoint}_tier{tier}_miss{row}"]:
                raise ValueError(f"Missing planet {endpoint} for {destination}")
    for item, first in (("repeater", 7), ("flechette", 7), ("rocket", 13), ("concussion", 13)):
        for suffix in ("button", "icon", "hex_background"):
            values = fields[f"storytest_weapon_{item}_{suffix}"]
            if list(map(int, values.replace(";", " ").split())) != list(range(first, 20)):
                raise ValueError(f"Incorrect story restriction for {item} {suffix}")
    for speaker, mission in (("luke", "t1_sour"), ("wedge", "t2_wedge"), ("kyle", "t2_trip")):
        if mission not in fields[f"headtest_summary_{speaker}"].split():
            raise ValueError(f"Incorrect storyhead for {mission}")
    materials = (game / "materials/jk3/selection.mtr").read_text(encoding="ascii")
    paths = set(re.findall(r"^jk3/selection/[\w./-]+$", materials, re.M))
    check_mission_frames(fields, paths)
    check_loadout_frames(fields, paths)
    for key, value in entries:
        if key.startswith(("planet_from_", "planet_to_")):
            if len(value.split()) != 4:
                raise ValueError(f"Bad transition {key}")
        elif key.startswith(("planet_", "pic_")) and value not in paths:
            raise ValueError(f"{key} references missing material {value}")
    for path in re.findall(r"^map ([\w./-]+)$", materials, re.M):
        if path != "_white" and not (game / path).is_file():
            raise FileNotFoundError(path)
    for group, items in (("story", range(1, 19)), ("alignment", range(10)),
                         ("victory", [key[8:] for key in fields if key.startswith("speaker_")])):
        for item in items:
            key = f"{group}_{item}"
            if not fields[key].startswith("#str_") or (sound_root / fields["voice_" + key]).stat().st_size <= 44:
                raise ValueError(f"Incomplete summary {key}")
    speakers = [value for key, value in entries if key.startswith("speaker_")]
    if len(speakers) != 15 or set(speakers) != {"kyle", "luke", "protocol", "wedge"}:
        raise ValueError(f"Incomplete portrait bindings {speakers}")
    # Portraits are a separate converter task when checking an isolated selection export.
    portrait_root = portrait_root or game
    portraits = (portrait_root / "def/jk3_portraits.def").read_text()
    for speaker in set(speakers):
        if not (portrait_root / f"models/jk3/portrait_{speaker}.md5mesh").is_file() or f"model portrait_{speaker}\n" not in portraits:
            raise ValueError(f"Missing portrait {speaker}")
    animations = re.findall(r'anim talk "([^"]+)"', portraits)
    if len(animations) != 4 or any(not (portrait_root / path).is_file() for path in animations):
        raise ValueError("Missing portrait animation")
    for tier in range(1, 4):
        for row in range(1, 6):
            for item in (f"miss{row}", f"loc_but0{row}_off", f"loc_but0{row}_on", f"accbut{row}"):
                if not fields.get(f"tier{tier}_{item}"):
                    raise ValueError(f"Missing tier {tier} {item}")
            sound = sound_root / fields[f"voice_tier{tier}_accbut{row}"]
            if sound.stat().st_size <= 44:
                raise ValueError(f"Empty voice cue {sound}")
    for planet in "tatooine bakura blenjeel core narkreeta zonju krildor coruscant dosuun chandrila tanaab yalara byss ordman".split():
        if len({fields[f"planet_{planet}_{i}"] for i in range(32)}) != 32:
            raise ValueError(planet)
    keys = {value for value in fields.values() if value.startswith("#str_")}
    if len(keys) != 144 or any(f"glyph_{i}" not in fields for i in range(256)):
        raise ValueError("Missing menu text or glyph metrics")
    for language in ("english", "french", "german", "spanish"):
        text = (game / f"strings/{language}_jk3_selection.lang").read_text(encoding="utf-8-sig")
        if set(re.findall(r'^"(#str_\d+)"\s+".+"$', text, re.M)) != keys or r"\\n" in text:
            raise ValueError(f"Invalid menu text {language}")
    print(len(paths), "menu materials, 14 animated planets, 15 responses and 144 strings per language")


def check_arena_travel(q4):
    """The native map restart is appended to the command buffer, ahead of the follow-up vstr."""
    label = "academy-travel"
    source = "jk3/ctf1"
    start = PROFILE / "jkx/configs/arena_travel.cfg"
    after = start.with_name("arena_arrival.cfg")
    commands = [
        "com_showFPS 1", "com_showLightCount 1", "developer 1", "com_skipLoadingContinue 1",
        "set g_autoMapCycle 0", f"spawnServer {source}", "waitMsec 12000", "echo EXIT_SOURCE",
        "openq4_reportMPState",
        'spawn world_target name bad_exit source_classname target_level_change mapname "+ingameMissionSelect"',
        "wait 3", "trigger bad_exit", "wait 4",
        "spawn world_target name travel_exit source_classname target_level_change mapname ffa2",
        "wait 3", "trigger travel_exit", "waitMsec 600",
        f'set checkNext "exec configs/{after.name}"', "vstr checkNext",
    ]
    if start.exists() or after.exists():
        raise FileExistsError("Arena travel fixture already present")
    (PROFILE / f"{label}-process.log").unlink(missing_ok=True)
    try:
        start.write_text("\n".join(commands) + "\n", encoding="ascii")
        after.write_text("wait 90\nwaitMsec 6000\necho EXIT_DESTINATION\nsi_map\nopenq4_reportMPState\nquit\n", encoding="ascii")
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label,
                         ["+set", "si_pure", "0", "+set", "si_map", source, "+exec", "configs/" + start.name],
                         300, visible=True, arena_mode="Team DM", script_quits=True)
    finally:
        start.unlink(missing_ok=True)
        after.unlink(missing_ok=True)
    before, _, travel = log.partition("EXIT_SOURCE")
    transition, _, arrival = travel.partition("EXIT_DESTINATION")
    for marker, section in (("Map: jk3/ctf1", before),
                            ("Invalid arena target_level_change mapname '+ingameMissionSelect'", transition),
                            ("Map: jk3/ffa2", transition), ('"si_map" is:"jk3/ffa2"', arrival)):
        if marker not in section:
            raise ValueError(marker)
    for section in (transition, arrival):
        if (not re.search(r"MP_STATE time=[1-9]\d* gametype=3 ", section)
                or not re.search(r"MP_PLAYER slot=0 bot=0 .*spectating=0 .*ingame=1", section)):
            raise ValueError("Missing Team DM player on arena transition")
    print("Team DM travel from ctf1 to ffa2 passed")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path)
    parser.add_argument("--arena", action="store_true", help="Check Academy server travel and reject campaign menus")
    parser.add_argument("--briefings-only", action="store_true")
    parser.add_argument("--captures", action="store_true")
    parser.add_argument("--pointer", action="store_true", help="Drive the menu at fixed virtual cursor positions")
    args = parser.parse_args()
    check_briefings()
    check_selection()
    if args.briefings_only:
        return
    if not args.q4:
        parser.error("--q4 is required for runtime checks")
    if args.arena:
        return check_arena_travel(args.q4)
    for name in ("missing_test_exit", "missing_ui5_mission"):
        if (RUNTIME / f"jkx/maps/jk3/{name}.proc").exists():
            raise ValueError(f"{name} is staged, cannot test missing destination")
    cfg = PROFILE / "jkx/configs/campaign_check.cfg"
    label = "campaign-selection"
    commands = [
        "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1", "developer 1", "d_world 2",
        "devmap jk3/yavin1b", "waitMsec 9300", "god", "notarget",
        "testMission call jk3::prime configs/campaign_check.script", "wait 6",
        'spawn post_exit name missing_exit nextMap "jk3/missing_test_exit"',
        "wait 6", "trigger missing_exit", "wait 6",
        'spawn post_exit name tier_test nextMap "+ingameGotoTier" tier_storyinfo 1 storyhead luke',
        "wait 6", "trigger tier_test", "wait 6",
    ]
    # First-story Force and Weapon pages each open Help on entry. Confirmation
    # Back restores the existing loadout without reopening its tutorial.
    # Tier one skips the four hidden guns between Disruptor and Thermal.
    inputs = "AAAAAAA" + "UAAAA" + "ADA" + "D" * 3 + "ADDDA" + "UA" + "UUAA"
    captures = {0: "galaxy", 1: "briefing", 2: "response", 3: "forcehelp", 4: "force",
                5: "allocated", 6: "weaponhelp", 7: "weapons", 19: "loadout", 23: "confirm"}
    pointer_functions = []
    if args.pointer:
        # Assign, revoke and reassign Heal, revisit both tutorials then click
        # the explicit Weapon Help button before selecting the loadout.
        positions = [(100, 339), (320, 440), (560, 452), (315, 395),
                     (203, 60), (65, 110), (203, 60), (65, 110), (65, 110),
                     (380, 458), (315, 395), (239, 459), (315, 395),
                     (380, 458), (315, 395), (90, 460), (315, 395),
                     (53, 65), (53, 130), (157, 69), (157, 130), (530, 61), (505, 458), (90, 460),
                     (505, 458), (505, 458)]
        inputs = "A" * len(positions)
        captures = {0: "map", 4: "jump", 5: "heal", 7: "allocated", 8: "revoked", 10: "auto-weaponhelp",
                    16: "weaponhelp", 17: "saber", 18: "pistol", 19: "gear"}
    captures = {index + 1: label for index, label in captures.items()}
    captures[0] = "story"
    inputs = "A" + inputs
    if args.pointer:
        positions.insert(0, (554, 450))
    for index, key in enumerate(inputs):
        if args.pointer:
            if index == 2:
                # First briefing. Wheel input requires pointer focus. Restore
                # the top row before clicking the original Accept control.
                pointer_functions.append("""void hoverBriefing() {
    entity player = sys.getEntity( "player1" );
    player.setKey( "selection_pointer", "1" );
    player.setKey( "selection_x", "200" );
    player.setKey( "selection_y", "340" );
}""")
                commands += ["testMission call jk3::hoverBriefing configs/campaign_check.script", "wait 6"]
                for direction in ("wheeldown", "pgdn", "home", "end", "wheelup", "home"):
                    commands += [f"campaignMenuKey {direction}", "wait 2"]
            x, y = positions[index]
            pointer_functions.append(f"""void point{index}() {{
    entity player = sys.getEntity( "player1" );
    player.setKey( "selection_pointer", "1" );
    player.setKey( "selection_x", "{x}" );
    player.setKey( "selection_y", "{y}" );
}}""")
            commands += [f"testMission call jk3::point{index} configs/campaign_check.script", "wait 6"]
        if args.captures and index in captures:
            commands += ["waitMsec 420", f'screenshot "screenshots/academy-{captures[index]}.png"', "wait 4"]
        # Exercise the actual destination check even when every mission is installed.
        if index == len(inputs) - 1:
            commands += ["testMission call jk3::missing configs/campaign_check.script", "wait 6"]
        command = {"A": "attack", "D": "back 127", "U": "forward 127"}[key]
        commands.extend([f"openq4_testInput 100 {command}", "waitMsec 160", "openq4_testInput 0", "waitMsec 140"])
        if args.pointer and (x, y) in ((203, 60), (53, 65), (53, 130)):
            commands += ["testMission call jk3::preview configs/campaign_check.script", "wait 6"]
    # Only the fixture redirects the pending map after checking the retail failure.
    fixture = cfg.with_suffix(".script")
    commands += ["testMission player1", "saber single_2 single_3", "saberColor 1 green", "saberColor 2 purple",
                 "saberBlade 2 1 0", "set g_saber single_1", "set g_saber2 none",
                 "set g_saber_color yellow", "set g_saber2_color yellow",
                 "testMission call jk3::redirect configs/campaign_check.script",
                 "wait 10", "openq4_testInput 120 attack", "waitMsec 12000", "openq4_testInput 0",
                 "testMission player1", "testMission call jk3::verify configs/campaign_check.script",
                 "wait 10", 'spawn post_exit name finale nextMap "+ingameMissionSelect" tier_storyinfo 6 storyhead t1_sour',
                 "wait 8", "trigger finale", "wait 10"]
    shots = ("victory", "tier-end", "alignment")
    if args.pointer:
        # Tier two has Wedge on the mission report and the protocol droid on the next story.
        commands[-4] = 'spawn post_exit name finale nextMap "+ingameMissionSelect" tier_storyinfo 8 storyhead t2_wedge'
        shots = ("wedge", "protocol")
    for shot in shots:
        if args.captures:
            commands += ["waitMsec 420", f'screenshot "screenshots/academy-{shot}.png"', "wait 4"]
        # Alignment confirms travel to Academy2 when that map is installed.
        # The fixture ends on the alignment screen, after verifying the tier.
        if shot != "alignment":
            commands += ["openq4_testInput 100 attack", "waitMsec 160", "openq4_testInput 0", "waitMsec 200"]
    commands += ["echo SELECTION_DONE", "quit", ""]
    if cfg.exists() or fixture.exists():
        raise FileExistsError(cfg)
    (PROFILE / f"{label}-process.log").unlink(missing_ok=True)
    try:
        fixture.write_text("namespace jk3 {\n" + "\n".join(pointer_functions) + """\n
void prime() {
    entity player = sys.getEntity( "player1" );
    player.setKey( "sentry_count", "2" );
    player.setKey( "seeker_count", "3" );
    player.setKey( "ammo_metal_bolts", "42" );
}
void preview() {
    entity player = sys.getEntity( "player1" );
    sys.println( "SELECT_PREVIEW " + player.getKey( "selection_page" ) + " " +
                 player.getKey( "selection_hover" ) + " " + player.getKey( "selection_preview" ) );
}
void missing() {
    entity player = sys.getEntity( "player1" );
    if ( player.getKey( "selection_map" ) == "t1_sour" ) { sys.println( "SELECTION_MAP_OK" ); }
    player.setKey( "selection_map", "missing_ui5_mission" );
}
void redirect() {
    entity player = sys.getEntity( "player1" );
    if ( player.getFloatKey( "selection_failed" ) != 1 || player.getFloatKey( "tier_storyinfo" ) != 0 ) { return; }
    if ( player.getFloatKey( "selection_weapons" ) != 259 || player.getFloatKey( "selection_slot0" ) != 0 ||
         player.getFloatKey( "selection_slot1" ) != 1 || player.getFloatKey( "selection_slot2" ) != 8 ) { return; }
    if ( player.getFloatKey( "sentry_count" ) != 2 || player.getFloatKey( "seeker_count" ) != 3 ) { return; }
    if ( player.getFloatKey( "ammo_metal_bolts" ) != 42 ) { return; }
    if ( !player.jkxObjective( "T2_RANCOR_OBJ2", 1 ) || !player.jkxObjective( "T2_RANCOR_OBJ2", 2 ) ) { return; }
    if ( !player.jkxObjective( "LIGHTSIDE_OBJ", 6 ) ) { return; }
    if ( player.getFloatKey( "obj_T2_RANCOR_OBJ2" ) != 3 || player.getFloatKey( "obj_alignment" ) != 1 ) { return; }
    entity companion = sys.getEntity( "q3_combat_actor_spawner_616_actor" );
    if ( companion == $null_entity ) { return; }
    if ( !player.jkxSetActor( "SET_FORCE_SIGHT_LEVEL", 2 ) || !companion.jkxSetActor( "SET_FORCE_SIGHT_LEVEL", 3 ) ) { return; }
    if ( player.getFloatKey( "force_sight_level" ) != 2 || companion.getFloatKey( "force_see_level" ) != 3 ) { return; }
    if ( !player.jkxSetActor( "SET_FORCE_SIGHT_LEVEL", 0 ) || !companion.jkxSetActor( "SET_FORCE_SIGHT_LEVEL", 0 ) ) { return; }
    if ( player.getFloatKey( "force_sight_level" ) || companion.getFloatKey( "force_see_level" ) ) { return; }
    sys.println( "SELECTION_RANKS_OK" );
    player.setKey( "enemiesKilled", "17" );
    player.setKey( "saberBlocksCnt", "23" );
    player.setKey( "selection_pointer", "0" );
    player.setKey( "selection_map", "yavin1b" );
    sys.println( "SELECTION_REJECT_OK" );
}
void verify() {
    entity player = sys.getEntity( "player1" );
    sys.println( "CHECK_MENU " + player.getKey( "selection_page" ) + " tier=" + player.getKey( "tier_storyinfo" ) + " heal=" + player.getKey( "force_heal_level" ) + " ammo=" + player.getKey( "ammo_powercell" ) );
    if ( player.getFloatKey( "selection_page" ) != 0 || player.getFloatKey( "tier_storyinfo" ) != 1 ) { return; }
    if ( player.getFloatKey( "force_heal_level" ) != 0 || player.getFloatKey( "ammo_powercell" ) != 300 ) { return; }
    if ( player.getFloatKey( "sentry_count" ) || player.getFloatKey( "seeker_count" ) ) { return; }
    if ( player.getFloatKey( "ammo_metal_bolts" ) != 42 ) { return; }
    if ( player.getKey( "sab_primary" ) != "single_2" || player.getKey( "sab_secondary" ) != "single_3" ||
         player.getKey( "sab_color1_1" ) != "green" || player.getKey( "sab_color2_1" ) != "purple" ||
         player.getFloatKey( "sab_mask1" ) != 1 || player.getKey( "sab_mask2" ) != "0" ) { return; }
    if ( player.getKey( "obj_T2_RANCOR_OBJ2" ) != "" || player.getFloatKey( "obj_LIGHTSIDE_OBJ" ) != 2 ||
         player.getFloatKey( "obj_alignment" ) != 1 || !player.getFloatKey( "obj_initialized" ) ) { return; }
    if ( player.getFloatKey( "enemiesKilled" ) || player.getFloatKey( "saberBlocksCnt" ) ) { return; }
    sys.println( "SELECTION_OBJECTIVES_OK" );
    sys.println( "SELECTION_COMMIT_OK" );
}
}
""", encoding="ascii")
        cfg.write_text("\n".join(commands), encoding="ascii")
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, args.q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label,
                         ["+set", "ui_retained", "1", "+set", "cg_hudStyle", "classic",
                          "+set", "win_allowMultipleInstances", "1", "+set", "sys_allowMultipleInstances", "1",
                          "+set", "in_mouse", "0", "+set", "in_joystick", "0",
                          "+set", "r_hiddenWindow", "1", "+set", "fs_screenshotPath", "savepath",
                          "+set", "r_screenshotCopyClipboard", "0", "+exec", "configs/" + cfg.name],
                         480, visible=False, render_api="vulkan", script_quits=True)
    finally:
        fixture.unlink(missing_ok=True)
        cfg.unlink(missing_ok=True)
    log = (PROFILE / "jkx/logs" / (label + ".log")).read_text(errors="replace")
    check_retained_mission(log)
    pages = re.findall(r"JKX campaign page=(\d+) tier=0 story=1", log)
    print("Campaign pages", pages)
    if args.pointer:
        rows = [(int(start), int(limit)) for start, limit in
                re.findall(r"Academy campaign scroll page=5 start=(\d+) max=(\d+)", log)]
        if not rows:
            raise RuntimeError("The briefing did not scroll")
        limit = rows[0][1]
        if [start for start, _ in rows] != [1, limit, 0, limit, limit - 1, 0]:
            raise RuntimeError(f"Unexpected briefing scroll offsets {rows}")
        print("Briefing scroll", rows)
    dismissed = re.findall(r"JKX campaign dismissed help page=(\d+)", log)
    if dismissed != list("23233" if args.pointer else "2323"):
        raise ValueError(f"Tutorial input leaked or missing {dismissed}")
    if args.pointer:
        # Jump is inspectable until Heal takes the point. Both initial
        # weapons are read-only and must leave the subsequent choices intact.
        previews = re.findall(r"SELECT_PREVIEW (\d+) (-?\d+) (\d+)", log)
        if previews != [("2", "8", "8"), ("2", "-1", "0"), ("3", "11", "11"), ("3", "12", "12")]:
            raise ValueError(f"Unexpected campaign previews {previews}")
        if re.findall(r"JKX campaign page=(\d+) tier=1 story=8", log) != list("781"):
            raise ValueError("Missing tier two story")
        for speaker in ("wedge", "protocol"):
            if f"JKX campaign portrait {speaker} head" not in log:
                raise ValueError(f"Missing animated speaker {speaker}")
    elif re.findall(r"JKX campaign page=(\d+) tier=0 story=6", log) != list("789"):
        raise ValueError("Missing tier completion sequence")
    if pages != list("81562323434"):
        raise ValueError("Unexpected menu navigation")
    for marker in ["campaign destination unavailable: jk3/missing_test_exit", "SELECTION_MAP_OK", "campaign destination unavailable: missing_ui5_mission",
                   "SELECTION_REJECT_OK", "campaign restored story=1 weapons=8718 heal=1 powercell=300",
                   "SELECTION_RANKS_OK", "SELECTION_OBJECTIVES_OK", "SELECTION_COMMIT_OK", "SELECTION_DONE"]:
        if marker not in log:
            raise ValueError(marker)


if __name__ == "__main__":
    with preserve_profile():
        main()
