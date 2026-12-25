"""Directory policy for the JKX ownership campaign."""
from clangd_rslvr.sourcemap import ownership

import sourcemap_blocks as blocks

SCOPES = ("common", "sp", "mp", "jk2", "jk2sp", "jk2mp", "jk3", "jk3sp", "jk3mp")
ROOT = "src/game/jkx/"


def physical(path):
    return ownership.physical(path, ROOT, SCOPES)


def inventory(rows):
    return ownership.inventory(rows, ROOT, SCOPES)


def markdown(report):
    return ownership.markdown(report)


def snapshot():
    ownership.snapshot(blocks.OUT, ROOT, SCOPES)


def write(rows):
    ownership.write(rows, blocks.OUT, ROOT, SCOPES)
