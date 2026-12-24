"""Terrain faces for client-side slam impacts."""
import json

MATERIALS = "stone dirt coarse_dirt grass_block cobblestone stone_bricks smooth_stone andesite granite diorite sand red_sand gravel bedrock sandstone obsidian netherrack end_stone snow iron_block gold_block diamond_block bricks oak_planks spruce_planks birch_planks jungle_planks acacia_planks dark_oak_planks deepslate cobbled_deepslate".split()
TILES = dict(stone_bricks="stonebrick", smooth_stone="stone_slab_top",
             granite="stone_granite", diorite="stone_diorite", andesite="stone_andesite",
             bricks="brick", sandstone="sandstone_normal", deepslate="deepslate/deepslate",
             cobbled_deepslate="deepslate/cobbled_deepslate")


def add_fractures(archive, pack):
    # Eight-tick bounce, five-tick return at the end of each block's lifetime.
    height = ("(v.ef_bounce ?? 0.08)*math.max(0,1-math.pow(v.particle_age*5-1,2))"
              "+(v.ef_rise ?? 0.08)*math.clamp((v.particle_lifetime-v.particle_age)*4,0,1)")
    for block in MATERIALS:
        for plane, light in (("xz", 1), ("xy", .8), ("yz", .6)):
            texture = TILES.get(block, block)
            if block == "grass_block":
                texture = "grass_carried" if plane == "xz" else "dirt"
            if block.endswith("_planks"):
                texture = "planks_"+block[:-7].replace("dark_oak","big_oak")
            name = f"fracture_{block}_{plane}"
            components = {
                "emitter_rate_instant": {"num_particles": 1},
                "emitter_lifetime_once": {"active_time": .05},
                "emitter_shape_point": {},
                "emitter_local_space": {"position": True},
                "particle_lifetime_expression": {"max_lifetime": "v.ef_life ?? 1.5"},
                "particle_motion_parametric": {"relative_position": [0, height, 0]},
                "particle_appearance_billboard": {"size": [.498, .498],
                    "facing_camera_mode": "emitter_transform_"+plane,
                    "uv": {"texture_width": 16, "texture_height": 16, "uv": [0, 0], "uv_size": [16, 16]}},
                "particle_appearance_tinting": {"color": [light, light, light, 1]},
                "particle_appearance_lighting": {}
            }
            effect = {"format_version": "1.10.0", "particle_effect": {
                "description": {"identifier": "epicfight:"+name, "basic_render_parameters": {
                    "material": "particles_alpha", "texture": "textures/blocks/"+texture}},
                "components": {"minecraft:"+k: v for k, v in components.items()}}}
            archive.writestr(pack+"particles/"+name+".particle.json", json.dumps(effect))
