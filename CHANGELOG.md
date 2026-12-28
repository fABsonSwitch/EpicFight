# Changes

## 1.0.1 · Client pack loading

- Install weapons and animations inside the mod folder so LeviLamina can load both for locally hosted worlds. The client ZIP no longer requires an installer or world selection.

## 1.0.0 · fABs’ Epic Fight

- Fight the Ender Dragon and Wither with new attacks, combat phases and animations.
- Adjust the third-person camera with F7 and track enemies with a smoother lock-on.
- Find skill books in structure chests and as drops from eligible mobs.
- Install the native mod under `mods/fABsEpicFight`. Move the previous folder outside `mods` before upgrading and transfer your settings from `config`.

## 0.1.0-beta.226 · Mob joints

- Added elbows, knees and a waist to 14 humanoid mob models, with armor split at the same joints.
- Vindicators now use their three-swing chain with swords as well as axes.
- Idle, walk and chase animations loop until the mob changes state. Mobs return to their normal animations when Epic Fight stops controlling them.
- Fixed clicks and keys being captured by combat controls while the pause menu is open.
- Fixed held items adding a misplaced shape to the target outline.
- Mob attacks now follow the reference mod's cooldowns, weights, pauses and combo order.
- Added falling and riding motions, creeper motions, mob weapon trails, and staggers for more mobs. These need further in-game testing.
- Fitted mob armor to the combat model and added wider piglin and taller villager helmets.
- Updated netherite smithing recipes. Not yet tested in game.

Known issues in this unreleased build:

- Leg armor and boots separate from mob knees and feet while they move, and a gap opens at the waist.
- Mobs can flash their normal pose for a moment.
- Spiders can appear to float and may not attack.

## 0.1.0-beta.225 · Mob combat preview

- Added weapon-dependent attacks for undead and piglins, a three-swing Vindicator axe chain and a Vex charge.
- Added Enderman kicks and rage, spider leaps and Ravager headbutts.
- Added separate mob combat and diagnostic switches in ModMenuBE.
- Corrected the held-item renderer call that crashed the development build at full brightness.
- Fixed lost damage on the second strike of dual-sword attacks.

## 0.1.0-beta.115 · Armor and movement

- Split combat leggings and boots at the knees across all seven vanilla armor sets. Bind the helmet, sleeves and torso to their matching joints.
- Raise the chestplate to the collar and keep the bend at the original chest joint.
- Return to the standard player model in build mode and when carrying ordinary items such as spawn eggs.
- Reserve both hands for greatswords. Selecting one with an occupied offhand moves the stack to an empty inventory slot if possible.
- Scale movement clips with stride speed and suppress movement input during committed attacks.
- Capture short direction taps when dodging, including remapped keys.
- Give both rolls the same 100 ms entrance as Step. Melee and projectile evasion follow the active dodge.
- Play the light and heavy Meteor Slam sounds and separate impact sounds from cut and blunt effects.

## 0.1.0-beta.109 · Melee impacts

- Play impact sounds at each enemy you hit, including multiple enemies caught in a single swing.
- Add animated cut and blunt impacts, dust and droplets. The Blood effects switch in ModMenuBE hides cut flashes and changes the droplet color.

## 0.1.0-beta.108 · Weapon sounds and Swordmaster

- Give daggers, greatswords and spears their own swing sounds. Wooden weapons and the bokken use blunt impacts, including offhand hits.
- Extend Swordmaster trails by two ticks and use the passive's artwork for standard slashes. Rushing Tempo keeps its katana trail and sharp swing.

## 0.1.0-beta.107 · Trails in groups

- Let nearby mobs hide the parts of a weapon trail that pass behind them. Only the targeted mob gets the red outline.

## 0.1.0-beta.106 · Glancing hits

- Match the way Epic Fight tests a blade against the target's sides and corners. Flat contact with no overlap no longer scores a hit.
- Account for the full movement of the attacker during the first and last ticks of a strike, including short Rushing Tempo windows.

## 0.1.0-beta.105 · Fast attacks

- Follow rapid arm and wrist turns more closely on the articulated rig, including the Battojutsu dash. Attack speed, recovery and damage windows are unchanged.

