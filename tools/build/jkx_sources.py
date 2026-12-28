# Copyright (C) 2026 JKX
"""Select the retail inputs for developer tools that read members before conversion."""

from pathlib import Path


def retail_names(title: str) -> tuple[str, ...]:
    # Match Q3SourceIndex.inl. A converter command may use a subset of the
    # retail layers, while the interactive setup checks for a complete set.
    patch = {"jk2": 5, "jk3": 3}
    if title not in patch:
        raise ValueError(f"Unknown JKX title {title!r}")
    return tuple(f"assets{slot}.pk3" for slot in (0, 1, 2, patch[title]))


def retail_archives(base: Path, title: str) -> list[Path]:
    """Return original filenames in ascending precedence, with no implicit mods."""
    names = retail_names(title)
    selected = {}
    for path in base.iterdir():
        key = path.name.casefold()
        if key not in names or not path.is_file():
            continue
        if key in selected:
            raise ValueError(f"Ambiguous retail archives: {selected[key]} and {path}")
        selected[key] = path
    if not selected:
        raise FileNotFoundError(f"No {title} retail archives in {base}")
    return [selected[key] for key in names if key in selected]
