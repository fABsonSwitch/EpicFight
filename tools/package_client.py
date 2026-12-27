"""Build the authorized client test archive from a clean native build."""
import hashlib
import json
from pathlib import Path
import math
import subprocess
import sys
import tempfile
import zipfile
from prepare_local import MOD, prepare
from editor_assets import editor_assets, skill_pages
from weapon_pack import BINDING, HANDLES, OWNER, held_owner, TIERS, add_weapons, check_recipes, grip_animations
from viewmodel import TOOLS
import mob_rig

ROOT = Path(__file__).resolve().parents[1]
ICON = "84ccd67b163dca01f23c11c9c38d02403b9b0a286d07c8a48a4c52254d30f127"


PACK = "resource_packs/EpicFight/"
UUID = "fb919a95-d73c-45b5-b423-5ccebfadc21c"


RANGED_VIEWS = {"living.hold_crossbow": 2.6667, "combat.crossbow_reload": 1.1667,
                "combat.crossbow_aim": 5.3333, "combat.crossbow_shot": .3333,
                "combat.bow_aim": .6, "combat.bow_shot": .2}


def ranged_samples(animations):
    # Keep camera-relative Root offsets. Grounding or retiming these
    # tracks to the world pose moves the weapon through the camera.
    rows = ["EF_RANGED_1"]
    parts = ("waist", "body", "leftarm", "leftforearm", "leftitem", "leftelbow",
             "rightarm", "rightforearm", "rightitem", "rightelbow")
    for path, length in RANGED_VIEWS.items():
        kind, name = path.split(".")
        clip = animations.pop(f"animation.epicfight.{kind}.pov.{name}")
        if abs(clip["animation_length"]-length) > .00001:
            raise ValueError("Unexpected ranged camera duration for "+path)
        stamps = list(clip["bones"]["waist"]["rotation"])
        rows.append(f"{name} {length} {len(stamps)}")
        for part in parts:
            rows.append(part)
            bone = clip["bones"][part]
            for t in stamps:
                values = bone.get("position", {}).get(t, [0]*3) + bone["rotation"][t] + [1]*3
                if len(values)!=9 or any(not math.isfinite(v) or abs(v)>3600 for v in values):
                    raise ValueError("Invalid camera key for "+name)
                rows.append(" ".join(map(str, values)))
    return "\n".join(rows)+"\n"


def gait_samples(animations, jar):
    """Keep locomotion independent of ranged and item use animations."""
    with zipfile.ZipFile(jar) as source:
        for move in ("bow_aim_mid", "bow_shot_mid", "crossbow_aim_mid", "crossbow_shot_mid",
                     "javelin_aim_mid", "javelin_throw_mid", "crossbow_reload"):
            mask = json.loads(source.read("assets/epicfight/animmodels/animations/biped/combat/data/"+move+".json"))
            kind = "arms" if move == "crossbow_reload" else "root_upper_joints"
            if mask["layer"] != "COMPOSITE_LAYER" or mask["masks"] != [{"livingmotion": "ALL", "type": kind}]:
                raise ValueError("Review ranged layer "+move)
        for use in ("eat_mainhand", "drink_mainhand", "spyglass_mainhand", "dig_mainhand"):
            mask = json.loads(source.read("assets/epicfight/animmodels/animations/biped/living/data/"+use+".json"))
            expected = {"ALL": "right_arms_body"}
            if use == "spyglass_mainhand":
                expected = {"ALL": "root_upper_joints", "SWIM": "right_arms_body"}
            elif use == "dig_mainhand":
                expected = {"ALL": "root_upper_joints", "SWIM": "arms", "FLY": "arms"}
            masks = {row["livingmotion"]: row["type"] for row in mask["masks"]}
            if mask["layer"] != "COMPOSITE_LAYER" or masks != expected:
                raise ValueError("Review item use layer "+use)
    rows = ["EF_GAIT_3"]
    for name in ("walk", "run", "living.sneak", "living.kneel", "living.idle",
                 "living.jump", "living.fall", "living.float", "living.swim", "living.fly",
                 "living.creative_idle", "living.creative_fly_forward", "living.creative_fly_backward",
                 "living.mount", "living.sit"):
        clip = animations["animation.epicfight."+name]
        stamps = list(clip["bones"]["waist"]["rotation"])
        rows.append(f"{name} {clip['animation_length']} {len(stamps)}")
        for part in ("waist", "body", "leftleg", "rightleg", "leftshin", "rightshin", "leftknee", "rightknee",
                     "leftkneefront", "rightkneefront", "leftkneefrontpants", "rightkneefrontpants",
                     "leftarm", "leftforearm", "leftelbow", "leftitem"):
            bone = clip["bones"][part]
            rows.append(part)
            for t in stamps:
                values = bone.get("position", {}).get(t, [0]*3)+bone["rotation"][t]+bone.get("scale", {}).get(t, [1]*3)
                if len(values)!=9 or any(not math.isfinite(v) or abs(v)>3600 for v in values):
                    raise ValueError("Invalid gait key for "+name+part)
                rows.append(" ".join(map(str, values)))
    return "\n".join(rows)+"\n"


def aim_samples(animations):
    """Export matched high, low and prone clips for the articulated renderer."""
    rows = ["EF_AIM_1"]
    for move in ("bow_aim", "bow_shot", "crossbow_aim", "crossbow_shot",
                 "javelin_aim", "javelin_throw"):
        name = "animation.epicfight.combat."+move+"_"
        base, *variants = (animations[name+d] for d in ("mid", "up", "down", "lying"))
        stamps = list(base["bones"]["waist"]["rotation"])
        length = base["animation_length"]
        if len(base["bones"]) != 20 or not 2 <= len(stamps) <= 64:
            raise ValueError("Unexpected aim skeleton or duration in "+name)
        if any(abs(float(t)-length*i/(len(stamps)-1)) > 1.e-6 for i,t in enumerate(stamps)):
            raise ValueError("Uneven aim samples in "+name)
        rows.append(f"{name}mid {length} {len(stamps)}")
        for part in sorted(base["bones"]):
            rows.append(part)
            for variant in variants:
                bone = variant["bones"][part]
                if variant["animation_length"] != length or any(list(c) != stamps for c in bone.values()):
                    raise ValueError("Mismatched aim timeline in "+name+part)
                for t in stamps:
                    values = (bone.get("position", {}).get(t, [0]*3) + bone["rotation"][t]
                              + bone.get("scale", {}).get(t, [1]*3))
                    if len(values) != 9 or not all(math.isfinite(v) and abs(v)<=3600 for v in values):
                        raise ValueError("Invalid aim pose in "+name+part)
                    rows.append(" ".join(map(str, values)))
    return "\n".join(rows)+"\n"


def refine_attack(clip, hand):
    # Keep every original 60 Hz key. Within it, approximate the Java pose
    # using Bedrock's linear channel interpolation, retaining a shared
    # timestamp when a joint misses by over 0.4 degrees or 0.04 pixels.
    channels = [(curve, .4 if kind == "rotation" else .04)
                for bone in clip["bones"].values() for kind, curve in bone.items()]
    times = list(channels[0][0])
    if len(times) % 4 != 1 or any(list(curve) != times for curve, _ in channels):
        raise ValueError("Mismatched attack samples")
    keep = set(times[::4])

    def split(start, end):
        if end-start <= 1:
            return
        for index in range(start+1, end):
            t = (index-start)/(end-start)
            for curve, tolerance in channels:
                a, b, actual = (curve[times[i]] for i in (start, end, index))
                if any(abs(x+(y-x)*t-z) > tolerance for x, y, z in zip(a, b, actual, strict=True)):
                    mid = (start+end)//2
                    keep.add(times[mid])
                    split(start, mid)
                    split(mid, end)
                    return

    for start in range(0, len(times)-1, 4):
        split(start, start+4)
    for target, stamps in ((clip, keep), (hand, set(times[::4]))):
        for bone in target["bones"].values():
            for kind, curve in bone.items():
                bone[kind] = {k: v for k, v in curve.items() if k in stamps}


# These fixed-rate clips use the host action clock. Its first tick has
# already run when the local client receives the animation packet.
CONTACT_CLOCKS = {"animation.epicfight."+path for path in (
    "combat.greatsword_auto1", "combat.longsword_auto1", "combat.tachi_auto1",
    "skill.sharp_stab",
)}


def align_contact_clock(clip):
    rate = "(v.epicfight_speed ?? 1.0)"
    if clip.get("anim_time_update") != "q.anim_time + q.delta_time * "+rate:
        raise ValueError("Expected a constant rate contact track")
    clip["anim_time_update"] = (
        "q.anim_time + (q.delta_time + (q.anim_time == 0.0 ? 0.05 : 0.0)) * "+rate
    )


def add_lead(clip, lead):
    clip["animation_length"] = round(clip["animation_length"] + lead, 6)
    for bone in clip["bones"].values():
        for axis, curve in bone.items():
            moved = {str(round(float(t)+lead, 6)): v for t, v in curve.items()}
            if not moved or min(map(float, moved)) != lead or max(map(float, moved)) != clip["animation_length"]:
                raise ValueError("Misaligned transition for "+axis)
            bone[axis] = {"0.0": next(iter(moved.values())), **moved}


