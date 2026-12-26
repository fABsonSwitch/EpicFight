"""Build the Ender Dragon's rigid mesh, 60 Hz poses and host motion caches."""
import json
import math
from pathlib import Path
import subprocess
import tempfile
import zipfile

import convert
import rig_cache


FILES = ("entity/ender_dragon.entity.json", "models/entity/epicfight.dragon.geo.json",
         "animations/epicfight.dragon.json", "particles/epicfight_breath_flame.particle.json")
GEOMETRY = "geometry.epicfight.dragon"
PREFIX = "animation.epicfight.dragon."
EXPORTER = Path(__file__).resolve().parents[1] / "build/core/exportMobs.exe"

# Animations.build, 21.17.3.1. Loops link on the client clock. Other tracks
# hold the first pose during the host's link interval, once per invocation.
LOOPS = {"idle", "walk", "fly", "airstrike"}
LEADS = {
    "idle": .6, "walk": .35, "fly": .35, "death": 1.,
    "ground_to_fly": .25, "fly_to_ground": .35,
    "attack1": .35, "attack2": .35, "attack3": .35, "attack4": .35,
    "attack4_recovery": .35, "fireball": .16, "airstrike": .35,
    "backjump_prepare": .35, "backjump_move": 0., "backjump_recovery": 0.,
    "crystal_link": .5, "neutralized": .1, "neutralized_recovery": .05,
}


def _name(joint):
    return "ef_dragon_" + joint.lower()


def _client():
    # The stock dragon shares one neck mesh among many sockets. Use the
    # articulated rig while retaining the game's beam and death passes.
    return {"format_version": "1.10.0", "minecraft:client_entity": {"description": {
        "identifier": "minecraft:ender_dragon",
        "materials": {"default": "ender_dragon", "beam_material": "entity_beam",
                      "death_material": "entity_beam_additive",
                      "dissolve_0": "entity_dissolve_layer0.skinning",
                      "dissolve_1": "entity_dissolve_layer1.skinning"},
        "textures": {"default": "textures/entity/dragon/dragon",
                     "exploding": "textures/entity/dragon/dragon_exploding",
                     "beam": "textures/entity/endercrystal/endercrystal_beam"},
        "geometry": {"default": GEOMETRY},
        "scripts": {
            "pre_animation": [
                "v.death_alpha = (1.0 - (q.death_ticks + q.frame_alpha) / 200.0) * 2.0 + 0.3;"
            ],
            "animate": [{"flight": "q.death_ticks <= 0"}, {"dying": "q.death_ticks > 0"}],
        },
        "animations": {"flight": PREFIX+"fly", "dying": PREFIX+"death"},
        "render_controllers": [
            {"controller.render.ender_dragon_death_pre_pass": "q.death_ticks > 1.0"},
            {"controller.render.ender_dragon_death_main_pass": "q.death_ticks > 1.0"},
            {"controller.render.ender_dragon_default": "q.death_ticks <= 1.0"},
        ],
    }}}


# Blender corners numbered by the index buffer. Pick the two opposite UV
# corners for each face in Bedrock order, including mirrored wings and legs.
FACES = {(0, 1, 2, 3): ("east", 0, 3), (4, 5, 6, 7): ("west", 4, 7),
         (0, 2, 4, 6): ("up", 0, 4), (1, 3, 5, 7): ("down", 3, 7),
         (0, 1, 6, 7): ("south", 6, 1), (2, 3, 4, 5): ("north", 2, 5)}


def _texture(mesh):
    uvs = mesh["uvs"]["array"]
    boxes = {}
    for part in mesh["parts"].values():
        data = part["array"]
        for start in range(0, len(data), 18):
            box = data[start] // 8
            corners = {}
            for i in range(start, start+18, 3):
                index, uv = data[i:i+2]
                if index // 8 != box:
                    raise ValueError("Dragon face crosses cuboids")
                # Source UVs are inset by 1/64 pixel at atlas borders.
                corners[index % 8] = [round(x*256) for x in uvs[uv*2:uv*2+2]]
            side, first, last = FACES[tuple(sorted(corners))]
            point = corners[first]
            size = [end-begin for begin, end in zip(point, corners[last])]
            # The four narrow edges of each wing membrane have zero UV area.
            if all(size):
                boxes.setdefault(box, {})[side] = {"uv": point, "uv_size": size}
    return boxes


