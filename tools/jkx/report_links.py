"""Source links shared by the tracked reviews and their local expanded editions."""
import re


def expand_symbols(text, data):
    """Expand tracked link titles into line links in the local, navigable report."""
    def expand(match):
        label, path, selector = match.groups()
        name, _, ordinal = selector.partition("@")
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
