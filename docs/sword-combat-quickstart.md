# Client test build

Use Windows x64, LLVM 22, Visual Studio C++ tools, xmake 3.1.3, CMake and Python 3.13. From the source root run the following in a developer shell.

```powershell
cmake -S . -B build/core -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/core
ctest --test-dir build/core --output-on-failure
xmake f -m release -a x64 --target_type=client -y
xmake -y
python tools/package_client.py reference/epic-fight-20.15.2-mc1.20.1-forge.jar
Get-FileHash build/EpicFight-client-windows-x64.zip
```

Skill Trees 1.0.3 requests progression API v1. Keep the existing callbacks in order and append new ones after `treeRequested`. The client build checks the interface and all 23 skill bindings. Packaging uses `llvm-readobj` or Visual Studio's `dumpbin` to check that the DLL in the ZIP exports `EpicFight_GetApi`. Before publishing a new client, open both trees and confirm that a newly equipped skill survives a world reload.

To build the jointed player locally, add `--player path/to/player.entity.json` to the packaging command with a matching vanilla client definition. Add `--slim` for three-pixel arms. Keep the generated client definition local. The default command builds the stock profile.

To compare the weapon art from Minecraft 1.21.1, add `--visuals path/to/epic-fight-21.17.3.1-mc1.21.1-neoforge.jar`. The packager verifies the second JAR and uses its inventory art, held sprites and display dimensions. This also includes the six emotes. Use `--emotes path/to/epic-fight-21.17.3.1-mc1.21.1-neoforge.jar` for emotes with Forge weapon art. Either profile works with stock or jointed players. The Forge JAR still supplies the gameplay data.

To check the attack timings, put the JDK tool `javap` on your path or pass its location with `--javap`. Use a pack built from this checkout. You can supply several ZIP paths to compare both rigs.

```powershell
python tools/check_attack_timing.py reference/epic-fight-20.15.2-mc1.20.1-forge.jar build/EpicFight-client-windows-x64.zip
```

This compares the Java transition, anticipation, first damage window, recovery and final key time with the native definitions. It checks the opening hold, release mode and endpoint of each exported body and first-person track. It cannot measure how long the game actually displays a pose.

The packager checks the original Forge hash, generates both caches and includes their notices. The checksum is beside the ZIP. The resource pack must be activated in the test world. Only package assets you have permission to convert and distribute.

For native diagnostics without the resource pack, in the separate GitHub Actions kit use `python tools/prepare_local.py path/to/forge.jar native local-mod --experimental-host-sword`. Copy the resulting folder to `mods/fABsEpicFight`. A code-only DLL without a usable rig leaves combat alone.

## Smoke test

1. Follow the [installation instructions](../README.md). Confirm preflight, menu registration and host swing support in the log.
2. In a disposable stock world spawn a zombie in shade. Look at your player from behind. Use an iron sword three times at 0.5 second intervals. Compare the pose, contact tick and health for each action. A target removed on death may log -1.
3. Repeat out of range, through a wall, with two targets and after switching items. Check that missed or cancelled swings cause no damage. Mine and open a door. Disable host combat and repeat with vanilla damage.
4. Walk, sprint, strike while sprinting and stop. Check that sword_4 plays during the dash and the player returns to idle. Switch to first person and check that both wrists follow the attack and no hands remain on screen afterward. Rapidly click air. Only accepted attacks should sound. Check the arms and movement toggles individually.
5. Close the client to flush the log. Compare `EPIC_PLAYBACK` (resource pack) or `EPIC_WEAPON_POSE_WRITTEN` (native), `EPIC_HOST_SWORD_REQUEST` and `EPIC_HOST_SWORD_CONTACT`. A pose write alone cannot establish a visible animation.
