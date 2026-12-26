"""Check the jointed player pack for gait, camera and grip regressions."""
import json
import math
import re
import sys
import zipfile


from pose_math import vector, move, transform, apply


def distance(point, cube):
    relative = move(point, cube["origin"], -1)
    return math.hypot(*(max(-x, x-size, 0) for x, size in zip(relative, cube["size"])))


def dot(a, b):
    return sum(x*y for x, y in zip(a, b))


def cross(a, b):
    x, y, z = a
    u, v, w = b
    return (y*w-z*v, z*u-x*w, x*v-y*u)


def bounds(cube):
    half = [v*.5 for v in cube["size"]]
    return move(cube["origin"], half), [v+cube.get("inflate", 0) for v in half]


def touches(chain, mesh, hand, hand_chain=()):
    # Transform the palm into weapon space. Test the three face normals
    # from each box and the nine edge pairs. A pole can slide through
    # the palm during a thrust, so use the full solid mesh.
    centre, radius = bounds(hand)
    def in_weapon(local):
        return apply(apply(local, hand_chain), chain, inverse=True)

    point = in_weapon(centre)
    axes = ((1, 0, 0), (0, 1, 0), (0, 0, 1))
    palm = [move(in_weapon(move(centre, v)), point, -1) for v in axes]
    normals = [*axes, *palm, *(cross(i, j) for i in axes for j in palm)]
    limits = [(n, dot(radius, [abs(dot(v, n)) for v in palm]), list(map(abs, n))) for n in normals]
    for origin, extents in mesh:
        delta = move(origin, point, -1)
        if all(abs(dot(delta, n)) <= reach+dot(extents, absolute)+1.e-6 for n, reach, absolute in limits):
            return True
    return False


def check_attachments(clips, rig, models):
    # The attachable pivot is at (0, 24, 0). Match it to the local
    # wrist before comparing the world attachable to the hand geometry.
    for model in models:
        family = model["description"]["identifier"].split(".")[-1]
        if family == "glove":
            continue
        bone, = model["bones"]
        pose = clips["held."+family+".world"][bone["name"]]
        for side, prefix in (("right", "efblade_"), ("left", "efoff_")):
            if side == "left" and family not in ("sword", "dagger"):
                continue
            blade = rig[prefix+family]
            pivot = move(rig[side+"item"]["pivot"], pose["position"])
            if math.dist(blade["pivot"], pivot) > 1.e-5 or blade["rotation"] != pose["rotation"]:
                raise ValueError((family, side, "world grip differs"))
            offset = move(pivot, bone["pivot"], -1)
            for a, b in zip(bone["cubes"], blade["cubes"], strict=True):
                if a["size"] != b["size"] or math.dist(move(a["origin"], offset), b["origin"]) > 1.e-5:
                    raise ValueError((family, side, "world mesh differs"))


