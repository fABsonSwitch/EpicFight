"""Articulated local player with continuous skin UVs and wrist sockets."""
import json
import math
from pathlib import Path

MODEL = "geometry.epicfight.player"
CONTROLLER = "controller.render.epicfight.player"
PLAYER_MODEL = "v.ef_narrow ? Geometry.epicfight_slim : Geometry.epicfight"


def geometry(slim=False, *, armor=None):
    bones = []

    def bone(name, parent, pivot, cubes=()):
        data = {"name": name, "pivot": pivot}
        if parent:
            data["parent"] = parent
        if cubes:
            data["cubes"] = list(cubes)
        bones.append(data)

    def block(origin, size, uv, inflate=0):
        return {"origin": origin, "size": size, "uv": uv, "inflate": inflate}

    def split(x, bottom, width, uv, lower, inflate, joint):
        # Keep each side's texels continuous across the hinge. Expose
        # a narrow strip of the adjacent row inside the bent joint.
        u, v = uv
        y = v+4+(6 if lower else 0)
        def face(a, b, w, h):
            return {"uv": [a, b], "uv_size": [w, h]}
        faces = {"north": face(u+4, y, width, 6),
                 "south": face(u+8+width, y, width, 6),
                 "west": face(u+4+width, y, 4, 6),
                 "east": face(u, y, 4, 6),
                 "up": face(u+4, y if lower else v, width, 1 if lower else 4),
                 "down": face(u+4+width, v+4, width, -4) if lower else face(u+4, y+5, width, 1)}
        # Skin rows stay continuous even where the source hinge is
        # slightly above or below the midpoint of a 12-pixel limb.
        y0, y1 = (bottom, joint[1]) if lower else (joint[1], bottom+12)
        return block([x, y0, joint[2]-2], [width, y1-y0, 4], faces, inflate)

    def seam(pivot, width, uv, arm, inflate):
        # A sliding insert extends only the outside half of the bend.
        # The rear elbow and front kneecap follow the mesh's separate
        # translation tracks. Keep their sides just inside the limb.
        x, y, z = pivot
        u, v = uv
        edge = width/2 + inflate - .004
        depth = 2 + inflate - .004
        def face(start, span):
            return {"uv": [start, v+9.98], "uv_size": [span, .04]}
        outer = face(u+8+width if arm else u+4, width)
        faces = {"north": outer, "south": outer, "up": outer, "down": outer,
                 "east": face(u+(0 if arm else 2), 2),
                 "west": face(u+4+width+(2 if arm else 0), 2)}
        if arm and armor is None:
            # Keep the sliding insert's hidden faces clear of both cut
            # ends. The outer edge still follows the sampled elbow.
            lip = .05 if inflate else .025
            return block([x-edge, y-lip, z-lip], [2*edge, 3+2*lip, depth+lip], faces)
        return block([x-edge, y, z if arm else z-depth], [2*edge, 3, depth], faces)

    def knee_face(pivot, uv, inflate):
        # Start at the moving kneecap. The lower edge tracks the front
        # of the shin as the leg folds, spanning the two rigid pieces.
        x, y, z = pivot
        u, v = uv
        edge = 2 + inflate - .006
        strip = {"uv": [u+4, v+10], "uv_size": [4, .02]}
        faces = {f: strip for f in ("up", "down", "north", "south")}
        faces["east"] = {"uv": [u+2, v+10], "uv_size": [2, .02]}
        faces["west"] = {"uv": [u+8, v+10], "uv_size": [2, .02]}
        return block([x-edge, y, z], [2*edge, 1, 1], faces)

    def hinge(pivot, width, uv, inflate):
        # Eight overlapping prisms form a 16-sided cross-section. Keep
        # the corners just inside the resting silhouette. Stagger the end
        # faces so overlapping side texels never occupy the same plane.
        x, y, z = pivot
        radius = 2 + inflate - .015
        depth = radius * math.cos(math.pi / 16)
        height = radius * math.sin(math.pi / 16)
        u, v = uv
        def strip(start, span):
            return {"uv": [start, v+9.98], "uv_size": [span, .04]}
        for i in range(8):
            edge = width/2 + inflate - .008 - .003*i
            # Armor mirrors each prism separately. Sharing the UV table
            # would flip it back on every second prism of the left limb.
            faces = {"north": strip(u+4, width), "south": strip(u+8+width, width),
                     "east": strip(u, 4), "west": strip(u+4+width, 4),
                     "up": strip(u+4, width), "down": strip(u+8+width, width)}
            cube = block([x-edge, y-height, z-depth],
                         [2*edge, 2*height, 2*depth], faces)
            yield dict(cube, pivot=pivot, rotation=[i*22.5, 0, 0])

    def hip_core(pivot, uv, inflate):
        # The thigh can yaw relative to the belt as well as flex. A full
        # knee cylinder sweeps its end corners through the lower jacket.
        # Inscribe three overlapping octagonal sections in a single ball.
        radius = 2 + inflate - .09
        for ring in (1, 2, 3):
            edge = radius * math.sin(ring * math.pi / 8)
            # The first ring's narrow faces otherwise coincide with
            # the last ring's wide faces after a quarter turn.
            radial = radius * math.cos(ring * math.pi / 8) - (ring-1)*.005
            for i, cube in enumerate(hinge(pivot, 4, uv, inflate)):
                if i == 4:
                    break
                half = [edge - i*.003, radial*math.sin(math.pi/8), radial*math.cos(math.pi/8)]
                cube["origin"] = [p-h for p, h in zip(pivot, half)]
                cube["size"] = [2*h for h in half]
                cube["rotation"] = [i*45, 0, 0]
                yield cube

    def leg_clearance():
        # Both legs are four pixels wide with centers only 3.8 apart.
        # Stagger the overlapping surfaces inside the existing armor gap.
        # Do not move the sockets or extend the sole below the floor.
        for part in bones:
            name = part["name"]
            side = .006 if name.startswith("left") else 0
            segment = name.removeprefix("left").removeprefix("right")
            if not segment.startswith(("Leg", "Shin", "Knee", "Pants", "LowerPants", "Hip")):
                continue
            for cube in part.get("cubes", []):
                origin, size = cube["origin"], cube["size"]
                pad = side
                if "Knee" in segment:
                    pad += .013 if "Front" in segment else .026
                if "Pants" in segment:
                    pad += .003
                depth = side
                if segment in ("Shin", "LowerPants"):
                    depth -= .014
                elif "KneeFront" in segment:
                    depth += .003
                origin[2] -= depth
                size[2] += 2*depth
                if "rotation" in cube:
                    pad = side
                if segment in ("Shin", "LowerPants"):
                    origin[1] += side
                    size[1] -= pad+side
                else:
                    origin[1] -= pad
                    size[1] += 2*pad
                if segment.startswith("Knee") and "Front" not in segment:
                    size[2] += pad

    bone("root", None, [0, 0, 0])
    bone("waist", "root", [0, 13.02355, -.01514])
    # Chest is 0.3 blocks above Torso. The lower hem belongs to the
    # pelvis while the neck and shoulder sockets follow the chest.
    chest = [0, 17.82355, -.01514]
    for lower, upper, uv, inflate in (("abdomen", "body", (16,16), armor or 0),
                                      ("lowerJacket", "jacket", (16,32), .25)):
        pieces = [split(-4, 12, 8, uv, True, inflate, chest)]
        if lower == "lowerJacket":
            # The two inflated jacket halves overlap along the midriff.
            panel = pieces[0]
            for axis in (0, 2):
                panel["origin"][axis] += .012
                panel["size"][axis] -= .024
        pieces.extend(hinge(chest, 8, uv, inflate))
        bone(lower, "waist", chest, pieces)
        # Armor binds to body at the vanilla collar. The exporter moves
        # this pivot with Chest, keeping the lower seam at the Java hinge.
        collar = split(-4, 12, 8, uv, False, inflate, chest)
        if armor is None and upper == "body":
            # The inner .04 pixels of the upper arms meet the torso.
            # Recess the torso faces at the shoulder without changing
            # either wrist or the clearance at the elbow.
            for panel in (pieces[0], collar):
                panel["origin"][2] += .009
                panel["size"][2] -= .018
        bone(upper, "waist" if upper == "body" else "body", [0,24,0], [collar])
    bone("head", "body", [0,24,0], [block([-4,24,-4], [8,8,8], [0,0])])
    bone("hat", "head", [0,24,0], [block([-4,24,-4], [8,8,8], [32,0], .5)])
    bone("cape", "body", [0,24,3])
    for side, sign in (("right", -1), ("left", 1)):
        width = 3 if slim else 4
        for arm in (True, False):
            w = width if arm else 4
            x = sign*(4+w/2 if arm else 1.9)
            # Java uses Armatures.BIPED for both player models. A slim
            # arm narrows the mesh only. The shoulder, elbow and tool
            # transforms still rotate about the six-pixel bind axis.
            top = [sign*6,22.29683,-.01514] if arm else [x,12.17826,-.01533]
            base = 12 if arm else 0
            joint = [x,17.49683,-.01514] if arm else [x,6.18274,-.01533]
            upper = side+("Arm" if arm else "Leg")
            lower = side+("Forearm" if arm else "Shin")
            layer = "Sleeve" if arm else "Pants"
            if arm:
                uv, outer = ((40,16),(40,32)) if sign == -1 else ((32,48),(48,48))
            else:
                uv, outer = ((0,16),(0,32)) if sign == -1 else ((16,48),(0,48))
            if armor:
                uv = (40,16) if arm else (0,16)
            for half in (False, True):
                name = lower if half else upper
                pivot = [top[0], *joint[1:]] if half else top
                skin = [split(x-w/2, base, w, uv, half, armor or 0, joint)]
                clothes = [split(x-w/2, base, w, outer, half, .21, joint)]
                if armor is None:
                    # Flexion preserves X. Identical end planes would make
                    # both sides draw in the same pixels inside the bend.
                    # Keep wrist dimensions intact and leave the thigh
                    # inside the close-fitting leggings.
                    inset = -.04 if arm and not half else .04 if not arm and half else 0
                    for panel in (skin[0], clothes[0]):
                        panel["origin"][0] += inset
                        panel["size"][0] -= 2*inset
                    if arm and not half:
                        skin[0]["size"][1] -= .009
                    # Stop inflated clothing at the hinge. Otherwise the
                    # two front faces overlap by .42 px even at rest.
                    layer_cube = clothes[0]
                    trim = layer_cube["inflate"] + (.012 if arm else 0)
                    layer_cube["size"][1] -= trim
                    if not half:
                        layer_cube["origin"][1] += trim
                if not half:
                    skin.extend(hinge(joint, w, uv, armor or 0))
                    clothes.extend(hinge(joint, w, outer, .21))
                bone(name, upper if half else ("body" if arm else "root"), pivot, skin)
                bone(side+("Lower" if half else "")+layer, name, pivot, clothes)
            cap = side+("Elbow" if arm else "Knee")
            bone(cap, upper, joint, [seam(joint, w, uv, arm, armor or 0)])
            bone(cap+layer, cap, joint, [seam(joint, w, outer, arm, .21)])
            if not arm:
                for name, owner, coords, inflation in (("KneeFront", cap, uv, 0),
                                                       ("KneeFrontPants", cap+layer, outer, .21)):
                    front = [x, joint[1], joint[2]-2-inflation+.006]
                    bone(side+name, owner, front, [knee_face(front, coords, inflation)])
                # The round hip cores are inside the waist at rest.
                # Move the sampled strip up to the waistband.
                for name, owner, coords, inflation in (("Hip", upper, uv, armor or 0),
                                                       ("HipPants", side+layer, outer, .21)):
                    u, v = coords
                    bone(side+name, owner, top, hip_core(top, (u,v-5), inflation))
            if arm:
                # Tool_R/L in the biped bind, converted to model pixels.
                bone(side+"Item", lower, [top[0],13.15758,.46486])
    if armor is None:
        leg_clearance()
    return {"format_version": "1.16.0", "minecraft:geometry": [{
        "description": {"identifier": MODEL, "texture_width": 64, "texture_height": 64,
                        "visible_bounds_width": 5, "visible_bounds_height": 5,
                        "visible_bounds_offset": [0, 1.5, 0]}, "bones": bones}]}


