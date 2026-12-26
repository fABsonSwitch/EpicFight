"""Compare two packaged clients against the published beta 225 and Java 21.17.3.1."""
import argparse
import hashlib
import json
import math
from pathlib import Path
from zipfile import ZipFile

import convert
import mob_pack


BETA225 = "2c7bfc27055135a68519992a27ca8f74ddc70c4074adf415c17954d4f44f184f"
JAVA = "8b882554cf10086398340fbdc741819ee72a801a3adce516c7f4768326a39526"
REACTIONS = {"combat.hit_short", "combat.hit_long", "combat.knockdown",
             "interact.neutralized", "interact.blade_rush_hit"}


def verify(path, expected):
    with path.open("rb") as stream:
        if hashlib.file_digest(stream, "sha256").hexdigest() != expected:
            raise ValueError(f"Unexpected reference file: {path}")


def tracks(archive, name):
    path = f"resource_packs/EpicFight/animations/epicfight.{name}.json"
    return {key.removeprefix("animation.epicfight."): value
            for key, value in json.loads(archive.read(path))["animations"].items()}


def baseline(archive):
    before = tracks(archive, "mobs")
    for key, clip in tracks(archive, "animation").items():
        if key in REACTIONS:
            before["mob." + key] = clip
        elif key.startswith(("undead.", "zombie.", "wither_skeleton.", "combat.mob_")):
            before[key] = clip
    if len(before) != 91:
        raise ValueError("Incomplete beta 225 inventory")
    return before


def expected_length(jar, key):
    path = key.replace(".", "/")
    if path.startswith("combat/"):
        path = "biped/" + path
    asset = mob_pack.source_clip(path)
    source = json.loads(jar.read(convert.PREFIX + "animations/" + asset + ".json"))
    length = max(t for track in source["animation"] for t in track["time"])
    if path in mob_pack.STAGGERS:
        return 2.5
    lead = (mob_pack.BIPED[path][1] if path in mob_pack.BIPED
            else mob_pack.LEAD.get(path.split("/")[-1], 0))
    return (length + lead) / mob_pack.play_speed(path, length, lead)


def compare(before, after, jar):
    for key in sorted(before.keys() - after.keys()):
        yield f"{key}: clip removed"
    for key, clip in after.items():
        if key == "undead.release":
            continue  # Bedrock-only reset
        length = clip["animation_length"]
        expected = expected_length(jar, key)
        if not math.isclose(length, expected, abs_tol=1e-5):
            yield f"{key}: duration {length}, expected {expected:.6f}"
        bones = clip["bones"]
        previous = before.get(key, {}).get("bones", {})
        # The jointed torso splits the old waist motion across body and abdomen.
        required = {"abdomen" if name == "waist" else name for name in previous}
        if key.startswith("enderman.") and "ef_root" in bones:
            required = {"ef_"+name for name in required}
        for name in sorted(required - bones.keys()):
            yield f"{key}: missing bone {name}"
        if not bones:
            yield f"{key}: empty pose"
        for name, channels in bones.items():
            if not channels.get("rotation"):
                yield f"{key}/{name}: empty rotation"
            for axis, frames in channels.items():
                if isinstance(frames, dict) and any(not 0 <= float(t) <= length for t in frames):
                    yield f"{key}/{name}/{axis}: key outside clip"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("beta225", "candidate", "jar"):
        parser.add_argument(arg, type=Path)
    args = parser.parse_args()
    verify(args.beta225, BETA225)
    verify(args.jar, JAVA)
    with ZipFile(args.beta225) as old, ZipFile(args.candidate) as new, ZipFile(args.jar) as jar:
        before, after = baseline(old), tracks(new, "mobs")
        errors = list(compare(before, after, jar))
    print(f"{len(before)} baseline clips, {len(after)} candidate clips")
    print("Added:", ", ".join(sorted(after.keys() - before.keys())))
    if errors:
        raise SystemExit("\n".join(errors))
    print("Clip coverage, rotation tracks, key ranges and durations passed.")


if __name__ == "__main__":
    main()
