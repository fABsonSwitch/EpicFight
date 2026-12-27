# fABs’ Epic Fight · Windows dedicated server preview

For Bedrock Dedicated Server 1.26.60.6 on Windows x64 with LeviLamina 26.60.14.
Use a separate test server and back it up before installing.

This preview handles melee weapon timing and collision against mobs, sends attack animations to players in the same dimension and adds loot rolls for skill books and the Uchigatana. PvP uses Bedrock damage rules. Client menus, skill progression, advanced combat abilities and boss AI from the locally hosted edition are outside this preview. Multiplayer synchronization and compatibility with other server mods still need testing.

## Install

1. Shut down your server. Extract the ZIP to a temporary folder.
2. Copy the included `mods/fABsEpicFight`, `behavior_packs/EpicFight` and `resource_packs/EpicFight` folders into the matching directories under the server root. Keep the DLL and resources together. Never put the Windows client DLL on the server.
3. Find the world named by `level-name` in `server.properties`. Under `worlds/<level-name>/`, activate both packs. For a world with no other packs, copy the two JSON files from `activation/`. If a list already exists, merge the Epic Fight entry into the existing JSON array by pack ID. Keep the other entries intact.
4. Start the server through LeviLamina. Look for `Dedicated melee and loot enabled` and verify EpicFight Weapons (Dedicated) appears in the pack stack. Players should accept the server resource pack when joining.
5. In a test world with cheats enabled, try `/give @s epicfight:iron_tachi` and attack a nearby mob. If the item is unknown, check the active world and pack lists.

To remove the preview, stop the server and restore the backup. Removing a behavior pack from a live save can remove custom items.
