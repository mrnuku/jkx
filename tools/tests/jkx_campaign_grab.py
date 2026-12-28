# Copyright (C) 2026 JKX
"""Verify Academy's grab command, reciprocal handles and save ownership in both SP titles."""
import argparse
from pathlib import Path
import re
import sys
import uuid

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import ROOT, RUNTIME, native_run


SCRIPT = """void sampleGrab() {
    entity first = sys.getEntity("probe_first");
    entity second = sys.getEntity("probe_second");
    string reverse = "removed";
    if (!first) { return; }
    if (second) { reverse = second.getKey("heldByClient"); }
    sys.println("GRAB_PAIR [" + $player1.getKey("heldClient") + "][" +
                first.getKey("heldByClient") + "][" + reverse + "]");
}
"""


def verify(title, log, label):
    pairs = re.findall(r"^GRAB_PAIR \[(-?\d*)\]\[(-?\d*)\]\[(-?\d*|removed)\]", log, re.M)
    empty = ("", "", "")
    if title == "jk2":
        if pairs != [empty, empty]:
            raise AssertionError(("Outcast holder accepted Academy grab", pairs))
        return
    if len(pairs) != 9:
        raise AssertionError(("Expected nine Academy pair samples", pairs))
    first, holder, _ = pairs[1]
    second = pairs[3][0]
    if len({first, second, holder}) != 3 or not all(int(value or 0) for value in (first, second, holder)):
        raise AssertionError(("Missing or aliased spawn IDs", pairs))
    a = (first, holder, "")
    b = (second, "", holder)
    # Release before loading so a failed load cannot pass by retaining the original pair.
    expected = [empty, a, a, b, empty, b, empty, b, ("", "", "removed")]
    if pairs != expected or log.count(f"Saved '{label}'") != 1:
        raise AssertionError(("Grab, replace, restore, release or remove failed", pairs, expected))


def run(q4, title):
    profile = ROOT / ".tmp/jkx/test-profiles/campaign-world-mode-fixture"
    game = profile / "jkx"
    if not game.is_dir() or game.resolve() != game:
        raise FileNotFoundError(game)
    label = f"grab_{title}_{uuid.uuid4().hex[:10]}"
    script = game / f"configs/{label}.script"
    cfg = script.with_suffix(".cfg")
    academy = title == "jk3"
    # Yavin1b creates its own checkpoint before the grab probe.
    names = (label, "Checkpoint0", "Checkpoint1") if academy else ()
    saves = [game / f"savegames/{name}.{ext}" for name in names for ext in ("save", "txt", "jpg")]
    for path in (script, cfg, *saves):
        if not path.resolve().is_relative_to(game) or path.exists() or path.is_symlink():
            raise FileExistsError(path)
    commands = [
        "developer 1", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
        "com_showFPS 1", "com_showLightCount 1",
        *(["devmap jk3/yavin1b", "waitMsec 13500", "waitMsec 2400"] if academy else
          ["devmap jk2/pit", "waitMsec 1500", "remove tavion"]),
        "god", "notarget",
    ]
    positions = ("224 -4656 470", "368 -4656 470") if academy else ("800 -1220 -8", "860 -1092 -8")
    # Both maps use Academy targets. Only the holder's title may enable this command.
    for key, origin in zip(("first", "second"), positions):
        commands.append(
            f'spawn rosh_penin_noforce name probe_{key} source_targetname grip_{key} title jk3 '
            f'team 0 ignore_enemies 1 health 5000 passive 1 neverDormant 1 origin "{origin}"'
        )
    commands.extend(["wait 10", f"testMission call sampleGrab configs/{script.name}", "waitMsec 200"])
    sample = ["waitMsec 200", "testMission call sampleGrab", "waitMsec 200"]
    commands.extend(["grab grip_first", *sample])
    if academy:
        commands.extend([
            "grab grip_missing", *sample, "grab grip_second", *sample,
            f"saveGame {label}", "waitMsec 2400", "grab", *sample,
            f"loadGame {label}", "wait 60", *sample, "grab", *sample,
            "grab grip_second", *sample, "remove probe_second", *sample,
        ])
    commands.append("quit")
    script.parent.mkdir(parents=True, exist_ok=True)
    created = []
    try:
        for path, data in ((script, SCRIPT), (cfg, "\n".join(commands) + "\n")):
            with path.open("x", encoding="ascii") as output:
                created.append(path)
                output.write(data)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4, profile, ROOT / ".tmp/jkx/runtime-cache",
                         label, ["+exec", "configs/" + cfg.name], 240, visible=True)
    finally:
        for path in (*created, *saves):
            path.unlink(missing_ok=True)
    print(game / f"logs/{label}.log")
    verify(title, log, label)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--title", choices=("jk2", "jk3", "both"), default="both")
    args = parser.parse_args()
    for title in (("jk2", "jk3") if args.title == "both" else (args.title,)):
        run(args.q4.resolve(strict=True), title)
