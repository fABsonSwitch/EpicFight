"""Player armor pieces attached to the same joints as the combat pose."""
from player_rig import geometry

LAYERS = {"helmet": "helmet", "chestplate": "chest", "leggings": "leg", "boots": "boot"}
SETS = {"leather": "leather", "copper": "copper", "chainmail": "chain", "iron": "iron",
        "golden": "gold", "diamond": "diamond", "netherite": "netherite", "turtle": "turtle"}
CONTROL = "controller.render.epicfight.armor"
ACTIVE = "(!c.is_first_person && (c.owning_entity->v.ef_local ?? 0))"
PIVOT = [0, 24, 0]


def plate(slot):
    shell = .49 if slot == "leggings" else 1.
    # Both player builds use the same armor atlas and shoulder axis.
    rig = geometry(armor=shell)["minecraft:geometry"][0]
    names = {"helmet": {"head", "hat"}, "chestplate": {"body", "abdomen"},
             "leggings": {"body", "abdomen"}, "boots": set()}[slot]
    for side in ("left", "right"):
        for part in {"helmet": (), "chestplate": ("Arm", "Forearm", "Elbow"),
                     "leggings": ("Leg", "Shin", "Knee", "Hip"),
                     "boots": ("Leg", "Shin", "Knee")}[slot]:
            names.add(side+part)
    pieces = []
    for bone in rig["bones"]:
        name = bone["name"]
        if name not in names:
            continue
        # Bound roots use the attachable origin. Preserve the offset from
        # the skin joint, including the centers of the rounded seam inserts.
        for cube in bone["cubes"]:
            for key in ("origin", "pivot"):
                if key in cube:
                    cube[key] = [a-b+c for a,b,c in zip(cube[key], bone["pivot"], PIVOT)]
            if name in ("head", "hat"):
                cube["inflate"] += shell
            if name.startswith("left") and isinstance(cube["uv"], dict):
                faces = cube["uv"]
                faces["west"], faces["east"] = faces["east"], faces["west"]
                for face in {id(f): f for f in faces.values()}.values():
                    face["uv"][0] += face["uv_size"][0]
                    face["uv_size"][0] *= -1
        # Molang binding strings resolve against the normalized joint map.
        pieces.append({"name": "ef_"+name, "binding": "'"+name.lower()+"'", "pivot": PIVOT,
                       "cubes": bone["cubes"]})
    return {"description": dict(rig["description"], identifier="geometry.epicfight.armor."+slot,
                                texture_height=32), "bones": pieces}


def armor_assets():
    result = {"models/entity/epicfight.armor.geo.json": {
        "format_version": "1.16.0", "minecraft:geometry": [plate(s) for s in LAYERS]},
        "render_controllers/epicfight.armor.json": {"format_version": "1.8.0",
            "render_controllers": {CONTROL: {
                "geometry": "Geometry.combat",
                "materials": [{"*": "v.is_enchanted ? Material.enchanted : Material.default"}],
                "textures": ["v.has_trim ? v.trim_path : Texture.default", "Texture.enchanted"]}}}}
    for tier, atlas in SETS.items():
        material = "armor_leather" if tier == "leather" else "armor"
        for slot, layer in LAYERS.items():
            if tier == "turtle" and slot != "helmet":
                continue
            item = f"minecraft:{tier}_{slot}"
            base = "turtle_shell" if tier == "turtle" else tier
            texture = f"textures/models/armor/{atlas}_{2 if slot == 'leggings' else 1}"
            desc = {"identifier": item+".player", "item": {item: "q.owner_identifier == 'minecraft:player'"},
                    "materials": {"default": material, "enchanted": material+"_enchanted"},
                    "textures": {"default": texture, "enchanted": "textures/misc/enchanted_actor_glint"},
                    "geometry": {"default": "geometry.player.armor."+slot,
                                 "combat": "geometry.epicfight.armor."+slot},
                    "scripts": {"parent_setup": f"v.{layer}_layer_visible = 0.0;",
                                "animate": [{"offset": "!"+ACTIVE}]},
                    "animations": {"offset": "animation.armor."+slot+".offset"},
                    "render_controllers": [{"controller.render.armor": "!"+ACTIVE}, {CONTROL: ACTIVE}]}
            result[f"attachables/{base}_{slot}.player.json"] = {
                "format_version": "1.10.0", "minecraft:attachable": {"description": desc}}
    return result
