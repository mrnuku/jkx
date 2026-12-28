# Copyright (C) 2026 JKX
"""Compile retail Academy programs together and exercise the real movie session in isolation."""
import argparse
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from convert_yavin import CONVERT, PROFILE, RUNTIME, native_run

PROGRAMS = ("opening", "intro_skip", "intro_skip_b", "intro2_skip", "roshhelp", "rosh_died", "treefall1", "treefall3", "howlers_talk")
MOVIES = ("jk3_jk0101_sw", "jk3_ja01", "jk3_ja02")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--academy", type=Path, required=True)
    parser.add_argument("--movies", action="store_true")
    args = parser.parse_args()
    game = PROFILE / "jkx"
    unit = game / "configs/yavin_programs.script"
    cfg = unit.with_suffix(".cfg")

    def outputs():
        for directory, pattern in (("script/jk3", "checkyavin_*.script"), ("sound/jk3", "checkyavin_*.wav"),
                                   ("sound", "jk3_checkyavin_*.sndshd")):
            folder = game / directory
            if folder.resolve() != folder:
                raise RuntimeError(folder)
            yield from folder.glob(pattern)

    def run(label, commands):
        (PROFILE / f"{label}-process.log").unlink(missing_ok=True)
        return native_run(RUNTIME / "jkx.exe", RUNTIME, args.q4.resolve(strict=True),
                          PROFILE, ROOT / ".tmp/jkx/runtime-cache", label, commands, 240,
                          cinematics=True, visible=True)

    if unit.exists() or cfg.exists() or list(outputs()):
        raise FileExistsError("Yavin fixture already exists")
    commands = []
    for name in PROGRAMS:
        commands += CONVERT + ["icarus-translate", str(args.academy.resolve(strict=True)),
                               f"scripts/yavin1/{name}.ibi", f"checkyavin_{name}"]
    try:
        log = run("yavin-programs", commands + ["+quit"])
        if log.count("translated ICARUS") != len(PROGRAMS):
            raise RuntimeError("Review yavin-programs.log")
        scripts = [(game / f"script/jk3/checkyavin_{name}.script").read_text(encoding="ascii") for name in PROGRAMS]
        for marker in ('"SET_NO_ALERT_TALK", 0', 'setNamedEnemy( "player" )', '"anger_function", "jk3::icarus_checkyavin_roshhelp_run_', 'setNamedLeader( "player" )',
                       'owner.jkxMakeNonSolid()', 'rotationTag', 'jkxInsertAffect( "jedi_student11"',
                       'useNamedTarget( "end_level"', 'jkxScriptSignal( "tree1_cut", 1'):
            if not any(marker in script for script in scripts):
                raise ValueError(marker)
        for clip, delay in (("BOTH_CIN_10", "20.750"), ("BOTH_CIN_11", "4.900")):
            if not re.search(r'playBodyAnim\( "' + clip + r'" [^\n]+\n\s*sys\.wait\( ' + re.escape(delay), scripts[0]):
                raise RuntimeError(f"Implicit animation wait before {clip} dialogue")
        if "sys.wait( owner.startSoundShader" in scripts[0]:
            raise RuntimeError("Opening speech serialized over its explicit timeline")
        movies = re.findall(r'sys.jkxVideoPlay\( "(\w+)"', scripts[0])
        if sorted(movies) != sorted(MOVIES):
            raise ValueError(movies)
        scripts.append("namespace jk3 {\nvoid verifyPrograms() {")
        if args.movies:
            scripts.extend(f'    if ( !sys.jkxVideoPlay( "{name}" ) ) {{ return; }}' for name in MOVIES)
        scripts.append('    sys.println( "YAVIN_COMPILED" );\n}\n}')
        # testMission compiles another translation unit into the existing map VM.
        # Carry over include guards only for byte-identical shared declarations.
        loaded = (RUNTIME / "jkx/maps/jk3/yavin1b.script").read_text(encoding="ascii")
        guards = {}
        for match in re.finditer(r"^#ifndef (JKX_NATIVE_\w+)\n#define \1\n.*?^#endif", loaded, re.M | re.S):
            guards.setdefault(match[1], match[0])
        body = "\n".join(scripts)
        imports = []
        for name, declaration in guards.items():
            if f"#ifndef {name}\n" in body:
                if declaration not in body:
                    raise RuntimeError(f"Stale map VM declaration {name}")
                imports.append("#define " + name)
        unit.write_text("\n".join([*imports, body]), encoding="ascii")
        cfg.write_text("\n".join(["com_skipLoadingContinue 1", "developer 1", "com_skipModVideos 0",
                                  "devmap jk3/yavin1b", "waitMsec 3000",
                                  "testMission call jk3::verifyPrograms configs/yavin_programs.script",
                                  "waitMsec 114000" if args.movies else "waitMsec 500", "quit", ""]), encoding="ascii")
        log = run("yavin-compile-programs", ["+exec", "configs/" + cfg.name])
        if "YAVIN_COMPILED" not in log:
            raise RuntimeError("Review yavin-compile-programs.log")
        if args.movies:
            for event in ("START", "STOP"):
                if re.findall(rf"JKX_VIDEO_{event} name=(\w+)", log) != list(MOVIES):
                    raise RuntimeError(f"Unexpected {event} sequence")
            if re.findall(r"JKX_VIDEO_STOP name=(\w+) reason=complete ", log) != list(MOVIES):
                raise RuntimeError("Movie session ended before normal completion")
        print("Compiled", *PROGRAMS)
    finally:
        unit.unlink(missing_ok=True)
        cfg.unlink(missing_ok=True)
        for path in outputs():
            path.unlink()


if __name__ == "__main__":
    main()
