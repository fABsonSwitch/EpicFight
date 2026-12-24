# Player regression checklist

Beta 189 is the baseline. Beta 197 is under test. A passing export, a gameplay observation and a comparison with the Java client are separate results.

| ID | Issue | Status | Evidence and remaining work |
|---|---|---|---|
| 1 | Blocks and ordinary items drop the combat pose | Implemented | 190. Native.cpp gated both skeleton selection and locomotion on the held item. weapons.hpp and tests/rig.cpp now classify everyday poses independently of combat eligibility. First stone switch showed a chest-height block. Repeat settled in hand. 192 EF Check, classic, yaw -12 pitch 22. Stone remains separated from the fist after G and after reselection. Spawn egg touches the hand. 192 client trace showed stone and oak planks drawn relative to the actor origin on initial combat load, then relative to a stale build wrist after switching. 193 Native.cpp and held_item.hpp rebase the draw on the articulated wrist. tests/rig.cpp compares both incoming poses. EF Check classic skin. Stone at hand before and after G twice. Oak planks and zombie egg touched the hand from the side. First-person right-click placed stone and spawned a zombie. 194 adds map arm masks for nine movement states and both climb sockets. The packaged checks cover both player widths. EF Check right-click created a map and switching a totem into the offhand changed two raised arms to one. The map sprite floated above the helmet. The totem rendered at the neck even after switching to stone. 195 and 196. Offhand totem moved from the neck to the left palm. A live stone climb matched the exported chest socket within 0.002 model pixels in a settled frame. Map size changed with the grip but the rendered sprite remained displaced. 197 centres the raw map sprite on the Java sheet. EF Check classic showed contact with the right fist while carrying a totem and both fists after removing it. Bedrock still shows the icon in third person. Torch and bucket at the wrist lie across the waist. Check generated item angles, map shoulder pitch, movement, remaining ordinary categories and slim skin. |
| 2 | Build armour detaches | Investigating | 189. Chainmail helmet disappeared in build mode and returned in combat. 190 player_rig.py uses a single local world controller. Diamond helmet, chest and boots plus gold leggings visible in both modes in EF Check. 190 helmet lost head rotation. 191 armor_rig.py binds build pieces directly to stock joints. Diamond helmet followed a 38 degree tilt and shoulder followed a pickaxe swing in EF Check. Shoulder and torso shared a face at rest. 192 separates these and the overlapping left and right leg faces in build mode. test_pack_scope.py checks these clearances and build materials. At yaw 48 pitch -38 the diamond shoulder stripe was gone. Chainmail helmet visible in both modes. Check moving legs, trims, dyes, glint and all materials. |
| 3 | Equipment ownership | Investigating | Trace body, attachable and wrist passes in both modes, including UI and both skin widths. |
| 4 | Floating work tools | Investigating | 189. Pickaxe overlapped the helmet. 190 viewmodel.py and Native.cpp route tools through the wrist mesh. 191 build pickaxe stayed in hand during a swing. Verify all tiers in motion and while mining. |
| 5 | Bow and crossbow grip | Open | Compare hands, draw, aim, release and loaded states with Java. |
| 6 | Shield placement | Investigating | 189. Shield covered the left side and tilted across the chest. Check Tool_L and offhand eligibility. |
| 7 | Weapon and item alignment | Open | Check each hand, camera and mode independently. |
| 8 | Weapons shrink in motion | Open | Measure dimensions in model space and compare projected size, contacts and trails. |
| 9 | Loaded crossbow stops legs | Investigating | Full-body aim displaced locomotion in 189. 190 joint_link.inl and aim_pose.hpp add an independent gait clock. Check mask boundaries and motion. |
| 10 | Bow stops legs | Investigating | Same ranged layer. Test draw, release, cancel and trident. |
| 11 | Side and back roll jitter | Open | Compare root, yaw, camera, collision and protection with forward control. |
| 12 | Guard repeats after sprint | Open | Trace press to sustained guard and incoming damage. |
| 13 | Floor attacks missed | Open | Compare mouse edges with mining, recovery and hit windows over blocks and plants. |
| 14 | Right-click trident throw | Open | Earlier scripted throws bypassed mouse handling. Check charge, release, spawn and enchantments. |
| 15 | Greatsword movement | Open | Java adds -0.02 to movement speed. Check stacking and restoration. |
| 16 | Trident head rotation | Open | Compare authored head tracks with Java look control and helmet rotation before altering playback. |

## Verification order

Use the NeoForge 21.17.3.1 client for visual comparison and inspect both supplied versions for gameplay differences. Check idle, walk, sprint, sneak, interaction, attacks, guard, dodge and mode changes in both cameras. Repeat the affected checks with armour, offhand and enchantment combinations. Keep the player regression gate open until the comparison evidence is recorded.
