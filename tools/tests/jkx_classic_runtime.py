# Copyright (C) 2026 JKX
"""Exercise the staged Classic HUD through native input in the isolated JKX profile."""
import argparse
from contextlib import contextmanager
import re
from pathlib import Path
import sys
import time

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from convert_yavin import RUNTIME, PROFILE, native_run


@contextmanager
def preserve_profile(extra_saves=()):
    # Session rotates Checkpoint0/1 even on devmap. Preserve the matching
    # thumbnail and description with the save, including on launch failure.
    game = PROFILE / "jkx"
    files = [PROFILE / "baseoq4/openQ4Config.cfg", game / "configs/automation.cfg"]
    files.extend(game / "savegames" / f"{stem}.{suffix}"
                 for stem in ("Checkpoint0", "Checkpoint1", *extra_saves) for suffix in ("save", "txt", "jpg"))
    original = {}
    for path in files:
        if path.is_symlink() or not path.resolve().is_relative_to((ROOT / ".tmp").resolve()):
            raise RuntimeError(f"Unsafe test profile file: {path}")
        original[path] = path.read_bytes() if path.exists() else None
    try:
        yield
    finally:
        for path, data in original.items():
            if data is None:
                path.unlink(missing_ok=True)
            elif not path.exists() or path.read_bytes() != data:
                path.write_bytes(data)


def hud_box(image, box):
    # Match the 720-high retained canvas. A hidden SDL window can change
    # drawable size after Vulkan has created its initial swapchain.
    scale = image.height / 720
    left = (image.width - 1280 * scale) / 2
    return tuple(round(value * scale + (left if i % 2 == 0 else 0)) for i, value in enumerate(box))


def check_inventory(empty: Path, equipped: Path):
    from PIL import Image

    def icon_pixels(path):
        # Count cyan pixels in the icon strip above the localized item label.
        with Image.open(path) as image:
            strip = image.crop(hud_box(image, (401, 615, 870, 690))).convert("RGB")
            colors = strip.getcolors(strip.width * strip.height)
            return sum(count for count, (r, g, b) in colors
                       if g > 110 and b > 90 and min(g, b) > r + 35)

    before, after = icon_pixels(empty), icon_pixels(equipped)
    if after - before < 500:
        raise RuntimeError(f"Academy inventory icons missing in {equipped} ({before} -> {after})")


