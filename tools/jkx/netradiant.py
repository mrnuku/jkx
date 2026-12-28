# Copyright (C) 2026 JKX
"""Install the portable NetRadiant-custom release or launch its JKX game profile."""

import argparse
import hashlib
import os
from pathlib import Path
import re
import shutil
import subprocess
import urllib.request
import xml.etree.ElementTree as ET
import zipfile

from launch_play import DEFAULT_Q4, ROOT
from jkx_runtime import WINDOWS_CLIENT


TAG = "20260114"
ARCHIVE = f"netradiant-custom-{TAG}-windows-x86_64.zip"
DIGEST = "25c2e14e2b0bd7a9897b2f943c8821458873c8713973f9c3d68d49f26fe79e35"
INSTALL = ROOT / ".install"
EDITOR = INSTALL / "netradiant-custom"

# JK2 system.shader editor opacity. Q4's material parser does not accept
# qer_trans, so mount these declarations only in the editor's resource path.
OPACITY = {
    "player_clip": "0.15", "monster_clip": "0.15", "monster_full_clip": "0.15",
    "aassolid": "0.15", "aasobstacle": "0.15", "slick": "0.15",
    "ladder": "0.4", "itemnodrop": "0.5", "cushion": "0.5",
}
VOLUME = re.compile(
    rb"(?im)^textures/(?:(?:common|editor)/([\w]+)|(?:jk2|jk3)/[\w-]+/collision/"
    rb"(filtered_\d+|opaque|solid_translucent)(?:/surface_\d+)?)[ \t]*\r?\n\s*\{[^{}]*\}"
)


def editor_volume(match):
    block = match[0]
    if b"qer_trans" in block.lower():
        return block
    if match[2] in (b"opaque", b"solid_translucent"):
        # Hidden collision hulls can completely enclose the visible mesh.
        opacity = "0.12"
    elif match[2]:
        # Use the actual contents, including combined masks and surface variants.
        flags = set(block.lower().split())
        actors = flags & {b"playerclip", b"monsterclip"}
        if len(actors) == 1 or (not actors and b"aassolid" in flags and b"shotclip" not in flags):
            opacity = "0.15"
        elif actors or b"shotclip" in flags:
            opacity = "0.3"
        else:
            return block
    else:
        name = match[1].decode().lower()
        opacity = OPACITY.get(name)
        if name.startswith(("trig", "visportal")):
            opacity = "0.5"
        elif not opacity and (name.startswith("clip") or name.endswith("_clip")):
            opacity = "0.3"
        if not opacity:
            return block
    # NetRadiant resets the alpha to 1 when it reads 'translucent'.
    return block[:-1] + f"\nqer_trans {opacity}\n}}".encode()


# The converter emits a material with one level of stage blocks. Wave tables
# and light declarations in the same file must stay byte-for-byte intact.
SURFACE = re.compile(
    rb"(?im)^textures/jk[23]/[\w-]+/material[ \t]*\r?\n\{(?:[^{}]++|\{[^{}]*\})*\}"
)
IMAGE_MAP = re.compile(rb'(?im)^[ \t]*map[ \t]+(?:invertAlpha\(\s*)?"(textures/[^"]+)"')


def editor_surface(match):
    block = match[0]
    lower = block.lower()
    video = b"videomap " in lower
    # Existing exports predate native editor images. Give them the same
    # preview without rebuilding the level or changing the runtime material.
    if b"qer_editorimage" not in lower and (b"blend diffusemap" not in lower or b"invertalpha(" in lower):
        cube = re.search(rb'(?im)^cameraCubeMap\s+"([^"]+)"', block)
        image = IMAGE_MAP.search(block)
        if cube:
            path = cube[1] + b"_forward.tga"
        elif image:
            path = image[1]
        elif video:
            path = b"textures/editor/gui.tga"
        elif b'map "_white"' in lower:
            path = b"textures/common/flatblack.tga"
        else:
            return block
        block = block.replace(b"{", b'{\nqer_editorimage "' + path + b'"', 1)

    if video or b"qer_trans" in lower or b"translucent" not in lower.split():
        return block
    if b"texgen reflect" in lower or b"gl_zero, gl_one_minus_src_color" in lower:
        opacity = b"0.35"
    elif b"bounce" in lower.split() or b"water" in lower.split() or b"blend filter" in lower:
        opacity = b"0.5"
    else:
        opacity = b"0.65"
    return block[:-1] + b"qer_trans " + opacity + b"\n}"


FLARE = re.compile(
    rb"(?im)^lights/jk[23]/[\w-]+/fixture_flare(?:_half)?[ \t]*\r?\n\{(?:[^{}]++|\{[^{}]*\})*\}"
)


def editor_flare(match):
    # The engine's procedural _quadratic image has no file for the editor.
    block = match[0]
    if b"deform flare " not in block or b"qer_editorimage" in block:
        return block
    return block[:-1] + b"qer_editorimage gfx/guis/white.tga\nqer_trans 0.12\n}"


