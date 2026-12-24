"""RenderItemBase chest transforms for the articulated player."""
from copy import deepcopy
from itertools import product
import json
import math
import zipfile

from pose_math import apply, move


def back_meshes(bones, jar):
    from weapon_pack import TOOL_BIND
    from viewmodel import RANGED

    # The torso seam is the Java Chest bind position. Bedrock places
    # the body pivot at the collar to support the vanilla armour layer.
    rig = {b["name"]: b for b in bones}
    anchor = rig["abdomen"]["pivot"]
    with zipfile.ZipFile(jar) as source:
        def read(name):
            return json.loads(source.read("assets/"+name+".json"))
        skins = {key: read("minecraft/item_skins/"+key)["transforms"] for key in (*RANGED, "trident")}
        sheath = read("epicfight/item_skins/uchigatana").get("transforms", {}).get("offhand", {}).get("Chest")

    for original in list(bones):
        name = original["name"]
        if name.endswith("_glove") or not (name.startswith(("efBlade_", "efOff_")) or
                                            name in RANGED.values() or name == "efSheath"):
            continue
        left = original["parent"] == "leftItem"
        wrist = rig[original["parent"]]["pivot"]
        key = next((k for k, v in RANGED.items() if v == name), name.split("_")[-1])
        transforms = skins.get(key, {}).get("offhand" if left else "mainhand", {})
        hand = transforms.get("Tool_L" if left else "Tool_R",
                              {"translation": [0, 0, -.13], "rotation": [-90, 0, 0]})
        chest = sheath if name == "efSheath" else transforms.get("Chest")
        angles = original["rotation"]
        zero = (0., 0., 0.)

        def to_chest(point, position=False):
            if position:
                point = move(point, wrist, -1)
            else:
                point = apply(point, [(zero, zero, (-angles[0], angles[1], -angles[2]))])
            point[0] *= -1
            point = apply(point, [(zero, zero, (TOOL_BIND, 0, 0))], inverse=True)
            offset = [16*x for x in hand["translation"]] if position else zero
            point = apply(point, [(zero, offset, hand["rotation"])], inverse=True)
            if chest:
                offset = [16*x for x in chest["translation"]] if position else zero
                point = apply(point, [(zero, offset, chest["rotation"])])
            else:
                # Columns of the default main/offhand Chest matrices.
                sign = -1 if left else 1
                x, y, z = point
                point = [-sign*(.6427876*y+.76604444*z), -.7660444*y+.64278764*z, -sign*x]
                if position:
                    point = move(point, [sign*4.11384064, 4.90268416, 2.416 if left else 2.4])
            point[0] *= -1
            return move(point, anchor) if position else point

        x, y, z = [to_chest(v) for v in ((1, 0, 0), (0, 1, 0), (0, 0, 1))]
        rot = [-math.atan2(y[2], z[2]), math.asin(max(-1., min(1., -x[2]))), -math.atan2(x[1], x[0])]
        if math.hypot(x[0], x[1]) < 1.e-6:
            rot = [0., rot[1], -math.atan2(-y[0], y[1])]
        degrees = [round(math.degrees(a), 6) for a in rot]
        for axis, expected in enumerate((x, y, z)):
            check = apply([int(i == axis) for i in range(3)],
                          [(zero, zero, (-degrees[0], degrees[1], -degrees[2]))])
            if math.dist(expected, check) > 1.e-5:
                raise ValueError("Chest orientation mismatch for "+name)
        pivot = to_chest(original["pivot"], True)
        delta = move(pivot, original["pivot"], -1)
        copy = deepcopy(original)
        copy.update(name=name+"Back", parent="body", pivot=pivot, rotation=degrees)
        for cube in copy["cubes"]:
            cube["origin"] = move(cube["origin"], delta)
        clear_torso(copy)
        bones.append(copy)


def clear_torso(mesh):
    # The Java correction locates the item centre. A solid sprite can
    # extend back through the jacket and chestplate by half its depth.
    from armor_rig import SHELLS
    width, depth, low, high = SHELLS["chestplate", "torso"]
    x, y, z = mesh["rotation"]
    pivot = mesh["pivot"]
    chain = [(pivot, (0, 0, 0), (-x, y, -z))]
    limit = depth + .04
    minimum = limit
    for cube in mesh["cubes"]:
        corners = [apply(move(cube["origin"], p), chain)
                   for p in product(*((0, a) for a in cube["size"]))]
        xs, ys, zs = zip(*corners)
        if min(xs) <= width and max(xs) >= -width and min(ys) <= high and max(ys) >= low:
            minimum = min(minimum, min(zs))
    pivot[2] += limit-minimum
    for cube in mesh["cubes"]:
        cube["origin"][2] += limit-minimum
