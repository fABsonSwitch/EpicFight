"""Build the authorized client test archive from a clean native build."""
import hashlib
import json
from pathlib import Path
import math
import subprocess
import sys
import tempfile
import zipfile
from prepare_local import prepare
from weapon_pack import BINDING, HANDLES, OWNER, TIERS, add_weapons, grip_animations

ROOT = Path(__file__).resolve().parents[1]
MOD = "EpicFightLeviLamina"
ICON = "820e75c5ff10bc3b86eec66346c16809e32f8d6fe965f220966e898849a19fdc"


PACK = "resource_packs/EpicFight/"
UUID = "fb919a95-d73c-45b5-b423-5ccebfadc21c"


def arm_motion(path, side, x, y, z, pitch, yaw, roll):
    if path.startswith("combat/fist_"):
        # A jab extends towards the crosshair. Blade roll would turn the
        # glove sideways. Use inward wrist travel for punch extension.
        sign = 1 if side == "rightarm" else -1
        advance = max(0., min(1., -sign*x*3.2))
        return ((11*x, 12*y+advance, 4.5*advance-3*z),
                (-6*advance, sign*6*advance, -sign*4*advance))
    return ((9*x, 8*y, -5*z), (.32*pitch, .28*yaw, .35*roll))


def mix_stance(base, upper, repeats=1):
    """Resample arm tracks onto the exact clock used by the legs."""
    result = dict(base, bones=base["bones"].copy())
    for joint in ("rightarm", "rightitem", "leftarm", "leftitem"):
        frames = list(upper["bones"][joint]["rotation"].values())
        times = list(base["bones"][joint]["rotation"])
        curve = {}
        for i, stamp in enumerate(times):
            phase = i*repeats/(len(times)-1)
            t = (1 if i == len(times)-1 else phase % 1)*(len(frames)-1)
            a = int(t)
            b = min(a+1, len(frames)-1)
            curve[stamp] = [round(p+(q-p)*(t-a), 4) for p, q in zip(frames[a], frames[b])]
        result["bones"][joint] = {"rotation": curve}
    return result


