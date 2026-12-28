# Copyright (C) 2026 JKX
"""Sample current Pit model poses through the staged JKX contact query."""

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

    label = "pit-body-intervals"
    profile = root / ".tmp/jkx/test-profiles/charge-light"
    runtime = root / ".install"
    (profile / f"{label}-process.log").unlink(missing_ok=True)
    arguments = [
        "+set", "r_mode", "-1", "+set", "r_windowWidth", "1920",
        "+set", "r_windowHeight", "1080", "+set", "r_borderless", "0",
        "+set", "com_skipLoadingContinue", "1", "+set", "com_loadingContinueAutoAdvance", "1",
        "+devmap", "jk2/pit", "+waitMsec", "1200",
    ]
    actors = ("tavion", "player1")
    for actor in actors:
        arguments.extend(("+testHitMaterials", actor, "saberIntervals"))
    log = native_run(runtime / "jkx.exe", runtime, args.q4.resolve(), profile,
                     root / ".tmp/jkx/runtime-cache", label, arguments, 120)
    for actor in actors:
        rows = re.findall(rf"^HIT_MATERIALS entity={actor} samples=(\d+) (\w+)", log, re.MULTILINE)
        counts = {key: int(value) for value, key in rows}
        print(actor, counts)
        if sum(counts.get(k, 0) for k in ("miss", "open", "single", "separated")) != 6 * 18 * 18:
            raise RuntimeError(f"Incomplete geometry query for {actor}")
        if not counts.get("contained") or not counts.get("separated") or counts.get("invalidContained"):
            raise RuntimeError(f"Posed depth check failed for {actor}")


if __name__ == "__main__":
    main()
