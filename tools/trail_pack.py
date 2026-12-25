"""Read the two pinned Epic Fight trail registries without redistributing a JAR."""
import json
import zipfile

TEXTURES = ("swing_trail", "katana_trail", "swordmaster_trail")


def trail_data(art):
    items, windows = [], []

    def fields(record):
        path = record.get("texture_path")
        texture = -1 if not path else TEXTURES.index(path.split("/")[-1].removesuffix(".png"))
        color = record.get("color", [-1]*3)
        return (texture, record.get("lifetime", 0), record.get("interpolations", 0),
                *color, int("begin_pos" in record), *record.get("begin_pos", [0]*3),
                *record.get("end_pos", [0]*3))

    prefix = "assets/epicfight/animmodels/animations/"
    for path in sorted(art.namelist()):
        if not path.endswith(".json"):
            continue
        if "/item_skins/" in path:
            skin = json.loads(art.read(path)).get("trail")
            if skin:
                key = path.split("/")[1] + ":" + path.split("/")[-1][:-5]
                items.append((key, *fields(skin)))
        if path.startswith((prefix+"biped/", prefix+"wither_skeleton/")) and "/data/" in path:
            key = path[len(prefix):-5].replace("/data/", "/")
            for entry in json.loads(art.read(path)).get("trail_effects", []):
                if (entry["joint"] == "Tool_L") != (entry["item_skin_hand"] == "off_hand"):
                    raise ValueError("Check trail hand on "+key)
                windows.append((key, entry["joint"], entry["start_time"], entry["end_time"],
                                entry.get("fade_time", -1), *fields(entry)))
    if len(items) != 44 or len(windows) != 89:
        raise ValueError("Unexpected trail registry")
    return "".join(" ".join(map(str, row))+"\n" for row in [(len(items), len(windows)), *items, *windows])


def add_trails(jar, archive, prefix, pack):
    with zipfile.ZipFile(jar) as art:
        archive.writestr(prefix+"resources/trails.txt", trail_data(art))
        for name in TEXTURES:
            image = art.read("assets/epicfight/textures/particle/"+name+".png")
            archive.writestr(pack+"textures/epicfight/"+name+".png", image)