def arm_motion(path, side, x, y, z, pitch, yaw, roll):
    if path.startswith(("combat/fist_", "skill/relentless_combo")):
        # A jab extends towards the crosshair. Blade roll would turn the
        # glove sideways. Use inward wrist travel for punch extension.
        sign = 1 if side == "rightarm" else -1
        advance = max(0., min(1., -sign*x*3.2))
        return ((11*x, 12*y+advance, 4.5*advance-3*z),
                (-6*advance, sign*6*advance, -sign*4*advance))
    return ((7*x, 6.5*y, -4*z), (.27*pitch, .23*yaw, .26*roll))


def mix_stance(base, upper, sides=('right', 'left')):
    """Resample arm tracks onto the exact clock used by the legs."""
    result = dict(base, bones=base["bones"].copy())
    for joint in ("rightarm", "rightforearm", "rightelbow", "rightitem", "leftarm", "leftforearm", "leftelbow", "leftitem"):
        if not joint.startswith(sides) or joint not in upper["bones"]:
            continue
        times = list(base["bones"][joint]["rotation"])
        result["bones"][joint] = {}
        for channel, keys in upper["bones"][joint].items():
            frames = list(keys.values())
            curve = {}
            for i, stamp in enumerate(times):
                phase = i/(len(times)-1)
                t = (1 if i == len(times)-1 else phase % 1)*(len(frames)-1)
                a = int(t)
                b = min(a+1, len(frames)-1)
                curve[stamp] = [round(p+(q-p)*(t-a), 4) for p, q in zip(frames[a], frames[b])]
            result["bones"][joint][channel] = curve
    return result


def stance_sides(masks, event):
    types = {row["livingmotion"]: row["type"] for row in masks}
    active = types.get(event.upper(), types["ALL"])
    return {"arms": ("right", "left"), "right_arms": ("right",), "left_arms": ("left",)}[active]


EMOTES = {"frustrated": 1.4, "hopak": .6667, "laugh": 2.15,
          "salute": 1.2, "slit_throat": 1.8, "wave_hand": .9667}


def export_library(folder, jar, emotes):
    # The host uses the pinned Forge combat cache, even with NeoForge cosmetics.
    path = folder / "animations.efac"
    if not emotes:
        return path
    import convert
    clips = convert.decode(path.read_bytes())
    with zipfile.ZipFile(emotes) as art, zipfile.ZipFile(jar) as source:
        rig = convert.PREFIX + "entity/biped.json"
        if json.loads(art.read(rig))["armature"] != json.loads(source.read(rig))["armature"]:
            raise ValueError("Incompatible emote skeleton")
        for name in EMOTES:
            key = "biped/emote/" + name
            clips[key] = json.loads(art.read(convert.PREFIX + "animations/" + key + ".json"))
    combined = folder / "export.efac"
    combined.write_bytes(convert.encode(clips))
    return combined


