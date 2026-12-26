<p align="center">
  <img src="docs/banner.png" width="880" alt="fABs’ Epic Fight">
</p>

Chain weapon attacks, dodge a strike or hold your ground with a timed guard. fABs’ Epic Fight brings action combat to Minecraft Bedrock on Windows through LeviLamina.

[Download a build](https://github.com/fABsonSwitch/EpicFight/releases) · [Installation and controls](https://github.com/fABsonSwitch/EpicFight/blob/feat/combat-runtime/README.md) · [Report an issue](https://github.com/fABsonSwitch/EpicFight/issues)

Use the versions and installation instructions listed with your download. Back up your world before enabling a new build.

## Development

The [combat runtime branch](https://github.com/fABsonSwitch/EpicFight/tree/feat/combat-runtime) contains the current implementation. The notes below describe the earlier test kit on this branch.

Native Windows x64 Minecraft Bedrock 1.26.60.5 port development, referencing Epic Fight 20.15.2.
## Experimental sword combat candidate
The Windows client target pins LeviLamina 26.60.13 and LLVM major 22. Original biped animation clips are bound locally and the native renderer attempts combat-only playback on compatible rigs. The optional host-side targeted sword path defers a normal sword attack until a swept original collider intersects the selected living non-player target, then replays native damage once. Actual Minecraft playback, damage and multiplayer are not verified; this is not a full Epic Fight release. See [test kit quickstart](docs/sword-combat-quickstart.md).
## Assets
Run python tools/convert.py reference/epic-fight-20.15.2-mc1.20.1-forge.jar generated
with the permission-covered original. EFAC is a lossless source-space intermediate, not a Bedrock animation resource. No original assets in this commit. Preserve upstream notices. Do not distribute assets outside permission scope. Upstream: Epic Fight by Antikythera Studios and contributors, https://github.com/Antikythera-Studios/epicfight/tree/5c7f6e796a9ee239ffc59b812e15368a1038c34c.
## Tests
CMake / CTest builds core and ownership/session models. GitHub Windows builds the native combat candidate separately. Neither proves in-game behaviour. Combat timing values in combat.hpp remain provisional. See docs/milestones.md.

## Local testing preparation
Use the successful experimental sword combat test kit from GitHub Actions and follow the [quickstart](docs/sword-combat-quickstart.md). The local preparation script verifies the reference JAR, installs both generated caches and notices, and refuses to overwrite an existing output directory. Pass `--experimental-host-sword` only for disposable-world combat testing; without it damage remains vanilla. Remove `resources/experimental-host-sword.flag` and restart to revert to vanilla damage. Never redistribute generated caches outside permission scope.
 
Automatic rotation preview requires a validated stock-core skeleton and a unique matching hierarchy. Optional custom calibration profiles remain available for known alternate rigs. Actions & Stuff and Smooth Moves retain noncombat animation ownership, subject to live compatibility verification. See [development notes](docs/bedrock-test.md) for limitations and diagnostic details.
