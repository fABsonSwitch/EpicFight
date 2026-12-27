<p align="center">
  <img src="docs/banner.png" width="880" alt="fABs’ Epic Fight">
</p>

Equip a dagger for quick chains, keep enemies at spear range or commit to a slower greatsword swing. EpicFight adds 33 melee weapons and 28 crafting recipes and 5 smithing upgrades to a locally hosted Bedrock world.

**fABs’ Epic Fight v1.0.0**

Built for locally hosted worlds. Back up your world before installing. Multiplayer and exact Java parity remain unverified.

[Releases](https://github.com/fABsonSwitch/EpicFight/releases) · [Changes](CHANGELOG.md) · [Compatibility](docs/compatibility.md) · [Java comparison](docs/parity.md)

## Crafting

Open a crafting table and select **All** to see all 28 recipes. Upgrade diamond weapons at a smithing table with a Netherite Upgrade template and a Netherite ingot.

- **Uchigatana** — Fill the top and bottom rows with leather. Place a lava bucket, an Iron Tachi and an Iron Dagger across the middle, from left to right. The weapon can also appear in desert pyramid and jungle temple chests.
- **Bokken** — Stack two planks above a stick in the middle column. Put white wool to the left of the stick.

## Install

Use Minecraft Bedrock **1.26.60.05** on Windows x64 with **LeviLamina 26.60.14**. The LeviLauncher package requests [ModMenuBE 0.3.0](https://levimc.org/mods/github.com/AFAlimru/ModMenuBE/) automatically. For a manual ZIP installation, install ModMenuBE separately for the F8 menu. F7 works independently.

For a clean installation, back up a disposable world, close the game and extract the ZIP outside the instance. In PowerShell from that folder run the following with your instance path and world name.

```powershell
.\Install.ps1 -Instance "$env:LOCALAPPDATA\LeviLauncher\Instances\EpicFight Test" -World "My World"
```

The DLL applies to the instance. The installer activates the animation and weapon packs in the named world only. Repeat with `-Rollback` to move the installed files to backups and restore the original pack lists. Removing the behavior pack can remove its items. Restore a world backup to recover inventories. This installer expects a clean instance and a unique world name.

### Manual installation

1. Close Minecraft. Move the previous mod folder (`EpicFightLeviLamina` on older builds) outside `mods`. Keep the backup and copy its `config` folder into the new mod folder after extraction.
2. Extract `EpicFight-client-windows-x64.zip` into the instance folder. Check for `mods/fABsEpicFight/manifest.json`.
3. Copy the extracted `resource_packs/EpicFight` folder into the instance's `com.mojang/resource_packs` folder. Activate **EpicFight** in the test world's Resource Packs screen.
4. Copy the extracted `behavior_packs/EpicFight` folder into `com.mojang/behavior_packs` and activate **EpicFight Weapons** in the same world.
5. Start the world with other packs disabled. No commands or experiments are required.

You can also [build the test ZIP locally](docs/sword-combat-quickstart.md) with an authorized reference. The CI kit contains code only.

The [jointed player test](docs/player-motion.md) adds elbows and knees and selects slim or classic arms from the local skin. Use the stock build for custom player models and to isolate pack conflicts.

## Play

Find the weapons under Equipment in Creative. Try **Iron Dagger**, **Iron Greatsword** and **Iron Spear** first. A shield switches the spear to a one-handed grip. Equip a second dagger in the offhand to use the dual chain where Bedrock allows it.

Use the normal attack control. A vanilla sword chains three swings. With Everyday movement enabled, empty hands chain three punches. Sprint with an empty hand or glove to dash into a punch. Sprint and attack for a dash or strike while falling for an air slash. Clicks during recovery are discarded. Start the next swing within 16 ticks after recovery to continue a chain. During a grounded attack the clip controls forward travel. You can start an attack while walking. The strike locks walking until recovery. Direct attacks check the selected target. A swing through empty space can catch one monster in the blade path.

With host combat enabled, swords and dedicated melee weapons block mining. Aim at grass or a block and tap attack to swing. Switch to an empty hand or a tool to break blocks.

Hold **right mouse** to guard against a melee attack from the front. Try a sword, greatsword, axe, two-handed spear, longsword, tachi or uchigatana. Blocking repeatedly costs more stamina. Learn Guard from a book in Survival. Creative starts with Guard and Roll. Shields use the normal Bedrock controls. Gamepad guard remains untested.

Learn Guard before reading **Parrying** or **Impact Guard** in Survival. Parrying gives a sword, tachi, longsword or uchigatana an eight-tick window when you raise your guard. Impact Guard reduces the stamina penalty with a greatsword, longsword, tachi or two-handed spear. A frontal projectile still deals 20% damage through Impact Guard.

Armor affects recovery. The [weapon reference](docs/weapons-reference.md) lists attack speeds, armor weights and differences from Java.

Open **F8 → fABs Epic Fight** to change the following settings. Reset restores the combat switches, controls and 20-block focus range. The mod chooses transition times automatically from the Java animations.

In a local world, use **middle mouse** to lock or release. Switch with **Left Arrow** and **Right Arrow**, or flick sideways with snapping enabled. Hold **Mouse 5** to look around and aim at a different mob. The overhead marker shows focus. **Target highlight** outlines the focused mob in red. You can switch the marker and outline off separately in ModMenuBE.

Use **Targeting** to change the range, indicators, health bars and snapping. **Hurt** shows bars on injured mobs and mobs with an active effect. Choose **Target** for the current focus, **Target and hurt** for both groups or **None** to hide all bars.

**TPS Setup** controls the rear camera. **On Aiming** moves the camera over your shoulder when you aim. **Always** keeps the offset in combat, and **Disabled** keeps the regular rear view. Set the lock-on range separately under **Targeting** (5–25 blocks).

Press **F7** in combat to preview the view. Click the arrows to move the camera. Drag the zoom slider or use the mouse wheel. **Exit** or **Esc** saves the view. Keyboard shortcuts are **arrow keys** to move, **Page Up / Down** to zoom, **Home** to cycle modes and **Enter** to save. The preview always shows the adjusted view. Choose **Always** in **F8 → fABs Epic Fight → TPS Setup → Third-person camera** to keep that view when you stop aiming. You can rebind TPS Setup under **Controls**.

With an **axe**, hold attack while facing a mob or open air for **The Guillotine**. The axe arcs down onto one target. Aim at a block to use the axe normally. A separate skill key also works over blocks. The skill costs 24 charge in Survival.

With a single vanilla **Sword**, tap left mouse for a basic swing or hold it for **Sweeping Edge**. A basic swing can hit two targets. The skill doubles base damage and can hit three. In Survival, build 24 charge through basic hits. To use a separate key, open **Controls → Weapon innate skill**.

With a **Longsword**, tap left mouse for a basic attack or hold it for **Liechtenauer**. Hold again to end the stance. In Survival, land basic hits to build 40 charge. The stance changes the attack chain and prevents sprinting for up to 12 seconds.

Equip a **shield** in your off hand to switch the longsword skill to **Sharp Stab**. Hold attack to lunge. In Survival, build 30 charge first. Changing styles resets the charge.

Hold attack with an **Uchigatana** for **Battojutsu**. Sprint to dash through the cut. Wait five seconds between actions to sheathe the blade and draw faster. The skill takes 30 charge in Survival.

With a **Tachi**, tap attack, then use **Rushing Tempo** after the blade passes through the target. Each basic cut has its own follow-up. Use the skill before the swing ends. The skill costs 25 charge per use and stores up to three uses. For precise timing, assign **Weapon innate skill** to a separate key.

Hold attack with a **Glove** to start **Relentless Combo**. Stay close to your target for the eight punches. The skill takes 20 charge in Survival.

**Dancing Edge** uses two swords. Hold attack to swing right, left and right. It takes 30 charge in Survival. Offhand sword support is experimental in local worlds.

With a **Spear** in both hands, hold attack for **Grasping Spire**. Land the opening thrust to pull enemies in for a second strike. A miss ends the attack. In Survival, build 40 charge first.

Equip a **Spear** and an offhand **shield** for **Heartpiercer**. Hold attack for three quick thrusts. In Survival, build 40 charge with basic hits first.

With a single **Dagger**, the same control triggers **Eviscerate**. Build 25 charge through basic hits in Survival. The stab leads into a slash if the target survives and stays in reach.

With **two daggers**, aim at a living target less than ten blocks away and use **Blade Rush**. The first cut veers right, the second goes straight through and the third exits left. Each costs 25 charge in Survival. You can store four uses. Land three cuts on the same zombie, husk, drowned, skeleton, stray or creeper. Each hit refreshes a five-second window. Use Blade Rush again before it expires to attempt an execution.

With a **Greatsword**, hold the skill to charge **Steel Whirlwind**. Release for three sweeping cuts. The charge bar fills in 1.5 seconds and the skill releases automatically after 3 seconds. In Survival, build 60 charge through basic hits first. Creative skips the damage requirement for weapon skills.

Press **K** to edit your skills. Choose a slot on the left, then click a skill to equip it. Right-click a skill to read its description. Hover over an equipped skill and click **×** to remove it. Passive skills fill the first free slot, up to three. Scroll to see more choices.

With the keyboard, use **1–5** for the visible categories, **Right** to enter the list, **Up/Down** to move and **Enter** to equip. Press **Right** again for details, **Left** to return to the slots or **Delete** to unequip. **Esc** closes the page.

In Survival, use a held skill book to learn and equip its skill. Learning consumes one book. Changing a slot starts a five-minute cooldown. Using another book can bypass the timer. Creative shows all 23 learnable skills and ignores the timer.

Mobs can drop skill books alongside their usual loot when a player gets credit for the kill and `doMobLoot` is enabled. Most kills have a 2.5% chance. Evokers have an additional 10% chance for Death Harvest or Emergency Escape. The Wither always drops Death Harvest on a qualifying kill.

Mobs without a dedicated Epic Fight table, including passive animals and add-on mobs, share a pool of seven equally likely books. They can drop Berserker, Stamina Pillager, Technician, Swordmaster, Guard, Step or Roll. Add-on authors can keep their existing loot tables.

You can equip three different passive skills. Choose a slot when you read the book. Swordmaster speeds up sword, longsword, tachi and uchigatana attacks. Berserker increases attack speed and damage as you lose health. Stamina Pillager restores stamina on kills. Technician refunds a successful dodge.

In Creative, try **Bonebreaker** against a tough enemy. Each successive hit deals 10% more damage, up to 80%. **Vengeance** marks an attacker and gives you a damage bonus that fades over ten seconds after you defeat them. **Adrenaline Fiend** restarts stamina recovery on a kill.

**Adaptive Skin** builds up to three layers of resistance against the same damage type. **Catharsis** charges your held weapon skill when you evade a hit. **Emergency Escape** lets you dodge mid-attack with fists, swords, daggers and uchigatana. Its five-second cooldown applies when you use the emergency charge.

**Meteor Slam** shares the Identity slot with Revelation. Equip a greatsword, spear, tachi or longsword. While airborne, aim at least 40 degrees down toward a block more than six blocks away and attack. Save stamina for the landing. Any fall damage your stamina cannot absorb costs health.

**Revelation** occupies the Identity slot. Defend against the enemy you are targeting. Blocks give three stacks, parries give six and dodges give eight. A zombie takes ten stacks. Changing targets clears unfinished stacks. When the icon lights up, release Guard and use your weapon skill within one second to counter. The book is available in Creative.

**Endurance** turns 30% of your current stamina into a stagger shield when an enemy hits you during an attack windup. It costs at least 1.5 stamina. Zombies, husks, drowned, piglin brutes and endermen can drop the book.

**Death Harvest** releases an orb when a weapon skill kills an enemy. The weapon you hold when it returns gets the charge. Look for the book on wither skeletons, evokers and the Wither.

**Hypervitality** lets you spend stamina on a weapon skill before the meter fills. **Forbidden Strength** spends health to cover a stamina shortfall. Each adds four maximum health. Look for their books in stronghold libraries, woodland mansions and bastions. Desert pyramids and jungle temples can also contain an uchigatana.

Choose one **Mover** skill in Creative. With Phantom Ascent, jump again in midair and use your movement keys to steer. With Demolition Leap, tap Space for an ordinary jump or hold it to charge. Look up for height or toward the horizon for distance. Release to launch. You can rebind Mover in ModMenuBE. Look for Phantom Ascent in structure chests. Demolition Leap is available in Creative or with commands. Demolition Leap halves landing damage.

Press **Left Alt** on the ground to dodge in the direction of movement. Without movement input you dodge forward. Roll uses four stamina and Step uses three before weight adjustments. Step preserves the combo counter. Both share stamina with Guard.

**Mouse 4** switches between combat and vanilla input in a local world. The host melee setting must be enabled. Turn on **Switch perspective** to enter third person for combat and first person for vanilla. This option starts off.

In battle mode, hover over a weapon to compare styles, attack speed, impact and strike limits. Hold **Left Shift** when hovering to inspect its innate skill. Change **Controls → Weapon skill tooltip** to use a different key. This shortcut can share a gameplay key.

Under **Controls**, set **Attack** and **Weapon innate skill** to the same key to tap for a basic attack or hold for a skill. Both start on Mouse 1. To use different keys, change either action. **Extra attack key** is an optional shortcut for basic attacks. Tools can still mine with Mouse 1. The mod leaves normal controls active outside battle mode.

With the NeoForge emotes installed, stand still in third person. Hold **Y**, point to an emote and release. You can also tap **Y** and press **1–6**. Move to stop Hopak. Change the six slots under **F8 → fABs Epic Fight → Emotes**.

You can also change lock, left, right, free shift, guard, dodge, Skills, Mover, combat mode and the settings shortcut. Other duplicate assignments swap keys. If a shared key is still in use, the displaced action becomes unbound. A targeting action bound to middle mouse takes priority over Creative Pick Block while targeting is active.

| Setting | Effect |
| --- | --- |
| Host melee combat | Checks the blade at contact time in locally hosted worlds. |
| Attack animations | Plays weapon clips on the local player. |
| Weapon movement | Uses weapon stances, walking, running, jumping and falling. Turn this off to keep another pack's movement. |
| Everyday movement | Enables empty-hand combat and the Java idle, walk, run, jump, fall, water, flight, climbing and item-use poses with empty hands or ordinary items. |
| First-person arms | Enables the separate arm animation during melee attacks and a test body view with empty hands. |

In battle mode, watch for unarmed zombies and husks to lead with their right fist, swing with the left and then headbutt. They need to close to within 1.8 blocks to start each strike. This pattern applies to adult mobs on land fighting the local host.

Zombies, husks and drowned carrying a sword, axe, shovel, hoe or pickaxe use a two-swing pattern on land. Watch for a third cut from skeletons, strays and wither skeletons carrying a sword. Both patterns start within two blocks. Bow and trident attacks still use Bedrock behavior.

A zombie with two swords can lead with the off hand and follow with the main hand. A greatsword wielder can finish a combo with a slam or use the slam on its own. The standalone slam has a five-second cooldown.

Vindicators chain axe swings. Spiders and cave spiders can leap, and ravagers attack with their heads. Endermen can kick twice, rush, or teleport into a kick. Below 33% health they switch to a close-range grab. These encounters are experimental and target the local host. Ranged attacks, potion throws and spells still use Bedrock mechanics.

In ModMenuBE, **Mob combat** controls these encounters. Turn on **Mob combat log** to record attack choices and contact damage in `logs/latest.log`.

## Troubleshooting

- **Missing poses** — Try a stock skin and check the animation toggle. The pack requires standard humanoid bone names.
- **Unexpected damage** — Disable host combat and record the weapon, target and distance. Include the relevant `EPIC_HOST_SWORD_CONTACT` lines from `logs/latest.log`. Remove personal identifiers before sharing logs.
- **Rollback** — Close Minecraft, deactivate both packs, move the installed mod outside `mods` and put your previous folder back. Keep only one installed copy.

## Credits and permissions

[Java Epic Fight](https://github.com/Antikythera-Studios/epicfight/tree/5c7f6e796a9ee239ffc59b812e15368a1038c34c) by Antikythera Studios and contributors. Bedrock port by fABsonSwitch. The converted textures, animations, sounds and armatures in authorized builds retain the upstream notices in `resources/upstream-notices.json`. Permission for this distribution does not grant general reuse rights. [ModMenuBE API license](ModMenuBE-MIT.txt).
