# Changes

## 0.1.0-beta.3 � Sword combat prerelease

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
