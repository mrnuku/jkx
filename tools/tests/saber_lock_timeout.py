"""Qualify the retail lock timeout with two easy civilian-ranked Jedi."""
import argparse
from pathlib import Path
import re
import sys


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", required=True, type=Path)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[2]
    sys.path.insert(0, str(root / "tools/build"))
    from convert_kejim_campaign import native_run

    profile = root / ".tmp/jkx/test-profiles/charge-light"
    label = "pit-lock-timeout"
    cfg = profile / f"jkx/configs/{label}.cfg"
    commands = []
    for offense in (1, 3):
        commands.extend(("devmap jk2/pit", "notarget", "remove tavion", "wait 80",
                         f'spawn reborn name first team 0 saber_offense {offense} origin "772 -1092 -31.75" angle 0',
                         f'spawn reborn name second team 1 saber_offense {offense} origin "820 -1092 -31.75" angle 180',
                         "wait 4", "testHitMaterials first saberLock second"))
        if offense == 3:
            commands.extend(('spawn reborn name observer team 0 origin "876 -1092 -31.75" angle 180',
                             "ai_debugActions observer"))
        commands.append("wait 625")
    cfg.write_text("\n".join(commands) + "\n", encoding="ascii")
    (profile / f"{label}-process.log").unlink(missing_ok=True)
    runtime = root / ".install"
    native_run(runtime / "openQ4-client_x64.exe", runtime, args.q4.resolve(), profile,
               root / ".tmp/jkx/runtime-cache", label,
               ["+set", "com_fixedTic", "1", "+set", "d_saberBattleLog", "1", "+set", "g_skill", "0",
                "+set", "r_mode", "-1", "+set", "r_windowWidth", "1920", "+set", "r_windowHeight", "1080",
                "+set", "com_skipLoadingContinue", "1", "+exec", "configs/" + cfg.name], 120)
    text = (profile / f"jkx/logs/{label}.log").read_text(errors="replace")
    assert text.count("TEST_SABER_LOCK entered=1") == 2
    starts = re.findall(r"^SABER_LOCK time=(\d+) actors=first,second .*?frame=(\d+)", text, re.M)
    releases = re.findall(r"^SABER_UNLOCK time=(\d+) actors=first,second result=(\d) frame=(\d+)", text, re.M)
    assert len(starts) == len(releases) == 2, (starts, releases)
    for (start, frame), (end, result, final) in zip(starts, releases):
        assert 9500 <= int(end) - int(start) < 9516 and result in ("1", "2") and final == frame
        print(f"Timeout at {int(end)-int(start)} ms, result {result}, held frame {frame}")
    assert releases[0][1] == "2"
    contest = text.rsplit("TEST_SABER_LOCK entered=1", 1)[1].split("SABER_UNLOCK", 1)[0]
    assert re.search(r"DUEL_STATE .*actor=observer target=second ", contest)
    assert "observer: saber retreat" in contest
    assert not re.search(r"SABER_BIND actor=observer .*clip=BOTH_[AS][1-5]_", contest)
    print("Third Jedi acquired the locked opponent, requested retreat and started no cut during the lock.")


if __name__ == "__main__":
    main()
