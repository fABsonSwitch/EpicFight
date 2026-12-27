"""Wither package scope, clone lifetime, pose fidelity and native timing checks."""
from copy import deepcopy
import json
import math
from pathlib import Path
import tempfile
import unittest
import zipfile

import convert
import rig_cache
from test_dragon_pack import JAR, bedrock_points, source_points
import wither_pack as w


class WitherScope(unittest.TestCase):
    def test_ghost_clone(self):
        bp, = w.wither_behavior_assets().values()
        entity = bp["minecraft:entity"]
        self.assertEqual(entity["description"]["identifier"], w.GHOST)
        self.assertFalse(entity["description"]["is_spawnable"])
        components = entity["components"]
        self.assertEqual(components["minecraft:collision_box"], {"width": .9, "height": 3.5})
        self.assertFalse(any(components["minecraft:physics"].values()))
        timer = components["minecraft:timer"]
        self.assertEqual(timer["time"]*20, 40)
        self.assertFalse(timer["looping"])
        trigger = entity["events"][timer["time_down_event"]["event"]]
        group, = trigger["add"]["component_groups"]
        self.assertIn("minecraft:instant_despawn", entity["component_groups"][group])
        client = w._client(True)["minecraft:client_entity"]["description"]
        self.assertEqual(client["identifier"], w.GHOST)
        self.assertEqual(client["animations"]["charge"], w.PREFIX+"rush")
        alpha = w._controllers()["render_controllers"][w.RC+"clone"]["color"]["a"]
        self.assertEqual(alpha, "0.6 * math.sin(math.clamp(q.life_time, 0, 2) * 90)")

    def test_spawn_scale(self):
        scripts = w._client()["minecraft:client_entity"]["description"]["scripts"]
        for axis in "xyz":
            self.assertEqual(scripts["scale"+axis], "v.base_scale")
        for name in ("v.scale_xz", "v.scale_y", "v.base_scale"):
            self.assertIn(name+" = 1;", " ".join(scripts["initialize"]))

    def test_owner_scope(self):
        self.assertFalse(w.validate_wither_asset("entity/player.entity.json", {}))
        with self.assertRaises(ValueError):
            w.validate_wither_asset(w.FILES[0], w._client(True))


@unittest.skipUnless(JAR.is_file() and w.EXPORTER.is_file(), "Requires the supplied JAR and exportMobs")
class WitherSource(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        with tempfile.TemporaryDirectory() as tmp:
            cls.assets = w.wither_assets(JAR, tmp)
            cls.rig = (Path(tmp)/"wither.efrg").read_bytes()
            cls.library = (Path(tmp)/"wither.efac").read_bytes()
        cls.models = cls.assets[w.FILES[2]]["minecraft:geometry"]
        cls.clips = cls.assets[w.FILES[3]]["animations"]
        with zipfile.ZipFile(JAR) as archive:
            cls.model = json.loads(archive.read(convert.PREFIX+"entity/wither.json"))
            cls.source = {name: json.loads(archive.read(convert.PREFIX+"animations/wither/"+name+".json"))
                          for name in w.LEADS}

    def test_host_caches(self):
        self.assertEqual(self.rig, rig_cache.encode({"entity/wither": self.model}))
        self.assertEqual(convert.decode(self.library), {"wither/"+k: v for k, v in self.source.items()})

    def test_timing_and_controllers(self):
        self.assertEqual(len(self.source), 10)
        for key, source in self.source.items():
            clip = self.clips[w.PREFIX+key]
            lead = w.LEADS[key] if key != "idle" else 0
            self.assertAlmostEqual(clip["animation_length"], max(max(c["time"]) for c in source["animation"])+lead)
            self.assertEqual(clip["loop"], True if key == "idle" else "hold_on_last_frame")
        for name, sign in (("ghost_stand", 1), ("ghost_return", -1)):
            self.assertEqual(self.clips[w.PREFIX+name]["anim_time_update"], w._fade(sign))
        self.assertEqual(self.clips[w.PREFIX+"ghost_return"]["animation_length"], 2.)
        for path in w.FILES[:2]:
            desc = self.assets[path]["minecraft:client_entity"]["description"]
            for alias in desc["animations"].values():
                self.assertIn(alias, self.clips)
            for rc in desc["render_controllers"]:
                identifier = rc if isinstance(rc, str) else next(iter(rc))
                if identifier != "controller.render.wither_boss":
                    self.assertIn(identifier, self.assets[w.FILES[4]]["render_controllers"])

    def test_layer_and_aim(self):
        base, armor = [m["bones"] for m in self.models]
        self.assertNotIn("parent", base[1])
        self.assertEqual(armor[1]["parent"], "ef_wither_shell")
        self.assertEqual(base[2:], armor[2:])
        aim = self.clips[w.PREFIX+"aim"]["bones"]
        self.assertEqual(aim["ef_wither_shell"], {"scale": 1.05, "position": [0, -1.6, 0]})
        for i, joint in enumerate(("head_m", "head_r", "head_l")):
            pivots = [b["pivot"] for b in base if b["name"].startswith("ef_wither_"+joint)]
            self.assertEqual(len(pivots), 2)
            self.assertEqual(*pivots)
            self.assertEqual(aim["ef_wither_"+joint+"_aim"]["rotation"],
                             [f"q.head_x_rotation({i})", f"q.head_y_rotation({i})", 0])
        for bone in base:
            for cube in bone.get("cubes", ()):
                self.assertEqual(len(cube["uv"]), 6)
                for face in cube["uv"].values():
                    for begin, span in zip(face["uv"], face["uv_size"]):
                        self.assertTrue(0 <= begin <= 64 and 0 <= begin+span <= 64 and span != 0)

    def test_rigid_skinning(self):
        # Reuse the direct Blender and Rz*Ry*Rx endpoint evaluators, with
        # neutral procedural head aim and the unscaled base geometry.
        bones = deepcopy(self.models[0]["bones"])
        bones[0] = {"name": "root", "pivot": [0, 0, 0]}
        bones[1]["parent"] = "root"
        for name, data in self.source.items():
            channels = dict(self.clips[w.PREFIX+name]["bones"])
            for joint in w.JOINTS[1:4]:
                channels[w._bone(joint)+"_aim"] = {"rotation": [0]*3, "position": [0]*3}
            for edge in (0, -1):
                with self.subTest(name=name, edge=edge):
                    mesh = source_points(self.model, {ch["name"]: ch["transform"] for ch in data["animation"]},
                                         edge, False)
                    expected = {key.replace("ef_dragon_", "ef_wither_"): value for key, value in mesh.items()}
                    actual = {key.removesuffix("_aim"): value for key, value in bedrock_points(bones, channels, edge).items()}
                    self.assertEqual(set(actual), set(expected))
                    self.assertEqual(sum(map(len, actual.values())), 72)
                    worst = max(min(math.dist(p, q) for q in actual[key])
                                for key, points in expected.items() for p in points)
                    self.assertLess(worst, .01)


if __name__ == "__main__":
    unittest.main()
