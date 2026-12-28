# Copyright (C) 2026 JKX
"""Verify SP checkpoint Use callbacks run before native capture on both campaigns."""
import argparse
from pathlib import Path
import re
import sys
import uuid

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import ROOT, RUNTIME, native_run


SCRIPT = """void checkpointSetup() {
    sys.println("CHECKPOINT_SETUP");
}
void checkpointUse(entity owner) {
    owner.setKey("checkpoint_use", "@STAMP@");
    sys.println("CHECKPOINT_USE " + owner.getName());
}
void checkpointVerify() {
    entity point = sys.getEntity("probe_checkpoint");
    if (!point) { return; }
    if (point.getKey("checkpoint_use") == "@STAMP@") {
        sys.println("CHECKPOINT_RESTORED @STAMP@");
    }
}
"""


def run(q4, title):
    # This existing isolated campaign profile is separate from tests that
    # already have both of the engine's rotating checkpoint slots in use.
    profile = ROOT / ".tmp/jkx/test-profiles/campaign-world-mode-fixture"
    game = profile / "jkx"
    if not game.is_dir() or game.resolve() != game:
        raise FileNotFoundError(game)
    stamps = uuid.uuid4().hex
    label = f"checkpoint_{title}_{stamps[:10]}"
    script = game / f"configs/{label}.script"
    cfg = script.with_suffix(".cfg")
    slots = [game / f"savegames/Checkpoint{i}.{suffix}" for i in range(2) for suffix in ("save", "txt", "jpg")]
    for path in (script, cfg, *slots):
        if not path.resolve().is_relative_to(game) or path.exists() or path.is_symlink():
            raise FileExistsError(path)
    # Yavin1b fires Level_Checkpoint_Start and occupies slot 0 before the probe.
    slot = 1 if title == "jk3" else 0
    commands = [
        "developer 1", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
        "com_showFPS 1", "com_showLightCount 1",
        # Release the console queue for the authored save, then allow its storage job to commit.
        *(["devmap jk3/yavin1b", "waitMsec 13500", "waitMsec 2400"] if slot else ["devmap jk2/pit", "waitMsec 1500"]),
        "god", "notarget", "spawn relay name probe_checkpoint checkpoint 1 function checkpointUse",
        f"testMission call checkpointSetup configs/{script.name}", "wait 6", "trigger probe_checkpoint",
        "waitMsec 500", "waitMsec 2400", f"loadGame Checkpoint{slot}", "wait 40", "testMission call checkpointVerify",
        "waitMsec 500", "quit",
    ]
    script.parent.mkdir(parents=True, exist_ok=True)
    created = []
    try:
        for path, data in ((script, SCRIPT.replace("@STAMP@", stamps)), (cfg, "\n".join(commands) + "\n")):
            with path.open("x", encoding="ascii") as output:
                created.append(path)
                output.write(data)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4, profile, ROOT / ".tmp/jkx/runtime-cache",
                         label, ["+exec", "configs/" + cfg.name], 240, visible=True)
    finally:
        for path in (*created, *slots):
            path.unlink(missing_ok=True)
    print(game / f"logs/{label}.log")
    if slot and "Saved 'Checkpoint0'" not in log.split("CHECKPOINT_SETUP", 1)[0]:
        raise RuntimeError("Yavin1b did not create its authored initial checkpoint")
    markers = re.findall(r"^CHECKPOINT_(?:SETUP|USE \w+|RESTORED \w+)", log, re.M)
    if markers != ["CHECKPOINT_SETUP", "CHECKPOINT_USE probe_checkpoint", f"CHECKPOINT_RESTORED {stamps}"]:
        raise RuntimeError(f"Unexpected {title} callback or restored owner state: {markers}")
    if log.count(f"Saved 'Checkpoint{slot}'") != 1:
        raise RuntimeError(f"Expected exactly one checkpoint for the {title} probe")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--title", choices=("jk2", "jk3", "both"), default="both")
    args = parser.parse_args()
    for title in (("jk2", "jk3") if args.title == "both" else (args.title,)):
        run(args.q4.resolve(strict=True), title)