def check_notice(notice: Path, expired: Path):
    from PIL import Image

    def counts(path):
        with Image.open(path) as image:
            # The speaker and speech must both stay above the two orange
            # notice rows. Count white glyphs away from the notice itself.
            red = image.convert("RGB").getchannel("R")
            return [sum(red.crop(hud_box(image, box)).histogram()[180:]) for box in
                    ((420, 480, 860, 517), (420, 518, 860, 556), (132, 405, 396, 468))]

    title, objective, speech = counts(notice)
    if speech < 200:
        raise RuntimeError(f"Kejim Post subtitle text missing in {notice} ({speech} pixels)")
    if min(title, objective) < 300:
        raise RuntimeError(f"Obscured datapad or objective text in {notice} ({title=}, {objective=})")
    if max(counts(expired)[:2]) >= 300:
        raise RuntimeError(f"Kejim Post objective notice did not clear in {expired}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--saber-menu", action="store_true", help="Exercise the campaign saber chooser in Yavin1b")
    parser.add_argument("--getdown", action="store_true", help="Follow the selected staff into the Yavin1b cutscene")
    parser.add_argument("--gauges", action="store_true")
    parser.add_argument("--stock", action="store_true")
    parser.add_argument("--notices", action="store_true", help="Capture opening objective and natural timeout")
    parser.add_argument("--check-notice-overlap", action="store_true",
                        help="Verify the Classic English Kejim Post notice over simultaneous speech")
    languages = sorted(p.name.removesuffix("_jkx.lang") for p in (ROOT / "content/jkx/strings").glob("*_jkx.lang"))
    parser.add_argument("--language", choices=languages, default="english")
    parser.add_argument("maps", nargs="+")
    args = parser.parse_args()
    label = f"classiccheck{time.time_ns()}"
    game = PROFILE / "jkx"
    cfg = game / "configs" / (label + ".cfg")
    style = "stock" if args.stock else "classic"
    settings = {"cg_hudStyle": style, "cg_draw2D": "1", "g_showHud": "1",
                "ui_retained": "1", "ui_hudLayout": "1",
                "in_mouse": "0", "in_joystick": "0", "r_renderApi": "vulkan"}
    commands = ["com_skipLoadingContinue 1", "developer 1", "cg_hudStyle " + style, "ui_hudScale 1",
                "cg_draw2D 1", "g_showHud 1", "cg_drawTimer 0", "pm_thirdPerson 0",
                "com_showFPS 0", "con_notifyTime 0"]
    if args.getdown and (not args.saber_menu or args.maps != ["yavin1b"]):
        parser.error("--getdown requires --saber-menu yavin1b")
    check_overlap = args.check_notice_overlap
    if check_overlap:
        if args.stock or args.saber_menu or args.gauges or args.maps != ["kejim_post"] or args.language != "english":
            parser.error("--check-notice-overlap requires Classic English kejim_post alone")
        args.notices = True
        subtitles = {"ui_retained": "1", "ui_subtitles": "1", "g_subtitles": "1",
                     "ui_subtitleUntranscribed": "1", "ui_subtitleSpeakers": "1",
                     "ui_subtitleScale": "1", "ui_retainedTextScale": "1", "ui_subtitleBackground": "0.6",
                     "cg_missionInfoCentered": "1", "cg_missionInfoFlashTime": "10000"}
        settings.update(subtitles)
        commands.extend(f"{key} {value}" for key, value in subtitles.items())
    maps = []
    selections = []
    for index, stem in enumerate(args.maps):
        prefix = f"{label}-{style}-{args.language}-{index}"
        if not re.fullmatch("[a-z0-9_]+", stem):
            parser.error("Expected a map stem")
        title = "jk3" if stem.startswith("yavin") else "jk2"
        maps.append(f"{title}/{stem}")
        commands.extend([f"devmap {title}/{stem}", "waitMsec 9500" if title == "jk3" else "waitMsec 3200",
                         "notarget", "god", "waitMsec 600", "testMission player1", *settings])
        if args.gauges:
            # Only trace the synchronous HUD declaration reload, not the whole map.
            commands.extend(["d_assets 3", "loadhud", "d_assets 0",
                             "where info_player", "undying", "undying", "wait 4"])
        if args.saber_menu:
            if stem != "yavin1b":
                parser.error("--saber-menu requires yavin1b")
            commands += ["saberMenu testUpgrade"]
            for name, actions in (("single", ["down", "right", "down", "right"]),
                                  ("dual", ["cancel", "testUpgrade", "right", "down", "right", "down", "right"]),
                                  ("staff", ["commit", "testUpgrade", "left", "down", "right"])):
                commands += ["saberMenu " + action for action in actions]
                commands += ["waitMsec 600", f'screenshot "screenshots/{prefix}-{stem}-{name}.png"', "wait 4"]
            commands += ["saberMenu commit", "waitMsec 400", "saberMenu open", "waitMsec 300",
                         "forceMenu commit", "waitMsec 200", "uimenu saberMenu", "waitMsec 300",
                         "saberMenu commit", "waitMsec 200"]
            if args.getdown:
                commands += ["g_autoSkipCinematics 0", "trigger q3_runner_320", "waitMsec 6400"]
                for _ in range(4):
                    commands += ["testMission handProp npc_jadengetdown1", "waitMsec 850"]
            continue
        if args.notices:
            for name, delay in (("notice", 250), ("expired", 10500)):
                commands += [f"waitMsec {delay}", f'screenshot "screenshots/{prefix}-{stem}-{name}.png"', "wait 4"]
            continue
        if args.stock:
            commands += [f'screenshot "screenshots/{prefix}-{stem}-hud.png"', "wait 4"]
            continue
        if args.gauges:
            actions = [
                ("hud", ["ui_hudScale 1"]),
                ("large", ["ui_hudScale 1.4"]),
                ("force", ["setForceMindTrick 2", "forceNext"]),
                ("item", ["invnext"]),
            ]
            if stem == "yavin1b":
                # Yavin starts empty. Exercise both the warning and a populated carousel.
                actions.append(("equipped", ["give inventory", "wait 6", "invnext"]))
            actions.extend([("maximum", ["ui_hudScale 2", "invnext"]),
                            ("stock", ["cg_hudStyle stock"]), ("resumed", ["cg_hudStyle classic"])])
            for name, action in actions:
                commands.extend([*action, "waitMsec 420", f'screenshot "screenshots/{prefix}-{stem}-{name}.png"',
                                 "wait 4", "ui_hudScale 1"])
            continue
        pages = [("hud", ""), ("mission", "scores"), ("weapons", "right 127")]
        if title == "jk2":
            pages.append(("inventory", "right 127"))
        pages.append(("powers", "right 127"))
        if title == "jk3":
            # The input parser clamps numeric amounts to [0,127]. "back"
            # supplies negative forwardmove, while "jump" supplies upmove.
            for number, category in ((2, "medium"), (3, "strong"), (4, "dual"),
                                     (5, "staff"), (0, "acrobatics"), (1, "fast")):
                pages.append((f"moves-{category}", "right 127" if category == "medium" else "jump"))
                pages.append((f"moves-{category}-first", "back 127"))
                pages.append((f"moves-{category}-second", "back 127"))
                selections.extend(((number, -1), (number, 0), (number, 1)))
                if category == "acrobatics":
                    pages.append(("moves-acrobatics-roll", "back 127"))
                    selections.append((number, 2))
            pages.append(("moves-fast-previous", "forward 127"))
            selections.append((1, 0))
        for name, action in pages + [("wrap", "right 127"), ("resume", "scores")]:
            if action:
                commands.extend(["openq4_testInput 100 " + action, "waitMsec 200", "openq4_testInput 0"])
            # Capture short clips such as the forward flip before the idle pose resumes.
            delay = 100 if name.startswith("moves-") else 520
            commands.extend([f"waitMsec {delay}", f'screenshot "screenshots/{prefix}-{stem}-{name}.png"', "wait 4"])
    commands += ["openq4_testInput 0", "echo CLASSIC_CHECK_END", "quit"]
    captures = [line.split('"')[1] for line in commands if line.startswith("screenshot ")]
    engine_log = game / "logs" / (label + ".log")
    if engine_log.exists() or any((game / path).exists() for path in captures):
        raise FileExistsError(label)
    with preserve_profile():
        cfg.parent.mkdir(exist_ok=True, parents=True)
        with cfg.open("x", encoding="ascii") as stream:
            stream.write("\n".join(commands) + "\n")
        try:
            native_run(RUNTIME / "jkx.exe", RUNTIME, args.q4.resolve(strict=True),
                       PROFILE, ROOT / ".tmp/jkx/runtime-cache", label,
                       ["+set", "in_mouse", "0", "+set", "in_joystick", "0", "+set", "r_hiddenWindow", "1",
                        "+set", "ui_retained", "1", "+set", "ui_hudLayout", "1",
                        "+set", "fs_screenshotPath", "savepath", "+set", "r_screenshotCopyClipboard", "0",
                        "+set", "sys_lang", args.language, "+exec", "configs/" + cfg.name],
                       420, visible=True, render_api="vulkan", script_quits=True)
        finally:
            cfg.unlink()
        # native_run combines stdout and the engine log. Count events only once.
        log = engine_log.read_text(encoding="utf-8", errors="replace")
        if not re.search(r"^CLASSIC_CHECK_END\s*$", log, re.M) or re.findall(r"^Map: (\S+)", log, re.M) != maps:
            raise RuntimeError(label)
        if len(re.findall(r"^testMission: name=player1 ", log, re.M)) != len(maps):
            raise RuntimeError(f"{label}: missing player probe")
        # A stock wristcomm can still accept every datapad command and produce
        # screenshots while painting only Q4 objectives over the Classic pages.
        if any(path.endswith("-mission.png") for path in captures):
            if not re.search(r"^RETAINED_GUI_LOADED guis/hud/remastered_objectives\.rui$", log, re.M):
                raise RuntimeError(f"{label}: missing retained datapad")
        if args.gauges:
            for name, section in zip(maps, re.split(r"^Map: \S+", log, flags=re.M)[1:], strict=True):
                layout = "jk3_classic" if name.startswith("jk3/") else "jk2_hud_menu"
                if f"loading 'def/{layout}.def'" not in section:
                    raise RuntimeError(f"{label}: missing {name} HUD declaration reload")
                for pattern in (r"^info_player_start \(", r"^undead mode ON", r"^undead mode OFF"):
                    if not re.search(pattern, section, re.M):
                        raise RuntimeError(f"{label}: missing campaign feedback for {name} {pattern}")
            if re.search(r"unknown command.*loadhud", log, re.I):
                raise RuntimeError(f"{label}: unregistered loadhud")
        for key, value in settings.items():
            observed = re.findall(rf'^"{key}" is:"([^"]*)"', log, re.M)
            if observed != [value] * len(maps):
                raise RuntimeError(f"{label}: expected {key} {value} on every map, got {observed}")
        if re.search(r"ERROR:|usage: (?:screenshot|openq4_testInput)|openq4_testInput: unknown input|"
                     r"couldn.t load image .*classic|Saber preview unavailable", log, re.I):
            raise RuntimeError("Review Classic runtime log")
        if args.saber_menu:
            if "Saber loadout [single_2] [] blades=1" not in log:
                raise RuntimeError("Single saber preview missing")
            if log.count("Campaign saber apply [single_1] []") != len(maps):
                raise RuntimeError("Character creation retained an equipped hilt")
            if log.count("Campaign saber apply [dual_2] []") != 2 * len(maps):
                raise RuntimeError("Staff selection lost on reopen")
            for marker in ("Campaign saber cancel", "Campaign saber apply [single_2] [single_2]",
                           "Campaign saber apply [dual_2] []"):
                if marker not in log:
                    raise RuntimeError(f"Missing {marker}")
        if args.getdown:
            samples = re.findall(r"testMissionProp: npc_jadengetdown1 model=(sab_dual_2_model) hand=1 visible=1 lit=0 "
                                 r"pose=BOTH_CIN_1 origin=\(([^)]+)\) distance=([\d.]+) axis=([\d.]+)", log)
            if len(samples) != 4 or len({point for _, point, _, _ in samples}) < 2:
                raise RuntimeError(f"Missing moving unlit hand attachment in {engine_log}: {samples}")
            if any(float(distance) > .1 or float(axis) > .01 for _, _, distance, axis in samples):
                raise RuntimeError(f"Hilt transform drifted: {samples}")
        observed = iter(re.findall(r"Academy Moves category=(\d+) index=(-?\d+)", log))
        for category, index in selections:
            if (str(category), str(index)) not in observed:
                raise RuntimeError(f"Missing Academy Moves selection {category=} {index=} in {label}")
        if re.findall(r"^Wrote (screenshots/\S+\.png)$", log, re.M) != captures:
            raise RuntimeError(f"{label}: incomplete or out-of-order screenshots")
        for path in captures:
            if not (game / path).stat().st_size:
                raise RuntimeError(path)
            if path.endswith("-equipped.png"):
                check_inventory(game / path.replace("-equipped.png", "-item.png"), game / path)
            if check_overlap and path.endswith("-kejim_post-notice.png"):
                check_notice(game / path, game / path.replace("-notice.png", "-expired.png"))
        print(label, maps, len(captures), "fresh captures", engine_log)


if __name__ == "__main__":
    main()
