"""Compare exported dragon poses with the supplied NeoForge mesh and skeleton."""
from copy import deepcopy
from itertools import product
import json
import math
from pathlib import Path
import tempfile
import unittest
import zipfile

import convert
import dragon_pack as dragon
import rig_cache


JAR = Path(__file__).resolve().parents[1] / "build/reference/epic-fight-21.17.3.1.jar"


def transform(matrix, point):
    return [sum(a*b for a, b in zip(matrix[i:i+3], point))+matrix[i+3]
            for i in (0, 4, 8)]


def unbind(matrix, point):
    delta = [a-b for a, b in zip(point, matrix[3:12:4])]
    return [sum(a*b for a, b in zip(matrix[i:12:4], delta)) for i in range(3)]


def compose(parent, joint):
    if parent is None:
        return joint
    return [sum(a*b for a, b in zip(parent[i:i+4], joint[j::4]))
            for i in (0, 4, 8, 12) for j in range(4)]


def source_points(model, tracks, end, lift):
    # Evaluate the Blender skin directly at the endpoints without relying on
    # the pose evaluator or the axis conversions used by the pack builder.
    arm = model["armature"]
    joints = {}

    def visit(node, bind=None, pose=None):
        name = node["name"]
        bind = compose(bind, node["transform"])
        pose = compose(pose, tracks[name][end])
        joints[name] = bind, pose
        for child in node["children"]:
            visit(child, bind, pose)

    visit(arm["hierarchy"][0])
    rest, animated = joints["Root"]
    travel = [animated[i]-rest[i] for i in (3, 7, 11)]
    travel[2] = max(travel[2], 0.) if lift else 0.
    vertices = model["vertices"]
    coords = vertices["positions"]["array"]
    result = {}
    for i, index in enumerate(vertices["vindices"]["array"][::2]):
        key = arm["joints"][index]
        bind, pose = joints[key]
        moved = transform(pose, unbind(bind, coords[3*i:3*i+3]))
        x, y, z = [16*(v-d) for v, d in zip(moved, travel)]
        result.setdefault("ef_dragon_"+key.lower(), []).append((-x, z, -y))
    return result


def bedrock_points(bones, channels, end):
    def sample(value):
        if isinstance(value, list):
            return value
        return value[sorted(value, key=float)[end]]

    pivots = {"root": [0]*3}
    matrices = {"root": None}
    result = {}
    for bone in bones[1:]:
        name, parent, pivot = bone["name"], bone["parent"], bone["pivot"]
        pivots[name] = pivot
        x, y, z = (math.radians(v)*s for v, s in zip(sample(channels[name]["rotation"]), (-1, 1, -1)))
        cx, cy, cz, sx, sy, sz = math.cos(x), math.cos(y), math.cos(z), math.sin(x), math.sin(y), math.sin(z)
        tx, ty, tz = [a-b+t for a, b, t in zip(pivot, pivots[parent], sample(channels[name]["position"]))]
        local = [cz*cy, cz*sy*sx-sz*cx, cz*sy*cx+sz*sx, tx,
                 sz*cy, sz*sy*sx+cz*cx, sz*sy*cx-cz*sx, ty,
                 -sy, cy*sx, cy*cx, tz, 0, 0, 0, 1]
        matrices[name] = compose(matrices[parent], local)
        for cube in bone.get("cubes", ()):
            for corner in product((0, 1), repeat=3):
                pt = [x+size*i-p for x, size, i, p in zip(cube["origin"], cube["size"], corner, pivot)]
                result.setdefault(name, []).append(transform(matrices[name], pt))
    return result


class DragonScope(unittest.TestCase):
    def test_boss_only(self):
        entity = dragon._client()
        self.assertFalse(dragon.validate_dragon_asset("entity/player.entity.json", entity))
        entity["minecraft:client_entity"]["description"]["identifier"] = "minecraft:player"
        with self.assertRaises(ValueError):
            dragon.validate_dragon_asset(dragon.FILES[0], entity)

    def test_retains_interior_motion(self):
        samples = [[0., 0., 0.], [0., 12., 0.], [0., 0., 0.]]
        keys = dragon._keys(samples, 1., .35, .005)
        self.assertEqual(list(keys), ["0.0", "0.35", "0.85", "1.35"])
        self.assertEqual(keys["0.85"], samples[1])


