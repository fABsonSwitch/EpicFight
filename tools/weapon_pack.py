"""Build Bedrock items from the authorized Forge 20.15.2 reference."""
from contextlib import nullcontext
import json
import math
import zipfile
import zlib

RP = "resource_packs/EpicFight/"
BP = "behavior_packs/EpicFight/"
BP_ID = "c30a2816-b583-4159-974c-88fe88904adb"
VERSION = [0, 1, 226]
TIERS = {"wooden": (0, 59), "golden": (0, 32), "stone": (1, 131),
         "iron": (2, 250), "diamond": (3, 1561), "netherite": (4, 2031)}
DAMAGE = {"greatsword": 11, "longsword": 4, "tachi": 4, "spear": 3, "dagger": 1}
ENCHANTABILITY = {"wooden": 15, "golden": 22, "stone": 5, "iron": 14,
                  "diamond": 10, "netherite": 15, "bokken": 15,
                  "uchigatana": 22, "glove": 22}


def enchantable(key):
    # TieredWeaponItem extends SwordItem. WeaponItem also uses sword actions.
    return {"slot": "sword", "value": ENCHANTABILITY[key.partition("_")[0]]}


def encode(data):
    return json.dumps(data, ensure_ascii=False, separators=(",", ":"), allow_nan=False)


def first_person():
    # Only replace the stock first-person visibility rule. Leave geometry,
    # player.entity, third-person renderers and animation controllers alone.
    main = "q.get_equipped_item_name(0,1)"
    off = "q.get_equipped_item_name('off_hand')"
    right = f"{main}=='' || {main}=='filled_map'"
    left = (f"({main}=='filled_map' && {off}!='shield') || "
            f"(!q.item_is_charged && ({off}=='filled_map' || "
            "((v.item_use_normalized ?? 0)>0 && (v.item_use_normalized ?? 0)<1)))")
    vanilla = ["minecraft:"+tier+"_sword" for tier in (*TIERS, "copper")]
    held = "q.is_item_name_any('slot.weapon.mainhand',0," + ",".join(repr(i) for i in vanilla) + ")"
    visible = f"({held} || q.equipped_item_any_tag('slot.weapon.mainhand','epicfight:weapon','minecraft:is_sword','minecraft:is_axe','minecraft:is_hoe','minecraft:is_pickaxe','minecraft:is_shovel')) && !(v.epicfight_hide_arms ?? 0)"
    parts = [{"*": False}]
    body = f"{main}=='' && {off}=='' && (v.epicfight_body ?? 0)"
    visible = f"({visible}) || ({body} && !(v.epicfight_hide_arms ?? 1))"
    for piece in ("body", "jacket", "leftLeg", "rightLeg", "leftPants", "rightPants"):
        parts.append({piece: body})
    for side, default in (("right", right), ("left", left)):
        for part in ["Arm", "Sleeve"]:
            parts.append({side + part: f"({default}) || ({visible})"})
    return {"format_version": "1.10.0", "render_controllers": {
        "controller.render.player.first_person": {"geometry": "Geometry.default",
        "materials": [{"*": "Material.default"}], "textures": ["Texture.default"],
        "part_visibility": parts}}}


def weapon_items():
    items = {tier+"_"+family: (base+bonus, durability)
             for tier, (bonus, durability) in TIERS.items() for family, base in DAMAGE.items()}
    items.update(uchigatana=(6, 1625), glove=(2, 1625), bokken=(3, 59))
    return items


def crafting_grid(rows):
    """Discard empty borders like Java ShapedRecipe.shrink, keeping interior spaces."""
    cells = [(x, y) for y, row in enumerate(rows) for x, c in enumerate(row) if c != " "]
    if not cells or len(set(map(len, rows))) != 1:
        raise ValueError("Empty or ragged recipe")
    xs, ys = zip(*cells)
    return [row[min(xs):max(xs)+1] for row in rows[min(ys):max(ys)+1]]


def weapon_recipe(java, key):
    result = {"item": "epicfight:" + key, "count": 1}
    if key == "uchigatana":
        return {"type": "minecraft:crafting_shaped", "result": result,
                "pattern": ["LLL", "BTD", "LLL"],
                "key": {"L": {"item": "minecraft:leather"}, "B": {"item": "minecraft:lava_bucket"},
                        "T": {"item": "epicfight:iron_tachi"}, "D": {"item": "epicfight:iron_dagger"}}}
    if key == "bokken":
        return {"type": "minecraft:crafting_shaped", "result": result,
                "pattern": [" P", " P", "WS"],
                "key": {"P": {"tag": "minecraft:planks"}, "W": {"item": "minecraft:white_wool"},
                        "S": {"item": "minecraft:stick"}}}
    if "data/epicfight/recipe/iron_tachi.json" in java.namelist():
        path = (f"data/minecraft/recipe/{key}_smithing.json" if key.startswith("netherite_")
                else f"data/epicfight/recipe/{key}.json")
        raw = json.loads(java.read(path))
        raw["result"]["item"] = raw["result"].pop("id")
    else:
        raw = json.loads(java.read(f"data/epicfight/recipes/{key}.json"))
        if key.endswith(("_greatsword", "_tachi")) and not key.startswith("netherite_"):
            tier = key.split("_")[0]
            material = {"wooden": {"tag": "minecraft:planks"},
                        "stone": {"tag": "minecraft:stone_tool_materials"},
                        "iron": {"item": "minecraft:iron_ingot"},
                        "golden": {"item": "minecraft:gold_ingot"},
                        "diamond": {"item": "minecraft:diamond"}}[tier]
            heavy = key.endswith("_greatsword")
            raw["pattern"] = [" XX", "XXX", "#X "] if heavy else [" X ", " X ", "#  "]
            handle = "stick" if heavy else tier + "_sword"
            raw["key"] = {"X": material, "#": {"item": "minecraft:" + handle}}
    return raw


