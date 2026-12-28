# Copyright (C) 2026 JKX
"""Check the native map whitelist against both release packaging paths."""

from pathlib import Path
import re
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
import jkx_catalog
import package_jkx_windows


class MapListTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.text = jkx_catalog.MAP_LIST.read_text(encoding="ascii")

    def test_release_scope(self):
        entries = jkx_catalog.recipes()
        self.assertEqual(list(entries), ["jk2/pit", "jk3/yavin1b", "jk3/yavin1"])
        self.assertEqual(set(package_jkx_windows.recipe()["maps"]), {"kejim_post", "pit", "pit2"})
        for name, body in entries.items():
            with self.subTest(name=name):
                self.assertEqual(re.findall(r'^map "([^"]+)" "[a-f0-9]{64}" \{', body, re.M), [name])
                self.assertIn(f'require "maps/{name}.map"', body)
                self.assertIn(f'require "maps/{name}.proc"', body)
                self.assertIn(f'require "maps/{name}.cm"', body)
                required = re.findall(r'^    require "([^"]+)"$', body, re.M)
                self.assertEqual(len(required), len(set(required)))
                self.assertIn(f"maps/{name}.sightgrid", required)
                self.assertNotIn('"sight-grid"', body)
                self.assertNotIn('"waypoints"', body)
                if name.startswith("jk3/"):
                    self.assertNotIn('"icarus-translate"', body)
                    self.assertNotIn('"link-scene"', body)
                    self.assertLess(body.index('"movies"'), body.index('"scene"'))
                    self.assertEqual(len(re.findall(r'"movies"$', body, re.M)), 1)
                    for speaker in ("rosh", "jaden_male", "jaden_fmle"):
                        self.assertIn(f'"voice" "{speaker}"\n    jobs "jobs/voice.txt"', body[:body.index('"scene"')])
                    self.assertNotIn('"roq"', body)
                    for cue in ("button1", "esc"):
                        self.assertIn(f"sound/jk3/interface/{cue}.wav", required)

    def test_installer_post_only_exports_precompile_outputs(self):
        maps = "".join(jkx_catalog.recipes().values())
        catalog = jkx_catalog.catalog()
        self.assertTrue(catalog.startswith(maps))
        post = catalog[len(maps):]
        self.assertRegex(post, r'^setup "jk2/kejim_post" "[a-f0-9]{64}" \{\n')
        self.assertEqual(post.count("}\n"), 1)
        self.assertNotIn('"dmap"', post)
        self.assertNotIn('"jk2-next-base"', post)
        commands, required = post.split("    restart\n")
        rows = [re.findall(r'"([^"]+)"', line) for line in commands.splitlines()[1:]]
        plan = package_jkx_windows.recipe()
        phases = [cmd for phase in plan["phases"] for cmd in phase["commands"]]
        self.assertEqual(rows[:-1], phases)
        self.assertEqual(rows.count(["jkxQ3Convert", "--title", "jk2", "outcast-saber-sounds", "@retail@"]), 1)
        self.assertEqual(rows[-1:], plan["maps"]["kejim_post"]["commands"])
        self.assertEqual([cmd[3] for cmd in rows[-1:]], ["scene"])
        outputs = re.findall(r'^    require "([^"]+)"$', required, re.M)
        self.assertEqual(len(outputs), len(set(outputs)))
        self.assertTrue(all(path in outputs for phase in plan["phases"] for path in phase["outputs"]))
        for recipe in (post, jkx_catalog.recipes()["jk2/pit"]):
            self.assertEqual(recipe.count('require "materials/jk2/goggles_mask.mtr"'), 1)
            self.assertEqual(recipe.count('"outcast-gameplay-sounds" "@retail@"'), 1)
            for cue in ("weapons/force/lightning2", "weapons/baton/idle", "player/use_sentry",
                        "effects/energy_crackle", "weapons/saber/saberhum4", "chars/kyle/misc/pain25"):
                self.assertIn(f'require "sound/jk2/{cue}.wav"', recipe)
            for alias in ("lightning_loop", "baton_idle", "use_sentry", "energy_crackle", "saberhum4", "player_pain25"):
                self.assertNotIn(f'"sound/jk2/{alias}.wav"', recipe)
            self.assertEqual(recipe.count('"outcast-saber-sounds" "@retail@"'), 1)
            for cue in ("saberspin", "saberhit", "saberspin1", "saberspin2", "saberspin3"):
                self.assertIn(f'require "sound/jk2/weapons/saber/{cue}.wav"', recipe)
                self.assertNotIn(f'require "sound/jk2/{cue}.wav"', recipe)
        self.assertEqual([path for path in outputs if path.startswith("maps/")], [
            f"maps/jk2/kejim_post.{suffix}" for suffix in ("map", "script", "entities.json", "sightgrid", "waypoints")
        ])

    def test_release_order_comes_from_whitelist(self):
        lines = self.text.splitlines()
        rows = [line for line in lines if line.startswith("{")]
        self.assertEqual([row.name for row in jkx_catalog.release_rows("\n".join(reversed(rows)))],
                         ["jk3/yavin1", "jk3/yavin1b", "jk2/pit"])

    def test_diagnostic_maps_do_not_enter_release_or_lighting(self):
        rows = {r.name: r for r in jkx_catalog.map_rows(self.text)}
        self.assertEqual(len([r for r in rows.values() if r.name.startswith("jk2/") and not r.derived]), 45)
        academy = [r for r in rows.values() if r.name.startswith("jk3/") and not r.derived]
        self.assertEqual(sum(r.modes == "sp" for r in academy), 34)
        self.assertEqual(sum(r.modes != "sp" for r in academy), 23)
        for name in ("jk2/kejim_base", "jk2/ffa_deathstar", "jk2/duel_carbon", "jk3/t3_rift", "jk3/ctf2"):
            self.assertEqual(rows[name].status, "development")
        for name in ("jk2/cairn_dock1", "jk2/doom_comm", "jk2/doom_detention", "jk2/doom_shields",
                     "jk3/kor2", "jk3/duel8", "jk3/ffa2", "jk3/siege_desert"):
            self.assertEqual(rows[name].status, "experimental")
        self.assertEqual(rows["jk2/kejim_base"].profile, "base")
        self.assertEqual(rows["jk3/academy1"].profile, "academy1")
        self.assertEqual(rows["jk3/siege_korriban"].modes, "siege")
        self.assertEqual(rows["jk3/ctf2"].modes, "ctf,tdm")
        for r in rows.values():
            if not r.derived:
                prefix = "maps/mp/" if r.name.startswith("jk3/") and r.modes != "sp" else "maps/"
                self.assertEqual(r.source, prefix + r.name.split("/")[1] + ".bsp")
        self.assertEqual(set(jkx_catalog.lighting_maps()),
                         {"jk2/kejim_post", "jk2/pit", "jk2/pit2", "jk3/yavin1b", "jk3/yavin1"})

    def test_staged_pointfiles_are_read_only_and_development_only(self):
        temp = Path(__file__).resolve().parents[2] / ".tmp"
        temp.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=temp) as work:
            evidence, staged = Path(work) / "evidence", Path(work) / "staged"
            for root in (evidence, staged):
                (root / "jk2").mkdir(parents=True)
            with self.assertRaisesRegex(ValueError, "No leak pointfiles"):
                jkx_catalog.check_leaks(self.text, evidence, staged)
            name = "jk2/kejim_base.lin"
            (evidence / name).write_bytes(b"0 1 2\n")
            for content in (None, b"", b"0 1 3\n"):
                if content is not None:
                    (staged / name).write_bytes(content)
                with self.assertRaisesRegex(ValueError, "pointfile"):
                    jkx_catalog.check_leaks(self.text, evidence, staged)
            (staged / name).write_bytes(b"0 1 2\n")
            with self.assertRaisesRegex(ValueError, "Missing development pointfiles"):
                jkx_catalog.check_leaks(self.text, evidence, staged)
            sample = "\n".join(line for line in self.text.splitlines()
                               if '"development"' not in line or '"jk2/kejim_base"' in line)
            self.assertEqual(jkx_catalog.check_leaks(sample, evidence, staged), [staged / name])
            stale = staged / "jk2/artus_mine.lin"
            stale.write_bytes(b"0 1 2\n")
            with self.assertRaisesRegex(ValueError, "Stale pointfile"):
                jkx_catalog.check_leaks(sample, evidence, staged)
            stale.unlink()
            for stem in ("pit", "pit2", "artus_mine", "unlisted"):
                for root in (evidence, staged):
                    (root / "jk2" / (stem + ".lin")).write_bytes(b"0 1 2\n")
                with self.assertRaisesRegex(ValueError, f"jk2/{stem} is "):
                    jkx_catalog.check_leaks(self.text, evidence, staged)

    def test_reject_unsupported_release_entries(self):
        for old, new in (
            ('"development"', '"playable"'),
            ('"experimental"', '"playable"'),
            ('"sp"', '"sp,ffa"'),
            ('"maps/pit.bsp"', '"maps/other.bsp"'),
            ('"retail"', '"grouped"'),
            ('"standalone_pit2"', '"pit"'),
            ('"playable", true', '"playable", false'),
            ('"jk3/yavin1b"', '"JK2/PIT"'),
            ('"playable"', '"playble"'),
        ):
            with self.subTest(old=old, new=new), self.assertRaises(ValueError):
                jkx_catalog.release_rows(self.text.replace(old, new, 1))

    def test_reject_standalone_drift(self):
        with patch.object(package_jkx_windows, "recipe", return_value={"maps": {"pit": {}}}):
            with self.assertRaisesRegex(ValueError, "Standalone"):
                jkx_catalog.release_rows(self.text)

    def test_reject_malformed_row(self):
        with self.assertRaisesRegex(ValueError, "row"):
            jkx_catalog.release_rows(self.text + '\n{ "jk2/missing" },')


if __name__ == "__main__":
    unittest.main()
