#!/usr/bin/env python3
# Copyright (C) 2026 JKX
"""Launch a staged game with separate interactive saves and local converted content."""

import argparse
import errno
import hashlib
import json
from datetime import datetime
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from jkx_runtime import WINDOWS_CLIENT, module_filename

SCRATCH = ROOT / ".tmp/jkx"
DEFAULT_Q4 = Path("D:/games/steam/steamapps/common/Quake 4") if os.name == "nt" else None
CAMPAIGN_MAPS = {
    "base": "jk2/kejim_base",
    "post": "jk2/kejim_post",
}
CAMPAIGN_GRID_SUFFIXES = ("lightgrid", "lightgridpack")
LEGACY_MAPS = {"bespin": "jkx/jk2/ffa_bespin", "lighting-lab": "jkx/labs/imperial_prefab_lab"}
STANDALONE_JKX_MAPS = {
    "pit": "jk2/pit", "pit2": "jk2/pit2", "yavin1": "jk3/yavin1", "yavin1b": "jk3/yavin1b",
    "hoth2": "jk3/hoth2",
}
WRAPPERS = {
    "Start_Editor.cmd": "editor --windowed --skip-roqs",
    "Bake-Pit2.cmd": "--bake-pit2",
    "Start-Pit.cmd": "pit",
    "Start-Yavin1.cmd": "yavin1",
    "Start-Yavin1-4K.cmd": "yavin1 --4k --borderless",
    "Start-Yavin1-4K-Vulkan.cmd": "yavin1 --4k --borderless --vulkan-shadows",
    "Start-Yavin1b-4K-Vulkan.cmd": "yavin1b --4k --borderless --vulkan-shadows",
    "Start-Hoth2-4K-Vulkan.cmd": "hoth2 --4k --borderless --vulkan-shadows",
    "Start-Pit2.cmd": "pit2",
    "Start-Pit-4K.cmd": "pit --4k --borderless",
    "Start-Kejim.cmd": "kejim",
    "Start-Kejim-4K.cmd": "kejim --4k --borderless",
    "Start-Bespin.cmd": "bespin",
    "Start-Lighting-Lab.cmd": "lighting-lab",
    "Start-Menu.cmd": "menu",
    "Join-Multi.cmd": "join-ffa --4k --borderless --skip-roqs",
    "Start-Menu-4K.cmd": "menu --4k --borderless",
    "Start-Menu-4K-Vulkan.cmd": "menu --4k --borderless --vulkan-shadows",
    "Start-Menu-4K-Vulkan-HDR.cmd": "menu --4k --borderless --vulkan-shadows --hdr-bloom",
    "Start-Yavin1-4K-Vulkan-HDR.cmd": "yavin1 --4k --borderless --vulkan-shadows --hdr-bloom",
    "Start-Yavin1b-4K-Vulkan-HDR.cmd": "yavin1b --4k --borderless --vulkan-shadows --hdr-bloom",
    "Start-Menu-Windowed.cmd": "menu --windowed",
    "Start-Kejim-Windowed.cmd": "kejim --windowed",
    "Start-Kejim-Demo-720p60.cmd": "kejim --record-720p60",
}
LEGACY_PROFILES = {"bespin": "bespin-play", "lighting-lab": "lighting-lab-play"}
CAMPAIGN_ASSET_DIRS = (
    "af", "def", "effects", "env", "guis", "lights", "lipsync", "maps", "materials", "models", "scripts",
    "skins", "sound", "strings", "textures", "video",
)
INTERACTIVE_CFG = "configs/interactive_launcher.cfg"
MP_BINDINGS_CFG = "configs/sp_bindings_mp.cfg"
QUICKSAVE = re.compile(r"quicksave[a-z0-9_.-]{0,100}", re.IGNORECASE | re.ASCII)


def require_directory(path: Path) -> Path:
    path = path.resolve(strict=True)
    if not path.is_dir():
        raise ValueError(f"Expected a directory: {path}")
    return path


