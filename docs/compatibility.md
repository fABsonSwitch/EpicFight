# Compatibility

| Environment | Result |
|---|---|
| Windows x64, Bedrock 1.26.60.05, LeviLamina 26.60.14 | Native client built and installed in an isolated instance. Beta 1 reached a world and registered attack hooks. |
| Original client at b392771, LeviLamina 26.60.13 | Compiled separately. No live test on this loader. |
| ModMenuBE 0.3.0 | Beta 1 registered its screen and saved both settings. |
| Stock player | Beta 1 rejected both layered models. Beta 2 writes had no visible effect. Beta 3 showed three distinct third-person swings with an iron sword and a normal return to idle. First-person alignment remains unverified. |
| Actions & Stuff 1.13 | Local archive identified. Geometry, held items and pose blending unverified. |
| Smooth Moves and Prizma Visuals | Exact local versions unconfirmed. Animation, materials, lighting and shaders unverified. |
| CameraOverhaul 2.0.8, CinematicSleep 1.0.4, tacz 1.2.0-beta.3 | Installed in a separate instance. Camera, sleeping, weapon and input transitions untested. |
| Combined packs, reversed orders, Vibrant Visuals, custom skins | Untested. |
| LAN, remote observers, PvP and dedicated server | Untested. No server build. |

The client samples a local attack against a validated model at the geometry consumer. It leaves player.json, resource controllers and the camera alone. Extra layers must pass name and pivot checks. Animation requests through scripts cannot guarantee compatible bones. Beta 3 uses world resource animations for hosted sword chains and suppresses the competing local pose writer during that path. Standard bone names are required. No player definition or behavior pack is supplied.

Beta 1 recorded four contacts. One reduced health from 18 to 13. Three were rejected with unchanged health. The original two-argument hook did not record the expected targeted request. Beta 2 hooks the parameterized attack path. The targeted request was deferred and health fell 18 to 13 on tick 1 of the opener and 12 to 6 on tick 3 of the second strike. A burning target complicates total damage comparisons.

## Stock sword sequence

Beta 3 produced three distinct visible swings and a normal return to idle. Against a zombie, the host recorded clip 1 on tick 1 (18 to 13 HP), clip 2 on tick 3 (12 to 6 HP) and clip 3 on tick 2 (6 to 0 HP). All three contacts fell within their expected windows. The target also took environmental damage between hits. Repeated clicks were audible during recovery. The attack was not visible in first person.

## Sword movement test

Beta 5 blocked the extra native swings during rapid clicks. Its missed-swing filter also silenced normal air attacks. Beta 6 requests a single sound from the host for each accepted action. The stock test log records all four sword clips, transitions between walking, sprinting and idle, and three reserved sprint inputs released after recovery. Packet dispatch does not establish visual alignment or sound quality. The first-person arm renderer is experimental.

In a later beta 6 session with additional client mods, a sprint attack reduced a target from 10 to 3 HP on tick 4. The player reported missing hands and silent swings even though both wrist samples were logged. Neither symptom establishes a conflict with another pack.

Beta 7 checks dash contacts using the original rig at four headings. The simulated standing target measures 0.6 × 1.8 × 0.6 blocks. It intersects the unobstructed blade sweep at half-block intervals from 1 through 4 blocks from the start. These are simulated results. Movement against terrain, actual hit damage, audible events and hand visibility require live verification.
