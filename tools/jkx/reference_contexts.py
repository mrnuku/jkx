# Copyright (C) 2026 JKX
"""Build and audit JKX reference compilation databases. No retail files are modified."""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import re
import shlex
import subprocess

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / ".tmp/reference-contexts"
OPENJK = ROOT / "references/OpenJK"
OUTCAST = ROOT / ".tmp/references/Jedi-Outcast"
ACADEMY = ROOT / ".tmp/references/academy-archive.git"
PROJECTS = {"game": "JK2_game", "cgame": "JK2_cgame", "ui": "ui", "botlib": "botlib"}


def configure():
    from clangd_rslvr.cmake import configure_cmake

    build = OUT / "openjk"
    query = build / ".cmake/api/v1/query/codemodel-v2"
    query.parent.mkdir(parents=True, exist_ok=True)
    query.touch()
    options = ["-DBuild" + name + "=ON" for name in ("JK2SPGame", "SPGame", "MPGame", "MPCGame", "MPUI")]
    options += ["-DBuild" + name + "=OFF" for name in (
        "MPEngine", "MPRdVanilla", "MPDed", "MPRend2", "SPEngine", "SPRdVanilla",
        "JK2SPEngine", "JK2SPRdVanilla", "Tests")]
    return configure_cmake(OPENJK, build, build_type="Release", extra_args=options)

# Only Release JK2 is reconstructed. Fail on unfamiliar directives on this pinned path.
TRANSLATIONS = {
    "/G6": "omitted Pentium Pro tuning",
    "/GX": "/EHsc",
    "/YX": "omitted automatic precompiled headers",
    "/FD": "omitted minimal rebuild dependencies",
}


def parse_dsp(text):
    """Select effective project and source options, ignoring Developer Studio BASE defaults."""
    flags, removed, files = [], [], {}
    source = None
    active = True
    for line in map(str.strip, text.splitlines()):
        if line.startswith(("!IF ", "!ELSEIF ")):
            match = re.fullmatch(r'!(?:ELSE)?IF\s+"\$\(CFG\)" == "([^"]+)"', line)
            if not match:
                raise ValueError(line)
            active = match[1].endswith(" - Win32 Release JK2")
        elif line == "!ENDIF":
            active = True
        elif line.startswith("!") and not line.startswith("!MESSAGE"):
            raise ValueError(line)
        elif line.startswith("SOURCE="):
            source = line[7:].strip('"').replace("\\", "/")
            if source in files:
                raise ValueError(f"Duplicate DSP member {source}")
            files[source] = {"excluded": False, "add": [], "remove": []}
        elif line == "# End Source File":
            source = None
        elif active and line.startswith("# PROP Exclude_From_Build "):
            files[source]["excluded"] = line.endswith(" 1")
        elif active and line.startswith(("# ADD CPP ", "# SUBTRACT CPP ")):
            add = line.startswith("# ADD")
            values = flags if add else removed
            if source:
                values = files[source]["add" if add else "remove"]
            values.extend(shlex.split(line.split(" CPP ", 1)[1]))
    if not flags:
        raise ValueError("Missing Release JK2 compiler flags")
    return flags, removed, files


def translate(flags):
    result = ["clang-cl", "--target=i686-pc-windows-msvc"]
    it = iter(flags)
    for flag in it:
        if flag in ("/D", "/I"):
            result.append(flag + next(it))
        elif flag in ("/nologo", "/W4", "/Zi", "/O2", "/c"):
            result.append(flag)
        elif flag == "/GX":
            result.append(TRANSLATIONS[flag])
        elif flag not in TRANSLATIONS:
            raise ValueError(f"Unknown legacy flag {flag}")
    return result


