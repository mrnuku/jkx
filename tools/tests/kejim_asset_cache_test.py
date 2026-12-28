# Copyright (C) 2026 JKX
"""Offline checks for the Kejim converter's shared asset cache."""

from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch
from zipfile import ZipFile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
import convert_kejim_campaign as campaign


class KejimAssetCacheTest(unittest.TestCase):
    def setUp(self):
        temporary = TemporaryDirectory(dir=Path(__file__).resolve().parents[2] / ".tmp")
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name).resolve()
        self.retail = self.root / "retail"
        self.q4 = self.root / "q4"
        self.runtime = self.root / "runtime"
        self.cache = self.root / "cache"
        for path in (self.retail, self.q4 / "q4base", self.runtime / "baseoq4",
                     self.runtime / "jkx/def", self.cache):
            path.mkdir(parents=True)
        with ZipFile(self.retail / "assets0.pk3", "w") as archive:
            archive.writestr("textures/fixture.tga", b"source")
        (self.q4 / "q4base/pak001.pk4").write_bytes(b"stock")
        (self.runtime / "baseoq4/pak0.pk4").write_bytes(b"runtime")
        (self.runtime / "jkx/def/fixture.def").write_bytes(b"staged definition")

    @staticmethod
    def export(run, game, retail):
        (game / "models").mkdir(parents=True)
        (game / "models/item.lwo").write_bytes(b"converted model")
        (game / "models/item2.lwo").write_bytes(b"converted model 2")
        (game / "logs").mkdir()
        (game / "logs/fixture.log").write_bytes(b"excluded")

    def prepare(self, name, engine="engine"):
        with redirect_stdout(StringIO()):
            return campaign.prepare_assets(None, self.root / name / "jkx", self.retail, self.q4,
                                           self.runtime, engine, self.cache)

    def test_retail_audio_dependency(self):
        def export(run, game, retail):
            self.export(run, game, retail)
            (game / "sound").mkdir()
            (game / "sound/weapon.sndshd").write_text("shot\n{\nsound/jk2/weapons/bryar/fire.wav\n}\n")
            if include_sample:
                sample = game / "sound/jk2/weapons/bryar/fire.wav"
                sample.parent.mkdir(parents=True)
                sample.write_bytes(b"sample")

        include_sample = False
        with patch.object(campaign, "export_assets", side_effect=export):
            with self.assertRaisesRegex(ValueError, "Missing Outcast sample"):
                self.prepare("missing")
            include_sample = True
            result = self.prepare("complete", "new exporter")
            self.assertEqual(result["fileCount"], 4)

    def test_reuse_and_invalidation(self):
        with patch.object(campaign, "export_assets", wraps=self.export) as export:
            first = self.prepare("first")
            (self.runtime / "jkx/game_x64.dll").write_bytes(b"changed module")
            second = self.prepare("second")
            self.assertEqual(first, second)
            self.assertEqual(export.call_count, 1)
            source = self.cache / first["fingerprint"] / "jkx/models/item.lwo"
            self.assertTrue(source.samefile(self.root / "first/jkx/models/item.lwo"))
            self.assertTrue(source.samefile(self.root / "second/jkx/models/item.lwo"))
            self.assertFalse((self.root / "second/jkx/logs").exists())

            changed_engine = self.prepare("new-engine", "changed exporter")
            self.assertNotEqual(first["fingerprint"], changed_engine["fingerprint"])
            (self.runtime / "jkx/def/fixture.def").write_bytes(b"changed staged definition")
            changed_definition = self.prepare("new-def")
            self.assertNotEqual(first["fingerprint"], changed_definition["fingerprint"])
            self.assertEqual(export.call_count, 3)

            source = self.cache / changed_definition["fingerprint"] / "jkx/models/item.lwo"
            source.write_bytes(b"unexpected modification")
            with self.assertRaisesRegex(ValueError, "asset bundle changed"):
                self.prepare("broken-hit")

    def test_failed_publication_can_retry(self):
        link = campaign.os.link

        def fail_second(source, target):
            if source.name == "item2.lwo":
                raise OSError("simulated publication failure")
            return link(source, target)

        with patch.object(campaign, "export_assets", wraps=self.export):
            with patch.object(campaign.os, "link", side_effect=fail_second):
                with self.assertRaisesRegex(OSError, "simulated publication failure"):
                    self.prepare("failed")
            self.assertEqual(list(self.cache.iterdir()), [])
            result = self.prepare("retry")
            self.assertEqual(result["fileCount"], 2)

    def test_replaced_hardlink_rejects_publication(self):
        with patch.object(campaign, "export_assets", wraps=self.export):
            result = self.prepare("first")
        game = self.root / "first/jkx"
        bundle = self.cache / result["fingerprint"]
        receipt = campaign.verify_asset_bundle(bundle, bundle.name)
        target = game / "models/item.lwo"
        target.unlink()
        target.write_bytes(b"converted model")
        with self.assertRaisesRegex(ValueError, "no longer links"):
            campaign.verify_asset_links(game, receipt)


if __name__ == "__main__":
    unittest.main()
