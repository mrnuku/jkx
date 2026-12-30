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
    ).encode("ascii") + b"\0"
    header = bytearray(152)
    struct.pack_into("<4sIII", header, 0, b"RBSP", 1, 152, len(source))
    struct.pack_into("<II", header, 8 + 7 * 8, 152 + len(source), 40)  # world model
    (root / "source.bsp").write_bytes(header + source + bytes(40))

    # A quoted material and comments containing braces must not leak into epairs.
    brush = '{\nbrushDef3\n{\n// }\n( 1 0 0 0 ) ( ( 1 0 0 ) ( 0 1 0 ) ) "textures/{test" 0 0 0\n}\n}\n'
    spawner = dict(classname="cinematic_actor_spawner" if cinematic else "combat_actor_spawner",
                   q3_source_entity=1, name="actor_gate", def_spawn_actor="stormtrooper",
                   spawn_actor_alias=alias, source_targetname=gate, source_spawnflags=256,
                   spawn_excluded_skills=1, spawn_function="icarus_spawn_1", source_spawn_script="scripts/test.ibi")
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
                 spawn_on_start=1, behavior="bs_search")
        + entity(classname="trigger_once", q3_source_entity=4, source_target=chain)
    )
    (root / "export.map").write_text(export, encoding="ascii")
    script = (
        "void icarus_register_runner_2( entity owner, entity keeper, string group ) {\n"
        '\towner.jkxRouteAffect( "friend", "runner_2:0", keeper, group );\n}\n'
        "void icarus_runner_2( entity owner ) {}\n"
    )
    if callback:
        script += "void icarus_spawn_1( entity owner ) {}\n"
    (root / "linked.script").write_text(script, encoding="ascii")
    (root / "programs.txt").write_text(f"scripts/{title}/test.script\n", encoding="ascii")
    (root / "declarations.def").write_text("entityDef stormtrooper {\n}\n", encoding="ascii")
    report = root / "report.tsv"
    report.unlink(missing_ok=True)
    subprocess.run([tool, "--logic", title, "sample", "source.bsp", "export.map", "linked.script",
                    "programs.txt", report.name, "declarations.def"], cwd=root, check=True, timeout=30)
    with report.open(encoding="utf-8", newline="") as stream:
        reader = csv.DictReader(stream, delimiter="\t")
        if reader.fieldnames != COLUMNS:
            raise AssertionError(reader.fieldnames)
        rows = list(reader)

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


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mapvalidator", type=Path)
    tool = parser.parse_args().mapvalidator.resolve(strict=True)
    scratch = ROOT / ".tmp"
    scratch.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="map-logic-", dir=scratch) as work:
        for title in ("jk2", "jk3"):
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
