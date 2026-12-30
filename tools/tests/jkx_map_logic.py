# Copyright (C) 2026 JKX
"""Exercise mapvalidator --logic without retail inputs or a running game."""
import argparse
import csv
from pathlib import Path
import struct
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[2]
COLUMNS = "title map entity class flags field expected owner binding status severity reason".split()


def entity(**fields):
    return "{\n" + "".join(f'"{key}" "{value}"\n' for key, value in fields.items()) + "}\n"


def run(tool, root, title, source, export, script):
    source = source.encode("ascii") + b"\0"
    header = bytearray(152)
    struct.pack_into("<4sIII", header, 0, b"RBSP", 1, 152, len(source))
    struct.pack_into("<II", header, 8 + 7 * 8, 152 + len(source), 40)  # world model
    (root / "source.bsp").write_bytes(header + source + bytes(40))
    (root / "export.map").write_text(export, encoding="ascii")
    (root / "linked.script").write_text(script, encoding="ascii")
    (root / "programs.txt").write_text(f"scripts/{title}/test.script\n", encoding="ascii")
    profiles = ("stormtrooper", "cinematic2_kyle_with_props", "cin_sample_jaden", "cin_jaden",
                "academy_player_double", "cin_sample_jan")
    (root / "declarations.def").write_text("".join(f"entityDef {name} {{\n}}\n" for name in profiles), encoding="ascii")
    report = root / "report.tsv"
    report.unlink(missing_ok=True)
    subprocess.run([tool, "--logic", title, "sample", "source.bsp", "export.map", "linked.script",
                    "programs.txt", report.name, "declarations.def"], cwd=root, check=True, timeout=30)
    with report.open(encoding="utf-8", newline="") as stream:
        reader = csv.DictReader(stream, delimiter="\t")
        if reader.fieldnames != COLUMNS:
            raise AssertionError(reader.fieldnames)
        return list(reader)


def check(tool, root, *, title="jk2", triggered=False, alias="friend", callback=True, chain="run_test",
          count=None, overrides=None, issues=(), cinematic=False, duplicate=False):
    world = entity(classname="worldspawn")
    gate = "start_friend" if triggered else ""
    source = (
        world
        + entity(classname="NPC_Stormtrooper", NPC_targetname="friend", targetname=gate,
                 spawnflags=256, spawnscript="test", parm3="patrol", **({} if count is None else {"count": count}))
        + entity(classname="target_scriptrunner", targetname="run_test", usescript="test")
        + entity(classname="NPC_Stormtrooper", spawnscript="bs_search")
        + entity(classname="trigger_once", target=chain)
    )

    # A quoted material and comments containing braces must not leak into epairs.
    brush = '{\nbrushDef3\n{\n// }\n( 1 0 0 0 ) ( ( 1 0 0 ) ( 0 1 0 ) ) "textures/{test" 0 0 0\n}\n}\n'
    spawner = dict(classname="cinematic_actor_spawner" if cinematic else "combat_actor_spawner",
                   q3_source_entity=1, name="actor_gate", def_spawn_actor="stormtrooper",
                   spawn_actor_alias=alias, source_targetname=gate, source_spawnflags=256,
                   spawn_excluded_skills=1, spawn_function="icarus_spawn_1", source_spawn_script="scripts/test.ibi",
                   scriptName_SET_SPAWNSCRIPT="test")
    if not triggered:
        spawner["spawn_on_start"] = 1
    spawner.update(overrides or {})
    export = (
        "Version 3\n" + world[:-2] + brush + "}\n"
        + entity(**spawner)
        + (entity(**(spawner | {"name": "second_gate"})) if duplicate else "")
        # A helper under the same source ID cannot fill in a spawner's missing fields.
        + entity(classname="helper", q3_source_entity=1, source_targetname="start_friend", spawn_count=-1)
        + entity(classname="script_runner", q3_source_entity=2, source_targetname="run_test",
                 function="icarus_runner_2", source_script="scripts/test.ibi")
        + entity(classname="combat_actor_spawner", q3_source_entity=3, def_spawn_actor="stormtrooper",
                 spawn_on_start=1, behavior="bs_search", scriptName_SET_SPAWNSCRIPT="bs_search")
        + entity(classname="trigger_once", q3_source_entity=4, source_target=chain)
    )
    script = (
        "void icarus_register_runner_2( entity owner, entity keeper, string group ) {\n"
        '\towner.jkxRouteAffect( "friend", "runner_2:0", keeper, group );\n}\n'
        "void icarus_runner_2( entity owner ) {}\n"
    )
    if callback:
        script += "void icarus_spawn_1( entity owner ) {}\n"
    rows = run(tool, root, title, source, export, script)

    def expect(field, status, index=None):
        hits = [r for r in rows if r["field"] == field and (index is None or r["entity"] == str(index))]
        if len(hits) != 1 or hits[0]["status"] != status:
            raise AssertionError((field, status, index, rows))
        return hits[0]

    actor = expect("spawnscript", "matched" if callback else "missing", 1)
    if actor["flags"] != "256":
        raise AssertionError(actor)
    expect("spawnscript", "builtin", 3)
    expect("parm3", "missing", 1)
    expect("affect", "matched" if alias == "friend" and spawner.get("spawn_on_start") and not duplicate else "unresolved")
    expect("target", "matched" if chain == "run_test" else "unresolved", 4)
    expect("npc", "matched", 1)
    expect("scripted_npc", "matched", 1)
    fields = {"spawner", "source_targetname", "spawn_actor_alias", "spawn_on_start", "spawn_count", "def_spawn_actor"}
    findings = [(r["field"], r["status"]) for r in rows if r["field"] in fields]
    if sorted(findings) != sorted(issues):
        raise AssertionError((findings, issues, rows))