def smithing_names(raw):
    """Bedrock smithing recipes take plain item names, one of each."""
    if raw["result"].get("count", 1) != 1:
        raise ValueError("Smithing makes a single item")
    return {field: raw[field]["item"] for field in ("base", "template", "addition", "result")}


def check_recipes(jar, archive):
    folder = BP + "recipes/"
    outputs = [path[len(folder):] for path in archive.namelist()
               if path.startswith(folder) and path.endswith(".json")]
    with zipfile.ZipFile(jar) as java:
        expected = {key + ".json" for key in weapon_items()}
        if len(outputs) != len(expected) or set(outputs) != expected:
            raise ValueError("Weapon recipe list differs from weapon roster")
        bases = set()
        for name in sorted(expected):
            original = weapon_recipe(java, name[:-5])
            item = json.loads(archive.read(BP + "items/" + name))["minecraft:item"]["description"]
            if item["menu_category"]["category"] != "equipment" or item["identifier"] != "epicfight:" + name[:-5]:
                raise ValueError(f"Missing Creative equipment entry for {name}")
            shaped = original["type"] == "minecraft:crafting_shaped"
            kind = "minecraft:recipe_shaped" if shaped else "minecraft:recipe_smithing_transform"
            recipe = json.loads(archive.read(folder + name))[kind]
            wanted = {field: original[field] for field in ("key", "result")} if shaped else smithing_names(original)
            if any(recipe[field] != value for field, value in wanted.items()):
                raise ValueError(f"Changed ingredients or result in {name}")
            if recipe["description"]["identifier"] != original["result"]["item"]:
                raise ValueError(f"Wrong recipe identifier in {name}")
            if not shaped:
                bases.add(recipe["base"])
            if shaped:
                if recipe["pattern"] != crafting_grid(original["pattern"]):
                    raise ValueError(f"Changed crafting layout in {name}")
                if recipe["unlock"] != {"context": "AlwaysUnlocked"}:
                    raise ValueError(f"Invalid recipe unlock in {name}")
        tagged = set()
        for path in archive.namelist():
            if path.startswith(BP + "items/") and path.endswith(".json"):
                item = json.loads(archive.read(path))["minecraft:item"]
                tags = item["components"].get("minecraft:tags", {}).get("tags", [])
                if "minecraft:transformable_items" in tags:
                    tagged.add(item["description"]["identifier"])
        if tagged != bases:
            raise ValueError(f"Wrong smithing base tags on {sorted(tagged ^ bases)}")


