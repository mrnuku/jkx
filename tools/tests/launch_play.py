#!/usr/bin/env python3
# Copyright (C) 2026 JKX
"""Exercise the JKX launcher without starting a game or using retail files."""

import hashlib
import json
import os
from pathlib import Path
import runpy
import subprocess
import sys
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch


ROOT = Path(__file__).resolve().parents[2]
LAUNCHER = ROOT / "tools/jkx/launch_play.py"
LAUNCH = runpy.run_path(str(LAUNCHER))


class LauncherTest(unittest.TestCase):
    def test_desktop_modules_follow_mesons_unprefixed_names(self):
        for platform, suffix in (("win32", ".dll"), ("linux", ".so"), ("darwin", ".dylib")):
            with self.subTest(platform=platform), patch.object(sys, "platform", platform):
                client, module = LAUNCH["platform_filenames"]()
                self.assertEqual(client, "jkx.exe" if platform == "win32" else "openQ4-client_x64")
                self.assertEqual(module, "game_x64" + suffix)

    def test_campaign_uses_title_paths(self):
        self.assertEqual(LAUNCH["CAMPAIGN_MAPS"], {
            "post": "jk2/kejim_post", "base": "jk2/kejim_base",
        })
        converter = runpy.run_path(str(ROOT / "tools/build/convert_kejim_campaign.py"))
        for kind in ("base", "post"):
            self.assertEqual(converter["campaign_map_dir"](kind), Path("jkx/maps/jk2"))
            arguments = converter["scene_arguments"](
                Path("retail"), kind, Path("input.bsp"), "raycast-grouped-grid")
            index = arguments.index("--namespace")
            self.assertEqual(arguments[index + 1], "jk2")
            self.assertIn("brush-world", arguments)
            legacy = converter["scene_arguments"](
                Path("retail"), kind, Path("input.bsp"), "retained", brush_world=False)
            self.assertIn("inline-world", legacy)
            self.assertNotIn("brush-world", legacy)

    def test_join_imports_latest_sp_keys_only(self):
        with TemporaryDirectory(dir=ROOT / ".tmp") as directory:
            root = Path(directory)
            bindings = LAUNCH["multiplayer_bindings"]
            self.assertIn('bind "q" "_impulse54"', bindings(root))
            for name in ("pit", "kejim"):
                (root / name / "baseoq4").mkdir(parents=True)
            older = root / "pit/baseoq4/openQ4Config.cfg"
            older.write_text('bind "q" "force push"\n')
            os.utime(older, (100, 100))
            (root / "kejim/baseoq4/openQ4Config.cfg").write_text(
                'unbindall\nseta sensitivity 2\nbind "j" "force pull"\nbind "k" "toggle saberStyle 1 2 3"\n'
                'bind "MOUSE2" "_zoom"\nbind "F11" "savegame quick"\nbind "KP_ENTER" "togglewaitingroom"\n')
            self.assertEqual(bindings(root).splitlines()[1:], [
                'bind "j" "_impulse55"', 'bind "k" "_impulse59"', 'bind "MOUSE2" "_zoom"'])

    def test_content_overlay_plan_and_quicksave(self):
        scratch = ROOT / ".tmp/jkx"
        scratch.mkdir(parents=True, exist_ok=True)
        with TemporaryDirectory(prefix="launch-test-", dir=scratch) as directory:
            root = Path(directory).resolve()
            runtime = root / "runtime"
            q4 = root / "retail"
            campaign = scratch / "test-profiles" / root.name
            campaign.parent.mkdir(exist_ok=True)
            # The published source profile is separate from the writable test root.
            with TemporaryDirectory(prefix=f"{root.name}-", dir=campaign.parent) as source:
                campaign = Path(source).resolve()
                profile = root / "interactive"
                overlay = root / "overlay"
                executable, module = LAUNCH["platform_filenames"]()
                for path in (runtime / executable, runtime / "jkx" / module, runtime / "jkx/mod.json",
                             q4 / "q4base/pak001.pk4"):
                    path.parent.mkdir(parents=True, exist_ok=True)
                    path.write_bytes(b"fixture")
                if os.name != "nt":
                    (runtime / executable).chmod(0o700)
                join = json.loads(subprocess.check_output([
                    sys.executable, str(LAUNCHER), "join-ffa", "--4k", "--borderless",
                    "--runtime", str(runtime), "--q4", str(q4), "--validate-only"], text=True))
                argv = join["command"]
                self.assertEqual(argv[-6:], ["+exec", LAUNCH["INTERACTIVE_CFG"], "+exec",
                                             LAUNCH["MP_BINDINGS_CFG"], "+connect", "127.0.0.1:28992"])
                settings = {argv[i + 1]: argv[i + 2] for i, arg in enumerate(argv) if arg == "+set"}
                for key, value in dict(fs_game="jkx", com_gameMode="MP", ui_autoJoin="1", ui_spectate="Play",
                                       r_windowWidth="3840", r_windowHeight="2160", r_borderless="1",
                                       r_fullscreen="0", r_screen="0", net_forceLatency="0", net_forceJitter="0",
                                       net_forceDrop="0").items():
                    self.assertEqual(settings[key], value, key)
                output = {}
                for name in LAUNCH["CAMPAIGN_MAPS"].values():
                    for suffix in ("map", "proc", "cm", "script", "aas32"):
                        relative = f"jkx/maps/{name}.{suffix}"
                        path = campaign / relative
                        path.parent.mkdir(parents=True, exist_ok=True)
                        payload = relative.encode()
                        path.write_bytes(payload)
                        output[relative] = hashlib.sha256(payload).hexdigest()
                manifest = {
                    "schemaVersion": 1, "title": "jk2", "campaign": "kejim",
                    "maps": LAUNCH["CAMPAIGN_MAPS"], "outputSha256": output,
                }
                (campaign / "campaign.json").write_text(json.dumps(manifest), encoding="utf-8")
                for name in ("configs", "savegames"):
                    private = campaign / "jkx" / name
                    private.mkdir()
                    (private / "fixture").write_bytes(b"private test profile")
                command = [
                    sys.executable, str(LAUNCHER), "kejim", "--runtime", str(runtime),
                    "--q4", str(q4), "--campaign-profile", str(campaign),
                    "--content-overlay", str(overlay), "--profile", str(profile),
                ]
                missing = subprocess.run(command + ["--validate-only"], capture_output=True, text=True)
                self.assertNotEqual(missing.returncode, 0)
                self.assertIn("Content overlay is missing", missing.stderr)
                self.assertFalse(overlay.exists())
                subprocess.run(command + ["--create-content-overlay"], capture_output=True, text=True, check=True)
                verified = json.loads(subprocess.check_output(command + ["--validate-only"], text=True))
                self.assertEqual(verified["command"][-2:], ["+map", LAUNCH["CAMPAIGN_MAPS"]["post"]])
                self.assertEqual(verified["content"], str(overlay))
                windowed = json.loads(subprocess.check_output(
                    command + ["--windowed", "--validate-only"], text=True))
                for display_plan, expected in ((verified, "1"), (windowed, "0")):
                    display_args = display_plan["command"]
                    display_settings = {display_args[i + 1]: display_args[i + 2]
                                        for i, arg in enumerate(display_args) if arg == "+set"}
                    self.assertEqual(display_settings["r_screen"], "0")
                    self.assertEqual(display_settings["r_multiScreen"], "0")
                    self.assertEqual(display_settings["r_borderless"], expected)
                    self.assertEqual(display_settings["r_fullscreen"], "0")
                self.assertFalse(profile.exists())
                borderless = json.loads(subprocess.check_output(
                    command + ["--borderless", "--validate-only"], text=True))
                arguments = borderless["command"]
                settings = {arguments[i + 1]: arguments[i + 2]
                            for i, argument in enumerate(arguments) if argument == "+set"}
                self.assertEqual(settings["r_fullscreen"], "0")
                self.assertEqual(settings["r_borderless"], "1")
                self.assertTrue({"sensitivity", "com_maxfps", "r_swapInterval"}.isdisjoint(settings))
                self.assertEqual(settings["com_skipModVideos"], "0")
                self.assertEqual(settings["g_autoSkipCinematics"], "0")
                quiet_video_plan = json.loads(subprocess.check_output(
                    command + ["--skip-roqs", "--validate-only"], text=True))
                arguments = quiet_video_plan["command"]
                settings = {arguments[i + 1]: arguments[i + 2]
                            for i, argument in enumerate(arguments) if argument == "+set"}
                self.assertEqual(settings["com_skipLogoVideos"], "1")
                self.assertEqual(settings["com_skipModVideos"], "1")
                self.assertEqual(settings["g_autoSkipCinematics"], "0")
                self.assertFalse(profile.exists())
                self.assertFalse((overlay / "jkx/savegames").exists())
                self.assertFalse((overlay / "jkx/configs").exists())
                save = profile / "jkx/savegames/Quicksave1.save"
                save.parent.mkdir(parents=True)
                save.write_bytes(b"player data")
                resumed = json.loads(subprocess.check_output(command + ["--quicksave", "--validate-only"], text=True))
                self.assertEqual(resumed["command"][-2:], ["+loadGame", "Quicksave1"])
                self.assertEqual(save.read_bytes(), b"player data")
                self.assertFalse((profile / "jkx/configs").exists())
                compiled = campaign / next(iter(output))
                compiled.write_bytes(b"changed")
                stale = subprocess.run(command + ["--validate-only"], capture_output=True, text=True)
                self.assertNotEqual(stale.returncode, 0)
                self.assertIn("no longer matches its manifest", stale.stderr)

    def test_vulkan_shortcuts(self):
        scratch = ROOT / ".tmp/jkx"
        scratch.mkdir(parents=True, exist_ok=True)
        with TemporaryDirectory(dir=scratch) as directory:
            root = Path(directory)
            runtime = root / "runtime"
            client, module = LAUNCH["platform_filenames"]()
            for path in (runtime / client, runtime / "jkx" / module, runtime / "jkx/mod.json",
                         runtime / "renderer-vk_x64.dll", root / "retail/q4base/pak001.pk4"):
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(b"fixture")
            (runtime / client).chmod(0o700)
            for name, target in (("Menu", None), ("Yavin1", "jk3/yavin1"), ("Yavin1b", "jk3/yavin1b")):
                if target:
                    for suffix in ("map", "proc", "cm", "aas32"):
                        path = runtime / "jkx/maps" / f"{target}.{suffix}"
                        path.parent.mkdir(parents=True, exist_ok=True)
                        path.write_bytes(b"fixture")
                args = LAUNCH["WRAPPERS"][f"Start-{name}-4K-Vulkan.cmd"].split()
                plan = json.loads(subprocess.check_output([
                    sys.executable, str(LAUNCHER), *args, "--runtime", str(runtime),
                    "--q4", str(root / "retail"), "--validate-only"], text=True))
                self.assertEqual(plan["map"], target)
                argv = plan["command"]
                settings = {argv[i + 1]: argv[i + 2] for i, arg in enumerate(argv) if arg == "+set"}
                self.assertNotIn("jkx_enhanceModel", settings)
                expected = runtime / "interactive" / ("pit" if target else "kejim")
                for key in ("fs_savepath", "fs_homepath", "fs_devpath"):
                    self.assertEqual(Path(settings[key]), expected)
                self.assertEqual(Path(settings["fs_cachepath"]), runtime / "runtime-cache")
                self.assertEqual(Path(settings["jkx_upscalePath"]), runtime)
                pack = runtime / "jkx/jkx_upscale.pk4"
                pack.write_bytes(b"fixture")
                enhanced = json.loads(subprocess.check_output([
                    sys.executable, str(LAUNCHER), *args, "--runtime", str(runtime),
                    "--q4", str(root / "retail"), "--validate-only"], text=True))["command"]
                self.assertEqual(enhanced[enhanced.index("jkx_enhanceModel") + 1], "auto")
                pack.unlink()
                for key, value in dict(r_renderApi="vulkan", r_useShadowMap="1", r_shadowMapCSM="1",
                                       r_shadowMapSunSize="2048", r_shadowMapAtlasSize="8192",
                                       r_shadows="1", r_borderless="1", r_fullscreen="0", r_screen="0",
                                       r_windowWidth="3840", r_windowHeight="2160").items():
                    self.assertEqual(settings[key], value, key)
                self.assertNotIn("r_shadowMapSize", settings)
                self.assertNotIn("r_shadowMapPointSize", settings)
                self.assertNotIn("com_maxfps", settings)
                self.assertNotIn("r_swapInterval", settings)
                self.assertNotIn("r_bloom", settings)
                hdr_args = LAUNCH["WRAPPERS"][f"Start-{name}-4K-Vulkan-HDR.cmd"].split()
                self.assertEqual(hdr_args, args + ["--hdr-bloom"])
                hdr = json.loads(subprocess.check_output([
                    sys.executable, str(LAUNCHER), *hdr_args, "--runtime", str(runtime),
                    "--q4", str(root / "retail"), "--validate-only"], text=True))
                self.assertEqual(hdr["map"], target)
                argv = hdr["command"]
                actual = {argv[i + 1]: argv[i + 2] for i, arg in enumerate(argv) if arg == "+set"}
                self.assertEqual(actual, dict(settings, r_hdrSceneTarget="1", r_hdrToneMap="1",
                    r_hdrAutoExposure="0", r_hdrExposure="1", r_skipPostProcess="0", r_multiSamples="0",
                    r_bloom="1", r_bloomMipCount="4", r_bloomSoftKnee="0.18", r_bloomThreshold="1.05",
                    r_bloomIntensity="0.5", r_bloomRadius="1.55", g_weaponBloom="1"))

    def test_wrapper_generation_refuses_existing_files(self):
        scratch = ROOT / ".tmp/jkx"
        scratch.mkdir(parents=True, exist_ok=True)
        with TemporaryDirectory(prefix="launcher-wrappers-", dir=scratch) as directory:
            destination = Path(directory)
            existing = destination / "Start-Kejim.cmd"
            existing.write_bytes(b"keep me")
            command = [sys.executable, str(LAUNCHER), "--generate-wrappers", str(destination)]
            refused = subprocess.run(command, capture_output=True, text=True)
            self.assertNotEqual(refused.returncode, 0)
            self.assertEqual(existing.read_bytes(), b"keep me")
            self.assertFalse((destination / "Start-Menu.cmd").exists())
            result = json.loads(subprocess.check_output(command + ["--overwrite-wrappers"], text=True))
            self.assertEqual(len(result), len(LAUNCH["WRAPPERS"]))
            self.assertIn("launch_play.py", existing.read_text(encoding="utf-8"))
            yavin = (destination / "Start-Yavin1-4K.cmd").read_text(encoding="utf-8")
            self.assertIn("yavin1 --4k --borderless %*", yavin)
            self.assertIn("menu --windowed %*", (destination / "Start-Menu-Windowed.cmd").read_text(encoding="utf-8"))
            self.assertIn("kejim --windowed %*", (destination / "Start-Kejim-Windowed.cmd").read_text(encoding="utf-8"))
            self.assertIn("lighting-lab %*", (destination / "Start-Lighting-Lab.cmd").read_text(encoding="utf-8"))


if __name__ == "__main__":
    unittest.main()
