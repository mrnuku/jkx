# Copyright (C) 2026 JKX
"""Test campaign scripted weapon grants, yaw locks, Academy hilts and Outcast chair transfer."""
import argparse
from contextlib import ExitStack
from hashlib import file_digest
from pathlib import Path
import re
import time

from jkx_late_behavior import PROFILE, ROOT, RUNTIME, native_run

UNIT = """
scriptEvent float jkxSetScriptField(string field, string value);
void xcGrant(entity receiver, string order, string label) {
    receiver.setKey("balance_ammo_emplaced","-5");
    receiver.setKey("ammo_emplaced","7");
    receiver.jkxSetScriptField("VALUE:L:SET_WEAPON",order);
    if (receiver.getIntKey("ammo_emplaced") == 999 && receiver.getKey("balance_ammo_emplaced") == "") {
        sys.println("XC67_" + label);
    }
}
void xcStart() {
    entity probe = sys.getEntity("xc_actor");
    $player1.jkxSetScriptField("VALUE:L:SET_LOCKYAW","227");
    probe.jkxSetScriptField("VALUE:L:SET_LOCKYAW","227");
    xcGrant($player1,"WP_EMPLACED_GUN","player");
    xcGrant(probe,"WP_EMPLACED_GUN","actor");
    $player1.setKey("lock_player_weapons","1");
    xcGrant($player1,"WP_ATST_MAIN","locked");
    $player1.setKey("lock_player_weapons","0");
    xcGrant(probe,"WP_ATST_MAIN","main");
    xcGrant(probe,"WP_ATST_SIDE","side");
    xcGrant($player1,"WP_ATST_SIDE","pside");
}
void xcTurned() {
    entity probe = sys.getEntity("xc_actor");
    if ($player1.getFloatKey("lock_yaw") == -133 && probe.getFloatKey("lock_yaw") == -133 && probe.getIntKey("yaw_locked")) {
        sys.println("XC67_turn");
    }
    probe.jkxSetScriptField("VALUE:L:SET_LOCKYAW","off");
    $player1.jkxSetScriptField("VALUE:L:SET_LOCKYAW","off");
    if ($player1.getKey("lock_yaw") == "" && probe.getIntKey("yaw_locked") == 0) {
        sys.println("XC67_unlock");
    }
}
"""
SABER = """
void xcHilts() {
    entity probe = sys.getEntity("xc_actor");
    $player1.jkxSetScriptField("VALUE:L:SET_SABER1","single_2");
    $player1.jkxSetScriptField("VALUE:L:SET_SABER2","single_3");
    probe.jkxSetScriptField("VALUE:L:SET_SABER1","single_2");
    probe.jkxSetScriptField("VALUE:L:SET_SABER2","single_3");
    if ($player1.getKey("sab_primary") == "single_2" && $player1.getKey("sab_secondary") == "single_3" &&
        probe.getKey("saber") == "single_2" && probe.getKey("saber2") == "single_3") {
        sys.println("XC67_hilts");
    }
}
void xcClear() {
    entity probe = sys.getEntity("xc_actor");
    $player1.jkxSetScriptField("VALUE:L:SET_SABER2","dual_1");
    probe.jkxSetScriptField("VALUE:L:SET_SABER2","dual_1");
    if ($player1.getKey("sab_primary") == "single_2" && $player1.getKey("sab_secondary") == "" &&
        probe.getKey("saber") == "single_2" && probe.getKey("saber2") == "") {
        sys.println("XC67_clear");
    }
}
"""
CHAIR = """
void xcChair() {
    entity probe = sys.getEntity("xc_actor");
    probe.setKey("ammo_emplaced","0");
    probe.enterVehicle(sys.getEntity("xc_gun"));
}
void xcAttack() {
    entity probe = sys.getEntity("xc_actor");
    if (probe.getIntKey("ammo_emplaced") == 31) { sys.println("XC67_mounted"); }
    xcGrant(probe,"WP_EMPLACED_GUN","seated");
    probe.jkxSetScriptField("VALUE:L:SET_FIRE_WEAPON","true");
}
void xcLeave() {
    entity probe = sys.getEntity("xc_actor");
    entity chair = sys.getEntity("xc_gun");
    float shots = chair.getIntKey("emplaced_shots");
    sys.println("XC67 SHOTS " + shots + " AMMO " + probe.getIntKey("ammo_emplaced"));
    if (shots > 0 && probe.getIntKey("ammo_emplaced") == 999 - shots) { sys.println("XC67_fired"); }
    probe.jkxSetScriptField("VALUE:L:SET_FIRE_WEAPON","false");
    probe.exitVehicle(1);
}
void xcTransfer() {
    $player1.setKey("ammo_emplaced","0");
    $player1.enterVehicle(sys.getEntity("xc_gun"));
}
void xcRelease() {
    if ($player1.getIntKey("ammo_emplaced") == 31) { sys.println("XC67_transfer"); }
    $player1.setKey("lock_player_weapons","1");
    xcGrant($player1,"WP_EMPLACED_GUN","seatlocked");
    $player1.setKey("lock_player_weapons","0");
    $player1.exitVehicle(1);
}
void xcReserve() {
    if ($player1.getIntKey("ammo_emplaced") == 999) { sys.println("XC67_reserve"); }
}
"""