def behavior_slots(tool, root, title, direct):
    slots = {
        "spawnscript": "spawn_function", "usescript": "actor_use_function", "awakescript": "awakescript",
        "angerscript": "anger_function", "attackscript": "attack_function", "victoryscript": "victory_function",
        "lostenemyscript": "lostenemyscript", "painscript": "actor_pain_function", "fleescript": "fleescript",
        "deathscript": "death_function", "delayscript": "delayed_function", "blockedscript": "blocked_function",
        "ffirescript": "ffire_function", "ffdeathscript": "ffdeath_function", "mindtrickscript": "mindtrick_function",
    }
    world = entity(classname="worldspawn")
    names = dict.fromkeys(slots, "test")
    names.update(awakescript="BS_SEARCH", usescript=r"SCRIPTS\test.IBI")
    source = world + entity(classname="NPC_Stormtrooper", parm1="0", parm7="alpha beta", parm16="", **names)
    entry = ("jk3::" if title == "jk3" else "") + "icarus_spawn_1"
    fields = dict.fromkeys(slots.values(), entry)
    fields.update(name="actor", q3_source_entity=1, awakescript="bs_search",
                  source_parm1="0", source_parm7="alpha beta", source_parm16="")
    if direct:
        fields.update(classname="stormtrooper", source_script_targetname="")
    else:
        fields.update(classname="combat_actor_spawner", spawn_on_start=1, def_spawn_actor="stormtrooper")
    for key, name in names.items():
        if key != "mindtrickscript":
            fields["scriptName_SET_" + ("DELAYEDSCRIPT" if key == "delayscript" else key.upper())] = name
    script = """void icarus_spawn_1( entity owner ) {
        owner.jkxSetScriptField( "SET_COUNT", "4" );
        owner.jkxSetScriptField( "GET:SET_COUNT", "num" );
        owner.jkxSetScriptField( "SET_DELAYEDSCRIPT", "" );
        owner.jkxSetScriptField( "SET_USESCRIPT", "GET:SET_ANGERSCRIPT" );
        owner.setKey( "anger_function", "icarus_spawn_1" );
        owner.setKey( "awakescript", "bs_search" );
        owner.setKey( "scriptName_SET_ANGERSCRIPT", "test" );
    }
    """
    helper = entity(classname="helper", q3_source_entity=1, actor_use_function=entry, source_parm16="")
    export = "Version 3\n" + world + helper
    rows = run(tool, root, title, source, export + entity(**fields), script)
    verified = {r["field"] for r in rows if r["status"] in {"matched", "builtin"} and r["owner"] == "actor"}
    if verified != set(slots) | {"npc", "scripted_npc", "parm1", "parm7", "parm16"}:
        raise AssertionError(rows)
    if sorted(r["status"] for r in rows if r["field"] == "rebind") != ["builtin", "builtin", "matched", "unresolved"]:
        raise AssertionError(rows)
    if any(r["severity"] != "info" and r["field"] != "rebind" for r in rows):
        raise AssertionError(rows)

    fields.pop("actor_use_function")
    fields.pop("source_parm16")
    fields.update(source_parm2="0", source_parm7="alpha", scriptName_SET_DELAYEDSCRIPT="other", function=entry)
    if direct:
        fields["script_init"] = fields.pop("spawn_function")
    rows = run(tool, root, title, source, export + entity(**fields), script)
    missing = {r["field"] for r in rows if r["status"] == "missing"}
    if missing != {"parm2", "parm7", "parm16", "scriptName_SET_DELAYEDSCRIPT"}:
        raise AssertionError(rows)
    if not any(r["field"] == "usescript" and r["status"] == "unsupported" for r in rows):
        raise AssertionError(rows)
    if direct and not any(r["field"] == "spawnscript" and r["reason"] == "legacy direct script_init" for r in rows):
        raise AssertionError(rows)


