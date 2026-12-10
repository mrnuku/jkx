"""Write an experimental converted map without the converter's solid-leaf brushes."""

import argparse
from pathlib import Path
import re


def omit_solid_leaves(data: bytes) -> tuple[bytes, int]:
    marker = rb"^// source solid leaf [0-9]+\r?\n"
    block = marker + rb"\{\r?\nbrushDef3\r?\n\{\r?\n(?:\( [^\r\n]+\r?\n)+\}\r?\n\}\r?\n"
    result, count = re.subn(block, b"", data, flags=re.MULTILINE)
    if not count or b"// source solid leaf " in result:
        raise ValueError("Expected complete, annotated solid-leaf brushes")
    return result, count


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    result, count = omit_solid_leaves(args.source.read_bytes())
    if args.source.resolve() == args.output.resolve():
        parser.error("Choose a distinct output to preserve the original")
    with args.output.open("xb") as stream:
        stream.write(result)
    print(f"Removed {count} solid-leaf brushes")


if __name__ == "__main__":
    main()