def animation_assets(folder, jar, joints=False, visuals=None, emotes=None):
    exe = ROOT / "build/core/exportSword.exe"
    if not exe.exists():
        exe = ROOT / "build/baseline/exportSword.exe"
    samples = subprocess.check_output(
        [exe, folder/"armatures.efrg", export_library(folder, jar, emotes)] + (["--joints"] if joints else []), text=True)
    animations = {}
    views = {}
    links = {}
    chains = set()
    recovery = {}
    layers = set()
    aliases = {"combat/sword_auto1":"sword_1", "combat/sword_auto2":"sword_2",
               "combat/sword_auto3":"sword_3", "combat/sword_dash":"sword_4",
               "living/walk":"walk", "living/run":"run"}
    def animation_key(path):
        path = path.removeprefix("biped/")
        return "animation.epicfight." + aliases.get(path, path.replace("/", "."))

    for row in samples.splitlines():
        if row.startswith("chain "):
            chains.add(tuple(map(animation_key, row.split()[1:])))
            continue
        if row.startswith("layer "):
            layers.add(row.split()[1])
            continue
        if row.startswith("clip "):
            _, path, length, count, loop, lead, unlock = row.split()
            path = path.removeprefix("biped/")
            key = animation_key(path)
            duration, steps = float(length), int(count)
            if float(unlock) > 0:
                links[key] = float(lead)
                recovery[key] = float(unlock)
            if key in animations:
                raise ValueError(key)
            moving = bool(int(loop)) and path != "living/jump"
            data = {"animation_length": duration, "loop": moving,
                    "override_previous_animation": True, "bones": {}}
            if path.startswith(("combat/", "skill/revelation_", "skill/eviscerate_", "skill/sweeping_edge", "skill/sharp_stab", "skill/rushing_tempo", "skill/heartpiercer", "skill/blade_rush_", "skill/battojutsu", "skill/grasping_spire_", "skill/relentless_combo", "skill/dancing_edge", "skill/everlasting_allegiance_", "skill/tsunami", "skill/wrathful_lighting", "skill/the_guillotine")) and not any(k in path for k in ["_aim_", "_throw_", "_shot_", "_reload"]):
                data["anim_time_update"] = "q.anim_time + q.delta_time * (v.epicfight_speed ?? 1.0)"
            if path=="skill/greatsword_slam":
                data["anim_time_update"] = "q.anim_time + q.delta_time * ((q.anim_time < 0.25) ? (v.epicfight_speed ?? 1.0) : 1.0)"
            if path=="skill/steel_whirlwind":
                data["anim_time_update"] = "q.anim_time + q.delta_time * ((q.anim_time < 1.20) ? (v.epicfight_speed ?? 1.0) : 1.0)"
            if path=="skill/steel_whirlwind_charging":
                data["loop"] = "hold_on_last_frame"
            animations[key] = data
            continue
        if row.startswith("offset "):
            _, frame, bone, *values = row.split()
            stamp = str(round(int(frame)*duration/steps, 6))
            channel = data["bones"].setdefault(bone, {"rotation": {}})
            channel.setdefault("position", {})[stamp] = [round(float(v), 4) for v in values]
            continue
        if row.startswith("view "):
            _, frame, side, *pose = row.split()
            x, y, z, pitch, yaw, roll = map(float, pose)
            name = key.replace("animation.epicfight.", "animation.epicfight.view.")
            data["loop"] = "hold_on_last_frame"
            track = views.setdefault(name, {
                "animation_length": duration, "loop": "hold_on_last_frame",
                "blend_weight": "(v.is_first_person ?? 0) && !(v.epicfight_hide_arms ?? 0)",
                "anim_time_update": data["anim_time_update"],
                "bones": {}})
            stamp = str(round(int(frame)*duration/steps, 6))
            arm = track["bones"].setdefault(side, {"position": {}, "rotation": {}})
            # Adapt eye-space blocks to an additive offset on the arm.
            # Its child item receives the same transform exactly once.
            position, rotation = arm_motion(path, side, x, y, z, pitch, yaw, roll)
            arm["position"][stamp] = [round(v, 4) for v in position]
            arm["rotation"][stamp] = [round(v, 4) for v in rotation]
            continue
        frame, bone, *angles = row.split()
        rotation = data["bones"].setdefault(bone, {"rotation": {}})["rotation"]
        x, y, z = map(float, angles)
        rotation[str(round(int(frame)*duration/steps, 6))] = [round(v, 4) for v in (-x, y, -z)]
    reactions = {}
    # Vanilla-shaped reactions for other players. Mobs use mob_pack's clips.
    for path, length in (("interact.neutralized", 2.), ("interact.blade_rush_hit", 1.4), ("combat.hit_short", .05),
                         ("combat.hit_long", .75), ("combat.knockdown", 2.3333)):
        victim = "animation.epicfight." + path
        reaction = animations.pop(victim)
        expected = {"waist", "body", "head", "leftarm", "rightarm", "leftleg", "rightleg"}
        if (set(reaction["bones"]) != expected
                or reaction["loop"]
                or reaction["animation_length"] != length):
            raise ValueError("Missing reaction " + path)
        reaction.pop("anim_time_update", None)
        for joint, bone in reaction["bones"].items():
            channels = {"position", "rotation"} if joint == "waist" else {"rotation"}
            if set(bone) != channels or any(
                    len(keys) != round(60*length)+1 or not all(math.isfinite(v) for vec in keys.values() for v in vec)
                    for keys in bone.values()):
                raise ValueError("Incomplete reaction " + path)
            # HitAnimation's link reaches the first pose at 50 ms,
            # then reaches the last 33 ms later. The host ends the hold.
            if path == "combat.hit_short":
                for axis, keys in bone.items():
                    bone[axis] = {"0.0": keys["0.0"], "0.05": keys["0.0"],
                                  "0.083": keys["0.05"], "2.5": keys["0.05"]}
        if path == "combat.hit_short":
            reaction["animation_length"] = 2.5
        reactions[victim] = reaction
    attacks = 96 + 2  # Damaging actions plus the trident call and catch
    if emotes:
        for name, duration in EMOTES.items():
            anim = animations["animation.epicfight.emote."+name]
            if abs(anim["animation_length"]-duration) > .0001 or anim["loop"] != (name == "hopak"):
                raise ValueError("Unexpected emote timing for "+name)
    # Player reactions use the whole skeleton, including knees and wrists.
    death = animations["animation.epicfight.living.death"]
    if death["loop"] or abs(death["animation_length"] - 1.3333) > .0001:
        raise ValueError("Unexpected player death duration")
    sleep = animations["animation.epicfight.living.sleep"]
    if not sleep["loop"] or abs(sleep["animation_length"] - 2.6667) > .0001:
        raise ValueError("Unexpected sleeping cycle")
    landing = animations["animation.epicfight.living.landing"]
    if landing["loop"] or abs(landing["animation_length"] - .8333) > .0001:
        raise ValueError("Unexpected Tsunami landing recovery")
    mounted_hit = animations["animation.epicfight.combat.hit_on_mount"]
    if mounted_hit["loop"] or mounted_hit["animation_length"] != .6:
        raise ValueError("Invalid mounted hit timeline")
    if len(animations) != attacks + 119 + (1 + len(RANGED_VIEWS) if joints else 0) + (len(EMOTES) if emotes else 0) or "animation.epicfight.skill.sharp_stab" not in animations:
        raise ValueError("Missing combat, skill or movement clip")
    # The trident recall also has a lead but uses the original sample rate.
    refined = {key for key in links if joints and ".everlasting_allegiance_" not in key}
    for key,data in animations.items():
        if len(data["bones"]) != (17 if joints else 9):
            raise ValueError(f"Missing joints in {key}")
        for name, bone in data["bones"].items():
            keys = bone["rotation"]
            back = ".emote." in key and name in ("leftitem", "rightitem")
            if back or (joints and name in ("rightarm", "leftarm", "rightitem", "leftitem", "waist", "rightleg",
                                           "leftleg", "rightelbow", "leftelbow", "rightknee", "leftknee")):
                curve = bone["position"]
                if back and (max(map(abs, (v for pt in curve.values() for v in pt))) > 40
                             or len(set(map(tuple, curve.values()))) < 2):
                    raise ValueError("Invalid back socket in "+key+" "+name)
                if curve.keys() != keys.keys() or any(len(v) != 3 or not all(map(math.isfinite, v)) for v in curve.values()):
                    raise ValueError("Incomplete socket motion in "+key+" "+name)
            steps = max(1, round(60*data["animation_length"]))
            if key in refined:
                steps *= 4
            if len(keys) != steps+1 or any(not math.isfinite(v) for a in keys.values() for v in a):
                raise ValueError(key+" "+name)
    for key in refined:
        refine_attack(animations[key], views[key.replace("animation.epicfight.", "animation.epicfight.view.")])
    for key, data in animations.items():
        if not key.endswith("airslash"):
            continue
        for bone in data["bones"].values():
            values = list(bone["rotation"].values())
            if any(abs(a-b) > 150 for u,v in zip(values, values[1:]) for a,b in zip(u,v)):
                raise ValueError("Discontinuous airborne rotation in " + key)
    if joints:
        (folder / "ranged.txt").write_text(ranged_samples(animations), encoding="ascii")
        from player_rig import ground_pose, ground_roll, bridge_knees, align_combo, camera_run, crouch_clearance
        from viewmodel import ground_attack
        for idle, *strikes in sorted(chains):
            align_combo(animations[idle]["bones"], [(animations[k]["bones"], recovery[k]) for k in strikes])
        for key, clip in animations.items():
            ground = ground_attack if key in links else ground_pose
            if ground is ground_pose:
                ground(key, clip["bones"], clearance=False)
            else:
                ground(key, clip["bones"])
            if key.startswith(("animation.epicfight.skill.roll_", "animation.epicfight.skill.knockdown_wakeup_")) or key.endswith(".player_knockdown") or clip is death:
                ground_roll(clip["bones"], smooth=key.startswith("animation.epicfight.skill.roll_"))
            bridge_knees(clip["bones"])
        with zipfile.ZipFile(jar) as source:
            run = json.loads(source.read("assets/epicfight/animmodels/animations/biped/living/pov/run_greatsword.json"))
            if any(t != dict(loc=[0]*3, rot=[1,0,0,0], sca=[1]*3) for t in run["camera"]["transform"]):
                raise ValueError("Greatsword camera transform changed")
        (folder / "gait.txt").write_text(gait_samples(animations, jar), encoding="ascii")
        # Native sample tables carry only numbers. Apply the conditional
        # low-ceiling correction to the resource animation after export.
        for state in ("kneel", "sneak"):
            crouch_clearance(animations["animation.epicfight.living."+state]["bones"])
        camera_run(animations)
    # Bedrock advances the new clip while blending. Keep its opening pose
    # for the Java link, then advance every channel on the same clock.
    if len(links) != attacks:
        raise ValueError("Missing attack transition times")
    if emotes:
        for name in EMOTES:
            if name != "hopak":
                links["animation.epicfight.emote."+name] = .10 if name in ("frustrated", "laugh") else .15
    for name, lead in links.items():
        targets = [animations[name]]
        if ".emote." not in name:
            targets.append(views[name.replace("animation.epicfight.", "animation.epicfight.view.")])
        for clip in targets:
            add_lead(clip, lead)
            if name in CONTACT_CLOCKS:
                align_contact_clock(clip)
    # Several Java stances are upper-body layers, not replacement gaits.
    # Preserve the lower-body motion and use the stance at matching phase.
    required = {"layer.tachi.walk", "layer.tachi.run", "layer.tachi.swim", "layer.crossbow.walk"}
    if not required <= layers:
        raise ValueError("Missing movement layers. Rebuild exportSword.")
    with zipfile.ZipFile(jar) as source:
        for name in sorted(layers):
            _, stance, event = name.split(".")
            upper = animations["animation.epicfight.living.hold_"+stance]
            base = animations["animation.epicfight." + (event if event in ("walk","run") else "living."+event)]
            path = "assets/epicfight/animmodels/animations/biped/living/data/hold_"+stance+".json"
            if name == "layer.uchigatana.sneak":
                upper = animations["animation.epicfight.living.walk_uchigatana"]
                data = json.loads(source.read(path.replace("hold_", "walk_")))["multilayer"]["composite"]
            else:
                data = json.loads(source.read(path))
            sides = stance_sides(data["masks"], event)
            animations["animation.epicfight."+name] = mix_stance(base, upper, sides=sides)
        # MapCapability changes the arm mask with the occupied hand.
        for hand in ("mainhand", "offhand", "twohand"):
            for state in ("idle", "kneel", "walk", "run", "sneak", "swim", "float", "sit", "mount"):
                motion = "hold_map_"+hand+("" if state in ("idle", "kneel") else "_move")
                path = "assets/epicfight/animmodels/animations/biped/living/data/"+motion+".json"
                masks = json.loads(source.read(path))["masks"]
                base = animations["animation.epicfight."+(state if state in ("walk", "run") else "living."+state)]
                arms = animations["animation.epicfight.living."+motion]
                animations["animation.epicfight.layer.map_"+hand+"."+state] = mix_stance(
                    base, arms, sides=stance_sides(masks, state))
    for name, clip in animations.items():
        if ".layer." not in name:
            continue
        for channel in clip["bones"].values():
            if max(map(float, channel["rotation"])) != clip["animation_length"]:
                raise ValueError("Mismatched layer duration in "+name)
        if name.endswith((".walk", ".run")):
            for side in ("leftleg", "rightleg"):
                pitch = [a[0] for a in clip["bones"][side]["rotation"].values()]
                if max(pitch)-min(pitch) < 20:
                    raise ValueError("Missing stride in "+name)
    if len(views) != attacks:
        raise ValueError(f"Expected {attacks} first person motions, got {len(views)}")
    # Keep the camera pose separate from the model-space guard. Carry
    # the source recoil and stance through both forearms, keeping the
    # weapon parented to the wrist throughout the transition.
    for key, clip in animations.items():
        if ".skill.guard_" not in key:
            continue
        guard = {"loop": clip["loop"], "animation_length": clip["animation_length"],
                 "blend_weight": "(v.is_first_person ?? 0) && !(v.epicfight_hide_arms ?? 0)", "bones": {}}
        for arm, sign in (("rightarm", -1), ("leftarm", 1)):
            rotation, position = {}, {}
            for t, (x, y, z) in clip["bones"][arm]["rotation"].items():
                raise_arm = min(1., max(0., -x/100.))
                rotation[t] = [round(.17*x, 3), round(.17*y, 3), round(.36*z, 3)]
                position[t] = [round(sign*(1.5+2.5*raise_arm), 3), round(1.+2.5*raise_arm, 3), 1.25]
            guard["bones"][arm] = {"position": position, "rotation": rotation}
        views[key.replace("animation.epicfight.", "animation.epicfight.view.")] = guard
    if len(views) != attacks + 19:
        raise ValueError("Incomplete first-person guard set")
    for name in ("sword", "longsword", "dualsword", "spear", "uchigatana", "greatsword"):
        key = "animation.epicfight.skill.guard_"+name
        animations[key+".walk"] = mix_stance(animations["animation.epicfight.walk"], animations[key])
    if joints:
        # Carry the actual elbow curve into eye space. Restrict the
        # angle there because the stock camera sits inside the shoulder.
        for key, view in views.items():
            source = animations[key.replace("animation.epicfight.view.", "animation.epicfight.")]
            for side in ("right", "left"):
                joint = side+"forearm"
                curve = source["bones"][joint]["rotation"]
                view["bones"][joint] = {"rotation": {
                    t: [round(.32*max(-135.,min(15.,a[0])), 3), round(.15*a[1], 3), round(.15*a[2], 3)]
                    for t, a in curve.items()}}
    for key, clip in animations.items():
        # Let the current skin and look controller own the head. The
        # rotation track on the parent torso still follows the source.
        authored = joints and (key.startswith(("animation.epicfight.combat.trident_auto", "animation.epicfight.skill.tsunami",
                                                   "animation.epicfight.skill.roll_", "animation.epicfight.skill.knockdown_wakeup_")) or
                               key.endswith((".kneel", ".sneak", ".player_knockdown", ".player_hit_long", ".player_hit", ".hit_on_mount", ".landing", ".sleep", ".death")))
        if not authored and key not in ("animation.epicfight.emote.frustrated", "animation.epicfight.emote.slit_throat"):
            clip["bones"].pop("head", None)
        clip["blend_weight"] = "1.0 - (v.is_first_person ?? 0)"
    if joints:
        for key, clip in animations.items():
            clip["blend_weight"] = "(!(v.is_first_person ?? 0) || (v.epicfight_rig ?? 0))"
            if ".emote." not in key:
                clip["blend_weight"] += " && (v.ef_local ?? 0)"
        from player_rig import align_sleep
        align_sleep(sleep)
        death["loop"] = "hold_on_last_frame"
        # A held attack, emote or locomotion packet may still exist when
        # the death screen opens. It must not pose a second body.
        for clip in animations.values():
            if clip is not death:
                clip["blend_weight"] += " && !(v.ef_fallen ?? 0)"
        for reaction in (landing, mounted_hit, death):
            if len({tuple(angle) for angle in reaction["bones"]["head"]["rotation"].values()}) < 4:
                raise ValueError("Player reaction lost the authored neck motion")
        for clip in views.values():
            clip["blend_weight"] += " && !(v.epicfight_rig ?? 0)"
    for kind, length, directions in (("roll", .6333, ("forward", "backward")),
                                      ("knockdown_wakeup", .6, ("left", "right")),
                                      ("step", .35, ("forward", "backward", "left", "right"))):
        for direction in directions:
            path = "skill."+kind+"_"+direction
            body = animations["animation.epicfight."+path]
            eye = animations.pop("animation.epicfight.skill.pov."+kind+"_"+direction, None)
            if (eye is None) != (direction in ("left", "right")):
                raise ValueError("Unexpected dodge camera tracks for "+path)
            # Forge uses the body clip for both lateral directions.
            if eye is None:
                eye = dict(body)
            for track in (body, eye):
                if track["loop"] or abs(track["animation_length"] - length) > .0001:
                    raise ValueError("Unexpected dodge timeline for "+path)
            # Both DodgeAnimation constructors use a 100 ms entrance.
            # Lateral tracks share bones, so shift that timeline only once.
            add_lead(body, .1)
            if eye["bones"] is body["bones"]:
                eye["animation_length"] = body["animation_length"]
            else:
                add_lead(eye, .1)
            eye["blend_weight"] = "(v.is_first_person ?? 0) && !(v.epicfight_hide_arms ?? 0)"
            if joints and kind == "roll":
                # The Java eye clip stays upright. Keep its rotations out
                # of the world skeleton, including equipment passes.
                body["blend_weight"] = "!(v.is_first_person ?? 0) && (v.ef_local ?? 0)"
            elif joints:
                from player_rig import camera_channels
                if eye["bones"] is not body["bones"]:
                    camera_channels(body, eye, body["bones"])
                eye["blend_weight"] += " && !(v.epicfight_rig ?? 0)"
            views["animation.epicfight.view."+path] = eye
    if joints:
        # The host changes these poses at tick boundaries. A finite clip
        # would otherwise return to bind pose on the last partial tick.
        # Java HitAnimation links to the initial pose, then hits the
        # endpoint two frames later and holds it until stagger expires.
        recoil = animations["animation.epicfight.combat.player_hit"]
        if recoil["animation_length"] != .05 or recoil["loop"]:
            raise ValueError("Unexpected player hit timeline")
        for channels in recoil["bones"].values():
            for axis, keys in channels.items():
                first, last = list(keys.values())[0], list(keys.values())[-1]
                channels[axis] = {"0.0": first, "0.05": first, "0.083": last}
        recoil["animation_length"] = .083
        heavy = animations["animation.epicfight.combat.player_hit_long"]
        if heavy["animation_length"] != .75 or heavy["loop"]:
            raise ValueError("Unexpected heavy hit timeline")
        add_lead(heavy, .08)
        prone = animations["animation.epicfight.combat.player_knockdown"]
        if abs(prone["animation_length"]-2.3333) > .0001 or prone["loop"]:
            raise ValueError("Invalid knockdown timeline")
        add_lead(prone, .08)
        endpoints = ("combat.player_knockdown", "skill.knockdown_wakeup_", "combat.player_hit_long", "combat.player_hit", "living.landing", "combat.hit_on_mount", "skill.roll_", "skill.step_", "combat.bow_shot_",
                     "combat.crossbow_shot_", "combat.javelin_throw_", "combat.crossbow_reload")
        held = [clip for key, clip in animations.items()
                if key.removeprefix("animation.epicfight.").startswith(endpoints)]
        if len(held) != 26 or any(clip["loop"] for clip in held):
            raise ValueError("Unexpected host-controlled endpoints")
        for clip in held:
            clip["loop"] = "hold_on_last_frame"
    # AimAnimation slows as a bow or trident approaches full draw.
    # A loaded crossbow is already at the ready.
    for key, clip in animations.items():
        if key.startswith(("animation.epicfight.combat.javelin_aim_", "animation.epicfight.combat.bow_aim_")):
            length = clip["animation_length"]
            clip["loop"] = "hold_on_last_frame"
            clip["anim_time_update"] = (f"math.min({length}, q.anim_time + q.delta_time * "
                                        f"(1.0 - q.anim_time / {length}))")
    # Mover clips have no dedicated POV asset in the Forge armature.
    for name in ("demolition_leap", "demolition_leap_charge", "phantom_ascent_forward", "phantom_ascent_backward"):
        body = animations["animation.epicfight.skill."+name]
        if name == "demolition_leap_charge":
            # ReusableSources.CHARGING slows the last pose asymptotically.
            body["loop"] = "hold_on_last_frame"
            body["anim_time_update"] = "math.min(0.5, q.anim_time + q.delta_time * (1.0 - 4.0*q.anim_time*q.anim_time))"
        condition = "(v.is_first_person ?? 0) && !(v.epicfight_hide_arms ?? 0)"
        if joints:
            condition += " && !(v.epicfight_rig ?? 0)"
        views["animation.epicfight.view.skill."+name] = dict(body, blend_weight=condition)
    charge = animations["animation.epicfight.skill.steel_whirlwind_charging"]
    walking = animations["animation.epicfight.walk"]
    upper = {k:v for k,v in charge["bones"].items() if not any(
        part in k for part in ("leg","knee","shin"))}
    animations["animation.epicfight.skill.steel_whirlwind_charging.walk"] = dict(
        walking, bones=dict(walking["bones"], **{k:{ch:list(keys.values())[-1] for ch,keys in channels.items()}
                                              for k,channels in upper.items()}))
    # Player movement only. Keep the independent skill, view and mob clocks.
    for key, clip in animations.items():
        name = key.removeprefix("animation.epicfight.")
        if name == "living.climb":
            duration = clip["animation_length"]
            if duration <= 0 or clip["loop"] is not True or "anim_time_update" in clip:
                raise ValueError("Unexpected climbing timeline")
            if joints:
                # Only hide a wrist with a replacement equipment mesh.
                # Ordinary items use the exported chest socket directly.
                clip["bones"]["rightitem"]["scale"] = [
                    "((v.ef_back ?? 0) && (v.ef_slot ?? -1) >= 0) ? 0.0 : 1.0"] * 3
            # Wrap at zero when descending. Keep time continuous across a stop or reversal.
            clip["anim_time_update"] = (
                f"math.mod(q.anim_time + q.delta_time * (v.ef_climb ?? 0.0) + {duration}, {duration})")
        if (name in ("walk", "run", "living.sneak", "living.swim")
                or name.startswith(("living.walk_", "living.run_"))
                or name.endswith((".walk", ".run", ".sneak", ".swim"))):
            if "anim_time_update" in clip or clip["loop"] is not True:
                raise ValueError("Unexpected player movement timeline " + name)
            clip["anim_time_update"] = "q.anim_time + q.delta_time * (v.ef_stride ?? 1.0)"
    animations.update(views)
    animations.update(reactions)
    # BattojutsuSkill supplies -0.65 to ActionAnimation.setLinkAnimation.
    # Preserve the link, but start it at the draw pose in both cameras.
    for move in ("battojutsu", "battojutsu_dash"):
        for view in ("", "view."):
            key = "animation.epicfight."+view+"skill."+move
            source = animations[key]
            bones = {}
            for joint, channels in source["bones"].items():
                bones[joint] = {}
                for axis, curve in channels.items():
                    trimmed = {str(round(float(t)-.65, 6)): v for t, v in curve.items() if float(t) >= .8}
                    bones[joint][axis] = {"0.0": trimmed["0.15"], **trimmed}
            animations[key+".draw"] = dict(source, bones=bones, animation_length=1.0)
    animations.update(grip_animations(visuals or jar, joints))
    # Keep a separate arm layer active throughout weapon use.
    # The extra layer adds an eye-space offset only in first person.
    fp = "((v.is_first_person ?? 0) && !(v.epicfight_rig ?? 0))" if joints else "(v.is_first_person ?? 0)"
    animations["animation.epicfight.arms"] = {"loop": True, "animation_length": 1, "bones": {
        "rightarm": {"position": ["v.epicfight_body = 0.0; v.epicfight_hide_arms = 0.0; return -1.0 * "+fp+";", "1.75 * "+fp, "1.25 * "+fp]},
        "leftarm": {"position": ["-16.25 * "+fp, "-10.75 * "+fp, "9 * "+fp],
                    "rotation": ["40 * "+fp, "-20 * "+fp, "-155 * "+fp]}}}
    # Both fists use the same guard height. The left and right tool
    # tracks drive punches independently of the standing guard.
    for guard, torso in (("gauntlet", "0.0"), ("unarmed_guard", "1.0")):
        bones = {
            "rightarm": {"position": [f"v.epicfight_body = {torso}; v.epicfight_hide_arms = 0.0; return -1.0 * {fp};",
                                      "2.25 * "+fp, "1.0 * "+fp]},
            "leftarm": {"position": ["-12.5 * "+fp, "-7.75 * "+fp, "13 * "+fp],
                        "rotation": ["95 * "+fp, "45 * "+fp, "-115 * "+fp]}}
        if guard == "unarmed_guard":
            bones["body"] = {"rotation": [fp+" ? -q.target_x_rotation : 0.0", 0, 0]}
        animations["animation.epicfight."+guard] = {"loop": True, "animation_length": 1, "bones": bones}
    # Keep the normal eye point and cancel the stock first-person
    # pitch on the torso when looking down. Leave the head hidden.
    animations["animation.epicfight.unarmed_body"] = {"loop": True, "animation_length": 1, "bones": {
        "body": {"rotation": ["v.epicfight_body = 1.0; v.epicfight_hide_arms = 1.0; return (v.is_first_person ?? 0) ? -q.target_x_rotation : 0.0;", 0, 0]}}}
    animations["animation.epicfight.arms_off"] = {"animation_length": .05,
        "bones": {"rightarm": {"position": ["v.epicfight_body = 0.0; v.epicfight_hide_arms = 1.0; return 0.0;", 0, 0]}}}
    # The stock empty-hand pose places the pivot seven pixels below
    # the shoulder. Centre it a further two pixels down inside the fist.
    if joints:
        # Bedrock's in-hand camera looks along +Z. Turn the entire
        # articulated body to put the player's right hand on screen right.
        # Keep camera placement independent of attack and stance blends.
        # NeoForge FirstPersonRenderer places the standing biped 0.05
        # block below the eye, with no weapon-specific depth translation.
        animations["animation.epicfight.view_basis"] = {
            "loop": True, "animation_length": 1, "bones": {
                "root": {"position": [0, -.8, 0],
                         "rotation": [0, 180, 0]},
                "body": {"rotation": ["q.target_x_rotation", "q.target_y_rotation", 0]}}}
    for name in (() if joints else ("arms", "gauntlet")):
        animations["animation.epicfight."+name]["bones"]["rightitem"] = {
            "position": [0, "-2.0 * "+fp, 0]}
    animations["animation.epicfight.view.release"] = {"animation_length": .05, "bones": {
        side: {"position": [0, 0, 0], "rotation": [0, 0, 0]} for side in ("rightarm", "leftarm")}}
    # Clear animated equipment channels when the last combat pose ends.
    # Additive zero keys leave vanilla locomotion and use animations intact.
    reset = ["body"]
    if joints:
        reset = list(animations["animation.epicfight.living.idle"]["bones"])
    animations["animation.epicfight.release"] = {"animation_length": .05,
        "bones": {part: {"rotation": [0, 0, 0], "position": [0, 0, 0]} for part in reset}}
    manifest = {"format_version": 2, "header": {"name": "EpicFight",
                "description": "Sword animations for EpicFight on LeviLamina",
                "uuid": UUID, "version": [1, 0, 0], "min_engine_version": [1, 21, 0]},
                "modules": [{"type": "resources", "version": [1, 0, 0],
                "uuid": "dd0d82b4-e2bf-4430-adf7-c48196675a49"}]}
    return json.dumps(manifest), json.dumps({"format_version": "1.8.0", "animations": animations})


