# Copyright (C) 2026 JKX
"""Exercise the Jedi components together in the native retained runtime."""
import argparse
import json
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools/jkx/ui"), str(ROOT / "tools/ui")]

import build_retained_screens as ui
from gauge import force_gauge
from jkx_ui_labels import front_button
from panels import artwork, panel
from ticks import loading_bar, loading_stage


def sample(variant):
    doc = ui.Document("classic-" + variant)
    doc.state["progress"] = {"type": "number", "initial": .46}
    doc.events["activate"] = [{"op": "setState", "values": {"progress": 1}}]
    progress = {"state": "progress"}
    button = front_button(doc, variant)
    slot = artwork("slot", variant[:3] + "/controls/menu_buttonback", (-10, 0, 170, 35), (0, .25, 1, .75))
    window = panel("window", (100, 300, 140, 35), ui.solid([0, 0, 0, .5]), border=(1, 1, 1, 1),
                   children=[slot], clip=True)
    return doc.build(ui.group("root", ui.FULL, [
        window, button, loading_bar(doc, "bar", loading_stage(progress), variant),
        force_gauge(doc, "force", variant, progress),
    ]))


def exercise_loads(benchmark):
    # Drive the actual documents through a restart as well as a load.
    # An interior value in each tick avoids rounding on serialized boundaries.
    stages = [0, *((n + .5) / 9 for n in range(1, 9)), 1, 0]
    for owner in ("outcast", "academy", "arena"):
        path = ROOT / "content/jkx/guis/menu" / f"{owner}_loading.rui"
        for previous, current in zip(stages, stages[1:]):
            result = subprocess.run([benchmark, "--state", path.name, "map_loading", str(previous),
                                     str(current), "6"], cwd=path.parent, check=True, stdout=subprocess.PIPE, text=True)
            metrics = json.loads(result.stdout)
            if metrics["frames"] != 6 or not metrics["draw_calls_p50"]:
                raise RuntimeError(f"No loading panel for {owner} at {previous} -> {current}")
        print(f"{owner} loading panel rendered all nine steps and reset")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--benchmark", type=Path, default=ROOT / "builddir" /
                        ("openq4-retained-ui-benchmark" + (".exe" if sys.platform == "win32" else "")))
    args = parser.parse_args()
    exercise_loads(args.benchmark.resolve())
    (ROOT / ".tmp").mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=ROOT / ".tmp") as work:
        for variant in ("jk2sp", "jk2mp", "jk3sp", "jk3mp"):
            file = Path(work) / (variant + ".rui")
            file.write_text(json.dumps(sample(variant)), encoding="utf8")
            for width in (960, 1280):
                subprocess.run([args.benchmark.resolve(), "--screen", file.name, "6", str(width),
                                         "720", "activate"], cwd=work, check=True)


if __name__ == "__main__":
    main()
