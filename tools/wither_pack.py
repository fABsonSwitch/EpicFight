"""Convert the NeoForge Wither armature and share its poses with the ghost clone."""
from copy import deepcopy
import json
import math
from pathlib import Path
import subprocess
import tempfile
import zipfile

import convert
from dragon_pack import EXPORTER, _coord, _keys, _product
import rig_cache


FILES = ("entity/wither.entity.json", "entity/epicfight.wither_ghost.entity.json",
         "models/entity/epicfight.wither.geo.json", "animations/epicfight.wither.json",
         "render_controllers/epicfight.wither.json")
GHOST = "epicfight:wither_ghost"
GEOMETRY = "geometry.epicfight.wither"
PREFIX = "animation.epicfight.wither."
RC = "controller.render.epicfight.wither."
JOINTS = ("Root", "Head_M", "Head_R", "Head_L", "Torso", "Tail")
# Animations.build lambdas 109 and 342–361. Idle blends in real time.
LEADS = {"idle": .15, "rush": .35, "death": .16, "neutralized": .05,
         "spell_wither_armor": .35, "charging_blocked": .05, "ghost_stand": .16,
         "swirl": .2, "laser": .05, "backflip": .2}


def wither_behavior_assets():
    # WitherGhostClone is a flying mob with no physics, discarded at tick
    # 40. The native encounter drives its target, movement and contact.
    return {"entities/epicfight.wither_ghost.json": {
        "format_version": "1.21.0", "minecraft:entity": {
            "description": {"identifier": GHOST, "is_spawnable": False, "is_summonable": True},
            "component_groups": {"epicfight:expired": {"minecraft:instant_despawn": {}}},
            "components": {
                "minecraft:type_family": {"family": ["wither_ghost", "monster", "mob"]},
                "minecraft:collision_box": {"width": .9, "height": 3.5},
                "minecraft:physics": {"has_gravity": False, "has_collision": False},
                "minecraft:pushable": {"is_pushable": False, "is_pushable_by_piston": False},
                "minecraft:damage_sensor": {"triggers": [{"cause": "all", "deals_damage": "no"}]},
                "minecraft:timer": {"time": 2., "looping": False,
                                    "time_down_event": {"event": "epicfight:expire", "target": "self"}},
            },
            "events": {"epicfight:expire": {"add": {"component_groups": ["epicfight:expired"]}}},
        }
    }}


def _client(ghost=False):
    base = "textures/entity/wither_boss/wither"
    if ghost:
        desc = {"identifier": GHOST, "materials": {"ghost": "entity_alphablend"},
                "textures": {"invulnerable": base+"_invulnerable"},
                "geometry": {"default": GEOMETRY}, "animations": {"charge": PREFIX+"rush"},
                "scripts": {"animate": ["charge"]}, "render_controllers": [RC+"clone"]}
    else:
        desc = {
            "identifier": "minecraft:wither", "min_engine_version": "1.8.0",
            "materials": {"default": "wither_boss", "armor": "wither_boss_armor",
                          "ghost": "entity_alphablend"},
            "textures": {"default": base, "invulnerable": base+"_invulnerable",
                         "armor_blue": base+"_armor_blue", "armor_white": base+"_armor_white"},
            "geometry": {"default": GEOMETRY, "armor": GEOMETRY+".armor"},
            "scripts": {
                "initialize": ["v.ef_wither_fade = 0; v.ef_wither_start = 0; v.ef_wither_armor = 0;",
                               "v.scale_xz = 1; v.scale_y = 1; v.base_scale = 1;"],
                "pre_animation": [
                    "v.is_invulnerable = q.invulnerable_ticks > 0;",
                    "v.base_scale = v.is_invulnerable ? 1 - (q.invulnerable_ticks - q.frame_alpha) / 440 : 1;",
                    "v.display_normal_skin = !v.is_invulnerable || (q.invulnerable_ticks <= 80 && math.mod(q.invulnerable_ticks / 5, 2) == 1);",
                    "v.ef_remaining = math.clamp(40 - (q.life_time - v.ef_wither_start) * 20, 0, 40);",
                    "v.ef_alpha = v.ef_wither_fade > 0 ? v.ef_remaining / 41 : 1 - v.ef_remaining / 41 * math.abs(v.ef_wither_fade);",
                    "v.ef_armor_alpha = v.ef_wither_armor < 0 ? 0 : (v.ef_wither_armor > 0 ? v.ef_wither_armor : q.is_shield_powered) * v.ef_alpha;",
                ],
                # PWitherRenderer grows its already full-sized mesh at spawn.
                # Override all three inherited scale expressions. Bedrock
                # merges its default Wither scripts into the replacement.
                "scalex": "v.base_scale", "scaley": "v.base_scale", "scalez": "v.base_scale",
                "animate": [{"idle": "q.death_ticks <= 0"}, {"dying": "q.death_ticks > 0"}, "aim"],
            },
            "animations": {"idle": PREFIX+"idle", "dying": PREFIX+"death", "aim": PREFIX+"aim"},
            "render_controllers": [
                {"controller.render.wither_boss": "v.ef_alpha >= 1"},
                {RC+"fade": "v.ef_alpha > 0 && v.ef_alpha < 1"},
                {RC+"flash": "v.ef_alpha > 0 && v.ef_alpha < 1"},
                {RC+"armor_white": "v.ef_armor_alpha > 0"}, {RC+"armor_blue": "v.ef_armor_alpha > 0"},
            ],
        }
    return {"format_version": "1.10.0", "minecraft:client_entity": {"description": desc}}


