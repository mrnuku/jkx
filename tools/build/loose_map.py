# Copyright (C) 2026 JKX
"""Protect editable loose maps while publishing native converter output."""
from hashlib import file_digest
from pathlib import Path

from stage_direct_run_game_module import atomic_copy_if_changed, atomic_write_text


def digest(path: Path) -> str:
    with path.open("rb") as stream:
        return file_digest(stream, "sha256").hexdigest()


def review(source: Path, destination: Path) -> Path:
    """Keep earlier candidates too if an editor has changed them."""
    candidate = destination.with_suffix(".regenerated.map")
    fingerprint = digest(source)
    if candidate.is_symlink() or (candidate.exists() and digest(candidate) != fingerprint):
        candidate = destination.with_suffix(f".regenerated-{fingerprint}.map")
    if candidate.is_symlink() or (candidate.exists() and digest(candidate) != fingerprint):
        raise FileExistsError(candidate)
    atomic_copy_if_changed(source, candidate)
    print(f"Preserved loose map {destination}. Review generated map at {candidate}")
    return candidate


def guard(source: Path, destination: Path, expected: str | None) -> None:
    """Preflight a whole scene before staging any compiled or dependent files."""
    if destination.is_symlink():
        raise FileExistsError(f"Redirected map: {destination}")
    if destination.exists() and digest(destination) != expected:
        candidate = review(source, destination)
        raise FileExistsError(f"Unverified or edited map {destination}. Review {candidate}")


def publish(source: Path, destination: Path) -> bool:
    """Return False if an edit blocked publication. Never advance that map's receipt."""
    receipt = destination.with_suffix(".map.sha256")
    if receipt.is_symlink() or destination.is_symlink():
        raise FileExistsError(f"Redirected map or receipt: {destination}")
    expected = receipt.read_bytes().strip() if receipt.is_file() else b""
    if destination.exists() and digest(destination).encode("ascii") != expected:
        review(source, destination)
        return False
    fingerprint = digest(source)
    atomic_copy_if_changed(source, destination)
    if digest(destination) != fingerprint:
        raise FileExistsError(f"Map changed during publication: {destination}")
    if fingerprint.encode("ascii") != expected:
        atomic_write_text(receipt, fingerprint + "\n")
    return True
