"""Place the client and both packs under LeviLamina's mod discovery root."""
from hashlib import sha256
from math import isfinite
import json
from pathlib import Path
from tempfile import TemporaryDirectory
from struct import unpack_from
from uuid import UUID
from zipfile import ZipFile, ZIP_DEFLATED

MOD = "mods/fABsEpicFight/"
BP = MOD+"behavior_packs/EpicFight/"
RP = MOD+"resource_packs/EpicFight/"
VERSION = "1.0.1"
# Native loadAssets needs the original motion and rig caches to leave observer mode.
# package_client emits these paired motion/rig caches for the full client.
# Native loads them independently; losing one silently disables its path.
CACHE_RESOURCES = {
    "animations.efac": b"EFAC", "armatures.efrg": b"EFRG",
    **{f"{mob}.{ext}": magic for mob in ("mob", "dragon", "wither")
       for ext, magic in (("efac", b"EFAC"), ("efrg", b"EFRG"))},
}
# These are emitted for both stock and articulated clients. Native selects
# resource animation playback from the marker and loads the trail and skill
# registries separately from the original animation caches.
REQUIRED_RESOURCES = (*CACHE_RESOURCES, "upstream-notices.json",
                      "experimental-host-sword.flag", "resource-playback.flag",
                      "trails.txt", "skill_pages.txt")


def valid_cache_header(z, name, magic):
    """Reject wrong format/version, impossible counts and header-only caches.

    The native decoders still validate the complete payload at load time.
    """
    path = MOD + "resources/" + name
    size = z.getinfo(path).file_size
    max_size, max_count = ((64 * 1024 * 1024, 4096) if magic == b"EFAC"
                           else (8 * 1024 * 1024, 128))
    if not 12 < size <= max_size:
        return False
    with z.open(path) as stream:
        header = stream.read(12)
    return (len(header) == 12 and header[:8] == magic + bytes((1, 0, 0, 0))
            and 0 < int.from_bytes(header[8:], "little") <= max_count)


def is_x64_dll(data):
    """Check the PE header contract, not loader compatibility or signing."""
    if len(data) < 64 or data[:2] != b"MZ":
        return False
    pe = int.from_bytes(data[60:64], "little")
    if pe < 64 or pe + 24 > len(data) or data[pe:pe+4] != b"PE\0\0":
        return False
    machine, sections, _, _, _, optional_size, flags = unpack_from("<HHIIIHH", data, pe+4)
    optional = pe+24
    return (machine == 0x8664 and 0 < sections <= 96 and
            flags & 0x2000 != 0 and flags & 0x0002 != 0 and
            optional_size >= 112 and
            optional + optional_size + sections*40 <= len(data) and
            data[optional:optional+2] == b"\x0b\x02")


def valid_sampled_rotation(curve, duration):
    """Check the numeric keyframe format emitted by package_client."""
    if not isinstance(curve, dict) or len(curve) < 2:
        return False
    stamps = set()
    for stamp, angles in curve.items():
        time = float(stamp)
        if (not isfinite(time) or time < 0 or time > duration + 1e-6 or
                time in stamps or not isinstance(angles, list) or
                len(angles) != 3 or
                any(type(v) not in (int, float) or not isfinite(v) for v in angles)):
            return False
        stamps.add(time)
    return True


def valid_sword_resources(z):
    """Require actual resource definitions, not just nonempty placeholder files."""
    try:
        item = json.loads(z.read(BP + "items/iron_greatsword.json"))
        desc = item["minecraft:item"]["description"]
        if (desc["identifier"] != "epicfight:iron_greatsword" or
                desc["menu_category"]["category"] != "equipment"):
            return False
        clips = json.loads(z.read(RP + "animations/epicfight.animation.json"))["animations"]
        for index in (1, 2, 3):
            clip = clips[f"animation.epicfight.sword_{index}"]
            duration = clip["animation_length"]
            bones = clip["bones"]
            if (type(duration) not in (int, float) or not isfinite(duration) or
                    duration <= 0 or not isinstance(bones, dict) or
                    not isinstance(bones.get("rightarm"), dict) or
                    not valid_sampled_rotation(bones["rightarm"].get("rotation"), duration)):
                return False
    except (KeyError, TypeError, ValueError, OverflowError):
        return False
    return True