def check_equipment_size(archive, base, animations):
    # A HUD paper doll can overwrite ef_local just before the world pass.
    # Check each tier and both cameras against the equipment owner flag.
    families = set()
    count = 0
    for path in archive.namelist():
        if path != base+"attachables/shield.entity.json" and (
                not path.startswith(base+"attachables/epicfight.") or not path.endswith(".json")):
            continue
        desc = json.loads(archive.read(path))["minecraft:attachable"]["description"]
        family = desc["geometry"]["default"].split(".")[-1]
        if family in ("glove", "trident"):
            continue
        if family == "shield":
            from weapon_pack import shield_attachment
            if desc != shield_attachment():
                raise ValueError((path, "unexpected shield camera gate"))
            continue
        gates = {k: v for row in desc["scripts"]["animate"] for k, v in row.items()}
        owner = "(!q.is_in_ui && c.owning_entity->v.ef_equipment)"
        from weapon_pack import MELEE_MOBS, OWNER, held_owner
        if desc["item"][desc["identifier"]] != held_owner(desc["identifier"]):
            raise ValueError((path, "unexpected owners"))
        if held_owner(desc["identifier"]) != OWNER:
            assert all("'minecraft:"+name+"'" in desc["item"][desc["identifier"]] for name in MELEE_MOBS)
            owner = f"(!{OWNER} || {owner})"
        for camera, condition in (("world", "!c.is_first_person"), ("view", "c.is_first_person")):
            for prefix, mode in (("", owner), ("build_", "!"+owner)):
                key = prefix+camera
                if gates.get(key) != condition+" && "+mode:
                    raise ValueError((path, key, "unstable equipment mode"))
                track = animations[desc["animations"][key]]["bones"]["epicfight_grip"]
                scale = track.get("scale", [1]*3)
                if not prefix and scale != [1]*3:
                    raise ValueError((path, key, "combat mesh scaled twice"))
                if not all(math.isfinite(v) and v > 0 for v in scale):
                    raise ValueError((path, key, "invalid scale"))
            count += 1
        families.add(family)
    if not {"greatsword", "spear", "tachi", "bokken", "longsword", "sword", "dagger", "uchigatana"} <= families:
        raise ValueError(("Missing weapon families", families))
    # A scale on a parent changes the rendered length even if the item is rigid.
    chain = {"root", "waist", "body"}
    chain.update(side+part for side in ("left", "right") for part in ("arm", "forearm", "item"))
    for name, clip in animations.items():
        for joint, channel in clip.get("bones", {}).items():
            if joint.lower() not in chain or "scale" not in channel:
                continue
            if name == "animation.epicfight.living.climb" and joint == "rightitem":
                # Climbing moves the item to the back and hides the wrist copy.
                if channel["scale"] == ["((v.ef_back ?? 0) && (v.ef_slot ?? -1) >= 0) ? 0.0 : 1.0"] * 3:
                    continue
            values = channel["scale"]
            for scale in values.values() if isinstance(values, dict) else (values,):
                if scale != [1]*3:
                    raise ValueError((name, joint, "weapon parent scales during playback", scale))
    print("Equipment camera checks", count, "families", len(families))


def loadouts():
    moves = {"uchigatana": ("battojutsu", "battojutsu_dash", "battojutsu.draw", "battojutsu_dash.draw"),
             "tachi": ("rushing_tempo1", "rushing_tempo2", "rushing_tempo3"),
             "longsword": ("sharp_stab",),
             "greatsword": ("greatsword_slam", "steel_whirlwind", "steel_whirlwind_charging"),
             "dagger": ("eviscerate_first", "eviscerate_second", "blade_rush_combo1",
                        "blade_rush_combo2", "blade_rush_combo3", "blade_rush_execute",
                        "blade_rush_failed", "blade_rush_try"),
             "spear": ("grasping_spire_first", "grasping_spire_second", "heartpiercer"),
             "trident": ("tsunami", "tsunami_reinforced", "wrathful_lighting"),
             "sword": ("sweeping_edge", "dancing_edge", "the_guillotine")}
    return {"skill."+move: family for family, names in moves.items() for move in names}


# NeoForge 21.17.3.1. Centre and unit X, Y and Z in forearm space.
# Derived independently from the BIPED bind, Tool_R transform at
# t - 0.1, RenderItemBase and the thirdperson_righthand display.
SPEAR_DRAW = {
    .400000: ((-6.35323, 15.76081, -3.85155), (-7.24251, 15.69841, -4.30464),
              (-6.66615, 15.12131, -3.14932), (-6.68680, 16.52707, -3.30238)),
    .404167: ((-5.96803, 15.99375, -4.29391), (-6.92394, 15.88812, -4.56792),
              (-6.12267, 15.38157, -3.51846), (-6.21768, 16.77738, -3.72505)),
    .408333: ((-5.45114, 16.27140, -4.82092), (-6.43672, 16.13154, -4.91609),
              (-5.44755, 15.69165, -4.00613), (-5.62027, 17.07410, -4.24902)),
}


def spear_reference(name, stamp, chain, pivot):
    if name != "combat.spear_twohand_airslash" or stamp not in SPEAR_DRAW:
        return False
    # The 40 px sprite has its handle at (18.5, 18.5).
    centre = move(pivot, (1.5, 1.5, 0))
    axes = ((0, 0, 0), (1, 0, 0), (0, 1, 0), (0, 0, 1))
    return all(math.dist(apply(move(centre, delta), chain), point) < .003
               for delta, point in zip(axes, SPEAR_DRAW[stamp], strict=True))


