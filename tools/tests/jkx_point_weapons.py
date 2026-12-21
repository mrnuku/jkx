"""Exercise Academy point weapons on an isolated Yavin1b session without editing the map."""
import argparse
from pathlib import Path
import re
import uuid

from jkx_campaign_disarm import ROOT, RUNTIME, native_run


SHOTS = ("ATST_MAIN", "ATST_SIDE", "ATST_SIDE", "TIE_FIGHTER", "RAPID_FIRE_CONC",
         "RAPID_FIRE_CONC", "EMPLACED_GUN", "JAWA", "TUSKEN_RIFLE", "SCEPTER",
         "STUN_BATON", "MELEE", "NOGHRI_STICK")


def check(log):
    assert "PROBE_END" in log
    assert re.findall(r"misc_weapon_shooter check\d+ cannot fire (\w+)", log) == ["WP_NOGHRI_STICK"]
    for i, weapon in enumerate(SHOTS):
        assert f"PROBE_{i}_{weapon}" in log
        assert re.search(rf"jkxWeaponShooter\s+check{i}\b", log)
    for shot in ("legacy_shot_main_ai", "legacy_shot_side_ai1", "legacy_shot_rocket_ai1",
                 "emplaced_round", "repeater_alt_projectile", "jawa_projectile", "tusken_projectile"):
        assert re.search(rf"\d+: {shot}\s+(?:jkxBoltProjectile|idProjectile)\s", log), shot
    assert "source=check9 weapon=WP_SCEPTER alt=0" in log


def run(q4):
    profile = ROOT / ".tmp/jkx/test-profiles/campaign-world-mode-fixture"
    game = profile / "jkx"
    label = "point_" + uuid.uuid4().hex[:8]
    cfg = game / f"configs/{label}.cfg"
    checkpoints = [game / f"savegames/Checkpoint{i}.{ext}" for i in (0, 1)
                   for ext in ("save", "txt", "jpg")]
    for path in (cfg, *checkpoints):
        if not path.resolve().is_relative_to(game) or path.exists() or path.is_symlink():
            raise FileExistsError(path)
    commands = ["developer 1", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
                "com_showFPS 1", "com_showLightCount 1", "g_skill 1", "devmap jk3/yavin1b",
                "waitMsec 16000", "god", "notarget", "setviewpos 300 -5443 971 0 0 0", "g_debugWeapon 1"]
    for i, weapon in enumerate(SHOTS):
        flags = int(i in (2, 5, 8))
        commands.extend([f'spawn weapon_shooter name check{i} origin "500 {-5443+90*i} 1100" '
                         f'angles "0 0 0" weapon WP_{weapon} source_spawnflags {flags}',
                         "wait 2", f"echo PROBE_{i}_{weapon}", f"trigger check{i}"])
    commands.extend(["wait 1", "listEntities", "waitMsec 600", "echo PROBE_END", "quit"])
    print(label, flush=True)
    with cfg.open("x", encoding="ascii") as output:
        output.write("\n".join(commands) + "\n")
    try:
        native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(), profile, ROOT / ".tmp/jkx/runtime-cache",
                   label, ["+exec", "configs/" + cfg.name], 300, visible=True, render_api="vulkan")
    finally:
        for path in (cfg, *checkpoints):
            path.unlink(missing_ok=True)
    check((game / f"logs/{label}.log").read_text(errors="replace"))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    run(parser.parse_args().q4)
