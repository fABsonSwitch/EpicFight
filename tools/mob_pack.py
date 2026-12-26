"""Build target-specific Bedrock tracks and matching host collision data from NeoForge."""
import json
import math
from pathlib import Path
import subprocess
import zipfile
import convert
import rig_cache
from mob_rig import Layer, JOINTS, STRIDE_JOINTS, RAVAGER, GOLEM, HOGLIN, finish, thin_keys

CLIPS = {
    "piglin": "idle walk zombified_idle zombified_walk zombified_chase admire",
    "illager": "idle walk idle_aggressive chase spellcast swing_axe1 swing_axe2 swing_axe3",
    "witch": "drink",
    "vex": "idle charge flip hit neutralized",
    "spider": "idle crawl attack jump_attack hit neutralized",
    "creeper": "idle walk hit_short hit_long",
    "enderman": "idle walk rage_idle rage_walk convert_rage knee kick_twice rush_kick jump_kick tp_kick1 tp_kick2 grasp teleport hit_short hit_long neutralized",
    "iron_golem": "idle walk death attack1 attack2 attack3 attack4",
    "hoglin": "idle walk death attack",
    "ravager": "idle walk attack1 attack2 attack3 groggy",
    "biped/combat": "mob_throw",
}
LEAD = {"swing_axe1": .2, "swing_axe2": .1, "swing_axe3": .1, "charge": .11,
        "attack": .15, "jump_attack": .15, "kick_twice": .1, "knee": .16, "rush_kick": .16,
        "jump_kick": .16, "tp_kick1": .06, "tp_kick2": .16, "grasp": .06,
        "attack1": .16, "attack2": .16, "attack3": .16, "mob_throw": .11}


# Clips of the shared biped armature, with the source length in seconds and
# the Java transition that the host waits for before the first frame.
BIPED = {
    "undead/idle": (2.6667, 0), "undead/walk": (.7833, 0),
    "undead/fall": (8.3333, 0), "undead/mount": (2., 0),
    "undead/baby_run": (.5333, 0),
    "wither_skeleton/idle": (2.6667, 0), "wither_skeleton/walk": (.8667, 0), "wither_skeleton/chase": (.8667, 0),
    "wither_skeleton/sword_attack1": (.75, .16), "wither_skeleton/sword_attack2": (.75, .16),
    "wither_skeleton/sword_attack3": (.75, .16), "wither_skeleton/special_spawn": (4.1667, 0),
    "zombie/idle": (2.6667, 0), "zombie/walk": (.7167, 0), "zombie/chase": (.5, 0),
    "zombie/attack1": (.8833, .1), "zombie/attack2": (1., .1), "zombie/attack3": (1.05, .1),
    "biped/combat/mob_onehand1": (.95, .08), "biped/combat/mob_onehand2": (.95, .08),
    "biped/combat/mob_sword_mount_attack": (.5667, .16),
    "biped/combat/mob_greatsword_auto1": (1.25, .25), "biped/combat/mob_greatsword_auto2": (1.7167, .1),
    "biped/combat/mob_greatsword1": (2.2, .15),
    "biped/combat/mob_uchigatana1": (.7, .05), "biped/combat/mob_uchigatana2": (.5667, .15),
    "biped/combat/mob_uchigatana3": (.7, .15),
    "biped/combat/mob_longsword1": (1.55, .15), "biped/combat/mob_longsword2": (1., .25),
    "biped/combat/mob_tachi_special": (1., .15), "biped/combat/mob_spear_onehand": (1.1, .15),
    "biped/combat/mob_spear_twohand1": (1., .15), "biped/combat/mob_spear_twohand2": (1., .15),
    "biped/combat/mob_spear_twohand3": (1., .15),
    "biped/combat/mob_dagger_onehand1": (.4167, .1), "biped/combat/mob_dagger_onehand2": (.45, .1),
    "biped/combat/mob_dagger_onehand3": (.9167, .1),
    "biped/combat/mob_dagger_twohand1": (1., .15), "biped/combat/mob_dagger_twohand2": (1.3333, .1),
    "biped/combat/mob_sword_dual1": (1.1667, .1), "biped/combat/mob_sword_dual2": (1.1667, .1),
    "biped/combat/mob_sword_dual3": (1.4, .1),
    # Reactions have their own names. Players keep the vanilla-shaped clips.
    "mob/interact/neutralized": (2., 0), "mob/interact/blade_rush_hit": (1.4, 0),
    "mob/combat/hit_short": (.05, 0), "mob/combat/hit_long": (.75, 0), "mob/combat/knockdown": (2.3333, 0),
}
ALIASES = {"undead/idle": "biped/living/idle", "undead/walk": "biped/living/walk",
           "undead/fall": "biped/living/fall", "undead/mount": "biped/living/mount",
           "undead/baby_run": "biped/living/run",
           "biped/combat/mob_sword_mount_attack": "biped/combat/sword_mount_attack",
           "biped/combat/mob_greatsword_auto1": "biped/combat/greatsword_auto1",
           "biped/combat/mob_greatsword_auto2": "biped/combat/greatsword_auto2",
           "mob/interact/neutralized": "biped/skill/guard_break1"}
