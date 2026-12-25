"""Verify catalog exports in isolated profiles without compiling any maps."""

import argparse
from contextlib import contextmanager
from datetime import datetime, timezone
import hashlib
from itertools import combinations
import json
from pathlib import Path
import re
import shutil
import tempfile
from time import perf_counter
from zipfile import ZipFile

from jkx_setup_scenes import CLIENT, ROOT, RUNTIME, SCRATCH, native_run, resolved_root, scene_files, sha256_file
import jkx_catalog


@contextmanager
def staged_catalog():
    path = RUNTIME / "jkx/catalog.cfg"
    expected = jkx_catalog.catalog().encode("ascii")
    if path.exists():
        if path.read_bytes() != expected:
            raise RuntimeError(f"Existing catalog differs from the release catalog: {path}")
        yield
        return
    with path.open("xb") as stream:
        stream.write(expected)
    try:
        yield
    finally:
        if path.is_file() and path.read_bytes() == expected:
            path.unlink()


@contextmanager
def products(title, stem, operation, q4, logs):
    with tempfile.TemporaryDirectory(prefix="recipe-", dir=resolved_root(SCRATCH)) as tmp:
        profile = Path(tmp)
        game = profile / "jkx"
        cache = profile / "cache"
        cache.mkdir()
        command = ["+set", "jkx_worker", "1", "+jkxQ3Convert", "--title", title, *operation]
        engine = game / f"logs/{stem}.log"
        started = perf_counter()
        try:
            native_run(CLIENT, RUNTIME, q4, profile, cache, stem, command, 1800, render_api="vulkan")
            elapsed = perf_counter() - started
        finally:
            for path in (engine, profile / f"{stem}-process.log"):
                if path.is_file():
                    shutil.copyfile(path, logs / path.name)
        if f"{operation[0]} failed" in engine.read_text(encoding="utf-8", errors="replace"):
            raise RuntimeError(f"Failed export in {logs / engine.name}")
        loose = [key for key, _ in scene_files(game)]
        if loose:
            raise RuntimeError(f"Unexpected loose members: {loose[:5]}")
        yield game / "products", elapsed


def export(name, base, q4, logs):
    title, stem = name.split("/")
    with products(title, stem, ["pack-recipe", name, str(base)], q4, logs) as (root, elapsed):
        pack = root / f"maps_{title}_{stem}.pk4"
        digest = sha256_file(pack)
        if f"{digest}  {pack.name}" not in (root / "installation.sha256").read_text().splitlines():
            raise RuntimeError(f"Invalid digest for {pack}")
        with ZipFile(pack) as archive:
            members = {}
            for entry in archive.infolist():
                key = entry.filename
                if key != key.lower() or key in members or key.startswith(("jobs/", "q3campaign/")):
                    raise ValueError(f"Unexpected recipe member {key}")
                with archive.open(entry) as stream:
                    members[key] = hashlib.file_digest(stream, "sha256").hexdigest()
            for path in re.findall(r'^    require "([^"]+)"', jkx_catalog.recipes()[name], re.M):
                if not path.endswith((".proc", ".aas32", ".cm")) and path.lower() not in members:
                    raise ValueError(f"Missing {path}")
            if title == "jk3":
                script = archive.read(f"maps/{name}.script")
                if stem == "yavin1":
                    for pose in ("leaning", "sitting1", "sitting2", "standing"):
                        if f"yavin1_jedi_stud_{pose}".encode() not in script:
                            raise ValueError(f"Unlinked student script for {pose}")
                if not archive.read(f"maps/{name}.foliage"):
                    raise ValueError(f"No procedural foliage for {name}")
            elif "models/jk2/outcast_swamptrooper.md5mesh" not in members:
                raise ValueError("Missing swamptrooper mesh")
        (logs / f"{stem}.json").write_text(json.dumps(members, indent=2), encoding="utf-8")
        print(name, len(members), pack.stat().st_size, digest, f"{elapsed:.3f}s", flush=True)
        return members


SCENES = ("yavin1", "yavin1b")
BASE = "assets_jk33.pk4"
MOVIES = {"def/jk3_opening_movies.def", "materials/jk3/opening.mtr", "sound/jk3_opening.sndshd"}
VOICE = {"def/jk3_jaden_fmle_voice.def", "sound/jk3_jaden_fmle.sndshd", "lipsync/jk3_jaden_fmle.lipsync"}
WIND = "models/vegetation.wind"
SPRITES = "materials/jk3/surface_sprites.mtr"


