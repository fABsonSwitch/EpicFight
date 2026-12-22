# Player motion reference

The gameplay target is Epic Fight 20.15.2 on Forge 1.20.1. [Eccentric Emerald’s weapon showcase](https://www.youtube.com/watch?v=eujXRjjB2LE) provides visual examples of the third-person motion. Its game version and camera settings are unconfirmed. Use the pinned Java files for timing and hit detection.

## What to compare

- A walking sword hangs beside the hip with the point down. The leading wrist turns into the cut. Check the pommel, grip and edge from the front and side.
- The spear crosses the torso during a sweep. A two-handed ready stance brings both hands near the chest. The forward knee bends under the player's weight. Check both hands separately during the transition.
- The tachi and drawn uchigatana need a stable hand position through the stride. Look for a bent elbow, a visible knee bend and a continuous return to walking.
- Compare first-person idle, the three strikes, a sprint attack, a guard and an empty hand in the same Java instance. Record the mod version, field of view, camera and first-person model options. Compare the hilt to the hand throughout the motion. The third-person showcase alone cannot establish a first-person match.

## Java camera comparison

A first-person and rear-view comparison on NeoForge 21.17.3.1 used the built-in first-person model with POV actions enabled, a right-handed player and view bobbing off. With a single sword the hand and blade can both leave the frame. During a cut, the arm can cross the bottom of the screen and the trail rises along the left edge. Check the hilt against the palm while visible.

The spear rests nearly horizontal across the hips from behind. A straight thrust brings the point close to the crosshair from below. A walking tachi leaves the opposite arm free. Its attack brings both hands high across the view. Steel Whirlwind lowers the greatsword as the knees bend during the charge. The raised longsword stance and countdown are consistent with Liechtenauer.

The Forge FirstPersonRenderer uses an armature pose, visibility settings and an optional camera transform. Its fallback renders the animated arms, sleeves and held layers from eye height plus 0.05 blocks. Bedrock still approximates that projection. Compare the path of the wrist through the whole action.

In beta 44 the left arm appeared low on screen on the first iron dagger equip in Creative. On the opening thrust the point was about 16% of the screen height below the crosshair, compared with about 17% in a sampled NeoForge frame. The two frames were captured manually at different resolutions. The full wrist path still needs comparison.

## Rig

Beta 45 samples Elbow_R, Elbow_L, Knee_R and Knee_L in the frame of the upper limb. The rigid inserts slide over the inner joint using the displacement along that limb. Their outer faces use the boundary between the sixth and seventh rows of the skin. Compare with the separate vertices in the Java biped mesh. On the iron greatsword opener at 0.2 seconds, the right elbow extends 2.288 model pixels in the source and the export. At 0.1 seconds the right knee extends 1.680. The attack blend reduces the extension during entry and recovery.

In Creative the light patch disappeared from the elbow during a side-on greatsword cut. The dagger lunge and tucked roll showed no open elbows or knees in the sampled views. A step was visible on the front of the bent knee and the roll exposed a gap at the hip.

In beta 46, the same greatsword side view showed a continuous kneecap, and the thighs met the waist in the inverted part of the roll. A narrow color line remained across the waist and the dagger intersected the ground. The torso uses two rigid sections joined 4.8 pixels above the waist. Java blends the middle vertices across both bones. The first-person iron dagger point remained 16% of the screen height below center on the sampled thrust.

The jointed exporter reads Arm, Hand, Thigh and Leg on each side of the Java biped. Hand is the elbow pivot. Leg is the knee pivot. The lower sleeve, lower trouser layer and weapon sockets follow the lower limbs. With a supported weapon the optional rig uses the sampled joint rotations in both views. Its first-person camera basis and weapon texture pass are separate. The stock profile has rigid arms and a projected first-person motion.

Beta 35 showed an open wedge between the limb halves at bent knees and a seam at the elbow. Beta 36 adds an inset octagonal core at each joint, with separate skin and clothing surfaces sampled from the adjacent rows. The offline check covers both arm widths and the full circle around each hinge. A dynamic skin mesh can deform differently. Check sleeve and trouser patterns in motion. The damage sweep always follows the original source joint.

Beta 42 uses a 16-sided insert under the bend. Each skin and outer layer covers a disk extending to 97% of the limb radius at every sampled degree, up from 91% in the previous test. The inserts remain inside the straight limb. Check the color and shape of the elbow from both sides, especially at full extension.

Beta 38 uses the bind distances of 4.8 model pixels from shoulder to elbow and 5.99552 from hip to knee. Shoulder motion is relative to the chest. Tool motion is relative to the forearm. The converter resamples position and rotation on the same clock for stance layers. The player mesh uses rigid segments, so extreme poses can still differ from the skinned source mesh.

Two isolated iron dagger openers in beta 38 returned to idle after 648 and 656 ms. In a side view the elbow and knee remained closed in the sampled bent pose. In first person the dagger tip was near the horizontal center in both games. The left fist appeared higher in Bedrock. The idle dagger left view in both games. A greatsword attack showed a gap between the feet and floor. Check vertical motion separately.

Beta 39 adds pelvis motion to the articulated mesh. The offline check projects the lower legs through both joints. Sampled feet landed within 0.01 model pixels of the floor on the dagger and greatsword openers and the tachi walk. This measures the exported geometry at sample times. The low-angle greatsword test showed a planted foot in one strike pose. The dagger grip remained visible and the offhand came closer to the Java view. Full transitions and other camera angles still need comparison.

Build with a matching local player definition as described in the [build guide](sword-combat-quickstart.md). The local definition selects the third-person mesh through [query.is_local_player](https://learn.microsoft.com/en-us/minecraft/creator/reference/content/molangreference/examples/molangconcepts/queryfunctions). The first-person controller uses the same rig. The skin layout is 64 × 64. Custom geometry, persona skins, armor and clothing packs need visual checks. Use the stock package for those comparisons.

## Regression cases

On beta 16 the host recorded attack clips for the tachi and glove and confirmed damage from bare hands. Five of 90 paired movement readings differed by over 0.15 blocks, all on fist attacks. The tester reported that held forward input could be lost after recovery, left clicks on foliage could be ignored, the head briefly disappeared and the weapon grip was wrong in both cameras.

For beta 19, hold W through one complete chain and release it halfway through a second chain. Movement should resume only in the first case. Tap attack on tall grass and a solid wall. Expect one attack per accepted press, an intact block and no damage through the wall. Check the log for `EPIC_BLOCK_ATTACK`, `EPIC_STEP` and `EPIC_HOST_SWORD_CONTACT`.

[Java GuardSkill](https://github.com/Antikythera-Studios/epicfight/blob/5c7f6e796a9ee239ffc59b812e15368a1038c34c/src/main/java/yesman/epicfight/skill/guard/GuardSkill.java) is the reference for ordinary blocking. Hold right mouse with a supported weapon and compare attacks from front and rear in Survival. Check `EPIC_GUARD` for the cost. The test build makes basic guard available without a skill book, uses a separate 15-point stamina pool and assumes 0.5 impact. The five active parry reactions belong to a separate skill. Damage modifiers, knockback, guard audio, progression and the HUD are unfinished.

Beta 42 kept both knees and the elbow filled in two opposite side views of the iron dagger opener on the slim rig. The weapon met the palm at the guard. Some texels were lighter on the outside of the elbow. On the first-person strike the blade point was about 14% of the viewport height below the crosshair in Bedrock and 17% in the Java profile. The left fist was closer to screen center in Bedrock. These samples do not establish a full match over the animation.

In beta 43 the dagger camera uses the standing eye offset of 0.05 block in NeoForge FirstPersonRenderer, with no forward adjustment during the strike. The sampled point was 16% of the viewport height below center. After an attack, the idle pose shows the offhand low on the left. Changing to a sword and back retained the hand. On the first equip after world load the offhand was missing until a strike triggered the idle animation again.

## Combo timing in beta 48

The Creative range test used normal playback speed. Two netherite dagger openers took 300 ms to finish the step and 700–701 ms to start blending into idle. Both moved 0.595 blocks. In the later first-person sample the blade point sat about 16% of the screen height below the crosshair. In the earlier sample most of the dagger was still below the frame.

The iron sword chain started each strike 550 ms after the last. Movement ended on ticks 10, 10 and 14. The third swing handed off to idle at 701 ms. The iron tachi chained at 649 ms and the second strike kept the character upright in the sampled side view.

At the boundary between the first and second sword clips the largest right arm angle change dropped from 255° to 75°. The tachi waist changed from 288° to 108°. These measurements compare the last and first exported frames. They do not establish how every intermediate pose looks on screen.
