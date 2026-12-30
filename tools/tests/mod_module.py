#!/usr/bin/env python3
# Copyright (C) 2026 JKX
"""Check the actual JKX native module and query its SDK exports in a child process."""

from __future__ import annotations

import argparse
import ctypes
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys
from zipfile import ZipFile


ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from jkx_runtime import module_filename


def digest(path: Path) -> str:
    value = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            value.update(block)
    return value.hexdigest()


def probe(path: Path) -> dict:
    # A mismatched import version deliberately queries exports without installing
    # fake engine services or calling Init. The production getter checks this
    # first integer before accessing any other import fields.
    class Exports(ctypes.Structure):
        _fields_ = [("version", ctypes.c_int), ("game", ctypes.c_void_p),
                    ("gameEdit", ctypes.c_void_p), ("gameLog", ctypes.c_void_p)]

    library = ctypes.CDLL(str(path.resolve()))
    getter = library.GetGameAPI
    getter.argtypes = [ctypes.POINTER(ctypes.c_int)]
    getter.restype = ctypes.POINTER(Exports)
    imported_version = ctypes.c_int(-1)
    result = getter(ctypes.byref(imported_version))
    if not result or not result.contents.game or not result.contents.gameEdit:
        raise RuntimeError("The real SDK game and editing interfaces were not exported")
    return {"apiVersion": result.contents.version, "gameInterface": True,
            "editingInterface": True, "initializedGameplay": False}


def check_renderer_slots(api: str, system: str) -> None:
    """Keep JKX extensions adjacent to their current ABI predecessors."""
    def declarations(text, start, end):
        block = text.split(start, 1)[1].split(end, 1)[0]
        return re.sub(r"//[^\n]*|/\*.*?\*/", "", block, flags=re.S)

    services = declarations(api, "typedef struct renderModuleServices_s {", "} renderModuleServices_t;")
    event = (r"\(\s*\*CreateVulkanDeviceForVR\s*\)[^;]*;\s*"
             r"bool\s*\(\s*\*ResolveInteractiveScreenshotTarget\s*\)[^;]*;\s*"
             r"void\s*\(\s*\*NotifyScreenshotSaved\s*\)[^;]*;\s*"
             r"void\s*\(\s*\*GenerateEvents\s*\)\s*\(\s*void\s*\)\s*;")
    if not re.search(event, services) or services.count("GenerateEvents") != 1:
        raise RuntimeError("Check the GenerateEvents service signature and slot after the screenshot services")
    interface = declarations(system, "class idRenderSystem {", "extern idRenderSystem")
    extensions = (r"\bSetViewDepthOfField\s*\([^}]*\}\s*"
                  r"virtual\s+void\s+SetLightGridBakeFilter\s*\(\s*renderLightGridBakeFilter_t(?:\s+\w+)?\s*\)\s*=\s*0\s*;\s*"
                  r"virtual\s+void\s+GetDebugHudStats\s*\(\s*renderDebugHudStats_t\s*&\s*\w*\s*\)\s*const\s*=\s*0\s*;")
    if (not re.search(extensions, interface) or interface.count("SetLightGridBakeFilter") != 1
            or interface.count("GetDebugHudStats") != 1 or interface.count("BeginLowLatencyFrame") != 1
            or interface.count("SetDebugHudTimings") != 1
            or not re.search(extensions + r"\s*virtual\s+void\s+BeginLowLatencyFrame\s*\(\s*void\s*\)\s*\{\s*\}"
                             r"\s*virtual\s+void\s+SetDebugHudTimings\s*\(\s*int\s+gameMsec,\s*int\s+waitingMsec\s*\)", interface)):
        raise RuntimeError("Check the JKX bake filter and debug HUD signatures and slots after SetViewDepthOfField")


def validate(build: Path) -> dict:
    build = build.resolve()
    modules = sorted((build / "jkx").glob(module_filename(sys.platform, "*")))
    if len(modules) != 1:
        raise RuntimeError(f"Expected one current JKX module, found {len(modules)}: {modules}")
    module = modules[0]
    native = build / "content/jkx" / ("jkx-" + module.name)
    manifest = build / "jkx/mod.json"
    pack = build / "jkx/jkx.pk4"
    if not native.is_file() or not manifest.is_file() or not pack.is_file():
        raise RuntimeError("Build the jkx-mod target including its native link, manifest and PK4 first")
    if digest(pack) != digest(build / "content/jkx/jkx.pk4"):
        raise RuntimeError("The direct-run JKX pack does not match the built archive")
    with ZipFile(pack) as archive:
        members = set(archive.namelist())
        content = ROOT / "content/jkx"
        required = {"controls.cfg", "strings/english_jkx.lang"}
        for pattern in ("def/*.def", "materials/*.mtr"):
            required.update(path.relative_to(content).as_posix() for path in content.glob(pattern))
        if missing := required - members:
            raise RuntimeError(f"The JKX PK4 is missing authored runtime data: {sorted(missing)}")
        if {"mod.json", module.name, "def/presentation.def"} & members:
            raise RuntimeError("The JKX PK4 must exclude loader metadata, the game module and converted retail data")
        validate_languages(archive)
    if module.is_symlink() or native.is_symlink():
        raise RuntimeError("JKX module outputs must be real files, not links to another game's module")
    expected = digest(native)
    if digest(module) != expected:
        raise RuntimeError("The direct-run JKX module does not match the current native link output")
    metadata = json.loads(manifest.read_text(encoding="utf-8"))
    if metadata.get("name") != "JKX":
        raise RuntimeError("JKX mod manifest is missing its identity")
    for field in ("name", "version", "releaseDate", "website", "author", "requiredopenQ4Version"):
        if not isinstance(metadata.get(field), str) or not metadata[field].strip():
            raise RuntimeError(f"JKX mod manifest requires a nonempty string field: {field}")
    child = subprocess.run([sys.executable, str(Path(__file__).resolve()), "--probe", str(module)],
                           capture_output=True, text=True, timeout=30)
    if child.returncode:
        raise RuntimeError(f"Native SDK export probe failed ({child.returncode}): "
                           + child.stdout + child.stderr)
    result = json.loads(child.stdout)
    # Pin the combined branch ABI here. Feature contracts exercise their own slots.
    source = (ROOT / "src/game/Game.h").read_text(encoding="utf-8")
    expected_api = int(re.search(r"GAME_API_VERSION\s*=\s*(\d+)", source).group(1))
    renderer = (ROOT / "src/renderer/RenderModuleAPI.h").read_text(encoding="utf-8")
    check_renderer_slots(renderer, (ROOT / "src/renderer/RenderSystem.h").read_text(encoding="utf-8"))
    renderer_api = int(re.search(r"(?m)^#define\s+RENDER_API_VERSION\s+(\d+)$", renderer).group(1))
    # Game 75 dropped the transient ICARUS converter import added in 74.
    if (expected_api, renderer_api) != (75, 49):
        raise RuntimeError(f"Review the merged game and renderer ABIs: found {expected_api}, {renderer_api}")
    if result["apiVersion"] != expected_api:
        raise RuntimeError("The JKX module was built for a different native game API")
    return {"module": str(module), "sha256": expected, "manifest": str(manifest), "pack": str(pack),
            "sdk": result, "engineMapLoad": "unperformed", "campaign": "unqualified"}


