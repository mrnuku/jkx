"""Stage native Academy vehicle declarations and skin batches without touching campaign maps."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
import re

from convert_yavin import (CONVERT, PROFILE, ROOT, RUNTIME, campaign_assets, native_campaign_batch, native_run,
                           promote_scene, publish_campaign, read_jobs, require_file)


def collect_mesh(game, installed, keys, mesh, stem, title):
    require_file(mesh)
    for folder, pattern in ((f"models/{title}", stem + ".*"), (f"models/{title}", stem + "_*.md5mesh"),
                            (f"textures/{title}", stem + "_skin_*"), (f"materials/{title}", stem + "_skin_*"),
                            ("def", f"{title}_sight_{stem}.def")):
        for path in (game / folder).glob(pattern):
            for file in (path.rglob("*") if path.is_dir() else [path]):
                if file.is_file():
                    keys.add(file.relative_to(game).as_posix())
    library = mesh.with_suffix(".q3anims").read_text().strip().strip('"')
    if not re.fullmatch(rf"models/{title}/anims/\w+/clips", library):
        raise ValueError(library)
    if (installed / library).exists():
        require_file(installed / library)
    else:
        require_file(game / library)
        keys.update(f.relative_to(game).as_posix() for f in (game / library).parent.iterdir() if f.is_file())


def stage(base, run, outcast=False):
    receipt = ROOT / ".tmp/jkx" / ("walker-assets.json" if outcast else "vehicle-assets.json")
    game = PROFILE / "jkx"
    installed = RUNTIME / "jkx"

    def walker_model():
        command = ["+jkxQ3Convert", "walker-model", str(base), "+quit"]
        return native_campaign_batch(run, "walker-model", command, "jkxQ3Convert: campaign output def/jk2_walker.def")

    def outcast_mesh():
        stem = "legacy_atst_default"
        mesh = game / f"models/jk2/{stem}.md5mesh"
        run(stem, ["+jkxQ3Convert", "skeletal-skin", str(base), "models/players/atst/model.glm",
                   "models/players/atst/atst.gla", "models/players/atst/model_default.skin", stem,
                   "actor-fill", "+quit"])
        keys = set()
        collect_mesh(game, installed, keys, mesh, stem, "jk2")
        keys.update(walker_model())
        return sorted(keys)

    if receipt.exists():
        previous = json.loads(receipt.read_text())
        for key, digest in previous.items():
            if sha256((installed / key).read_bytes()).hexdigest() != digest:
                raise ValueError(f"Modified vehicle output {key}")
        if outcast:
            keys = outcast_mesh()
        else:
            outputs = campaign_assets(base, run, "vehicles")
            if sorted(outputs) != ["def/jk3_vehicle_data.def", "jobs/vehicles.txt"]:
                raise ValueError(outputs)
            (game / "jobs/vehicles.txt").replace(ROOT / ".tmp/jkx/vehicle-import.txt")
            keys = ["def/jk3_vehicle_data.def", *campaign_assets(base, run, "vehicle-models")]
        for key in keys:
            dest = installed / key
            if (dest.exists() and key not in previous) or dest.resolve() != dest:
                raise FileExistsError(dest)
        promote_scene(game, installed, keys, previous, receipt)
        print("Verified", len(previous), "installed files")
        return
    if outcast:
        keys = outcast_mesh()
    else:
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
            collect_mesh(game, installed, keys, mesh, stem, "jk3")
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
    print(1 if outcast else len(jobs), "vehicle meshes,", len(keys), "files")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    title = parser.add_mutually_exclusive_group(required=True)
    title.add_argument("--academy", type=Path)
    title.add_argument("--outcast", type=Path)
    args = parser.parse_args()

    def run(label, command):
        (PROFILE / f"{label}-process.log").unlink(missing_ok=True)
        (PROFILE / f"jkx/logs/{label}.log").unlink(missing_ok=True)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, args.q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label, command, 600, visible=True)
        if re.search(r"ERROR:|WARNING: .*jkxQ3Convert:", log, re.I):
            raise RuntimeError(f"Check {label} diagnostics")
        return log

    base = (args.academy or args.outcast).resolve(strict=True)
    stage(base, run, bool(args.outcast))
    if args.academy:
        publish_campaign(base, run, "vehicle-actors", "vehicle-actors.json")
        publish_campaign(base, run, "vehicle-hud", "vehicle-hud.json")


if __name__ == "__main__":
    main()
