# Copyright (C) 2026 JKX
"""Build the portable JKX source identity table from ordered retail archives."""
import argparse
import sys
from collections import Counter
from contextlib import ExitStack
from hashlib import sha256
from pathlib import Path, PurePosixPath
import json
import re
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from jkx_sources import retail_archives
TABLE = ROOT / "src/tools/q3converter/SharedAssets.inc"


def archive_index(stack, base, title="jk2"):
    result = {}
    for path in retail_archives(base, title):
        archive = stack.enter_context(ZipFile(path))
        names = set()
        for info in archive.infolist():
            if info.is_dir():
                continue
            key = info.filename.replace("\\", "/").lower()
            if key in names or ".." in key.split("/") or key.startswith("/") or ":" in key:
                raise ValueError((path, key))
            names.add(key)
            result[key] = archive, info
    return result


def compare(first, second):
    with ExitStack() as stack:
        left = archive_index(stack, first, "jk2")
        right = archive_index(stack, second, "jk3")
        matched = []
        for name in sorted(left.keys() & right.keys()):
            a, x = left[name]
            b, y = right[name]
            if (x.file_size, x.CRC) != (y.file_size, y.CRC):
                continue
            data = a.read(x)
            if data != b.read(y):
                continue
            ext = PurePosixPath(name).suffix
            kind = {".tga": "image", ".jpg": "image", ".wav": "audio", ".mp3": "audio"}.get(ext, "dependent")
            if not re.fullmatch(r"[a-z0-9_./-]+", name):
                kind = "dependent"
            matched.append([name, sha256(data).hexdigest(), kind, len(data)])
        print("Effective paths", len(left), len(right), "different overrides",
              len(left.keys() & right.keys()) - len(matched))
        return matched


def render(rows):
    return "".join("{ " + ", ".join(json.dumps(v) for v in row) + " },\n" for row in rows)


def manifest():
    return [json.loads("[" + line[1:-2] + "]") for line in TABLE.read_text().splitlines()]


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("outcast", type=Path)
    parser.add_argument("academy", type=Path)
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    rows = compare(args.outcast, args.academy)
    print(len(rows), "identical", sum(r[3] for r in rows), "bytes", Counter(r[2] for r in rows))
    if args.write:
        TABLE.write_text(render(rows), encoding="ascii", newline="\n")
    elif render(rows) != TABLE.read_text(encoding="ascii"):
        raise SystemExit("Shared asset inventory differs")
