"""Place the client and both packs under LeviLamina's mod discovery root."""
from hashlib import sha256
import json
from math import isfinite
from pathlib import Path
import re
import shutil
import subprocess
from tempfile import TemporaryDirectory
from uuid import UUID
from zipfile import ZipFile, ZIP_DEFLATED

MOD = "fABsEpicFight/"
BP = MOD+"behavior_packs/EpicFight/"
RP = MOD+"resource_packs/EpicFight/"
VERSION = "1.0.3"
# This client hotfix keeps the same linked packs as the 1.0.1 worlds.
PACK_VERSION = (1, 0, 1)


def check_progression_export(dll):
    """Check the final DLL without loading it or starting LeviLamina."""
    reader = shutil.which("llvm-readobj")
    if reader:
        report = subprocess.check_output([reader, "--coff-exports", "-"], input=dll)
        present = re.search(rb"(?m)^[ \t]*Name: EpicFight_GetApi\s+RVA: 0x0*[1-9a-fA-F]", report)
    else:
        dumpbin = shutil.which("dumpbin")
        if not dumpbin:
            raise RuntimeError("Package from a Visual Studio developer shell or add llvm-readobj to PATH")
        with TemporaryDirectory() as tmp:
            path = Path(tmp) / "fABsEpicFight.dll"
            path.write_bytes(dll)
            report = subprocess.check_output([dumpbin, "/nologo", "/exports", str(path)])
        # DUMPBIN lists ordinal, hint, RVA and the case-sensitive export name.
        present = any(
            len(row) >= 4 and row[0].isdigit() and row[3] == b"EpicFight_GetApi"
            and re.fullmatch(rb"[0-9A-Fa-f]+", row[2]) and int(row[2], 16)
            for row in map(bytes.split, report.splitlines())
        )
    if not present:
        raise ValueError("Skill Trees requires the exported function EpicFight_GetApi")



def pack_identity(pack, module_type):
    """Validate the generated Bedrock v2 pack and return its UUID pair."""
    if type(pack.get("format_version")) is not int or pack["format_version"] != 2:
        raise ValueError("Expected a Bedrock v2 manifest")
    header, modules = pack["header"], pack["modules"]
    if not isinstance(modules, list) or len(modules) != 1 or modules[0]["type"] != module_type:
        raise ValueError("Invalid pack module type or count")
    engine = header["min_engine_version"]
    if (not isinstance(engine, list) or len(engine) != 3 or
            any(type(v) is not int or v < 0 for v in engine)):
        raise ValueError("Invalid pack minimum engine version")
    ids = []
    for raw in (header["uuid"], modules[0]["uuid"]):
        if not isinstance(raw, str):
            raise ValueError("Invalid pack UUID")
        identity = UUID(raw)
        if identity.int == 0 or str(identity) != raw.lower():
            raise ValueError("Invalid pack UUID")
        ids.append(identity)
    return ids


def valid_pack_pair(behavior, resource):
    try:
        ids = pack_identity(behavior, "data") + pack_identity(resource, "resources")
        return len(set(ids)) == 4
    except (KeyError, TypeError, ValueError, AttributeError):
        return False


def valid_sword_resources(z):
    """Check the final exported body tracks, not just the source cache."""
    try:
        clips = json.loads(z.read(RP+"animations/epicfight.animation.json"))["animations"]
        for strike in (1, 2, 3):
            clip = clips[f"animation.epicfight.sword_{strike}"]
            duration = clip["animation_length"]
            curve = clip["bones"]["rightarm"]["rotation"]
            if (type(duration) not in (int, float) or not isfinite(duration) or duration <= 0
                    or not isinstance(curve, dict) or len(curve) < 2):
                return False
            stamps, poses = set(), set()
            for key, angles in curve.items():
                time = float(key)
                if (not isfinite(time) or time < 0 or time > duration+1e-6 or time in stamps
                        or not isinstance(angles, list) or len(angles) != 3
                        or any(type(v) not in (int, float) or not isfinite(v) for v in angles)):
                    return False
                stamps.add(time)
                poses.add(tuple(angles))
            # The exporter writes both endpoints rounded to six decimal places.
            if min(stamps) > 1e-6 or abs(max(stamps)-duration) > 1e-6 or len(poses) < 2:
                return False
        return True
    except (KeyError, ValueError, TypeError, AttributeError, OverflowError):
        return False


def bundle(source, output, native):
    version = list(PACK_VERSION)
    with ZipFile(source) as old, ZipFile(output, "x", ZIP_DEFLATED) as new:
        for name in old.namelist():
            if name == "Install.ps1":
                continue
            source_name = name
            name = name.removeprefix("mods/")
            dest = MOD+name if name.startswith(("resource_packs/", "behavior_packs/")) else name
            if not dest.startswith(MOD) or dest in new.namelist() or ".." in dest.split("/") or "\\" in dest:
                raise ValueError(dest)
            data = old.read(source_name)
            if dest in (MOD+"manifest.json",MOD+"fABsEpicFight.dll"):
                data = (native/dest.split("/")[-1]).read_bytes()
            if dest in (BP+"manifest.json",RP+"manifest.json"):
                pack = json.loads(data)
                pack["header"]["version"] = version
                for module in pack["modules"]:
                    module["version"] = version
                if dest.startswith(BP):
                    pack["dependencies"][0]["version"] = version
                data = json.dumps(pack,indent=2).encode()
            new.writestr(dest,data)
    with ZipFile(output) as z:
        mod = json.loads(z.read(MOD+"manifest.json"))
        behavior = json.loads(z.read(BP+"manifest.json"))
        resource = json.loads(z.read(RP+"manifest.json"))
        if (z.testzip() or mod["version"] != VERSION or mod["platform"]!="client" or
            mod["entry"]!="fABsEpicFight.dll" or mod["name"]!="fABsEpicFight" or
            z.read(MOD+mod["entry"])[:2]!=b"MZ" or
            not valid_pack_pair(behavior, resource) or
            not valid_sword_resources(z) or
            behavior["dependencies"] != [dict(uuid=resource["header"]["uuid"],version=version)] or
            BP+"items/iron_greatsword.json" not in z.namelist() or RP+"entity/player.entity.json" not in z.namelist()):
            raise ValueError("Invalid client package")
        check_progression_export(z.read(MOD+mod["entry"]))
        print(len(z.namelist()),"files under",MOD)
    digest=sha256(output.read_bytes()).hexdigest()
    output.with_suffix(".zip.sha256").write_bytes(f"{digest}  {output.name}\n".encode())
    print(digest)