## 0.1.0-beta.104 · Bare-handed stance

- Keep bare fists on the articulated arm rig from idle through the jab and recovery when Everyday movement is enabled.

## 0.1.0-beta.102 · Follow-up damage

- Apply each confirmed hit at full strength before armor and resistance. Rapid cuts no longer lose damage to the preceding strike's hurt timer.

## 0.1.0-beta.101 · Trail depth

- Hide the part of a slash that passes behind the focused creature while keeping the near side visible.

## 0.1.0-beta.100 · Ranged poses

- On the articulated player, looking up or down blends the bow, crossbow and trident poses without restarting the draw.
- Use the prone aiming pose during swimming, gliding and moving creative flight.
- Ease into a full bow or trident draw.

## 0.1.0-beta.99 · Finishing poses

- Keep the articulated player in the final roll, step and ranged release pose until the next action or stance takes over.

## 0.1.0-beta.98 · Dodge transitions

- Keep the weapon and arms on a continuous turn when dodging from a combat stance.
- Match Step to its movement timing. Use the dedicated Java first-person poses for forward and backward dodges on the articulated player.
- Remove a second fade through the default pose during short combat reactions on the articulated player.

## 0.1.0-beta.96 · Ranged attacks

- Hold a loaded crossbow at the ready. Cancelling a draw or finishing a reload no longer plays the shot.
- Let bow, crossbow and trident follow-throughs finish after release.

## 0.1.0-beta.95 · Fast cuts

- Preserve the curved slash on fast swings when the player's grip moves between trail samples.

## 0.1.0-beta.94 · Combo trails

- Keep the previous slash visible as it fades into a follow-up attack.
- Stop the trail at the last played frame when a skill interrupts the swing.

## 0.1.0-beta.93 · Third-person trails

- Use the player's animated wrists and limbs to position and hide parts of the trail when the game draws armour separately.

## 0.1.0-beta.92 · First-person trails

- Follow the field of view used to draw the weapon when projecting its attack trail.

## 0.1.0-beta.91 · Sprint and attack recovery

- Use the dedicated first-person greatsword sprint from Epic Fight.
- Blend rotations across attacks and recovery on the jointed player.
- Use the same jointed punching motion with empty hands and gloves.
- Fit the glove around the forearm and show the inventory model on the hotbar.

## 0.1.0-beta.90 · Trail curves

- Smooth both edges of a weapon trail along the swing.
- Track the rendered grip separately for each hand. Camera alignment remains under review.

## 0.1.0-beta.89 · Weapon reach

- Restore the missing part of the first tachi swing at the front of the arc.
- Match the number of hit checks to each weapon and skill as attack speed changes.

## 0.1.0-beta.88 · Weapon motion

- Keep the standing camera in the same place when switching between single and paired weapons.
- Align slim and classic wrist pivots and keep foot placement corrections out of first-person attacks.
- Track movement during a swing and clip trails against the player model. Trail alignment is still being tested.

## 0.1.0-beta.87 · Weapon trail preview

- Use the equipped weapon’s trail color, length and timing for local attacks. Offhand swings read the other weapon separately.
- Trail visibility in both camera views is still under review.

## 0.1.0-beta.86 · Emote equipment

- Carry melee weapons on the back during emotes and return to the equipped stance afterward.
- Catch short movement and jump presses between game ticks. The keyboard uses your current Bedrock controls.

## 0.1.0-beta.85 · Emotes

- Open the wheel with Y. Choose Frustrated, Hopak, Laugh, Salute, Slit Throat or Wave Hand.
- Change the wheel key and arrange the slots in ModMenuBE. Older control profiles keep their assignments.
- Include the six NeoForge animations with either player rig. Forge-only builds hide the wheel.

## 0.1.0-beta.84 · Attack controls and target outline

- Added a primary Attack binding alongside the optional extra key. Share a key with Weapon innate skill to tap for a swing or hold for a skill.
- Corrected the height and width of the wither skeleton outline.

## 0.1.0-beta.83 · Wither skeleton combat

