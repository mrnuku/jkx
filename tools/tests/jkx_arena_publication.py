# Copyright (C) 2026 JKX
"""Verify Academy arena dependencies without publishing a scene."""
import json
from hashlib import sha256
from pathlib import Path
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from convert_jk3_arena import arena_actor_media, arena_chunks, chunk_graphs, validate_starts
import convert_jk3_arena as arena
import convert_yavin as yavin


class ArenaPublication(unittest.TestCase):
    def test_campaign_wave_keeps_one_verified_owner(self):
        with tempfile.TemporaryDirectory(dir=ROOT / ".tmp") as work:
            root = Path(work).resolve()
            game = root / "export"
            key = "sound/jk3/chars/luke/misc/test.wav"
            receipt = root / ".tmp/jkx/jk3-selection.json"
            receipt.parent.mkdir(parents=True)
            data = b"sample"
            prior = {key: sha256(data).hexdigest()}
            staged = root / "runtime/jkx" / key
            for path in (game / key, staged):
                path.parent.mkdir(parents=True)
                path.write_bytes(data)
            with patch.multiple(yavin, ROOT=root, RUNTIME=root / "runtime"):
                with self.assertRaises(FileExistsError):
                    list(yavin.campaign_outputs(game, [key], {}))
                receipt.write_text(json.dumps(prior))
                self.assertEqual(list(yavin.campaign_outputs(game, [key, "def/x.def"], {})), ["def/x.def"])
                self.assertEqual(list(yavin.campaign_outputs(game, [key], prior)), [key])
                (game / key).write_bytes(b"different")
                with self.assertRaises(ValueError):
                    list(yavin.campaign_outputs(game, [key], {}))
                self.assertEqual(staged.read_bytes(), data)

    def test_retry_owns_only_generated_files(self):
        args = SimpleNamespace(map="ctf1", step="republish")
        with tempfile.TemporaryDirectory(dir=ROOT / ".tmp") as work:
            root = Path(work).resolve()
            profile = root / "profile"
            runtime = root / "runtime"
            original = {"maps/jk3/ctf1.map": b"old map", "models/jk3/flags/r_flag.md3": b"unscaled"}
            for key, data in original.items():
                target = runtime / "jkx" / key
                target.parent.mkdir(parents=True, exist_ok=True)
                target.write_bytes(data)
            receipt = root / ".tmp/jkx/ctf1-published.json"
            receipt.parent.mkdir(parents=True)
            receipt.write_text(json.dumps({key: sha256(data).hexdigest() for key, data in original.items()}))
            key = "maps/jk3/ctf1.entities.json"
            metadata = profile / "jkx" / key
            retry = profile / "ctf1-refresh/failed" / key
            for path, data in ((metadata, b"old metadata"), (retry, b"fresh metadata")):
                path.parent.mkdir(parents=True)
                path.write_bytes(data)
            installed_map = runtime / "jkx/maps/jk3/ctf1.map"
            with (patch.multiple(arena, ROOT=root, RUNTIME=runtime, PROFILE=profile),
                  patch.object(arena, "publish") as publish,
                  patch.object(arena.subprocess, "run") as run):
                with self.assertRaises(json.JSONDecodeError):
                    arena.refresh(args)
                self.assertEqual(metadata.read_bytes(), b"old metadata")
                self.assertEqual(retry.read_bytes(), b"fresh metadata")
                self.assertEqual(installed_map.read_bytes(), b"old map")
                publish.assert_not_called()
                installed_map.write_bytes(b"edited")
                with self.assertRaises(FileExistsError):
                    arena.refresh(args)
                self.assertEqual(installed_map.read_bytes(), b"edited")
                installed_map.write_bytes(b"old map")
                with patch.object(arena, "validate_prepared_arena"):
                    publish.side_effect = ValueError("unresolved dependency")
                    with self.assertRaisesRegex(ValueError, "unresolved dependency"):
                        arena.refresh(args)
                    self.assertEqual(installed_map.read_bytes(), b"old map")
                    self.assertEqual(metadata.read_bytes(), b"old metadata")
                    self.assertEqual(retry.read_bytes(), b"fresh metadata")
                    publish.assert_called_once_with("ctf1", {"models/jk3/flags/r_flag.md3": sha256(b"unscaled").hexdigest()})
                    run.assert_not_called()

    def test_ctf_scene_bindings(self):
        source = [
            {"classname": "info_player_deathmatch", "origin": "0 0 0"},
            {"classname": "func_plat", "speed": "600"},
            {"classname": "trigger_hurt", "dmg": "-1"},
        ]
        text = ('"arena_start" "info_player_deathmatch"\n"name" "q3_start_0"\n'
                '"q3_source_entity" "0"\n"origin" "0 0 0"\n}\n{\n'
                '"classname" "world_binary"\n"name" "q3_plat_1"\n"model" "q3_plat_1"\n'
                '"source_classname" "func_plat"\n"speed" "600"\n}\n{\n'
                '"name" "q3_trigger_2"\n"dmg" "-1"\n"falling_to_death" "1"\n}\n')
        for i, (side, kind) in enumerate((("red", "marine"), ("blue", "strogg")), 3):
            source.append({"classname": f"team_CTF_{side}flag", "origin": f"{i} 0 0"})
            text += (f'{{\n"classname" "mp_ctf_{kind}_flag"\n"name" "q3_flag_{i}"\n'
                     f'"q3_source_entity" "{i}"\n"arena_item" "team_CTF_{side}flag"\n'
                     f'"model" "models/jk3/flags/{side[0]}_flag_0.699999988x.md3"\n'
                     f'"skin" ""\n"origin" "{i} 0 0"\n}}\n')
        with tempfile.TemporaryDirectory(dir=ROOT / ".tmp") as work:
            maps = Path(work)
            data = [{"id": i, "pairs": list(row.items())} for i, row in enumerate(source)]
            (maps / "ctf1.entities.json").write_text(json.dumps({"entities": data}))
            scene = maps / "ctf1.map"
            scene.write_text(text)
            validate_starts(maps, "ctf1")
            for old, new in (("world_binary", "func_plat"), ('"dmg" "-1"', ''), ("0.699999988", "0.5")):
                scene.write_text(text.replace(old, new))
                with self.assertRaises(ValueError):
                    validate_starts(maps, "ctf1")

    def test_split_chunk_effects(self):
        root = "jk3/siege_korriban_chunks"
        lines = []
        for leaf, count in (("glassbreak", 4), ("metalexplode", 2), ("sparkexplode", 1),
                            ("grateexplode", 8), ("ropebreak", 1), ("rockbreaklg", 1), ("rockbreakmed", 1)):
            if count > 1:
                lines.append(f'"fx_{leaf}_choices" "{count}"')
            for index in range(count):
                variant = f"{leaf}_{index}" if index else leaf
                lines.append(f'"fx_{variant}" "effects/{root}_{variant}"')
        definition = "\n".join(lines)
        names = ("bluecrystalrespawn", "greencrystalrespawn", "redcrystalrespawn", "scepterrespawn", "drainwide_new")
        text = "\n".join(f'"fx_respawn" "effects/{root}_{leaf}"' for leaf in names)
        graphs, returns = chunk_graphs(root, definition, text)
        self.assertEqual(len(graphs), 18)
        self.assertIn(f"effects/{root}_grateexplode_7", graphs)
        self.assertEqual(returns, {f"effects/{root}_{leaf}" for leaf in names})
        for invalid in (definition.replace("grateexplode_7", "grateexplode_8"),
                        definition.replace('"8"', '"9"'), definition + "\n" + lines[-1]):
            with self.assertRaises(ValueError):
                chunk_graphs(root, invalid, text)
        for invalid in (text.split("\n", 1)[1], text.replace("drainwide_new", "../other")):
            with self.assertRaises(ValueError):
                chunk_graphs(root, definition, invalid)

    def test_old_bundle_and_optional_equipment(self):
        with tempfile.TemporaryDirectory(dir=ROOT / ".tmp") as work:
            game = Path(work)
            installed = game / "installed"
            old = installed / "effects/jk3/siege_korriban_chunks.fx"
            old.parent.mkdir(parents=True)
            old.write_bytes(b"old bundle")
            with self.assertRaises(FileExistsError):
                arena_chunks(game, installed, "siege_korriban", "")
            self.assertEqual(arena_actor_media(game, "ffa2", ""), (set(), []))
            root = "jk3/ctf1_item_medpak_instant"
            definition = game / f"def/{root}.def"
            definition.parent.mkdir(parents=True)
            sample = game / f"sound/{root}.sndshd"
            sample.parent.mkdir(parents=True)
            sample.write_text(f"sound/{root}\n{{\nsound/jk3/player/pickuphealth.wav\n}}\n")
            definition.write_text(f'entityDef jk3_ctf1_item_medpak_instant\n{{\n"model" "models/jk3/medpac.lwo"\n'
                                  f'"snd_acquire" "sound/{root}"\n}}\n')
            keys, meshes = arena_actor_media(game, "ctf1", '"def_medpak_instant" "jk3_ctf1_item_medpak_instant"')
            self.assertEqual(keys, {f"def/{root}.def", "sound/jk3/player/pickuphealth.wav", f"sound/{root}.sndshd"})
            self.assertEqual(meshes, ["models/jk3/medpac.lwo"])
            sample.write_text(f"sound/{root}\n{{\nsound/{root}.wav\n}}\n")
            with self.assertRaises(ValueError):
                arena_actor_media(game, "ctf1", '"def_medpak_instant" "jk3_ctf1_item_medpak_instant"')


if __name__ == "__main__":
    unittest.main()
