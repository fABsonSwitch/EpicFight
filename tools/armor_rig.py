"""Player armor pieces attached to the same joints as the combat pose."""
from mob_rig import JOINTS, PIGLIN_HELMET, VILLAGER_HELMET
from player_rig import geometry

LAYERS = {"helmet": "helmet", "chestplate": "chest", "leggings": "leg", "boots": "boot"}
SETS = {"leather": "leather", "copper": "copper", "chainmail": "chain", "iron": "iron",
        "golden": "gold", "diamond": "diamond", "netherite": "netherite", "turtle": "turtle"}
CONTROL = "controller.render.epicfight.armor"
BUILD_CONTROL = CONTROL + ".build"
# Only direct variables and queries can follow ->. The player initializes the defaults.
BUILD = "(!c.is_first_person && !q.is_in_ui && (c.owning_entity->q.is_local_player) && !(c.owning_entity->v.ef_equipment) && !(c.owning_entity->q.is_spectator))"
CHEST_CONTROL = CONTROL + ".chest"
SLEEVE_CONTROL = CONTROL + ".sleeves"
SLEEVES = "geometry.epicfight.armor.sleeves"
# Inventory previews have no world-pose joint bindings. Check the render
# context as well as the owner, which can still carry the last world pose.
ACTIVE = "(!c.is_first_person && !q.is_in_ui && c.owning_entity->v.ef_equipment)"
VIEW = "(c.is_first_person && !q.is_in_ui && c.owning_entity->v.epicfight_rig)"
PIVOT = [0, 24, 0]
# Java's own helmet meshes for heads that are not eight pixels wide and tall.
HEADS = {"villager": (VILLAGER_HELMET, ("zombie_villager_v2", "zombie_villager")),
         "piglin": (PIGLIN_HELMET, ("piglin", "piglin_brute", "zombie_pigman", "zombified_piglin"))}
JOINTED = ("zombie", "husk", "drowned", "skeleton", "stray", "wither_skeleton",
           "vindicator", "evocation_illager", "pillager", "witch",
           *HEADS["villager"][1], *HEADS["piglin"][1])
MOB_SLOTS = ("chestplate", "leggings", "boots")


# Rest bounds in model pixels from the supplied Forge and NeoForge
# animmodels/armor meshes. Leave clearance over the Bedrock outer clothing
# (0.25 px jacket and 0.21 px sleeves/pants), then over the inner armor.
# Each entry gives outer half-width, half-depth and vertical bounds.
SHELLS = {
    ("helmet", "head"): (4.603, 4.603, 23.8643, 33.0703),
    ("helmet", "hat"): (5.0633, 5.0633, 23.404, 33.5306),
    ("chestplate", "torso"): (4.41, 2.31, 11.3857, 24.6157),
    ("chestplate", "arm"): (2.4255, 2.4255, 10.7241, 25.2771),
    ("leggings", "torso"): (4.28, 2.28, 11.7233, 24.5683),
    ("leggings", "leg"): (2.24, 2.24, -.6079, 12.3045),
    ("boots", "leg"): (2.31, 2.31, -.9294, 12.9306),
}


