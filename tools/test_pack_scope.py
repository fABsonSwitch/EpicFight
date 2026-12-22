"""Check animation ownership without private assets or game installations."""
import io
import json
import unittest
import zipfile

from package_client import PACK, check_player_scope
from weapon_pack import first_person


class PackScope(unittest.TestCase):
    def check(self, path, data):
        with zipfile.ZipFile(io.BytesIO(), "w") as archive:
            archive.writestr(PACK + path, json.dumps(data))
            check_player_scope(archive)

    def test_player(self):
        self.check("render_controllers/arms.json", first_person())
        self.check("animations/sword.json", {"animations": {"animation.epicfight.sword_1": {}}})

    def test_mob_files(self):
        for path in ("entity/cow.entity.json", "models/entity/pig.geo.json",
                     "animation_controllers/zombie.json"):
            with self.subTest(path=path), self.assertRaises(ValueError):
                self.check(path, {})

    def test_shared_names(self):
        with self.assertRaises(ValueError):
            self.check("animations/test.json", {"animations": {"animation.cow.walk": {}}})
        with self.assertRaises(ValueError):
            self.check("render_controllers/test.json",
                       {"render_controllers": {"controller.render.pig": {}}})


if __name__ == "__main__":
    unittest.main()
