# Changes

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