- Applied the wither skeleton's larger model to all three sword sweeps.
- Wither skeletons can now stagger the player and react to melee hits. Blade Rush execution eligibility is unchanged.

## 0.1.0-beta.82 · Armed undead

- Zombies, husks and drowned alternate two swings with a sword or tool on land.
- Sword-carrying skeletons, strays and wither skeletons have a separate three-cut sequence and chase animation.
- Switching weapon families interrupts a pending attack.

## 0.1.0-beta.81 · Unarmed zombies

- Adult zombies and husks now chase the local host, punch with each hand and follow up with a headbutt in battle mode.
- Each strike checks the moving fist or head before dealing damage. Stepping out of reach can make it miss.

## 0.1.0-beta.80 · Meteor Slam

- Added Meteor Slam to the Identity slot for greatswords, longswords, spears and tachis.
- Added distance-based descent speed, a landing shockwave and stamina payment for falls.

## 0.1.0-beta.79 · Revelation

- Added the Identity slot and Revelation book to Skills.
- Added the kick and two-handed counters, their separate hitboxes and a guard-break reaction for supported undead.
- Resolved book textures through the item models so the Identity book uses its original artwork.

## 0.1.0-beta.78 · Endurance

- Added Endurance, its skill book drops and a timer on the battle HUD.
- Melee hits from supported undead can interrupt an attack before it lands. Emergency Escape can break out of stagger.
- Advanced the start of forward movement on ground attacks to account for the host physics update.
- Corrected the sound event for Death Harvest.

## 0.1.0-beta.77 · Death Harvest

- Added Death Harvest and its returning charge to the passive slots.
- Count the opening blend in grounded melee movement when it starts with a stationary tick.

## 0.1.0-beta.76 · Defensive skills

- Added Adaptive Skin, Catharsis and Emergency Escape to the passive slots.
- Added color-coded resistance layers and the Emergency Escape cooldown to the HUD.

## 0.1.0-beta.75 · Combat passives

- Added Bonebreaker, Vengeance and Adrenaline Fiend to Skills in Creative.
- Added a charge bar for Demolition Leap and counters for Bonebreaker, Vengeance and Hypervitality.

## 0.1.0-beta.74 · Skill book loot

- Added Hypervitality and Forbidden Strength to the passive slots, with two ways to pay for skills.
- Added independent rolls for skill books in ten structure chest tables and an uchigatana roll in desert pyramids and jungle temples.

## 0.1.0-beta.73 · Movement skills

- Added the Mover slot, Phantom Ascent and Demolition Leap. Choose one from Skills in Creative.
- Added a Mover binding in ModMenuBE. Space shares jump and charge by default.

## 0.1.0-beta.72 · Advanced guards

- Added Parrying and Impact Guard books, five parry motions and sounds for blocking, guard breaks, Swordmaster and Technician.
- Guarding slows movement in both directions. Weapon skills that scale with attack speed now include passive bonuses.

## 0.1.0-beta.71 · Passive skills

- Added three passive slots and books for Swordmaster, Berserker, Stamina Pillager and Technician.
- Stamina capacity, regeneration and the battle gauge now follow the equipped passive skills.

## 0.1.0-beta.70 · Skill books

- Added Roll, Step and Guard books and a Skills menu. Press K to see the current loadout or read a held book.
- Added four directional Step motions and a separate first-person track for forward and backward dodges.
- Survival now requires learning a dodge and Guard. Creative keeps the previous starting skills.

## 0.1.0-beta.69 · Loyalty

- Added Everlasting Allegiance for Loyalty tridents. Use the innate skill while the trident is in flight to call it back through nearby enemies.
- Added the call and catch motions in both camera views.

## 0.1.0-beta.68 · Riptide

- Added Tsunami for Riptide tridents. Rain and water unlock a longer pass that follows your aim.
- Moved the trident onto the animated wrist in the jointed pack.
- Kept ordinary attacks from cutting short a knockdown.

## 0.1.0-beta.67 · Trident

- Added the trident’s three-hit chain, dash, airborne and mounted strikes, and Java’s aquatic target rules for Impaling.
- Added Wrathful Lightning for Channeling tridents. The thrust can miss while the lightning still strikes nearby enemies.
- Connected the integrated host’s movement and attack checks to mob stagger.