def _controllers():
    def layer(texture, alpha):
        return {"geometry": "Geometry.default", "materials": [{"*": "Material.ghost"}],
                "textures": ["Texture."+texture], "color": {"r": 1, "g": 1, "b": 1, "a": alpha}}

    def armor(texture, u):
        return {"geometry": "Geometry.armor", "materials": [{"*": "Material.armor"}],
                "textures": ["Texture."+texture], "ignore_lighting": True,
                "uv_anim": {"offset": [u, "q.life_time * 0.2"], "scale": [1., 1.]},
                "color": {"r": .5, "g": .5, "b": .5, "a": "v.ef_armor_alpha"}}

    return {"format_version": "1.10.0", "render_controllers": {
        RC+"clone": layer("invulnerable", "0.6 * math.sin(math.clamp(q.life_time, 0, 2) * 90)"),
        RC+"fade": layer("default", "v.ef_alpha"),
        RC+"flash": layer("invulnerable", "math.sin(v.ef_alpha * 180)"),
        RC+"armor_white": armor("armor_white", "math.cos(q.life_time * 22.92) * 3"),
        RC+"armor_blue": armor("armor_blue", "q.life_time * 0.2"),
    }}


def _bone(joint):
    return "ef_wither_"+joint.lower()


def _uv(mesh):
    # Recover both triangles of each face. The Wither exporter emits the
    # first triangle of each side before emitting the second six.
    faces = {(0, 1, 2, 3): ("north", 3, 1), (4, 5, 6, 7): ("south", 7, 4),
             (0, 3, 4, 5): ("east", 5, 0), (1, 2, 6, 7): ("west", 2, 6),
             (2, 3, 5, 7): ("up", 5, 2), (0, 1, 4, 6): ("down", 0, 6)}
    uvs, result, corners = mesh["uvs"]["array"], {}, {}
    for part in mesh["parts"].values():
        indices = part["array"]
        for start in range(0, len(indices), 9):
            box = indices[start]//8
            tri = {i%8 for i in indices[start:start+9:3]}
            face, = [side for side in faces if tri.issubset(side)]
            points = corners.setdefault((box, face), {})
            for i in range(start, start+9, 3):
                vertex, uv = indices[i:i+2]
                if vertex//8 != box:
                    raise ValueError("Wither triangles cross cuboids")
                points[vertex%8] = [round(value*64) for value in uvs[2*uv:2*uv+2]]
    for (box, face), points in corners.items():
        side, first, last = faces[face]
        size = [b-a for a, b in zip(points[first], points[last])]
        result.setdefault(box, {})[side] = {"uv": points[first], "uv_size": size}
    return result