def require_file(path: Path, root: Path) -> Path:
    resolved = path.resolve(strict=True)
    if resolved != path or not resolved.is_relative_to(root) or not resolved.is_file() or not resolved.stat().st_size:
        raise ValueError(f"Expected a nonempty file inside {root}: {path}")
    return resolved


def writable_path(path: Path, runtime: Path | None = None) -> Path:
    absolute = Path(os.path.abspath(path))
    resolved = absolute.resolve()
    if resolved != absolute:
        raise ValueError(f"Use an ordinary writable path: {path}")
    if runtime and resolved.is_relative_to(runtime):
        if resolved.is_relative_to(runtime / "runtime-cache") or runtime / "interactive" in resolved.parents:
            return resolved
        raise ValueError(f"Keep profile writes outside the game content: {path}")
    if resolved == SCRATCH or not resolved.is_relative_to(SCRATCH):
        raise ValueError(f"Use an ordinary path inside {SCRATCH}: {path}")
    if resolved.is_relative_to(SCRATCH / "test-profiles"):
        raise ValueError(f"Keep interactive writes outside campaign and test profiles: {path}")
    return resolved


def overlap(first: Path, second: Path) -> bool:
    return first.is_relative_to(second) or second.is_relative_to(first)


def platform_filenames() -> tuple[str, str]:
    client = WINDOWS_CLIENT if sys.platform == "win32" else "openQ4-client_x64"
    return client, module_filename(sys.platform)


def check_campaign(campaign: Path) -> None:
    path = require_file(campaign / "campaign.json", campaign)
    if path.stat().st_size > 2 * 1024 * 1024:
        raise ValueError(f"Campaign manifest is too large: {path}")
    manifest = json.loads(path.read_text(encoding="utf-8"))
    if not isinstance(manifest, dict) or (
        manifest.get("schemaVersion"), manifest.get("title"), manifest.get("campaign"), manifest.get("maps")
    ) != (1, "jk2", "kejim", CAMPAIGN_MAPS):
        raise ValueError(f"Unrecognized Kejim campaign manifest: {path}")
    output = manifest.get("outputSha256")
    if not isinstance(output, dict):
        raise ValueError(f"Missing compiled-map inventory: {path}")
    grouped_grid = manifest.get("lighting") == "raycast-grouped-grid"
    suffixes = ("map", "proc", "cm", "script", "aas32")
    if grouped_grid:
        bakes = manifest.get("gridBakes")
        if not isinstance(bakes, dict) or set(bakes) != set(CAMPAIGN_MAPS):
            raise ValueError(f"Missing native grid bake receipts: {path}")
        suffixes += CAMPAIGN_GRID_SUFFIXES
    for map_name in CAMPAIGN_MAPS.values():
        for suffix in suffixes:
            name = f"jkx/maps/{map_name}.{suffix}"
            expected = output.get(name)
            if not isinstance(expected, str) or not re.fullmatch(r"[0-9a-f]{64}", expected):
                raise ValueError(f"Manifest has no compiled campaign receipt for {name}")
            with require_file(campaign / name, campaign).open("rb") as stream:
                if hashlib.file_digest(stream, "sha256").hexdigest() != expected:
                    raise ValueError(f"Campaign file no longer matches its manifest: {name}")


def overlay_links(overlay: Path, q4: Path, campaign: Path) -> dict[Path, Path]:
    links = {overlay / "q4base": q4 / "q4base"}
    for name in CAMPAIGN_ASSET_DIRS:
        source = campaign / "jkx" / name
        if source.exists() or source.is_symlink():
            if not source.is_dir() or source.resolve() != source:
                raise ValueError(f"Unexpected campaign asset directory: {source}")
            links[overlay / "jkx" / name] = source
    return links