def target_effect():
    # Java TargetIndicator.draw uses the corners (97, 2) and (128, 33).
    size = .1
    components = {
        "minecraft:emitter_rate_instant": {"num_particles": 1},
        "minecraft:emitter_lifetime_once": {"active_time": .05},
        "minecraft:emitter_shape_point": {},
        "minecraft:particle_initial_speed": 0,
        "minecraft:particle_lifetime_expression": {"max_lifetime": .065},
        "minecraft:particle_appearance_billboard": {
            "size": [size, size], "facing_camera_mode": "lookat_xyz",
            "uv": {"texture_width": 256, "texture_height": 256, "uv": [97, 2], "uv_size": [31, 31]}}}
    return {"format_version": "1.10.0", "particle_effect": {
        "description": {"identifier": "epicfight:focus", "basic_render_parameters": {
            "material": "particles_alpha", "texture": "textures/particle/epicfight_battle"}},
        "components": components}}


def tsunami_splash():
    # Four splash variants from the active Bedrock particle sheet.
    # TsunamiSplashParticle lives for 16 ticks with normal gravity.
    components = {
        "minecraft:emitter_rate_instant": {"num_particles": 1},
        "minecraft:emitter_lifetime_once": {"active_time": .05},
        "minecraft:emitter_shape_point": {},
        "minecraft:particle_initial_speed": [f"v.ef_splash_{axis} ?? 0" for axis in "xyz"],
        "minecraft:particle_lifetime_expression": {"max_lifetime": .8},
        "minecraft:particle_motion_dynamic": {
            "linear_acceleration": [0, -16, 0], "linear_drag_coefficient": .4},
        "minecraft:particle_motion_collision": {"enabled": True, "collision_radius": .01, "expire_on_contact": True},
        "minecraft:particle_appearance_billboard": {
            "size": [.08, .08], "facing_camera_mode": "lookat_xyz",
            "uv": {"texture_width": 128, "texture_height": 128,
                   "uv": ["24+8*math.floor(v.particle_random_1*3.9999)", 8], "uv_size": [8, 8]}}}
    return {"format_version": "1.10.0", "particle_effect": {
        "description": {"identifier": "epicfight:tsunami_splash", "basic_render_parameters": {
            "material": "particles_alpha", "texture": "textures/particle/particles"}},
        "components": components}}


