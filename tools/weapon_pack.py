"""Build Bedrock items from the authorized Forge 20.15.2 reference."""
import json
import zipfile

RP = "resource_packs/EpicFight/"
BP = "behavior_packs/EpicFight/"
BP_ID = "c30a2816-b583-4159-974c-88fe88904adb"
VERSION = [0, 1, 11]
TIERS = {"wooden": (0, 59), "golden": (0, 32), "stone": (1, 131),
         "iron": (2, 250), "diamond": (3, 1561), "netherite": (4, 2031)}
DAMAGE = {"greatsword": 11, "longsword": 4, "tachi": 4, "spear": 3, "dagger": 1}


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
    for side, default in (("right", right), ("left", left)):
        for part in ["Arm", "Sleeve"]:
            parts.append({side + part: f"({default}) || ({visible})"})
    return {"format_version": "1.10.0", "render_controllers": {
        "controller.render.player.first_person": {"geometry": "Geometry.default",
        "materials": [{"*": "Material.default"}], "textures": ["Texture.default"],
        "part_visibility": parts}}}


def add_weapons(jar, archive, icon, rp_id):
    items = {tier+"_"+family: (base+bonus, durability)
             for tier, (bonus, durability) in TIERS.items() for family, base in DAMAGE.items()}
    items.update(uchigatana=(6, 1625), glove=(2, 255), bokken=(3, 59))
    atlas = {}
    lang = []
    recipe_count = 0
    with zipfile.ZipFile(jar) as source:
        names = json.loads(source.read("assets/epicfight/lang/en_us.json"))
        for key, (damage, durability) in items.items():
            identifier = "epicfight:" + key
            texture = "textures/items/epicfight/" + key
            png = source.read("assets/epicfight/textures/item/" + key + ".png")
            if not png.startswith(b"\x89PNG"):
                raise ValueError(key)
            archive.writestr(RP + texture + ".png", png)
            atlas["epicfight_"+key] = {"textures": texture}
            lang.append(f"item.{identifier}.name=" + names["item.epicfight."+key])
            components = {"minecraft:icon": {"textures": {"default": "epicfight_"+key}},
                          "minecraft:display_name": {"value": f"item.{identifier}.name"},
                          "minecraft:max_stack_size": 1, "minecraft:hand_equipped": True,
                          "minecraft:damage": damage,
                          "minecraft:durability": {"max_durability": durability},
                          "minecraft:tags": {"tags": ["epicfight:weapon"]}}
            if key.endswith("_dagger"):
                components["minecraft:allow_off_hand"] = True
            item = {"format_version": "1.21.90", "minecraft:item": {
                "description": {"identifier": identifier, "menu_category": {"category": "equipment"}},
                "components": components}}
            archive.writestr(BP+"items/"+key+".json", encode(item))
            path = "data/epicfight/recipes/" + key + ".json"
            if path not in source.namelist():
                continue
            raw = json.loads(source.read(path))
            recipe = {"description": {"identifier": identifier}, "result": raw["result"]}
            if raw["type"] == "minecraft:crafting_shaped":
                recipe.update(tags=["crafting_table"], pattern=raw["pattern"], key=raw["key"])
                for entry in recipe["key"].values():
                    if entry.get("tag") == "minecraft:stone_tool_materials":
                        entry.clear()
                        entry["item"] = "minecraft:cobblestone"
                unlock = next((v for v in recipe["key"].values() if "item" in v and
                               v["item"] != "minecraft:stick"), None)
                # Bedrock takes a single object for context unlocks and
                # an array for ingredient unlocks.
                recipe["unlock"] = [unlock] if unlock else {"context": "AlwaysUnlocked"}
                kind = "minecraft:recipe_shaped"
            elif raw["type"] == "minecraft:smithing_transform":
                recipe.update(tags=["smithing_table"], base=raw["base"], template=raw["template"],
                              addition=raw["addition"])
                kind = "minecraft:recipe_smithing_transform"
            else:
                raise ValueError(path)
            archive.writestr(BP+"recipes/"+key+".json", encode({"format_version": "1.21.90", kind: recipe}))
            recipe_count += 1
    if (len(items), recipe_count) != (33, 31):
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
    archive.writestr(RP+"render_controllers/epicfight.arms.json", encode(first_person()))

def grip_animations(jar):
    # Convert Java display transforms relative to the standard handheld grip.
    # Bedrock uses model pixels at the item bone. The flat item has different
    # local axes from Java's generated model, so inherit the actor's facing.
    result = {}
    with zipfile.ZipFile(jar) as source:
        for name in (*DAMAGE, "bokken", "glove", "uchigatana"):
            obj = json.loads(source.read("assets/epicfight/models/item/"+name+".json"))
            display = obj.get("base", obj)["display"]
            world = display["thirdperson_righthand"]
            # Bedrock already centers a handheld sprite on rightitem. Keep
            # its pivot fixed and preserve aspect ratio, including thickness.
            factor = min(1.35, max(.8, world["scale"][0] / 1.25))
            if name in ("dagger", "glove"):
                factor = world["scale"][0]
            size = f"v.is_first_person ? 1.0 : {factor:.5f}"
            result["animation.epicfight.grip."+name] = {
                "loop":True,"animation_length":1,"bones":{"rightitem":{"scale":[size]*3}}}
    result["animation.epicfight.grip.reset"] = {"animation_length":.05,
        "bones":{"rightitem":{"scale":[1,1,1]}}}
    return result