def animation_assets(folder, jar):
    exe = ROOT / "build/core/exportSword.exe"
    if not exe.exists():
        exe = ROOT / "build/baseline/exportSword.exe"
    samples = subprocess.check_output(
        [exe, folder/"armatures.efrg", folder/"animations.efac"], text=True)
    animations = {}
    views = {}
    layers = set()
    aliases = {"combat/sword_auto1":"sword_1", "combat/sword_auto2":"sword_2",
               "combat/sword_auto3":"sword_3", "combat/sword_dash":"sword_4",
               "living/walk":"walk", "living/run":"run"}
    for row in samples.splitlines():
        if row.startswith("layer "):
            layers.add(row.split()[1])
            continue
        if row.startswith("clip "):
            _, path, length, count, loop = row.split()
            path = path.removeprefix("biped/")
            key = "animation.epicfight." + aliases.get(path, path.replace("/", "."))
            duration, steps = float(length), int(count)
            if key in animations:
                raise ValueError(key)
            moving = bool(int(loop)) and path != "living/jump"
            data = {"animation_length": duration, "loop": moving,
                    "override_previous_animation": True, "bones": {}}
            if path.startswith("combat/") and not any(k in path for k in ["_aim_", "_throw_", "_shot_", "_reload"]):
                data["anim_time_update"] = "q.anim_time + q.delta_time * (v.epicfight_speed ?? 1.0)"
            animations[key] = data
            continue
        if row.startswith("view "):
            _, frame, side, *pose = row.split()
            x, y, z, pitch, yaw, roll = map(float, pose)
            name = key.replace("animation.epicfight.", "animation.epicfight.view.")
            track = views.setdefault(name, {
                "animation_length": duration, "loop": False,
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
    if len(animations) != 140:
        raise ValueError("Expected 140 combat and movement clips")
    for key,data in animations.items():
        if len(data["bones"]) != 9:
            raise ValueError("Missing joints")
        for name, bone in data["bones"].items():
            keys = bone["rotation"]
            if len(keys) != max(1,round(60*data["animation_length"]))+1 or any(not math.isfinite(v) for a in keys.values() for v in a):
                raise ValueError(key+" "+name)
    for key, data in animations.items():
        if not key.endswith("airslash"):
            continue
        for bone in data["bones"].values():
            values = list(bone["rotation"].values())
            if any(abs(a-b) > 150 for u,v in zip(values, values[1:]) for a,b in zip(u,v)):
                raise ValueError("Discontinuous airborne rotation in " + key)
    # Several Java stances are upper-body layers, not replacement gaits.
    # Preserve the lower-body motion and use the stance at matching phase.
    required = {"layer.tachi.walk", "layer.tachi.run", "layer.tachi.swim", "layer.crossbow.walk"}
    if not required <= layers:
        raise ValueError("Missing movement layers. Rebuild exportSword.")
    for name in sorted(layers):
        _, stance, event = name.split(".")
        upper = animations["animation.epicfight.living.hold_"+stance]
        base = animations["animation.epicfight." + (event if event in ("walk","run") else "living."+event)]
        animations["animation.epicfight."+name] = mix_stance(base, upper)
    dig = animations["animation.epicfight.living.dig_mainhand"]
    for state, key in (("idle", "living.idle"), ("walk", "walk")):
        base = animations["animation.epicfight."+key]
        repeats = max(1, round(base["animation_length"]/dig["animation_length"]))
        animations["animation.epicfight.layer.dig."+state] = mix_stance(base, dig, repeats)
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
    if len(views) != 65:
        raise ValueError(f"Expected 65 first person motions, got {len(views)}")
    for clip in animations.values():
        clip["blend_weight"] = "1.0 - (v.is_first_person ?? 0)"
    animations.update(views)
    animations.update(grip_animations(jar))
    # Keep a separate arm layer active throughout weapon use.
    # The extra layer adds an eye-space offset only in first person.
    fp = "(v.is_first_person ?? 0)"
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
    animations["animation.epicfight.release"] = {"animation_length": .05,
        "bones": {"body": {"rotation": [0, 0, 0]}}}
    manifest = {"format_version": 2, "header": {"name": "EpicFight",
                "description": "Sword animations for EpicFight on LeviLamina",
                "uuid": UUID, "version": [0, 1, 17], "min_engine_version": [1, 21, 0]},
                "modules": [{"type": "resources", "version": [0, 1, 17],
                "uuid": "dd0d82b4-e2bf-4430-adf7-c48196675a49"}]}
    return json.dumps(manifest), json.dumps({"format_version": "1.8.0", "animations": animations})


def sword_audio(jar, archive):
    events = {"swing": "entity.weapon.whoosh", "blade": "entity.hit.blade", "blunt": "entity.hit.blunt"}
    definitions = {}
    with zipfile.ZipFile(jar) as source:
        sounds = json.loads(source.read("assets/epicfight/sounds.json"))
        for name, event in events.items():
            files = []
            for entry in sounds[event]["sounds"]:
                path = entry["name"].removeprefix("epicfight:")
                if not path.startswith("entity/") or ".." in path:
                    raise ValueError(path)
                data = source.read("assets/epicfight/sounds/" + path + ".ogg")
                if not data.startswith(b"OggS"):
                    raise ValueError(path)
                asset = "sounds/epicfight/" + path
                archive.writestr(PACK + asset + ".ogg", data)
                files.append(asset)
            if len(files) != (1 if name == "swing" else 3):
                raise ValueError("Unexpected audio variants for " + name)
            definitions["epicfight.sword." + name] = {"category": "player", "sounds": files}
    archive.writestr(PACK + "sounds/sound_definitions.json", json.dumps({
        "format_version": "1.26.60", "sound_definitions": definitions}))


def check_player_scope(archive):
    """Keep the combat pack out of the rest of the entity stack."""
    allowed_controller = "controller.render.player.first_person"
    for file in archive.namelist():
        path = file.casefold()
        if not path.startswith(("resource_packs/", "behavior_packs/")):
            continue
        relative = path.split("/", 2)[-1]
        folder = relative.partition("/")[0]
        if relative == "models/entity/epicfight.held.geo.json":
            models = json.loads(archive.read(file))["minecraft:geometry"]
            if {m["description"]["identifier"] for m in models} != {"geometry.epicfight."+k for k in HANDLES}:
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
            item = desc["identifier"]
            swords = {"minecraft:"+tier+"_sword" for tier in (*TIERS, "copper")}
            if (desc.get("item") != {item: OWNER} or
                (not item.startswith("epicfight:") and item not in swords) or
                desc["geometry"]["default"] not in {"geometry.epicfight."+k for k in HANDLES}):
                raise ValueError("Unscoped attachable in " + file)
            continue
        if folder in {"entity", "entities", "animation_controllers", "models"}:
            raise ValueError("Unexpected entity override in " + file)
        if folder == "render_controllers":
            definitions = json.loads(archive.read(file))["render_controllers"]
            if set(definitions) != {allowed_controller}:
                raise ValueError("Unexpected render controller in " + file)
        if folder == "animations":
            names = json.loads(archive.read(file))["animations"]
            if any(not key.startswith("animation.epicfight.") for key in names):
                raise ValueError("Unscoped animation in " + file)


def package(jar):
    icon = (ROOT / "icon.png").read_bytes()
    if hashlib.sha256(icon).hexdigest() != ICON:
        raise ValueError("Unexpected icon")
    archive = ROOT / "build/EpicFight-client-windows-x64.zip"
    archive.parent.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=archive.parent) as work:
        stage = prepare(jar, ROOT / "bin" / MOD, Path(work) / MOD, experimental_host_sword=True)
        manifest = json.loads((stage / "manifest.json").read_text())
        if manifest["platform"] != "client" or manifest["modmenu"]["icon"] != "icon.png":
            raise ValueError("Unexpected client metadata")
        files = ["manifest.json", MOD + ".dll", "resources/animations.efac",
                 "resources/armatures.efrg", "resources/upstream-notices.json",
                 "resources/experimental-host-sword.flag"]
        prefix = "mods/" + MOD + "/"
        with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as z:
            z.write(ROOT / "Install.ps1", "Install.ps1")
            for name in files:
                z.write(stage / name, prefix + name)
            add_weapons(jar, z, icon, UUID)
            sword_audio(jar, z)
            manifest_json, clips = animation_assets(stage / "resources", jar)
            z.writestr(PACK + "manifest.json", manifest_json)
            z.writestr(PACK + "pack_icon.png", icon)
            z.writestr(PACK + "animations/epicfight.animation.json", clips)
            z.writestr(prefix + "resources/resource-playback.flag", "Use the EpicFight animation pack.")
            z.writestr(prefix + "icon.png", icon)
            z.write(ROOT / "ModMenuBE-MIT.txt", prefix + "ModMenuBE-MIT.txt")
        with zipfile.ZipFile(archive) as z:
            check_player_scope(z)
            if z.testzip() or len(z.namelist()) != 165 or len(set(z.namelist())) != 165 or z.read(PACK+"pack_icon.png") != icon or z.read(prefix+"icon.png") != icon:
                raise ValueError("Archive integrity check failed")
    digest = hashlib.sha256(archive.read_bytes()).hexdigest()
    archive.with_suffix(".zip.sha256").write_text(f"{digest}  {archive.name}\n")
    print(archive, digest)


if __name__ == "__main__":
    package(Path(sys.argv[1]))
