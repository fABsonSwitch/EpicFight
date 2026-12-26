"""Exact SkillEditScreen and SkillBookScreen assets from the pinned client."""
from pathlib import PurePosixPath
import json
import re


def camera_atlas(source):
    """Quarter turns around (8,8), with the unscaled zoom track at the right."""
    from weapon_pack import png_chunks
    import struct
    import zlib

    def pixels(name, w, h):
        chunks = png_chunks(source.read("assets/epicfight/textures/gui/sprites/widget/"+name+".png"))
        if chunks[b"IHDR"] != struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0):
            raise ValueError("Unexpected TPS sprite format")
        data = zlib.decompress(chunks[b"IDAT"])
        prev = bytearray(w*4)
        for at in range(0, len(data), w*4+1):
            kind = data[at]
            row = bytearray(data[at+1:at+1+w*4])
            for i in range(w*4):
                a, b, c = row[i-4] if i>=4 else 0, prev[i], prev[i-4] if i>=4 else 0
                p = a+b-c
                predictor = (0, a, b, (a+b)//2, min((a,b,c), key=lambda v: abs(v-p)))[kind]
                row[i] = (row[i]+predictor) & 255
            yield [row[x:x+4] for x in range(0,w*4,4)]
            prev = row

    atlas = [bytearray(256) for _ in range(64)]
    for column, suffix in enumerate(("", "_highlighted", "_disabled")):
        icon = list(pixels("direction_button"+suffix,16,16))
        for turn in range(4):
            for y,row in enumerate(icon):
                atlas[turn*16+y][column*64:column*64+64] = b"".join(row)
            icon = list(zip(*icon[::-1]))
    for y,row in enumerate(pixels("zoom_scroll",12,52)):
        atlas[y][192:240] = b"".join(row)
    # TPSSettingScreen fills a vertical gradient from AF222222 to 8F222222.
    for y,row in enumerate(atlas):
        row[240:] = bytes((34,34,34,175-round(32*y/63)))*4

    def chunk(tag, body):
        return struct.pack(">I",len(body))+tag+body+struct.pack(">I",zlib.crc32(tag+body))
    data = zlib.compress(b"".join(b"\0"+row for row in atlas))
    return (b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">IIBBBBB",64,64,8,6,0,0,0))
            +chunk(b"IDAT",data)+chunk(b"IEND",b""))


def editor_assets(source):
    root = "assets/epicfight/textures/gui/"
    base = "textures/epicfight/editor/"
    files = ["screen/skill_edit.png", "screen/skillbook.png", "empty.png"]
    groups = {"dodge", "guard", "identity", "mover", "passive"}
    for key in source.namelist():
        if key.startswith(root+"skills/") and key.endswith(".png") and PurePosixPath(key).parent.name in groups:
            files.append(key[len(root):])
    result = {base+PurePosixPath(key).name: source.read(root+key) for key in files}
    if len(result) != 26 or len(result) != len(files):
        raise ValueError("Expected the two screens, empty slot and 23 distinct learnable skills")
    result[base+"tps.png"] = camera_atlas(source)
    return result


def skill_pages(source):
    """Resolve the screen tooltip arguments from the same data as the icons."""
    lang = json.loads(source.read("assets/epicfight/lang/en_us.json"))
    lines = []
    for key in sorted(editor_assets(source)):
        name = PurePosixPath(key).stem
        if name in {"empty", "skillbook", "skill_edit", "tps"}:
            continue
        params = json.loads(source.read(f"data/epicfight/skill_parameters/{name}.json"))
        desc = lang[f"skill.epicfight.{name}.tooltip"]
        args = []
        if name == "swordmaster":
            args = [params["speed_bonus"]]
        elif name == "berserker":
            args = [params["speed_bonus"], params["damage_bonus"]]
        elif name == "stamina_pillager":
            args = [params["regen_rate"]]
        elif name == "impact_guard":
            args = [f'{100 * params["damage_reducer"]:.1f}']
        elif name == "phantom_ascent":
            args = [params["extra_jumps"]]
        elif name == "bonebreaker":
            args = [100 * params["damage_bonus"], params["max_damage_bonus_stacks"]]
        elif name == "vengeance":
            args = [100 * params["damage_bonus"]]*2 + [params["max_duration"] // 20]
        elif name == "adaptive_skin":
            args = [100 * params["damage_resistance"], params["max_resistance_stack"],
                    "- Melee\n- Projectile\n- Fire\n- Magic\n- Explosion"]
        elif name == "endurance":
            args = [params["max_duration"] // 20]
        values = iter(f"{v:g}" if isinstance(v, (float, int)) else v for v in args)
        desc = re.sub(r"%[ds]", lambda _: next(values), desc).replace("%%", "%")
        # Keep explicit paragraph breaks inside a single TSV field.
        desc = r"\n".join(" ".join(line.split()) for line in re.sub(r"§.", "", desc).splitlines())
        stats = []
        if name in {"roll", "step", "demolition_leap"}:
            stats.append(f"Stamina  {params['consumption']:g}")
        # 21.17.3.1 only shows modifiers successfully decoded by the
        # current attribute codec. Several data files still use legacy UUIDs.
        order = ["max_health", "stamina_regen", "stamina", "attack_damage", "attack_speed"]
        def rank(mod):
            return order.index(mod["attribute"].split(":")[-1].split(".")[-1])
        for mod in sorted(params.get("attribute_modifiers", []), key=rank):
            if not mod.get("id") or mod["operation"] not in {"add_value", "add_multiplied_total", "add_multiplied_base"}:
                continue
            stat = mod["attribute"].split(":")[-1].split(".")[-1].replace("_", " ").title()
            amount = mod["amount"]
            ratio = "multipl" in mod["operation"]
            stats.append(f"{stat}  {amount*100:+g}%" if ratio else f"{stat}  {amount:+g}")
        lines.append("\t".join([name, desc, *stats]))
    return "\n".join(lines)+"\n"