def trail_bounds(slim):
    """Export the primary skin surfaces relative to each joint in render space."""
    sections = {"head", "body", "abdomen"}
    sections.update(side+part for side in ("right", "left")
                    for part in ("arm", "forearm", "leg", "shin"))
    rows = ["EF_BODY_1"]
    for bone in geometry(slim)["minecraft:geometry"][0]["bones"]:
        name = bone["name"].lower()
        if name not in sections:
            continue
        sections.remove(name)
        cube = bone["cubes"][0]
        x, y, z = [a-b for a, b in zip(cube["origin"], bone["pivot"])]
        w, h, d = cube["size"]
        rows.append(" ".join(map(str, (name, x, -y-h, z, x+w, -y, z+d))))
    if sections:
        raise ValueError(f"Missing joint bounds {sections}")
    return "\n".join(rows)+"\n"


def align_combo(idle, strikes):
    """Use equivalent Euler angles across a chain without changing any pose."""
    def alternate(a):
        x, y, z = a
        return (x+180, 180-y, z+180)

    for bone, rest in idle.items():
        neutral = next(iter(rest["rotation"].values()))
        curves = [pose[bone]["rotation"] for pose, _ in strikes]
        exits = [min(curve, key=lambda t: abs(float(t)-unlock))
                 for curve, (_, unlock) in zip(curves, strikes)]
        # The player can chain at recovery, wait for the last frame or
        # return to idle. One constant transform preserves the entire arc,
        # including deliberate spins. Keep the cheaper option on each pass.
        for _ in range(4):
            changed = False
            for i, curve in enumerate(curves):
                before = curves[i-1]
                after = curves[(i+1) % len(curves)]
                first = next(iter(curve.values()))
                last = next(reversed(curve.values()))
                start = next(iter(after.values()))
                edges = [(first, neutral), (last, neutral)]
                if len(curves) > 1:
                    edges.extend(((first, before[exits[i-1]]), (first, next(reversed(before.values()))),
                                  (curve[exits[i]], start), (last, start)))
                def cost(flip, shift):
                    return sum((x+d-y)**2 for a, b in edges
                               for x, d, y in zip(alternate(a) if flip else a, shift, b))
                best = cost(False, (0, 0, 0))
                choice = None
                for flip in (False, True):
                    # Least squares on each axis, constrained to whole turns.
                    shift = [360*round(sum(b[j]-(alternate(a) if flip else a)[j]
                                           for a, b in edges)/(360*len(edges))) for j in range(3)]
                    score = cost(flip, shift)
                    if score < best - .001:
                        best, choice = score, (flip, shift)
                if choice:
                    flip, shift = choice
                    for t, a in curve.items():
                        curve[t] = [round(x+d, 4) for x, d in zip(alternate(a) if flip else a, shift)]
                    changed = True
            if not changed:
                break


