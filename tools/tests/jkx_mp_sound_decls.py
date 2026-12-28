# Copyright (C) 2026 JKX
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
    sample_root = f"sound/{title}/weapons/melee/" if group == "melee" else f"sound/{title}/"
    for cue, files in samples.items():
        key = root + cue
        blocks = re.findall(rf"(?m)^{re.escape(key)}\s*\{{([^}}]*)\}}", text)
        expected = [sample_root + name + ".wav" for name in files]
        if group == "melee":
            expected[:0] = ["minDistance", "256", "maxDistance", "1506"]
        if cue == "expire":
            expected[:0] = ["minDistance", "256", "maxDistance", "1506"] if title == "jk3" else [
                "minDistance", "80", "maxDistance", "1330"]
        if cue in ("loop", "jethover"):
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


def check_saber_contacts(title):
    folder = GAME / f"effects/{title}/saber"
    block = (folder / "saber_block.fx").read_text(encoding="utf-8")
    height = 10 if title == "jk3" else 1
    assert f"ravenRadial ( 6 6 {height} {height} )" in block
    assert f'count 1,2 start 0,0.1 effect "effects/{title}/deployables/smoke"' in block
    graph = "saber_cut" if title == "jk3" else "spark"
    cut = (folder / f"{graph}.fx").read_text(encoding="utf-8")
    assert f'soundShader "sound/{title}/saber/{graph}"' in cut
    bank = (GAME / f"sound/{title}_deployables.sndshd").read_text(encoding="utf-8")
    if title == "jk2":
        flesh = (folder / "blood_sparks.fx").read_text(encoding="utf-8")
        assert 'effect "effects/jk2/blaster/flesh_impact"' in flesh
        samples = [f"sound/jk2/ambience/spark{i}.wav" for i in range(1, 7)]
    else:
        assert 'effect "effects/jk3/deployables/black_smoke" effect "effects/jk3/deployables/smoke"' in cut
        for suffix, count in (("_25", "10,10"), ("_50", "20,20"), ("", "30,50")):
            flesh = (folder / f"blood_sparks{suffix}_mp.fx").read_text(encoding="utf-8")
            assert f"count {count} " in flesh
        samples = ["sound/jk3/weapons/explosions/cargoexplode.wav"]
    for sample in samples:
        assert sample in bank and (GAME / sample).is_file()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--publish", action="store_true",
                        help="Move receipt-verified native declarations to the sound directory")
    parser.add_argument("--melee-only", action="store_true", help="Check Academy melee without the separate deployable banks")
    args = parser.parse_args()
    sys.path.insert(0, str(ROOT / "tools/build"))
    if not args.melee_only:
        common = dict(attach="weapons/detpack/stick", loop="movers/doors/forcefield_lp",
                      on="movers/doors/forcefield_on", off="movers/doors/forcefield_off",
                      damage="effects/bumpfield", expire="effects/explode10", medpac="items/use_bacta",
                      seeker="chars/seeker/misc/hiss")
        academy = dict(jeton="chars/boba/jeton", jethover="chars/boba/jethover",
                       cloak="chars/shadowtrooper/cloak", decloak="chars/shadowtrooper/decloak")
        for title in ("jk2", "jk3"):
            cues = common | academy if title == "jk3" else common
            check_group(title, "deployables", {key: [path] for key, path in cues.items()}, args.publish)
            check_saber_contacts(title)
    check_group("jk3", "melee", {"punch": [f"punch{i}" for i in range(1, 5)],
                                 "kick": [f"kick{i}" for i in range(1, 6)]}, args.publish)
    impacts = (GAME / "effects/jk3/melee.fx").read_text(encoding="utf-8")
    graphs = dict(re.findall(r"^effect effects/jk3/melee/(\w+)\s*\{(.*?)(?=^effect |\Z)", impacts, re.M | re.S))
    assert set(graphs) == {"kick_impact", "kick_impact_silent", "punch_impact"}
    for key in ("kick_impact", "kick_impact_silent"):
        graph = graphs[key]
        for radius in (3, 10, 15):
            assert f"ravenCylinderRadial ( {radius} {radius} 0 0 )" in graph
        assert "ravenEvenBurst start 0,0 duration 0.2,0.2 ravenAcademyCount count 8,8" in graph
        assert ("soundShader" in graph) == (key == "kick_impact")
        assert "ravenRotationDelta -10 10 0" in graph
    assert "ravenRadial ( 3 3 3 3 )" in graphs["punch_impact"]
    assert 'ravenBurst soundShader "sound/jk3/melee/punch"' in graphs["punch_impact"]


if __name__ == "__main__":
    main()