## 0.1.0-beta.66 · Mob reactions

- Added short and long hit reactions for zombies, husks, drowned, skeletons and strays. Weapon impact, armor and recent hits affect recovery.
- Blade Rush can attempt a grab during a heavy stagger.
- Paired daggers now use the same first-person camera distance as paired swords.

## 0.1.0-beta.65 · Blade Rush finisher

- Body hitboxes follow the player’s facing through spins and lunges. This fixes the opening Blade Rush miss and corrects the reach of sprinting Battojutsu.
- Added Instability, a grab, the execution and a recovery animation for a missed grab.

## 0.1.0-beta.64 · Blade Rush

- Added three targeted cuts for paired daggers, a four-use meter and warnings for a missing or distant target.
- The first cut missed a stationary husk in testing. The execution is still in development.

## 0.1.0-beta.63 · Scabbard and gloves

- Added the uchigatana scabbard to the jointed player model.
- Gloves can now go in the offhand. Each fist uses the glove model’s own display transform.
- Removed an extra first-person offset that moved offhand equipment away from the wrist.

## 0.1.0-beta.62 · Battojutsu

- Added Battojutsu and its sprinting dash for the uchigatana.
- The uchigatana returns to its sheath after five seconds of free movement. The next basic attack changes and Battojutsu starts 0.65 seconds further into the draw.
- Restored the sharp slash sound for Rushing Tempo.

## 0.1.0-beta.61 · Grasping Spire

- Land a two-handed spear thrust to pull targets in for a second strike.
- Left-hand attacks now use the striking hand for weapon damage, armor negation and damage enchantments.
- Added a second wrist mesh to the jointed first-person view for paired daggers and swords. Adjusted sword and tool scale and grip to match the Java handheld model.

## 0.1.0-beta.60 · Relentless Combo and Dancing Edge

- Added the glove's eight punches and a three-cut skill for paired swords.
- Added charge indicators for both skills and a local inventory rule for offhand swords.

## 0.1.0-beta.59 · Heartpiercer

- Equip a shield with your spear to use Heartpiercer. Each of the three thrusts can hit two targets.
- Heartpiercer, Rushing Tempo and the opening thrust of Eviscerate stop the victim's movement on contact. Stun duration and hit reactions are still in development.

## 0.1.0-beta.58 · Rushing Tempo

- Follow a tachi swing with Rushing Tempo. Each of the three basic cuts leads into a different strike.
- Store up to three uses in Survival. The next basic swing continues the combo after the follow-up connects or misses.

## 0.1.0-beta.57 · Sharp Stab

- A longsword paired with a shield gains Sharp Stab. The skill uses its own attack timing, charge meter and HUD icon.
- Unequip the shield to return to Liechtenauer. Switching styles clears the previous stance and charge.

## 0.1.0-beta.56 · Target outline

- Target highlight now traces the focused mob in red. It follows the animated model and works independently of the overhead marker.
- The outline uses the HUD and respects Hide HUD. Its shape can differ from transparent textures, custom geometry and equipped items.

## 0.1.0-beta.55 · Target selection

- Focus follows the camera in both third-person views. The distance check uses the player's position.
- Lock-on checks the lower body, torso and head for a clear line of sight. A tall enemy can remain eligible with its center above the screen.
- Switching considers the whole nearby group. Automatic switching on death keeps the best candidate in the search.

## 0.1.0-beta.54 · Tool grips

- The articulated player now holds axes, pickaxes, shovels and hoes at the animated wrist. These tools use the textures from your active resource packs.
- This change applies to the optional local player rig. The stock package keeps its existing tool rendering.

## 0.1.0-beta.53 · Enchanted weapons

- All 33 Epic Fight weapons can receive sword enchantments. Their enchantability follows the Java item tiers.
- Hitting an enemy with an Epic Fight weapon costs one durability point before Unbreaking. Axes still use two.
- Combat strikes use Java's melee damage bonuses for Sharpness, Smite and Bane of Arthropods. Protection applies after armor.