def bridge_knees(bones):
    # Work in the upper leg frame. Bedrock's clockwise pitch takes a
    # +Z vector to (sin(pitch), cos(pitch)) in the YZ plane.
    for side in ("right", "left"):
        for suffix, radius in (("kneefront", 1.994), ("kneefrontpants", 2.204)):
            pitch, scale = {}, {}
            previous = None
            for t, angles in bones[side+"shin"]["rotation"].items():
                flex = max(0., min(155., math.remainder(angles[0], 360.)))
                a = math.radians(flex)
                dy = -bones[side+"knee"]["position"][t][1]-radius*math.sin(a)
                dz = radius*(1-math.cos(a))
                length = math.hypot(dy, dz)
                angle = math.degrees(math.atan2(dy, dz)) if length > .01 else 0.
                # When the small insert switches sides, interpolate the
                # endpoint instead of swinging the whole strip through air.
                if previous and abs(angle-previous[3]) > 100:
                    stamp, y, z, _ = previous
                    near = -(y*(dy-y)+z*(dz-z))/((dy-y)**2+(dz-z)**2)
                    if 0 < near < 1:
                        key = str(round(float(stamp)+(float(t)-float(stamp))*near, 6))
                        if float(stamp) < float(key) < float(t):
                            sy, sz = y+near*(dy-y), z+near*(dz-z)
                            pitch[key] = [round(math.degrees(math.atan2(sy, sz)), 4), 0, 0]
                            scale[key] = [1, 1, round(max(.005, math.hypot(sy, sz)), 4)]
                previous = (t, dy, dz, angle)
                pitch[t] = [round(angle, 4), 0, 0]
                scale[t] = [1, 1, round(max(.005, length), 4)]
            bones[side+suffix] = {"rotation": pitch, "scale": scale}


