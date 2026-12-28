# Copyright (C) 2026 JKX
"""Verify successive commands in one isolated native JKX converter worker."""
import argparse
from io import BytesIO
from pathlib import Path
import shutil
import sys
import tempfile
import warnings
import wave
import zipfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from inventory_jkx_pk3 import CLIENT, RUNTIME, SCRATCH, native_run, resolved_root, validate


def fixture(base, sample, name="assets0.pk3", duplicate=None):
    base.mkdir(exist_ok=True)
    stream = BytesIO()
    with wave.open(stream, "wb") as audio:
        audio.setparams((1, 2, 22050, 0, "NONE", ""))
        audio.writeframes(sample.to_bytes(2, "little") * 256)
    with zipfile.ZipFile(base / name, "w") as archive:
        archive.writestr("sound/context.wav", stream.getvalue())
        if duplicate:
            with warnings.catch_warnings():
                warnings.filterwarnings("ignore", message="Duplicate name:", category=UserWarning)
                archive.writestr(duplicate, stream.getvalue())
    return stream.getvalue()


def selection_fixture(profile):
    base = profile / "selection"
    patches = [fixture(base, 100 + i, f"assets{i}.pk3") for i in range(6)]
    fixture(base, 201, "unrelated.pk3")
    first = fixture(base, 202, "z_custom.pk3")
    second = fixture(base, 203, "a_custom.pk3")
    fixture(base, 204, "duplicate.pk3", "sound/context.wav")
    fixture(base, 205, "collision.pk3", "Sound/Context.wav")
    # A real file outside the requested root must still fail the filename check.
    fixture(profile, 206, "outside.pk3")
    gap = profile / "gap"
    fixture(gap, 301)
    last = fixture(gap, 302, "assets5.pk3")
    expected = {}
    lines = []

    def command(*args):
        # A profile-local script keeps the worker below MAX_CONSOLE_LINES.
        lines.append("jkxQ3Convert " + " ".join(f'"{arg}"' for arg in args))

    def sound(stem, data, *options, root=base, namespace="jk2"):
        command(*options, "sound", root.as_posix(), "sound/context.wav", stem)
        if data is not None:
            expected[f"{namespace}/{stem}.wav"] = data

    command("--title", "jk2", "inventory", base.as_posix())
    command("--title", "jk3", "--mod", "z_custom.pk3", "inventory", base.as_posix())
    sound("academy", patches[3], "--title", "jk3", namespace="jk3")
    sound("gap", last, "--title", "jk2", root=gap)
    sound("custom", first, "--title", "jk2", "--mod", "z_custom.pk3")
    sound("ordered", second, "--title", "jk2", "--mod", "z_custom.pk3", "--mod", "a_custom.pk3")
    sound("restored", patches[5])
    failures = (
        ("unsafe", "invalid mod archive name", "../outside.pk3"),
        ("missing_mod", "missing mod archive", "missing.pk3"),
        ("repeated", "duplicate mod archive", "z_custom.pk3", "z_custom.pk3"),
        ("duplicate", "duplicate PK3 member", "duplicate.pk3"),
        ("collision", "case-colliding PK3 member", "collision.pk3"),
    )
    for stem, _, *mods in failures:
        sound(stem, None, "--title", "jk3", *(arg for mod in mods for arg in ("--mod", mod)))
        sound(f"after_{stem}", patches[5])
    script = profile / "jkx/configs/context_selection.cfg"
    script.parent.mkdir(parents=True, exist_ok=True)
    script.write_text("\n".join(lines) + "\n", encoding="utf-8")
    return expected, [reason for _, reason, *_ in failures]


def verify_selection(profile, failures):
    log = (profile / "jkx/logs/context.log").read_text(encoding="utf-8", errors="replace")
    for reason in failures:
        if reason not in log:
            raise RuntimeError(f"Missing native rejection: {reason}")
    for title, patches in (("jk2", (0, 1, 2, 5)), ("jk3", (0, 1, 2, 3))):
        report = profile / f"jkx/reports/{title}_inventory.tsv"
        result = validate(report, title, log)
        expected = [f"assets{i}.pk3" for i in patches]
        if title == "jk3":
            expected.append("z_custom.pk3")
        rows = [line.split("\t") for line in report.read_text(encoding="utf-8").splitlines()[1:]]
        if (result["effective"] != 1 or [row[0] for row in rows] != expected
                or any(row[2] != "sound/context.wav" or row[7] != expected[-1] for row in rows)):
            raise RuntimeError(f"Incorrect {title} archive order or winner: {rows}")


def check(q4):
    with tempfile.TemporaryDirectory(prefix="context-", dir=resolved_root(SCRATCH)) as tmp:
        profile = Path(tmp)
        cache = profile / "cache"
        cache.mkdir()
        jk2 = profile / "outcast"
        jk3 = profile / "academy"
        outcast = fixture(jk2, 42)
        academy = fixture(jk3, 84)
        selection, failures = selection_fixture(profile)
        # A failed export in an explicit namespace must leave the following
        # unqualified command at its original Outcast defaults.
        commands = [
            "+set", "jkx_worker", "1",
            "+jkxQ3Convert", "--title", "jk3", "sound", str(jk3), "sound/context.wav", "probe",
            "+jkxQ3Convert", "--title", "jk3", "--namespace", "jkx", "sound", str(jk3), "sound/context.wav", "probe",
            "+jkxQ3Convert", "--title", "jk3", "sound", str(jk3), "sound/absent.wav", "missing",
            "+jkxQ3Convert", "sound", str(jk2), "sound/context.wav", "probe",
            "+exec", "configs/context_selection.cfg",
        ]
        try:
            log = native_run(CLIENT, RUNTIME, q4, profile, cache, "context", commands, 120, render_api="vulkan")
        finally:
            logs = SCRATCH.parents[1] / "converter-context"
            logs.mkdir(exist_ok=True)
            for path in (profile / "context-process.log", profile / "jkx/logs/context.log",
                         *profile.glob("jkx/reports/*_inventory.tsv")):
                if path.is_file():
                    shutil.copyfile(path, logs / f"{profile.name}-{path.name}")
        if "cannot find retail sound 'sound/absent.wav'" not in log or "extra commands were ignored" in log:
            raise RuntimeError("The expected failed lookup did not run in the command sequence")
        verify_selection(profile, failures)
        directory = profile / "jkx/sound"
        actual = {p.relative_to(directory).as_posix(): p.read_bytes() for p in directory.rglob("*") if p.is_file()}
        expected = {"jk2/probe.wav": outcast, "jk3/probe.wav": academy, "jkx/probe.wav": academy}
        expected.update(selection)
        if actual != expected:
            raise RuntimeError(f"Incorrect outputs or leaked command state in {sorted(actual)}")
        print("Native converter context and failure recovery passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    check(parser.parse_args().q4.resolve(strict=True))