def add_weapons(jar, archive, icon, rp_id, player=None, slim=False, visuals=None):
    items = weapon_items()
    atlas = {}
    lang = []
    recipe_count = 0
    with zipfile.ZipFile(jar) as source, (zipfile.ZipFile(visuals) if visuals else nullcontext(source)) as art:
        names = json.loads(source.read("assets/epicfight/lang/en_us.json"))
        for category, books in (("dodge", ("roll", "step")), ("guard", ("guard", "parrying", "impact_guard")),
                                ("identity", ("revelation", "meteor_slam")),
                                ("mover", ("phantom_ascent", "demolition_leap")),
                                ("passive", ("endurance", "death_harvest", "adaptive_skin", "catharsis", "emergency_escape", "adrenaline_fiend", "bonebreaker", "vengeance", "hypervitality", "forbidden_strength", "berserker", "swordmaster", "technician", "stamina_pillager"))):
            key = "skillbook_" + category
            texture = "textures/items/epicfight/" + key
            model = json.loads(source.read(f"assets/epicfight/models/item/{key}.json"))
            layer = model["textures"]["layer0"].removeprefix("epicfight:")
            archive.writestr(RP + texture + ".png", source.read(f"assets/epicfight/textures/{layer}.png"))
            atlas["epicfight_" + key] = {"textures": texture}
            for skill in books:
                identifier = "epicfight:skillbook_" + skill
                lang.append(f"item.{identifier}.name=Skill Book ({skill.replace('_', ' ').title()})")
                item = {"format_version": "1.21.90", "minecraft:item": {
                    "description": {"identifier": identifier, "menu_category": {"category": "items"}},
                    "components": {"minecraft:icon": {"textures": {"default": "epicfight_" + key}},
                                   "minecraft:display_name": {"value": f"item.{identifier}.name"},
                                   "minecraft:max_stack_size": 1}}}
                archive.writestr(BP + "items/skillbook_" + skill + ".json", encode(item))
        for key, (damage, durability) in items.items():
            identifier = "epicfight:" + key
            texture = "textures/items/epicfight/" + key
            path = "assets/epicfight/textures/item/" + key
            png = art.read(path + ".png")
            if not png.startswith(b"\x89PNG"):
                raise ValueError(key)
            archive.writestr(RP + texture + ".png", png)
            if key == "glove":
                texture += "_gui"
                model = json.loads(art.read("assets/epicfight/models/item/glove.json"))
                archive.writestr(RP + texture + ".png", glove_icon(model, png))
            elif path+"_gui.png" in art.namelist():
                texture += "_gui"
                archive.writestr(RP + texture + ".png", art.read(path+"_gui.png"))
            atlas["epicfight_"+key] = {"textures": texture}
            lang.append(f"item.{identifier}.name=" + names["item.epicfight."+key])
            components = {"minecraft:icon": {"textures": {"default": "epicfight_"+key}},
                          "minecraft:display_name": {"value": f"item.{identifier}.name"},
                          "minecraft:max_stack_size": 1, "minecraft:hand_equipped": True,
                          "minecraft:damage": damage,
                          "minecraft:enchantable": enchantable(key),
                          "minecraft:durability": {"max_durability": durability},
                          "minecraft:tags": {"tags": ["epicfight:weapon"]}}
            if key.startswith("diamond_"):
                components["minecraft:tags"]["tags"].append("minecraft:transformable_items")
            if key.endswith("_dagger") or key == "glove":
                components["minecraft:allow_off_hand"] = True
            item = {"format_version": "1.21.90", "minecraft:item": {
                "description": {"identifier": identifier, "menu_category": {"category": "equipment"}},
                "components": components}}
            archive.writestr(BP+"items/"+key+".json", encode(item))
            raw = weapon_recipe(art, key)
            recipe = {"description": {"identifier": identifier}, "result": raw["result"]}
            if raw["type"] == "minecraft:crafting_shaped":
                recipe.update(tags=["crafting_table"], pattern=crafting_grid(raw["pattern"]), key=raw["key"])
                recipe["unlock"] = {"context": "AlwaysUnlocked"}
                kind = "minecraft:recipe_shaped"
            elif raw["type"] == "minecraft:smithing_transform":
                recipe.update(tags=["smithing_table"], **smithing_names(raw))
                kind = "minecraft:recipe_smithing_transform"
            else:
                raise ValueError(path)
            archive.writestr(BP+"recipes/"+key+".json", encode({"format_version": "1.21.90", kind: recipe}))
            recipe_count += 1
    if (len(items), recipe_count) != (33, 33):
        raise ValueError("Incomplete weapon roster")
    archive.writestr(BP+"manifest.json", encode({"format_version": 2, "header": {
        "name": "EpicFight Weapons", "description": "Melee weapons and crafting recipes",
        "uuid": BP_ID, "version": VERSION, "min_engine_version": [1, 21, 90]},
        "modules": [{"type": "data", "uuid": "a8e553b3-c09a-422f-bccf-2cc89ec95be1", "version": VERSION}],
        "dependencies": [{"uuid": rp_id, "version": VERSION}]}))
    archive.writestr(BP+"pack_icon.png", icon)
    archive.writestr(RP+"textures/item_texture.json", encode({
        "resource_pack_name": "EpicFight", "texture_name": "atlas.items", "texture_data": atlas}))
    archive.writestr(RP+"texts/languages.json", '["en_US"]')
    archive.writestr(RP+"texts/en_US.lang", "\n".join(lang)+"\n")
    models = held_models(archive, items, visuals or jar, NEO_HANDLES if visuals else HANDLES, bool(player))
    rules = first_person()
    if player:
        from player_rig import player_meshes, controllers, adapt_player
        from armor_rig import armor_assets
        from ranged_items import ranged_assets
        for name, data in ranged_assets(visuals or jar).items():
            archive.writestr(RP+name, encode(data))
        for name, data in armor_assets(slim).items():
            archive.writestr(RP+name, encode(data))
        from viewmodel import index_items, add_pass
        with zipfile.ZipFile(visuals or jar) as source:
            archive.writestr(RP+"textures/items/epicfight/uchigatana_sheath.png",
                             source.read("assets/epicfight/textures/item/uchigatana_sheath.png"))
        entries = index_items(items, TIERS)
        rules = add_pass(controllers(rules), entries)
        render = rules["render_controllers"]
        render["controller.render.epicfight.hands"] = render.pop("controller.render.player.first_person")
        archive.writestr(RP+"entity/player.entity.json", encode(adapt_player(player, entries, slim)))
        archive.writestr(RP+"models/entity/epicfight.player.geo.json",
                         encode(player_meshes(slim, models, held_poses(visuals or jar), visuals or jar)))
    archive.writestr(RP+"render_controllers/epicfight.arms.json", encode(rules))

def grip_animations(jar, joints=False):
    # The held mesh carries its size. Never apply display scale twice.
    result = {}
    for name in (*DAMAGE, "bokken", "glove", "uchigatana"):
        result["animation.epicfight.grip."+name] = {
            "loop": True, "animation_length": 1, "bones": {"rightitem": {"scale": [1, 1, 1]}}}
    result["animation.epicfight.grip.reset"] = {"animation_length": .05,
        "bones": {"rightitem": {"scale": [1, 1, 1]}}}
    profiles = held_poses(jar)
    if joints and jar:
        with zipfile.ZipFile(jar) as source:
            result.update(build_grips(source))
    for family, poses in profiles.items():
        for view, (angles, offset) in poses.items():
            result["animation.epicfight.held."+family+"."+view] = {
                "loop": True, "bones": {"epicfight_grip": {"rotation": angles, "position": offset}}}
    return result


def build_grips(source):
    """Convert vanilla ItemInHandLayer and ItemInHandRenderer display contexts."""
    handles = NEO_HANDLES if "data/epicfight/recipe/iron_dagger.json" in source.namelist() else HANDLES
    for family, handle in handles.items():
        if family == "sword":
            world = HANDHELD
            view = dict(rotation=[0, -90, 25], translation=[1.13, 3.2, 1.13], scale=[.68]*3)
        else:
            model = json.loads(source.read(f"assets/epicfight/models/item/{family}.json"))
            display = model.get("base", model)["display"]
            world = display["thirdperson_righthand"]
            view = display["firstperson_righthand"]

        def track(rotation, position, scale):
            return {"loop": True, "bones": {"epicfight_grip": {
                "rotation": [round(a, 6) for a in rotation],
                "position": [round(x, 6) for x in position],
                "scale": [round(a/b, 6) for a, b in zip(scale, world["scale"], strict=True)]}}}

        prefix = f"animation.epicfight.held.{family}.build_"
        if family != "glove":
            # Stock arm socket instead of the combat Tool_R bind. Java's
            # ItemInHandLayer offsets by 2 px forward and 10 down the arm.
            angles, (x, y, z) = java_grip(world, handle, bind=0, forward=2)
            yield prefix+"world", track(angles, (x, y-.86, z-.48), world["scale"])
            width, u, v = handle
            origin = (16*u/width-8, 16*v/width-8, 0)
        else:
            # Third-person gloves are worn directly on the forearm.
            cube, = model["elements"]
            origin = [(a+b)/2-8 for a, b in zip(cube["from"], cube["to"], strict=True)]
        angles, position = build_view(view, origin, cube=family == "glove")
        yield prefix+"view", track(angles, position, view["scale"])