@unittest.skipUnless(JAR.is_file() and dragon.EXPORTER.is_file(), "Requires the local JAR and exportMobs")
class DragonSource(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        with tempfile.TemporaryDirectory() as tmp:
            cls.assets = dragon.dragon_assets(JAR, tmp)
            cls.library = (Path(tmp)/"dragon.efac").read_bytes()
            cls.rig = (Path(tmp)/"dragon.efrg").read_bytes()
        cls.animations = cls.assets[dragon.FILES[2]]["animations"]
        cls.bones = cls.assets[dragon.FILES[1]]["minecraft:geometry"][0]["bones"]
        with zipfile.ZipFile(JAR) as archive:
            cls.model = json.loads(archive.read(convert.PREFIX+"entity/dragon.json"))
            cls.clips = {key: json.loads(archive.read(convert.PREFIX+"animations/dragon/"+key+".json"))
                         for key in dragon.LEADS}

    def test_lossless_host_inputs(self):
        self.assertEqual(self.rig, rig_cache.encode({"entity/dragon": self.model}))
        self.assertEqual(convert.decode(self.library), {"dragon/"+k: v for k, v in self.clips.items()})

    def test_breath_flame(self):
        effect = self.assets[dragon.FILES[3]]["particle_effect"]
        self.assertEqual(effect["description"]["identifier"], "epicfight:breath_flame")
        parts = effect["components"]
        self.assertEqual(parts["minecraft:emitter_rate_instant"]["num_particles"], 60)
        self.assertTrue(parts["minecraft:particle_initial_speed"][1].startswith("-math.cos"))
        self.assertNotIn("minecraft:particle_motion_collision", parts)

    def test_animation_coverage(self):
        self.assertEqual(len(self.animations), 19)
        for name, clip in self.clips.items():
            target = self.animations[dragon.PREFIX+name]
            source = max(max(ch["time"]) for ch in clip["animation"])
            loop = name in dragon.LOOPS
            self.assertEqual(target["loop"], True if loop else "hold_on_last_frame")
            self.assertAlmostEqual(target["animation_length"], source+(0 if loop else dragon.LEADS[name]))
            self.assertEqual(set(target["bones"]), {b["name"] for b in self.bones[1:]})
        self.assertEqual(self.animations[dragon.PREFIX+"death"]["animation_length"], 10.)

    def test_first_and_last_skinned_vertices(self):
        for name, clip in self.clips.items():
            for endpoint in (0, -1):
                with self.subTest(name=name, endpoint=endpoint):
                    source = source_points(self.model, {c["name"]: c["transform"] for c in clip["animation"]},
                                           endpoint, name in ("ground_to_fly", "fly_to_ground"))
                    target = bedrock_points(self.bones, self.animations[dragon.PREFIX+name]["bones"], endpoint)
                    self.assertEqual(set(source), set(target))
                    self.assertEqual(sum(map(len, target.values())), 520)
                    gap = max(min(math.dist(p, q) for q in target[bone])
                              for bone, points in source.items() for p in points)
                    self.assertLess(gap, .025)

    def test_atlas_and_wing_sides(self):
        cubes = [c for b in self.bones for c in b.get("cubes", ())]
        self.assertEqual(len(cubes), 65)
        membranes = [c for c in cubes if len(c["uv"]) != 6]
        self.assertEqual(len(membranes), 4)
        for membrane in membranes:
            self.assertEqual(set(membrane["uv"]), {"up", "down"})
        for cube in cubes:
            for face in cube["uv"].values():
                for start, span in zip(face["uv"], face["uv_size"]):
                    self.assertTrue(0 <= start <= 256 and 0 <= start+span <= 256)

    def test_invalid_clips_are_rejected(self):
        wrong = deepcopy(self.assets[dragon.FILES[2]])
        wrong["animations"].pop(dragon.PREFIX+"attack4")
        with self.assertRaises(ValueError):
            dragon.validate_dragon_asset(dragon.FILES[2], wrong)


if __name__ == "__main__":
    unittest.main()
