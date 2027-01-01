"""Verify client bundling with synthetic fixtures (no game or upstream assets)."""
import json
from hashlib import sha256
from pathlib import Path
from tempfile import TemporaryDirectory
from struct import pack_into
import unittest
from zipfile import ZipFile

from client_layout import (MOD, BP, RP, VERSION, CACHE_RESOURCES, REQUIRED_RESOURCES,
                           bundle, publish_bundle)


def synthetic_cache(magic, count=1, version=1):
    # Header fixture only, not an original or loadable animation cache.
    return magic + bytes((version, 0, 0, 0)) + count.to_bytes(4, "little") + b"fixture"


def synthetic_pe(machine=0x8664, magic=0x20b, flags=0x2002):
    # Minimal header fixture, not a loadable or signed DLL.
    pe, optional_size = 64, 240
    data = bytearray(pe + 24 + optional_size + 40)
    data[:2] = b"MZ"
    pack_into("<I", data, 60, pe)
    data[pe:pe+4] = b"PE\0\0"
    pack_into("<HHIIIHH", data, pe+4, machine, 1, 0, 0, 0, optional_size, flags)
    pack_into("<H", data, pe+24, magic)
    return bytes(data)

def synthetic_item():
    return json.dumps({"minecraft:item": {"description": {
        "identifier": "epicfight:iron_greatsword",
        "menu_category": {"category": "equipment"}}}}).encode()


