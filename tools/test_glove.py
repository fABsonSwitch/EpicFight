"""Check glove placement offline. Supply the two reference jars for atlas checks."""
import io
import json
import sys
import unittest
import zipfile
import zlib

from player_rig import geometry
from viewmodel import add_mesh, equip_player, index_items
from weapon_pack import (GLOVE_ATTACHABLE, RP, TIERS, add_weapons, centred_transform,
                         png_chunks, weapon_items)


class Glove(unittest.TestCase):
    jars = ()

    def test_both_sleeves_inside_gloves(self):
        display = {"rotation": [95, 0, 0], "translation": [0, -1.75, .5]}
        pose = {"glove": {"world": centred_transform(display)}}
        cube = {"origin": [-2.3, 21.7, -2.3], "size": [4.6]*3, "uv": {}}
        glove = {"description": {"identifier": "geometry.epicfight.glove", "texture_width": 16},
                 "bones": [{"pivot": [0, 24, 0], "cubes": [cube]}]}
        for slim in (False, True):
            avatar = add_mesh(geometry(slim), [glove], pose)
            bones = {b["name"]: b for b in avatar["minecraft:geometry"][0]["bones"]}
            for side, name in (("right", "efBlade_glove"), ("left", "efOff_glove")):
                mesh = bones[name]
                sleeve = bones[side+"LowerSleeve"]["cubes"][0]
                self.assertEqual(mesh["parent"], side+"Forearm")
                self.assertAlmostEqual(mesh["pivot"][1], 13.62513, places=4)
                worn, = mesh["cubes"]
                for axis in (0, 2):
                    low = sleeve["origin"][axis]-sleeve["inflate"]
                    high = low+sleeve["size"][axis]+2*sleeve["inflate"]
                    self.assertAlmostEqual(mesh["pivot"][axis], (low+high)/2)
                    self.assertLess(worn["origin"][axis], low-.05)
                    self.assertGreater(worn["origin"][axis]+worn["size"][axis], high+.05)
                self.assertLess(worn["origin"][1], sleeve["origin"][1]-sleeve["inflate"])

    def test_independent_hands(self):
        desc = {"scripts": {"pre_animation": []}, "textures": {}, "render_controllers": []}
        entries = index_items(weapon_items(), TIERS)
        equip_player({"minecraft:client_entity": {"description": desc}}, entries)
        scripts = desc["scripts"]["pre_animation"]
        for hand in ("mainhand", "offhand"):
            rule, = (r for r in scripts if hand in r and "epicfight:glove" in r)
            self.assertIn("v.ef_local", rule)
            self.assertNotIn("v.ef_select", rule)
            if hand == "offhand":
                self.assertNotIn("v.ef_slot", rule)

    def test_item_atlas_and_attachment(self):
        if not self.jars:
            self.skipTest("Pass the Forge jar, NeoForge jar and local player definition")
        forge, neo, player = self.jars
        for slim, source in ((False, None), (False, neo), (True, neo)):
            buf = io.BytesIO()
            with zipfile.ZipFile(buf, "w") as archive:
                add_weapons(forge, archive, b"", "test", player if source else None, slim, source)
            with zipfile.ZipFile(buf) as archive, zipfile.ZipFile(source or forge) as jar:
                atlas = json.loads(archive.read(RP+"textures/item_texture.json"))
                path = atlas["texture_data"]["epicfight_glove"]["textures"]
                self.assertEqual(path, "textures/items/epicfight/glove_gui")
                self.assertEqual(archive.read(RP+"textures/items/epicfight/glove.png"),
                                 jar.read("assets/epicfight/textures/item/glove.png"))
                parts = png_chunks(archive.read(RP+path+".png"))
                pixels = zlib.decompress(parts[b"IDAT"])
                self.assertEqual(len(pixels), 64*257)
                self.assertEqual(sum(pixels[y+4:y+257:4].count(255)
                                     for y in range(0, len(pixels), 257)), 1560)
                item = json.loads(archive.read(RP+"attachables/epicfight.glove.json"))
                rule = item["minecraft:attachable"]["description"]["render_controllers"]
                self.assertEqual(rule, [{"controller.render.item_default": GLOVE_ATTACHABLE}]
                                 if source else ["controller.render.item_default"])


if __name__ == "__main__":
    if len(sys.argv) == 4:
        Glove.jars = sys.argv[1:]
        del sys.argv[1:]
    unittest.main()
