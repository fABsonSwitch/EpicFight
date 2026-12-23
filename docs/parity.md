# Java parity

Combat rules use Epic Fight 20.15.2 for Forge 1.20.1. The camera, HUD, weapon visuals and demonstrated skills use 21.17.3.1 for NeoForge 1.21.1 as the visual reference. [Reference inventory](reference.csv) covers 2,406 paths and translation keys across both releases. Entries include class names and data records, so their count cannot measure gameplay completion. Registry construction, config defaults and code-only mechanics still require individual review.

| Feature | Java reference and default | Bedrock path | Evidence | Status |
|---|---|---|---|---|
| Survival wear | SwordItem and DiggerItem | One durability roll for Epic Fight weapons on confirmed melee hits, ordinary tool wear for axes | Iron sword and dagger each lost one point, iron axe lost two | Partial, breakage and Unbreaking need checks |
| Melee enchantments | Forge WeaponItem, tier values, DamageEnchantment and CombatRules | Weapon item components, host attack and Protection calculation | Iron sword Sharpness V and iron dagger Smite IV on husks in Survival | Partial, Bane, Protection, enchanted skills and secondary effects need live checks |
| Three sword attacks | [Source phases](sword-reference.md), basis 1.6 | Host melee combat, targeted_sword.hpp | host_sword and rigTests | Partial |
| Sprint strike | [Java registry](https://github.com/Antikythera-Studios/epicfight/blob/5c7f6e796a9ee239ffc59b812e15368a1038c34c/src/main/java/yesman/epicfight/gameasset/Animations.java#L897), 0.15–0.25 seconds, recovery 0.65 | Host melee combat | Beta 48 host_sword tests contact on ticks 6–7 and recovery on tick 15 | Partial, local root motion and 1.1× damage hook |
| Dagger opener | Forge dagger_auto1, recovery 0.25 s, duration 0.65 s | Local host, follow-through and style reset | Beta 48 host_sword checks ticks 6 and 14, movement, guard, switching style and chaining | Partial, beta 38 returned to idle in 0.648 and 0.656 s. Offhand height differs |
| Early input | ControlEngine.reserveKey, 8 ticks | Live client drops early presses | host_sword tests the stricter gate and the separate reserve logic | Intentional difference |
| Bare hands and glove | Animations.FIST_AUTO1–3, FIST_DASH at fixed speed | Everyday movement for empty hands, host combat for glove | host_sword covers both empty item IDs, glove, dash, air and mining | Partial, first-person wrist alignment unverified |
| Walk and run | biped/living/walk and run, 0.7833 and 0.5333 seconds | Weapon movement | weapons tests motion transitions and attack priority | Partial, fixed stride speed, automatic transition times |
| Attack transitions | Forge Animations registry and last source key | Body and first-person controllers | [Timing check](sword-combat-quickstart.md) passed all 70 entries and 140 motions per rig in beta 51. [Dagger playback](compatibility.md#dagger-timing) measured in game | Partial, other transitions still need live comparison |
| Blade collision | ColliderPreset and Animations joint assignments | Native host, sword_sweep.hpp | 95 family and attack combinations, 70 attack clips, dash hit grid at four headings | Partial |
| Vanilla tool grips | Right-hand tool joint and held item layer | Articulated player, 28 tool variants | Iron axe in hand on the first-person opener, diamond pickaxe only partly visible | Partial, check full arc, third person, idle and ordinary mining |
| Local poses | 376 clips, 7,408 tracks, 35,181 keys | Attack animations, stock_preview.hpp | All clips read, four sword clips sampled on 20 joints | Partial |
| Player layers | Bedrock-specific | 17, 22 and 26 bones | stock_preview tests | Partial, beta 3 resource clips visible in third person |
| Elbows and knees | Hand_R/L and Leg_R/L | Optional [player rig](player-motion.md) | Wrist parenting, split UVs, joint coverage at 360 angles and sampled source curves | Partial, beta 46 slim dagger, greatsword and roll checks showed closed joints, including the front knee and hip. A color line remains at the waist. Classic model, other angles and clothing in motion pending |
| Guard | GuardSkill, 0.6 penalty increment per hit | Local host, right mouse | Frontal, rear, break and recovery tests in weapons | Partial, no unlocks, custom impact or controller bindings |
| Roll | Forge DodgeSkill, DodgeAnimation, roll.json and PlayerPatch.getModifiedStaminaConsume | Left Alt, local host | Direction tests, shared stamina, collision cap, [source curve measurements](compatibility.md#roll) | Partial, measured forward travel and attacks after recovery in Creative. Backward input, damage and visuals pending |
| Parry | Reference parry window 8 ticks | Portable core | No live input binding | Simulated |
| Weapon styles | [Weapon reference](weapons-reference.md) | Native host and weapon pack | 27 combo records, 108 motion mappings, 65 attack windows tested | Partial |
| Weapon art | Forge 20.15.2 and optional NeoForge 21.17.3.1 | [Build profiles](compatibility.md#weapon-visuals) | Inventory art, closed edges and grip pivots checked offline | Partial |
| Liechtenauer | Forge LiechtenauerSkill, ControlEngine and ServerPlayerPatch | Longsword, hold Mouse 1 or assign a separate control | Gesture, charge, Ochs chain, deflection window, duration and refund tests | Partial, Creative activation, countdown and first Ochs strike confirmed in beta 40. Survival and shared button pending |
| Attack transitions | ActionAnimation link, clip endpoints | Both player controllers | [Link timing](sword-reference.md#entering-an-attack) and 138 first- and third-person timelines | Partial, visual continuity and edge cases pending |
| The Guillotine | Forge Animations and EpicFightSkills, 24 charge | Axe, innate binding | One target on tick 18, recovery tick 25. Six Coord keys and fixed speed across axe tiers | Partial, 40% bypass verified with iron axe. Impact, long stun, enchantments and Survival pending |
| Sweeping Edge | Forge Animations and EpicFightSkills, 24 charge | Single vanilla sword, innate binding | Contact ticks 6–8 and recovery tick 18 at speed 1. Three targets per sweep | Partial, 20% bypass verified with iron sword. Stun, impact, enchantments and Survival pending |
| Steel Whirlwind | SteelWhirlwindSkill, 60 charge, three contact phases | Greatsword, innate skill binding | [Beta 47 short charge](compatibility.md#steel-whirlwind) and phase tests for charge ticks 7 through 30 | Partial, full charge, multiple targets, Survival, stagger and effects pending |
| Eviscerate | Forge EviscerateSkill, Animations and ExtraDamageInstance | Single dagger, same binding as Liechtenauer | Beta 41 hit twice at 1.55, 1.8, 2.15 and 2.7 blocks. A lethal stab ended the skill. [Measurements](compatibility.md#eviscerate) | Partial, travel, stun, armor and Survival pending |
| Other weapon innate skills | [Skill catalog and related clips](weapons-reference.md#weapon-skills) | Java reference reader | Both pinned JARs checked. Equipment changes alone cannot prove activation | Missing in game |
| Skill effects and progression | 42 skill parameter records | No live skill book, loadout or unlock handling | See CSV | Missing |
| Weapon damage and armor | Forge PlayerPatch.attack, MixinLivingEntity.getDamageAfterArmorAbsorb, CombatRules | Integrated host, armor_damage.hpp | [Beta 52 damage measurements](compatibility.md#armor-and-damage) for iron sword, The Guillotine and Sweeping Edge | Partial, [Survival samples](compatibility.md#beta-53--survival-melee) cover three weapons. Other entity types and enchantments pending |
| Death, stamina modifiers and stun | Java combat and skill classes | Native vanilla rules where available | No verified Java state machine in game | Missing |
| Mob AI and boss attacks | Entity classes and animation paths | Diagnostic capture only | No behavioral tests | Missing |
| Focus and lock-on | NeoForge EpicFightCameraAPI, TargetIndicator | F8 → Targeting, local mobs only | Camera ray, direction, projection bounds, snapping and wrapped turn tests. [Target selection and death tests through beta 30](compatibility.md#targeting-and-controls) | Partial, [first-person and rear switching, death and release](compatibility.md#beta-55--lock-on). [Red outline on adult, baby and armored husks](compatibility.md#beta-56--target-outline). Moving targets, front-facing tracking, partial cover and exact equipment outlines pending |
| Combat mode | NeoForge switch_mode on Mouse 4, camera_auto_switch false | Local host, F8 → Controls and Switch perspective | Config migration tests preserve custom Mouse 4 assignments | Partial, live switch and automatic mode rules pending |
| Input bindings | EpicFightKeyMappings | F8 → Controls | Ten keyboard or mouse choices, duplicate swap, reset and migration tests | Partial, vanilla attack remains active. No gamepad or touch bindings |
| Mob health bars | NeoForge HealthBar and Factions | Local host, F8 → Targeting | Four visibility rules, 20-block cutoff, texture tests and [local damage test](compatibility.md#targeting-and-controls) | Partial. Particle rendering, status icons, absorption and faction coverage need comparison |
| Outline, tutorials, commands and localization | Java client classes | Native highlight request, fallback lock marker | No verified silhouette | Missing |
| Observer playback and dedicated server | Network classes | Integrated host only | No second client | Missing |

At 20 Hz and speed 1, the sword opener can hit during the link on ticks 1–2 or in the clip on ticks 3–4. A target can only be hit once per strike. Attacks two and three can contact on ticks 4–5. Recovery gates are 10, 10 and 14 ticks. The combo expires after 16 ticks in which another basic attack is available. Holding a direction can move the player between attacks. The default Java rule stiffComboAttacks locks walking from the start of a basic strike to its recovery point. The animation can still move the player forward. Bedrock applies that travel on the integrated host and local player. Exact travel, transitions and target selection still need comparison in game. Copper swords are a Bedrock extension. Untargeted acquisition is limited to monsters. An aimed swing first checks the selected target and can acquire a monster if that check fails.

## Dash and sword audio

[DashAttackAnimation](https://github.com/Antikythera-Studios/epicfight/blob/5c7f6e796a9ee239ffc59b812e15368a1038c34c/src/main/java/yesman/epicfight/api/animation/types/DashAttackAnimation.java) locks movement and gives dash strikes a 1.1× damage modifier and 1.4× impact modifier. Beta 7 applies horizontal root motion on the integrated client. The actor supplies world travel to the contact sweep. The original collider dimensions are unchanged. Close targets shorten the lunge using their width and the initial aim. Java's continuous target tracking, impact and stun system, attack speed scaling and camera turning lock remain open. The native damage hook depends on Bedrock calling the damage calculator during the replay.

The resource pack includes the original whoosh and three variants each of blade and blunt impacts. The integrated host queues one sound at the start of the attack window and another after native hit acceptance. The local client plays the queued events. No remote playback is implemented.

## Player skeleton

The Forge biped has 20 joints. The stock exporter samples them and writes nine Bedrock rotation channels. It reduces the shoulder-to-wrist and hip-to-ankle chains to one rigid segment each. Weapon orientation survives this projection, but wrist position can drift when the elbow bends.

The optional [articulated profile](player-motion.md) splits the arms, legs and clothing at the elbow and knee and parents the tool sockets to the forearms. The original test instance uses the slim profile. Classic skins, armor and motion across camera angles still need checks.

## First-person rendering

The [Forge renderer](https://github.com/Antikythera-Studios/epicfight/blob/5c7f6e796a9ee239ffc59b812e15368a1038c34c/src/main/java/yesman/epicfight/client/renderer/FirstPersonRenderer.java) samples the player's first-person pose, calculates armature transforms and draws the animated mesh. Forge exposes separate settings for the first-person model and camera movement. The Bedrock pack samples both tool joints, with a left wrist fallback when a clip hides the offhand item. It applies the resulting motions to the skin arms. The held mesh follows the equipped slot with a separate viewing angle for the blade, pole or glove. The player controller also offers an empty-handed torso and legs. The camera, elbow deformation, skinning, armor and weapon offsets still need direct comparison against Java.

## Reference comparison

Run `python tools/inventory.py <forge.jar> <neoforge.jar>` from the root. Both input hashes are pinned in that script. For skill and equipment parameters the CSV compares parsed JSON. Other resources compare bytes with normalized line endings. Classes and translation keys compare presence only. Paths can move across versions, especially recipes.

- Forge includes 18 entity rig files, 14 usable armatures and 158 metadata records. Seven tracks have non-increasing times. Preserve the original data during conversion.
- NeoForge 21.17.3.1 adds six emote clips and equip_item, ten metadata records, and weapon definitions for bokken and mace. The existing 376 clip files match after line-ending normalization.
- The newer release has 43 skill parameter files. It adds air_slash (cost 2) and combo_attacks and removes the basic_attack path. Changed records include berserker, death_harvest, emergency_escape, endurance, forbidden_strength, hypervitality, stamina_pillager, swordmaster and technician. The CSV lists both sets of values. No NeoForge overrides ship in the Forge profile.

The [pinned Java revision](https://github.com/Antikythera-Studios/epicfight/tree/5c7f6e796a9ee239ffc59b812e15368a1038c34c) agrees with the extracted sword phases. Whole-release source equivalence is unverified.
