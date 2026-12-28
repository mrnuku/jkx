# Copyright (C) 2026 JKX
"""Verify campaign score startup on the staged native sound world, with output muted."""
import argparse
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from convert_yavin import PROFILE, RUNTIME, native_run

UNIT = """
void inspectMusic() {
    entity score = sys.getEntity("music_controller");
    if (score == $null_entity) { sys.println("SCORE_MISSING"); return; }
    sys.println("SCORE_CHECK " + score.getKey("music_profile") + " " + score.getKey("music_playing")
                + " " + score.getKey("music_audible"));
}
"""


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--profile", type=Path, default=PROFILE)
    parser.add_argument("--include-base", action="store_true", help="Requires a compiled Kejim Base in the profile")
    args = parser.parse_args()
    folder = args.profile.resolve(strict=True)
    if not folder.is_relative_to((ROOT / ".tmp").resolve()):
        parser.error("Use an isolated test profile in .tmp")
    (folder / "jkx/configs").mkdir(parents=True, exist_ok=True)
    unit = folder / "jkx/configs/check_campaign_music.script"
    cfg = unit.with_suffix(".cfg")
    if unit.exists() or cfg.exists():
        raise FileExistsError(unit)
    try:
        unit.write_text(UNIT, encoding="ascii")
        cases = [
            ("jk3/yavin1", "music_jk3_yavin1", "jkx/jk3/music/yavin1/swamp_"),
            ("jk3/yavin1b", "music_jk3_yavin1b", "jkx/jk3/music/yavin1b/swamp_"),
            ("jk2/kejim_post", "music_kejim_post", "jkx/jk2/music/kejim_post/impbaseb_"),
        ]
        if args.include_base:
            cases.append(("jk2/kejim_base", "music_kejim_base", "jkx/jk2/music/kejim_base/kejimbase_"))
        for scene, profile, cue in cases:
            label = "score-" + scene.split("/")[1]
            cfg.write_text(f"""developer 1
com_skipLoadingContinue 1
com_showFPS 1
com_showLightCount 1
devmap {scene}
waitMsec 4500
testMission call inspectMusic configs/check_campaign_music.script
wait 20
quit
""", encoding="ascii")
            (folder / f"{label}-process.log").unlink(missing_ok=True)
            log = native_run(RUNTIME / "jkx.exe", RUNTIME, args.q4.resolve(strict=True),
                             folder, ROOT / ".tmp/jkx/runtime-cache", label,
                             ["+set", "r_vkHiddenWindowPresent", "0", "+set", "in_nograb", "1",
                              "+set", "r_mode", "-1", "+set", "r_windowWidth", "1280",
                              "+set", "r_windowHeight", "720", "+set", "logFile", "1",
                              "+exec", "configs/" + cfg.name],
                             180, visible=False, render_api="vulkan", cinematics=scene == "jk3/yavin1")
            result = re.findall(r"^SCORE_CHECK .*", log, re.M)
            print(scene, result, flush=True)
            if not any(re.fullmatch(f"SCORE_CHECK {profile} {cue}(explore|action) 1", line.strip()) for line in result):
                raise RuntimeError(f"Check {label}.log for missing or stopped music")
    finally:
        cfg.unlink(missing_ok=True)
        unit.unlink(missing_ok=True)


if __name__ == "__main__":
    main()