def pack_identity(pack, module_type):
    """Return the two distinct UUIDs of a generated Bedrock v2 pack.

    A dependency can match the resource header even if the behavior header
    is missing or reuses that UUID. Likewise, an empty or wrong-type module
    cannot load the corresponding items or animations.
    """
    if type(pack.get("format_version")) is not int or pack["format_version"] != 2:
        raise ValueError("Expected a Bedrock v2 pack manifest")
    header = pack["header"]
    modules = pack["modules"]
    if not isinstance(modules, list) or len(modules) != 1 or modules[0]["type"] != module_type:
        raise ValueError("Invalid pack module type or count")
    engine = header["min_engine_version"]
    if (not isinstance(engine, list) or len(engine) != 3 or
            any(type(v) is not int or v < 0 for v in engine)):
        raise ValueError("Invalid pack minimum engine version")
    identities = []
    for raw in (header["uuid"], modules[0]["uuid"]):
        if not isinstance(raw, str):
            raise ValueError("Invalid pack UUID")
        identity = UUID(raw)
        if identity.int == 0 or str(identity) != raw.lower():
            raise ValueError("Invalid pack UUID")
        identities.append(identity)
    return identities


def valid_pack_pair(behavior, resource):
    try:
        identities = pack_identity(behavior, "data") + pack_identity(resource, "resources")
        return len(set(identities)) == 4
    except (KeyError, TypeError, ValueError, AttributeError):
        return False


def bundle(source, output, native, *, jointed=None):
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
        names = set(z.namelist())
        has_jointed = MOD+"resources/jointed.flag" in names
        player_files = {RP+"entity/player.entity.json", RP+"models/entity/epicfight.player.geo.json"}
        # The stock profile must not replace the player entity or model.
        # The jointed profile requires both replacements and its native flag.
        # A differently cased path still replaces the same file on Windows.
        # Require canonical paths for jointed packages, and reject aliases
        # even when no canonical copy exists in a stock package.
        profile_paths = player_files | {MOD+"resources/jointed.flag"}
        profile_keys = {name.casefold() for name in profile_paths}
        actual_profile = {name for name in names if name.casefold() in profile_keys}
        expected_profile = profile_paths if has_jointed else set()
        if ((jointed is not None and jointed != has_jointed) or
                actual_profile != expected_profile or
                any(z.getinfo(name).file_size == 0 for name in actual_profile)):
            raise ValueError("Invalid client player profile")
        if (z.testzip() or mod["version"] != VERSION or mod["platform"]!="client" or
            mod.get("type") != "native" or
            any(MOD+"resources/"+name not in z.namelist() or
                z.getinfo(MOD+"resources/"+name).file_size == 0
                for name in REQUIRED_RESOURCES) or
            any(not valid_cache_header(z, name, magic)
                for name, magic in CACHE_RESOURCES.items()) or
            mod["entry"]!="fABsEpicFight.dll" or mod["name"]!="fABsEpicFight" or
            not is_x64_dll(z.read(MOD+mod["entry"])) or
            not valid_pack_pair(behavior, resource) or
            behavior["dependencies"] != [dict(uuid=resource["header"]["uuid"],version=version)] or
            not valid_sword_resources(z)):
            raise ValueError("Invalid client package")
        print(len(z.namelist()),"files under",MOD)
    digest=sha256(output.read_bytes()).hexdigest()
    output.with_suffix(".zip.sha256").write_bytes(f"{digest}  {output.name}\n".encode())
    print(digest)


def publish_bundle(source, output, native, *, jointed=None):
    """Validate a staged client archive before replacing a prior publication."""
    with TemporaryDirectory(dir=output.parent) as work:
        target = Path(work) / output.name
        bundle(source, target, native, jointed=jointed)
        target.replace(output)
        target.with_suffix(".zip.sha256").replace(output.with_suffix(".zip.sha256"))