def check_overlay(overlay: Path, q4: Path, campaign: Path) -> Path:
    if not overlay.is_dir():
        raise ValueError(
            f"Content overlay is missing: {overlay}. Create it with --create-content-overlay "
            "or select an existing overlay with --content-overlay."
        )
    links = overlay_links(overlay, q4, campaign)
    game = overlay / "jkx"
    if not game.is_dir() or game.resolve() != game:
        raise ValueError(f"The overlay needs a plain JKX asset directory: {game}")
    if {path.name for path in overlay.iterdir()} != {"q4base", "jkx"} or set(game.iterdir()) != {
        path for path in links if path.parent == game
    }:
        raise ValueError(f"Unexpected or missing entries in the asset-only content overlay: {overlay}")
    for path, target in links.items():
        if path.resolve(strict=True) != target or not target.is_dir():
            raise ValueError(f"Overlay {path} must point to {target}")
    return overlay


def make_directory_link(link: Path, target: Path) -> None:
    try:
        link.symlink_to(target, target_is_directory=True)
    except OSError:
        if os.name != "nt":
            raise
        if any(re.search(r'[&|<>^%!()"\r\n]', str(path)) for path in (link, target)):
            raise ValueError("Create the overlay links manually for paths containing shell characters") from None
        # Windows may deny symlink creation without Developer Mode. A directory
        # junction gives the same lookup behavior for these two local folders.
        subprocess.run(
            ["cmd.exe", "/d", "/v:off", "/c", "mklink", "/J", str(link), str(target)],
            check=True,
            capture_output=True,
            text=True,
        )


def create_overlay(overlay: Path, q4: Path, campaign: Path) -> None:
    links = overlay_links(overlay, q4, campaign)
    overlay.mkdir(parents=True)
    game = overlay / "jkx"
    created = []
    try:
        game.mkdir()
        for link, target in links.items():
            make_directory_link(link, target)
            created.append(link)
        check_overlay(overlay, q4, campaign)
    except (OSError, ValueError, subprocess.CalledProcessError):
        for link in reversed(created):
            if link.is_symlink():
                link.unlink()
            else:
                # rmdir removes the junction itself, without traversing it.
                link.rmdir()
        if game.is_dir():
            game.rmdir()
        overlay.rmdir()
        raise


def find_quicksave(profile: Path, game: str, requested: str) -> str:
    directory = profile / game / "savegames"
    if not directory.is_dir() or directory.resolve() != directory:
        raise ValueError(f"No isolated quicksave directory: {directory}")
    candidates = []
    for path in directory.iterdir():
        if path.suffix.lower() != ".save" or not QUICKSAVE.fullmatch(path.stem):
            continue
        require_file(path, profile)
        candidates.append(path)
    if requested == "latest":
        if not candidates:
            raise ValueError(f"No quicksave in {directory}")
        return max(candidates, key=lambda path: (path.stat().st_mtime_ns, path.name)).stem
    if requested.lower().endswith(".save"):
        requested = requested[:-5]
    matches = [path.stem for path in candidates if path.stem.lower() == requested.lower()]
    if len(matches) != 1:
        raise ValueError(f"Quicksave {requested!r} is unavailable or ambiguous in {directory}")
    return matches[0]


def wrapper_text(destination: Path, mode: str) -> str:
    entry = ROOT / "tools/jkx/launch_play.py"
    try:
        path = "%~dp0" + os.path.relpath(entry, destination).replace("/", "\\").replace("%", "%%")
    except ValueError:
        path = str(entry).replace("%", "%%")
    if any(character in path for character in ('"', "\r", "\n")):
        raise ValueError("Cannot represent the launcher path in a Windows wrapper")
    on_error = "if errorlevel 1 (pause & exit /b 1)" if mode == "--bake-pit2" else "if errorlevel 1 pause"
    return f'@echo off\r\npython "{path}" {mode} %*\r\n{on_error}\r\n'


