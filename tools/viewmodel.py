"""The articulated camera renders skin and weapon from one skeleton."""
from copy import deepcopy

CONTROLLER = "controller.render.epicfight.wrist"


RANGED = {"bow": "efBow", "crossbow": "efCrossbow"}
LEFT = "controller.render.epicfight.left_wrist"
SHEATH = "controller.render.epicfight.sheath"


def paired(entries):
    return [(i, item, family) for i, (item, (_, family)) in enumerate(entries)
            if (item.endswith(("_sword", "_dagger")) and family in ("sword", "dagger")) or item == "epicfight:glove"]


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
    entries["minecraft:trident"] = ("textures/entity/trident", "trident")
    return sorted(entries.items())


def ground_attack(key, bones):
    """Plant third-person feet without lifting the first-person weapon."""
    from player_rig import ground_pose
    waist = bones["waist"]["position"]
    source = {stamp: pos[1] for stamp, pos in waist.items()}
    ground_pose(key, bones)
    # FirstPersonRenderer places the animated biped at the standing eye.
    # Its wrist and trail use the source height even if the Bedrock foot
    # would cross the floor. Use one animation clock in both cameras.
    for stamp, pos in waist.items():
        if pos[1] != source[stamp]:
            pos[1] = (f"((v.is_first_person ?? 0) && (v.epicfight_rig ?? 0))"
                      f" ? {source[stamp]} : {pos[1]}")
        # The paired Bedrock hand pass is 0.10 block below Java's eye basis.
        # Keep the adjustment on the same blend clock as the incoming strike.
        if key in ("animation.epicfight.combat.greatsword_auto1", "animation.epicfight.combat.greatsword_auto2",
                   "animation.epicfight.sword_1", "animation.epicfight.sword_2", "animation.epicfight.sword_3"):
            pos[1] = (f"((v.is_first_person ?? 0) && (v.epicfight_rig ?? 0) && (v.ef_pair_lift ?? 0))"
                      f" ? {round(source[stamp]+1.6, 6)} : ({pos[1]})")


def wear_glove(bones, mesh, side):
    """Keep the Java cuff height and size, centred around the skin and sleeve."""
    forearm = next(b for b in bones if b["name"] == side+"Forearm")
    palm = forearm["cubes"][0]
    glove, = mesh["cubes"]
    # A held item can turn independently during a punch or sprint. The
    # glove covers the hand itself and must ride the lower limb in both views.
    mesh["parent"] = forearm["name"]
    for axis in (0, 2):
        centre = palm["origin"][axis]+palm["size"][axis]/2
        mesh["pivot"][axis] = centre
        glove["origin"][axis] = centre-glove["size"][axis]/2


def add_mesh(avatar, models, poses, jar=None):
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
        if family in ("sword", "dagger", "glove"):
            # Java handheld profiles mirror Y and Z rotations in the
            # left-hand display entry. ItemTransform.apply reverses those
            # signs again. The left tool joint already supplies the pose.
            left = next(b for b in bones if b["name"] == "leftItem")["pivot"]
            delta = [a-b for a, b in zip(left, wrist)]
            mirror = deepcopy(bones[-1])
            mirror.update(name="efOff_"+family, parent="leftItem",
                          pivot=[a+b for a, b in zip(pivot, delta)])
            if family == "glove":
                # The left display uses 180 degrees of Y rotation.
                # Flip the cube around its local Y axis.
                mirror["rotation"] = [180-angles[0], 0, 0]
            for cube in mirror["cubes"]:
                cube["origin"] = [a+b for a, b in zip(cube["origin"], delta)]
            if family == "glove":
                wear_glove(bones, bones[-1], "right")
                wear_glove(bones, mirror, "left")
            bones.append(mirror)
    if jar:
        from weapon_pack import sheath_mesh
        left = next(b for b in bones if b["name"] == "leftItem")["pivot"]
        bones.append(sheath_mesh(jar, left))
        from weapon_pack import shield_mesh
        bones.extend(shield_mesh(jar, wrist, left))
        from ranged_items import ranged_grips
        for kind, grip in ranged_grips(jar):
            delta = [a-b for a, b in zip(left, [0, 24, 0])]
            grip.update(name=RANGED[kind], parent="leftItem",
                        pivot=[a+b for a, b in zip(grip["pivot"], delta)])
            for cube in grip["cubes"]:
                cube["origin"] = [a+b for a, b in zip(cube["origin"], delta)]
                for face in cube["uv"].values():
                    for key in ("uv", "uv_size"):
                        face[key] = [v*4 for v in face[key]]
            bones.append(grip)
        from back_items import back_meshes
        back_meshes(bones, jar)
    return avatar


