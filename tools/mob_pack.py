"""Build target-specific Bedrock tracks and matching host collision data from NeoForge."""
import json
import math
from pathlib import Path
import subprocess
import zipfile
import convert
import rig_cache

CLIPS = {
    "piglin": "idle walk zombified_idle zombified_walk zombified_chase admire",
    "illager": "idle walk idle_aggressive chase spellcast swing_axe1 swing_axe2 swing_axe3",
    "witch": "drink",
    "vex": "idle charge flip hit",
    "spider": "idle crawl attack jump_attack hit",
    "enderman": "idle walk rage_idle rage_walk convert_rage knee kick_twice rush_kick jump_kick tp_kick1 tp_kick2 grasp teleport hit_short hit_long",
    "ravager": "idle walk attack1 attack2 attack3 groggy",
    "biped/combat": "mob_throw",
}
LEAD = {"swing_axe1": .2, "swing_axe2": .1, "swing_axe3": .1, "charge": .11,
        "attack": .15, "jump_attack": .15, "kick_twice": .1, "knee": .16, "rush_kick": .16,
        "jump_kick": .16, "tp_kick1": .06, "tp_kick2": .16, "grasp": .06,
        "attack1": .16, "attack2": .16, "attack3": .16, "mob_throw": .11}


def mapping(model, group):
    if model == "spider":
        return ["body0 Root -", "head Head Root", "body1 Stomach Root"] + [
            f"leg{i} {'RL' if i%2==0 else 'LL'}{4-i//2} Root" for i in range(8)]
    if model == "ravager":
        return ["body Torso -", "neck Head_Root -", "head Head Head_Root", "mouth Chin Head"] + [
            f"leg{i} Leg_{side} -" for i,side in enumerate(("RB","LB","RF","LF"))]
    bones = ["body Chest -", "head Head Chest"]
    for i, (side, suffix) in enumerate((("right","R"), ("left","L"))):
        bones.append(f"{side}arm Arm_{suffix} Chest")
        if model not in ("vex","enderman") or i == 0:
            bones.append(f"{side}item Tool_{suffix} Arm_{suffix}")
        if model == "vex":
            bones.append(f"{side}wing Wing_{suffix} Chest")
        else:
            leg = f"leg{i}" if group=="illager" else side+"leg"
            bones.append(f"{leg} Thigh_{suffix} Chest")
    return bones


def bake(jar, folder, exe):
    clips, rigs, requests = {}, {}, []
    with zipfile.ZipFile(jar) as z:
        for group, names in CLIPS.items():
            model = "biped" if group in ("illager","witch","biped/combat") else group
            key = "entity/"+model
            if key not in rigs:
                rigs[key] = json.loads(z.read(convert.PREFIX+key+".json"))
            bones = mapping(model,group)
            for name in names.split():
                path = group+"/"+name
                clips[path] = json.loads(z.read(convert.PREFIX+"animations/"+path+".json"))
                requests.append(f"{path} {model} {len(bones)} "+" ".join(bones))
    rig, library = folder/"mob.efrg", folder/"mob.efac"
    rig.write_bytes(rig_cache.encode(rigs))
    library.write_bytes(convert.encode(clips))
    rows = subprocess.check_output([exe,rig,library], input="\n".join(requests), text=True)
    result = {}
    for row in rows.splitlines():
        if row.startswith("clip "):
            _, path, length, frames = row.split()
            key = "animation.epicfight."+path.removeprefix("biped/").replace("/",".")
            lead = LEAD.get(path.split("/")[-1],0)
            clip = {"animation_length":round(float(length)+lead,6),"loop":False,
                    "override_previous_animation":True,"bones":{}}
            result[key] = clip
            continue
        if row.startswith("pelvis "):
            _, frame, *offset = row.split()
            channel = clip["bones"].setdefault("body",{"rotation":{}}).setdefault("position",{})
            stamp = str(round(lead+float(length)*int(frame)/int(frames),6))
            channel[stamp] = [round(float(v),4) for v in offset]
            continue
        if row.startswith("lift "):
            _, frame, y = row.split()
            root = "body0" if path.startswith("spider/") else "body"
            channel = clip["bones"].setdefault(root,{"rotation":{}}).setdefault("position",{})
            stamp = str(round(lead+float(length)*int(frame)/int(frames),6))
            channel[stamp] = [0,round(float(y),4),0]
            continue
        frame, bone, *angles = row.split()
        rot = [round(float(v),4) for v in angles]
        if len(rot)!=3 or not all(map(math.isfinite,rot)):
            raise ValueError(row)
        keys = clip["bones"].setdefault(bone,{"rotation":{}})["rotation"]
        if lead and frame=="0":
            keys["0.0"] = rot
        keys[str(round(lead+float(length)*int(frame)/int(frames),6))] = rot
    if len(result)!=len(clips) or not all(a["bones"] for a in result.values()):
        raise ValueError("Incomplete mob animation export")
    # Preserve the engine's Enderman base-pose offsets and angry jaw.
    # Replace only rotation channels, leaving the vanilla pivot adjustments in place.
    for key, clip in result.items():
        if not key.startswith("animation.epicfight.enderman."):
            continue
        clip["override_previous_animation"] = False
        for bone in clip["bones"].values():
            for stamp, angles in bone["rotation"].items():
                bone["rotation"][stamp] = [f"{a} - this" for a in angles]
    return result
