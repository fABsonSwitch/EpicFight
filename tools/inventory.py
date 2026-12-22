"""Compare packaged reference records. Run from the checkout with Forge then NeoForge."""
from collections import Counter
import csv
import hashlib
import json
from pathlib import Path
import sys
import zipfile

HASHES = ["e8029554e4056da805edd4a86b99fc872c9ec4e6b4d2e7658a4184a6f8754e43",
          "8b882554cf10086398340fbdc741819ee72a801a3adce516c7f4768326a39526"]


def inventory(path, digest):
    if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
        raise ValueError("Unexpected reference version")
    rows = {}
    with zipfile.ZipFile(path) as jar:
        for name in jar.namelist():
            if name.startswith("yesman/epicfight/") and name.endswith(".class") and "$" not in name:
                if any(part in name for part in ("/config/", "/skill/", "/world/entity/", "/api/", "/client/gui/", "/network/", "/gameasset/")):
                    rows[name] = ("code", None)
                continue
            if not name.endswith(".json") or not name.startswith(("assets/epicfight/", "data/epicfight/", "data/minecraft/")):
                continue
            if name.endswith("/lang/en_us.json"):
                for key in json.loads(jar.read(name)):
                    rows[name+"#"+key] = ("translation key", None)
                continue
            group = name.split("/")[2]
            if group == "animmodels":
                group = "rig" if "/entity/" in name else "clip" if "/animations/" in name and "/data/" not in name else "metadata"
            if group == "capabilities":
                group = name.split("/")[3]
            if group in ("skill_parameters", "weapons", "armors"):
                record = json.loads(jar.read(name))
                value = json.dumps(record, sort_keys=True, separators=(",", ":"))
            else:
                value = hashlib.sha256(jar.read(name).replace(b"\r\n", b"\n")).hexdigest()
            rows[name] = (group, value)
    return rows


def write(old, new):
    stats = Counter()
    with Path("docs/reference.csv").open("w", encoding="utf8", newline="") as out:
        writer = csv.writer(out, lineterminator="\n")
        writer.writerow(["Source", "Group", "20.15.2 parameters", "21.17.3.1 parameters", "Comparison", "Port", "Evidence"])
        for key in sorted(old.keys() | new.keys()):
            group, a = old.get(key, (new.get(key, ("", None))[0], None))
            b = new.get(key, ("", None))[1]
            delta = ("added path" if key not in old else "removed path" if key not in new else
                     "both present" if a is None else "same" if a == b else "changed")
            status, proof = "unassessed", ""
            if group in ("skill_parameters", "recipe", "recipes", "particles", "armors") and key in old:
                status = "missing"
            if group == "clip" and key in old:
                status, proof = "partial", "cacheTests / converted tracks"
                if key.endswith(("sword_auto1.json", "sword_auto2.json", "sword_auto3.json")):
                    proof = "rigTests / sampled on biped"
            if group == "weapons" and key.endswith("_sword.json") and key.startswith("data/minecraft/") and key in old:
                status, proof = "partial", "host_sword / one strike"
            if key not in old:
                status = "comparison only"
            stats[group,delta] += 1
            params = group in ("weapons", "skill_parameters", "armors")
            writer.writerow([key, group, a if params else "", b if params else "", delta, status, proof])
    for group in ("clip", "rig", "metadata", "skill_parameters", "weapons", "translation key"):
        print(group, {d:n for (g,d),n in stats.items() if g == group})
    print("records", sum(stats.values()))


if __name__ == "__main__":
    write(*(inventory(Path(arg), sha) for arg, sha in zip(sys.argv[1:], HASHES, strict=True)))