def generate_wrappers(destination: Path, overwrite: bool) -> list[str]:
    destination = require_directory(destination)
    wrappers = [(destination / name, wrapper_text(destination, mode)) for name, mode in WRAPPERS.items()]
    for path, _ in wrappers:
        if path.is_symlink() or path.resolve() != path or (path.exists() and (not overwrite or not path.is_file())):
            raise FileExistsError(f"Refusing to replace existing launcher: {path}")
    for path, text in wrappers:
        with path.open("w" if overwrite else "x", encoding="utf-8", newline="") as stream:
            stream.write(text)
    return [str(path) for path, _ in wrappers]


def launch_plan(args: argparse.Namespace) -> dict:
    campaign_map = args.mode in ("kejim", "base")
    game = "jkx" if campaign_map or args.mode in ("menu", "editor", "join-ffa") or args.mode in STANDALONE_JKX_MAPS else "baseoq4"
    runtime = require_directory(args.runtime or ROOT / ".install")
    client_name, module_name = platform_filenames()
    client = require_file(runtime / client_name, runtime)
    if args.vulkan_shadows and os.name == "nt":
        require_file(runtime / "renderer-vk_x64.dll", runtime)
    module = require_file(runtime / game / module_name, runtime)
    if os.name != "nt" and not os.access(client, os.X_OK):
        raise ValueError(f"Client is not executable: {client}")
    if args.q4 is None:
        raise ValueError("Select the retail Quake 4 installation with --q4")
    q4 = require_directory(args.q4)
    require_file(q4 / "q4base/pak001.pk4", q4)
    profile_name = "kejim" if campaign_map or args.mode == "menu" else args.mode
    if args.mode in ("yavin1", "yavin1b", "hoth2", "pit2"):
        profile_name = "pit"
    if args.record_720p60:
        if args.mode != "kejim" or args.quicksave or args.profile or args.borderless:
            raise ValueError("720p60 recording starts fresh in Kejim Post with its own windowed profile")
        profile_name = "recording"
    default_profile = runtime / "interactive" / LEGACY_PROFILES.get(args.mode, profile_name)
    profile = writable_path(args.profile or default_profile, runtime)
    interactive = profile.is_relative_to(runtime / "interactive")
    cache = writable_path((runtime if interactive else SCRATCH) / "runtime-cache", runtime)
    for destination in (profile, cache):
        if runtime.is_relative_to(destination) or overlap(destination, q4) or (destination.exists() and not destination.is_dir()):
            raise ValueError(f"Invalid interactive write directory: {destination}")
    if overlap(profile, cache):
        raise ValueError("The interactive profile and image cache need distinct roots")
    for relative in (INTERACTIVE_CFG, "logs", "savegames"):
        writable_path(profile / game / relative, runtime)
    writable_path(cache / game / "generated", runtime)
    save = find_quicksave(profile, game, args.quicksave) if args.quicksave else None

    map_name = STANDALONE_JKX_MAPS.get(args.mode) or LEGACY_MAPS.get(args.mode)
    base_path = q4
    if game == "jkx":
        require_file(runtime / "jkx/mod.json", runtime)
    if campaign_map and args.campaign_profile is None:
        check_campaign(runtime)
        for map_path in CAMPAIGN_MAPS.values():
            for root in (profile / game, cache / game):
                for suffix in ("map", "proc", "cm", "script", "aas32", *CAMPAIGN_GRID_SUFFIXES):
                    shadow = root / f"maps/{map_path}.{suffix}"
                    if shadow.exists() or shadow.is_symlink():
                        raise ValueError(f"Another copy may shadow the staged campaign: {shadow}")
    elif campaign_map:
        campaign = require_directory(args.campaign_profile)
        if not campaign.is_relative_to(SCRATCH / "test-profiles") or campaign.name.endswith(".pending"):
            raise ValueError(f"Select a published campaign profile under {SCRATCH / 'test-profiles'}")
        check_campaign(campaign)
        for map_path in CAMPAIGN_MAPS.values():
            for root in (runtime / game, profile / game, cache / game):
                for suffix in ("map", "proc", "cm", "script", "aas32", *CAMPAIGN_GRID_SUFFIXES):
                    shadow = root / f"maps/{map_path}.{suffix}"
                    if shadow.exists() or shadow.is_symlink():
                        raise ValueError(f"Another copy may shadow the manifest-backed campaign: {shadow}")
        if args.create_content_overlay and args.content_overlay is None:
            raise ValueError("Specify an explicit --content-overlay path to create")
        overlay = writable_path(args.content_overlay or SCRATCH / "content-overlays" / campaign.name)
        if any(overlap(overlay, root) for root in (profile, cache, runtime, q4, campaign)):
            raise ValueError(f"Content overlay overlaps another launcher root: {overlay}")
        if args.create_content_overlay:
            create_overlay(overlay, q4, campaign)
        base_path = check_overlay(overlay, q4, campaign)
    elif map_name:
        suffixes = ("map", "proc", "cm", "aas32") if args.mode in STANDALONE_JKX_MAPS else ("map", "proc", "cm")
        for suffix in suffixes:
            require_file(runtime / game / f"maps/{map_name}.{suffix}", runtime)

    if campaign_map:
        map_name = CAMPAIGN_MAPS["post" if args.mode == "kejim" else "base"]

    settings = {
        "fs_basepath": base_path, "fs_homepath": profile, "fs_savepath": profile,
        "fs_devpath": profile, "fs_cachepath": cache, "fs_game": game, "fs_copyfiles": 0,
        "si_gameType": "singleplayer", "ui_autoJoin": 0, "ui_retained": 1,
        "r_renderApi": "gl", "r_fullscreen": 0, "r_fullscreenDesktop": 0,
        "r_screen": 0, "r_multiScreen": 0, "r_borderless": int(not args.windowed),
        "r_borderlessDefaultMigrated": 1,
        "r_mode": -1, "r_customWidth": 1920, "r_customHeight": 1080,
        "r_windowWidth": 1920, "r_windowHeight": 1080, "r_multiSamples": 8, "r_postAA": 1,
        "r_useShadowMap": 0, "r_shadows": 1, "r_usePortals": 1,
        "r_useLightGrid": int(args.mode != "lighting-lab"), "r_showLightOrigins": 0, "g_showDebugHud": 0,
        "com_showFPS": 1, "com_showLightCount": 1, "s_volume": f"{args.volume / 100:.2f}",
        "s_musicVolume": 0.5,
        "com_skipModVideos": 0, "g_autoSkipCinematics": 0, "logFile": 2, "logFileName": "logs/interactive.log",
    }
    if game == "jkx" and interactive:
        settings["jkx_upscalePath"] = runtime
    # Development launches bypass first-run setup. Opt in only with a local
    # model pack and leave multiplayer, recordings and reference tools alone.
    if (interactive and game == "jkx" and args.mode not in ("editor", "join-ffa", "lighting-lab")
            and not args.record_720p60 and (runtime / game / "jkx_upscale.pk4").is_file()):
        settings["jkx_enhanceModel"] = "auto"
    if args.mode == "join-ffa":
        settings.update(com_gameMode="MP", si_gameType="DM", ui_autoJoin=1, ui_spectate="Play",
                        win_allowMultipleInstances=1, net_ip="127.0.0.1", net_port=28993,
                        net_LANServer=1, net_clientServerTimeout=240, net_forceLatency=0,
                        net_forceDrop=0, net_forceJitter=0, com_skipLoadingContinue=1)
    if args.mode in ("pit", "pit2"):
        settings.update(g_debugDamage=1, d_saberBattleLog=1)
    if args.uhd:
        settings.update(r_customWidth=3840, r_customHeight=2160, r_windowWidth=3840,
                        r_windowHeight=2160, r_screenFraction=100)
    if args.vulkan_shadows:
        # Two independent 2x2 cascade blocks can be live for the same sun.
        settings.update(r_renderApi="vulkan", r_useShadowMap=1, r_shadowMapCSM=1,
                        r_shadowMapSunSize=2048, r_shadowMapAtlasSize=8192)
    if args.hdr_bloom:
        # Scene HDR works on SDR displays too. Leave display output and player timing alone.
        settings.update(r_hdrSceneTarget=1, r_hdrToneMap=1, r_hdrAutoExposure=0, r_hdrExposure=1,
                        r_skipPostProcess=0, r_multiSamples=0, r_bloom=1, r_bloomMipCount=4,
                        r_bloomSoftKnee=0.18, r_bloomThreshold=1.05, r_bloomIntensity=0.5,
                        r_bloomRadius=1.55, g_weaponBloom=1)
    if args.skip_roqs:
        settings["com_skipLogoVideos"] = 1
        settings["com_skipModVideos"] = 1
    if args.record_720p60:
        settings.update(r_borderless=0, r_customWidth=1280, r_customHeight=720,
                        r_windowWidth=1280, r_windowHeight=720, r_screenFraction=100,
                        com_maxfps=60, r_swapInterval=0, r_surfaceLights=3, r_untaggedLights=1,
                        r_subLights=1, com_skipLogoVideos=1, com_skipModVideos=1,
                        g_autoSkipCinematics=1, com_skipLoadingContinue=1, com_loadingContinueAutoAdvance=1)
    command = [str(client)]
    for key, value in settings.items():
        command.extend(("+set", key, str(value)))
    if args.mode == "editor":
        command.append("+editorExperimental")
    else:
        command.extend(("+exec", INTERACTIVE_CFG))
    if args.mode == "join-ffa":
        command.extend(("+exec", MP_BINDINGS_CFG, "+connect", "127.0.0.1:28992"))
    elif save is not None:
        command.extend(("+loadGame", save))
    elif map_name:
        command.extend(("+map", map_name))
    if args.record_720p60:
        command.extend(("+recordDemo", "kejim_post_" + datetime.now().strftime("%Y%m%d_%H%M%S_%f")))
    return {
        "command": command, "runtime": str(runtime), "module": str(module), "content": str(base_path),
        "profile": str(profile), "cache": str(cache), "game": game, "map": map_name, "quicksave": save,
    }