def cast_bindings(tool, root, title):
    world = entity(classname="worldspawn")
    cinematic = "cinematic_actor_spawner"
    combat = "combat_actor_spawner"
    if title == "jk2":
        source = (world + entity(classname="NPC_Jan", spawnflags=224, NPC_targetname="pilot")
                  + entity(classname="NPC_Kyle", spawnflags=96, targetname="door", NPC_targetname="guide"))
        first = dict(classname="cinematic_jan", source_script_targetname="pilot")
        second = dict(classname=cinematic, def_spawn_actor="cinematic2_kyle_with_props",
                      spawn_actor_alias="guide", source_targetname="door")
    else:
        source = (world + entity(classname="NPC_Player", spawnflags=32, NPC_targetname="pilot")
                  + entity(classname="NPC_Player", targetname="door", NPC_targetname="guide"))
        first = dict(classname=cinematic, def_spawn_actor="cin_sample_jaden", spawn_actor_alias="pilot", spawn_on_start=1)
        second = dict(classname=combat, def_spawn_actor="academy_player_double",
                      spawn_actor_alias="guide", source_targetname="door")

    source += entity(classname="trigger_once", target="door")

    def findings():
        export = ("Version 3\n" + world + entity(name="first", q3_source_entity=1, **first)
                  + entity(name="second", q3_source_entity=2, **second)
                  + entity(classname="trigger_once", q3_source_entity=3, source_target="door"))
        rows = run(tool, root, title, source, export, "void main() {}\n")
        return {(r["owner"], r["field"]) for r in rows if r["severity"] != "info"}

    assert not findings()
    if title == "jk2":
        first.pop("source_script_targetname")
        first["classname"] = "cinematic_kyle"
        second.update(classname=combat, spawn_actor_alias="door")
        assert findings() == {("first", "source_script_targetname"), ("first", "cast_profile"),
                              ("second", "cast_owner"), ("second", "spawn_actor_alias")}
    else:
        first["def_spawn_actor"] = "cin_jaden"
        assert not findings()
        first.update(classname=combat, def_spawn_actor="cin_sample_jan")
        second.update(classname=cinematic, def_spawn_actor="cin_jaden")
        assert findings() == {(owner, field) for owner in ("first", "second")
                              for field in ("cast_owner", "cast_profile")}


def scene_bindings(tool, root, title):
    source = (entity(classname="worldspawn", spawnscript="test")
              + entity(classname="func_static", spawnscript="test", parm16="top")
              + entity(classname="func_door", usescript="test", target="pulse", closetarget="done")
              + entity(classname="waypoint", usescript="test")
              + entity(classname="target_scriptrunner", spawnscript="BS_WANDER")
              + entity(classname="target_relay", targetname="pulse")
              + entity(classname="target_relay", targetname="done"))
    namespace = "jk3::" if title == "jk3" else ""
    export = (entity(classname="worldspawn")
              + entity(classname="script_runner", q3_source_entity=0, world_spawn=1,
                       function=namespace + "icarus_runner_0")
              + entity(classname="func_mover", q3_source_entity=1, source_parm16="top",
                       entity_spawn_function=namespace + "icarus_spawn_1")
              + entity(classname="func_door", q3_source_entity=2, mover_use_function=namespace + "icarus_runner_2",
                       door_on_opening="pulse", door_on_closed="done")
              + entity(classname="target_relay", q3_source_entity=5, source_targetname="pulse")
              + entity(classname="target_relay", q3_source_entity=6, source_targetname="done"))
    script = "".join(f"void icarus_{entry}(entity owner) {{\n}}\n"
                     for entry in ("runner_0", "spawn_1", "runner_2"))

    def results(text):
        return {(r["entity"], r["field"]): r["status"] for r in run(tool, root, title, source, text, script)}

    rows = results(export)
    assert rows["0", "spawnscript"] == rows["1", "spawnscript"] == rows["2", "usescript"] == "matched", rows
    assert rows["1", "parm16"] == "matched" and rows["3", "usescript"] == "excluded"
    assert rows["4", "spawnscript"] == "external"
    assert rows["2", "target"] == rows["2", "closetarget"] == "matched"
    assert results(export.replace("door_on_closed", "door_on_opened"))["2", "closetarget"] == "unresolved"
    broken = results(export.replace("world_spawn", "unused").replace("icarus_spawn_1", "icarus_spawn_9"))
    assert broken["0", "spawnscript"] == "unsupported" and broken["1", "spawnscript"] == "missing"


