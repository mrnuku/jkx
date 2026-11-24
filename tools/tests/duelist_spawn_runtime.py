"""Check Pit's duelist spawn health at each Outcast difficulty in one staged run."""

import argparse
from pathlib import Path
import re
import sys


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[2]
    sys.path.insert(0, str(root / "tools/build"))
    from convert_kejim_campaign import native_run

    profile = root / ".tmp/jkx/test-profiles/charge-light"
    game = profile / "jkx"
    script = game / "maps/jk2/pit.script"
    label = "duelist-spawn"
    commands = []
    for skill in range(3):
        commands.extend([f"g_skill {skill}", "devmap jk2/pit", "waitMsec 500",
                         "testMission call spawnDuelists", "waitMsec 200", "testMission call reportHealth",
                         "waitMsec 100"])
    (game / "configs" / f"{label}.cfg").write_text("\n".join(commands) + "\n", encoding="ascii")
    (profile / f"{label}-process.log").unlink(missing_ok=True)
    with script.open("x", encoding="ascii") as output:
        output.write('''void spawnDuelists() {
    sys.setSpawnArg("name", "test_luke");
    sys.setSpawnArg("origin", "800 -1220 -31.75");
    sys.spawn("luke");
    sys.setSpawnArg("name", "test_override");
    sys.setSpawnArg("map_health", "71");
    sys.setSpawnArg("origin", "900 -1220 -31.75");
    sys.spawn("tavion");
    sys.setSpawnArg("name", "test_desann");
    sys.setSpawnArg("origin", "900 -1340 -31.75");
    sys.spawn("desann");
    sys.setSpawnArg("name", "test_reborn");
    sys.setSpawnArg("origin", "800 -1340 -31.75");
    sys.spawn("reborn");
}
void reportHealth() {
    sys.println("DUELIST_HEALTH " + $tavion.getHealth() + " " + $test_luke.getHealth() + " " + $test_override.getHealth() + " " + $test_desann.getHealth() + " " + $test_reborn.getHealth());
}
''')
    try:
        log = native_run(root / ".install/openQ4-client_x64.exe", root / ".install", args.q4.resolve(),
                         profile, root / ".tmp/jkx/runtime-cache", label,
                         ["+set", "com_skipLoadingContinue", "1", "+set", "com_loadingContinueAutoAdvance", "1",
                          "+set", "r_mode", "-1", "+set", "r_windowWidth", "1920", "+set", "r_windowHeight", "1080",
                          "+exec", f"configs/{label}.cfg"], 180)
    finally:
        script.unlink()
    rows = [tuple(map(int, row)) for row in re.findall(r"(?m)^DUELIST_HEALTH (\d+) (\d+) (\d+) (\d+) (\d+)", log)]
    expected = [(300, 200, 71, 500, 40), (375, 250, 71, 625, 40), (450, 300, 71, 750, 40)]
    if rows != expected:
        raise RuntimeError(f"Expected {expected}, observed {rows}")
    print(rows)


if __name__ == "__main__":
    main()