def multiplayer_bindings(interactive: Path) -> str:
    """Import bindings only from the most recently saved normal SP profile."""
    profiles = [interactive / name / "baseoq4/openQ4Config.cfg" for name in ("pit", "kejim")]
    bindings = {}
    for config in sorted((path for path in profiles if path.is_file()),
                         key=lambda path: path.stat().st_mtime_ns, reverse=True):
        for line in config.read_text(encoding="utf-8-sig", errors="replace").splitlines():
            match = re.fullmatch(r'bind "([^"]+)" "([^"]+)"', line, re.I)
            if match:
                key, action = match.groups()
                if action.lower().startswith(("loadgame ", "savegame ", "togglewaitingroom")):
                    continue
                bindings[key] = action
        if bindings:
            break

    # These SP actions have distinct networked commands. Retain the physical keys.
    actions = {"force push": "_impulse54", "force pull": "_impulse55", "force speed": "_impulse56",
               "force heal": "_impulse57", "force mindtrick": "_impulse58",
               "force grip": "_forceGrip", "force lightning": "_forceLightning",
               "saberattackcycle": "_impulse59", "toggle saberstyle 1 2 3": "_impulse59"}
    if not bindings:
        bindings = {"q": "force push", "h": "force heal", "l": "saberAttackCycle"}
    lines = ["// Generated by launch_play.py from SP bindings"]
    for key, action in bindings.items():
        lines.append(f'bind "{key}" "{actions.get(action.lower(), action)}"')
    return "\n".join(lines) + "\n"