def fit_shell(bone, profile, skin, slim_arm):
    """Expand the outside of each section, ending both faces at the joint."""
    width, depth, bottom, top = profile
    name = bone["name"]
    if name in ("head", "hat"):
        # Box UVs here rely on the original 8x8x8 cube dimensions.
        cube, = bone["cubes"]
        cube["inflate"] = width-4
        cube["origin"][1] = (bottom+top)/2-4
        return
    surface = skin["cubes"][0]
    center = surface["origin"][0] + surface["size"][0]/2
    if name.endswith("KneeFront"):
        # Reuse the pants bridge's live angle and length. A one-pixel
        # strip fills the wedge between the kneecap and a flexed shin.
        # Extend on the unscaled axes only, so a deep tuck cannot pull
        # the strip beyond the shin. The source UVs are the leg atlas.
        cube, = bone["cubes"]
        edge = width-.006
        overhang = depth-2.21
        cube["origin"] = [center-edge, skin["pivot"][1]-overhang, skin["pivot"][2]]
        cube["size"] = [2*edge, 1+overhang, 1]
        return
    # Slim shoulders and elbows share the Java rotation axis but have a
    # narrower skin. Keep all four armor texels across the upper arm.
    if slim_arm:
        width -= .5
    for cube in bone["cubes"]:
        inflate = cube.pop("inflate", 0)
        if inflate:
            # Split panels use explicit UVs. Inflating both halves at the
            # cut would overlap the knee or elbow and distort the texture.
            y = cube["origin"][1]
            end = y+cube["size"][1]
            if name == "abdomen" or name.endswith(("Shin", "Forearm")):
                y = bottom
            else:
                end = top
            cube["origin"][1] = y
            cube["size"][1] = end-y
            cube["origin"][2] -= inflate
            cube["size"][2] += 2*inflate
        # Preserve the small side insets on all parts of a rounded hinge.
        original = depth+2 if name in ("body", "abdomen") else depth
        extent = width if inflate else width-original+cube["size"][0]/2
        cube["origin"][0] = center-extent
        cube["size"][0] = 2*extent
        if "pivot" in cube:
            cube["pivot"] = [center, *cube["pivot"][1:]]


def separate_faces(bone, slot):
    """Keep adjacent plates at distinct depths without moving a joint."""
    name = bone["name"]
    if slot == "helmet":
        return
    # The leg centers are 3.8 pixels apart, so even at rest the two
    # shells overlap. Give the left plate a small additional clearance.
    side = .018 if name.startswith("left") else 0
    outer = slot != "leggings"
    lip = (.065 if outer else .025) + side
    for cube in bone["cubes"]:
        origin, size = cube["origin"], cube["size"]

        def expand(axis, pad):
            origin[axis] -= pad
            size[axis] += 2*pad

        if "rotation" in cube:
            # Each hinge is a stack of prisms rotated about the X axis.
            # Separate both radial faces, leaving its rotation axis fixed.
            expand(1, side)
            expand(2, side)
        elif name.endswith(("Knee", "Elbow", "KneeFront")):
            # The sliding inserts used to share three faces with the skin
            # and both pieces of armor. Keep the bridge's scaled edges
            # open where they end inside the kneecap and shin.
            if name.endswith("KneeFront"):
                del cube["uv"]["north"], cube["uv"]["south"]
                size[1] += lip+side
                origin[1] -= side
            else:
                expand(1, lip+.1)
                expand(2, lip)
        else:
            # Let the cut faces cover the hinge by a small amount. Recess
            # the lower plate so the overlapping lips never share a side
            # plane, even when the elbow or knee bends through 90 degrees.
            lower = name == "abdomen" or name.endswith(("Forearm", "Shin"))
            if lower:
                # Flare the hem to clear the jacket and its hinge inserts.
                expand(0, .02 if name == "abdomen" else -.035)
            expand(2, side - (.012 if lower else 0))
            if not lower:
                origin[1] -= lip
            size[1] += lip
            if name.endswith(("Leg", "Shin")):
                if lower:
                    origin[1] -= side
                size[1] += side