def contacts(clips, rig, first):
    special = loadouts()
    meshes = {k: [bounds(c) for c in b["cubes"]] for k, b in rig.items()
              if k.startswith(("efblade_", "efoff_"))}
    checked = 0
    sleeve_only, separated = [], []
    missing = special.keys()-clips.keys()
    if missing:
        raise ValueError(("missing skills", sorted(missing)))
    for name, tracks in clips.items():
        family = special.get(name)
        if name.startswith("combat."):
            family = name.split(".")[1].split("_")[0]
            if family in ("tool", "axe"):
                family = "sword"
        if name in ("sword_1", "sword_2", "sword_3", "sword_4"):
            family = "sword"
        if not family or "efblade_"+family not in meshes:
            continue
        sides = [("right", "efblade_"+family)]
        paired = "_dual_" in name or name.startswith("skill.blade_rush_") or name == "skill.dancing_edge"
        if family == "sword" and not paired and not name.startswith(("combat.axe", "combat.tool", "skill.the_guillotine")):
            sides.append(("right", "efblade_bokken"))
        if paired:
            sides.append(("left", "efoff_"+family))
        for side, blade in sides:
            arm = side+"forearm"
            palm = rig[arm]["cubes"][0]
            sleeve = rig[side+"lowersleeve"]["cubes"][0]
            for time in tracks["rightleg"]["rotation"]:
                chain = transform(rig, tracks, blade, time, first, stop=arm)
                checked += 1
                if not touches(chain, meshes[blade], palm):
                    if not spear_reference(name, float(time), chain, rig[blade]["pivot"]):
                        raise ValueError((name, side, time, "unexplained weapon separation"))
                    if touches(chain, meshes[blade], sleeve):
                        sleeve_only.append(float(time))
                    else:
                        separated.append(float(time))
    if checked < 6934:
        raise ValueError(("grip coverage changed", checked))
    print("First" if first else "Third", "person grip samples", checked,
          "spear sleeve contact", sleeve_only, "source separation", separated)


def check_gloves(animations, rig):
    # With no relative channel, containment in forearm space holds for
    # every elbow angle and does not depend on the held-item transform.
    for side, name in (("right", "efblade_glove"), ("left", "efoff_glove")):
        parent = side+"forearm"
        sleeve = side+"lowersleeve"
        if any(rig[n]["parent"].lower() != parent for n in (name, sleeve)):
            raise ValueError(f"{side} glove or sleeve detached from the forearm")
        if any(b.lower() in (name, sleeve) for a in animations.values() for b in a["bones"]):
            raise ValueError(f"{side} glove or sleeve moves independently")
        glove, = rig[name]["cubes"]
        chain = transform(rig, {}, name, None, True, stop=parent)
        # Check the whole cross-section at the fingertips and at the
        # middle of the fist, with the outer skin layer enabled.
        for part in (parent, sleeve):
            cube = rig[part]["cubes"][0]
            pad = cube.get("inflate", 0)
            w, _, d = cube["size"]
            for x in (-pad, w+pad):
                for y in (-pad, 2):
                    for z in (-pad, d+pad):
                        point = move(cube["origin"], (x, y, z))
                        if distance(apply(point, chain, inverse=True), glove) > 1.e-6:
                            raise ValueError(f"{part} protrudes from glove")