def write_multiplayer_bindings(profile: Path, runtime: Path) -> None:
    target = writable_path(profile / "jkx" / MP_BINDINGS_CFG, runtime)
    content = multiplayer_bindings(runtime / "interactive")
    if target.exists() and not target.read_text(encoding="utf-8").startswith("// Generated by launch_play.py from SP bindings\n"):
        raise ValueError(f"Refusing to overwrite custom bindings: {target}")
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_text(content, encoding="utf-8", newline="\n")


def write_config(plan: dict) -> None:
    profile = Path(plan["profile"])
    target = writable_path(profile / plan["game"] / INTERACTIVE_CFG, Path(plan["runtime"]))
    content = (
        'bind F8 "echo JKX_POSITION_CAPTURE; viewpos; r_viewLightCount; screenshot"\n'
    )
    if plan["game"] == "jkx":
        content = "exec controls.cfg\nexec force_controls.cfg\nexec lighting.cfg\n" + content
    if target.exists():
        if not target.is_file() or target.read_text(encoding="utf-8") != content:
            raise ValueError(f"Refusing to replace an existing interactive config: {target}")
        return
    target.parent.mkdir(parents=True, exist_ok=True)
    with target.open("x", encoding="utf-8", newline="\n") as stream:
        stream.write(content)