def plate(slot, slim=False, *, mob=False):
    rig = geometry(slim)["minecraft:geometry"][0]
    pivots = {name: pivot for name, _, _, pivot in JOINTS} if mob else {}
    sections = {}
    names = {"helmet": {"head", "hat"}, "chestplate": {"body", "abdomen"},
             "leggings": {"body", "abdomen"}, "boots": set()}[slot]
    for side in ("left", "right"):
        for part in {"helmet": (), "chestplate": ("Arm", "Forearm", "Elbow"),
                     "leggings": ("Leg", "Shin", "Knee", "KneeFrontPants", "Hip"),
                     "boots": ("Leg", "Shin", "Knee", "KneeFrontPants")}[slot]:
            names.add(side+part)
    pieces = []
    for skin in rig["bones"]:
        name = skin["name"]
        if name not in names:
            continue
        region = (name if slot == "helmet" else "torso" if name in ("body", "abdomen")
                  else "arm" if slot == "chestplate" else "leg")
        profile = SHELLS[slot, region]
        if mob and slot == "leggings" and region == "leg":
            # Clear the piglin's outer clothing.
            profile = (2.28, 2.28, *profile[2:])
        if region not in sections:
            source = geometry(armor=profile[1]-2)["minecraft:geometry"][0]
            sections[region] = {b["name"]: b for b in source["bones"]}
        bone = sections[region][name.removesuffix("Pants")]
        fit_shell(bone, profile, skin, slim and region == "arm")
        separate_faces(bone, slot)
        # The boot atlas is transparent above row 26. Sampling across
        # that boundary alternates boot and legging texels on successive
        # facets in a deep bend. Keep the hinge inside the upper row
        # and start the cuff on the shin. Likewise for the shoulder edge.
        if region in ("leg", "arm") and not name.endswith("Hip"):
            for cube in bone["cubes"]:
                for face in cube["uv"].values():
                    if abs(face["uv_size"][1]) < .1:
                        face["uv"][1] = 25.48
        # Bound roots use the attachable origin. Preserve the offset from
        # the skin joint, including the centers of the rounded seam inserts.
        joint, pivot = name.lower(), skin["pivot"]
        if mob:
            # The hip core moves with the thigh. Mob rigs have one knee
            # bridge, at the skin surface, rather than a second pants bridge.
            if joint.endswith("hip"):
                joint = joint[:-3]+"leg"
                pivot = pivots[joint]
            elif joint.endswith("kneefrontpants"):
                joint = joint.removesuffix("pants")
            else:
                pivot = pivots[joint]
            # The cut exposes the top of the thigh and underside of the
            # belt during a twist. Continue the adjacent waistband texels
            # across these faces instead of sampling the empty cap area.
            if slot == "leggings" and name.endswith("Leg"):
                bone["cubes"][0]["uv"]["up"] = {"uv": [4, 20.48], "uv_size": [4, .04]}
            if slot == "leggings" and name == "abdomen":
                bone["cubes"][0]["uv"]["down"] = {"uv": [20, 31.52], "uv_size": [8, -.04]}
        for cube in bone["cubes"]:
            for key in ("origin", "pivot"):
                if key in cube:
                    cube[key] = [a-b+c for a,b,c in zip(cube[key], pivot, PIVOT)]
            if name.startswith("left") and isinstance(cube["uv"], dict):
                faces = cube["uv"]
                faces["west"], faces["east"] = faces["east"], faces["west"]
                for face in {id(f): f for f in faces.values()}.values():
                    face["uv"][0] += face["uv_size"][0]
                    face["uv_size"][0] *= -1
        # Molang binding strings resolve against the normalized joint map.
        pieces.append({"name": "ef_"+name, "binding": "'"+joint+"'", "pivot": PIVOT,
                       "cubes": bone["cubes"]})
    prefix = "geometry.epicfight.mob_armor." if mob else "geometry.epicfight.armor."
    return {"description": dict(rig["description"], identifier=prefix+slot,
                                texture_height=32), "bones": pieces}


