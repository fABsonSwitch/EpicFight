"""Place the client and both packs under LeviLamina's mod discovery root."""
from hashlib import sha256
import json
from pathlib import Path
import re
import shutil
import subprocess
from tempfile import TemporaryDirectory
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
            behavior["dependencies"] != [dict(uuid=resource["header"]["uuid"],version=version)] or
            BP+"items/iron_greatsword.json" not in z.namelist() or RP+"entity/player.entity.json" not in z.namelist()):
            raise ValueError("Invalid client package")
        check_progression_export(z.read(MOD+mod["entry"]))
        print(len(z.namelist()),"files under",MOD)
    digest=sha256(output.read_bytes()).hexdigest()
    output.with_suffix(".zip.sha256").write_bytes(f"{digest}  {output.name}\n".encode())
    print(digest)