## 0.1.0-beta.52 · Armor and weapon damage

- Combat strikes use the Java damage bonuses for vanilla swords, axes, pickaxes, shovels and hoes. An animated leap no longer adds an extra falling critical hit.
- Weapon and skill armor bypass now applies before armor and toughness reduce the rest of the hit. Custom armor keeps Bedrock's reduction.
- Health bars and skill charge calculations retain fractional health.

## 0.1.0-beta.51 · The Guillotine

- Added the axe skill, its charge meter and both camera animations. The overhead strike uses the same speed across axe tiers.
- The shared attack button leaves block breaking available when the crosshair starts on a block.

## 0.1.0-beta.50 · Automatic transitions

- Removed Transition time from ModMenuBE. Movement and attacks use timings from the Java animation registry. Ordinary movement uses 150 ms. Weapon links account for attack speed.
- An attack's forward step no longer counts as a request to walk. A stationary strike keeps its follow-through. Deliberate movement can still interrupt it once recovery ends.
- Older settings files still load. The retired value is ignored, and saving the settings preserves targeting, perspective and key bindings.

## 0.1.0-beta.49 · Sweeping Edge

- Hold attack with a single vanilla sword to sweep through up to three enemies. The skill uses 24 charge in Survival and is available immediately in Creative.
- The host now counts distinct targets across each attack phase. One arc can hit several monsters without damaging the same one twice. The number depends on the weapon and offhand.
- Steel Whirlwind can reach five targets per turn. The previous limit left out the player's base strike.

## 0.1.0-beta.48 · Combo timing

- Both views now blend into the opening pose before playing the swing. At normal speed, the iron sword can chain after 500 ms and the dagger after 300 ms. Let either opener finish to see the full 700 ms motion.
- Movement, hit windows, swing audio and recovery account for the time spent entering a strike. Reducing Transition time in ModMenuBE changes the visual blend only.
- Shortened turns between combo poses on the articulated player. The front of the knee now contracts when the shin crosses the kneecap during a dash.

## 0.1.0-beta.47 · Attack transitions and Steel Whirlwind

- Attacks keep their final pose until the next action or stance takes over. This removes the extra return to neutral at the end of a swing in both views.
- Attack transitions now follow the weapon's speed and animation, up to the limit set in ModMenuBE.
- Hold the greatsword skill to charge Steel Whirlwind. Charging slows movement. Release to spin through nearby enemies. The charge affects forward travel and the speed of the opening cuts.

## 0.1.0-beta.46 · Player movement

- The front of each knee now spans the distance from the moving kneecap to the shin. This smooths the outline of a bent leg during greatsword swings.
- Split the torso at the Java chest pivot. The hem and jacket stay with the waist when the shoulders pitch forward during a roll.

## 0.1.0-beta.45 · Elbows and knees

- The articulated model now follows the four outer joint tracks on the Java biped. The elbow and kneecap move independently of the wrist and shin.
- Sample the narrow seam between adjacent skin rows on the joint and its clothing layer. This removes a light spot seen on the bent elbow in a greatsword cut.

## 0.1.0-beta.44 · Initial stance

- Reapply the grip, arms and idle pose once the game accepts movement input after loading a world. A first attack is no longer needed to bring the dagger stance into view.

## 0.1.0-beta.43 · Roll recovery

- Fixed a completed roll blocking movement on subsequent attacks. The roll now releases the client and host on their respective final ticks.
- Adjusted the articulated dagger camera independently of the third-person grip. Idle and attack poses use separate offsets.

## 0.1.0-beta.42 · Joint coverage

- Refined the curved surfaces under elbows and knees on slim and classic models. The sleeve and trouser layers have their own inserts.
- After an attack or roll, discard residual horizontal speed along the step direction. Leave vertical speed and changes of direction alone.

## 0.1.0-beta.41 · Dagger contact

- Eviscerate now uses the full first movement sample and shortens it for a nearby mob under the crosshair.
- The stab cancels its knockback on a surviving mob. The finishing cut can land during the opening hit’s damage cooldown, provided another hit hasn’t intervened.
- Added the finishing sound to the local player’s audio queue.
- An occasional extra movement tick after a long lunge remains under investigation.

