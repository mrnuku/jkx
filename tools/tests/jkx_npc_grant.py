# Copyright (C) 2026 JKX
"""Check NPC target_give ownership, hilt selection and callback lifetime across a save."""
import argparse
from pathlib import Path
import re
import sys
import uuid

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import ROOT, RUNTIME, native_run


def run(q4, title):
    profile = ROOT / ".tmp/jkx/test-profiles/campaign-world-mode-fixture"
    game = profile / "jkx"
    label = f"npc_grant_{title}_{uuid.uuid4().hex[:8]}"
    cfg = game / f"configs/{label}.cfg"
    academy = title == "jk3"
    names = (label, "Checkpoint0", "Checkpoint1") if academy else (label,)
    saves = [game / f"savegames/{name}.{ext}" for name in names for ext in ("save", "txt", "jpg")]
    script = cfg.with_suffix(".script")
    for path in (cfg, script, *saves):
        if not path.resolve().is_relative_to(game) or path.exists() or path.is_symlink():
            raise FileExistsError(path)
    commands = [
        "developer 1", "d_weapon 2", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
        "com_showFPS 1", "com_showLightCount 1",
        "devmap jk3/yavin1b" if academy else "devmap jk2/kejim_post",
        "waitMsec 16000" if academy else "waitMsec 7000", "god", "notarget", "ai_debugActions bare",
    ]
    if academy:
        commands.append('spawn func_static name floor_probe angle 0 origin "294 -4843 900" '
                        'mins "-1200 -1200 -10" maxs "1200 1700 0" solid 1')
    eye = "300 -4643 971" if academy else "280 -1796 8"
    x, y, z = (464, -4643, 905) if academy else (444, -1796, -62)
    jedi = "academy_jedi" if academy else "reborn"
    commands += [
        f"setviewpos {eye} 0 0 0",
        f"spawn world_target title {title} name tally source_classname target_counter source_targetname received count 20",
    ]
    for actor, kind, offset, gear in (
        ("armed", "stormtrooper", 0, "weapon_attack e11"),
        ("bare", jedi, 80, "saber_equipped 0 weapon_none 1 npc_weapon wp_none"),
    ):
        commands.append(f'spawn {kind} name {actor} title {title} origin "{x} {y + offset} {z}" angle 180 team 1 '
                        f'behavior bs_wait ignoreEnemies 1 passive 1 neverDormant 1 {gear}')
    cases = [("armed", ""), ("bare", "saberType single_1 saberSolo 1 saberColor purple" if academy else "")]
    if academy:
        cases.append(("bare", "saberType single_3 saberSolo 0 saberColor orange"))
    calls = []
    for i, (actor, extra) in enumerate(cases):
        commands += [
            f'spawn campaign_saber name gift{i} title {title} source_targetname grant{i} source_spawnflags 4 '
            f'pickup_target received nodrop 1 hide 1 origin "{x} {y} {z + 180}" {extra}',
            f"spawn world_target title {title} name giver{i} source_classname target_give source_target grant{i}",
        ]
        # A second activation of the same relay must not grant anything.
        calls.append(f'    sys.getEntity("giver{i}").activate(sys.getEntity("{actor}"));')
    fields = ("npc_weapons", "weapon_attack", "npc_weapon", "saber_equipped", "sab_color1_1", "sab_color2_1", "secondBladeIndex", "forcePower")
    # Console snippets are compiled as a transient file named "console",
    # which the save loader cannot reopen. Keep every observer in the fixture.
    sample = ["listSpawnArgs tally", "testMission call sampleProbe", "wait 6"]
    observers = []
    for actor in ("armed", "bare"):
        values = ' + "|" + '.join(f'{actor}.getKey("{field}")' for field in fields)
        observers.append(f'    entity {actor} = sys.getEntity("{actor}");')
        observers.append(f'    sys.println("GRANT_{actor} " + {values});')
    commands += [
        "wait 12", f"testMission call equipProbe configs/{script.name}", "wait 12",
        "echo BEFORE_GRANT_SAVE", *sample, f"saveGame {label}", "waitMsec 2500",
        f"loadGame {label}", "wait 90", "echo AFTER_GRANT_SAVE", "testMission call equipProbe", "wait 12",
        *sample, "echo END_GRANT_CHECK", "quit",
    ]
    cfg.parent.mkdir(parents=True, exist_ok=True)
    created = []
    try:
        body = "void equipProbe() {\n" + "\n".join(calls * 2) + "\n}\n"
        body += "void sampleProbe() {\n" + "\n".join(observers) + "\n}\n"
        for path, data in ((script, body), (cfg, "\n".join(commands) + "\n")):
            with path.open("x", encoding="ascii") as output:
                created.append(path)
                output.write(data)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(), profile, ROOT / ".tmp/jkx/runtime-cache",
                         label, ["+exec", "configs/" + cfg.name], 240, visible=True, render_api="vulkan")
    finally:
        for path in (*created, *saves):
            path.unlink(missing_ok=True)
    data = log.partition("BEFORE_GRANT_SAVE")[2].partition("END_GRANT_CHECK")[0]
    counts = re.findall(r'"counter_remaining"\s+(?:\^\d)?"(\d+)"', data)
    states = re.findall(r"^GRANT_(armed|bare) ([^\r\n]+)", data, re.M)
    print(label, counts, states)
    if "could not restore saved state" in log or "AFTER_GRANT_SAVE" not in data or counts != [str(20 - len(cases))] * 2:
        raise AssertionError("Grant targets or save restoration failed")
    if len(states) != 4 or states[:2] != states[2:] or [a for a, _ in states[:2]] != ["armed", "bare"]:
        raise AssertionError("Equipment state changed on reload")
    hilts = re.findall(r"^JEDI_HILT actor=bare definition=(\S+) mesh=models/", log, re.M)
    expected = ["jk3_saber_single_1"] * 2 if academy else ["saber_hilt_reborn"]
    if hilts != expected or log.count("NPC_SABER_GIVE actor=") != len(cases):
        raise AssertionError((hilts, expected))
    for actor, row in states[:2]:
        bits, attack, weapon, equipped, right, left, offhand, energy = row.split("|")
        if not int(bits) & 2 or (actor == "armed" and (attack != "e11" or energy != "50")):
            raise AssertionError((actor, row))
        if actor == "bare" and ((attack, weapon, equipped) != ("saber", "wp_saber", "1") or
                                (academy and (right, left, offhand) != ("purple", "orange", "8"))):
            raise AssertionError((actor, row))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--title", choices=("jk2", "jk3", "both"), default="both")
    args = parser.parse_args()
    for title in (("jk2", "jk3") if args.title == "both" else (args.title,)):
        run(args.q4, title)