def editor_materials(editor, game, retail):
    root = editor / "gamepacks/jkx.game/brush-preview"
    invisible = Path("materials/invisible.mtr")
    for archive in sorted(retail.glob("pak[0-9][0-9][0-9].pk4"), reverse=True):
        with zipfile.ZipFile(archive) as package:
            if invisible.as_posix() in package.namelist():
                stock = package.read(invisible.as_posix())
                break
    else:
        raise FileNotFoundError(invisible)

    def publish(relative, source):
        target = root / relative
        preview = VOLUME.sub(editor_volume, source)
        preview = SURFACE.sub(editor_surface, preview)
        preview = FLARE.sub(editor_flare, preview)
        if preview != source:
            target.parent.mkdir(parents=True, exist_ok=True)
            if not target.exists() or target.read_bytes() != preview:
                target.write_bytes(preview)
            published.add(target)

    published = set()
    publish(invisible, stock)
    for title in ("jk2", "jk3"):
        for source in (game / "materials" / title).glob("*.mtr"):
            data = source.read_bytes()
            if b"/collision/" in data or b"/material" in data or b"/fixture_flare" in data:
                publish(source.relative_to(game), data)
        for old in (root / "materials" / title).glob("*.mtr"):
            if old not in published:
                old.unlink()
    return root


def write_game_profile(packs: Path, *, refresh: bool = False) -> None:
    target = packs / "games/jkx.game"
    game = ET.parse(target if refresh else packs / "games/q4.game")
    game.getroot().attrib.update(
        name="JKX", basegame="jkx", basegamename="JKX", prefix=".jkx",
        engine_win32=WINDOWS_CLIENT, enginepath_win32=INSTALL.as_posix() + "/",
    )
    game.write(target, encoding="utf-8", xml_declaration=True)


def install():
    archive = ROOT / ".tmp" / ARCHIVE
    archive.parent.mkdir(parents=True, exist_ok=True)
    if not archive.is_file():
        url = f"https://github.com/Garux/netradiant-custom/releases/download/{TAG}/{ARCHIVE}"
        with urllib.request.urlopen(url) as response, archive.open("wb") as target:
            shutil.copyfileobj(response, target)
    with archive.open("rb") as source:
        if hashlib.file_digest(source, "sha256").hexdigest() != DIGEST:
            raise ValueError(f"Unexpected checksum for {archive}")
    from netradiant_assimp import build
    importer = build(ROOT)
    with zipfile.ZipFile(archive) as release:
        release.extractall(EDITOR)
    shutil.copy2(importer, EDITOR / importer.name)
    packs = EDITOR / "gamepacks"
    write_game_profile(packs)
    profile = packs / "jkx.game"
    (profile / "jkx").mkdir(parents=True, exist_ok=True)
    shutil.copyfile(packs / "q4.game/default_build_menu.xml", profile / "default_build_menu.xml")
    shutil.copyfile(packs / "q4.game/q4base/default_shaderlist.txt", profile / "jkx/default_shaderlist.txt")
    launcher = INSTALL / "Start-NetRadiant.cmd"
    launcher.write_text('@echo off\npython "%~dp0..\\tools\\jkx\\netradiant.py" %*\nif errorlevel 1 pause\n',
                        encoding="ascii", newline="\r\n")


def command(q4, map_file):
    executable = EDITOR / "radiant.exe"
    resources = (INSTALL / "jkx", INSTALL / "baseoq4", q4.resolve() / "q4base")
    for path in (executable, EDITOR / "gamepacks/games/jkx.game", resources[0] / "mod.json",
                 resources[1] / "pak0.pk4", resources[2] / "pak001.pk4"):
        if not path.is_file():
            raise FileNotFoundError(path)
    engine_path = INSTALL.as_posix() + "/"
    args = [str(executable), "-global-gamefile", "jkx.game", "-global-gamePrompt", "false",
            "-jkx.game-EnginePath", engine_path, "-jkx.game-InstalledDevFilesPath", engine_path,
            "-jkx.game-LoadLastMap", "false"]
    preview = editor_materials(EDITOR, resources[0], resources[2])
    for index, path in enumerate((preview, *resources)):
        args.extend((f"-jkx.game-ExtraResourcePath{index}", path.as_posix() + "/"))
    if map_file:
        args.append(str(map_file.resolve(strict=True)))
    return args


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    actions = parser.add_mutually_exclusive_group()
    actions.add_argument("--install", action="store_true", help="stage the Windows editor, JKX profile and launcher")
    actions.add_argument("--refresh-profile", action="store_true", help="update the existing JKX game entry in place")
    actions.add_argument("--debug", action="store_true", help="run the editor under GDB and print the stack on a stop")
    parser.add_argument("--q4", type=Path, default=DEFAULT_Q4, help="retail Quake 4 directory")
    parser.add_argument("map", type=Path, nargs="?", help="optional .map to open")
    args = parser.parse_args()
    if os.name != "nt":
        parser.error("this launcher uses the Windows x64 distribution")
    if args.install:
        install()
    elif args.refresh_profile:
        write_game_profile(EDITOR / "gamepacks", refresh=True)
    elif args.debug:
        debugger_bin = ROOT / ".tmp/netradiant-build/deps/mingw64/bin"
        msys_bin = Path(os.environ.get("MINGW_PREFIX", "C:/msys64/mingw64")) / "bin"
        env = os.environ.copy()
        env["PATH"] = os.pathsep.join((str(debugger_bin), str(msys_bin), env["PATH"]))
        subprocess.run([debugger_bin / "gdb.exe", "-q", "-ex", "set pagination off",
                        "-ex", "set cwd " + EDITOR.as_posix(), "-ex", "set environment PATH " + os.environ["PATH"], "-ex", "run",
                        "-ex", "thread apply all bt", "--args", *command(args.q4, args.map)],
                       cwd=ROOT, env=env, check=True)
    else:
        subprocess.Popen(command(args.q4, args.map), cwd=EDITOR)
