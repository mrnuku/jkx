"""Check SP actor flag defaults and script override lifetime on one mixed-title map."""
import argparse
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run


OBSERVER = """
void sampleFlags() {
    entity authored = sys.getEntity("authored");
    entity guest = sys.getEntity("guest");
    entity resident = sys.getEntity("resident");
    sys.println("SPAWN_FLAGS academy=" + resident.getKey("no_flee") + " guest=" + guest.getKey("no_flee")
                + " override=" + authored.getKey("no_flee") + ".");
}
void editFlags() {
    entity guest = sys.getEntity("guest");
    entity resident = sys.getEntity("resident");
    resident.jkxSetActor("SET_DONT_FLEE", 0);
    guest.jkxSetActor("SET_DONT_FLEE", 1);
}
"""


def commands(script):
    cmds = ["developer 1", "com_skipLoadingContinue 1", "com_showFPS 1", "com_showLightCount 1",
            "devmap jk3/yavin1b", "waitMsec 8000", "god", "notarget",
            'spawn func_static name floor_probe angle 0 origin "294 -4843 900" mins "-1200 -1200 -10" maxs "1200 1700 0" solid 1']
    for i, role in enumerate(("resident", "guest", "authored")):
        extra = ("", " title jk2", " no_flee 0")[i]
        cmds.append(f'spawn academy_reborn name {role} passive 1 ignore_enemies 1 origin "{200+i*140} -4600 905"{extra}')
    return cmds + ["waitMsec 800", "testMission guest", "testMission resident", f"testMission call sampleFlags configs/{script.name}", "wait 5",
                   "testMission call editFlags", "wait 5", "testMission call sampleFlags", "wait 5",
                   "saveGame p012_flags", "wait 15", "loadGame p012_flags", "wait 15",
                   "testMission call sampleFlags", "wait 5", "quit"]


def verify(log):
    states = re.findall(r"SPAWN_FLAGS academy=(\d?) guest=(\d?) override=(\d?)\.", log)
    print("Default, scripted and restored flags", states)
    assert states == [("1", "", "0"), ("0", "1", "0"), ("0", "1", "0")], states
    for actor, title in (("guest", "jk2"), ("resident", "jk3")):
        assert f"testMissionTitle: name={actor} mission=jk3 effective={title} model=academy_reborn_model" in log
    assert "Game Map Init SaveGame" in log
    assert "is a null entity" not in log


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    args = parser.parse_args()
    label = "p012_actor_flags"
    cfg = PROFILE / "jkx/configs" / (label + ".cfg")
    script = cfg.with_suffix(".script")
    cfg.parent.mkdir(parents=True, exist_ok=True)
    with script.open("x", encoding="ascii") as output:
        output.write(OBSERVER)
    try:
        with cfg.open("x", encoding="ascii") as output:
            output.write("\n".join(commands(script)) + "\n")
        try:
            (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
            log = native_run(RUNTIME / "openQ4-client_x64.exe", RUNTIME, args.q4.resolve(strict=True),
                             PROFILE, ROOT / ".tmp/jkx/runtime-cache", label, ["+exec", "configs/" + cfg.name],
                             240, cinematics=False, visible=True, render_api="vulkan")
        finally:
            cfg.unlink(missing_ok=True)
    finally:
        script.unlink(missing_ok=True)
    print(PROFILE / f"jkx/logs/{label}.log")
    verify(log)


if __name__ == "__main__":
    main()
