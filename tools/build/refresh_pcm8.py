"""Refresh only known unexpanded JKX WAV exports with the staged native converter."""

import argparse
from hashlib import sha256
import json
import os
from pathlib import Path
import wave

from convert_yavin import PROFILE, ROOT, RUNTIME, native_run
from stage_direct_run_game_module import atomic_copy_if_changed, atomic_write_text


ROLL = "1cd7fa6431ed0f8ffcd22b2f0b8ef430dfaf1552e9d17af5e1e5d87d8bfd5c59"
SILENCE = "5fd8312c0e9930eccba9ce806fd30d2abe6c06d1e55d1082bfd77494339c7750"
CUES = (
    ("jk2", "anim/player/roll1", "sound/player/roll1.wav", ROLL, None),
    ("jk2", "interrogator_anger", "sound/chars/mark1/misc/anger.wav", SILENCE, None),
    ("jk3", "anim_player_roll1", "sound/player/roll1.wav", ROLL, "footsteps-voice.json"),
    ("jk3", "sab_audio_3", "sound/null.wav", SILENCE, "jk3-sabers.json"),
)


def refresh(q4, sources):
    pending = {}
    commands = []
    for title, target, member, original, owner in CUES:
        key = f"sound/{title}/{target}.wav"
        dest = RUNTIME / "jkx" / key
        if not sources[title] or not dest.is_file():
            continue
        if dest.resolve() != dest:
            raise ValueError(dest)
        old = dest.read_bytes()
        if sha256(old).hexdigest() != original:
            print("Preserved changed or already refreshed asset", key)
            continue
        receipt = ROOT / ".tmp/jkx" / owner if owner else None
        if receipt and (receipt.resolve() != receipt or json.loads(receipt.read_bytes()).get(key) != original):
            raise ValueError(f"Stale ownership receipt for {key}")
        stem = "pcm8_refresh_" + target.replace("/", "_")
        output = PROFILE / f"jkx/sound/{title}/{stem}.wav"
        if output.resolve() != output or output.exists() or Path(str(output) + ".pending").exists():
            raise FileExistsError(output)
        pending[output] = (key, dest, old, receipt, original)
        commands.extend(("+jkxQ3Convert", "--title", title, "--namespace", title,
                         "sound", str(sources[title].resolve(strict=True)), member, stem))
    if not pending:
        return
    label = "pcm8-refresh"
    exe = "openQ4-client_x64.exe" if os.name == "nt" else "openQ4-client_x64"
    (PROFILE / f"{label}-process.log").unlink(missing_ok=True)
    try:
        native_run(RUNTIME / exe, RUNTIME, q4.resolve(strict=True), PROFILE, ROOT / ".tmp/jkx/runtime-cache",
                   label, commands, 120)
        for path, (_, _, _, _, original) in pending.items():
            frames = 6187 if original == ROLL else 1024
            with wave.open(str(path), "rb") as sound:
                if ((sound.getnchannels(), sound.getsampwidth(), sound.getframerate(), sound.getnframes())
                        != (1, 2, 11025, frames) or len(sound.readframes(frames)) != 2 * frames):
                    raise ValueError(f"Unexpected converted sample {path}")
        for path, (key, dest, old, receipt, original) in pending.items():
            if dest.read_bytes() != old:
                raise ValueError(f"Asset changed during conversion: {key}")
            if receipt:
                owned = json.loads(receipt.read_bytes())
                if owned.get(key) != original:
                    raise ValueError(f"Ownership changed during conversion: {key}")
                owned[key] = sha256(path.read_bytes()).hexdigest()
            atomic_copy_if_changed(path, dest)
            try:
                if receipt:
                    atomic_write_text(receipt, json.dumps(owned, indent=2, sort_keys=True))
            except BaseException:
                dest.write_bytes(old)
                raise
            print("Refreshed", key)
    finally:
        for path in pending:
            path.unlink(missing_ok=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--outcast", type=Path)
    parser.add_argument("--academy", type=Path)
    args = parser.parse_args()
    if not (args.outcast or args.academy):
        parser.error("Provide --outcast or --academy with the corresponding GameData/base path")
    refresh(args.q4, {"jk2": args.outcast, "jk3": args.academy})
