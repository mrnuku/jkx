"""Versioned JKX source block identities. Candidate indexes are never evidence."""
from __future__ import annotations

import json
from pathlib import Path
import re

PINS = {"jk2": "Jedi-Outcast@85f5846", "jk3": "Jedi-Academy@d71d53e",
        "openjk": "OpenJK@260c59c2", "q4": "openQ4@9453fe45b", "jkx": "jkx@HEAD"}


def migrate(text):
    register = json.loads(text)
    if register["schema"] == 3:
        return text
    if register["schema"] != 2:
        raise ValueError("Expected schema 2")
    text = text.replace('"schema": 2,', '"schema": 3,\n  "repositories": ' + json.dumps(PINS) + ',', 1)
    for row in register["responsibilities"]:
        if "functionMap" not in row:
            continue
        links = row.pop("functionMap")
        for i, link in enumerate(links, 1):
            link["id"] = f'{row["id"]}.{link["mode"]}.{i}'
            for title in ("jk2", "jk3"):
                if title in link:
                    link[title] = [link[title]]
        start = text.index('"functionMap":')
        end = start + len('"functionMap": ')
        _, size = json.JSONDecoder().raw_decode(text[end:])
        data = json.dumps(links, indent=2, ensure_ascii=False).replace("\n", "\n      ")
        text = text[:start] + '"blockMap": ' + data + text[end+size:]
    return text
