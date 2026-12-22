"""Match Java weapon switches to reference clips. Only a preset change is logged."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import zipfile

from inventory import HASHES

# Forge WeaponCapabilityPresets, NeoForge EpicFightItemCapabilityPresets and
# EpicFightMovesets. An equipment event cannot distinguish the two hands.
PRESETS = {
    "sword": ("sweeping_edge", "dancing_edge"),
    "axe": ("the_guillotine",),
    "spear": ("grasping_spire", "heartpiercer"),
    "tachi": ("rushing_tempo",),
    "longsword": ("liechtenauer", "sharp_stab"),
    "dagger": ("eviscerate", "blade_rush"),
    "fist": ("relentless_combo",),
    "greatsword": ("steel_whirlwind",),
    "uchigatana": ("battojutsu",),
    "trident": ("tsunami", "wrathful_lighting", "everlasting_allegiance"),
}
NEO = dict(PRESETS, pickaxe=PRESETS["axe"], shovel=PRESETS["axe"], hoe=PRESETS["sword"][:1],
           bokken=PRESETS["sword"] + ("rushing_tempo",), trident=PRESETS["trident"] + ("grasping_spire",))

# Resource names can differ from registry names. Branches are alternatives.
CLIPS = {
    "grasping_spire": ("combat/spear_dash", "skill/grasping_spire_second"),
    "rushing_tempo": tuple(f"skill/rushing_tempo{i}" for i in (1, 2, 3)),
    "liechtenauer": ("living/liechtenauer_ready", "living/hold_liechtenauer", "living/walk_liechtenauer",
                      *(f"combat/longsword_liechtenauer_auto{i}" for i in (1, 2, 3))),
    "eviscerate": ("skill/eviscerate_first", "skill/eviscerate_second"),
    "blade_rush": ("skill/blade_rush_try", "skill/blade_rush_failed", "skill/blade_rush_execute",
                   "interact/blade_rush_hit", *(f"skill/blade_rush_combo{i}" for i in (1, 2, 3))),
    "steel_whirlwind": ("skill/steel_whirlwind_charging", "skill/steel_whirlwind"),
    "battojutsu": ("skill/battojutsu", "skill/battojutsu_dash"),
    "tsunami": ("skill/tsunami", "skill/tsunami_reinforced"),
    "everlasting_allegiance": ("skill/everlasting_allegiance_call", "skill/everlasting_allegiance_catch"),
}
EVENT = re.compile(r"^\[[^]]*?(\d\d:\d\d:\d\d\.\d{3})\] \[Server thread/DEBUG\] "
                   r"\[epicfight/[^]]*\]: Capability Item Preset: (?:epicfight:([a-z0-9_]+)|null)\s*$")


def switches(lines, presets):
    for line in lines:
        if match := EVENT.match(line):
            time, preset = match.groups()
            yield time, preset or "none", presets.get(preset, ())


def catalog(jar):
    digest = hashlib.sha256(jar.read_bytes()).hexdigest()
    if digest not in HASHES:
        raise ValueError("Use a pinned Epic Fight JAR from the reference inventory")
    presets = NEO if digest == HASHES[1] else PRESETS
    rows = {}
    with zipfile.ZipFile(jar) as source:
        labels = json.loads(source.read("assets/epicfight/lang/en_us.json"))
        prefix = "assets/epicfight/textures/gui/skills/weapon_innate/"
        icons = {Path(s).stem for s in source.namelist() if s.startswith(prefix) and s.endswith(".png")}
        if icons != {name for values in presets.values() for name in values}:
            raise ValueError("Weapon innate skill list differs from the reference")
        for name in sorted(icons):
            params = json.loads(source.read(f"data/epicfight/skill_parameters/{name}.json"))
            clips = CLIPS.get(name, ("skill/"+name,))
            for clip in clips:
                path = f"assets/epicfight/animmodels/animations/biped/{clip}.json"
                if not json.loads(source.read(path))["animation"]:
                    raise ValueError(path)
            rows[name] = (labels["skill.epicfight."+name], params, clips)
    return presets, rows


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("jar", type=Path)
    parser.add_argument("debug_log", type=Path, nargs="?")
    args = parser.parse_args()
    presets, rows = catalog(args.jar)
    if args.debug_log:
        print("Local time\tPreset\tPossible skills (activation unconfirmed)")
        with args.debug_log.open(encoding="utf-8", errors="replace") as file:
            for stamp, preset, names in switches(file, presets):
                print(stamp, preset, ", ".join(rows[n][0] for n in names) or "-", sep="\t")
    print("Skill\tConsumption\tRelated biped clips")
    for title, params, clips in rows.values():
        print(title, params["consumption"], ", ".join(clips), sep="\t")


if __name__ == "__main__":
    main()
