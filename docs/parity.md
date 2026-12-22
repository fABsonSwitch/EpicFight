# Java parity

The target is Epic Fight 20.15.2 for Forge 1.20.1. [Reference inventory](reference.csv) covers 2,406 paths and translation keys across both releases. Entries include class names and data records, so their count cannot measure gameplay completion. Registry construction, config defaults and code-only mechanics still require individual review.

| Feature | Java reference and default | Bedrock path | Evidence | Status |
|---|---|---|---|---|
| Three sword attacks | [Source phases](sword-reference.md), basis 1.6 | Host sword combat, targeted_sword.hpp | host_sword and rigTests | Partial |
| Blade collision | ColliderPreset.SWORD, three oriented boxes, one strike for each of six vanilla swords | Native host, sword_sweep.hpp | SAT and world tests, one observed health drop in beta 1 | Partial |
| Local poses | 376 clips, 7,408 tracks, 35,181 keys | Attack animations, stock_preview.hpp | All clips read, three sword clips sampled on 20 joints | Partial |
| Player layers | Bedrock-specific | 17, 22 and 26 bones | stock_preview tests | Partial, two live layers resolved but no visible change in beta 2 |
| Roll and parry | Roll costs 4, reference parry window 8 ticks | Portable core | No live input binding | Simulated |
| Weapon styles | [Weapon reference](weapons-reference.md) | Weapon preview catalog | 27 combo records, 108 motions, 15 skill references | Partial |
| Skill effects and progression | 42 skill parameter records | No live skill book, loadout or unlock handling | See CSV | Missing |
| Death, stamina, dodge, guard, stun, armor formulas | Java combat and skill classes | Native vanilla rules where available | No verified Java state machine in game | Missing |
| Mob AI and boss attacks | Entity classes and animation paths | Diagnostic capture only | No behavioral tests | Missing |
| Lock-on, camera, HUD, tutorials, commands and localization | Translation keys and client classes | F8 settings only | Two local controls | Missing |
| Observer playback and dedicated server | Network classes | Integrated host only | No second client | Missing |

At fixed 20 Hz, attack one can contact on ticks 1–2, attacks two and three on ticks 2–3. Recovery gates are 8, 8 and 12 ticks. The current timeout is 16 ticks. Source speed scaling, animation transitions and the exact selection policy remain open. Copper swords are a Bedrock extension. Untargeted acquisition is limited to monsters. Targeted swings keep the selected target.

## Reference comparison

Run `python tools/inventory.py <forge.jar> <neoforge.jar>` from the root. Both input hashes are pinned in that script. For skill and equipment parameters the CSV compares parsed JSON. Other resources compare bytes with normalized line endings. Classes and translation keys compare presence only. Paths can move across versions, especially recipes.

- Forge includes 18 entity rig files, 14 usable armatures and 158 metadata records. Seven tracks have non-increasing times. Preserve the original data during conversion.
- NeoForge 21.17.3.1 adds six emote clips and equip_item, ten metadata records, and weapon definitions for bokken and mace. The existing 376 clip files match after line-ending normalization.
- The newer release has 43 skill parameter files. It adds air_slash (cost 2) and combo_attacks and removes the basic_attack path. Changed records include berserker, death_harvest, emergency_escape, endurance, forbidden_strength, hypervitality, stamina_pillager, swordmaster and technician. The CSV lists both sets of values. No NeoForge overrides ship in the Forge profile.

The [pinned Java revision](https://github.com/Antikythera-Studios/epicfight/tree/5c7f6e796a9ee239ffc59b812e15368a1038c34c) agrees with the extracted sword phases. Whole-release source equivalence is unverified.