def equip_player(player, entries, slim=False):
    desc = player["minecraft:client_entity"]["description"]
    # Attachable render controllers read these flags on their owner.
    desc["scripts"].setdefault("variables", {}).update({
        "variable.ef_shield_wrist": "public",
        "variable.ef_local": "public", "variable.ef_narrow": "public",
        "variable.ef_equipment": "public", "variable.ef_bolt": "public", "variable.ef_back": "public",
        "variable.epicfight_rig": "public", "variable.ef_worn_glove": "public"})
    # Attachables can render before the first player animation or native update.
    # Preserve any values already supplied by the runtime.
    initial = desc["scripts"].setdefault("initialize", [])
    for name in ("ef_equipment", "ef_local", "ef_narrow", "ef_back", "ef_bolt",
                 "ef_shield_wrist", "epicfight_rig"):
        default = int(slim) if name == "ef_narrow" else 0
        initial.append(f"v.{name} = v.{name} ?? {default};")
    scripts = desc["scripts"]["pre_animation"]
    # Pre-animation is local to the client entity. Keep the additional
    # texture pass out of the map, spectator, menu and remote player paths.
    # Missing or unknown skin metadata keeps the package default. Share the
    # resolved width with armor so every pass uses the same frame's model.
    scripts.append(f"v.ef_narrow = (v.ef_slim ?? -1) < 0 ? {int(slim)} : v.ef_slim == 1;")
    scripts.append("v.ef_slot = -1;")
    # The HUD paper doll can evaluate this owner again before its world
    # armor is drawn. Keep the draw context out of the equipment flag.
    scripts.append("v.ef_equipment = (v.ef_combat ?? !(v.epicfight_hide_arms ?? 1)) && q.is_local_player && !q.is_spectator;")
    scripts.append("v.ef_fallen = (v.ef_battle ?? 0) && q.is_local_player && !q.is_alive && !q.is_spectator;")
    scripts.append("v.ef_equipment = v.ef_equipment || v.ef_fallen;")
    scripts.append("v.ef_local = v.ef_equipment && !q.is_in_ui && !(v.is_paperdoll ?? 0);")
    scripts.append("v.ef_back = v.ef_local && (v.ef_stow ?? 0);")
    scripts.append("v.ef_tools = v.ef_local && q.is_item_name_any('slot.weapon.mainhand',0," +
                   ",".join(repr(item) for item, _ in entries if item.endswith(tuple("_"+t for t in TOOLS))) + ");")
    scripts.append("v.ef_select = v.ef_local && (v.is_first_person || v.ef_back || v.ef_tools);")
    # In build mode the stock player animates both shoulders. Draw the
    # cuffs on those same arm tracks, outside the item renderer.
    # Skin previews have no inventory. Only the world pass has the glove joints.
    wear = "(v.ef_local || (!v.is_first_person && !q.is_in_ui && !(v.is_paperdoll ?? 0) && !q.is_spectator))"
    for i, (item, (texture, family)) in enumerate(entries):
        desc["textures"]["ef_weapon_"+str(i)] = texture
        # The stock pole has a different grip distance. Both combat
        # cameras use the Tool_R mesh, including during a thrust.
        select = {"glove": wear, "trident": "v.ef_local"}.get(family, "v.ef_select")
        scripts.append(f"v.ef_slot = {select} && v.ef_slot < 0 && q.is_item_name_any('slot.weapon.mainhand',0,'{item}') ? {i} : v.ef_slot;")
    scripts.append("v.ef_off = -1;")
    for i, item, family in paired(entries):
        main = " || ".join(f"v.ef_slot == {j}" for j, _, kind in paired(entries) if kind == family)
        if family == "glove":
            # GloveCapability.canHoldInOffhandAlone allows a single left glove.
            glove_index = i
            main = wear
        equipped = f"q.is_item_name_any('slot.weapon.offhand',0,'{item}')"
        if family == "glove":
            equipped = f"({equipped} || q.get_equipped_item_name('off_hand') == 'glove')"
        scripts.append(f"v.ef_off = ({main}) && v.ef_off < 0 && {equipped} ? {i} : v.ef_off;")
    # Pair an empty left hand only in combat. Never cover a real offhand item.
    scripts.append(f"v.ef_off = v.ef_equipment && v.ef_slot == {glove_index} && v.ef_off < 0 && "
                   f"q.get_equipped_item_name('off_hand') == '' ? {glove_index} : v.ef_off;")
    scripts.append(f"v.ef_worn_glove = v.ef_slot == {glove_index} || v.ef_off == {glove_index};")
    from ranged_items import frame_names
    desc.setdefault("materials", {})["ef_glint"] = "entity_alphatest_glint"
    desc["textures"]["ef_glint"] = "textures/misc/enchanted_item_glint"
    for kind in RANGED:
        for i, texture in enumerate(frame_names(kind)):
            desc["textures"][f"ef_{kind}_{i}"] = texture
        # The local player owns Tool_L in both perspectives. A main-hand
        # attachable cannot depend on an occupied offhand socket.
        gate = ("((v.is_first_person && v.epicfight_rig && !v.ef_back) || (!v.is_first_person && v.ef_local)) && !q.is_invisible && "
                f"q.is_item_name_any('slot.weapon.mainhand',0,'minecraft:{kind}')")
        view = f"controller.render.epicfight.{kind}_view"
        desc["render_controllers"].extend([
            {view: gate+" && !(v.ef_main_glint ?? 0)"},
            {view+"_enchanted": gate+" && (v.ef_main_glint ?? 0)"}])
    # Register the native camera variable even before an attachable loads.
    scripts.append("v.ef_shield_camera = (v.ef_shield_wrist ?? 0);")
    desc["textures"]["ef_shield"] = "textures/entity/shield"
    for hand, shine in (("mainhand", "main"), ("offhand", "left")):
        gate = ("v.is_first_person && (v.epicfight_rig || v.ef_shield_camera) && v.ef_local && !q.is_invisible && "
                f"q.is_item_name_any('slot.weapon.{hand}',0,'minecraft:shield')")
        name = "controller.render.epicfight.shield_"+hand
        desc["render_controllers"].extend([
            {name: gate+f" && !(v.ef_{shine}_glint ?? 0)"},
            {name+"_enchanted": gate+f" && (v.ef_{shine}_glint ?? 0)"}])
    desc["textures"]["ef_sheath"] = "textures/items/epicfight/uchigatana_sheath"
    desc["render_controllers"].append({SHEATH: (
        "v.ef_local && !q.is_invisible && "
        "(!v.is_first_person || v.epicfight_rig) && q.is_item_name_any('slot.weapon.mainhand',0,'epicfight:uchigatana')")})
    trident = next(i for i, (item, _) in enumerate(entries) if item == "minecraft:trident")
    for layer, slot in ((LEFT, "v.ef_off"), (CONTROLLER, "v.ef_slot")):
        pole = f" || v.ef_tools || v.ef_slot == {trident}" if layer == CONTROLLER else ""
        gate = f"{slot} >= 0 && (v.is_first_person || (({slot} == {glove_index}{pole}) && !q.is_invisible))"
        gate = f"({gate} || ({slot} >= 0 && v.ef_back && !v.is_first_person && !q.is_invisible))"
        flag = "v.ef_left_glint" if layer == LEFT else "v.ef_main_glint"
        shine = f"(v.ef_local && ({flag} ?? 0))"
        desc["render_controllers"].extend([{layer: gate+" && !"+shine},
                                           {layer+"_enchanted": gate+" && "+shine}])
    return player