def check_unions(text, owners):
    bindings = text["def/jk3_jaden_fmle_voice.def"]
    sounds = text["sound/jk3_jaden_fmle.sndshd"]
    lips = text["lipsync/jk3_jaden_fmle.lipsync"]
    profiles = re.findall(r'^"([^"]+)" (?:treePart|tree|fern|grass)\b', text[WIND], re.M)
    if len(set(profiles)) != len(profiles) or not set(profiles) <= owners.keys():
        raise ValueError("Duplicate or unresolved wind model")
    sprites = [path[:-4] for path in owners if path.startswith("textures/jk3/vegetation/") and path.endswith(".tga")]
    if not sprites or sorted(sprites) != sorted(re.findall(r"^textures/\S+", text[SPRITES], re.M)):
        raise ValueError("Vegetation materials do not cover the union of sprite images")
    for sprite in sprites:
        if text[SPRITES].splitlines().count(f" map {sprite}") != 1:
            raise ValueError(f"Missing sprite texture binding for {sprite}")

    for stem in SCENES:
        if not any(path.startswith(f"models/jk3/compiled/surface_{stem}_") for path in profiles):
            raise ValueError(f"No wind models for {stem}")
        foliage = re.findall(r'^"([^"]+)"', text[f"maps/jk3/{stem}.foliage"], re.M)
        if not foliage or not set(foliage) <= owners.keys():
            raise ValueError(f"Incomplete foliage for {stem}")
        captions = text[f"lipsync/jk3_{stem}_captions.lipsync"]
        script = text[f"maps/jk3/{stem}.script"]
        cues = re.findall(r"^// ICARUS sample (sound/jk3/\w+) (01jak\d+)", script, re.I | re.M)
        if not cues:
            raise ValueError(f"Missing dialogue in {stem}")
        for cue, ref in cues:
            alternate = cue + "_fmle"
            sample = f"sound/jk3/jaden_fmle_{ref.lower()}.wav"
            if bindings.count(f'"{cue}" "{alternate}"') != 1 or owners.get(sample) != BASE:
                raise ValueError(f"Missing female dialogue binding for {cue}")
            blocks = re.findall(rf"^{re.escape(alternate)}\s*\{{([^}}]+)\}}", sounds, re.M)
            if len(blocks) != 1 or sample not in blocks[0].split():
                raise ValueError(f"Incorrect female sample for {cue}")
            original = re.findall(rf'lipSync {re.escape(cue)}\s*\{{\s*text "(#str_\d+)"', captions)
            translated = re.findall(rf'lipSync {re.escape(alternate)}\s*\{{\s*text "(#str_\d+)"', lips)
            if len(original) != 1 or original != translated:
                raise ValueError(f"Incorrect female subtitle for {cue}")