def check_rest(animations, rig):
    bones = animations["living.sleep"]["bones"]
    neck = rig["head"]["pivot"]
    shift = bones["root"]["position"]
    distance = float(shift[0].split()[0])
    if shift[2].split()[0] != shift[0].split()[0] or bones["root"]["rotation"][0] != 0:
        raise ValueError("Sleep applied a second pitch or inconsistent bed offset")
    breathing = []
    for t in bones["waist"]["position"]:
        point = apply(neck, transform(rig, bones, "head", t, False))
        breathing.append(point[1]+shift[1])
        if abs(point[0]) > .15 or abs(point[2]+distance-neck[1]) > .1:
            raise ValueError(("Sleeping neck moved off pillow", t, point))
    if abs(breathing[0]) > .01 or not .01 < max(breathing)-min(breathing) < .5:
        raise ValueError("Unexpected bed height or missing breathing cycle")
    death = animations["living.death"]
    if "ef_fallen" in death["blend_weight"] or "ef_fallen" not in animations["living.idle"]["blend_weight"]:
        raise ValueError("Death layer competes with idle")
    pose = death["bones"]
    from itertools import product
    for t in pose["waist"]["position"]:
        chain = transform(rig, pose, "head", t, False)
        cube = rig["head"]["cubes"][0]
        corners = product(*[(x, x+w) for x, w in zip(cube["origin"], cube["size"])])
        if min(apply(v, chain)[1] for v in corners) < -.001:
            raise ValueError(("Death pose head intersects floor", t))
    if apply([0, 28, 0], chain)[1] > 8:
        raise ValueError("Death pose did not settle on the ground")
    recoil = animations["combat.player_hit"]
    for joint in ("head", "body", "leftforearm", "rightforearm", "leftshin", "rightshin"):
        curve = recoil["bones"][joint]["rotation"]
        if list(map(float, curve)) != [0., .05, .083] or curve["0.0"] != curve["0.05"]:
            raise ValueError(("Unexpected stagger link", joint))
        if max(map(abs, curve["0.083"])) < 1:
            raise ValueError(("Missing joint recoil", joint))
    for name in ("living.landing", "combat.hit_on_mount", "living.death", "combat.player_hit", "combat.player_hit_long"):
        clip = animations[name]
        if clip["loop"] != "hold_on_last_frame" or "head" not in clip["bones"]:
            raise ValueError(("Incomplete player reaction", name))


def check_dodge(animations, rig, armor):
    from itertools import product
    shells = {}
    for model in armor:
        if not model["description"]["identifier"].endswith((".helmet", ".chestplate", ".chestplate.slim")):
            continue
        for part in model["bones"]:
            name = part["name"][3:].lower()
            if name.endswith("elbow"):
                continue
            center, size = bounds(part["cubes"][0])
            center = move(move(center, part["pivot"], -1), rig[name]["pivot"])
            shells.setdefault(name, []).extend(product(*[(c-d,c+d) for c,d in zip(center,size)]))
    if not {"hat", "rightforearm", "leftforearm"} <= shells.keys():
        raise ValueError("Missing roll contact surfaces")
    for direction in ("forward", "backward"):
        clip = animations["skill.roll_"+direction]
        tracks = clip["bones"]
        times = list(tracks["waist"]["position"])
        if "head" not in tracks or abs(float(times[-1])-.7333) > .0002:
            raise ValueError((direction, "missing head tuck or link"))
        inverted = False
        # Check the in-between frames independently of the exporter's
        # eighth-interval probes, including the middle of each interval.
        samples = times + [(a,b,i/12) for a,b in zip(times,times[1:]) for i in range(1,12)]
        for t in samples:
            for name, points in shells.items():
                chain = transform(rig, tracks, name, t, False)
                lowest = min(apply(p, chain)[1] for p in points)
                if lowest < -.001:
                    raise ValueError((direction, t, name, "armor through floor", lowest))
            head = transform(rig, tracks, "head", t, False)
            cube = rig["head"]["cubes"][0]
            for p in product(*[(x, x+w) for x, w in zip(cube["origin"], cube["size"])]):
                if apply(p, head)[1] < -.001:
                    raise ValueError((direction, t, "head through floor"))
            feet = [apply([x, 0, 0], transform(rig, tracks, side+"shin", t, False))[1]
                    for x, side in ((-1.9, "right"), (1.9, "left"))]
            inverted |= min(feet) > apply([0, 28, 0], head)[1]+12
        if not inverted:
            raise ValueError((direction, "incomplete roll"))


def check_idle_hips(clip, rig, armor):
    # Test the added joint separately from the thigh itself, whose upper
    # edge rotates with the leg in both source meshes.
    plates = {m["description"]["identifier"].split(".")[-1]:
              {b["name"][3:].lower(): b for b in m["bones"]} for m in armor}
    hem = plates["chestplate"]["abdomen"]
    center, extent = bounds(hem["cubes"][0])
    center = move(move(center, hem["pivot"], -1), rig["abdomen"]["pivot"])
    minimum = math.inf
    for side in ("left", "right"):
        name = side+"hip"
        hip = plates["leggings"][name]
        radius = max(math.hypot(*bounds(c)[1]) for c in hip["cubes"])
        for stamp in clip["waist"]["position"]:
            pivot = apply(rig[name]["pivot"], transform(rig, clip, name, stamp, False))
            local = apply(pivot, transform(rig, clip, "abdomen", stamp, False), True)
            gap = min(extent[i]-abs(local[i]-center[i])-radius for i in (0, 2))
            if gap <= 0:
                raise ValueError((side, stamp, "hip core outside chestplate", gap))
            minimum = min(minimum, gap)
    print("Idle hip clearance in pixels", round(minimum, 4))