def health_effect(sheet, foreground):
    if sheet not in (1, 2):
        raise ValueError(sheet)
    name = ("hp" if foreground else "bar")+str(sheet)
    effect = target_effect()
    particle = effect["particle_effect"]
    desc = particle["description"]
    desc["identifier"] = "epicfight:"+name
    desc["basic_render_parameters"]["texture"] = "textures/particle/epicfight_health"+str(sheet)
    faces = particle["components"]["minecraft:particle_appearance_billboard"]
    # One-block width. Crop the foreground instead of stretching the
    # decorations and border as health changes.
    faces["facing_camera_mode"] = "rotate_xyz"
    hp = "(v.ef_health_fill ?? 1)"
    fraction = hp if foreground else "(1 - "+hp+")"
    v = "(v.ef_health_row ?? 0)" + (" + 5" if foreground else "")
    faces["size"] = [".5 * "+fraction, 6.25/128]
    faces["uv"] = {"texture_width": 64, "texture_height": 64, "uv": [0 if foreground else "64 * "+hp, v],
                   "uv_size": ["64 * "+fraction, 5]}
    return name, effect


PASSIVE_ICONS = ("endurance", "adaptive_skin", "emergency_escape", "bonebreaker", "vengeance", "hypervitality")
HUD_SKILLS = PASSIVE_ICONS + ("revelation", "everlasting_allegiance", "tsunami", "wrathful_lighting", "liechtenauer", "eviscerate", "steel_whirlwind", "sweeping_edge", "the_guillotine", "sharp_stab", "rushing_tempo", "heartpiercer", "blade_rush", "battojutsu", "grasping_spire", "relentless_combo", "dancing_edge")


def shield_strips():
    # HealthBar.draw samples battle_icons.png below the health bar.
    ratio = "(v.ef_stun_ratio ?? 0)"
    for name, width, uv, span in (
            ("shield_track", "(1 - "+ratio+")", ["1 + 62 * "+ratio, 0], ["62 * (1 - "+ratio+")", 5]),
            ("shield_fill", ratio, [1, 5], ["math.max(0, math.floor(62 * "+ratio+") - 1)", 5]),
            ("shield_loss", "(v.ef_stun_loss ?? 0)", [6.5, 49.5], [1, 1])):
        data = target_effect()
        particle = data["particle_effect"]
        particle["description"]["identifier"] = "epicfight:"+name
        particle["components"]["minecraft:particle_appearance_billboard"] = {
            "size": [".5 * "+width, (.08-.048828125)/2], "facing_camera_mode": "rotate_xyz",
            "uv": {"texture_width": 256, "texture_height": 256, "uv": uv, "uv_size": span}}
        if name == "shield_loss":
            particle["description"]["basic_render_parameters"]["material"] = "particles_blend"
            particle["components"]["minecraft:particle_appearance_tinting"] = {"color": [1, 18/255, 0, 136/255]}
        yield PACK+"particles/epicfight_"+name+".particle.json", data


