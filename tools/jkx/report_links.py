# Copyright (C) 2026 JKX
"""Source links shared by the tracked reviews and their local expanded editions."""
import re
from pathlib import Path


def expand_symbols(text, data, *, index_source=None):
    """Expand tracked link titles into line links in the local, navigable report."""
    def expand(match):
        label, path, selector = match.groups()
        name, _, ordinal = selector.partition("@")
        if path not in data:
            # Crosswalks also cite native engine code outside the SDK delta.
            file = Path(path).resolve()
            if (index_source is None or not file.is_relative_to(Path.cwd() / "src")
                    or file.relative_to(Path.cwd()).as_posix() != path
                    or file.suffix not in {".cpp", ".h", ".inl"} or not file.is_file()):
                raise ValueError(f"Unknown source link {path}:{selector}")
            data[path] = index_source(path)
        hits = [n for n, kind, symbol, _ in data[path] if kind == "function" and symbol == name]
        if ordinal and ordinal.isdigit() and 0 < int(ordinal) <= len(hits):
            hits = [hits[int(ordinal) - 1]]
        elif ordinal:
            hits = []
        if len(hits) != 1:
            raise ValueError(f"Missing or ambiguous source link {path}:{selector}")
        return f"[{label}](../../{path}#L{hits[0]})"

    return re.sub(r'\[([^\]]+)\]\(\.\./\.\./(src/[^()# ]+) "([^"]+)"\)', expand, text)


def local_links(text):
    """The local reports live two levels below the root, alongside expanded crosswalks."""
    return re.sub(r"\]\(((?:jkx-(?:sp|mp)-sourcemap\.md|roadmap/|roadmap\.md))", r"](../../docs/dev/\1", text)
