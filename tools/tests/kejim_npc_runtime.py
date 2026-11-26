"""Exercise the shared NPC script events on the campaign's Jan in Kejim Post."""

import argparse
import os
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from convert_kejim_campaign import native_run


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    args = parser.parse_args()
    runtime = ROOT / ".install"
    profile = ROOT / ".tmp/jkx/test-profiles/charge-light"
    label = "kejim-npc-script"
    jan = "$q3_jan_347"
    expressions = [
        f'{jan}.getKey("spawnclass")',
        f'{jan}.getFloatKey("voice_ready")',
        f'{jan}.jkxSetActor("SET_FOLLOWDIST", 176)',
        f'{jan}.getFloatKey("follow_distance")',
        f'{jan}.setNamedLeader("kyle")',
        f'({jan}.getLeader() == $player1)',
    ]
    config = profile / "jkx/configs" / (label + ".cfg")
    commands = ["devmap jk2/kejim_post", "waitMsec 1000"]
    for index, expression in enumerate(expressions):
        commands.append(f"""script 'sys.println("JAN_CHECK_{index} " + {expression})'""")
    config.write_text("\n".join(commands + ["waitMsec 100", ""]), encoding="ascii")
    (profile / (label + "-process.log")).unlink(missing_ok=True)
    client = runtime / ("openQ4-client_x64.exe" if os.name == "nt" else "openQ4-client_x64")
    log = native_run(client, runtime, args.q4.resolve(), profile,
                     ROOT / ".tmp/jkx/runtime-cache", label,
                     ["+set", "com_skipLoadingContinue", "1", "+set", "com_loadingContinueAutoAdvance", "1",
                      "+set", "r_mode", "-1", "+set", "r_windowWidth", "1920", "+set", "r_windowHeight", "1080",
                      "+exec", "configs/" + config.name], 180, visible=True)
    expected = ["jkxNPC", "1", "1", "176", "1", "1"]
    for index, value in enumerate(expected):
        if f"JAN_CHECK_{index} {value}" not in log.splitlines():
            raise RuntimeError(f"Jan check {index} failed. See {profile}/jkx/logs/{label}.log")
    print("Jan spawned, bound her voice, accepted a follow distance, and acquired the player as leader.")


if __name__ == "__main__":
    main()