def validate_languages(archive: ZipFile) -> None:
    source = (ROOT / "src/sys/sys_local.cpp").read_text(encoding="utf-8")
    declaration = re.search(r"sysLanguageNames\[\]\s*=\s*\{(.*?)\};", source, re.DOTALL)
    languages = re.findall(r'"([a-z]+)"', declaration.group(1))
    objective_ids = {"90002048", "90002049", "90002050", "90002051", "90002052",
                     "90002100", "90002101", "90002102", "90001796"}

    def read_ids(path: str) -> set[str]:
        if path not in archive.namelist():
            raise RuntimeError(f"Missing JKX localization table: {path}")
        text = archive.read(path).decode("utf-8")
        ids = re.findall(r'^\s*"#str_(\d+)"\s+"[^"\n]+"\s*$', text, re.MULTILINE)
        if len(ids) != len(set(ids)) or len(ids) != text.count('"#str_'):
            raise RuntimeError(f"Duplicate, empty or malformed JKX string in {path}")
        return set(ids)

    items = read_ids("strings/english_jkx.lang")
    if not items:
        raise RuntimeError("The English JKX table contains no entries")
    retail_objective_languages = {"english", "french", "german", "spanish"}
    # Outcast's strip files omit some unchanged tabs, Batteries, Ysalamiri and rank names.
    supplements_by_locale = {"french": {"90064366", "90064371", "90067028", "90067048"},
                             "german": {"90064366", "90000566", "90000567", "90067048"},
                             "spanish": {"90000566", "90000567", "90067048"}}
    # The Outcast host's mastery selector also needs the unchanged Padawan and Jedi names.
    for locale in ("french", "german", "spanish"):
        supplements_by_locale[locale].update(("90000583", "90000584"))
    # Startup phases, password and binding prompts absent from these base tables.
    for locale in ("chinese", "japanese", "korean", "polish"):
        supplements_by_locale[locale] = {str(n) for n in (104321, 104343, *range(104346, 104352), 107000)}
    rank_ids = {str(first + i) for first in (90000565, 91205138) for i in range(5)}
    # All supplemental languages ship the same Classic catalog. Use their
    # union so a missing entry in the first language is attributed correctly.
    supplements = {language: read_ids(f"strings/{language}_jkx_classic.lang")
                   for language in languages if language not in retail_objective_languages}
    # CJK Classic banks also supply legacy engine captions absent from
    # those base packs. Compare those IDs within the CJK group only.
    cjk = {"chinese", "japanese", "korean"}
    classic_ids = {key for ids in supplements.values() for key in ids if key.startswith("9")}
    cjk_ids = set().union(*(supplements[lang] for lang in cjk)) - classic_ids
    for language in languages:
        expected = items | supplements_by_locale.get(language, set())
        actual = read_ids(f"strings/{language}_jkx.lang")
        if language not in retail_objective_languages:
            # The supplemental Classic table also carries shared menu strings
            # such as the unavailable-hilt message in these languages.
            classic = supplements[language]
            if actual & classic:
                raise RuntimeError(f"Duplicate JKX localization IDs for {language}: {sorted(actual & classic)}")
            expected |= objective_ids | classic_ids | rank_ids
            if language in cjk:
                expected |= cjk_ids
            actual |= classic
        if actual != expected:
            raise RuntimeError(f"Incomplete JKX localization for {language}: "
                               f"missing {sorted(expected - actual)}, unexpected {sorted(actual - expected)}")
        table = archive.read(f"strings/{language}_jkx.lang").decode("utf-8")
        if language != "english" and not re.search(r'"#str_981123"\s+"[^"\n]*Wookiee', table):
            raise RuntimeError(f"The {language} bowcaster label changed the Wookiee name")
        if language not in retail_objective_languages and table.count("Imperial Remnant") != 2:
            raise RuntimeError(f"The {language} objectives changed the Imperial Remnant name")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, default=ROOT / "builddir")
    parser.add_argument("--probe", type=Path, help=argparse.SUPPRESS)
    args = parser.parse_args()
    print(json.dumps(probe(args.probe) if args.probe else validate(args.build_dir), indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