def chainmail_plate(slot, slim=False, *, mob=False):
    """Leave the holes in the mail open over moving elbows and knees."""
    model = plate(slot, slim, mob=mob)
    model["description"]["identifier"] += ".chainmail"
    pieces = {b["name"]: b["cubes"] for b in model["bones"]}
    arm = slot == "chestplate"
    segment, joint, outside, inside = (("Arm", "Elbow", "south", "north") if arm else
                                       ("Leg", "Knee", "north", "south"))
    for side in ("ef_right", "ef_left"):
        # The overlapping hinge prisms are visible through the holes in
        # the mail. Retain the moving cap over the player's rounded joint.
        upper = pieces[side+segment]
        panel = upper[0]
        lip = upper[1]["pivot"][1] - panel["origin"][1]
        upper[:] = [panel]
        cap, = pieces[side+joint]
        del cap["uv"][inside], cap["uv"]["up"]
        if arm:
            # chain_1's sleeves end at V26. Close neither the open cuff
            # nor the sliding insert with a duplicate of row 25.
            del panel["uv"]["down"], cap["uv"]["down"]
        # Match the upper limb's texel boundaries, including the different
        # seam allowances. Preserve the mirrored U coordinates on the left.
        height = cap["size"][1]
        top = cap["origin"][1] + height - PIVOT[1]
        for direction in (outside, "east", "west"):
            source = panel["uv"][direction]
            scale = source["uv_size"][1] / panel["size"][1]
            v = source["uv"][1] + source["uv_size"][1] - (top + lip) * scale
            # The generated cap shares its front and bottom UV object.
            face = cap["uv"][direction]
            cap["uv"][direction] = {"uv": [face["uv"][0], v],
                                    "uv_size": [face["uv_size"][0], height * scale]}
    return model


def build_plate(slot):
    """Bind rigid shells to the stock limb pivots without a second offset animation."""
    pieces = []

    def bind(name, origin, size, uv, inflate):
        cube = {"origin": [a+b for a,b in zip(PIVOT,origin)], "size": size,
                "uv": uv, "inflate": inflate}
        if name.startswith("left"):
            cube["mirror"] = True
        pieces.append({"name": "ef_"+name, "binding": "'"+name.lower()+"'",
                       "pivot": PIVOT, "cubes": [cube]})

    if slot == "helmet":
        bind("head", [-4, 0, -4], [8,8,8], [0,0], 1)
        bind("hat", [-4, 0, -4], [8,8,8], [32,0], 1.25)
    if slot in ("chestplate", "leggings"):
        bind("body", [-4,-12,-2], [8,12,4], [16,16], 1 if slot=="chestplate" else .5)
    for side, x in (("right",-3), ("left",-1)):
        if slot == "chestplate":
            # The inner shoulder overlaps the torso at rest. Keep the two
            # front and back surfaces on different planes.
            bind(side+"Arm", [x,-10,-2], [4,12,4], [40,16], 1.04)
        if slot in ("boots","leggings"):
            # The two legs overlap at the inseam, including the boot cuffs.
            pad = (1 if slot == "boots" else .5) + (.025 if side == "left" else 0)
            bind(side+"Leg", [-2,-12,-2], [4,12,4], [0,16], pad)
    return {"description": {"identifier": "geometry.epicfight.build."+slot, "texture_width": 64,
                            "texture_height": 32, "visible_bounds_width": 4, "visible_bounds_height": 4,
                            "visible_bounds_offset": [0,1,0]}, "bones": pieces}


