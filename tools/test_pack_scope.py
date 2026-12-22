"""Check animation ownership without private assets or game installations."""
import io
import json
import unittest
import zipfile

from package_client import PACK, check_player_scope
from weapon_pack import first_person, solid_blade, HANDLES, HELD_POSES


class PackScope(unittest.TestCase):
    def check(self, path, data):
        with zipfile.ZipFile(io.BytesIO(), "w") as archive:
            archive.writestr(PACK + path, json.dumps(data))
            check_player_scope(archive)

    def test_player(self):
        self.check("render_controllers/arms.json", first_person())
        self.check("animations/sword.json", {"animations": {"animation.epicfight.sword_1": {}}})

    def test_closed_edges(self):
        cells = {(2, 1), (2, 2), (2, 5), (3, 3)}
        columns = solid_blade("dagger", [.8, .8, 1.0], cells)
        self.assertEqual(len(columns), 3)
        self.assertEqual(sum(c["uv"]["north"]["uv_size"][1] for c in columns), len(cells))
        for c in columns:
            self.assertEqual(set(c["uv"]), {"north", "south", "east", "west", "up", "down"})
            self.assertEqual(c["size"][2], 1.)
            for face in c["uv"].values():
                self.assertIn(tuple(face["uv"]), cells)

    def test_grip_centres(self):
        for name, (width, x, y) in HANDLES.items():
            if name == "glove":
                continue
            cubes = solid_blade(name, [1., 1., .85], {(int(x), width-1-int(y))})
            self.assertEqual(len(cubes), 1)
            for pivot, origin, size in zip([0., 24., 0.], cubes[0]["origin"], cubes[0]["size"]):
                self.assertLessEqual(origin, pivot)
                self.assertLessEqual(pivot, origin + size)

    def test_perspectives(self):
        self.assertNotEqual(HELD_POSES["world"], HELD_POSES["blade"])
        self.assertNotEqual(HELD_POSES["pole"], HELD_POSES["blade"])
        self.assertEqual(HELD_POSES["glove"], [0, 0, 0])

    def test_mob_files(self):
        for path in ("entity/cow.entity.json", "models/entity/pig.geo.json",
                     "animation_controllers/zombie.json"):
            with self.subTest(path=path), self.assertRaises(ValueError):
                self.check(path, {})

    def test_owner(self):
        with self.assertRaises(ValueError):
            self.check("attachables/sword.json", {"minecraft:attachable": {
                "description": {"identifier": "minecraft:iron_sword",
                                "item": {"minecraft:iron_sword": "1.0"}}}})

    def test_shared_names(self):
        with self.assertRaises(ValueError):
            self.check("animations/test.json", {"animations": {"animation.cow.walk": {}}})
        with self.assertRaises(ValueError):
            self.check("render_controllers/test.json",
                       {"render_controllers": {"controller.render.pig": {}}})


if __name__ == "__main__":
    unittest.main()
