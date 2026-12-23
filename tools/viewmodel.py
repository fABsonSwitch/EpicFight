"""The articulated camera renders skin and weapon from one skeleton."""
from copy import deepcopy

CONTROLLER = "controller.render.epicfight.wrist"


TOOLS = ("axe", "pickaxe", "hoe", "shovel")


def vanilla_items(tiers, jointed):
    # Vanilla handheld sprites share a 16px grip. Keep their textures
    # in the active resource pack and use one closed mesh for all tiers.
    kinds = ("sword", *TOOLS) if jointed else ("sword",)
    for tier in (*tiers, "copper"):
        texture = {"wooden": "wood", "golden": "gold"}.get(tier, tier)
        for kind in kinds:
            yield tier+"_"+kind, texture+"_"+kind


def index_items(items, tiers):
    entries = {}
    for key in items:
        entries["epicfight:"+key] = ("textures/items/epicfight/"+key, key.split("_")[-1])
    for key, texture in vanilla_items(tiers, True):
        entries["minecraft:"+key] = ("textures/items/"+texture, "sword")
    return sorted(entries.items())


def add_mesh(avatar, models, poses):
    # Both passes use the same geometry and all poses are evaluated once.
    # Rebase model pixels at the actual slim or classic wrist pivot. Mesh
    # transforms never change sprite aspect ratio or weapon dimensions.
    bones = avatar["minecraft:geometry"][0]["bones"]
    wrist = next(b for b in bones if b["name"] == "rightItem")["pivot"]
    for model in models:
        description = model["description"]
        family = description["identifier"].split(".")[-1]
        angles, shift = poses[family]["world"]
        grip, = model["bones"]
        # Apply display translation in the socket frame. Rotating a
        # translated mesh around the unshifted wrist rotates that offset
        # a second time and moves the hilt away from the palm.
        pivot = [a+b for a, b in zip(wrist, shift)]
        offset = [a-b for a, b in zip(pivot, grip["pivot"])]
        ratio = 64 / description["texture_width"]
        cubes = deepcopy(grip["cubes"])
        for cube in cubes:
            cube["origin"] = [a+b for a, b in zip(cube["origin"], offset)]
            for face in cube["uv"].values():
                for key in ("uv", "uv_size"):
                    face[key] = [v*ratio for v in face[key]]
        bones.append({"name": "efBlade_"+family, "parent": "rightItem",
                      "pivot": pivot, "rotation": angles, "cubes": cubes})
    return avatar


def equip_player(player, entries):
    desc = player["minecraft:client_entity"]["description"]
    scripts = desc["scripts"]["pre_animation"]
    # Pre-animation is local to the client entity. Keep the additional
    # texture pass out of the map, spectator, menu and remote player paths.
    scripts.append("v.ef_slot = -1;")
    scripts.append("v.ef_select = q.is_local_player && v.is_first_person && !q.is_spectator && !(v.is_paperdoll ?? 0);")
    for i, (item, (texture, _)) in enumerate(entries):
        desc["textures"]["ef_weapon_"+str(i)] = texture
        scripts.append(f"v.ef_slot = v.ef_select && v.ef_slot < 0 && q.is_item_name_any('slot.weapon.mainhand',0,'{item}') ? {i} : v.ef_slot;")
    for family in ("greatsword", "dagger"):
        selected = " || ".join(f"v.ef_slot == {i}" for i, (_, value)
                               in enumerate(entries) if value[1] == family)
        scripts.append(f"v.ef_{family} = {selected};")
    desc["render_controllers"].append({CONTROLLER: "v.is_first_person && !q.is_spectator && v.ef_slot >= 0"})
    return player


def add_pass(controllers, entries):
    rules = controllers["render_controllers"]
    third = rules["controller.render.epicfight.player"]["part_visibility"]
    visible = [{"*": False}]
    for family in sorted({value[1] for _, value in entries}):
        name = "efBlade_"+family
        third.append({name: False})
        visible.append({name: " || ".join(f"v.ef_slot == {i}" for i, (_, value)
                                          in enumerate(entries) if value[1] == family)})
    rules[CONTROLLER] = {
        "geometry": "Geometry.epicfight",
        "materials": [{"*": "Material.default"}],
        "arrays": {"textures": {"Array.ef_weapons": [
            "Texture.ef_weapon_"+str(i) for i in range(len(entries))]}},
        "textures": ["Array.ef_weapons[math.max(0,v.ef_slot)]"],
        "part_visibility": visible}
    return controllers