def support_height(bones, stamp, side):
    """Lowest point of the foot after shin and thigh rotation, in pixels."""
    hip, knee = 12.17826, 6.18274
    def rotate(p, name):
        x, y, z = bones[side+name]["rotation"][stamp]
        v = list(p)
        for i, angle in enumerate((-x, y, -z)):
            c, s = math.cos(math.radians(angle)), math.sin(math.radians(angle))
            a, b = (i+1) % 3, (i+2) % 3
            v[a], v[b] = c*v[a]-s*v[b], s*v[a]+c*v[b]
        return v
    def height(x, y, z):
        v = rotate((x, y-knee, z), "shin")
        v[1] += knee-hip
        return rotate(v, "leg")[1]+hip
    return bones[side+"leg"]["position"][stamp][1]+min(
        height(x, y, z) for x in (-2, 2) for y in (0, knee) for z in (-2, 2))


def ground_pose(path, bones, *, clearance=True):
    # Only stance and planted attacks. Runs, jumps, rolls and flight
    # retain their source height. Share the correction across the pelvis
    # branches so neither leg detaches, and never move the player actor.
    short = path.removeprefix("animation.epicfight.")
    if not (short in ("walk", "living.idle", "living.sneak", "living.kneel", "sword_1", "sword_2", "sword_3") or
            short.startswith(("living.walk_", "living.hold_", "skill.guard_")) or
            (short.startswith("combat.") and "_auto" in short)):
        return
    for t in bones["waist"]["position"]:
        floor = min(support_height(bones, t, side) for side in ("right", "left"))
        for key in ("waist", "rightleg", "leftleg"):
            p = bones[key]["position"][t]
            p[1] = round(p[1]-floor, 4)
    if clearance and short in ("living.kneel", "living.sneak"):
        crouch_clearance(bones)


