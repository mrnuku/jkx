"""JKX register location and legacy subsystem partition policy."""
from pathlib import Path

from clangd_rslvr.sourcemap import store

ROOT = Path(__file__).with_name("sourcemap")
SPLIT = ("world", "weapon", "player", "force", "saber")


def _require_checkout(path):
    if not path.is_file() and not (path / "index.json").is_file():
        raise FileNotFoundError(f"Missing sourcemap index in {path}. Run git submodule update --init --recursive "
                                "-- tools/jkx/sourcemap from the repository root.")


def load(path=ROOT, *, project=None):
    _require_checkout(path)
    return store.load(path, project=project, split=SPLIT)


def write(path, register):
    if path == ROOT:
        _require_checkout(path)
    store.write(path, register, split=SPLIT)
