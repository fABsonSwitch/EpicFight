#pragma once
#include <stdint.h>

class ServerPlayer;
class Actor;

// Runtime contract for a matching LeviLamina Windows client build. Pointers
// belong to the host and are valid only for the duration of a callback.
// Skill keys are UTF-8 identifiers such as "epicfight:guard".
extern "C" {
typedef void (*EpicFightHostTick)(ServerPlayer*);
typedef void (*EpicFightPlayerKill)(ServerPlayer*, Actor*);
struct EpicFightApi {
    uint32_t version;
    uint32_t structSize;
    // Host thread only. Return 1 on success. Grant and revoke are idempotent.
    int (*hasSkill)(ServerPlayer*, char const*);
    int (*grantSkill)(ServerPlayer*, char const*, int autoEquip);
    int (*revokeSkill)(ServerPlayer*, char const*);
    int (*openEditor)();
    // Single progression provider. Unregister both with nullptr on disable.
    void (*setHostTick)(EpicFightHostTick);
    void (*setPlayerKill)(EpicFightPlayerKill);
    int (*acceptsInput)();
    void (*setTreeOpen)(int open);
    int (*equipped)(ServerPlayer*, char const*);
    // -1 removes, 0 selects the unique category, 1..3 select passive slots.
    // Negative results give remaining cooldown in ticks.
    int (*changeSlot)(ServerPlayer*, char const*, int slot);
    // Client thread. Borrowed AbstractScene for the provider dialog.
    void const* (*treeScreen)();
    // Host thread. Read a passive slot by number. The borrowed key is
    // null for an empty slot. Returns ticks left, or -1 on error.
    int (*passiveSlot)(ServerPlayer*, int number, char const** key);
    int (*providerActive)();
    int (*treeRequested)();
};
typedef EpicFightApi const* (*EpicFightGetApiFn)(uint32_t minVersion);
}
