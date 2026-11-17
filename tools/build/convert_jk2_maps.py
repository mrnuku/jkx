"""Export and compile the installed Jedi Outcast BSP inventory without loading a map."""
from __future__ import annotations

import argparse
from collections import Counter
import json
import os
from pathlib import Path
import re
import subprocess
from zipfile import ZipFile

from convert_kejim_campaign import (
    MAX_BSP, PROC_AREA_COUNT, ROOT, SCENE_RECEIPT, native_run, require_file,
    resolved_root, sha256_file, verify_empty_slots,
)

MEMBER = re.compile(r"maps/([a-z0-9_]+)\.bsp")
MAPS = Path("jkx/maps/q3convert")
MULTIPLAYER_PREFIXES = ("ffa_", "duel_", "ctf_")
BATCH_END = "JKX_OFFLINE_MAP_END"
WARNING = re.compile(r"(?i)warning:.*jkxQ3Convert:|\berror:|\bfatal:|\bleaked\b|exceeds|unsupported")
PROC_WORLD_AREA = re.compile(r'^model\s*\{\s*/\* name = \*/\s*"_area(\d+)"')
COMPILED_ONE_AREA = re.compile(r"(?m)^\s*1 areas[ \t]*$")


def inventory(retail: Path) -> dict[str, dict]:
    archives = sorted(retail.glob("*.pk3"), key=lambda path: path.name.casefold())
    if not 1 <= len(archives) <= 32 or len({p.name.casefold() for p in archives}) != len(archives):
        raise ValueError("Expected 1–32 distinct retail PK3s")
    maps = {}
    for path in archives:
        require_file(path)
        with ZipFile(path) as archive:
            seen = set()
            for info in archive.infolist():
                name = info.filename.casefold()
                if not name.startswith("maps/") or not name.endswith(".bsp"):
                    continue
                match = MEMBER.fullmatch(name)
                if match is None or name in seen or not 0 < info.file_size <= MAX_BSP:
                    raise ValueError(f"Unexpected, ambiguous or oversized BSP: {path.name}/{info.filename}")
                seen.add(name)
                stem = match[1]
                mode = "multiplayer" if stem.startswith(MULTIPLAYER_PREFIXES) else "standalone" if stem == "pit" else "campaign"
                maps[stem] = {"archive": path.name, "member": info.filename, "bytes": info.file_size,
                              "kind": mode, "stem": "jk2_" + stem}
    return dict(sorted(maps.items()))


def extract(retail: Path, inputs: Path, entries: list[tuple[str, dict]]) -> None:
    for name, entry in entries:
        output = inputs / (entry["stem"] + ".bsp")
        with ZipFile(retail / entry["archive"]) as archive, archive.open(entry["member"]) as source:
            with output.open("xb") as target:
                size = 0
                for block in iter(lambda: source.read(256 * 1024), b""):
                    size += len(block)
                    if size > entry["bytes"]:
                        raise ValueError(f"Expanded BSP exceeds the archive size: {name}")
                    target.write(block)
        if size != entry["bytes"]:
            raise ValueError(f"Truncated BSP: {name}")
        entry["sourceSha256"] = sha256_file(output)


def cfg_path(path: Path) -> str:
    value = path.as_posix()
    if any(char in value for char in '"\r\n;'):
        raise ValueError(f"Cannot quote native command path: {path}")
    return f'"{value}"'


def publish_report(profile: Path, report: dict) -> None:
    pending = profile / "map-conversion.pending.json"
    pending.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    pending.replace(profile / "map-conversion.json")
    lines = ["# Jedi Outcast offline map results", "",
             "Gameplay qualification is unperformed.", "",
             "| Map | Source category | Export | Compile | Diagnostic |",
             "|---|---|---|---|---|"]
    for name, entry in report["maps"].items():
        export = entry.get("export", {})
        compiled = entry.get("compile", {})
        status = compiled.get("status", "unperformed")
        if status == "compiled":
            status += f' ({compiled["areas"]} areas)'
        failure = export if export.get("status") == "failed" else compiled
        details = failure.get("diagnostics", [])
        detail = details[0] if details else failure.get("reason", "")
        if compiled.get("retryProfile") and not detail:
            detail = "Compiled in a focused retry"
        detail = detail.replace("|", "\\|")
        log = failure.get("log")
        if log and detail:
            detail += f" [log]({log})"
        lines.append(f'| {name} | {entry["kind"]} | {export.get("status", "pending")} | {status} | {detail} |')
    pending = profile / "map-conversion.pending.md"
    pending.write_text("\n".join(lines) + "\n", encoding="utf-8")
    pending.replace(profile / "map-conversion.md")


