"""Jointed humanoid mobs with the vanilla rest shape, pivots and textures.

The Java meshes bend at the elbows, the knees and the middle of the torso.
Each vanilla cube is cut at the matching joint height. The upper half keeps
its vanilla bone name, so stock animations, armor and held items still work.
"""
import math

CHEST = [0, 17.82355, -.01514]
ELBOW = 17.49683, -.01514
KNEE = 6.18274, -.01533
SOCKET = [6, 15, 1]
VILLAGER_HELMET = "geometry.epicfight.villager_helmet"
PIGLIN_HELMET = "geometry.epicfight.piglin_helmet"
# The robe of illagers, witches and zombie villagers hangs from the thighs.
HEM, BELT, OVERLAP = 13.02, 11.24, .55

# Target bone, driven joint, parent joint and the pivot in the geometry below.
JOINTS = [("body", "Chest", "-", [0, 24, 0]),
          ("abdomen", "Torso", "Chest", CHEST),
          ("head", "Head", "Chest", [0, 24, 0])]
for _side, _s, _x in (("right", "R", -1), ("left", "L", 1)):
    JOINTS += [(_side+"arm", "Arm_"+_s, "Chest", [_x*5, 22, 0]),
               (_side+"forearm", "Hand_"+_s, "Arm_"+_s, [_x*6, *ELBOW]),
               (_side+"elbow", "Elbow_"+_s, "Arm_"+_s, [_x*6, *ELBOW]),
               (_side+"item", "Tool_"+_s, "Hand_"+_s, [_x*SOCKET[0], *SOCKET[1:]]),
               (_side+"leg", "Thigh_"+_s, "Chest", [_x*1.9, 12, 0]),
               (_side+"shin", "Leg_"+_s, "Thigh_"+_s, [_x*1.9, *KNEE]),
               (_side+"knee", "Knee_"+_s, "Thigh_"+_s, [_x*1.9, *KNEE])]
# An archer keeps Bedrock's upper body. Its legs hang from an upright trunk.
STRIDE_JOINTS = [(name, joint, "-" if name.endswith("leg") else parent, pivot)
                 for name, joint, parent, pivot in JOINTS if name.endswith(("leg", "shin", "knee"))]


def mirrored(faces):
    faces["west"], faces["east"] = faces["east"], faces["west"]
    for face in faces.values():
        face["uv"][0] += face["uv_size"][0]
        face["uv_size"][0] *= -1


class Layer:
    """One vanilla cube and its box UV, cut into sections by height."""
    def __init__(self, origin, size, uv, inflate=0, mirror=False, half=None, ends=None, seam=None):
        self.origin, self.size, self.uv = origin, size, uv
        self.pad, self.mirror = inflate, mirror
        # Java's villager bodies are thinner than the texture layout suggests.
        self.half = size[2]/2+inflate if half is None else half
        # Clearance below and above the cube, and the texture row of its joints.
        self.ends = (inflate, inflate) if ends is None else ends
        self.seam = seam
        self.top = origin[1]+size[1]
        self.center = [origin[0]+size[0]/2, 0, origin[2]+size[2]/2]

    def section(self, low=None, high=None, *, left=None, right=None, inset=0):
        x, y, z = self.origin
        w, _, d = self.size
        u, v = self.uv
        bottom, top = y if low is None else low, self.top if high is None else high
        x0, x1 = x if left is None else left, x+w if right is None else right
        row, rows, span = v+d+self.top-top, top-bottom, x1-x0
        front, back = u+d+x0-x, u+2*d+w+x+w-x1
        faces = {"north": [front, row, span, rows], "south": [back, row, span, rows],
                 "east": [u, row, d, rows], "west": [u+d+w, row, d, rows],
                 # A cut end shows the row beside it.
                 "up": [front, v, span, d] if high is None else [front, row, span, .5],
                 "down": [front+w, v+d, span, -d] if low is None else [front, row+rows-.5, span, .5]}
        faces = {k: {"uv": f[:2], "uv_size": f[2:]} for k, f in faces.items()}
        if self.mirror:
            mirrored(faces)
        side = self.pad-inset
        # Inflation applies to the outside only. The halves meet at the cut.
        y0, y1 = bottom-(self.ends[0] if low is None else 0), top+(self.ends[1] if high is None else 0)
        xl, xr = x0-(side if left is None else -inset), x1+(side if right is None else -inset)
        half = self.half-inset
        return {"origin": [xl, y0, z+d/2-half], "size": [xr-xl, y1-y0, 2*half], "uv": faces}

    def strip(self, height, start, span):
        row = self.uv[1]+self.size[2]+self.top-height-.02 if self.seam is None else self.seam
        return {"uv": [start, row], "uv_size": [span, .04]}

    def sides(self, height):
        (u, _), (w, _, d) = self.uv, self.size
        s = lambda start, span: self.strip(height, start, span)
        return {"north": s(u+d, w), "south": s(u+2*d+w, w), "east": s(u, d), "west": s(u+d+w, d),
                "up": s(u+d, w), "down": s(u+2*d+w, w)}

    def hinge(self, height, depth):
        """A 16-sided section that fills the outside of the bend."""
        w, _, d = self.size
        radius = self.half-.015
        half = radius*math.sin(math.pi/16), radius*math.cos(math.pi/16)
        for i in range(8):
            edge = w/2+self.pad-.008-.003*i
            faces = self.sides(height)
            if self.mirror:
                mirrored(faces)
            pivot = [self.center[0], height, self.center[2]+depth]
            yield {"origin": [pivot[0]-edge, height-half[0], pivot[2]-half[1]],
                   "size": [2*edge, 2*half[0], 2*half[1]], "uv": faces,
                   "pivot": pivot, "rotation": [i*22.5, 0, 0]}

    def slide(self, height, depth, rear):
        """The insert that Java's Elbow and Knee joints push out of the bend."""
        w, _, d = self.size
        edge, reach = w/2+self.pad-.004, d/2+self.pad-.004
        faces = self.sides(height)
        outer = faces["south" if rear else "north"]
        faces.update({k: {f: list(v) for f, v in outer.items()} for k in ("north", "south", "up", "down")})
        for side in ("east", "west"):
            # Only the half of the side texture that belongs to the insert.
            face = faces[side]
            if (side == "west") == rear:
                face["uv"][0] += d/2
            face["uv_size"][0] = d/2
        if self.mirror:
            mirrored(faces)
        z = self.center[2]+depth
        lip = .025
        return {"origin": [self.center[0]-edge, height-(lip if rear else 0), z-lip if rear else z-reach],
                "size": [2*edge, 3+(2*lip if rear else 0), reach+(lip if rear else 0)], "uv": faces}

    def kneecap(self, height, depth):
        # Spans the moving kneecap and the folded shin. The packager aims it.
        w, _, d = self.size
        edge = w/2+self.pad-.006
        faces = self.sides(height)
        for face in ("south", "up", "down"):
            faces[face] = {f: list(v) for f, v in faces["north"].items()}
        if self.mirror:
            mirrored(faces)
        z = self.center[2]+depth-d/2-self.pad+.006
        return [self.center[0], height, z], {
            "origin": [self.center[0]-edge, height, z], "size": [2*edge, 1, 1], "uv": faces}