def armor_assets(slim=False):
    # WearableItemLayer renders only the chestplate's two arms on the
    # first-person mesh. Reuse their exact bindings, seams and atlas.
    plates = [plate(s) for s in LAYERS if s != "chestplate"]
    plates.extend(build_plate(slot) for slot in LAYERS)
    mail = chainmail_plate("leggings")
    plates.append(mail)
    mobs = [plate(slot, mob=True) for slot in MOB_SLOTS]
    mobs.extend(chainmail_plate(slot, mob=True) for slot in ("leggings", "chestplate"))
    for suffix in ("", ".slim"):
        for variant, make in (("", plate), (".chainmail", chainmail_plate)):
            chest = make("chestplate", bool(suffix))
            chest["description"]["identifier"] += suffix
            sleeves = {"description": dict(chest["description"], identifier=SLEEVES+variant+suffix),
                       "bones": [b for b in chest["bones"] if b["name"].endswith(("Arm", "Forearm", "Elbow"))]}
            plates.extend((chest, sleeves))
    width = "c.owning_entity->v.ef_narrow"
    controller = {"geometry": "Geometry.combat",
                  "materials": [{"*": "v.is_enchanted ? Material.enchanted : Material.default"}],
                  "textures": ["v.has_trim ? v.trim_path : Texture.default", "Texture.enchanted"]}
    result = {"models/entity/epicfight.armor.geo.json": {
        "format_version": "1.16.0", "minecraft:geometry": plates + mobs},
        "render_controllers/epicfight.armor.json": {"format_version": "1.8.0",
            "render_controllers": {CONTROL: controller, BUILD_CONTROL: dict(controller, geometry="Geometry.build"),
                CHEST_CONTROL: dict(controller, geometry=width+" ? Geometry.combat_slim : Geometry.combat"),
                SLEEVE_CONTROL: dict(controller, geometry=width+" ? Geometry.sleeves_slim : Geometry.sleeves")}}}
    for tier, atlas in SETS.items():
        material = "armor_leather" if tier == "leather" else "armor"
        for slot, layer in LAYERS.items():
            if tier == "turtle" and slot != "helmet":
                continue
            item = f"minecraft:{tier}_{slot}"
            base = "turtle_shell" if tier == "turtle" else tier
            texture = f"textures/models/armor/{atlas}_{2 if slot == 'leggings' else 1}"
            stock = f"!({ACTIVE} || {BUILD} || {VIEW})" if slot == "chestplate" else f"!({ACTIVE} || {BUILD})"
            desc = {"identifier": item+".player", "item": {item: "q.owner_identifier == 'minecraft:player'"},
                    "materials": {"default": material, "enchanted": material+"_enchanted"},
                    "textures": {"default": texture, "enchanted": "textures/misc/enchanted_actor_glint"},
                    "geometry": {"default": "geometry.player.armor."+slot,
                                 "build": "geometry.epicfight.build."+slot,
                                 "combat": "geometry.epicfight.armor."+slot},
                    "scripts": {"parent_setup": f"v.{layer}_layer_visible = 0.0;",
                                "animate": [{"offset": stock}]},
                    "animations": {"offset": "animation.armor."+slot+".offset"},
                    "render_controllers": [{"controller.render.armor.player": stock}, {BUILD_CONTROL: BUILD},
                                           {CHEST_CONTROL if slot == "chestplate" else CONTROL: ACTIVE}]}
            if item == "minecraft:chainmail_leggings":
                desc["geometry"]["combat"] = mail["description"]["identifier"]
            if slot == "chestplate":
                variant = ".chainmail" if tier == "chainmail" else ""
                desc["geometry"]["combat"] += variant
                desc["geometry"]["sleeves"] = SLEEVES+variant
                desc["geometry"]["combat_slim"] = desc["geometry"]["combat"]+".slim"
                desc["geometry"]["sleeves_slim"] = SLEEVES+variant+".slim"
                desc["render_controllers"].append({SLEEVE_CONTROL: VIEW})
            result[f"attachables/{base}_{slot}.player.json"] = {
                "format_version": "1.10.0", "minecraft:attachable": {"description": desc}}
            shapes = HEADS
            if slot in MOB_SLOTS:
                suffix = ".chainmail" if tier == "chainmail" and slot != "boots" else ""
                shapes = {"mob": ("geometry.epicfight.mob_armor."+slot+suffix, JOINTED)}
            for kind, (shape, wearers) in shapes.items():
                owner = " || ".join(f"q.owner_identifier == 'minecraft:{w}'" for w in wearers)
                result[f"attachables/{base}_{slot}.{kind}.json"] = {
                    "format_version": "1.10.0", "minecraft:attachable": {"description": {
                        "identifier": item+"."+kind, "item": {item: owner},
                        "materials": desc["materials"], "textures": desc["textures"],
                        "geometry": {"default": shape}, "scripts": {"parent_setup": desc["scripts"]["parent_setup"]},
                        "render_controllers": ["controller.render.armor"]}}}
    return result
