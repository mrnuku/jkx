"""Exercise the staged native planner. Only inspect the emitted job graph."""
import argparse
from collections import Counter
import csv
from datetime import datetime, timezone
from pathlib import Path
import shutil
import sys
import tempfile
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from inventory_jkx_pk3 import CLIENT, RUNTIME, SCRATCH, native_run, resolved_root


def check(report, title):
    producers = set()
    members = set()
    rigid = set()
    pickups = {f"models/weapons2/{name}.glm" for name in
               ("blaster_r/blaster_w", "heavy_repeater/heavy_repeater_w", "merr_sonn/merr_sonn_w")}
    inventory = report.with_name(f"{title}_inventory.tsv")
    with inventory.open(encoding="utf-8", newline="") as stream:
        for item in csv.DictReader(stream, delimiter="\t", quoting=csv.QUOTE_NONE):
            if item["disposition"] in ("copy", "convert", "whitelist"):
                members.add((item["archive"], item["ordinal"], item["path"]))
            if item["disposition"] in ("copy", "convert"):
                producers.add((item["archive"], item["ordinal"], item["path"], item["reason"]))
                path = item["path"]
                if path in pickups or (path.startswith(("models/items/", "models/chunks/"))
                                       and path.endswith(".md3") and path != "models/items/sphere.md3"):
                    rigid.add(path)
    if len(rigid) != (53 if title == "jk2" else 56):
        raise ValueError(f"Unexpected {title} setup model inventory of {len(rigid)}")
    jobs = {}
    tiers = ("setup", "load", "background")
    last = 0
    totals = Counter()
    with report.open(encoding="utf-8", newline="") as stream:
        rows = csv.reader(stream, delimiter="\t", quoting=csv.QUOTE_NONE)
        if next(rows) != "tier output handler source archive ordinal dependencies".split():
            raise ValueError(report)
        for tier, key, handler, source, archive, ordinal, *deps in rows:
            if key.casefold() in jobs or not source or not handler or tiers.index(tier) < last:
                raise ValueError(f"Bad job {key}")
            if archive == "-":
                if source != "jk2/pit" or ordinal != "-1":
                    raise ValueError(f"Untraceable producer {key}")
            elif (archive, ordinal, source) not in members:
                raise ValueError(key)
            if not key.startswith(("material/", "maps/", "pbr/")):
                # Each eligible winner, even an unused asset, has one producer.
                producers.remove((archive, ordinal, source, handler))
                if handler in ("md3", "ghoul_mesh", "ghoul_animation"):
                    expected_tier = "setup" if source in rigid else "load"
                    if tier != expected_tier:
                        raise ValueError(f"{source} belongs to {expected_tier}, got {tier}")
            if any(d.casefold() not in jobs for d in deps) or len(deps) != len(set(deps)):
                raise ValueError(f"Invalid prerequisites for {key}")
            if tier == "background" and (len(deps) != 1 or handler != "pbr" or jobs[deps[0]][1] != source):
                raise ValueError(key)
            jobs[key.casefold()] = (handler, source, set(deps))
            totals[tier] += 1
            last = tiers.index(tier)
    if producers:
        raise ValueError(f"Unplanned inventory member {min(producers)}")
    scenes = {k for k in jobs if k.startswith("maps/") and k.endswith(".map")}
    expected = ("pit", "pit2", "kejim_post") if title == "jk2" else ("yavin1", "yavin1b")
    if scenes != {f"maps/{title}/{stem}.map" for stem in expected} or len(totals) != 3:
        raise ValueError((scenes, totals))
    for scene in scenes:
        if jobs[scene[:-4] + ".proc"][2] != {scene} or not jobs[scene][2]:
            raise ValueError(scene)
    if title == "jk2":
        if jobs["maps/jk2/pit2.map"][2] != {"maps/jk2/pit.map"}:
            raise ValueError("Pit2 lost its authored parent")
    else:
        def images(scene):
            result = set()
            pending = [scene]
            seen = set()
            while pending:
                key = pending.pop()
                if key not in seen:
                    seen.add(key)
                    handler, _, deps = jobs[key]
                    if handler in ("jpeg", "png", "tga"):
                        result.add(key)
                    pending.extend(deps)
            return result
        common = set.intersection(*(images(scene) for scene in scenes))
        if not common:
            raise ValueError("No reused Yavin images")
        print("Shared Yavin images", len(common), min(common))
    print(title, totals, flush=True)
    return {key: v[:2] for key, v in jobs.items() if key.startswith("textures/jkx/")}


def run(args):
    output = ROOT / ".tmp/jkx/plans" / datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S.%fZ")
    output.mkdir(parents=True)
    print(output, flush=True)
    with tempfile.TemporaryDirectory(prefix="plan-", dir=resolved_root(SCRATCH)) as tmp:
        profile = Path(tmp)
        cache = profile / "cache"
        cache.mkdir()
        jkx = profile / "jkx"
        config = jkx / "configs/plan.cfg"
        config.parent.mkdir(parents=True)
        missing = profile / "missing"
        missing.mkdir()
        with ZipFile(missing / "assets0.pk3", "w") as archive:
            archive.writestr("gamex86.dll", b"fixture")
        broken = profile / "broken"
        broken.mkdir()
        with ZipFile(broken / "assets0.pk3", "w") as archive:
            archive.writestr("textures/test.tga", b"fixture")
            archive.writestr("video/test.roq", b"fixture")
        lines = ['jkxQ3Convert "test-plan"']
        for title, base in (("jk2", args.outcast), ("jk3", args.academy)):
            lines.append(f'jkxQ3Convert "--title" "{title}" inventory "{base.resolve().as_posix()}"')
        for title, base, request in (
            ("jk3", args.academy, "jk3/ffa2 ffa"), ("jk2", args.outcast, "jk2/pit duel"),
            ("jk2", args.outcast, "jk3/yavin1 sp"), ("jk2", missing, "jk2/pit sp"),
            ("jk3", broken, "jk3/yavin1 sp"), ("jk2", args.outcast, ""), ("jk3", args.academy, ""),
        ):
            lines.append(f'jkxQ3Convert "--title" "{title}" plan "{base.resolve().as_posix()}" {request}')
        config.write_text("\n".join(lines) + "\n", encoding="utf-8")
        try:
            native_run(CLIENT, RUNTIME, args.q4.resolve(strict=True), profile, cache, "planning",
                       ["+set", "jkx_worker", "1", "+exec", "configs/plan.cfg"], 600, render_api="vulkan")
        finally:
            for file in [jkx / "logs/planning.log", profile / "planning-process.log", *jkx.glob("reports/*")]:
                if file.is_file():
                    shutil.copyfile(file, output / file.name)
        log = (output / "planning.log").read_text(encoding="utf-8", errors="replace")
        if "planning fixtures passed" not in log or log.count("unavailable map or mode") != 3:
            raise RuntimeError("Check negative cases and native graph fixtures")
        if "missing or invalid BSP maps/pit.bsp" not in log or list(output.glob("*.pending")):
            raise RuntimeError("Missing BSP recovery failed")
        for invalid in ("invalid tga payload textures/test.tga", "invalid roq payload video/test.roq"):
            if invalid not in log:
                raise RuntimeError(f"Missed negative payload check {invalid}")
        first, second = [check(output / f"{title}_plan.tsv", title) for title in ("jk2", "jk3")]
        common = first.keys() & second.keys()
        if not common or first != second:
            raise ValueError("Incompatible shared outputs")
        print("Common image jobs", len(common))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("q4", "outcast", "academy"):
        parser.add_argument("--" + name, type=Path, required=True)
    run(parser.parse_args())
