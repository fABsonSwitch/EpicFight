"""Compare native melee attributes with the supplied NeoForge weapon capabilities."""
import argparse
import json
import subprocess
import tempfile
import zipfile
from pathlib import Path

PROBE = r"""
#include "stun.hpp"
#include <iostream>
int main(){
 using namespace epic;
 using F=weapons::Family;
 std::string id,style;
 while(std::cin>>id>>style){
  bool shield=style=="one_hand"&&weapons::classify(id)==F::SPEAR;
  auto off=shield?F::SHIELD:style=="two_hand"&&weapons::classify(id)==F::DAGGER?F::DAGGER:F::unknown;
  auto move=arsenal::select(id,{.off=off},0,false);
  if(!move)return 1;
  std::cout<<stun::impact(id,shield)<<" "<<armor::weapon(id,shield)<<" "
           <<arsenal::targets(id,off,move->clip)<<"\n";
 }
}
"""


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("jar", type=Path)
    parser.add_argument("--compiler", default="clang++")
    args = parser.parse_args()
    rows = {}
    with zipfile.ZipFile(args.jar) as archive:
        for name in archive.namelist():
            if "/capabilities/weapons/" not in name or not name.endswith(".json"):
                continue
            entry = json.loads(archive.read(name))
            if entry.get("type") in ("epicfight:bow", "epicfight:crossbow"):
                continue
            item = name.split("/")[1] + ":" + Path(name).stem
            for style, values in entry.get("attributes", {}).items():
                key = f"{item} {style}"
                if key in rows:
                    raise ValueError(f"Duplicate weapon style {key}")
                rows[key] = (0.5 + values.get("impact", 0), values.get("armor_negation", 0),
                             1 + values.get("max_strikes", 0))
    if len(rows) != 76:
        raise ValueError(f"Expected 76 melee styles in NeoForge 21.17.3.1, got {len(rows)}")
    with tempfile.TemporaryDirectory() as folder:
        source = Path(folder) / "attributes.cpp"
        source.write_text(PROBE, encoding="utf-8")
        exe = source.with_suffix(".exe")
        include = Path(__file__).resolve().parents[1] / "src"
        subprocess.run([args.compiler, "-std=c++20", "-I", str(include), str(source),
                        "-o", str(exe)], check=True)
        result = subprocess.run([str(exe)], input="\n".join(rows) + "\n",
                                text=True, capture_output=True, check=True)
    errors = []
    for (key, expected), line in zip(rows.items(), result.stdout.splitlines(), strict=True):
        actual = tuple(map(float, line.split()))
        if any(abs(a - b) > 1e-5 for a, b in zip(actual, expected, strict=True)):
            errors.append(f"{key} expected {expected}, got {actual}")
    if errors:
        raise SystemExit("\n".join(errors))
    print(f"Matched impact, armour negation and base target limits for {len(rows)} melee styles")


if __name__ == "__main__":
    main()
