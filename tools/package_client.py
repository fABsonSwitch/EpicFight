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
from weapon_pack import add_weapons

ROOT = Path(__file__).resolve().parents[1]
MOD = "EpicFightLeviLamina"
ICON = "820e75c5ff10bc3b86eec66346c16809e32f8d6fe965f220966e898849a19fdc"


PACK = "resource_packs/EpicFight/"
UUID = "fb919a95-d73c-45b5-b423-5ccebfadc21c"


def animation_assets(folder):
    exe = ROOT / "build/core/exportSword.exe"
    if not exe.exists():
        exe = ROOT / "build/baseline/exportSword.exe"
    samples = subprocess.check_output(
        [exe, folder/"armatures.efrg", folder/"animations.efac"], text=True)
    animations = {}
    aliases = {"combat/sword_auto1":"sword_1", "combat/sword_auto2":"sword_2",
               "combat/sword_auto3":"sword_3", "combat/sword_dash":"sword_4",
               "living/walk":"walk", "living/run":"run"}
    for row in samples.splitlines():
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
        frame, bone, *angles = row.split()
        rotation = data["bones"].setdefault(bone, {"rotation": {}})["rotation"]
        x, y, z = map(float, angles)
        rotation[str(round(int(frame)*duration/steps, 6))] = [round(v, 4) for v in (-x, y, -z)]
    if len(animations) != 122:
        raise ValueError("Expected 122 combat and movement clips")
    for key,data in animations.items():
        if len(data["bones"]) != 9:
            raise ValueError("Missing joints")
        for name, bone in data["bones"].items():
            keys = bone["rotation"]
            if len(keys) != max(1,round(60*data["animation_length"]))+1 or any(not math.isfinite(v) for a in keys.values() for v in a):
                raise ValueError(key+" "+name)
    # A short-lived visibility signal lets the stock skin supply the arms.
    # The extra layer adds an eye-space offset only in first person.
    fp = "v.is_first_person"
    animations["animation.epicfight.arms"] = {"animation_length": .6, "bones": {
        "rightarm": {"position": ["v.epicfight_arm_time = q.life_time + 0.09; return 12.5 * v.is_first_person;",
                                  "-7.5 * "+fp, "5.25 * "+fp],
                     "rotation": ["77.5 * "+fp, "7.5 * "+fp, "160 * "+fp]},
        "leftarm": {"position": ["-16.25 * "+fp, "-10.75 * "+fp, "9 * "+fp],
                    "rotation": ["40 * "+fp, "-20 * "+fp, "-155 * "+fp]}}}
    animations["animation.epicfight.release"] = {"animation_length": .05,
        "bones": {"body": {"rotation": [0, 0, 0]}}}
    manifest = {"format_version": 2, "header": {"name": "EpicFight",
                "description": "Sword animations for EpicFight on LeviLamina",
                "uuid": UUID, "version": [0, 1, 8], "min_engine_version": [1, 21, 0]},
                "modules": [{"type": "resources", "version": [0, 1, 8],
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
        "format_version": "1.14.0", "sound_definitions": definitions}))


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
            manifest_json, clips = animation_assets(stage / "resources")
            z.writestr(PACK + "manifest.json", manifest_json)
            z.writestr(PACK + "pack_icon.png", icon)
            z.writestr(PACK + "animations/epicfight.animation.json", clips)
            z.writestr(prefix + "resources/resource-playback.flag", "Use the EpicFight animation pack.")
            z.writestr(prefix + "icon.png", icon)
            z.write(ROOT / "ModMenuBE-MIT.txt", prefix + "ModMenuBE-MIT.txt")
        with zipfile.ZipFile(archive) as z:
            if z.testzip() or len(z.namelist()) != 124 or len(set(z.namelist())) != 124 or z.read(PACK+"pack_icon.png") != icon or z.read(prefix+"icon.png") != icon:
                raise ValueError("Archive integrity check failed")
    digest = hashlib.sha256(archive.read_bytes()).hexdigest()
    archive.with_suffix(".zip.sha256").write_text(f"{digest}  {archive.name}\n")
    print(archive, digest)


if __name__ == "__main__":
    package(Path(sys.argv[1]))
