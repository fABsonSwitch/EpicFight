"""Compare packaged map sockets against the supplied Epic Fight rigs at idle."""
import json
import math
import sys
from zipfile import ZipFile

from pose_math import apply, move, transform


def mul(a, b):
    return [sum(a[i*4+k]*b[k*4+j] for k in range(4)) for i in range(4) for j in range(4)]


def rx(degrees):
    c, s = math.cos(math.radians(degrees)), math.sin(math.radians(degrees))
    return [1, 0, 0, 0, 0, c, -s, 0, 0, s, c, 0, 0, 0, 0, 1]


def read(source, path):
    return json.loads(source.read("assets/epicfight/animmodels/"+path+".json"))


def java(source, pitch, hand):
    rig = read(source, "entity/biped")["armature"]["hierarchy"][0]
    clip = read(source, "animations/biped/living/hold_map_"+hand)
    first = {f["name"]: f["transform"][0] for f in clip["animation"]}
    matrices = {}

    def step(joint, parent):
        name = joint["name"]
        local = list(first.get(name, joint["transform"]))
        # MAP_ARMS_CORRECTION translates before the bind and rotates
        # the final orientation around its own translated origin.
        if name.startswith("Shoulder_"):
            degrees = max(0, min(50, 50-pitch))
            local[7] += degrees/500
            local[11] -= degrees/500
        world = mul(parent, local)
        if name.startswith("Shoulder_"):
            origin = world[3:12:4]
            world = mul(rx(degrees), world)
            world[3:12:4] = origin
        matrices[name] = world
        for child in joint.get("children", []):
            step(child, world)

    step(rig, rx(-90))
    tool = matrices["Tool_L" if hand == "offhand" else "Tool_R"]
    # Compare relative to the pelvis so grounding and actor movement cancel.
    x, y, z = (16*(a-b) for a, b in zip(tool[3:12:4], matrices["Root"][3:12:4]))
    return [-x, y, z]


def check(package, jars):
    base = "resource_packs/EpicFight/"
    with ZipFile(package) as pack:
        anim = json.loads(pack.read(base+"animations/epicfight.animation.json"))["animations"]
        models = json.loads(pack.read(base+"models/entity/epicfight.player.geo.json"))["minecraft:geometry"]
    count = 0
    for jar in jars:
        with ZipFile(jar) as source:
            for model in models:
                rig = {b["name"].lower(): b for b in model["bones"]}
                for hand in ("mainhand", "offhand", "twohand"):
                    bones = anim["animation.epicfight.layer.map_"+hand+".idle"]["bones"]
                    side = "left" if hand == "offhand" else "right"
                    item = side+"item"
                    t = min(bones[item]["rotation"], key=float)
                    socket = apply(rig[item]["pivot"], transform(rig, bones, item, t, False))
                    root = move(rig["waist"]["pivot"], bones["waist"]["position"][t])
                    # The Bedrock waist pivot is Torso, 0.05 blocks above Root.
                    root[1] -= .8
                    relative = move(socket, root, -1)
                    expected = java(source, 50, hand)
                    if math.dist(relative, expected) > .002:
                        raise ValueError((jar, hand, relative, expected))
                    count += 1
    if count != 6*len(jars) or not count:
        raise ValueError("Expected both arm widths and at least one reference")
    print(count, "map grips within 0.002 model pixels of Java")


if __name__ == "__main__":
    check(sys.argv[1], sys.argv[2:])
