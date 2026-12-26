# Compatibility

| Environment | Result |
|---|---|
| Windows x64, Bedrock 1.26.60.05, LeviLamina 26.60.14 | Native client built and installed in an isolated instance. Beta 1 reached a world and registered attack hooks. |
| Original client at b392771, LeviLamina 26.60.13 | Compiled separately. No live test on this loader. |
| ModMenuBE 0.3.0 | Beta 1 registered its screen and saved both settings. |
| Stock player | Beta 1 rejected both layered models. Beta 2 writes had no visible effect. Beta 3 showed three distinct third-person swings with an iron sword and a normal return to idle. First-person alignment remains unverified. |
| Actions & Stuff 1.13 | The local archive defines the same first-person player controller. Pack order and visual output remain untested. |
| Smooth Moves and Prizma Visuals | Exact local versions unconfirmed. Animation, materials, lighting and shaders unverified. |
| arke 0.1.9 with Bliss v2.1.2-3LR | Beta 226 development build. The reported circular gap in rainy skies remains open. See the comparison below. |
| CameraOverhaul 2.0.8, CinematicSleep 1.0.4, tacz 1.2.0-beta.3 | Installed in a separate instance. Camera, sleeping, weapon and input transitions untested. |
| Combined packs, reversed orders, Vibrant Visuals, custom skins | Untested. |
| LAN, remote observers, PvP and dedicated server | Untested. No server build. |

## Rain and cloud rendering

In one disposable world, set daytime to 3500 ticks, freeze the weather cycle
and start rain on an exposed platform at Y 180. Save facing up toward the
clouds and reopen the same world between configurations.

| Enabled components | Observation |
|---|---|
| Epic Fight with its two packs | Rain across the sky with no hard circular edge. |
| arke and Bliss, empty world pack stack | Continuous cloud cover after loading. |
| Epic Fight with its packs, arke and Bliss | Continuous clouds near the horizon and overhead. |

These samples do not rule out a transient on the first rendered frames. If
the gap returns, capture world entry through the first camera turn and keep
the shader log, active pack list, graphics mode and render distance together.

The earlier client samples a local attack against a validated model at the geometry consumer. It leaves player.json, resource controllers and the camera alone. Extra layers must pass name and pivot checks. Animation requests through scripts cannot guarantee compatible bones. Beta 3 uses world resource animations for hosted sword chains and suppresses the competing local pose writer during that path. Standard bone names are required. Beta 8 adds a behavior pack for weapons. It leaves the player entity definition intact.

Beta 1 recorded four contacts. One reduced health from 18 to 13. Three were rejected with unchanged health. The original two-argument hook did not record the expected targeted request. Beta 2 hooks the parameterized attack path. The targeted request was deferred and health fell 18 to 13 on tick 1 of the opener and 12 to 6 on tick 3 of the second strike. A burning target complicates total damage comparisons.

## Stock sword sequence

Beta 3 produced three distinct visible swings and a normal return to idle. Against a zombie, the host recorded clip 1 on tick 1 (18 to 13 HP), clip 2 on tick 3 (12 to 6 HP) and clip 3 on tick 2 (6 to 0 HP). All three contacts fell within their expected windows. The target also took environmental damage between hits. Repeated clicks were audible during recovery. The attack was not visible in first person.

## Sword movement test

Beta 5 blocked the extra native swings during rapid clicks. Its missed-swing filter also silenced normal air attacks. Beta 6 requests a single sound from the host for each accepted action. The stock test log records all four sword clips, transitions between walking, sprinting and idle, and three reserved sprint inputs released after recovery. Packet dispatch does not establish visual alignment or sound quality. The first-person arm renderer is experimental.

In a later beta 6 session with additional client mods, a sprint attack reduced a target from 10 to 3 HP on tick 4. The player reported missing hands and silent swings even though both wrist samples were logged. Neither symptom establishes a conflict with another pack.

Beta 7 checks dash contacts using the original rig at four headings. The simulated standing target measures 0.6 × 1.8 × 0.6 blocks. It intersects the unobstructed blade sweep at half-block intervals from 1 through 4 blocks from the start. These are simulated results. The animation track advances 1.478 blocks before terrain and target adjustments.

In My World with beta 7, two dash attacks landed on tick 4 (20 to 13 HP and 3 to 0 HP). In a sample of 40 actions the host requested 40 whooshes and 23 blade impacts for 23 accepted hits. Both hands reached the item render pass. Sound requests and render calls alone cannot establish what the player heard or saw. The instance also loaded CameraOverhaul 2.0.8. No isolated camera comparison was performed.

The beta 7 tester confirmed audible swings and impacts, dash damage and a stop after the lunge. The map-hand renderer produced no visible hands. One sprint strike measured 2.30 blocks from the starting point on tick 4, compared with about 0.83 on most attempts. The cause is unresolved.

## Weapon pack

Beta 8 overrides only the stock first-person player render controller to expose the original skin arms. Another pack defining the same controller can win by pack order. The F8 arm toggle controls the arm animation request. It cannot remove the controller file. No third-party packs were edited. The startup audit found all 216 animation references and bound all 18 basic sequences. The separate Blade Rush skill clip uses left and right inverse kinematics tracks outside the stock rig. It is excluded. All 216 references in the weapon registry bound successfully. Live verification is separate from that audit.

The beta 8 host recorded sword, spear, tachi and greatsword attacks. A greatsword combo took a target from 16 to 2 HP on tick 4 and from 2 to 0 HP on tick 10. The client requested jumps, falls, air slashes and first-person animations. The tester reported missing hands and audio, intermittent vanilla movement and twisting limbs. Beta 9 changes these paths. The earlier observations do not verify the revised presentation.

## Animation packs

The local Actions & Stuff archive labeled 1.13 declares version 1.1.68 in its manifest. A read-only check found separate definitions for the player, cow, pig, cat, chicken, sheep and zombie. It also defines `controller.render.player.first_person`, which overlaps EpicFight. The files were inspected separately. No combined in-game test has been run.

Beta 11 supplies no mob entity definitions, models or animation controllers. Its animation names use the EpicFight namespace. The package check rejects a new entity override, shared animation name or additional render controller until its scope has been reviewed. Currently all mob presentation comes from Bedrock and the user's other packs. A Java rig in the conversion cache does not activate a mob animation.

For a combined test, start with EpicFight above one visual pack. Verify walking and attacking in both views, then compare a cow and a zombie against the visual pack by itself. Repeat in reverse order. If two visual packs replace the same definition, the pack stack can select one version. Their animations do not automatically merge.

## Client checks

Beta 9 showed stretched weapons, detached grips, missing hands and intermittent movement. Beta 11 reached My World, registered all three mining hooks and logged a suppressed block break. Repeat input was rejected on both the local and host paths. Playback requests alone cannot verify hand visibility, gait or contact between a weapon and its grip.

The initial beta 11 test logged invalid unlocks for the wooden dagger and greatsword. The revised recipes use a single AlwaysUnlocked context object. The client also logged a sound version warning for 1.14.0 and unnamed Molang variables. The bundled sound file declares 1.26.60. Attribution of those warnings is unresolved.

## Held weapons and movement

In beta 13 the tachi completed two consecutive three-strike sequences. The earlier build restarted the opener. Hands were visible, but blades had open edges and first-person placement was incorrect. The tester also saw movement reverse after a forward step.

Beta 14 adds separate host and local travel measurements. Compare planned distance, forward displacement and lateral drift on level ground. Include an attack without movement keys and a second sequence while holding forward. A swing log by itself does not establish player movement or visible contact.

In beta 14 three spear contacts registered on tick five. Health changed from 18 to 14, 13 to 7 and 4 to 0. Four of 68 paired end-of-strike readings differed by over 0.15 blocks between the integrated host and local player. The largest gap measured 0.70 blocks. Those samples do not measure every frame of a strike. The glove and closed spear edges were visible. The spear crossed too much of the screen.

Beta 15 separates grip transforms by perspective, retimes the stance tracks to the leg cycle and uses the host recovery clock to filter input. The live item registry recognized the weapon pack in the test world.

In beta 15 the largest difference between paired end-of-strike readings was 0.61 blocks during a glove dash. Nine of 76 pairs differed by more than 0.15 blocks. Beta 16 corrects the fist dash speed from 2.3335× to 1×. In beta 16 the glove dash played at 1×, lasted 14 ticks through recovery, and one contact on tick four reduced the target from 17 to 14 health. Two ordinary punches still showed gaps above 0.15 blocks.

## Movement checks

Beta 17 packages 47 stance combinations and two digging poses. The tachi walk and sprint loops last 0.7833 and 0.5333 seconds. Their left leg pitch spans 54.8° and 93.6° respectively in the resource file. To check playback, walk and sprint on flat ground, jump, land and continue forward without releasing the movement key. Beta 17 exposed a Transition time slider. Beta 50 retires it and ignores previously saved values. Visible motion still needs an in-game check.

## Player profiles

The [articulated profile](player-motion.md) uses a local player definition and a slim or classic mesh. It can conflict with packs that replace the player. The stock profile omits that definition and the extra mesh. Both still use the first-person render controller. Neither profile ships a mob controller or mob geometry. Mob packs, armor, custom skins and both pack orders require separate visual checks. The installed test profile is slim.

## Weapon visuals

Beta 19 packages both the default Forge art and a separately selectable NeoForge art profile in separate builds. The 124 common biped combat clips and 65 common biped skill clips have matching JSON data between the two pinned JARs. Across the item textures, 26 of 69 shared PNG files differ. Resource equality alone says little about the camera, pose modifiers or timing. The local test installation pairs the slim rig with NeoForge art. In-game appearance and compatibility remain unverified.

The Java 21.17.3.1 iron dagger showed 4 damage, 2.40 speed, 1 impact and 10% armor negation. In a first-person sample, the left arm was low at idle and the dagger rose from the lower right with its point below the crosshair. The dagger left the frame during recovery. The capture did not resolve the entire attack.

All ten dagger combat clips matched between the pinned versions. The model changed from a 35-degree display rotation and 0.8 planar scale to 45 degrees and 1.0. Beta 36 uses the active art profile for display transforms and the Tool_R correction from RenderItemBase. The offline projection test compares five points on each of the two dagger profiles and the newer spear, tachi and greatsword. It does not establish camera alignment.

In beta 36 on the slim rig, a close side view of a dagger strike showed continuous surfaces on the bent elbow and knee. In first person the blade appeared farther right than in the Java sample. The Bedrock sample used a netherite dagger and the Java sample used iron. Repeat with the same tier before judging the grip. The host and client each measured 0.595 blocks of travel for the first strike. Idle or walk could replace the 0.65-second clip after only 0.20–0.25 seconds.

In beta 37, the iron dagger tip appeared just below the crosshair in both games, with the left arm higher in Bedrock. Two isolated openers returned to idle at 0.599 and 0.600 seconds, one tick short of the source. Three presses spaced 0.50 seconds apart selected dagger_auto1, dagger_auto2 and dagger_auto3. The last strike moved the client and host 1.346 blocks each.

The beta 36 iron longsword displayed its cyan skill icon in the lower right in Creative. A short mouse gesture played longsword_auto1. In beta 40, a separate key activated Liechtenauer for 240 ticks. The HUD showed 10 seconds remaining during longsword_liechtenauer_auto1. Survival stamina and shared-button activation still need testing.

## Targeting and controls

On the regular mod stack both beta 35 and 36 logged a targeting failure on the first active input tick. Beta 37 supplies the outline clip callback. In a first-person test a lock at 10.47 blocks converged to within 0.02 degrees on both axes by tick 10. A stone wall prevented selection. Removing it restored passive focus at 9.33 blocks. A second lock and release also worked. Opening chat resets focus, so the wall test only demonstrates occluded acquisition.

In beta 20, the local client opened both new settings tabs. Assigning Left to Lock-on moved Mouse 3 to Switch left, and the settings file retained both changes. Short taps during play did not produce a lock event with animals in view. The slim profile also showed a greatsword angled down across the back at rest. Both issues need client retests.

In beta 21, a short key press reached the search, acquired a mob and drew both markers. Reset bindings restored the middle mouse button and arrow keys while preserving the 300 ms transition. Middle mouse toggled lock, and pausing disabled input. The camera stayed off center and switched between two targets without mouse movement.

In beta 22, yaw settled on the target but pitch moved away from it. In beta 23, with an iron sword in Creative and three stationary mobs, middle mouse selected the cow ten blocks ahead over a closer pig to the left. Left, Right, Right selected the pig, cow and sheep in sequence. Another Right kept the sheep selected. On these changes, yaw and pitch errors fell below 0.2° by tick 10 and rounded to 0.00° by tick 30. The rear camera left the mob behind the player's head. The renderer accepted the highlight request, but the outline was obscured. Over a stone wall, middle mouse also triggered Pick Block.

On the same platform in beta 24, the center target measured 10.00 blocks. The rear camera cleared the player's head. A three-block-wide stone wall blocked acquisition, and pressing middle mouse on it left the sword in the selected slot. The red target icon was visible. There was no visible Java outline with the active shader. In first person the sword and greatsword clipped into the camera.

In beta 25, Left and Right switched from the cow to the pig and back at a steep rear camera angle. In first person the diamond greatsword hilt appeared to the left of the hand. Changing the arm pose alone did not align the item.

In beta 26 the separate wrist pass removed the oversized hilt. The weapon disappeared from the first-person view. In beta 27 the spear thrust moved both host and client 1.20143 blocks in nine ticks. The iron sword attack over a solid block moved both 0.24078 blocks in eight ticks. Neither weapon was visible in the sampled first-person attack frames. The content log contained no errors naming the wrist or player definition. These tests used the slim player model, NeoForge weapon textures and the existing client mod stack.

In beta 28, the iron sword and spear reappeared at the bottom of the screen during attacks. The spear tip stayed below the Java reference in the sampled frames. The diamond greatsword still obscured the camera at rest. In rear view, lock-on switched between two visible targets, returned to the cow and released. Its final angular errors rounded to 0.00° at tick 30.

With Hurt selected in beta 29, a slowed sheep showed a full bar and a cow that had taken five damage showed half. At a starting distance of 2.20 blocks from a pig and 10.00 from the cow, level aim selected the cow. Lowering the crosshair onto the pig changed focus. The host recorded a sword strike on tick 2 taking the pig from 10 to 3 HP. At close range, part of the fill disappeared behind the background. Target mode showed a bar over the pig alone. None hid the bars and kept the red target marker. All four choices were saved through ModMenuBE. A later second cut on tick 3 took the pig from 3 to 0 HP while unlocked. Several earlier attacks registered no contact against this short target.

