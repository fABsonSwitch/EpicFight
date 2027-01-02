"""Check animation ownership without private assets or game installations."""
import io
import math
import json
import unittest
import zipfile
import zlib

from package_client import PACK, target_effect, arm_motion, check_player_scope, mix_stance, stance_sides
from player_rig import geometry, controllers, link_view
from weapon_pack import grip_animations, first_person, solid_blade, HANDLES, HELD_POSES, NEO_HANDLES, silhouette


class PackScope(unittest.TestCase):
    def test_contact_clock(self):
        from package_client import CONTACT_CLOCKS, align_contact_clock
        self.assertEqual(CONTACT_CLOCKS, {
            "animation.epicfight.combat."+weapon+"_auto1"
            for weapon in ("greatsword", "longsword", "tachi")
        } | {"animation.epicfight.skill.sharp_stab"})
        clip = {"anim_time_update": "q.anim_time + q.delta_time * (v.epicfight_speed ?? 1.0)"}
        align_contact_clock(clip)
        self.assertEqual(clip["anim_time_update"],
                         "q.anim_time + (q.delta_time + (q.anim_time == 0.0 ? 0.05 : 0.0)) * (v.epicfight_speed ?? 1.0)")
        with self.assertRaises(ValueError):
            align_contact_clock(clip)
        with self.assertRaises(ValueError):
            align_contact_clock({"anim_time_update": "q.anim_time + q.delta_time"})

    def test_launcher_dependencies(self):
        import tomllib
        from package_client import ROOT
        package = tomllib.loads((ROOT / "lip.toml").read_text(encoding="utf-8"))
        targets = [v for v in package["variants"][""]
                   if v["side"] == "client" and v["platform"] == "win-x64"]
        self.assertEqual(len(targets), 1)
        deps = targets[0]["deps"]
        self.assertEqual(deps["github.com/AFAlimru/ModMenuBE"], "0.3.0")
        self.assertEqual(deps["github.com/LiteLDev/LeviLamina"], "26.60.14")

    def test_player_armor(self):
        from armor_rig import armor_assets, ACTIVE, BUILD, BUILD_CONTROL, CONTROL, CHEST_CONTROL, PIVOT, SLEEVE_CONTROL, VIEW
        self.assertEqual(ACTIVE, "(!c.is_first_person && !q.is_in_ui && c.owning_entity->v.ef_equipment)")
        assets = armor_assets()
        armor = assets["models/entity/epicfight.armor.geo.json"]["minecraft:geometry"]
        self.assertEqual(len(assets), 68)
        variants = set()
        for path, data in assets.items():
            if not path.startswith("attachables/") or not path.endswith(".player.json"):
                continue
            desc = data["minecraft:attachable"]["description"]
            chest = path.endswith("_chestplate.player.json")
            stock = f"!({ACTIVE} || {BUILD} || {VIEW})" if chest else f"!({ACTIVE} || {BUILD})"
            expected = [{"controller.render.armor.player": stock}, {BUILD_CONTROL: BUILD}, {CHEST_CONTROL if chest else CONTROL: ACTIVE}]
            if chest:
                expected.append({SLEEVE_CONTROL: VIEW})
            self.assertEqual(desc["render_controllers"], expected)
            self.assertEqual(desc["scripts"]["animate"], [{"offset": stock}])
            if path.endswith("_leggings.player.json"):
                variants.add(path.split("/")[1].split("_")[0])
                suffix = ".chainmail" if "chainmail" in path else ""
                self.assertEqual(desc["geometry"]["combat"], "geometry.epicfight.armor.leggings"+suffix)
        self.assertEqual(variants, {"leather","chainmail","copper","iron","golden","diamond","netherite"})
        for slim in (False, True):
            pivots = {b["name"]: b["pivot"] for b in geometry(slim)["minecraft:geometry"][0]["bones"]}
            for model in armor:
                if model["description"]["identifier"].startswith("geometry.epicfight.mob_armor."):
                    continue
                pieces = {b["name"].removeprefix("ef_"): b for b in model["bones"]}
                for name, piece in pieces.items():
                    self.assertEqual(piece["binding"], "'"+name.lower()+"'")
                self.assertTrue(pieces.keys() <= pivots.keys())
                if model["description"]["identifier"].startswith("geometry.epicfight.build."):
                    self.assertFalse(any("Shin" in name or "Knee" in name for name in pieces))
                elif model["description"]["identifier"].endswith((".boots", ".leggings", ".leggings.chainmail")):
                    for side in ("right", "left"):
                        thigh, shin, knee = [pieces[side+k] for k in ("Leg", "Shin", "Knee")]
                        self.assertEqual(knee["pivot"], PIVOT)
                        top = thigh["cubes"][0]
                        bottom = shin["cubes"][0]
                        # The two cut faces cover the joint by equal amounts.
                        lip = bottom["origin"][1]+bottom["size"][1]-24
                        self.assertTrue(.02 < lip < .09)
                        self.assertAlmostEqual(top["origin"][1]-24+pivots[side+"Leg"][1]+lip,
                                               pivots[side+"Shin"][1])
                        self.assertEqual(top["uv"]["north"]["uv"][1]+6, bottom["uv"]["north"]["uv"][1])

    def test_build_armor_seams(self):
        from armor_rig import build_plate
        def depths(slot):
            return {b["name"]: b["cubes"][0]["inflate"] for b in build_plate(slot)["bones"]}
        chest = depths("chestplate")
        for side in ("left", "right"):
            self.assertGreater(chest["ef_"+side+"Arm"], chest["ef_body"])
        for slot in ("leggings", "boots"):
            legs = depths(slot)
            self.assertGreater(legs["ef_leftLeg"], legs["ef_rightLeg"])
        self.assertLess(depths("leggings")["ef_leftLeg"], depths("boots")["ef_rightLeg"])

    def test_build_armor(self):
        from armor_rig import armor_assets, BUILD_CONTROL, BUILD, PIVOT
        assets = armor_assets()
        models = {m["description"]["identifier"]: m for m in
                  assets["models/entity/epicfight.armor.geo.json"]["minecraft:geometry"]}
        # Check all player definitions against the unsegmented vanilla joints.
        count = 0
        for path, data in assets.items():
            if not path.startswith("attachables/") or not path.endswith(".player.json"):
                continue
            count += 1
            desc = data["minecraft:attachable"]["description"]
            self.assertIn({BUILD_CONTROL: BUILD}, desc["render_controllers"])
            self.assertIn(BUILD, desc["scripts"]["animate"][0]["offset"])
            model = models[desc["geometry"]["build"]]
            for bone in model["bones"]:
                self.assertEqual(bone["pivot"], PIVOT)
                self.assertIn(bone["binding"].strip("'"), ("head","hat","body","leftarm","rightarm","leftleg","rightleg"))
                box, = bone["cubes"]
                if bone["name"].endswith("Arm"):
                    self.assertEqual(box["origin"][1], 14)
                if bone["name"].endswith("Leg"):
                    self.assertEqual(box["origin"][1], 12)
        self.assertEqual(count,29)

    def test_armor_finishes(self):
        from armor_rig import armor_assets, CONTROL, CHEST_CONTROL, SLEEVE_CONTROL, BUILD_CONTROL
        assets = armor_assets()
        controllers = assets["render_controllers/epicfight.armor.json"]["render_controllers"]
        for name in (CONTROL, CHEST_CONTROL, SLEEVE_CONTROL, BUILD_CONTROL):
            with self.subTest(controller=name):
                rule = controllers[name]
                self.assertEqual(rule["textures"], ["v.has_trim ? v.trim_path : Texture.default",
                                                   "Texture.enchanted"])
                self.assertEqual(rule["materials"], [{"*": "v.is_enchanted ? Material.enchanted : Material.default"}])
        for path, data in assets.items():
            if not path.startswith("attachables/") or not path.endswith(".player.json"):
                continue
            with self.subTest(path=path):
                desc = data["minecraft:attachable"]["description"]
                base = "armor_leather" if path.startswith("attachables/leather_") else "armor"
                self.assertEqual(desc["materials"], {"default": base, "enchanted": base+"_enchanted"})
                self.assertEqual(desc["textures"]["enchanted"], "textures/misc/enchanted_actor_glint")

    def test_chainmail_knee_checker(self):
        from armor_rig import armor_assets, plate, PIVOT
        assets = armor_assets()
        models = {m["description"]["identifier"]: m for m in
                  assets["models/entity/epicfight.armor.geo.json"]["minecraft:geometry"]}
        for slot in ("leggings", "boots"):
            self.assertEqual(models["geometry.epicfight.armor."+slot], plate(slot))
            item = assets[f"attachables/chainmail_{slot}.player.json"]["minecraft:attachable"]["description"]
            self.assertEqual(item["geometry"]["default"], "geometry.player.armor."+slot)
            if slot == "boots":
                self.assertEqual(item["geometry"]["combat"], "geometry.epicfight.armor.boots")
        mail = models["geometry.epicfight.armor.leggings.chainmail"]
        pieces = {b["name"]: b["cubes"] for b in mail["bones"]}
        pivots = {b["name"]: b["pivot"] for b in geometry()["minecraft:geometry"][0]["bones"]}
        for side in ("right", "left"):
            thigh, = pieces["ef_"+side+"Leg"]
            cap, = pieces["ef_"+side+"Knee"]
            self.assertEqual(set(cap["uv"]), {"north", "east", "west", "down"})
            # Sample all three bands where the moving insert overlays the thigh.
            # Adjacent rows of chain_2 alternate transparent and opaque texels.
            def row(cube, joint, direction, y):
                face = cube["uv"][direction]
                top = cube["origin"][1] - PIVOT[1] + pivots[side+joint][1] + cube["size"][1]
                return face["uv"][1] + (top-y) * face["uv_size"][1] / cube["size"][1]
            for direction in ("north", "east", "west"):
                for offset in (.2, .95, 1.05, 1.5, 2.1, 2.95):
                    y = pivots[side+"Knee"][1] + offset
                    self.assertAlmostEqual(row(thigh, "Leg", direction, y), row(cap, "Knee", direction, y))
            self.assertEqual(cap["uv"]["down"]["uv"][1], 25.48)

    def test_chainmail_elbow_checker(self):
        from armor_rig import armor_assets, plate
        assets = armor_assets()
        models = {m["description"]["identifier"]: m for m in
                  assets["models/entity/epicfight.armor.geo.json"]["minecraft:geometry"]}
        desc = assets["attachables/chainmail_chestplate.player.json"]["minecraft:attachable"]["description"]
        self.assertEqual(desc["geometry"]["default"], "geometry.player.armor.chestplate")
        for slim in (False, True):
            suffix = "_slim" if slim else ""
            normal = plate("chestplate", slim)
            identifier = normal["description"]["identifier"] + (".slim" if slim else "")
            self.assertEqual(models[identifier]["bones"], normal["bones"])
            pivots = {b["name"]: b["pivot"] for b in geometry(slim)["minecraft:geometry"][0]["bones"]}
            for view in ("combat", "sleeves"):
                model = models[desc["geometry"][view+suffix]]
                pieces = {b["name"]: b["cubes"] for b in model["bones"]}
                for side in ("right", "left"):
                    arm, = pieces["ef_"+side+"Arm"]
                    cap, = pieces["ef_"+side+"Elbow"]
                    self.assertAlmostEqual(arm["size"][0], 3.851 if slim else 4.851)
                    self.assertEqual(set(cap["uv"]), {"south", "east", "west"})
                    self.assertNotIn("down", arm["uv"])
                    # chain_1 alternates checker rows through 25. The open
                    # sleeve ends at row 26, behind the elbow as it bends.
                    for direction in cap["uv"]:
                        source = arm["uv"][direction]
                        self.assertEqual((source["uv"][1], source["uv_size"][1]), (20, 6))
                        face = cap["uv"][direction]
                        for t in (0., .25, .5, .75, 1.):
                            y = pivots[side+"Elbow"][1] + cap["origin"][1] + (1-t)*cap["size"][1]
                            top = pivots[side+"Arm"][1] + arm["origin"][1] + arm["size"][1]
                            self.assertAlmostEqual(face["uv"][1]+t*face["uv_size"][1],
                                                   20 + 6*(top-y)/arm["size"][1])

    def test_first_person_armor(self):
        from armor_rig import armor_assets, CONTROL, CHEST_CONTROL, SLEEVE_CONTROL, SLEEVES, VIEW
        self.assertEqual(VIEW, "(c.is_first_person && !q.is_in_ui && c.owning_entity->v.epicfight_rig)")
        for slim in (True, False):
            assets = armor_assets(slim)
            controllers = assets["render_controllers/epicfight.armor.json"]["render_controllers"]
            for key, alias in ((SLEEVE_CONTROL, "sleeves"), (CHEST_CONTROL, "combat")):
                expr = f"c.owning_entity->v.ef_narrow ? Geometry.{alias}_slim : Geometry.{alias}"
                self.assertEqual(controllers[key], dict(controllers[CONTROL], geometry=expr))
            models = assets["models/entity/epicfight.armor.geo.json"]["minecraft:geometry"]
            bones = {m["description"]["identifier"]: {b["name"]: b for b in m["bones"]} for m in models}
            expected = {f"ef_{side}{part}" for side in ("left", "right") for part in ("Arm", "Forearm", "Elbow")}
            for suffix, width in (("", 4.851), (".slim", 3.851)):
                chest = bones["geometry.epicfight.armor.chestplate"+suffix]
                self.assertEqual(bones[SLEEVES+suffix], {name: chest[name] for name in expected})
                self.assertAlmostEqual(bones[SLEEVES+suffix]["ef_leftArm"]["cubes"][0]["size"][0], width)
            plates = [a["minecraft:attachable"]["description"] for name, a in assets.items()
                      if name.endswith("_chestplate.player.json")]
            self.assertEqual(len(plates), 7)
            for plate in plates:
                variant = ".chainmail" if "chainmail" in plate["identifier"] else ""
                self.assertEqual(plate["geometry"]["sleeves"], SLEEVES+variant)
                self.assertEqual(plate["geometry"]["sleeves_slim"], SLEEVES+variant+".slim")
                chest = "geometry.epicfight.armor.chestplate"+variant
                self.assertEqual(plate["geometry"]["combat"], chest)
                self.assertEqual(plate["geometry"]["combat_slim"], chest+".slim")
                for suffix in ("", ".slim"):
                    self.assertEqual(bones[SLEEVES+variant+suffix], {k: bones[chest+suffix][k] for k in expected})
                mat = "armor_leather" if "leather" in plate["identifier"] else "armor"
                self.assertEqual(plate["materials"], {"default": mat, "enchanted": mat+"_enchanted"})

    def test_combat_armor_fit(self):
        from armor_rig import plate, PIVOT
        # Check in player bind space. Relative coordinates then remain
        # identical as the wearer crouches, rolls and moves the limbs.
        for slim in (False, True):
            skin = {b["name"]: b for b in geometry(slim)["minecraft:geometry"][0]["bones"]}

            def bounds(cube, shift=(0, 0, 0)):
                pad = cube.get("inflate", 0)
                return [(a+p-pad, a+p+b+pad) for a,b,p in zip(cube["origin"], cube["size"], shift)]

            shells = {}
            for slot in ("helmet", "chestplate", "leggings", "boots"):
                for piece in plate(slot, slim)["bones"]:
                    name = piece["name"][3:]
                    parent = skin[name]
                    shift = [a-b for a,b in zip(parent["pivot"], PIVOT)]
                    shell = bounds(piece["cubes"][0], shift)
                    shells[slot, name] = shell
                    if name.endswith("KneeFrontPants"):
                        self.assertEqual(piece["cubes"][0]["size"][2], 1)
                        self.assertLess(shell[0][0], bounds(parent["cubes"][0])[0][0])
                        self.assertLess(shell[1][0], bounds(parent["cubes"][0])[1][0])
                        self.assertAlmostEqual(shell[2][0], parent["pivot"][2])
                        self.assertTrue(all(face["uv"][1] < 32 for face in piece["cubes"][0]["uv"].values()))
                        continue
                    if name.endswith(("Knee", "Hip", "Elbow")):
                        continue
                    surface = bounds(parent["cubes"][0])
                    for axis in (0, 2):
                        self.assertAlmostEqual(sum(shell[axis]), sum(surface[axis]), msg=name)
                        self.assertLess(shell[axis][0], surface[axis][0])
                        self.assertGreater(shell[axis][1], surface[axis][1])
                    if slot != "helmet":
                        self.assertEqual(piece["cubes"][0].get("inflate", 0), 0)

            self.assertAlmostEqual(shells["helmet", "head"][1][0], 23.8643)
            self.assertAlmostEqual(shells["helmet", "hat"][1][1], 33.5306)
            self.assertAlmostEqual(shells["chestplate", "body"][1][1], 24.6157)
            self.assertAlmostEqual(shells["chestplate", "abdomen"][1][0], 11.3857)
            for slot in ("chestplate", "leggings"):
                a, b = shells[slot, "body"][1][0], shells[slot, "abdomen"][1][1]
                self.assertTrue(0 < b-a < .2)
                self.assertAlmostEqual((a+b)/2, skin["abdomen"]["pivot"][1])
            for side in ("left", "right"):
                for slot, upper, lower in (("chestplate", "Arm", "Forearm"),
                                            ("leggings", "Leg", "Shin"), ("boots", "Leg", "Shin")):
                    joint = skin[side+lower]["pivot"][1]
                    a, b = shells[slot, side+upper][1][0], shells[slot, side+lower][1][1]
                    self.assertTrue(0 < b-a < .2)
                    self.assertAlmostEqual((a+b)/2, joint)
                self.assertAlmostEqual(shells["leggings", side+"Shin"][1][0], -.6079, delta=.02)
                self.assertAlmostEqual(shells["boots", side+"Shin"][1][0], -.9294, delta=.02)
                for part in ("Leg", "Shin"):
                    for axis in (0, 2):
                        lo, hi = shells["leggings", side+part][axis]
                        boot = shells["boots", side+part][axis]
                        self.assertLess(boot[0], lo)
                        self.assertGreater(boot[1], hi)
                for slot in ("leggings", "boots"):
                    self.assertIn((slot, side+"KneeFrontPants"), shells)

    def test_armor_hinges_do_not_sample_across_cuff(self):
        from armor_rig import plate
        for slot in ("boots", "leggings", "chestplate"):
            for piece in plate(slot, True)["bones"]:
                if not piece["name"].endswith(("Leg", "Knee", "KneeFrontPants", "Arm", "Elbow")):
                    continue
                strips = [f for c in piece["cubes"] for f in c["uv"].values()
                          if abs(f["uv_size"][1]) < .1]
                self.assertTrue(strips)
                for strip in strips:
                    v = strip["uv"][1]
                    self.assertGreater(v, 25.25)
                    self.assertLess(v + abs(strip["uv_size"][1]), 25.75)

    def test_mirror_every_left_armor_face_once(self):
        from armor_rig import plate, chainmail_plate
        for slim in (False, True):
            for slot in ("leggings", "boots", "chestplate"):
                for build in ((plate,) if slot == "boots" else (plate, chainmail_plate)):
                    pieces = {b["name"]: b["cubes"] for b in build(slot, slim)["bones"]}
                    for name, cubes in pieces.items():
                        if not name.startswith("ef_left"):
                            continue
                        right = pieces[name.replace("ef_left", "ef_right")]
                        for i, (a, b) in enumerate(zip(cubes, right, strict=True)):
                            for side, uv in a["uv"].items():
                                other = {"east":"west", "west":"east"}.get(side, side)
                                source = b["uv"][other]
                                where = (slim, slot, name, i, side)
                                self.assertAlmostEqual(uv["uv_size"][0], -source["uv_size"][0], msg=where)
                                self.assertAlmostEqual(uv["uv"][0], source["uv"][0]+source["uv_size"][0], msg=where)

    def test_armor_face_clearance(self):
        from armor_rig import plate, LAYERS, PIVOT
        from check_player_gaits import dot, move

        def turn(v, a):
            x, y, z = v
            c, s = math.cos(a), math.sin(a)
            return x, c*y-s*z, s*y+c*z

        def rotate(v, pivot, a):
            return move(turn(move(v, pivot, -1), a), pivot)

        def check(parts, pivots, flex):
            # Group faces by oriented plane, then test the two rectangles
            # on all four separating axes. Touching edges do not overlap.
            planes = {}
            for slot, name, cube in parts:
                angle = math.radians(cube.get("rotation", [0])[0])
                center = move(cube["origin"], [x/2 for x in cube["size"]])
                center = rotate(center, cube.get("pivot", PIVOT), angle)
                pivot = pivots[name]
                if slot != "skin":
                    center = move(center, move(pivot, PIVOT, -1))
                if name.endswith(("Forearm", "LowerSleeve", "Shin", "LowerPants")):
                    bend = -flex if name.endswith(("Shin", "LowerPants")) else flex
                    center = rotate(center, pivot, bend)
                    angle += bend
                radii = [x/2 + cube.get("inflate", 0) for x in cube["size"]]
                axes = [turn(v, angle) for v in ((1,0,0), (0,1,0), (0,0,1))]
                for i, axis in enumerate(axes):
                    edges = [(u,radii[j]) for j,u in enumerate(axes) if i != j]
                    for sign in (-1,1):
                        face = (("east","west"), ("down","up"), ("north","south"))[i][sign > 0]
                        if isinstance(cube["uv"], dict) and face not in cube["uv"]:
                            continue
                        normal = [sign*x for x in axis]
                        point = move(center, [radii[i]*x for x in normal])
                        key = tuple(round(x,6) for x in (*normal,dot(normal,point)))
                        for other, old, spans in planes.setdefault(key, []):
                            delta = move(point,old,-1)
                            both = edges+spans
                            gaps = [abs(dot(delta,t))-sum(abs(dot(e,t))*r for e,r in both) for t,_ in both]
                            self.assertGreaterEqual(max(gaps), -1e-5, (other,slot,name,face,flex))
                        planes[key].append(((slot,name,face),point,edges))

        for slim in (True,False):
            bones = geometry(slim)["minecraft:geometry"][0]["bones"]
            pivots = {b["name"]: b["pivot"] for b in bones}
            parts = [("skin", b["name"], c) for b in bones for c in b.get("cubes", [])]
            parts.extend((slot,b["name"][3:],c) for slot in LAYERS
                         for b in plate(slot,slim)["bones"] for c in b["cubes"])
            for angle in range(0, 156, 5):
                check(parts, pivots, math.radians(angle))

    def test_weapon_enchantability(self):
        from weapon_pack import enchantable, weapon_items
        items = {key: enchantable(key) for key in weapon_items()}
        self.assertEqual(len(items), 33)
        self.assertEqual({x["slot"] for x in items.values()}, {"sword"})
        for key, value in (("bokken", 15), ("golden_dagger", 22), ("stone_spear", 5),
                           ("iron_tachi", 14), ("diamond_longsword", 10),
                           ("netherite_greatsword", 15), ("uchigatana", 22), ("glove", 22)):
            self.assertEqual(items[key]["value"], value)
        self.assertEqual(weapon_items()["glove"], (2, 1625))

    def check(self, path, data):
        with zipfile.ZipFile(io.BytesIO(), "w") as archive:
            archive.writestr(PACK + path, json.dumps(data))
            check_player_scope(archive)

    def test_target_icon(self):
        effect = target_effect()["particle_effect"]
        self.assertEqual(effect["description"]["identifier"], "epicfight:focus")
        components = effect["components"]
        billboard = components["minecraft:particle_appearance_billboard"]
        self.assertEqual(billboard["uv"]["uv"], [97, 2])
        self.assertEqual(billboard["uv"]["uv_size"], [31, 31])
        self.assertLess(components["minecraft:particle_lifetime_expression"]["max_lifetime"], .1)

    def test_health_bars(self):
        from package_client import health_effect
        for sheet in (1, 2):
            for front in (False, True):
                name, data = health_effect(sheet, front)
                effect = data["particle_effect"]
                self.assertEqual(effect["description"]["identifier"], "epicfight:"+name)
                face = effect["components"]["minecraft:particle_appearance_billboard"]
                self.assertEqual(face["uv"]["texture_width"], 64)
                self.assertEqual(face["uv"]["uv_size"][1], 5)
                self.assertEqual(face["facing_camera_mode"], "rotate_xyz")
                self.assertIn("ef_health_fill", face["size"][0])
                self.assertIn("ef_health_fill", face["uv"]["uv_size"][0])
                self.assertEqual(face["uv"]["uv"][0] == 0, front)
                self.assertEqual("1 - " in face["size"][0], not front)
                self.assertEqual("+ 5" in face["uv"]["uv"][1], front)
        with self.assertRaises(ValueError):
            health_effect(0, False)

    def test_ground_pose(self):
        from player_rig import ground_pose, support_height
        bones = {n: {"position": {"0": [1, -3, 2]}, "rotation": {"0": [0, 0, 0]}}
                 for n in ("rightleg", "rightshin", "leftleg", "leftshin", "waist")}
        self.assertAlmostEqual(support_height(bones, "0", "right"), -3)
        bones["rightshin"]["rotation"]["0"] = [70, 0, 0]
        bones["leftleg"]["rotation"]["0"] = [-30, 15, 5]
        for clip in ("combat.dagger_airslash", "skill.roll_backward", "run", "living.jump"):
            ground_pose("animation.epicfight."+clip, bones)
            self.assertEqual(bones["waist"]["position"]["0"], [1, -3, 2])
        ground_pose("animation.epicfight.combat.dagger_auto1", bones)
        self.assertAlmostEqual(min(support_height(bones, "0", s) for s in ("left", "right")), 0, places=4)
        for leg in ("rightleg", "leftleg"):
            self.assertEqual(bones[leg]["position"], bones["waist"]["position"])
            self.assertEqual(bones[leg]["position"]["0"][::2], [1, 2])

    def test_attack_samples(self):
        from package_client import refine_attack

        def motion(values):
            return {"bones": {"rightarm": {"rotation": {
                str(i): [0, 0, v] for i, v in enumerate(values)}}}}

        hand = motion(range(9))
        pose = motion([0, 1, 2, 3, 4, 7, 6, 5, 4])
        refine_attack(pose, hand)
        self.assertEqual(list(pose["bones"]["rightarm"]["rotation"]), ["0", "4", "5", "6", "8"])
        self.assertEqual(list(hand["bones"]["rightarm"]["rotation"]), ["0", "4", "8"])
        with self.assertRaises(ValueError):
            refine_attack(motion(range(6)), hand)

    def test_dodge_clock(self):
        from package_client import add_lead
        from player_rig import camera_channels

        def clip(angle):
            curve = {"0.0": [angle, 0, 0], "0.35": [90, angle, 0]}
            return {"animation_length": .35, "bones": {"rightitem": {"rotation": curve}}}

        body, eye = clip(10), clip(-20)
        add_lead(body, .1)
        with self.assertRaises(ValueError):
            camera_channels(body, eye, body["bones"])
        add_lead(eye, .1)
        camera_channels(body, eye, body["bones"])
        rotation = body["bones"]["rightitem"]["rotation"]
        self.assertEqual(body["animation_length"], .45)
        self.assertEqual(list(rotation), ["0.0", "0.1", "0.45"])
        self.assertEqual(rotation["0.0"], rotation["0.1"])
        self.assertTrue(rotation["0.1"][0].endswith(" ? -20 : 10"))
        self.assertEqual(rotation["0.45"][0], 90)
        self.assertEqual(eye["bones"]["rightitem"]["rotation"]["0.45"], [90, -20, 0])

    def test_camera_attack_height(self):
        from viewmodel import ground_attack
        bones = {n: {"position": {"0": [1, -3, 2], ".1": [-1, 2, 0]},
                     "rotation": {"0": [0, 0, 0], ".1": [0, 0, 0]}}
                 for n in ("rightleg", "rightshin", "leftleg", "leftshin", "waist")}
        for name in ("combat.spear_twohand_airslash", "skill.battojutsu", "skill.battojutsu_dash"):
            ground_attack("animation.epicfight."+name, bones)
            self.assertEqual(bones["waist"]["position"], {"0": [1, -3, 2], ".1": [-1, 2, 0]})
        ground_attack("animation.epicfight.combat.spear_twohand_auto1", bones)
        for stamp, original in (("0", -3), (".1", 2)):
            x, expr, z = bones["waist"]["position"][stamp]
            self.assertEqual(expr, f"((v.is_first_person ?? 0) && (v.epicfight_rig ?? 0)) ? {original} : 0.0")
            for leg in ("rightleg", "leftleg"):
                self.assertEqual(bones[leg]["position"][stamp], [x, 0, z])

    def test_joint_sockets(self):
        for slim in (True, False):
            model, = geometry(slim)["minecraft:geometry"]
            bones = {bone["name"]: bone for bone in model["bones"]}
            self.assertEqual(len(bones), len(model["bones"]))
            for side in ("left", "right"):
                self.assertEqual(bones[side+"Item"]["parent"], side+"Forearm")
                hand = bones[side+"Item"]["pivot"]
                self.assertEqual(hand[0], bones[side+"Arm"]["pivot"][0])
                self.assertEqual(hand[0], bones[side+"Forearm"]["pivot"][0])
                self.assertEqual(hand[0], -6 if side == "right" else 6)
                palm = bones[side+"Forearm"]["cubes"][0]
                for value, start, span in zip(hand, palm["origin"], palm["size"]):
                    self.assertGreaterEqual(min(value-start, start+span-value), 1)
                self.assertEqual(hand[1:], [13.15758, .46486])
                self.assertAlmostEqual(bones[side+"Arm"]["pivot"][1]-hand[1], 9.13925)
                for lower, upper, clothing in (("Forearm", "Arm", "LowerSleeve"), ("Shin", "Leg", "LowerPants")):
                    child, parent = bones[side+lower], bones[side+upper]
                    self.assertEqual(child["parent"], side+upper)
                    self.assertEqual(bones[side+clothing]["parent"], side+lower)
                    a, b = child["cubes"][0], parent["cubes"][0]
                    self.assertAlmostEqual(a["origin"][1]+a["size"][1], b["origin"][1], places=12)
                    self.assertEqual(a["uv"]["north"]["uv"][1], b["uv"]["north"]["uv"][1]+6)
                    cut = .006 if upper == "Leg" and side == "left" else 0.
                    self.assertEqual(child["pivot"][1]-cut, b["origin"][1])
                    length = parent["pivot"][1]-child["pivot"][1]
                    self.assertAlmostEqual(length, 4.8 if upper == "Arm" else 5.99552, places=5)
                    self.assertAlmostEqual(a["size"][1]+b["size"][1], 11.991 if upper == "Arm" else 12.)
                    self.assertEqual(a["size"][0], (3 if slim else 4) if upper == "Arm" else 3.92)

    def test_elbow_and_knee_coverage(self):
        for slim in (False, True):
            bones = {b["name"]: b for b in geometry(slim)["minecraft:geometry"][0]["bones"]}
            for side in ("right", "left"):
                for upper, child in (("Arm", "Forearm"), ("Leg", "Shin"),
                                     ("Sleeve", "Forearm"), ("Pants", "Shin")):
                    base, *caps = bones[side+upper]["cubes"]
                    pivot = bones[side+child]["pivot"]
                    width = base["size"][0]/2 + base["inflate"]
                    radius = 2 + base["inflate"]
                    self.assertEqual(len(set(c["size"][0] for c in caps)), 8)
                    for c in caps:
                        # A slim sleeve is centered half a pixel inward
                        # along the hinge axis. Keep the seal centered on
                        # that sleeve and the rotation axis inside the seal.
                        self.assertEqual(c["pivot"][1:], pivot[1:])
                        self.assertAlmostEqual(c["pivot"][0], base["origin"][0]+base["size"][0]/2)
                        self.assertGreater(c["size"][0]/2-abs(c["pivot"][0]-pivot[0]), .95)
                        self.assertLess(c["size"][0]/2, width)
                        self.assertLess(math.hypot(*c["size"][1:])/2, radius)
                        for axis in range(3):
                            self.assertAlmostEqual(c["origin"][axis]+c["size"][axis]/2, c["pivot"][axis])
                        for face in ("north", "south", "west", "east"):
                            u, v = base["uv"][face]["uv"]
                            self.assertEqual(c["uv"][face]["uv"], [u, v+5.98])
                            self.assertEqual(c["uv"][face]["uv_size"][1], .04)
                    # A disk at 97% of the radius must be solid at every
                    # bend angle even if neither limb covers that point.
                    for angle in range(360):
                        def covers(c):
                            a = math.radians(angle-c["rotation"][0])
                            return (abs(math.sin(a))*.97*radius <= c["size"][1]/2 and
                                    abs(math.cos(a))*.97*radius <= c["size"][2]/2)
                        self.assertTrue(any(map(covers, caps)), (upper, angle))

    def test_spine_and_hips(self):
        model, = geometry(True)["minecraft:geometry"]
        bones = {bone["name"]: bone for bone in model["bones"]}
        self.assertEqual(bones["body"]["pivot"], [0,24,0])
        self.assertAlmostEqual(bones["abdomen"]["pivot"][1]-bones["waist"]["pivot"][1], 4.8)
        for lower, upper in (("abdomen", "body"), ("lowerJacket", "jacket")):
            below = bones[lower]["cubes"][0]
            above = bones[upper]["cubes"][0]
            self.assertEqual(bones[lower]["parent"], "waist")
            self.assertAlmostEqual(below["origin"][1]+below["size"][1], above["origin"][1])
            self.assertAlmostEqual(below["size"][1]+above["size"][1], 12.)
            for face in ("north","south","east","west"):
                u, v = above["uv"][face]["uv"]
                self.assertEqual(below["uv"][face]["uv"], [u, v+6])
        for side in ("left","right"):
            self.assertEqual(bones[side+"Hip"]["pivot"], bones[side+"Leg"]["pivot"])
            self.assertEqual(bones[side+"HipPants"]["parent"], side+"Pants")

    def test_hip_reinforcement_stays_inside_waist(self):
        from armor_rig import plate
        # The upper thigh can rotate independently of the belt. Each
        # reinforcement must fit in the waist even at arbitrary yaw.
        for slim in (False, True):
            bones = {b["name"]: b for b in geometry(slim)["minecraft:geometry"][0]["bones"]}
            legs = {b["name"][3:]: b for b in plate("leggings", slim)["bones"]}
            for side in ("left", "right"):
                joint = side+"Hip"
                layers = (bones[joint], bones[joint+"Pants"], legs[joint])
                previous = 0
                for layer in layers:
                    radii = []
                    for cube in layer["cubes"]:
                        self.assertEqual(cube["pivot"], layer["pivot"])
                        for p, o, size in zip(layer["pivot"], cube["origin"], cube["size"]):
                            self.assertAlmostEqual(o+size/2, p)
                        radii.append(math.hypot(*cube["size"])/2)
                    # The jacket extends 2.25 pixels from center. Reserve
                    # .07 for the offset of the thigh pivot in the idle pose.
                    self.assertLess(max(radii), 2.18)
                    self.assertGreater(min(radii), previous)
                    previous = max(radii)
                self.assertGreater(previous, 2.13)

    def test_combo_winding(self):
        from player_rig import align_combo
        def arm(*keys):
            return {"rightarm": {"rotation": dict(enumerate(keys))}}
        def curve(pose):
            return pose["rightarm"]["rotation"]
        idle = arm([0, 0, 0])
        first = arm([-126, 130, -13], [-221, 213, -178])
        second = arm([-102, -23, 77], [-28, 29, 68])
        align_combo(idle, [(first, 1.), (second, 1.)])
        self.assertLess(max(abs(x-y) for x,y in zip(curve(first)[1],curve(second)[0])), 120)
        self.assertEqual(curve(first)[1], [-41, -33, 2])
        self.assertEqual(curve(first)[0], [54, 50, 167])
        spin = arm([0, 0, 0], [0, 360, 0])
        align_combo(idle, [(spin, 1.)])
        self.assertEqual(abs(curve(spin)[1][1]-curve(spin)[0][1]), 360)

    def test_shin_join(self):
        from player_rig import bridge_knees
        import math
        cases = [(0.,0.), (15.,0.), (65.,1.1), (88.,1.6), (105.,1.68), (137.,.79)]
        bones = {}
        for side in ("right", "left"):
            bones[side+"shin"] = {"rotation": {i: [a,0,0] for i,(a,d) in enumerate(cases)}}
            bones[side+"knee"] = {"position": {i: [0,-d,0] for i,(a,d) in enumerate(cases)}}
        bridge_knees(bones)
        for side in ("right", "left"):
            for suffix, r in (("kneefront", 1.994), ("kneefrontpants", 2.204)):
                joint = bones[side+suffix]
                for i,(a,d) in enumerate(cases):
                    angle = math.radians(joint["rotation"][i][0])
                    length = joint["scale"][i][2]
                    self.assertGreater(length, 0.)
                    self.assertAlmostEqual(-d+length*math.sin(angle), -r*math.sin(math.radians(a)), delta=.006)
                    self.assertAlmostEqual(-r+length*math.cos(angle), -r*math.cos(math.radians(a)), delta=.006)

    def test_outer_joint_seams(self):
        for slim in (True, False):
            bones = {b["name"]: b for b in geometry(slim)["minecraft:geometry"][0]["bones"]}
            for side in ("right", "left"):
                for name, parent, layer, sign in (("Elbow", "Arm", "Sleeve", 1),
                                                   ("Knee", "Leg", "Pants", -1)):
                    pivot = bones[side+name]["pivot"]
                    self.assertEqual(bones[side+name]["parent"], side+parent)
                    self.assertEqual(bones[side+name+layer]["parent"], side+name)
                    for suffix, owner in (("", parent), (layer, layer)):
                        piece, = bones[side+name+suffix]["cubes"]
                        skin = bones[side+owner]["cubes"][0]
                        x, y, z = piece["origin"]
                        w, h, d = piece["size"]
                        self.assertAlmostEqual(x+w/2, pivot[0])
                        offset = .006 if side == "left" and name == "Knee" else 0.
                        lip = (.05 if suffix else .025) if name == "Elbow" else offset+(.029 if suffix else .026)
                        self.assertAlmostEqual(y, pivot[1]-lip)
                        inset = -lip if name == "Elbow" else lip+offset
                        self.assertAlmostEqual(z+d/2, pivot[2]+sign*d/2+inset)
                        self.assertAlmostEqual(d-lip-2*offset, 2+skin["inflate"]-.004)
                        self.assertGreaterEqual(h, 3)
                        face = "south" if sign == 1 else "north"
                        u, v = skin["uv"][face]["uv"]
                        self.assertEqual(piece["uv"][face]["uv"], [u, v+5.98])
                        self.assertEqual(piece["uv"][face]["uv_size"][1], .04)

    def test_first_person_joint_visibility(self):
        rules = controllers(first_person())["render_controllers"]
        visible = {k: v for part in rules["controller.render.player.first_person"]["part_visibility"]
                   for k, v in part.items()}
        self.assertEqual(visible["rightArm"], visible["rightForearm"])
        self.assertEqual(visible["leftLowerSleeve"], visible["leftSleeve"])
        self.assertEqual(visible["rightShin"], visible["rightLeg"])
        self.assertEqual(visible["abdomen"], visible["body"])
        self.assertEqual(visible["lowerJacket"], visible["jacket"])
        self.assertEqual(visible["leftKneeFront"], visible["leftLeg"])
        self.assertEqual(visible["rightElbow"], visible["rightArm"])
        self.assertEqual(visible["leftKneePants"], visible["leftPants"])
        self.assertNotIn("head", visible)

    def test_player(self):
        self.check("render_controllers/arms.json", first_person())
        self.check("animations/sword.json", {"animations": {"animation.epicfight.sword_1": {}}})

    def test_bare_punch_visibility(self):
        player = first_person()["render_controllers"]["controller.render.player.first_person"]
        parts = {name: rule for pair in player["part_visibility"] for name, rule in pair.items()}
        for arm in ("leftArm", "leftSleeve", "rightArm", "rightSleeve"):
            self.assertIn(parts["body"]+" && !(v.epicfight_hide_arms ?? 1)", parts[arm])

    def test_closed_edges(self):
        cells = {(2, 1), (2, 2), (2, 5), (3, 3)}
        columns = solid_blade("dagger", [.8, .8, 1.0], cells)
        self.assertEqual(len(columns), 3)
        self.assertEqual(sum(c["uv"]["north"]["uv_size"][1] for c in columns), len(cells))
        for c in columns:
            self.assertEqual(set(c["uv"]), {"north", "south", "east", "west", "up", "down"})
            self.assertEqual(c["size"][2], 1.)
            for face in c["uv"].values():
                self.assertIn(tuple(face["uv"]), cells)

    def test_grip_centres(self):
        for name, (width, x, y) in HANDLES.items():
            if name == "glove":
                continue
            cubes = solid_blade(name, [1., 1., .85], {(int(x), width-1-int(y))})
            self.assertEqual(len(cubes), 1)
            for pivot, origin, size in zip([0., 24., 0.], cubes[0]["origin"], cubes[0]["size"]):
                self.assertLessEqual(origin, pivot)
                self.assertLessEqual(pivot, origin + size)

    def test_articulated_camera(self):
        scripts = {"pre_animation": [], "animate": ["root"]}
        link_view(scripts)
        self.assertIn("v.ef_sleep = v.ef_local && q.is_alive && q.is_sleeping && !v.is_first_person;",
                      scripts["pre_animation"])
        self.assertIn("!q.is_sleeping", scripts["pre_animation"][-1])
        self.assertIn("v.ef_death = v.ef_local && v.ef_fallen && !v.is_first_person;", scripts["pre_animation"])
        self.assertIn("q.is_alive", scripts["pre_animation"][-1])
        self.assertIn("v.ef_local", scripts["pre_animation"][-1])
        self.assertIn("!q.is_spectator", scripts["pre_animation"][-1])
        self.assertIn("v.epicfight_body ?? 0", scripts["pre_animation"][-1])
        self.assertIn("q.get_equipped_item_name(0,1)==''", scripts["pre_animation"][-1])
        self.assertEqual(scripts["animate"], [{"root": "v.is_first_person ? !v.epicfight_rig : !(v.ef_local && q.is_sneaking) && !v.ef_sleep && !v.ef_death"},
                                               {"ef_death": "v.ef_death"},
                                               {"ef_sleep": "v.ef_sleep"},
                                               {"ef_view_basis": "v.is_first_person && v.epicfight_rig"}])
        with self.assertRaises(ValueError):
            link_view(scripts)
        rig = grip_animations(None, True)
        for family in HELD_POSES:
            key = "animation.epicfight.held."+family+"."
            for view in ("view", "world"):
                track = rig[key+view]["bones"]["epicfight_grip"]
                self.assertEqual((track["rotation"], track["position"]), HELD_POSES[family][view])
            self.assertIsNot(rig[key+"view"], rig[key+"world"])

    def test_camera_equipment(self):
        from viewmodel import equip_player, index_items, add_pass, CONTROLLER
        from weapon_pack import weapon_items, TIERS
        entries = index_items(weapon_items(), TIERS)
        desc = {"textures": {}, "scripts": {"pre_animation": []}, "render_controllers": []}
        equip_player({"minecraft:client_entity": {"description": desc}}, entries)
        scripts = desc["scripts"]["pre_animation"]
        for flag in ("variable.epicfight_rig", "variable.ef_worn_glove", "variable.ef_shield_wrist"):
            self.assertEqual(desc["scripts"]["variables"][flag], "public")
        self.assertIn("v.ef_equipment = (v.ef_combat ?? !(v.epicfight_hide_arms ?? 1)) && q.is_local_player && !q.is_spectator;", scripts)
        self.assertIn("v.ef_fallen = (v.ef_battle ?? 0) && q.is_local_player && !q.is_alive && !q.is_spectator;", scripts)
        self.assertIn("v.ef_local = v.ef_equipment && !q.is_in_ui && !(v.is_paperdoll ?? 0);", scripts)
        glove_checks = [line for line in scripts if "'epicfight:glove'" in line]
        self.assertEqual(len(glove_checks), 2)
        for line in glove_checks:
            self.assertLess(line.index("!q.is_in_ui"), line.index("q.is_item_name_any"))
            self.assertLess(line.index("!(v.is_paperdoll ?? 0)"), line.index("q.is_item_name_any"))
        for slot, (item, _) in enumerate(entries):
            self.assertTrue(any(f"'slot.weapon.mainhand',0,'{item}') ? {slot} :" in s for s in scripts))
        self.assertFalse(any(s.startswith(("v.ef_dagger =", "v.ef_greatsword =")) for s in scripts))
        rules = add_pass(controllers(first_person()), entries)["render_controllers"]
        skin = rules["controller.render.player.first_person"]
        visible = {k: v for part in skin["part_visibility"] for k, v in part.items()}
        for side in ("left", "right"):
            for part in ("Arm", "Forearm", "Sleeve", "LowerSleeve", "Elbow", "ElbowSleeve"):
                self.assertTrue(visible[side+part].startswith("v.epicfight_rig || "))
        self.assertNotIn("v.epicfight_rig", visible["body"])
        blades = {k: v for part in rules[CONTROLLER]["part_visibility"] for k, v in part.items()}
        trident = [key for key, _ in entries].index("minecraft:trident")
        tools, = (s for s in scripts if s.startswith("v.ef_tools ="))
        self.assertIn("v.ef_local &&", tools)
        self.assertEqual(tools.count("minecraft:"), 28)
        self.assertIn("'minecraft:diamond_pickaxe'", tools)
        self.assertIn("v.ef_tools", next(s for s in scripts if s.startswith("v.ef_select =")))
        self.assertEqual(blades["efBlade_trident"], f"!v.ef_back && (v.ef_slot == {trident})")
        self.assertEqual(blades["efBlade_tridentBack"], f"v.ef_back && !v.is_first_person && (v.ef_slot == {trident})")
        select, = (s for s in scripts if "'minecraft:trident'" in s)
        self.assertTrue(select.startswith("v.ef_slot = v.ef_local && "))
        gate, = (r[CONTROLLER] for r in desc["render_controllers"] if CONTROLLER in r)
        self.assertIn(f"|| v.ef_slot == {trident}) && !q.is_invisible", gate)

    def test_tool_grips(self):
        from viewmodel import index_items, vanilla_items
        from weapon_pack import weapon_items, TIERS, OWNER
        stock = dict(vanilla_items(TIERS, False))
        self.assertEqual(len(stock), 7)
        self.assertTrue(all(key.endswith("_sword") for key in stock))
        entries = dict(index_items(weapon_items(), TIERS))
        for tier, texture in (("wooden", "wood"), ("golden", "gold"), ("stone", "stone"),
                              ("iron", "iron"), ("diamond", "diamond"), ("netherite", "netherite"),
                              ("copper", "copper")):
            for tool in ("axe", "pickaxe", "shovel", "hoe"):
                item = "minecraft:"+tier+"_"+tool
                self.assertEqual(entries[item], ("textures/items/"+texture+"_"+tool, "sword"))
        self.assertNotIn("minecraft:bow", entries)
        item = "minecraft:iron_axe"
        with self.assertRaises(ValueError):
            self.check("attachables/axe.json", {"minecraft:attachable": {
                "description": {"identifier": item, "item": {item: OWNER},
                                "geometry": {"default": "geometry.epicfight.sword"},
                                "textures": {"default": "textures/items/iron_axe"}}}})

    def test_ranged_item_space(self):
        from ranged_items import grip
        from pose_math import apply
        # Verify the order of the Tool_L and right display transforms.
        for kind, correction, offset, angles, display in (
            ("bow", [-90, -8, 0], [.07, 0, -.15], [-80, 260, -40], [-1, -2, 2.5]),
            ("crossbow", [0]*3, [0]*3, [-90, 0, -60], [2, .1, -3])):
            tool = {"rotation": correction, "translation": offset, "scale": [1]*3}
            (x,y,z), shift = grip(kind, tool)
            origin = [0]*3
            for u, v in ((0,0), (7.2,7.2), (7.2,-7.2), (-7.2,7.2)):
                point = [u, v, 0]
                # PoseStack applies the display axes from Z to X.
                expected = apply(point, [(origin, origin, [angles[j] if j == i else 0 for j in range(3)])
                                         for i in (2,1,0)])
                expected = [a+b for a,b in zip(expected, display)]
                expected = apply(expected, [(origin, [a*16 for a in offset], correction),
                                             (origin, origin, [-5.2738879894829935,0,0])])
                expected[0] *= -1
                actual = apply(point, [(origin, shift, [-x,y,-z])])
                self.assertLess(math.dist(expected, actual), .000002, kind)

    def test_stock_trident_poses(self):
        from weapon_pack import trident_attachment
        desc = trident_attachment()
        self.assertEqual(desc["item"], {"minecraft:trident": "q.is_owner_identifier_any('minecraft:player')"})
        self.assertEqual(desc["scripts"]["animate"], ["wield"])
        self.assertEqual(desc["animations"]["wield"], "controller.animation.trident.wield")
        for view in ("first_person", "third_person"):
            for suffix in ("", "_raise"):
                key = "wield_" + view + suffix
                self.assertEqual(desc["animations"][key], "animation.trident." + key)
        self.assertEqual(desc["animations"]["wield_first_person_riptide"],
                         "animation.trident.wield_first_person_riptide")
        self.assertEqual(desc["render_controllers"], [{"controller.render.item_default":
                         "c.is_first_person ? !(c.owning_entity->v.ef_shield_wrist || c.owning_entity->v.epicfight_rig) : "
                         "(q.is_in_ui || !(c.owning_entity->v.ef_equipment))"}])

    def test_trident(self):
        from viewmodel import index_items
        from weapon_pack import trident_model, weapon_items, TIERS
        self.assertEqual(dict(index_items(weapon_items(), TIERS))["minecraft:trident"],
                         ("textures/entity/trident", "trident"))
        grip, = trident_model()["bones"]
        self.assertEqual(grip["pivot"], [0, 24, 0])
        cubes = grip["cubes"]
        self.assertEqual(max(c["origin"][1]+c["size"][1] for c in cubes), 44)
        self.assertEqual(sum(c["origin"][1] == 39 for c in cubes), 3)
        from itertools import combinations
        for a, b in combinations(cubes, 2):
            overlap = [min(x+w, y+h)-max(x, y) for x, w, y, h in zip(
                a["origin"], a["size"], b["origin"], b["size"], strict=True)]
            self.assertLessEqual(min(overlap), 0, (a["origin"], b["origin"]))
        self.assertTrue(all(len(c["uv"]) == 6 for c in cubes))

    def test_shield_camera(self):
        from weapon_pack import shield_attachment, weapon_items, TIERS
        from viewmodel import add_pass, index_items
        gate, = shield_attachment()["render_controllers"]
        self.assertEqual(gate["controller.render.item_default"],
                         "!(c.owning_entity->v.ef_shield_wrist) && (!c.is_first_person || !(c.owning_entity->v.epicfight_rig))")
        self.assertEqual(shield_attachment()["scripts"]["animate"],
                         [{"wield": gate["controller.render.item_default"]}])
        rules = add_pass(controllers(first_person()), index_items(weapon_items(), TIERS))["render_controllers"]
        for hand in ("offhand", "mainhand"):
            part = "efShield_"+hand
            for skin in ("player.first_person", "epicfight.player"):
                self.assertIn({part: False}, rules["controller.render."+skin]["part_visibility"])
            for suffix in ("", "_enchanted"):
                layer = rules["controller.render.epicfight.shield_"+hand+suffix]
                self.assertEqual(layer["part_visibility"], [{"*": False}, {part: True}])
                self.assertEqual(layer["textures"][0], "Texture.ef_shield")

    def test_wrist_mesh(self):
        from viewmodel import add_mesh, add_pass, index_items, CONTROLLER, LEFT, paired
        from weapon_pack import weapon_items, TIERS
        entries = index_items(weapon_items(), TIERS)
        self.assertEqual(len(entries), 69)
        rules = add_pass(controllers(first_person()), entries)["render_controllers"]
        self.assertEqual(len(rules[CONTROLLER]["arrays"]["textures"]["Array.ef_weapons"]), 69)
        self.assertIn({"efBlade_sword": False}, rules["controller.render.epicfight.player"]["part_visibility"])
        sheath = rules["controller.render.epicfight.sheath"]
        self.assertEqual(sheath["part_visibility"], [{"*": False}, {"efSheath": "!v.ef_back"}, {"efSheathBack": "v.ef_back && !v.is_first_person"}])
        self.assertIn({"efSheath": False}, rules["controller.render.epicfight.player"]["part_visibility"])
        self.assertEqual(len(paired(entries)), 14)
        self.assertTrue(all(item.endswith(("_sword", "_dagger")) or item == "epicfight:glove" for _, item, _ in paired(entries)))
        self.assertEqual(rules[LEFT]["textures"], ["Array.ef_offhand[math.max(0,v.ef_off)]"])
        self.assertIn({"efOff_dagger": False}, rules["controller.render.epicfight.player"]["part_visibility"])
        cube = {"origin": [0, 24, 0], "size": [1, 2, 3],
                "uv": {"north": {"uv": [2, 5], "uv_size": [1, 3]}}}
        model = {"description": {"identifier": "geometry.epicfight.sword", "texture_width": 16},
                 "bones": [{"pivot": [0, 24, 0], "cubes": [cube]}]}
        for slim in (False, True):
            rig = add_mesh(geometry(slim), [model], HELD_POSES)
            bones = {b["name"]: b for b in rig["minecraft:geometry"][0]["bones"]}
            mesh = bones["efBlade_sword"]
            self.assertEqual(mesh["parent"], "rightItem")
            off = bones["efOff_sword"]
            self.assertEqual(off["parent"], "leftItem")
            self.assertEqual(off["rotation"], mesh["rotation"])
            self.assertEqual(off["pivot"], off["cubes"][0]["origin"])
            self.assertEqual(off["pivot"][0], bones["leftItem"]["pivot"][0])
            self.assertEqual(off["cubes"][0]["uv"], mesh["cubes"][0]["uv"])
            wrist = bones["rightItem"]["pivot"]
            shift = HELD_POSES["sword"]["world"][1]
            self.assertEqual(mesh["pivot"], [a+b for a, b in zip(wrist, shift)])
            self.assertEqual(mesh["pivot"], mesh["cubes"][0]["origin"])
            self.assertEqual(mesh["cubes"][0]["size"], cube["size"])
            self.assertEqual(mesh["cubes"][0]["uv"]["north"]["uv"], [8, 20])
            self.assertEqual(cube["origin"], [0, 24, 0])

    def test_java_display_to_wrist(self):
        from weapon_pack import java_grip, centred_transform, TOOL_BIND

        def rotate(point, axis, deg):
            xyz = list(point)
            a, b = (axis+1)%3, (axis+2)%3
            c, s = math.cos(math.radians(deg)), math.sin(math.radians(deg))
            xyz[a], xyz[b] = c*xyz[a]-s*xyz[b], s*xyz[a]+c*xyz[b]
            return xyz

        for family, handles, angles, translation, scale in (
            ("glove", {"glove": (16,8,8)}, [95,0,0], [0,-1.75,.5], 1.15),
            ("sheath", {"sheath": (32,16,16)}, [71.91,87.25,-10.41], [-.45,-9.7,-2.7], 2),
            ("sword", HANDLES, [0,-90,55], [0,4,.5], .85),
            ("dagger", HANDLES, [0,-90,35], [0,2,.3], .8),
            ("dagger", NEO_HANDLES, [0,-90,45], [0,2,.3], 1),
            ("tachi", NEO_HANDLES, [20,-90,55], [0,11.5,2.5], 1.875),
            ("spear", NEO_HANDLES, [0,-90,35], [0,2,1.5], 2.5),
            ("greatsword", NEO_HANDLES, [0,-90,45], [0,11.25,0], 2)):
            width, hx, hy = handles[family]
            model = dict(rotation=angles, translation=translation, scale=[scale, scale, 1])
            (x,y,z), shift = centred_transform(model) if family in ("glove","sheath") else java_grip(model, handles[family])
            unit = 16*scale/width
            for u, v in ((hx,hy), (0,0), (width,width), (width,0), (0,width)):
                expected = [(u-width/2)*unit, (v-width/2)*unit, 0]
                for i in (2,1,0):
                    expected = rotate(expected, i, angles[i])
                expected = rotate([a+b for a,b in zip(expected, translation)], 0, -90)
                expected[2] -= .13*16
                expected = rotate(expected, 0, TOOL_BIND)
                expected[0] *= -1
                actual = [(u-hx)*unit, (v-hy)*unit, 0]
                for i, angle in enumerate((-x,y,-z)):
                    actual = rotate(actual, i, angle)
                for a,b,c in zip(expected, actual, shift):
                    self.assertAlmostEqual(a, b+c, places=5, msg=family)

    def test_perspectives(self):
        self.assertEqual(set(HELD_POSES), set(HANDLES))
        for family, poses in HELD_POSES.items():
            self.assertEqual(set(poses), {"world", "view"})
            self.assertNotEqual(poses["world"], poses["view"])
            for angles, offset in poses.values():
                self.assertEqual(len(angles), 3)
                self.assertLessEqual(max(map(abs, offset)), 1)
        self.assertEqual(HELD_POSES["glove"]["view"][0], [0, 0, 0])

    def test_punch(self):
        for hand, sign in (("rightarm", -1), ("leftarm", 1)):
            position, rotation = arm_motion("combat/fist_auto1", hand, sign*.3, .05, .02, 60, 90, 80)
            self.assertGreater(position[0]*sign, 0)
            self.assertGreater(position[2], 3)
            self.assertLessEqual(max(map(abs, rotation)), 6)
            for v in arm_motion("combat/fist_auto1", hand, 0, 0, 0, 0, 0, 0):
                self.assertEqual(v, (0, 0, 0))

    def test_stance_clock(self):
        def clip(stamps):
            return {"bones": {joint: {"rotation": {t: [i, 0, 0] for i, t in enumerate(stamps)}}
                    for joint in ("rightarm", "leftarm", "rightitem", "leftitem", "rightleg", "leftleg")}}
        run = clip(["0", ".25", ".5"])
        hold = clip(["0", ".6", "1.2", "1.8", "2.4"])
        hold["bones"]["rightitem"]["position"] = {t: [i, -i, 2*i] for i, t in
            enumerate(hold["bones"]["rightitem"]["rotation"])}
        mixed = mix_stance(run, hold)
        self.assertEqual(mixed["bones"]["rightitem"]["position"][".25"], [2, -2, 4])
        self.assertNotIn("position", run["bones"]["rightitem"])
        for part in mixed["bones"].values():
            self.assertEqual(list(part["rotation"]), ["0", ".25", ".5"])
        self.assertEqual(mixed["bones"]["rightarm"]["rotation"][".25"], [2, 0, 0])
        self.assertEqual(mixed["bones"]["leftleg"], run["bones"]["leftleg"])

    def test_one_arm_masks(self):
        rows = [{"livingmotion": "ALL", "type": "arms"}, {"livingmotion": "SWIM", "type": "right_arms"}]
        self.assertEqual(stance_sides(rows, "walk"), ("right", "left"))
        sides = stance_sides(rows, "swim")
        self.assertEqual(sides, ("right",))
        def pose(degrees):
            return {"bones": {s+p: {"rotation": {"0": [degrees]*3, "1": [degrees]*3}}
                              for s in ("right", "left") for p in ("arm", "forearm", "item")}}
        gait, hold = pose(1), pose(2)
        mixed = mix_stance(gait, hold, sides=sides)
        for joint, curve in mixed["bones"].items():
            self.assertEqual(curve, (gait if joint.startswith("left") else hold)["bones"][joint])

    def test_sub_filtered_sprite(self):
        def chunk(tag, content):
            return len(content).to_bytes(4, "big") + tag + content + bytes(4)
        header = (2).to_bytes(4, "big")*2 + bytes([8, 6, 0, 0, 0])
        # Opaque, transparent, then a new scanline with two opaque pixels.
        row = bytes([1, 0, 0, 0, 255, 0, 0, 0])
        stream = zlib.compress(row + bytes([1]) + row + bytes([0]))
        png = bytes(8) + chunk(b"IHDR", header) + chunk(b"IDAT", stream)
        self.assertEqual(silhouette(png, 2), {(0, 0), (0, 1), (1, 1)})
        with self.assertRaises(ValueError):
            silhouette(png, 3)

    def test_modern_grips(self):
        self.assertEqual(set(NEO_HANDLES), set(HANDLES))
        for family, (width, x, y) in NEO_HANDLES.items():
            if family == "glove":
                continue
            scale = width / 16
            cube, = solid_blade(family, [scale, scale, 1], {(int(x), width-1-int(y))}, NEO_HANDLES)
            self.assertEqual(cube["size"], [1, 1, 1])
            for pivot, origin in zip([0, 24, 0], cube["origin"]):
                self.assertLessEqual(origin, pivot)
                self.assertLessEqual(pivot, origin+1)

    def test_mob_joints(self):
        from mob_rig import JOINTS, STRIDE_JOINTS, armor_models, mob_models
        models = {m["description"]["identifier"]: m for m in
                  mob_models()["minecraft:geometry"]+armor_models()["minecraft:geometry"]}
        self.assertEqual(len(models), 20)
        pivots = {name: pivot for name, _, _, pivot in JOINTS}
        self.assertLess({name for name, *_ in STRIDE_JOINTS}, pivots.keys())
        for name, model in models.items():
            bones = {b["name"].lower(): b for b in model["bones"]}
            self.assertEqual(len(bones), len(model["bones"]), name)
            for joint, pivot in pivots.items():
                self.assertEqual(bones[joint]["pivot"], [round(v, 5) for v in pivot], (name, joint))
            for bone in bones.values():
                if "parent" in bone:
                    self.assertIn(bone["parent"].lower(), bones)
                for cube in bone.get("cubes", ()):
                    self.assertTrue(all(v > 0 for v in cube["size"]), (name, bone["name"]))
                    if isinstance(cube["uv"], list):
                        continue
                    for face in cube["uv"].values():
                        for axis, limit in enumerate((model["description"]["texture_width"],
                                                      model["description"]["texture_height"])):
                            a = face["uv"][axis]
                            b = a+face["uv_size"][axis]
                            self.assertTrue(-1e-4 <= min(a, b) and max(a, b) <= limit+1e-4, (name, bone["name"], face))
        # At rest the two halves of a limb must rebuild the vanilla cube.
        bones = {b["name"]: b for b in models["geometry.zombie.v1.8"]["bones"]}
        for upper, lower, y0, y1, row in (("rightArm","rightForearm",12,24,20), ("leftLeg","leftShin",0,12,20),
                                          ("body","abdomen",12,24,20)):
            top, low = bones[upper]["cubes"][0], bones[lower]["cubes"][0]
            self.assertAlmostEqual(low["origin"][1], y0)
            self.assertAlmostEqual(low["origin"][1]+low["size"][1], top["origin"][1], 4)
            self.assertAlmostEqual(top["origin"][1]+top["size"][1], y1, 4)
            front = top["uv"]["north"]
            self.assertEqual(front["uv"][1], row)
            self.assertAlmostEqual(front["uv"][1]+front["uv_size"][1], low["uv"]["north"]["uv"][1], 4)
            self.assertAlmostEqual(low["uv"]["north"]["uv"][1]+low["uv"]["north"]["uv_size"][1], row+12, 4)

    def test_mob_armor_pose_bindings(self):
        from armor_rig import armor_assets, JOINTED, MOB_SLOTS, PIVOT
        from mob_rig import mob_models
        assets = armor_assets()
        meshes = {m["description"]["identifier"]: m for m in
                  assets["models/entity/epicfight.armor.geo.json"]["minecraft:geometry"]}
        rigs = [{b["name"].lower(): b for b in model["bones"]}
                for model in mob_models()["minecraft:geometry"]]
        common = set.intersection(*(set(rig) for rig in rigs))
        for slot in MOB_SLOTS:
            for tier in ("iron", "chainmail", "diamond", "leather", "netherite", "golden", "copper"):
                item = tier+"_"+slot
                desc = assets["attachables/"+item+".mob.json"]["minecraft:attachable"]["description"]
                owner = desc["item"]["minecraft:"+item]
                self.assertNotIn("minecraft:player", owner)
                for mob in JOINTED:
                    self.assertIn("'minecraft:"+mob+"'", owner)
                mesh = meshes[desc["geometry"]["default"]]
                pieces = {b["name"][3:]: b for b in mesh["bones"]}
                for part in pieces.values():
                    self.assertNotIn("parent", part)
                    self.assertEqual(part["pivot"], PIVOT)
                    self.assertIn(part["binding"].strip("'"), common)
                if slot != "boots":
                    self.assertEqual(pieces["abdomen"]["binding"], "'abdomen'")
                for side in ("left", "right"):
                    if slot == "chestplate":
                        self.assertEqual(pieces[side+"Forearm"]["binding"], "'"+side+"forearm'")
                        continue
                    if slot == "leggings":
                        self.assertEqual(pieces[side+"Hip"]["binding"], "'"+side+"leg'")
                    for part in ("Leg", "Shin", "Knee", "KneeFrontPants"):
                        target = side+part.removesuffix("Pants").lower()
                        self.assertEqual(pieces[side+part]["binding"], "'"+target+"'")
                    shin = pieces[side+"Shin"]["cubes"][0]
                    sole = shin["origin"][1]-PIVOT[1]+rigs[0][side+"shin"]["pivot"][1]
                    self.assertLess(sole, 0)

    def test_drowned_merges_with_stock(self):
        # The stock 1.21.60 model is merged by bone name. A cycle hides the mob.
        from mob_rig import mob_models
        stock = {"jacket": "body", "head": "body", "hat": "head", "rightarm": "body", "rightsleeve": "rightarm",
                 "rightitem": "rightarm", "leftarm": "body", "leftsleeve": "leftarm", "leftitem": "leftarm",
                 "rightleg": "body", "rightpants": "rightleg", "leftleg": "body", "leftpants": "leftleg",
                 "waist": "body"}
        model, = [m for m in mob_models()["minecraft:geometry"]
                  if m["description"]["identifier"] == "geometry.zombie.drowned.v1.16"]
        bones = {b["name"].lower(): b for b in model["bones"]}
        self.assertLessEqual(stock.keys(), bones.keys())
        parents = stock | {n: b["parent"].lower() for n, b in bones.items() if "parent" in b}
        for name in parents:
            seen = set()
            while name in parents:
                self.assertNotIn(name, seen)
                seen.add(name)
                name = parents[name]
        for layer in ("jacket", "rightsleeve", "leftsleeve", "rightpants", "leftpants"):
            self.assertEqual(bones[layer]["cubes"], [])

    def test_robed_mobs_fit_armor(self):
        # Sizes come from Java's zombie_villager, illager and witch meshes.
        from mob_rig import ROBES, VILLAGER_HELMET, armor_models, mob_models
        models = {m["description"]["identifier"]: {b["name"]: b for b in m["bones"]} for m in
                  mob_models()["minecraft:geometry"]+armor_models()["minecraft:geometry"]}
        front = lambda cube: -cube["origin"][2]
        for name, kind in (("geometry.zombie.villager_v2", "zombie_villager"), ("geometry.pillager", "illager"),
                           ("geometry.villager.witch.v1.8", "witch")):
            self.assertEqual([round(front(c), 3) for c in models[name]["body"]["cubes"]], list(ROBES[kind]))
        villager = models["geometry.zombie.villager_v2"]
        chest = models["geometry.player.armor.chestplate"]["body"]["cubes"][0]
        self.assertGreater(front(chest), max(front(c) for c in villager["body"]["cubes"]))
        skull, helmet = villager["head"]["cubes"][0], models[VILLAGER_HELMET]["head"]["cubes"][0]
        top = lambda c: c["origin"][1]+c["size"][1]+c.get("inflate", 0)
        self.assertGreater(top(helmet), top(skull))

    def test_mob_play_speed(self):
        from mob_pack import play_speed
        self.assertEqual(play_speed("biped/combat/mob_dagger_onehand1", .4167, .1), .417)
        self.assertEqual(play_speed("biped/combat/mob_greatsword1", 2.2, .15), 2.2)
        self.assertEqual(play_speed("biped/combat/mob_greatsword_auto2", 1.7167, .1), 1)
        self.assertEqual(play_speed("undead/walk", .7833, 0), 1)

    def test_smithing_names(self):
        from weapon_pack import smithing_names
        raw = {"base": {"item": "a:b"}, "template": {"item": "a:t"}, "addition": {"item": "a:i"},
               "result": {"item": "a:r", "count": 1}}
        self.assertEqual(smithing_names(raw), {"base": "a:b", "template": "a:t", "addition": "a:i", "result": "a:r"})
        raw["result"]["count"] = 2
        with self.assertRaises(ValueError):
            smithing_names(raw)

    def test_mob_clip_keys(self):
        from mob_rig import thin_keys
        curve = {str(i/60): [i*2., 0., 30. if i > 20 else 0.] for i in range(41)}
        kept = thin_keys(curve, .01)
        self.assertEqual(list(kept), [str(i/60) for i in (0, 20, 21, 40)])

    def test_enderman_joint_paths(self):
        from mob_pack import ENDERMAN, enderman_model
        model = enderman_model()["minecraft:geometry"][0]
        bones = {b["name"]: b for b in model["bones"]}
        names = {joint: name for name, joint, _, _ in ENDERMAN}
        self.assertEqual(len(names), 21)
        self.assertEqual(set(bones), set(names.values()))
        for name, _, parent, pivot in ENDERMAN:
            self.assertEqual(bones[name].get("parent"), names.get(parent))
            self.assertEqual(bones[name]["pivot"], pivot)
        self.assertTrue(all(name.startswith("ef_") for name in bones))
        for side in ("ef_left", "ef_right"):
            self.assertEqual(bones[side+"leg"]["parent"], "ef_root")
            self.assertEqual(bones[side+"arm"]["parent"], side+"shoulder")
            self.assertEqual(bones[side+"knee"]["cubes"][0]["origin"][1], 0)
            self.assertEqual(bones[side+"elbow"]["cubes"][0]["origin"][1], 12)
        self.assertEqual(bones["ef_hat"]["parent"], "ef_head")
        self.assertEqual(bones["ef_hat"]["cubes"][0]["uv"], [0, 0])

    def test_ravager_hinges(self):
        from mob_rig import RAVAGER, ravager_model
        geometry = ravager_model()["minecraft:geometry"][0]
        self.assertEqual(geometry["description"]["identifier"], "geometry.ravager")
        bones = {b["name"]:b for b in geometry["bones"]}
        self.assertEqual(len(bones), 19)
        self.assertEqual(len({row[1] for row in RAVAGER}), 19)
        for i in range(4):
            upper, lower, seam = (bones[f"{name}{i}"] for name in ("leg","foot","knee"))
            self.assertEqual(lower["parent"], upper["name"])
            self.assertEqual(seam["parent"], upper["name"])
            self.assertEqual(lower["pivot"], seam["pivot"])
            foot = lower["cubes"][0]
            self.assertEqual(foot["origin"][1], 0)
            self.assertAlmostEqual(foot["size"][1], upper["cubes"][0]["origin"][1])
            self.assertAlmostEqual(foot["size"][1], lower["pivot"][1])

    def test_mob_files(self):
        for path in ("entity/cow.entity.json", "models/entity/pig.geo.json",
                     "animation_controllers/zombie.json"):
            with self.subTest(path=path), self.assertRaises(ValueError):
                self.check(path, {})

    def test_owner(self):
        with self.assertRaises(ValueError):
            self.check("attachables/sword.json", {"minecraft:attachable": {
                "description": {"identifier": "minecraft:iron_sword",
                                "item": {"minecraft:iron_sword": "1.0"}}}})

    def test_shared_names(self):
        with self.assertRaises(ValueError):
            self.check("animations/test.json", {"animations": {"animation.cow.walk": {}}})
        with self.assertRaises(ValueError):
            self.check("render_controllers/test.json",
                       {"render_controllers": {"controller.render.pig": {}}})


    def test_client_pack_identities(self):
        from copy import deepcopy
        from client_layout import valid_pack_pair, PACK_VERSION
        from package_client import UUID as rp_id
        from weapon_pack import BP_ID
        def pack(header_id, module_id, kind, engine):
            return {"format_version": 2,
                    "header": {"uuid": header_id, "version": list(PACK_VERSION),
                               "min_engine_version": engine},
                    "modules": [{"uuid": module_id, "type": kind,
                                 "version": list(PACK_VERSION)}]}
        bp = pack(BP_ID, "a8e553b3-c09a-422f-bccf-2cc89ec95be1", "data", [1, 21, 90])
        rp = pack(rp_id, "dd0d82b4-e2bf-4430-adf7-c48196675a49", "resources", [1, 21, 0])
        bp["dependencies"] = [{"uuid": rp_id, "version": list(PACK_VERSION)}]
        self.assertTrue(valid_pack_pair(bp, rp))
        for side, label, edit in (
            (0, "missing header UUID", lambda p: p["header"].pop("uuid")),
            (0, "duplicate header UUID", lambda p: p["header"].update(uuid=rp_id.upper())),
            (0, "invalid UUID", lambda p: p["header"].update(uuid="not-a-uuid")),
            (0, "nil UUID", lambda p: p["header"].update(uuid="00000000-0000-0000-0000-000000000000")),
            (0, "missing engine", lambda p: p["header"].pop("min_engine_version")),
            (1, "invalid engine", lambda p: p["header"].update(min_engine_version=[1, True, 0])),
            (0, "wrong module", lambda p: p["modules"][0].update(type="resources")),
            (1, "wrong module", lambda p: p["modules"][0].update(type="data")),
            (1, "missing module UUID", lambda p: p["modules"][0].pop("uuid")),
            (1, "same pack UUID", lambda p: p["modules"][0].update(uuid=rp_id)),
            (1, "shared module UUID", lambda p: p["modules"][0].update(uuid=bp["modules"][0]["uuid"])),
            (0, "no modules", lambda p: p.update(modules=[])),
            (1, "extra module", lambda p: p["modules"].append(dict(p["modules"][0]))),
            (0, "wrong manifest format", lambda p: p.update(format_version=1)),
        ):
            with self.subTest(label=label):
                pair = deepcopy([bp, rp])
                edit(pair[side])
                self.assertFalse(valid_pack_pair(*pair))


if __name__ == "__main__":
    unittest.main()