def crouch_clearance(bones):
    """Lean from the planted hips only when a slab forces a low crouch."""
    from armor_rig import SHELLS
    from pose_math import transform, apply, move
    rig = {b["name"].lower(): b for b in geometry()["minecraft:geometry"][0]["bones"]}
    _, depth, _, top = SHELLS["helmet", "hat"]
    for stamp, shift in bones["waist"]["position"].items():
        # Both Java crouch clips use pure pitch down the spine. An equal
        # counter-rotation at the neck keeps the head's world tilt fixed.
        if any(any(bones[k]["rotation"][stamp][1:]) for k in ("waist", "body", "head")):
            raise ValueError("Crouch spine no longer bends on the pitch axis")
        chain = transform(rig, bones, "head", stamp, False)
        hip = move(rig["waist"]["pivot"], shift)
        neck = apply(rig["head"]["pivot"], chain)
        peak = max(apply([0, top, z], chain)[1] for z in (-depth, depth))
        # Leave a quarter pixel for interpolation between 60 Hz samples.
        if peak <= 23.75:
            continue
        _, y, z = move(neck, hip, -1)
        # Project the neck onto the YZ arc about the hip at its new height.
        target = y - (peak - 23.75)
        lean = math.degrees(math.atan2(y, -z) - math.asin(target / math.hypot(y, z)))
        for key, angle in (("waist", lean), ("head", -lean)):
            pose = bones[key]["rotation"][stamp]
            low = round(pose[0] + angle, 4)
            pose[0] = f"((v.is_first_person ?? 0) || !(v.ef_low ?? 0)) ? {pose[0]} : {low}"