def prepare_screenshots(plan: dict) -> None:
    runtime = Path(plan["runtime"])
    destination = runtime / "screenshots"
    if destination.resolve() != destination:
        raise ValueError(f"Screenshot directory must be inside the runtime: {destination}")
    destination.mkdir(exist_ok=True)

    profile_game = writable_path(Path(plan["profile"]) / plan["game"], runtime)
    source = profile_game / "screenshots"
    if source.resolve() == destination:
        return
    writable_path(source, runtime)
    profile_game.mkdir(parents=True, exist_ok=True)
    if source.exists():
        files = sorted(source.iterdir())
        if any(not path.is_file() or path.resolve(strict=True) != path for path in files):
            raise ValueError(f"Unexpected entries in screenshot directory: {source}")
        for path in files:
            target = destination / path.name
            duplicate = 1
            while True:
                try:
                    try:
                        os.link(path, target)
                    except OSError as error:
                        if error.errno != errno.EXDEV:
                            raise
                        with path.open("rb") as original, target.open("xb") as copy:
                            try:
                                shutil.copyfileobj(original, copy)
                            except BaseException:
                                copy.close()
                                target.unlink()
                                raise
                    break
                except FileExistsError:
                    duplicate += 1
                    target = destination / f"{path.stem}-{duplicate}{path.suffix}"
            path.unlink()
        source.rmdir()
    make_directory_link(source, destination)


def stage_windows_build() -> None:
    from stage_jkx_runtime import stage

    runtime = require_directory(ROOT / ".install")
    built = require_directory(ROOT / "builddir/jkx")
    _, module_name = platform_filenames()
    names = (module_name, "mod.json", "jkx.pk4")
    changed = stage(runtime / "jkx", SCRATCH / "installed-jkx-stage.json",
                    [(str(require_file(built / name, built)), name) for name in names])
    print("Staged JKX runtime files" + (": " + ", ".join(changed) if changed else " (up to date)"))


