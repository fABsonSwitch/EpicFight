"""Sound events and the Wither beam used by the two boss encounters."""
import json
import zipfile

SOUNDS = {
    "breath": "entity.enderdragon.dragon_breath",
    "finale": "entity.enderdragon.dragon_breath_finale",
    "link": "entity.enderdragon.dragon_crystal_link",
    "armor": "entity.wither.wither_spell_armor",
    "beam": "sfx.laser_blast",
    "stagger": "sfx.neutralize_bosses",
}
BEAM = "particles/epicfight_wither_beam.particle.json"


def sound_assets(jar):
    files, definitions = {}, {}
    with zipfile.ZipFile(jar) as source:
        registry = json.loads(source.read("assets/epicfight/sounds.json"))
        for name, event in SOUNDS.items():
            entry, = registry[event]["sounds"]
            path = entry["name"].removeprefix("epicfight:")
            if path != event.replace(".", "/"):
                raise ValueError("Unexpected boss audio path " + path)
            data = source.read("assets/epicfight/sounds/"+path+".ogg")
            if not data.startswith(b"OggS"):
                raise ValueError(path)
            dest = "sounds/epicfight/"+path
            files[dest+".ogg"] = data
            definitions["epicfight.boss."+name] = {
                "category": "hostile", "max_distance": entry["attenuation_distance"],
                "sounds": [{"name": dest, "stream": entry["stream"]}]}
    return files, definitions


def beam():
    # LaserParticle.setupPoseStack uses age / (lifetime + 1).
    # Each slice stays on the world-space ray recorded at release.
    age = "math.min(1,v.particle_age/0.3)"
    radius = "0.277517*math.sin(180*"+age+")"
    reach = "("+age+">0.5?1:math.sin(180*"+age+"))"
    parts = {
        "emitter_rate_instant": {"num_particles": 1},
        "emitter_lifetime_once": {"active_time": .05},
        "emitter_shape_point": {},
        "emitter_local_space": {"position": True},
        "particle_initial_speed": 0,
        "particle_lifetime_expression": {"max_lifetime": .3},
        "particle_motion_parametric": {"relative_position": [
            f"(v.ef_ray_{axis}??0)*"+reach for axis in "xyz"]},
        "particle_appearance_billboard": {
            "size": [radius, radius], "facing_camera_mode": "rotate_xyz",
            "uv": {"texture_width": 128, "texture_height": 128,
                   "uv": [0, 0], "uv_size": [8, 8]}},
    }
    return {"format_version": "1.10.0", "particle_effect": {
        "description": {"identifier": "epicfight:wither_beam", "basic_render_parameters": {
            "material": "particles_add", "texture": "textures/particle/particles"}},
        "components": {"minecraft:"+k: v for k, v in parts.items()}}}