def combined(base, q4, logs, exports):
    first, second = (exports[f"jk3/{stem}"] for stem in SCENES)
    common = first.keys() & second.keys()
    conflicts = {key for key in common if first[key] != second[key]}
    if conflicts != MOVIES | VOICE | {WIND, SPRITES}:
        raise ValueError(f"Unexpected reference conflicts: {sorted(conflicts)}")
    # The followup already includes all opening movies plus JA03.
    expected = first | second
    map_packs = {f"maps_jk3_{stem}.pk4": f"jk3/{stem}" for stem in SCENES}
    packs = sorted([BASE, *map_packs])
    base_prefixes = ("video/", "models/jk3/vegetation/", "textures/jk3/vegetation/")
    merged = conflicts - MOVIES
    wanted = VOICE | {WIND, SPRITES}
    for stem in SCENES:
        wanted.update((f"maps/jk3/{stem}.script", f"maps/jk3/{stem}.foliage", f"lipsync/jk3_{stem}_captions.lipsync"))
    owners, text, stats = {}, {}, {}
    with products("jk3", "campaign", ["pack-campaign", str(base)], q4, logs) as (root, elapsed):
        files = {path.relative_to(root).as_posix() for path in root.rglob("*")
                 if path.is_file() and path != root / "jkx-publish.lock"}
        if files != set(packs) | {"installation.cfg", "installation.sha256"}:
            raise ValueError(f"Unexpected campaign products: {sorted(files)}")
        sums = []
        cfg = (root / "installation.cfg").read_text(encoding="ascii")
        if re.findall(r'^pack "([^"]+)" "[a-f0-9]{64}" "2"$', cfg, re.M) != packs:
            raise ValueError("Incorrect Academy package ownership")
        for pack in packs:
            path = root / pack
            digest = sha256_file(path)
            sums.append(f"{digest}  {pack}")
            with ZipFile(path) as archive:
                stats[pack] = dict(members=len(archive.infolist()), bytes=path.stat().st_size, sha256=digest)
                for entry in archive.infolist():
                    key = entry.filename
                    if key in owners or key not in expected:
                        raise ValueError(f"Duplicate or unexpected member {pack}/{key}")
                    owners[key] = pack
                    if key in common or key.startswith(base_prefixes) or key == "def/jk3_yavin1b_cast.def":
                        if pack != BASE:
                            raise ValueError(f"Expected base member {key} in {BASE}")
                    if pack != BASE and key not in exports[map_packs[pack]]:
                        raise ValueError(f"Wrong map owner {pack} for {key}")
                    for target, name in map_packs.items():
                        if key.startswith((f"maps/{name}.", f"script/{name}_")) and pack != target:
                            raise ValueError(f"Misplaced scene member {key}")
                    if key in wanted:
                        text[key] = archive.read(entry).decode("utf-8")
                    if key not in merged:
                        with archive.open(entry) as stream:
                            if hashlib.file_digest(stream, "sha256").hexdigest() != expected[key]:
                                raise ValueError(f"Unexpected campaign payload {key}")
        if (root / "installation.sha256").read_text(encoding="ascii").splitlines() != sums:
            raise ValueError("Incorrect Academy package checksums")
        if expected.keys() != owners.keys():
            raise ValueError(f"Missing combined members: {sorted(expected.keys() - owners.keys())[:10]}")
        check_unions(text, owners)
        # Refresh media independently of the campaign, then retire the
        # entire title. Only the isolated worker profile is ever modified.
        from jkx_converter_pack import fixture, files, worker
        profile = root.parent.parent
        media = profile / "media"
        media.mkdir()
        fixture(media, 84)
        worker(q4, media, profile, logs, "refresh_media", title="jk3")
        installed = (root / "installation.sha256").read_text(encoding="ascii").splitlines()
        if not set(sums) <= set(installed) or not (root / "assets_jk30.pk4").is_file():
            raise ValueError("Media refresh dropped campaign ownership or failed to install media")
        for pack in packs:
            if sha256_file(root / pack) != stats[pack]["sha256"]:
                raise ValueError(f"Media refresh changed {pack}")
        worker(q4, None, profile, logs, "remove_campaign", "remove", title="jk3")
        if files(root):
            raise ValueError("Removing Academy left campaign or media products")
        report = dict(seconds=elapsed, packages=stats, total=len(owners), conflicts=sorted(conflicts))
        (logs / "campaign.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
        print("Academy campaign", report, flush=True)


def compare_members(exports):
    """Keep distinct declarations visible even when the map geometry agrees."""
    report = {}
    for left, right in combinations(sorted(exports), 2):
        a, b = exports[left], exports[right]
        common = a.keys() & b.keys()
        different = sorted(key for key in common if a[key] != b[key])
        report[f"{left} + {right}"] = dict(identical=len(common) - len(different), different=different)
    return report


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--outcast", type=Path)
    parser.add_argument("--academy", type=Path, required=True)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--map", action="append", choices=jkx_catalog.recipes())
    mode.add_argument("--combined", action="store_true", help="Check both Academy recipes in one installation")
    parser.add_argument("--references", type=Path, help="Reuse independent yavin1.json and yavin1b.json with --combined")
    args = parser.parse_args()
    if args.references and not args.combined:
        parser.error("--references requires --combined")
    names = [f"jk3/{stem}" for stem in SCENES] if args.combined else args.map or jkx_catalog.recipes()
    if not args.outcast and any(name.startswith("jk2/") for name in names):
        parser.error("--outcast is required for JK2 recipes")
    logs = ROOT / ".tmp/jkx/setup-recipes" / datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S.%fZ")
    logs.mkdir(parents=True)
    print(logs, sha256_file(CLIENT), flush=True)
    exports = {}
    with staged_catalog():
        for name in names:
            if args.references:
                path = args.references / (name.split("/")[1] + ".json")
                exports[name] = json.loads(path.read_text(encoding="utf-8"))
                continue
            base = args.outcast if name.startswith("jk2/") else args.academy
            exports[name] = export(name, base.resolve(strict=True), args.q4.resolve(strict=True), logs)
        if args.combined:
            combined(args.academy.resolve(strict=True), args.q4.resolve(strict=True), logs, exports)
    overlap = compare_members(exports)
    (logs / "overlap.json").write_text(json.dumps(overlap, indent=2), encoding="utf-8")
    for pair, row in overlap.items():
        print(pair, row["identical"], "identical,", len(row["different"]), "different")
