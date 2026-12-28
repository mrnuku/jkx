#!/usr/bin/env python3
# Copyright (C) 2026 JKX
"""Exercise portable build dispatch without configuring or modifying real builds."""

import importlib.util
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch


ROOT = Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location("meson_entry", ROOT / "tools/build/meson_setup.py")
entry = importlib.util.module_from_spec(spec)
spec.loader.exec_module(entry)


class EntryTests(unittest.TestCase):
    def setUp(self):
        (ROOT / ".tmp").mkdir(exist_ok=True)
        self.temp = tempfile.TemporaryDirectory(dir=ROOT / ".tmp")
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.build = self.root / "build with spaces"
        (self.build / "meson-private").mkdir(parents=True)
        (self.build / "meson-private/coredata.dat").touch()
        (self.build / "meson-info").mkdir()
        self.options = [{"name": "build_games", "value": False},
                        {"name": "b_vscrt", "value": entry.CRT},
                        {"name": "prefix", "value": str(self.root / "package")}]
        self.write_options()

    def write_options(self):
        (self.build / "meson-info/intro-buildoptions.json").write_text(json.dumps(self.options))

    def invoke(self, args, *, windows=False):
        env = {"OPENQ4_SKIP_ICON_SYNC": "1"}
        with patch.object(entry, "prepare_environment", return_value=(env, windows)), \
             patch.object(entry, "meson_command", return_value=["meson"]), \
             patch.object(entry, "run") as runner:
            self.assertEqual(entry.main(args), 0)
            return [call.args[0] for call in runner.call_args_list]

    def test_build_paths_and_missing_argument(self):
        for flags in (["-C", "some space"], ["-Csome space"]):
            self.assertEqual(entry.build_directory(["compile", *flags], self.root),
                             self.root / "some space")
        with self.assertRaises(ValueError):
            entry.build_directory(["compile", "-C"], self.root)

    def test_crt_policy_both_spellings(self):
        args = ["setup", "build", "-D", "b_vscrt=md", "-Db_vscrt=mdd", "-Dother=1"]
        result = entry.setup_policy(args, True)
        self.assertNotIn("b_vscrt=md", result)
        self.assertNotIn("-Db_vscrt=mdd", result)
        self.assertIn("-Dother=1", result)
        self.assertEqual(result[-1], "-Db_vscrt=static_from_buildtype")
        self.assertEqual(entry.setup_policy(args, False), args)

    def test_cross_build_skips_windows_vendor_setup(self):
        for flags in (["setup", "--cross-file", "android.ini"],
                      ["setup", "--cross-file=android.ini"]):
            with patch.object(entry.sys, "platform", "win32"), \
                 patch.object(entry, "windows_environment") as vendor:
                self.assertFalse(entry.prepare_environment(flags, self.build)[1])
                vendor.assert_not_called()
        machines = {"host": {"system": "android", "cpu_family": "aarch64"},
                    "build": {"system": "windows", "cpu_family": "x86_64"}}
        (self.build / "meson-info/intro-machines.json").write_text(json.dumps(machines))
        self.assertTrue(entry.is_cross_build(["compile"], self.build))
        self.assertFalse(entry.is_cross_build(["setup", str(self.root / "new-build")], self.build))
        machines["host"]["system"] = "windows"
        (self.build / "meson-info/intro-machines.json").write_text(json.dumps(machines))
        self.assertFalse(entry.is_cross_build(["compile"], self.build))

    def test_unix_environment_has_no_windows_flags_or_setup(self):
        for system in ("linux", "darwin"):
            with patch.object(entry.sys, "platform", system), \
                 patch.dict(os.environ, {}, clear=True), \
                 patch.object(entry, "windows_environment") as vendor:
                env, windows = entry.prepare_environment(["compile"], self.build)
                self.assertFalse(windows)
                vendor.assert_not_called()
                if system == "darwin":
                    self.assertEqual(env["MACOSX_DEPLOYMENT_TARGET"], "11.0")

    def test_compile_does_not_touch_install(self):
        for windows in (False, True):
            calls = self.invoke(["compile", "-C", str(self.build), "client"], windows=windows)
            self.assertEqual(calls[0], ["meson", "compile", "-C", str(self.build), "client"])
            self.assertFalse(any("--install-dir" in call for call in calls))
            self.assertEqual(len(calls), 2 if windows else 1)

    def test_install_uses_configured_prefix_and_skips_subprojects(self):
        calls = self.invoke(["install", "-C", str(self.build), "--no-rebuild"], windows=True)
        self.assertIn("--skip-subprojects", calls[0])
        self.assertFalse(any("check_staged_content_edits.py" in arg for call in calls for arg in call))
        self.assertEqual(calls[-1][-2:], ["--install-dir", str(self.root / "package")])

    def test_failure_does_not_stage_runtime(self):
        with patch.object(entry, "prepare_environment", return_value=({"OPENQ4_SKIP_ICON_SYNC": "1"}, True)), \
             patch.object(entry, "meson_command", return_value=["meson"]), \
             patch.object(entry, "run", side_effect=subprocess.CalledProcessError(7, "meson")) as runner:
            with self.assertRaises(subprocess.CalledProcessError) as caught:
                entry.main(["compile", "-C", str(self.build)])
            self.assertEqual(caught.exception.returncode, 7)
            self.assertEqual(runner.call_count, 1)

    def test_no_implicit_recreation_of_missing_build(self):
        with self.assertRaisesRegex(ValueError, "Run setup explicitly"):
            self.invoke(["compile", "-C", str(self.root / "missing")])

    def test_real_child_receives_literal_arguments(self):
        output = self.root / "received.json"
        stub = self.root / "meson stub.py"
        stub.write_text("import json,sys\nfrom pathlib import Path\n"
                        f"Path({str(output)!r}).write_text(json.dumps(sys.argv[1:]))\n")
        flags = ["compile", "-C", str(self.build), 'name with spaces & $(literal);%PATH%']
        env = dict(os.environ, OPENQ4_SKIP_ICON_SYNC="1")
        with patch.object(entry, "prepare_environment", return_value=(env, False)), \
             patch.object(entry, "meson_command", return_value=[sys.executable, str(stub)]):
            self.assertEqual(entry.main(flags), 0)
        self.assertEqual(json.loads(output.read_text()), flags)

    def test_inventory_change_reconfigures_before_compile(self):
        self.options[0]["value"] = True
        self.write_options()
        with patch.object(entry.subprocess, "run", return_value=subprocess.CompletedProcess([], 3)):
            calls = self.invoke(["compile", "-C", str(self.build)], windows=True)
        self.assertEqual(calls[0][:3], ["meson", "setup", "--reconfigure"])
        self.assertIn("-Db_vscrt=static_from_buildtype", calls[0])
        self.assertEqual(calls[1][1], "compile")

    def test_inventory_failure_is_not_a_reconfigure_request(self):
        self.options[0]["value"] = True
        self.write_options()
        with patch.object(entry, "prepare_environment", return_value=({}, False)), \
             patch.object(entry, "meson_command", return_value=["meson"]), \
             patch.object(entry.subprocess, "run", return_value=subprocess.CompletedProcess([], 9)), \
             patch.object(entry, "run") as runner:
            self.assertEqual(entry.main(["compile", "-C", str(self.build)]), 9)
            runner.assert_not_called()

    def test_unsupported_windows_destdir_fails_before_any_mutation(self):
        with patch.object(entry, "prepare_environment", return_value=({"DESTDIR": "other"}, True)), \
             patch.object(entry, "meson_command", return_value=["meson"]), \
             patch.object(entry, "run") as runner:
            with self.assertRaisesRegex(ValueError, "DESTDIR"):
                entry.main(["install", "-C", str(self.build)])
            runner.assert_not_called()


if __name__ == "__main__":
    unittest.main()
