"""Compare live mob ribbon submissions to the Java animation metadata."""
import argparse
from collections import Counter
import json
from pathlib import Path
import re
import zipfile


def expected_windows(jar):
    windows = set()
    with zipfile.ZipFile(jar) as archive:
        for path in archive.namelist():
            if not path.endswith(".json") or "/animations/" not in path or "/data/" not in path:
                continue
            clip = Path(path).stem
            if not clip.startswith(("mob_", "greatsword_auto", "sword_attack")):
                continue
            for index, effect in enumerate(json.loads(archive.read(path)).get("trail_effects", [])):
                hand = {"main_hand": 0, "off_hand": 1}[effect["item_skin_hand"]]
                windows.add((clip, index, hand))
    return windows


def check(jar, logs, vindicator=False):
    expected = expected_windows(jar)
    drawn, attacks = Counter(), Counter()
    for log in logs:
        with open(log, encoding="utf-8", errors="replace") as lines:
            for line in lines:
                if "EPIC_UNDEAD id=" in line and " attack=" in line:
                    attacks[line.split(" attack=")[1].split()[0].split("/")[-1]] += 1
                if "EPIC_MOB_TRAIL " not in line:
                    continue
                fields = dict(re.findall(r"(\w+)=(\S+)", line))
                if "hand" not in fields or "strip" not in fields:
                    continue
                if fields.get("clipClock") == "true" and int(fields["vertices"]) > 0:
                    clip = fields["clip"].split(".")[-1].replace("mob_greatsword_auto", "greatsword_auto")
                    drawn[clip, int(fields["strip"]), int(fields["hand"])] += 1
    additions = {(f"swing_axe{i}", 0, 0) for i in range(1, 4)}
    missing = expected.difference(drawn)
    extra = set(drawn).difference(expected | additions)
    print(f"{len(expected)-len(missing)}/{len(expected)} Java trail windows submitted")
    if vindicator or additions.intersection(drawn):
        print(f"{len(additions.intersection(drawn))}/3 additional Vindicator axe windows submitted")
    if vindicator:
        missing.update(additions.difference(drawn))
    for clip, index, hand in sorted(missing | extra):
        reason = "Unexpected" if (clip, index, hand) in extra else "Missing" if attacks[clip] else "Not exercised"
        print(reason, clip, index, ("right", "left")[hand])
    return bool(expected) and not missing and not extra


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("jar")
    parser.add_argument("logs", nargs="+")
    parser.add_argument("--vindicator", action="store_true", help="Require all three extra axe trails")
    args = parser.parse_args()
    raise SystemExit(0 if check(args.jar, args.logs, args.vindicator) else 1)
