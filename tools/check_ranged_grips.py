"""Check ranged wrist contact with a local Java 1.21.1 client's opaque pixels."""
import argparse
import json
from zipfile import ZipFile

from check_player_gaits import bounds, touches
from pose_math import transform
from weapon_pack import silhouette


def camera_clips(archive):
    data = archive.read("mods/EpicFightLeviLamina/resources/ranged.txt")
    rows = iter(data.decode("ascii").splitlines())
    if next(rows) != "EF_RANGED_1":
        raise ValueError("Unknown camera data")
    for header in rows:
        name, _, count = header.split()
        frames = range(int(count))
        tracks = {}
        for _ in range(10):
            joint = next(rows)
            keys = [list(map(float, next(rows).split())) for _ in frames]
            tracks[joint] = {"position": {k: keys[k][:3] for k in frames},
                             "rotation": {k: keys[k][3:6] for k in frames}}
        yield name, frames, tracks


def check(pack, client):
    models = json.loads(pack.read("resource_packs/EpicFight/models/entity/epicfight.player.geo.json"))
    stages = tuple("pulling_"+str(i) for i in range(3))
    textures = {"efbow": ["bow", *("bow_"+s for s in stages)],
                "efcrossbow": ["crossbow_"+s for s in ("standby", *stages, "arrow", "firework")]}
    # Test every sprite against every key, including early release and quick charge.
    masks = {name: silhouette(client.read("assets/minecraft/textures/item/"+name+".png"), 16)
             for names in textures.values() for name in names}
    clips = list(camera_clips(pack))
    if len(clips) != 6 or len(models["minecraft:geometry"]) != 2:
        raise ValueError("Missing camera clips or player widths")
    for shape in models["minecraft:geometry"]:
        rig = {b["name"].lower(): b for b in shape["bones"]}
        palm = rig["leftforearm"]["cubes"][0]
        checked = 0
        for name, frames, tracks in clips:
            bone = "efcrossbow" if "crossbow" in name else "efbow"
            cubes = rig[bone]["cubes"]
            # Player UVs use 64 units for a 16-pixel texture.
            pixels = {tuple(x/4 for x in c["uv"]["north"]["uv"]): bounds(c) for c in cubes}
            for texture in textures[bone]:
                solid = [pixels[uv] for uv in masks[texture]]
                for frame in frames:
                    chain = transform(rig, tracks, bone, frame, True, stop="leftforearm")
                    if not touches(chain, solid, palm):
                        raise ValueError((shape["description"]["identifier"], name, texture, frame))
                    checked += 1
        print(shape["description"]["identifier"], checked, "ranged grip samples")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("package")
    parser.add_argument("java_client")
    args = parser.parse_args()
    with ZipFile(args.package) as pack, ZipFile(args.java_client) as client:
        check(pack, client)
