"""Place the client and both packs under LeviLamina's mod discovery root."""
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZipFile, ZIP_DEFLATED

MOD = "mods/fABsEpicFight/"
BP = MOD+"behavior_packs/EpicFight/"
RP = MOD+"resource_packs/EpicFight/"
VERSION = "1.0.1"


def bundle(source, output, native):
    version = [int(n) for n in VERSION.split(".")]
    seen = set()
    directories = set()
    devices = {"con", "prn", "aux", "nul", "conin$", "conout$"}
    devices.update(prefix + digit for prefix in ("com", "lpt")
                   for digit in "123456789¹²³")
    with ZipFile(source) as old, ZipFile(output, "x", ZIP_DEFLATED) as new:
        for name in old.namelist():
            if name == "Install.ps1":
                continue
            dest = MOD+name if name.startswith(("resource_packs/", "behavior_packs/")) else name
            # ZIP names are case-sensitive; the Windows install destination is not.
            parts = dest.split("/")
            key = dest.casefold()
            parents = {"/".join(parts[:i]).casefold()
                       for i in range(1, len(parts))}
            if (not dest.startswith(MOD) or key in seen or key in directories or
                parents.intersection(seen) or
                any(not part or part.endswith((".", " ")) or
                    any(ord(ch) < 32 or ch in '<>:"\\|?*' for ch in part) or
                    part.split(".", 1)[0].rstrip(" ").casefold() in devices
                    for part in parts)):
                raise ValueError(dest)
            seen.add(key)
            directories.update(parents)
            data = old.read(name)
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
            behavior["dependencies"] != [dict(uuid=resource["header"]["uuid"],version=version)] or
            BP+"items/iron_greatsword.json" not in z.namelist() or RP+"entity/player.entity.json" not in z.namelist()):
            raise ValueError("Invalid client package")
        print(len(z.namelist()),"files under",MOD)
    digest=sha256(output.read_bytes()).hexdigest()
    output.with_suffix(".zip.sha256").write_bytes(f"{digest}  {output.name}\n".encode())
    print(digest)


def publish_bundle(source, output, native):
    """Validate a staged client archive before replacing a prior publication."""
    with TemporaryDirectory(dir=output.parent) as work:
        target = Path(work) / output.name
        bundle(source, target, native)
        target.replace(output)
        target.with_suffix(".zip.sha256").replace(output.with_suffix(".zip.sha256"))