def run_batch(run, profile: Path, label: str, commands: list[tuple[str, str]]) -> dict[str, tuple[bool, str]]:
    cfg = profile / "jkx/configs" / (label + ".cfg")
    cfg.parent.mkdir(parents=True, exist_ok=True)
    with cfg.open("x", encoding="utf-8") as stream:
        for name, command in commands:
            stream.write(f"echo JKX_OFFLINE_MAP_BEGIN {name}\n{command}\necho {BATCH_END} {name}\n")
    try:
        log = run(label, ["+set", "ui_retained", "0", "+exec", f"configs/{cfg.name}"])
    except (OSError, RuntimeError, ValueError, subprocess.SubprocessError) as error:
        # A failed batch cannot certify filesystem isolation. Preserve receipts for diagnosis.
        return {name: (False, f"Unverified native batch: {type(error).__name__}") for name, _ in commands}
    finally:
        cfg.unlink()
    return map_receipts(log, (name for name, _ in commands))


def map_receipts(log: str, names) -> dict[str, tuple[bool, str]]:
    results = {}
    for name in names:
        start = re.search(rf"(?m)^JKX_OFFLINE_MAP_BEGIN {re.escape(name)}[ \t]*\r?$", log)
        if start is None:
            results[name] = False, "No native begin receipt"
            continue
        end = re.search(rf"(?m)^{BATCH_END} {re.escape(name)}[ \t]*\r?$", log[start.end():])
        if end is None:
            results[name] = False, "No native end receipt\n" + log[start.end():]
            continue
        results[name] = True, log[start.end():start.end() + end.start()]
    return results


def diagnostics(log: str) -> list[str]:
    lines = [re.sub(r"\^[0-9]", "", line.strip()) for line in log.splitlines() if WARNING.search(line)]
    return list(dict.fromkeys(lines))[:12] or log.strip().splitlines()[-4:]


def validate_export(profile: Path, entry: dict, completed: bool, log: str) -> dict:
    stem = profile / MAPS / entry["stem"]
    try:
        if not completed or SCENE_RECEIPT not in log:
            raise ValueError("Native scene receipt missing")
        for suffix in (".map", ".entities.json"):
            require_file(stem.with_suffix(suffix))
        evidence = json.loads(stem.with_suffix(".entities.json").read_text(encoding="utf-8"))
        if evidence.get("sourceBspSha256") != entry["sourceSha256"]:
            raise ValueError("Source hash mismatch")
        classes = Counter(dict(entity["pairs"]).get("classname", "").casefold() for entity in evidence["entities"])
        return {"status": "exported", "mapSha256": sha256_file(stem.with_suffix(".map")),
                "sourceEntities": len(evidence["entities"]), "sourceClasses": dict(sorted(classes.items()))}
    except (OSError, ValueError, KeyError) as error:
        return {"status": "failed", "reason": str(error), "diagnostics": diagnostics(log)}


