# Verified source data and portable collision implementation
Input JAR SHA256 e8029554e4056da805edd4a86b99fc872c9ec4e6b4d2e7658a4184a6f8754e43 checked locally.
javap -v -p Animations: bootstrap methods 124,125,126 map sword_auto1,2,3 to lambda$build$132,133,134.
javap -p -c BasicAttackAnimation, AttackAnimation and AttackAnimation$Phase confirm argument mapping.
Source seconds (blend, antic, preDelay, contact, recovery, duration): 0.1/0/0/0.1/0.4/0.6; 0.1/0.05/0.05/0.15/0.4/0.6; 0.1/0.05/0.05/0.15/0.6/0.6. Basis attack speed 1.6 on all.

## Entering an attack

Forge 20.15.2 builds a short animation between the current pose and the opening pose of the next attack. In `ActionAnimation.setLinkAnimation`, the transition rounds up to a whole tick at the current playback speed. The excess goes into the new clip as its start time. `LinkAnimation.getStatesMap` subtracts the original transition duration and clamps the result to zero. At constant speed, clip time in seconds is `max(0, ticks × speed / 20 − transition)`.

The pack holds the first pose for that interval. The host applies the same clock to movement, deflection, recovery and contact. With no windup, `AttackAnimation.linkTick` can already check collisions during the transition. The port keeps the same hit record across the boundary.

| Iron sword at speed 1 | Transition | Contact in clip | Earliest next strike | Full pose |
|---|---|---|---|---|
| First | 100 ms | 0–100 ms | 500 ms | 700 ms |
| Second | 100 ms | 50–150 ms | 500 ms | 700 ms |
| Third | 100 ms | 50–150 ms | 700 ms | 700 ms |
| Sprint | 100 ms | 150–250 ms | 750 ms | 700 ms |

The third-person exporter selects equivalent Euler angles for each bone across a combo. It considers both the earliest chain and the last frame, as well as the return to idle. A single change of coordinates applies to the whole curve so a deliberate spin keeps its direction.

## Collision

`ColliderPreset.SWORD` uses three samples, half-extents (0.4, 0.4, 0.7) and local center (0, 0, −0.35). The host checks oriented boxes along the sweep. The sample count follows `max(3, round((3 + extra) × speed))`. See the [parity table](parity.md) for remaining differences.