# Indices follow MobEffectIds, followed by the two VisibleMobEffects.
EFFECTS = """- speed slowness haste mining_fatigue strength - - jump_boost nausea
regeneration resistance fire_resistance water_breathing invisibility blindness night_vision hunger weakness poison
wither health_boost absorption - levitation poison conduit_power slow_falling bad_omen village_hero
darkness trial_omen wind_charged weaving oozing infested raid_omen breath_of_the_nautilus frozen
stun_immunity instability1 instability2 instability3""".split()


def status_files(jar):
    with zipfile.ZipFile(jar) as source:
        for i, texture in enumerate(EFFECTS):
            if texture == "-":
                continue
            data = target_effect()
            p = data["particle_effect"]
            p["description"]["identifier"] = f"epicfight:status_{i}"
            path = f"textures/ui/{texture}_effect"
            if i >= 39:
                path = f"textures/particle/epicfight_status_{i}"
                yield PACK+path+".png", source.read("assets/epicfight/textures/mob_effect/"+texture+".png")
            p["description"]["basic_render_parameters"]["texture"] = path
            p["components"]["minecraft:particle_appearance_billboard"] = {
                "size": [.15, .15], "facing_camera_mode": "rotate_xyz",
                "uv": {"texture_width": 1, "texture_height": 1, "uv": [0, 0], "uv_size": [1, 1]}}
            yield PACK+f"particles/epicfight_status_{i}.particle.json", json.dumps(data).encode()
    width = "(v.ef_gold_width ?? 0)"
    for name in ("absorption", "absorption_loss"):
        data = target_effect()
        p = data["particle_effect"]
        p["description"]["identifier"] = "epicfight:"+name
        render = p["description"]["basic_render_parameters"]
        face = p["components"]["minecraft:particle_appearance_billboard"]
        face["facing_camera_mode"] = "rotate_xyz"
        face["size"] = [".5 * "+width, 6.25/128]
        if name == "absorption":
            render["texture"] = "textures/particle/epicfight_health2"
            face["uv"] = {"texture_width": 64, "texture_height": 64,
                          "uv": ["64 * (v.ef_gold_start ?? 0)", 59], "uv_size": ["64 * "+width, 5]}
        else:
            render["material"] = "particles_blend"
            face["size"][1] = 3.75/128
            face["uv"] = {"texture_width": 256, "texture_height": 256, "uv": [6.5, 49.5], "uv_size": [1, 1]}
            p["components"]["minecraft:particle_appearance_tinting"] = {"color": [1, 18/255, 0, 100/255]}
        yield PACK+"particles/epicfight_"+name+".particle.json", json.dumps(data).encode()


def add_targets(jar, archive):
    for name, data in status_files(jar):
        archive.writestr(name, data)
    for name, data in shield_strips():
        archive.writestr(name, json.dumps(data))
    loss = target_effect()
    particle = loss["particle_effect"]
    particle["description"]["identifier"] = "epicfight:health_loss"
    particle["description"]["basic_render_parameters"]["material"] = "particles_blend"
    # Solid white interior of the pinned battle atlas, tinted per faction.
    particle["components"]["minecraft:particle_appearance_billboard"] = {
        "size": [".5 * (v.ef_loss ?? 0)", 3.75/128], "facing_camera_mode": "rotate_xyz",
        "uv": {"texture_width": 256, "texture_height": 256, "uv": [6.5, 49.5], "uv_size": [1, 1]}}
    particle["components"]["minecraft:particle_appearance_tinting"] = {
        "color": [f"v.ef_loss_{c} ?? 1" for c in "rgba"]}
    archive.writestr(PACK+"particles/epicfight_health_loss.particle.json", json.dumps(loss))
    with zipfile.ZipFile(jar) as source:
        atlas = source.read("assets/epicfight/textures/gui/battle_icons.png")
        for path, data in editor_assets(source).items():
            archive.writestr(PACK+path, data)
        for name in HUD_SKILLS:
            category = "identity" if name == "revelation" else "passive" if name in PASSIVE_ICONS else "weapon_innate"
            skill = source.read(f"assets/epicfight/textures/gui/skills/{category}/{name}.png")
            if skill[16:24] != (32).to_bytes(4, "big")*2:
                raise ValueError("Unexpected skill icon for "+name)
            archive.writestr(PACK+f"textures/epicfight/hud/{name}.png", skill)
        for sheet in (1, 2):
            bars = source.read(f"assets/epicfight/textures/gui/healthbars{sheet}.png")
            if bars[16:24] != (64).to_bytes(4, "big")*2:
                raise ValueError("Unexpected health atlas")
            archive.writestr(PACK+f"textures/particle/epicfight_health{sheet}.png", bars)
            for front in (False, True):
                name, effect = health_effect(sheet, front)
                archive.writestr(PACK+"particles/epicfight_"+name+".particle.json", json.dumps(effect))
    if atlas[16:24] != (256).to_bytes(4, "big")*2:
        raise ValueError("Unexpected battle icon atlas")
    archive.writestr(PACK+"textures/particle/epicfight_battle.png", atlas)
    with zipfile.ZipFile(jar) as source:
        archive.writestr(PACK+"textures/particle/epicfight_air_burst.png",
                         source.read("assets/epicfight/textures/particle/air_burst.png"))
    scale = "(v.ef_burst ?? 1) * (0.5 + 5.0 * v.particle_age)"
    burst = {"format_version":"1.10.0", "particle_effect":{
        "description":{"identifier":"epicfight:air_burst","basic_render_parameters":{
            "material":"particles_blend","texture":"textures/particle/epicfight_air_burst"}},
        "components":{
            "minecraft:emitter_rate_instant":{"num_particles":1},
            "minecraft:emitter_lifetime_once":{"active_time":.05},
            "minecraft:emitter_shape_point":{},
            "minecraft:particle_lifetime_expression":{"max_lifetime":.1},
            "minecraft:particle_appearance_billboard":{"size":[scale,scale],"facing_camera_mode":"direction_y",
                "direction":{"mode":"custom","custom_direction":[0,1,0]}},
            "minecraft:particle_appearance_tinting":{"color":[1,1,1,"1.0-10.0*v.particle_age"]}}}}
    from fracture_pack import add_fractures
    add_fractures(archive, PACK)
    archive.writestr(PACK+"particles/epicfight_air_burst.particle.json", json.dumps(burst))
    archive.writestr(PACK+"particles/epicfight_tsunami.particle.json", json.dumps(tsunami_splash()))
    # TargetIndicator.draw switches on the target's tick, not emitter age.
    for suffix, uv, size in (("", [97, 2], [31, 31]), ("_flash", [132, 0], [35, 36])):
        data = target_effect()
        effect = data["particle_effect"]
        effect["description"]["identifier"] = "epicfight:focus" + suffix
        parts = effect["components"]
        parts["minecraft:particle_lifetime_expression"]["max_lifetime"] = .05
        parts["minecraft:particle_appearance_billboard"]["uv"].update(uv=uv, uv_size=size)
        archive.writestr(PACK+f"particles/epicfight_focus{suffix}.particle.json", json.dumps(data))


def sword_audio(jar, archive, visuals=None):
    events = {"slam_light": "sfx.slam_light", "slam_heavy": "sfx.slam_heavy", "endurance": "skill.endurance", "adaptive_skin_increase": "skill.adaptive_skin_increase", "adaptive_skin_decrease": "skill.adaptive_skin_decrease", "catharsis": "skill.catharsis", "emergency_escape": "skill.emergency_escape", "adrenaline": "skill.adrenaline", "vengeance": "skill.vengeance", "hypervitality": "skill.hypervitality", "forbidden_strength": "skill.forbidden_strength", "tumble": "skill.tumble", "rocket_jump": "skill.rocket_jump", "entity_move": "sfx.entity_move", "swordmaster": "skill.swordmaster", "technician": "skill.technician", "neutralize": "sfx.neutralize_mobs", "rod": "entity.weapon.whoosh_rod", "sheath": "entity.weapon.sword_in", "swing": "entity.weapon.whoosh", "small": "entity.weapon.whoosh_small", "hard": "entity.weapon.whoosh_hard", "sharp": "entity.weapon.whoosh_sharp", "blade": "entity.hit.blade", "blunt": "entity.hit.blunt", "roll": "skill.roll", "clash": "entity.hit.clash", "eviscerate": "entity.hit.eviscerate"}
    definitions = {}
    with zipfile.ZipFile(jar) as source:
        sounds = json.loads(source.read("assets/epicfight/sounds.json"))
        for name, event in events.items():
            files = []
            for entry in sounds[event]["sounds"]:
                path = entry["name"].removeprefix("epicfight:")
                if (not path.startswith("entity/") and path not in {"sfx/slam_light", "sfx/slam_heavy", "sfx/entity_move", "sfx/neutralize_mobs"}) or ".." in path:
                    raise ValueError(path)
                data = source.read("assets/epicfight/sounds/" + path + ".ogg")
                if not data.startswith(b"OggS"):
                    raise ValueError(path)
                asset = "sounds/epicfight/" + path
                archive.writestr(PACK + asset + ".ogg", data)
                files.append(asset)
            if len(files) != (2 if name == "emergency_escape" else 1 if name in {"slam_light", "slam_heavy", "endurance", "adaptive_skin_increase", "adaptive_skin_decrease", "adrenaline", "vengeance", "hypervitality", "forbidden_strength", "rocket_jump", "entity_move", "tumble", "swordmaster", "technician", "neutralize", "rod", "sheath", "swing", "small", "hard", "sharp", "roll", "clash", "eviscerate"} else 3):
                raise ValueError("Unexpected audio variants for " + name)
            definitions["epicfight.skill.roll" if name == "roll" else "epicfight.sword." + name] = {"category": "player", "sounds": files}
            if name in ("slam_light", "slam_heavy"):
                definitions["epicfight.sword."+name].update(category="block", min_distance=4,
                    max_distance=64 if name=="slam_light" else 100)
    from boss_effects import sound_assets
    audio, boss_events = sound_assets(visuals or jar)
    for path, data in audio.items():
        archive.writestr(PACK+path, data)
    definitions.update(boss_events)
    archive.writestr(PACK + "sounds/sound_definitions.json", json.dumps({
        "format_version": "1.26.60", "sound_definitions": definitions}))