def model(identifier, texture, *, trunk, arms, legs, head, robe=None, extra=(), illager=False, bounds=(3, 3.5), only=None,
          layers_of=None):
    bones = []

    def bone(name, parent, pivot, cubes=(), **more):
        bones.append({"name": name, **({"parent": parent} if parent else {}), "pivot": list(pivot),
                      **more, **({"cubes": list(cubes)} if cubes else {})})

    if layers_of is None:
        bone("waist", None, [0, 12, 0])
    upper, lower = [], []
    height, depth = CHEST[1:]
    for layer in trunk:
        upper.append(layer.section(height))
        lower.append(layer.section(None, height, inset=.012))
        lower.extend(layer.hinge(height, depth))
    if robe:
        upper.append(robe.section(height))
        lower.append(robe.section(BELT, height, inset=.012))
        lower.extend(robe.hinge(height, depth))
    bone("body", None if layers_of else "waist", [0, 24, 0], upper)
    if layers_of:
        # Bedrock merges bones by name with the stock model of the same format.
        # Keep its hierarchy and empty the unjointed outer layers.
        bone("waist", "body", [0, 12, 0])
        for name, parent in layers_of.items():
            bones.append({"name": name, "parent": parent, "pivot": [0, 24, 0], "cubes": []})
    bone("abdomen", "body", CHEST, lower)
    for name, parent, pivot, cubes, *more in head:
        bone(name, parent, pivot, cubes, **(more[0] if more else {}))
    for side, sign in (("right", -1), ("left", 1)):
        layers = arms[side]
        y, z = ELBOW
        shoulder, wrist = [], []
        for layer in layers:
            shoulder += [layer.section(y), *layer.hinge(y, z)]
            wrist.append(layer.section(None, y, inset=.012))
        if side in extra:
            wrist.extend(extra[side])
        bone(side+"Arm", "body", [sign*5, 22, 0], shoulder)
        bone(side+"Forearm", side+"Arm", [sign*6, y, z], wrist)
        bone(side+"Elbow", side+"Arm", [sign*6, y, z], [l.slide(y, z, True) for l in layers])
        bone(side+"Item", side+"Forearm", [sign*SOCKET[0], *SOCKET[1:]])
        layers = legs[side]
        y, z = KNEE
        thigh, shin = [], []
        for layer in layers:
            thigh += [layer.section(y), *layer.hinge(y, z)]
            shin.append(layer.section(None, y, inset=.012))
        hip = [sign*1.9, 12, 0]
        owner = "body"
        if illager:
            # Bedrock's own gaits rotate leg0 and leg1.
            owner = "leg0" if side == "right" else "leg1"
            bone(owner, "body", hip)
        bone(side+"Leg", owner, hip, thigh)
        bone(side+"Shin", side+"Leg", [hip[0], y, z], shin)
        bone(side+"Knee", side+"Leg", [hip[0], y, z], [l.slide(y, z, False) for l in layers])
        pivot, cap = layers[0].kneecap(y, z)
        if layers[0].size[2] == 4:
            bone(side+"KneeFront", side+"Knee", pivot, [cap])
        else:
            bone(side+"KneeFrontThin", side+"Knee", pivot, [cap])
            # Armor is full width on thin legs. Its knee follows this bone.
            bone(side+"KneeFront", side+"Knee", [sign*1.9, y, z-1.994])
        if robe:
            cut = {"right": OVERLAP} if side == "right" else {"left": -OVERLAP}
            bone(side+"Skirt", "body", hip, [robe.section(None, HEM, inset=.03 if side == "right" else .045, **cut)])
    if illager:
        bone("arms", "body", [0, 22, 0], [
            {"origin": [-8, 16, -2], "size": [4, 8, 4], "uv": [44, 22]},
            {"origin": [4, 16, -2], "size": [4, 8, 4], "uv": [44, 22]},
            {"origin": [-4, 16, -2], "size": [8, 4, 4], "uv": [40, 38]}])
    if only:
        # An unused bone still orients its children on a wearer without joints.
        for part in bones:
            if not only(part["name"]):
                part.pop("cubes", None)
    for part in bones:
        for cube in part.get("cubes", ()):
            for key in ("origin", "size", "pivot"):
                if key in cube:
                    cube[key] = [round(v, 5) for v in cube[key]]
            if isinstance(cube["uv"], dict):
                for face in cube["uv"].values():
                    face.update({k: [round(v, 5) for v in face[k]] for k in ("uv", "uv_size")})
    return {"description": {"identifier": identifier, "texture_width": texture[0], "texture_height": texture[1],
                            "visible_bounds_width": bounds[0], "visible_bounds_height": bounds[1],
                            "visible_bounds_offset": [0, bounds[1]/2-.25, 0]}, "bones": bones}