def check_ceiling(animations, rig, helmet):
    from itertools import product
    from player_rig import support_height
    # Check the packaged outer helmet in the wearer's local coordinates.
    hat, = [b for b in helmet["bones"] if b["name"] == "ef_hat"]
    center, extents = bounds(hat["cubes"][0])
    center = move(move(center, hat["pivot"], -1), rig["hat"]["pivot"])
    corners = list(product(*[(v-d, v+d) for v, d in zip(center, extents)]))
    count = 0
    for name, clip in animations.items():
        if not name.endswith((".sneak", ".kneel")):
            continue
        tracks = clip["bones"]
        for stamp in tracks["waist"]["position"]:
            for key in ("waist", "head"):
                pitch = tracks[key]["rotation"][stamp][0]
                if not str(pitch).startswith("((v.is_first_person ?? 0) || !(v.ef_low ?? 0)) ? "):
                    raise ValueError((name, key, stamp, "missing low ceiling condition"))
            # The first branch retains the open-air angle in either camera.
            high, low = [transform(rig, tracks, "hat", stamp, first) for first in (True, False)]
            if abs(sum(a[0] for _, _, a in high) - sum(a[0] for _, _, a in low)) > .001:
                raise ValueError((name, stamp, "crouch changed head angle"))
            peak = max(apply(corner, low)[1] for corner in corners)
            floor = min(support_height(tracks, stamp, side) for side in ("left", "right"))
            if peak >= 24 or abs(floor) > .001:
                raise ValueError((name, stamp, "crouch outside opening", floor, peak))
            count += 1
    if not count:
        raise ValueError("Missing low crouch poses")
    print("Low ceiling crouch samples", count)


def check_crouch(animations, rig, first):
    # Use the actual static meshes and both local camera branches. Include
    # shared fallback stances, mirrored blades and the drawn katana walk.
    samples = 0
    for name, clip in animations.items():
        if not name.endswith((".sneak", ".kneel")) and name != "living.walk_uchigatana":
            continue
        family = name.split(".")[1]
        hands = {"dual": ("dagger", "sword"), "longsword": ("longsword",),
                 "liechtenauer": ("longsword",), "greatsword": ("greatsword",),
                 "tachi": ("tachi",), "uchigatana": ("uchigatana",),
                 "uchigatana_sheath": ("uchigatana",), "walk_uchigatana": ("uchigatana",)}
        families = hands.get(family, ("sword", "dagger", "bokken", "spear", "trident"))
        if family == "crossbow" or family in ("map_mainhand", "map_twohand"):
            continue
        tracks = clip["bones"]
        for part in families:
            for side in (("right", "left") if family == "dual" else ("right",)):
                blade = ("efblade_" if side == "right" else "efoff_")+part
                palm = rig[side+"forearm"]["cubes"][0]
                mesh = [bounds(c) for c in rig[blade]["cubes"]]
                for stamp in tracks["rightleg"]["rotation"]:
                    chain = transform(rig, tracks, blade, stamp, first, stop=side+"forearm")
                    if not touches(chain, mesh, palm):
                        raise ValueError((name, side, part, stamp, "crouch grip outside palm"))
                    samples += 1
    if samples < 1000:
        raise ValueError("Missing crouch poses")
    print("First" if first else "Third", "person crouch grip samples", samples)