def runner_bindings(tool, root, title):
    world = entity(classname="worldspawn")
    source = world + entity(classname="target_scriptrunner", targetname="door", usescript="absent")
    source += entity(classname="target_scriptrunner", spawnflags=128)
    receiver = dict(classname="script_runner", name="q3_runner_1", source_targetname="door",
                    q3_source_entity=1, scriptName_SET_USESCRIPT="absent", missing_use_script=1)
    empty = entity(classname="script_runner", name="q3_runner_2", q3_source_entity=2, inactive=1)

    def statuses(export, bsp=source):
        return [row["status"] for row in run(tool, root, title, bsp, world + export + empty, "\n")
                if row["field"] == "runner"]

    assert statuses(entity(**receiver)) == ["external", "excluded"]
    assert statuses("") == ["unresolved", "excluded"]
    assert statuses(entity(**(receiver | {"missing_use_script": 0}))) == ["unresolved", "excluded"]
    assert statuses(entity(**(receiver | {"source_targetname": "other"}))) == ["unresolved", "excluded"]
    assert statuses(entity(**(receiver | {"scriptName_SET_USESCRIPT": "test"})),
                    source.replace("absent", "test")) == ["unresolved", "excluded"]


def vehicle_bindings(tool, root, title):
    world = entity(classname="worldspawn")
    source = world + entity(classname="NPC_Droid_ATST", NPC_targetname="walker", spawnscript="test")
    source += entity(classname="NPC_Vehicle" if title == "jk3" else "NPC_Droid_ATST",
                     targetname="launch", deathscript="test")
    scope = "jk3::" if title == "jk3" else ""
    direct = entity(classname="academy_droid_atst" if title == "jk3" else "npc_droid_atst",
                    name="walker", q3_source_entity=1, source_script_targetname="walker",
                    scriptName_SET_SPAWNSCRIPT="test", vehicle_spawn_function=scope + "icarus_vehicle_spawn_1")
    spawned = entity(classname="vehicle_spawner", name="factory", q3_source_entity=2, source_targetname="launch",
                     scriptName_SET_DEATHSCRIPT="test", vehicle_death_function=scope + "icarus_vehicle_death_2")
    script = "void icarus_vehicle_spawn_1(entity owner) {}\nvoid icarus_vehicle_death_2(entity owner) {}\n"

    def results(export):
        return {r["field"]: r["status"] for r in run(tool, root, title, source, world + export, script)}

    rows = results(direct + spawned)
    assert rows["spawnscript"] == rows["deathscript"] == "matched", rows
    assert "scriptName_SET_SPAWNSCRIPT" not in rows and "scriptName_SET_DEATHSCRIPT" not in rows
    broken = results(direct.replace("vehicle_spawn_function", "spawn_function")
                     + spawned.replace("scriptName_SET_DEATHSCRIPT", "wrong_name"))
    assert broken["spawnscript"] == "unsupported" and broken["scriptName_SET_DEATHSCRIPT"] == "missing", broken