def reconstruct():
    build = OUT / "jk2mp"
    commands, reports = [], {}
    for target, name in PROJECTS.items():
        project = OUTCAST / f"CODE-mp/{target}/{name}.dsp"
        flags, removed, files = parse_dsp(project.read_text(encoding="cp1252"))
        units = [s for s, attrs in files.items()
                 if Path(s).suffix.lower() in (".c", ".cpp") and not attrs["excluded"]]
        missing = []
        for source in units:
            attrs = files[source]
            path = (project.parent / source).resolve()
            if not path.is_file():
                missing.append(source)
                continue
            args = translate([f for f in flags if f not in removed + attrs["remove"]] + attrs["add"])
            output = build / target / (path.stem + ".obj")
            output.parent.mkdir(parents=True, exist_ok=True)
            commands.append({"file": str(path), "directory": str(project.parent),
                             "arguments": args + ["/Fo" + str(output), str(path)], "output": str(output)})
        reports[target] = {"project": project.relative_to(OUTCAST).as_posix(), "flags": flags,
                           "subtract": removed, "members": files, "missing": missing,
                           "expected": len(units), "commands": len(units) - len(missing)}
    profiles = {Path(c["output"]).parent.name: "/DQAGAME" in c["arguments"]
                for c in commands if Path(c["file"]).name == "bg_pmove.c"}
    if profiles != {"game": True, "cgame": False}:
        raise ValueError(f"Unexpected bg_pmove.c profiles {profiles}")
    build.mkdir(parents=True, exist_ok=True)
    (build / "compile_commands.json").write_text(json.dumps(commands, indent=2), encoding="utf-8")
    return {"configuration": "Win32 Release JK2", "translations": TRANSLATIONS,
            "commands": len(commands), "uniqueFiles": len({c["file"] for c in commands}),
            "targets": reports, "bg_pmove_QAGAME": profiles}


def read(path):
    return json.loads(path.read_text(encoding="utf-8"))


def audit_openjk():
    build = OUT / "openjk"
    reply = build / ".cmake/api/v1/reply"
    index = read(max(reply.glob("index-*.json")))
    model = read(reply / index["reply"]["codemodel-v2"]["jsonFile"])
    commands = read(build / "compile_commands.json")
    header = build / "shared/qcommon/q_version.h"
    if not header.is_file():
        raise ValueError(f"Missing generated header {header}")
    reports = {}
    paths = []
    wanted = {"codeJK2/game", "code/game", "codemp/game", "codemp/cgame", "codemp/ui"}
    for entry in model["configurations"][0]["targets"]:
        target = read(reply / entry["jsonFile"])
        directory = target["paths"]["source"]
        if directory not in wanted:
            continue
        name = target["name"]
        expected = Counter((OPENJK / s["path"]).resolve() for s in target["sources"]
                           if "compileGroupIndex" in s)
        actual = Counter((Path(c["directory"]) / c["file"]).resolve() for c in commands
                         if name + ".dir" in Path(c["output"]).parts)
        if not expected or actual != expected:
            raise ValueError(f"{name} missing {expected - actual}, extra {actual - expected}")
        if not any(Path(i["path"]) == build / "shared"
                   for g in target["compileGroups"] for i in g.get("includes", [])):
            raise ValueError(f"{name} lacks generated header search path")
        paths.extend(actual.elements())
        reports[directory] = {"target": name, "expected": expected.total(), "commands": actual.total(),
                              "uniqueFiles": len(actual), "generatedHeader": str(header),
                              "languages": {g["language"]: len(g["sourceIndexes"])
                                            for g in target["compileGroups"]}}
    if reports.keys() != wanted:
        raise ValueError(f"Missing CMake targets {wanted - reports.keys()}")
    return {"targets": reports, "commands": len(paths), "uniqueFiles": len(set(paths)),
            "otherCommands": len(commands) - len(paths)}


def git(repo, *args):
    return subprocess.check_output(["git", "-C", repo, *args]).decode("cp1252", "replace").strip()


def checkout(repo, pin):
    if git(repo, "rev-parse", "HEAD") != pin:
        raise ValueError(f"{repo} must be at {pin}")
    changes = subprocess.check_output(["git", "-C", repo, "diff", "--binary", pin])
    return {"revision": pin, "localChanges": git(repo, "status", "--porcelain").splitlines(),
            "trackedDiffSHA256": hashlib.sha256(changes).hexdigest()}