def check_player_scope(archive, player=None, slim=False, art=None):
    """Keep the combat pack out of the rest of the entity stack."""
    from armor_rig import armor_assets
    from ranged_items import ranged_assets
    armor = armor_assets(slim) if player else {}
    ranged = ranged_assets() if player and art else {}
    from viewmodel import vanilla_items
    vanilla = {"minecraft:"+key: "textures/items/"+texture
               for key, texture in vanilla_items(TIERS, True)}
    families = set(HANDLES)
    if player:
        families.add("trident")
    allowed_controller = "controller.render.epicfight.hands" if player else "controller.render.player.first_person"
    for file in archive.namelist():
        path = file.casefold()
        if not path.startswith(("resource_packs/", "behavior_packs/")):
            continue
        relative = path.split("/", 2)[-1]
        from dragon_pack import FILES as dragon_files, validate_dragon_asset
        if relative in dragon_files and file == PACK+relative:
            if not validate_dragon_asset(relative, json.loads(archive.read(file))):
                raise ValueError("Unexpected Dragon resource " + file)
            continue
        from wither_pack import FILES as wither_files, validate_wither_asset, wither_behavior_assets
        from weapon_pack import BP
        from boss_effects import BEAM, beam
        if relative in wither_files and file == PACK+relative:
            if not validate_wither_asset(relative, json.loads(archive.read(file))):
                raise ValueError("Unexpected Wither resource " + file)
            continue
        if file == PACK+BEAM:
            if json.loads(archive.read(file)) != beam():
                raise ValueError("Unexpected beam effect")
            continue
        if file == BP+relative and relative in wither_behavior_assets():
            if json.loads(archive.read(file)) != wither_behavior_assets()[relative]:
                raise ValueError("Unexpected ghost definition")
            continue
        if relative in ranged and file == PACK+relative:
            if json.loads(archive.read(file)) != ranged.pop(relative):
                raise ValueError("Unexpected ranged override in "+file)
            continue
        if relative in armor and file == PACK+relative:
            if json.loads(archive.read(file)) != armor.pop(relative):
                raise ValueError("Unexpected armor override in " + file)
            continue
        folder = relative.partition("/")[0]
        if player and relative in {"entity/player.entity.json", "models/entity/epicfight.player.geo.json"}:
            from player_rig import player_meshes, adapt_player
            from viewmodel import index_items
            from weapon_pack import weapon_items, held_poses
            models = json.loads(archive.read(PACK+"models/entity/epicfight.held.geo.json"))["minecraft:geometry"]
            expected = (adapt_player(player, index_items(weapon_items(), TIERS), slim) if folder == "entity"
                        else player_meshes(slim, models, held_poses(art), art))
            if json.loads(archive.read(file)) != expected:
                raise ValueError("Unexpected player override")
            continue
        if relative == "models/entity/epicfight.held.geo.json":
            models = json.loads(archive.read(file))["minecraft:geometry"]
            if {m["description"]["identifier"] for m in models} != {"geometry.epicfight."+k for k in families}:
                raise ValueError("Unexpected held geometry")
            if any(len(m["bones"]) != 1 or m["bones"][0].get("binding") != BINDING for m in models):
                raise ValueError("Unbound weapon")
            for m in models:
                grip = m["bones"][0]
                if grip.get("pivot") != [0, 24, 0] or not grip.get("cubes"):
                    raise ValueError("Invalid weapon pivot")
                for cube in grip["cubes"]:
                    if set(cube["uv"]) != {"north", "south", "up", "down", "east", "west"} or min(cube["size"]) <= 0:
                        raise ValueError("Open weapon geometry")
            continue
        if folder == "attachables":
            desc = json.loads(archive.read(file))["minecraft:attachable"]["description"]
            from weapon_pack import GLOVE_ATTACHABLE, HELD_ATTACHABLE
            item = desc["identifier"]
            if player and item == "minecraft:shield":
                from weapon_pack import shield_attachment
                if file != PACK+"attachables/shield.entity.json" or desc != shield_attachment():
                    raise ValueError("Invalid player shield attachment in " + file)
                continue
            if player and item == "minecraft:trident":
                from weapon_pack import trident_attachment
                if file != PACK+"attachables/epicfight.trident.json" or desc != trident_attachment():
                    raise ValueError("Invalid player trident attachment in " + file)
                continue
            if player and item == "epicfight:mob_trident":
                from weapon_pack import mob_trident_attachment
                if file != PACK+"attachables/epicfight.mob_trident.json" or desc != mob_trident_attachment():
                    raise ValueError("Invalid drowned trident attachment in " + file)
                continue
            condition = GLOVE_ATTACHABLE if item == "epicfight:glove" else HELD_ATTACHABLE
            if (desc.get("item") != {item: held_owner(item)} or
                (not item.startswith("epicfight:") and item not in vanilla) or
                (item in vanilla and (desc.get("textures", {}).get("default") != vanilla[item] or
                                      desc["geometry"]["default"] != "geometry.epicfight.sword")) or
                (player and desc["render_controllers"] != [{"controller.render.item_default": condition}]) or
                desc["geometry"]["default"] not in {"geometry.epicfight."+k for k in families}):
                raise ValueError("Unscoped attachable in " + file)
            continue
        if relative == "models/entity/epicfight.enderman.geo.json":
            from mob_pack import enderman_model
            if json.loads(archive.read(file)) != enderman_model():
                raise ValueError("Unexpected Enderman model")
            continue
        if relative in mob_rig.FILES:
            if json.loads(archive.read(file)) != mob_rig.FILES[relative]():
                raise ValueError("Unexpected mob model in " + file)
            continue
        if folder in {"entity", "entities", "animation_controllers", "models"}:
            raise ValueError("Unexpected entity override in " + file)
        if folder == "render_controllers":
            definitions = json.loads(archive.read(file))["render_controllers"]
            if set(definitions) != ({allowed_controller, "controller.render.epicfight.player", "controller.render.epicfight.sheath", *(
                    f"controller.render.epicfight.{kind}{suffix}"
                    for kind in ("wrist", "left_wrist", "bow_view", "crossbow_view", "shield_mainhand", "shield_offhand") for suffix in ("", "_enchanted"))} if player else {allowed_controller}):
                raise ValueError("Unexpected render controller in " + file)
        if folder == "animations":
            names = json.loads(archive.read(file))["animations"]
            if any(not key.startswith("animation.epicfight.") for key in names):
                raise ValueError("Unscoped animation in " + file)
    if ranged:
        raise ValueError('Missing ranged item assets')
    if armor:
        raise ValueError("Missing player armor assets")


