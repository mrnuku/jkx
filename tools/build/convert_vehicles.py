"""Stage native Academy vehicle declarations and skin batches without touching campaign maps."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
import re

from convert_yavin import (CONVERT, PROFILE, ROOT, RUNTIME, campaign_assets, native_run,
                           promote_scene, read_jobs, require_file)


def stage(base, run):
    receipt = ROOT / ".tmp/jkx/vehicle-assets.json"
    game = PROFILE / "jkx"
    installed = RUNTIME / "jkx"
    if receipt.exists():
        previous = json.loads(receipt.read_text())
        for key, digest in previous.items():
            if sha256((installed / key).read_bytes()).hexdigest() != digest:
                raise ValueError(f"Modified vehicle output {key}")
        print("Verified", len(previous), "installed files")
        return
    plan, = campaign_assets(base, run, "vehicle-plan")
    keys = set()
    jobs = read_jobs(game / plan, {"skeletal-skin"})
    for job in jobs:
        stem = job[4]
        if not re.fullmatch(r"vehicle_\w+", stem):
            raise ValueError(stem)
        mesh = game / f"models/jk3/{stem}.md5mesh"
        if not mesh.exists():
            run(stem, CONVERT + [job[0], str(base), *job[1:], "+quit"])
        require_file(mesh)
        for folder, pattern in (("models/jk3", stem + ".*"), ("models/jk3", stem + "_*.md5mesh"),
                                ("textures/jk3", stem + "_skin_*"), ("materials/jk3", stem + "_skin_*"),
                                ("def", f"jk3_sight_{stem}.def")):
            for path in (game / folder).glob(pattern):
                for file in (path.rglob("*") if path.is_dir() else [path]):
                    if file.is_file():
                        keys.add(file.relative_to(game).as_posix())
        library = mesh.with_suffix(".q3anims").read_text().strip().strip('"')
        if not re.fullmatch(r"models/jk3/anims/\w+/clips", library):
            raise ValueError(library)
        if (installed / library).exists():
            require_file(installed / library)
        else:
            require_file(game / library)
            keys.update(f.relative_to(game).as_posix() for f in (game / library).parent.iterdir() if f.is_file())
    for task in ("vehicle-models", "vehicles"):
        for key in campaign_assets(base, run, task):
            if key.startswith("jobs/"):
                (game / key).replace(ROOT / ".tmp/jkx/vehicle-import.txt")
            else:
                keys.add(key)
    for key in keys:
        dest = installed / key
        if dest.exists() or dest.resolve() != dest:
            raise FileExistsError(dest)
    promote_scene(game, installed, sorted(keys), {}, receipt)
    print(len(jobs), "vehicle meshes,", len(keys), "files")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--academy", type=Path, required=True)
    args = parser.parse_args()

    def run(label, command):
        (PROFILE / f"{label}-process.log").unlink(missing_ok=True)
        (PROFILE / f"jkx/logs/{label}.log").unlink(missing_ok=True)
        log = native_run(RUNTIME / "openQ4-client_x64.exe", RUNTIME, args.q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label, command, 600, visible=True)
        if re.search(r"ERROR:|WARNING: .*jkxQ3Convert:", log, re.I):
            raise RuntimeError(f"Check {label} diagnostics")
        return log

    stage(args.academy.resolve(strict=True), run)


if __name__ == "__main__":
    main()
