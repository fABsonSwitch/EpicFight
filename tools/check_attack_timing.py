"""Compare a built client pack with the pinned Forge registry and animation keys."""
import argparse
import hashlib
import json
import math
from pathlib import Path
import re
import subprocess
import zipfile

from convert import SHA

ROOT = Path(__file__).resolve().parents[1]
REDIRECT = {"skill/grasping_spire_first": "combat/spear_dash",
            "combat/tool_auto1": "combat/sword_auto1",
            "combat/dagger_dual_airslash": "combat/sword_dual_airslash"}
ALIAS = {"combat/sword_auto1": "sword_1", "combat/sword_auto2": "sword_2",
         "combat/sword_auto3": "sword_3", "combat/sword_dash": "sword_4"}


def registry(javap, jar):
    # Read class metadata without loading the game or executing mod code.
    data = subprocess.check_output(
        [javap, "-p", "-v", "-classpath", str(jar), "yesman.epicfight.gameasset.Animations"],
        text=True, encoding="utf-8", errors="replace")
    methods = dict(re.findall(
        r"^  private static [^\n]+\blambda\$build\$(\d+)\([^\n]+\n([\s\S]*?)(?=\n  (?:private|public|static|protected) )",
        data, re.M))
    factory = dict(re.findall(
        r"^  (\d+): [^\n]*\n(?:[^\n]*\n){2}[^\n]*REF_invokeStatic yesman/epicfight/gameasset/Animations.lambda\$build\$(\d+):",
        data[data.rindex("BootstrapMethods:"):], re.M))
    entries = re.findall(
        r"// String biped/((?:combat|skill)/\w+)\n\s*\d+: invokedynamic .*?// InvokeDynamic #(\d+):", data)
    return {name: methods[factory[index]] for name, index in entries
            if index in factory and factory[index] in methods}


def timings(name, code):
    numbers = [float(a or b) for a, b in re.findall(r"// float ([\d.]+(?:E[+-]?\d+)?)f|fconst_([012])", code)]
    ctor = re.search(r'// Method [^\.]*?(\w+)\."<init>":\((F+)', code)
    if not ctor:
        raise ValueError(f"{name} has no recognized phase constructor")
    count = len(ctor[2])
    if count == 2 and name == "skill/blade_rush_execute" and ctor[1] == "GrapplingAttackAnimation":
        return [0, 0, numbers[0], numbers[0], numbers[1]]
    if count == 2 and name == "skill/blade_rush_failed" and ctor[1] == "ActionAnimation":
        return [numbers[0], 0, 0, 0, numbers[1]]
    if count == 4:
        # Short constructor shares anticipation and pre-delay.
        return [numbers[0], numbers[1], *numbers[1:4]]
    if count == 5 and ctor[1] == "Phase" and name in ("skill/relentless_combo", "skill/dancing_edge"):
        expected = ([(.016, .066), (.133, .183), (.25, .3), (.366, .416), (.483, .533),
                     (.6, .65), (.716, .766), (.833, .883)] if name == "skill/relentless_combo"
                    else [(.25, .4), (.4, .5), (.6, .7)])
        if [(numbers[i+2], numbers[i+3]) for i in range(0, len(expected)*5, 5)] != expected:
            raise ValueError(f"Unexpected {name} phases")
        return [numbers[0], numbers[2], numbers[2], numbers[3], numbers[len(expected)*5-1]]
    if count == 5 and ctor[1] == "Phase" and name == "skill/heartpiercer":
        # Phase(start, preDelay, contact, recovery, end) repeats preDelay
        # as anticipation. The three strikes share the animation clock.
        if [numbers[i:i+4] for i in (1, 6, 11)] != [
                [0, .3, .36, .5], [.5, .5, .56, .75], [.75, .75, .81, 1.05]]:
            raise ValueError("Unexpected Heartpiercer phases")
        return [numbers[0], numbers[2], numbers[2], numbers[3], numbers[14]]
    if count == 5:
        return numbers[:5]
    if count == 6 and ctor[1] == "Phase":
        # Multiphase attacks use the first contact and the last recovery.
        recovery = {"combat/dagger_dual_auto4": 11, "skill/steel_whirlwind": 17}.get(name, 5)
        return [numbers[0], *numbers[2:5], numbers[recovery]]
    raise ValueError(f"Unexpected constructor for {name}")


