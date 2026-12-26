"""Bind ranged equipment to the same left tool joint as the Java renderer."""
import json
import math
import zipfile

# 1.21.1 thirdperson_righthand display. RenderTwoHandedRangedWeapon
# selects OFF_HAND for the joint but still requests the right display.
DISPLAY = {"bow": ((-80, 260, -40), (-1, -2, 2.5)),
           "crossbow": ((-90, 0, -60), (2, .1, -3))}
IN_HAND = "!(c.owning_entity->v.ef_back)"
COMBAT = "(c.is_first_person ? (c.owning_entity->v.ef_shield_wrist || c.owning_entity->v.epicfight_rig) : c.owning_entity->v.ef_local)"


def grip(kind, tool):
    from weapon_pack import TOOL_BIND
    if tool["scale"] != [1, 1, 1]:
        raise ValueError("Review ranged tool scale")
    angles, shift = DISPLAY[kind]

    def rotate(point, axis, degrees):
        i, j = (axis+1) % 3, (axis+2) % 3
        c, s = math.cos(math.radians(degrees)), math.sin(math.radians(degrees))
        point[i], point[j] = c*point[i]-s*point[j], s*point[i]+c*point[j]

    def convert(point, translate=False):
        for axis in (2, 1, 0):
            rotate(point, axis, angles[axis])
        if translate:
            point = [a+b for a, b in zip(point, shift)]
        # RenderItemBase applies skin rotations in Z/Y/X matrix order.
        for axis, angle in enumerate(tool["rotation"]):
            rotate(point, axis, angle)
        if translate:
            point = [a+16*b for a, b in zip(point, tool["translation"])]
        rotate(point, 0, TOOL_BIND)
        point[0] *= -1
        return point

    x, y, z = convert([1, 0, 0]), convert([0, 1, 0]), convert([0, 0, -1])
    rotation = [-math.atan2(y[2], z[2]), math.asin(-x[2]), -math.atan2(x[1], x[0])]
    return [round(math.degrees(a), 6) for a in rotation], [round(v, 6) for v in convert([0]*3, True)]


def frame_names(kind):
    frames = ["standby", "pulling_0", "pulling_1", "pulling_2"]
    if kind == "crossbow":
        frames += ["arrow", "firework"]
    return ["textures/items/"+kind+"_"+frame for frame in frames]


def draw_frame(kind, *, owner=False):
    """Java sprite selection for the player and its third-person attachable."""
    # Java 1.21.1 crossbow.json changes draw sprites at 0.58 and 1.
    charge = "(1.0-(q.main_hand_item_use_duration-q.frame_alpha)/math.max(1,q.main_hand_item_max_duration))"
    bolt = "c.owning_entity->v.ef_bolt" if owner else "(v.ef_bolt ?? 0)"
    frame = (f"{bolt} > 0 ? {bolt} : q.main_hand_item_use_duration <= 0 ? 0 : "
             f"{charge} >= 1 ? 3 : {charge} >= 0.58 ? 2 : 1")
    # Java bow pull is elapsed ticks / 20. The sprite switches at 0.65 and 0.9.
    elapsed = "(q.main_hand_item_max_duration-q.main_hand_item_use_duration+q.frame_alpha)"
    bow = f"q.main_hand_item_use_duration <= 0 ? 0 : {elapsed} >= 18 ? 3 : {elapsed} >= 13 ? 2 : 1"
    return bow if kind == "bow" else frame


def ranged_assets(jar):
    from weapon_pack import solid_blade
    models, rules, assets = [], {}, {}
    with zipfile.ZipFile(jar) as source:
        for kind in DISPLAY:
            skin = json.loads(source.read("assets/minecraft/item_skins/"+kind+".json"))
            if skin["renderer"] != "minecraft:ranged":
                raise ValueError("Unexpected ranged renderer")
            rotation, centre = grip(kind, skin["transforms"]["offhand"]["Tool_L"])
            frames = frame_names(kind)
            geometry, textures, images = {}, {}, []
            for frame in frames:
                key = frame.split("/")[-1].replace("_firework", "_rocket")
                alias = "default" if key.endswith("_standby") else key
                geometry[alias] = "geometry."+key
                textures[alias] = frame
                images.append("Texture."+alias)
            # Sample the active atlas on closed pixels, as for vanilla tools.
            # All draw states share the same pivot. Only the texture changes.
            mesh = "geometry.epicfight."+kind
            geometry["combat"] = mesh
            cubes = solid_blade(kind, [.9]*3, None, {kind: (16, 8, 8)})
            for cube in cubes:
                cube["origin"] = [a+b for a,b in zip(cube["origin"], centre)]
            pivot = [centre[0], 24+centre[1], centre[2]]
            models.append({"description": {"identifier": mesh, "texture_width": 16, "texture_height": 16,
                                           "visible_bounds_width": 5, "visible_bounds_height": 5,
                                           "visible_bounds_offset": [0, 1.5, 0]},
                           "bones": [{"name": "efRangedSocket", "binding": "'leftitem'", "pivot": [0, 24, 0]},
                                     {"name": "efRangedGrip", "parent": "efRangedSocket", "pivot": pivot,
                                      "rotation": rotation, "cubes": cubes}]})
            stock = "controller.render."+kind
            combat = "controller.render.epicfight."+kind
            index = "[" + draw_frame(kind, owner=True) + "]"
            rules[combat] = {
                "arrays": {"textures": {"Array.ef_images": images}},
                "geometry": "Geometry.combat",
                "materials": [{"*": "v.is_enchanted ? Material.enchanted : Material.default"}],
                "textures": ["Array.ef_images"+index, "Texture.enchanted"]}
            textures["enchanted"] = "textures/misc/enchanted_item_glint"
            item = "minecraft:"+kind
            duration = "10.0" if kind == "bow" else "math.max(1.0,q.main_hand_item_max_duration)"
            desc = {"identifier": item, "item": {item: "q.is_owner_identifier_any('minecraft:player')"},
                    "geometry": geometry, "textures": textures,
                    "materials": {"default": "entity_alphatest", "enchanted": "entity_alphatest_glint"},
                    "animations": {"hold": "animation."+kind+".wield",
                                   "draw": "animation."+kind+".wield_first_person_pull"},
                    "scripts": {"pre_animation": [
                        "v.charge_amount = math.clamp((q.main_hand_item_max_duration - q.main_hand_item_use_duration + q.frame_alpha - 1.0) / "+duration+", 0, 1);"],
                        "animate": [{"hold": "!"+COMBAT},
                                    {"draw": "!"+COMBAT+" && c.is_first_person && q.main_hand_item_use_duration > 0"}]},
                    "render_controllers": [{stock: "!"+COMBAT}, {combat: "!c.is_first_person && "+COMBAT+" && "+IN_HAND}]}
            assets["attachables/"+kind+".player.json"] = {
                "format_version": "1.10.0", "minecraft:attachable": {"description": desc}}
    assets["models/entity/epicfight.ranged.geo.json"] = {"format_version": "1.16.0", "minecraft:geometry": models}
    assets["render_controllers/epicfight.ranged.json"] = {"format_version": "1.8.0", "render_controllers": rules}
    return assets
