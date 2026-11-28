"""Run the native converter and saber-only brush damage check in the staged JKX runtime."""
import argparse
from pathlib import Path
import re
import sys

from q3_scene_native import fixture

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from convert_kejim_campaign import native_run


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("q4", type=Path)
    parser.add_argument("--visible", action="store_true")
    args = parser.parse_args()
    runtime = ROOT / ".install"
    profile = ROOT / ".tmp/jkx/test-profiles/charge-light"
    assets = ROOT / ".tmp/jkx-rebuild/bound-scene"
    if not (assets / "assets0.pk3").is_file():
        parser.error("This check uses the synthetic assets0.pk3 produced by q3_scene_native.py")
    source = assets / "saber-only.bsp"
    source.write_bytes(fixture(runner_entities=True, breakable_flags=16))
    stem = "saber_only_fixture"
    relative = "q3convert/" + stem
    game = runtime / "jkx"
    scratch = profile / "jkx"
    scene = game / "maps" / (relative + ".map")

    def outputs(base):
        for directory in ("maps/q3convert", "materials/jk2", "models/jk2", "sound/jk2", "source/jk2"):
            for output in (base / directory).glob(stem + "*"):
                if output.is_file() and output.resolve().is_relative_to(base) and output.name[len(stem):len(stem)+1] in (".", "_"):
                    yield output
        for index in (0, 1):
            for output in (base / "textures/jk2" / f"{stem}_m{index}").glob("image_*.tga"):
                if output.resolve().is_relative_to(base):
                    yield output

    for base in (scratch, game):
        for output in outputs(base):
            output.unlink()

    def publish():
        for output in outputs(scratch):
            dest = game / output.relative_to(scratch)
            dest.parent.mkdir(parents=True, exist_ok=True)
            output.replace(dest)

    def run(label, commands, visible=False):
        label = "saber-only-" + label
        (profile / (label + "-process.log")).unlink(missing_ok=True)
        return native_run(runtime / "openQ4-client_x64.exe", runtime, args.q4.resolve(), profile,
                          ROOT / ".tmp/jkx/runtime-cache", label, commands, 150, visible=visible)

    run("convert", ["+jkxQ3Convert", "scene", str(source), "0", stem, str(assets), "jk2-runners"])
    publish()
    match = re.search(r'"classname" "breakable"\n"name" "(\w+)"([^}]+)', scene.read_text())
    assert match and all(field in match[2] for field in ('"damage_filter" "saber"', '"source_target" "breakable_done"'))
    name = match[1]
    run("dmap", ["+dmap", "shadowOpt", "1", "maps/" + relative])
    publish()
    assert scene.with_suffix(".proc").is_file() and scene.with_suffix(".cm").is_file()
    trace = run("damage", ["+set", "developer", "1", "+set", "r_windowWidth", "1920", "+set", "r_windowHeight", "1080",
                           "+set", "com_skipLoadingContinue", "1", "+devmap", relative, "+wait", "10", "+testMission", name,
                           "+damage", name, "3", "damage_bryar_player", "+wait", "10", "+testMission", name,
                           "+damage", name, "12", "damage_saber_brush", "+wait", "10", "+testMission", name], args.visible)
    states = re.findall(rf"^testMission: name={name} health=(-?\d+) hidden=(\d+) contents=(\d+)", trace, re.M)
    assert len(states) == 3 and states[0] == states[1] and states[0][:2] == ("10", "0") and int(states[0][2]) != 0, states
    assert states[2] == ("-2", "1", "0"), states
    print(f"{name} before damage, after Bryar, after saber (health, hidden, contents): {states}")


if __name__ == "__main__":
    main()