def check_clip(name, clip, lead, end):
    length = lead + end
    if clip["loop"] != "hold_on_last_frame" or not math.isclose(
            clip["animation_length"], length, abs_tol=1e-5):
        raise ValueError(f"{name} has an incorrect length or release mode")
    if not clip["bones"]:
        raise ValueError(f"{name} has no tracks")
    for bone, channels in clip["bones"].items():
        for axis, keys in channels.items():
            times = {float(t): value for t, value in keys.items()}
            if (times[0] != times[lead] or (lead > 0 and min(t for t in times if t > 0) != lead)
                    or not math.isclose(max(times), length, abs_tol=1e-5)):
                raise ValueError(f"{name} truncates {bone}.{axis} or skips the opening hold")


def check_emotes(tracks, installed):
    """Recompose both wrist chains, then check the back attachment in chest space."""
    def rotate(v, angles):
        x, y, z = angles
        v = list(v)
        for i, angle in enumerate((-x, y, -z)):
            c, s = math.cos(math.radians(angle)), math.sin(math.radians(angle))
            j, k = (i+1) % 3, (i+2) % 3
            v[j], v[k] = c*v[j]-s*v[k], s*v[j]+c*v[k]
        return v

    def add(a, b):
        return [x+y for x, y in zip(a, b)]

    timings = {"frustrated": 1.50, "hopak": .6667, "laugh": 2.25,
               "salute": 1.35, "slit_throat": 1.95, "wave_hand": 1.1167}
    prefix = "animation.epicfight.emote."
    clips = {k[len(prefix):]: v for k, v in tracks.items() if k.startswith(prefix)}
    if set(clips) != (set(timings) if installed else set()):
        raise ValueError("Emote registry does not match the installed wheel")
    for name, data in clips.items():
        if abs(data["animation_length"]-timings[name]) > .0001 or data["loop"] != (name == "hopak"):
            raise ValueError("Incorrect emote timing for " + name)
        bones = data["bones"]
        for side, sign in (("right", -1), ("left", 1)):
            arm = bones[side+"arm"]
            forearm = bones.get(side+"forearm")
            samples = []
            for t, offset in bones[side+"item"]["position"].items():
                if forearm:
                    tip = add([0, -4.33925, .48], offset)
                    upper = add(rotate(tip, forearm["rotation"][t]), [0, -4.8, 0])
                    local = add(rotate(upper, arm["rotation"][t]), arm["position"][t])
                else:
                    local = rotate(add([sign, -7, 1], offset), arm["rotation"][t])
                samples.append(local)
            if samples[0][2] < 2 or max(math.dist(samples[0], p) for p in samples) > .001:
                raise ValueError(f"{name} moves the {side} weapon away from the back")


def check_impacts(pack, jar_path):
    import zlib
    from impact_pack import rgba_rows
    from weapon_pack import png_chunks
    root = "resource_packs/EpicFight/"
    for key, count in (("cut", 1), ("blunt", 1), ("drops", 6), ("dust", 7), ("eviscerate", 50)):
        raw = pack.read(root + "particles/epicfight_hit_" + key + ".particle.json")
        fx = json.loads(raw)["particle_effect"]
        if fx["description"]["identifier"] != "epicfight:hit_" + key:
            raise ValueError(f"Unexpected impact ID for {key}")
        parts = fx["components"]
        if parts["minecraft:emitter_rate_instant"]["num_particles"] != count:
            raise ValueError(f"Unexpected burst count for {key}")
        pack.getinfo(root + fx["description"]["basic_render_parameters"]["texture"] + ".png")
    with zipfile.ZipFile(jar_path) as jar:
        for key, stem, count in (("cut", "cut", 4), ("blunt", "flash", 3)):
            texture = pack.read(root + "textures/particle/epicfight_" + key + ".png")
            data = zlib.decompress(png_chunks(texture)[b"IDAT"])
            if len(data) != 1025*1024:
                raise ValueError(f"Unexpected {key} dimensions")
            for n in range(count):
                png = jar.read(f"assets/epicfight/textures/particle/{stem}{n+1}.png")
                for y, row in enumerate(rgba_rows(png)):
                    offset = (n*256+y)*1025
                    if data[offset:offset+1025] != bytes(1)+row:
                        raise ValueError(f"Unexpected {key} frame {n+1} row {y}")


