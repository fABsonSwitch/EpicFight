"""Check glove placement offline. Supply the two reference jars for atlas checks."""
import io
import json
import sys
import unittest
import zipfile
import zlib

from player_rig import geometry
from viewmodel import add_mesh, equip_player, index_items
from weapon_pack import (BINDING, GLOVE_ATTACHABLE, RP, TIERS, add_weapons, centred_transform,
                         grip_animations, png_chunks, weapon_items)


class Glove(unittest.TestCase):
    jars = ()

    def test_hinge_surface_clearance(self):
        for slim in (False, True):
            bones = {b["name"]: b for b in geometry(slim)["minecraft:geometry"][0]["bones"]}
            for side in ("left", "right"):
                for top, bottom in (("Arm", "Forearm"), ("Sleeve", "LowerSleeve"),
                                    ("Leg", "Shin"), ("Pants", "LowerPants")):
                    a, b = [bones[side+part]["cubes"][0] for part in (top, bottom)]
                    # Both sides retain this separation for every X rotation.
                    for direction in (0, 1):
                        def edge(c):
                            return c["origin"][0]-c["inflate"]+direction*(c["size"][0]+2*c["inflate"])
                        self.assertAlmostEqual(abs(edge(a)-edge(b)), .04)
                    self.assertAlmostEqual(a["origin"][1]-a["inflate"],
                                           b["origin"][1]+b["size"][1]+b["inflate"]+(.024 if top == "Sleeve" else 0))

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
        self.assertTrue(any("v.ef_equipment && v.ef_slot ==" in r and "q.get_equipped_item_name('off_hand') == ''" in r
                            for r in scripts))
        self.assertIn("c.is_first_person", GLOVE_ATTACHABLE)
        for hand in ("mainhand", "offhand"):
            rule, = (r for r in scripts if hand in r and "epicfight:glove" in r)
            self.assertIn("v.ef_local", rule)
            self.assertIn("!v.is_first_person", rule)
            self.assertNotIn("v.ef_select", rule)
            if hand == "offhand":
                self.assertNotIn("v.ef_slot", rule)

    def test_vanilla_item_scales(self):
        if not self.jars:
            self.skipTest("Pass both reference jars and the player definition")
        motions = grip_animations(self.jars[1], True)
        with zipfile.ZipFile(self.jars[1]) as jar:
            for family in ("greatsword", "longsword", "tachi", "spear", "dagger", "bokken", "uchigatana", "glove"):
                model = json.loads(jar.read(f"assets/epicfight/models/item/{family}.json"))
                display = model.get("base", model)["display"]
                key = f"animation.epicfight.held.{family}.build_"
                if family != "glove":
                    self.assertEqual(motions[key+"world"]["bones"]["epicfight_grip"]["scale"], [1]*3)
                scale = motions[key+"view"]["bones"]["epicfight_grip"]["scale"]
                for ratio, world, view in zip(scale, display["thirdperson_righthand"]["scale"],
                                              display["firstperson_righthand"]["scale"], strict=True):
                    self.assertAlmostEqual(world*ratio, view, places=5, msg=family)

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
                if source:
                    from ranged_items import COMBAT, IN_HAND
                    frames = json.loads(archive.read(RP+"models/entity/epicfight.ranged.geo.json"))["minecraft:geometry"]
                    self.assertEqual(len(frames), 2)
                    for frame in frames:
                        socket, grip = frame["bones"]
                        self.assertEqual(socket["binding"], "'leftitem'")
                        self.assertEqual(grip["parent"], socket["name"])
                    for kind in ("bow", "crossbow"):
                        data = json.loads(archive.read(RP+"attachables/"+kind+".player.json"))
                        ranged = data["minecraft:attachable"]["description"]
                        stock, combat = ranged["render_controllers"]
                        self.assertEqual(stock["controller.render."+kind], "!"+COMBAT)
                        condition = "!c.is_first_person && " + COMBAT + " && " + IN_HAND
                        self.assertEqual(combat["controller.render.epicfight."+kind], condition)
                        self.assertIn(ranged["geometry"]["combat"], [m["description"]["identifier"] for m in frames])
                        self.assertEqual(len(ranged["textures"]), 5 if kind == "bow" else 7)
                    rigs = json.loads(archive.read(RP+"models/entity/epicfight.player.geo.json"))["minecraft:geometry"]
                    for rig in rigs:
                        by_name = {b["name"]: b for b in rig["bones"]}
                        for key, mesh in by_name.items():
                            if key.endswith("Back"):
                                original = by_name[key[:-4]]
                                from pose_math import apply, transform, move
                                from itertools import product
                                rig_map = {k.lower(): v for k, v in by_name.items()}
                                chain = transform(rig_map, {}, key.lower(), "", False, "body")
                                for cube in mesh["cubes"]:
                                    corners = product(*((0, side) for side in cube["size"]))
                                    for delta in corners:
                                        x, y, z = apply(move(cube["origin"], delta), chain)
                                        if abs(x) <= 4.41 and 11.3857 <= y <= 24.6157:
                                            self.assertGreaterEqual(z, 2.34999, key)
                                self.assertEqual(mesh["parent"], "body")
                                self.assertEqual(len(mesh["cubes"]), len(original["cubes"]))
                                for new, old in zip(mesh["cubes"], original["cubes"]):
                                    self.assertEqual(new["size"], old["size"])
                                    self.assertEqual(new["uv"], old["uv"])
                        for key in ("efBlade_trident", "efBlade_sword", "efOff_sword", "efOff_dagger",
                                    "efBow", "efCrossbow", "efSheath"):
                            self.assertIn(key+"Back", by_name)
                        self.assertNotIn("efBlade_gloveBack", by_name)
                        for model in frames:
                            socket, grip = model["bones"]
                            name = "efBow" if model["description"]["identifier"].endswith(".bow") else "efCrossbow"
                            mesh = by_name[name]
                            self.assertEqual(mesh["parent"], "leftItem")
                            wrist = by_name["leftItem"]["pivot"]
                            for i, value in enumerate(mesh["pivot"]):
                                self.assertAlmostEqual(value-wrist[i], grip["pivot"][i]-socket["pivot"][i], places=4)
                            self.assertEqual(mesh["rotation"], grip["rotation"])
                    player_data = json.loads(archive.read(RP+"entity/player.entity.json"))
                    desc = player_data["minecraft:client_entity"]["description"]
                    self.assertEqual(desc["scripts"]["variables"]["variable.ef_narrow"], "public")
                    self.assertIn(f"v.ef_narrow = (v.ef_slim ?? -1) < 0 ? {int(slim)} : v.ef_slim == 1;",
                                  desc["scripts"]["pre_animation"])
                    controllers = json.loads(archive.read(RP+"render_controllers/epicfight.arms.json"))
                    self.assertEqual(desc["scripts"]["variables"]["variable.ef_bolt"], "public")
                    shields = {f"controller.render.epicfight.shield_{hand}{suffix}"
                               for hand in ("mainhand", "offhand") for suffix in ("", "_enchanted")}
                    self.assertTrue(shields <= controllers["render_controllers"].keys())
                    self.assertEqual(len(controllers["render_controllers"].keys() - shields), 11)
                    from viewmodel import CONTROLLER, LEFT
                    for layer in (CONTROLLER, LEFT):
                        base = controllers["render_controllers"][layer]
                        self.assertEqual(controllers["render_controllers"][layer+"_enchanted"],
                                         dict(base, materials=[{"*": "Material.ef_glint"}],
                                              textures=base["textures"]+["Texture.ef_glint"]))
                    for kind in ("bow", "crossbow"):
                        key = f"controller.render.epicfight.{kind}_view"
                        normal = controllers["render_controllers"][key]
                        world = json.loads(archive.read(RP+"render_controllers/epicfight.ranged.json"))
                        held = world["render_controllers"]["controller.render.epicfight."+kind]
                        self.assertEqual(held["textures"][0], normal["textures"][0].replace(
                            "Array.ef_"+kind, "Array.ef_images").replace(
                                "(v.ef_bolt ?? 0)", "c.owning_entity->v.ef_bolt"))
                        shiny = controllers["render_controllers"][key+"_enchanted"]
                        self.assertEqual(shiny, dict(normal, materials=[{"*": "Material.ef_glint"}]))
                        gates = {k: v for gate in desc["render_controllers"] if isinstance(gate, dict)
                                 for k, v in gate.items()}
                        self.assertIn("!(v.ef_main_glint ?? 0)", gates[key])
                        self.assertEqual(gates[key].replace("!(v.ef_main_glint", "(v.ef_main_glint"),
                                         gates[key+"_enchanted"])
                    bow = controllers["render_controllers"]["controller.render.epicfight.bow_view"]
                    self.assertEqual(len(bow["arrays"]["textures"]["Array.ef_bow"]), 4)
                    self.assertIn(">= 13", bow["textures"][0])
                    self.assertIn(">= 18", bow["textures"][0])
                    self.assertNotIn("ef_bolt", bow["textures"][0])
                    view = controllers["render_controllers"]["controller.render.epicfight.crossbow_view"]
                    self.assertIn("v.ef_bolt", view["textures"][0])
                    self.assertEqual(len(view["arrays"]["textures"]["Array.ef_crossbow"]), 6)
                    for controller, rule in controllers["render_controllers"].items():
                        expected = "v.ef_narrow ? Geometry.epicfight_slim : Geometry.epicfight"
                        if controller == "controller.render.epicfight.player":
                            expected = "v.ef_local ? ("+expected+") : Geometry.default"
                            self.assertIn({"bodyArmor": "v.chest_layer_visible"}, rule["part_visibility"])
                        self.assertEqual(rule["geometry"], expected)
                    shapes = json.loads(archive.read(RP+"models/entity/epicfight.player.geo.json"))["minecraft:geometry"]
                    self.assertEqual(len(shapes), 2)
                    for narrow, shape in zip((slim, not slim), shapes):
                        name = "epicfight_slim" if narrow else "epicfight"
                        self.assertEqual(shape["description"]["identifier"], desc["geometry"][name])
                        bones = {bone["name"]: bone for bone in shape["bones"]}
                        for side, blade in (("left", "efOff_glove"), ("right", "efBlade_glove")):
                            wrist = bones[side+"Forearm"]["cubes"][0]
                            self.assertEqual(wrist["size"][0], 3 if narrow else 4)
                            self.assertEqual(bones[blade]["pivot"][0], wrist["origin"][0]+wrist["size"][0]/2)
                    self.assertIn(RP+"attachables/epicfight.trident.json", archive.namelist())
                    for file in archive.namelist():
                        if not file.startswith(RP+"attachables/epicfight.") or file.endswith(".glove.json"):
                            continue
                        desc = json.loads(archive.read(file))["minecraft:attachable"]["description"]
                        if desc["identifier"] == "epicfight:mob_trident":
                            self.assertEqual(desc["scripts"]["animate"], ["world"])
                            continue
                        if desc["identifier"] == "minecraft:trident":
                            self.assertEqual(desc["geometry"]["default"], "geometry.trident")
                            self.assertEqual(desc["animations"]["wield"], "controller.animation.trident.wield")
                            self.assertEqual(len(desc["animations"]), 6)
                            self.assertIn("v.epicfight_rig", str(desc["render_controllers"]))
                            continue
                        gates = {k: v for rule in desc["scripts"]["animate"] for k,v in rule.items()}
                        for view in ("view", "world"):
                            self.assertEqual(gates["build_"+view], gates[view].replace("&& (", "&& !(", 1))
                    models = json.loads(archive.read(RP+"models/entity/epicfight.held.geo.json"))
                    glove, = [m for m in models["minecraft:geometry"]
                              if m["description"]["identifier"] == "geometry.epicfight.glove"]
                    grip, = glove["bones"]
                    self.assertEqual(grip["binding"], BINDING)
                    self.assertEqual(item["minecraft:attachable"]["description"]["animations"],
                                     {"build_view": "animation.epicfight.held.glove.build_view"})
                    cube, = grip["cubes"]
                    self.assertAlmostEqual(cube["origin"][1]+cube["size"][1]/2-grip["pivot"][1], 0)
                    for tier in (*TIERS, "copper"):
                        for tool in ("pickaxe", "axe", "hoe", "shovel"):
                            path = RP+f"attachables/epicfight.{tier}_{tool}.json"
                            tool_desc = json.loads(archive.read(path))["minecraft:attachable"]["description"]
                            owners = tool_desc["item"][f"minecraft:{tier}_{tool}"]
                            self.assertNotIn("minecraft:player", owners)
                            self.assertIn("minecraft:zombie", owners)


if __name__ == "__main__":
    if len(sys.argv) == 4:
        Glove.jars = sys.argv[1:]
        del sys.argv[1:]
    unittest.main()