def check(animations, rig, first):
    steps = contacts = 0
    clearance = math.inf
    for name, animation in animations.items():
        tracks = animation["bones"]
        gait = name.endswith(("walk", "run")) or name.startswith(("living.walk_", "living.run_"))
        tachi = name.startswith(("combat.tachi_", "skill.rushing_tempo")) or name in (
            "living.hold_tachi", "layer.tachi.walk", "layer.tachi.run")
        if not tachi and not (gait and animation.get("loop") is True):
            continue
        times = tracks["rightleg"]["rotation"]
        if gait:
            steps += 1
            for leg in ("leftleg", "rightleg"):
                angles = [vector(tracks[leg]["rotation"][t], first)[0] for t in times]
                if max(angles)-min(angles) < 20:
                    raise ValueError((name, leg, "no stride"))
        for time in times:
            for side in ("right", "left"):
                transform(rig, tracks, side+"item", time, first)
            if name == "living.run_greatsword":
                blade = "efblade_greatsword"
                chain = transform(rig, tracks, blade, time, first)
                eye = apply([0, 26.72, 0], chain, inverse=True)
                clearance = min(clearance, *(distance(eye, c) for c in rig[blade]["cubes"]))
            if tachi:
                blade = "efblade_tachi"
                chain = transform(rig, tracks, blade, time, first, stop="rightforearm")
                palm = rig["rightforearm"]["cubes"][0]
                # The tachi's handle is the diagonal through its pivot.
                grip = rig[blade]["pivot"]
                samples = [move(grip, [i/2, i/2, 0]) for i in range(-5, 6)]
                hits = sum(distance(apply(p, chain), palm) == 0 for p in samples)
                if not hits:
                    raise ValueError((name, time, "handle outside palm"))
                contacts += 1
    print("First" if first else "Third", "person:", steps, "gaits,", contacts,
          "tachi keys, minimum eye to greatsword surface", round(clearance, 3), "pixels")
    if steps < 28 or not contacts or not math.isfinite(clearance) or (first and clearance < 2):
        raise ValueError("Incomplete gait set or unsafe sprint pose")


def check_trident_layers(archive, base):
    # Mesh checks alone cannot tell whether the stock pole is also visible.
    player = json.loads(archive.read(base+"entity/player.entity.json"))["minecraft:client_entity"]["description"]
    if player["scripts"]["variables"].get("variable.ef_shield_wrist") != "public":
        raise ValueError("Held items cannot read the combat camera state")
    # Validate each attachable separately, including material variants.
    # The 28 vanilla tools use Bedrock's native sprite pass instead.
    held = set()
    for path in archive.namelist():
        if not path.startswith(base+"attachables/"):
            continue
        desc = json.loads(archive.read(path))["minecraft:attachable"]["description"]
        name = desc["identifier"]
        if name.endswith(".player"):
            continue
        owners = desc.get("item", {})
        if isinstance(owners, dict) and owners and not any("'minecraft:player'" in rule for rule in owners.values()):
            continue  # Mob grips never reach the player's camera.
        stock = next(iter(desc["render_controllers"][0].values()))
        if "c.owning_entity->v.ef_shield_wrist" not in stock:
            raise ValueError(("Stock weapon can overlap the first-person wrist", name))
        held.add(name)
    if len(held) != 44:
        raise ValueError(("Unexpected weapon attachables", sorted(held)))
    item = json.loads(archive.read(base+"attachables/epicfight.trident.json"))["minecraft:attachable"]["description"]
    select, = (s for s in player["scripts"]["pre_animation"] if "'minecraft:trident'" in s)
    index = int(select.split(" ? ")[1].split(" : ")[0])
    gate, = (r["controller.render.epicfight.wrist"] for r in player["render_controllers"]
             if "controller.render.epicfight.wrist" in r)
    if (not select.startswith("v.ef_slot = v.ef_local && ") or
            f"|| v.ef_slot == {index}) && !q.is_invisible" not in gate or
            player["textures"][f"ef_weapon_{index}"] != "textures/entity/trident"):
        raise ValueError("Combat trident missing from a camera")
    stock, = item["render_controllers"]
    if (item["geometry"]["default"] != "geometry.trident" or
            stock["controller.render.item_default"] !=
            "c.is_first_person ? !(c.owning_entity->v.ef_shield_wrist || c.owning_entity->v.epicfight_rig) : (q.is_in_ui || !(c.owning_entity->v.ef_equipment))"):
        raise ValueError("Stock trident may overlap the combat wrist")