def trigger_bindings(tool, root, title):
    world = entity(classname="worldspawn")
    # PLAYER_ONLY wins over NPC_ONLY. Keep fire and MULTIPLE separate from
    # the three skill exclusions, NPC name, use button and facing direction.
    flags = 1 | 2 | 4 | 8 | 16 | 128 | 256 | 1024 | 2048
    source = (
        world
        + entity(classname="trigger_once", model="*1", spawnflags=flags, target="pulse", angle=90,
                 wait=2, delay=1.75, usescript="test", parm12="hello")
        + entity(classname="trigger_multiple", model="*2", spawnflags=512 | 16, target="pulse", target2="pulse",
                 team="TEAM_ENEMY", speed=0.25, wait=2, random=2, NPC_targetname="ally")
        + entity(classname="target_relay", targetname="pulse") * 2
        + entity(classname="trigger_multiple", model="*3", spawnflags=4, target="pulse", target2="pulse")
        + entity(classname="trigger_multiple", model="*4", soundSet="forest", noise="switch", radius=72)
    )
    common = dict(classname="trigger_multiple", brush_trigger=1, source_target="pulse")
    once = dict(common, q3_source_entity=1, name="switch", source_classname="trigger_once", source_spawnflags=flags,
                not_easy=1, not_hard=1, inactive=1, require_use=1, facing=1, trigger_angles="0 90 0",
                wait=-1, delay=1, source_parm12="hello", function=("jk3::" if title == "jk3" else "") + "icarus_runner_1")
    npc = dict(common, q3_source_entity=2, name="vol", source_classname="trigger_multiple", source_spawnflags=528,
               not_medium=1, npc_touch=1, noClient=1, npc_touch_name="ally", trigger_team=2 if title == "jk3" else 0,
               exit_target="pulse", exit_delay=0.25, wait=2, random=2)
    either = dict(common, q3_source_entity=5, name="any", source_classname="trigger_multiple", source_spawnflags=4,
                  require_use=1, actor_touch=1, anyTouch=1, wait=0, exit_target="pulse", exit_delay=1)

    local = dict(classname="trigger_multiple", brush_trigger=1, q3_source_entity=6, name="local",
                 source_classname="trigger_multiple", actor_touch=1, anyTouch=1, wait=0,
                 source_soundset="forest", snd_trigger="switch_shader", hide_radius=72)

    def findings(last=4):
        export = ("Version 3\n" + world + entity(**once) + entity(**npc) + entity(**either)
                  + entity(**local)
                  + entity(classname="target_relay", q3_source_entity=3, source_targetname="pulse")
                  + entity(classname="target_relay", q3_source_entity=last, source_targetname="pulse")
                  + entity(classname="helper", q3_source_entity=1, not_easy=1, function="icarus_runner_1"))
        rows = run(tool, root, title, source, export, "void icarus_runner_1( entity owner ) {}\n")
        return {(r["owner"], r["field"]) for r in rows if r["severity"] != "info"}

    assert not findings()
    # A duplicate target for source 3 cannot replace omitted source 4.
    assert findings(3) == {(name, "target_fanout") for name in ("switch", "vol", "any")} | {
        ("vol", "exit_fanout"), ("any", "exit_fanout")}
    once.pop("not_easy")
    once.pop("source_parm12")
    once.update(source_spawnflags=flags ^ 8, not_medium=1, inactive=0, require_use=0, trigger_angles="0 0 0",
                delay=1.75, wait=2, npc_touch=1, function="")
    npc.update(npc_touch_name="player", trigger_team=1, exit_delay=1, random=-98)
    either.pop("actor_touch")
    local.update(source_soundset="cave", snd_trigger="", hide_radius=70)
    assert findings() == {
        *(("switch", key) for key in ("not_easy", "source_spawnflags", "not_medium", "inactive", "require_use",
                                      "trigger_angles", "delay", "wait", "npc_touch", "function", "parm12")),
        *(("vol", key) for key in ("npc_touch_name", "trigger_team", "exit_delay", "random")),
        ("any", "actor_touch"),
        *(("local", key) for key in ("source_soundset", "snd_trigger", "hide_radius")),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mapvalidator", type=Path)
    tool = parser.parse_args().mapvalidator.resolve(strict=True)
    scratch = ROOT / ".tmp"
    scratch.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="map-logic-", dir=scratch) as work:
        for title in ("jk2", "jk3"):
            scene_bindings(tool, Path(work), title)
            runner_bindings(tool, Path(work), title)
            vehicle_bindings(tool, Path(work), title)
            trigger_bindings(tool, Path(work), title)
            cast_bindings(tool, Path(work), title)
            for direct in (True, False):
                behavior_slots(tool, Path(work), title, direct)
            for case in (
                {}, {"callback": False}, {"triggered": True}, {"chain": "missing"},
                {"alias": "", "issues": [("spawn_actor_alias", "missing")]},
                {"cinematic": True, "count": 0},
                {"triggered": True, "count": -1, "overrides": {"spawn_count": -1}},
                {"triggered": True, "count": 3, "overrides": {"spawn_count": 3}},
                {"triggered": True, "count": -1, "overrides": {"source_targetname": ""},
                 "issues": [("source_targetname", "missing"), ("spawn_count", "missing")]},
                {"cinematic": True, "triggered": True, "alias": "start_friend",
                 "overrides": {"source_targetname": "friend", "spawn_on_start": 1},
                 "issues": [("source_targetname", "missing"), ("spawn_actor_alias", "missing"),
                            ("spawn_on_start", "missing")]},
                {"count": 2, "overrides": {"spawn_count": 1, "spawn_on_start": 0, "def_spawn_actor": ""},
                 "issues": [("spawn_count", "missing"), ("spawn_on_start", "missing"), ("def_spawn_actor", "missing")]},
                {"duplicate": True, "issues": [("spawner", "unresolved")]},
            ):
                check(tool, Path(work), title=title, **case)


if __name__ == "__main__":
    main()