def verify(log, mode, chair):
    expected = "player actor locked main side pside turn unlock"
    if mode == "jk3sp":
        expected += " hilts clear"
    elif chair:
        expected += " mounted seated shots fired vehicle1 transfer seatlocked vehicle0 reserve"
    expected += " DONE"
    # Interleave native reports with script markers to check the seat before
    # release and after exit independently of the script's reserve checks.
    markers = []
    for line in log.splitlines():
        if line.startswith("XC67_"):
            markers.append(line[5:].strip())
        elif line.strip() == "XC67DONE":
            markers.append("DONE")
        elif line.startswith("XC67 SHOTS"):
            result = re.fullmatch(r"XC67 SHOTS (\d+) AMMO (\d+)", line.strip())
            if not result or int(result[1]) <= 0 or int(result[1]) + int(result[2]) != 999:
                raise RuntimeError(f"Incorrect NPC shot accounting in {line}")
            print(mode, "shots", result[1], "reserve", result[2])
            markers.append("shots")
        elif line.startswith("openq4_viewReport:"):
            seat = re.search(r"\bvehicle ([01])\b", line)
            if not seat:
                raise RuntimeError(f"Missing vehicle state in {line}")
            markers.append("vehicle" + seat[1])
    if markers != expected.split():
        raise RuntimeError(f"{mode} expected {expected}, observed {markers}")
    print(mode, " ".join(markers))


