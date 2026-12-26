"""Check ranged wrist contact with a local Java 1.21.1 client's opaque pixels."""
import argparse
import json
from math import dist, hypot, isclose
from zipfile import ZipFile

from check_player_gaits import bounds, touches
from pose_math import move, transform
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


def check_string(rig, tracks, pixels, masks, length):
    # These are the nock pixels in the three 1.21.1 pulling sprites.
    nocks = [(10, 9), (11, 10), (12, 11)]
    for stage, uv in enumerate(nocks):
        if uv not in masks[f"bow_pulling_{stage}"]:
            raise ValueError(("Missing nock", stage, uv))
    hand = rig["rightforearm"]["cubes"][0]
    checked = 0
    for rate in (20, 60, 120):
        clock = 0
        for index in range(1, 2*rate+1):
            # Same slowdown as AimAnimation while the player is using a bow.
            clock += (1-clock/length)/rate
            key = clock*60
            time = (int(key), int(key)+1, key-int(key))
            tick = index*20/rate
            stage = 0 if tick < 13 else 1 if tick < 18 else 2
            bow = transform(rig, tracks, "efbow", time, True)
            arm = transform(rig, tracks, "rightforearm", time, True)
            if not touches(bow, [pixels[nocks[stage]]], hand, arm):
                raise ValueError(("Bowstring separated", rate, tick, stage))
            checked += 1
    return checked


def check_mob_bow(pack):
    rows = pack.read("mods/EpicFightLeviLamina/resources/equipment.efob").decode().splitlines()
    row, = (line.split() for line in rows if line.startswith("minecraft:bow "))
    if row[1:3] != ["rightitem", "bow_standby"] or len(row) != 15:
        raise ValueError(("Unexpected skeleton bow socket", row))
    values = list(map(float, row[3:]))
    origin, u, v, edge = (values[i:i+3] for i in range(0, 12, 3))
    centre = [p + (a+b+c)/2 for p, a, b, c in zip(origin, u, v, edge)]
    if dist(centre, (2, .67, -1)) > 1e-5 or edge != [1, 0, 0]:
        raise ValueError(("Skeleton bow offset", centre, edge))
    # The two diagonals cross the wrist along +Z and +Y, respectively.
    for diagonal, axis in (([a+b for a, b in zip(u, v)], 2), ([b-a for a, b in zip(u, v)], 1)):
        if not isclose(diagonal[axis], hypot(16, 16), abs_tol=1e-5) or any(
                abs(x) > 1e-5 for i, x in enumerate(diagonal) if i != axis):
            raise ValueError(("Skeleton bow scale or orientation", diagonal))


def check(pack, client):
    check_mob_bow(pack)
    models = json.loads(pack.read("resource_packs/EpicFight/models/entity/epicfight.player.geo.json"))
    attachments = json.loads(pack.read("resource_packs/EpicFight/models/entity/epicfight.ranged.geo.json"))
    stages = tuple("pulling_"+str(i) for i in range(3))
    textures = {"efbow": ["bow", *("bow_"+s for s in stages)],
                "efcrossbow": ["crossbow_"+s for s in ("standby", *stages, "arrow", "firework")]}
    # Test every sprite against every key, including early release and quick charge.
    masks = {name: silhouette(client.read("assets/minecraft/textures/item/"+name+".png"), 16)
             for names in textures.values() for name in names}
    data = json.loads(pack.read("resource_packs/EpicFight/animations/epicfight.animation.json"))
    length = data["animations"]["animation.epicfight.combat.bow_aim_mid"]["animation_length"]
    clips = list(camera_clips(pack))
    prefixes = ("combat.bow_", "combat.crossbow_", "living.hold_crossbow")
    world = [(name, list(clip["bones"]["leftitem"]["rotation"]), clip["bones"])
             for key, clip in data["animations"].items()
             if (name := key.removeprefix("animation.epicfight.")).startswith(prefixes)]
    if len(world) != 18:
        raise ValueError(("Unexpected world ranged clips", len(world)))
    if len(clips) != 6 or len(models["minecraft:geometry"]) != 2:
        raise ValueError("Missing camera clips or player widths")
    for shape in models["minecraft:geometry"]:
        rig = {b["name"].lower(): b for b in shape["bones"]}
        # Both camera passes must describe the same solid in wrist space.
        for model in attachments["minecraft:geometry"]:
            socket, grip = model["bones"]
            kind = model["description"]["identifier"].split(".")[-1]
            held = rig["ef"+kind]
            delta = move(rig["leftitem"]["pivot"], socket["pivot"], -1)
            if (socket["binding"] != "'leftitem'" or held["parent"] != "leftItem"
                    or grip["rotation"] != held["rotation"] or move(grip["pivot"], delta) != held["pivot"]):
                raise ValueError(("Inconsistent wrist transform", kind))
            for outer, inner in zip(grip["cubes"], held["cubes"], strict=True):
                if move(outer["origin"], delta) != inner["origin"] or outer["size"] != inner["size"]:
                    raise ValueError(("Inconsistent pixel geometry", kind))
                for face, uv in outer["uv"].items():
                    if any([4*x for x in values] != inner["uv"][face][k] for k, values in uv.items()):
                        raise ValueError(("Inconsistent pixel coordinates", kind))
        palm = rig["leftforearm"]["cubes"][0]
        checked = 0
        for name, frames, tracks in clips+world:
            first = not name.startswith(prefixes)
            bone = "efcrossbow" if "crossbow" in name else "efbow"
            cubes = rig[bone]["cubes"]
            # Player UVs use 64 units for a 16-pixel texture.
            pixels = {tuple(x/4 for x in c["uv"]["north"]["uv"]): bounds(c) for c in cubes}
            if name == "bow_aim":
                print(check_string(rig, tracks, pixels, masks, length), "bowstring samples")
            for texture in textures[bone]:
                solid = [pixels[uv] for uv in masks[texture]]
                for frame in frames:
                    chain = transform(rig, tracks, bone, frame, first, stop="leftforearm")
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
