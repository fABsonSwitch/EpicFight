"""Sample an articulated Bedrock pose in model pixels."""
import math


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
    if isinstance(time, tuple) and isinstance(values, dict):
        start, end, fraction = time
        a, b = vector(values[start], first), vector(values[end], first)
        return tuple(x+(y-x)*fraction for x,y in zip(a,b,strict=True))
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
