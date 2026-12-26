"""Outline sections in the same joint frames as the bound mob attachables."""
import json
from armor_rig import JOINTED, MOB_SLOTS, SETS, plate, chainmail_plate
from mob_rig import mob_models
from pose_math import apply, move
from weapon_pack import MELEE_MOBS, RP, held_poses
from viewmodel import vanilla_items
from weapon_pack import TIERS


def equipment_bounds(archive, jar):
    rows = ["EF_OUTLINE_1"]

    def box(item, bone, origin, size, pose=None, texture="-"):
        def corner(axis):
            p = [v + (size[i] if i == axis else 0) for i, v in enumerate(origin)]
            if pose:
                (x, y, z), shift = pose
                p = apply(p, [([0, 24, 0], shift, (-x, y, -z))])
            return [p[0], 24-p[1], p[2]]
        base = corner(None)
        values = base + sum([move(corner(i), base, -1) for i in range(3)], [])
        rows.append(" ".join([item, bone, texture, *(f"{v:.7g}" for v in values)]))

    for name in JOINTED:
        rows.append("armor minecraft:"+name)
    for name in MELEE_MOBS:
        rows.append("hand minecraft:"+name)
    # The Stray renders its cloak in a separate pass. Bind the panels
    # to the animated skeleton, just as we do for equipped armour.
    models = mob_models()
    coat = next(m for m in models["minecraft:geometry"]
                if m["description"]["identifier"] == "geometry.stray.armor.v1.8")
    for part in coat["bones"]:
        joint = part["name"].lower()
        if not joint.endswith(("arm", "leg", "shin", "body", "abdomen", "head")):
            continue
        cube = part["cubes"][0]
        pad = cube.get("inflate", 0)
        origin = move(cube["origin"], part["pivot"], -1)
        origin[1] += 24
        box("layer:stray", joint, [n-pad for n in origin], [n+2*pad for n in cube["size"]])
    # Helmet is rendered by the normal wearer hierarchy. Only the three
    # independently bound armour slots need their sections reconstructed.
    for slot in MOB_SLOTS:
        for tier in SETS:
            if tier == "turtle":
                continue
            make = chainmail_plate if tier == "chainmail" and slot != "boots" else plate
            for part in make(slot, mob=True)["bones"]:
                joint = part["binding"].strip("'")
                # The boot upper and the sleeve below the elbow have clear UVs.
                if (slot == "boots" and not joint.endswith("shin") or
                        slot == "chestplate" and joint.endswith(("forearm", "elbow")) or
                        slot == "leggings" and joint == "body"):
                    continue
                # Use the principal panel. The small rotating closure strips
                # and internal hip core are inside the outside edge.
                if part["name"].endswith("Hip") or not part.get("cubes"):
                    continue
                cube = part["cubes"][0]
                box("minecraft:"+tier+"_"+slot, joint, cube["origin"], cube["size"])

    poses = held_poses(jar)
    held = json.loads(archive.read(RP+"models/entity/epicfight.held.geo.json"))
    shapes = {m["description"]["identifier"].split(".")[-1]: m["bones"][0]["cubes"]
              for m in held["minecraft:geometry"]}
    # Whole-sprite basis, subdivided into opaque columns by the active texture at runtime.
    sprite = shapes["sword"]
    lo = [min(c["origin"][i] for c in sprite) for i in range(3)]
    extent = [max(c["origin"][i]+c["size"][i] for c in sprite)-lo[i] for i in range(3)]
    for key, tex in vanilla_items(TIERS, True):
        box("minecraft:"+key, "rightitem", lo, extent, poses["sword"]["world"], tex)
    # In the stock bow mesh the texture lies across the wrist. Keep the
    # string and limb separate by sampling the active pack's alpha mask.
    from math import sqrt
    # The standby mesh is rotated -135 degrees around Y and 90 around
    # Z. In the flipped image coordinates the long diagonal is u + v.
    # The stock 26.60 mob wrist centres the full 16 px sprite at
    # (2, 0.67, -1). Start half a pixel behind it for the solid edge.
    span = round(16 / sqrt(2), 6)
    rows.append(f"minecraft:bow rightitem bow_standby 1.5 0.67 {-1-span:.6f} 0 {-span} {span} 0 {span} {span} 1 0 0")
    for name in archive.namelist():
        if not name.startswith("behavior_packs/EpicFight/items/") or not name.endswith(".json"):
            continue
        key = name.split("/")[-1][:-5]
        family = key.split("_")[-1]
        if family in shapes and family != "glove":
            for cube in shapes[family]:
                box("epicfight:"+key, "rightitem", cube["origin"], cube["size"], poses[family]["world"])
    for cube in shapes["trident"]:
        box("minecraft:trident", "rightitem", cube["origin"], cube["size"], poses["trident"]["world"])
    return "\n".join(rows)+"\n"
