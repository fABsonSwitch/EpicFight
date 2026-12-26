"""Assemble a Windows server ZIP from the published packs and a server-only build."""
import hashlib
import json
from pathlib import Path
import sys
from zipfile import ZipFile, ZIP_DEFLATED

ROOT = Path(__file__).resolve().parents[1]
MOD = "mods/fABsEpicFight/"
CLIENT = "e0d931e3d19c2dc783a8ca2762ad3a41d1624c91cbfd3976895df886fc0ea286"


# Distinct IDs prevent a cached local-host pack from masking the server rig.
PACKS = {
    "resource": ("658d848b-cfd8-4511-9f2e-d22c6da4dcdf", "95fcbdf8-e3c5-444e-9c20-1f09abaafcc0"),
    "behavior": ("78e05f17-5898-4b42-a775-645780b52928", "2d92c60e-35e1-448b-b65b-e31d95c28309"),
}


def server_file(path, data):
    if path == "resource_packs/EpicFight/entity/player.entity.json":
        entity = json.loads(data)
        scripts = entity["minecraft:client_entity"]["description"]["scripts"]["pre_animation"]
        original = next(i for i, v in enumerate(scripts) if v.startswith("v.ef_equipment = (v.ef_combat"))
        scripts[original] = ("v.ef_equipment = (v.ef_server_until ?? 0) > q.life_time "
                             "&& q.is_alive && !q.is_spectator;")
        return json.dumps(entity, separators=(",", ":")).encode()
    for kind, (pack_id, module_id) in PACKS.items():
        if path == f"{kind}_packs/EpicFight/manifest.json":
            doc = json.loads(data)
            doc["header"]["uuid"] = pack_id
            doc["header"]["name"] += " (Dedicated)"
            doc["modules"][0]["uuid"] = module_id
            if kind == "behavior":
                doc["dependencies"][0]["uuid"] = PACKS["resource"][0]
            return json.dumps(doc).encode()
    return data


def package(client: Path, output: Path):
    if hashlib.sha256(client.read_bytes()).hexdigest() != CLIENT:
        raise ValueError("Expected the published EpicFight-client-windows-x64.zip v1.0.0")
    native = ROOT / "server/bin/fABsEpicFight"
    manifest = json.loads((native / "manifest.json").read_bytes())
    for key, expected in dict(platform="server", name="fABsEpicFight", version="1.0.0",
                              entry="fABsEpicFight.dll").items():
        if manifest.get(key) != expected:
            raise ValueError(f"Wrong server manifest {key}")
    output.mkdir(parents=True, exist_ok=True)
    target = output / "EpicFight-server-windows-x64.zip"
    with ZipFile(client) as source, ZipFile(target, "w", ZIP_DEFLATED, compresslevel=7) as dest:
        if source.read(MOD + manifest["entry"]) == (native / manifest["entry"]).read_bytes():
            raise ValueError("Client binary detected")
        for filename in ["manifest.json", manifest["entry"]]:
            dest.write(native / filename, MOD + filename)
        for filename in ["icon.png", "resources/armatures.efrg", "resources/animations.efac",
                         "resources/upstream-notices.json"]:
            dest.writestr(MOD + filename, source.read(MOD + filename))
        for path in source.namelist():
            if path.startswith(("behavior_packs/EpicFight/", "resource_packs/EpicFight/",
                                MOD + "resources/visuals-21.17.3.1/")):
                dest.writestr(path, server_file(path, source.read(path)))
        for kind in ["behavior", "resource"]:
            header = json.loads(dest.read(f"{kind}_packs/EpicFight/manifest.json"))["header"]
            entry = {"pack_id": header["uuid"], "version": header["version"]}
            dest.writestr(f"activation/world_{kind}_packs.json", json.dumps([entry], indent=2))
        dest.write(ROOT / "server/README.md", "SERVER.md")
    with ZipFile(target) as check:
        if check.testzip() or len(check.namelist()) != len(set(check.namelist())):
            raise ValueError("Invalid archive")
    digest = hashlib.sha256(target.read_bytes()).hexdigest()
    target.with_suffix(".zip.sha256").write_text(f"{digest}  {target.name}\n", encoding="ascii")
    print(target, digest)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit("Usage: package_server.py CLIENT_ZIP OUTPUT_DIRECTORY")
    package(Path(sys.argv[1]), Path(sys.argv[2]))