def ground_roll(bones, smooth=False):
    # Bedrock's head, shoulders and soles extend past the dodge capsule.
    # Lift all three root branches together without changing actor motion.
    from itertools import product
    from pose_math import transform, apply
    rig = {b["name"].lower(): b for b in geometry()["minecraft:geometry"][0]["bones"]}
    corners = {}
    for name in ("head", "body", "abdomen", "leftarm", "rightarm",
                 "leftleg", "rightleg", "leftshin", "rightshin"):
        cube = rig[name]["cubes"][0]
        corners[name] = list(product(*[(x, x+w) for x, w in zip(cube["origin"], cube["size"])]))
    # During inversion the head and wrists can be the lowest points.
    # Bound the outer shells on both skin widths. Keep the shin contact
    # plane at the sole so the link starts and ends at standing height.
    from armor_rig import plate
    for slim in (False, True):
        for slot in ("helmet", "chestplate"):
            for part in plate(slot, slim)["bones"]:
                name = part["name"][3:].lower()
                if name.endswith("elbow"):
                    continue
                cube = part["cubes"][0]
                pad = cube.get("inflate", 0)
                origin = [v-p+b for v,p,b in zip(cube["origin"], part["pivot"], rig[name]["pivot"])]
                corners.setdefault(name, []).extend(product(*[
                    (v-pad, v+w+pad) for v,w in zip(origin, cube["size"])]))
    def lift_at(stamp):
        floor = 0
        for name, points in corners.items():
            chain = transform(rig, bones, name, stamp, False)
            floor = min(floor, *(apply(point, chain)[1] for point in points))
        return -floor

    stamps = list(bones["waist"]["position"])
    lift = {t: lift_at(t) for t in stamps}
    # Linear rotation channels sweep the helmet along an arc between
    # samples. Raise both ends by the missing clearance so interpolation
    # keeps the same slope. Use the larger correction at shared keys.
    extra = dict.fromkeys(stamps, 0.)
    for a, b in zip(stamps, stamps[1:]):
        for i in range(1, 8):
            f = i/8
            gap = lift_at((a, b, f)) - (lift[a]*(1-f) + lift[b]*f)
            if gap > 0:
                # Allow for the subpixel minimum between probe times.
                for t in (a, b):
                    extra[t] = max(extra[t], gap+.005)
    if smooth:
        # Smooth changes of support between the helmet, shoulders and boots.
        # Apply one vertical offset to the entire rig. Never dip below the
        # collision envelope or change the first, link or final pose.
        floor = [bones["waist"]["position"][t][1]+lift[t]+extra[t] for t in stamps]
        height = floor.copy()
        for _ in range(4):
            previous = height.copy()
            for i in range(2, len(stamps)-1):
                a,b,c = map(float, stamps[i-1:i+2])
                mid = previous[i-1]+(previous[i+1]-previous[i-1])*(b-a)/(c-a)
                height[i] = max(floor[i], min(floor[i]+1.5, (previous[i]+mid)*.5))
        for stamp, y, base in zip(stamps, height, floor):
            extra[stamp] += y-base
    for stamp in stamps:
        for name in ("waist", "rightleg", "leftleg"):
            point = bones[name]["position"][stamp]
            point[1] = round(point[1]+lift[stamp]+extra[stamp], 4)