Beta 30 showed 30%, 50% and 100% on a pig, cow and sheep in the same first-person view. The new bar draws adjacent sections with shared alignment. On two separate pigs at 3 HP, the host registered a lethal first sword cut on tick 2. With snapping on, the client locked the cow 52 ms later. With snapping off, the client cleared its lock 43 ms later. Opening F8 suspended game input even though Bedrock still reported a captured mouse. Closing the menu restored input. The health display still uses particles. Faction mapping, absorption, effect icons, smooth damage transitions, other camera angles and shader compatibility remain open.

The first-person diamond greatsword no longer blocked the idle camera in this sample. Only a corner of the weapon was visible in one early attack frame. Grip and swing alignment remain unverified.

In beta 31, switching between the cow and sheep in rear view still showed no colored silhouette. The renderer received the target during frame generation. Its scratch list was empty after the call, so that probe could not show whether the highlight reached the shader.

Beta 32 keeps the host combat setting separate from the current mode. The reference profile uses Mouse 4 for mode and leaves the EpicFight settings shortcut unbound. Earlier Bedrock control files keep all six assignments. If Mouse 4 was already in use, the new mode shortcut starts unbound. Migration tests cover the health setting that follows the old bindings, duplicate keys and truncated input. In-game checks of the new shortcuts are pending.

Beta 34 introduces a separate camera ray for passive focus and Free Shift. Java clips against block outlines before picking entities. The local client checks the nearest eligible mob within the configured range and leaves melee collision to the host. Offline tests cover a nearer mob in front of a farther mob, diagonal aim, a box behind the camera, a wall nearer than the mob and the exact range cutoff. The rear view uses the observed camera position when available. Live checks remain open for both perspectives, thin blocks, the front-facing camera and camera mods.

## Roll

Beta 33 uses Forge 20.15.2 for the Roll skill. The NeoForge control profile supplies the Left Alt binding. The direction comes from movement input. Backward and backward-diagonal inputs choose the backward clip. Sideways input rotates the travel direction by 90 degrees. Each of the two body clips and its corresponding first-person clip lasts 0.6333 seconds. The converter samples 38 intervals and both endpoints.

The rig test measures 3.5192 blocks forward and 3.4996 backward from the source root. It checks that horizontal displacement is removed from the rendered pose. The host uses the same curves for movement. These numbers describe the source files. In-game displacement, collision, speed effects, rotated poses and first-person alignment still need measurement.

The base cost is four stamina at weight 40. In Survival the local test shares a 15-point pool with Guard and applies the default weight penalty. The host checks for ground, a valid player state and attack recovery. During a roll it rejects melee and projectile damage. The Java bounding box change to 0.6 by 0.8, projectile pass-through, full damage tags, skill unlocks and network synchronization remain open.

In beta 37 Creative, Left Alt without movement covered 3.514 blocks on the client and host over 13 ticks against a 3.519-block curve. A simultaneous Alt+S gesture also selected the forward clip. Repeat with backward movement established before pressing Alt.

Test on a level surface. Press Left Alt once without a direction, then repeat with backward and sideways input. Compare the two views. Repeat while attacking, airborne, mounted and in water. Check recovery against an attacker and repeat in Survival until exhausted. Compare the host and client roll-end logs to the observed movement.

## Eviscerate

In Creative, equip an iron dagger and leave the offhand empty. Assign a separate weapon skill key in Controls. Aim at a stationary husk on level ground. At 1.55 blocks engage lock-on before the stab. At 1.8 blocks leave it off.

In beta 41 both fresh husks went from 20 to 17 to 12 HP. The host measured 4 and 4.6 damage before Bedrock mitigation. At 2.15 and 2.7 blocks a husk starting at 12 HP fell to 8 then 2. A stab on a husk with 2 HP ended the sequence. The audio engine reported the finishing sound playing on three of the four cuts.

The Java movement track reaches 1.675 blocks at 50 ms. On flat ground the first of four consecutive untargeted attempts overshot, then three matched within 0.001 block. The armored damage formula, HOLD and LONG stun effects, trails, default hold gesture and Survival charge still need direct comparison.

In beta 42 eight untargeted attempts in two groups of four landed within 0.000001 block of the 1.674514-block track on the local client and host. The forward roll was unchanged at 3.514 blocks. Both strikes connected at 1.55 and 1.8 blocks. The 2.7-block retest produced an attack start with no recorded step or contact, so long-range consistency remains open.

The missing step in beta 42 followed a roll. The finished roll still intercepted movement on later attacks. In beta 43 the first dagger opener after a roll moved 0.595 blocks. A second roll followed by an untargeted Eviscerate moved 3.514 and 1.675 blocks respectively. At 2.7 blocks both strikes landed on a husk in gold armor, removing 2 HP each under Bedrock armor rules.

## Steel Whirlwind

In beta 47, a separate skill key started an iron greatsword charge in Creative. Releasing early triggered the sweep after seven ticks. The charge bar appeared above the hotbar. The first two cuts struck the same husk 500 ms apart, dropping its health from 20 to 7 to 0. The host moved 4.402 blocks forward over 51 ticks. The third cut had no surviving target in range.

The iron sword chain in the same session requested a 100 ms blend for each swing. With Transition time at 300 ms, the switch to idle came 600 ms after the third swing. These are controller timings. Visual continuity across each change still needs comparison with Java.

## Sweeping Edge

In beta 49 a separate skill key activated Sweeping Edge with an iron sword. Three marked husks stood 1.75 to 1.90 blocks ahead. Two registered hits on tick 6 and the third on tick 7. Each went from 20 HP to 7. The player remained in place through tick 18. On this setup the overhead bars briefly appeared twice during knockback. Shared mouse input and Survival still need checks.

## Dagger timing

The beta 49 calibration sampled the right upper arm every 25 ms during an iron dagger opener. A 50 ms attack setting took effect on exit. The 300 ms idle setting was still contributing to the pose 277 ms into the attack, and the final pose was stable at 302 ms. The arm returned to idle between 752 and 777 ms. This indicates Bedrock applies the packet fade to the outgoing state.

Beta 50 uses the incoming clip on the local body and first-person tracks. In a netherite dagger test, the first-person controller completed the first blend at 50 ms of controller time, 66 ms after dispatch. During the second swing, right upper arm pitch moved from −134.6° at 87 ms to −35.5° at 188 ms and +18.8° at 237 ms.

In a stationary two-hit check, late attack displacement originally started a walk after 300 ms. After filtering for movement input, the two strikes started 350 ms apart. The second step finished at 300 ms and the return to idle began at 699 ms, with a 150 ms transition and no intervening walk. The old settings file still contained 300 ms. This checks local timing for this chain. Other weapons, movement input during recovery and observer playback still need comparison.

## The Guillotine

In beta 51 a separate skill key triggered The Guillotine with an iron axe in Creative. A side view showed the player airborne with the weapon raised. A husk wearing gold armor 3.2 blocks ahead registered one contact on tick 18 and fell from 20 HP to zero. The step ended on tick 25. The host measured 2.2305 blocks forward and the client measured 2.2114. Both animation tracks requested a 150 ms transition. The lethal hit does not establish the exact armor calculation. First-person grip, the default mouse gesture, mining and Survival charging still need live comparison.

## Armor and damage

Beta 52, local Creative host, articulated player. Each hit was checked against the Forge 20.15.2 armor split and Minecraft 1.20.1 CombatRules. Values are in health points. The husks have two points of natural armor. The diamond set adds 20 armor and eight toughness.

| Attack | Target | Raw | Bypass | Expected HP loss | Observed HP |
|---|---|---:|---:|---:|---:|
| Iron sword, tick 2 | Diamond | 6 | 0% | 1.2 | 20 → 18.8 |
| Iron axe, The Guillotine, tick 18 | Same target | 22.5 | 40% | 12.4425 | 18.8 → 6.3575 |
| Iron sword, Sweeping Edge, tick 6 | Gold boots and Absorption I | 12 | 20% | 7.7696 | 20 → 12.2304 |
| Same sweep, tick 6 | Iron | 12 | 20% | 7.3152 | 20 → 12.6848 |
| Same sweep, tick 7 | No equipment | 12 | 20% | 11.8464 | 20 → 8.1536 |

The center husk picked up gold boots before the sweep. Its armor stage returned 11.7696 damage and absorption consumed four points. Each victim registered one hit. The host and client each traveled 2.23047 blocks on the axe leap. These measurements cover the listed contacts only. Enchantments, durability and Survival charging still need separate checks.

## Beta 53 · Survival melee

The local host recorded the first contact against a fresh husk with two natural armor points. Each weapon started at full durability. No target wore equipment.

| Weapon | Contact tick | Raw damage | Armor bypass | Remaining health | Durability used |
|---|---:|---:|---:|---:|---:|
| Iron sword, Sharpness V | 2 | 9 | 0% | 11.1440 | 1 |
| Iron axe | 6 | 9 | 20% | 11.1152 | 2 |
| Iron dagger, Smite IV | 3 | 14 | 10% | 6.2016 | 1 |

The first dagger test missed the undead bonus and consumed two durability points. A repeat after both fixes confirmed the ten-point Smite bonus and one point of wear. These tests used the articulated client with diagnostic logging. The dagger received its enchantment by command. Enchanting tables, Unbreaking, breakage, Protection and Bane of Arthropods still need gameplay checks. The axe appeared separate from the hand in first person.

## Beta 54 · Articulated tool grips

The first-person iron axe reached the right hand on the opening strike in Creative. There was no separate axe at the right edge in that frame. The diamond pickaxe head entered at the bottom of the frame, with its grip below the camera. Both tools played the axe opener. At 0.9× speed the iron axe moved 1.2900 blocks over 19 host ticks. At 1.2× speed the diamond pickaxe moved 1.2900 blocks over 15 ticks. The samples leave the full swing, off-camera grip, third-person alignment and mining unverified.

The pack check covers 28 additional tools on the articulated wrist. Stock packages exclude those attachables. The game supplies all 35 vanilla sword and tool textures.

## Beta 67 · Trident

In two trials with four husks, Wrathful Lightning hit three for eight damage each. The skill icon appeared and the bolts were visible. With the front target removed, lightning still hit the other three without melee contact. An affected husk tried to attack in Survival 1.8 seconds later. The host blocked that attack. Movement suppression remains unconfirmed.

The first two melee strikes landed at speed 0.991 on ticks 9 and 7. Each took 8.856 health from an unarmored husk. The third input missed the combo window. The trident clipped into the top-left corner in first person. The thrust also interrupted the closest target’s knockdown. Both issues remain open in this build.

The packaged skill icon matches Forge 20.15.2. Registry comparisons cover 91 clips and 182 motion tracks on each rig. The audio engine reported thunder playback on one trial. Audibility is still unverified.

## Beta 66 · Mob reactions

On the integrated host a diamond sword hit an unarmored husk for 6.888 damage. Impact 1.6 produced an eight-tick short stagger in two trials. Sweeping Edge registered 2.56 impact, 17 ticks of long stagger and 13.8208 damage. The first export displaced the limbs during recoil. The corrected pack keeps the limb pivots attached to the body and translates only the waist. A repeat hit showed the head tilted back with both arms and legs attached.

