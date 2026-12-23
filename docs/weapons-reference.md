# Weapons

Epic Fight 20.15.2 defines five tiered weapon families. Each has wooden, stone, iron, golden, diamond and netherite versions. The glove, bokken and uchigatana bring the total to 33. The pack includes 26 crafting table recipes and five smithing upgrades. The source includes no crafting recipe for the bokken or uchigatana. Use Creative for those two.

| Weapon | Base attack speed | Basic chain | Style |
|---|---:|---:|---|
| Dagger | 2.4 | 3 or 4 | One dagger or two |
| Greatsword | 0.95–1.15 | 2 | Two hands |
| Longsword | 1.2 | 3 | Two hands by default |
| Spear | 1.2 | 1 or 2 | One hand with a shield |
| Tachi | 1.2 | 3 | Two hands |
| Bokken | 1.6 | 3 | Sword |
| Glove | 4.0 | 3 | Fist |
| Uchigatana | 2.0 | 3 | Drawn |

Speeds are Java attribute values. The individual animation phases determine when the next attack starts. A combo may accept the next input before its previous clip finishes.

## Weight

A standing player's base weight is about 40. Equipped armor contributes the following values from the Forge item capability files.

| Armor | Helmet | Chest | Leggings | Boots | Full set added weight |
|---|---:|---:|---:|---:|---:|
| Leather | 1 | 3 | 2 | 1 | 7 |
| Gold | 4 | 10 | 6 | 2 | 22 |
| Chainmail | 4 | 10 | 8 | 2 | 24 |
| Iron | 6 | 18 | 15 | 6 | 45 |
| Diamond | 9 | 24 | 18 | 9 | 60 |
| Netherite | 9 | 25 | 19 | 9 | 62 |

The host applies the default 100% weight penalty above 40. A dagger's attack speed drops from 2.4 to 2.0 in full diamond. The effect on a greatsword is smaller. Custom armor weights, stamina costs and stun resistance remain open.

## Simulated reach

The rig test sweeps each attack against a stationary, upright target 0.6 blocks wide and 1.8 blocks tall. Target centers sit 0.5 to 7 blocks from the start, in quarter-block increments. Each test uses the original source travel at normal clip speed and checks all four cardinal headings. These results include forward motion. Obstacles, live movement, the selected target and the attack phase can change the actual contact distance.

| Opening attack | Farthest sampled contact in blocks |
|---|---:|
| Glove | 2.00 |
| Sword or bokken | 2.25 |
| Dagger | 2.50 |
| Tachi | 3.00 |
| Longsword or uchigatana | 3.25 |
| Greatsword | 3.75 |
| Two-handed spear | 4.00 |

The second greatsword and uchigatana strikes missed some close positions in this simulation. Their later arcs reached farther. Direct comparison with Java at those positions is pending.

## Coverage

The registry covers 29 style records, 108 movement assignments and 91 attack and skill clips, including 68 basic attacks. Java's hoe opener reuses sword_auto1 and the dual-dagger air slash reuses sword_dual_airslash. Both aliases are explicit in [Animations.java](https://github.com/Antikythera-Studios/epicfight/blob/5c7f6e796a9ee239ffc59b812e15368a1038c34c/src/main/java/yesman/epicfight/gameasset/Animations.java).

Forge starts the player at one strike. ItemCapabilityReloadListener reads the weapon’s max_strikes value as an addition. Sweeping Edge adds one more. The local host keeps an independent list of victims for each phase and gives priority to the eligible selected target. Additional targets must be visible monsters in the swept volume.

| Weapon or style | Distinct targets per phase |
|---|---:|
| Fists, tools, glove, single dagger | 1 |
| Vanilla sword, dual daggers, one-handed spear, uchigatana | 2 |
| Tachi, longsword, Sweeping Edge | 3 |
| Two-handed spear, trident | 4 |
| Greatsword, Steel Whirlwind | 5 |

A trident has three grounded strikes. Its dash, airborne and mounted attacks use the spear animations. The base attack speed is 1.1 and an unmodified player deals 9 damage before armor. Impaling adds 2.5 per level against aquatic mobs. With Channeling, the innate skill spends 50 charge on a thrust and up to three lightning strikes. The lightning event is independent of blade contact. A storm can start only when weather cycling is enabled.

Riptide spends 50 charge on Tsunami. In the rain or water, aim up or down to direct the longer attack. The active contact window ends at 0.65 seconds on the reinforced pass and 1.0 second on the dry pass.

With Loyalty, build 40 charge and use the innate skill while the trident is still flying out. Everlasting Allegiance spins the trident in place for ten ticks before it accelerates back toward you. The returning weapon can hit mobs beside its path.

