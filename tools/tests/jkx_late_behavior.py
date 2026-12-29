# Copyright (C) 2026 JKX
"""Exercise late Q4 script linking, raw IBI rejection and saved compilation order."""
import argparse
from contextlib import ExitStack
from pathlib import Path
import re
import struct
import sys
import zlib

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run

DRIVER = """
void oldBehavior(entity owner) {
    sys.println("XC6_OLD");
}
void bindLate() {
    entity actor = sys.getEntity("late_probe");
    entity delayed = sys.getEntity("late_actor");
    actor.jkxSetScriptParm(1, "tests/xc6_missing");
    actor.jkxSetScriptField("SET_USESCRIPT", "GET:SET_PARM1");
    if (actor.getKey("function") != "") { return; }
    actor.jkxSetScriptParm(1, "tests/xc6_raw");
    actor.jkxSetScriptField("SET_USESCRIPT", "GET:SET_PARM1");
    if (actor.getKey("function") != "") { return; }
    actor.jkxSetScriptParm(1, "common/usable");
    actor.jkxSetScriptField("SET_USESCRIPT", "GET:SET_PARM1");
    if (actor.getKey("function") != "RETAIL_CALLBACK") { return; }
    sys.println("XC6_RETAIL");
    actor.jkxSetScriptParm(1, "tests/xc6_use");
    actor.jkxSetScriptField("SET_USESCRIPT", "GET:SET_PARM1");
    delayed.jkxSetScriptParm(1, "scripts/tests/xc6_delayed.ibi");
    delayed.jkxSetScriptField("SET_DELAYEDSCRIPT", "GET:SET_PARM1");
    if (actor.getKey("function") == "" || delayed.getKey("delayed_function") == "" ||
        actor.getKey("function") == delayed.getKey("delayed_function")) { return; }
    sys.println("XC6_BOUND");
}
void checkLate() {
    entity actor = sys.getEntity("late_probe");
    entity delayed = sys.getEntity("late_actor");
    string old = actor.getKey("function");
    actor.jkxSetScriptParm(1, "Tests/XC6_USE");
    actor.jkxSetScriptField("SET_USESCRIPT", "GET:SET_PARM1");
    if (old == "" || old != actor.getKey("function") || delayed.getKey("delayed_function") == "") { return; }
    sys.println("XC6_REUSED");
    delayed.setKey("delayScriptTime", "1");
}
"""


def late_program(path, academy, child=False):
    symbol = f"icarus_pk3_{zlib.crc32(path.encode('ascii')):08x}"
    label = Path(path).stem.upper()
    body = ""
    if child:
        body += f'void {symbol}_child(entity owner) {{ sys.println("XC6_CHILD"); }}\n'
    body += f'void {symbol}(entity owner) {{ sys.println("{label}");'
    if child:
        body += f" {symbol}_child(owner);"
    body += " }\n"
    if academy:
        body = "namespace jk3 {\n" + body + "}\n"
    return body.encode("ascii")