A brief Survival check produced no confirmed attack attempt inside the stagger window. Hostile attack suppression and the exact recovery frame still need measurement. Only the husk was checked visually. The rigid pose follows the [Bedrock zombie](https://github.com/Mojang/bedrock-samples/blob/main/resource_pack/models/entity/zombie.geo.json) and [skeleton](https://github.com/Mojang/bedrock-samples/blob/main/resource_pack/models/entity/skeleton.geo.json) parent chains.

Blade Rush landed three cuts on tick 9, then caught and finished the husk on tick 10 of the execution. Both daggers were visible during the grab, though the arms still covered much of the lower screen. The execution still needs a visual comparison with the revised victim rig.

## Beta 65 · Body hits and Blade Rush

Forge tests root colliders with the translation removed from an empty root pose. Applying the torso pose instead had tilted the box away from the first Blade Rush cut. With the corrected basis, all three cuts intersected a 0.6-block-wide target at 4.5 blocks on four headings in the rig test. In the Battojutsu sprint test, the last hit moved from 10.75 to 10 blocks, with the next sample at 10.25 missing.

In EF Range, each iron dagger cut hit the same stationary husk on tick 9 and added one Instability mark. Health went from 20 to 16.0576, 12.1152 and 8.1728. We reset the player and husk positions between casts. The fourth input selected the grab. An early build checked before the last movement step and played the missed-grab motion. The next cast after the marks expired applied a single new mark.

On the retest, distance fell from 2.053 to 0.759 blocks during the final observed interval. The grab connected and the execution took the husk from 8.1728 health to zero on tick 10. Both blade cues returned active audio handles. A fifth cast without a target was rejected.

The player model and dagger obscured much of the first-person view during the execution. The client and host also reported different approach distances at release (2.39 and 4.00 blocks). The victim pose, audible mix, moving targets, natural chaining, stun-based eligibility, execution resistance, Survival and secondary camera angles still need work or verification.

## Beta 64 · Blade Rush

A world function equipped paired iron daggers and returned the player and an unarmored adult husk to their starting positions 4.5 blocks apart between casts. On the local host, the cuts advanced 9.08, 10.21 and 9.63 blocks. The second and third hit on tick 9, reducing health from 20 to 16.0576 and then 12.1152. The opener missed twice. An attempt facing away with no selected target was rejected.

The skill icon appeared in first person. The daggers were out of view in a sample during the second cut. The test used Creative with a separate skill key. It did not cover Survival charge, the shared attack control or repeated casts on a moving target.

## Beta 63 · Scabbard and gloves

In EF Range, the jointed slim model showed the scabbard on the left in rear view, with the blade and scabbard on separate wrists in the front view of Battojutsu. Neither was visible in a first-person sample near the quick draw. The sheathed hilt sits near the head in front view. Its angle still needs a matched Java comparison.

A world function equipped two gloves. Both appeared at the ends of the arms in front view and low in first person during Relentless Combo. At rest the first-person camera showed the sleeves. Manual offhand placement, full motion, the classic rig and multiplayer remain open.

## Beta 62 · Battojutsu

In EF Range, Creative, the normal draw hit a stationary husk at 1.85 blocks on tick 19. The sheathed draw hit on tick 6. Both took a fresh husk from 20 to 6.112 health. After another five seconds the sheathed basic cut finished the second husk on tick 2. The client requested the two draw tracks with a 150 ms link. The sound engine reported active sharp and sheath events on repeat trials. First-person hands and blade were out of frame during the sampled wind-up.

The rig test checks 106 weapon and attack combinations across 81 registered attacks. On the sprinting variant the root advances 7.82 blocks. The sweep intersected a 0.6-block-wide target at 10.75 blocks and missed at 11 on all four headings. The sprint result uses the authored track. Live dash motion, obstacle handling, particles, the scabbard model, audible mix and Survival charge still need checks.

## Beta 61 · Grasping Spire and left-hand damage

In EF Range, Creative, an iron spear without a shield hit a stationary husk at 2.35 blocks on tick 9. Grasping Spire pulled one target at the transition and hit again on tick 13 of the second animation. The husk went from 20 to 14.096 to 6.716 health.

With a single glove, Relentless Combo landed eight punches. Bare left and gloved right hits alternated between 0.5592 and 1.7208 damage. Dancing Edge landed a netherite cut for 7.8848 and an iron offhand cut for 5.904. The first-person camera passed through the arm on the second cut. After moving the paired sword rig forward, the world remained visible in a capture at the same delay. The upper arms still cross the view and the blades are mostly below the frame at rest. Survival durability, manual sword placement, multiple targets and the third cut remain open.

## Beta 60 · Relentless Combo and Dancing Edge

Two Creative trials in EF Range with a glove against a husk 1.05 blocks away gave eight contacts each, on ticks 2, 4, 7, 9, 11, 14, 16 and 18. Each hit did 1.7208 damage. Health dropped from 20 to 6.2336. The glove icon and hit flashes were visible. The damage still needs to distinguish left and right punches.

With netherite in the main hand and iron in the offhand, Dancing Edge connected on ticks 8 and 12 in both trials at 1.6 blocks. The first two hits each removed 7.8848 health, including the left cut that should have used the iron sword. Knockback carried the husk out of range before a third hit. The arms obscured much of the first-person view. A world function equipped the swords, so manual inventory placement remains unverified.

## Beta 59 · Heartpiercer and Rushing Tempo

In EF Range, Creative, an iron spear with a shield landed all three Heartpiercer thrusts on one stationary husk. Host ticks 9, 13 and 18 took it from 20 to 14.07488, 8.14976 and 2.22464 health. The second and third contacts matched the prior strike on that target. The spear and shield were visible in first person.

On a fresh husk, the tachi opener missed and Rushing Tempo hit at tick 6, taking health from 20 to 8.1952. The next trial reached the second basic cut, but the next skill input arrived 1.5 seconds later and was rejected. The second and third skill cuts still need an in-game check. These runs used separate attack and skill keys. Shared-button timing and Survival charge remain open.

## Beta 57 · Sharp Stab

An iron longsword with an offhand shield showed the Sharp Stab icon in Creative. A separate skill key played a forward thrust in first person. On a husk 2.1 blocks ahead, the host recorded exactly one contact at tick 4. Health went from 20 to 17.2672. The expected damage is 7 × 0.4 × (1 − 0.6 / 25) = 2.7328. The outline followed the husk during knockback.

At weight 40, the 1.2-second clip and 1.2 attack speed produced a playback rate of 1.44. The transition was 150 ms in animation time. Tests cover contacts during ticks 4 and 5, recovery at tick 12 and at most three unique victims. Removing the shield switched back to Liechtenauer. The next activation started the 240-tick stance and displayed its countdown. No Survival or multiple-victim session was recorded for this skill.

## Beta 56 · Target outline

In Creative with the articulated player and the existing shader stack, the red outline followed the center husk ten blocks ahead, then a baby husk to the right. Switching left twice and changing to rear view showed the outline around an armored husk. Only the selected mob had an outline. The overhead marker stayed visible.

The HUD projects animated cuboids and traces their combined silhouette. Armor showed a small gap along the helmet and shoulders. A dropped item carried by a husk extended beyond the line. Texture transparency, held items, extra cube rotations, partial cover and rapid camera motion need more work. First-person iron sword idle also left the blade outside the frame when looking straight ahead.

## Beta 55 · Lock-on

The local client acquired the central husk on a 9.60-block camera ray with two nearer husks to the sides. Locking in first person kept that target. Left selected the nearer left husk and Right returned to center. The yaw error on return was 0.19° at tick 10 and 0.00° to two decimal places at tick 30.

In rear view the red indicator moved to the left husk after the center husk died. Right then selected the remaining husk on the right. At tick 30 the camera had settled at −30.62° and +30.72° yaw respectively. Releasing lock kept passive focus until the camera changed. No colored outline was visible with this shader.

Regression tests cover three visibility samples, a tall box crossing the screen edge, exact range and direction boundaries, the reversed camera basis and a choice among 400 candidates. The live run used three stationary targets in open space.

## Beta 68 · Riptide

On the integrated host, Wrathful Lightning knocked down three husks. The thrust no longer interrupted the nearest husk's reaction. A dry Tsunami took one unarmored husk from 20 to 11 health. It rejected four subsequent contacts on that prone target.

The first dry pass crossed the platform edge. These measurements come from the level lane. The logger sampled forward displacement just before the last movement tick.

| Conditions | Aim | Client | Host |
| --- | --- | --- | --- |
| Clear | Level | 9.01 | 9.03 |
| Rain | 6° up | 16.79 | 17.02 |

The reinforced pass needs a final position check. The client reported playback for both level-lane sound events. Audibility and splash visibility remain open. The first-person trident pointed down the lane during a thrust. The hand was below the frame. The third combo input arrived too late to verify the finisher.

Both packs passed 93 attack timing and 186 motion checks each. The rig tests cover 118 combinations, including both Tsunami sweeps and their full travel curves.

## Beta 69 · Loyalty

A Creative test in EF Range used timed host inputs to throw a Loyalty III trident and request Everlasting Allegiance five ticks later. The returning projectile hit an off-center husk once for 11.07456 damage after armor. The in-game damage indicator showed 5.5 hearts. The first run missed the catch event. The revised build received the same projectile's pickup callback after 32 ticks and sent the body and first-person catch clips with a 50 ms transition.

Three simulated host swings spaced 17 and 14 ticks apart selected all three trident attacks in order at speed 0.991. These checks cover the integrated host. Physical input, Survival inventory and charge, the first-person grip, and exact spin and sound playback still need comparison.

## Beta 70 · Skill books

In Survival the Step book opened with both slots empty. Selecting Learn and equip Step changed the Dodge slot to Step and spent the book on the host. The first run left the item visible on the client. The host now sends an inventory update. A remapped dodge started forward Step with 12 of 15 stamina remaining. The test binding L also opened another mod's overlay and interrupted movement.

The Forge Coord tracks measure 1.342 blocks forward, 1.344 back, 1.518 left and 1.437 right. Unit checks cover malformed tags, duplicate books, cooldown boundaries, Creative overrides and drop weights. Natural drops, side and back travel, animation blending and interrupt timing still need live checks.

## Beta 71 · Passive skills

The integrated host started Survival with empty slots. Learning Step cleared the book from the hotbar and hand. The first forward Step spent three stamina and both sides reached 1.342 blocks in nine ticks. After equipping Swordmaster in Passive 2, the tachi opener ran at 1.30× and both sides measured 1.243 blocks. The next Step left 14 of 17 stamina. Its host reached 1.342 blocks but the client reported 0.686 before the final physics update. Check the client endpoint and any correction before signing off movement.

Changing to Creative retained both skills. The host reported 17 maximum stamina and a regeneration multiplier of 1.2. The iron sword opener ran at 1.30× and both sides measured 0.241 blocks. This run used a fresh client launch after a stall and a global resources reset warning. It does not establish compatibility with additional global packs.

## Beta 72 · Advanced guards

Two full restarts retained Step and Swordmaster in Passive 2. A private input test ran five Steps on the integrated host in Survival. Before synchronization the client led the host and returned to the start on tick 5. Waiting for the host tick before consuming the next Step key gave matching nine-tick endpoints on both sides. The first two went 1.342 blocks forward each, the next two went 1.518 left and 1.437 right, and the last went 1.344 back.

With a tachi equipped, a timed test used five-point damage events from a husk. The first trial skipped damage because of a low health reading. After healing, both health readings showed 20 and agreed with the HUD. Technician refunded the Step cost on tick 4. An early parry cost 0.05 stamina, a late block cost 0.30 and the second parry cost 0.05. The two active longsword reactions were requested for both views with 50 ms links. Impact Guard let one point of projectile damage through, visible as half a heart, and blocked the next melee hit.

These checks used scheduled inputs and damage sources. Real arrows, guard knockback, environmental sources, controller timing, sound and observer playback remain open. The first-person tachi guard occupied much of the right half of the screen.

## Beta 73 · Movement skills

In Survival a scheduled jump initially stopped after 0.42 blocks. The client left the ground before the host repeated its ground check. Applying the accepted jump on both sides produced a 0.42 launch and a second 0.60 impulse at 1.249 blocks. Phantom Ascent reached 3.617 blocks above the platform. A separate Space tap with Demolition Leap selected produced a 0.42 jump on both sides.

With the camera pitched up 61 degrees, releasing a charge early launched on tick 13. Two payments left 13.8 of 15 stamina. Both sides received 1.24095 upward and 0.19663 forward. The highest sampled position was 8.662 blocks above the platform. The landings still cost one and five health respectively. The expected values for those incoming hits were zero and 2.5. The earlier player damage hook saw the fall, but health changed later. Intercepting Actor::hurt did not catch that path.

The charge and second jump used timed input in a private build. Full charge, lateral poses, audio, particle appearance, block fractures and real key holds still need live checks.

## Beta 74 · Chests and passive skills

A temporary chest in the test world loaded each of the ten structure tables once. All ten reached the loot hook. The desert pyramid roll added one EpicFight item. The other nine added none. The final inventories still contained other items, including loot from a second mod. This checks the native fill path. It does not measure long-run probabilities or verify first opening in a generated structure.

Two equipped passives raised the health maximum to 28 and the stamina maximum to 17. With seven charge on a diamond sword, a scheduled Sweeping Edge consumed one stamina and 1.4 health through Hypervitality and Forbidden Strength. Health fell from 17 to 15.6 and the seven charge remained. A retry with 58 of 96 cooldown ticks remaining spent nothing. After cooldown a key press activated Sweeping Edge again and left 14.6 stamina.

Phantom Ascent took zero damage in the short jump test. The same Demolition Leap from beta 73 took three points. Bedrock rounded the half multiplier up before applying damage. An exact half would be 2.5.

## Beta 75 · Passives and landing damage

The same Survival jump in the jointed build showed the Demolition Leap charge bar. Both simulations launched with 10 charge at 1.24095 blocks per tick vertically. The two landing evaluations each passed 2.5 to the damage handler. Health went from 20 to 17.5 once. Phantom Ascent again prevented damage on the shorter landing.

With Bonebreaker, Vengeance and Adrenaline Fiend equipped, the test scheduled one incoming melee attack and three diamond sword attacks against a husk. Attack speed was 1.265 times the base rate. The first hit dealt 10.5162 before armor and left the target at 9.6521 health. The second played but recorded no contact. The third applied one Bonebreaker stack for 11.5678 before armor and killed the husk. The Vengeance icon showed eight seconds during the 200 tick countdown. Adrenaline Fiend triggered for 30 ticks. Stamina went from five to 15 in under 40 ticks. The client requested both sounds. Audibility remains unverified.

A separate replay with the same rig reached a centered standing target two blocks away on the second swing at both normal and boosted speeds. The actual gap during that swing still needs measurement.

## Beta 76 · Defensive skills

In Survival with a diamond sword, temporary test inputs scheduled four melee hits from a husk and one projectile hit. Adaptive Skin raised maximum health to 26. Melee damage went from 3 to 2.55, 2.10 and 1.65. The HUD showed three layers. The projectile dealt two and removed one layer.

A left Step evaded the next hit at 14.7 health. Catharsis added 7.7 charge to the empty sword meter. At half a stamina point, Emergency Escape let the player Step three ticks into a sword attack. A second request 31 ticks later failed. A third after 111 ticks worked. Removing the skills returned maximum health to 20.

The sword replay spawned an armored baby husk, smaller than the standing target in the offline comparison. The second swing sampled the blade four times on each of ticks three and four. Both intervals started and ended at a separation of 2.675 blocks with no overlap. Host and client later recorded 0.992 blocks of travel. The attack clock and movement need a comparison at contact against an adult target.

## Beta 77 · Death Harvest

In a scheduled Survival test, Sweeping Edge spent the full 24 charge on a diamond sword and killed a pig on tick six. The host tracked one orb. Its return on tick 23 added eight charge and removed the orb. The client rejected the ambient sound identifier. The follow-up basic hit left the second pig alive, so a normal kill still needs a separate check.

Against an adult husk, the second swing closed the gap from 2.664 to 2.457 blocks on contact tick four. It missed. The measured travel was one physics interval behind the converted track, even after counting the first stationary interval. The final host and client distances agreed.

## Beta 78 · Endurance and contact timing

In EF Range, a scheduled Survival combo hit an adult husk on ticks one, four and four at 1.265× speed. The second swing missed on tick three, closed from 2.454 to 1.965 blocks on tick four and hit once. Host and client each traveled 0.992 blocks. The weapon collider stayed unchanged.

Two pigs started at six health. Sweeping Edge killed the first, emitted smoke and returned eight charge after 23 ticks. The normal sword kill earned 8.05 attack charge without creating another orb. The corrected ambient event returned a sound handle. Audible playback still needs checking.

A husk hit two ticks into Sweeping Edge caused six ticks of stagger with Endurance on cooldown. The same hit after cooldown spent 5.7 of 19 stamina and left 5.2 shield. A later hit left 4.7. Both dealt health damage without stagger. The countdown was visible and removing the passive restored the health cap to 20. Physical input, reaction poses and the visual flash still need checking.

## Beta 80 · Identity skills

Two scheduled Survival runs in EF Range used temporary skill selections and timed guard, damage and attack requests. At 1.55 blocks, aiming level at a husk picked it each tick but failed Java's camera-to-feet focus check. Neither set of four blocks produced a counter. At 25 degrees down, both sets advanced through three, six and nine stacks before opening a 20-tick window. The sword counter hit on tick three, the iron tachi on tick four. Both husks went from 20 to 18.08 health, with 41 ticks of neutralization. The first target bent into view during the reaction.

At 80 degrees down, an aerial tachi attack picked a point 14.012 blocks away. Meteor Slam started at 0.707× speed and landed on the platform. Both host evaluations of the same fall returned zero damage. Stamina went from 15 to six once and health stayed at 20. The 3.556-block shockwave hit a husk and applied knockdown. At 39 degrees, the tachi used its normal longsword air slash instead.

Live coverage does not yet include physical counter inputs, parries, target switches mid-window, uneven terrain, the moving ground effect or an exhausted landing.

## Beta 81 · Unarmed husks

In Survival on the integrated host, two adult husks approached from six blocks away. Both started strikes at 1.70, 1.75 and 1.79 blocks. The host registered right fist, left fist and head contacts on ticks 11, 11 and 13 for each husk. Six contacts produced six damage events, each from 20 to 15.5 HP with six ticks of stagger. The test restored health between strikes. An earlier armed husk stayed on its native melee schedule.

The client showed the unarmed approach. Exact pose alignment at impact still needs a frame comparison. Offline sweeps against a stationary player hit once at 1, 1.5 and 1.79 blocks for each attack and missed at four. The hit test uses the Java joints. The rendered mob uses Bedrock's rigid limbs.

## Beta 82 · Armed undead

Two adults approached from six blocks away in separate Survival tests. Health was restored between contacts. The iron-sword husk started at 1.93, 1.82 and 1.92 blocks and alternated cuts 1, 2, 1. Each took 13.5 HP on ticks 13, 12 and 13 respectively. The client showed the raised sword and turned torso. The stone-sword wither skeleton began at 1.86, 1.87 and 1.95 blocks and landed cuts 1, 2, 3 on ticks 10, 10 and 11. Each took 12.5 HP. Its red outline fell below its head during the approach. Only the husk triggered the player stagger handler.

The offline suite checks 48 range cases across empty hands, swords, axes, shovels and skeleton cuts. It checks the part of each simulation tick within the Java contact window and rejects hits at four blocks. These tests still used a unit scale for skeletons. WitherSkeletonPatch applies 1.2 to its model matrix.

## Beta 83 · Wither skeletons

WitherSkeletonPatch scales the three axes of the model matrix by 1.2 before MultiCollider transforms the sword. The 60 offline undead range cases now include both skeleton sizes. A Survival wither skeleton approached from six blocks away. Three swings at 1.86, 1.51 and 1.75 blocks each landed on tick 10 for 12.5 HP. All three registered 1.2 impact and eight ticks of player stagger. The test restored health after each hit.

The stationary Creative comparison at four blocks showed the outline starting roughly 64 pixels below the top of the skull at 1080p. The client reported scale 1 and a box measuring 0.864 × 2.412 blocks. Both dimensions are 1.2 times the [base Bedrock dimensions](https://github.com/Mojang/bedrock-samples/blob/main/behavior_pack/entities/wither_skeleton.json).

## Beta 84 · Attack binding and outline

In a temporary Creative profile, Attack and Weapon innate skill shared J. With an iron sword facing a stationary wither skeleton at 1.7 blocks, a left click produced no attack request. One J tap produced one request, one sword contact on tick 1, 20 to 14 HP and eight ticks of stagger. The client showed the hit and the target leaning away. The original settings were restored after testing. Offline tests cover the hold threshold, config migration through version 12, duplicate assignment and tool mining. Sustained keyboard input and menu save and reload remain open.

At four blocks, the red outline now reaches the top of the skull and follows the legs. The visible head and the outline both start near row 343 at 1080p. There is still an oversized shoulder contour, and the held sword extends outside the line.

## Beta 85 · Emotes

In EF Range the Y wheel showed all six names. Pressing 2 kept the iron sword selected and started Hopak with a 200 ms link. Opening chat returned to idle. On a second run the front camera showed crossed arms and moving knees. Short forward and jump taps did not interrupt the loop. Switching to a diamond greatsword and choosing 4 played Salute with a 150 ms link. The hand rose to the brow, taking the weapon with it. The greatsword stance returned 1.35 seconds after the request. Java attaches held items to the chest during these emotes.

Both rigs passed the duration, loop and finite channel checks for all six clips. The wheel supports one editable page. Mouse selection, save and reload, audio, preview models, equipment placement and remote playback still need work.

## Beta 86 · Equipment during emotes

The client found all five Bedrock movement and jump mappings. In EF Range, the rear view showed a diamond greatsword across the back during Hopak. The tip came close to the floor. One tap of W stopped the dance and returned the sword to the shoulder. The host recorded the 200 ms transition into Hopak and a 150 ms return to the greatsword stance 7.95 seconds later.

The exporter applies the two default chest transforms from NeoForge RenderItemBase and cancels each hand transform. Reconstructing the item positions in chest space across all six exported clips gave less than 0.0002 model pixels of drift on both rigs. The test covers keyframes. Interpolation, transitions, offhand equipment and item-specific overrides such as tridents and shields still need comparison.

In first person the greatsword was outside the level view at rest. With the camera pitched down 40 degrees and the crosshair on the platform, both the iron sword and spear attacked. The client and host recorded 0.240779 blocks of forward travel for the sword and 1.201428 for the spear. Neither blade was visible in the sampled early frames. Those frames do not cover the entire attack.

## Beta 87 · Weapon trails

Both archives contain 86 trail windows and 44 item profiles. The animation windows and two particle textures match across the pinned JARs. The profiles differ for 23 items. Each build uses the dimensions that accompany its weapon art.

On the first pass through EF Range, the spear and hands appeared near the lower edge in first person. The rear camera showed the spear and diamond greatsword swings. The client submitted the first spear triangles at 327 ms in first person and 308 ms in third person, then the first greatsword triangles at 356 ms. The sampled frames showed no clear streak.

The revised build reverses the triangle winding, maps the tip to V = 0, normalizes U over visible samples and fades the tail. The rig test checks the spear tip at 375 ms, near-plane clipping, half opacity at 550 ms, double-speed sword timing and separate colors on dual daggers. Both archives pass the trail data, timing and installer checks. Visual confirmation is pending. The current projection draws over the scene and follows the current actor position, so it cannot yet reproduce world depth or travel during a sweep.

## Beta 88 · Standing camera and trails

The standing melee camera uses the NeoForge biped eye offset of 0.05 block and no extra forward offset. The slim model keeps the three-pixel arm and rotates around the same shoulder, elbow and tool axis as the classic biped. The third-person floor adjustment no longer shifts the first-person waist. Across 5,693 samples in 96 attacks, the correction restored 2,353 heights in 41 clips. An offline check found a point on the handle inside the palm in 2,968 paired grip samples across swords, daggers and gloves. These checks cover model coordinates.

The revised beta 87 showed a cyan greatsword arc in third person. The first beta 88 test showed the white spear trail in first person with a gap above the spearhead. The third-person greatsword arc still drew across the player. Both runs used host timing. The revised build enables the client animation clock independently of mob diagnostics and recognizes lowercase limb names. Live alignment still needs confirmation. Offline checks cover position history through a turn, a teleport reset and clipping triangles behind a box while preserving texture coordinates.

## Beta 89 · Contact sampling

The Forge 20.15.2 presets distinguish a single contact box from a sweep. Sweeps round the speed-scaled total of the preset and extra samples, with a minimum equal to the preset. For example, the tachi opener uses six samples at normal speed. Steel Whirlwind uses eight, with a minimum of four.

Across 129 attack and weapon combinations at four headings, only the tachi opener changed its forward hit range at normal speed. Against the 0.6 by 1.8 block test target, the outermost quarter-block sample moved from three to four blocks. This is a model-space check including attack travel.

In EF Range the opener registered one host hit on tick 10, taking health from 20 to 13.112. Rushing Tempo and the finisher also dealt damage. The renderer used the client animation clock on all four swings and detected 11 body boxes. Exact live starting distance, third-person occlusion and visual alignment remain unverified.

## Beta 90 · Trail curves

A four-point test of the two cubic segments reproduced all nine reference positions returned by NeoForge 21.17.3.1 CubicBezierCurve. The native renderer uses the item's interpolation count for each half tick. It stores past corrections per hand so a new wrist pose does not move the entire trail.

Beta 89 recorded client animation timing in both perspectives. The first player model supplied eleven boxes, but the rear camera consistently reported six shadows. The new build prefers the articulated model when a simpler pass follows and records both counts. In-game confirmation is pending.

## Beta 91 · Sprint and attack recovery

Forge and NeoForge supply a separate first-person greatsword run with an identity camera track. The two running poses share a 0.5333 second clock. Across all 33 exported keys, the minimum distance from the eye to the nearest blade column centre increased from 1.60 to 3.79 model pixels. In EF Range the isolated first-person run left the crosshair clear. Sustained sprinting through a turn still needs a gameplay check.

The tachi opener ends near (190°, 180°, 180°) at the wrist. Its idle rotation is near (10°, 0°, 0°). Interpolating the orientations keeps this equivalent pair stationary. The client recorded 21 bones entering the opener and returning to idle, with a 100 ms entry and 150 ms return. The character was upright in the sampled return frame. The side-facing stance and chained recoveries remain under review.

Both the bare and gloved openers triggered fist_auto1 at 1.25 speed with a left jab. The right glove was visible around the hand in third person and on an isolated second punch in first person. The new hotbar icon uses the model's GUI transform. The first-person spear trail remained visibly above the spearhead even though the initial rendered socket discrepancy measured 0.012 blocks. The rear camera reported only six occlusion boxes.

## Beta 92 · First-person trails

EF Range reported vertical projection scales of 1.000 for the world and 1.428 for the hand. All three spear openers used the clip clock, with a 0.032 block discrepancy before wrist correction at the first visible trail sample. The streak moved down toward the weapon. The captured frame missed the spearhead, so precise overlap remains unconfirmed. The tachi returned upright with the handle in the hand. Both rear views still supplied six rigid sections for trail clipping.

Run `python tools/check_player_gaits.py <jointed-archive>` to check the exported poses. Both views passed 28 gait checks and 801 tachi handle intersections. With the eye at 26.72 model pixels, the first-person greatsword sprint left at least 2.39 pixels between the eye and the blade surface. The third-person pose intersects that same point, which is clear of the actual rear camera. These measurements exclude interpolation between keys and player input.

## Beta 93 · Third-person trails

The jointed package includes eleven skin bounds measured relative to the model pivots. A rear-camera tachi opener in EF Range supplied all eleven sections and both hand matrices. The initial difference from the reference edge was 0.115 blocks before correction. Client and host both moved 1.243 blocks. The trail faded behind the shoulder in the sampled frame. Clipping against terrain and other actors remains unverified.

A temporary local test drove forward velocity at 0.26 blocks per tick with sprint enabled. Each pass started at the same point. The first-person and rear-camera passes selected the following clips once underway.

| Loadout | Running clip |
|---|---|
| Diamond greatsword | living.run_greatsword |
| Iron tachi | layer.tachi.run |
| Iron spear | living.run_spear |
| Iron longsword | living.run_longsword |
| Uchigatana | living.run_uchigatana |
| Crossbow | layer.crossbow.run |
| Glove, empty hand, iron sword, iron dagger, bokken, trident, iron axe, iron pickaxe, bow | run |

The sampled first-person greatsword frame left the view clear. Rear-camera frames showed the greatsword over the shoulder and a glove on the right hand. The table records clip selection. It does not establish visual continuity throughout every run, manual key handling, turning, or dual-wield and stance variants.

## Beta 94 · Combo trails

A temporary Creative test scheduled 48 attacks across the first-person and rear cameras. Each pass included a tachi chain, all three Rushing Tempo follow-ups, a dagger chain, three gloved and three bare punches, two greatsword strikes, a two-handed spear sequence and Relentless Combo. The spear cycled from strike two to strike one. These were air attacks without a target.

The client drew 16 main trails in each view. All 16 rear trails reported 11 body sections. Fourteen interrupted trails still had time remaining. Eleven produced visible triangles in a later frame. The first-person tachi opener reported less than 0.01 blocks of error before correction at 0.450 and 0.500 seconds. Intermediate samples reached 0.308 blocks. The grip remained in contact in a sampled rear frame. Exact visual tracking throughout the chain remains open.

## Beta 95 · Fast cuts

The Java tachi opener's trail follows a cubic spline between samples. At 459 ms the distance between that curve and the weapon tip in the original animation is 0.283 blocks. Beta 94 counted this as a grip error and shifted the curve toward the tip.

The client now compares the rendered grip to an independent armature path sampled at 240 Hz in animation time. An offline replay of 13 first-person timestamps from beta 94 measured up to 0.014 blocks between this path and direct evaluation of the supplied animation. Building the complete tachi trail averaged 0.098 ms over 200 iterations in an optimized local test. This measures the native calculation only. In-game visual comparison remains open.

## Beta 96 · Ranged attacks

Firing follows projectile creation on the local host. Bow, crossbow and trident releases keep their starting pitch for 3, 7 and 12 ticks respectively. Changing slots cancels the pose.

In two scripted Creative runs, one per camera, the host cancelled a bow draw, fired a bow, loaded and fired a crossbow and threw a trident. Each pass logged two bow draws, one reload, one charged crossbow aim and one release for each weapon. The test used item methods directly. It checks animation selection, leaving physical input and first-person rendering open.

Both passes also registered six damaging hits against a husk across the three tachi cuts and their Rushing Tempo follow-ups. At 459 ms into the opener, the first-person difference between the rendered weapon and its sampled path measured 0.020 blocks. Other samples reached 0.077 in first person and 0.116 in third person. These figures cover the opening cut only.

## Beta 98 · Dodge transitions

A backward roll from the tachi stance produced a 158-degree upper-arm change in 8 ms on beta 97. Recalculating the shortest turn every frame could reverse a moving joint halfway through its blend. Each joint now follows the same rotation direction across the 180-degree boundary. World and hand passes have separate pose histories.

The articulated player samples the first-person roll and step tracks on the same timeline as the body. Lateral steps share the body pose, as in the supplied Forge archive. Each Step holds its opening frame for the first 100 ms of the 450 ms action. Both packages passed timeline checks for the two rolls and four steps.

Two scripted Creative runs recorded a three-hit tachi chain, a single cut, two rolls and three Step directions per camera. The backward arm reversal did not recur. On returning from the single cut, the first-person hand pass and the visible rear-camera pass both kept the item joint stationary. An additional world pass during first person occasionally returned to neutral for one frame. Rolls still reset the legs at 634 ms, just before the host changes clips.

## Beta 99 · Finishing poses

The articulated player holds the last key of six dodges and twelve bow, crossbow and trident releases until the host sends the next pose. The original key times, damage windows, movement and action locks stay unchanged. The stock rig keeps its existing fade.

In EF Range the last roll sample stopped at 633.3 ms in both camera passes. The largest measured joint change between consecutive frames during the forward and backward rolls fell from 108 and 108 degrees to 19 and 26 degrees in the rear view. The hand pass recorded 15 and 13 degrees. Playback returned to walking and standing. These figures describe two runs at roughly 120 frames per second.

A separate world pass during first-person play still reported isolated neutral frames in the tachi stance. One scripted chain omitted its third input because the test scheduled the press and release on the same tick. That run did not test the third cut. The earlier complete chain on beta 98 remains the comparison for that transition.

## Beta 100 · Ranged poses

Forge AimAnimation interpolates from the forward pose toward the up or down pose by absolute pitch divided by 90. The articulated renderer now samples the matching joint at the same playback time. Swimming, gliding and moving creative flight select the lying track. The hand pass stays independent of this rotation. Stock players retain the discrete angles.

The Creative test moved one bow draw from 45 degrees up to 25 and 45 degrees down. Recorded pose weights were 0.500, 0.278 and 0.500, with the animation clock advancing from 0.008 to 0.340 and 0.392 seconds. The crossbow moved from 30 degrees up to 60 degrees down. Both camera runs registered one shot from each weapon. Prone use and first-person bow geometry still need direct comparison.

Both tachi runs registered all three cuts and one single strike. Each camera produced four trails. The isolated neutral stance sample did not recur after excluding animation calls that skip bone evaluation. Switching directly from the tachi to the bow while teleporting and changing pitch produced a sharp change in the hand pass. Ordinary item switching still needs a separate check.

## Beta 101 · Trail depth

The local trail renderer uses up to 64 animated cuboids from the current target, including its armor. It preserves world depth while mapping the target to the hand or world lens. The target guide can be hidden. The geometry must come from the same world, target and camera interval. A test with both lenses keeps the near triangle and removes the one behind the target.

In EF Range the iron tachi and Rushing Tempo drew six trails in each view and registered twelve hits on two husks. Five or six target parts were available when each trail started. A temporary area counter recorded partial clipping on eleven attacks. The second Tempo strike dealt different damage between passes despite the same armor calculation. Terrain, bystanders and remote trails remain open.

## Beta 102 · Follow-up damage

Forge AttackAnimation saves the victim's invulnerability timer, sets it to zero for the attack and restores the saved value. Bedrock now applies this to each validated host contact. The replay guard and per-phase victim limits still prevent repeated damage from the same strike. Tests cover accepted and rejected attacks, five initial timer values, removal and replacement of the target.

In EF Range, a scripted iron tachi chain against a resistant husk registered three cuts at 1.3776 health each and three Rushing Tempo hits at 2.36096 in each view. All twelve trails rendered. A preceding run without a focus target in the rear view missed the second and third follow-ups. That difference still needs a controlled comparison.

Both cameras also selected the expected sprint clips for paired iron daggers, paired iron swords, paired gloves, spear with shield and longsword with shield. The test drove sprint and velocity directly. It verifies motion selection only.

## Beta 104 · Bare-handed stance

Empty hands now keep the same first-person arm rig through the start and end of a punch as an equipped glove. This applies to the articulated pack in battle mode with Everyday movement enabled. The stock pack keeps its original idle view. An offhand map or shield does not select the bare-handed stance at rest.

On the first entry into the hand view there can be no previous pose to blend from. Attacks starting from ordinary idle can use the matching idle sample from the same player and world if it is less than 250 ms old. The two passes keep independent histories for the rest of the animation.

A scripted Creative comparison recorded both upper arms and both forearms across three punches, bare and gloved, in both views. During the first 80 ms of the opener after switching cameras, the largest first-person angle difference fell from 83.3 to 0.54 degrees. Samples through 400 ms of animation time differed by up to 1.75 degrees across the three moves, using interpolated rotations at matching clip times.

The package check verifies that each glove covers the fingertips and middle of the fist including the outer sleeve, and that neither moves independently of its forearm. These checks compare two Bedrock loadouts. Visual alignment against Java remains open.

### Weapon contact

Run `python tools/check_player_gaits.py <jointed-archive>` on a locally built pack. The check compares the world attachment and first-person mesh at the wrist. It tests the palm against weapon cuboids using the separating axis theorem at sampled animation keys. It includes the left weapon for paired cuts and Blade Rush.

The slim beta 104 pack had 6,933 direct contacts out of 6,934 samples in each view. At 0.400 seconds in the two-handed spear air strike the shaft touched only the outer sleeve. This remains an open fit issue for bare arms. The check reports this key and rejects additional misses. Geometry checks cannot establish the visibility of individual texture pixels, contact between samples or the final in-game projection.

## Beta 105 · Fast attacks

The jointed package evaluates each melee interval at four times the previous sampling rate. It retains the original keys and keeps intermediate samples where linear interpolation would miss a rotation component by more than 0.4 degrees or a position component by more than 0.04 model pixels. These limits apply to the sampled channels before foot placement. Combat timing and contact calculations are independent of the added keys.

The exported attack set grew from 5,693 to 7,788 pose samples before opening holds. During the Battojutsu dash, the sampled upper arm differed from the previous interpolated orientation by up to 13.67 degrees. Original upper-body keys agreed within 0.002 degrees. These are offline comparisons against the supplied motion data.

The slim pack has 9,371 grip samples per view including 1,073 tachi checks. At 400 and 408.333 ms of the two-handed spear air strike, the shaft touches the sleeve only. At 404.167 ms the finer sampling reveals a gap. The shaft centre and basis at those three instants agree with the Java BIPED hand transform and spear display within 0.003 model pixels. The grip test reports those instants separately and checks them against the reference. This does not establish the final appearance on either client.

## Beta 106 · Glancing hits

Forge 20.15.2 uses three face normals from each box in `OBBCollider.isCollide`. Each projection must overlap strictly. The previous test checked nine extra axes and accepted equality. The regression covers an angled tachi where an edge axis separates by 0.10 blocks, a nearby miss and exact face contact. Weapon dimensions are unchanged.

`AttackAnimation.hurtCollidingEntities` clips the pose interval to the active part of a strike. `MultiCollider` interpolates the actor between the previous and current tick over the entire sample sequence. A single `Collider` uses the current actor. Host tests cover all three Rushing Tempo follow-ups with a moving player. Rig tests compare moving and fixed samples on the same clip.

In a scripted Creative run in EF Range, four adult husks (0.6 × 1.9 blocks) each took six hits from an iron tachi. Each chain alternated three normal attacks with the three Rushing Tempo follow-ups. The run included first and third person with the crosshair above the target and again with the target highlighted. Lock-on was off throughout. All 24 strikes reduced health exactly once. The renderer logged 12 trails per view. This run does not explain the two misses against a target of unknown size in beta 102 or establish visual agreement with the Java client.

## Beta 107 · Trails in groups

The focused actor keeps its own silhouette. During a swing, the renderer also considers up to four nearby visible non-player mobs within nine blocks of the camera. Each contributes up to 16 animated cuboids. These limits bound the cost of clipping and can leave some areas uncovered in a dense group or on a complex model.

The targeting test checks both camera lenses with a blade in front of the target and partially behind a second body. It checks the same blade in front of both bodies, distance ordering, repeated IDs and out-of-range actors.

In EF Range, two scripted iron tachi chains each faced a central husk and two flanking husks. The host applied 28 health reductions over 12 strikes with no repeated target in a strike. Each central target took six hits and each flanking target took four. Both views submitted six trails. A diagnostic measured projected triangle area immediately before and after clipping against the flanking models. Three third-person swings and two first-person swings crossed the 1% threshold, including Rushing Tempo in both views. This measures geometry before the final screen crop. It does not measure pixel agreement with Java.

## Beta 108 · Swordmaster

Forge 20.15.2 and NeoForge 21.17.3.1 both apply the Swordmaster trail modifier after the attack has selected its trail. The lifetime grows by two ticks, independent of attack speed. Standard slashes use the Swordmaster texture. A dedicated katana trail keeps its own texture. The current HUD material does not reproduce the Java block-light increase.

The swing event comes from the weapon unless an attack phase overrides it. Swordmaster replaces the ordinary swing only. The dagger uses the small swing, the greatsword uses the heavy swing and the spear uses the rod swing. Impact selection follows the striking hand. A wooden axe, pickaxe or hoe still uses the tool's blade impact.

The rig tests compare expiry and sample counts for an accelerated iron sword, the katana texture on Rushing Tempo and an unaffected spear. The archive checker compares six swing definitions and their recordings against the supplied Forge JAR, along with the three trail textures.

## Beta 109 · Melee impacts

The integrated host captures each accepted strike before the victim can disappear. Playback uses the victim's feet for audio and a separate randomized point for the particle. Client events expire after 250 ms or a change in player, dimension or session.

Cut and blunt flashes use the supplied frames. Java advances the sprite index with integer division, so a four-tick cut visits frames 1, 1, 2, 3, 4. A two-tick blunt flash visits frames 1, 2, 3. The pack checker compares each decoded row in order. The blunt burst emits seven dust particles. Blades emit six droplets, and Eviscerate emits 50. The droplet texture currently uses Epic Fight dust in place of Java's vanilla drip sprite. Bedrock handles collisions and gravity.

Blood effects starts on, matching the reference profile. ModMenuBE saves this setting after the emote slots. Earlier controls and skill assignments are preserved.

In a scripted Creative run in EF Range, each camera covered a sword, dagger, greatsword, two-handed spear, glove, tachi and Rushing Tempo. The host registered 26 contacts across 14 attacks. The client submitted 24 blade and two blunt effects, one sound per contact and 14 swing sounds. All eight sound events reported active playback on repeat use. Ten handles were pending or inactive at the immediate check. Audibility and the exact flash frames still need verification.

The test temporarily applied Swordmaster to the tachi. In both views the sword trail lasted four ticks, greatsword and spear six, tachi eight and Rushing Tempo eight. The tachi basic used the Swordmaster texture and Tempo retained its katana texture. This checks rendering parameters with the passive supplied directly. It does not verify unlocking the skill.

## Beta 115 · Armor and movement

The torso still bends at the Java Chest joint. Its Bedrock attachment point now follows the collar at 24 model pixels. The exporter transforms this point through Chest and back into Torso space. Build mode and ordinary held items use the standard player model. Combat poses use a separate first-person controller.

The Forge movement formula smooths horizontal distance over a game tick with a factor of 0.4 and scales walk speed by 1.16. The speed penalty tests cover 18 weapon and tool cases at full diamond weight. The glove attack rate with the mixed netherite and diamond armor in EF Range was 0.995 for the opener and 0.796 for Relentless Combo.

The two roll tracks have a 100 ms entrance and 633 ms of authored motion. The host checks melee and projectile damage during the active dodge. These checks do not grant immunity to unrelated damage such as falls. Impact Guard, guard break and rear attacks have separate tests.

The jointed pack checks 3,122 crouching grip samples per view, including one- and two-handed poses. Contact tests measure the mesh against the hand. They cannot assess the quality of an entire motion in play.

In EF Range on beta 111, selecting a diamond greatsword moved the shield into the next empty hotbar slot and cleared the offhand. In the inventory preview the chestplate reached the shoulders. If the inventory is full, the host tries another hotbar slot. With nine greatswords and no free space, the offhand stack is preserved.

The beta 109 guard log recorded an incoming melee hit of 9 against Guard. Stamina after blocking was 14.7, without a parry or guard break. A separate test is needed to confirm the new roll timing against a live attack.

On beta 112 the glove sat at the right wrist in third person. Its punch entered the lower part of the first-person view. Switching to build mode showed the greatsword on the right. The combat greatsword and tachi were outside the sampled first-person idle frames. The greatsword opener took the target from 19 health to 4 on tick 10. Client travel was 1.333 blocks and host travel was 1.370. A glove opener moved 0.298 and 0.294 blocks respectively. Both were from rest.

Two quick Alt + S presses selected the forward roll on beta 112. Beta 113 carries mapped direction presses to the next input sample and gives held movement priority on each axis.

Three back rolls on beta 113 moved 3.32 blocks on the client and 3.46 on the host against 3.50 in the source. The helmet stayed upright during a roll while the weapon moved down. The jointed pack now separates the first-person roll from the world pose.

Beta 115 uses separate thigh, knee and shin attachments for leather, copper, chainmail, iron, gold, diamond and netherite. The boot and leg layers share the same knee pivot. Helmets include the turtle shell. The pack uses the [player armor atlas](https://github.com/Mojang/bedrock-samples/blob/main/resource_pack/models/entity/player_armor.json) and retains the [vanilla armor controller](https://github.com/Mojang/bedrock-samples/blob/main/resource_pack/render_controllers/armor.render_controllers.json) outside local third-person combat. Other packs that replace player armor attachables may conflict.

In EF Range, mixed-case binding strings left the arm and leg pieces at the wrong pivot. With lowercase bindings on the slim model, the diamond shoulder plates followed the greatsword strike and the netherite leggings bent above the boots. The back roll showed a tucked pose with the armor attached. Both back rolls after reloading the model measured 3.486 blocks on the client and host. The forward rolls measured 3.514 and 3.539 on the client and 3.514 on the host. The full rotation and exact Java timing still need comparison. Other materials, trims and dye colors have no live visual check yet.


## Beta 119 · Armor, grips and movement

The jointed profile fits the helmet, chest, arms and legs to the armor bounds in both reference archives. The shoulder width follows the selected skin. The knees have separate thigh, shin and kneecap surfaces. These rigid pieces approximate the Java mesh. A geometry test checks for coplanar faces between armor pieces, against the skin and inside the arms at 0°, 45°, 90° and 125° on both skin widths.

Build mode leaves the pickaxe, axe, shovel and hoe on Bedrock's item renderer. Custom blades use a separate one-handed grip for each camera in build mode. Ordinary items keep their normal poses in both modes. A main-hand glove with an empty offhand draws a matching left cuff without creating another item or changing the equipped skills.

Rolls keep the head tuck in third person and the horizon upright in first person. In beta 118, travel at the last roll tick measured 3.539 blocks on the client and 3.514 on the host going forward, against 3.519 in Java. Going backward it measured 3.325 and 3.464 against 3.500. Client prediction still differs on the back roll. Kneeling and sneaking use the combat pose without a second vanilla crouch rotation. Offline checks cover 3,169 crouch grip samples in each view.

In the beta 119 slim profile, the diamond helmet, chestplate and boots with gold leggings appeared together in the inventory and in combat. Both gloves appeared with a single equipped item. On level ground, client and host each measured 3.486 blocks backward and 3.514 forward. A scripted movement check under slabs selected the tachi kneel, sneak and kneel poses in sequence. The helmet can intersect a low ceiling.

The first roll test showed alternating gold and diamond stripes at a deep knee bend. The knee inserts now sample inside the last row above the boot cuff. The shin keeps the original boot texture. The stripes were absent in the sampled forward recovery and backward tuck after reloading. In that session three back rolls again measured 3.325 blocks on the client and 3.464 on the host. Check frame timing and position after reconciliation before treating prediction as verified.

## Beta 120 · First-person armor

The combat pack now defines a separate chestplate mesh for the first-person camera. It follows the arm, elbow and forearm joints and excludes the torso, helmet and legs. This matches the part selection in NeoForge's WearableItemLayer. All 29 player armor definitions retain the installed game's material and texture assignments.

In the slim profile, a diamond helmet, chestplate and boots with gold leggings sat on the correct parts in front, rear and inventory views. A single glove item showed both wrist pieces with an empty offhand. A first-person jab brought the glove into view but left the upper arm outside the frame. Sleeve visibility, surface effects and flicker throughout motion still need checks.

## Beta 121 · Skin width

The jointed pack includes both classic and slim arms. The local player, gloves, equipped weapons, chestplate and trail clipping use the same width. Standard skin geometry takes precedence, followed by a known Persona arm size. Unrecognized geometry keeps the pack default. This selection does not reproduce custom skin geometry.

Both models passed the packaged gait and grip checks in both camera views. The slim spear air attack still has a gap at 0.404167 seconds. In the preceding mixed-armor test, the backward roll reached 3.324 blocks on the client and 3.464 on the host at tick 15. These readings precede the check for a settled position.

On the test client the local skin resolved to classic after the world loaded with a slim default. Both gloves stayed on the wrists in the sampled front, rear and left jab frames. The diamond shoulders followed the raised arm. Switching to a slim skin in the same session still needs a check.

## Beta 122 · Armor previews and roll recovery

Changing the helmet in beta 121 temporarily widened the shoulders while the HUD preview was visible. The world armor now reads the player's equipment state independently of that preview. On a classic skin the turtle shell and mixed set loaded together. The shoulders stayed aligned in the sampled third-person swaps to diamond, copper, chainmail, leather, iron, gold and netherite. The diamond inventory preview also kept the chestplate on the torso. Check the dense chain texture around the knees, continuous motion, dyes, trims and glint separately.

Two backward rolls on flat ground ended at 3.3245 blocks on the client and 3.4645 on the host. Six ticks later the readings were 3.3245 and 3.4540. Turning to face a cardinal direction removed the lateral difference, but the backward distances were still 3.3497 and 3.4733 after six ticks. Prediction remains unresolved.

## Beta 123 · Roll timing and chainmail

The local roll now waits for the host to advance each movement sample. Forge 20.15.2 AnimationPlayer.tick marks a non-repeating clip ended when the clock passes its duration. Layer.update then skips DynamicAnimation.tick. At 20 ticks per second the final movement sample in a 0.6333-second roll is 0.60 seconds. The rig regression checks both that sample and the full curve endpoint.

In Creative on flat ground, three forward and three backward rolls were measured at the end of the action and again six ticks later. The first pair faced 0 degrees and the remaining pairs faced 35 degrees. Both simulations measured 3.5142 blocks forward and 3.4861 backward. Forward and lateral differences were below 0.0001 blocks. Repeat across launches, with obstacles and with held movement. These samples do not establish damage immunity.

Chainmail leggings now use a separate knee mesh. With the boots removed, the checker pattern continued over the knee in the front and side views. The chainmail elbow still showed a solid circular patch from the side.

## Beta 124 · Low ceilings and chainmail sleeves

The original Java kneel and sneak tracks put the helmet through an upper slab in Bedrock. A local collision check now adjusts the third-person lean when crouching under a low ceiling. This is a Bedrock adaptation. The open-air and first-person angles stay on their original tracks. The packaged rig check sampled 1,872 poses per arm width with the feet grounded, head pitch preserved and helmet below 24 model pixels.

In a Creative copy of EF Range on the classic skin, the chainmail helmet and diamond helmet both cleared the underside of a 1½-block opening at rest. The tachi stayed visible on the weapon side with diamond shoulders, gold leggings and diamond boots. The chainmail sleeve kept its checkered edge in the side and rear views after removing the extra elbow layers. Both gloves were at wrist height with one glove equipped. Moving through the edge of the opening, other skins and observer views still need checking.

## Beta 124 · Armor finishes

A gold Sentry trim applied to a diamond chestplate at the smithing table appeared on the torso and both shoulders in combat, in the inventory and after reloading EF Check. A leather tunic dyed red in a cauldron showed the dye on the chest and both sleeves with the glove equipped. Both checks used a classic skin. Diamond leggings were visible at the corners of the tunic hem at idle. See the texture comparison below.

Protection I diamond leggings showed an enchanted icon. The world views did not establish that the glint was visible on the legs. The pack test checks the trim texture selection, leather materials and enchantment texture across all 29 player armor definitions.

## Beta 125 · Waist and hip joints

The hip inserts now sit inside the belt as the thigh turns. Across the sampled idle pose the smallest clearance on either player model was 0.0586 model pixels. The earlier insert failed the same check on the left side.

In EF Check the iron chestplate and dyed leather tunic both showed diamond leggings through the stepped hem on the classic skin. The Java 1.21.1 chest textures leave six, four and zero opaque pixels across the last three front rows. The waistband is visible by design. The clearance check covers the added inserts only. Thigh corners can still cross the plane of the chestplate when the leg turns. Check the opaque panels in motion.

## Beta 126 · Roll clearance

In a second launch on beta 125, two backward rolls covered 3.486076 blocks each and two forward rolls covered 3.514199 each. The host and client agreed at recovery. Three pairs of readings also reached the six-tick follow-up. The first backward roll went straight into a forward roll before that follow-up.

In the beta 125 animation data the outer helmet reached 1.93 model pixels below floor level and the forearm reached 3.18 pixels below. Beta 126 raises the rendered pose during the tuck using the helmet, torso and arm panels on both widths. The packaged checks sample each key in both directions with a tolerance of 0.001 model pixels. The boot soles keep their usual overlap with the floor. The movement trace now compares recovery to the last applied sample at 0.60 seconds. Travel, collision and camera timing are unchanged.

In the classic skin side view the helmet stayed visible through the sampled forward and backward tucks with diamond armor and gold leggings. Free travel measured 3.486076 blocks back and 3.514199 forward. Against a wall, the first back roll stopped at 0.953667 blocks and the second traveled zero. Rolling away traveled 3.514200. All five client and host readings agreed at recovery and six ticks later.

In Normal Survival a husk hit during back-roll tick 12 with 3 incoming damage. Health remained at 20. The following attack outside the dodge reduced health from 20 to 18.937143 before regeneration. The roll spent 8.8 stamina. The loadout retained Roll through a subsequent fall death.

## Beta 127 · Dodge sources

Forge 20.15.2 DodgeAnimation checks for a causing entity and excludes magic, explosions and damage marked to bypass armor, invulnerability or dodge. The integrated host now resolves the attacker before awarding a dodge, stamina refund or passive credit. The Bedrock mapping includes melee, projectiles, rams, charges, mace smashes and thorns. Source tests cover these causes with and without an attacker and reject magic, explosions, fireworks, fall damage, sonic booms and void damage. Custom Java damage tags have no automatic mapping.

On Normal difficulty in the enclosed Survival lane, a back roll against a wall registered a husk miss at tick 2 (3 incoming damage, 20 HP before and after contact). The next unprotected hit left 18.937143 HP. A second encounter registered a skeleton projectile miss at tick 4 (5 incoming damage). The projectile trace records the defense decision only. The wall held travel at zero on the client and host in both encounters.

## Beta 128 · Between roll frames

The helmet could dip 0.18 model pixels through the floor between two back-roll keys even though both keys cleared the floor. The exporter samples the turn in eighths and lifts the adjoining poses together. The largest vertical change is 0.185 model pixels backward and 0.122 forward. Comparing the two packages showed changes only to waist and leg positions in the two roll clips.

The packaged motion check samples each interval in twelfths, including times outside the export samples. The head, helmet and main chest and arm panels stayed above the floor within 0.001 model pixels on both skin widths. This checks the animation data. In-game blending and the boot contact line still need visual comparison.

## Beta 129 · Left armor joints

The strips around the left elbow, knee and hip now follow the same mirrored texture orientation as the main plates. Neighboring joint pieces previously shared a texture table and reversed each other's changes. The regression compares each left face with its right counterpart, including the swapped side faces, on both skin widths. It covers leggings, boots, chestplates and the separate chainmail cuts. Check asymmetric trim details at the bends in game.

## Beta 130 · Back roll recovery

After a glove attack, two back rolls in beta 129 reached 3.504396 blocks instead of the expected 3.486076. The extra movement matched one tick of ground drag on the previous step. The host caught up one tick after recovery. Separate trials at 35° and 0.011° finished within 0.0001 blocks of the reference.

The final moving frame now checks for that drag pattern on each side. It can correct at most 0.02 blocks through normal collision handling. It skips lateral movement, larger pushes, airborne movement and Step. The regression replays the recorded values and checks that unrelated movement stays untouched.

Two back rolls on beta 130 reached 3.486076 blocks on the client and host through six ticks of recovery. The first followed a glove punch. Both used the normal last step. The correction itself has only been exercised by replaying the beta 129 trace offline.

## Beta 131 · Player surface clearance

The knee inserts, shins, jacket and shoulder seams now have separate surfaces where neighboring panels overlap. The armor meshes are unchanged. The player surface bounds and floor clearance for both rolls were regenerated from the revised geometry.

The previous face check skipped most skin and clothing pairs. Removing that exclusion exposed 126 combinations of overlapping face names and directions at the original four angles. The revised meshes passed the same test in five-degree increments from 0° through 155° on classic and slim. This checks coplanar faces at the sampled bends. It cannot rule out depth flicker at a distance or clipping during independent hip rotations.

The packaged gait check covered 28 movement clips per view and skin width. The slim spear draw still follows the Java tool transform at 0.404167 seconds, where the shaft briefly leaves the sleeve.

In beta 131 the same extra drag appeared on three back rolls. Each applied 0.018320 blocks of correction on the final moving frame. The host still read 3.422467 blocks at the end of the roll and reached 3.486076 one tick later. The client and host held that distance through six ticks of recovery. Three forward rolls reached 3.514199. A side view on classic showed the leggings following the tucked legs and the gloves at the wrists. Glint on the worn leggings was inconclusive.

## Beta 132 · Trident and stock armor

Removing the old attachment restored the upright build pose. In combat the side view showed a held shaft moving with the swing, but switching modes left a second trident fixed on the right in first person. The beta 134 follow-through showed both models at once. Changing the cached hand item failed to remove the duplicate and was discarded.

Build mode and the inventory preview use the installed player's armor render controller. The stock item, material, texture, parent setup and offset entries matched all 29 player definitions in the 1.26.10 resource layer shipped with Bedrock 1.26.60. The generic and player controllers use the same enchantment condition. The change alone does not establish glint visibility.

## Beta 135 · Trident poses

The player attachment uses Bedrock's trident geometry and wield controller for the normal grip, raised throw and Riptide. During a local first-person combat pose it yields to the animated wrist. The thrown entity, inventory and native hand cache are unchanged.

In Creative on Bedrock 1.26.60, switching to build mode showed the upright trident at the right. Switching back cleared that model. A first strike sampled after a 635 ms delay showed one moving trident in line with the arm. A side camera showed the shaft in the hand at rest and during extension. The first-person idle weapon was out of frame. Java idle framing, charged throws and Riptide still need comparison.

## Beta 137 · Shared trident grip

Beta 136 moved the third-person combat trident to the same wrist mesh as first person. With the classic skin and trimmed diamond chestplate, the side camera showed one shaft at idle and one in line with the extended hand during the first thrust. The build and combat views both showed gloves on the hands. Protection IV netherite leggings were equipped for a darker comparison with chainmail boots. The enchantment was visible on the held item. Its intensity on the worn leggings remains inconclusive.

Beta 137 ends the shaft at the collar to remove an overlap with the crosspiece. The forward reach stays at 20 model pixels. The archive test now checks which mesh the player and item actually select. It rejected the previous mixed setup in beta 135 and passed on both newer packages. The seam correction still needs a close moving view.

## Beta 139 · Bow and crossbow grips

The combat bow and crossbow follow the left wrist. The Java renderer uses the offhand joint with the right-hand display transform. The pack checks both transforms against the item skins. A first attempt with texture meshes left both weapons invisible in combat. Closed pixel models restored the bow in a side view and the crossbow in first person and a front view.

Switching to build mode with the crossbow moved it to the right hand. The trimmed diamond shoulders returned to neutral after resetting the full pose. Check the draw and loaded frames in motion, including enchanted equipment, before signing off on ranged rendering.

A timed Creative test exercised the item methods on the local host. The interval from shot to idle was 149–151 ms for six bow shots. Seven crossbow shots returned to the hold pose in 349–351 ms. Eight crossbow reloads reached aim in 1,249–1,250 ms. These are host log intervals. They do not measure client frame timing or physical trigger response.

The side and overhead cameras showed the raised bow with a drawn string and arrow, and a level crossbow at aim. The bow filled the left edge of the first-person view. The crossbow stock was difficult to see behind the arms in first person. The temporary host test did not visibly update the loaded bolt on the client.

The charged crossbow persisted after a full restart with the normal beta 139 DLL. One right click fired the bolt. The host returned from the firing pose to the hold pose in 351 ms.

## Beta 140 · First-person crossbow

The first-person combat crossbow now shares the player's left wrist mesh. The third-person grip and stock build-mode controllers remain separate. The draw uses the Java 1.21.1 item model thresholds at 58% and full charge. Charged ammunition and enchantment state come from the client stack. Pack checks compare the grip pivot and rotation on both arm widths.

A timed Creative reload with an inventory update raised the stock across the forearms and left the crosshair clear. The weapon lowered after firing. Switching to build mode showed one crossbow on the right. The lowered combat pose fills much of the bottom of the screen. Direct Java framing, distinct bolt and firework textures, Quick Charge and glint still need comparison.

## Beta 142 · Ranged camera animations

Both supplied Java versions contain the same six dedicated first-person ranged animations. The client loads ten upper-body joint tracks per clip. The camera preserves the Root translation from the source animation. Third-person pitch and prone poses still use their own data.

| First-person clip | Java duration | Samples per joint |
| --- | ---: | ---: |
| Hold crossbow | 2.6667 s | 161 |
| Reload crossbow | 1.1667 s | 71 |
| Aim crossbow | 5.3333 s | 321 |
| Fire crossbow | 0.3333 s | 21 |
| Draw bow | 0.6 s | 37 |
| Release bow | 0.2 s | 13 |

In beta 142 the bow sampled its first-person pose at the same fraction of the host action. Beta 144 changes that timing as described below.

Beta 141 applied offsets directly to the bone positions. Both hands disappeared in the first-person crossbow test. Beta 142 preserves each joint's parent-relative origin when applying camera tracks or blending third-person pitch. The regression test includes an offset shoulder and checks that unrelated joints stay in place.

In a Creative test with timed item use, the loaded crossbow and bolt appeared below the crosshair. The drawn bow filled much of the left edge. A side camera showed connected shoulders and elbows with the bow aimed 45 degrees up and the crossbow aimed 45 degrees down. These samples do not establish grip accuracy throughout the draw.

## Beta 143 · First-person bow

In combat the bow now shares the player's left wrist with the crossbow. Each item uses its own texture array. The bow switches draw stages after 13 and 18 ticks, matching the 0.65 and 0.9 pull thresholds in the Java 1.21.1 item model. The crossbow's loaded ammunition has no effect on the bow. The third-person models still use the item attachment, and build mode uses the vanilla controllers.

A timed draw on the classic skin showed one bow on the right with the crosshair clear. At level pitch the resting bow was outside the combat view. After switching to build mode and starting another timed draw, the bow was missing. Equipping the crossbow, a plain bow and then the Power I bow restored the standard models and purple glint. Switching back and forth without scripted use kept the enchanted bow visible in build mode. Combat glint and the missing model during the timed sequence remain open.

## Beta 144 · First-person timing

The first-person bow now samples elapsed animation seconds. Its longer draw and release tracks no longer accelerate to finish with the third-person tracks. Dedicated ranged poses use standing eye height. The ordinary body retains the 0.05-block lowering from the fallback branch of Java's FirstPersonRenderer.

The 5.3333-second crossbow aim uses elapsed animation time across the shorter 0.4333-second loop. The native rig test checks 13 wraps, repeated frames and a small backward time step. These checks cover playback arithmetic. A direct comparison of release frames and the enchanted bow in combat remains open.

### Java visual reference

In NeoForge 21.17.3.1 at level pitch, the resting bow is below the frame with a small part of the left arm visible. The charged crossbow appears centered below the crosshair. Firing an arrow brings the unloaded crossbow to the lower left. At 45 degrees down, the resting bow, pickaxe and axe remained below the combat view. Switching to build mode showed the axe and bow on the right. These were live checks in a Creative copy with the first-person model enabled. The earlier Bedrock samples agree on the resting bow and crossbow sides. The full draw and release still need matched frames.

### Ranged grip checks

Run `python tools/check_ranged_grips.py <client-zip> <java-1.21.1-client-jar>` with a local Java client. The check reads ten sprite masks and tests each bow or crossbow pose against every matching sprite, including both loaded crossbows. Beta 144 passed 3,644 contact samples per skin width. Moving the bow 32 pixels away in a test copy triggered a failure on the first aim frame. This measures contact with the left palm. The check uses the original Java textures. Third-party silhouettes can differ.

A second check tracks the nock pixel in each of the three bow draw sprites against the right hand. It simulates two seconds of uninterrupted draw at 20, 60 and 120 updates per second. All 400 samples per skin width intersected the hand. This checks the sampled geometry and excludes the transition from idle, partial releases and client rendering.

## Beta 145 · Crossbow reload

The ordinary crossbow took 25 ticks to reload in the Creative test. The 1.1667-second reload clip could finish before the host switched to charged aim. The articulated profile now holds the final reload pose until the host selects the next action. An interrupted reload can still return to the resting stance. Enchanted and plain bows use separate material selections in the first-person player renderer.

The grip check now compares the two camera models in wrist space, including all six faces of each pixel. It also covers the 18 third-person ranged clips. Both skin widths passed 6,780 contact samples each, plus 400 first-person bowstring samples each. The check covers authored keys and does not simulate a whole Bedrock render frame.

In the timed Creative test the host reported an empty crossbow after firing. Reload started at 03:10:29.891 and charged aim resumed 1.25 seconds later. The charged model was visible below the crosshair without re-equipping it. The Power I bow showed no clear glint in the combat sample, even with separate materials. The client had detected the enchantment in the previous test. Glint remains unresolved.

## Beta 147 · Enchanted weapons

First-person combat draws some weapons on the player model. In the Creative test, the player renderer received no item stack and its enchantment flag was off even when the equipped bow had Power I. Enabling the flag for the duration of the player draw restored the purple sheen. At the same draw time, the ordinary bow stayed brown and the visible skin stayed black. This comparison used a timed diagnostic build with the classic skin.

The two wrists now select materials independently. The cosmetic left glove follows the main glove when that hand is empty. A real offhand item uses its own enchantments. Build mode keeps its existing equipment renderer. Third-person combat uses the same bow and crossbow draw thresholds as first person, including the selected arrow or firework on a charged crossbow. The generated pack checks compare both cameras' texture selection and the ordinary and enchanted wrist meshes.

In the installed beta 147 build, an Unbreaking I crossbow showed a loaded arrow and purple glint in the first-person and overhead views. The trident thrust played against a floor block without breaking it. The third-person trident still needs a clearer glint comparison.

## Beta 148 · Climbing

Both Java versions define the same playback rule in the BIPED_CLIMBING speed modifier. The entry transition advances forward. After that, vertical movement below 0.04 blocks per tick holds the current frame. Ascending advances the animation and descending reverses it. The Bedrock player now uses this rule on the looping 0.8-second climb clip. The host asks Bedrock whether the player is on a climbable block, extending detection beyond the previous five block names. Grounded players keep their normal stance.

The native tests exercise both directions at the threshold, small movements, a stationary hold, entry while descending and invalid position data. Wall orientation, the Java weapon stow pose and multiplayer observers remain separate checks.

In EF Check, the player descended 20 blocks on a south-facing ladder. The host selected the climb at 03:30:49.297 with a 160 ms transition and returned to idle at 03:30:54.297. The rear view showed a bent knee and a raised hand. The trident crossed the helmet during the climb. Java moves both tool joints to the chest for this pose. The ladder test did not measure the direction of each rendered frame.

## Beta 149 · Carrying weapons on ladders

The Java climb moves both tool parents to Chest and restores the hands when it ends. In the articulated combat profile, a ladder now switches the wrist meshes to the torso. This uses the two default chest matrices from RenderItemBase and the supplied item skins for the bow, crossbow, trident and katana sheath. Gloves remain worn. Equipment stays in the inventory and the first-person camera hides the stowed mesh.

The package tests compare cube counts, dimensions and face coordinates against the corresponding wrist models on slim and classic skins. They also check that the glove has no back copy. The exporter checks the three basis vectors after converting each chest rotation to Bedrock angles. The attachment tests do not establish clearance against every armour combination.

## Beta 150 · Chestplate clearance

The first ladder comparison showed the middle of the trident shaft passing through a trimmed diamond chestplate. The pack now moves the back mesh outward only as far as needed to clear the torso shell by 0.04 model pixels. This is a Bedrock adjustment for the thickness of the closed meshes. It leaves the Java rotation and the hand position unchanged. The same clearance applies without armour.

## Beta 151 · Climbing with tools

In the Creative test world, a diamond pickaxe appeared twice during descent in beta 150. The climb pose now hides the handheld copy while the back attachment is visible. With a trimmed diamond chestplate and enchanted netherite leggings, the pickaxe appeared once on the back during descent and returned to the hand on landing. The trident shaft also stayed visible across the chestplate. Camera-independent ladder facing still needs a separate check.

## Beta 152 · Ladder direction

The combat rig uses the ladder facing at the feet or the block above for current and previous body yaw. The camera remains independent. A side view on a south-facing ladder showed the torso facing the rungs while the camera faced west. All four block directions have unit coverage. Vines and other climbable blocks retain the game’s body direction.

In a separate control test on beta 151, a trident click during descent produced no attack playback. A grounded click played trident_auto1 in both views.

## Beta 156 · Riding and seated travel

Boats and minecarts use the seated clip. Horse-family mounts and camels use the riding clip. Greatswords and longswords move to the back on those mounts. A supported mounted strike requires a saddle and a mounted combo. The collision sweep follows the living mount’s heading and excludes the mount itself.

- In beta 153 the host selected the seated clip for a boat and the mount clip for a horse. An overhead check showed both boots inside the boat and the trident in hand. The greatsword returned to the hands after dismounting.
- In beta 155 the rider faced along the horse, with the greatsword on the back. Selecting a trident restored the handheld model. Two clicks on a saddled horse triggered the spear mount attack in the body and first-person tracks at 0.861 speed. The greatsword click produced no attack track.
- In beta 156 a mounted trident strike reduced a husk from 20 to 11.144 health at tick 13. The host dispatched 11 mounted reactions during incoming attacks. The 600 ms recoil still needs a clear visual check, as do strikes during turns and other vehicle types. Custom vehicles default to the seated pose.

## Beta 157 · Tsunami recovery

The normal and reinforced trident skills arm landing recovery 350 ms into the Java attack timeline. Leaving the ground and touching down triggers the 833 ms player animation once. Swimming, mounting and leaving combat cancel the pending recovery.

On the integrated host in Creative, the dry cast entered recovery after 1.65 seconds and the rain cast after 1.55 seconds. Each of three casts started one 17-tick recovery. A separate three-block drop played the ordinary fall animation without that lock. Third-person dry casts showed the bent knees and raised trident during recovery. Underwater exits and multiplayer timing still need comparison.

## Beta 158 · Rider and trident reactions

A mounted hit used to resend the riding pose on the same tick as the recoil. Both mounted hits and Tsunami landings now use the player's main animation track. The host holds the final pose until movement resumes.

In a controlled mounted hit the client linked the 21-bone pose over 80 ms. The host resumed the riding animation 601 ms after the hit track started. The captured frame did not clearly show peak recoil. A dry Tsunami still showed the low landing pose after dismounting.

## Beta 159 · Sleeping and head movement

Combat mode uses the Java sleeping cycle on the local third-person player. The neck is aligned to Bedrock's pillow position while the shoulders follow the 2.6667-second breathing cycle. Build mode keeps the stock sleep pose. The mounted hit and Tsunami recovery also retain their source head rotations.

Both model widths passed the pillow and breathing checks. In Creative on Bedrock 1.26.60 the armoured player lay along the bed with the boots at its foot. CinematicSleep 1.0.4 completed its orbit and returned to the normal camera. The camera distance obscured fine details around the helmet and held item.

### Beta 160 · Death and respawn

The combat rig switches to the 1.3333 s biped death clip when health reaches zero, retaining combat mode independently of the selected slot. Sleep, emotes and attack poses yield to it. Both arm widths passed exported floor clearance checks. EF Check on 1.26.60 returned to a standing armoured sword pose after a Survival death and respawn with inventory retention enabled. The first captured death screen already showed particles and no body. Full playback and Java’s 0.16 s transition remain unverified. Bedrock’s removal clock is unchanged.

### Beta 161 · Short hit reactions

On foot, an active combat locomotion track now yields to the player projection of biped/combat/hit_short. The mob projection remains separate. The player uses the original head, arm, shin and wrist motion, with a 50 ms entry and a 33 ms follow-through. Stagger duration comes from the host. Both rig widths passed the recoil curve, gait and grip checks.

In EF Check, a command dealing two points of entity damage attributed to a husk produced impact 0.5 and six ticks of stagger. The host started player_hit at 04:49:50.960 and returned to fall at 04:49:51.260. The client linked 21 bones at 04:49:50.988. The camera caught recovery, leaving peak recoil and natural mob contact to check separately.

### Beta 162 · Heavy recoil

Incoming humanoid hits now read Knockback from the attacking weapon. A long stun on foot uses the 0.75 s player hit_long clip with an 80 ms transition. Mounted reactions still use hit_on_mount. The unarmoured host test distinguishes Knockback I and II on a netherite greatsword.

EF Check confirmed the husk held the enchanted netherite greatsword. A controlled damage command attributed to it logged 6.076 impact and 17 ticks. The client linked 21 bones with an 80 ms transition. The next host movement packet arrived 846 ms after the hit animation started. The captured frame shows recovery. Natural contact, peak recoil and the effect of wearing armour before the first hit still need comparison.

### Beta 163 · Armour before the first hit

The host updates worn stun armour on each living tick so resistance can build before combat. Death clears the accumulated state. In EF Check the same 6.076 impact now found 10.5 stun armour and a 0.5833333 reduction before damage. It selected short recoil for seven ticks. The host test gives eight ticks with zero knockback resistance and seven with 0.1. This supersedes the first-hit behaviour observed in beta 162.

### Beta 164 · Greatsword knockdown

Greatsword-equipped zombies, husks and drowned can initiate a two-swing chain or the heavy strike within three blocks. The heavy strike uses a separate 100-tick cooldown when selected independently. The chain offers a 30% follow-up. The dedicated impact starts the player knockdown. Once grounded past the Java wake-up threshold, the dodge input can spend six base stamina for a left or right recovery.

The source rig tests measured 2.491 and 2.501 blocks of lateral root movement. Both swings and the slam contacted the fixture at 2.99 blocks. An already active second swing or slam could reach the four-block fixture. None reached five. In EF Check the husk's natural slam connected on tick 21. The next ordinary strike left health unchanged during the 49-tick knockdown. A renderer refresh after respawn restarted the clip 100 ms in. The follow-up build defers that refresh until recovery ends. Live directional recovery, damage and pose alignment remain under review.

### Beta 165 · Reaction playback

The renderer waits for the active body reaction to finish before refreshing the stance on input activation. The first live trial recorded a normal forward roll and a fall from the platform. It did not exercise the wake-up or establish that the duplicated playback is gone. The disposable world was restored after the trial.

In the enclosed EF Check trial two natural slams each produced one knockdown start. During both knockdowns the next ordinary contact left health at 20. Left recovery started two seconds into the first knockdown. The host and client each measured 2.491051 blocks at the grounded endpoint. Another strike 100 ms after the motion window displaced the player. The greatsword crossed the floor during the recovery. Right recovery and the respawn-specific refresh still need live comparison.

### Beta 166 · Mounted recoil

The Java player selects the mounted reaction before distinguishing stun types. Mounted recoil now releases the player after the same 12 ticks as the seated animation. It no longer carries the on-foot knockdown state into a dismount. Host tests cover short, long and knockdown strikes on a rider. A live dismount during recoil is still outstanding.

### Beta 167 · Dodge collision

The Forge DodgeAnimation tick event supplies width and height on both sides of the simulation. After the 100 ms link, the roll requests 0.6 × 0.8 blocks, Step 0.6 × 1.65 and knockdown recovery 0.8 × 0.6. The native movement hook scopes the dimensions to physics, preserving the feet and horizontal centre after collision. The damage hook checks dodge timing separately. Tests cover both timing boundaries, all three dimensions and restoration after displacement.

The first EF Check trial stopped at the glass after 1.216757 blocks on both sides. Restoring the standing box on return from normalTick was too early for the movement request.

### Beta 168 · Movement timing

The dodge box now lasts until the following player tick. The host and client track their own dimensions and restore only an unchanged dodge box on the same actor. No component pointer survives the tick.

In EF Check both simulation sides used a 0.6 × 0.8 box at tick 3 and returned to 0.6 × 1.8 at tick 15. Both cleared the one-block opening in both directions. Forward travel was 3.514200 blocks and backward travel was 3.486077. Filling the opening with stone stopped the roll at 1.188634 blocks. Step, wake-up, ending underneath a low ceiling and interruption still require individual checks.

In a second trial, finishing under the glass retained the native 0.6-block crawl height. Backward recovery into open space returned the player to 1.8 blocks. Step used 1.65 blocks of height. Open travel measured 1.342 forward, 1.344 backward, 1.518 left and 1.437 right. The one-block opening stopped forward Step after 0.188 blocks.

A natural slam allowed right recovery with Step equipped. The 0.8 × 0.6 box activated, but the player left the platform after 2.097 blocks. Both sides recorded the fall. This exposed a risk when the wider wake-up box starts against a wall.

### Beta 169 · Recovery beside walls

Wake-up checks the proposed box against native block collision shapes. It retains the player's current width when expanding would overlap a solid block. The height still follows the recovery clip. Tests cover a wall flush against the player and clear space over a floor.

In EF Check three right recoveries started against glass after natural slams. Both simulation sides retained 0.6 width, stayed grounded and reported zero travel into the wall to six decimal places. An ordinary strike missed on wake-up tick 14, which needs an endpoint timing check. Forward rolls avoided actual contacts on ticks 4, 7 and 8.

### Beta 170 · Dodge protection

Forge ServerAnimator publishes the destination attack result when installing the transition. DynamicAnimation advances the clock once during installation. AnimationPlayer changes clips on strict overshoot, and the server updates entity state before replacing an ended clip. Counting the activation tick as zero, the protected ticks are 0–8 for Step, 0–13 for wake-up and 0–14 for Roll. The collision change still starts after the transition.

The host test advances both clocks in 0.05 s float increments and compares the result with the damage filter at every tick through tick 19. This corrects the previous two-tick delay and the extra protected tick caused by the stored 0.6 s duration rounding upward. In EF Check a timed command attempted one point of entity damage every tick. Two backward rolls each recorded misses on ticks 0–14. Two forward Steps each recorded misses on ticks 0–8. These are controlled damage calls on the local host, separate from the natural husk contacts. The wake-up boundary still needs live confirmation.

### Directional dodge facing (beta 171)

Roll turns the body along the selected axis. Side Steps and lateral wake-ups keep the original facing while travelling at right angles. Forward and backward diagonal Steps retain their 45° offset. The local body override leaves aim, ladder and mounted orientation alone. Direction tests cover all nine input pairs. Live appearance still needs review.

In beta 170 the same equipped player started each Survival trial at 15 stamina and finished the spend at 6.100004 for Roll and 8.325003 for Step. At weight 89 the Forge multiplier is 89/40, giving costs of 8.9 and 6.675. Across beta 168 and 170 backward travel settled at 3.486076 blocks on both sides in four runs. The age-six probe in the unobstructed trial still reported that endpoint. Further hits after protection ends can move the player.

### Projectile passage during a dodge (beta 175)

Forge DodgeAnimation sets the projectile impact result to SKIP_ENTITY. Cancelling damage alone left no arrows behind the player. Suppressing impact alone left one arrow at the same Z coordinate for eight ticks while drag continued to reduce its velocity.

The local dodge hook clears the matching contact and advances the projectile for that tick. It checks the segment against block collision and nearby actor bounds before moving. The native projectile retains ownership, velocity and subsequent impact handling. Segment tests include reverse travel, parallel axes, zero speed, grazing a corner and starting inside a box.

In the Survival dispenser lane, five distinct arrows triggered the skip once each on roll ticks 0, 2, 3, 11 and 13. The counter 2.5 blocks behind the player recorded three separate arrows, up from zero with the previous implementation. One travel segment was shortened by a collision check. The counter does not identify individual arrows. The other two endpoints, further targets, other projectile types and multiplayer remain unverified.

### Step recovery (beta 176)

The four Step registrations replace the attack and skill restrictions with a body interval ending at 0.2 s. With the 0.1 s link, the server publishes this threshold at tick 5. A fresh Step can now interrupt recovery after that threshold. Payment must succeed before replacing the current move. Movement and damage checks also agree on tick 14 as the end of knockdown recovery despite the float duration rounding upward.

In EF Check six alternating Creative Steps chained at host ages 6, 7, 6, 6 and 7. The last Step settled at 1.518150 blocks on host and client through six more ticks. At a faster cadence, eight taps produced four separate Steps. In Survival two of six alternating inputs started Steps, leaving 8.325003 and 1.650006 stamina with the same gear. The tick 5 boundary is covered by a clock test. The earliest live chain recorded was tick 6.

### Held directions and turtle shells (beta 177)

The movement hook now restores the original input lock and directional values even when simulation exits with an exception. The component test holds each of eight directions for 15 updates with an analog vector, changing jump state, an existing lock, missing input and a replacement component. This checks the same masking routine as the client. Continuous hardware input still needs a live check.

The pinned Forge pack has overrides for 24 armour pieces. Turtle shells use ArmorCapability.Builder's fallback of 2.5 weight and 0.375 stun armour per defence point. The two-point shell now contributes 5 and 0.75 respectively. The host tests also check namespace isolation. The jointed archive passed 96 attack registry comparisons and 192 view timing checks.

### Greatsword ground impact and turtle shell

Beta 178 samples the right tool at 0.55 seconds when the greatsword dash crosses 0.40 seconds. The radius 1.1 impact uses the light sound at the ground contact. Only Meteor Slam applies area damage. The host tests cover one event per dash across three materials and exclude ordinary swings and sword dashes. Live sprint input, audible playback, block fracture visuals and uneven ground remain open.

In a Creative world the diamond greatsword's first strike changed from weight 85 and rate 0.958 to weight 90 and rate 0.955 with a turtle shell. Both sides ended a backward roll at −3.486076 blocks on stone.

### Mounted attack timing

Beta 179 selects the mounted swing before airborne or sprint variants. Sword, spear and trident tests hold the rider's rate constant through all four combinations of sprint and airborne flags. A moving mount still needs direct comparison.

A separate local test supplied sprint intent to the diamond greatsword in Creative. Six dashes on stone each dispatched one light impact. The sound engine reported active playback immediately on five. One husk at two blocks took one hit on tick 13 (20 to 3.74 health). A cow at three blocks and a husk at 4.5 were missed. Reach, audible output and physical sprint controls still need verification.

### Blade contact with passive mobs

Beta 180 allows an attack to catch passive mobs inside its path without pointing directly at them. Take care around animals. Ordinary strikes check distance from the attacker’s feet. Blade Rush retains target priority. Riders sharing a vehicle are excluded. Player damage remains excluded from this host path.

A diamond greatsword opener caught a cow three blocks away on tick 10. Against two aligned cows, one click produced two contacts on ticks 9 and 10. The installed rig test also checks a dash against a low box at three blocks, a husk at two and a miss at 4.5. The passive target dash case still needs live confirmation. First-person idle greatsword framing remains open.

### Melee attributes and tool strikes

Beta 181 gives the hoe dash a second target. A normal hoe swing retains its single target. Host tests cover the first and second hits, repeated contact and a third target. Run `python tools/check_weapon_attributes.py <forge-20.15.2.jar>` with Clang available to compare the native calculation against 75 melee styles for base impact, armour negation and target limits. Enchantment modifiers, skill effects and projectiles are outside this check.

### Projectile impacts

Beta 182 tracks the last 256 player arrows and thrown tridents from release. On a matching host hit it applies the armour calculation to that projectile and victim only. The reaction uses the launch position. Projectile Protection contributes two points per level. Firework rockets retain native handling.

On iron-chestplate husks a timed bow shot and a manually fired charged crossbow each registered 0.5 impact and five stun ticks. A timed trident throw registered 1.3 impact and six ticks. Its 20% armour bypass changed the armour-stage result from 6.72 to 6.7712. These tests cover single projectiles on the local host. Piercing, multishot, enchanted armour, multiplayer and targets beyond the supported humanoid reactions need separate checks.


### Beta 183 · Impaling on thrown tridents

A wet husk no longer gets the aquatic damage bonus. The host reads Impaling from the thrown item and uses the same Java target list as melee and recall. The correction applies to the standard 8 damage and the matching enchanted amount. Other incoming amounts pass through unchanged.

In a Creative test with timed release, an Impaling V throw at a husk in water changed from 20.5 to 8 before armour. The iron chestplate and natural armour left 6.7712 damage, matching the plain throw. A dry guardian gets 20.5 in the calculation test. The separate in-game throw at an elder guardian produced no confirmed contact.

At 70° field of view in NeoForge 21.17.3.1, the diamond greatsword blade sits outside the frame at rest with a level camera, as it does in the Bedrock test. This comparison only covers the resting pose.

### Weapon crafting and upgrades

The package check reads all 26 crafting recipes and five smithing upgrades from Forge 20.15.2. It compares the finished pack's patterns, ingredient tags, smithing inputs and results. It also checks that only the five weapons used as upgrade bases carry the [Bedrock smithing tag](https://mojang.github.io/bedrock-samples/Recipes.html).

In beta 184 Survival, the two-by-two grid produced a stone dagger from a stick and cobbled deepslate, and a glove from two iron nuggets and two leather. The crafting table accepted one blackstone, one cobbled deepslate and a stone sword for the stone tachi. The stone greatsword still requires cobblestone. The smithing table rejected the diamond tachi in that build because it lacked the equipment slot tag.

Beta 185 adds the tag to diamond daggers, greatswords, longswords, spears and tachis. In Survival the smithing table accepted a diamond tachi with Sharpness III and Unbreaking II. Taking the result consumed the template and ingot. The equipped netherite tachi retained both enchantments. The other four upgrades have passed package checks only.

### Combat inventory · beta 186

Hover over a weapon in battle mode to see its current style. Melee attributes use the base strike count before individual attack bonuses. In Survival the iron spear with a shield showed One Handed, 12% armor negation, 2.8 impact and two targets. The iron tachi showed Two Handed and three targets. Its impact rose from 2.5 to 3.1 with Knockback II. Both enchantments, vanilla damage and durability remained visible.

The extra lines are in English below Bedrock's own tooltip. Bows, crossbows and the bokken show style only. Java's modifier-key skill details and exact tooltip layout remain open.

### Weapon skill information · beta 187

The inventory uses Left Shift by default, independently of the gameplay controls. ModMenuBE can reassign or unbind it. The diamond greatsword displayed the shortcut in Survival alongside 10% armor negation, 4.5 impact and five targets. Tests cover the paired and single sword, paired dagger, both spear styles and Riptide. The descriptions are English summaries. A timed diagnostic simulated a held key. Steel Whirlwind appeared and the stats returned on simulated release without moving the pointer. Physical hold duration and rebinding still need live confirmation.

### Equipped attack speed · beta 188

Melee tooltips calculate attack speed using the combat loadout, including armor weight and passive skills. The value uses two decimal places as in the Forge inventory. A weapon's individual attacks can have different playback rates.

Native tests cover a spear at 1.20, a diamond greatsword at 0.96 with total weight 85, a wooden axe at 0.80 with weight 90 and a diamond sword at 2.00 with Berserker and half health. The inventory ignores bonuses from a different player, dimension or world session. Bedrock's damage line remains unchanged.


The live diamond greatsword tooltip showed 0.96 attack speed. A jungle temple chest in EF Check generated one skill book. Closing and reopening preserved the loot and slot positions. Destroying a separate unopened chest dropped a book. The desert pyramid sample generated no book. These checks used placed loot tables. Natural structure generation and the separate katana roll still need live confirmation.

### Airborne spear attacks · beta 189

A three-block drop in Survival selected the two-handed spear air slash at speed 0.889 and the shielded air slash at 0.8335. Against a full-health cow two blocks ahead, both dealt nine damage. First contact occurred on attack tick eight and six respectively. Grounded strikes dealt six. Both camera tracks started for each aerial attack. These were controlled drops. The earlier jump inputs selected grounded attacks.

Twelve air slash clips request fifteen critical particles per hit. The live particle count remains unverified. A shield and diamond pickaxe also showed incorrect placement together in third person, and the resting shield obscured the left side in first person.


### Ordinary items and armour · beta 190

The combat skeleton stays active with ordinary items, while the first-person camera can still use Bedrock's normal item view. The local third-person controller selects the player's own skin geometry in build mode. Work tools use the combat wrist mesh in both cameras.

In EF Check the same fixed camera showed the diamond helmet, chestplate, gold leggings and diamond boots in both modes. Switching from spear to stone selected the combat idle clip. The first change put stone in front of the chest. Repeating the change showed it at the right hand. The diamond pickaxe appeared once with its handle in the hand at rest. Moving grips, other materials and sustained transitions remain under investigation.

The ranged layer now samples walk, run, sneak, kneel and idle independently of the aim clock. The package checks the Forge joint masks and the native rig test checks phase continuity and torso rotation. Live ranged motion and headroom during crouched aim still need verification.