def build_view(display, origin, *, cube=False):
    # Measured rightItem axes and pivot in camera pixels at rest. The
    # held mesh has already been scaled for its third-person display.
    axes = ((-.295743, -.640106, -.709084), (-.378534, -.602997, .702216),
            (.877068, -.476087, .063970))
    pivot = (11.10966, -12.19067, -14.57630)

    def local(p):
        return [sum(a*b for a, b in zip(axis, p, strict=True)) for axis in axes]

    def rotate(p):
        p = list(p)
        for i in (2, 1, 0):  # Java ItemTransform uses Rx Ry Rz
            a = math.radians(display["rotation"][i])
            c, s = math.cos(a), math.sin(a)
            j, k = (i+1)%3, (i+2)%3
            p[j], p[k] = c*p[j]-s*p[k], s*p[j]+c*p[k]
        return p

    # ItemInHandRenderer.applyItemArmTransform at rest, in sixteenths.
    anchor = (.56*16, -.52*16, -.72*16)
    delta = rotate([a*b for a, b in zip(origin, display["scale"], strict=True)])
    position = local([a+t+d-b for a, t, d, b in
                      zip(anchor, display["translation"], delta, pivot, strict=True)])
    # Sprites have their front on +Z. A cube has named faces with
    # independent UVs, so preserve north/south and reverse east/west.
    sign = -1 if cube else 1
    x, y, z = [local(rotate(axis)) for axis in ((sign, 0, 0), (0, 1, 0), (0, 0, -sign))]
    return [-math.degrees(math.atan2(y[2], z[2])),
            math.degrees(math.atan2(-x[2], math.hypot(x[0], x[1]))),
            -math.degrees(math.atan2(x[1], x[0]))], position


def grip(world, view, shift=(0, -.25, 0), hand=(0, -.5, 0)):
    # Both translations are in model pixels from the slot pivot. Only
    # the camera-side pose accounts for the stock empty-hand rotation.
    return {"world": (world, shift), "view": (view, hand)}


HELD_POSES = {
    "sword": grip([155, 65, 0], [50, -5, 115]),
    "bokken": grip([155, 65, 0], [50, -5, 115]),
    "dagger": grip([145, 60, 0], [60, -10, 115], hand=(0, .25, 0)),
    "greatsword": grip([180, 90, -52], [-100, 65, 70], (0, -1, 0), (0, -.25, 0)),
    "longsword": grip([155, 65, 0], [50, -5, 115], (0, -1, 0)),
    "tachi": grip([0, 90, 10], [-100, 65, 70], (0, -1, 0)),
    "uchigatana": grip([0, 90, 10], [-100, 65, 70]),
    "spear": grip([0, 90, 5], [-85, 50, 70], (0, -1, 0), (0, .25, 0)),
    "glove": grip([0, 0, 0], [0, 0, 0], (0, -.5, 0), (0, 0, 0)),
}

# Source sprite width and grip center measured from its lower left.
# One model per silhouette. Textures remain in the owning pack.
HANDLES = {
    "glove": (16, 0, 0), "sword": (16, 3.5, 3.5), "greatsword": (32, 7, 7),
    "tachi": (32, 6, 6), "spear": (32, 12, 12),
    "longsword": (32, 6.5, 6.5), "dagger": (16, 4, 4),
    "uchigatana": (32, 4.5, 4.5), "bokken": (32, 4.5, 4.5)
}
# Grip centres in the 21.17.3.1 sprites, measured from the lower left.
NEO_HANDLES = dict(HANDLES, greatsword=(32, 7, 7), longsword=(24, 5, 5),
                   tachi=(30, 4.5, 4.5), spear=(40, 18.5, 18.5), uchigatana=(32, 3.5, 3.5))
# Tool_R's global bind is a rotation about X. The animation exporter
# supplies skin matrices (animated model times inverse bind), so the
# mesh needs that bind exactly once before the Java item transform.
TOOL_BIND = -5.2738879894829935


def java_grip(display, handle, *, bind=TOOL_BIND, forward=16*.13):
    rx, ry, rz = display["rotation"]
    tx, ty, tz = display["translation"]
    sx, sy, _ = display["scale"]
    if ry != -90 or sx != sy:
        raise ValueError("Unsupported handheld model transform")
    width, u, v = handle
    # RenderItemBase translates by -0.13 blocks then rotates -90 on X.
    # The two pinned handheld profiles use Ry(-90), so the model's
    # final Z rotation becomes an X rotation in the tool frame.
    theta = bind - 90 + rx - rz
    if not -180 < theta < 0:
        raise ValueError("Unexpected handheld rotation branch")
    a = math.radians(theta)
    b = math.radians(bind)
    # solid_blade starts at the measured handle. Java rotates about
    # sprite centre. Transform the difference before rotating the bone.
    dx = (u/width-.5)*16*sx
    dy = (v/width-.5)*16*sy
    h = forward+ty
    y = math.cos(b)*tz+math.sin(b)*h - math.sin(a)*dx+math.cos(a)*dy
    z = math.sin(b)*tz-math.cos(b)*h + math.cos(a)*dx+math.sin(a)*dy
    # Convert to the same mirrored X basis and Bedrock Euler signs as
    # the parent animation. Reverse depth to keep the basis right-handed.
    return [90, round(-90-theta, 6), -90], (-tx, round(y, 6), round(z, 6))


# The handheld item profile is also used by the vanilla tool models.
HANDHELD = dict(rotation=[0, -90, 55], translation=[0, 4, .5], scale=[.85]*3)