def pair(right, uv, *, left=None, size=(4, 12, 4), inflate=0, mirror="left"):
    """Both limbs of a layer. A single UV is shared, with one side mirrored."""
    x, y, z = right
    other = [-x-size[0], y, z]
    left_uv = left or uv
    shared = left is None
    return {"right": [Layer([x, y, z], size, uv, inflate, shared and mirror == "right")],
            "left": [Layer(other, size, left_uv, inflate, shared and mirror == "left")]}


def stack(*layers):
    return {side: [l for layer in layers for l in layer[side]] for side in ("right", "left")}


def box(origin, size, uv, inflate=0):
    cube = {"origin": origin, "size": size, "uv": uv}
    return dict(cube, inflate=inflate) if inflate else cube


NECK = [0, 24, 0]


def skull(size=(8, 8, 8), inflate=0, hat=.5):
    head = [("head", "body", NECK, [box([-4, 24, -4], list(size), [0, 0], inflate)])]
    if hat is not None:
        head.append(("hat", "head", NECK, [box([-4, 24, -4], [8, 8, 8], [32, 0], hat)]))
    return head


def torso(uv, depth=4, inflate=0, half=None):
    return Layer([-4, 12, -depth/2], [8, 12, depth], uv, inflate, half=half)


# Half depths of the torso and robe in Java's animmodels/entity meshes.
ROBES = {"illager": (2.45, 2.73), "witch": (1.96, 2.19), "zombie_villager": (1.97, 2.12)}


def robed(kind):
    body, robe = ROBES[kind]
    return {"trunk": [torso([16, 20], 6, half=body)],
            "robe": Layer([-4, 5.9, -3], [8, 18.1, 6], [0, 38], .36, half=robe)}


def thin(identifier):
    bone = {"size": (2, 12, 2)}
    return model(identifier, (64, 32), trunk=[torso([16, 16])], head=skull(),
                 arms=pair([-6, 12, -1], [40, 16], **bone), legs=pair([-3, 0, -1], [0, 16], **bone))