def check_java_dimensions(models, animations, reference):
    # Epic Fight's FirstPersonRenderer installs PatchedItemInHandLayer.
    # RenderItemBase uses THIRD_PERSON_RIGHT_HAND even in that layer.
    count = 0
    with zipfile.ZipFile(reference) as jar:
        for model in models:
            desc = model["description"]
            family = desc["identifier"].split(".")[-1]
            if family in ("glove", "trident"):
                continue
            # The vanilla handheld parent uses different scales in each view.
            display, first = [.85]*3, [.68]*3
            if family != "sword":
                obj = json.loads(jar.read("assets/epicfight/models/item/"+family+".json"))
                transforms = obj.get("base", obj)["display"]
                display = transforms["thirdperson_righthand"]["scale"]
                first = transforms["firstperson_righthand"]["scale"]
            for cube in model["bones"][0]["cubes"]:
                du, dv = cube["uv"]["north"]["uv_size"]
                x, y, z = cube["size"]
                actual = [x*desc["texture_width"]/(16*du), y*desc["texture_height"]/(16*dv), z]
                if math.dist(display, actual) > .00001:
                    raise ValueError((family, "combat dimensions", display, actual))
                count += 1
            for camera, expected in (("world", display), ("view", first)):
                key = "animation.epicfight.held."+family+".build_"+camera
                correction = animations[key]["bones"]["epicfight_grip"]["scale"]
                actual = [a*b for a,b in zip(display, correction, strict=True)]
                if math.dist(actual, expected) > .00001:
                    raise ValueError((family, camera, "build correction", expected, actual))
    if count == 0:
        raise ValueError("No held meshes compared")
    print("Java weapon columns", count)


def check_owner_expressions(archive, base):
    def check(value):
        if isinstance(value, dict):
            for child in value.values():
                check(child)
        elif isinstance(value, list):
            for child in value:
                check(child)
        elif isinstance(value, str) and "c.owning_entity->" in value:
            if "->(" in value or re.search(r"->\s*[vq]\.\w+\s*\?\?", value):
                raise ValueError((path, "fallback outside owner context", value))
            depth = 0
            for token in value:
                depth += (token == "(") - (token == ")")
                if depth < 0:
                    break
            if depth:
                raise ValueError((path, "unbalanced owner expression", value))

    for path in archive.namelist():
        if path.startswith((base+"attachables/", base+"render_controllers/")) and path.endswith(".json"):
            check(json.loads(archive.read(path)))


def main(path, reference=None):
    base = "resource_packs/EpicFight/"
    with zipfile.ZipFile(path) as archive:
        check_owner_expressions(archive, base)
        check_trident_layers(archive, base)
        animations = json.loads(archive.read(base+"animations/epicfight.animation.json"))["animations"]
        for name in ("combat.trident_auto1", "combat.trident_auto2", "combat.trident_auto3",
                     "skill.tsunami", "skill.tsunami_reinforced"):
            head = animations["animation.epicfight."+name]["bones"]["head"]["rotation"]
            if len({tuple(pose) for pose in head.values()}) < 2:
                raise ValueError(f"Missing authored trident head motion in {name}")
        check_equipment_size(archive, base, animations)
        model = json.loads(archive.read(base+"models/entity/epicfight.player.geo.json"))
        models = json.loads(archive.read(base+"models/entity/epicfight.held.geo.json"))
        if reference:
            check_java_dimensions(models["minecraft:geometry"], animations, reference)
        armor = json.loads(archive.read(base+"models/entity/epicfight.armor.geo.json"))
        # Only the combat meshes use the jointed rig. Build armour binds to vanilla bones.
        combat = [m for m in armor["minecraft:geometry"]
                  if m["description"]["identifier"].startswith("geometry.epicfight.armor.")]
        helmet, = [m for m in combat if m["description"]["identifier"].endswith(".helmet")]
        resources = "mods/EpicFightLeviLamina/resources/"
        default = archive.read(resources+"jointed.flag")
        shapes = model["minecraft:geometry"]
        labels = {"geometry.epicfight.player": "classic", "geometry.epicfight.player.slim": "slim"}
        if len(shapes) != 2 or {shape["description"]["identifier"] for shape in shapes} != labels.keys():
            raise ValueError("Expected both player widths")
        for index, shape in enumerate(shapes):
            width = labels[shape["description"]["identifier"]]
            surface = archive.read(resources+width+".bounds")
            if index == 0 and surface != default:
                raise ValueError("Default trail surfaces disagree with the fallback model")
            print("Checking", width)
            rig = {b["name"].lower(): b for b in shape["bones"]}
            check_idle_hips(animations["animation.epicfight.living.idle"]["bones"], rig, combat)
            check_width(shape, surface.decode().splitlines(), animations, models, helmet, combat)