def add_pass(controllers, entries):
    from player_rig import PLAYER_MODEL
    rules = controllers["render_controllers"]
    # Use the same equipment decision for the first-person skin and
    # weapon layers. Tridents have no sword or tool tag. Keep the
    # existing empty-hand, map and item-use rules when the rig is off.
    hands = rules["controller.render.player.first_person"]["part_visibility"]
    for rule in hands:
        for part, condition in rule.items():
            if part.endswith(("Arm", "Forearm", "Elbow", "Sleeve")):
                rule[part] = f"v.epicfight_rig || ({condition})"
    third = rules["controller.render.epicfight.player"]["part_visibility"]
    for hand in ("mainhand", "offhand"):
        part = "efShield_"+hand
        hands.append({part: False})
        third.append({part: False})
        name = "controller.render.epicfight.shield_"+hand
        rules[name] = {"geometry": PLAYER_MODEL, "materials": [{"*": "Material.default"}],
                       "textures": ["Texture.ef_shield"], "part_visibility": [{"*": False}, {part: True}]}
        rules[name+"_enchanted"] = dict(rules[name], materials=[{"*": "Material.ef_glint"}],
                                        textures=["Texture.ef_shield", "Texture.ef_glint"])
    visible = [{"*": False}]
    for family in sorted({value[1] for _, value in entries}):
        name = "efBlade_"+family
        third.append({name: False})
        visible.append({name: " || ".join(f"v.ef_slot == {i}" for i, (_, value)
                                          in enumerate(entries) if value[1] == family)})
    rules[CONTROLLER] = {
        "geometry": PLAYER_MODEL,
        "materials": [{"*": "Material.default"}],
        "arrays": {"textures": {"Array.ef_weapons": [
            "Texture.ef_weapon_"+str(i) for i in range(len(entries))]}},
        "textures": ["Array.ef_weapons[math.max(0,v.ef_slot)]"],
        "part_visibility": visible}
    off = [{"*": False}]
    for family in ("sword", "dagger", "glove"):
        name = "efOff_"+family
        third.append({name: False})
        off.append({name: " || ".join(f"v.ef_off == {i}" for i, _, kind in paired(entries) if kind == family)})
    rules[LEFT] = {
        "geometry": PLAYER_MODEL,
        "materials": [{"*": "Material.default"}],
        "arrays": {"textures": {"Array.ef_offhand": [
            "Texture.ef_weapon_"+str(i) for i in range(len(entries))]}},
        "textures": ["Array.ef_offhand[math.max(0,v.ef_off)]"],
        "part_visibility": off}
    # A climb changes the joint of the same equipped item. Keep its texture
    # and enchantment selection while drawing exactly one copy in the world.
    for parts in (visible, off):
        for part in list(parts)[1:]:
            name, condition = next(iter(part.items()))
            if name.endswith("_glove"):
                continue
            part[name] = f"!v.ef_back && ({condition})"
            parts.append({name+"Back": f"v.ef_back && !v.is_first_person && ({condition})"})
            third.append({name+"Back": False})
            hands.append({name+"Back": False})
    for layer in (CONTROLLER, LEFT):
        base = rules[layer]
        rules[layer+"_enchanted"] = dict(base, materials=[{"*": "Material.ef_glint"}],
                                         textures=base["textures"]+["Texture.ef_glint"])
    from ranged_items import draw_frame
    for kind, bone in RANGED.items():
        third.append({bone: False})
        hands.append({bone: False})
        third.append({bone+"Back": False})
        hands.append({bone+"Back": False})
        index = draw_frame(kind)
        images = [f"Texture.ef_{kind}_{i}" for i in range(4 if kind == "bow" else 6)]
        view = f"controller.render.epicfight.{kind}_view"
        rules[view] = {
            "geometry": PLAYER_MODEL,
            "materials": [{"*": "Material.default"}],
            "arrays": {"textures": {f"Array.ef_{kind}": images}},
            "textures": [f"Array.ef_{kind}[{index}]", "Texture.ef_glint"],
            "part_visibility": [{"*": False}, {bone: "!v.ef_back"}, {bone+"Back": "v.ef_back && !v.is_first_person"}]}
        # Keep each material fixed for the lifetime of its player pass.
        rules[view+"_enchanted"] = dict(rules[view], materials=[{"*": "Material.ef_glint"}])
    third.extend([{"efSheath": False}, {"efSheathBack": False}])
    hands.append({"efSheathBack": False})
    rules[SHEATH] = {"geometry": PLAYER_MODEL, "materials": [{"*": "Material.default"}],
                     "textures": ["Texture.ef_sheath"], "part_visibility": [{"*": False}, {"efSheath": "!v.ef_back"}, {"efSheathBack": "v.ef_back && !v.is_first_person"}]}
    return controllers
