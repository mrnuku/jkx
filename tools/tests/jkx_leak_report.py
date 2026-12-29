# Copyright (C) 2026 JKX
"""Summarize every staged JKX dmap pointfile without running dmap or changing the maps."""
import argparse
import json
import math
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import jkx_leak_trace as leak

INSTALL = Path(__file__).resolve().parents[2] / ".install"
DOCUMENT = INSTALL.parent / "docs/dev/jkx-map-survey.md"
START = "<!-- jkx-leak-report:start -->"
END = "<!-- jkx-leak-report:end -->"


def inspect(lin, radius):
    points = [leak.vector(line, 3) for line in lin.read_text().splitlines() if line.strip()]
    if len(points) < 2:
        raise ValueError("Expected at least two pointfile coordinates")
    scene = lin.with_suffix(".map")
    result = leak.summary(scene, points, radius)
    if result["crossings"]:
        # dmap's SetBrushContents checks every side, even a side the pointfile
        # never touches. Keep these separate from the actual entry/exit.
        crossed = {hit["primitive"] for hit in result["crossings"]}
        result["brushSides"] = {
            str(index): [leak.face_info(faces, i) for i in range(len(faces))]
            for index, _, faces in leak.brushes(scene) if index in crossed
        }
        count = len(result["crossings"])
        noun = "crossing" if count == 1 else "crossings"
        reason = f"{count} interior {noun}. Check material coverage and compiler brush rejection."
    elif result["gap"]:
        reason = f"Unresolved. Opposing faces {result['gap']['width']:.5f} units apart. Clearance unverified."
    else:
        # A distant reference can still help orient the editor. Keep the
        # larger search separate from the narrow opposing-face test.
        radius_near = max(radius, 128)
        while True:
            segments = leak.trace(scene, points, radius_near, 1)
            closest = min((dict(hit, segment=s["segment"]) for s in segments for hit in s["hits"]),
                          key=lambda hit: hit["distance"], default=None)
            if closest or radius_near >= 1024:
                break
            radius_near = min(radius_near * 2, 1024)
        result["nearestRadius"] = radius_near
        result["nearest"] = closest
        reason = (f"Unresolved. Nearest face {closest['distance']:.5f} units away. No interior crossing."
                  if closest else f"Unresolved. No world brush face within {radius_near:g} units.")
    return dict(result, reason=reason, points=points, radius=radius)


def describe(brush, face):
    text = f"{brush['source'] or 'unknown source'}, primitive {brush['primitive']}"
    if not face:
        return text + ", endpoint inside"
    return f"{text}, side {face['side']}, line {face['line']}, `{face['material']}`"


def references(result):
    for hit in result.get("crossings", [])[:1]:
        for key in ("entry", "exit"):
            event = hit[key]
            yield f"{key} {event['segment']} " + describe(hit, event["face"])
    if gap := result.get("gap"):
        for face in gap["faces"]:
            yield f"candidate {gap['segment']} " + describe(face, face)
    if face := result.get("nearest"):
        yield f"nearby {face['segment']} " + describe(face, face)


def update_document(document, rows):
    source = document.read_text(encoding="utf-8")
    if source.count(START) != 1 or source.count(END) != 1 or source.index(END) < source.index(START):
        raise ValueError(f"Expected one marked pointfile table in {document}")
    if not rows:
        raise ValueError("No staged pointfiles. Refusing to replace the survey table.")
    table = ["| Map | Finding | Segment and worldspawn references |", "|---|---|---|", *rows]
    new = source.partition(START)[0] + START + "\n\n" + "\n".join(table) + "\n\n" + END + source.partition(END)[2]
    if source != new:
        document.write_text(new, encoding="utf-8")


def generate(install, radius=16, document=None):
    maps = install / "jkx/maps"
    output = install / "map-survey/leaks"
    lines = ["# Staged JKX pointfiles", "",
             "Read matching unedited map exports from void to seed. Segment, world primitive and side "
             "are zero-based. Map lines are one-based. Brush intersections alone cannot establish "
             "solidity or prove the cause of a leak. The table shows the first crossing per map. "
             "Follow the map links for every crossing and its coordinates.", "",
             "| Map | Finding | Segment and worldspawn references |", "|---|---|---|"]
    errors = 0
    rows = []
    for title in ("jk2", "jk3"):
        for lin in sorted((maps / title).rglob("*.lin")):
            relative = lin.relative_to(maps)
            report = relative.with_suffix(".json")
            try:
                result = inspect(lin, radius)
            except (OSError, ValueError) as exc:
                errors += 1
                result = dict(reason=f"Unresolved. {getattr(exc, 'strerror', None) or exc}")
            result["pointfile"] = relative.as_posix()
            destination = output / report
            destination.parent.mkdir(parents=True, exist_ok=True)
            destination.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
            label = relative.with_suffix("").as_posix()
            refs = "<br>".join(references(result)) or "-"
            lines.append(f"| [`{label}`]({report.as_posix()}) | {result['reason']} | {refs} |")
            rows.append(f"| `{label}` | {result['reason']} | {refs} |")
    if not rows:
        lines[-2:] = ["No staged pointfiles."]
        if document:
            # Missing stage data should never erase a previous survey.
            sys.path.insert(0, str(INSTALL.parent / "tools/build"))
            import jkx_catalog
            catalog = jkx_catalog.MAP_LIST.read_text(encoding="utf-8")
            for title in ("jk2", "jk3"):
                if not any((maps / title).glob("*.map")):
                    raise ValueError(f"Missing staged maps for {title}")
            jkx_catalog.check_leaks(catalog, install.parent / ".tmp/jkx/map-leaks", maps)
            rows.append("| All retail BSPs | No staged pointfiles | - |")
    output.mkdir(parents=True, exist_ok=True)
    text = "\n".join(lines) + "\n"
    (output / "README.md").write_text(text, encoding="utf-8")
    if document and not errors:
        update_document(document, rows)
    return text, errors


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--radius", type=float, default=16, help="Face search radius in map units")
    parser.add_argument("--update-docs", action="store_true", help="Refresh the marked survey table after a full run")
    args = parser.parse_args()
    if not math.isfinite(args.radius) or args.radius < 0:
        parser.error("Expected finite nonnegative radius")
    try:
        text, errors = generate(INSTALL, args.radius, DOCUMENT if args.update_docs else None)
    except (OSError, ValueError) as exc:
        parser.error(str(exc))
    print(text, end="")
    return int(bool(errors))


if __name__ == "__main__":
    sys.exit(main())
