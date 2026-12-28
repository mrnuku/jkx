# Copyright (C) 2026 JKX
"""Refresh authored animation libraries in an existing Kejim conversion."""

import argparse
import os
import shlex
from pathlib import Path

import convert_kejim_campaign as campaign


# The existing bundle predates per-model provenance. This list describes its
# authored mesh bindings, including variants used only in cutscenes.
HUMANOIDS = {
    "cinematic_jan": ("jan", False),
    "cinematic_kyle": ("kyle", False),
    "cinematic2_galak": ("galak", False),
    "cinematic2_imperial": ("imperial", False),
    "cinematic2_kyle": ("kyle", False),
    "cinematic3_jan": ("jan", False),
    "cinematic3_kyle": ("kyle", False),
    "cinematic3_mon_mothma": ("monmothma", False),
    "base_security_officer": ("imperial", True),
    "default_imperial": ("imperial", True),
    "jan": ("jan", True),
    "stormtrooper": ("stormtrooper", False),
    "stormtrooper_af": ("stormtrooper", True),
}
DROIDS = ("gonk", "interrogator", "probe", "sentry")


def refresh(runtime: Path, overlay: Path, retail: Path, destination: Path) -> None:
    root = Path(__file__).resolve().parents[2]
    scratch = root / ".tmp/jkx"
    profile = scratch / "test-profiles/kejim-animation-refresh"
    target = destination / "jkx"
    generated = profile / "jkx"
    model_dir = Path("models/jk2")
    profile.mkdir(parents=True, exist_ok=True)
    (generated / "logs").mkdir(parents=True, exist_ok=True)
    command = []
    expected = {}
    bindings = dict(HUMANOIDS)
    bindings.update({f"{droid}": (droid, False) for droid in DROIDS})
    for stem, (actor, anatomical) in sorted(bindings.items()):
        if not (target / model_dir / f"{stem}.md5mesh").is_file():
            raise RuntimeError(f"Existing Kejim mesh is missing for {stem}")
        skeleton = (
            f"models/players/{actor}/{actor}.gla"
            if actor in DROIDS
            else "models/players/_humanoid/_humanoid.gla"
        )
        args = ["+jkxQ3Convert", "jk2-npc-animations", str(retail), f"models/players/{actor}/model.glm", skeleton, stem]
        if anatomical:
            args.append("anatomical")
        command.extend(args)
        expected[stem] = model_dir / f"{stem}.q3anims"

    label = "refresh-kejim-npc-animations"
    (profile / f"{label}-process.log").unlink(missing_ok=True)
    client = runtime / ("jkx.exe" if os.name == "nt" else "openQ4-client_x64")
    log = campaign.native_run(client, runtime, overlay, profile, scratch / "runtime-cache", label, command, 1200)
    payloads = set()
    for stem, binding in expected.items():
        if f"NPC {stem} animation coverage " not in log:
            raise RuntimeError(f"Animation refresh did not establish completeness for {stem}")
        sight = Path("def", f"jk2_sight_{stem}.def")
        if not (generated / sight).is_file():
            raise RuntimeError(f"Missing eye attachment declaration for {stem}")
        payloads.add(sight)
        index, = shlex.split((generated / binding).read_text(encoding="ascii"))
        index = Path(index)
        payloads.add(index)
        for row in (generated / index).read_text(encoding="ascii").splitlines():
            fields = shlex.split(row)
            if fields[0] == "clip":
                path = Path(fields[2])
                payload = generated / path if (generated / path).is_file() else target / path
                if not payload.is_file() or payload.stat().st_size == 0:
                    raise RuntimeError(f"{stem} has no payload for {fields[1]}")
                payloads.add(path)

    # Install content-addressed payloads before publishing any actor bindings.
    for relative in sorted(payloads) + list(expected.values()):
        incoming = generated / relative
        if incoming.is_file():
            installed = target / relative
            installed.parent.mkdir(parents=True, exist_ok=True)
            os.replace(incoming, installed)
    print(f"Installed complete libraries for {len(expected)} Kejim meshes")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for argument in ("runtime", "overlay", "retail", "destination"):
        parser.add_argument(f"--{argument}", type=Path, required=True)
    arguments = parser.parse_args()
    refresh(*(getattr(arguments, name).resolve(strict=True) for name in ("runtime", "overlay", "retail", "destination")))