## 0.1.0-beta.40 · Eviscerate

- Single daggers have a charge indicator and a two-stage weapon skill. The second strike checks the original victim and adds damage based on missing health and dagger material.
- Added both attack clips in each view and the sound for the finishing cut.
- Known issue in this build. Bedrock can push the target out of the follow-up or reduce the second hit during damage immunity.

## 0.1.0-beta.39 · Foot placement

- The articulated rig now carries pelvis motion into the waist and both hips. Walking, ready stances and planted strikes use the lower foot to set the visual height.
- The correction leaves horizontal travel and hit detection under host control. Running, airborne attacks and rolls retain their source height.

## 0.1.0-beta.38 · Joint motion

- The articulated player uses the Java elbow and knee pivot heights. Skin and clothing meet at the new pivots.
- Shoulder and weapon positions now follow their source curves, including upper-body layers during a stride.
- Fixed an early idle transition that shortened stationary dagger attacks by one tick.

## 0.1.0-beta.37 · Attack recovery

- Stationary strikes retain their follow-through after the movement lock ends. Movement and the next attack still unlock at the weapon’s recovery time.
- Switching from a single dagger to dual wield starts the new chain at its first strike. Switching during recovery cannot make the next strike available early.
- Moved the optional rig’s shoulders and item sockets to the Java bind heights. Added diagnostics for the camera ray on world entry.

## 0.1.0-beta.36 · Joint and weapon alignment

- Added skin, sleeve and trouser surfaces inside the elbows and knees of the optional player rig.
- Dagger, tachi, spear, greatsword, longsword, bokken and uchigatana grips now follow the selected Java model’s display transform. Corrected the first-person pivot for the wrist mesh.
- Added a stamina bar and a Liechtenauer indicator to the local HUD for testing.

## 0.1.0-beta.35 · Longsword stance

- Test Liechtenauer by holding the attack button with a longsword. A short press attacks on release. The innate skill can also use a separate button in ModMenuBE.
- Added the ready pose, Ochs chain, timed stance, melee deflection and clash sound for local testing.

## 0.1.0-beta.34 · Camera focus

- Passive focus and Free Shift check the closest visible mob along the camera ray up to the focus range. Block outlines stop the ray. The melee sweep stays separate.

## 0.1.0-beta.33 · Dodge testing

- Left Alt requests a grounded roll. The local host checks recovery and shared guard stamina. The pack includes both directions, their first-person clips and the roll sound.

## 0.1.0-beta.32 · Mode controls

- Switch between vanilla and EpicFight combat with Mouse 4. An existing binding takes precedence during migration. Optional perspective switching follows the mode.
- Bind a shortcut to open EpicFight settings directly in ModMenuBE.

## 0.1.0-beta.31 · Target guide test

- Apply the highlight flag when Bedrock builds the actor frame. Check the held tool and block before highlighting an unlocked focus.

## 0.1.0-beta.30 · Health bar alignment

- Draw the filled and empty portions alongside each other so the background cannot cover the current health value.
- Suspend focus and combat keys when ModMenuBE is open. Leave Pick Block alone outside active targeting.

## 0.1.0-beta.29 · Mob health

- Add four health-bar visibility options to Targeting. Read nearby mob health from the local host and use the two Epic Fight faction textures.
- Adjust the first-person camera for spears and greatswords while keeping the grips on the wrists.

## 0.1.0-beta.28 · Camera orientation

- Turn the local articulated model into the first-person camera frame. Apply the transform once to both arms and the equipped weapon before blending attack poses.

## 0.1.0-beta.27 · First-person test

- Resolve the equipped weapon before choosing the player animation and camera pass. First-person visibility remains under investigation in the articulated profile.

## 0.1.0-beta.26 · Wrist attachment test

- In the articulated profile, draw the first-person weapon on the same skeleton as the player's arms. Keep the external attachment for other views.
- Reuse the held item dimensions and textures. Adjust texture coordinates for the player mesh.

## 0.1.0-beta.25 · Articulated camera test