def package(jar, player=None, slim=False, visuals=None, emotes=None, output=None):
    emotes = emotes or visuals
    if emotes and hashlib.sha256(emotes.read_bytes()).hexdigest() != (
            "8b882554cf10086398340fbdc741819ee72a801a3adce516c7f4768326a39526"):
        raise ValueError("Use Epic Fight 21.17.3.1 for NeoForge assets")
    if visuals and visuals != emotes:
        raise ValueError("Use one NeoForge source for both visuals and emotes")
    icon = (ROOT / "icon.png").read_bytes()
    if hashlib.sha256(icon).hexdigest() != ICON:
        raise ValueError("Unexpected icon")
    archive = output or ROOT / "build/EpicFight-client-windows-x64.zip"
    archive.parent.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=archive.parent) as work:
        stage = prepare(jar, ROOT / "bin" / MOD, Path(work) / MOD, experimental_host_sword=True)
        manifest = json.loads((stage / "manifest.json").read_text())
        if manifest["platform"] != "client" or manifest["modmenu"]["icon"] != "icon.png":
            raise ValueError("Unexpected client metadata")
        files = ["manifest.json", manifest["entry"], "resources/animations.efac",
                 "resources/armatures.efrg", "resources/upstream-notices.json",
                 "resources/experimental-host-sword.flag"]
        from mob_pack import bake, enderman_model
        mob_clips = bake(visuals, stage/"resources", ROOT/"build/core/exportMobs.exe")
        from dragon_pack import dragon_assets
        dragon = dragon_assets(visuals or jar, folder=stage/"resources")
        from wither_pack import wither_assets, wither_behavior_assets
        from weapon_pack import BP
        from boss_effects import BEAM, beam, SOUNDS
        wither = wither_assets(visuals or jar, folder=stage/"resources")
        wither[BEAM] = beam()
        ghosts = wither_behavior_assets()
        files.extend(["resources/wither.efrg", "resources/wither.efac"])
        files.extend(["resources/mob.efrg","resources/mob.efac","resources/dragon.efrg","resources/dragon.efac"])
        prefix = "mods/" + MOD + "/"
        with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as z:
            # Keep the pre-bundle inventory stable; client_layout removes the installer.
            z.write(ROOT / "Install.ps1", "Install.ps1")
            for name in files:
                z.write(stage / name, prefix + name)
            if player:
                from player_rig import trail_bounds
                z.writestr(prefix+"resources/jointed.flag", trail_bounds(slim))
                for name, narrow in (("classic", False), ("slim", True)):
                    z.writestr(prefix+"resources/"+name+".bounds", trail_bounds(narrow))
            if emotes:
                z.writestr(prefix+"resources/emotes.flag", "Epic Fight 21.17.3.1")
                with zipfile.ZipFile(emotes) as art:
                    for name in ("LICENSE", "LICENSE-ASSETS", "assets/epicfight/LICENSE-ASSETS"):
                        z.writestr(prefix+"resources/visuals-21.17.3.1/"+name, art.read(name))
            add_weapons(jar, z, icon, UUID, player, slim, visuals)
            if player:
                from equipment_outline import equipment_bounds
                z.writestr(prefix+"resources/equipment.efob", equipment_bounds(z, visuals or jar))
            sword_audio(jar, z, visuals)
            add_targets(visuals or jar, z)
            with zipfile.ZipFile(visuals or jar) as source:
                z.writestr(prefix+"resources/skill_pages.txt", skill_pages(source))
            from impact_pack import add_impacts
            add_impacts(visuals or jar, z, PACK)
            from trail_pack import add_trails, TEXTURES as TRAIL_TEXTURES
            add_trails(visuals or jar, z, prefix, PACK)
            manifest_json, clips = animation_assets(stage / "resources", jar, bool(player), visuals, emotes)
            if player:
                z.write(stage / "resources/gait.txt", prefix+"resources/gait.txt")
                z.write(stage / "resources/ranged.txt", prefix+"resources/ranged.txt")
                z.writestr(prefix+"resources/aim.txt", aim_samples(json.loads(clips)["animations"]))
            z.writestr(PACK + "manifest.json", manifest_json)
            z.writestr(PACK + "pack_icon.png", icon)
            z.writestr(PACK + "animations/epicfight.animation.json", clips)
            z.writestr(PACK + "animations/epicfight.mobs.json",
                       json.dumps({"format_version":"1.8.0","animations":mob_clips},allow_nan=False))
            z.writestr(PACK + "models/entity/epicfight.enderman.geo.json", json.dumps(enderman_model()))
            for name, asset in ghosts.items():
                z.writestr(BP+name,json.dumps(asset,separators=(",",":"),allow_nan=False))
            for name, asset in (dragon | wither).items():
                z.writestr(PACK+name,json.dumps(asset,separators=(",",":"),allow_nan=False))
            for name, build in mob_rig.FILES.items():
                z.writestr(PACK + name, json.dumps(build()))
            z.writestr(prefix + "resources/resource-playback.flag", "Use the EpicFight animation pack.")
            z.writestr(prefix + "icon.png", icon)
            z.write(ROOT / "ModMenuBE-MIT.txt", prefix + "ModMenuBE-MIT.txt")
        with zipfile.ZipFile(archive) as z:
            check_recipes(visuals or jar, z)
            check_player_scope(z, player, slim, visuals or jar)
            for filename in ("aim.txt", "ranged.txt", "gait.txt"):
                if (prefix+"resources/"+filename in z.namelist()) != bool(player):
                    raise ValueError("Unexpected ranged data for this profile: "+filename)
            if player and z.read(prefix+"resources/gait.txt") != (stage/"resources/gait.txt").read_bytes():
                raise ValueError("Gait samples changed during packaging")
            audio_count = 35 + len(SOUNDS)
            if sum(path.endswith(".ogg") for path in z.namelist()) != audio_count:
                raise ValueError("Unexpected number of combat sounds")
            widths = {prefix+"resources/"+name+".bounds": trail_bounds(narrow).encode()
                      for name, narrow in (("classic", False), ("slim", True))} if player else {}
            if ({path for path in z.namelist() if path.endswith(".bounds")} != widths.keys()
                    or any(z.read(path) != data for path, data in widths.items())):
                raise ValueError("Trail bounds do not match player meshes")
            import armor_rig
            # Every vanilla axe, pickaxe, shovel and hoe has a mob grip.
            tools = len(TOOLS)*(len(TIERS)+1) + bool(player)
            from ranged_items import ranged_assets
            expected_count = (tools + (267 + len(ranged_assets()) if player else 227) + len(widths) + audio_count + 9
                              + len(TRAIL_TEXTURES) + len(HUD_SKILLS) + (4 if emotes else 0)
                              + len(armor_rig.HEADS)*len(armor_rig.SETS)
                              + len(armor_rig.MOB_SLOTS)*(len(armor_rig.SETS)-1))
            with zipfile.ZipFile(visuals or jar) as source:
                pages = editor_assets(source)
                if any(z.read(PACK+key) != data for key, data in pages.items()):
                    raise ValueError("Unexpected editor texture")
                if z.read(prefix+"resources/skill_pages.txt") != skill_pages(source).encode():
                    raise ValueError("Unexpected skill descriptions")
                expected_count += len(pages)+1
            from fracture_pack import MATERIALS
            faces = {PACK+f"particles/fracture_{block}_{plane}.particle.json"
                     for block in MATERIALS for plane in ("xy", "xz", "yz")}
            if not faces.issubset(z.namelist()):
                raise ValueError("Missing fracture faces")
            mob_files={prefix+"resources/mob.efac",prefix+"resources/mob.efrg",PACK+"animations/epicfight.mobs.json",
                       PACK+"models/entity/epicfight.enderman.geo.json", *(PACK+name for name in mob_rig.FILES)}
            mob_files.update(PACK+name for name in (dragon | wither))
            mob_files.update(BP+name for name in ghosts)
            mob_files.update({prefix+"resources/wither.efac",prefix+"resources/wither.efrg"})
            mob_files.update({prefix+"resources/dragon.efac",prefix+"resources/dragon.efrg"})
            if not mob_files.issubset(z.namelist()):
                raise ValueError("Missing mob resources")
            expected_count += len(faces)+len(mob_files)
            for name, data in status_files(visuals or jar):
                if z.read(name) != data:
                    raise ValueError("Invalid status indicator "+name)
                expected_count += 1
            for name, data in shield_strips():
                if json.loads(z.read(name)) != data:
                    raise ValueError("Invalid stun shield strip")
                expected_count += 1
            if PACK+"particles/epicfight_health_loss.particle.json" not in z.namelist():
                raise ValueError("Missing health loss overlay")
            expected_count += 1
            if player:
                if z.read(prefix+"resources/equipment.efob") != equipment_bounds(z, visuals or jar).encode():
                    raise ValueError("Outline bounds do not match the equipment meshes")
                expected_count += 1
            if PACK+"particles/epicfight_focus.particle.json" not in z.namelist() or PACK+"particles/epicfight_locked.particle.json" in z.namelist():
                raise ValueError("Unexpected target indicators")
            flash = json.loads(z.read(PACK+"particles/epicfight_focus_flash.particle.json"))["particle_effect"]
            uv = flash["components"]["minecraft:particle_appearance_billboard"]["uv"]
            if flash["description"]["identifier"] != "epicfight:focus_flash" or uv["uv"] != [132, 0] or uv["uv_size"] != [35, 36]:
                raise ValueError("Incorrect Revelation marker")
            hud = {name for name in z.namelist() if name.startswith(PACK+"textures/epicfight/hud/")}
            if hud != {PACK+f"textures/epicfight/hud/{name}.png" for name in HUD_SKILLS}:
                raise ValueError("Skill icons do not match the HUD registry")
            if PACK+"textures/items/epicfight/glove_gui.png" not in z.namelist():
                raise ValueError("Missing glove inventory image")
            if z.testzip() or len(z.namelist()) != expected_count or len(set(z.namelist())) != expected_count or z.read(PACK+"pack_icon.png") != icon or z.read(prefix+"icon.png") != icon:
                raise ValueError("Archive integrity check failed")
    from client_layout import bundle
    with tempfile.TemporaryDirectory(dir=archive.parent) as work:
        target = Path(work) / archive.name
        bundle(archive, target, ROOT / "bin" / MOD)
        target.replace(archive)
        target.with_suffix(".zip.sha256").replace(archive.with_suffix(".zip.sha256"))


if __name__ == "__main__":
    import argparse
    parser = argparse.ArgumentParser()
    parser.add_argument("jar", type=Path)
    parser.add_argument("--output", type=Path, help="Destination client archive")
    parser.add_argument("--player", type=Path, help="Local player.entity.json for the jointed test build")
    parser.add_argument("--slim", action="store_true")
    parser.add_argument("--visuals", type=Path, help="Epic Fight 21.17.3.1 JAR for weapon art and emotes")
    parser.add_argument("--emotes", type=Path, help="Epic Fight 21.17.3.1 JAR for emotes only")
    args = parser.parse_args()
    package(args.jar, args.player, args.slim, args.visuals, args.emotes, args.output)