# Bows and crossbows are still drawn and aimed by Bedrock.
ARCHERS = {"undead/archer_idle": "undead/idle", "undead/archer_walk": "undead/walk",
           "undead/archer_chase": "wither_skeleton/chase"}
HUMANOIDS = {"piglin", "illager", "witch", "biped/combat"}
BASIS_SPEED = {"biped/combat/mob_greatsword_auto1": 1., "biped/combat/mob_greatsword_auto2": 1.}


def play_speed(path, length, lead):
    """AttackAnimation.getPlaySpeed for a mob, whose attack speed is always 1.

    Java's link into the attack runs at the same speed, so the lead scales too.
    """
    if not lead or path.endswith("/mob_throw"):
        return 1.
    return round(1/BASIS_SPEED[path] if path in BASIS_SPEED else length, 3)


def source_clip(path):
    path = ARCHERS.get(path, path)
    path = ALIASES.get(path, path)
    return "biped/"+path[4:] if path.startswith("mob/") else path


# MovementAnimation.getPlaySpeed follows the entity's walk speed.
STRIDE = "q.anim_time + q.delta_time * q.modified_move_speed * 1.16"
GAITS = {"idle", "walk", "chase", "crawl", "baby_run", "zombified_idle", "zombified_walk", "zombified_chase",
         "idle_aggressive", "rage_idle", "rage_walk", "fall", "mount"}
STILL = ("idle", "fall", "mount")
# HitAnimation holds a stagger for as long as the host asks.
STAGGERS = {"mob/combat/hit_short": .05, "enderman/hit_short": .05, "creeper/hit_short": .05,
            "spider/hit": .08, "vex/hit": .048}


# EndermanMesh bind positions in texture pixels. The hips descend from
# Root independently of the trunk. In particular a chest twist is not a
# rotation of both legs, and Head_Top moves independently of the jaw.
ENDERMAN = [("root", "Root", "-", [0, 30.4908, 0]),
            ("abdomen", "Torso", "Root", [0, 31.2908, 0]),
            ("body", "Chest", "Torso", [0, 36.0908, 0]),
            ("head", "Head", "Chest", [0, 42.4908, 0]),
            ("hat", "Head_Top", "Head", [0, 45.6328, 0])]
for _side, _s, _x in (("right", "R", -1), ("left", "L", 1)):
    ENDERMAN += [
        (_side+"shoulder", "Shoulder_"+_s, "Chest", [0, 42.4908, 0]),
        (_side+"arm", "Arm_"+_s, "Shoulder_"+_s, [_x*5.015, 41.099, 0]),
        (_side+"elbow", "Hand_"+_s, "Arm_"+_s, [_x*5.015, 27.0147, 0]),
        (_side+"item", "Tool_"+_s, "Hand_"+_s, [_x*5.015, 12.1382, .48]),
        (_side+"elbowcap", "Elbow_"+_s, "Arm_"+_s, [_x*5.015, 27.0147, 0]),
        (_side+"leg", "Thigh_"+_s, "Root", [_x*2, 29.5065, 0]),
        (_side+"knee", "Leg_"+_s, "Thigh_"+_s, [_x*2, 15, 0]),
        (_side+"kneecap", "Knee_"+_s, "Thigh_"+_s, [_x*2, 15, 0])]