def validate_compile(profile: Path, entry: dict, completed: bool, log: str) -> dict:
    stem = profile / MAPS / entry["stem"]
    try:
        plain_log = re.sub(r"\^[0-9]", "", log)
        if (not completed or "dmap output root: fs_savepath" not in log
                or re.search(r"(?im)\*{3,}\s+leaked|^[ \t]*(?:ERROR|FATAL):", plain_log)):
            raise ValueError("Native compile did not complete cleanly")
        if stem.with_suffix(".lin").exists():
            raise ValueError("Native compile produced a leak trace")
        for suffix in (".proc", ".cm"):
            require_file(stem.with_suffix(suffix))
        single_area = COMPILED_ONE_AREA.search(plain_log)
        with stem.with_suffix(".proc").open(encoding="utf-8") as stream:
            areas = None
            previous = ""
            for line in stream:
                # dmap omits the portal and node sections for a single area.
                if single_area and line.startswith("model"):
                    area_model = PROC_WORLD_AREA.match(line)
                    if area_model and int(area_model[1]) == 0:
                        areas = 1
                        break
                if line.startswith("interAreaPortals") or previous.startswith("interAreaPortals"):
                    portal_count = PROC_AREA_COUNT.search(previous + line)
                    if portal_count:
                        areas = int(portal_count[1])
                        break
                previous = line
        if not areas:
            raise ValueError("Native PROC lacks render areas")
        return {"status": "compiled", "areas": areas,
                "procSha256": sha256_file(stem.with_suffix(".proc")),
                "cmSha256": sha256_file(stem.with_suffix(".cm"))}
    except (OSError, ValueError) as error:
        return {"status": "failed", "reason": str(error), "diagnostics": diagnostics(log)}