def synthetic_animations():
    return json.dumps({"animations": {
        f"animation.epicfight.sword_{index}": {
            "animation_length": 0.6,
            "bones": {"rightarm": {"rotation": {"0.0": [0, 0, 0],
                                               "0.6": [0, 90, 0]}}}}
        for index in (1, 2, 3)}}).encode()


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
                        entry="fABsEpicFight.dll", version=VERSION, type="native")
        (self.native / "manifest.json").write_text(json.dumps(self.mod))
        (self.native / self.mod["entry"]).write_bytes(synthetic_pe())
        self.uuid = "a1111111-1111-4111-8111-111111111111"
        self.entries = {
            "Install.ps1": b"legacy installer",
            MOD + "manifest.json": b"old manifest",
            MOD + self.mod["entry"]: b"old DLL",
            MOD + "resources/placeholder.txt": b"native data",
            MOD + "resources/jointed.flag": b"fixture",
            **{MOD + "resources/" + name: synthetic_cache(CACHE_RESOURCES[name])
               if name in CACHE_RESOURCES else b"synthetic fixture"
               for name in REQUIRED_RESOURCES},
            "behavior_packs/EpicFight/manifest.json": json.dumps({
                "format_version": 2,
                "header": {"uuid": "22222222-2222-4222-8222-222222222222",
                           "version": [1, 0, 0], "min_engine_version": [1, 21, 90]},
                "modules": [{"type": "data", "uuid": "33333333-3333-4333-8333-333333333333",
                             "version": [1, 0, 0]}],
                "dependencies": [{"uuid": self.uuid, "version": [1, 0, 0]}],
            }),
            "resource_packs/EpicFight/manifest.json": json.dumps({
                "format_version": 2,
                "header": {"uuid": self.uuid, "version": [1, 0, 0],
                           "min_engine_version": [1, 21, 0]},
                "modules": [{"type": "resources", "uuid": "44444444-4444-4444-8444-444444444444",
                             "version": [1, 0, 0]}],
            }),
            "behavior_packs/EpicFight/items/iron_greatsword.json": synthetic_item(),
            "resource_packs/EpicFight/entity/player.entity.json": b"{}",
            "resource_packs/EpicFight/models/entity/epicfight.player.geo.json": b"{}",
            "resource_packs/EpicFight/animations/epicfight.animation.json": synthetic_animations(),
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
            self.assertEqual(z.read(MOD + self.mod["entry"]), synthetic_pe())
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

    def test_stock_profile_bundles_without_player_replacements(self):
        for name in (MOD + "resources/jointed.flag",
                     "resource_packs/EpicFight/entity/player.entity.json",
                     "resource_packs/EpicFight/models/entity/epicfight.player.geo.json"):
            del self.entries[name]
        self.write_source()
        publish_bundle(self.source, self.output, self.native, jointed=False)
        with ZipFile(self.output) as z:
            names = z.namelist()
            self.assertNotIn(MOD + "resources/jointed.flag", names)
            self.assertNotIn(RP + "entity/player.entity.json", names)
            self.assertNotIn(RP + "models/entity/epicfight.player.geo.json", names)
            self.assertIn(RP + "animations/epicfight.animation.json", names)

    def test_stock_profile_rejects_single_windows_alias(self):
        paths = (MOD + "resources/jointed.flag",
                 "resource_packs/EpicFight/entity/player.entity.json",
                 "resource_packs/EpicFight/models/entity/epicfight.player.geo.json")
        for name in paths:
            del self.entries[name]
        for alias in (MOD + "resources/JOINTED.FLAG",
                      "resource_packs/EpicFight/Entity/PLAYER.ENTITY.JSON",
                      "resource_packs/EpicFight/Models/entity/EPICFIGHT.PLAYER.GEO.JSON"):
            with self.subTest(alias=alias):
                self.entries[alias] = b"unexpected profile"
                self.write_source()
                with self.assertRaises(ValueError):
                    publish_bundle(self.source, self.output, self.native, jointed=False)
                self.assertFalse(self.output.exists())
                del self.entries[alias]

    def test_empty_jointed_player_files_are_rejected(self):
        for name in ("resource_packs/EpicFight/entity/player.entity.json",
                     "resource_packs/EpicFight/models/entity/epicfight.player.geo.json"):
            with self.subTest(name=name):
                original = self.entries[name]
                self.entries[name] = b""
                self.write_source()
                with self.assertRaises(ValueError):
                    publish_bundle(self.source, self.output, self.native, jointed=True)
                self.assertFalse(self.output.exists())
                self.entries[name] = original

    def test_partial_jointed_profile_and_missing_animations_are_rejected(self):
        for name in ("resource_packs/EpicFight/entity/player.entity.json",
                     "resource_packs/EpicFight/models/entity/epicfight.player.geo.json",
                     "resource_packs/EpicFight/animations/epicfight.animation.json",
                     MOD + "resources/jointed.flag"):
            with self.subTest(name=name):
                data = self.entries.pop(name)
                self.write_source()
                with self.assertRaises(ValueError):
                    publish_bundle(self.source, self.output, self.native, jointed=True)
                self.assertFalse(self.output.exists())
                self.entries[name] = data

    def test_requested_profile_mismatch_is_rejected(self):
        self.write_source()
        with self.assertRaises(ValueError):
            publish_bundle(self.source, self.output, self.native, jointed=False)
        self.assertFalse(self.output.exists())

    def test_empty_profile_marker_or_animation_rejected(self):
        for name in (MOD + "resources/jointed.flag",
                     "resource_packs/EpicFight/animations/epicfight.animation.json"):
            with self.subTest(name=name):
                data = self.entries[name]
                self.entries[name] = b""
                self.write_source()
                with self.assertRaises(ValueError):
                    publish_bundle(self.source, self.output, self.native, jointed=True)
                self.assertFalse(self.output.exists())
                self.entries[name] = data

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
        self.entries["behavior_packs/EpicFight/items/iron_greatsword.json"] = synthetic_item() + b" "
        self.write_source()
        publish_bundle(self.source, self.output, self.native)
        self.assertNotEqual(self.output.read_bytes(), previous[0])
        self.assertEqual(checksum.read_text().split()[0], sha256(self.output.read_bytes()).hexdigest())

    def test_wrong_native_binary_preserves_previous_publication(self):
        self.write_source()
        publish_bundle(self.source, self.output, self.native)
        checksum = self.output.with_suffix(".zip.sha256")
        previous = self.output.read_bytes(), checksum.read_bytes()
        for label, bad in (
            ("DOS prefix only", b"MZsynthetic"),
            ("x86", synthetic_pe(machine=0x14c, magic=0x10b)),
            ("ARM64", synthetic_pe(machine=0xaa64)),
            ("executable", synthetic_pe(flags=0x0002)),
            ("nonexecutable", synthetic_pe(flags=0x2000)),
            ("wrong optional magic", synthetic_pe(magic=0x10b)),
            ("truncated header", synthetic_pe()[:-1]),
            ("invalid PE offset", b"MZ" + bytes(58) + b"\xff\xff\xff\xff"),
        ):
            with self.subTest(label=label):
                (self.native / self.mod["entry"]).write_bytes(bad)
                with self.assertRaises(ValueError):
                    publish_bundle(self.source, self.output, self.native)
                self.assertEqual((self.output.read_bytes(), checksum.read_bytes()), previous)

    def test_missing_or_empty_native_resources_preserve_publication(self):
        self.write_source()
        publish_bundle(self.source, self.output, self.native)
        checksum = self.output.with_suffix(".zip.sha256")
        previous = self.output.read_bytes(), checksum.read_bytes()
        for name in REQUIRED_RESOURCES:
            key = MOD + "resources/" + name
            original = self.entries.pop(key)
            for empty in (False, True):
                with self.subTest(name=name, empty=empty):
                    if empty:
                        self.entries[key] = b""
                    self.write_source()
                    with self.assertRaises(ValueError):
                        publish_bundle(self.source, self.output, self.native)
                    self.assertEqual((self.output.read_bytes(), checksum.read_bytes()), previous)
            self.entries[key] = original

    def test_wrong_cache_header_preserves_publication(self):
        self.write_source()
        publish_bundle(self.source, self.output, self.native)
        checksum = self.output.with_suffix(".zip.sha256")
        previous = self.output.read_bytes(), checksum.read_bytes()
        for name, magic in CACHE_RESOURCES.items():
            key = MOD + "resources/" + name
            original = self.entries[key]
            other = b"EFRG" if magic == b"EFAC" else b"EFAC"
            limit = 4096 if magic == b"EFAC" else 128
            for bad in (synthetic_cache(other), synthetic_cache(magic, version=2),
                        synthetic_cache(magic, count=0),
                        synthetic_cache(magic, count=limit + 1), original[:12],
                        b"nonempty corrupt data"):
                with self.subTest(name=name, data=bad):
                    self.entries[key] = bad
                    self.write_source()
                    with self.assertRaises(ValueError):
                        publish_bundle(self.source, self.output, self.native)
                    self.assertEqual((self.output.read_bytes(), checksum.read_bytes()), previous)
            self.entries[key] = original

    def test_non_native_manifest_is_rejected(self):
        self.write_source()
        publish_bundle(self.source, self.output, self.native)
        checksum = self.output.with_suffix(".zip.sha256")
        previous = self.output.read_bytes(), checksum.read_bytes()
        for kind in (None, "script"):
            with self.subTest(kind=kind):
                manifest = dict(self.mod)
                if kind is None:
                    del manifest["type"]
                else:
                    manifest["type"] = kind
                (self.native / "manifest.json").write_text(json.dumps(manifest))
                with self.assertRaises(ValueError):
                    publish_bundle(self.source, self.output, self.native)
                self.assertEqual((self.output.read_bytes(), checksum.read_bytes()), previous)


    def test_invalid_pack_identity_preserves_previous_publication(self):
        self.write_source()
        publish_bundle(self.source, self.output, self.native)
        checksum = self.output.with_suffix(".zip.sha256")
        previous = self.output.read_bytes(), checksum.read_bytes()
        bp = "behavior_packs/EpicFight/manifest.json"
        rp = "resource_packs/EpicFight/manifest.json"
        for path, label, edit in (
            (bp, "missing header UUID", lambda p: p["header"].pop("uuid")),
            (bp, "duplicate pack UUID", lambda p: p["header"].update(uuid=self.uuid.upper())),
            (bp, "bad header UUID", lambda p: p["header"].update(uuid="not-a-uuid")),
            (bp, "nil UUID", lambda p: p["header"].update(uuid="00000000-0000-0000-0000-000000000000")),
            (bp, "missing engine", lambda p: p["header"].pop("min_engine_version")),
            (rp, "invalid engine", lambda p: p["header"].update(min_engine_version=[1, True, 0])),
            (bp, "wrong module type", lambda p: p["modules"][0].update(type="resources")),
            (rp, "wrong module type", lambda p: p["modules"][0].update(type="data")),
            (rp, "missing module UUID", lambda p: p["modules"][0].pop("uuid")),
            (rp, "duplicate module UUID", lambda p: p["modules"][0].update(uuid=self.uuid)),
            (rp, "duplicate cross-pack module", lambda p: p["modules"][0].update(
                uuid=json.loads(self.entries[bp])["modules"][0]["uuid"])),
            (bp, "missing modules", lambda p: p.update(modules=[])),
            (rp, "unexpected module count", lambda p: p["modules"].append(dict(p["modules"][0]))),
            (bp, "wrong format version", lambda p: p.update(format_version=1)),
        ):
            with self.subTest(label=label):
                original = self.entries[path]
                pack = json.loads(original)
                edit(pack)
                self.entries[path] = json.dumps(pack)
                self.write_source()
                with self.assertRaises(ValueError):
                    publish_bundle(self.source, self.output, self.native)
                self.assertEqual((self.output.read_bytes(), checksum.read_bytes()), previous)
                self.entries[path] = original

    def test_invalid_sword_resources_preserve_previous_publication(self):
        self.write_source()
        publish_bundle(self.source, self.output, self.native)
        checksum = self.output.with_suffix(".zip.sha256")
        previous = self.output.read_bytes(), checksum.read_bytes()
        animation = "resource_packs/EpicFight/animations/epicfight.animation.json"
        item = "behavior_packs/EpicFight/items/iron_greatsword.json"
        broken = [(animation, b"{}"), (animation, b"not JSON"),
                  (item, b"{}"), (item, b""),
                  (item, synthetic_item().replace(b"iron_greatsword", b"wooden_sword")),
                  (item, synthetic_item().replace(b"equipment", b"items"))]
        for index in (1, 2, 3):
            clips = json.loads(synthetic_animations())
            del clips["animations"][f"animation.epicfight.sword_{index}"]
            broken.append((animation, json.dumps(clips).encode()))
        for duration in (0, -1, "0.6", True, float("inf")):
            clips = json.loads(synthetic_animations())
            clips["animations"]["animation.epicfight.sword_2"]["animation_length"] = duration
            broken.append((animation, json.dumps(clips).encode()))
        clips = json.loads(synthetic_animations())
        clips["animations"]["animation.epicfight.sword_3"]["bones"] = {}
        broken.append((animation, json.dumps(clips).encode()))
        for rotation in ("not a curve", [0, 90, 0], {"0": [0, 0, 0]},
                         {"0": [0, 0, 0], "0.0": [0, 90, 0]},
                         {"0": [0, 0, 0], "nan": [0, 90, 0]},
                         {"0": [0, 0, 0], "-0.1": [0, 90, 0]},
                         {"0": [0, 0, 0], "0.7": [0, 90, 0]},
                         {"0": [0, 0, 0], "0.6": [0, 90]},
                         {"0": [0, 0, 0], "0.6": [0, True, 0]},
                         {"0": [0, 0, 0], "0.6": [0, float("inf"), 0]},
                         {"0": [0, 0, 0], "0.6": [0, "90", 0]}):
            clips = json.loads(synthetic_animations())
            clips["animations"]["animation.epicfight.sword_2"]["bones"]["rightarm"]["rotation"] = rotation
            broken.append((animation, json.dumps(clips).encode()))
        for path, bad in broken:
            with self.subTest(path=path, data=bad):
                original = self.entries[path]
                self.entries[path] = bad
                self.write_source()
                with self.assertRaises(ValueError):
                    publish_bundle(self.source, self.output, self.native)
                self.assertEqual((self.output.read_bytes(), checksum.read_bytes()), previous)
                self.entries[path] = original

    def test_missing_required_item_is_rejected(self):
        del self.entries["behavior_packs/EpicFight/items/iron_greatsword.json"]
        self.write_source()
        with self.assertRaises(ValueError):
            bundle(self.source, self.output, self.native)
        self.assertFalse(self.output.with_suffix(".zip.sha256").exists())


if __name__ == "__main__":
    unittest.main()
