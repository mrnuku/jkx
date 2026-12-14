"""Verify the native Academy combat roster in the shared staged runtime."""
from pathlib import Path
import re


def roster():
    game = Path(__file__).resolve().parents[2] / ".install/jkx"
    defs = game / "def"
    profiles = (defs / "jk3_academy_reborn.def").read_text() + (defs / "jk3_duelists.def").read_text()
    sabers = set(re.findall(r"entityDef jk3_saber_(\w+)", (defs / "jk3_sabers.def").read_text()))
    actors = {}
    models = set()
    for name, body in re.findall(r"entityDef academy_(\w+)\s*\{([^}]*)\}", profiles):
        fields = dict(re.findall(r'"([^"]+)" "([^"]*)"', body))
        if name == "scepter_held":
            continue
        assert name not in actors and fields["npc_type"] == name
        assert fields["inherit"] == "humanoid_death" and fields["title"] == "jk3"
        assert fields["spawnclass"] == "jkxJedi"
        for key in ("saber", "saber2"):
            if key in fields:
                assert fields[key] in sabers
        if "saber" in fields:
            assert int(fields["saberStylesKnown"]) & (1 << int(fields["saber_style"]))
        model = fields["model"].removesuffix("_model")
        decl = (defs / f"jk3_{model}.def").read_text()
        assert "anim ik_pose " in decl and "anim BOTH_FORCE_RAGE " in decl
        mesh = re.search(r'^mesh (\S+)', decl, re.M)[1]
        assert (game / mesh).is_file()
        models.add(mesh)
        for gait in ("walk", "run"):
            path = re.search(rf'^anim {gait} "([^"]+)"', decl, re.M)[1]
            speed = int(re.fullmatch(rf"models/jk3/duelist_{gait}_(\d+).md5anim", path)[1])
            animation = (game / path).read_text()
            fps = int(re.search(r"frameRate (\d+)", animation)[1])
            frames = re.findall(r"^frame \d+ \{\n([-\d.]+)", animation, re.M)
            assert len(frames) > 1 and '"origin" -1 1 0' in animation
            assert abs(float(frames[-1]) * fps / (len(frames) - 1) - speed) < 0.01, path
            if name == "cultist_destroyer":
                assert speed == (72 if gait == "walk" else 230)
        actors[name] = fields
    assert len(actors) == 40 and len(models) == 18
    assert actors["tavion_scepter"]["scepter"] == "1"
    for joint in ("flash", "weapon"):
        assert f'"{joint}_joint"' in profiles
    for cue in ("beam", "slam", "loop", "recharge", "slam_warmup", "rage"):
        assert (game / f"sound/jk3/duelist_{cue}.wav").stat().st_size > 44
    assert all(f"anim BOTH_{anim} " in (defs / "jk3_duelist_tavion_new.def").read_text()
               for anim in ("SCEPTER_START", "SCEPTER_HOLD", "SCEPTER_STOP", "TAVION_SCEPTERGROUND"))
    assert actors["alora"]["npc_class"] == "reborn" and actors["alora_dual"]["npc_class"] == "alora"
    assert actors["reborn_dual"]["saber2"] == "reborn"
    assert actors["reborn_staff"]["saber_style"] == "7"
    assert actors["cultist_saber_all"]["saberStylesKnown"] == "14"
    assert actors["cultist_destroyer"]["npc_weapon"] == "wp_melee"
    print(len(actors), "Academy Jedi profiles,", len(models), "model and skin bindings")


def exchange(q4, role, skill, reload):
    from jkx_academy_force import PROFILE, ROOT, RUNTIME, native_run

    name = f"academy-combat-{role}-{skill}"
    cfg = PROFILE / "jkx/configs" / (name + ".cfg")
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1",
                "com_skipLoadingContinue 1", "d_saberBattleLog 1", "ai_debugActions *",
                f"g_skill {skill}", "devmap jk3/yavin1b", "waitMsec 10000", "notarget",
                'spawn academy_luke name teacher team 0 origin "304 -4770 475" angle 270 neverDormant 1',
                f'spawn academy_{role} name pupil team 1 origin "304 -4910 475" angle 90 neverDormant 1',
                "waitMsec 19000" if role == "cultist_destroyer" else "waitMsec 9500", "quit"]
    if role == "cultist_destroyer":
        commands[-4:-4] = ["god", "noclip", "setviewpos 363 -4660 678 0 0 0"]
        if reload:
            commands[-2:-1] = ["waitMsec 1350", "saveGame jedi_rage", "wait 15", "loadGame jedi_rage", "waitMsec 5400"]
    with cfg.open("x", encoding="ascii") as output:
        output.write("\n".join(commands) + "\n")
    try:
        (PROFILE / (name + "-process.log")).unlink(missing_ok=True)
        log = native_run(RUNTIME / "openQ4-client_x64.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", name, ["+exec", "configs/" + cfg.name],
                         180, visible=True)
    finally:
        cfg.unlink(missing_ok=True)
    assert "JEDI_OPENING_STYLE actor=teacher" in log and "JEDI_OPENING_STYLE actor=pupil" in log
    if role in {"reborn_dual", "alora_dual", "reborn_staff"}:
        style, index = (7, 1) if role == "reborn_staff" else (6, 8)
        assert f"actor=pupil style={style} index={index} " in log, name
    if role == "cultist_destroyer":
        commits = re.findall(r"JEDI_DESTROYER t=(\d+) actor=pupil commit distance=(-?[\d.]+) end=(\d+)", log)
        blasts = re.findall(r"JEDI_DESTROYER t=(\d+) actor=pupil explode health=(\d+)->(-?\d+)", log)
        positions = re.findall(r"DUEL_MOVE_STATE t=\d+ actor=pupil pos=\S+ (\S+)", log)
        assert any(float(y) > -4880 for y in positions), "run clip did not advance"
        if reload:
            assert re.search(r"actor=pupil commit .*Saved 'jedi_rage'.*loading a v\d+ savegame.*actor=pupil explode", log, re.S)
        print(name, commits, blasts)
        assert len(commits) == len(blasts) == 1
        assert int(commits[0][0]) < int(commits[0][2]) <= int(blasts[0][0])
        assert float(commits[0][1]) < 33 and int(blasts[0][1]) > int(blasts[0][2])
    print(name, "spawned", re.findall(r"JEDI_OPENING_STYLE actor=pupil.*", log))


if __name__ == "__main__":
    import argparse
    parser = argparse.ArgumentParser()
    parser.add_argument("--q4", type=Path)
    parser.add_argument("--role", choices=("reborn_new", "reborn_dual", "reborn_staff", "alora_dual",
                                          "tavion_scepter", "tavion_sith_sword", "cultist_destroyer"), default="reborn_new")
    parser.add_argument("--skill", type=int, choices=range(3), default=1)
    parser.add_argument("--reload", action="store_true", help="restore the committed Destroyer before detonation")
    args = parser.parse_args()
    if args.reload and args.role != "cultist_destroyer":
        parser.error("--reload requires --role cultist_destroyer")
    roster()
    if args.q4:
        exchange(args.q4, args.role, args.skill, args.reload)