def _geometry(model):
    arm, mesh = model["armature"], model["vertices"]
    if (tuple(arm["joints"]) != JOINTS or mesh["vcounts"]["array"] != [1]*72
            or mesh["weights"]["array"] != [1.]):
        raise ValueError("Expected a rigid six-joint Wither rig")
    faces = _uv(mesh)
    vertices, indices = mesh["positions"]["array"], mesh["vindices"]["array"][::2]
    boxes, axes = {}, {}
    for first in range(0, 72, 8):
        if len(set(indices[first:first+8])) != 1:
            raise ValueError("Wither cuboid spans multiple joints")
        name = JOINTS[indices[first]]
        points = [_coord(*vertices[i:i+3]) for i in range(first*3, first*3+24, 3)]
        center = [sum(line)/8 for line in zip(*points)]
        size, basis = [], []
        for a, b in ((0, 1), (3, 0), (4, 0)):
            length = math.dist(points[a], points[b])
            size.append(round(length*16, 5))
            basis.append(tuple((x-y)/length for x, y in zip(points[a], points[b])))
        axes.setdefault(name, basis)
        boxes.setdefault(name, []).append((center, size, faces[first//8]))
    parts, bones = [], [{"name": "ef_wither_shell", "pivot": [0, 0, 0]}]

    def visit(node, parent="-", inherited=None):
        name = node["name"]
        matrix = node["transform"]
        if inherited is not None:
            matrix = _product(inherited, matrix)
        center = _coord(*matrix[3:12:4])
        pivot = [round(v*s, 5) for v, s in zip(center, (-16, 16, 16))]
        basis = axes[name]
        mesh_transform = []
        for row, value in zip(zip(*basis), center):
            mesh_transform.extend((*row, value-sum(r*c for r, c in zip(row, center))))
        parts.append(" ".join(map(str, (_bone(name), name, parent, *pivot, *mesh_transform))))
        bone = {"name": _bone(name), "pivot": pivot}
        if parent != "-":
            bone["parent"] = _bone(parent)
        bones.append(bone)
        if name.startswith("Head_"):
            # WitherPatch composes independent targeting on top of each
            # authored head joint. A child preserves it during native clips.
            bone = {"name": _bone(name)+"_aim", "pivot": pivot, "parent": _bone(name)}
            bones.append(bone)
        for midpoint, size, uv in boxes[name]:
            delta = [a-b for a, b in zip(midpoint, center)]
            shift = [sum(a*d for a, d in zip(axis, delta)) for axis in basis]
            origin = [round(p+d*s-w/2, 5) for p, d, s, w in zip(pivot, shift, (-16, 16, 16), size)]
            bone.setdefault("cubes", []).append({"origin": origin, "size": size, "uv": uv})
        for child in node["children"]:
            visit(child, name, matrix)

    visit(arm["hierarchy"][0])
    base = {"description": {"identifier": GEOMETRY, "texture_width": 64, "texture_height": 64,
                            "visible_bounds_width": 9, "visible_bounds_height": 12,
                            "visible_bounds_offset": [0, 3, 0]}, "bones": bones}
    armor = deepcopy(base)
    armor["description"]["identifier"] += ".armor"
    # PatchedWitherArmorLayer translates and scales the entire posed rig.
    # Only the armor's Root inherits the shell transform.
    armor["bones"][1]["parent"] = "ef_wither_shell"
    return {"format_version": "1.12.0", "minecraft:geometry": [base, armor]}, parts


def _fade(direction):
    # Keep the signed transition on the actor so a follow-up action cannot
    # freeze the Wither halfway through reappearing.
    return (f"v.ef_wither_fade = q.anim_time == 0 ? {direction} : v.ef_wither_fade; "
            "v.ef_wither_start = q.anim_time == 0 ? q.life_time : v.ef_wither_start; "
            "return q.anim_time + q.delta_time;")


def _animation(name, duration, frames, samples):
    lead = 0 if name == "idle" else LEADS[name]
    bones = {}
    for bone, channels in samples.items():
        if set(channels) != {"rotation", "position"}:
            raise ValueError("Missing Wither channels for "+bone)
        bones[bone] = {}
        for channel, values in channels.items():
            if len(values) != frames+1:
                raise ValueError("Incomplete Wither samples for "+bone)
            bones[bone][channel] = _keys(values, duration, lead,
                                         .035 if channel == "rotation" else .005)
    clip = {"animation_length": round(duration+lead, 6),
            "loop": True if name == "idle" else "hold_on_last_frame",
            "override_previous_animation": True, "bones": bones}
    if name == "ghost_stand":
        clip["anim_time_update"] = _fade(1)
    elif name == "spell_wither_armor":
        clip["anim_time_update"] = ("v.ef_wither_armor = q.anim_time <= 0.35 ? -1 : math.min((q.anim_time - 0.35) / 4.5, 1); "
                                    "return q.anim_time + q.delta_time;")
    elif name == "death":
        clip["anim_time_update"] = "v.ef_wither_fade = 0; return q.anim_time + q.delta_time;"
    return clip


def _bake(exe, rig, library, parts):
    requests = [" ".join(("wither/"+name, "wither/"+name, "wither", "mesh", str(len(parts)), *parts))
                for name in LEADS]
    rows = subprocess.check_output([exe, rig, library], input="\n".join(requests), text=True)
    animations = {}
    name = None
    for line in rows.splitlines():
        fields = line.split()
        if fields[0] == "clip":
            if name:
                animations[PREFIX+name] = _animation(name, duration, frames, samples)
            name = fields[1].removeprefix("wither/")
            duration, frames, samples = float(fields[2]), int(fields[3]), {}
            continue
        channel = "rotation"
        if fields[0] == "offset":
            fields = fields[1:]
            channel = "position"
        index, bone, *vector = fields
        target = samples.setdefault(bone, {}).setdefault(channel, [])
        value = [round(float(v), 5) for v in vector]
        if len(target) != int(index) or len(value) != 3 or not all(map(math.isfinite, value)):
            raise ValueError("Invalid Wither sample "+line)
        target.append(value)
    if name:
        animations[PREFIX+name] = _animation(name, duration, frames, samples)
    # The return is a renderer transition over the same pose, not another
    # action in the host library. WitherPatch sets transparency to -40.
    returning = deepcopy(animations[PREFIX+"ghost_stand"])
    returning.update(animation_length=2., anim_time_update=_fade(-1))
    animations[PREFIX+"ghost_return"] = returning
    animations[PREFIX+"aim"] = {"loop": True, "bones": {
        _bone(key)+"_aim": {"rotation": [f"q.head_x_rotation({i})", f"q.head_y_rotation({i})", 0]}
        for i, key in enumerate(("Head_M", "Head_R", "Head_L"))}}
    animations[PREFIX+"aim"]["bones"]["ef_wither_shell"] = {"scale": 1.05, "position": [0, -1.6, 0]}
    return {"format_version": "1.8.0", "animations": animations}


def validate_wither_asset(relative, data):
    if relative not in FILES:
        return False
    if relative == FILES[2]:
        base, armor = data["minecraft:geometry"]
        names = {_bone(name) for name in JOINTS} | {_bone(name)+"_aim" for name in JOINTS[1:4]} | {"ef_wither_shell"}
        for model, identifier in ((base, GEOMETRY), (armor, GEOMETRY+".armor")):
            bones = model["bones"]
            if (model["description"]["identifier"] != identifier or len(bones) != len(names)
                    or {b["name"] for b in bones} != names
                    or sum(len(b.get("cubes", ())) for b in bones) != 9):
                raise ValueError("Unexpected Wither geometry")
    elif relative == FILES[3]:
        clips = data["animations"]
        if set(clips) != {PREFIX+key for key in (*LEADS, "ghost_return", "aim")}:
            raise ValueError("Unexpected Wither clip list")
        for name, clip in clips.items():
            names = ({_bone(k)+"_aim" for k in JOINTS[1:4]} | {"ef_wither_shell"} if name == PREFIX+"aim"
                     else {_bone(k) for k in JOINTS})
            if set(clip["bones"]) != names:
                raise ValueError("Unexpected Wither channels in "+name)
    elif data != {FILES[0]: _client(), FILES[1]: _client(True), FILES[4]: _controllers()}[relative]:
        raise ValueError("Unexpected Wither renderer in "+relative)
    return True


def wither_assets(jar, folder=None, exe=EXPORTER):
    """Return the RP payload and optionally retain the matching host caches."""
    if folder is None:
        with tempfile.TemporaryDirectory() as tmp:
            return wither_assets(jar, Path(tmp), exe)
    folder = Path(folder)
    folder.mkdir(exist_ok=True, parents=True)
    with zipfile.ZipFile(jar) as archive:
        model = json.loads(archive.read(convert.PREFIX+"entity/wither.json"))
        prefix = convert.PREFIX+"animations/wither/"
        clips = {"wither/"+path[len(prefix):-5]: json.loads(archive.read(path))
                 for path in archive.namelist() if path.startswith(prefix) and path.endswith(".json")}
    if set(clips) != {"wither/"+key for key in LEADS}:
        raise ValueError("Unexpected Wither clip list")
    for path, clip in clips.items():
        if tuple(c["name"] for c in clip["animation"]) != JOINTS:
            raise ValueError("Unexpected Wither armature in "+path)
    geometry, parts = _geometry(model)
    rig, library = folder/"wither.efrg", folder/"wither.efac"
    rig.write_bytes(rig_cache.encode({"entity/wither": model}))
    library.write_bytes(convert.encode(clips))
    assets = {FILES[0]: _client(), FILES[1]: _client(True), FILES[2]: geometry,
              FILES[3]: _bake(exe, rig, library, parts), FILES[4]: _controllers()}
    for relative, data in assets.items():
        validate_wither_asset(relative, data)
    return assets