def align_sleep(clip):
    """Keep the vanilla pillow anchor and apply the bed yaw once."""
    from pose_math import transform, apply
    bones = clip["bones"]
    rig = {part["name"].lower(): part for part in geometry()["minecraft:geometry"][0]["bones"]}
    neck = rig["head"]["pivot"]
    start = next(iter(bones["waist"]["position"]))
    # The stock sleeping pose rotates the upright 24px neck about root.
    # Java has already laid the spine flat. Only its longitudinal offset
    # and the small difference in bed height need compensating.
    x, height, length = apply(neck, transform(rig, bones, "head", start, False))
    if abs(x) > .1 or not 10 < length < 14 or not 1 < height < 3:
        raise ValueError("Unexpected sleeping neck anchor")
    distance = round(neck[1] - length, 5)
    angle = "(q.body_y_rotation + q.sleep_rotation)"
    bones["root"] = {"rotation": [0, "270.0 - "+angle, 0],
                     "position": [f"{distance} * math.cos({angle})", round(-height, 5),
                                  f"{distance} * math.sin({angle})"]}


def link_view(scripts):
    # The stock empty-hand animation repositions the shoulder for a floating
    # arm. The articulated view instead uses the live shoulder, elbow and
    # wrist. The vanilla base pose also moves leftItem into the stock
    # map hand, which separates offhand equipment from this skeleton.
    if scripts["animate"] != ["root"]:
        raise ValueError("Unrecognized player animation entry point")
    scripts["pre_animation"].append("v.ef_death = v.ef_local && v.ef_fallen && !v.is_first_person;")
    scripts["pre_animation"].append(
        "v.ef_sleep = v.ef_local && q.is_alive && q.is_sleeping && !v.is_first_person;")
    scripts["pre_animation"].append(
        "v.epicfight_rig = v.ef_local && !q.is_spectator && !q.is_sleeping && q.is_alive "
        "&& !(v.is_paperdoll ?? 0) && !(v.epicfight_hide_arms ?? 0) && "
        "(v.ef_slot >= 0 || q.is_item_name_any('slot.weapon.mainhand',0,'minecraft:bow','minecraft:crossbow','minecraft:shield') || "
        "(q.get_equipped_item_name(0,1)=='' && "
        "((v.epicfight_body ?? 0) || v.ef_off >= 0)));")
    scripts["animate"] = [{"root": "v.is_first_person ? !v.epicfight_rig : !(v.ef_local && q.is_sneaking) && !v.ef_sleep && !v.ef_death"},
                          {"ef_death": "v.ef_death"},
                          {"ef_sleep": "v.ef_sleep"},
                          {"ef_view_basis": "v.is_first_person && v.epicfight_rig"}]


def player_meshes(slim, models, poses, jar):
    """Keep the default width first for older trail readers."""
    from viewmodel import add_mesh
    player = {"format_version": "1.16.0", "minecraft:geometry": []}
    for narrow in (slim, not slim):
        mesh, = add_mesh(geometry(narrow), models, poses, jar)["minecraft:geometry"]
        if narrow:
            mesh["description"]["identifier"] = MODEL+".slim"
        player["minecraft:geometry"].append(mesh)
    return player


