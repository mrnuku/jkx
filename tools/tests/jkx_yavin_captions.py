# Copyright (C) 2026 JKX
"""Verify Yavin caption tables and staged shader links without playing videos."""
import argparse
import json
from pathlib import Path
import re
import zipfile

ROOT = Path(__file__).resolve().parents[2]
slots = (ROOT / "src/tools/q3converter/Q3AcademyCaptions.inc").read_text()
CAPTION_KEYS = {ref: f"#str_{91100000 + i}" for i, ref in enumerate(
    re.findall(r'YAVIN_CAPTION\( "\w+", "(\w+)" \)', slots))}


# Retail has 204 paired dialogue samples outside misc/. 01jak006 has
# a caption but no paired recording. Four other lines recur in both maps.
JADEN_PAIRS = 204


def check_jaden_bank(voice, shaders, lips):
    source = "sound/jk3/chars/jaden_male/"
    if voice.count(f'"dialogue_source" "{source}"') != 1:
        raise ValueError("Missing original Jaden sample prefix")
    pairs = re.findall(r'"(sound/jk3/[^"]+)" "([^"]+)"', voice)
    blocks = re.findall(r"^(sound/jk3/\S+)\s*\{([^}]+)\}", shaders, re.M)
    bindings, sounds = dict(pairs), dict(blocks)
    if not (len(pairs) == len(bindings) == len(blocks) == len(sounds) == JADEN_PAIRS):
        raise ValueError("Incomplete or duplicated Jaden voice bank")
    for primary, alternate in pairs:
        ref = primary.removeprefix(source).removesuffix(".wav")
        if (primary != f"{source}{ref}.wav" or "/" in ref or
                alternate != f"sound/jk3/chars/jaden_fmle/{ref}" or
                re.findall(r"sound/\S+\.wav", sounds.get(alternate, "")) != [alternate + ".wav"]):
            raise ValueError(f"Incorrect Jaden sample binding for {primary}")
    captions = re.findall(r'lipSync (\S+)\s*\{\s*text "(#str_\d+)"\s*\}', lips)
    translated = dict(captions)
    if len(captions) != len(translated) or not translated.keys() <= sounds.keys():
        raise ValueError("Duplicate or unknown Jaden caption shader")
    for ref, key in CAPTION_KEYS.items():
        if ref.startswith("01JAK") and ref != "01JAK006":
            shader = bindings.get(f"{source}{ref.lower()}.wav")
            if translated.get(shader) != key:
                raise ValueError(f"Missing Jaden caption for {ref}")
    return bindings


def check():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--staged", action="store_true")
    args = parser.parse_args()
    game = ROOT / ".install/jkx"
    retail = "english french german spanish".split()
    extra = "brazilian chinese czech hungarian italian japanese korean polish russian turkish ukrainian".split()
    expected = set(CAPTION_KEYS.values())
    assert len(expected) == 62
    for language in retail + extra:
        if language in retail:
            raw = (game / f"strings/{language}_jk3_captions.lang").read_bytes()
        else:
            name = f"strings/{language}_jkx_captions.lang"
            raw = (ROOT / "content/jkx" / name).read_bytes()
            if args.staged:
                with zipfile.ZipFile(game / "jkx.pk4") as package:
                    assert package.read(name).splitlines() == raw.splitlines(), language
        entries = re.findall(r'^\s*"(#str_9110\d+)"\s+(".+")\s*$', raw.decode("utf-8-sig"), re.M)
        assert len(entries) == 62 and set(dict(entries)) == expected, language
        for key, value in entries:
            assert json.loads(value).strip() not in ("", "#same"), (language, key)
    print("15 languages x 62 references")
    if args.staged:
        voice = (game / "def/jk3_jaden_fmle_voice.def").read_text()
        shaders = (game / "sound/jk3_jaden_fmle.sndshd").read_text()
        lips = (game / "lipsync/jk3_jaden_fmle.lipsync").read_text()
        female = check_jaden_bank(voice, shaders, lips)
        for shader in female.values():
            assert (game / f"{shader}.wav").is_file(), shader
        for stem in ("yavin1", "yavin1b"):
            script = (game / f"maps/jk3/{stem}.script").read_text()
            markers = re.findall(r"^// ICARUS sample (\S+) (\S+)$", script, re.M)
            for cue, ref in markers:
                if ref.lower().startswith("01jak"):
                    sample = f"sound/jk3/chars/jaden_male/{ref.lower()}.wav"
                    declaration = (game / f"sound/jk3_{Path(cue).name}.sndshd").read_text()
                    assert declaration.split()[:2] == [cue, "{"] and sample in declaration.split(), cue
                    assert sample in female and (game / sample).is_file(), cue
            wanted = {k: CAPTION_KEYS[v.upper()] for k, v in markers if v.upper() in CAPTION_KEYS}
            decls = (game / f"lipsync/jk3_{stem}_captions.lipsync").read_text()
            pairs = re.findall(r'lipSync (\S+)\s*\{\s*text "(\S+)"\s*\}', decls)
            assert wanted and len(wanted) == len(pairs) and wanted == dict(pairs), stem
            print(stem, len(pairs), "bindings,", len(set(wanted.values())), "unique captions")
        print(len(female), "female Jaden dialogue bindings")


if __name__ == "__main__":
    check()