def held_poses(jar):
    if jar is None:
        return HELD_POSES
    poses = dict(HELD_POSES)
    poses["sword"] = dict(poses["sword"], world=java_grip(HANDHELD, HANDLES["sword"]))
    with zipfile.ZipFile(jar) as source:
        skin = json.loads(source.read("assets/minecraft/item_skins/trident.json"))
        tool = skin["transforms"]["mainhand"]["Tool_R"]
        if (tool["rotation"] != [-90, 0, 0] or tool["translation"] != [0, 0, -.5]
                or tool["scale"] != [1, 1, 1] or skin["trail"]["end_pos"][2] != -1.25):
            raise ValueError("Review the trident wrist and reach")
        # Centre the shaft half a block ahead of the grip. Its long
        # axis follows Tool_R, including the calibrated rest pitch.
        poses["trident"] = grip([90-TOOL_BIND, 0, 0], [80, 0, 0], (0, 0, 0))
        handles = NEO_HANDLES if "data/epicfight/recipe/iron_dagger.json" in source.namelist() else HANDLES
        for family in handles:
            if family == "sword":
                continue
            model = json.loads(source.read("assets/epicfight/models/item/"+family+".json"))
            display = model.get("base", model)["display"]["thirdperson_righthand"]
            wrist = centred_transform(display) if family == "glove" else java_grip(display, handles[family])
            poses[family] = dict(poses[family], world=wrist)
    return poses


OWNER = "q.is_owner_identifier_any('minecraft:player')"
# Only owners whose combat clips supply both hand rotations can use
# the Java tool transform. Leave other mobs and player-only items alone.
MELEE_MOBS = ("zombie", "zombie_villager", "zombie_villager_v2", "husk", "drowned",
              "skeleton", "stray", "wither_skeleton", "piglin", "piglin_brute",
              "zombie_pigman", "zombified_piglin", "vindicator", "pillager", "vex")


def held_owner(item):
    from viewmodel import TOOLS
    tool = item.startswith("minecraft:") and item.endswith(tuple("_"+kind for kind in TOOLS))
    if item == "epicfight:glove" or not (tool or item.startswith("epicfight:") or item.endswith("_sword")):
        return OWNER
    # Bedrock keeps its own tool sprite and mining pose on players.
    owners = MELEE_MOBS if tool else ("player", *MELEE_MOBS)
    return "q.is_owner_identifier_any(" + ", ".join("'minecraft:"+name+"'" for name in owners) + ")"


HELD_ATTACHABLE = "(!c.is_first_person || !((c.owning_entity->v.ef_shield_wrist ?? 0) || (c.owning_entity->v.epicfight_rig ?? 0))) && !(c.owning_entity->v.ef_back ?? 0)"
BINDING = "q.item_slot_to_bone_name(c.item_slot)"
GLOVE_ATTACHABLE = "c.is_first_person && !((c.owning_entity->v.ef_shield_wrist ?? 0) || (c.owning_entity->v.ef_local ?? 0))"


def png_chunks(png):
    chunks = {}
    pos = 8
    while pos + 12 <= len(png):
        length = int.from_bytes(png[pos:pos+4], "big")
        kind = png[pos+4:pos+8]
        chunks[kind] = chunks.get(kind, b"") + png[pos+8:pos+8+length]
        pos += length + 12
    return chunks