- Let the articulated player use its wrist and elbow tracks in first person. Keep the separate arm animation for the stock profile.
- Use a rear camera estimate when the render position is unavailable during a target search.

## 0.1.0-beta.24 · Third-person lock

- Frame the focused mob above the player in rear view. Track its eyes directly in first person.
- Measure targeting range from both entities' feet.
- Keep the current hotbar item when using middle mouse for targeting in Creative.
- Move the greatsword across the opposite shoulder.

## 0.1.0-beta.23 · Focused mobs

- Correct vertical tracking. When a target stood above the player, the previous camera control turned toward the floor.
- Test the Bedrock render highlight on the focused mob, with the second lock marker available if the renderer cannot submit a highlight.

## 0.1.0-beta.22 · Camera tracking

- Use relative mouse motion for target switches. Automatic turns previously triggered repeated switches with a stationary mouse.
- Use the Java camera's 40% turn step and 30° limit. Route turns through the local player.
- Change the rear-view greatsword angle independently of the view in first person.

## 0.1.0-beta.21 · Combat controls

- Retain a quick press between ticks using LeviLamina keyboard and mouse events. Clear pending actions when gameplay loses focus.
- Log the result of a target search, including searches with no valid candidates.

## 0.1.0-beta.20 · Targeting test

- Add focus, camera tracking, directional target switching, free shift and mouse snapping for local mobs. The host checks reach and visibility before it can prioritize a locked mob.
- Add a focus icon and a second lock marker. The Java silhouette outline is still pending.
- Add Targeting and Controls to ModMenuBE. Keep older combat settings when reading the new bindings.

## 0.1.0-beta.19 · Weapon art and movement

