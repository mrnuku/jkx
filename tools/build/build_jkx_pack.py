#!/usr/bin/env python3
"""Package the explicit project-owned JKX content list as a native PK4."""

from __future__ import annotations

import argparse
from pathlib import Path
import time

from openq4_pak import advance_mtime_ns, create_game_pk4, validate_pk4_arcname


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-dir", required=True, type=Path)
    parser.add_argument("--out", required=True, type=Path)
    parser.add_argument("--member", required=True, action="append")
    args = parser.parse_args()
    started = time.time_ns()
    seen = set()
    try:
        members = [validate_pk4_arcname(member, "jkx.pk4", seen) for member in args.member]
        for member in members:
            source = args.source_dir / member
            if not source.is_file() or source.is_symlink():
                raise RuntimeError(f"Missing or invalid JKX pack input: {source}")
        result = create_game_pk4(
            args.source_dir, args.out, pak_name="jkx.pk4", required_files=set(members),
            content_filters=["*", *(f"!{member}" for member in members)],
        )
        if result.missing_required or result.added_files != len(members):
            raise RuntimeError(f"Incomplete JKX pack: {result.missing_required}")
        advance_mtime_ns(args.out, started)
    except (OSError, RuntimeError, ValueError) as error:
        parser.exit(2, f"{parser.prog}: {error}\n")
    print(f"built jkx.pk4: md5={result.md5_hex} files={result.added_files}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
