"""Verify independent image ownership and refresh legacy converter bindings in-place."""
import argparse
from collections import defaultdict
from contextlib import ExitStack
from hashlib import sha256
import json
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/jkx"))
from shared_assets import TABLE, archive_index, manifest

GAME = ROOT / ".install/jkx"
SHARED = re.compile(rb'textures/jkx/[\w./-]+\.(?:jpg|tga)\b', re.I)
LEGACY = re.compile(rb'textures/(jk2|jk3)/([\w.-]+)/image_\d+\.(?:jpg|tga)\b', re.I)


def canonical(source):
    return "textures/jkx/" + source.removeprefix("textures/")


def digest(path):
    return sha256(path.read_bytes()).hexdigest()


def write(path, data):
    if path.resolve() != path:
        raise ValueError(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    pending = path.with_suffix(path.suffix + ".pending")
    with pending.open("xb") as stream:
        stream.write(data)
    pending.replace(path)


def dependencies(game, installed, keys):
    """Select new shared images only. A scene must never park another owner's image."""
    required = set()
    for key in keys:
        if not key.endswith(".mtr"):
            continue
        path = game / key
        if not path.is_file():
            path = installed / key
        for match in SHARED.findall(path.read_bytes()):
            image = match.decode()
            if ".." in image.split("/"):
                raise ValueError(image)
            source = game / image
            target = installed / image
            if target.is_file():
                if source.exists() and digest(source) != digest(target):
                    raise FileExistsError(target)
            elif source.is_file():
                required.add(image)
            else:
                raise FileNotFoundError(image)
    return sorted(required)


def candidates(base):
    """Do not infer original paths from bytes when multiple retail names match."""
    rows = {name: h for name, h, kind, size in manifest() if kind == "image"}
    matches = defaultdict(list)
    with ExitStack() as stack:
        index = archive_index(stack, base)
        signatures = {(f.file_size, f.CRC) for n, (_, f) in index.items() if n in rows}
        for name, (archive, info) in index.items():
            if (info.file_size, info.CRC) in signatures and name.endswith((".tga", ".jpg")):
                matches[sha256(archive.read(info)).hexdigest()].append(name)
    return {h: canonical(names[0]) for h, names in matches.items()
            if len(names) == 1 and rows.get(names[0]) == h}


def refresh(roots, publish):
    receipts = {}
    for path in (ROOT / ".tmp/jkx").glob("*-published.json"):
        receipts[path] = json.loads(path.read_text(encoding="utf8"))
    campaign = ROOT / ".install/campaign.json"
    document = json.loads(campaign.read_text(encoding="utf8"))
    receipts[campaign] = document["outputSha256"]
    owners = defaultdict(set)
    images = {}
    changes = {}
    obsolete = {}
    for title, base in roots.items():
        known = candidates(base)
        for material in sorted((GAME / "materials" / title).glob("*.mtr")):
            key = material.relative_to(GAME).as_posix()
            text = material.read_bytes()

            def resolve(match):
                if match[1].decode() != title or match[2].decode() != material.stem:
                    return match[0]
                old = match[0].decode()
                source = GAME / old
                if source.resolve() != source:
                    raise ValueError(source)
                if not source.is_file():
                    print("Pre-existing missing input", old)
                    return match[0]
                identity = digest(source)
                new = known.get(identity)
                if not new:
                    return match[0]
                if (GAME / new).exists() and digest(GAME / new) != identity:
                    raise FileExistsError(new)
                images[new] = source
                obsolete[old] = identity
                return new.encode()

            updated = LEGACY.sub(resolve, text)
            for image in SHARED.findall(updated):
                owners[image.decode()].add(title)
            if updated != text:
                for path, data in receipts.items():
                    entry = ("jkx/" if path == campaign else "") + key
                    if entry in data:
                        if data[entry] != sha256(text).hexdigest():
                            raise ValueError(f"Edited material {material}")
                        data[entry] = sha256(updated).hexdigest()
                changes[material] = updated

    # Only retire verified generated outputs. Preserve unknown files and external consumers.
    referenced = set()
    for folder in ("materials", "def", "effects", "guis", "skins", "maps", "models"):
        for path in (GAME / folder).rglob("*"):
            if path.suffix.lower() in (".mtr", ".def", ".fx", ".gui", ".skin", ".map", ".md5mesh", ".lwo"):
                referenced.update(m[0].decode() for m in LEGACY.finditer(
                    changes[path] if path in changes else path.read_bytes()))
    from zipfile import ZipFile
    for package in GAME.glob("*.pk4"):
        with ZipFile(package) as archive:
            for name in archive.namelist():
                if name.endswith((".mtr", ".def", ".fx", ".gui", ".skin", ".map", ".md5mesh", ".lwo")):
                    referenced.update(m[0].decode() for m in LEGACY.finditer(archive.read(name)))
    retire = set()
    for old, identity in obsolete.items():
        if old in referenced:
            continue
        for path, data in receipts.items():
            entry = ("jkx/" if path == campaign else "") + old
            if entry in data:
                if data.pop(entry) != identity:
                    raise ValueError(old)
                retire.add(GAME / old)
    print("Materials", len(changes), "shared images", len(owners), "old paths", len(obsolete),
          "verified removals", len(retire), "retained", len(obsolete) - len(retire))
    print("New bytes", sum(src.stat().st_size for key, src in images.items() if not (GAME / key).exists()),
          "retired bytes", sum(path.stat().st_size for path in retire))
    if not publish:
        return
    for key, source in images.items():
        if not (GAME / key).exists():
            write(GAME / key, source.read_bytes())
    for key in owners:
        if not (GAME / key).is_file():
            raise FileNotFoundError(key)
    for path, updated in changes.items():
        write(path, updated)
    for path, data in receipts.items():
        old = json.loads(path.read_text(encoding="utf8"))
        new = document if path == campaign else data
        if old != new:
            write(path, (json.dumps(new, sort_keys=True, indent=2) + "\n").encode())
    record = dict(manifest=digest(TABLE), files={k: dict(owners=sorted(v), sha256=digest(GAME / k))
                                                 for k, v in owners.items()})
    write(ROOT / ".install/shared-images.json", (json.dumps(record, sort_keys=True, indent=2) + "\n").encode())
    for path in retire:
        path.unlink()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--jk2", type=Path, required=True)
    parser.add_argument("--jk3", type=Path, required=True)
    parser.add_argument("--publish", action="store_true")
    args = parser.parse_args()
    refresh({"jk2": args.jk2, "jk3": args.jk3}, args.publish)
