"""Exercise the staged Classic HUD through native input in the isolated JKX profile."""
import argparse
import re
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from convert_yavin import RUNTIME, PROFILE, native_run


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--saber-menu", action="store_true", help="Exercise the campaign saber chooser in Yavin1b")
    parser.add_argument("--gauges", action="store_true")
    parser.add_argument("--stock", action="store_true")
    parser.add_argument("--notices", action="store_true", help="Capture opening objective and natural timeout")
    languages = sorted(p.name.removesuffix("_jkx.lang") for p in (ROOT / "content/jkx/strings").glob("*_jkx.lang"))
    parser.add_argument("--language", choices=languages, default="english")
    parser.add_argument("maps", nargs="+")
    args = parser.parse_args()
    cfg = PROFILE / "jkx/configs/classic-check.cfg"
    style = "stock" if args.stock else "classic"
    prefix = style + ("-" + args.language if args.language != "english" else "")
    commands = ["com_skipLoadingContinue 1", "developer 1", "cg_hudStyle " + style, "ui_hudScale 1",
                "com_showFPS 0", "con_notifyTime 0"]
    maps = []
    selections = []
    for stem in args.maps:
        if not re.fullmatch("[a-z0-9_]+", stem):
            parser.error("Expected a map stem")
        title = "jk3" if stem.startswith("yavin") else "jk2"
        maps.append(f"{title}/{stem}")
        commands.extend([f"devmap {title}/{stem}", "waitMsec 9500" if title == "jk3" else "waitMsec 3200",
                         "notarget", "god", "waitMsec 600", "testMission player1"])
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
                         "forceMenu commit", "waitMsec 200"]
            continue
        if args.notices:
            for name, delay in (("notice", 250), ("expired", 10500)):
                commands += [f"waitMsec {delay}", f'screenshot "screenshots/{prefix}-{stem}-{name}.png"', "wait 4"]
            continue
        if args.stock:
            commands += [f'screenshot "screenshots/{prefix}-{stem}-hud.png"', "wait 4"]
            continue
        if args.gauges:
            for name, action in [("hud","ui_hudScale 1"),("large","ui_hudScale 1.4"),("force","setForceMindTrick 2\nforceNext"),("item","invnext")]:
                commands.extend([action, "waitMsec 420", f'screenshot "screenshots/{prefix}-{stem}-{name}.png"', "wait 4", "ui_hudScale 1"])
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
    commands += ["echo CLASSIC_CHECK_END", "quit"]
    label = "classic-check"
    captures = [line.split('"')[1] for line in commands if line.startswith("screenshot ")]
    for path in captures:
        (PROFILE / "jkx" / path).unlink(missing_ok=True)
    (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
    with cfg.open("x") as stream:
        stream.write("\n".join(commands) + "\n")
    try:
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, args.q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label,
                         ["+set", "in_mouse", "0", "+set", "in_joystick", "0",
                          "+set", "sys_lang", args.language, "+exec", "configs/" + cfg.name],
                         420, visible=True, render_api="vulkan")
        if "CLASSIC_CHECK_END" not in log or re.findall(r"^Map: (\S+)", log, re.M) != maps:
            raise RuntimeError(label)
        if re.search(r"ERROR:|usage: (?:screenshot|openq4_testInput)|openq4_testInput: unknown input|"
                     r"couldn.t load image .*classic|Saber preview unavailable", log, re.I):
            raise RuntimeError("Review Classic runtime log")
        if args.saber_menu:
            if "Saber loadout [single_2] [] blades=1" not in log:
                raise RuntimeError("Single saber preview missing")
            if log.count("Campaign saber apply [dual_2] []") != 2:
                raise RuntimeError("Staff selection lost on reopen")
            for marker in ("Campaign saber cancel", "Campaign saber apply [single_2] [single_2]",
                           "Campaign saber apply [dual_2] []"):
                if marker not in log:
                    raise RuntimeError(f"Missing {marker}")
        observed = iter(re.findall(r"Academy Moves category=(\d+) index=(-?\d+)", log))
        for category, index in selections:
            if (str(category), str(index)) not in observed:
                raise RuntimeError(f"Missing Academy Moves selection {category=} {index=} in {label}")
        for path in captures:
            if "Wrote " + path not in log or not (PROFILE / "jkx" / path).stat().st_size:
                raise RuntimeError(path)
        print(prefix, maps, len(captures), "fresh captures")
    finally:
        cfg.unlink()


if __name__ == "__main__":
    main()
