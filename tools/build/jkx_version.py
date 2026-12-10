"""Generate the JKX mod manifest independently of the openQ4 engine version."""

import argparse
from datetime import date
import json
from pathlib import Path
import re

from openq4_version import detect_version_date, run_git, write_if_changed


ROOT = Path(__file__).resolve().parents[2]
TAG = re.compile(r"jkx-(\d{4}\.\d{2}\.\d{2})(?:\.([1-9]\d*))?")
VERSION = re.compile(r"\d{4}\.\d{2}\.\d{2}(?:\.[1-9]\d*|-dev\+(?:[0-9a-f]{8,40}|source)(?:\.dirty)?)?")


def resolve(root: Path) -> tuple[str, str]:
    day = detect_version_date(root)
    sha = run_git(root, "rev-parse", "--short=8", "HEAD")
    if not sha:
        return day.replace("-", ".") + "-dev+source", day
    dirty = run_git(root, "status", "--porcelain", "--untracked-files=no")
    if not dirty:
        releases = []
        for tag in run_git(root, "tag", "--points-at", "HEAD", "--list", "jkx-*").splitlines():
            match = TAG.fullmatch(tag)
            if match:
                stamp = date.fromisoformat(match[1].replace(".", "-"))
                releases.append((stamp, int(match[2] or 0), tag[4:]))
        if releases:
            stamp, _, version = max(releases)
            return version, stamp.isoformat()
    version = day.replace("-", ".") + "-dev+" + sha
    return version + (".dirty" if dirty else ""), day


def archive_name(manifest: Path) -> str:
    data = json.loads(manifest.read_text(encoding="utf-8"))
    version = data["version"]
    if data["name"] != "JKX" or not VERSION.fullmatch(version):
        raise ValueError("Stage a current JKX CalVer manifest before packaging")
    if date.fromisoformat(version[:10].replace(".", "-")).isoformat() != data["releaseDate"]:
        raise ValueError("JKX manifest date does not match its version")
    return f"jkx-{version}-windows-x64.zip"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--template", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--engine", required=True)
    args = parser.parse_args()
    version, day = resolve(ROOT)
    text = args.template.read_text(encoding="utf-8")
    text = text.replace("@JKX_VERSION@", version).replace("@JKX_DATE@", day)
    write_if_changed(args.output, text.replace("@OPENQ4_VERSION_BASE@", args.engine))


if __name__ == "__main__":
    main()