def glove_icon(model, png):
    """Bake the Java GUI view of the six-faced glove for Bedrock's item atlas."""
    parts = png_chunks(png)
    rows = zlib.decompress(parts[b"IDAT"])
    if (parts[b"IHDR"] != bytes.fromhex("00000010000000100403000000") or
            len(rows) != 144 or any(rows[::9])):
        raise ValueError("Unknown glove palette encoding")
    cube, = model["elements"]
    display = model["display"]["gui"]
    if (cube["from"] != [6]*3 or cube["to"] != [10]*3 or cube["rotation"]["angle"] or
            len(set(display["scale"])) != 1 or "translation" in display):
        raise ValueError("Unexpected glove GUI model")
    width = 4 * display["scale"][0]
    rx, ry, rz = map(math.radians, display["rotation"])
    cx, cy, cz = map(math.cos, (rx, ry, rz))
    sx, sy, sz = map(math.sin, (rx, ry, rz))
    # Columns of ItemTransform's XYZ rotation in GUI space, Y up.
    axes = ((cy*cz, cx*sz+sx*sy*cz, sx*sz-cx*sy*cz),
            (-cy*sz, cx*cz-sx*sy*sz, sx*cz+cx*sy*sz),
            (sy, -sx*cy, cx*cy))
    # The two level lights after GlStateManager.setupGui3DDiffuseLighting.
    lights = ((-.933439, .262695, -.244300), (-.103571, .976607, .188446))
    size = 64
    stride = size*4+1
    pixels = bytearray(size*stride)
    # Java face U,V as signed indices into the three local model axes.
    faces = (("east", 1, -3, -2), ("west", -1, 3, -2), ("up", 2, 1, 3),
             ("down", -2, 1, -3), ("south", 3, 1, -2), ("north", -3, -1, -2))
    def axis(i):
        return tuple(math.copysign(1, i)*d for d in axes[abs(i)-1])

    for face, n, u, v in faces:
        normal = axis(n)
        if normal[2] <= 0:
            continue
        light = sum(max(0., sum(a*b for a,b in zip(normal, lamp))) for lamp in lights)
        shade = min(1., .4 + .6*light)
        u0, v0, u1, v1 = cube["faces"][face]["uv"]
        ux, uy, _ = axis(u)
        vx, vy, _ = axis(v)
        det = ux*vy - uy*vx
        for row in range(size):
            y = (.5-(row+.5)/size)*16/width - normal[1]*.5
            for col in range(size):
                x = ((col+.5)/size-.5)*16/width - normal[0]*.5
                s, t = (x*vy-y*vx)/det+.5, (y*ux-x*uy)/det+.5
                if not (0 <= s < 1 and 0 <= t < 1):
                    continue
                i, j = int(u0+(u1-u0)*s), int(v0+(v1-v0)*t)
                pair = rows[j*9+1+i//2]
                index = pair & 15 if i%2 else pair >> 4
                rgb = parts[b"PLTE"][3*index:3*index+3]
                start = row*stride+1+col*4
                pixels[start:start+4] = bytes([*(round(c*shade) for c in rgb), 255])

    def chunk(tag, data):
        return len(data).to_bytes(4, "big")+tag+data+zlib.crc32(tag+data).to_bytes(4, "big")

    header = size.to_bytes(4, "big")*2 + bytes([8, 6, 0, 0, 0])
    return (png[:8]+chunk(b"IHDR", header)+chunk(b"IDAT", zlib.compress(pixels))
            +chunk(b"IEND", b""))


def silhouette(png, pixels):
    """Read pinned sprite encodings without resampling the texture."""
    chunks = png_chunks(png)
    header = chunks[b"IHDR"]
    bits = header[8]
    if header == pixels.to_bytes(4, "big") * 2 + bytes([8, 6, 0, 0, 0]):
        # Java bows also use unfiltered RGBA rows. Sub deltas restart each row.
        rows = zlib.decompress(chunks[b"IDAT"])
        stride = 1 + 4*pixels
        if len(rows) != pixels*stride or not set(rows[::stride]) <= {0, 1}:
            raise ValueError("Unexpected RGBA weapon filter")
        cells = set()
        for v in range(pixels):
            opacity = 0
            for u in range(pixels):
                value = rows[v*stride + 4*(u+1)]
                opacity = (opacity+value) % 256 if rows[v*stride] else value
                if opacity:
                    cells.add((u, v))
        if not cells:
            raise ValueError("Empty weapon texture")
        return cells
    if (header[:8] != pixels.to_bytes(4, "big") * 2 or bits not in (4, 8)
            or header[9:] != bytes([3, 0, 0, 0])):
        raise ValueError("Unexpected held texture format")
    alpha = chunks[b"tRNS"].ljust(256, b"\xff")
    rows = zlib.decompress(chunks[b"IDAT"])
    stride = 1 + pixels * bits // 8
    if len(rows) != pixels * stride or any(rows[::stride]):
        raise ValueError("Unexpected texture filter")
    cells = set()
    for v in range(pixels):
        for u in range(pixels):
            value = rows[v * stride + 1 + u * bits // 8]
            index = value if bits == 8 else (value & 15 if u % 2 else value >> 4)
            if alpha[index]:
                cells.add((u, v))
    if not cells:
        raise ValueError("Empty weapon texture")
    return cells


def solid_blade(family, scale, cells, handles=HANDLES):
    # One closed prism per contiguous column of opaque pixels. The front,
    # back and both edges sample the same column. Cap each end with its
    # adjacent pixel. Vanilla textures come from the active pack, so keep
    # each pixel independent and let alpha testing determine their shape.
    pixels, x, y = handles[family]
    unit = 16 * scale[0] / pixels
    depth = scale[2]
    cubes = []
    for u in range(pixels):
        v = 0
        while v < pixels:
            start = v
            v += 1
            if cells is not None:
                if (u, start) not in cells:
                    continue
                while (u, v) in cells:
                    v += 1
            count = v-start
            uv = {side: {"uv": [u, start], "uv_size": [1, count]}
                  for side in ("north", "south", "east", "west")}
            uv["up"] = {"uv": [u, start], "uv_size": [1, 1]}
            uv["down"] = {"uv": [u, v-1], "uv_size": [1, 1]}
            cubes.append({"origin": [(u-x)*unit, 24+(pixels-v-y)*unit, -depth/2],
                          "size": [unit, count*unit, depth], "uv": uv})
    return cubes


def centred_transform(display):
    # RenderKatana uses the opposite tool joint and the third-person
    # RIGHT item transform for both passes. The sheath is centred on the
    # sprite, so only the display translation needs a pivot correction.
    rx, ry, rz = map(math.radians, display["rotation"])
    rx += math.radians(TOOL_BIND-90)
    tx, ty, tz = display["translation"]
    h = 16*.13+ty
    b = math.radians(TOOL_BIND)
    shift = (-tx, math.cos(b)*tz+math.sin(b)*h, math.sin(b)*tz-math.cos(b)*h)
    # Decompose mirrorX * Rx * Ry * Rz * mirrorZ in Bedrock bone order.
    cx, cy, cz = map(math.cos, (rx, ry, rz))
    sx, sy, sz = map(math.sin, (rx, ry, rz))
    x = math.atan2(sx*cz+cx*sy*sz, -cx*cy)
    y = math.asin(cx*sy*cz-sx*sz)
    z = math.atan2(cx*sz+sx*sy*cz, -cy*cz)
    return [-math.degrees(x), math.degrees(y), -math.degrees(z)], shift


def sheath_mesh(jar, left):
    name = "uchigatana_sheath"
    with zipfile.ZipFile(jar) as source:
        model = json.loads(source.read("assets/epicfight/models/item/"+name+".json"))
        tex = source.read("assets/epicfight/textures/item/"+name+".png")
    display = model["display"]["thirdperson_righthand"]
    angles, shift = centred_transform(display)
    pivot = [a+b for a, b in zip(left, shift)]
    cubes = solid_blade(name, display["scale"], silhouette(tex, 32), {name: (32,16,16)})
    for cube in cubes:
        cube["origin"] = [a+b-c for a,b,c in zip(cube["origin"], pivot, (0,24,0))]
        for face in cube["uv"].values():
            for key in ("uv", "uv_size"):
                face[key] = [v*2 for v in face[key]]
    return {"name": "efSheath", "parent": "leftItem", "pivot": pivot,
            "rotation": angles, "cubes": cubes}


def trident_model():
    # Original closed sections, in sixteenths of a block from the
    # wrist. Read the active pack's trident atlas at render time.
    def part(x, y, width, height, depth, uv, sample):
        faces = {face: {"uv": list(uv), "uv_size": list(sample)}
                 for face in ("north", "south", "west", "east", "up", "down")}
        return {"origin": [x-width/2, 24+y, -depth/2], "size": [width, height, depth], "uv": faces}

    # End the shaft at the collar. Extending it through the crosspiece
    # puts both broad faces on the same plane and flickers during thrusts.
    shaft = part(0, -9, 1, 22, 1, (1, 3), (1, 22))
    collar = part(0, 13, 2, 1, 1.5, (5, 1), (2, 1))
    cross = part(0, 14, 5, 1, 1, (5, 1), (5, 1))
    teeth = [part(x, 15, 1, 5 if x == 0 else 4, 1, (5, 4), (1, 4))
             for x in (-2, 0, 2)]
    return {"description": {"identifier": "geometry.epicfight.trident",
                            "texture_width": 32, "texture_height": 32,
                            "visible_bounds_width": 5, "visible_bounds_height": 5,
                            "visible_bounds_offset": [0, 1.5, 0]},
            "bones": [{"name": "epicfight_grip", "binding": BINDING,
                       "pivot": [0, 24, 0], "cubes": [shaft, collar, cross, *teeth]}]}


def held_models(archive, items, jar, handles, jointed=False):
    models = []
    scales = {"sword": HANDHELD["scale"]}
    masks = {}
    with zipfile.ZipFile(jar) as source:
        glove = json.loads(source.read("assets/epicfight/models/item/glove.json"))["elements"][0]
        for family in handles.keys() - scales.keys():
            obj = json.loads(source.read("assets/epicfight/models/item/"+family+".json"))
            scales[family] = obj.get("base", obj)["display"]["thirdperson_righthand"]["scale"]
        for key in items:
            family = key.split("_")[-1]
            if family == "glove":
                continue
            png = source.read("assets/epicfight/textures/item/"+key+".png")
            cells = silhouette(png, handles[family][0])
            if masks.setdefault(family, cells) != cells:
                # Keep a boundary wherever any tier has a transparent pixel.
                masks[family] = None
    for family, (pixels, x, y) in handles.items():
        scale = scales[family]
        if scale[0] != scale[1] or min(scale) <= 0:
            raise ValueError("Unexpected weapon proportions for "+family)
        if family == "glove":
            faces = {}
            for side, face in glove["faces"].items():
                u, v, u1, v1 = face["uv"]
                faces[side] = {"uv": [u, v], "uv_size": [u1-u, v1-v]}
            half = 2 * scale[0]
            columns = [{"origin": [-half, 24-half, -half], "size": [2*half]*3, "uv": faces}]
        else:
            columns = solid_blade(family, scale, masks.get(family), handles)
        models.append({"description": {"identifier": "geometry.epicfight."+family,
                       "texture_width": pixels, "texture_height": pixels,
                       "visible_bounds_width": 5, "visible_bounds_height": 5,
                       "visible_bounds_offset": [0, 1.5, 0]},
                       "bones": [{"name": "epicfight_grip", "pivot": [0, 24, 0],
                                  "binding": BINDING, "cubes": columns}]})
    if jointed:
        models.append(trident_model())
    archive.writestr(RP+"models/entity/epicfight.held.geo.json",
                     encode({"format_version": "1.16.0", "minecraft:geometry": models}))

    def attach(key, identifier, texture, family):
        desc = {"identifier": identifier, "item": {identifier: held_owner(identifier)},
                "materials": {"default": "entity_alphatest", "enchanted": "entity_alphatest_glint"},
                "textures": {"default": "textures/items/"+texture,
                             "enchanted": "textures/misc/enchanted_item_glint"},
                "geometry": {"default": "geometry.epicfight."+family},
                "render_controllers": ["controller.render.item_default"]}
        if jointed:
            visible = GLOVE_ATTACHABLE if family == "glove" else HELD_ATTACHABLE
            desc["render_controllers"] = [{"controller.render.item_default": visible}]
        desc["animations"] = {view: "animation.epicfight.held."+family+"."+view
                              for view in ("world", "view")}
        if jointed and family == "glove":
            desc["animations"] = {"build_view": "animation.epicfight.held.glove.build_view"}
            desc["scripts"] = {"animate": [{"build_view": "c.is_first_person"}]}
        elif jointed:
            # The HUD can evaluate the owner between its world and attachment
            # passes. Only the attachment's own UI context selects UI sizing.
            combat = "(!q.is_in_ui && (c.owning_entity->v.ef_equipment ?? 0))"
            if held_owner(identifier) != OWNER:
                combat = f"(!{OWNER} || {combat})"
            rules = []
            for view, camera in (("view", "c.is_first_person"), ("world", "!c.is_first_person")):
                desc["animations"]["build_"+view] = f"animation.epicfight.held.{family}.build_{view}"
                rules.extend([{view: f"{camera} && {combat}"}, {"build_"+view: f"{camera} && !{combat}"}])
            desc["scripts"] = {"animate": rules}
        else:
            desc["scripts"] = {"animate": [{"view": "c.is_first_person"}, {"world": "!c.is_first_person"}]}
        archive.writestr(RP+"attachables/epicfight."+key+".json",
                         encode({"format_version": "1.10.0", "minecraft:attachable": {"description": desc}}))

    for key in items:
        attach(key, "epicfight:"+key, "epicfight/"+key, key.split("_")[-1])
    from viewmodel import vanilla_items
    # Mobs hold every tier through the animated Java wrist. On players,
    # Bedrock owns the tool sprite and mining pose in build mode, and
    # the combat camera already carries its own mesh.
    for key, texture in vanilla_items(TIERS, True):
        attach(key, "minecraft:"+key, texture, "sword")
    if jointed:
        archive.writestr(RP+"attachables/shield.entity.json",
                         encode({"format_version": "1.10.0", "minecraft:attachable": {
                             "description": shield_attachment()}}))
        archive.writestr(RP+"attachables/epicfight.mob_trident.json",
                         encode({"format_version": "1.10.0", "minecraft:attachable": {
                             "description": mob_trident_attachment()}}))
        archive.writestr(RP+"attachables/epicfight.trident.json",
                         encode({"format_version": "1.10.0", "minecraft:attachable": {
                             "description": trident_attachment()}}))
    return models


def trident_attachment():
    # Bind the stock pole and all five states to Bedrock's own controller.
    # Both local combat cameras already draw a wrist mesh.
    states = ("first_person", "first_person_raise", "first_person_riptide",
              "third_person", "third_person_raise")
    animations = {"wield_"+state: "animation.trident.wield_"+state for state in states}
    animations["wield"] = "controller.animation.trident.wield"
    return {"identifier": "minecraft:trident", "item": {"minecraft:trident": OWNER},
            "materials": {"default": "entity_alphatest", "enchanted": "entity_alphatest_glint"},
            "textures": {"default": "textures/entity/trident",
                         "enchanted": "textures/misc/enchanted_item_glint"},
            "geometry": {"default": "geometry.trident"},
            "animations": animations, "scripts": {"animate": ["wield"]},
            "render_controllers": [{"controller.render.item_default":
                                    "c.is_first_person ? !((c.owning_entity->v.ef_shield_wrist ?? 0) || (c.owning_entity->v.epicfight_rig ?? 0)) : "
                                    "(q.is_in_ui || !(c.owning_entity->v.ef_equipment ?? 0))"}]}


def mob_trident_attachment():
    # A drowned carries the same half-block forward shaft as a player.
    owners = ", ".join("'minecraft:"+name+"'" for name in MELEE_MOBS)
    return {"identifier": "epicfight:mob_trident",
            "item": {"minecraft:trident": f"q.is_owner_identifier_any({owners})"},
            "materials": {"default": "entity_alphatest", "enchanted": "entity_alphatest_glint"},
            "textures": {"default": "textures/entity/trident",
                         "enchanted": "textures/misc/enchanted_item_glint"},
            "geometry": {"default": "geometry.epicfight.trident"},
            "animations": {"world": "animation.epicfight.held.trident.world"},
            "scripts": {"animate": ["world"]},
            "render_controllers": ["controller.render.item_default"]}


def shield_mesh(jar, right, left):
    # RenderShield uses the third-person item transform at the animated
    # tool even in first person. Centre the plate after the half-block
    # model translation and reflect the display transform for Tool_L.
    with zipfile.ZipFile(jar) as source:
        skin = json.loads(source.read("assets/minecraft/item_skins/shield.json"))
    for hand, side, tool, wrist, sign in (("mainhand", "right", "Tool_R", right, 1),
                                          ("offhand", "left", "Tool_L", left, -1)):
        transform = skin["transforms"][hand][tool]
        if transform["rotation"] != [-90, 0, 0] or transform["scale"] != [1, 1, 1]:
            raise ValueError("Unsupported shield joint")
        x, y, z = transform["translation"]
        angles, shift = centred_transform({"rotation": [0, sign*90, 0],
                                           "translation": [sign*2-16*x, -2-16*z-2.08, 4+16*y]})
        pivot = [a+b for a,b in zip(wrist, shift)]
        def box(offset, size, u):
            return {"origin": [a+b for a,b in zip(pivot, offset)], "size": size, "uv": [u, 0]}
        yield {"name": "efShield_"+hand, "parent": side+"Item", "pivot": pivot,
               "rotation": angles, "cubes": [box((-6,-11,-2), [12,22,1], 0),
                                             box((-1,-3,-1), [2,6,6], 26)]}


def shield_attachment():
    # The blocking pass can report a different camera context from the
    # normal hand pass. Use the actual player camera for both decisions.
    stock = "!(c.owning_entity->v.ef_shield_wrist ?? 0) && (!c.is_first_person || !(c.owning_entity->v.epicfight_rig ?? 0))"
    animations = {"wield": "controller.animation.shield.wield"}
    initial = []
    for hand, pos, rot in (("main_hand", (5.3,26,.4), (91,65,-43)),
                           ("off_hand", (-13.5,-5.8,5.1), (1,176,-2.5))):
        for suffix, values in (("pos", pos), ("rot", rot)):
            initial.extend(f"v.{hand}_first_person_{suffix}_{axis} = {value};"
                           for axis, value in zip("xyz", values))
        name = "wield_"+hand+"_first_person"
        animations[name] = "animation.shield."+name
        animations[name+"_block"] = "animation.shield."+name+"_blocking"
    initial.append("v.off_hand_first_person_with_bow_pos_z = -25;")
    animations.update(wield_first_person_block="animation.shield.wield_first_person_blocking",
                      wield_third_person="animation.shield.wield_third_person")
    off = "q.is_item_name_any('slot.weapon.offhand',0,'minecraft:shield')"
    return {"identifier": "minecraft:shield", "item": {"minecraft:shield": OWNER},
            "geometry": {"default": "geometry.shield"}, "animations": animations,
            "materials": {"default": "entity_alphatest", "enchanted": "entity_alphatest_glint"},
            "textures": {"default": "textures/entity/shield", "enchanted": "textures/misc/enchanted_item_glint"},
            "scripts": {"initialize": initial, "animate": [{"wield": stock}], "pre_animation": [
                f"v.is_blocking_off_hand = q.blocking && {off};",
                f"v.is_blocking_main_hand = q.blocking && !{off};",
                "v.is_using_bow = q.get_equipped_item_name == 'bow' && q.main_hand_item_use_duration > 0;"]},
            "render_controllers": [{"controller.render.item_default": stock}]}