# Bedrock merges the built-in Enderman hierarchy into the pack's rig.
# Reusing its names also inherits its shorter rest offsets, even when
# override_previous_animation is true. Keep every Java pivot independent.
ENDERMAN = [("ef_"+name, joint, parent, pivot) for name, joint, parent, pivot in ENDERMAN]


def enderman_model():
    torso = Layer([-4, 30, -2], [8, 12, 4], [32, 16])
    parts = {"abdomen": [torso.section(high=36)], "body": [torso.section(low=36)],
             "head": [{"origin": [-4, 42, -4], "size": [8, 8, 8], "uv": [0, 16], "inflate": -.5}],
             "hat": [{"origin": [-4, 42, -4], "size": [8, 8, 8], "uv": [0, 0]}]}
    for side, sign in (("right", -1), ("left", 1)):
        for upper, lower, x, y in (("arm", "elbow", 5, 12), ("leg", "knee", 2, 0)):
            limb = Layer([sign*x-1, y, -1], [2, 30, 2], [56, 0], mirror=sign>0)
            mid = y+15
            parts[side+upper] = [limb.section(low=mid), *limb.hinge(mid, 0)]
            parts[side+lower] = [limb.section(high=mid)]
            parts[side+lower+"cap"] = [limb.slide(mid, 0, upper=="arm")]
    bones, names = [], {}
    for name, joint, parent, pivot in ENDERMAN:
        bone = {"name": name, "pivot": pivot}
        if parent != "-":
            bone["parent"] = names[parent]
        part = name.removeprefix("ef_")
        if part in parts:
            bone["cubes"] = parts[part]
        names[joint] = name
        bones.append(bone)
    return {"format_version": "1.12.0", "minecraft:geometry": [{
        "description": {"identifier": "geometry.enderman.v1.8", "texture_width": 64, "texture_height": 32,
                        "visible_bounds_width": 6, "visible_bounds_height": 5, "visible_bounds_offset": [0, 1.5, 0]},
        "bones": bones}]}


