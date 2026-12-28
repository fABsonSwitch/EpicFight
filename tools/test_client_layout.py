"""Verify client bundling with synthetic fixtures (no game or upstream assets)."""
import json
from hashlib import sha256
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from zipfile import ZipFile

from client_layout import MOD, BP, RP, VERSION, bundle, publish_bundle


class ClientLayout(unittest.TestCase):
    def setUp(self):
        self.temp = TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.native = self.root / "native"
        self.native.mkdir()
        self.source = self.root / "legacy.zip"
        self.output = self.root / "client.zip"
        self.mod = dict(name="fABsEpicFight", platform="client",
                        entry="fABsEpicFight.dll", version=VERSION)
        (self.native / "manifest.json").write_text(json.dumps(self.mod))
        # The layout check verifies the MZ prefix, not PE validity or signing.
        (self.native / self.mod["entry"]).write_bytes(b"MZsynthetic")
        self.uuid = "11111111-1111-4111-8111-111111111111"
        self.entries = {
            "Install.ps1": b"legacy installer",
            MOD + "manifest.json": b"old manifest",
            MOD + self.mod["entry"]: b"old DLL",
            MOD + "resources/placeholder.txt": b"native data",
            "behavior_packs/EpicFight/manifest.json": json.dumps({
                "header": {"version": [1, 0, 0]},
                "modules": [{"version": [1, 0, 0]}],
                "dependencies": [{"uuid": self.uuid, "version": [1, 0, 0]}],
            }),
            "resource_packs/EpicFight/manifest.json": json.dumps({
                "header": {"uuid": self.uuid, "version": [1, 0, 0]},
                "modules": [{"version": [1, 0, 0]}],
            }),
            "behavior_packs/EpicFight/items/iron_greatsword.json": b"{}",
            "resource_packs/EpicFight/entity/player.entity.json": b"{}",
        }

    def write_source(self):
        with ZipFile(self.source, "w") as z:
            for name, data in self.entries.items():
                z.writestr(name, data)

    def test_bundle_moves_both_packs_and_removes_installer(self):
        self.write_source()
        bundle(self.source, self.output, self.native)
        version = list(map(int, VERSION.split(".")))
        with ZipFile(self.output) as z:
            self.assertIsNone(z.testzip())
            self.assertEqual(len(z.namelist()), len(self.entries) - 1)
            self.assertTrue(all(name.startswith(MOD) for name in z.namelist()))
            self.assertEqual(json.loads(z.read(MOD + "manifest.json")), self.mod)
            self.assertEqual(z.read(MOD + self.mod["entry"]), b"MZsynthetic")
            self.assertEqual(z.read(MOD + "resources/placeholder.txt"), b"native data")
            for pack in (BP, RP):
                data = json.loads(z.read(pack + "manifest.json"))
                self.assertEqual(data["header"]["version"], version)
                self.assertEqual(data["modules"][0]["version"], version)
            self.assertEqual(json.loads(z.read(BP + "manifest.json"))["dependencies"],
                             [{"uuid": self.uuid, "version": version}])
            self.assertIn(BP + "items/iron_greatsword.json", z.namelist())
            self.assertIn(RP + "entity/player.entity.json", z.namelist())
        digest = sha256(self.output.read_bytes()).hexdigest()
        self.assertEqual(self.output.with_suffix(".zip.sha256").read_text().strip(),
                         f"{digest}  {self.output.name}")

    def test_duplicate_pack_destination_is_rejected(self):
        self.entries[BP + "items/iron_greatsword.json"] = b"duplicate"
        self.write_source()
        with self.assertRaises(ValueError):
            bundle(self.source, self.output, self.native)
        self.assertFalse(self.output.with_suffix(".zip.sha256").exists())

    def test_windows_dll_alias_is_rejected(self):
        self.entries[MOD + "FABSEPICFIGHT.DLL"] = b"stale DLL"
        self.write_source()
        with self.assertRaises(ValueError):
            bundle(self.source, self.output, self.native)
        self.assertFalse(self.output.with_suffix(".zip.sha256").exists())

    def test_windows_path_aliases_are_rejected(self):
        for alias in ("fABsEpicFight.dll.", "manifest.json ",
                      "./manifest.json", "resources//data.txt",
                      "manifest.json:stream"):
            with self.subTest(alias=alias):
                self.entries[MOD + alias] = b"alias"
                self.write_source()
                output = self.root / "alias.zip"
                with self.assertRaises(ValueError):
                    bundle(self.source, output, self.native)
                self.assertFalse(output.with_suffix(".zip.sha256").exists())
                output.unlink()
                del self.entries[MOD + alias]

    def test_windows_reserved_and_invalid_names_are_rejected(self):
        for name in ("AUX.txt", "resources/COM1/cache.bin",
                     "resources/LPT².dat", "NUL .json", "a?b.json",
                     'a"b.json', "a\x01b.json"):
            with self.subTest(name=name):
                self.entries[MOD + name] = b"invalid"
                self.write_source()
                with self.assertRaises(ValueError):
                    bundle(self.source, self.output, self.native)
                self.assertFalse(self.output.with_suffix(".zip.sha256").exists())
                self.output.unlink()
                del self.entries[MOD + name]

    def test_file_directory_collision_is_rejected_in_both_orders(self):
        for reverse in (False, True):
            with self.subTest(reverse=reverse):
                entries = [(MOD + "resources/collision", b"file"),
                           (MOD + "resources/COLLISION/child", b"child")]
                if reverse:
                    entries.reverse()
                self.entries.update(entries)
                self.write_source()
                with self.assertRaises(ValueError):
                    bundle(self.source, self.output, self.native)
                self.assertFalse(self.output.with_suffix(".zip.sha256").exists())
                self.output.unlink()
                for name, _ in entries:
                    del self.entries[name]

    def test_failed_publication_preserves_previous_archive_and_digest(self):
        self.write_source()
        publish_bundle(self.source, self.output, self.native)
        checksum = self.output.with_suffix(".zip.sha256")
        previous = self.output.read_bytes(), checksum.read_bytes()
        del self.entries["behavior_packs/EpicFight/items/iron_greatsword.json"]
        self.write_source()
        with self.assertRaises(ValueError):
            publish_bundle(self.source, self.output, self.native)
        self.assertEqual((self.output.read_bytes(), checksum.read_bytes()), previous)
        self.entries["behavior_packs/EpicFight/items/iron_greatsword.json"] = b'{"updated": true}'
        self.write_source()
        publish_bundle(self.source, self.output, self.native)
        self.assertNotEqual(self.output.read_bytes(), previous[0])
        self.assertEqual(checksum.read_text().split()[0], sha256(self.output.read_bytes()).hexdigest())

    def test_missing_required_item_is_rejected(self):
        del self.entries["behavior_packs/EpicFight/items/iron_greatsword.json"]
        self.write_source()
        with self.assertRaises(ValueError):
            bundle(self.source, self.output, self.native)
        self.assertFalse(self.output.with_suffix(".zip.sha256").exists())


if __name__ == "__main__":
    unittest.main()