def run(base, mode, library):
    title = mode[:3]
    retail = f"scripts/{title}/common/usable.script"
    symbol = ("jk3::" if title == "jk3" else "") + f"icarus_pk3_{zlib.crc32(retail.encode('ascii')):08x}"
    driver = DRIVER.replace("RETAIL_CALLBACK", symbol)
    arena = mode == "jk3mp"
    label = "late_" + mode
    scene = {"jk2sp": "jk2/pit", "jk3sp": "jk3/yavin1b", "jk3mp": "jk3/late_contact"}[mode]
    npc = {"jk2sp": "luke", "jk3sp": "rosh_penin_noforce", "jk3mp": "jk3_arena_npc_luke"}[mode]
    commands = ["developer 1", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
                "com_showFPS 1", "com_showLightCount 1", "devmap " + scene, "waitMsec 8000",
                f"spawn {npc} name late_actor look_for_enemies 0", "wait 6",
                "spawn script_runner name late_probe function oldBehavior count 2", "wait 6",
                "testMission call bindLate configs/xc6.script", "wait 6"]
    if arena:
        # testMission is SP only. Enter through an ordinary server runner.
        commands[-2:] = ["spawn script_runner name binder function bindArena count 1", "wait 5",
                          "trigger binder", "waitMsec 600"]
    else:
        commands += ["saveGame " + label, "wait 15", "loadGame " + label, "wait 20"]
        commands += ["testMission call checkLate", "waitMsec 600"]
    commands += ["trigger late_probe", "waitMsec 500", "quit"]
    with ExitStack() as stack:
        def supply(name, contents):
            path = PROFILE / "jkx" / name
            path.parent.mkdir(parents=True, exist_ok=True)
            with path.open("xb") as stream:
                stack.callback(path.unlink)
                stream.write(contents)

        prefix = f"scripts/{title}/tests/"
        if library:
            supply(retail, (library / retail).read_bytes())
        # A valid old IBI-only program must not be accepted as a late binding.
        value = b"XC6_RAW\0"
        supply(prefix + "xc6_raw.ibi", b"IBI\0" + struct.pack("<fIIBII", 1.57, 29, 1, 0, 4, len(value)) + value)
        for name in ("xc6_use", "xc6_delayed"):
            path = prefix + name + ".script"
            supply(path, late_program(path, title == "jk3", child=name == "xc6_use"))
        if arena:
            original = RUNTIME / "jkx/maps/jk3/pit_mp_contact.map"
            data = original.read_bytes().replace(b'"classname" "worldspawn"',
                                                  b'"classname" "worldspawn"\n"arena_script" "1"', 1)
            supply("maps/" + scene + ".map", data)
            for ext in (".cm", ".proc"):
                supply("maps/" + scene + ext, original.with_suffix(ext).read_bytes())
            driver += "void bindArena(entity owner) { bindLate(); checkLate(); }\n"
            supply("maps/" + scene + ".script", driver.encode("ascii"))
        else:
            supply("configs/xc6.script", driver.encode("ascii"))
        supply("configs/xc6.cfg", ("\n".join(commands) + "\n").encode("ascii"))
        (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, base.resolve(strict=True), PROFILE,
                         ROOT / ".tmp/jkx/runtime-cache", label,
                         ["+set", "s_noSound", "1", "+set", "r_screen", "1", "+set", "r_mode", "-1",
                          "+set", "r_windowWidth", "1280", "+set", "r_windowHeight", "720",
                          "+set", "in_mouse", "0", "+exec", "configs/xc6.cfg"], 180,
                         render_api="vulkan", arena_mode="DM" if arena else None)
    # The startup watermark excludes both the shared root and its event include.
    # A successful callback alone could also come from a failed load retaining the old VM.
    if not arena:
        _, loaded, replay = log.replace("\\", "/").partition("Game Map Init SaveGame")
        if not loaded or not re.search(r"Compiled '[^']*scripts/" + title + r"/common/usable\.script'", replay):
            raise RuntimeError(f"No restored retail callback in {label}.log")
        if re.search(r"Compiled '[^']*scripts/common/icarus(?:_events)?\.script'", replay):
            raise RuntimeError(f"Startup library replayed as a saved file in {label}.log")
    observed = re.findall(r"^XC6_(\w+)", log, re.M)
    print(mode, observed)
    if observed != ["RETAIL", "BOUND", "REUSED", "DELAYED", "USE", "CHILD"]:
        raise RuntimeError(f"Incorrect late callback sequence in {label}.log")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("q4", type=Path)
    parser.add_argument("mode", choices=("jk2sp", "jk3sp", "jk3mp"))
    parser.add_argument("--library", type=Path, help="Test native loose converter output before publication")
    args = parser.parse_args()
    run(args.q4, args.mode, args.library)