- Use the inventory sprite for 26 items with separate held and menu art. Choose the 21.17.3.1 weapon textures, dimensions and grip points at build time. Forge remains the default.
- Apply the Java arm masks to layered movement. The tachi leaves the other arm free during a stride.
- Add a [Java skill reference](docs/weapons-reference.md#weapon-skills) and a local equipment log reader.

## 0.1.0-beta.18 · Guard and articulated player test

- Preserve held directions during attack recovery. Forward the first mining press with a dedicated weapon to the attack path while leaving the block intact.
- Add right-mouse Guard, separate camera poses, frontal melee checks, rising stamina cost and guard breaks. Carry walking motion through the guard stance.
- Change the sword carry angle and hand offsets separately for each camera. Keep head movement under the skin's look controller.
- Add a local player rig with separate elbows, knees, wrist sockets and clothing segments. Keep the stock rig available as a separate build.

## 0.1.0-beta.17 · Movement transitions

- Apply the saved transition duration to Bedrock animation requests. The previous two builds always sent 80 ms. Movement defaults to 160 ms and attacks use up to 65 ms. Set the slider to zero for immediate changes.
- Keep moving while holding a bow, trident or crossbow outside aim and release. Generate 47 combinations of held poses and movement from the same registry used in game.
- Record the requested blend duration in the playback log.

## 0.1.0-beta.16 · Empty-hand combat

- Add bare-handed punches to Everyday movement. Show both hands during the combo and keep block breaking available.
- Use the original fixed speed for sprint punches with or without a glove. Play a blunt impact on contact.

## 0.1.0-beta.15 · Movement and grip adjustments

- Add Everyday movement and Transition time to ModMenuBE. Existing settings keep their values.
- Add empty-hand and ordinary item movement, water and flight poses, climbing, digging, eating, drinking, map and spyglass poses. Axe and pickaxe combat share a chain and still allow mining.
- Fit the arm tracks to each stride. Check both leg curves before packaging.
- Give each held model separate first-person and third-person transforms. Drive glove punches from the wrist instead of the blade angle.
- Use the host recovery clock for input. Keep the attack lock when briefly leaving the ground. Limit compensating motion to 0.14 extra blocks per tick.
- Check the world's item registry before enabling packaged combat. Exercise 90 attack and weapon combinations against standing targets in four directions.

## 0.1.0-beta.14 · Weapon geometry and movement

- Close the blade edges and map the weapon textures around each edge. Use separate first-person angles for blades, spears and the glove.
- Sample both hands for first-person swings. Use a raised guard for the glove.
- Apply the remaining forward step on the local player and integrated host. Suppress directional input while a grounded strike locks movement.
- Follow the left hand, shoulder, torso or paired weapons where the source attack requires them. Allow a second contact on the fourth dual-dagger attack.
- Check 90 weapon and attack combinations against the original biped. Test closed geometry and hand pivots during packaging.

## 0.1.0-beta.13 · Attack timing and held weapons

- Start the 16-tick combo timer at the end of recovery. Discard clicks made too early to start another attack.
- Use the animation's ground travel while a melee attack locks walking. Return movement control at recovery.
- Correct the double rotation on clips with separate movement tracks, including the tachi chain.
- Play separate arm and full-body clips. Use the Java tool joint for 65 first-person motions.
- Attach 33 weapons and seven vanilla swords to the player's equipped hand. Set grip size from the item display data and use the glove's six original faces.

## 0.1.0-beta.11 · Grips and movement

- Preserve the held item pivot and scale each weapon uniformly in third person. Leave first-person item scale alone.
- Keep the legs moving during the tachi stance. Combine the upper-body stances with walk, run, jump and fall tracks for 11 movement variants.
- Block mining with swords and dedicated melee weapons during host combat. Keep tool mining available.
- Update first-person map checks and sound definitions for the target client. Add recipe unlock items.
- Check the packaged files for unintended overrides of mob models, controllers and animations.

## 0.1.0-beta.9 · Animation and audio fixes

- Keep movement loops active until the player changes state.
- Use equipped item checks to show the skin arms and sleeves. Keep the first-person pose active while a melee weapon is equipped.
- Use separate grip transforms for eight weapon models, derived from the Forge display settings.
- Remove full-turn snaps at the edges of attack clips. Reject airborne rotations with a single-frame change above 150 degrees during packaging.
- Play the original weapon sounds through the local client and log the playback result.

## 0.1.0-beta.8 · Weapons

- Add a behavior pack with 33 weapons and 31 recipes, including netherite smithing upgrades.
- Select basic, airborne, sprint and mounted attacks by equipped weapon and style. Apply the Java armor weight penalty to the host attack clock.
- Export 122 weapon and movement clips, including jump and fall. Resolve the hoe opener and dual-dagger air slash to their shared source animations.
- Request the player's arms and sleeves through a first-person visibility rule. This replaces the experimental map-hand renderer.
- Back up both pack lists on installation and restore them on rollback.

## 0.1.0-beta.7 · Dash and sword audio

- Use the sword dash root track for movement. Remove the same horizontal offset from blade collision and first-person poses.
- Reduce the lunge for nearby targets. Hold movement during the 13-tick recovery and apply the dash damage modifier to the native attack calculation.
- Play the original sword whoosh at the attack window. Use separate blade and wooden impact sounds on accepted hits.
- Draw the hands inside the held-item pass. Hand placement remains experimental.

## 0.1.0-beta.6 · Sword movement test

- Add the sprint strike, walking and running clips from Forge 20.15.2.
- Keep one early input for up to eight ticks and request swing audio when the host starts an attack.
- Sample the weapon socket in first person. Add separate settings for arm rendering and movement.
- Filter extra miss events during recovery and prevent the default mainhand animation from interrupting the resource clip.
- Migrate previous menu settings when saved.

## 0.1.0-beta.3 · Sword combat prerelease

- Sample three original sword clips at 60 Hz into a namespaced Bedrock resource pack.
- Start the animation on the first host tick of a sword action and blend out over 80 ms.
- Leave player.json and the default animation controllers in place.

## 0.1.0-beta.2 · Test candidate

- Recognize the 22- and 26-bone player layers observed on Bedrock 1.26.60.05.
- Intercept the attack overload that accepts Bedrock attack parameters.
- Keep separate pose histories for layered geometry.

## 0.1.0-beta.1 · Local test

- Build for LeviLamina 26.60.14 with optional ModMenuBE settings.
- Check a bounded area for one monster on untargeted sword swings.
- Track contact tick and health before and after damage.
- Scope replay to one attacker and target. Repair the replay regression test.
