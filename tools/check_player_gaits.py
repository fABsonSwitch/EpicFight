"""Check both branches of the jointed player pack at every exported gait key."""
import json
import math
import sys
import zipfile


def vector(values, first):
    def number(value):
        if isinstance(value, str):
            value = value.rsplit("?", 1)[1].split(":")[0 if first else 1]
        result = float(value)
        if not math.isfinite(result):
            raise ValueError(value)
        return result
    return tuple(map(number, values))


def move(point, delta, sign=1):
    return [x + sign*y for x, y in zip(point, delta, strict=True)]


def channel(values, time, first):
    return vector(values[time] if isinstance(values, dict) else values, first)


def transform(rig, tracks, bone, time, first, stop="root"):
    chain = []
    while bone != stop:
        part = rig[bone]
        track = tracks.get(bone, {})
        shift = channel(track.get("position", [0]*3), time, first)
        x, y, z = channel(track.get("rotation", part.get("rotation", [0]*3)), time, first)
        chain.append((part["pivot"], shift, (-x, y, -z)))
        bone = part["parent"].lower()
    return chain


def apply(point, chain, inverse=False):
    for pivot, shift, angles in reversed(chain) if inverse else chain:
        if inverse:
            point = move(point, shift, -1)
        point = move(point, pivot, -1)
        for i in (2, 1, 0) if inverse else (0, 1, 2):
            angle = math.radians(angles[i]) * (-1 if inverse else 1)
            c, s = math.cos(angle), math.sin(angle)
            u, v = (i+1) % 3, (i+2) % 3
            point[u], point[v] = point[u]*c-point[v]*s, point[u]*s+point[v]*c
        point = move(point, pivot)
        if not inverse:
            point = move(point, shift)
    return point


def distance(point, cube):
    relative = move(point, cube["origin"], -1)
    return math.hypot(*(max(-x, x-size, 0) for x, size in zip(relative, cube["size"])))


def check_gloves(animations, rig):
    # With no relative channel, containment in forearm space holds for
    # every elbow angle and does not depend on the held-item transform.
    for side, name in (("right", "efblade_glove"), ("left", "efoff_glove")):
        parent = side+"forearm"
        sleeve = side+"lowersleeve"
        if any(rig[n]["parent"].lower() != parent for n in (name, sleeve)):
            raise ValueError(f"{side} glove or sleeve detached from the forearm")
        if any(b.lower() in (name, sleeve) for a in animations.values() for b in a["bones"]):
            raise ValueError(f"{side} glove or sleeve moves independently")
        glove, = rig[name]["cubes"]
        chain = transform(rig, {}, name, None, True, stop=parent)
        # Check the whole cross-section at the fingertips and at the
        # middle of the fist, with the outer skin layer enabled.
        for part in (parent, sleeve):
            cube = rig[part]["cubes"][0]
            pad = cube.get("inflate", 0)
            w, _, d = cube["size"]
            for x in (-pad, w+pad):
                for y in (-pad, 2):
                    for z in (-pad, d+pad):
                        point = move(cube["origin"], (x, y, z))
                        if distance(apply(point, chain, inverse=True), glove) > 1.e-6:
                            raise ValueError(f"{part} protrudes from glove")


def check(animations, rig, first):
    steps = contacts = 0
    clearance = math.inf
    for name, animation in animations.items():
        tracks = animation["bones"]
        gait = name.endswith(("walk", "run")) or name.startswith(("living.walk_", "living.run_"))
        tachi = name.startswith(("combat.tachi_", "skill.rushing_tempo")) or name in (
            "living.hold_tachi", "layer.tachi.walk", "layer.tachi.run")
        if not tachi and not (gait and animation.get("loop") is True):
            continue
        times = tracks["rightleg"]["rotation"]
        if gait:
            steps += 1
            for leg in ("leftleg", "rightleg"):
                angles = [vector(tracks[leg]["rotation"][t], first)[0] for t in times]
                if max(angles)-min(angles) < 20:
                    raise ValueError((name, leg, "no stride"))
        for time in times:
            for side in ("right", "left"):
                transform(rig, tracks, side+"item", time, first)
            if name == "living.run_greatsword":
                blade = "efblade_greatsword"
                chain = transform(rig, tracks, blade, time, first)
                eye = apply([0, 26.72, 0], chain, inverse=True)
                clearance = min(clearance, *(distance(eye, c) for c in rig[blade]["cubes"]))
            if tachi:
                blade = "efblade_tachi"
                chain = transform(rig, tracks, blade, time, first, stop="rightforearm")
                palm = rig["rightforearm"]["cubes"][0]
                # The tachi's handle is the diagonal through its pivot.
                grip = rig[blade]["pivot"]
                samples = [move(grip, [i/2, i/2, 0]) for i in range(-5, 6)]
                hits = sum(distance(apply(p, chain), palm) == 0 for p in samples)
                if not hits:
                    raise ValueError((name, time, "handle outside palm"))
                contacts += 1
    print("First" if first else "Third", "person:", steps, "gaits,", contacts,
          "tachi keys, minimum eye to greatsword surface", round(clearance, 3), "pixels")
    if steps < 28 or not contacts or not math.isfinite(clearance) or (first and clearance < 2):
        raise ValueError("Incomplete gait set or unsafe sprint pose")


def main(path):
    base = "resource_packs/EpicFight/"
    with zipfile.ZipFile(path) as archive:
        animations = json.loads(archive.read(base+"animations/epicfight.animation.json"))["animations"]
        model = json.loads(archive.read(base+"models/entity/epicfight.player.geo.json"))
        bounds = archive.read("mods/EpicFightLeviLamina/resources/jointed.flag").decode().splitlines()
    rig = {b["name"].lower(): b for b in model["minecraft:geometry"][0]["bones"]}
    if bounds[0] != "EF_BODY_1" or len({row.split()[0] for row in bounds[1:]}) != 11:
        raise ValueError("Missing trail surfaces")
    for line in bounds[1:]:
        name, *values = line.split()
        part = rig[name]
        cube = part["cubes"][0]
        x, y, z = move(cube["origin"], part["pivot"], -1)
        w, h, d = cube["size"]
        if list(map(float, values)) != [x, -y-h, z, x+w, -y, z+d]:
            raise ValueError(f"Trail surface disagrees with {name}")
    clips = {k.removeprefix("animation.epicfight."): a for k, a in animations.items()}
    check_gloves(clips, rig)
    for first in (False, True):
        check(clips, rig, first)


if __name__ == "__main__":
    main(sys.argv[1])