def batches(entries, size):
    for start in range(0, len(entries), size):
        yield entries[start:start + size]


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--retail-base", type=Path, required=True)
    parser.add_argument("--q4-basepath", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--phase", choices=("export", "compile", "all"), default="all")
    parser.add_argument("--map", action="append", default=[], help="limit export to a named retail map (repeatable)")
    parser.add_argument("--retry-failed", action="store_true", help="resume pending exports and retry failures")
    parser.add_argument("--batch-size", type=int, choices=range(1, 9), default=5)
    parser.add_argument("--timeout", type=int, default=1200, help="seconds per native batch")
    args = parser.parse_args()
    if args.timeout < 1:
        parser.error("timeout must be positive")
    if args.retry_failed and args.phase == "compile":
        parser.error("--retry-failed requires the export phase")
    if args.map and args.phase == "compile":
        parser.error("--map requires the export phase")
    scratch = resolved_root(ROOT / ".tmp")
    profile = resolved_root(args.output.parent) / args.output.name
    retail = resolved_root(args.retail_base)
    q4 = resolved_root(args.q4_basepath)
    runtime = resolved_root(ROOT / "builddir")
    if profile == scratch or not profile.is_relative_to(scratch) or any(
            profile.is_relative_to(root) or root.is_relative_to(profile) for root in (runtime, retail, q4)):
        raise ValueError("Output must be an isolated workspace scratch directory")
    cache = scratch / "jkx/runtime-cache"
    cache.mkdir(parents=True, exist_ok=True)
    cache = resolved_root(cache)
    client = runtime / ("openQ4-client_x64.exe" if os.name == "nt" else "openQ4-client_x64")
    require_file(client)
    require_file(q4 / "q4base/pak001.pk4")
    client_hash = sha256_file(client)

    def run(label, commands):
        if sha256_file(client) != client_hash:
            raise RuntimeError("Client changed during offline conversion")
        return native_run(client, runtime, q4, profile, cache, label, commands, args.timeout)

    if args.phase in ("all", "export"):
        current = inventory(retail)
        if not current:
            raise ValueError("Retail archive inventory contains no maps")
        if args.map:
            missing = sorted(set(args.map) - current.keys())
            if missing:
                parser.error("unknown retail maps: " + ", ".join(missing))
            current = {name: current[name] for name in sorted(set(args.map))}
        if args.retry_failed:
            resolved_root(profile)
            report = json.loads((profile / "map-conversion.json").read_text(encoding="utf-8"))
            entries = report["maps"]
            if set(entries) != set(current) or any(
                    entries[name].get(key) != value
                    for name, fields in current.items() for key, value in fields.items()):
                raise ValueError("Retail archive inventory changed since the first conversion")
            candidates = [(name, entry) for name, entry in entries.items()
                          if entry.get("export", {}).get("status") != "exported"]
            candidates.sort(key=lambda candidate: "export" in candidate[1])
            retry = report.get("exportRetryCount", 0) + 1
            report["exportRetryCount"] = retry
            label_prefix = f"export-retry-{retry:02d}-{client_hash[:12]}"
        else:
            profile.mkdir()
            entries = current
            report = {"schemaVersion": 1, "title": "jk2", "exportEngineSha256": client_hash,
                      "options": {"export": "scene inline-world", "compile": "dmap savePath shadowOpt 1 noAAS"},
                      "gameplay": "unperformed", "maps": entries}
            candidates = list(entries.items())
            label_prefix = "export"
        inputs = profile / "input"
        inputs.mkdir(exist_ok=args.retry_failed)
        resolved_root(inputs)
        publish_report(profile, report)
        for index, batch in enumerate(batches(candidates, args.batch_size), 1):
            old_hashes = {name: entry.get("sourceSha256") for name, entry in batch}
            extract(retail, inputs, batch)
            for name, entry in batch:
                if old_hashes[name] is not None and old_hashes[name] != entry["sourceSha256"]:
                    raise ValueError(f"Retail BSP changed since the first conversion: {name}")
                for root in (runtime, q4, profile):
                    verify_empty_slots(root, entry["stem"])
            commands = [(name, f'jkxQ3Convert scene {cfg_path(inputs / (entry["stem"] + ".bsp"))} '
                               f'0 {entry["stem"]} {cfg_path(retail)} "inline-world"') for name, entry in batch]
            label = f"{label_prefix}-{index:02d}"
            results = run_batch(run, profile, label, commands)
            for name, entry in batch:
                if "export" in entry:
                    entry.setdefault("priorExports", []).append(entry["export"])
                    entry.pop("compile", None)
                entry["export"] = validate_export(profile, entry, *results[name])
                entry["export"]["engineSha256"] = client_hash
                entry["export"]["log"] = f"jkx/logs/{label}.log"
                print(f'{name}: {entry["export"]["status"]}', flush=True)
                (inputs / (entry["stem"] + ".bsp")).unlink()
            publish_report(profile, report)
        inputs.rmdir()
    else:
        resolved_root(profile)
        report = json.loads((profile / "map-conversion.json").read_text(encoding="utf-8"))
        entries = report["maps"]

    if args.phase in ("all", "compile"):
        previous_engine_hash = report.get("compileEngineSha256")
        if previous_engine_hash is not None:
            for entry in entries.values():
                compiled = entry.get("compile", {})
                if compiled.get("status") in ("compiled", "failed"):
                    compiled.setdefault("engineSha256", previous_engine_hash)
                    compiled.setdefault("mapSha256", entry["export"]["mapSha256"])
        report["compileEngineSha256"] = client_hash
        candidates = [(name, entry) for name, entry in entries.items()
                      if entry.get("export", {}).get("status") == "exported" and "compile" not in entry]
        for name, entry in entries.items():
            if entry.get("export", {}).get("status") != "exported":
                entry["compile"] = {"status": "blocked by export"}
        for index, batch in enumerate(batches(candidates, args.batch_size), 1):
            for _, entry in batch:
                for root in (runtime, q4):
                    verify_empty_slots(root, entry["stem"])
                stem = profile / MAPS / entry["stem"]
                if sha256_file(stem.with_suffix(".map")) != entry["export"]["mapSha256"]:
                    raise ValueError(f"Exported map changed: {stem}")
                if any(stem.with_suffix(ext).exists() for ext in (".proc", ".cm", ".lin")):
                    raise FileExistsError(f"Compile output already exists: {stem}")
            label = f"compile-{index:02d}-{batch[0][0]}"
            commands = [(name, f'dmap savePath shadowOpt 1 noAAS "maps/q3convert/{entry["stem"]}"')
                        for name, entry in batch]
            results = run_batch(run, profile, label, commands)
            for name, entry in batch:
                entry["compile"] = validate_compile(profile, entry, *results[name])
                entry["compile"]["log"] = f"jkx/logs/{label}.log"
                entry["compile"]["engineSha256"] = client_hash
                entry["compile"]["mapSha256"] = entry["export"]["mapSha256"]
                print(f'{name}: {entry["compile"]["status"]}', flush=True)
            publish_report(profile, report)
    print("Export:", dict(Counter(entry.get("export", {}).get("status", "pending") for entry in entries.values())))
    print("Compile:", dict(Counter(entry.get("compile", {}).get("status", "unperformed") for entry in entries.values())))


if __name__ == "__main__":
    main()