def spider_mesh(model):
    """Place Bedrock's straight limb cubes on the eight sloped Java legs."""
    mesh = model["vertices"]
    positions, indices = mesh["positions"]["array"], mesh["vindices"]["array"]
    if mesh["vcounts"]["array"] != [1]*88 or len(positions) != 264:
        raise ValueError("Expected eleven rigid spider cuboids")
    cubes = {}
    for first in range(0, 88, 8):
        joints = set(indices[2*first:2*(first+8):2])
        if len(joints) != 1:
            raise ValueError("Spider cuboid spans several joints")
        name = model["armature"]["joints"][joints.pop()]
        cubes[name] = [(x, z, -y) for x, y, z in
                       (positions[i:i+3] for i in range(3*first, 3*(first+8), 3))]

    def diff(a, b):
        return tuple(x-y for x, y in zip(a, b))

    def unit(v):
        return tuple(x/math.hypot(*v) for x in v)

    parts, scales = [], {}
    def part(bone, joint, pivot, center, size):
        points = cubes[joint]
        origin = [sum(c)/8 for c in zip(*points)]
        if bone.startswith("leg"):
            # Vertices 0..3 form the foot, 4..7 the hip. Mirror the
            # longitudinal axis on the left and keep local Y toward the top.
            length = diff(points[0], points[4])
            x = unit(length if joint.startswith("R") else diff(points[4], points[0]))
            y = unit(diff(points[0], points[3]))
            z = unit(tuple(x[i]*y[j]-x[j]*y[i] for i,j in ((1,2),(2,0),(0,1))))
            extent = [math.hypot(*length), math.dist(points[0], points[3]), math.dist(points[0], points[1])]
        else:
            x, y, z = (1,0,0), (0,1,0), (0,0,1)
            extent = [max(c)-min(c) for c in zip(*points)]
        # Keep the parent scale neutral so it cannot shear the child bones.
        scale = [16*d/s for d,s in zip(extent, size)] if joint != "Root" else [1,1,1]
        scales[bone] = [round(v,6) for v in scale]
        px, py, pz = pivot
        anchor = (-px/16, py/16, pz/16)
        arm = [s*(a-b)/16 for s,a,b in zip(scale, center, (-px,py,pz))]
        matrix = []
        for row, base, middle in zip(zip(x,y,z), origin, anchor):
            shift = base - sum(r*(a+b) for r,a,b in zip(row,arm,anchor))
            matrix.extend((*row,shift))
        parts.append(" ".join(map(str, (bone,joint,"-" if joint=="Root" else "Root",*pivot,*matrix))))

    part("body0","Root",(0,9,0),(0,9,0),(6,6,6))
    part("head","Head",(0,9,-3),(0,9,-7),(8,8,8))
    part("body1","Stomach",(0,9,9),(0,9,9),(10,8,12))
    for i in range(8):
        sign = 1 if i%2 == 0 else -1
        joint = ("RL" if sign == 1 else "LL")+str(4-i//2)
        depth = 2-i//2
        part(f"leg{i}",joint,(-4*sign,9,depth),(11*sign,9,depth),(16,2,2))
    return parts, scales


def mapping(model, group):
    if model == "creeper":
        return ["body Torso -", "head Head Torso"] + [
            f"leg{i} Leg_{side} Torso" for i,side in enumerate(("RB","LB","RF","LF"))]
    bones = ["body Chest -", "head Head Chest"]
    for side, suffix in (("right","R"), ("left","L")):
        bones.append(f"{side}arm Arm_{suffix} Chest")
        if side == "right":
            bones.append(f"{side}item Tool_{suffix} Arm_{suffix}")
        bones.append(f"{side}wing Wing_{suffix} Chest")
    return bones


def jointed(parts):
    return [" ".join((name, joint, parent, *map(str, pivot))) for name, joint, parent, pivot in parts]


def bake(jar, folder, exe):
    clips, rigs, requests = {}, {}, []

    def request(path, model, mode, bones):
        requests.append(f"{path} {source_clip(path)} {model} {mode} {len(bones)} "+" ".join(bones))

    with zipfile.ZipFile(jar) as z:
        for group, names in CLIPS.items():
            model = "biped" if group in ("illager","witch","biped/combat") else group
            key = "entity/"+model
            if key not in rigs:
                rigs[key] = json.loads(z.read(convert.PREFIX+key+".json"))
            if model == "spider":
                spider_parts, spider_scales = spider_mesh(rigs[key])
            for name in names.split():
                path = group+"/"+name
                clips[path] = json.loads(z.read(convert.PREFIX+"animations/"+path+".json"))
                if model == "spider":
                    request(path, model, "mesh", spider_parts)
                elif model in ("ravager", "enderman", "iron_golem", "hoglin"):
                    parts = {"ravager":RAVAGER, "enderman":ENDERMAN, "iron_golem":GOLEM, "hoglin":HOGLIN}[model]
                    if {row[1] for row in parts} != set(rigs[key]["armature"]["joints"]):
                        raise ValueError(f"{model} joint list does not match the source rig")
                    request(path, model, "joints", jointed(parts))
                elif group in HUMANOIDS:
                    request(path, model, "joints", jointed(JOINTS))
                else:
                    request(path, model, "trunk", mapping(model,group))
        # The host reads these two files. Shared clips are for the export only.
        rig, library = folder/"mob.efrg", folder/"mob.efac"
        rig.write_bytes(rig_cache.encode(rigs))
        library.write_bytes(convert.encode(clips))
        for path in (*BIPED, *ARCHERS):
            asset = source_clip(path)
            clips.setdefault(asset, json.loads(z.read(convert.PREFIX+"animations/"+asset+".json")))
            request(path, "biped", "joints", jointed(STRIDE_JOINTS if path in ARCHERS else JOINTS))
    combined = folder/"mob_export.efac"
    combined.write_bytes(convert.encode(clips))
    rows = subprocess.check_output([exe,rig,combined], input="\n".join(requests), text=True)
    result = {}
    for row in rows.splitlines():
        if row.startswith("clip "):
            _, path, length, frames = row.split()
            key = "animation.epicfight."+path.removeprefix("biped/").replace("/",".")
            lead = {"iron_golem/attack1":.2, "iron_golem/attack2":.34, "iron_golem/attack4":.16,
                    "hoglin/attack":.16}.get(path, LEAD.get(path.split("/")[-1],0))
            if path in BIPED:
                expected, lead = BIPED[path]
                if abs(float(length)-expected) > .0001:
                    raise ValueError(f"Unexpected length for {path}: {length}")
            speed = play_speed(path, float(length), lead)
            clip = {"animation_length":round((float(length)+lead)/speed,6),"loop":"hold_on_last_frame",
                    "override_previous_animation":True,"bones":{}}
            gait = path.split("/")[-1].removeprefix("archer_")
            if path == "illager/spellcast":
                # EVOKER_CAST_SPELL is a repeating, time-driven StaticAnimation.
                clip["loop"] = True
            elif gait in GAITS:
                clip["loop"] = True
                if not any(word in gait for word in STILL):
                    clip["anim_time_update"] = STRIDE
            result[key] = clip
            continue
        if row.startswith(("offset ", "scale ")):
            mode, frame, bone, *offset = row.split()
            if path in ARCHERS and bone.endswith("leg"):
                continue
            stamp = str(round((lead+float(length)*int(frame)/int(frames))/speed,6))
            axis = "scale" if mode == "scale" else "position"
            channel = clip["bones"].setdefault(bone,{"rotation":{}}).setdefault(axis,{})
            point = [round(float(v),4) for v in offset]
            if lead and frame=="0":
                channel["0.0"] = point
            channel[stamp] = point
            continue
        frame, bone, *angles = row.split()
        rot = [round(float(v),4) for v in angles]
        if len(rot)!=3 or not all(map(math.isfinite,rot)):
            raise ValueError(row)
        keys = clip["bones"].setdefault(bone,{"rotation":{}})["rotation"]
        if lead and frame=="0":
            keys["0.0"] = rot
        keys[str(round((lead+float(length)*int(frame)/int(frames))/speed,6))] = rot
    if len(result)!=len(requests) or not all(a["bones"] for a in result.values()):
        raise ValueError("Incomplete mob animation export")
    for line in requests:
        path, _, _, mode, *_ = line.split()
        clip = result["animation.epicfight."+path.removeprefix("biped/").replace("/",".")]
        if mode == "joints" and path not in ARCHERS and not path.startswith(("ravager/", "enderman/", "iron_golem/", "hoglin/")):
            finish(clip)
        if path in STAGGERS:
            # HitAnimation reaches the first pose at the end of this rig's
            # transition and the last 33 ms later. The host ends the hold.
            transition = STAGGERS[path]
            for bone in clip["bones"].values():
                for axis, keys in bone.items():
                    if isinstance(keys, dict):
                        first, last = list(keys.values())[0], list(keys.values())[-1]
                        bone[axis] = {"0.0": first, str(transition): first,
                                      str(round(transition + .033, 3)): last, "2.5": last}
            clip["animation_length"] = 2.5
        if mode == "mesh":
            for name, scale in spider_scales.items():
                clip["bones"][name]["scale"] = scale
        if mode == "trunk":
            continue
        for bone in clip["bones"].values():
            for axis, keys in bone.items():
                if isinstance(keys, dict):
                    bone[axis] = thin_keys(keys, .06 if axis == "rotation" else .012)
    result["animation.epicfight.undead.release"] = {"loop": False, "animation_length": .05,
                                                   "bones": {"waist": {"rotation": [0, 0, 0]}}}
    return result