def mob_models():
    classic = dict(trunk=[torso([16, 16])], head=skull(), arms=pair([-8, 12, -2], [40, 16]),
                   legs=pair([-3.9, 0, -2], [0, 16]))
    models = [model("geometry.zombie.v1.8", (64, 32), **classic),
              model("geometry.zombie.husk.v1.8", (64, 32), **classic),
              thin("geometry.skeleton.v1.8"), thin("geometry.skeleton.stray.v1.8"),
              thin("geometry.skeleton.wither.v1.8")]
    models.append(model("geometry.stray.armor.v1.8", (64, 32), trunk=[torso([16, 16], inflate=.25)],
                        head=skull(inflate=.25, hat=None), arms=pair([-8, 12, -2], [40, 16], inflate=.25),
                        legs=pair([-3.9, 0, -2], [0, 16], inflate=.25)))
    drowned = [Layer([-7, 12, -2], [4, 12, 4], [0, 16]), Layer([-7, 12, -2], [4, 12, 4], [48, 48], .2)]
    # Java's outer layer sits closer to the body, clear of any armor.
    models.append(model(
        "geometry.zombie.drowned.v1.16", (64, 64),
        trunk=[torso([16, 16]), torso([16, 32], inflate=.2)],
        head=[("head", "body", NECK, [box([-4, 24, -4], [8, 8, 8], [0, 0])]),
              ("hat", "head", NECK, [box([-4, 24, -4], [8, 8, 8], [32, 0], .4)])],
        arms={"right": drowned, "left": [Layer([4, 12, -2], [4, 12, 4], [40, 16]),
                                         Layer([4, 12, -2], [4, 12, 4], [40, 32], .2)]},
        legs=stack(pair([-3.9, 0, -2], [16, 48], left=[32, 48]),
                   pair([-3.9, 0, -2], [0, 48], left=[0, 32], inflate=.2)),
        layers_of={"jacket": "body", "rightSleeve": "rightArm", "leftSleeve": "leftArm",
                   "rightPants": "rightLeg", "leftPants": "leftLeg"}))
    nose = box([-1, 23, -6], [2, 4, 2], [24, 0])
    for identifier, sleeve, hats in (
            ("geometry.zombie.villager.v1.8", [44, 38],
             [("hat", "head", NECK, [box([-4, 24, -4], [8, 8, 8], [32, 0], .5)])]),
            ("geometry.zombie.villager_v2", [44, 22],
             [("helmet", "head", NECK, [box([-4, 24, -4], [8, 10, 8], [32, 0], .5)]),
              ("brim", "head", NECK, [box([-8, 16, -6], [16, 16, 1], [30, 47], .1)], {"rotation": [-90, 0, 0]})])):
        models.append(model(identifier, (64, 64), **robed("zombie_villager"),
                            head=[("head", "body", NECK, [box([-4, 24, -4], [8, 10, 8], [0, 0]), nose]), *hats],
                            arms=pair([-8, 12, -2], sleeve), legs=pair([-4, 0, -2], [0, 22])))
    face = [("head", "body", NECK, [box([-4, 24, -4], [8, 10, 8], [0, 0])]), ("nose", "head", [0, 26, 0], [nose])]
    for identifier, crossed in (("geometry.vindicator.v1.8", True), ("geometry.evoker.v1.8", True),
                                ("geometry.pillager", False)):
        models.append(model(identifier, (64, 64), **robed("illager"), head=face,
                            arms=pair([-8, 12, -2], [40, 46]), illager=crossed,
                            legs=pair([-4, 0, -2], [0, 22], mirror="left" if crossed else "right")))
    models.append(witch(face))
    skins = [([16, 16], 0), ([16, 32], .25)]
    models.append(model(
        "geometry.piglin", (64, 64), trunk=[torso(uv, inflate=pad) for uv, pad in skins],
        head=[("head", "body", NECK, [box([-5, 24, -4], [10, 8, 8], [0, 0], -.02), box([-2, 24, -5], [4, 4, 1], [31, 1]),
                                      box([2, 24, -5], [1, 2, 1], [2, 4]), box([-3, 24, -5], [1, 2, 1], [2, 0])]),
              ("leftear", "head", [5, 30, 0], [box([4, 25, -2], [1, 5, 4], [51, 6])], {"rotation": [0, 0, -30]}),
              ("rightear", "head", [-5, 30, 0], [box([-5, 25, -2], [1, 5, 4], [39, 6])], {"rotation": [0, 0, 30]}),
              ("hat", "head", NECK, [])],
        arms=stack(pair([-8, 12, -2], [40, 16], left=[32, 48]), pair([-8, 12, -2], [40, 32], left=[48, 48], inflate=.25)),
        legs=stack(pair([-3.9, 0, -2], [0, 16], left=[16, 48]), pair([-3.9, 0, -2], [0, 32], left=[0, 48], inflate=.25))))
    return {"format_version": "1.16.0", "minecraft:geometry": models}