def _product(a, b):
    return [sum(a[i*4+k]*b[k*4+j] for k in range(4)) for i in range(4) for j in range(4)]


def _coord(x, y, z):
    return x, z, -y


def _geometry(model):
    arm = model["armature"]
    mesh = model["vertices"]
    count = mesh["positions"]["count"]
    if (count != 520 or mesh["vcounts"]["array"] != [1]*count
            or mesh["weights"]["array"] != [1.] or len(arm["joints"]) != 38):
        raise ValueError("Expected 65 rigid cuboids and 38 dragon joints")
    faces = _texture(mesh)
    joints = mesh["vindices"]["array"][::2]
    vertices = mesh["positions"]["array"]
    boxes = {}
    orientations = {}
    for first in range(0, count, 8):
        if len(set(joints[first:first+8])) != 1:
            raise ValueError("Dragon cuboid spans multiple joints")
        joint = arm["joints"][joints[first]]
        p = [_coord(*vertices[k:k+3]) for k in range(first*3, first*3+24, 3)]
        origin = [sum(axis)/8 for axis in zip(*p)]
        # A leg cuboid's baked rest angle differs from its joint angle.
        # Rotate its local axes through the existing skinned-mesh exporter.
        lengths, basis = [], []
        for end in (6, 1, 2):
            d = math.dist(p[0], p[end])
            lengths.append(round(d*16, 4))
            basis.append(tuple(round((a-b)/d, 6) for a, b in zip(p[0], p[end])))
        if orientations.setdefault(joint, basis) != basis:
            raise ValueError("Inconsistent cuboid axes for "+joint)
        boxes.setdefault(joint, []).append((origin, lengths, faces[first//8]))

    # Bedrock's dragon faces the reverse of the usual mob heading. Keep the
    # facing transform above the rig, never inside the skinned joint curves.
    bones = [{"name": "root", "pivot": [0, 0, 0], "rotation": [0, 180, 0]}]
    parts = []

    def visit(node, parent="-", inherited=None):
        key = node["name"]
        bind = node["transform"]
        if inherited is not None:
            bind = _product(inherited, bind)
        center = _coord(*bind[3:12:4])
        pivot = [round(v*s, 5) for v, s in zip(center, (-16, 16, 16))]
        bone = {"name": _name(key), "pivot": pivot,
                "parent": _name(parent) if parent != "-" else "root"}
        basis = orientations.get(key, ((1, 0, 0), (0, 1, 0), (0, 0, 1)))
        matrix = []
        for row, value in zip(zip(*basis), center):
            matrix.extend((*row, value-sum(r*c for r, c in zip(row, center))))
        parts.append(" ".join(map(str, (bone["name"], key, parent, *pivot, *matrix))))
        for midpoint, size, uv in boxes.get(key, ()):
            delta = [x-y for x, y in zip(midpoint, center)]
            shift = [sum(a*d for a, d in zip(axis, delta)) for axis in basis]
            origin = [round(c+s*d-w/2, 5) for c, s, d, w in zip(pivot, (-16, 16, 16), shift, size)]
            bone.setdefault("cubes", []).append({"origin": origin, "size": size, "uv": uv})
        bones.append(bone)
        for child in node["children"]:
            visit(child, key, bind)

    visit(arm["hierarchy"][0])
    return {"format_version": "1.12.0", "minecraft:geometry": [{
        "description": {"identifier": GEOMETRY, "texture_width": 256, "texture_height": 256,
                        "visible_bounds_width": 26, "visible_bounds_height": 24,
                        "visible_bounds_offset": [0, 2, 0]},
        "bones": bones,
    }]}, parts


def _keys(values, duration, lead, tolerance):
    # Bound component error at every sampled frame. Subdivide at the worst
    # sample first to avoid quadratic work on long static portions.
    end = len(values)-1
    if end < 1:
        raise ValueError("Missing dragon pose samples")
    keep = {0, end}
    pending = [(0, end)]
    while pending:
        left, right = pending.pop()
        a, b = values[left], values[right]
        dx, dy, dz = [(y-x)/(right-left) for x, y in zip(a, b)]
        error = tolerance
        for i in range(left+1, right):
            x, y, z = values[i]
            t = i-left
            d = max(abs(x-a[0]-t*dx), abs(y-a[1]-t*dy), abs(z-a[2]-t*dz))
            if d > error:
                error, split = d, i
        if error > tolerance:
            keep.add(split)
            pending.extend(((left, split), (split, right)))
    if len(keep) == 2 and values[0] == values[-1]:
        return values[0]
    keys = {"0.0": values[0]} if lead else {}
    for i in sorted(keep):
        keys[str(round(lead+duration*i/end, 6))] = values[i]
    return keys


def _animation(name, duration, frames, samples):
    if len(samples) != 38:
        raise ValueError("Incomplete dragon animation "+name)
    loop = name in LOOPS
    lead = 0. if loop else LEADS[name]
    bones = {}
    for bone, channels in samples.items():
        if set(channels) != {"rotation", "position"}:
            raise ValueError("Missing dragon channel "+bone)
        bones[bone] = {}
        for channel, values in channels.items():
            if len(values) != frames+1:
                raise ValueError("Incomplete dragon channel "+bone)
            bones[bone][channel] = _keys(values, duration, lead,
                                         .035 if channel == "rotation" else .005)
    return {"animation_length": round(duration+lead, 6),
            "loop": True if loop else "hold_on_last_frame",
            "override_previous_animation": True, "bones": bones}


def _bake(exe, rig, library, parts):
    result = {}
    # Stream the existing C++ rig evaluator's samples one clip at a time.
    with tempfile.TemporaryFile(mode="w+t", encoding="ascii") as requests:
        for key in LEADS:
            print("dragon/"+key, "dragon/"+key, "dragon", "mesh", len(parts),
                  *parts, file=requests)
        requests.seek(0)
        with subprocess.Popen([exe, rig, library], stdin=requests, stdout=subprocess.PIPE,
                              encoding="ascii") as process:
            name = None
            for line in process.stdout:
                fields = line.split()
                if fields[0] == "clip":
                    if name:
                        result[PREFIX+name] = _animation(name, duration, frames, samples)
                    name = fields[1].removeprefix("dragon/")
                    duration, frames, samples = float(fields[2]), int(fields[3]), {}
                    continue
                if fields[0] == "offset":
                    fields = fields[1:]
                    channel = "position"
                else:
                    channel = "rotation"
                index, bone, *vector = fields
                dst = samples.setdefault(bone, {}).setdefault(channel, [])
                value = [round(float(v), 5) for v in vector]
                if len(dst) != int(index) or len(value) != 3 or not all(map(math.isfinite, value)):
                    raise ValueError("Invalid dragon sample "+line)
                # The host owns the flight arc. Preserve the negative crouch
                # at takeoff and landing, as ActionAnimation.correctRootJoint does.
                if (name in ("ground_to_fly", "fly_to_ground") and bone == _name("Root")
                        and channel == "position"):
                    value[1] = min(value[1], 0.)
                dst.append(value)
            if process.wait():
                raise subprocess.CalledProcessError(process.returncode, process.args)
            if name:
                result[PREFIX+name] = _animation(name, duration, frames, samples)
    return {"format_version": "1.8.0", "animations": result}


def breath_flame():
    # DragonAirstrikePhase.doClientTick rotates the down vector around X
    # then Z. Convert blocks per Java tick to Bedrock blocks per second.
    x, z = "(v.particle_random_1*60-30)", "(v.particle_random_2*60-30)"
    speed = f"math.min(20,60-math.abs({x})-math.abs({z}))"
    shade = "(0.4+0.6*v.particle_random_4)"
    size = "0.1+0.04*v.particle_random_3"
    parts = {
        "emitter_rate_instant": {"num_particles": 60},
        "emitter_lifetime_once": {"active_time": .05},
        "emitter_shape_point": {},
        "particle_lifetime_expression": {"max_lifetime": "(40+math.floor(math.random(0,10)))/20"},
        "particle_initial_speed": [f"math.cos({x})*math.sin({z})*{speed}",
                                   f"-math.cos({x})*math.cos({z})*{speed}", f"-math.sin({x})*{speed}"],
        "particle_motion_dynamic": {"linear_drag_coefficient": .4},
        "particle_appearance_billboard": {
            "size": [size, size], "facing_camera_mode": "rotate_xyz",
            "uv": {"texture_width": 128, "texture_height": 128,
                   "uv": ["math.floor(v.particle_random_3*8)*8", 0], "uv_size": [8, 8]}},
        "particle_appearance_tinting": {"color": ["0.9*"+shade, "0.3*"+shade, shade, 1]},
    }
    return {"format_version": "1.10.0", "particle_effect": {
        "description": {"identifier": "epicfight:breath_flame", "basic_render_parameters": {
            "material": "particles_alpha", "texture": "textures/particle/particles"}},
        "components": {"minecraft:"+k: v for k, v in parts.items()}}}


def validate_dragon_asset(relative, data):
    if relative not in FILES:
        return False
    if relative == FILES[0]:
        if data != _client():
            raise ValueError("Unexpected dragon client entity")
    elif relative == FILES[3]:
        if data != breath_flame():
            raise ValueError("Unexpected breath effect")
    elif relative == FILES[1]:
        model, = data["minecraft:geometry"]
        bones = model["bones"]
        if (model["description"]["identifier"] != GEOMETRY or len(bones) != 39
                or bones[0]["name"] != "root" or len({b["name"] for b in bones}) != 39
                or any(not b["name"].startswith("ef_dragon_") for b in bones[1:])
                or sum(len(b.get("cubes", ())) for b in bones) != 65):
            raise ValueError("Unexpected dragon rig")
    else:
        animations = data["animations"]
        if set(animations) != {PREFIX+key for key in LEADS}:
            raise ValueError("Unexpected dragon animation identifiers")
        for key, clip in animations.items():
            if (set(clip) != {"animation_length", "loop", "override_previous_animation", "bones"}
                    or len(clip["bones"]) != 38
                    or any(not b.startswith("ef_dragon_") for b in clip["bones"])):
                raise ValueError("Unexpected dragon animation "+key)
    return True


def dragon_assets(jar, folder=None, exe=EXPORTER):
    """Return resource files and optionally retain the matching host caches."""
    if folder is None:
        with tempfile.TemporaryDirectory() as tmp:
            return dragon_assets(jar, Path(tmp), exe)
    folder = Path(folder)
    folder.mkdir(exist_ok=True, parents=True)
    with zipfile.ZipFile(jar) as archive:
        model = json.loads(archive.read(convert.PREFIX+"entity/dragon.json"))
        prefix = convert.PREFIX+"animations/dragon/"
        clips = {"dragon/"+path[len(prefix):-5]: json.loads(archive.read(path))
                 for path in archive.namelist() if path.startswith(prefix) and path.endswith(".json")}
    joints = model["armature"]["joints"]
    if set(clips) != {"dragon/"+key for key in LEADS}:
        raise ValueError("Unexpected dragon clip list")
    for path, clip in clips.items():
        if [c["name"] for c in clip["animation"]] != joints:
            raise ValueError("Unexpected dragon armature in "+path)
    geometry, parts = _geometry(model)
    rig, library = folder/"dragon.efrg", folder/"dragon.efac"
    rig.write_bytes(rig_cache.encode({"entity/dragon": model}))
    library.write_bytes(convert.encode(clips))
    assets = {FILES[0]: _client(), FILES[1]: geometry, FILES[2]: _bake(exe, rig, library, parts),
              FILES[3]: breath_flame()}
    for relative, data in assets.items():
        validate_dragon_asset(relative, data)
    return assets
