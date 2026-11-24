"""Capture the same controlled Pit approach and cuts in Outcast SP and JKX."""

import argparse
from pathlib import Path
import subprocess
import sys


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--openjo", type=Path, required=True)
    parser.add_argument("--q4", type=Path, required=True)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--from-spawn", action="store_true",
                        help="play from the authored Pit spawn and loadout without repositioning Kyle")
    mode.add_argument("--spectator", action="store_true", help="watch Luke fight Tavion with Kyle untargetable")
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[2]
    sys.path.insert(0, str(root / "tools/build"))
    from convert_kejim_campaign import native_run

    profiles = root / ".tmp/jkx/test-profiles"
    home = profiles / "saber-parity/openjk"
    profile = profiles / "charge-light"
    stem = "npc_exchange" if args.spectator else "spawn_exchange" if args.from_spawn else "exchange"
    label = f"pit-saber-{stem}"
    reference = ["wait 100", "cg_thirdPerson 1"]
    native = ["devmap jk2/pit", "waitMsec 1600", "pm_thirdPerson 1"]
    if args.spectator:
        reference.extend(["notarget", "noclip", "cg_drawGun 0", "cg_thirdPerson 0", "setviewpos 687 -1092 12 0",
                          "wait 2", "npc spawn luke luke", "setviewpos 806 -1370 4 90"])
        native.extend(["notarget", "noclip", "ui_showGun 0", "pm_thirdPerson 0", "setviewpos 806 -1370 4 0 90 0",
                       'spawn luke name luke origin "751 -1092 -10" angle 0', "ai_debugActions *"])
    elif not args.from_spawn:
        reference.extend(["setviewpos 790 -1092 20 0", "give weaponnum 1", "weapon 1"])
        native.append("setviewpos 790 -1092 20 0 0 0")
    reference.append("wait 60")
    native.append("waitMsec 1000")
    exchanges = [("forward", False, 25), ("moveleft", True, 28), ("back", False, 20),
                 ("moveright", True, 40), ("forward", True, 30)]
    if args.from_spawn:
        exchanges = [("forward", False, 90), ("forward", True, 35), ("moveleft", True, 28),
                     ("back", False, 30), ("moveright", True, 40)]
    if args.spectator:
        exchanges = [(None, False, 36)] * 12
    for i, (movement, attack, frames) in enumerate(exchanges):
        if movement:
            reference.append("+" + movement)
        if attack:
            reference.append("+attack")
        reference.append(f"wait {frames}")
        if movement:
            reference.append("-" + movement)
        if attack:
            reference.append("-attack")
        reference.append(f"screenshot_png {stem}_{i}")
        ms = round(frames * 1000 / 60)
        if movement:
            direction = movement.removeprefix("move")
            native.append(f"openq4_testInput {ms} {direction} 127" + (" attack" if attack else ""))
        native.extend([f"waitMsec {ms}", f'screenshot "screenshots/{stem}_{i}.png"'])
    reference.append("quit")
    native.extend(["echo EXCHANGE_DONE", "waitMsec 100"])
    cfg = home / "OpenJK" / f"{label}.cfg"
    cfg.write_text("\n".join(reference) + "\n", encoding="ascii")
    game = args.openjo.resolve().parent
    opts = dict(fs_basepath=str(game), fs_homepath=str(home), fs_game="OpenJK", r_fullscreen="0",
                r_mode="-1", r_customwidth="1920", r_customheight="1080", s_initsound="0", s_volume="0",
                s_musicvolume="0", s_volumeVoice="0", in_mouse="0", com_maxfps="60",
                com_maxfpsUnfocused="60", g_spskill="1", con_notifytime="0")
    windows = {}
    if sys.platform == "win32":
        startup = subprocess.STARTUPINFO()
        startup.dwFlags |= subprocess.STARTF_USESHOWWINDOW
        startup.wShowWindow = 4
        windows = dict(startupinfo=startup, creationflags=subprocess.CREATE_NO_WINDOW)
    settings = [part for key, value in opts.items() for part in ("+set", key, value)]
    reference_files = [cfg.parent / "screenshots" / f"{stem}_{i}.png" for i in range(len(exchanges))]
    native_files = [profile / "jkx/screenshots" / f"{stem}_{i}.png" for i in range(len(exchanges))]
    for path in reference_files + native_files:
        path.unlink(missing_ok=True)
    with (home / f"{label}.log").open("wb") as log:
        subprocess.run([str(args.openjo.resolve()), *settings, "+devmap", "pit", "+exec", cfg.name],
                       cwd=home, stdout=log, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL,
                       timeout=120, check=True, **windows)
    (profile / "jkx/configs" / cfg.name).write_text("\n".join(native) + "\n", encoding="ascii")
    (profile / f"{label}-process.log").unlink(missing_ok=True)
    log = native_run(root / ".install/openQ4-client_x64.exe", root / ".install", args.q4.resolve(),
                     profile, root / ".tmp/jkx/runtime-cache", label,
                     ["+set", "g_skill", "1", "+set", "developer", "1", "+set", "com_skipLoadingContinue", "1",
                      "+set", "com_loadingContinueAutoAdvance", "1", "+set", "r_mode", "-1",
                      "+set", "r_windowWidth", "1920", "+set", "r_windowHeight", "1080",
                      "+exec", f"configs/{cfg.name}"], 150)
    if "EXCHANGE_DONE" not in log or any(not p.is_file() for p in native_files + reference_files):
        raise RuntimeError("Incomplete Pit capture sequence")
    if args.spectator and any(f"JKX_DUELIST {actor} BOTH_A" not in log for actor in ("luke", "tavion")):
        raise RuntimeError("Expected both duelists to attack in the spectator run")
    print(f"Captured {len(exchanges)} matched input intervals. Inspect the contact and facing in both views.")


if __name__ == "__main__":
    main()