def check_swing_audio(pack, jar_path):
    prefix = "resource_packs/EpicFight/sounds/"
    definitions = json.loads(pack.read(prefix + "sound_definitions.json"))["sound_definitions"]
    with zipfile.ZipFile(jar_path) as jar:
        events = json.loads(jar.read("assets/epicfight/sounds.json"))
        for key, event in (("slam_light", "sfx.slam_light"), ("slam_heavy", "sfx.slam_heavy"),
                           ("swing", "entity.weapon.whoosh"), ("hard", "entity.weapon.whoosh_hard"),
                           ("small", "entity.weapon.whoosh_small"), ("rod", "entity.weapon.whoosh_rod"),
                           ("sharp", "entity.weapon.whoosh_sharp"), ("swordmaster", "skill.swordmaster")):
            sources = [s["name"].removeprefix("epicfight:") for s in events[event]["sounds"]]
            actual = definitions["epicfight.sword." + key]["sounds"]
            if actual != ["sounds/epicfight/" + name for name in sources]:
                raise ValueError(f"Unexpected swing event for {key}")
            for name in sources:
                source = jar.read("assets/epicfight/sounds/" + name + ".ogg")
                if source != pack.read(prefix + "epicfight/" + name + ".ogg"):
                    raise ValueError(f"Unexpected swing audio for {key}")


def check_trails(pack, jar_path):
    from trail_pack import TEXTURES, trail_data
    registry = pack.read("mods/EpicFightLeviLamina/resources/trails.txt")
    with zipfile.ZipFile(jar_path) as jar:
        # The two art profiles share the windows and particle artwork.
        # The optional NeoForge profile has 23 different item properties.
        source = trail_data(jar).encode()
        if (registry.splitlines()[45:] != source.splitlines()[45:]
                or registry != source and hashlib.sha256(registry).hexdigest() !=
                "67cfb8789a49184e092efa5c7284d885bd4e0f99af301f424d8fa9e10a629a27"):
            raise ValueError("Unexpected weapon trail dimensions or timings")
        for name in TEXTURES:
            texture = pack.read(f"resource_packs/EpicFight/textures/epicfight/{name}.png")
            if texture != jar.read(f"assets/epicfight/textures/particle/{name}.png"):
                raise ValueError(f"Unexpected {name} artwork")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("jar", type=Path)
    parser.add_argument("packs", type=Path, nargs="+")
    parser.add_argument("--javap", default="javap")
    args = parser.parse_args()
    if hashlib.sha256(args.jar.read_bytes()).hexdigest() != SHA:
        raise ValueError("Use the pinned Epic Fight 20.15.2 Forge JAR")
    methods = registry(args.javap, args.jar)
    source = "\n".join((ROOT / "src" / file).read_text(encoding="utf8")
                       for file in ("arsenal.hpp", "sword_reference.hpp"))
    rows = re.findall(r'SwordPhase\{"biped/(\w+/\w+)",([^}]+)\}', source)
    if len(rows) != 96 or len(dict(rows)) != len(rows):
        raise ValueError("Check the native attack inventory before comparing timings")
    expected = {}
    with zipfile.ZipFile(args.jar) as jar:
        for path, fields in rows:
            native = list(map(float, fields.split(",")))
            java = timings(path, methods[path])
            asset = REDIRECT.get(path, path)
            data = json.loads(jar.read(f"assets/epicfight/animmodels/animations/biped/{asset}.json"))
            end = max(t for track in data["animation"] for t in track["time"])
            if native[:5] != java or not math.isclose(native[5], end, abs_tol=1e-5):
                raise ValueError(f"{path} differs from Java. Native {native[:6]}, Java {java + [end]}")
            for view in ("", "view."):
                name = "animation.epicfight." + view + ALIAS.get(path, path.replace("/", "."))
                expected[name] = (java[0], end)
    for archive in args.packs:
        with zipfile.ZipFile(archive) as pack:
            tracks = json.loads(pack.read(
                "resource_packs/EpicFight/animations/epicfight.animation.json"))["animations"]
            check_trails(pack, args.jar)
            check_swing_audio(pack, args.jar)
            check_impacts(pack, args.jar)
            check_emotes(tracks, "mods/EpicFightLeviLamina/resources/emotes.flag" in pack.namelist())
        for name, (lead, end) in expected.items():
            check_clip(name, tracks[name], lead, end)
            if ".skill.battojutsu" in name:
                draw = tracks[name+".draw"]
                check_clip(name+".draw", draw, lead, end-.65)
                for joint, channels in draw["bones"].items():
                    for axis, curve in channels.items():
                        original = tracks[name]["bones"][joint][axis]
                        if any(original[str(round(max(float(t), lead)+.65, 6))] != v for t, v in curve.items()):
                            raise ValueError(f"{name} draw key diverges on {joint}.{axis}")
        print(f"{archive} passed {len(rows)} registry comparisons and {len(expected)} motion checks")


if __name__ == "__main__":
    main()
