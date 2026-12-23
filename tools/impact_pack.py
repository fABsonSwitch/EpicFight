"""Compile the supplied melee sprites into Bedrock particle effects."""
import json
import struct
import zipfile
import zlib

from weapon_pack import png_chunks


def rgba_rows(image):
    """Expand the three 8-bit encodings in the two pinned hit sprite sets."""
    chunks = png_chunks(image)
    header = chunks[b"IHDR"]
    if header[:9] != struct.pack(">IIB", 256, 256, 8) or header[10:] != bytes(3):
        raise ValueError("Unexpected impact sprite header")
    kind = header[9]
    stride = 256 * {3: 1, 4: 2, 6: 4}[kind]
    rows = zlib.decompress(chunks[b"IDAT"])
    if len(rows) != 256 * (stride + 1):
        raise ValueError("Truncated impact sprite")
    if kind == 3:
        rgb = chunks[b"PLTE"]
        alpha = chunks.get(b"tRNS", b"").ljust(256, b"\xff")
        palette = [rgb[3*i:3*i+3]+alpha[i:i+1] for i in range(len(rgb)//3)]
    for i in range(0, len(rows), stride+1):
        row = bytearray(rows[i+1:i+1+stride])
        if rows[i] == 1:
            step = stride // 256
            for j in range(step, stride):
                row[j] = (row[j]+row[j-step]) & 255
        elif rows[i]:
            raise ValueError("Unexpected impact sprite filter")
        if kind == 3:
            yield b"".join(palette[index] for index in row)
        elif kind == 4:
            yield bytes(channel for gray, a in zip(row[::2], row[1::2]) for channel in (gray,gray,gray,a))
        else:
            yield bytes(row)


def sheet(frames):
    def chunk(name, payload):
        return (struct.pack(">I", len(payload))+name+payload+
                struct.pack(">I", zlib.crc32(name+payload)))
    # Round the sheet height up to a power of two without rescaling the art.
    rows = [b"\0"+row for frame in frames for row in rgba_rows(frame)]
    rows.extend([bytes(1025)]*(1024-len(rows)))
    header = struct.pack(">IIBBBBB", 256, 1024, 8, 6, 0, 0, 0)
    return (b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR", header)
            +chunk(b"IDAT", zlib.compress(b"".join(rows)))+chunk(b"IEND", b""))


def effect(name, texture, count, duration, size, uv, **extra):
    parts = {
        "emitter_rate_instant": {"num_particles": count},
        "emitter_lifetime_once": {"active_time": .05},
        "emitter_shape_point": {},
        "particle_lifetime_expression": {"max_lifetime": duration},
        "particle_initial_speed": 0,
        "particle_appearance_billboard": {"size": [size, size], "facing_camera_mode": "rotate_xyz", "uv": uv},
        **extra,
    }
    return {"format_version": "1.10.0", "particle_effect": {
        "description": {"identifier": "epicfight:hit_"+name, "basic_render_parameters": {
            "material": "particles_blend", "texture": "textures/particle/epicfight_"+texture}},
        "components": {"minecraft:"+key: value for key, value in parts.items()}}}


def flash(blade):
    # HitParticle checks age++ >= lifetime. MutableSpriteSet selects
    # floor(age*(frames-1)/lifetime), so the first cut frame lasts two ticks.
    name, frames, ticks = ("cut", 4, 4) if blade else ("blunt", 3, 2)
    age = f"math.min({ticks},math.floor(v.particle_age*20))"
    uv = {"texture_width": 256, "texture_height": 1024,
          "uv": [0, f"256*math.floor({age}*{frames-1}/{ticks})"], "uv_size": [256, 256]}
    return effect(name, name, 1, (ticks+1)/20, 1, uv,
                  particle_initial_spin={"rotation": "v.particle_random_1*90" if blade else 0})


def dust():
    # Expansive dust decelerates by 0.48 after the standard 0.98 drag.
    # Sum successive per-tick displacements instead of applying gravity.
    travel = "((1-math.pow(0.4704,v.particle_age*20))/0.5296)"
    delta = ["(2*v.particle_random_1-1)", "(0.5*v.particle_random_2)", "(2*v.particle_random_3-1)"]
    return effect("dust", "dust", 7, "(3+math.floor(math.random(0,5.9999)))/20",
                  "0.02+0.02*v.particle_random_4",
                  {"texture_width": 64, "texture_height": 64, "uv": [0,0], "uv_size": [64,64]},
                  emitter_local_space={"position": True},
                  particle_initial_spin={"rotation": "math.random(0,360)"},
                  particle_motion_parametric={"relative_position": [d+"*"+travel for d in delta]})


def droplets(finisher):
    # The Bedrock pack uses a small dust sprite in place of Java's vanilla
    # drip_hang. Preserve the shared random factor for gravity, life and lift.
    k = "(v.particle_random_3+0.2)"
    xs = "(v.ef_burst_x ?? 0)*v.particle_random_1" if finisher else "8*v.particle_random_1-4"
    zs = "(v.ef_burst_z ?? 0)*v.particle_random_2" if finisher else "8*v.particle_random_2-4"
    data = effect("eviscerate" if finisher else "drops", "dust", 50 if finisher else 6,
                  f"(11+math.floor(10*{k}))/20", "0.02+0.02*v.particle_random_4",
                  {"texture_width": 64, "texture_height": 64, "uv": [0,0], "uv_size": [64,64]},
                  particle_initial_speed=[xs, f"(0.9-{k})*8", zs],
                  particle_motion_dynamic={"linear_acceleration": [0, "-64*"+k, 0], "linear_drag_coefficient": .4},
                  particle_motion_collision={"enabled": True, "collision_radius": .01},
                  particle_appearance_tinting={"color": [
                      "v.particle_random_4 < 0.6 ? 0.6 : 0.4",
                      "(v.ef_blood ?? 1) ? 0 : 0.4", 0, 1]})
    components = data["particle_effect"]["components"]
    del components["minecraft:emitter_shape_point"]
    components["minecraft:emitter_shape_box"] = {"offset": [0, .85, 0], "half_dimensions": [.1,.25,.1]}
    return data


def add_impacts(jar, archive, prefix):
    with zipfile.ZipFile(jar) as source:
        for name, event, count in (("cut", "cut", 4), ("blunt", "hit_blunt", 3)):
            paths = json.loads(source.read("assets/epicfight/particles/"+event+".json"))["textures"]
            if len(paths) != count or not all(p.startswith("epicfight:") for p in paths):
                raise ValueError("Unexpected Java hit frames")
            frames = [source.read("assets/epicfight/textures/particle/"+p.split(":")[1]+".png") for p in paths]
            archive.writestr(prefix+"textures/particle/epicfight_"+name+".png", sheet(frames))
        archive.writestr(prefix+"textures/particle/epicfight_dust.png",
                         source.read("assets/epicfight/textures/particle/dust1.png"))
    for data in (flash(True), flash(False), dust(), droplets(False), droplets(True)):
        name = data["particle_effect"]["description"]["identifier"].split(":")[1]
        archive.writestr(prefix+"particles/epicfight_"+name+".particle.json", json.dumps(data))
