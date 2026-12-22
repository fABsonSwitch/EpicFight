# Java parity

The target is Epic Fight 20.15.2 for Forge 1.20.1. [Reference inventory](reference.csv) covers 2,406 paths and translation keys across both releases. Entries include class names and data records, so their count cannot measure gameplay completion. Registry construction, config defaults and code-only mechanics still require individual review.

| Feature | Java reference and default | Bedrock path | Evidence | Status |
|---|---|---|---|---|
| Three sword attacks | [Source phases](sword-reference.md), basis 1.6 | Host melee combat, targeted_sword.hpp | host_sword and rigTests | Partial |
| Sprint strike | [Java registry](https://github.com/Antikythera-Studios/epicfight/blob/5c7f6e796a9ee239ffc59b812e15368a1038c34c/src/main/java/yesman/epicfight/gameasset/Animations.java#L897), 0.15–0.25 seconds, recovery 0.65 | Host melee combat | host_sword tested ticks 4–5 and 13, two live hits on tick 4 | Partial, local root motion and 1.1× damage hook |
| Early input | ControlEngine.reserveKey, 8 ticks | One integrated host intent | host_sword tests coalescing, expiry and equipment change | Partial |
| Walk and run | biped/living/walk and run, 0.7833 and 0.5333 seconds | Weapon movement | weapons tests motion transitions and attack priority | Partial, fixed playback speed |
| Blade collision | ColliderPreset.SWORD, three oriented boxes, one strike for each of six vanilla swords | Native host, sword_sweep.hpp | SAT and world tests, one observed health drop in beta 1 | Partial |
| Local poses | 376 clips, 7,408 tracks, 35,181 keys | Attack animations, stock_preview.hpp | All clips read, four sword clips sampled on 20 joints | Partial |
| Player layers | Bedrock-specific | 17, 22 and 26 bones | stock_preview tests | Partial, beta 3 resource clips visible in third person |
| Roll and parry | Roll costs 4, reference parry window 8 ticks | Portable core | No live input binding | Simulated |
| Weapon styles | [Weapon reference](weapons-reference.md) | Native host and weapon pack | 27 combo records, 108 motion mappings, 65 attack windows tested | Partial |
| Skill effects and progression | 42 skill parameter records | No live skill book, loadout or unlock handling | See CSV | Missing |
| Death, stamina, dodge, guard, stun, armor formulas | Java combat and skill classes | Native vanilla rules where available | No verified Java state machine in game | Missing |
| Mob AI and boss attacks | Entity classes and animation paths | Diagnostic capture only | No behavioral tests | Missing |
| Lock-on, camera, HUD, tutorials, commands and localization | Translation keys and client classes | F8 settings only | Four local controls | Missing |
| Observer playback and dedicated server | Network classes | Integrated host only | No second client | Missing |

At fixed 20 Hz, attack one can contact on ticks 1–2, attacks two and three on ticks 2–3. Recovery gates are 8, 8 and 12 ticks. The current timeout is 16 ticks. Source speed scaling, animation transitions and the exact selection policy remain open. Copper swords are a Bedrock extension. Untargeted acquisition is limited to monsters. Targeted swings keep the selected target.

## Dash and sword audio

[DashAttackAnimation](https://github.com/Antikythera-Studios/epicfight/blob/5c7f6e796a9ee239ffc59b812e15368a1038c34c/src/main/java/yesman/epicfight/api/animation/types/DashAttackAnimation.java) locks movement and gives dash strikes a 1.1× damage modifier and 1.4× impact modifier. Beta 7 applies horizontal root motion on the integrated client. The actor supplies world travel to the contact sweep. The original collider dimensions are unchanged. Close targets shorten the lunge using their width and the initial aim. Java's continuous target tracking, impact and stun system, attack speed scaling and camera turning lock remain open. The native damage hook depends on Bedrock calling the damage calculator during the replay.

The resource pack includes the original whoosh and three variants each of blade and blunt impacts. The integrated host queues one sound at the start of the attack window and another after native hit acceptance. The local client plays the queued events. No remote playback is implemented.

## Player skeleton

The Forge biped has 20 joints. The stock exporter samples them and writes nine Bedrock rotation channels. It reduces the shoulder-to-wrist and hip-to-ankle chains to one rigid segment each. Weapon orientation survives this projection, but wrist position can drift when the elbow bends.

A separate player rig would need upper and lower limbs, matching skin and sleeve geometry, and tool bones parented to the forearms. First-person arms and weapons would need the same pose and camera transform. Classic skins, slim skins and armor each need visual checks. This rig is not included in beta 11.

## First-person rendering

The [Forge renderer](https://github.com/Antikythera-Studios/epicfight/blob/5c7f6e796a9ee239ffc59b812e15368a1038c34c/src/main/java/yesman/epicfight/client/renderer/FirstPersonRenderer.java) samples the player's first-person pose, calculates armature transforms and draws the animated mesh. Forge exposes separate settings for the first-person model and camera movement. The Bedrock test samples the source Tool_R matrix and sword trail endpoints, projects the blade into the held-item pass and uses each forearm transform to estimate the wrist. The first-person controller requests arm visibility for supported items. The tester still saw no hands in beta 9. Beta 9 keeps the arm pose active while the weapon is equipped. Bedrock uses rigid limbs and different offsets. This is a view adaptation. Full Java skinning, sleeves, armor and camera integration remain open.

## Reference comparison

Run `python tools/inventory.py <forge.jar> <neoforge.jar>` from the root. Both input hashes are pinned in that script. For skill and equipment parameters the CSV compares parsed JSON. Other resources compare bytes with normalized line endings. Classes and translation keys compare presence only. Paths can move across versions, especially recipes.

- Forge includes 18 entity rig files, 14 usable armatures and 158 metadata records. Seven tracks have non-increasing times. Preserve the original data during conversion.
- NeoForge 21.17.3.1 adds six emote clips and equip_item, ten metadata records, and weapon definitions for bokken and mace. The existing 376 clip files match after line-ending normalization.
- The newer release has 43 skill parameter files. It adds air_slash (cost 2) and combo_attacks and removes the basic_attack path. Changed records include berserker, death_harvest, emergency_escape, endurance, forbidden_strength, hypervitality, stamina_pillager, swordmaster and technician. The CSV lists both sets of values. No NeoForge overrides ship in the Forge profile.

The [pinned Java revision](https://github.com/Antikythera-Studios/epicfight/tree/5c7f6e796a9ee239ffc59b812e15368a1038c34c) agrees with the extracted sword phases. Whole-release source equivalence is unverified.
