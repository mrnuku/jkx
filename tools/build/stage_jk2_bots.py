"""Publish the native Outcast MP bot roster into the existing JKX stage."""
import argparse
from pathlib import Path
import re

from convert_kejim_campaign import native_run

ROOT = Path(__file__).resolve().parents[2]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--retail-base", type=Path, required=True)
    parser.add_argument("--x", type=int, required=True)
    args = parser.parse_args()
    runtime = ROOT / ".install"
    profile = ROOT / ".tmp/jkx/test-profiles/charge-light"
    cache = ROOT / ".tmp/jkx/runtime-cache"
    output = Path("jkx/def/jk2mp_roster.def")
    label = "ffa-roster"
    for path in (profile / f"{label}-process.log", profile / f"jkx/logs/{label}.log"):
        path.unlink(missing_ok=True)
    if (profile / output).exists():
        raise FileExistsError(profile / output)
    log = native_run(runtime / "openQ4-client_x64.exe", runtime, args.q4.resolve(), profile,
                     cache, label, ["+set", "s_noSound", "1", "+set", "win_xpos", str(args.x),
                                    "+jkxQ3Convert", "jk2-bots", str(args.retail_base.resolve())],
                     120, visible=True)
    if "exported 28 Outcast bot personalities" not in log:
        raise RuntimeError(f"Check {label}.log for bot conversion errors")
    source = profile / output if (profile / output).exists() else runtime / output
    data = source.read_text(encoding="ascii")
    names = re.findall(r'entityDef "jk2mp_bot_([^"]+)"', data)
    if len(set(names)) != 28 or "@STOPHERE" in data or data.count('"forceinfo"') != 28:
        raise ValueError("Incomplete Outcast bot roster")
    if source != runtime / output:
        source.rename(runtime / output)
    print("Verified 28 Outcast bot declarations")


if __name__ == "__main__":
    main()
