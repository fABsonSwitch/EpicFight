"""Terrain faces for client-side slam impacts."""
import json

import re
from pathlib import Path

# Share the native allowlist, including distinct top and side textures.
_tiles = (Path(__file__).resolve().parents[1] / "src/fracture_tiles.inc").read_text()
MATERIALS = {name: (top, side) for name, top, side in
             re.findall(r'EF_TILE\("([^"]+)", "([^"]+)", "([^"]+)"\)', _tiles)}
if not MATERIALS or sorted(MATERIALS) != list(MATERIALS):
    raise ValueError("Fracture tiles must be sorted for the native binary search")


def add_fractures(archive, pack):
    # Eight-tick bounce, five-tick return at the end of each block's lifetime.
    height = ("(v.ef_bounce ?? 0.08)*math.max(0,1-math.pow(v.particle_age*5-1,2))"
              "+(v.ef_rise ?? 0.08)*math.clamp((v.particle_lifetime-v.particle_age)*4,0,1)")
    settle = "math.clamp((v.particle_lifetime-v.particle_age)*4,0,1)"
    offsets = [f"v.ef_{axis}*{settle}" for axis in "xyz"]
    offsets[1] += "+" + height
    for block, (top, side) in MATERIALS.items():
        for plane, light in (("xz", 1), ("xy", .8), ("yz", .6)):
            texture = top if plane == "xz" else side
            # Preserve the top normal's azimuth as it returns to vertical.
            normal = {"xz": (0, 1, 0), "xy": (0, 0, "(v.ef_nz<0?-1:1)"),
                      "yz": ("(v.ef_nx<0?-1:1)", 0, 0)}[plane]
            direction = [f"math.lerp({base},v.ef_n{axis},math.max(0.001,{settle}))"
                         for axis, base in zip("xyz", normal)]
            name = f"fracture_{block}_{plane}"
            components = {
                "emitter_rate_instant": {"num_particles": 1},
                "emitter_lifetime_once": {"active_time": .05},
                "emitter_shape_point": {},
                "emitter_local_space": {"position": True},
                "particle_lifetime_expression": {"max_lifetime": "v.ef_life ?? 1.5"},
                "particle_motion_parametric": {"relative_position": offsets, "rotation": "v.ef_roll"},
                "particle_appearance_billboard": {"size": ["0.5*v.ef_w", "0.5*v.ef_h"],
                    "facing_camera_mode": "direction_z",
                    "direction": {"mode": "custom", "custom_direction": direction},
                    "uv": {"texture_width": 16, "texture_height": 16, "uv": ["16*v.ef_u", "16*v.ef_v"],
                           "uv_size": ["16*v.ef_w", "16*v.ef_h"]}},
                "particle_appearance_tinting": {"color": [light, light, light, 1]},
                "particle_appearance_lighting": {}
            }
            effect = {"format_version": "1.10.0", "particle_effect": {
                "description": {"identifier": "epicfight:"+name, "basic_render_parameters": {
                    "material": "particles_alpha", "texture": "textures/blocks/"+texture}},
                "components": {"minecraft:"+k: v for k, v in components.items()}}}
            archive.writestr(pack+"particles/"+name+".particle.json", json.dumps(effect))