def original_targets(repo, revision):
    """Read Git objects even for sparse Outcast and bare Academy mirrors."""
    tree = git(repo, "ls-tree", "-r", "--name-only", revision, "--", "code",
               "CODE-mp" if repo == OUTCAST else "codemp")
    projects = {}
    for path in tree.splitlines():
        p = Path(path)
        if p.suffix not in (".vcproj", ".dsp") and p.name.lower() not in (
                "makefile", "game.bat", "cgame.bat", "ui.bat", "buildvms.bat"):
            continue
        body = git(repo, "show", f"{revision}:{path}")
        configs = []
        if p.suffix == ".dsp":
            configs = re.findall(r'^# Name "(.*)"', body, re.M)
            platform, arch, tools = "Win32", "x86", "Visual C++ 6"
        elif p.suffix == ".vcproj":
            configs = re.findall(r'<Configuration\s+Name="([^"]+)"', body)
            platform = ", ".join(re.findall(r'<Platform\s+Name="([^"]+)"', body))
            arch = "x86" if platform in ("Win32", "Xbox") else "unverified"
            tools = "Visual C++ " + re.search(r'Version="([^"]+)"', body)[1]
        elif p.suffix == ".bat":
            platform, arch = "Windows host", "QVM bytecode"
            tools = "lcc and q3asm" if "lcc " in body else "VM scripts, downstream tools unverified"
        else:
            platform, arch, tools = "Unix", "host-dependent", "GNU Make, compiler per branch"
        reuse = repo == OUTCAST and path in {
            f"CODE-mp/{target}/{name}.dsp" for target, name in PROJECTS.items()}
        projects[path] = {"platform": platform, "architecture": arch, "toolchain": tools,
                          "configurations": configs, "evidence": f"{revision}:{path}",
                          "unverifiedDependencies": {
                              "Win32": "matching Visual C++ installation and Windows SDK",
                              "Xbox": "Xbox XDK", "Xenon": "Xenon XDK",
                              "Unix": "historical build paths, host compilers and libraries",
                              "Windows host": "QVM build tools and assembler inputs",
                          }[platform],
                          "reconstructed": "Win32 Release JK2" if reuse else None,
                          "verifiedBuild": False}
    return projects


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--reuse-openjk", action="store_true", help="Audit an existing CMake run")
    parser.add_argument("--clang-cl", help="Preprocess both Outcast movement contexts with this compiler")
    args = parser.parse_args()
    openjk = checkout(OPENJK, "260c59c2907187af555a676fe0cc798893bf7757")
    outcast = checkout(OUTCAST, "85f58467344d3ccbc6e2501a9af573ff4488a898")
    if outcast["localChanges"]:
        raise ValueError("Reconstruction requires an unmodified Outcast checkout")
    academy = {"revision": "d71d53e8ecc1edd300c7a9dd22b8fbc39c095423", "localChanges": "bare Git objects"}
    for repo, info in ((ACADEMY, academy), (OUTCAST, outcast)):
        info["projects"] = original_targets(repo, info["revision"])
    if not args.reuse_openjk:
        configure()
    openjk.update(audit_openjk())
    outcast["jk2mp"] = reconstruct()
    if args.clang_cl:
        for unit in read(OUT / "jk2mp/compile_commands.json"):
            if Path(unit["file"]).name != "bg_pmove.c":
                continue
            macros = subprocess.check_output([args.clang_cl, *unit["arguments"][1:], "/E", "/clang:-dM"],
                                             cwd=unit["directory"])
            if (b"#define QAGAME " in macros) != (Path(unit["output"]).parent.name == "game"):
                raise ValueError("Unexpected QAGAME preprocessing result")
        outcast["jk2mp"]["preprocessedWith"] = args.clang_cl
    report = {"openjk": openjk, "outcast": outcast, "academy": academy}
    path = OUT / "inventory.json"
    path.write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(path)


if __name__ == "__main__":
    main()