def main() -> None:
    parser = argparse.ArgumentParser(
        description=__doc__,
        epilog="Use --validate-only to inspect paths and arguments before starting the game. "
        "To refresh existing Windows shortcuts explicitly, pass --generate-wrappers .install --overwrite-wrappers.",
    )
    parser.add_argument("mode", nargs="?", default="kejim", choices=("kejim", "base", "menu", "editor", "join-ffa", *LEGACY_MAPS, *STANDALONE_JKX_MAPS))
    parser.add_argument("--q4", type=Path, default=DEFAULT_Q4, help="retail Quake 4 installation")
    parser.add_argument("--runtime", type=Path, help="existing staged runtime (default: .install)")
    parser.add_argument("--campaign-profile", type=Path, help="explicit alternate campaign conversion under .tmp/jkx/test-profiles")
    parser.add_argument("--content-overlay", type=Path, help="ignored root containing the q4base and jkx directory links")
    action = parser.add_mutually_exclusive_group()
    action.add_argument("--create-content-overlay", action="store_true", help="create asset-only directory links and exit")
    action.add_argument("--bake-pit2", action="store_true", help="compile and bake the edited Pit2 map in .install")
    action.add_argument("--stage-built-jkx", action="store_true", help="publish the built module and its matching metadata")
    action.add_argument("--validate-only", action="store_true", help="check paths and print the launch plan without writing")
    action.add_argument("--generate-wrappers", type=Path, metavar="DIRECTORY", help="write Windows shortcuts and exit")
    parser.add_argument("--overwrite-wrappers", action="store_true", help="allow explicit replacement in the selected directory")
    parser.add_argument("--profile", type=Path, help="isolated writable profile inside .tmp/jkx")
    parser.add_argument("--quicksave", nargs="?", const="latest", metavar="NAME", help="load a quicksave from this profile")
    display = parser.add_mutually_exclusive_group()
    display.add_argument("--windowed", action="store_true", help="use a bordered window (1080p by default)")
    display.add_argument("--borderless", action="store_true", help="use a borderless desktop-sized window (default)")
    parser.add_argument("--vulkan-shadows", action="store_true", help="use Vulkan with cascaded shadow maps")
    parser.add_argument("--hdr-bloom", action="store_true", help="enable scene HDR, tone mapping and weapon bloom")
    parser.add_argument("--skip-roqs", action="store_true", help="skip video clips and keep in-engine cinematics")
    resolution = parser.add_mutually_exclusive_group()
    resolution.add_argument("--4k", dest="uhd", action="store_true", help="request 3840x2160 at 100 percent render scale")
    resolution.add_argument("--record-720p60", action="store_true",
                        help="record Kejim Post at 720p with a 60 FPS cap, all light groups and no cinematics")
    parser.add_argument("--volume", type=int, default=25, choices=range(101), metavar="0â€“100")
    args = parser.parse_args()
    if args.overwrite_wrappers and args.generate_wrappers is None:
        parser.error("--overwrite-wrappers requires --generate-wrappers")
    if args.quicksave and args.mode in ("menu", "editor", "join-ffa", "lighting-lab"):
        parser.error(f"{args.mode} mode does not load a quicksave")
    if (args.content_overlay or args.create_content_overlay) and not args.campaign_profile:
        parser.error("An alternate overlay requires --campaign-profile")
    if args.campaign_profile and args.mode not in ("kejim", "base"):
        parser.error("--campaign-profile is only used by the Kejim campaign")
    try:
        if args.bake_pit2:
            from bake_pit2 import bake
            if args.q4 is None:
                parser.error("--bake-pit2 requires the retail Quake 4 path in --q4")
            bake(require_directory(args.q4), platform_filenames()[0])
            return
        if args.stage_built_jkx:
            stage_windows_build()
            return
        if args.generate_wrappers is not None:
            print(json.dumps(generate_wrappers(args.generate_wrappers, args.overwrite_wrappers), indent=2))
            return
        plan = launch_plan(args)
        if args.validate_only or args.create_content_overlay:
            print(json.dumps(plan, indent=2))
            return
        if args.mode != "editor":
            write_config(plan)
            if args.mode == "join-ffa":
                write_multiplayer_bindings(Path(plan["profile"]), Path(plan["runtime"]))
            prepare_screenshots(plan)
        else:
            Path(plan["profile"], plan["game"], "logs").mkdir(parents=True, exist_ok=True)
        Path(plan["cache"]).mkdir(parents=True, exist_ok=True)
        subprocess.Popen(plan["command"], cwd=plan["runtime"])
    except (OSError, ValueError, RuntimeError, subprocess.CalledProcessError) as error:
        parser.exit(2, f"{parser.prog}: {error}\n")


if __name__ == "__main__":
    main()
