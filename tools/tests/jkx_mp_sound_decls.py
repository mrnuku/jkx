"""Verify staged arena sound declarations and their native sample bindings."""

import argparse
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
GAME = ROOT / ".install/jkx"


def check_group(title, group, samples, publish):
    if publish:
        from convert_yavin import publish_arena_sound_file

        receipt = ROOT / ".tmp/jkx" / (f"{title}-deployables.json" if group == "deployables" else "jk3-punch.json")
        publish_arena_sound_file(GAME, receipt, title, group)
    path = GAME / f"sound/{title}_{group}.sndshd"
    text = path.read_text(encoding="utf-8")
    root = f"sound/{title}/{group}/"
    sample_root = f"sound/{title}/weapons/melee/" if group == "melee" else root
    for cue, files in samples.items():
        key = root + cue
        blocks = re.findall(rf"(?m)^{re.escape(key)}\s*\{{([^}}]*)\}}", text)
        expected = [sample_root + name + ".wav" for name in files]
        if cue == "loop":
            expected[:0] = ["looping", "noRandomStart"]
        if len(blocks) != 1 or blocks[0].split() != expected:
            raise AssertionError(f"Incorrect native shader {key} in {path}")
        for name in files:
            sample = GAME / (sample_root + name + ".wav")
            with sample.open("rb") as stream:
                header = stream.read(12)
            if header[:4] != b"RIFF" or header[8:] != b"WAVE":
                raise AssertionError(f"Missing WAV header in {sample}")
    print(f"Verified {len(samples)} explicit sound declarations in {path.name}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--publish", action="store_true",
                        help="Move receipt-verified native declarations to the sound directory")
    args = parser.parse_args()
    sys.path.insert(0, str(ROOT / "tools/build"))
    common = ("attach", "loop", "on", "off", "damage", "expire")
    for title in ("jk2", "jk3"):
        cues = common + (("jeton", "cloak", "decloak") if title == "jk3" else ())
        check_group(title, "deployables", {name: [name] for name in cues}, args.publish)
    check_group("jk3", "melee", {"punch": [f"punch{i}" for i in range(1, 5)]}, args.publish)


if __name__ == "__main__":
    main()
