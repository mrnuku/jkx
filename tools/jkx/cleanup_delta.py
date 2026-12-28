# Copyright (C) 2026 JKX
"""Trace CL0 file and decision identities through the current schema 6 register."""
from collections import Counter, defaultdict
import json
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

from clangd_rslvr.sourcemap.workspace import Workspace

from sourcemap_cleanup import intake, JKX, ROOT, store

BASE = "cb3a3c446a"
# Explicit changes to the decision inside a stable block. Ordinals can shift.
REPLACEMENTS = {
    "DuelDisconnectJK3MP": "DuelDisconnectMP",
    "DuelLoserJK3MP": "DuelLoserMP",
    "rvDuelGameState::AdjustTournamentScoresJK3": "rvDuelGameState::AdjustTournamentScores",
    "GripAbsorbed": "GripAbsorbedJK3MP",
    "FindItemForPowerupMP": "FindItemByTagMP",
    "ItemIndexByTagMP": "FindItemByTagMP",
    "jkxMultiplayerPlayer::ArenaItemSlot": "jkx::FindItemMP",
    "CanSetUseProperty": "ScriptReceiver",
    "SaberTargetMP": "jkxSaberMoveController::SaberTargetMP",
    "saberMenu_t::Select": "Select",
    "jkx::characterMenuJK3MP_t::SelectSpecies": "jkx::characterMenuJK3_t::SelectSpecies",
    "CharacterInputJK3MP": "CharacterInputJK3",
    "CharacterListJK3MP": "CharacterListJK3",
    "CharacterListPaintJK3MP": "CharacterListPaintJK3",
    "RememberPreviewJK3MP": "RememberPreviewJK3",
    "ReturnCharacterJK3MP": "ReturnCharacterJK3",
    "jkx::ClearCharacterPreviewJK3MP": "jkx::ClearCharacterPreviewJK3",
    "jkx::DrawCharacterPreviewJK3MP": "jkx::DrawCharacterPreviewJK3",
    "HudModelDistanceMP": "HudModelDistance",
    "HudModelLightMP": "HudModelLight",
    "AddHudLightMP": "AddHudLight",
}


def git(*args):
    return subprocess.check_output(["git", *args], cwd=ROOT)


def baseline():
    pin = git("rev-parse", BASE + ":tools/jkx/sourcemap-db").decode().strip()
    src = ROOT / "tools/jkx/sourcemap-db"

    def blob(name):
        return git("-C", str(src), "show", pin + ":" + name)

    # Read the original checkpoint in isolation. Keep the active server and
    # journal intact. Workspace verifies every partition against the pinned sum.
    with tempfile.TemporaryDirectory(dir=ROOT / ".tmp") as tmp:
        path = Path(tmp)
        manifest = blob("schema6.json")
        (path / "schema6.json").write_bytes(manifest)
        current = json.loads((src / "schema6.json").read_bytes())["files"]
        for name, sha in json.loads(manifest)["files"].items():
            if Path(name).name != name or not name.endswith(".sql"):
                raise ValueError(name)
            if current.get(name) == sha and (src / name).is_file():
                try:
                    (path / name).hardlink_to(src / name)
                except OSError:
                    shutil.copyfile(src / name, path / name)
            else:
                (path / name).write_bytes(blob(name))
        server = Workspace(path, path / "journal")
        try:
            ids = server.request(dict(operation="list"))["result"]
            paths = set(git("ls-tree", "-r", "--name-only", BASE, "--", JKX).decode().splitlines())
            report = intake(dict(responsibilities=store._rows(server, server.revision, ids, False)), paths)
            return dict(report, pin=pin, revision=BASE)
        finally:
            server.close()


def symbol(target):
    return target["symbol"].split(":", 1)[1]


def resolve(previous, target, candidates):
    name = symbol(target)
    same = [(i, t) for i, t, r in candidates if symbol(t) == name and r["kind"] == previous["kind"]]
    identical = [(i, t) for i, t, r in candidates if (i, t) in same and r["fingerprint"] == previous["fingerprint"]]
    # Do not silently pair nested statements or ambiguous overloads by line.
    if identical:
        local = [i for i, t in identical if t["symbol"] == target["symbol"]]
        return local or [i for i, t in identical]
    if previous["kind"] not in {"Function", "CXXMethod", "CXXConstructor"}:
        return []
    if same:
        return [i for i, t in same if t["symbol"] == target["symbol"]] or [i for i, t in same]
    replacement = REPLACEMENTS.get(name)
    if target["block"] == "npc.route-danger.sp.n2" and name == "UpdateCampaignRoutes":
        replacement = "DecayRouteAlertsJK3"
    return [i for i, t, _ in candidates if symbol(t) == replacement]


def compare(before, after):
    by_block = defaultdict(list)
    for i, row in enumerate(after["ranges"]):
        for target in row["decisions"]:
            by_block[target["block"]].append((i, target, row))
    transitions = defaultdict(Counter)
    linked = set()
    traces = []
    errors = []
    for previous in before["ranges"]:
        destinations = set()
        for target in previous["decisions"]:
            matches = set(resolve(previous, target, by_block[target["block"]]))
            if len(matches) != 1:
                errors.append([target["symbol"], target["block"], sorted(matches)])
            destinations.update(matches)
        linked.update(destinations)
        states = {after["ranges"][i]["placement"] for i in destinations}
        transitions[previous["placement"]]["+".join(sorted(states)) or "missing"] += 1
        traces.append(dict(original=previous, current=sorted(destinations)))
    return dict(transitions=transitions, unresolved=errors, traces=traces,
                added=sorted(set(range(len(after["ranges"]))) - linked), ranges=after["ranges"])


def reconcile(before):
    files = set(git("ls-files", "--", JKX).decode().splitlines())
    after = intake(store.load(project=store.live_row), files)
    report = compare(before, after)
    review = (ROOT / "docs/dev/jkx-cleanup-review.md").read_text(encoding="utf8").split("## CL2")[0]
    links = re.findall(r"^\| \[([^]]+)\]\(\.\./\.\./(src/game/jkx/[^)]+)\)", review, re.M)
    if sorted(JKX + name for name, _ in links) != sorted(before["unmapped"]):
        raise ValueError("CL1 ledger differs from original unmapped queue")
    destinations = {path for _, path in links}
    if missing := destinations - files:
        raise ValueError(f"Stale CL1 destinations {sorted(missing)}")
    report.update(baseline=before["pin"], head=git("rev-parse", "HEAD").decode().strip(),
                  intake=before["counts"], current=after["counts"],
                  now_bound=sorted(destinations - set(after["unmapped"])),
                  new_unbound=sorted(set(after["unmapped"]) - destinations))
    output = ROOT / ".tmp/sourcemap/cleanup-delta.json"
    output.parent.mkdir(exist_ok=True, parents=True)
    output.write_text(json.dumps(report, indent=2) + "\n", encoding="utf8")
    print(dict(report["transitions"]), len(report["added"]), "additional ranges")
    print("Newly bound", report["now_bound"], "new unbound", report["new_unbound"])
    if report["unresolved"] or after["missing"]:
        raise ValueError((report["unresolved"][:10], after["missing"]))


if __name__ == "__main__":
    reconcile(baseline())
