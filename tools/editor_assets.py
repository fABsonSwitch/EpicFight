"""Exact SkillEditScreen and SkillBookScreen assets from the pinned client."""
from pathlib import PurePosixPath
import json
import re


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
    return result


def skill_pages(source):
    """Resolve the screen tooltip arguments from the same data as the icons."""
    lang = json.loads(source.read("assets/epicfight/lang/en_us.json"))
    lines = []
    for key in sorted(editor_assets(source)):
        name = PurePosixPath(key).stem
        if name in {"empty", "skillbook", "skill_edit"}:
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
            args = [100 * params["damage_reducer"]]
        elif name == "phantom_ascent":
            args = [params["extra_jumps"]]
        elif name == "bonebreaker":
            args = [100 * params["damage_bonus"], params["max_damage_bonus_stacks"]]
        elif name == "vengeance":
            args = [100 * params["damage_bonus"]]*2 + [params["max_duration"] // 20]
        elif name == "adaptive_skin":
            args = [100 * params["damage_resistance"], params["max_resistance_stack"],
                    "Melee, projectile, fire, magic, explosion"]
        elif name == "endurance":
            args = [params["max_duration"] // 20]
        values = iter(f"{v:g}" if isinstance(v, (float, int)) else v for v in args)
        desc = re.sub(r"%[ds]", lambda _: next(values), desc).replace("%%", "%")
        # Keep explicit paragraph breaks inside a single TSV field.
        desc = r"\n".join(" ".join(line.split()) for line in re.sub(r"§.", "", desc).splitlines())
        stats = []
        if name in {"roll", "step", "demolition_leap"}:
            stats.append(f"Stamina  {params['consumption']:g}")
        for mod in params.get("attribute_modifiers", []):
            stat = mod["attribute"].split(":")[-1].split(".")[-1].replace("_", " ").title()
            amount = mod["amount"]
            ratio = "multipl" in mod["operation"]
            stats.append(f"{stat}  {amount*100:+g}%" if ratio else f"{stat}  {amount:+g}")
        lines.append("\t".join([name, desc, *stats]))
    return "\n".join(lines)+"\n"