def witch(face):
    """Java frees the witch's folded arms, using the sleeves and hands of her own texture."""
    palm = {"uv": [16.4, 11.4], "uv_size": [.8, 1.1]}
    hands = {side: [{"origin": [x, 10.5, -1.6], "size": [3.2, 1.5, 3.2],
                     "uv": {f: {k: list(v) for k, v in palm.items()}
                            for f in ("north", "south", "east", "west", "up", "down")}}]
             for side, x in (("right", -7.6), ("left", 4.4))}
    hats = [("hat", "head", [-5, 32.03125, -5], [box([-5, 32.05, -5], [10, 2, 10], [0, 64])]),
            ("hat2", "hat", [1.75, 32, 2], [box([-3.25, 33.5, -3], [7, 4, 7], [0, 76])], {"rotation": [-3, 0, 1.5]}),
            ("hat3", "hat2", [1.75, 35, 2], [box([-1.5, 36.5, -1], [4, 4, 4], [0, 87])], {"rotation": [-6, 0, 3]}),
            ("hat4", "hat3", [1.75, 38, 2], [box([.25, 40, 1], [1, 2, 1], [0, 95], .25)], {"rotation": [-12, 0, 6]})]
    head, (name, parent, pivot, cubes) = face
    wart = box([0, 25, -6.75], [1, 1, 1], [0, 0], -.25)
    data = model("geometry.villager.witch.v1.8", (64, 128), **robed("witch"),
                 head=[head, (name, parent, pivot, [*cubes, wart]), *hats],
                 arms=pair([-8, 12, -2], [44, 22]), legs=pair([-4, 0, -2], [0, 22]), extra=hands, illager=True,
                 bounds=(3, 4))
    # The sleeve texture is eight rows long. Its last rows cover the forearm.
    for part in data["bones"]:
        if part["name"].endswith("Forearm"):
            for side in ("north", "south", "east", "west"):
                face = part["cubes"][0]["uv"][side]
                rows = face["uv_size"][1]
                face["uv"][1] = round(34-rows, 5)
    return data


def wide_shell(uv, width, depth, bottom, top):
    """An 8x8x8 box texture on a cube with its own proportions."""
    u, v = uv
    faces = {"north": (8, 8), "south": (24, 8), "east": (0, 8), "west": (16, 8), "up": (8, 0), "down": (16, 8)}
    return {"origin": [-width, bottom, -depth], "size": [2*width, top-bottom, 2*depth],
            "uv": {f: {"uv": [u+x, v+y], "uv_size": [8, -8 if f == "down" else 8]} for f, (x, y) in faces.items()}}


def armor_models():
    """The armor shapes of the player's combat model, for jointed mobs.

    Each bone follows the wearer's bone of the same name. Without elbows or
    knees to follow, a lower plate keeps its rest place under the upper one.
    """
    from armor_rig import SHELLS

    def shell(profile, origin, size, uv, mirror=False):
        width, depth, bottom, top = profile
        # The leg shells overlap at the inseam. Keep their faces apart.
        side = .018 if mirror else 0
        return Layer(origin, size, uv, width-size[0]/2+side, mirror, half=depth+side,
                     ends=(origin[1]-bottom, top-origin[1]-size[1]), seam=None if size[0] == 8 else 25.48)

    def limbs(profile, x, y, uv):
        return {"right": [shell(profile, [-x-4, y, -2], [4, 12, 4], uv)],
                "left": [shell(profile, [x, y, -2], [4, 12, 4], uv, True)]}

    def plate(slot, parts):
        chest = slot == "chestplate"
        bust = SHELLS["chestplate" if chest else "leggings", "torso"]
        leg = SHELLS["boots" if slot == "boots" else "leggings", "leg"]
        if slot == "leggings":
            # Clear the clothing layer of a piglin's legs.
            leg = (2.28, 2.28, *leg[2:])
        skull = [(name, parent, NECK, [box([-4, (low+high)/2-4, -4], [8, 8, 8], uv, round(half-4, 4))])
                 for name, parent, uv in (("head", "body", [0, 0]), ("hat", "head", [32, 0]))
                 for half, _, low, high in [SHELLS["helmet", name]]]
        data = model("geometry.player.armor."+slot, (64, 32), trunk=[shell(bust, [-4, 12, -2], [8, 12, 4], [16, 16])],
                     head=skull, arms=limbs(SHELLS["chestplate", "arm"], 4, 12, [40, 16]),
                     legs=limbs(leg, -.1, 0, [0, 16]),
                     only=lambda name: any(name.endswith(p) for p in parts) and not name.endswith("Item"))
        # The wearer aims and stretches its kneecap from the pivot. Widen the
        # plate only along the two axes that keep their scale.
        for part in data["bones"]:
            if part["name"].endswith("KneeFront"):
                part["pivot"][2] = round(KNEE[1]-1.994, 5)
                for cube in part.get("cubes", ()):
                    over = round(leg[1]-2+(.018 if part["name"].startswith("left") else 0), 5)
                    cube["origin"][1:] = [round(KNEE[0]-over, 5), part["pivot"][2]]
                    cube["size"][1:] = [round(1+over, 5), 1]
        return data

    def fitted(identifier, reshape):
        data = plate("helmet", ("head", "hat"))
        data["description"]["identifier"] = identifier
        for part in data["bones"]:
            if part.get("cubes"):
                part["cubes"] = [reshape(part["name"], part["cubes"][0])]
        return data

    # Java gives villagers a taller helmet and piglins a wider one.
    tall = fitted(VILLAGER_HELMET, lambda name, cube: dict(cube, origin=[-4, 26, -4]))
    wide = fitted(PIGLIN_HELMET, lambda name, cube: wide_shell(
        [0, 0], 5.0633, 4.603, 23.8643, 33.0703) if name == "head" else wide_shell(
        [32, 0], 5.5, 5.0633, 23.404, 33.5306))
    trunk, legs = ("body", "abdomen"), ("Leg", "Shin", "Knee", "KneeFront")
    return {"format_version": "1.16.0", "minecraft:geometry": [
        plate("helmet", ("head", "hat")), plate("chestplate", (*trunk, "Arm", "Forearm", "Elbow")),
        plate("leggings", (*trunk, *legs)), plate("boots", legs), tall, wide]}


