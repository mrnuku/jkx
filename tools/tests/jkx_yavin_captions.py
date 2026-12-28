# Copyright (C) 2026 JKX
"""Verify Yavin caption tables and staged shader links without playing videos."""
import argparse
import json
from pathlib import Path
import re
import sys
import zipfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
slots = (ROOT / "src/tools/q3converter/Q3AcademyCaptions.inc").read_text()
CAPTION_KEYS = {ref: f"#str_{91100000 + i}" for i, ref in enumerate(
    re.findall(r'YAVIN_CAPTION\( "\w+", "(\w+)" \)', slots))}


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
        female = {}
        shaders = (game / "sound/jk3_jaden_fmle.sndshd").read_text()
        for stem in ("yavin1", "yavin1b"):
            script = (game / f"maps/jk3/{stem}.script").read_text()
            markers = re.findall(r"^// ICARUS sample (\S+) (\S+)$", script, re.M)
            for cue, ref in markers:
                if ref.lower().startswith("01jak"):
                    alternate = cue + "_fmle"
                    sample = f"sound/jk3/chars/jaden_fmle/{ref.lower()}.wav"
                    match = re.search(rf"^{re.escape(alternate)}\s*\{{([^}}]*)\}}", shaders, re.M)
                    assert match and sample in match[1].split() and (game / sample).is_file(), cue
                    female[cue] = alternate
            wanted = {k: CAPTION_KEYS[v.upper()] for k, v in markers if v.upper() in CAPTION_KEYS}
            decls = (game / f"lipsync/jk3_{stem}_captions.lipsync").read_text()
            pairs = re.findall(r'lipSync (\S+)\s*\{\s*text "(\S+)"\s*\}', decls)
            assert wanted and len(wanted) == len(pairs) and wanted == dict(pairs), stem
            print(stem, len(pairs), "bindings,", len(set(wanted.values())), "unique captions")
        voice = (game / "def/jk3_jaden_fmle_voice.def").read_text()
        assert female and dict(re.findall(r'"(sound/jk3/[^"]+)" "([^"]+)"', voice)) == female
        print(len(female), "female Jaden dialogue bindings")


if __name__ == "__main__":
    check()