def trial(q4, mode, profile, chair):
    academy = mode == "jk3sp"
    chair = chair and not academy
    label = f"xc67_{mode}_{time.time_ns()}"
    script = UNIT + (SABER if academy else CHAIR if chair else "")
    m = "jk3/yavin1b" if academy else "jk2/pit"
    for ext in (".map", ".cm", ".proc"):
        (RUNTIME / "jkx/maps" / (m + ext)).resolve(strict=True)
    npc = "rosh_penin_noforce" if academy else "luke"
    position = "294 -4843 990" if academy else "740 -1220 36"
    cmd = ["developer 1", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
           "com_showFPS 1", "com_showLightCount 1", "devmap " + m, "waitMsec 10800", "notarget", "god"]
    if not academy:
        cmd += ["remove tavion", "wait 6"]
    else:
        cmd += ['spawn func_static name xc_floor angle 0 origin "294 -4843 900" mins "-1200 -1200 -10" maxs "1200 1700 0" solid 1']
    cmd += [f"setviewpos {position} 0 90 0", "waitMsec 600", "give all", "testWeaponScope weapon_saber",
            "pm_thirdPerson 1", "waitMsec 600", f"spawn {npc} name xc_actor look_for_enemies 0 neverDormant 1",
            "waitMsec 350", f"testMission call xcStart configs/{label}.script", "waitMsec 250",
            f"setviewpos {position} 0 180 0", "waitMsec 500", "testMission player1", "testMission call xcTurned", "wait 6"]
    if academy:
        cmd += ["testMission call xcHilts", "waitMsec 300", "testMission xc_actor", "testMission player1",
                "testMission call xcClear", "waitMsec 300", "testMission player1"]
    if chair:
        (RUNTIME / "jkx/def/jk2_kejim_post_emplaced.def").resolve(strict=True)
        cmd += ['spawn emplaced name xc_gun origin "500 -1220 36" angle 180 model jk2_kejim_post_emplaced_model def_emplaced jk2_kejim_post_emplaced_binding def_emplaced_projectile jk2_kejim_post_emplaced_projectile emplaced_ammo 31',
                "waitMsec 750", "testMission call xcChair", "waitMsec 600", "testMission call xcAttack",
                "waitMsec 1550", "testMission call xcLeave", "waitMsec 800", "testMission call xcTransfer",
                "waitMsec 650", "openq4_viewReport", "testMission call xcRelease", "waitMsec 700",
                "openq4_viewReport", "testMission call xcReserve", "wait 6"]
    cmd += ["echo XC67DONE", "quit"]
    with ExitStack() as stack:
        for ext, text in (("script", script), ("cfg", "\n".join(cmd) + "\n")):
            path = profile / "jkx/configs" / f"{label}.{ext}"
            path.parent.mkdir(parents=True, exist_ok=True)
            with path.open("x", encoding="ascii") as f:
                stack.callback(path.unlink)
                f.write(text)
        print(mode, profile / "jkx/logs" / (label + ".log"), flush=True)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True), profile,
                         ROOT / ".tmp/jkx/runtime-cache", label,
                         ["+set", "s_noSound", "1", "+set", "r_screen", "1", "+set", "r_mode", "-1",
                          "+set", "r_windowWidth", "1280", "+set", "r_windowHeight", "720",
                          "+set", "in_mouse", "0", "+set", "in_joystick", "0",
                          "+exec", f"configs/{label}.cfg"], 210, render_api="vulkan")
    verify(log, mode, chair)


def digest(path):
    with path.open("rb") as stream:
        return file_digest(stream, "sha256").hexdigest()


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("q4", type=Path, nargs="?")
    p.add_argument("--mode", choices=["jk2sp", "jk3sp"])
    p.add_argument("--profile", default=PROFILE, type=Path)
    p.add_argument("--chair", action="store_true", help="Exercise the converted Kejim Post gun in Pit")
    p.add_argument("--replay", type=Path, help="Verify one existing game log with --mode, without launching")
    args = p.parse_args()
    if args.replay:
        if args.q4 or not args.mode:
            p.error("--replay needs --mode and no Q4 directory")
        verify(args.replay.read_text(encoding="utf-8", errors="replace"), args.mode, args.chair)
        raise SystemExit(0)
    if not args.q4:
        p.error("Supply the Q4 directory for a live run")
    profile = args.profile.resolve(strict=True)
    if profile.parent != (ROOT / ".tmp/jkx/test-profiles").resolve() or not profile.is_dir():
        p.error("Use an existing isolated .tmp/jkx/test-profiles profile")
    linked = digest(ROOT / "builddir/content/jkx/jkx-game_x64.dll")
    if linked != digest(RUNTIME / "jkx/game_x64.dll"):
        p.error("Staged module does not match linked JKX")
    print("JKX SHA256", linked, flush=True)
    for mode in ([args.mode] if args.mode else ("jk2sp", "jk3sp")):
        trial(args.q4, mode, profile, args.chair)