SHOWN = "((q.life_time - (v.ef_rig ?? -1.0)) < 0.25)"
# Java never folds an illager's arms. Follow it while a combat clip plays,
# then return to the stock visibility.
ARMS = {"controller.render.vindicator": "q.is_angry || q.is_celebrating",
        "controller.render.evoker": "q.is_casting || q.is_celebrating",
        "controller.render.witch": "0"}


def mob_controllers():
    rules = {}
    for name, stock in ARMS.items():
        free = f"{SHOWN} || {stock}"
        parts = [{"*": True}, {"arms": f"!({free})"}]
        parts += [{side+part: free} for side in ("right", "left") for part in ("Arm", "Forearm", "Elbow")]
        if name.endswith("vindicator"):
            parts.append({"rightItem": f"{SHOWN} || q.is_angry"})
        rules[name] = {"geometry": "Geometry.default", "materials": [{"*": "Material.default"}],
                       "part_visibility": parts, "textures": ["Texture.default"]}
    return {"format_version": "1.8.0", "render_controllers": rules}


def finish(clip):
    """Complete the bones that follow another track of a humanoid clip."""
    bones = clip["bones"]
    for side, stock in (("right", "leg0"), ("left", "leg1")):
        leg = bones[side+"leg"]
        bones[side+"skirt"] = {axis: dict(track) for axis, track in leg.items()}
        bones[stock] = {"rotation": [0, 0, 0], "position": [0, 0, 0]}
        shin, knee = bones[side+"shin"]["rotation"], bones[side+"knee"]["position"]
        for name, radius in (("kneefront", 1.994), ("kneefrontthin", .994)):
            pitch, scale = {}, {}
            for t, angles in shin.items():
                flex = math.radians(max(0., min(155., math.remainder(angles[0], 360.))))
                dy, dz = -knee[t][1]-radius*math.sin(flex), radius*(1-math.cos(flex))
                length = math.hypot(dy, dz)
                pitch[t] = [round(math.degrees(math.atan2(dy, dz)), 3) if length > .01 else 0, 0, 0]
                scale[t] = [1, 1, round(max(.005, length), 4)]
            bones[side+name] = {"rotation": pitch, "scale": scale}
        for part in ("arm", "item"):
            if side+part in bones:
                bones[side+part]["scale"] = [1, 1, 1]
    clip["anim_time_update"] = "v.ef_rig = q.life_time; return " + clip.get(
        "anim_time_update", "q.anim_time + q.delta_time") + ";"


# Bind pivots of animmodels/entity/ravager, in Bedrock pixels (-x,z,-y).
# The mesh calls the two horns Ear_L/R and the sliding knee edges Leg_*_F.
RAVAGER = [
    ("rump", "Root", "-", [-.005, 23.1656, 19.1898]),
    ("body", "Torso", "Root", [-.005, 23.1656, 14.2703]),
    ("neck", "Head_Root", "Torso", [-.005, 23.1656, 1.652]),
    ("head", "Head", "Head_Root", [-.005, 23.1656, -14.3891]),
    ("mouth", "Chin", "Head", [-.3088, 18.1885, -6.9965]),
    ("hornLeft", "Ear_L", "Head", [9.2613, 31.3866, -18.7658]),
    ("hornRight", "Ear_R", "Head", [-9.1642, 31.3866, -18.7658]),
]
for _i, _side in enumerate(("RB", "LB", "RF", "LF")):
    _x, _z = (-8.8397 if _i%2 == 0 else 8.7603), (25.5971 if _i < 2 else -1.08)
    RAVAGER.extend([(f"leg{_i}", "Leg_"+_side, "Root" if _i < 2 else "Torso", [_x, 34.8893, _z]),
                    (f"foot{_i}", "Foot_"+_side, "Leg_"+_side, [_x, 16.2301, _z]),
                    (f"knee{_i}", "Leg_"+_side+"_F", "Leg_"+_side, [_x, 16.2301, _z])])