Full dual-hand and multi-hit collision, special skill stances, lock-on, detailed 3D weapon models, held-item offsets, ranged transitions and the complete Java impact and armor systems are unfinished. The resource pack builds closed weapon meshes from the item art. The Java third-person display scale sets the dimensions. Each blade pivots at a measured handle pixel. Collision uses the source socket and collider, independently of how the item appears in the camera. Stone recipes use cobblestone. Bedrock pack order affects first-person visibility.

[Java weapon presets](https://github.com/Antikythera-Studios/epicfight/blob/5c7f6e796a9ee239ffc59b812e15368a1038c34c/src/main/java/yesman/epicfight/world/capabilities/item/WeaponCapabilityPresets.java) · [Weight calculation](https://github.com/Antikythera-Studios/epicfight/blob/5c7f6e796a9ee239ffc59b812e15368a1038c34c/src/main/java/yesman/epicfight/world/capabilities/entitypatch/player/PlayerPatch.java) · [Host phases](../src/arsenal.hpp)

## Weapon skills

These are the Java assignments. Liechtenauer and Eviscerate are playable on the local host. See the [parity matrix](parity.md) for their remaining differences. Other innate skills still need gameplay implementation. Consumption is the raw skill parameter. The files are relative to `biped/skill/` unless otherwise indicated. Multiple paths include conditional branches.

| Equipment | Skill | Consumption | Animation resources |
|---|---|---:|---|
| Sword | Sweeping Edge | 24 | `sweeping_edge` |
| Two swords | Dancing Edge | 30 | `dancing_edge` |
| Axe | The Guillotine | 24 | `the_guillotine` |
| Two-handed spear | Grasping Spire | 40 | `combat/spear_dash`, then `grasping_spire_second` |
| Spear and shield | Heartpiercer | 40 | `heartpiercer` |
| Tachi | Rushing Tempo | 25 | `rushing_tempo1` through `3`, up to three stacks |
| Greatsword | Steel Whirlwind | 60 | `steel_whirlwind_charging`, `steel_whirlwind` |
| Two-handed longsword | Liechtenauer | 40 | `living/liechtenauer_ready`, `living/hold_liechtenauer`, `living/walk_liechtenauer`, `combat/longsword_liechtenauer_auto1` through `3` |
| Longsword and shield | Sharp Stab | 30 | `sharp_stab` |
| Uchigatana | Battojutsu | 30 | `battojutsu`, `battojutsu_dash` |
| Dagger | Eviscerate | 25 | `eviscerate_first`, `eviscerate_second` |
| Two daggers | Blade Rush | 25 | `blade_rush_combo1` through `3`, `blade_rush_try`, `blade_rush_failed`, `blade_rush_execute` and the target's `interact/blade_rush_hit` |
| Glove | Relentless Combo | 20 | `relentless_combo` |
| Trident with Riptide | Tsunami | 50 | `tsunami`, `tsunami_reinforced` |
| Trident with Channeling | Wrathful Lightning | 50 | `wrathful_lighting` |
| Trident with Loyalty | Everlasting Allegiance | 40 | `everlasting_allegiance_call`, `everlasting_allegiance_catch` |

Liechtenauer changes the stance and chain for up to 240 ticks. The return parameter is 60 ticks. The Forge damage listener checks whether the incoming damage strictly exceeds remaining health. The timer cannot exceed 240. In the Bedrock test, ordinary hits credit observed health loss. On lethal hits the damage calculation hook estimates excess damage when available. Armor and damage modifiers can change that estimate. Compare overkill and exact lethal hits separately.

The local client checks for a short release or a hold with the Java profile's long press count of two. The fourth held update requests the skill. A separate binding uses the initial press. In Creative, try a tap on a mob, a hold at rest, three spaced taps and a second hold. Verify the ready pose and the Ochs chain, sprint suppression, frontal deflection before the end of contact and normal movement after expiration. Repeat without sufficient charge in Survival. The Creative HUD, separate binding and first Ochs attack were observed in beta 40. Stance layering, block reaction, knockback, effect particles and the shared mouse gesture need further comparison. Blade Rush allows four stacks. A failed target search does not establish that the execution clip played.

Both Java references share `axe_auto1`, `axe_auto2`, `axe_dash` and `axe_airslash` for axe and pickaxe combat. Mining uses `living/dig_mainhand`. Forge 20.15.2 assigns The Guillotine to the axe. In NeoForge 21.17.3.1, EpicFightItemCapabilityPresets gives pickaxes and shovels the axe parent. EpicFightMovesets assigns The Guillotine to AXE_1H. The newer bokken inherits sword and adds the tachi moveset under a conditional style. The newer trident also has a Grasping Spire fallback.

Run `python tools/java_session.py path/to/epic-fight.jar path/to/debug.log` locally. Omit the log for just the skill catalog. The reader checks the JAR hash, icons, labels, parameters and animation paths. It reports possible skills at each equipment change. Verify actual use with the HUD and source. Keep logs private.
