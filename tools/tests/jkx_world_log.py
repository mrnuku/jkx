# Copyright (C) 2026 JKX
"""Read a delimited console sample without matching echoed commands."""
import re


def sample_section(log, tag):
    # Q4 echo leaves a space after the last argument.
    marker = re.escape(tag)
    matches = re.findall(rf"^BEGIN_{marker}[ \t]*\n(.*?)^END_{marker}[ \t]*$", log, re.M | re.S)
    if len(matches) != 1:
        raise RuntimeError(f"Expected one complete {tag} sample, got {len(matches)}")
    return matches[0]