def ravager_model():
    # Retain the Bedrock texture layout while matching the Java rest mesh.
    def block(center, size, uv, texture_size, tilt=0):
        part = Layer([0, 0, 0], texture_size, uv).section()
        part.update(origin=[a-b/2 for a,b in zip(center,size)], size=size)
        if tilt:
            part.update(pivot=center, rotation=[tilt, 0, 0])
        return part

    parts = {
        "rump": [block([.04,26.125,19.23], [11.2,16,17.43], [0,91], [12,13,18], 90)],
        "body": [block([.04,27.035,3.23], [16,16,19.25], [0,55], [14,16,20], 90)],
        "neck": [block([.04,26.4,.975], [8,8.4,16.37], [68,73], [10,10,18])],
        "head": [block([.04,27.09,-14.41], [16,17.02,16], [0,0], [16,20,16]),
                 block([.04,19.44,-24.42], [3.98,9.12,4.02], [0,0], [4,8,4])],
        "mouth": [block([.04,18.245,-14.415], [16,4,16], [0,36], [16,3,16])],
    }
    names = {joint:name for name,joint,_,_ in RAVAGER}
    bones = []
    for name, joint, parent, pivot in RAVAGER:
        if name.startswith("horn"):
            parts[name] = [block([pivot[0],33.59,-23.255], [2.38,13.29,3.98], [74,55], [2,14,4], 64)]
        if name.startswith("leg"):
            i = name[-1]
            leg = Layer([pivot[0]-4,0,pivot[2]-4], [8,33.62,8], [96 if int(i)<2 else 64,0])
            knee = 16.2301
            parts[name] = [leg.section(low=knee), *leg.hinge(knee,0)]
            parts["foot"+i] = [leg.section(high=knee)]
            parts["knee"+i] = [leg.slide(knee,0,False)]
        bone = {"name":name, "pivot":pivot, "cubes":parts[name]}
        if parent != "-":
            bone["parent"] = names[parent]
        if name == "head":
            bone["locators"] = {"stun":[0, 32, -15]}
        bones.append(bone)
    return {"format_version":"1.12.0", "minecraft:geometry":[{
        "description":{"identifier":"geometry.ravager", "texture_width":128, "texture_height":128,
                       "visible_bounds_width":6, "visible_bounds_height":5, "visible_bounds_offset":[0,1.25,0]},
        "bones":bones}]}


# Bind positions from the 21.17.3.1 armatures, in Bedrock pixels.
# Keep the vanilla bone names at the tops of the four limbs.
GOLEM = [("waist","Root","-",[0,15.8218,0]),
         ("body","Chest","Root",[0,20.5846,0]),
         ("head","Head","Chest",[0,33.943,0])]
for _index, _side, _x, _leg in ((0,"R",-11.6156,-4.6809),(1,"L",11.6164,4.6389)):
    for _i, _y in enumerate((32.2433,29.0123,21.2683,11.5883)):
        GOLEM.append((f"arm{_index}" + (f"_{_i}" if _i else ""), f"{_side}A{_i+1}",
                      f"{_side}A{_i}" if _i else "Chest", [_x,_y,0]))
    GOLEM.extend([(f"leg{_index}",_side+"R1","Root",[_leg,13.8858,0]),
                  (f"shin{_index}",_side+"R2",_side+"R1",[_leg,7.8307,0])])

HOGLIN = [("body","Root","-",[0,14.4,6.4]), ("head","Head","Root",[0,21.0999,-14.23])]
for _suffix, _label, _x, _z in (("RB","back_right",-4.7285,9.0781),("LB","back_left",4.4631,9.0781),
                                ("RF","front_right",-4.0813,-8.999),("LF","front_left",3.816,-8.999)):
    HOGLIN.extend([("leg_"+_label,"Thigh_"+_suffix,"Root",[_x,10.7094,_z]),
                   ("foot_"+_label,"Leg_"+_suffix,"Thigh_"+_suffix,[_x,5.0868,_z]),
                   ("knee_"+_label,"Knee_"+_suffix,"Thigh_"+_suffix,[_x,5.0868,_z])])


def fitted(origin, size, uv, pixels):
    cube = Layer([0,0,0],pixels,uv).section()
    cube.update(origin=origin, size=size)
    return cube


def joint_model(identifier, height, rig, shapes):
    names = {joint:name for name,joint,_,_ in rig}
    bones = []
    for name,joint,parent,pivot in rig:
        bone = {"name":name, "pivot":pivot, "cubes":shapes[name]}
        if parent != "-":
            bone["parent"] = names[parent]
        bones.append(bone)
    return {"description":{"identifier":identifier, "texture_width":128, "texture_height":height,
                           "visible_bounds_width":6, "visible_bounds_height":5, "visible_bounds_offset":[0,1.25,0]},
            "bones":bones}


