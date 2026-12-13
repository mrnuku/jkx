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


def link(base, run):
    # Reconstitute the actual translator inputs beside the already-linked
    # installed unit. VFS precedence must never append the callbacks twice.
    key = "maps/jk3/yavin1.script"
    reference = (STAGED / key).read_text(encoding="ascii")
    names = re.findall(r"^void icarus_(yavin1_jedi_stud_\w+)\( entity owner \)", reference, re.M)
    boundary = "\n#ifndef JKX_NATIVE_SIGNAL_EVENT"
    sections = reference.rsplit(boundary, len(names))
    assert len(names) == 4 and len(sections) == 5
    inputs = {key: sections[0]}
    for name, body in zip(names, sections[1:], strict=True):
        inputs[f"script/jk3/{name}.script"] = boundary[1:] + body.removesuffix("\nvoid main() {}\n")
    with ExitStack() as cleanup:
        for relative, text in inputs.items():
            path = GAME / relative
            if path.resolve() != path:
                raise ValueError(path)
            path.parent.mkdir(parents=True, exist_ok=True)
            with path.open("x", encoding="ascii", newline="\n") as stream:
                cleanup.callback(path.unlink)
                stream.write(text)
        result, = campaign_assets(base, run, "link", "yavin1", *names)
        cleanup.callback((GAME / result).unlink)
        assert (GAME / result).read_text(encoding="ascii") == reference
    print("Yavin script and four actor callbacks match")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--academy", type=Path, required=True)
    args = parser.parse_args()
    base = args.academy.resolve(strict=True)

    def run(label, command):
        label = "check-" + label
        (PROFILE / f"{label}-process.log").unlink(missing_ok=True)
        return native_run(RUNTIME / "openQ4-client_x64.exe", RUNTIME, args.q4.resolve(strict=True),
                          PROFILE, ROOT / ".tmp/jkx/runtime-cache", label,
                          ["+set", "s_noSound", "1", *command], 300, visible=True)

    link(base, run)
    exercise(base, run)


if __name__ == "__main__":
    main()
