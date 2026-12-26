"""Extract the local Epic Fight 21.17.3.1 reference. Keep raw data under build/."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess
import zipfile


def profiles(code):
    groups, series, args = {}, [], []
    for line in code.split("static {};")[-1].splitlines():
        if "CombatBehaviors$BehaviorSeries.builder:" in line:
            state = {"steps": []}
            series.append(state)
            args.clear()
        elif "CombatBehaviors$Behavior.builder:" in line:
            step = {}
            args.clear()
        elif "putstatic" in line and "// Field " in line:
            groups[line.split("// Field ")[1].split(":")[0]] = series
            series = []
        elif "getstatic" in line:
            args.append(line.split(":L")[0].split(".")[-1])
        elif match := re.search(r'(?:[dif]const_|bipush\s+|sipush\s+|// (?:float|double|int) )(-?[\d.]+)', line):
            args.append(float(match[1]))
        elif "Builder." in line and "// Method " in line:
            name = line.split("Builder.")[-1].split(":")[0]
            if name == "nextBehavior":
                state["steps"].append(step)
            elif name != "newBehaviorSeries":
                obj = state if "$BehaviorSeries$Builder." in line else step
                obj[name] = args[:] or True
            args.clear()
    return groups


def header(profiles):
    names = dict(tool="HUMANOID_ONEHAND_TOOLS", paired="HUMANOID_DUAL_SWORD", fist="HUMANOID_FIST",
                 great="HUMANOID_GREATSWORD", katana="HUMANOID_KATANA", longblade="HUMANOID_LONGSWORD",
                 tachi="HUMANOID_TACHI", spear="HUMANOID_SPEAR_ONEHAND", polearm="HUMANOID_SPEAR_TWOHAND",
                 dagger="HUMANOID_ONEHAND_DAGGER", knives="HUMANOID_TWOHAND_DAGGER", bones="SKELETON_SWORD",
                 axeChain="VINDICATOR_ONEHAND", spider="SPIDER", ravager="RAVAGER", ender="ENDERMAN",
                 rage="ENDERMAN_RAGE", golem="IRON_GOLEM", hoglin="HOGLIN")
    allowed = {"withinAngleHorizontal", "animationBehavior", "withinDistance", "randomChance", "withinEyeHeight", "clip", "exact_pack_name"}
    steps, chains = [], []
    for pattern, name in names.items():
        series = profiles[name]
        if not 1 <= len(series) <= 4:
            raise ValueError(name)
        for chain in series:
            if chain.keys() - {"steps", "weight", "cooldown", "canBeInterrupted", "looping"} or not chain["steps"]:
                raise ValueError(chain)
            first = len(steps)
            for step in chain["steps"]:
                if step.keys() - allowed or not step.get("withinEyeHeight") or not step["clip"]:
                    raise ValueError(step)
                if name == "HOGLIN" and step["withinAngleHorizontal"] != [0.,20.]:
                    raise ValueError("Unexpected hoglin angle")
                if "withinDistance" not in step and step["clip"] != "iron_golem/attack4":
                    raise ValueError(step)
                lo, hi = step.get("withinDistance", [0.,0.])
                chance = step.get("randomChance", [1.])[0]
                steps.append(f' {{{lo},{hi},{chance}f,"{step["clip"]}"}},')
            flag = lambda key: "true" if chain[key][0] else "false"
            chains.append(f' {{Pattern::{"ender" if pattern == "rage" else pattern},{str(pattern == "rage").lower()},'
                          f'{int(chain["weight"][0])},{int(chain.get("cooldown", [0])[0])},'
                          f'{flag("canBeInterrupted")},{flag("looping")},{first},{len(chain["steps"])}}},')
    return "\n".join(["// Generated from Epic Fight 21.17.3.1 by tools/mob_reference.py --header",
                      "inline constexpr Step steps[]{", *steps, "};",
                      "inline constexpr Chain chains[]{", *chains, "};", ""])


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("jar", type=Path)
    parser.add_argument("archive", type=Path)
    parser.add_argument("--javap", default="javap")
    parser.add_argument("--out", type=Path, default=Path("build/mob-reference"))
    parser.add_argument("--header", type=Path)
    opt = parser.parse_args()
    digest = hashlib.sha256(opt.jar.read_bytes()).hexdigest()
    opt.out.mkdir(parents=True, exist_ok=True)
    def dump(name):
        file = opt.out / (digest[:16] + "-" + name + ".txt")
        if not file.exists():
            code = subprocess.check_output([opt.javap, "-p", "-c", "-classpath", str(opt.jar),
                                            "yesman.epicfight."+name], text=True)
            file.write_text(code, encoding="utf8")
        return file.read_text(encoding="utf8")

    ai = profiles(dump("gameasset.MobCombatBehaviors"))
    provider = dump("world.capabilities.provider.CommonEntityPatchProvider")
    catalog = dump("gameasset.Animations")
    paths = {name: path for path, name in re.findall(
        r'// String (\S+)\n[^\n]*InvokeDynamic[^\n]*\n[^\n]*nextAccessor[^\n]*\n[^\n]*putstatic[^\n]*// Field (\w+):', catalog)}
    entities = set(re.findall(r'EntityType\.([A-Z_]+):', provider))
    entities -= set("PLAYER ARROW SPECTRAL_ARROW TRIDENT DRAGON_FIREBALL WITHER_SKULL".split())
    if len(entities) != 25 or len(ai) < 20:
        raise ValueError("Unexpected patch provider or combat registry")
    animations, rigs, patches = {}, {}, []
    with zipfile.ZipFile(opt.jar) as jar:
        for path in jar.namelist():
            if "/entitypatch/" in path and path.endswith(".class") and "$" not in path:
                patches.append(path.split("/entitypatch/")[1][:-6])
            if not path.startswith("assets/epicfight/animmodels/") or not path.endswith(".json"):
                continue
            asset = json.loads(jar.read(path))
            if "armature" in asset:
                rigs[path] = asset["armature"]
            if "/animations/" in path and "animation" in asset:
                tracks = asset["animation"]
                animations[path.split("/animations/")[1][:-5]] = {
                    "duration": max((max(t["time"]) for t in tracks if t.get("time")), default=0),
                    "tracks": [t["name"] for t in tracks], "motion": [t for t in tracks if t["name"] in ("Root","Coord")]}
    packed = set()
    with zipfile.ZipFile(opt.archive) as pack:
        for path in pack.namelist():
            if "/animations/" in path and path.endswith(".json"):
                packed.update(json.loads(pack.read(path)).get("animations", {}))
    missing = set()
    for group in ai.values():
        for series in group:
            for step in series["steps"]:
                if "animationBehavior" not in step:
                    continue
                key = step["animationBehavior"][-1]
                clip = paths.get(key, "")
                step["clip"] = clip
                name = "animation.epicfight."+clip.removeprefix("biped/").replace("/", ".")
                step["exact_pack_name"] = name in packed
                if name not in packed:
                    missing.add(key)
    if opt.header:
        if digest != "8b882554cf10086398340fbdc741819ee72a801a3adce516c7f4768326a39526":
            raise ValueError("Runtime tables require the pinned NeoForge 21.17.3.1 reference")
        opt.header.write_text(header(ai), encoding="utf8")
    data = dict(jar_sha256=digest, entities=sorted(entities), patches=sorted(patches),
                profiles=ai, registry=paths, rigs=rigs, animations=animations,
                unmatched_names=sorted(missing))
    (opt.out/"manifest.json").write_text(json.dumps(data, indent=2), encoding="utf8")
    report = ["# Java combat reference", "",
              "Epic Fight 21.17.3.1. Pack matches only check animation names. Gameplay verification is separate.",
              "", "## Entity coverage", ""]
    supported = set("ZOMBIE HUSK ZOMBIE_VILLAGER DROWNED SKELETON STRAY WITHER_SKELETON".split())
    for entity in sorted(entities):
        status = "Partial local host controller" if entity in supported else "Custom combat unverified"
        report.append(f"- {entity} — {status}")
    for name, group in ai.items():
        report.extend(["", "## " + name, ""])
        for series in group:
            steps = []
            for step in series["steps"]:
                clip = step.get("clip") or ("Wait" if "emptyBehavior" in step else "Custom action")
                if step.get("exact_pack_name") is False:
                    clip += " (no exact pack match)"
                checks = [f"{k}={v}" for k, v in step.items() if k not in
                          ("clip", "exact_pack_name", "animationBehavior", "emptyBehavior")]
                steps.append(" ".join([clip] + checks))
            rules = " ".join(f"{k}={v}" for k,v in series.items() if k != "steps")
            report.append(f"- {rules} | " + " → ".join(steps))
    (opt.out/"coverage.md").write_text("\n".join(report)+"\n", encoding="utf8")
    print(len(entities), "entities,", len(ai), "profiles,", len(paths), "registry entries,",
          len(animations), "animations,", len(rigs), "armatures,", len(missing), "unmatched names")


if __name__ == "__main__":
    main()
