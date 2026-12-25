"""Verify successive commands in one isolated native JKX converter worker."""
import argparse
from io import BytesIO
from pathlib import Path
import shutil
import sys
import tempfile
import wave
import zipfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from inventory_jkx_pk3 import CLIENT, RUNTIME, SCRATCH, native_run, resolved_root


def fixture(base, sample):
    base.mkdir()
    stream = BytesIO()
    with wave.open(stream, "wb") as audio:
        audio.setparams((1, 2, 22050, 0, "NONE", ""))
        audio.writeframes(sample.to_bytes(2, "little") * 256)
    with zipfile.ZipFile(base / "assets0.pk3", "w") as archive:
        archive.writestr("sound/context.wav", stream.getvalue())
    return stream.getvalue()


def check(q4):
    with tempfile.TemporaryDirectory(prefix="context-", dir=resolved_root(SCRATCH)) as tmp:
        profile = Path(tmp)
        cache = profile / "cache"
        cache.mkdir()
        jk2 = profile / "outcast"
        jk3 = profile / "academy"
        outcast = fixture(jk2, 42)
        academy = fixture(jk3, 84)
        # A failed export in an explicit namespace must leave the following
        # unqualified command at its original Outcast defaults.
        commands = [
            "+set", "jkx_worker", "1",
            "+jkxQ3Convert", "--title", "jk3", "sound", str(jk3), "sound/context.wav", "probe",
            "+jkxQ3Convert", "--title", "jk3", "--namespace", "jkx", "sound", str(jk3), "sound/context.wav", "probe",
            "+jkxQ3Convert", "--title", "jk3", "sound", str(jk3), "sound/absent.wav", "missing",
            "+jkxQ3Convert", "sound", str(jk2), "sound/context.wav", "probe",
        ]
        try:
            log = native_run(CLIENT, RUNTIME, q4, profile, cache, "context", commands, 120, render_api="vulkan")
        finally:
            logs = SCRATCH.parents[1] / "converter-context"
            logs.mkdir(exist_ok=True)
            for path in (profile / "context-process.log", profile / "jkx/logs/context.log"):
                if path.is_file():
                    shutil.copyfile(path, logs / f"{profile.name}-{path.name}")
        if "cannot find retail sound 'sound/absent.wav'" not in log or "extra commands were ignored" in log:
            raise RuntimeError("The expected failed lookup did not run in the command sequence")
        directory = profile / "jkx/sound"
        actual = {p.relative_to(directory).as_posix(): p.read_bytes() for p in directory.rglob("*") if p.is_file()}
        expected = {"jk2/probe.wav": outcast, "jk3/probe.wav": academy, "jkx/probe.wav": academy}
        if actual != expected:
            raise RuntimeError(f"Incorrect outputs or leaked command state in {sorted(actual)}")
        print("Native converter context and failure recovery passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    check(parser.parse_args().q4.resolve(strict=True))