def heavy_models():
    golem = {
        "waist":[fitted([-5.23,14.52,-2.62],[10.46,5.81,5.71],[0,70],[9,5,6])],
        "body":[fitted([-9.58,20.33,-4.38],[19.16,13.55,8.8],[0,40],[18,12,11])],
        "head":[fitted([-4.37,33.92,-5.97],[8.74,10.48,7.94],[0,0],[8,10,8]),
                fitted([-1.09,32.69,-7.56],[2.18,4.72,1.59],[24,0],[2,4,2])]}
    for i, sign in enumerate((-1,1)):
        arm = Layer([sign*11.68-2,3.5,-3],[4,30,6],[60,21+37*i])
        heights = [34.85,29.0123,21.2683,11.5883,2.91]
        uv = [3.5+(v-2.91)*30/31.94 for v in heights]
        for j in range(4):
            cube = arm.section(low=uv[j+1] if j<3 else None, high=uv[j] if j else None)
            cube["origin"][1:] = [heights[j+1],-2.59]
            cube["size"][1:] = [heights[j]-heights[j+1],5.18]
            golem[f"arm{i}" + (f"_{j}" if j else "")] = [cube]
        leg = Layer([sign*4.64-2.8,0,-2.6],[5.6,14.52,5.2],[60 if i else 37,0],mirror=bool(i))
        golem[f"leg{i}"] = [leg.section(low=7.8307), *leg.hinge(7.8307,0)]
        golem[f"shin{i}"] = [leg.section(high=7.8307)]
    iron = joint_model("geometry.irongolem",128,GOLEM,golem)
    iron["bones"][2]["locators"] = {"lead":[0,31,-2],"lead_hold":[0,46,-2]}

    # The hoglin's snout is tilted in the rest mesh, not in the exported
    # animated rotation. Rotate the cubes around the actual Head socket.
    hog = {"body":[fitted([-7.9,9.3,-12.61],[15.8,14.86,25.22],[1,1],[16,14,26]),
                   {"origin":[0,22.96,-15.02],"size":[0,6.65,17.89],"uv":[90,33]}],
           "head":[]}
    for x,y,z,w,h,d,uv,pixels in [
        (-6.9,-2.85,-15.64,13.8,5.34,18.49,[61,1],[14,6,19]),
        (-8.19,-2,-11.88,2.58,12.37,2.62,[1,13],[2,11,2]),
        (5.64,-2,-11.88,2.57,12.37,2.62,[1,13],[2,11,2])]:
        cube = fitted([x,21.0999+y,-14.23+z],[w,h,d],uv,pixels)
        cube.update(pivot=HOGLIN[1][3],rotation=[60,0,0])
        hog["head"].append(cube)
    for name,joint,_,(x,y,z) in HOGLIN[2::3]:
        label = name[4:]
        width = 5.9 if label.startswith("front") else 4.32
        uv = {"RF":[66,42],"LF":[41,42],"RB":[21,45],"LB":[0,45]}[joint[-2:]]
        leg = Layer([x-width/2,0,z-width/2],[width,11.95,width],uv)
        hog[name] = [leg.section(low=5.0868),*leg.hinge(5.0868,0)]
        hog["foot_"+label] = [leg.section(high=5.0868)]
        hog["knee_"+label] = [leg.slide(5.0868,0,False)]
    boar = joint_model("geometry.hoglin",64,HOGLIN,hog)
    for side,sign in (("right",-1),("left",1)):
        pivot = [sign*6.2,21,-14.2]
        boar["bones"].append({"name":side+"_ear","parent":"head","pivot":pivot,"rotation":[0,0,sign*50],
                              "cubes":[fitted([pivot[0]-(5 if sign<0 else 0),20.5,-16.2],
                                              [5,1,4],[1,1 if sign<0 else 6],[6,1,4])]})
    return {"format_version":"1.12.0","minecraft:geometry":[iron,boar]}


FILES = {"models/entity/epicfight.mobs.geo.json": mob_models,
         "models/entity/epicfight.heavy.geo.json": heavy_models,
         "models/entity/epicfight.ravager.geo.json": ravager_model,
         "models/entity/epicfight.mob_armor.geo.json": armor_models,
         "render_controllers/epicfight.mobs.json": mob_controllers}


def thin_keys(track, tolerance):
    """Drop samples that linear interpolation reproduces within the tolerance."""
    stamps = list(track)
    times = [float(t) for t in stamps]
    keep, start = [0], 0
    while start < len(stamps)-1:
        end = start+1
        while end+1 < len(stamps):
            a, b = track[stamps[start]], track[stamps[end+1]]
            span = times[end+1]-times[start]
            if any(abs(x+(y-x)*(times[i]-times[start])/span-z) > tolerance
                   for i in range(start+1, end+1)
                   for x, y, z in zip(a, b, track[stamps[i]])):
                break
            end += 1
        keep.append(end)
        start = end
    return {stamps[i]: track[stamps[i]] for i in keep}
