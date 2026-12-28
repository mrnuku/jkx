# Copyright (C) 2026 JKX
"""Protect custom staged bot definitions during a native roster refresh."""
from pathlib import Path
from hashlib import sha256
import json
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from stage_jk2_bots import force_label_upgrade, force_menu_tables, numbered_voice_refresh, roster_refresh
from refresh_arena_defs import publish_declaration, verify_upgrade


from convert_kejim_campaign import collect_campaign_batch


class BotRefresh(unittest.TestCase):
    def test_force_tables(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root / "jkx/strings").mkdir(parents=True)
            for title, first in (("jk2", 90066000), ("jk3", 91200200)):
                tables = [Path(f"jkx/strings/{language}_{title}_force.lang")
                          for language in ("english", "french", "german", "spanish")]
                labels = [f'"#str_{first + i}" "Label {i}"' for i in range(29 if title == "jk3" else 26)]
                for path in tables:
                    (root / path).write_text("\n".join(labels), encoding="ascii")
                self.assertEqual(list(force_menu_tables(title, root.joinpath)), tables)
                for invalid in (labels[:-1], labels[:-1] + labels[:1]):
                    (root / tables[-1]).write_text("\n".join(invalid), encoding="ascii")
                    with self.assertRaises(ValueError):
                        list(force_menu_tables(title, root.joinpath))

    def test_role_labels_only_extend_the_native_table(self):
        labels = [f'"#str_{91200200 + i}" "Label {i}"' for i in range(29)]
        before = ("{\n" + "\n".join(labels[:26]) + "\n}\n").encode("ascii")
        after = ("{\n" + "\n".join(labels) + "\n}\n").encode("ascii")
        self.assertTrue(force_label_upgrade(before, after))
        self.assertFalse(force_label_upgrade(before.replace(b"Label", b"Custom"), after))
        self.assertFalse(force_label_upgrade(before, after.replace(b"91200226", b"91200225")))

    def test_direct_publication_preserves_roster_template(self):
        with tempfile.TemporaryDirectory() as folder:
            game = Path(folder).resolve()
            key = "def/jk2mp_forcecfg.def"
            old = game / key
            old.parent.mkdir()
            old.write_bytes(b"roster")
            fresh = game / "q3campaign" / key

            def export(label, command):
                fresh.parent.mkdir(parents=True, exist_ok=True)
                fresh.write_bytes(b"arena")
                return f"jkxQ3Convert: campaign output {key}\ncomplete"

            self.assertEqual(collect_campaign_batch(game, export, "arena", [], "complete", publish_directly=True), [key])
            self.assertEqual(old.read_bytes(), b"roster")
            self.assertEqual(fresh.read_bytes(), b"arena")
            fresh.unlink()
            with self.assertRaises(FileExistsError):
                collect_campaign_batch(game, export, "campaign", [], "complete")

    def test_siege_speed_upgrade(self):
        old = b'"title" "jk3"\n"arenaOrder" "3"\n"Siege" "1"\n"siege1_class1_playerClass" "0"\n'
        new = old + b'"siege1_class1_speed" "1.25"\n'
        self.assertEqual(verify_upgrade(old, new, "jk3"), 3)
        with self.assertRaises(ValueError):
            verify_upgrade(new.replace(b"1.25", b"2.5"), new, "jk3")
        with self.assertRaises(ValueError):
            verify_upgrade(old, new.replace(b"1_speed", b"2_speed"), "jk3")

    def test_siege_class_upgrade(self):
        old = b'"title" "jk3"\n"arenaOrder" "3"\n"Siege" "1"\n"siege1_class1_name" "Scout"\n'
        new = old + b'"siege1_class1_model" "jan"\n"siege1_class1_skin" "siege"\n'
        self.assertEqual(verify_upgrade(old, new, "jk3"), 3)
        for invalid in (new.replace(b"Scout", b"Custom"), new.replace(b"1_skin", b"2_skin")):
            with self.assertRaises(ValueError):
                verify_upgrade(old, invalid, "jk3")
        with tempfile.TemporaryDirectory(dir=Path(__file__).resolve().parents[2] / ".tmp") as work:
            target = Path(work) / "scene.def"
            receipt = Path(work) / "receipt.json"
            target.write_bytes(old)
            owners = {"def/scene.def": sha256(old).hexdigest(), "map": "unchanged"}
            receipt.write_text(json.dumps(owners))
            publish_declaration(target, old, new, receipt, "jk3")
            owners["def/scene.def"] = sha256(new).hexdigest()
            self.assertEqual(json.loads(receipt.read_bytes()), owners)
            self.assertEqual(target.read_bytes(), new)
            with self.assertRaises(ValueError):
                publish_declaration(target, old, new, receipt, "jk3")

    def test_prior_metadata_receipt(self):
        body = b'"name" "Imperial Drop Zone"\n"CTF" "1"\n'
        loading = b'"loading_name" "Imperial Drop Zone"\n' + body
        fresh = b'"title" "jk3"\n"arenaOrder" "0"\n' + loading
        custom = fresh.replace(b'"CTF" "1"', b'"CTF" "0"')
        with tempfile.TemporaryDirectory(dir=Path(__file__).resolve().parents[2] / ".tmp") as work:
            target = Path(work) / "jk3_ctf1.def"
            receipt = Path(work) / "receipt.json"
            key = "def/" + target.name
            target.write_bytes(fresh)
            for prior in (body, loading):
                owners = {key: sha256(prior).hexdigest(), "map": "unchanged"}
                receipt.write_text(json.dumps(owners))
                self.assertEqual(publish_declaration(target, fresh, fresh, receipt, "jk3"), "receipt repaired")
                owners[key] = sha256(fresh).hexdigest()
                self.assertEqual(json.loads(receipt.read_bytes()), owners)
                self.assertEqual(target.read_bytes(), fresh)
                self.assertEqual(publish_declaration(target, fresh, fresh, receipt, "jk3"), "unchanged")

            receipt.write_text(json.dumps({"map": "unchanged"}))
            self.assertEqual(publish_declaration(target, fresh, fresh, receipt, "jk3"), "unchanged")
            self.assertEqual(json.loads(receipt.read_bytes()), {"map": "unchanged"})
            receipt.write_text(json.dumps({key: sha256(custom).hexdigest()}))
            with self.assertRaises(ValueError):
                publish_declaration(target, fresh, fresh, receipt, "jk3")
            target.write_bytes(custom)
            receipt.write_text(json.dumps({key: sha256(body).hexdigest()}))
            before = receipt.read_bytes()
            with self.assertRaises(ValueError):
                verify_upgrade(custom, fresh, "jk3")
            with self.assertRaises(RuntimeError):
                publish_declaration(target, fresh, fresh, receipt, "jk3")
            self.assertEqual(receipt.read_bytes(), before)
            self.assertEqual(target.read_bytes(), custom)

    def test_profile(self):
        old = b'entityDef jk2mp_roster {\n}\nentityDef "jk2mp_bot_Luke" {\n"reflex" "200"\n}\n'
        new = old.replace(b'"reflex"', b'"personality" "botfiles/luke.jkb"\n"gender" "male"\n"reflex"')
        self.assertTrue(roster_refresh(old, new, 1))
        self.assertFalse(roster_refresh(old.replace(b"200", b"100"), new, 1))
        self.assertFalse(roster_refresh(old, new.replace(b"Luke", b"Kyle"), 1))
        self.assertFalse(roster_refresh(old, new, 2))

    def test_voice(self):
        old = b'"snd_death" "jk2mp/voice/Luke/death"\n'
        new = old + b'"snd_death1" "jk2mp/voice/Luke/death1"\n'
        self.assertTrue(numbered_voice_refresh(old, new))
        self.assertFalse(numbered_voice_refresh(old.replace(b"Luke", b"Kyle"), new))
        self.assertFalse(numbered_voice_refresh(old, new.replace(b"death1", b"taunt1")))


if __name__ == "__main__":
    unittest.main()
