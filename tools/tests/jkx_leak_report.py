"""Summarize every staged JKX dmap pointfile without running dmap or changing the maps."""
import argparse
import json
import math
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import jkx_leak_trace as leak

INSTALL = Path(__file__).resolve().parents[2] / ".install"


def inspect(lin, radius):
    points = [leak.vector(line, 3) for line in lin.read_text().splitlines() if line.strip()]
    if len(points) < 2:
        raise ValueError("Expected at least two pointfile coordinates")
    scene = lin.with_suffix(".map")
    result = leak.summary(scene, points, radius)
    if result["crossings"]:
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


def generate(install, radius=16):
    maps = install / "jkx/maps"
    output = install / "map-survey/leaks"
    lines = ["# Staged JKX pointfiles", "",
             "Read matching unedited map exports from void to seed. Segment, world primitive and side "
             "are zero-based. Map lines are one-based. Brush intersections alone cannot establish "
             "solidity or prove the cause of a leak. The table shows the first crossing per map. "
             "Follow the map links for every crossing and its coordinates.", "",
             "| Map | Finding | Segment and worldspawn references |", "|---|---|---|"]
    errors = 0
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
    output.mkdir(parents=True, exist_ok=True)
    text = "\n".join(lines) + "\n"
    (output / "README.md").write_text(text, encoding="utf-8")
    return text, errors


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--radius", type=float, default=16, help="Face search radius in map units")
    args = parser.parse_args()
    if not math.isfinite(args.radius) or args.radius < 0:
        parser.error("Expected finite nonnegative radius")
    text, errors = generate(INSTALL, args.radius)
    print(text, end="")
    return int(bool(errors))


if __name__ == "__main__":
    sys.exit(main())
