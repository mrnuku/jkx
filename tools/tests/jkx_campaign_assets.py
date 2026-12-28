# Copyright (C) 2026 JKX
"""Compare native Academy imports against an existing staged campaign without publishing."""
import argparse
from contextlib import ExitStack
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from convert_yavin import PROFILE, RUNTIME, campaign_assets, native_run, read_jobs

GAME = PROFILE / "jkx"
STAGED = RUNTIME / "jkx"


def exercise(base, run):
    tasks = ("environment", "movies", "presentation", "voice", "cast", "students",
             "jaden", "rosh_penin", "academy_reborn", "captions yavin1", "captions yavin1b",
             "cast-plan", "students-plan")
    checked = 0
    for task in tasks:
        with ExitStack() as cleanup:
            keys = campaign_assets(base, run, *task.split())
            for key in keys:
                cleanup.callback((GAME / key).unlink, missing_ok=True)
            for key in keys:
                if key.startswith("jobs/"):
                    jobs = read_jobs(GAME / key, {"sound", "skeletal-skin", "skeletal-clip"})
                    if task == "students-plan":
                        assert len(jobs) == 12
                        assert all(row[3].count("|") == 2 for row in jobs)
                    for row in jobs:
                        if row[0] == "sound":
                            path = f"sound/jk3/{row[2]}.wav"
                        elif row[0] == "skeletal-clip":
                            path = f"models/jk3/{row[3]}.md5anim"
                        else:
                            path = f"models/jk3/{row[4]}.md5mesh"
                        assert (STAGED / path).is_file(), path
                    print(task, len(jobs), "dependencies")
                    continue
                actual = (GAME / key).read_bytes()
                expected = (STAGED / key).read_bytes()
                if key.endswith(".def"):
                    actual = actual.replace(b"\r\n", b"\n")
                    expected = expected.replace(b"\r\n", b"\n")
                assert actual == expected, key
                checked += 1
    print(checked, "campaign files match")


def check_spawn_callbacks():
    scene = (STAGED / "maps/jk3/yavin1.map").read_text(encoding="utf-8")
    script = (STAGED / "maps/jk3/yavin1.script").read_text(encoding="ascii")
    names = re.findall(r'"(?:spawn_function|script_init)" "jk3::(icarus_spawn_\d+)"', scene)
    assert len(names) == 9 and len(set(names)) == 4, names
    for name in set(names):
        assert script.count(f"void {name}( entity owner )") == 1, name
    print("Nine student spawns share four native actor callbacks")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--academy", type=Path, required=True)
    args = parser.parse_args()
    base = args.academy.resolve(strict=True)

    def run(label, command):
        label = "check-" + label
        (PROFILE / f"{label}-process.log").unlink(missing_ok=True)
        return native_run(RUNTIME / "jkx.exe", RUNTIME, args.q4.resolve(strict=True),
                          PROFILE, ROOT / ".tmp/jkx/runtime-cache", label,
                          ["+set", "s_noSound", "1", *command], 300, visible=True)

    check_spawn_callbacks()
    exercise(base, run)


if __name__ == "__main__":
    main()