def check_item_socket(tracks, rig):
    # Check the stock renderer's target in forearm space. Two-handed maps
    # intentionally put the socket between both palms.
    climb = tracks["living.climb"]
    for side, sign in (("right", -1), ("left", 1)):
        item = side+"item"
        pivot = rig[item]["pivot"]
        positions = [apply(pivot, transform(rig, climb, item, stamp, False, "body"))
                     for stamp in climb[item]["rotation"]]
        if not positions or positions[0][2] < 2 or sign*positions[0][0] < 4:
            raise ValueError((side, "missing back socket"))
        if any(math.dist(point, positions[0]) > .001 for point in positions):
            raise ValueError((side, "back socket slipping during climb"))
    for hand, free in (("mainhand", "left"), ("offhand", "right"), ("twohand", None)):
        for state in ("idle", "kneel", "walk", "run", "sneak", "swim", "float", "sit", "mount"):
            key = "layer.map_"+hand+"."+state
            base = tracks[state if state in ("walk", "run") else "living."+state]
            for bone in ("leftleg", "rightleg", "leftshin", "rightshin", "waist", "body"):
                if tracks[key][bone] != base[bone]:
                    raise ValueError((key, "overrode movement", bone))
            if free and tracks[key][free+"arm"] != base[free+"arm"]:
                raise ValueError((key, "overrode free arm"))
    palm = rig["rightforearm"]["cubes"][0]
    pivot = rig["rightitem"]["pivot"]
    motions = ("idle", "sneak", "kneel", "swim", "jump", "fall", "landing",
               "eat_mainhand", "dig_mainhand", "drink_mainhand", "creative_idle")
    for name in ("walk", "run", *("living."+motion for motion in motions)):
        bones = tracks[name]
        times = sorted(bones["rightitem"]["rotation"], key=float)
        if not times:
            raise ValueError((name, "missing wrist keys"))
        for t in times + [(a, b, .5) for a, b in zip(times, times[1:])]:
            chain = transform(rig, bones, "rightitem", t, False, "rightforearm")
            gap = distance(apply(pivot, chain), palm)
            if gap > .01:
                raise ValueError((name, t, "item socket outside hand", gap))


def check_width(shape, bounds, animations, models, helmet, armor):
    rig = {b["name"].lower(): b for b in shape["bones"]}
    if bounds[0] != "EF_BODY_1" or len({row.split()[0] for row in bounds[1:]}) != 11:
        raise ValueError("Missing trail surfaces")
    for line in bounds[1:]:
        name, *values = line.split()
        part = rig[name]
        cube = part["cubes"][0]
        x, y, z = move(cube["origin"], part["pivot"], -1)
        w, h, d = cube["size"]
        if list(map(float, values)) != [x, -y-h, z, x+w, -y, z+d]:
            raise ValueError(f"Trail surface disagrees with {name}")
    clips = {k.removeprefix("animation.epicfight."): a for k, a in animations.items()}
    dig = clips["living.dig_mainhand"]
    if (dig["loop"] is not True or abs(dig["animation_length"] - .25) > .0001
            or "anim_time_update" in dig or any(key.startswith("layer.dig.") for key in clips)):
        raise ValueError("Mining must keep its own quarter-second clock")
    tracks = {name: clip["bones"] for name, clip in clips.items()}
    check_attachments(tracks, rig, models["minecraft:geometry"])
    check_gloves(clips, rig)
    check_rest(clips, rig)
    check_item_socket(tracks, rig)
    check_dodge(clips, rig, armor)
    check_ceiling(clips, rig, helmet)
    for first in (False, True):
        check_crouch(clips, rig, first)
        check(clips, rig, first)
        contacts(tracks, rig, first)


if __name__ == "__main__":
    main(*sys.argv[1:])
