# Copyright (C) 2026 JKX
"""Check campaign gravity protection and saber preferences in the staged SP runtime."""
import argparse
from contextlib import ExitStack
from pathlib import Path
import re
import uuid

from jkx_foundations_sp import PROFILE, exclusive_text, launch


SABER = ("g_saberMoveSpeed", "g_saberAnimSpeed", "g_saberAutoBlocking",
         "g_saberAutoAim", "g_saberRealisticCombat")
OUTCAST = (1.25, 1.5, 0, 0, 1)
ACADEMY = (0.75, 0.875, 1, 1, 0)
EDITED_OUTCAST = (1, 1, 1, 0, 1)
SAMPLE = 'void sampleSettings() { sys.println("G0_SETTINGS " + ' + ' + " " + '.join(
    f'sys.getcvar("{key}")' for key in ("g_gravity", "g_speed", "g_skill", *SABER)) + '); }\n'


def check_archive(path, academy, outcast=OUTCAST):
    text = path.read_text(encoding="utf-8", errors="replace")
    values = {key.lower(): value for key, value in
              re.findall(r'^seta\s+(\w+)\s+"([^"]*)"', text, re.I | re.M)}
    if "g_gravity" in values or "g_speed" in values:
        raise AssertionError(f"{path} archived map gravity or movement speed")
    if values.get("g_skill") != "2":
        raise AssertionError((path, "g_skill", values.get("g_skill")))
    for key, expected in zip(SABER, outcast, strict=True):
        name = key.lower()
        if academy and name in values:
            raise AssertionError(f"{path} archived Academy {key}")
        saved = values.get("jk2_" + name if academy else name)
        if saved is None or float(saved) != expected:
            raise AssertionError((path, key, saved, expected))


def run_maps(stack, q4, label, unit, visits, restart_archive=None, *, restore=False):
    cfg = unit.with_name(label + ".cfg")
    commands = ["developer 1", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
                "timescale 1"]
    outcast = "jk2/kejim_post" if restore else "jk2/pit"
    for index, (academy, change, archive) in enumerate(visits):
        commands += (["devmap jk3/yavin1b", "waitMsec 16000"] if academy else
                     [f"devmap {outcast}", "waitMsec 8000" if restore else "waitMsec 1800"])
        if restore and change:
            slot = f"{label}_{index}"
            for ext in ("save", "txt", "jpg"):
                path = PROFILE / "jkx/savegames" / f"{slot}.{ext}"
                if path.exists() or path.is_symlink():
                    raise FileExistsError(path)
                stack.callback(path.unlink, missing_ok=True)
            commands += ["set g_skill 2", "set g_speed 250", f"saveGame {slot}", "wait 15",
                         f"loadGame {slot}", "wait 20"]
        commands += ["god", "notarget", f"testMission call sampleSettings configs/{unit.name}",
                     "wait 8", "set g_gravity 123"]
        if change:
            commands.extend(f"set {key} {value}" for key, value in
                            zip(SABER, ACADEMY if academy else OUTCAST, strict=True))
        commands += ["testMission call sampleSettings", "wait 8"]
        if archive:
            commands += ["set g_skill 2", f"writeConfig {archive.name}"]
        if restart_archive and not academy and not change:
            # Edit the Outcast profile after Academy has its own session values.
            commands.extend(f"set {key} {value}" for key, value in zip(SABER, EDITED_OUTCAST, strict=True))
    if restart_archive:
        # Restart on the last Academy visit. Keep input isolated and quit
        # immediately after the config snapshot, without another rendered frame.
        commands += ["set g_skill 2", "cvar_restart", "in_mouse 0", "in_joystick 0",
                     "win_noActivate 1", f"writeConfig {restart_archive.name}"]
    exclusive_text(stack, cfg, "\n".join([*commands, "quit", ""]))
    # Allow for cold Vulkan loads on each title switch. Keep all sampling
    # windows and the single-map restart deadline unchanged.
    log = launch(q4, PROFILE, label, ["+exec", "configs/" + cfg.name],
                 timeout=270 + 120 * (len(visits) - 1))
    samples = [tuple(map(float, row.split())) for row in re.findall(r"^G0_SETTINGS (.*)$", log, re.M)]
    print(label, samples, flush=True)
    if restore and log.count("Init SaveGame") != sum(change for _, change, _ in visits):
        raise AssertionError(f"{label} missing campaign restore")
    if len(samples) != 2 * len(visits) or log.count("g_gravity is read only.") < len(visits):
        raise AssertionError(f"{label} missing samples or gravity rejection")
    for i, (academy, change, archive) in enumerate(visits):
        before, after = samples[2 * i:2 * i + 2]
        if not before or before[0] == 123 or before[0] != after[0]:
            raise AssertionError((label, i, "gravity", before, after))
        if restore and (before[1:3] != (250, 2) or after[1:3] != (250, 2)):
            raise AssertionError((label, i, "speed or skill", before, after))
        expected = ACADEMY if academy else OUTCAST
        if academy and change and i and before[3:] != (1, 1, 1, 1, 0):
            raise AssertionError((label, i, "inherited Outcast settings", before))
        if after[3:] != expected or (not change and before[3:] != expected):
            raise AssertionError((label, i, "saber", before, after, expected))
        if archive:
            check_archive(archive, academy)
    if restart_archive:
        check_archive(restart_archive, True, EDITED_OUTCAST)


def smoke(q4, *, restore=False):
    label = "settings_" + uuid.uuid4().hex[:12]
    game = PROFILE / "jkx"
    base = PROFILE / "baseoq4"
    settings = base / "openQ4Config.cfg"
    backup = base / f"{label}.original"
    unit = game / f"configs/{label}.script"
    jk2 = base / f"{label}_jk2.cfg"
    jk3 = base / f"{label}_jk3.cfg"
    restarted = base / f"{label}_reset.cfg"
    checkpoints = [game / f"savegames/Checkpoint{i}.{ext}" for i in (0, 1)
                   for ext in ("save", "txt", "jpg")]
    scenes = ("jk2/pit", "jk3/yavin1b")
    if restore:
        scenes += ("jk2/kejim_post",)
    if not PROFILE.is_dir() or not base.is_dir() or settings.is_symlink() or any(
        (game / f"maps/{scene}.{ext}").exists() for scene in scenes
        for ext in ("map", "proc", "cm", "script")
    ):
        raise RuntimeError("Need isolated profile without a campaign override")
    for path in (unit, backup, jk2, jk3, restarted, *checkpoints, base / "ui-settings-recovery.dat"):
        if path.exists() or path.is_symlink() or not path.resolve().is_relative_to(PROFILE):
            raise FileExistsError(path)
    with ExitStack() as stack:
        exclusive_text(stack, unit, SAMPLE)
        if settings.is_file():
            settings.rename(backup)
            stack.callback(backup.replace, settings)
        else:
            stack.callback(settings.unlink, missing_ok=True)
        for path in (jk2, jk3, restarted, *checkpoints):
            stack.callback(path.unlink, missing_ok=True)
        run_maps(stack, q4, label, unit, [(False, True, jk2), (True, True, jk3),
                                         (False, False, None), (True, False, None)], restarted, restore=restore)
        # Replay the exact archive from the active Academy map. Shutdown can
        # rewrite the default configuration after restoring non-campaign flags.
        jk3.replace(settings)
        run_maps(stack, q4, label + "_restart", unit, [(False, False, None)])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--restore", action="store_true", help="Reload Kejim Post and Yavin1b before switching titles")
    args = parser.parse_args()
    smoke(args.q4.resolve(strict=True), restore=args.restore)