def adapt_player(source, entries, slim=False):
    # Derived from the local client's configuration at build time.
    # Leave map, spectators and other players on their original controller.
    entity = json.loads(Path(source).read_text(encoding="utf-8-sig"))
    desc = entity["minecraft:client_entity"]["description"]
    if desc["identifier"] != "minecraft:player":
        raise ValueError("Expected player definition")
    from viewmodel import equip_player
    equip_player(entity, entries, slim)
    desc["animations"]["ef_view_basis"] = "animation.epicfight.view_basis"
    desc["animations"]["ef_death"] = "animation.epicfight.living.death"
    desc["animations"]["ef_sleep"] = "animation.epicfight.living.sleep"
    link_view(desc["scripts"])
    desc["geometry"]["epicfight"] = MODEL
    desc["geometry"]["epicfight_slim"] = MODEL+".slim"
    for view, custom, gate in (("third_person", CONTROLLER, "v.ef_local"),
                               ("first_person", "controller.render.epicfight.hands", "v.epicfight_rig")):
        stock = "controller.render.player."+view
        rule, = [r for r in desc["render_controllers"] if stock in r]
        when = rule[stock]
        if view == "third_person":
            # A single local world pass owns the equipment bindings in both
            # modes. Keep UI, spectators and remote skins on their own pass.
            # Pause previews can render a skin without an actor. Short-circuit
            # before asking the actor whether it is the local player.
            gate = "!q.is_in_ui && !(v.is_paperdoll ?? 0) && q.is_local_player"
        rule[stock] = f"({when}) && !({gate})"
        desc["render_controllers"].insert(0, {custom: f"({when}) && ({gate})"})
    return entity


def controllers(first):
    rules = first["render_controllers"]
    hand = rules["controller.render.player.first_person"]
    hand["geometry"] = PLAYER_MODEL
    parts = hand["part_visibility"]
    visible = {name: value for part in parts for name, value in part.items()}
    for side in ("right", "left"):
        for child, owner in (("Forearm", "Arm"), ("LowerSleeve", "Sleeve"),
                             ("Shin", "Leg"), ("LowerPants", "Pants"),
                             ("Elbow", "Arm"), ("ElbowSleeve", "Sleeve"),
                             ("Knee", "Leg"), ("KneePants", "Pants"),
                             ("KneeFront", "Leg"), ("KneeFrontPants", "Pants"),
                             ("Hip", "Leg"), ("HipPants", "Pants")):
            parts.append({side+child: visible[side+owner]})
    parts.extend([{"abdomen": visible["body"]}, {"lowerJacket": visible["jacket"]}])
    # Match the stock third-person layer visibility when the player
    # switches back to their own skin geometry.
    stock = {"helmet": "helmet", "bodyArmor": "chest", "belt": "leg"}
    for side in ("left", "right"):
        stock.update({side+"Legging": "leg", side+"Boot": "boot", side+"ArmArmor": "chest"})
    layers = [{"*": True}] + [{part: "v."+slot+"_layer_visible"} for part,slot in stock.items()]
    layers.extend([{side+"Sock": "v.boot_layer_visible && v.leg_layer_visible"} for side in ("left","right")])
    rules[CONTROLLER] = {"geometry": "v.ef_local ? ("+PLAYER_MODEL+") : Geometry.default",
                         "materials": [{"*": "Material.default"}],
                         "textures": ["Texture.default"], "part_visibility": layers}
    return first


def camera_run(animations):
    # The dedicated Java view has the same period and an identity camera
    # transform. Switch the pose per channel without restarting stride.
    name = "animation.epicfight.living."
    base = animations[name+"run_greatsword"]
    eye = animations.pop(name+"pov.run_greatsword")
    if not (base["loop"] and eye["loop"] and base["animation_length"] == eye["animation_length"]):
        raise ValueError("Greatsword sprint clocks differ")
    camera_channels(base, eye, ("waist", "body", "rightarm", "rightforearm", "rightitem",
                                "leftarm", "leftforearm", "leftitem", "rightelbow", "leftelbow"))


def camera_channels(base, eye, joints):
    """Keep both cameras on the same clock and joint interpolation path."""
    if base["animation_length"] != eye["animation_length"]:
        raise ValueError("Mismatched camera durations")
    for joint in joints:
        for axis, curve in base["bones"][joint].items():
            other = eye["bones"][joint][axis]
            if curve.keys() != other.keys():
                raise ValueError("Mismatched camera samples for "+joint+"."+axis)
            for t, vec in curve.items():
                curve[t] = [f"((v.is_first_person ?? 0) && (v.epicfight_rig ?? 0)) ? {a} : {b}"
                            if a != b else b for a, b in zip(other[t], vec)]
