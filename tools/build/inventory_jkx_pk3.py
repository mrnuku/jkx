# Copyright (C) 2026 JKX
"""Run the native JKX PK3 inventory in isolated workers and validate its reports."""
import argparse
from collections import Counter
from datetime import datetime, timezone
import json
import os
from pathlib import Path
import re
import shutil
import tempfile

from convert_kejim_campaign import (ROOT, native_run, require_file, resolved_root,
                                    selected_game_module, sha256_file)

RUNTIME = ROOT / ".install"
CLIENT = RUNTIME / ("jkx.exe" if os.name == "nt" else "openQ4-client_x64")
SCRATCH = ROOT / ".tmp/jkx/test-profiles/converter-export"
HEADER = "archive\tordinal\tpath\tbytes\ttype\tdisposition\treason\twinner_archive\twinner_ordinal"
DISPOSITIONS = {"convert", "copy", "whitelist", "excluded", "unsupported", "overridden"}


def normalized_path(path):
    # Check the emitted archiveView_t::Normalize contract without rewriting the report.
    if len(path.encode("utf-8")) > 511 or re.search(r'[A-Z\\:<>"|?*\x00-\x1f]', path):
        return False
    for part in path.split("/"):
        if (not part or part.startswith(" ") or part.endswith((" ", ".")) or len(part.encode("utf-8")) > 255
                or re.fullmatch(r"con|prn|aux|nul|(?:com|lpt)[1-9¹²³]", part.partition(".")[0])):
            return False
    return True


def validate(report, title, log):
    receipts = re.findall(rf"jkxQ3Convert: inventory {title} entries=(\d+) effective=(\d+) overridden=(\d+)\b", log)
    if len(receipts) != 1:
        raise ValueError(f"Expected one inventory receipt for {title}, got {receipts}")
    entries = set()
    effective = {}
    overridden = []
    dispositions = Counter()
    types = Counter()
    total_bytes = effective_bytes = 0
    with report.open(encoding="utf-8") as stream:
        if stream.readline().rstrip("\n") != HEADER:
            raise ValueError(f"Unexpected inventory header in {report}")
        for line, row in enumerate(stream, 2):
            fields = row.rstrip("\n").split("\t")
            if len(fields) != 9:
                raise ValueError(f"{report}:{line}: expected nine columns")
            archive, ordinal, path, size, kind, disposition, reason, winner, index = fields
            if (not all((archive.strip(), kind.strip(), reason.strip(), winner.strip()))
                    or disposition not in DISPOSITIONS or not normalized_path(path)
                    or not all(re.fullmatch(r"[0-9]+", n) for n in (ordinal, size, index))):
                raise ValueError(f"{report}:{line}: invalid inventory record")
            source = (archive, int(ordinal))
            target = (winner, int(index))
            if source in entries:
                raise ValueError(f"{report}:{line}: duplicate entry {source}")
            entries.add(source)
            total_bytes += int(size)
            dispositions[disposition] += 1
            if disposition == "overridden":
                # The winner may be in an archive listed later in the TSV.
                overridden.append((line, path, target))
            else:
                if source != target or path in effective:
                    raise ValueError(f"{report}:{line}: conflicting winner for {path}")
                effective[path] = source
                effective_bytes += int(size)
                types[kind] += 1
    for line, path, target in overridden:
        if effective.get(path) != target:
            raise ValueError(f"{report}:{line}: invalid winner {target} for {path}")
    counts = (len(entries), len(effective), len(overridden))
    if not effective or counts != tuple(map(int, receipts[0])):
        raise ValueError(f"{report}: inventory totals {counts} disagree with receipt {receipts[0]} or are empty")
    return dict(entries=len(entries), effective=len(effective), overridden=len(overridden),
                bytes=total_bytes, effective_bytes=effective_bytes, dispositions=dispositions,
                effective_types=types, sha256=sha256_file(report))


def inventory(title, base, q4, output):
    label = f"{title}_inventory"
    command = ["+set", "jkx_worker", "1", "+jkxQ3Convert", "--title", title, "inventory", str(base)]
    with tempfile.TemporaryDirectory(prefix=f"{title}-inventory-", dir=SCRATCH) as tmp:
        profile = Path(tmp)
        cache = profile / "cache"
        cache.mkdir()
        report = profile / "jkx/reports" / f"{label}.tsv"
        engine = profile / "jkx/logs" / f"{label}.log"
        try:
            text = native_run(CLIENT, RUNTIME, q4, profile, cache, label, command, 1800, render_api="vulkan")
        finally:
            for source in (engine, profile / f"{label}-process.log", report):
                if source.is_file() and not source.is_symlink():
                    shutil.copyfile(source, output / source.name)
        if re.search(r"extra commands were ignored|(?:FATAL )?ERROR:", text, re.I):
            raise RuntimeError(f"Check conversion diagnostics in {output}")
        require_file(report)
        require_file(engine)
        # native_run combines process and engine output, which can duplicate receipts.
        result = validate(output / report.name, title, engine.read_text(encoding="utf-8", errors="replace"))
        result.update(command=command, module=sha256_file(selected_game_module(text, RUNTIME)))
        return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--outcast", type=Path, help="Outcast GameData/base")
    parser.add_argument("--academy", type=Path, help="Academy GameData/base")
    args = parser.parse_args()
    if not (args.outcast or args.academy):
        parser.error("Provide --outcast, --academy or both")
    q4 = args.q4.resolve(strict=True)
    resolved_root(SCRATCH)
    output = ROOT / ".tmp/jkx/pk3-inventory" / datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S.%fZ")
    output.mkdir(parents=True)
    print(output, flush=True)
    summary = dict(client=sha256_file(CLIENT), titles={})
    for title, base in (("jk2", args.outcast), ("jk3", args.academy)):
        if base:
            result = inventory(title, base.resolve(strict=True), q4, output)
            summary["titles"][title] = result
            (output / "summary.json").write_text(json.dumps(summary, indent=2, sort_keys=True) + "\n", encoding="utf-8")
            print(title, result["entries"], "entries,", result["effective"], "effective,",
                  result["overridden"], "overridden", flush=True)


if __name__ == "__main__":
    main()
