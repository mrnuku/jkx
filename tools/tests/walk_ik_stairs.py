# Copyright (C) 2026 JKX
"""Measure the posed boot skin at each tarsal over two authored Kejim stair treads."""
import argparse
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from convert_kejim_campaign import native_run


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", required=True, type=Path)
    q4 = parser.parse_args().q4.resolve()
    runtime = ROOT / ".install"
    profile = ROOT / ".tmp/jkx/test-profiles/charge-light"
    label = "walk-ik-stairs"
    config = profile / "jkx/configs" / f"{label}.cfg"
    commands = ["devmap jk2/kejim_post", "waitMsec 5500", "god", "notarget", "pm_thirdPerson 1",
                "pm_thirdPersonAngle 65", "pm_thirdPersonRange 130"]
    cases = []
    for facing in (90, 270):
        commands += [f"setviewpos 48 160 530 18 {facing} 0", "waitMsec 700"]
        for enabled in (0, 1):
            case = f"STAIRS_{facing}_{enabled}"
            cases.append((case, enabled, facing))
            commands += [f"ik_enable {enabled}", "waitMsec 350", f"echo {case}", "testMission feet player1",
                         f'screenshot "screenshots/{case}.png"']
    commands += ["echo STAIRS_FINISHED"]
    config.write_text("\n".join(commands) + "\n", encoding="utf-8")
    (profile / f"{label}-process.log").unlink(missing_ok=True)
    exe = "jkx.exe" if sys.platform == "win32" else "openQ4-client_x64"
    log = native_run(runtime / exe, runtime, q4, profile, ROOT / ".tmp/jkx/runtime-cache", label,
                     ["+set", "com_skipLoadingContinue", "1", "+set", "com_loadingContinueAutoAdvance", "1",
                      "+set", "r_mode", "-1", "+set", "r_windowWidth", "1920", "+set", "r_windowHeight", "1080",
                      "+exec", f"configs/{config.name}"], 120, visible=True)
    if "STAIRS_FINISHED" not in log or "ERROR:" in log:
        raise RuntimeError(f"Incomplete stair test. See {label}.log")
    for case, enabled, facing in cases:
        block = log.split(case, 1)[1].split("Wrote screenshots/", 1)[0]
        samples = re.findall(r"footPlacement actor=player1 side=([12]) .*?floor=([-\d.]+) support=1 skin=1 gap=([-\d.]+)", block)
        if len(samples) != 2:
            raise RuntimeError(f"{case} did not sample two boot skins and floors")
        floors = [float(sample[1]) for sample in samples]
        gaps = [float(sample[2]) for sample in samples]
        expected_step = 8 if facing == 90 else -8
        if abs(floors[0] - floors[1] - expected_step) > 0.5:
            raise RuntimeError(f"{case} missed the stair interface: {floors}")
        if enabled and max(map(abs, gaps)) > 1 or not enabled and max(gaps) < 7:
            raise RuntimeError(f"{case} unexpected boot clearance: {gaps}")
        print(f"{case} floor heights {floors}, boot clearance {gaps}")


if __name__ == "__main__":
    main()
